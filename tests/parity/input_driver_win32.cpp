// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/parity/input_driver_win32.cpp - the Windows driver of input_driver.hpp, over SendInput. It
// finds the newest window by its title, asks for the foreground, and waits for WM_SETFOCUS before
// the test injects anything (order section 3, rules 2 and 6). Keys are identified by scan code
// (rule 1); the pointer is placed inside the window before any click (rule 3). release_all() and
// the destructor let go of every key and button this driver still holds (rule 4).
//
// A failure of the driver is recorded by GLINTFX_CHECK, so the case fails; the driver never
// skips a step quietly. Runs only on the Windows CI (RUN_SERIAL, rules 5 and 7).

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "harness/check.hpp"

#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/input/physical_key.hpp>

#include "input_driver.hpp"
#include "win32_sendinput_common.hpp"

namespace glintfx::parity {

namespace {

namespace win = win32_input;

// The physical key as the system sees it: its scan code and the extended bit. Every key of the
// common cases has a scan code, so the virtual key is never sent. A key outside this table is
// refused, never sent as something else.
struct key_mapping {
    gltfx_physical_key key{};
    WORD scan;
    bool extended{};
};

constexpr key_mapping k_mappings[] = {
    {gltfx_physical_key::letter_a, 0x1E, false},     {gltfx_physical_key::letter_b, 0x30, false},
    {gltfx_physical_key::letter_d, 0x20, false},     {gltfx_physical_key::letter_s, 0x1F, false},
    {gltfx_physical_key::letter_w, 0x11, false},     {gltfx_physical_key::space_key, 0x39, false},
    {gltfx_physical_key::enter_key, 0x1C, false},    {gltfx_physical_key::keypad_enter, 0x1C, true},
    {gltfx_physical_key::left_control, 0x1D, false}, {gltfx_physical_key::left_shift, 0x2A, false},
    {gltfx_physical_key::right_shift, 0x36, false},  {gltfx_physical_key::arrow_left, 0x4B, true},
    {gltfx_physical_key::arrow_right, 0x4D, true},   {gltfx_physical_key::arrow_up, 0x48, true},
    {gltfx_physical_key::arrow_down, 0x50, true},
};

const key_mapping *find_mapping(gltfx_physical_key key) noexcept {
    for (const key_mapping &mapping : k_mappings) {
        if (mapping.key == key) {
            return &mapping;
        }
    }
    return nullptr;
}

// Returns the flags and data of one button event, or false when the button has no mouse event.
bool button_event(gltfx_mouse_button button, bool down, DWORD &flags, DWORD &data) noexcept {
    data = 0;
    switch (button) {
    case gltfx_mouse_button::left:
        flags = down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
        return true;
    case gltfx_mouse_button::right:
        flags = down ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP;
        return true;
    case gltfx_mouse_button::middle:
        flags = down ? MOUSEEVENTF_MIDDLEDOWN : MOUSEEVENTF_MIDDLEUP;
        return true;
    case gltfx_mouse_button::side_1:
        flags = down ? MOUSEEVENTF_XDOWN : MOUSEEVENTF_XUP;
        data = XBUTTON1;
        return true;
    case gltfx_mouse_button::side_2:
        flags = down ? MOUSEEVENTF_XDOWN : MOUSEEVENTF_XUP;
        data = XBUTTON2;
        return true;
    case gltfx_mouse_button::none:
        break;
    }
    return false;
}

std::wstring to_wide(std::string_view text) {
    std::wstring wide;
    wide.reserve(text.size());
    for (const char c : text) {
        wide.push_back(static_cast<wchar_t>(static_cast<unsigned char>(c)));
    }
    return wide;
}

class win32_input_driver final : public input_driver {
  public:
    win32_input_driver() = default;
    ~win32_input_driver() override { release_all(); }

