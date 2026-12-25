// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>

#include "app/app_error_box.hpp"
#include "app/app_failure_report.hpp"
#include "core/argument_list.hpp"
#include "glintfx/app/run_main.hpp"

// app/app_run_main.hpp - APP-MAIN 2, steps 4 and 9a-9d (os-app-main-2.md, section 4.3): the body of
// gltfx_run_main, over ports so that a test can drive it with fakes and never open a window.
//
// PORTS (compile-time, GL-19): read_arguments(argc, argv), read_system_arguments(),
// write_stderr(text), show_box(text), run_engine(setup). Optional, found by requires:
// box_facts(show) and failed_step(). The real ports are in app_run_main.cpp; the tests pass fakes
// that have neither optional member. read_system_arguments() is required, not optional, so a fake
// that forgets it fails to compile instead of passing silently.

namespace glintfx::app {

namespace detail_main {

// The line and its newline go to the port in one write (DC-2): on Windows a process with no console
// attaches to the parent's console once per write. Fixed buffer, no heap (GL-22).
template <class Ports> void write_line(Ports &ports, std::string_view line) noexcept {
    std::array<char, failure_report::capacity + 1> text{};
    const std::size_t length = std::min(line.size(), failure_report::capacity);
    std::copy_n(line.begin(), length, text.begin());
    text[length] = '\n';
    ports.write_stderr(std::string_view(text.data(), length + 1));
}

template <class Ports> void show_box_sink(void *context, std::string_view text) noexcept {
    static_cast<Ports *>(context)->show_box(text);
}

template <class Ports> error_box_facts box_facts_of(Ports &ports, bool show) noexcept {
    if constexpr (requires(Ports &p) { p.box_facts(show); }) {
        return ports.box_facts(show);
    } else {
        return error_box_facts{host_system::other, console_state::none, stderr_target::none, show};
    }
}

template <class Ports> std::string_view step_of(const Ports &ports) noexcept {
    if constexpr (requires(const Ports &p) { p.failed_step(); }) {
        return ports.failed_step();
    } else {
        return "run";
    }
}

// The arguments the program gets: the argv it was given, or, when that is nullptr, the ones the
// system gave the process (argc is ignored then). One decision, in one place.
template <class Ports>
gltfx_rslt<core::argument_list> arguments_of(Ports &ports, int argc,
                                             const char *const *argv) noexcept {
    if (argv == nullptr) {
        return ports.read_system_arguments();
    }
    return ports.read_arguments(argc, argv);
}

// One failure: the stderr line, then the box when the decision asks for it. Returns exit code 1.
template <class Ports>
int fail_run(Ports &ports, std::string_view step, const gltfx_err &err, bool show) noexcept {
    const failure_report report = report_failure(step, err);
    // The facts are read before the write (DC-2): on Windows the write may attach to the parent's
    // console, and facts read after it would not describe the process as the system started it.
    const error_box_facts facts = box_facts_of(ports, show);
    write_line(ports, report.line());
    show_error_box_if_wanted(facts, report.line(), &show_box_sink<Ports>, &ports);
    return report.exit_code;
}

} // namespace detail_main

template <class Ports>
int run_main_with(Ports &ports, int argc, const char *const *argv,
                  gltfx_app_setup (*make_app)(gltfx_command_line) noexcept) noexcept {
    if (make_app == nullptr) {
        return detail_main::fail_run(ports, "callbacks",
                                     gltfx_err(gltfx_err_code::invalid_argument), true);
    }
    auto args = detail_main::arguments_of(ports, argc, argv);
    if (args.has_error()) {
        return detail_main::fail_run(ports, "arguments", args.err(), true);
    }
    const gltfx_app_setup setup = make_app(args.value().views());
    if (!setup.run) {
        if (setup.callbacks.destroy_context != nullptr) {
            setup.callbacks.destroy_context(setup.callbacks.context);
        }
        return setup.exit_code;
    }
    const gltfx_rslt<int> result = ports.run_engine(setup);
    if (result.has_error()) {
        return detail_main::fail_run(ports, detail_main::step_of(ports), result.err(),
                                     setup.show_error_box);
    }
    return result.value();
}

} // namespace glintfx::app
