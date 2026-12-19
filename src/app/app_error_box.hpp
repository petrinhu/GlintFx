// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string_view>

// app/app_error_box.hpp - APP-MAIN 2, criterion 17 (os-app-main-2.md, section 4.3): the decision of
// whether gltfx_run_main asks for the error box, and with which text. A pure function of four
// facts; the box and the system queries live in the platform layer and reach this file through a
// port.
//
// Table of the decision (Windows; Linux never asks, there is no box there, and GODS_LAWS.md GL-07
// forbids a dialog program):
//
//   system  | console | stderr     | show_error_box | asks
//   Windows | none    | not redir. | yes            | yes
//   Windows | alone   | console    | yes            | yes
//   Windows | shared  | console    | yes            | no
//   Windows | any     | redirected | any            | no
//   Windows | any     | any        | no             | no
//   Linux   | any     | any        | any            | no
//
// BLIND SPOT, declared: under `cmd /c` the console looks shared, and it closes anyway when the
// program exits (Raymond Chen, gl44-revisao-ordens.md, section 4), so the box is not asked for and
// the message is lost with the window. The decision cannot see that case.

namespace glintfx::app {

enum class host_system : std::uint8_t { windows, other };

// The console state, as the platform layer reads it: `none` when the process has no console,
// `alone` when this process is the only one attached to it, `shared` when another process is too
// or when the query itself failed (the decision then does not ask for a box by guess).
enum class console_state : std::uint8_t { none, alone, shared };

// Where the stderr of the process goes: `console` for a terminal, `redirected` for a file or a
// pipe, `none` for an invalid or null handle.
enum class stderr_target : std::uint8_t { console, redirected, none };

struct error_box_facts {
    host_system system;
    console_state console;
    stderr_target stderr_where;
    bool show_error_box;
};

// True when the box must be asked for. Pure: no system call, no allocation.
[[nodiscard]] bool wants_error_box(const error_box_facts &facts) noexcept;

// The text sink: a function that receives the text and a context pointer. The real sink is the
// Windows message box; tests pass a fake that records the text.
using error_box_text_sink = void (*)(void *context, std::string_view text) noexcept;

// Calls `show` with `line` (byte for byte) when wants_error_box(facts) is true; otherwise it does
// nothing and never calls `show`.
void show_error_box_if_wanted(const error_box_facts &facts, std::string_view line,
                              error_box_text_sink show, void *context) noexcept;

} // namespace glintfx::app
