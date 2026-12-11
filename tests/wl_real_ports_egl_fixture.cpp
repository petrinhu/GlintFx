// SPDX-License-Identifier: AGPL-3.0-or-later
// wl_real_ports_egl_fixture.cpp - WL-REAL-PORTS-UNIT-PROOF, fatia R2 (ordem
// .trabalho/w9b/ordem-wl-real-ports-r2.md). One executable, one case per run: the first argument is
// the case name, `--list` prints the names. It runs only inside the container B (GL-09) with the
// binary copied in by docker cp; on the computer only E0 runs, and it refuses with code 3 before
// any EGL call.
//
// The real libwayland-client talks to the fake compositor (tests/wayland_fake/) over a socketpair;
// the EGL and the GL 3.3 core calls are the real Mesa of the container, through the proc address
// table. The oracle of each check is the protocol (wayland.xml), the EGL 1.5 specification, the
// contract written in the header of the function under test, or the arithmetic of the case.

#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include <dirent.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/un.h>
#include <unistd.h>

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <wayland-client.h>
#include <wayland-egl.h>
#include <xdg-shell-client-protocol.h>

#include "platform/wayland/display_adapter.hpp"
#include "platform/wayland/egl_context_adapter.hpp"
#include "platform/wayland/egl_present_wire.hpp"
#include "platform/wayland/shell_adapter.hpp"
#include "platform/wayland/window_adapter.hpp"
#include "wayland_fake/fake_compositor.hpp"

namespace {

using glintfx::gltfx_err_code;
using glintfx::gltfx_gfx_option_entry;
using glintfx::gltfx_gpu_info;
using glintfx::gltfx_gpu_kind;
using glintfx::gltfx_present_outcome;
using glintfx::gltfx_rslt;
using glintfx::platform::wayland_display_adapter;
using glintfx::platform::wayland_egl_context_adapter;
using glintfx::platform::wayland_shell_adapter;
using glintfx::platform::wayland_window_adapter;
using glintfx::platform::wayland_window_desc;

// Exit code of a refusal, before any wire request or EGL call (E0). The shell reads it from a file.
constexpr int k_refused = 3;
constexpr int k_unknown_case = 2;
// Exit code of a declared gap (D-WP1-0183): a product finding with a red case and its real output.
constexpr int k_declared_gap = 4;
bool declared_gap_seen = false;
// Target of this run (R3 order §2): the fake compositor, or the real KWin of the container.
enum class target_kind : std::uint8_t { falso, kwin };
target_kind g_target = target_kind::falso;
bool g_refused = false;
// The KWin's own socket inside the container (I2): the image's entrypoint names the relay
// "glintfx-test" and KWin "glintfx-test-upstream", and this run connects to KWin directly.
constexpr const char *k_kwin_socket = "/run/glintfx-test/glintfx-test-upstream";
// The case's own alarm, shorter than the vigia of the round (60 s), so a stall dies with a named
// signal.
constexpr unsigned k_case_alarm_s = 50;

// EGL 1.5 and GL 3.3 core constants, written from the specifications (the GL ones are not in the
// EGL headers): GL_COLOR_BUFFER_BIT and GL_RENDERER from the GL 3.3 core registry.
constexpr unsigned k_gl_color_buffer_bit = 0x00004000U;
constexpr unsigned k_gl_renderer = 0x1F01U;

using pfn_gl_clear_color = void (*)(float, float, float, float);
using pfn_gl_clear = void (*)(unsigned int);
using pfn_gl_get_string = const unsigned char *(*)(unsigned int);

struct gl_calls {
    pfn_gl_clear_color clear_color = nullptr;
    pfn_gl_clear clear = nullptr;
    pfn_gl_get_string get_string = nullptr;
};

void report_case(std::string_view name, bool ok) {
    std::printf("caso=%.*s alvo=%s resultado=%s\n", static_cast<int>(name.size()), name.data(),
                g_target == target_kind::falso ? "falso" : "kwin", ok ? "ok" : "falha");
}

void report_counts(const wl_fake::fake_counts &counts) {
    std::printf("contagem: messages=%zu get_registry=%zu bind=%zu create_surface=%zu frame=%zu "
                "damage=%zu done_sent=%zu delete_id_sent=%zu error_sent=%zu malformed=%d "
                "connection_closed=%d\n",
                counts.messages, counts.get_registry, counts.bind, counts.create_surface,
                counts.frame, counts.damage, counts.done_sent, counts.delete_id_sent,
                counts.error_sent, counts.malformed ? 1 : 0, counts.connection_closed ? 1 : 0);
}

// ---------------------------------------------------------------- E0 ---

// Both halves of E0 are in this file: the environment half runs first, here; the socket half runs
// after the socketpair is made (peer_is_self, unnamed_socket), still before any request.
bool dockerenv_present() { return ::access("/.dockerenv", F_OK) == 0; }

bool dri_present() { return ::access("/dev/dri", F_OK) == 0; }

// No descriptor of this process may name a path under the host's runtime directory: the wire
// stays inside the fake. Oracle: GL-09 rule 2 (the host XDG_RUNTIME_DIR is never reachable).
bool runtime_path_open() {
    DIR *dir = ::opendir("/proc/self/fd");
    if (dir == nullptr) {
        return true; // cannot scan: refuse rather than pass blind (GL-40)
    }
    bool found = false;
    while (dirent *entry = ::readdir(dir)) {
        char link[512] = {};
        const std::string path = std::string("/proc/self/fd/") + entry->d_name;
        const ssize_t n = ::readlink(path.c_str(), link, sizeof link - 1);
        if (n > 0 &&
            std::string_view(link, static_cast<std::size_t>(n)).starts_with("/run/user/")) {
            found = true;
        }
    }
    ::closedir(dir);
    return found;
}

// The peer of the client end is this very process (the fake, in a thread of it).
bool peer_is_self(int client_fd) {
    ucred cred{};
    socklen_t len = sizeof cred;
    if (::getsockopt(client_fd, SOL_SOCKET, SO_PEERCRED, &cred, &len) != 0) {
        return false;
    }
    return cred.pid == ::getpid();
}

// An AF_UNIX socketpair has no filesystem name on either end.
bool unnamed_socket(int fd) {
    sockaddr_un addr{};
    socklen_t len = sizeof addr;
    if (::getpeername(fd, reinterpret_cast<sockaddr *>(&addr), &len) != 0) {
        return false;
    }
    return addr.sun_path[0] == '\0';
}

// Refusal before any request: returns 0 when the environment is the container, k_refused otherwise.
int guard_environment() {
    if (!dockerenv_present()) {
        (void)std::fprintf(
            stderr, "wl_real_ports_egl_fixture: recusa: sem /.dockerenv (fora do contêiner)\n");
        return k_refused;
    }
    if (dri_present()) {
        (void)std::fprintf(stderr, "wl_real_ports_egl_fixture: recusa: /dev/dri presente\n");
        return k_refused;
    }
    if (runtime_path_open()) {
        (void)std::fprintf(stderr, "wl_real_ports_egl_fixture: recusa: descritor sob /run/user/\n");
        return k_refused;
    }
    return 0;
}

// ---------------------------------------------------------- wire session ---

struct globals_state {
    std::uint32_t compositor_name = 0;
};

void on_global(void *data, wl_registry *, std::uint32_t name, const char *interface,
               std::uint32_t) {
    auto *globals = static_cast<globals_state *>(data);
    if (std::strcmp(interface, "wl_compositor") == 0) {
        globals->compositor_name = name;
    }
}

void on_global_remove(void *, wl_registry *, std::uint32_t) {}

const wl_registry_listener k_registry_listener{&on_global, &on_global_remove};

// The real client wired to the fake. Declaration order matters: the fake is declared first, so
// it is destroyed last, after the display has closed the client end.
class fixture_session {
  public:
    explicit fixture_session(wl_fake::fake_config config) {
        int fds[2] = {-1, -1};
        if (::socketpair(AF_UNIX, SOCK_STREAM, 0, fds) != 0) {
            return;
        }
        client_fd_ = fds[0];
        fake_ = std::make_unique<wl_fake::fake_compositor>(fds[1], config);
    }

    ~fixture_session() {
        if (display_ != nullptr) {
            wl_display_disconnect(display_);
        }
    }

    fixture_session(const fixture_session &) = delete;
    fixture_session &operator=(const fixture_session &) = delete;
    fixture_session(fixture_session &&) = delete;
    fixture_session &operator=(fixture_session &&) = delete;