    void newest_window_is(std::string_view title) override {
        const std::wstring wide = to_wide(title);
        m_window = ::FindWindowW(nullptr, wide.c_str());
        GLINTFX_CHECK(m_window != nullptr);
        if (m_window == nullptr) {
            return;
        }
        // The window is shown by the code under test, never here: a hidden window fails the case.
        const bool visible = ::IsWindowVisible(m_window) != FALSE;
        if (!visible) {
            static_cast<void>(std::fputs(
                "input_driver_win32: the newest window is not visible (IsWindowVisible is false); "
                "the driver does not show it, so the case fails\n",
                stderr));
        }
        GLINTFX_CHECK(visible);
        if (!visible) {
            return;
        }
        // Topmost without activation: another window of the runner must not stay over it.
        static_cast<void>(::SetWindowPos(m_window, HWND_TOPMOST, 0, 0, 0, 0,
                                         SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE));
        ::SetForegroundWindow(m_window);
        const bool focused = win::wait_until(
            [this] { return ::GetFocus() == m_window; },
            "input_driver_win32: the focus did not reach the newest window within 5 s "
            "(SetForegroundWindow was refused or WM_SETFOCUS never came)");
        GLINTFX_CHECK(focused);
    }

    void key(gltfx_physical_key key, bool down) override {
        const key_mapping *mapping = find_mapping(key);
        GLINTFX_CHECK(mapping != nullptr);
        if (mapping == nullptr) {
            return;
        }
        const bool sent = win::send_key(mapping->scan, mapping->extended, !down);
        GLINTFX_CHECK(sent);
        if (down) {
            m_held_keys.push_back(*mapping);
        } else {
            forget_key(*mapping);
        }
    }

    // The press and the release in one SendInput call: the system queues both at once. The key is
    // not held afterwards, so nothing is recorded for release_all().
    void tap(gltfx_physical_key key) override {
        const key_mapping *mapping = find_mapping(key);
        GLINTFX_CHECK(mapping != nullptr);
        if (mapping == nullptr) {
            return;
        }
        const bool sent = win::send_key_tap(mapping->scan, mapping->extended);
        GLINTFX_CHECK(sent);
    }

    void move_to_newest_center() override {
        GLINTFX_CHECK(m_window != nullptr);
        if (m_window == nullptr) {
            return;
        }
        RECT client{};
        GLINTFX_CHECK(::GetClientRect(m_window, &client) != FALSE);
        m_x = (client.right - client.left) / 2;
        m_y = (client.bottom - client.top) / 2;
        GLINTFX_CHECK(win::place_pointer(m_window, m_x, m_y));
        check_pointer_at(m_x, m_y);
    }

    // The pointer goes to the sum of the steps, in the window's client pixels, and the system's
    // answer is read back. A relative SendInput move would pass through the pointer acceleration
    // of the system, so the step would not be the step asked for.
    void move_by(int x, int y) override {
        GLINTFX_CHECK(m_window != nullptr);
        if (m_window == nullptr) {
            return;
        }
        m_x += x;
        m_y += y;
        GLINTFX_CHECK(win::place_pointer(m_window, m_x, m_y));
        check_pointer_at(m_x, m_y);
    }

    void button(gltfx_mouse_button button, bool down) override {
        DWORD flags = 0;
        DWORD data = 0;
        const bool known = button_event(button, down, flags, data);
        GLINTFX_CHECK(known);
        if (!known) {
            return;
        }
        GLINTFX_CHECK(win::send_mouse(flags, data));
        if (down) {
            m_held_buttons.push_back(button);
        } else {
            forget_button(button);
        }
    }

    void release_all() override {
        while (!m_held_keys.empty()) {
            const key_mapping mapping = m_held_keys.back();
            m_held_keys.pop_back();
            static_cast<void>(win::send_key(mapping.scan, mapping.extended, true));
        }
        while (!m_held_buttons.empty()) {
            const gltfx_mouse_button button = m_held_buttons.back();
            m_held_buttons.pop_back();
            DWORD flags = 0;
            DWORD data = 0;
            if (button_event(button, false, flags, data)) {
                static_cast<void>(win::send_mouse(flags, data));
            }
        }
        win::pump_messages();
    }

