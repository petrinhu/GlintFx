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

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <span>
#include <string>
#include <string_view>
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

#include "platform/wayland/display_adapter.hpp"
#include "platform/wayland/egl_context_adapter.hpp"
#include "platform/wayland/egl_present_wire.hpp"
#include "platform/wayland/shell_adapter.hpp"
#include "platform/wayland/window_adapter.hpp"
#include "wayland_fake/fake_compositor.hpp"

namespace {

using glintfx::gltfx_err;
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
    std::printf("caso=%.*s resultado=%s\n", static_cast<int>(name.size()), name.data(),
                ok ? "ok" : "falha");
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
        std::fprintf(stderr,
                     "wl_real_ports_egl_fixture: recusa: sem /.dockerenv (fora do contêiner)\n");
        return k_refused;
    }
    if (dri_present()) {
        std::fprintf(stderr, "wl_real_ports_egl_fixture: recusa: /dev/dri presente\n");
        return k_refused;
    }
    if (runtime_path_open()) {
        std::fprintf(stderr, "wl_real_ports_egl_fixture: recusa: descritor sob /run/user/\n");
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

bool case_e1() {
    wl_fake::fake_config config{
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
class adapter_path {
  public:
    explicit adapter_path(wl_fake::fake_config config) {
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

    [[nodiscard]] wl_fake::fake_compositor &fake() noexcept { return *fake_; }
    [[nodiscard]] wayland_display_adapter &display() noexcept { return display_; }
    [[nodiscard]] wayland_egl_context_adapter &egl() noexcept { return egl_; }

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
bool case_e2() {
    wl_fake::fake_config config{.frames = wl_fake::frame_policy::answer_done,
                                .shm = true,
                                .xdg = true,
                                .release_buffers = true};
    adapter_path path(config);
    if (!path.open_all()) {
        return false;
    }
    gl_calls gl;
    if (!load_gl_calls(gl) || !renderer_is_llvmpipe(gl)) {
        return false;
    }
    gl.clear_color(0.2F, 0.4F, 0.6F, 1.0F);
    gl.clear(k_gl_color_buffer_bit);
    const auto presented = path.present();
    (void)path.display().roundtrip(); // the commit is parsed before the sync is answered
    const wl_fake::fake_counts counts = path.fake().counts();
    report_counts(counts);
    const gltfx_gpu_info gpu = path.egl().gpu();
    std::printf("gpu kind=%d name=%.*s\n", static_cast<int>(gpu.kind),
                static_cast<int>(gpu.name.size()), gpu.name.data());
    const std::ptrdiff_t ack = first_index(counts.requests, "xdg_surface.ack_configure");
    const std::ptrdiff_t frame = first_index(counts.requests, "wl_surface.frame");
    const std::ptrdiff_t commit = last_index(counts.requests, "wl_surface.commit");
    std::printf("ordem: ack=%td frame=%td commit=%td\n", ack, frame, commit);
    return !presented.has_error() && presented.value() == gltfx_present_outcome::presented &&
           ack >= 0 && frame > ack && commit > frame && counts.frame == 1 &&
           counts.commit_with_buffer == 1 && counts.ack_configure == 1 &&
           counts.last_ack_serial == counts.last_configure_serial && counts.unknown.empty() &&
           gpu.kind == gltfx_gpu_kind::software;
}

// ------------------------------------------------------------- dispatch ---

struct case_entry {
    const char *name;
    bool (*run)();
};

constexpr case_entry k_cases[] = {
    {"e1", &case_e1},
    {"e2", &case_e2},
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

int main(int argc, char **argv) {
    if (argc != 2) {
        std::fprintf(stderr, "uso: wl_real_ports_egl_fixture <caso> | --list\n");
        return k_unknown_case;
    }
    const std::string_view arg = argv[1];
    if (arg == "--list") {
        print_list();
        return 0;
    }
    const case_entry *entry = find_case(arg);
    if (entry == nullptr) {
        std::fprintf(stderr, "wl_real_ports_egl_fixture: caso desconhecido: %s\n", argv[1]);
        return k_unknown_case;
    }
    if (const int refusal = guard_environment(); refusal != 0) {
        return refusal;
    }
    ::alarm(k_case_alarm_s);
    const bool ok = entry->run();
    report_case(entry->name, ok);
    return ok ? 0 : 1;
}