    // Connects the real libwayland client and binds wl_compositor. Returns false on any step.
    bool connect_and_bind() {
        if (fake_ == nullptr || client_fd_ < 0 || !peer_is_self(client_fd_) ||
            !unnamed_socket(client_fd_)) {
            return false;
        }
        display_ = wl_display_connect_to_fd(client_fd_);
        if (display_ == nullptr) {
            return false;
        }
        registry_ = wl_display_get_registry(display_);
        if (registry_ == nullptr ||
            wl_registry_add_listener(registry_, &k_registry_listener, &globals_) != 0) {
            return false;
        }
        if (wl_display_roundtrip(display_) < 0 || globals_.compositor_name == 0) {
            return false;
        }
        compositor_ = static_cast<wl_compositor *>(
            wl_registry_bind(registry_, globals_.compositor_name, &wl_compositor_interface, 4));
        return compositor_ != nullptr;
    }

    wl_surface *create_surface() {
        surface_ = wl_compositor_create_surface(compositor_);
        return surface_;
    }

    [[nodiscard]] wl_display *display() const noexcept { return display_; }
    [[nodiscard]] wl_fake::fake_compositor &fake() noexcept { return *fake_; }
    [[nodiscard]] bool has_fake() const noexcept { return fake_ != nullptr; }

  private:
    int client_fd_ = -1;
    std::unique_ptr<wl_fake::fake_compositor> fake_;
    globals_state globals_;
    wl_display *display_ = nullptr;
    wl_registry *registry_ = nullptr;
    wl_compositor *compositor_ = nullptr;
    wl_surface *surface_ = nullptr;
};

// ---------------------------------------------------------------- E1 ---

// Loads a GL 3.3 core function through the EGL proc address table (GL-31: never a link-time GL).
template <class Fn> Fn load_gl(const char *name) {
    return reinterpret_cast<Fn>(eglGetProcAddress(name));
}

// The EGL objects of the case: a window surface on the wl_surface, and a 3.3 core context.
struct egl_objects {
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLContext context = EGL_NO_CONTEXT;
    wl_egl_window *window = nullptr;
};

bool choose_config(EGLDisplay display, EGLConfig &config) {
    const EGLint attribs[] = {EGL_SURFACE_TYPE,
                              EGL_WINDOW_BIT,
                              EGL_RENDERABLE_TYPE,
                              EGL_OPENGL_BIT,
                              EGL_RED_SIZE,
                              8,
                              EGL_GREEN_SIZE,
                              8,
                              EGL_BLUE_SIZE,
                              8,
                              EGL_ALPHA_SIZE,
                              8,
                              EGL_NONE};
    EGLint count = 0;
    return eglChooseConfig(display, attribs, &config, 1, &count) == EGL_TRUE && count >= 1;
}

bool make_context(EGLDisplay display, EGLConfig config, EGLContext &context) {
    const EGLint attribs[] = {EGL_CONTEXT_MAJOR_VERSION,
                              3,
                              EGL_CONTEXT_MINOR_VERSION,
                              3,
                              EGL_CONTEXT_OPENGL_PROFILE_MASK,
                              EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,
                              EGL_NONE};
    context = eglCreateContext(display, config, EGL_NO_CONTEXT, attribs);
    return context != EGL_NO_CONTEXT;
}

// eglGetPlatformDisplay -> eglInitialize -> eglBindAPI -> eglChooseConfig -> wl_egl_window_create
// -> eglCreateWindowSurface -> eglCreateContext -> eglMakeCurrent, the order of EGL 1.5 section
// 3.2 and egl_context_adapter.cpp's open().
bool bring_up_egl(wl_display *display, wl_surface *surface, egl_objects &egl) {
    egl.display = eglGetPlatformDisplay(EGL_PLATFORM_WAYLAND_KHR, display, nullptr);
    if (egl.display == EGL_NO_DISPLAY || eglInitialize(egl.display, nullptr, nullptr) != EGL_TRUE ||
        eglBindAPI(EGL_OPENGL_API) != EGL_TRUE) {
        return false;
    }
    EGLConfig config{};
    if (!choose_config(egl.display, config)) {
        return false;
    }
    egl.window = wl_egl_window_create(surface, 64, 48);
    if (egl.window == nullptr) {
        return false;
    }
    egl.surface = eglCreateWindowSurface(
        egl.display, config, reinterpret_cast<EGLNativeWindowType>(egl.window), nullptr);
    if (egl.surface == EGL_NO_SURFACE || !make_context(egl.display, config, egl.context)) {
        return false;
    }
    return eglMakeCurrent(egl.display, egl.surface, egl.surface, egl.context) == EGL_TRUE;
}

bool load_gl_calls(gl_calls &gl) {
    gl.clear_color = load_gl<pfn_gl_clear_color>("glClearColor");
    gl.clear = load_gl<pfn_gl_clear>("glClear");
    gl.get_string = load_gl<pfn_gl_get_string>("glGetString");
    return gl.clear_color != nullptr && gl.clear != nullptr && gl.get_string != nullptr;
}

// The software control (E1): the renderer that answers must be llvmpipe, the Mesa software
// rasterizer. Inference, not measured in this session (the ordem's E1 says so): if Mesa names it
// otherwise, the case reports the name and the assertion is revised, not silenced.
bool renderer_is_llvmpipe(const gl_calls &gl) {
    const auto *renderer = gl.get_string(k_gl_renderer);
    if (renderer == nullptr) {
        return false;
    }
    std::printf("GL_RENDERER=%s\n", reinterpret_cast<const char *>(renderer));
    return std::strstr(reinterpret_cast<const char *>(renderer), "llvmpipe") != nullptr;
}

// E1 - real_egl_swap_buffers, alone, over the real EGL and the real libwayland client.
// Oracle: EGL 1.5 section 3.10 (eglSwapBuffers returns EGL_TRUE on success); the port's own
// contract, egl_present_wire.hpp (real_egl_swap_buffers is the body of the swap port).
// Still missing for the full oracle (the pixel of the wl_shm buffer): the fake has no wl_shm yet.
// The colour the case clears to, as 8-bit channels: 0.2, 0.4 and 0.6 of 255 (the GL clear colour is
// exact, the rasterizer rounds, so each channel may be off by one).
constexpr int k_clear_r = 51;
constexpr int k_clear_g = 102;
constexpr int k_clear_b = 153;

bool channel_near(std::uint32_t value, int expected) {
    const int diff = static_cast<int>(value) - expected;
    return diff >= -1 && diff <= 1;
}

// The centre pixel the fake read from the wl_shm buffer of the commit: ARGB8888 or XRGB8888, in
// memory as 0xAARRGGBB (little-endian u32), so the channels are the bytes of the value.
bool pixel_is_clear_colour(const wl_fake::fake_counts &counts) {
    if (!counts.pixel_valid) {
        return false;
    }
    const std::uint32_t value = counts.pixel_value;
    return channel_near((value >> 16) & 0xffU, k_clear_r) &&
           channel_near((value >> 8) & 0xffU, k_clear_g) && channel_near(value & 0xffU, k_clear_b);
}

using steady = std::chrono::steady_clock;

long long elapsed_ms(steady::time_point since) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(steady::now() - since).count();
}

// The budget of one swap (k_frame_callback_budget_ms = 100, egl_context_adapter.hpp) plus the
// margin this case allows for scheduling. A swap that takes longer than this is a stall, not a slow
// frame.
constexpr long long k_swap_ceiling_ms = 500;

bool presented_ok(const gltfx_rslt<gltfx_present_outcome> &outcome) {
    return !outcome.has_error() && outcome.value() == gltfx_present_outcome::presented;
}

bool skipped_hidden(const gltfx_rslt<gltfx_present_outcome> &outcome) {
    return !outcome.has_error() && outcome.value() == gltfx_present_outcome::skipped_hidden;
}

const char *outcome_label(const gltfx_rslt<gltfx_present_outcome> &outcome) {
    if (outcome.has_error()) {
        return "erro";
    }
    if (presented_ok(outcome)) {
        return "presented";
    }
    if (skipped_hidden(outcome)) {
        return "skipped_hidden";
    }
    return "outro";
}