  private:
    // Reads the pointer back until it is where SetCursorPos asked, pumping the queue between the
    // reads, up to the 5 s deadline. The first read right after SetCursorPos can still return the
    // position of the previous placement (commit 4ec22015 in win32_mouse_sendinput_test.cpp saw the
    // same stale read and waits it out the same way). The comparison stays exact. Then, for a point
    // INSIDE the client area, it waits, by event, until the window under the pointer is the newest
    // one (another window of the runner may stay over it). A drag that leaves the window on purpose
    // is never under this window, so only the read-back holds for it.
    void check_pointer_at(LONG x, LONG y) {
        POINT wanted{x, y};
        POINT actual{};
        const bool mapped = ::ClientToScreen(m_window, &wanted) != FALSE;
        const std::size_t moves_before = win::g_mouse_move_count;
        const ULONGLONG started = ::GetTickCount64();
        std::size_t reads = 0;
        POINT first_read{};
        bool have_first = false;
        ULONGLONG first_tick = 0;
        const bool there =
            mapped && win::wait_until(
                          [&] {
                              const bool read = ::GetCursorPos(&actual) != FALSE;
                              ++reads;
                              if (read && !have_first) {
                                  first_read = actual;
                                  first_tick = ::GetTickCount64();
                                  have_first = true;
                              }
                              return read && actual.x == wanted.x && actual.y == wanted.y;
                          },
                          "input_driver_win32: GetCursorPos did not return the point "
                          "SetCursorPos asked for within 5 s");
        if (!there) {
            RECT clip{};
            const bool clipped = ::GetClipCursor(&clip) != FALSE;
            std::fprintf(stderr,
                         "input_driver_win32: the pointer is at (%ld,%ld) on the screen and was "
                         "asked for (%ld,%ld); the case fails\n",
                         static_cast<long>(actual.x), static_cast<long>(actual.y),
                         static_cast<long>(wanted.x), static_cast<long>(wanted.y));
            std::fprintf(stderr,
                         "input_driver_win32: trace: first read (%ld,%ld) at %llu ms, last read "
                         "(%ld,%ld) at %llu ms, %zu reads, %zu WM_MOUSEMOVE taken from the queue "
                         "in this check; ClipCursor %s (%ld,%ld)-(%ld,%ld)\n",
                         static_cast<long>(first_read.x), static_cast<long>(first_read.y),
                         static_cast<unsigned long long>(have_first ? first_tick - started : 0),
                         static_cast<long>(actual.x), static_cast<long>(actual.y),
                         static_cast<unsigned long long>(::GetTickCount64() - started), reads,
                         win::g_mouse_move_count - moves_before, clipped ? "read" : "unavailable",
                         static_cast<long>(clip.left), static_cast<long>(clip.top),
                         static_cast<long>(clip.right), static_cast<long>(clip.bottom));
        }
        GLINTFX_CHECK(there);
        if (!there) {
            return;
        }
        RECT client{};
        GLINTFX_CHECK(::GetClientRect(m_window, &client) != FALSE);
        const bool inside_client =
            x >= 0 && y >= 0 && x < client.right - client.left && y < client.bottom - client.top;
        if (!inside_client) {
            return;
        }
        const bool on_top = win::wait_until(
            [&] { return ::WindowFromPoint(actual) == m_window; },
            "input_driver_win32: the window under the pointer is not the newest window within "
            "5 s (another window stays over it); the case fails");
        GLINTFX_CHECK(on_top);
    }

    void forget_key(const key_mapping &mapping) {
        for (std::size_t i = 0; i < m_held_keys.size(); ++i) {
            if (m_held_keys[i].key == mapping.key) {
                m_held_keys.erase(m_held_keys.begin() + static_cast<std::ptrdiff_t>(i));
                return;
            }
        }
    }

    void forget_button(gltfx_mouse_button button) {
        for (std::size_t i = 0; i < m_held_buttons.size(); ++i) {
            if (m_held_buttons[i] == button) {
                m_held_buttons.erase(m_held_buttons.begin() + static_cast<std::ptrdiff_t>(i));
                return;
            }
        }
    }

    HWND m_window = nullptr;
    LONG m_x = 0;
    LONG m_y = 0;
    std::vector<key_mapping> m_held_keys;
    std::vector<gltfx_mouse_button> m_held_buttons;
};

} // namespace

std::unique_ptr<input_driver> make_platform_driver() {
    // No interactive desktop (a service session, a locked console): the system cannot take input.
    if (::GetSystemMetrics(SM_CXSCREEN) == 0) {
        return nullptr;
    }
    return std::make_unique<win32_input_driver>();
}

} // namespace glintfx::parity
