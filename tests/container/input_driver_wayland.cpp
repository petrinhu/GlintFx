// SPDX-License-Identifier: AGPL-3.0-or-later
// tests/container/input_driver_wayland.cpp - the Linux side of input_driver, through the fake-input
// injector (fake_input_injector) and the guard that refuses anything outside the test container.
// It runs only inside the container; the injector is connected once per run.

#include <cstdint>
#include <cstdio>
#include <memory>
#include <string_view>
#include <vector>

#include "harness/check.hpp"

#include "../parity/input_driver.hpp"
#include "fake_input_injector.hpp"
#include "injection_guard.hpp"

namespace {

// evdev codes of the keys the common cases use (linux/input-event-codes.h).
constexpr std::uint32_t k_key_a = 30;
constexpr std::uint32_t k_key_d = 32;
constexpr std::uint32_t k_key_s = 31;
constexpr std::uint32_t k_key_w = 17;
constexpr std::uint32_t k_key_lshift = 42;
constexpr std::uint32_t k_key_rshift = 54;
constexpr std::uint32_t k_key_escape = 1;
constexpr std::uint32_t k_key_leftalt = 56;     // KEY_LEFTALT
constexpr std::uint32_t k_key_f4 = 62;          // KEY_F4
constexpr std::uint32_t k_button_left = 0x110;  // BTN_LEFT
constexpr std::uint32_t k_button_right = 0x111; // BTN_RIGHT

// The evdev code of a physical key. Returns false for a key outside the table.
bool evdev_of(glintfx::gltfx_physical_key key, std::uint32_t &code) {
    using enum glintfx::gltfx_physical_key;
    switch (key) {
    case letter_a:
        code = k_key_a;
        return true;
    case letter_d:
        code = k_key_d;
        return true;
    case letter_s:
        code = k_key_s;
        return true;
    case letter_w:
        code = k_key_w;
        return true;
    case left_shift:
        code = k_key_lshift;
        return true;
    case right_shift:
        code = k_key_rshift;
        return true;
    case escape_key:
        code = k_key_escape;
        return true;
    case left_alt:
        code = k_key_leftalt;
        return true;
    case f4:
        code = k_key_f4;
        return true;
    default:
        return false;
    }
}

// The one answer about where move_to takes its coordinates. OPEN POINT: screen or window
// coordinates, measured by the todo-sync2 roteiro b. Until then it is the centre of the output, and
// only this function changes when the answer arrives.
void newest_center(const glintfx::container::fake_input_injector &injector, double &x, double &y) {
    x = injector.width() / 2.0;
    y = injector.height() / 2.0;
}

class wayland_input_driver final : public glintfx::parity::input_driver {
  public:
    explicit wayland_input_driver(glintfx::container::fake_input_injector &injector) noexcept
        : m_injector(injector) {}

    // The compositor gives the keyboard to the newest window; the cases never click to change it.
    void newest_window_is(std::string_view title) override { static_cast<void>(title); }

    void key(glintfx::gltfx_physical_key key, bool down) override {
        std::uint32_t code = 0;
        const bool known = evdev_of(key, code);
        GLINTFX_CHECK(known); // a key outside the table fails here: the common case cannot see it
        if (!known) {
            return;
        }
        m_injector.key(code, down);
        if (down) {
            m_held_keys.push_back(code);
        } else {
            erase(m_held_keys, code);
        }
    }

    // The press and the release as one pair, in one round trip: the case of a short tap.
    void tap(glintfx::gltfx_physical_key key) override {
        std::uint32_t code = 0;
        const bool known = evdev_of(key, code);
        GLINTFX_CHECK(known);
        if (!known) {
            return;
        }
        m_injector.tap(code);
    }

    void move_to_newest_center() override {
        double x = 0.0;
        double y = 0.0;
        newest_center(m_injector, x, y);
        m_x = x;
        m_y = y;
        m_injector.move_to(m_x, m_y);
    }

    void move_by(int x, int y) override {
        m_x += x;
        m_y += y;
        m_injector.move_to(m_x, m_y);
    }

    void button(glintfx::gltfx_mouse_button button, bool down) override {
        const std::uint32_t code =
            button == glintfx::gltfx_mouse_button::right ? k_button_right : k_button_left;
        m_injector.button(code, down);
        if (down) {
            m_held_buttons.push_back(code);
        } else {
            erase(m_held_buttons, code);
        }
    }

    void release_all() override {
        for (const std::uint32_t code : m_held_keys) {
            m_injector.key(code, false);
        }
        for (const std::uint32_t code : m_held_buttons) {
            m_injector.button(code, false);
        }
        m_held_keys.clear();
        m_held_buttons.clear();
    }

  private:
    // Removes the first copy of `code`: a release that was sent is no longer held.
    static void erase(std::vector<std::uint32_t> &held, std::uint32_t code) {
        for (auto it = held.begin(); it != held.end(); ++it) {
            if (*it == code) {
                held.erase(it);
                return;
            }
        }
    }

    glintfx::container::fake_input_injector &m_injector;
    double m_x = 0.0;
    double m_y = 0.0;
    std::vector<std::uint32_t> m_held_keys;
    std::vector<std::uint32_t> m_held_buttons;
};

} // namespace

// Connects the injector once per run, after the guard accepts the container. A refusal returns
// nullptr every time, with the refusal printed, and the case fails on it.
std::unique_ptr<glintfx::parity::input_driver> glintfx::parity::make_platform_driver() {
    static glintfx::container::fake_input_injector injector;
    static bool connected = false;
    static bool refused = false;
    if (refused) {
        return nullptr;
    }
    if (!connected) {
        std::string refusal;
        if (!glintfx::container::test_container_facts_ok(refusal) || !injector.connect()) {
            (void)std::fprintf(stderr, "wayland driver: refused: %s\n", refusal.c_str());
            refused = true;
            return nullptr;
        }
        connected = true;
    }
    return std::make_unique<wayland_input_driver>(injector);
}