void print_outcome(const char *label, int index, const gltfx_rslt<gltfx_present_outcome> &outcome) {
    if (outcome.has_error()) {
        const std::string_view rejected = outcome.err().rejected_value();
        std::printf("%s=%d desfecho=erro rejeitado=%.*s os=%lld\n", label, index,
                    static_cast<int>(rejected.size()), rejected.data(),
                    static_cast<long long>(outcome.err().os_error_code()));
    } else if (presented_ok(outcome)) {
        std::printf("%s=%d desfecho=presented\n", label, index);
    } else if (skipped_hidden(outcome)) {
        std::printf("%s=%d desfecho=skipped_hidden\n", label, index);
    } else {
        std::printf("%s=%d desfecho=outro\n", label, index);
    }
}

bool case_e1() {
    const wl_fake::fake_config config{
        .frames = wl_fake::frame_policy::answer_done, .shm = true, .release_buffers = true};
    fixture_session session(config);
    if (!session.connect_and_bind()) {
        std::printf("E1: a conexão ou o wl_compositor falhou antes do EGL\n");
        return false;
    }
    wl_surface *surface = session.create_surface();
    if (surface == nullptr) {
        return false;
    }
    egl_objects egl;
    if (!bring_up_egl(session.display(), surface, egl)) {
        std::printf("E1: EGL não subiu com o falso atual (eglGetError=0x%x)\n", eglGetError());
        report_counts(session.fake().counts());
        return false;
    }
    gl_calls gl;
    if (!load_gl_calls(gl) || !renderer_is_llvmpipe(gl)) {
        return false;
    }
    gl.clear_color(0.2F, 0.4F, 0.6F, 1.0F);
    gl.clear(k_gl_color_buffer_bit);
    const unsigned int swapped = glintfx::platform::real_egl_swap_buffers(egl.display, egl.surface);
    // The sync goes after the commit on the same connection: when it is answered, the fake has
    // already parsed every request the swap sent.
    (void)wl_display_roundtrip(session.display());
    const wl_fake::fake_counts counts = session.fake().counts();
    report_counts(counts);
    std::printf("pixel centro=0x%08x formato=%u buffer=%dx%d commits_com_buffer=%zu\n",
                counts.pixel_value, counts.pixel_format, counts.buffer_width, counts.buffer_height,
                counts.commit_with_buffer);
    return swapped == EGL_TRUE && counts.commit_with_buffer == 1 && pixel_is_clear_colour(counts) &&
           counts.unknown.empty();
}

// ----------------------------------------------------------- adapter path ---

// Index of the first request with this label, or -1 (GL-40: a missing request is a failure, not an
// empty pass).
std::ptrdiff_t first_index(const std::vector<std::string> &requests, std::string_view label) {
    for (std::size_t i = 0; i < requests.size(); ++i) {
        if (requests[i] == label) {
            return static_cast<std::ptrdiff_t>(i);
        }
    }
    return -1;
}

std::ptrdiff_t last_index(const std::vector<std::string> &requests, std::string_view label) {
    for (std::size_t i = requests.size(); i > 0; --i) {
        if (requests[i - 1] == label) {
            return static_cast<std::ptrdiff_t>(i - 1);
        }
    }
    return -1;
}

// The real adapters, opened the way the product opens them: WAYLAND_SOCKET names the client end
// (libwayland uses it as-is, F3), WAYLAND_DISPLAY is removed, and XDG_RUNTIME_DIR is an empty
// private directory made by this case. Declaration order: the fake first (destroyed last), the
// adapters after.
// The KWin target's peer check (R3 order §4, E0 items 2 to 4): the process at the other end of a
// connected Unix socket is a kwin_wayland, read from /proc/<pid>/comm after SO_PEERCRED.
bool kwin_peer(int fd, std::string &detail) {
    ucred cred{};
    socklen_t len = sizeof cred;
    if (::getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &cred, &len) != 0) {
        return false;
    }
    char comm_path[64];
    (void)std::snprintf(comm_path, sizeof comm_path, "/proc/%d/comm", static_cast<int>(cred.pid));
    std::FILE *comm = std::fopen(comm_path, "r");
    if (comm == nullptr) {
        return false;
    }
    char name[64] = {};
    const bool read = std::fgets(name, sizeof name, comm) != nullptr;
    (void)std::fclose(comm);
    if (!read) {
        return false;
    }
    std::string text(name);
    while (!text.empty() && text.back() == '\n') {
        text.pop_back();
    }
    if (text != "kwin_wayland") {
        return false;
    }
    detail = "pid=" + std::to_string(static_cast<long long>(cred.pid));
    return true;
}

// E0 items 2 and 3 of the KWin target: a probe socket of its own, connected to the absolute path,
// before any request on the wire. Returns false (a refusal) when the peer is not kwin_wayland.
bool probe_kwin_socket() {
    const int probe = ::socket(AF_UNIX, SOCK_STREAM, 0);
    if (probe < 0) {
        return false;
    }
    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::strncpy(addr.sun_path, k_kwin_socket, sizeof addr.sun_path - 1);
    const bool connected = ::connect(probe, reinterpret_cast<sockaddr *>(&addr), sizeof addr) == 0;
    std::string detail;
    const bool peer_ok = connected && kwin_peer(probe, detail);
    ::close(probe);
    if (!peer_ok) {
        (void)std::fprintf(stderr,
                           "wl_real_ports_egl_fixture: recusa: o par de %s não é kwin_wayland\n",
                           k_kwin_socket);
        return false;
    }
    std::printf("par=kwin_wayland %s caminho=%s\n", detail.c_str(), k_kwin_socket);
    return !runtime_path_open();
}

class adapter_path {
  public:
    explicit adapter_path(wl_fake::fake_config config, target_kind target = target_kind::falso) {
        kwin_ = target == target_kind::kwin;
        if (kwin_) {
            return;
        }
        int fds[2] = {-1, -1};
        if (::socketpair(AF_UNIX, SOCK_STREAM, 0, fds) == 0) {
            client_fd_ = fds[0];
            fake_ = std::make_unique<wl_fake::fake_compositor>(fds[1], config);
        }
    }

    ~adapter_path() {
        egl_.close();
        window_.close();
        shell_.close();
        display_.close();
    }

    adapter_path(const adapter_path &) = delete;
    adapter_path &operator=(const adapter_path &) = delete;
    adapter_path(adapter_path &&) = delete;
    adapter_path &operator=(adapter_path &&) = delete;

    // Sets the environment of the product's own connection, then opens the four adapters in order.
    // Returns false at the first step that does not open, naming it on stdout.
    bool open_all() {
        if (kwin_) {
            // R3 §2: WAYLAND_SOCKET goes, WAYLAND_DISPLAY is the absolute KWin socket, and
            // XDG_RUNTIME_DIR is this case's own empty private directory, all before any call.
            if (!make_runtime_dir()) {
                std::printf("E2: pré-condição do caminho dos adaptadores falhou\n");
                return false;
            }
            ::unsetenv("WAYLAND_SOCKET");
            ::setenv("XDG_RUNTIME_DIR", runtime_dir_.c_str(), 1);
            ::setenv("WAYLAND_DISPLAY", k_kwin_socket, 1);
            if (display_.open().has_error()) {
                std::printf("E2: wayland_display_adapter::open() falhou (kwin)\n");
                return false;
            }
            std::string detail;
            if (!kwin_peer(wl_display_get_fd(display_.native_display()), detail)) {
                (void)std::fprintf(stderr,
                                   "wl_real_ports_egl_fixture: recusa: descritor real sem kwin\n");
                g_refused = true;
                return false;
            }
            return open_adapters();
        }
        if (fake_ == nullptr || client_fd_ < 0 || !peer_is_self(client_fd_) ||
            !unnamed_socket(client_fd_) || !make_runtime_dir()) {
            std::printf("E2: pré-condição do caminho dos adaptadores falhou\n");
            return false;
        }
        const std::string socket_number = std::to_string(client_fd_);
        ::setenv("WAYLAND_SOCKET", socket_number.c_str(), 1);
        ::unsetenv("WAYLAND_DISPLAY");
        ::setenv("XDG_RUNTIME_DIR", runtime_dir_.c_str(), 1);
        if (display_.open().has_error()) {
            std::printf("E2: wayland_display_adapter::open() falhou\n");
            return false;
        }
        return open_adapters();
    }

