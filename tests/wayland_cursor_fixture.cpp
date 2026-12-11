// SPDX-License-Identifier: AGPL-3.0-or-later
#include "wayland_cursor_fixture.hpp"

#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <string>

// wayland_cursor_fixture.cpp - see the header. The socket path has to stay under the
// 108-byte limit of sun_path, which is why the directory lives under /var/tmp and not under
// the project's build folder.

namespace glintfx_test {

namespace {

constexpr const char *k_socket_name = "wayland-test";
constexpr int k_accept_poll_ms = 20;
constexpr int k_accept_ceiling_ms = 10000;

bool make_listener(const std::filesystem::path &socket_path, int &out_fd) {
    const int fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) {
        return false;
    }
    sockaddr_un address{};
    address.sun_family = AF_UNIX;
    const std::string path = socket_path.string();
    if (path.size() >= sizeof(address.sun_path)) {
        ::close(fd);
        return false;
    }
    std::memcpy(address.sun_path, path.c_str(), path.size() + 1);
    if (::bind(fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) != 0 ||
        ::listen(fd, 1) != 0) {
        ::close(fd);
        return false;
    }
    out_fd = fd;
    return true;
}

// Returns the accepted fd, or -1 when the stop flag rose or the ceiling passed first.
int accept_once(int listen_fd, const std::atomic<bool> &stop) {
    for (int waited = 0; waited < k_accept_ceiling_ms && !stop.load(); waited += k_accept_poll_ms) {
        pollfd entry{listen_fd, POLLIN, 0};
        // NOLINTNEXTLINE(bugprone-signed-bitwise) reason: poll(2) revents is short, POLLIN int
        if (::poll(&entry, 1, k_accept_poll_ms) > 0 && (entry.revents & POLLIN) != 0) {
            return ::accept4(listen_fd, nullptr, nullptr, SOCK_CLOEXEC);
        }
    }
    return -1;
}

} // namespace

fake_session::fake_session(const wl_fake::fake_config &config) {
    m_built_future = m_built.get_future();
    const char *runtime = std::getenv("XDG_RUNTIME_DIR");
    const char *display = std::getenv("WAYLAND_DISPLAY");
    m_had_runtime = runtime != nullptr;
    m_saved_runtime = m_had_runtime ? runtime : "";
    m_had_display = display != nullptr;
    m_saved_display = m_had_display ? display : "";

    std::string pattern = "/var/tmp/glintfx-cur-XXXXXX";
    if (::mkdtemp(pattern.data()) == nullptr) {
        m_built.set_value(); // nothing will be served; counts() must not wait
        return;
    }
    m_dir = pattern;
    if (!make_listener(m_dir / k_socket_name, m_listen_fd)) {
        m_built.set_value();
        return;
    }
    ::setenv("XDG_RUNTIME_DIR", m_dir.c_str(), 1);
    ::setenv("WAYLAND_DISPLAY", k_socket_name, 1);
    m_ready = true;
    m_thread = std::thread([this, config] { serve(config); });
}

void fake_session::serve(wl_fake::fake_config config) {
    const int client = accept_once(m_listen_fd, m_stop);
    if (client >= 0) {
        m_fake = std::make_unique<wl_fake::fake_compositor>(client, config);
    }
    m_built.set_value();
}

wl_fake::fake_counts fake_session::counts() {
    m_built_future.wait();
    return m_fake ? m_fake->counts() : wl_fake::fake_counts{};
}

void fake_session::send_pointer_enter(std::uint32_t serial) {
    m_built_future.wait();
    if (m_fake) {
        m_fake->send_pointer_enter(serial);
    }
}

fake_session::~fake_session() {
    m_stop.store(true);
    if (m_thread.joinable()) {
        m_thread.join();
    }
    m_fake.reset();
    if (m_listen_fd >= 0) {
        ::close(m_listen_fd);
    }
    if (!m_dir.empty()) {
        std::filesystem::remove_all(m_dir);
    }
    if (m_had_runtime) {
        ::setenv("XDG_RUNTIME_DIR", m_saved_runtime.c_str(), 1);
    } else {
        ::unsetenv("XDG_RUNTIME_DIR");
    }
    if (m_had_display) {
        ::setenv("WAYLAND_DISPLAY", m_saved_display.c_str(), 1);
    } else {
        ::unsetenv("WAYLAND_DISPLAY");
    }
}

} // namespace glintfx_test
