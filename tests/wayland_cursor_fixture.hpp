// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <atomic>
#include <filesystem>
#include <future>
#include <memory>
#include <string>
#include <thread>

#include "wayland_fake/fake_compositor.hpp"

// tests/wayland_cursor_fixture.hpp - WL-POINTER atoms 10 and 11 (ordem-wl-entrada.md
// section 2.2): the fake compositor behind the library's own default connection. The
// runtime directory is a private one this process creates, its socket is the only one
// listening there, and it is served by the fake, so the live session is never reached
// (GODS_LAWS.md GL-09). The fake is created by a serving thread and read after the first
// round trip; counts() waits for that creation.

namespace glintfx_test {

class fake_session {
  public:
    explicit fake_session(const wl_fake::fake_config &config);
    ~fake_session();

    fake_session(const fake_session &) = delete;
    fake_session &operator=(const fake_session &) = delete;
    fake_session(fake_session &&) = delete;
    fake_session &operator=(fake_session &&) = delete;

    // False when the private socket or its directory could not be made.
    [[nodiscard]] bool ready() const noexcept { return m_ready; }

    // What the fake has seen so far. Waits until the serving thread has built the fake.
    [[nodiscard]] wl_fake::fake_counts counts();

    // Sends the pointer's enter with this serial. Waits until the fake exists.
    void send_pointer_enter(std::uint32_t serial);

  private:
    void serve(wl_fake::fake_config config);

    std::filesystem::path m_dir;
    int m_listen_fd = -1;
    bool m_ready = false;
    std::atomic<bool> m_stop{false};
    std::promise<void> m_built;
    std::future<void> m_built_future;
    std::unique_ptr<wl_fake::fake_compositor> m_fake;
    std::thread m_thread;
    bool m_had_runtime = false;
    std::string m_saved_runtime;
    bool m_had_display = false;
    std::string m_saved_display;
};

} // namespace glintfx_test