    // The shell, window and EGL adapters, in the same order for both targets.
    bool open_adapters() {
        if (shell_.open(display_).has_error()) {
            std::printf("E2: wayland_shell_adapter::open() falhou\n");
            return false;
        }
        const wayland_window_desc desc{64, 48, "wl_real_ports", "glintfx.wl_real_ports"};
        if (window_.open(display_, shell_, desc).has_error()) {
            std::printf("E2: wayland_window_adapter::open() falhou\n");
            return false;
        }
        if (egl_.open(window_, std::span<const gltfx_gfx_option_entry>{}).has_error()) {
            std::printf("E2: wayland_egl_context_adapter::open() falhou\n");
            return false;
        }
        return !egl_.make_current().has_error();
    }

    [[nodiscard]] gltfx_rslt<gltfx_present_outcome> present() noexcept {
        return egl_.swap_buffers();
    }

    [[nodiscard]] bool is_kwin() const noexcept { return kwin_; }
    [[nodiscard]] wl_fake::fake_compositor &fake() noexcept { return *fake_; }
    [[nodiscard]] wayland_display_adapter &display() noexcept { return display_; }
    [[nodiscard]] wayland_egl_context_adapter &egl() noexcept { return egl_; }
    [[nodiscard]] wayland_window_adapter &window() noexcept { return window_; }

  private:
    // Private, empty, mode 0700, named by this case (GL-09: never the host's runtime directory).
    bool make_runtime_dir() {
        char path[] = "/var/tmp/glintfx-r2-xdg-XXXXXX";
        if (::mkdtemp(path) == nullptr) {
            return false;
        }
        runtime_dir_ = path;
        return ::chmod(path, 0700) == 0;
    }

    int client_fd_ = -1;
    bool kwin_ = false;
    std::unique_ptr<wl_fake::fake_compositor> fake_;
    std::string runtime_dir_;
    wayland_display_adapter display_;
    wayland_shell_adapter shell_;
    wayland_window_adapter window_;
    wayland_egl_context_adapter egl_;
};

// E2 - the first presentation through the real path. The order of the requests the fake saw is the
// xdg-shell rule: the surface's configure is acked before the frame, and the frame before the
// commit that carries the buffer. Oracle: xdg-shell.xml (ack_configure before the commit that
// applies the configure) and wayland.xml (a frame callback applies to the next commit);
// frame_request_present.hpp (the order of the presentation). The gpu check is E0's second half
// (GL-09 rule 5, gpu.hpp).
// E2 - the first presentation through the real adapters (R3 §1.1, pair "e2"). Common half, both
// targets: open_all, llvmpipe, the first swap is presented inside the ceiling, gpu software.
// Falso half (the R2 oracle, unchanged): the order ack_configure < frame < commit, the counts.
bool case_e2() {
    const wl_fake::fake_config config{.frames = wl_fake::frame_policy::answer_done,
                                      .shm = true,
                                      .xdg = true,
                                      .release_buffers = true};
    adapter_path path(config, g_target);
    if (!path.open_all()) {
        return false;
    }
    gl_calls gl;
    if (!load_gl_calls(gl) || !renderer_is_llvmpipe(gl)) {
        return false;
    }
    gl.clear_color(0.2F, 0.4F, 0.6F, 1.0F);
    gl.clear(k_gl_color_buffer_bit);
    const steady::time_point start = steady::now();
    const auto presented = path.present();
    const bool in_ceiling = elapsed_ms(start) <= k_swap_ceiling_ms;
    const gltfx_gpu_info gpu = path.egl().gpu();
    std::printf("gpu kind=%d name=%.*s\n", static_cast<int>(gpu.kind),
                static_cast<int>(gpu.name.size()), gpu.name.data());
    print_outcome("primeira", 0, presented);
    const bool common = in_ceiling && !presented.has_error() &&
                        presented.value() == gltfx_present_outcome::presented &&
                        gpu.kind == gltfx_gpu_kind::software;
    if (g_target == target_kind::kwin) {
        return common;
    }
    (void)path.display().roundtrip(); // the commit is parsed before the sync is answered
    const wl_fake::fake_counts counts = path.fake().counts();
    report_counts(counts);
    const std::ptrdiff_t ack = first_index(counts.requests, "xdg_surface.ack_configure");
    const std::ptrdiff_t frame = first_index(counts.requests, "wl_surface.frame");
    const std::ptrdiff_t commit = last_index(counts.requests, "wl_surface.commit");
    std::printf("ordem: ack=%td frame=%td commit=%td\n", ack, frame, commit);
    return common && ack >= 0 && frame > ack && commit > frame && counts.frame == 1 &&
           counts.commit_with_buffer == 1 && counts.ack_configure == 1 &&
           counts.last_ack_serial == counts.last_configure_serial && counts.unknown.empty();
}

// ------------------------------------------------------- E3 to E10 ---

bool platform_failure_at_swap(const gltfx_rslt<gltfx_present_outcome> &outcome) {
    return outcome.has_error() && outcome.err().rejected_value() == "egl_swap_buffers";
}

// E3 - ten presentations, the fake answers every frame: one wl_surface.frame per presentation.
// Oracle: the count of the frame requests (wayland.xml, frame) against the count of presentations;
// the Mesa with swap interval 0 asks nothing else (F4, measured here, not copied from the comment).
// E3 - ten presentations (R3 §1.1, pair "e3"). Common half, both targets: each presentation is
// presented inside the ceiling, the ceiling is the same on both sides. Falso half (R2 oracle): the
// fake counted one frame request per presentation.
bool case_e3() {
    adapter_path path(wl_fake::fake_config{.frames = wl_fake::frame_policy::answer_done,
                                           .shm = true,
                                           .xdg = true,
                                           .release_buffers = true},
                      g_target);
    if (!path.open_all()) {
        return false;
    }
    bool all_presented = true;
    bool each_in_ceiling = true;
    for (int i = 0; i < 10; ++i) {
        const steady::time_point start = steady::now();
        const auto outcome = path.present();
        const long long took = elapsed_ms(start);
        each_in_ceiling = each_in_ceiling && took <= k_swap_ceiling_ms;
        std::printf("chamada=%d ms=%lld desfecho=%s\n", i, took, outcome_label(outcome));
        all_presented = presented_ok(outcome) && all_presented;
    }
    if (g_target == target_kind::kwin) {
        return all_presented && each_in_ceiling;
    }
    (void)path.display().roundtrip();
    const wl_fake::fake_counts counts = path.fake().counts();
    report_counts(counts);
    std::printf("apresentações=10 frames=%zu\n", counts.frame);
    return all_presented && each_in_ceiling && counts.frame == 10 && counts.unknown.empty();
}

// E4 - the fake answers done at the instant it receives the frame, before the commit that carries
// the buffer. Oracle: the done arrives during the swap; no presentation may be lost to it (F4, and
// the "arming after the swap cannot miss the done event" claim of the comment in
// egl_context_adapter.cpp). Red form, declared in the report: answer_after_commit (the done waits
// for the commit). It passes too: verde sem vermelho próprio, declarado (ordem §3).
bool case_e4() {
    adapter_path path(wl_fake::fake_config{.frames = wl_fake::frame_policy::answer_done,
                                           .shm = true,
                                           .xdg = true,
                                           .release_buffers = true});
    if (!path.open_all()) {
        return false;
    }
    bool all_presented = true;
    bool none_skipped = true;
    for (int i = 0; i < 10; ++i) {
        const auto outcome = path.present();
        all_presented = presented_ok(outcome) && all_presented;
        none_skipped = !skipped_hidden(outcome) && none_skipped;
    }
    (void)path.display().roundtrip();
    const wl_fake::fake_counts counts = path.fake().counts();
    report_counts(counts);
    return all_presented && none_skipped && counts.done_sent >= 10;
}

