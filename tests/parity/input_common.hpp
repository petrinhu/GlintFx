// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/parity/input_common.hpp - the helpers every common input case shares: a window opened
// through the public API, a loop step that presents when the tick asks, a wait with a deadline that
// fails, a per-step counter, and a guard that lets go of every key and button on every exit path.
//
// Every wait ends on an event with a deadline (never a fixed sleep). A missed deadline, or a step
// that returns an error, FAILS the case with the reason written; nothing is skipped silently.
#pragma once

#include <chrono>
#include <cstdio>
#include <memory>
#include <string_view>
#include <utility>

#include "harness/check.hpp"

#include <glintfx/platform/gl/context.hpp>
#include <glintfx/platform/input/input.hpp>
#include <glintfx/platform/input/physical_key.hpp>
#include <glintfx/platform/loop/loop.hpp>
#include <glintfx/platform/window/display.hpp>
#include <glintfx/platform/window/window.hpp>

#include "input_driver.hpp"

namespace glintfx::parity {

inline constexpr std::chrono::seconds k_deadline{5};

// Writes why a case failed, then fails it. The error code and the OS code say where.
inline void report_error(std::string_view what, const gltfx_err &err) {
    const std::string_view rejected = err.rejected_value();
    std::fprintf(stderr, "input_parity: %.*s failed: code %d, os error %lld, rejected `%.*s`\n",
                 static_cast<int>(what.size()), what.data(), static_cast<int>(err.code()),
                 static_cast<long long>(err.os_error_code()), static_cast<int>(rejected.size()),
                 rejected.data());
    GLINTFX_CHECK(false);
}

// PRESENT-EMPTY-FRAME (D-W8-55/56, platform/gl/context.hpp item 2): a present() that reaches the
// driver with nothing drawn since the previous presentation may be refused, so every frame this
// helper presents is preceded by a clear. The same draw tests/parity/loop_parity_test.cpp makes
// before each of its presents. The clear is resolved through proc_address, as that file does; a
// null pointer fails the case with its name, never a silent skip. Returns false when it failed.
//
// The context is made current first, every time. Each window opens its own EGL context, and EGL
// binds the surface of the context that is current: a case that opened a second window and never
// made the first one current again would clear the new context and then fail the swap of the old
// one (code 7, "present failed"). The tests/parity/input_* cases never call make_current
// themselves.
inline constexpr unsigned int k_gl_color_buffer_bit = 0x00004000;

inline bool draw_clear_frame(gltfx_gl_context &context) {
    auto current = context.make_current();
    if (current.has_error()) {
        report_error("make_current", current.err());
        return false;
    }
    using clear_color_fn = void (*)(float, float, float, float);
    using clear_fn = void (*)(unsigned int);
    auto *clear_color = reinterpret_cast<clear_color_fn>(context.proc_address("glClearColor"));
    auto *clear = reinterpret_cast<clear_fn>(context.proc_address("glClear"));
    if (clear_color == nullptr || clear == nullptr) {
        std::fprintf(stderr, "input_parity: proc_address falhou - glClearColor=%d glClear=%d\n",
                     clear_color != nullptr ? 1 : 0, clear != nullptr ? 1 : 0);
        GLINTFX_CHECK(false);
        return false;
    }
    clear_color(0.1F, 0.2F, 0.3F, 1.0F);
    clear(k_gl_color_buffer_bit);
    return true;
}

// Steps the loop until `done` holds. `after_each` runs after every step, for counting what that
// step closed. A step that errors fails the case; a tick that asks for a frame clears it and
// presents it.
template <class Done, class AfterEach>
bool step_until(gltfx_loop &loop, gltfx_gl_context &context, Done &&done, AfterEach &&after_each) {
    const auto stop = std::chrono::steady_clock::now() + k_deadline;
    while (std::chrono::steady_clock::now() < stop) {
        auto tick = loop.step();
        if (tick.has_error()) {
            report_error("loop step", tick.err());
            return false;
        }
        if (tick.value().should_render) {
            if (!draw_clear_frame(context)) {
                return false;
            }
            auto presented = context.swap_buffers();
            if (presented.has_error()) {
                report_error("present", presented.err());
                return false;
            }
        }
        after_each();
        if (done()) {
            return true;
        }
    }
    return false;
}

template <class Done> bool step_until(gltfx_loop &loop, gltfx_gl_context &context, Done &&done) {
    return step_until(loop, context, std::forward<Done>(done), [] {});
}

// One display per case: every window of a case shares it, so the rules that hold between windows of
// one display (I1, the input of each window) are the ones tested. Null when opening fails.
inline std::unique_ptr<gltfx_display> open_display_for_case() {
    auto display = gltfx_display::open();
    if (display.has_error()) {
        report_error("display", display.err());
        return nullptr;
    }
    return std::make_unique<gltfx_display>(std::move(display.value()));
}

// Opens a window of this title on `display`, with its GL context and its loop. The first frame must
// come: steps repeat until one presentation has worked, within the deadline. Then the driver is
// named the window, and the body waits for the focus before it runs as body(loop, context, input).
// `after_each(input)` counts what each step of this window closed, from the first step on.
template <class Body, class AfterEach>
bool in_a_window(input_driver &driver, gltfx_display &display, std::string_view title, Body &&body,
                 AfterEach &&after_each) {
    auto window = gltfx_window::open(
        display, gltfx_window_desc{.title = title,
                                   .application_id = "org.glintfx.tests.parity",
                                   .logical_size = {.width = 640, .height = 480}});
    if (window.has_error()) {
        report_error("window", window.err());
        return false;
    }
    auto context = gltfx_gl_context::open(window.value(), gltfx_gl_context_desc{});
    if (context.has_error()) {
        report_error("context", context.err());
        return false;
    }
    auto loop = gltfx_loop::open(display, window.value(), context.value());
    if (loop.has_error()) {
        report_error("loop", loop.err());
        return false;
    }
    const gltfx_input &input = window.value().input();
    auto count = [&] { after_each(input); };
    // The first frame must come: one tick that asks for a frame is presented, and the wait repeats
    // until a presentation has worked, within the deadline.
    const auto stop = std::chrono::steady_clock::now() + k_deadline;
    bool presented = false;
    while (!presented && std::chrono::steady_clock::now() < stop) {
        auto tick = loop.value().step();
        if (tick.has_error()) {
            report_error("first frame", tick.err());
            return false;
        }
        if (tick.value().should_render) {
            presented =
                draw_clear_frame(context.value()) && !context.value().swap_buffers().has_error();
        }
        count();
    }
    if (!presented) {
        GLINTFX_CHECK(false); // the first frame never came: the window cannot take the input
        return false;
    }
    driver.newest_window_is(title);
    if (!step_until(loop.value(), context.value(), [&] { return input.has_focus(); }, count)) {
        GLINTFX_CHECK(false); // the window never took the keyboard: the case cannot send a key
        return false;
    }
    std::forward<Body>(body)(loop.value(), context.value(), input);
    return true;
}

template <class Body>
bool in_a_window(input_driver &driver, gltfx_display &display, std::string_view title,
                 Body &&body) {
    return in_a_window(driver, display, title, std::forward<Body>(body),
                       [](const gltfx_input &) {});
}

// The driver of this case. A null driver (the guard refused the container) fails the case here.
inline std::unique_ptr<input_driver> driver_for_case() {
    auto driver = make_platform_driver();
    GLINTFX_CHECK(driver != nullptr);
    return driver;
}

// Lets go of every key and button the driver still holds, on every exit path of a case.
class driver_release {
  public:
    explicit driver_release(input_driver &driver) noexcept : m_driver(driver) {}
    driver_release(const driver_release &) = delete;
    driver_release &operator=(const driver_release &) = delete;
    ~driver_release() { m_driver.release_all(); }

  private:
    input_driver &m_driver;
};

} // namespace glintfx::parity
