// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

// tests/container/fake_input_injector.hpp - WL-KEYBOARD section 4 (ordem-wl-entrada.md):
// sends keyboard, pointer and wheel events to the nested KWin inside the test container,
// through org_kde_kwin_fake_input. It is a piece compiled into each test, on a second
// connection to the compositor. It never opens /dev/uinput and never reads the host's
// runtime directory: connect() refuses everywhere except the container (injection_guard.hpp).
// Every call ends with a round trip, so the compositor has processed it when it returns.

struct wl_display;
struct wl_output;
struct org_kde_kwin_fake_input;

namespace glintfx::container {

// The container facts, read in one place: the runtime directory, the socket name, the ready
// marker and the absence of an inherited WAYLAND_SOCKET. Every test that injects input calls it
// FIRST in main(), before it opens a display or a window: outside the container it refuses and
// nothing is opened. connect() calls the same function. refusal gets the reason when it is false.
[[nodiscard]] bool test_container_facts_ok(std::string &refusal);

class fake_input_injector {
  public:
    fake_input_injector() noexcept = default;
    ~fake_input_injector();

    // Pinned: the registry listener keeps this object's address.
    fake_input_injector(const fake_input_injector &) = delete;
    fake_input_injector &operator=(const fake_input_injector &) = delete;
    fake_input_injector(fake_input_injector &&) = delete;
    fake_input_injector &operator=(fake_input_injector &&) = delete;

    // False when the environment is not the test container, when the socket cannot be
    // opened, or when the compositor offers no fake-input protocol or no output.
    // refusal() says which one, and nothing is sent in any of those cases.
    [[nodiscard]] bool connect();

    void key(std::uint32_t code, bool down);
    // A press and its release, sent back to back in one round trip: the compositor hands both to
    // the client before the client's next dispatch, so one step can close with the pair in its
    // events.
    void tap(std::uint32_t code);
    void move_to(double x, double y);
    void button(std::uint32_t code, bool down);
    void wheel(std::uint32_t axis, double value);
    void disconnect();

    [[nodiscard]] int width() const noexcept { return m_width; }
    [[nodiscard]] int height() const noexcept { return m_height; }
    [[nodiscard]] std::string_view refusal() const noexcept { return m_refusal; }

  private:
    [[nodiscard]] bool open_display(std::string_view socket_name);
    [[nodiscard]] bool bind_globals();
    void round_trip() noexcept;

    wl_display *m_display = nullptr;
    org_kde_kwin_fake_input *m_fake = nullptr;
    wl_output *m_output = nullptr;
    int m_width = 0;
    int m_height = 0;
    bool m_mode_seen = false;
    std::uint32_t m_fake_version = 0; // the version the compositor advertised
    std::string m_refusal;

    friend struct injector_listeners;
};

} // namespace glintfx::container