// E5 - the fake holds every done for twenty swaps, then releases them and answers the next frame.
// Oracle: frame_callback_wait.hpp (a wait ends at its budget) and frame_callback_sequence.hpp (the
// presentation after the release is presented). Each swap is bounded by the ceiling of this case.
bool case_e5() {
    adapter_path path(wl_fake::fake_config{
        .frames = wl_fake::frame_policy::hold, .shm = true, .xdg = true, .release_buffers = true});
    if (!path.open_all()) {
        return false;
    }
    int skipped = 0;
    bool first_presented = false;
    bool bounded = true;
    for (int i = 0; i < 20; ++i) {
        const steady::time_point start = steady::now();
        const auto outcome = path.present();
        bounded = bounded && elapsed_ms(start) <= k_swap_ceiling_ms;
        if (i == 0) {
            first_presented = presented_ok(outcome); // context.hpp item 2: the first swap maps
        } else {
            skipped += skipped_hidden(outcome) ? 1 : 0;
        }
        if (outcome.has_error()) {
            std::printf("chamada=%d desfecho=erro os=%lld\n", i,
                        static_cast<long long>(outcome.err().os_error_code()));
        } else if (presented_ok(outcome)) {
            std::printf("chamada=%d desfecho=presented\n", i);
        } else if (skipped_hidden(outcome)) {
            std::printf("chamada=%d desfecho=skipped_hidden\n", i);
        } else {
            std::printf("chamada=%d desfecho=outro\n", i);
        }
    }
    path.fake().release_held();
    path.fake().set_frames(wl_fake::frame_policy::answer_done);
    const bool after_release = presented_ok(path.present());
    (void)path.display().roundtrip();
    const wl_fake::fake_counts counts = path.fake().counts();
    report_counts(counts);
    std::printf("primeira_presented=%d retidas=%d limitadas_pelo_teto=%d apos_soltar_presented=%d "
                "held_now=%zu\n",
                first_presented ? 1 : 0, skipped, bounded ? 1 : 0, after_release ? 1 : 0,
                counts.held_now);
    return first_presented && skipped == 19 && bounded && after_release && counts.held_now <= 1;
}

// E6 watchdog (D-WP1-0183 §1 and §5.1): a swap that stays past k_stall_budget_ms is reported with
// its call index and the fake's counts. The location of the stall is proven by the seam (the mark
// set inside eglSwapBuffers), not by a stack: a stall outside the seam is a red case (exit 1).
constexpr long long k_stall_budget_ms = 3000;
std::atomic<long long> swap_started_ms{0};
std::atomic<int> swap_index{-1};
// 1 while the current call is inside eglSwapBuffers: set by the seam defined after this namespace.
std::atomic<int> swap_inside{0};

long long now_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

void stall_watchdog(adapter_path *path, const std::atomic<bool> *done) {
    while (!done->load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        const long long started = swap_started_ms.load();
        if (started == 0 || now_ms() - started < k_stall_budget_ms) {
            continue;
        }
        std::printf("chamada_travada=%d travada_ms=%lld\n", swap_index.load(), now_ms() - started);
        if (path->is_kwin()) {
            // The KWin target has no fake counts, and a stall there is a red case, never a gap.
            std::printf("caso=travamento alvo=kwin resultado=falha\n");
            (void)std::fflush(stdout);
            std::_Exit(1);
        }
        const wl_fake::fake_counts counts = path->fake().counts();
        std::printf("contagem_no_travamento: buffer_created=%zu commit_with_buffer=%zu "
                    "buffer_release_sent=%zu frame=%zu\n",
                    counts.buffer_created, counts.commit_with_buffer, counts.buffer_release_sent,
                    counts.frame);
        // Declared gap only when the three conditions hold together: the call is stalled inside
        // eglSwapBuffers (the seam's mark), a buffer was created, and no release was sent.
        const bool inside = swap_inside.load() == 1;
        const bool gap = inside && counts.buffer_created >= 1 && counts.buffer_release_sent == 0;
        std::printf("dentro_de_eglSwapBuffers=%d chamada=%d\n", inside ? 1 : 0, swap_index.load());
        std::printf("caso=e6 resultado=%s\n", gap ? "lacuna" : "falha");
        (void)std::fflush(stdout);
        std::_Exit(gap ? k_declared_gap : 1);
    }
}

// Runs the swaps under the watchdog. A call that returns is judged by the caller.
bool run_watched_swaps(adapter_path &path, bool presented_only, bool &bounded) {
    std::atomic<bool> done{false};
    std::thread watchdog(stall_watchdog, &path, &done);
    bool all_good = true;
    bounded = true;
    for (int i = 0; i < 20; ++i) {
        swap_index.store(i);
        swap_started_ms.store(now_ms());
        const steady::time_point start = steady::now();
        const auto outcome = path.present();
        swap_started_ms.store(0);
        if (presented_only) { // D-WP1-0198: the per-call line exists only on the e6_controle path
            const int code = outcome.has_error() ? static_cast<int>(outcome.err().code()) : -1;
            const long long os_code =
                outcome.has_error() ? static_cast<long long>(outcome.err().os_error_code()) : 0;
            std::printf("chamada=%d ms=%lld desfecho=%s codigo=%d os=%lld\n", i, elapsed_ms(start),
                        outcome_label(outcome), code, os_code);
        }
        bounded = bounded && elapsed_ms(start) <= k_swap_ceiling_ms;
        const bool good = presented_only
                              ? presented_ok(outcome)
                              : (presented_ok(outcome) || platform_failure_at_swap(outcome));
        all_good = all_good && good;
    }
    done.store(true);
    watchdog.join();
    return all_good;
}

// E6 - the fake never releases a buffer and answers every done. Each swap ends inside the ceiling,
// with presented or platform_failure naming egl_swap_buffers, and the process does not fall.
// Oracle: frame_request_present.hpp:84 (the swap failure is platform_failure with
// egl_swap_buffers). A stall past the watchdog budget is a red case (see stall_watchdog).
bool case_e6() {
    adapter_path path(wl_fake::fake_config{.frames = wl_fake::frame_policy::answer_done,
                                           .shm = true,
                                           .xdg = true,
                                           .release_buffers = false});
    if (!path.open_all()) {
        return false;
    }
    bool bounded = true;
    const bool allowed = run_watched_swaps(path, false, bounded);
    (void)path.display().roundtrip();
    const wl_fake::fake_counts counts = path.fake().counts();
    report_counts(counts);
    std::printf("liberacoes_enviadas=%zu limitadas_pelo_teto=%d desfechos_permitidos=%d\n",
                counts.buffer_release_sent, bounded ? 1 : 0, allowed ? 1 : 0);
    return bounded && allowed && counts.buffer_release_sent == 0;
}

// e6_controle - the same twenty swaps with buffer releases on. It must be green, 20 of 20 inside
// the ceiling: the difference from E6 is the missing release, not the swap itself.
// e6_controle - twenty swaps with buffer releases on (R3 §1.1, pair "e6_controle"). Both targets:
// 20 of 20 presented inside the ceiling. Falso half: the fake sent at least one release.
bool case_e6_controle() {
    adapter_path path(wl_fake::fake_config{.frames = wl_fake::frame_policy::answer_done,
                                           .shm = true,
                                           .xdg = true,
                                           .release_buffers = true},
                      g_target);
    if (!path.open_all()) {
        return false;
    }
    bool bounded = true;
    const bool all_presented = run_watched_swaps(path, true, bounded);
    if (g_target == target_kind::kwin) {
        std::printf("controle_20_de_20=%d limitadas_pelo_teto=%d\n", all_presented ? 1 : 0,
                    bounded ? 1 : 0);
        return bounded && all_presented;
    }
    (void)path.display().roundtrip();
    const wl_fake::fake_counts counts = path.fake().counts();
    report_counts(counts);
    std::printf("controle_20_de_20=%d limitadas_pelo_teto=%d\n", all_presented ? 1 : 0,
                bounded ? 1 : 0);
    return bounded && all_presented && counts.buffer_release_sent >= 1;
}

// E7 - the fake answers a commit with wl_display.error on the surface, the connection left open.
// Oracle: connection_failure.hpp:60 (a dead connection reports EPROTO and the rejected interface),
// and the swap never reports presented once the error arrived. The value eglSwapBuffers returns on
// the dead connection is printed, not asserted (F4).
bool case_e7() {
    adapter_path path(wl_fake::fake_config{.frames = wl_fake::frame_policy::answer_done,
                                           .shm = true,
                                           .xdg = true,
                                           .release_buffers = true,
                                           .on_commit = wl_fake::commit_policy::error_keep_open});
    if (!path.open_all()) {
        return false;
    }
    const auto first = path.present();
    const auto second = first.has_error() ? first : path.present();
    const EGLBoolean raw = eglSwapBuffers(eglGetCurrentDisplay(), eglGetCurrentSurface(EGL_DRAW));
    (void)path.display().roundtrip();
    const wl_fake::fake_counts counts = path.fake().counts();
    report_counts(counts);
    std::printf("eglSwapBuffers sobre a conexão morta=%u\n", static_cast<unsigned>(raw));
    if (!second.has_error()) {
        return false;
    }
    return second.err().os_error_code() == EPROTO &&
           second.err().rejected_value() == "wl_surface" && counts.error_sent >= 1;
}

// Promise (include/glintfx/platform/gl/context.hpp:255-266): once the connection has failed, the
// call returns platform_failure and keeps returning it, with the same code(), rejected_value() and
// os_error_code(). For a protocol error the rejected interface is wl_surface, and the os code is
// EPROTO (src/platform/wayland/connection_failure.cpp:25).
bool refused_as_platform_failure(const gltfx_rslt<gltfx_present_outcome> &outcome) {
    return outcome.has_error() && outcome.err().code() == gltfx_err_code::platform_failure &&
           outcome.err().os_error_code() == EPROTO &&
           outcome.err().rejected_value() == "wl_surface";
}

// The second refusal is the same refusal as the first (the promise's "keeps returning it").
bool same_refusal(const gltfx_rslt<gltfx_present_outcome> &first,
                  const gltfx_rslt<gltfx_present_outcome> &second) {
    return second.has_error() && first.has_error() && second.err().code() == first.err().code() &&
           second.err().os_error_code() == first.err().os_error_code() &&
           second.err().rejected_value() == first.err().rejected_value();
}

// E7 pair, same provocation on both targets (R3 §1.1, "e7_par"): after the first presented swap,
// wl_surface_set_buffer_scale(surface, 0), a flush and a roundtrip barrier, which must return -1.
// Then up to two swaps. Oracle (connection_failure.hpp:60): the first call after the barrier
// returns platform_failure with os_error_code EPROTO and rejected_value "wl_surface"; nothing is
// presented after the barrier; every call inside the ceiling. The raw eglSwapBuffers value is
// printed. Falso half: the fake counted the protocol error it sent (error_sent >= 1).
bool case_e7_par() {
    adapter_path path(wl_fake::fake_config{.frames = wl_fake::frame_policy::answer_done,
                                           .shm = true,
                                           .xdg = true,
                                           .release_buffers = true},
                      g_target);
    if (!path.open_all()) {
        return false;
    }
    if (!presented_ok(path.present())) {
        return false;
    }
    wl_surface_set_buffer_scale(path.window().surface(), 0);
    (void)wl_display_flush(path.display().native_display());
    const int barrier = wl_display_roundtrip(path.display().native_display());
    std::printf("barreira_roundtrip=%d\n", barrier);
    bool any_presented = false;
    bool in_ceiling = true;
    // Observes one call after the barrier: its outcome, its ceiling and whether it presented.
    const auto observe = [&](int index) {
        const steady::time_point start = steady::now();
        const auto outcome = path.present();
        const long long took = elapsed_ms(start);
        in_ceiling = in_ceiling && took <= k_swap_ceiling_ms;
        any_presented = any_presented || presented_ok(outcome);
        std::printf("depois_da_barreira=%d ms=%lld desfecho=%s\n", index, took,
                    outcome_label(outcome));
        return outcome;
    };
    // Both calls are asserted: the first one is the one the barrier must make fail (§1.1).
    const auto first_error = observe(0);
    const auto second_error = observe(1);
    if (g_target == target_kind::kwin) {
        return barrier == -1 && refused_as_platform_failure(first_error) &&
               same_refusal(first_error, second_error) && !any_presented && in_ceiling;
    }
    (void)path.display().roundtrip();
    const wl_fake::fake_counts counts = path.fake().counts();
    report_counts(counts);
    return barrier == -1 && refused_as_platform_failure(first_error) &&
           same_refusal(first_error, second_error) && !any_presented && in_ceiling &&
           counts.error_sent >= 1;
}

// Prints one swap's outcome: the value, or the error's rejected value and os code.

constexpr long long k_close_wait_ms = 2000;

// E8 - the fake closes the socket right after it reads the commit that carries the buffer. Oracle,
// in three steps, from context.hpp:255-262 ("once the connection this context uses has failed ...
// this call returns platform_failure and keeps returning it"), which promises the calls AFTER the
// failure, not the call during which the compositor closes:
// 1. the first swap ends inside the ceiling; its outcome is printed, not asserted;
// 2. the case waits, with a limit, for the fake to record the closed connection, without a
//    roundtrip (the connection is dead);
// 3. the second swap and the three after it are platform_failure, each inside the ceiling, with an
//    empty rejected_value, an os_error_code that is neither 0 nor EPROTO, and the same
//    os_error_code and rejected_value in all four.
// Red control (declared, run once): with the fake not closing, the second swap is presented and
// step 3 fails.
bool case_e8() {
    adapter_path path(wl_fake::fake_config{.frames = wl_fake::frame_policy::answer_done,
                                           .shm = true,
                                           .xdg = true,
                                           .release_buffers = true,
                                           .on_commit = wl_fake::commit_policy::close_connection});
    if (!path.open_all()) {
        return false;
    }
    const steady::time_point first_start = steady::now();
    const auto first = path.present();
    const bool first_in_ceiling = elapsed_ms(first_start) <= k_swap_ceiling_ms;
    print_outcome("primeira", 0, first);
    // Step 1 (D-WP1-0183 §5.2): inside the ceiling, and presented or platform_failure.
    const bool first_ok =
        first_in_ceiling &&
        (presented_ok(first) ||
         (first.has_error() && first.err().code() == gltfx_err_code::platform_failure));
    std::printf("primeira_no_teto=%d primeira_ok=%d\n", first_in_ceiling ? 1 : 0, first_ok ? 1 : 0);
    const steady::time_point wait_start = steady::now();
    bool closed = path.fake().counts().connection_closed;
    while (!closed && elapsed_ms(wait_start) <= k_close_wait_ms) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        closed = path.fake().counts().connection_closed;
    }
    std::printf("fechamento_visto=%d espera_ms=%lld\n", closed ? 1 : 0, elapsed_ms(wait_start));
    bool bounded = true;
    bool each_failed = true;
    bool same = true;
    bool have_first = false;
    std::int64_t first_os = 0;
    std::string first_rejected;
    for (int k = 0; k < 4; ++k) {
        const steady::time_point start = steady::now();
        const auto outcome = path.present();
        bounded = bounded && elapsed_ms(start) <= k_swap_ceiling_ms;
        print_outcome("seguinte", k + 1, outcome);
        if (!outcome.has_error()) {
            each_failed = false;
            continue;
        }
        const std::string rejected(outcome.err().rejected_value());
        const std::int64_t os = outcome.err().os_error_code();
        // Step 3 (D-WP1-0183 §5.2): the category is platform_failure, not only "an error".
        each_failed = each_failed && rejected.empty() && os != 0 && os != EPROTO &&
                      outcome.err().code() == gltfx_err_code::platform_failure;
        if (!have_first) {
            have_first = true;
            first_os = os;
            first_rejected = rejected;
        } else {
            same = same && os == first_os && rejected == first_rejected;
        }
    }
    const wl_fake::fake_counts counts = path.fake().counts();
    report_counts(counts);
    std::printf("falhas_depois_do_fechamento=%d iguais=%d limitadas_pelo_teto=%d\n",
                each_failed ? 1 : 0, same ? 1 : 0, bounded ? 1 : 0);
    return first_ok && closed && bounded && each_failed && same;
}

// E9 - a frame callback is pending and a buffer is not released when the adapter closes. The close
// ends inside the ceiling. Oracle: the ceiling of this case. Control (declared): the pending
// callback is read from the fake before the close, so the case really closes with one in flight.
bool case_e9() {
    adapter_path path(wl_fake::fake_config{
        .frames = wl_fake::frame_policy::hold, .shm = true, .xdg = true, .release_buffers = false});
    if (!path.open_all()) {
        return false;
    }
    (void)path.present(); // skipped_hidden: the callback stays pending at the fake
    (void)path.display()
        .roundtrip(); // the fake must read the frame and the commit before the count
    const wl_fake::fake_counts before = path.fake().counts();
    const bool pending_ok = before.frame >= 1 && before.held_at_last_frame >= 1 &&
                            before.commit_with_buffer >= 1 && before.buffer_release_sent == 0;
    const steady::time_point start = steady::now();
    path.egl().close();
    const long long took = elapsed_ms(start);
    report_counts(before);
    std::printf("close_ms=%lld pendentes_no_falso=%zu\n", took, before.held_at_last_frame);
    return pending_ok && took <= k_swap_ceiling_ms;
}

// E10 - after the first presentation the fake sends a configure of 320 x 240. The next presentation
// acks the new serial before the commit, and its buffer is 320 x 240. Oracle: xdg-shell.xml
// (configure and ack), and the size the case asks for.
// The first commit that carried the 320 x 240 buffer, or nullptr when no such commit happened.
const wl_fake::commit_record *
first_resized_commit(const std::vector<wl_fake::commit_record> &commits) {
    for (const wl_fake::commit_record &record : commits) {
        if (record.width == 320 && record.height == 240) {
            return &record;
        }
    }
    return nullptr;
}

void print_commit_records(const std::vector<wl_fake::commit_record> &commits) {
    for (std::size_t i = 0; i < commits.size(); ++i) {
        std::printf("commit_com_buffer=%zu tamanho=%dx%d ack_confirmado=%u configure_vigente=%u\n",
                    i, commits[i].width, commits[i].height, commits[i].acked_serial,
                    commits[i].configure_serial);
    }
}

bool case_e10() {
    adapter_path path(wl_fake::fake_config{.frames = wl_fake::frame_policy::answer_done,
                                           .shm = true,
                                           .xdg = true,
                                           .release_buffers = true,
                                           .resize_after_commits = 1});
    if (!path.open_all()) {
        return false;
    }
    const bool first = presented_ok(path.present());
    (void)path.display().roundtrip(); // D-WP1-0194: the sync point the case was missing
    const bool second = presented_ok(path.present());
    (void)path.display().roundtrip();
    const wl_fake::fake_counts counts = path.fake().counts();
    report_counts(counts);
    // Anchor: the FIRST commit that carries the 320 x 240 buffer must have acked the serial of the
    // configure that resized it, before the commit (xdg-shell.xml, ack_configure).
    const wl_fake::commit_record *anchor = first_resized_commit(counts.buffer_commits);
    const bool anchored = anchor != nullptr && anchor->acked_serial == anchor->configure_serial;
    // Third presentation, printed only: it measures how many commits late the ack lands.
    (void)path.present();
    (void)path.display().roundtrip();
    const wl_fake::fake_counts later = path.fake().counts();
    print_commit_records(later.buffer_commits);
    if (first && second && anchored && counts.unknown.empty()) {
        return true;
    }
    // Declared gap: the rest passes (two presentations, a 320 x 240 buffer, the configure's ack
    // present on some commit, no unknown request) and only the anchor fails. Any other failure
    // is 1.
    bool ack_seen = false;
    if (anchor != nullptr) {
        for (const wl_fake::commit_record &record : later.buffer_commits) {
            ack_seen = ack_seen || record.acked_serial == anchor->configure_serial;
        }
    }
    if (first && second && anchor != nullptr && ack_seen && counts.unknown.empty()) {
        declared_gap_seen = true;
    }
    return false;
}

// ------------------------------------------------------------- dispatch ---

// ---------------------------------------------- WL-SINGLE-FRAME-CALLBACK (D-WP1-0197) ---
// quadro_unico_par: with the window minimized, the product never leaves more than one frame
// callback pending at the compositor. Oracle sources: F1, F2, F3 of ordem-quadro-unico.md and Q8 of
// pesquisa-wl-real-ports.txt (QTBUG-81504, sway #4506). The trace is the WAYLAND_DEBUG=client
// stream of this very connection, read in order: a `-> wl_surface#S.frame(new id wl_callback#C)`
// opens C, a `wl_callback#C.done(` (an event, no arrow) closes it (wayland.xml: wl_callback has no
// destroy request).

// Redirects the stderr descriptor (where libwayland writes WAYLAND_DEBUG) to a file; restored once.
class stderr_to_file {
  public:
    explicit stderr_to_file(const std::string &path) {
        (void)std::fflush(stderr);
        saved_ = ::dup(2);
        const int fd = ::open(path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
        if (saved_ < 0 || fd < 0) {
            if (fd >= 0) {
                ::close(fd);
            }
            return;
        }
        ok_ = ::dup2(fd, 2) >= 0;
        ::close(fd);
    }
    stderr_to_file(const stderr_to_file &) = delete;
    stderr_to_file &operator=(const stderr_to_file &) = delete;
    ~stderr_to_file() { restore(); }
    [[nodiscard]] bool ok() const noexcept { return ok_; }
    void restore() noexcept {
        if (saved_ >= 0) {
            (void)std::fflush(stderr);
            (void)::dup2(saved_, 2);
            ::close(saved_);
            saved_ = -1;
        }
    }

  private:
    int saved_ = -1;
    bool ok_ = false;
};

struct frame_trace {
    std::size_t lines = 0;
    std::size_t frame_requests = 0;
    std::size_t peak_pending = 0;
    std::size_t pending_at_end = 0;
};

// The number that follows `tag` in `line`, or 0 when the tag is absent.
std::uint32_t id_after(const std::string &line, std::string_view tag) {
    const std::size_t at = line.find(tag);
    if (at == std::string::npos) {
        return 0;
    }
    std::uint32_t value = 0;
    const char *begin = line.data() + at + tag.size();
    const char *end = line.data() + line.size();
    const auto parsed = std::from_chars(begin, end, value);
    return parsed.ec == std::errc{} ? value : 0;
}

// Follows the window surface's frame callbacks through the trace, in order.
bool read_frame_trace(const std::string &path, frame_trace &out) {
    std::ifstream in(path);
    if (!in) {
        return false;
    }
    std::uint32_t surface = 0;
    std::vector<std::uint32_t> pending;
    std::string line;
    while (std::getline(in, line)) {
        ++out.lines;
        if (line.find("-> wl_compositor#") != std::string::npos &&
            line.find(".create_surface(new id wl_surface#") != std::string::npos) {
            surface = id_after(line, "new id wl_surface#");
        }
        if (surface != 0 && line.find("-> wl_surface#" + std::to_string(surface) + ".frame(") !=
                                std::string::npos) {
            ++out.frame_requests;
            pending.push_back(id_after(line, "new id wl_callback#"));
            out.peak_pending = std::max(out.peak_pending, pending.size());
        }
        // Incoming events are written without the "->" arrow of requests (I1, measured in V1).
        if (line.find("-> ") == std::string::npos &&
            line.find("wl_callback#") != std::string::npos &&
            line.find(".done(") != std::string::npos) {
            const std::uint32_t id = id_after(line, "wl_callback#");
            const auto at = std::find(pending.begin(), pending.end(), id);
            if (at != pending.end()) {
                pending.erase(at);
            }
        }
    }
    out.pending_at_end = pending.size();
    return true;
}

bool case_quadro_unico_par() {
    // The trace lives in a folder private to this case (inside the container's /tmp).
    char folder[] = "/tmp/quadro-unico-XXXXXX";
    if (::mkdtemp(folder) == nullptr) {
        return false;
    }
    const std::string trace_path = std::string(folder) + "/fio.trace";
    ::setenv("WAYLAND_DEBUG", "client", 1); // read by libwayland when the display connects
    stderr_to_file trace(trace_path);
    if (!trace.ok()) {
        return false;
    }
    adapter_path path(wl_fake::fake_config{.frames = wl_fake::frame_policy::answer_done,
                                           .shm = true,
                                           .xdg = true,
                                           .release_buffers = true,
                                           .hold_on_minimize = true},
                      g_target);
    if (!path.open_all()) {
        return false;
    }
    const auto first = path.present();
    print_outcome("primeira", 0, first);
    if (!presented_ok(first)) {
        return false;
    }
    xdg_toplevel_set_minimized(path.window().toplevel());
    (void)path.display().roundtrip();
    bool each_within_ceiling = true;
    bool each_without_error = true;
    bool held_for_a_while = false; // C2: a skipped_hidden that took 90 ms or more
    for (int i = 0; i < 10; ++i) {
        const steady::time_point start = steady::now();
        const auto outcome = path.present();
        const long long took = elapsed_ms(start);
        each_within_ceiling = each_within_ceiling && took <= k_swap_ceiling_ms;
        each_without_error = each_without_error && !outcome.has_error();
        held_for_a_while = held_for_a_while || (skipped_hidden(outcome) && took >= 90);
        std::printf("chamada=%d ms=%lld desfecho=%s\n", i, took, outcome_label(outcome));
    }
    (void)path.display().roundtrip();
    const bool fake_counts_read = g_target == target_kind::falso;
    wl_fake::fake_counts counts{};
    if (fake_counts_read) {
        counts = path.fake().counts(); // held_now is read before any release (F3)
    }
    trace.restore();
    std::printf("suspenso=%d\n",
                path.window().state().state(glintfx::platform::window_state_bit::suspended) ? 1
                                                                                            : 0);
    frame_trace seen{};
    if (!read_frame_trace(trace_path, seen)) {
        return false;
    }
    // I3: the queue of each request, as the reader saw it (the trace is removed with the
    // container).
    if (std::FILE *file = std::fopen(trace_path.c_str(), "r"); file != nullptr) {
        std::array<char, 1024> buffer{};
        while (std::fgets(buffer.data(), static_cast<int>(buffer.size()), file) != nullptr) {
            const std::string_view text(buffer.data());
            if (text.find("wl_callback#") != std::string_view::npos ||
                text.find(".frame(") != std::string_view::npos) {
                std::printf("fio: %s", buffer.data());
            }
        }
        (void)std::fclose(file);
    }
    // C4 (GL-40, the floor): the trace has lines, and at least one frame request was counted.
    const bool floor_ok = seen.lines >= 1 && seen.frame_requests >= 1;
    // C1: the peak of pending frame callbacks over the whole case is at most one.
    const bool single = seen.peak_pending <= 1;
    // C2 (control): the retention happened: a skipped_hidden of 90 ms or more, and one left
    // pending.
    const bool retained = held_for_a_while && seen.pending_at_end == 1;
    // C3: every call inside the ceiling, none with an error.
    const bool calls_ok = each_within_ceiling && each_without_error;
    bool falso_ok = true;
    if (fake_counts_read) {
        // F1: the fake's own peak. F2: the trace counts the same requests the server saw. F3: one
        // held.
        falso_ok =
            counts.held_max <= 1 && seen.frame_requests == counts.frame && counts.held_now == 1;
        std::printf("held_max=%zu frame_no_falso=%zu held_now=%zu\n", counts.held_max, counts.frame,
                    counts.held_now);
    }
    const bool ok = floor_ok && single && retained && calls_ok && falso_ok;
    std::printf("caso=quadro_unico_par alvo=%s pedidos_de_quadro=%zu pico_pendente=%zu "
                "pendente_no_fim=%zu linhas_do_traco=%zu resultado=%s\n",
                g_target == target_kind::falso ? "falso" : "kwin", seen.frame_requests,
                seen.peak_pending, seen.pending_at_end, seen.lines, ok ? "ok" : "falha");
    return ok;
}

struct case_entry {
    const char *name;
    bool (*run)();
};

// medir_minimizado - the R3 order's step 0 (§3), a measurement and not a case: on the real KWin it
// presents once, minimizes the toplevel, and times ten swaps. It prints the raw numbers; the branch
// (i), (ii) or (iii) is read from them. Nothing here decides a branch.

bool case_medir_minimizado() {
    adapter_path path(wl_fake::fake_config{}, target_kind::kwin);
    if (!path.open_all()) {
        return false;
    }
    const auto first = path.present();
    print_outcome("primeira", 0, first);
    if (!presented_ok(first)) {
        return false;
    }
    xdg_toplevel_set_minimized(path.window().toplevel());
    (void)path.display().roundtrip();
    int presented = 0;
    int skipped = 0;
    int failed = 0;
    for (int i = 0; i < 10; ++i) {
        const steady::time_point start = steady::now();
        const auto outcome = path.present();
        const long long took = elapsed_ms(start);
        std::printf("chamada=%d ms=%lld desfecho=%s\n", i, took, outcome_label(outcome));
        presented += presented_ok(outcome) ? 1 : 0;
        skipped += skipped_hidden(outcome) ? 1 : 0;
        failed += outcome.has_error() ? 1 : 0;
    }
    std::printf("suspenso=%d\n",
                path.window().state().state(glintfx::platform::window_state_bit::suspended) ? 1
                                                                                            : 0);
    std::printf("chamadas=10 presented=%d skipped_hidden=%d falhas=%d\n", presented, skipped,
                failed);
    return true;
}

constexpr case_entry k_cases[] = {
    {"medir_minimizado", &case_medir_minimizado},
    {"e1", &case_e1},
    {"e2", &case_e2},
    {"e3", &case_e3},
    {"e4", &case_e4},
    {"e5", &case_e5},
    {"e6", &case_e6},
    {"e6_controle", &case_e6_controle},
    {"e7", &case_e7},
    {"e7_par", &case_e7_par},
    {"quadro_unico_par", &case_quadro_unico_par},
    {"e8", &case_e8},
    {"e9", &case_e9},
    {"e10", &case_e10},
};

void print_list() {
    for (const case_entry &entry : k_cases) {
        std::printf("%s\n", entry.name);
    }
}

const case_entry *find_case(std::string_view name) {
    for (const case_entry &entry : k_cases) {
        if (name == entry.name) {
            return &entry;
        }
    }
    return nullptr;
}

} // namespace

// Seam (D-WP1-0183 §5.1): this executable defines eglSwapBuffers, and the library's direct calls
// bind here first. It marks the window and forwards the call untouched; the original comes from
// eglGetProcAddress. A null or self pointer cannot forward, so the case stops at once.
extern "C" EGLBoolean EGLAPIENTRY eglSwapBuffers(EGLDisplay dpy, EGLSurface surface) {
    using swap_fn = EGLBoolean(EGLAPIENTRY *)(EGLDisplay, EGLSurface);
    static const swap_fn real = reinterpret_cast<swap_fn>(eglGetProcAddress("eglSwapBuffers"));
    if (real == nullptr || real == &eglSwapBuffers) {
        std::printf("interposicao_impossivel chamada=%d\n", swap_index.load());
        (void)std::fflush(stdout);
        std::_Exit(1);
    }
    swap_inside.store(1);
    const EGLBoolean result = real(dpy, surface);
    swap_inside.store(0);
    return result;
}

// The cases that have a KWin side (R3 order §1.1). Others asked with --alvo kwin are refused
// with 2. The measurement is KWin-only; with --alvo falso it is refused the same way.
// R3 §1 pairs: the cases with "_par" run on both targets with the same code. Branch (ii) of §3
// (KWin keeps the presented frames suspended, see medir_minimizado) keeps e5 and e9 falso-only.
static bool case_allowed(std::string_view name, target_kind target) {
    if (name == "medir_minimizado") {
        return target == target_kind::kwin;
    }
    if (target == target_kind::falso) {
        return true;
    }
    return name == "e2" || name == "e3" || name == "e6_controle" || name == "e7_par" ||
           name == "quadro_unico_par";
}

int main(int argc, char *const *argv) {
    int arg_index = 1;
    if (argc == 4 && std::string_view(argv[1]) == "--alvo") {
        const std::string_view alvo = argv[2];
        if (alvo == "kwin") {
            g_target = target_kind::kwin;
        } else if (alvo == "falso") {
            g_target = target_kind::falso;
        } else {
            (void)std::fprintf(stderr, "wl_real_ports_egl_fixture: alvo desconhecido\n");
            return k_unknown_case;
        }
        arg_index = 3;
    } else if (argc != 2) {
        (void)std::fprintf(stderr,
                           "uso: wl_real_ports_egl_fixture [--alvo falso|kwin] <caso> | --list\n");
        return k_unknown_case;
    }
    const std::string_view arg = argv[arg_index];
    if (arg == "--list") {
        print_list();
        return 0;
    }
    const case_entry *entry = find_case(arg);
    if (entry == nullptr) {
        (void)std::fprintf(stderr, "wl_real_ports_egl_fixture: caso desconhecido: %s\n",
                           argv[arg_index]);
        return k_unknown_case;
    }
    if (const int refusal = guard_environment(); refusal != 0) {
        return refusal;
    }
    if (!case_allowed(arg, g_target)) {
        std::printf("caso=%s alvo=%s nao_pareado\n", entry->name,
                    g_target == target_kind::falso ? "falso" : "kwin");
        return k_unknown_case;
    }
    if (g_target == target_kind::kwin && !probe_kwin_socket()) {
        return k_refused;
    }
    ::alarm(k_case_alarm_s);
    const bool ok = entry->run();
    if (g_refused) {
        return k_refused;
    }
    if (!ok && declared_gap_seen) {
        std::printf("caso=%s alvo=%s resultado=lacuna\n", entry->name,
                    g_target == target_kind::falso ? "falso" : "kwin");
        return k_declared_gap;
    }
    report_case(entry->name, ok);
    return ok ? 0 : 1;
}
