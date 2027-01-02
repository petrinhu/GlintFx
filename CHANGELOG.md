# Changelog

All notable changes to glintfx are documented in this file.

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), adapted to glintfx's own four-component version scheme (`vMAJOR.MINOR.PATCH.TWEAK`, not three-component Semantic Versioning). See the "Versioning and compatibility" section of [`README.md`](README.md) for what each component means, and [`PACKAGING.md`](PACKAGING.md) for how that maps onto the CMake package and pkg-config version.

**glintfx is pre-1.0.** There is no ABI or file-format compatibility guarantee across a `MAJOR` bump, and the public surface can still change between any two commits; see "Versioning and compatibility" in `README.md`.

## [Unreleased]

### Changed

- **The public headers no longer cite internal codes of the project.** Law, decision and backlog codes left the comments and the `static_assert` messages of `include/`, and the sentences now say the rule. No declaration, layout or behavior changes.

## [0.19.2.0] - 2027-01-02

This release is a correction, so the third number goes up, and `SOVERSION` stays 0. No public signature changes. `find_package(glintfx 0.19)` finds this release.

### Fixed

- **Windows: the system graphics library is asked from the Windows system directory only.** This concerns `dxcore.dll`, which the framework loads at run time when it lists the graphics adapters. No public signature changes, and a system without the library still answers `unsupported`.

## [0.19.1.0] - 2027-01-02

This release is a correction, so the third number goes up, and `SOVERSION` stays 0. No public signature changes. `find_package(glintfx 0.19)` finds this release.

### Fixed

- **Closing a window, or having one refused, no longer stops the drawing in the other windows of the same program.** With more than one window open, destroying the `gltfx_gl_context` of one window, or a `gltfx_gl_context::open()` that was refused, left the other windows with nothing drawn, on Linux and on Windows. The other windows now keep drawing. No signature changes.

## [0.19.0.0] - 2027-01-01

This release is a `MINOR` bump while the project is pre-1.0, and `SOVERSION` stays 0. It adds the rounded and turned clips (`push_clip_shape()`) and the reading of the whole standard input, and it changes the GL state that `gltfx_renderer_2d` leaves behind (see "Changed"). `find_package(glintfx 0.19)` finds this release, and the installed CMake package refuses `find_package(glintfx 0.18)` against it (`SameMinorVersion`), so a consumer asks for `0.19`.

### Added

- **The whole standard input can be read in binary** (`include/glintfx/platform/io/stdin_bytes.hpp`, experimental): `glintfx::io::gltfx_read_stdin_bytes(max_bytes)` returns every byte up to the end of the input, unchanged on Linux and Windows. The default ceiling is 512 MiB. An input over the ceiling returns `limit_exceeded`, a terminal is refused at once with `invalid_argument`, a refusal of memory returns `out_of_memory`, and a failed read or a missing standard input returns `io_failure`. No failure returns part of the input, and the bytes already read by a failed call are lost. Bytes already buffered by `std::cin` or stdio are not returned.
- **Rounded and turned clips: `push_clip_shape()` on `gltfx_renderer_2d`** (`include/glintfx/draw2d/renderer_2d.hpp`), with the types of `include/glintfx/draw2d/clip_shape.hpp`: `gltfx_clip_shape` (rectangle in screen pixels, four corners, turn, edge), `gltfx_clip_corners`, `gltfx_clip_radius` and `gltfx_clip_edge` (`smooth`, the default, or `hard`). It nests with `push_clip_rect()`, is undone by the same `pop_clip()`, and shares the ceiling of 64. A shape with a NaN, an infinity or a negative width, height or radius, a corner radius above 65536 pixels (after the CSS scaling, the same on every screen), or a turned shape with a position or a size above 2^21 pixels is refused and counted as `invalid_value`; a shape that leaves the surface is not refused. The comment on the function gives the full rules and the two limits of the smooth edge.

### Changed

- **What `gltfx_renderer_2d` does to GL state.** `open()` also makes a uniform buffer and two drawing programs, and leaves the generic `GL_UNIFORM_BUFFER` binding with no buffer. A `flush()` or `finish_frame()` whose pieces used a clip shape also leaves binding point 0 of `GL_UNIFORM_BUFFER`, and the generic binding, with no buffer: bind yours again if your own programs use them.

### Fixed

- **Windows: `os_error_code()` of a failed file read is now the Windows code.** `gltfx_load_file_bytes()` returned a C runtime `errno` value in place of `GetLastError()` (a path above 32,767 characters came back as `5`, not `206`). The error code (`io_failure`, `not_found`, `invalid_argument`) does not change.
- **Windows: an ordinary file whose name looks like a legacy device name, such as `COM1.txt` or `NUL.txt`, gets the `\\?\` prefix like any other file.** Since `0.17.0.0`, `gltfx_load_file_bytes()` kept the caller's spelling for every path whose file name looked like `CON`, `NUL`, `COMn`, `LPTn` and the like, with or without an extension, so a long path to such a file never got the `\\?\` prefix. The loader no longer keeps its own list of these names: Windows decides what is a device when the loader asks it for the full path before the open. A name that Windows resolves to a device keeps the caller's spelling, as before. A name that Windows leaves in its folder is an ordinary file and gets the prefix like any other drive or UNC path. No signature changes.

## [0.18.0.0] - 2026-12-26

This release is a `MINOR` bump while the project is pre-1.0, and `SOVERSION` stays 0. It completes the random draws of `core/rng.hpp`, and it moves five internal headers, which breaks code that included one of them by name (see "Changed"). `find_package(glintfx 0.18)` finds this release, and the installed CMake package refuses `find_package(glintfx 0.17)` against it (`SameMinorVersion`), so a consumer asks for `0.18`.

### Changed

- **Five internal headers of the generators moved under `impl/`**: `mul_hi64.hpp`, `unit_from_bits.hpp`, `little_endian.hpp`, `xoshiro_state.hpp` and `mode.hpp` are now in `include/glintfx/core/rng/impl/`. **Code that includes one of them by name stops compiling.** They are internal pieces; include `<glintfx/core/rng.hpp>`, or the header of the subject, instead. No name, signature or value changes.

### Added

- **Every distribution of `core/rng.hpp` now exists for both `gltfx_pcg32` and `gltfx_xoshiro256ss`**, and three new draws join them: an integer between two values (`gltfx_rng_i32_between`, `gltfx_rng_i64_between`), where both ends can come out by default and `gltfx_rng_bounds` excludes the lower end, the upper end or both; an in-place shuffle of any random-access list (`gltfx_rng_shuffle`); and an index chosen by integer or float weights (`gltfx_rng_weighted_index`), where an empty list draws from 00 to 99 with equal chance (`gltfx_rng_empty_list_size`) and a list whose weights are all zero returns no value. They give the same numbers on every supported system, in the header-only form and in the compiled form, and the number of generator outputs each one uses is part of the contract.

## [0.17.0.0] - 2026-12-26

This release is a `MINOR` bump while the project is pre-1.0, and `SOVERSION` stays 0. It adds the exported generator functions of `core/rng.hpp`, and it changes how the file loader treats three kinds of path (see "Changed"). `find_package(glintfx 0.17)` finds this release, and the installed CMake package refuses `find_package(glintfx 0.16)` against it (`SameMinorVersion`), so a consumer asks for `0.17`.

### Added

- **The generator functions are also compiled and exported by the library** (`include/glintfx/core/rng.hpp`, `include/glintfx/core/rng/impl/`, `src/core/rng/`). The functions of `gltfx_pcg32`, `gltfx_splitmix64` and `gltfx_xoshiro256ss` (the seeds, `next`, `jump`, the unit draws and the saved-state functions) are defined once in the library and exported with `GLINTFX_API`; a program that links GlintFx through CMake calls them. A program that only includes the headers keeps working with no link, as in 0.15: the same functions are inline under `inline namespace rng_header_only`, and both modes give the same numbers and the same state. The state layout and the byte format do not change, and the signatures are those of 0.15. Note: the release notes of 0.15 said "nothing to link"; that stays true for the header-only mode and is no longer the only mode. `gltfx_xoshiro256ss_from_bytes` keeps its `std::optional` return.

### Changed

- **`gltfx_load_file_bytes()` refuses three kinds of path on every system, and a network share on Windows by default.** A path with a NUL byte is `invalid_argument`: before, the open read the text up to the NUL in silence. A colon in the name is refused too; on Windows only the drive-letter colon (`C:`) is admitted, because any other colon names an alternate data stream. A UNC network share (`\\host\pasta`) is refused on Windows, because Windows resolves it on another machine. A new third parameter, `allow_network_paths` (default `false`), admits it. The parameter is a one-way door on the public API, and its choice is pending the leader's ratification.
- **`gltfx_err::path()` returns the neutralised text.** `with_path()` writes the path through the report's escape rule (`\n`, `\r`, `\t` and `\xHH` for the other control bytes), so a line break or a NUL in a path never reaches a log line raw. The caller's bytes are not kept.

### Fixed

- **Windows: a file path longer than 260 characters opens.** `gltfx_load_file_bytes()` adds the `\\?\` prefix to a long drive or UNC path before the open, and keeps the original spelling for a legacy device name (`CON`, `NUL`, `COMn`, `LPTn` and the like), because the prefix would change its target. The error for a name the system still refuses is unchanged.
- **The failure report copies an already neutralised path whole.** It no longer escapes the path a second time, and it cuts no escape sequence in the middle.

## [0.16.0.0] - 2026-12-25

This release is a `MINOR` bump while the project is pre-1.0, and `SOVERSION` stays 0. It adds the public UTF-8 check (`gltfx_utf8_is_valid()` and `gltfx_utf8_validate()`), the clip rectangle on `gltfx_renderer_2d` and the refused-clip fields of the frame report, and it removes the internal code kept after `gltfx_input::mouse_button_count()`. `find_package(glintfx 0.16)` finds this release, and the installed CMake package refuses `find_package(glintfx 0.15)` against it (`SameMinorVersion`), so a consumer asks for `0.16`. A program built against `0.15.0.0` must be rebuilt, because `gltfx_frame_2d_report` changed size (see "Changed").

### Removed

- **Internal code kept after `gltfx_input::mouse_button_count()`** (no public API or ABI change): the per-system units `platform/wayland/mouse_button_count` and `platform/win32/mouse_button_count`, the `system_mouse_button_count()` of each `window_input_attachment`, and their tests `wayland_mouse_button_count_test` and `mouse_button_count_test`. Nothing in the library called them after `0.15.0.0`. The public removal stays in `0.15.0.0`. Refs: MOUSE-BUTTON-CODIGO-MORTO, MOUSE-BUTTON-COUNT.

### Added

- **Clip rectangle: `push_clip_rect()` and `pop_clip()` on `gltfx_renderer_2d`** (`include/glintfx/draw2d/renderer_2d.hpp`). Drawing after a push is painted only inside an axis-aligned rectangle, until the matching pop. The rectangle is in screen pixels of the surface, and the batch transform never moves it. Pushes nest by intersection, so a child never paints outside its parent, and a pop returns to the parent clip. Up to 64 clips can be open at once: a push beyond that is refused, and everything is clipped until its matching pop. Apart from that depth, the number of clips has no limit: when the renderer cannot get memory for them, the piece is dropped, paints nothing and is counted in `pieces_dropped_out_of_memory`. A rectangle with a NaN, an infinity or a negative width or height is refused and clips everything, so `pop_clip()` stays balanced. A pop with nothing to undo, and a push or a pop with no frame open, are refused too. The comment on `push_clip_rect()` gives the full rules.
- **Refused clip calls in the frame report** (`include/glintfx/draw2d/frame_2d_report.hpp`). `gltfx_frame_2d_report` has two new fields at its end: `clip_calls_refused`, one count per refused call, and `first_clip_refusal`, the reason of the first one, of the new type `gltfx_clip_refusal`, with `gltfx_clip_refusal_name()` for its name. A refused clip call is not an error of the frame: the frame goes on, and `finish_frame()` still returns the report. `gltfx_clip_refusal` does not use the value 4: no call gives it, `gltfx_clip_refusal_name()` returns `"retired"` for it, and no later value will use it.
- `glintfx::gltfx_utf8_is_valid()` and `glintfx::gltfx_utf8_validate()` (`core/text/utf8.hpp`): a public, `noexcept` UTF-8 check. `gltfx_utf8_validate()` returns the byte position of the first bad sequence and whether the text ends in the middle of a character. The check accepts the noncharacters and refuses overlong forms, surrogates and code points past U+10FFFF.
- **`cmake --install` installs `LICENSE` and `STEAMWORKS-EXCEPTION.md`** in `CMAKE_INSTALL_DOCDIR` (by default `share/doc/glintfx`). Before, the install step did not install the license text. See "License files" in `PACKAGING.md`. The rest of the installed layout is the same.

### Changed

- **A program built against `0.15.0.0` must be rebuilt.** `gltfx_frame_2d_report` (`include/glintfx/draw2d/frame_2d_report.hpp`) gained two fields at its end, so its size changed, and `finish_frame()` and `last_frame_report()` return it by value. Before 1.0 the ABI can change in any release, which is what `SOVERSION` 0 means (see "Versioning and compatibility" in `README.md`). No public declaration was removed or renamed.
- **License: an additional permission for Valve's Steamworks SDK** (`STEAMWORKS-EXCEPTION.md`, a new file next to `LICENSE`). glintfx stays under AGPL-3.0-or-later, and `LICENSE` does not change. In every version that includes the new file, it gives, under section 7 of the AGPL, the permission to combine glintfx with the Steamworks SDK and with the Steam libraries that run inside the program, and to distribute the result. The source code that the AGPL asks you to give does not need to include Valve's files, but it still includes the rest of the program, your own code too: a closed-source game is still not possible. The permission gives no right in Valve's software, and the project makes no statement about Valve's terms. "License" in `README.md` sums this up; it is not legal advice. There is no API or ABI change, and a program builds and runs as before.

### Fixed

- **Text output to a closed pipe is an error, not a dead process.** A write to standard output whose reader has closed the pipe now returns an error to the caller instead of ending the program. `SIGPIPE` handling is unchanged.
- **Linux input devices: hostile and lost events.** The evdev reader opens devices with `O_NONBLOCK|O_CLOEXEC|O_NOCTTY`, handles `EINTR`, `EAGAIN`, `ENODEV` and partial reads, limits the reads per frame, and a `SYN_DROPPED` resync that the sink refuses stays pending for the next pass instead of being dropped.

## [0.15.0.0] - 2026-12-24

This release is a `MINOR` bump while the project is pre-1.0, and `SOVERSION` stays 0. It adds the pieces listed under "Added", and it removes one public method, `gltfx_input::mouse_button_count()`, which is a breaking change under the pre-1.0 rules (see "Removed"). `find_package(glintfx 0.15)` finds this release, and the installed CMake package refuses `find_package(glintfx 0.14)` against it (`SameMinorVersion`), so a consumer asks for `0.15`. A program that calls `mouse_button_count()` must delete the call before it compiles again.

This section covers what changed after `v0.14.0.0`.

### Changed

- **`gltfx_gfss_tokenize()` returns a `gltfx_gfss_token_list`, not a `std::vector<gltfx_gfss_token>`** (`include/glintfx/gfss/token_list.hpp`, new; `include/glintfx/gfss/tokenizer.hpp`). The list owns one block of exactly as many tokens as the text needs, is move-only, and moves without allocating. The function is now `noexcept`. Its ceilings bound the memory it takes, not only the number of tokens. Still EXPERIMENTAL. A program that wrote `const auto &t = gltfx_gfss_tokenize(s).value();` must now copy the list or keep the `tokenized` result alive: the reference to the temporary dangles. Access to the tokens is the same (`size()`, `operator[]`, `begin()`, `end()`, and `tokens()` returns a `std::span`).

### Added

- **The app layer: `gltfx_run_app()` and `glintfx/app/main.hpp`** (`include/glintfx/app/app.hpp`, `include/glintfx/app/main.hpp`, `include/glintfx/app/run_main.hpp`, `include/glintfx/app/command_line.hpp`). The framework opens and closes everything, from the display to the loop: `gltfx_run_app(desc, ...)` opens the display, window, GL context, 2D renderer and loop, calls your callbacks, and returns the exit code. `main.hpp` is the program's entry point, and `command_line.hpp` gives the arguments. A program that does not want the layer keeps the loop it has. This is new in this version: no earlier tag has these headers.
- **Animation curves** (`include/glintfx/core/easing.hpp`): named easing curves such as `gltfx_easing_linear()` and `gltfx_easing_css_ease()`, with `gltfx_easing_kind_count()` to list them. New in this version.
- **`gltfx_load_file_bytes`** (`include/glintfx/platform/asset/file.hpp`, experimental): reads a whole file into `std::vector<std::byte>` and reports failure through `gltfx_rslt`. Signature: `gltfx_load_file_bytes(std::string_view path, std::uint64_t max_bytes = 0)`. The size ceiling is checked on every chunk read, before the chunk is kept: a file past it is refused with `limit_exceeded` and `rejected_value` `"file_size"`. The default ceiling, used when `max_bytes` is 0, is `k_default_max_file_bytes` = 512 MiB, decided by the leader on 23/12/2026. Refused with `invalid_argument`: a directory, a FIFO, a character device, a Windows device-namespace path (`\\.\`, `\??\`, and any verbatim-looking spelling except the exact `\\?\` naming a drive or UNC share), and on Windows a network communication channel (`\\host\pipe\...`, `\\host\mailslot\...`, and their `\\?\UNC\` forms). A network folder (`\\host\folder`) stays allowed. The Win32 code lives in `src/platform/asset/file_win.cpp`, so `windows.h` does not reach a consumer through this header. The function exists since before `0.14.0.0`; what is new here is the optional `max_bytes` ceiling (default 512 MiB). A call that does not pass it compiles and runs as before.

- **`power_saver` in `gltfx_gfx_option`** (`include/glintfx/platform/gl/gfx_option.hpp`, id 9, `read_only`): reports whether the operating system reports energy saving as on, with `unknown`, `off` and `on` as its values. When it reads `on` and the machine is not on battery, the suggested preset and `automatic` become `power_saving`. This is a compatible change (type B): a program that compiles today still compiles and runs the same way. The one case that changes is a `switch` over `gltfx_gfx_option` with no `default`: it now gets a `-Wswitch` warning for the missing `power_saver` case, and the warning becomes an error under `-Werror` or `-Werror=switch`. Add that case, or a `default`, to such a `switch`.
- **Pseudorandom generators for game rules** (the new header `include/glintfx/core/rng.hpp`, which brings the headers under `include/glintfx/core/rng/`): `gltfx_pcg32` for game, loot and combat rolls, `gltfx_xoshiro256ss` with a jump for high volume, `gltfx_splitmix64` and `gltfx_seed_derive()` to seed them, draws below a bound without modulo bias (`gltfx_rng_u32_below`, `gltfx_rng_u64_below`), unit floats and a Bernoulli draw, and the `to_bytes`/`from_bytes` pair of each state for a saved game or a replay. Everything is inline in the headers, so a program that includes them does not need to link glintfx. The header promises that a seed gives the same numbers only on the supported platforms, which are all 64-bit. It is not a cryptographic generator. This is a compatible change (type B): nothing that existed before changed.

### Removed

- **`gltfx_input::mouse_button_count()`** (`include/glintfx/platform/input/input.hpp`). It is removed before 1.0 by the leader's decision of 23/12/2026: on Wayland the system does not report the button count, so the call was refused on every Wayland system, and a program had to write a per-system path for it. The method was added in `0.14.0.0` and never shipped as a working answer on Linux, so it leaves now; it can come back later as an addition, which is compatible. A program that calls it stops compiling: delete the call. A program already built against `0.14` that calls it breaks too, before any rebuild, when it runs with the shared library of this release: that library keeps the name the program looks for, so the system loads it and stops the program because the method is missing, at start or the first time it reaches the call, depending on how it was built; a program linked with the static library keeps the code it was built with and runs as before until it is built again. This is a breaking change under the pre-1.0 rules, and `SOVERSION` stays 0.

### Known limitations

- **The two systems may differ when a keyboard or a mouse is unplugged.** On Linux, the keys and the buttons held are released. On Windows, a key or a button held at that moment may stay down until it is pressed and let go again, or the window loses the keyboard. This was read in the code, and not measured.

## [0.14.0.0] - 2026-12-12

This release is a `MINOR` bump while the project is pre-1.0, and `SOVERSION` stays 0: a program can now read the keyboard and the mouse of its window, a new public feature. `find_package(glintfx 0.14)` finds this release, and the installed CMake package refuses `find_package(glintfx 0.13)` against it (`SameMinorVersion`), so a consumer asks for `0.14`. No public declaration was removed or changed in a way that stops a program from compiling: `gltfx_window::input()`, the three new headers under `include/glintfx/platform/input/` and the forms of `gltfx_bind_loop_callbacks` and `gltfx_adopt_loop_callbacks` with a third method are new, and the layout of `gltfx_loop_callbacks` is the same. Three changes can still affect how a program written for `0.13` runs: `on_event` is now called, the destructor of the loop now touches the window, and on Linux a long load now has to call `pump_events()`. See "Changed" for what to check.

This section covers what changed after `v0.13.1.0`.

### Added

- **The keyboard and the mouse of a window** (`include/glintfx/platform/window/window.hpp`: `gltfx_window::input()`; the new header `include/glintfx/platform/input/input.hpp`: `gltfx_input`). Your program can now ask whether a key or a mouse button is down, how many times each one was pressed and released, which of Shift, Ctrl, Alt and Super are held, where the mouse is, in pixels and in logical units, whether it is over the window, and how far the wheel turned. The answers are about the last step, and they stay the same until the next one: a window with an open loop gets new ones at the end of that loop's `step()`, and a window without one gets them at each `pump_events()`, and at each `step()` of another window's loop on the same display.
- **The events of the step, in order** (`input.hpp`: `gltfx_input::events()`; the new header `include/glintfx/platform/input/input_event.hpp`: `gltfx_input_event`, `gltfx_input_event_kind`, `gltfx_mouse_button`, `gltfx_held_modifiers` and `gltfx_held_modifiers_of()`). Each event arrives once, in the order the library received it, with the place of the mouse and the modifiers held at its own moment, so a program can follow a drag or answer a shortcut. When the window loses the keyboard, every key and every button held is released first, and those releases say that they were canceled.
- **Keys by their place on the keyboard** (the new header `include/glintfx/platform/input/physical_key.hpp`: `gltfx_physical_key` and `gltfx_physical_key_name()`). A key has the same number on Linux and on Windows, and a number is never reused, so a program can save it in a settings file.
- **`on_event` among the callbacks of the loop** (`include/glintfx/platform/loop/loop.hpp` and `loop_bind.hpp`). `run()` calls it once per event of the window of the loop, in order, all of them before `on_frame`. `gltfx_bind_loop_callbacks` and `gltfx_adopt_loop_callbacks` take it as a third method, which must be `noexcept` and return `void`. The forms with two methods stay as they were.
- **A new example, `examples/walk`**: a square that walks with W, A, S and D or with the arrows, at the same speed at every frame rate.

- The wiki's Getting Started page lists the packages to install on Fedora, Ubuntu 26.04, Arch Linux and CachyOS.

### Changed

- **If your program already fills `on_event`: it is now called.** Until this release, `run()` and `set_callbacks()` refused callbacks with `on_event` filled in, with `invalid_argument` and the name `"on_event"`, because nothing would have called it. That refusal is gone. The layout of `gltfx_loop_callbacks` is the same, and a program that leaves `on_event` as `nullptr` sees no difference.
- **The display, the window and the context must still be alive when the loop is destroyed** (`loop.hpp`, P10). The three always had to outlive the loop. What is new is that the destructor of the loop touches the window, so a program that breaks this rule now touches memory that is gone. A program that declares the loop after the other three, as the examples do, is already right. Look at yours if it destroys the window before the loop, if it gives the window variable another window while the old loop still exists (that destroys the old window), or if it keeps the loop in an object that lives longer than the window.
- **A long load now has to call `pump_events()`** (`include/glintfx/platform/window/display.hpp`). On Linux, the library now asks the compositor for the keyboard and the mouse, which it did not do before, so moves of the mouse pile up while your program reads nothing, and the compositor can close its connection. With a fast mouse, a fraction of a second can be enough. Call `pump_events()` during any long work, about as often as you would draw a frame. The header says this now, and it says what to do when the call fails.
- **The headers now say that Windows can hold your program while the user moves the window.** `step()` and `pump_events()` may not return while the user moves or resizes a window, or has its menu open. It was already so before this release; only the text is new.
- **With more than one window open, call `make_current()` on the context of a window before you draw into that window and present it** (`include/glintfx/platform/gl/context.hpp`). The header of the graphics context says this now. One system switches the current context by itself when a window opens, and the other does not: without the call, the drawing goes to the window whose context became current last, and which window that is differs from one system to the other. The behavior did not change; only the text is new.

- The documentation now says that `state(gltfx_window_state_bit::fullscreen)` always reads `false` on Windows. The behavior did not change; the README and the header did not mention it, and the portability matrix described it wrongly.

- The README, the wiki and `AGENTS.md` now describe glintfx as a 2D framework, not a library: glintfx runs the main loop and calls your code. Before it hands control to `run()`, a program still opens the display, the window, the graphics context, the 2D renderer and the loop itself. `step()` and `present()` stay available as the advanced path, for a program that has its own main loop.

### Fixed

- The build commands in the README, in `.github/CONTRIBUTING.md` and on the wiki now say how to configure on Ubuntu when the compiler is the package `g++-14`: CMake does not find that compiler on its own, and the configure step stopped there.

### Known limitations

- A key is a place on the keyboard, not the letter printed on it. The library does not read the layout of the keyboard yet, so a shortcut by letter, such as Ctrl+Z to undo, lands on another key on a French or a German keyboard.
- There is no typed text and no gamepad input yet.
- `gltfx_input::mouse_button_count()` is refused with `unsupported` on every Wayland system, because the system does not say how many buttons the mouse has.
- On Windows, AltGr already held when the window gets the keyboard may show `left_control` down too, until AltGr is let go. Shift held while a number of the keypad is pressed, with Num Lock on, may give a release of Shift, and then a press, that the user did not make.
- In every automated test, a program sends the input. No test has used a keyboard or a mouse in a real hand.
- On Linux, the tests that drive the keyboard and the mouse through a real compositor run only on Fedora, inside the project's isolated test container; the test that runs the `walk` example does too. On Ubuntu, Arch Linux and CachyOS, only the input tests that need no compositor run.
- On Linux, some desktops (KDE Plasma is one) do not report a key released while the user moves the window, so `key_is_down()` stays true until that key is pressed and released again or the window loses the keyboard, and that first press may not arrive. The library cannot tell and does not guess.

## [0.13.1.0] - 2026-12-11

This release is a `PATCH` bump: no new feature, and no public declaration changed. `find_package(glintfx 0.13)` keeps finding it, so a build that asks for `0.13` gets these fixes without any change; a build that pins a tag with `GIT_TAG` moves the pin to `v0.13.1.0`. `SOVERSION` stays 0. One thing to check if you edit `glintfx.pc` by hand: `cmake --install` now refuses, on every CMake version, three forms that it used to accept on at least some of them, listed below. This section covers what changed after `v0.13.0.0`.

### Fixed

- **An event that arrives while the Wayland pump is delivering is no longer left for the next pump.** A pump used to read the socket once, so events that came in during the first batch waited for the following pump. It now reads again while the socket already holds data, up to 64 reads counting the first. A server that never stops sending cannot hold the pump: at the cap, the pump returns.
- **A dropped Wayland connection reports the reason the peer gave.** When the peer sent a protocol error before closing, the error now comes out as `EPROTO` with the interface name, instead of `EPIPE` with code zero. `EPIPE` is reported only for a drop with no reason. Other write errors are unchanged.
- **`cmake --install` no longer refuses a good install in a directory whose name holds a blank or a `#`.** The check of the installed `glintfx.pc` read part of the directory name as syntax.
- **`cmake --install` no longer refuses a good install when `PKG_CONFIG_SYSROOT_DIR` is set in the environment of `cmake --install`.**
- **A value in `glintfx.pc` that ends in a lone `\`, at the end of the file or before a comment on the same line, is now refused.** The check accepted it, and pkgconf could then drop the whole field or keep the backslash inside the path (measured with pkgconf 2.5.1). This only affects a file edited by hand.
- **A field repeated in another letter case (`Libs:` and `LIBS:`) is now refused**, as a repeated field already was. This only affects a file edited by hand.
- **A quote or a backslash in `Libs:`, `Cflags:` or a variable of `glintfx.pc` is now refused on every system.** It used to pass or fail depending on the CMake version. This only affects a file edited by hand.

### Changed

- `PACKAGING.md` now lists which hand edits of `glintfx.pc` are accepted and which are refused.

## [0.13.0.0] - 2026-12-10

This release is a `MINOR` bump while the project is pre-1.0, and `SOVERSION` stays 0: a new public function draws a nine-part frame from an atlas image, a new public feature. `find_package(glintfx 0.13)` finds this release. This section covers what changed after `v0.12.0.2`.

### Added

- **`draw_atlas_nine_patch()`**: draws a nine-part frame from one image of a texture atlas. You pass a `gltfx_atlas_nine_patch_paint`, which holds the image's cell receipt and the frame description; the frame is cut and painted the same way `draw_nine_patch()` paints it, over the region of that image. Before this release, no call drew a frame from an atlas image by its cell receipt.
- **`gltfx_atlas_nine_patch_paint`**: the plain value that `draw_atlas_nine_patch()` takes. It holds the cell receipt, the mirror, the nine-part description and the tint.
- **Reasons for a frame that paints nothing**: a receipt that is no longer valid paints nothing and is counted in the frame report, so you can see why. `stale_region` is a released or outdated receipt, `region_other_atlas` is a receipt from another atlas, and `texture_not_open` is an atlas that was already moved from.

### Changed

- **The comment of the light tint says that `vertices` and `lights` are read only during the call** (`include/glintfx/core/light_tint.hpp`). The behaviour does not change; the header now states the lifetime the call already has.

### Known limitations

- The limit on frames drawn from atlas images, listed in `v0.12.0.2`, is closed by this release.
- The check that the frame clamps to the limits before the `pixel_art` arithmetic is not yet a pixel test; it is checked by reading the program.
- A frame drawn smaller than its size, from a texture with reduced levels (mipmaps), can show a faint line at a cut, because a reduced texel can already mix the two sides of the cut.
- A frame drawn from an atlas image is promised to equal, pixel by pixel, the same frame drawn over `atlas.texture()`. Against a separate texture that holds the same image, a few pixels can differ, because the rounding is not the same. Run 48443865555 (09/12/2026) measured 4 of 384 pixels at 24x16 (stretched) and 19 of 640 at 40x16 (repeat) on Windows (WARP) with `srgb_framebuffer` off, and 3 of 468 pixels, one level apart, at 26x18 (stretched) on Linux with `srgb_framebuffer` on. The cause is not established here. The tests do not compare these three combinations with the separate texture.

## [0.12.0.2] - 2026-12-09

This release is a `TWEAK` bump: no line of the library's code changes. It proves the nine-part frame at the pixel level, on a real graphics context, which the previous release listed as a known limitation.

### Changed

- **The nine-part frame is now checked on pixels.** `draw2d_texture_parity_test` draws frames with `draw_nine_patch()` on a real OpenGL 3.3 context, with the Wayland compositor isolated in a container, and reads the pixels of the frame back. It covers the nine regions with asymmetric cuts, the three-part frame, a destination smaller than the corners, the four repeat modes, the seam under the linear filter, mirrors, the paint order between a texture and a frame, the `pixel_art` filter, a frame at its defaults, the tint, and a refused frame, which paints nothing. The test runs in both sRGB modes and in the sanitizer build, on Linux. The same test is also part of the Windows job of the continuous integration of this release. Its first version failed six cells (NP2, NP3, NP4, NP7, NP9 e NP11) because the checks themselves were wrong; the checks now follow the promises already written in the public headers.

### Known limitations

- The check that the frame clamps to the limits before the `pixel_art` arithmetic is not yet a pixel test; it is checked by reading the program.
- No call draws a frame from an atlas the way `draw_atlas_image()` draws an image from one, by the receipt of its cell (`gltfx_atlas_slot`): `draw_nine_patch()` takes a texture and a region of it.
- A frame drawn smaller than its size, from a texture with reduced levels (mipmaps), can show a faint line at a cut, because a reduced texel can already mix the two sides of the cut.

## [0.12.0.1] - 2026-12-09

This release is a `TWEAK` bump: no public change. `SOVERSION` stays 0, and `find_package(glintfx 0.12)` finds it. No line of the library's code changed: only comments in one public header did, and with its comments removed, that header is the same as in `0.12.0.0`. The continuous integration passed on the last commit of the pull request that brought this change, pull request #38 (run `48200442050`, on commit `d9fc3819`): 31 jobs passed, and the other 3 were skipped by their own conditions, since one runs only when a tag is pushed and two run only when started by hand. The commit that merged it into the main branch, `880364d7`, holds the same files, with the same content, as `d9fc3819`.

This section covers what changed after `v0.12.0.0`.

### Changed

- **The comments of the frame report now cover polygons and nine-part frames** (`include/glintfx/draw2d/frame_2d_report.hpp`). The list of the drawing calls that count as one piece now includes `fill_polygon()` and `draw_nine_patch()`, and it says that a frame with a hundred tiles is one piece, as a triangle call with a hundred triangles is. The refusal reason `too_many_vertices` now has a comment that names its three causes: more than 2^32 vertices in a triangle call, more than 2^32 - 1 points in a polygon, and more than 65536 tiles in a frame. The comment on `pieces_refused` now also names a frame with a negative cut or width, a frame with too many tiles, and a polygon whose outline list is malformed or whose crossings are more than the library handles in one call. Text only: no enumeration value, no counter and no type changed, and `gltfx_frame_2d_report` keeps the size it had in `0.12.0.0`.

## [0.12.0.0] - 2026-12-08

This release is a `MINOR` bump while the project is pre-1.0, and `SOVERSION` stays 0: the 2D renderer can now draw a nine-part frame from a region of a texture, and a texture can now say how many bytes it keeps in the library's memory, two new public features. `find_package(glintfx 0.12)` finds this release, and the installed CMake package refuses `find_package(glintfx 0.11)` against it (`SameMinorVersion`), so a consumer asks for `0.12`. No public declaration was removed or changed in a way that stops a program from compiling: the drawing call `draw_nine_patch()`, the types of the new header `nine_patch.hpp` and `gltfx_texture_2d::kept_bytes()` are new, and a frame is refused and counted with the reasons and the counters of the frame report that already exist, so no enumeration value and no counter was added, and `gltfx_frame_2d_report` keeps the size it had in `0.11.0.0`. The continuous integration passed on the last commit of pull request #36, the last one of this release (run `48134999851`, on commit `3b3e7ad3`), and the history of that commit holds the other pull requests of this release: 31 jobs passed, and the other 3 were skipped by their own conditions, since one runs only when a tag is pushed and two run only when started by hand. The run passed on its second attempt: in the first, one job failed while it installed its packages from the Fedora mirror, before it built or tested anything, and only that job was run again. The commit that merged pull request #36 into the main branch, `9b71e8d7`, holds the same files, with the same content, as `3b3e7ad3`. See "Added" for the new calls.

This section covers what changed after `v0.11.0.0`.

### Added

- **Nine-part frames** (`include/glintfx/draw2d/renderer_2d.hpp`: `gltfx_renderer_2d::draw_nine_patch()`; its types are in the new header `include/glintfx/draw2d/nine_patch.hpp`). A frame is drawn from one region of a texture into an axis-aligned rectangle of any size: its four corners are kept whole, and its four edges and its middle stretch or repeat to fill the rest, the way dialog boxes, inventory panels and speech bubbles are drawn. The words are those of CSS `border-image`. Four cuts in texels (`gltfx_nine_patch_slices`) split the region into nine parts, and four widths in world units (`gltfx_nine_patch_border_widths`) split the rectangle the same way, so the widths choose how large the corners are drawn. Along each axis, the edges that run along it and the middle follow one of the four modes of `gltfx_nine_patch_repeat` (`repeat_horizontal` and `repeat_vertical`): `stretch`, `repeat`, `rounded` and `space`. `rounded` is the mode that CSS calls `round`, a name the C library already uses for a macro; it does not round any corner. The middle is drawn only when `fill_center` is set, as in CSS, so it is not drawn by default. The call takes the texture, a `gltfx_nine_patch_paint` (the region with its mirror, the frame as a `gltfx_nine_patch`, and a tint, which is opaque white unless you choose one), the rectangle and an optional layer.
- **What a frame does when it does not fit, and where its parts meet.** A cut larger than the region counts as the region's size on its axis. When the widths do not fit the rectangle, all four are shrunk by one factor, so the frame keeps its shape and no two parts overlap. With zero top and bottom cuts and widths, a frame has three parts: a left cap, a right cap and, with `fill_center` set, the middle between them. Neighbouring parts, and neighbouring tiles of one part, share their edges, so no crack and no overlap opens between them at any position, size or batch transform; the gaps of `space` are the only room left between tiles. The batch transform moves the finished frame, and a mirror reflects it inside the rectangle. Along an axis that repeats (`repeat`, `rounded` or `space`), each tile is read as if its part were a texture of its own with held edges, so a tile never blends its end texels with the corner or the tile beside it. Along a `stretch` axis, the region is read as one image, so a stretched edge flows into its corner. Both hold at the full-size level of the texture: see "Known limitations" for a frame drawn smaller from a texture with reduced levels.
- **A frame is one piece in the frame report.** It is drawn or refused whole, and counted once, whatever the number of its parts and tiles. A refused frame draws none of its parts, and the refusal is counted, never thrown as an exception. The reason is the first of these, in this order, and all of them already exist: `not_a_number`, then `infinite`, for a value that is not a finite number; `negative_size`; `unknown_option`, for a mirror or a repeat mode outside its enumeration; `texture_not_open`; `texture_other_renderer`; `region_out_of_range`; `too_many_vertices`, for a frame that would need more than 65536 tiles; and `pixel_position_out_of_range`. Frames of one texture drawn one after the other, with nothing between them, share one draw call. A frame never shares a draw call with a piece that is not a frame, not even one of the same texture.
- **The bytes a texture keeps in the library's memory** (`include/glintfx/draw2d/texture_2d.hpp`: `gltfx_texture_2d::kept_bytes()`). A texture made updatable with reduced levels keeps 4 bytes for each texel of its levels, so the count is exact and fixed when the texture is made: it does not change with an update, and a handle that is not open gives 0. The formula and examples are in the comment on `gltfx_texture_2d_desc::updatable` (`texture_2d_desc.hpp`).

The parts of a frame, its tiles, the checks of its call and the layout of its types are proved by tests that need no graphics card (`nine_patch_geometry_test`, `nine_patch_tiles_test`, `nine_patch_check_test` and `nine_patch_layout_test`), and what the renderer sends for a frame is proved over a fake graphics driver (`renderer_2d_impl_test`); see "Known limitations". The pixel tests that already existed (`tests/parity/`) kept every expected pixel value they had in `0.11.0.0`, and the two that draw textures and shapes (`draw2d_texture_parity_test` and `draw2d_shapes_parity_test`) passed in the run cited above, inside the isolated Linux container and on Windows.

### Fixed

- **Inside the library, `update_texture()` now asks for memory through the renderer's own allocator, as the rest of the renderer does** (`include/glintfx/draw2d/renderer_2d.hpp`: `update_texture()`). Before, it asked the library's default allocator directly. This is not reachable through the public API: no public header lets a program give the renderer an allocator, and a renderer opened through the public API uses that same default allocator, so a program sees no difference. With the fix, the library's tests can make memory run out for `update_texture()` the same way as for the rest of the renderer, and a new test proves that the call then returns `out_of_memory` and sends nothing to the graphics card.

### Known limitations

- No call draws a frame from an atlas the way `draw_atlas_image()` draws an image from one, by the receipt of its cell (`gltfx_atlas_slot`): `draw_nine_patch()` takes a texture and a region of it.
- The tests of the frame check its parts, its tiles, the checks of its call and what the renderer sends to a fake graphics driver. No test reads the pixels of a frame on a real OpenGL context, on Linux or on Windows.
- A frame drawn smaller than its size, from a texture with reduced levels (mipmaps), can show a faint line at a cut, because a reduced texel can already mix the two sides of the cut.

## [0.11.0.0] - 2026-12-08

This release is a `MINOR` bump while the project is pre-1.0, and `SOVERSION` stays 0: the 2D renderer can now fill a polygon given by its outlines, concave or with holes, without the caller splitting it into triangles, a new public feature. `find_package(glintfx 0.11)` finds this release, and the installed CMake package refuses `find_package(glintfx 0.10)` against it (`SameMinorVersion`), so a consumer asks for `0.11`. No public declaration was removed or changed in a way that stops a program from compiling: the drawing call `fill_polygon()` and the types `gltfx_polygon_world` and `gltfx_fill_rule` are new, the two new refusal reasons, `invalid_contour_ends` and `too_many_crossings`, come after the last value of `gltfx_draw_2d_refusal`, and their two counters come at the end of `gltfx_frame_2d_report`, so nothing that already existed was renumbered, moved or given a new meaning. A program built against `0.10` must still be rebuilt: see "Changed". The continuous integration passed on the last commit of the pull request that brought this feature, pull request #31 (run `47998406623`, on commit `e1a2c4d0`): 31 jobs passed, and the other 3 were skipped by their own conditions, since one runs only when a tag is pushed and two run only when started by hand. The commit that merged it into the main branch, `c7fb82d1`, holds the same files, with the same content, as `e1a2c4d0`. See "Added" for the new call.

This section covers what changed after `v0.10.0.0`.

### Added

- **Filled polygons** (`include/glintfx/draw2d/renderer_2d.hpp`: `gltfx_renderer_2d::fill_polygon()`). A 2D drawing can fill a polygon described by its outlines: one or more contours, each a closed list of points, the outer edge and any holes. The library splits the polygon into triangles itself, so a concave polygon and a polygon with a hole are filled without the caller triangulating. The call takes two new public types: `gltfx_polygon_world` (`include/glintfx/core/polygon.hpp`), the points and the contour ends, and `gltfx_fill_rule` (`include/glintfx/draw2d/fill_rule.hpp`), with `nonzero` (the zero value, named `gltfx_fill_rule{}`) and `even_odd`. The rule is always written in the call, never defaulted.
- **Two refusal reasons for polygons, each with its own counter in the frame report.** A call whose contour ends are not valid is refused with `invalid_contour_ends`, counted in `pieces_refused_invalid_contour_ends`. A call with more crossings between its input edges than the library handles in one call is refused with `too_many_crossings`, counted in `pieces_refused_too_many_crossings`. A point outside the surface is not a refusal: its triangles are drawn and cover no pixel of it.
- **An outline of one or two points is accepted.** It encloses no area, adds nothing to the fill, and does not change the other outlines of the same call.

### Changed

- **A program built against `0.10` must be rebuilt.** `gltfx_frame_2d_report` (`include/glintfx/draw2d/frame_2d_report.hpp`) gained two counters at its end, so its size changed, and `finish_frame()` and `last_frame_report()` return it by value. Before 1.0 the ABI can change in any release, which is what `SOVERSION` 0 means (see "Versioning and compatibility" in `README.md`). No public declaration was removed or renamed.

## [0.10.0.0] - 2026-12-07

This release is a `MINOR` bump while the project is pre-1.0, and `SOVERSION` stays 0: the renderer can now draw an image of a texture atlas into a free quadrilateral, and as textured triangles, from the receipt the atlas gave for that image, a new public feature. `find_package(glintfx 0.10)` finds this release, and the installed CMake package refuses `find_package(glintfx 0.9)` against it (`SameMinorVersion`), so a consumer asks for `0.10`. No public declaration was removed or changed in a way that stops a program from compiling: the three drawing calls and the type `gltfx_atlas_triangles` are new, and they report a refusal with the reasons and the counters of the frame report that already exist, so no enumeration value and no counter was added. See "Added" for the new calls.

This section covers what changed after `v0.9.0.0`.

### Added

- **An atlas image drawn into a free quadrilateral** (`include/glintfx/draw2d/renderer_2d.hpp`: `draw_atlas_quad()`). It takes the atlas, a `gltfx_atlas_paint` (the receipt that `add_image()` returned, a mirror and a tint), the four corners of a `gltfx_quad_world` and an optional layer. It draws the whole image of the receipt and nothing around it, with the projective interpolation of `draw_texture_quad()`: the pixels are those that `draw_texture_quad()` gives from `atlas.texture()` and `atlas.region_of()` of the same receipt, with the same mirror and tint. The mirror is applied inside the image, not to the corners, wherever in the atlas its cell is. It is the sibling of `draw_atlas_image()`, which draws an atlas image into an axis-aligned rectangle. On a real OpenGL context, the quad of an atlas equals `draw_texture_quad()` over the same region, pixel by pixel (`draw2d_texture_parity_test`); over a fake graphics driver, each refusal comes in its order and with its own counter, and the vertices sent are, byte for byte, those of `draw_texture_quad()` for each of the four mirrors and a tint (`renderer_2d_impl_test`).
- **Triangles textured from an atlas image** (`renderer_2d.hpp`: `fill_atlas_triangles()` and `fill_indexed_atlas_triangles()`; `include/glintfx/draw2d/texture_atlas.hpp`: `gltfx_atlas_triangles`, which holds the receipt and the vertices, so that a call reads `renderer.fill_atlas_triangles(atlas, {slot, vertices})`). Each vertex has its own position, tint and texel coordinate, as for `fill_textured_triangles()`, but the texel coordinate is in texels of the image, not of the atlas: (0, 0) is the top-left corner of the image, and its width and height are its bottom-right corner, wherever in the atlas its cell is. The library moves each coordinate into the cell, so your code never needs to know where the cell is. A coordinate outside the image is refused as `region_out_of_range`, even when it is inside the atlas texture, and it is never clamped nor repeated, so a triangle reads only its own image. There is no mirror field: to mirror the image, write the texel coordinates mirrored. The vertices and the indices are read only during the call. As with `fill_textured_triangles()` and `fill_indexed_textured_triangles()`, the two names differ only by the list of indices. On a real OpenGL context, triangles inside a cell read no colour of the neighbouring cell (`draw2d_texture_parity_test`); `fill_atlas_triangles()` refuses a bad list for the same first reason as `fill_textured_triangles()` (`renderer_2d_impl_test`, and `triangle_list_check_test` for the checks of the list).
- **The receipt is checked at each of these calls: a receipt that is no longer current is refused and counted, never drawn.** Each call reads the receipt when you make it, as `draw_atlas_image()` does, and refuses the call for the reasons that `draw_atlas_image()` already uses: `stale_region` for a receipt that is not current (one never handed out, the default `gltfx_atlas_slot` among them, or one whose cell was released), `region_other_atlas` for a receipt that another atlas handed out, `texture_not_open` for a moved-from atlas and `texture_other_renderer` for an atlas opened on another renderer. A refused call paints nothing: it is refused whole, as one piece, and counted once in the frame report (`frame_2d_report.hpp`), never thrown as an exception. A triangle call with no vertices, or no indices, paints and sends nothing, and checks only the atlas and the receipt, not the renderer the atlas was opened on: a moved-from atlas, a receipt from another atlas or a receipt that is not current counts one refused piece for that reason, and a current receipt counts nothing. Nothing reads the receipt again after the call: a piece kept before `release_slot()` stays in the frame and shows what the texture holds when the batch is sent. Right after a textured piece of the same atlas, a piece of these calls is drawn in the same draw call. On a real OpenGL context, a stale receipt paints nothing, in the quad and in the triangles (`draw2d_texture_parity_test`).

`draw2d_texture_parity_test`, which holds these pixel proofs, passed inside the isolated Linux container of the continuous integration (run `47822563177`, job "Container Wayland isolado (TEST-WLCONT, GL-09) - plain") and on the Windows leg of the same run (job "Windows - compartilhado": passed in 56.82 s; job "Windows - estatico": passed in 60.81 s); the Linux x Windows parity check passed in the same run. The audit that records the design and its limits is `docs/auditoria-api-atlas-draw.md`.

### Known limitations

- Repeating (tiling) an atlas image inside one call is not possible: a texel coordinate outside the image is refused, never repeated. To tile, draw one piece per repetition.
- Unlike `draw_atlas_image()`, the new calls do not promise that reading the receipt asks for no memory.

## [0.9.0.0] - 2026-12-06

This release is a `MINOR` bump while the project is pre-1.0, and `SOVERSION` stays 0: the texture filter gains a new value, `pixel_art`, a new public feature. `find_package(glintfx 0.9)` finds this release, and the installed CMake package refuses `find_package(glintfx 0.8)` against it (`SameMinorVersion`), so a consumer asks for `0.9`. No public declaration was removed or changed in a way that stops a program from compiling; the new value is appended to `gltfx_texture_filter`, and the existing values `nearest` and `linear` keep their numbers and their meaning. See "Added" for the new filter.

This section covers what changed after `v0.8.0.0`.

### Added

- **The `pixel_art` texture filter** (`include/glintfx/draw2d/texture_2d_desc.hpp`: `gltfx_texture_filter::pixel_art`, value `2`). A texture or an atlas may ask for it by name, and the same list accepts it on both. Drawn aligned to the screen axes (not rotated, not projected), each texel is a sharp block of its own colour, and only a band at most one screen pixel wide at each seam between two texels blends one into the other. At a whole multiple of the texel size, on the screen pixel grid, it equals `nearest`; at its size or smaller, it is sampled as `linear` is. It keeps the same promise with and without reduced levels. Nothing is promised for a rotated or a projected drawing. The seam band is built so that the edge between two texels sits away from the centre of a screen pixel, so the result does not depend on the precision of the graphics card's derivatives. The filter is proved by the parity test (block centres and seam bands of a 4 x 4 checkerboard, whole factors 1, 2, 3, 4, 5 and 8 against `nearest`, and scales 1 and 0.5 against `linear`), and by the texture and atlas tests. The parity test passed on the Windows leg of the continuous integration as well (run `47704433039`, job "Windows - compartilhado": `draw2d_texture_parity_test`, passed in 9.08 s); the static Windows job and the Linux x Windows parity check passed in the same run. The audit that records the promise and its limits is `docs/auditoria-api-texture-pixel-art.md`.

### Known limitations

- Nothing is promised for a rotated or a projected texture drawn with `pixel_art`.

## [0.8.0.0] - 2026-12-05

This release is a `MINOR` bump while the project is pre-1.0, and `SOVERSION` stays 0: the library now reads PNG files, a new public feature. `find_package(glintfx 0.8)` finds this release, and the installed CMake package refuses `find_package(glintfx 0.7)` against it (`SameMinorVersion`), so a consumer asks for `0.8`. No public declaration was removed or changed in a way that stops a program from compiling; the one new enum value is appended, and the other changes to the public headers are comments. See "Added" for the PNG reader.

This section covers what changed after `v0.7.1.0`.

### Added

- **Reading PNG files** (`include/glintfx/image/`: `png_decode.hpp`, `png_decode_owned.hpp`, `png_info.hpp`, `png_color.hpp` and `png_text.hpp`). glintfx now decodes PNG files with its own decoder, decompression included, so it still depends on nothing beyond the standard library and the operating system. The decoder reads a file that is already in memory and writes into memory you give it: `gltfx_png_decode_sizes()` says how many bytes the pixels and a working area need, and `gltfx_png_decode()` writes the image, row by row from the top, at a row length you may make longer than the smallest. No call of `png_decode.hpp` asks for memory when it succeeds. `gltfx_png_decode_owned()`, header-only, asks for that memory on your side of the library and decodes in one call, and `gltfx_png_texture_view()` turns the result into the `gltfx_image_view` that `create_texture()` reads, without a copy. Every colour type and bit depth that PNG allows comes out as 8-bit RGBA with straight alpha (`gltfx_png_output_format::rgba8`): a 16-bit value is rounded to 8 bits, and a palette, the transparency of a `tRNS` chunk and 1-, 2- and 4-bit values are expanded. The colour is never converted: no gamma and no colour profile is applied, and the pixels are labelled sRGB or linear light by what the file declares. `gltfx_png_read_color()` says what the file declares about colour and which of its colour chunks decides, so you can convert the pixels yourself or refuse the file; `gltfx_png_read_info()` reads the size, bit depth, colour type, interlacing, animation, background colour and pixel size without decoding a pixel; `gltfx_png_read_text()` hands over the text chunks as the file stores them. Every call takes a `gltfx_png_read_options`: by default, an image wider or taller than 2^24 pixels, or with more than 2^28 pixels in all (16384 x 16384), is refused before any memory is asked for, and every checksum is checked; you can change both. Whatever the file holds, each call ends in a success or in a refusal that names what is wrong; the headers say exactly what that covers and how it is tested. The calls keep no state, so several may run at the same time on different threads, on the same file too, as long as no two of them write into memory that overlaps. The `0.7.0.0` notes below say that glintfx does not open or decode image files: for PNG files, that no longer holds.
- **Reading a PNG file from disk in one call, experimental** (`include/glintfx/platform/asset/png_file.hpp`). `gltfx_png_load_file()` reads the whole file with `gltfx_load_file_bytes()` and decodes it with `gltfx_png_decode_owned()`, and every refusal names the file in `path()`, as long as there is memory to attach the name. Like `file.hpp`, it is experimental: it may change or be removed in any later release, without a `MAJOR` bump. See "Status" in `README.md`.
- **The textures example draws an image decoded from a PNG file** (`examples/textures/`): it writes a small PNG file, reads it back with `gltfx_png_load_file()`, and draws it next to the other textures.
- **A wiki page for PNG images** (`docs/wiki/API-PNG.md`): what each PNG call does, from your side of the call, with an example that decodes a PNG and makes a texture from it.

### Changed

- **`gltfx_err_code` has a new value, `limit_exceeded`** (`include/glintfx/core/err_code.hpp`): the input is larger than a ceiling, one you set, the default the library sets in your place, or the largest byte count `std::size_t` can hold. Raising either of the first two lets it pass, and the input is refused before any memory is asked for it. It is not a shortage of memory (`out_of_memory`) and not a malformed input (`parse_failure`). The PNG reader is the first to return it. The value is added after the last one, so no existing value changes.

### Known limitations

- An interlaced (Adam7) PNG is refused by name, as `unsupported` with `rejected_value()` `"interlace_method"`; `gltfx_png_read_info()` still reads its size and the rest of what it declares.
- Of an animated PNG, only the static image is decoded, never its animation frames. `gltfx_png_read_info()` says whether a file is animated and how many frames it declares.
- Every image comes out as 8-bit RGBA, so a 16-bit image loses its finest shades.
- A colour profile (`iCCP`) and compressed text are handed over still compressed: glintfx does not decompress them.

## [0.7.1.0] - 2026-12-05

This release is a `PATCH` bump: no new feature, and no public declaration changed. `find_package(glintfx 0.7)` keeps finding it, so a build that asks for `0.7` gets these fixes without any change; a build that pins a tag with `GIT_TAG` moves the pin to `v0.7.1.0`. `SOVERSION` stays 0. The one change you can observe is a fix in the experimental style-sheet tokenizer, which now reads CR and FF as line breaks; the other changes are inside the library's style-sheet reader, which is not reachable through the public API yet.

This section covers what changed after `v0.7.0.1`.

### Fixed

- **The experimental style-sheet tokenizer now reads CR, FF and a CR LF pair as line breaks, as it already read LF** (`include/glintfx/gfss/tokenizer.hpp`). Before, a CR or an FF was not even whitespace: between other tokens, each one came back as a `delim` token of its own, a lone CR or FF did not move `line` forward, and a string with a CR or FF in it did not end there. Now the three are whitespace and line breaks, and a CR LF pair counts as one break, so `line` and `column` follow the text whatever its line endings. A CR or FF inside a string ends it as a `bad_string` token, as LF does; a backslash followed by a line break inside a string continues the string, a CR LF pair included; and after a hexadecimal escape, a CR LF pair is the one optional whitespace, as LF is. Text that uses only LF gives the same tokens as before, and each `lexeme` is still a view into the text you passed, never a copy.
- **The style-sheet reader inside the library now decodes escaped characters in selectors before it matches them.** Before, the reader kept an escape as written, so a selector such as `.a\:b` never matched an element whose class is `a:b`, and the rule failed with no warning. Decoding follows CSS Syntax Module Level 3: a backslash before a character stands for that character, and a backslash before up to six hexadecimal digits stands for that code point, with one optional whitespace after the digits, where a CR LF pair counts as one; an escape for zero, for a surrogate or for a value above U+10FFFF gives U+FFFD, the replacement character. It covers element names, classes, ids, attribute names and values, quoted or not, and the names of pseudo-classes and pseudo-elements, so `:hov\65r` reads as `:hover`. Each escape is decoded exactly once: `.x\5c 41` matches the class `x\41`, never `xA`, and the same holds inside `:not()`. Like the rest of the reader, this is not reachable through the public API yet.

### Changed

- **The same reader now refuses a selector whose chain of combinators is too long.** Before, a chain of any length was accepted. Now one complex selector may hold up to 256 combinators: at the next one, the reader refuses the selector and reports where that combinator is. The descendant combinator (a space) counts the same as `>`, `+` and `~`. A comma starts a new count, and the same limit applies inside `:not()`. In a sheet, only the rule that goes over the limit is dropped, with a diagnostic, and the other rules are kept. The limit sits far above the length that real style sheets are known to use. This is not reachable through the public API yet either.

## [0.7.0.1] - 2026-12-04

This release is a `TWEAK` bump: no public change. `SOVERSION` stays 0, and `find_package(glintfx 0.7)` finds it.

### Changed

- Build, test and CI work since `0.7.0.0`: a local check that runs only the tests a change touches, a lock of the package versions the CI installs, and new CI gates. How the library is built for you does not change.
- The 2D drawing code is reorganised inside the library: its OpenGL part has its own source file (`gl_frame_output`), and the storage of shape pixels has its own header (`shape_pixel_storage`). No public header was added or removed, and no behaviour changed.
- The comments and the static assertion messages of the public headers now cite the project rules as `GL-` instead of `L-`. Text only.

## [0.7.0.0] - 2026-11-26

This release is a `MINOR` bump while the project is pre-1.0, and `SOVERSION` stays 0: the 2D renderer now draws shapes, textures, images from an atlas and shadows, and four example programs show the public API at work. `find_package(glintfx 0.7)` finds this release; the installed CMake package refuses `find_package(glintfx 0.6)` against it (`SameMinorVersion`), so a consumer asks for `0.7`. A program built against `0.6` must be rebuilt: see "Changed".

This section covers what changed after `v0.6.1.0`.

### Added

- **Shapes in the 2D renderer** (`include/glintfx/draw2d/renderer_2d.hpp`). Besides rectangles and quadrilaterals, a frame can now hold triangles with a colour per corner (`fill_triangles()`, and `fill_indexed_triangles()` to share vertices), lines with a thickness and flat, square or rounded ends (`stroke_line()`), rectangle outlines centred on the edge, inside it or outside it (`stroke_rect()`), and filled or outlined ellipses, circles included, turned by any angle (`fill_ellipse()`, `stroke_ellipse()`). A thickness is in world units by default, so it follows the zoom of the batch transform, or in pixels, so it stays the same at every zoom. A half-transparent outline of a rectangle or of an ellipse covers each pixel once: no darker corner, no fold. The value types are in `include/glintfx/draw2d/vertex_2d.hpp`, `include/glintfx/draw2d/stroke.hpp`, `include/glintfx/core/segment.hpp` and `include/glintfx/core/ellipse.hpp`. Curves are drawn as straight segments, and the new field `curve_max_error_pixels` of `gltfx_renderer_2d_desc` (`include/glintfx/draw2d/renderer_2d_desc.hpp`) says how far from the true curve they may lie, in pixels: 0.25 by default; smaller is smoother and costs more triangles, and the number of segments of one curve has a ceiling whatever the value. `open()` refuses a value that is not a finite number greater than zero.
- **Textures** (`include/glintfx/draw2d/texture_2d.hpp`, `include/glintfx/draw2d/texture_2d_desc.hpp`, `include/glintfx/draw2d/texture_region.hpp`, `include/glintfx/core/image_view.hpp`). `create_texture()` makes a texture from pixels you already hold in memory, described by a `gltfx_image_view`: four 8-bit channels per pixel, sRGB-encoded or in linear light, with alpha straight or premultiplied, and rows that may be padded. The library reads the pixels only during the call and keeps its own copy; glintfx does not open or decode image files. Four calls draw with a texture: `draw_texture()` puts a region of it into a rectangle, mirrored if you ask and multiplied by a tint; `draw_texture_quad()` puts it into a free quadrilateral with projective interpolation, so the straight lines of the image stay straight inside a trapezoid; `fill_textured_triangles()` and `fill_indexed_textured_triangles()` draw triangles with a texel coordinate and a tint for each vertex. Texel coordinates have types of their own (`gltfx_vec2_texel`, `gltfx_rect_texel`), so a world rectangle passed where a texel rectangle is expected does not compile. You choose the `nearest` or the `linear` filter and how many reduced levels (mipmaps) a texture has, and the library computes those levels itself, in linear light. The linear filter blends neighbouring texels in linear light, and colours are kept premultiplied by alpha, so an edge between two colours does not come out darker and a transparent texel leaves no fringe. A texture made `updatable` can be changed in place with `update_texture()`, which also recomputes the reduced levels the change touches; it does not send the batch, so call `flush()` first if the pieces already submitted must keep the old content. A texture belongs to the renderer that made it and must be destroyed before that renderer; destroying it while a frame is open is safe, because the pieces already queued still draw with it.
- **A texture atlas** (`include/glintfx/draw2d/texture_atlas.hpp`, `include/glintfx/core/atlas_allocator.hpp`). `gltfx_texture_atlas` keeps many images in one texture. `add_image()` writes an image into a cell of its own and returns a receipt; `draw_atlas_image()` draws the image by that receipt, and images of one atlas drawn one after the other, with nothing between them, share one draw call; `region_of()` gives the place of the image for the other textured calls; `release_slot()` gives the cell back for a later image. The edge of every image is copied into a margin around it, so neither the linear filter nor the reduced levels make one image bleed into its neighbour, and `open()` refuses a margin too narrow for the reduced levels asked for. A receipt that is no longer current, or that belongs to another atlas, is refused by `draw_atlas_image()` and counted in the frame report, never drawn. Underneath, `gltfx_atlas_allocator` places rectangles inside a fixed area and takes the space back when they are released. It needs no graphics card, so you can also build a glyph cache or a sprite sheet of your own on it, and with the same version of the library the same calls give the same positions on every system and with every compiler. A full atlas answers with the new error code `no_free_space`, and a rectangle larger than the whole atlas with `invalid_argument`, so a loop that opens a new atlas whenever one is full never runs forever.
- **The contract for turning the images of a style sheet into textures** (`include/glintfx/draw2d/image_resolver.hpp`). glintfx never opens a file or decodes an image: when a style sheet names a picture with `url("...")`, it is your program that says which texture answers that text. You install the answer on a renderer with `set_image_resolver()`, as a `noexcept` function and a context of your own; the function receives the text exactly as the sheet wrote it, and returns a texture and a region of it, or no texture. Joining a relative address to the place of the sheet is up to you. Each renderer keeps its own resolver, and `set_image_resolver()` returns the one installed before. In this release no drawing call asks the resolver yet, so installing one changes nothing you can see.
- **Shadows and light for standing pieces** (`include/glintfx/core/light_2d.hpp`, `include/glintfx/core/projected_shadow.hpp`, `include/glintfx/core/light_tint.hpp`). `gltfx_project_directional_shadow()`, for a sun given by the direction its light comes from and its elevation, and `gltfx_project_point_shadow()`, for a lamp given by its position and its height, compute the shadow that an upright piece casts on the ground, as a quadrilateral whose corners are ordered so that the image of the piece lands on its shadow without swapping corners. They are pure functions that need no graphics card, and the same inputs give the same bits on the same binary. In the renderer, `fill_shadow()` draws such a quadrilateral as a shadow that darkens what is already drawn under it, and `draw_shadow_texture()` gives the shadow the silhouette of a texture, taken from its alpha. Between two barriers (`flush()` or `finish_frame()`), a pixel is darkened at most once, even where shadows overlap, until an opaque piece is drawn over it, and each ordinary run of pieces drawn after a shadow costs one more draw call. The colour of a shadow has no default: black with alpha `a` keeps `1 - a` of what is under it. Shadows use the stencil buffer of the surface: while the drawing between two barriers holds a shadow, that buffer is the renderer's, and on a surface with no stencil bits a shadow is refused by name. `gltfx_light_tint()` computes, for a list of points on the ground, the light that point lights (each with a linear or a smooth fall-off) and an ambient light put on them, for you to pass to the drawing as the colour or the tint of each vertex.
- **A fuller frame report** (`include/glintfx/draw2d/frame_2d_report.hpp`). Every new drawing call keeps the rule of the existing ones: it returns nothing, one call is one piece however many triangles it holds, and a refused call is refused whole and counted once, so one bad piece never stops the rest of the frame. `gltfx_draw_2d_refusal` has a new reason for each new way a call can be refused (for example `index_out_of_range`, `degenerate_quad` or `stale_region`), `gltfx_draw_2d_refusal_name()` gives the token of each, and `gltfx_frame_2d_report` has a counter for every reason; together they add up to `pieces_refused`. Two new counters show costs for you to measure, never promised as numbers: `texture_switches`, how many times the bound texture changed, and `shadow_segments`, how many times the stencil buffer was cleared for shadows. New values and counters are added at the end, never inserted or reordered.
- **Four example programs** (`examples/first_window/`, `examples/shapes/`, `examples/textures/`, `examples/sprite_shadows/`). Each one opens a window and draws one fixed scene in every frame through the public API alone, and the comment at the top of its source file is the lesson. `first_window` shows the window, its graphics context, the 2D renderer, the main loop and the draw layers; `shapes` shows every shape of one colour, the two units of thickness and the curve tolerance; `textures` shows the textured calls, both filters, reduced levels, transparency, a tint and an atlas; `sprite_shadows` shows a projected shadow, two overlapping shadows that darken once, and the silhouette of an image. They are built with the library when the new CMake option `GLINTFX_BUILD_EXAMPLES` is on. It is on by default only when glintfx is the top-level project, and off when you embed glintfx with `add_subdirectory` or `FetchContent`; the examples are never installed. Each program runs until its window is closed, or stops by itself after `N` drawn frames with `--frames N`. The scenes are placed in physical pixels and assume a display scale of 1.

### Changed

- **A program built against `0.6` must be rebuilt.** Two public structs gained fields at their end, so their size changed: `gltfx_renderer_2d_desc` (`include/glintfx/draw2d/renderer_2d_desc.hpp`) and `gltfx_frame_2d_report` (`include/glintfx/draw2d/frame_2d_report.hpp`). Before 1.0 the ABI can change in any release, which is what `SOVERSION` 0 means (see "Versioning and compatibility" in `README.md`). No public declaration was removed or renamed.
- **`fill_rect()` and `fill_quad()` refuse a piece that the batch transform takes out of range** (`include/glintfx/draw2d/frame_2d_report.hpp`). When a corner would land on a pixel coordinate larger in magnitude than the drawing program can hold (about 1.7e38), or when the batch transform itself holds a value that is not a finite number, the piece is refused and counted as `pixel_position_out_of_range`, as for every new drawing call. A piece that is only outside the surface is still drawn, and covers no pixel.
- **`gltfx_err_code` has a new value, `no_free_space`** (`include/glintfx/core/err_code.hpp`): a store of fixed size has no free place of the size asked for now, and releasing what it holds can make room. It is not a lack of memory, which stays `out_of_memory`. The texture atlas is the first to return it.
- **After `flush()` and `finish_frame()`, the renderer also leaves the stencil state that OpenGL starts with** (`include/glintfx/draw2d/renderer_2d.hpp`): the function `ALWAYS` with reference 0, the operation `KEEP`, and every bit writable, on both faces. If your own GL code uses the stencil buffer, write what you need again after a barrier that closed a drawing with shadows: that drawing cleared the buffer and left its marks there.
- **A frame presented with nothing drawn in it now has a written contract** (`include/glintfx/platform/gl/context.hpp`, item 2 of its top comment, and `include/glintfx/platform/loop/loop.hpp`). Its content is undefined, and the system may refuse to present it: some drivers do and some do not, so the same program can behave differently on two machines. A refusal is an ordinary `platform_failure` error, with `rejected_value()` naming the call that refused, and it is never reported as `presented`; the context stays usable, and `gltfx_loop::run()` ends with that error as it came. glintfx never draws on your behalf to avoid the refusal: draw in every frame you present, and a clear is enough.
- **`include/glintfx/platform/asset/file.hpp` and the headers under `include/glintfx/gfss/` are now marked experimental.** No function, type or layout in them changed. They are now documented as outside the compatibility contracts of the rest of the public API, so a later release may change or remove them without a `MAJOR` bump. One promise stays: a numeric property identity already published in `include/glintfx/gfss/property.hpp` keeps its meaning. See "Status" in `README.md`.

### Fixed

- **On Windows, the window now appears on the screen** (`include/glintfx/platform/gl/context.hpp`). In `0.6.1.0`, nothing in the library showed it: it stayed invisible, while `swap_buffers()` still answered `presented`. Now the first frame that is presented, and not skipped, shows the window once, as on Linux (Wayland), even when the program was started with a request to hide its window, and a window that was never shown is not taken for a hidden one. Whether it also gets the keyboard focus is the system's decision.
- **On Linux (Wayland), the window now acknowledges every request of the compositor**, such as a new size, fullscreen, or becoming the active window, in the frame that answers it. Before, only the first request was acknowledged: a compositor may then not treat the window as maximized or fullscreen, and a strict one may end the connection. A request that changes the size is acknowledged with the first frame drawn at the new size. No public function changed.
- **On Linux (Wayland), a failed request for the compositor's "ready for the next frame" signal no longer holds up the next frame.** When that request could not be made, because memory ran out inside `libwayland-client`, the next present waited for a signal that was never asked for until its time ran out, and came back as `skipped_hidden`. It now waits only for a signal that was requested, and the library sends the warning `frame_callback_request_failed` to the log sink, once for each run of such failures.

## [0.6.1.0] - 2026-10-10

This release is a `PATCH` bump: one fix, no new feature, no change to the API or the ABI. `find_package(glintfx 0.6)` keeps finding it, and `SOVERSION` stays 0.

### Fixed

- **On Linux (Wayland), the window no longer freezes on its first frame (`WL-FRAME-ORDER`).** Since `0.4.0.0`, a program that presents through a `gltfx_gl_context`, whether it calls `present()` itself or lets the main loop do it, showed its first frame and then never showed another one: every later present came back as `skipped_hidden` without reaching the screen, and with vsync on each of those presents spent the full 100 ms wait first. The library asked the compositor for its "ready for the next frame" signal only after that frame had already been handed over, so the signal never came. The request now travels with the frame it belongs to, and the wait ends as soon as that signal arrives, within the same 100 ms budget. Windows was not affected. If you use `0.6.0.0`, this release changes nothing else; if you pinned `0.4.x` or `0.5.x`, read the `[0.6.0.0]` section below before moving, because `find_package(glintfx 0.5)` no longer finds `0.6`.

## [0.6.0.0] - 2026-10-06

This release is a `MINOR` bump while the project is pre-1.0 (`SOVERSION` stays 0): the 2D drawing surface is new, and the installed CMake package now refuses `find_package(glintfx 0.5)` against it (`SameMinorVersion`), so a consumer asks for `0.6`.

This section covers what changed after `v0.5.2.0`. The sections for `0.4.1.0` through `0.5.2.0` below were written afterwards, on 2026-10-11; those releases shipped without an entry.

### Added

- **2D drawing: filled rectangles and quadrilaterals, drawn into a `gltfx_gl_context` (`R2D-BATCH`).** `include/glintfx/draw2d/renderer_2d.hpp` is the new public surface (five headers under `include/glintfx/draw2d/`). A frame is `begin_frame()`, any number of `fill_rect()` and `fill_quad()` calls, then `finish_frame()`. Pieces are gathered into as few draw calls as the order you asked for allows, and a draw layer lets you say which piece paints over which.
- **Positions are world positions with one transform per batch.** With no transform a world position is a physical pixel position (origin at the top left, y grows down); with `begin_batch(transform)` the transform applies to every piece until the next batch. Two rectangles that share an edge cover each pixel along it exactly once. The transform is applied in double precision, so a camera far from the origin does not make pieces shimmer.
- **A problem is reported once, when the frame ends.** The drawing calls return nothing; `finish_frame()` hands back one report of what was refused or failed, so a single bad piece never stops the rest of the frame.
- **A suggested graphics preset, handed over and never applied behind your back (`GFX-PRESET`).** Reading the new `suggested_preset` option tells you which of power saving, balanced or performance fits this machine right now; the new `auto_choice_reason` option says why (on battery, software renderer, shared GPU, dedicated GPU, unknown GPU), and the new `power_source` option reports mains, battery or unknown. Reading never changes anything. Setting `preset` applies every row of that preset at once, or none of them, and `automatic` is a shortcut for "apply the suggestion of this moment". `gltfx_gfx_preset_row_count()` and `gltfx_gfx_preset_row_at()` let you read the rows of a preset and decide on your own side what to apply. Named constants (`k_gltfx_preset_*`, `k_gltfx_vsync_*`, `k_gltfx_power_source_*`, `k_gltfx_auto_choice_reason_*`) mean no consumer has to write a bare number, and those numbers are part of the data contract: a number is never reused for another meaning.

### Fixed

- **The sRGB framebuffer now works on Linux (Wayland/EGL).** Asking for an sRGB surface had never taken effect there, because the request was made at a place the driver ignores it. It is now made on the surface itself, and read back live.
- **On Windows, an sRGB request is decided by what the system actually reports (`D-SRGB-2`).** The window's pixel format selection now reads the system's own extension list and refuses by name when sRGB is not available, instead of announcing a support that was not applied. A request the system cannot honor now says so.
- **`extension_token` tells upper case from lower case**, as the extension lists of the graphics drivers do; before, a differently cased token could be taken for another one.

### Changed

- **The `index` parameter of `gltfx_gfx_option_at()` and of `gltfx_gpu_list::at()` is renamed** (`index_in_table`, `enumeration_position`). Positional calls compile and behave as before; only the documentation reads differently.

### Infrastructure

- **A test with two windows in one process** proves that drawing goes to the context you meant even when another context was current just before each entry point.
- **The check that compares the published headers against their frozen text no longer fails on Windows**, where the checkout has CRLF line endings: line endings are normalized before comparing.
- **A registry-order check at compile time** rejects a removed or out-of-order option row, and the 2D drawing code was split so no function is above the project's size limit.
- **The local mirror of the CI (`tools/preci.sh`)** times every stage, compares each test against the last green run, and turns on `ccache` by itself with its state always printed. The CI itself is split per operating system.
- **The adversarial reviews of the sRGB work, of the 2D drawing and of the preset** (each executing mutants against the tests) are versioned under `docs/`.

## [0.5.2.0] - 2026-09-30

*Written on 2026-10-11, after the release, from the tag's own message and the commits it marks.*

This release is a `PATCH` bump: one fix you can observe, no new feature, no change to the API or the ABI.

### Fixed

- **On Linux (Wayland), a graphics context whose connection to the compositor has failed now refuses cleanly, every time (`EGL-DEAD-DISPLAY-GUARD`).** Once that connection has failed, `make_current()` and `swap_buffers()` return `platform_failure`, and keep returning the same error on every later call, without reaching the graphics driver. `os_error_code()` carries the system's error number. When the compositor raised a protocol error, `rejected_value()` names the protocol interface it rejected, such as `wl_surface`; otherwise it is empty. Destroying the context still works normally afterwards. Windows has no such connection and is not affected.

### Infrastructure

- The project's own test tooling now runs commands under a ceiling on how many processes they may create (`tools/contido.sh`), so a runaway test can no longer exhaust the machine.
- A comment in a public header that claims a behaviour is the same on both systems, or was measured, must now name the test that shows it; a gate rejects a claim without one.

## [0.5.1.0] - 2026-09-24

*Written on 2026-10-11, after the release, from the tag's own message and the commits it marks.*

This release is a `PATCH` bump: one fix, no new feature, no change to the API or the ABI.

### Fixed

- **On Linux (Wayland), the wait for the compositor now tells a closed connection apart from "nothing to read yet", so a compositor that goes away is reported as a connection failure when reading, not only when writing.** Before, the wait could take a closed connection for "nothing to read yet". The wait now checks the connection itself, not only that the process exists. Messages the compositor sent before closing are still delivered first, so the failure appears on a later call. This is proven by a unit test of that decision; a real compositor closing the connection does not reach that branch in the live test, so no end-to-end run shows it yet.

### Infrastructure

- When glintfx is cross-compiled (for example, built for Windows from Linux), the build-time OpenGL code generator is now built for the machine running the build, not for the target.
- The gate that keeps the library's layers apart now also covers the style-sheet code.
- Before a container test starts, the CI now waits until the compositor inside the container is ready, not only until its process exists.

## [0.5.0.0] - 2026-09-22

*Written on 2026-10-11, after the release, from the tag's own message and the commits it marks.*

This release is a `MINOR` bump while the project is pre-1.0 (`SOVERSION` stays 0). The installed CMake package uses `SameMinorVersion`, so `find_package(glintfx 0.4)` does not find this release: ask for `0.5`. No public header changed.

### Added

- **A complete reader for gfss style sheets, inside the library (`GFSS-SHEET-PARSE`).** It reads a whole sheet, recovers rule by rule from a broken rule instead of giving up on the sheet, and dispatches at-rules. It is not reachable through the public API yet: no public function returns a parsed sheet.
- A rule that uses the `:placeholder-shown` selector is now refused when a sheet is read, instead of being accepted with no way to ever match.

### Fixed

- **On Linux (Wayland), a slow write to the compositor no longer closes the connection (`WL-WRITE-TIMEOUT-NAO-FATAL`).** If the compositor was too busy to accept data within the time the library chose to wait, the library treated it as dead and closed the connection, which ended the window. It now keeps waiting, as the libwayland documentation asks and as GLFW and SDL do. Only a broken socket is still treated as fatal.

## [0.4.2.1] - 2026-09-19

*Written on 2026-10-11, after the release, from the tag's own message and the commits it marks.*

This release is a `TWEAK` bump: no product code changed, and the library you build is the same, byte for byte, as `0.4.2.0`.

### Infrastructure

- The PowerShell syntax check of the Windows scripts now runs on the CI server; before, it existed but was never executed there.
- A gate now watches the project's audit manual for stale statements, and another checks the README's Windows build instructions against the CI file they describe.

## [0.4.2.0] - 2026-09-19

*Written on 2026-10-11, after the release, from the tag's own message and the commits it marks.*

This release is a `PATCH` bump: a fix in how errors are copied, no new feature.

### Fixed

- **When memory runs out, glintfx returns an error instead of ending your program (`ERR-COPY-FIX`).** Copying a `gltfx_err` that carried diagnostic details, such as a path or a rejected value, allocated memory. Inside functions that promise never to throw, a failed allocation ended the consumer's process, on every platform and in Release builds too. The diagnostic details are now shared between copies instead of duplicated, so copying an error no longer allocates, and copy and assignment are now `noexcept`. The size of `gltfx_err` stays two pointers, and on Windows no exported symbol was renamed (checked there with `dumpbin`).

### Infrastructure

- A gate now reads, from the header itself, whether copying `gltfx_err` is `noexcept`, and rejects code that allocates inside a `noexcept` function without protection.

## [0.4.1.0] - 2026-09-18

*Written on 2026-10-11, after the release, from the tag's own message and the commits it marks.*

This release is a `PATCH` bump: behaviour fixes, no change to any public type, signature or layout.

### Fixed

- **Several public functions no longer end your program when memory runs out.** Among them: `gltfx_gl_context::open()`, `gltfx_gpu_enumeration::query()` on Windows, looking up an OpenGL function by name, and finding the graphics card's device on Linux. This affected every platform.

### Infrastructure

- The style engine's selector matching (specificity, all the combinators, and the shorthand properties of the first version) was completed inside the library. None of it is reachable through the public API yet.
- A gate that finds memory allocation inside `noexcept` functions without protection now runs in CI.

## [0.4.0.0] - 2026-09-15

### Changed (Breaking)

- **The main loop's callbacks (`gltfx_loop_callbacks::on_frame`/`on_render`/`on_event`) are now a plain `noexcept` function pointer plus an opaque `void *context`, never `std::function` (`LOOP-CALLBACK-THROW`).** Code that passed a lambda with captured state, or a function not declared `noexcept`, stops compiling at the exact line that assigns it - it never compiled correctly before either: `std::function` erased the `noexcept` guarantee, so a throwing callback had nothing in the type system stopping it, and the resulting exception crossing `gltfx_loop::run()`'s own `noexcept` boundary ended the consumer's process with no diagnostic from this library at all. See `docs/api-conventions.md` R10 for the full four-layer contract this closes, including what none of the four layers can do for a consumer.
- **This confesses something the project owes its consumers, not a new change:** the type change above already shipped, silently, inside `v0.3.8.0` (13/09/2026) - the commit that made it (`51af0d3`, `LOOP-CALLBACK-THROW` S1a) is an ancestor of that tag, and that tag's own `[0.3.8.0]` section below does not mention it (measured: zero occurrences of `callback`/`noexcept`/`breaking` in that section). A consumer who updated to `v0.3.8.0` and found their build broken was given no warning why. `v0.3.8.0` itself is not rewritten - a published tag never is (`GODS_LAWS.md` L-25) - this entry is the announcement that should have shipped with it, made here instead, on the first release afterward.

### Added

- **`gltfx_loop::set_callbacks()` plus a no-argument `run()` (`LOOP-CONTEXT-OWNERSHIP`):** a second way to hand the loop its callbacks, alongside the existing `run(callbacks)`, so the SAME callbacks can survive across repeated `run()` calls instead of being destroyed at the end of every one.
- **Optional ownership of the callbacks' own context (`LOOP-CONTEXT-OWNERSHIP`):** `destroy_context`, a field of `gltfx_loop_callbacks` that was already frozen in the ABI, is now honored - nullptr keeps the context **borrowed** (the consumer owns it, as before), a non-null function means the context is **handed over** and this library destroys it, through that function, exactly once, on every path out (including error and refusal).
- **`include/glintfx/platform/loop/loop_bind.hpp` (`LOOP-CALLBACK-BIND`):** `gltfx_bind_loop_callbacks<&Type::on_frame, &Type::on_render>(object)` (borrow) and `gltfx_adopt_loop_callbacks<&Type::on_frame, &Type::on_render>(heap_object)` (hand ownership over) - header-only, zero-cost helpers so a consumer with an object-and-method pair never has to hand-write the two thunks themselves. Both refuse, at compile time, a method that is not `noexcept`, or a temporary object.
- **`include/glintfx/platform/loop/loop_context_mark.hpp` (`LOOP-CONTEXT-MARK`):** an opt-in base class a consumer's own callback-context type can inherit from to get a liveness mark, checked by `loop_bind.hpp`'s own thunks in a build without `NDEBUG` (Debug), that stops the process deterministically, with a message naming the mistake, instead of calling through an object whose destructor already ran. Zero cost in Release (`-DNDEBUG`, this project's own default), proven by size.

### Fixed

- **A consumer that VETOES the system's close request no longer loses the frame-rate cap and the hidden-window sleep, forever (`LOOP-CLOSE-LATCH-SPIN`).** Once a close was requested, every subsequent `step()` spun without ever waiting again - burning battery and CPU on the consumer's own machine for as long as the process ran - because the request is a one-way latch (`window_state.hpp`), and the loop used to gate both waits on it. The read that caused this is gone; ending the loop on the non-veto path was already handled elsewhere.
- The first tick a loop delivers now reports `elapsed == 0`, as the header always promised; before, it reported the wall time between `gltfx_loop::open()` and the first `step()` - the consumer's own loading time - clamped to 250 ms, which reached the consumer's first physics integration as one large step. Found live on 13/09/2026 by `loop_parity_test` (`LOOP-FIRST-TICK-ELAPSED`).
- **`frame_rate_cap` now actually holds past the first tick, on both platforms.** `frame_cap_schedule::plan()` could round a sub-millisecond remainder down to 0 - the same value it uses to mean "deadline reached" - so a consumer's cap held for one tick and then the loop ran free for the rest of the session. Found live on Windows on 15/09/2026, the first time this project ever measured `frame_rate_cap` against a real, visibly-drawing window; fixed at the one place the ambiguity lived, and proven fixed live on that same system (`gh run view 34975391524`).
- **A minimized window's reported CPU cost on Windows was the instrument, not the loop.** `loop_hidden_test` had measured it with `std::clock()`, which the Microsoft C runtime documents as wall-clock time on that compiler, not processor time; a hidden window was already sleeping correctly. Replaced with `GetProcessTimes()`, gated behind a calibration cell so a future blind instrument cannot pass silently again.

### Infrastructure

- **`loop_engine_test`:** the main loop's own engine (`loop_step()`/`loop_present()`/`loop_run()`, `src/platform/loop/loop_engine.hpp`) gets its first callers in this repository, exercised directly against test-only doubles, needing no operating system at all.
- **`tests/parity/loop_parity_test.cpp` and `tests/loop_hidden_test.cpp` (`LOOP-RUN` fatia 8):** the first tests that call `gltfx_loop::open()`/`step()`/`present()`/`run()`/`set_callbacks()` through the public API alone, against a real display, window and graphics context - run against a real compositor inside this project's isolated Linux container, and executed by a server as a Windows `ctest` target for the first time on 15/09/2026 (`gh run view 34975391524`).
- **`tests/tools/check_loop_callback_truths.py`:** a gate that a documented truth about the callback contract (`docs/api-conventions.md` R10) actually appears, verbatim, in the comment immediately above the symbol it describes - a passage rewritten for readability cannot silently drop what it promised.

## [0.3.8.0] - 2026-09-13

### Added

- A memory-allocation leak counter for the eighteen test fixtures that run inside the isolated Wayland container (`CONTAINER-LEAK-COUNTER`), closing a gap where the container's own memory-safety instrumentation (AddressSanitizer's leak detector) is disabled there and fails silently: a classifier that decides, purely by the calling stack frame, whether a live allocation came from this library's own code or from a third-party library (`tests/container/alloc_counter_classify.{hpp,cpp}`); a hook that replaces the global `operator new`/`operator delete` inside each fixture binary and reports the result at process exit (`tests/container/alloc_counter_hook.cpp`); and the script that applies the pass/fail criterion against that report - zero live blocks attributed to this library's own code, third-party blocks measured and published but not yet judged (`tests/container/check_alloc_report.sh`). Two new steps run in both legs (`plain`, `asan`) of the `wayland-container` CI job: a check that every fixture binary actually carries the counting symbol before any fixture runs, and the report-verdict check after all eighteen have run. The gate was proven catching a real regression on the CI server itself (a fixture rebuilt without the counting hook), not only in a local rehearsal.
- `tests/container/exec_fixture.sh`: the atom the `wayland-container` job now uses to run every one of its fixtures, printing the exit code and, when the process died by signal, the signal name, before any of the fixture's own captured output reaches the log - a fixture killed by a signal no longer hides its own verdict behind unrelated driver noise printed earlier in the same output.

### Infrastructure

- The `wayland-container` CI job gained a second leg (`asan`) that runs the same eighteen fixtures under AddressSanitizer/UndefinedBehaviorSanitizer: the only fixtures in this project that exercise a real compositor, window, and graphics context now run with memory-safety instrumentation too. Total CI jobs: 22 to 23.

### Fixed

- The library's own declared version (`project(VERSION)` in `CMakeLists.txt`, and everything generated from it: the version macro a consumer reads at compile time, and the packaging files a packager reads) now matches the latest published tag. From v0.3.1.0 through v0.3.7.0 the declaration itself had stayed at `0.3.0.0`, so a consumer building against any of those seven tags was told `0.3.0.0` by the library, never the real version it actually received. The declaration is bumped again here, from `0.3.7.0` to `0.3.8.0`, to keep matching this tag.

## [0.3.7.0] - 2026-09-10

### Changed

- **Breaking:** `gltfx_rslt<T>::error()` and `gltfx_rslt<void>::error()` are renamed to **`err()`** (decision of the project leader, 2026-09-09). A translation unit that defines `ERROR_CONTEXT_MACROS` before including `<attr/error_context.h>` (libattr, Linux) turns `error` into a function-like macro - `r.error()` was reachable by it; `err()` is a different token that macro never touches. The static factory `gltfx_rslt<T>::err(gltfx_err)` is unaffected - it is now overloaded by arity with the renamed accessor (`err(gltfx_err)` versus `err()`), the same pairing shape Rust's `Result::err()`/`Err(...)` already uses. Every `gltfx_err error` parameter that carried the same word is renamed to `failure` alongside it. See `docs/api-conventions.md` R6 for the full rationale and the rule this adds: a public method or parameter name never coincides with a system macro.

### Fixed

- **Windows raw input no longer competes with the consumer for the single process-wide registration slot.** Previously, a consuming application that registered its own raw input silently disabled this library's own device-change notification, and closing this library's window silently disabled the consumer's raw input; two windows opened by this library in the same process could also steal the registration from each other. Replaced by a per-window device-interface notification, verified on a real Windows machine.
- **A defect that could crash the consuming process, on both Windows and Linux, is fixed.** Nine internal objects that hand their own address to the operating system for a later callback (the display, window, seat, and graphics-context adapters on both platforms) could still be moved in memory afterward, leaving the operating system holding a dangling address into freed memory. They are now pinned in place from construction onward. Verified by an adversarial review that deliberately reintroduced the mutation past both gates guarding it and confirmed both catch it; the public API surface is unchanged.
- On Windows, `gltfx_gl_context::swap_buffers()` could report a stale system error code left behind by an earlier, unrelated, successful call, instead of the real cause of a failure (or no error at all). All nine fallible Win32/WGL calls in the graphics-context adapter now clear the system error code immediately before the call, matching a convention the window and display adapters already followed.

## [0.3.6.0] - 2026-09-09

### Infrastructure

- The style-sheet declaration-block reader (`gfss` internal groundwork; there is still no public styling/layout API yet): reads a block of style declarations with per-declaration recovery on invalid input, covering the value contract of all 104 registered properties, eleven accepted shorthand properties, ten rejected shorthands that name the longhand properties replacing them, and the three CSS-wide keywords (`initial`, `inherit`, `unset`).

### Fixed

- 102 of those 104 properties had no real test protection: the test meant to guard them compared the parser's output against the same table that fed the parser, so a wrong value placed in that table would agree with itself forever. Replaced with an independent oracle read from the versioned specification document.

## [0.3.5.0] - 2026-09-09

### Added

- `glintfx::gltfx_log_severity`, `glintfx::gltfx_log_value`, `glintfx::gltfx_log_field`, `glintfx::gltfx_log_event`, `glintfx::gltfx_log_sink` / `gltfx_log_set_sink()` / `gltfx_log_get_sink()` (`include/glintfx/core/log/`): the structured-log receiver. A consumer registers one callback (a plain function pointer plus an opaque context, never `std::function` - it can be replaced from any thread at any time) and receives events made of a numeric severity, a stable category, a stable event name, and typed `(name, value)` fields - never a pre-formatted sentence in any language. No sink registered means silence: nothing is written anywhere by default. The library's own first real emission, `gpu_kind_resolved` (`kind`/`path` fields), fires once when the OpenGL context adapter (both Wayland/EGL and Win32/WGL) resolves which kind of GPU it is running on, proved end to end against a real Wayland compositor.

### Infrastructure

- A local CI-mirror gate now links all 14 Win32 build targets against the real Microsoft `cl.exe`, with the target list itself derived from CMake rather than kept by hand, and was proved red against a known-broken commit before being trusted.

## [0.3.4.0] - 2026-09-09

### Infrastructure

- The style-sheet property registry (`gfss` internal groundwork; no public API yet): 104 CSS properties recognized by name, each entry cross-checked by hand against the external W3C specification that names them. A new property is always appended at the end, never renumbered - a rule proved by four deliberate sabotage attempts that reordered two existing entries, all four caught.

### Fixed

- Documentation had described this registry as holding "~57 properties"; corrected to the real count of 104 (the registry itself was already right, the prose describing it was not).

## [0.3.3.0] - 2026-09-08

### Fixed

- **Critical, visible to any consumer using the style-sheet selector parser:** the CSS `:nth-child(odd)` keyword was translated to the coefficients that match only the very first element, instead of every second element starting at the first (CSS Syntax Module Level 3, section 6.2). A style sheet using `:nth-child(odd)` selected one element instead of half of them, with no warning. The neighboring `:nth-child(even)` keyword was already correct; this was an isolated mistake, not a systemic one. Found and fixed by test-driven development: the two pre-existing tests were seen failing red before the one-line fix, one of them because it had recorded the same wrong value the implementation produced as its own expected value, the other because it only exercised the two positions where the wrong and right answers happen to coincide.

## [0.3.2.0] - 2026-09-08

### Fixed

- On Windows, the packaging-validation step that talks to a real `pkg-config` reader had been silently failing with an empty error message: Strawberry Perl installs a bare Perl script and its `.bat` wrapper under the same name in the same directory, and CMake's `find_program()` never tries the `.bat` suffix on Windows, so it found the script that cannot run directly and the reader process never started. The search now also tries `pkg-config.bat` / `pkgconf.bat` first on Windows. This step still only warns, it never fails the build; the project leader retains the decision to make it fatal.

### Infrastructure

- A test that used to only ever expect the warning above now measures the real reader's answer on whichever host runs it. `pkgconfig_test`, which was taking 91 to 115 seconds against a shared 120-second timeout on every Linux target, was given its own measured timeout.

## [0.3.1.0] - 2026-09-08

*This tag exists because v0.3.0.0 was published while wave W6b was still open, using a green CI run as the closing criterion when the wave's own plan defined a different one; the project leader ordered the real closeout marked separately, without retracting v0.3.0.0.*

### Fixed

- The public "current status" section of the documentation is rewritten to describe effects rather than implementation details, and is now checked by its own gate so it cannot drift out of date again.
- A mutation test against the window `ack_configure` handshake, run against a real Wayland compositor in two isolated containers, produced a result opposite to what was expected: neither a newly written test nor the pre-existing one catches a reintroduced defect there. The pre-existing test's claim of coverage is not retired; it is now tracked as a high-priority open item instead.

### Known limitations

- The main loop (`gltfx_loop`) still has no implementation on the trunk; a facade for it exists on a branch, not yet through adversarial review.
- The default graphics option is accepted by the public API but silently has no effect yet. This is now stated in the public documentation itself, with a tracked item to close the gap.

## [0.3.0.0] - 2026-09-08

### Added

- `glintfx::version`: the library's own version, as a value type with four components (`major_version`, `minor_version`, `patch_version`, `tweak_version`), matching the `vMAJOR.MINOR.PATCH.TWEAK` tag scheme.
- `glintfx::gltfx_err` / `glintfx::gltfx_rslt<T>`: the public error-handling types. Every fallible public function returns `gltfx_rslt<T>` (`gltfx_rslt<void>` when there is no success value); no exception crosses the public API. Full contract, including the read-wrong-value precondition and the name-collision audit, in [`docs/api-conventions.md`](docs/api-conventions.md).
- `glintfx::gltfx_rgba` / `glintfx::gltfx_rgba8`: the color value type, frozen at four 32-bit floats (`red`, `green`, `blue`, `alpha`), alpha inside, straight (never premultiplied), with the canonical numbers being linear light rather than the display-encoded byte a monitor receives. `gltfx_rgba8` is the display's own 8-bit-per-channel format. `gltfx_rgba_from_srgb8()` and `gltfx_rgba_to_srgb8()` round-trip between the two; `gltfx_rgba_premultiplied()` computes the transient premultiplied form. See the header comment in `include/glintfx/core/color.hpp` for the six binding decisions this type answers to, and why the linear-light choice is the one a consumer is most likely to get wrong silently (it changes what a rendered image looks like, with no compile error to catch it).
- `glintfx::gltfx_display` / `glintfx::gltfx_window` (`include/glintfx/platform/window/`): a real, working connection to the display server and a real, visible window opened on top of it, on both Linux (Wayland) and Windows (Win32), through the exact same public API on both. A consumer can open a display, open a window against it, read its size two different ways (window-system units and framebuffer pixels), read whether it is active, maximized, fullscreen or suspended, change its title, and pump the system's own events once per frame. There is still no way to draw into that window, and no input event delivery yet. Exactly which effects are proven identical on both platforms today, and which are still only measured, is tracked row by row in [`docs/window-portability-matrix.md`](docs/window-portability-matrix.md).
- `glintfx::gltfx_gl_context` (`include/glintfx/platform/gl/context.hpp`, `gfx_option.hpp`, `gpu.hpp`): the public shape of an OpenGL 3.3 core graphics context opened over a window, backed by a real platform adapter on both systems (`src/platform/wayland/egl_context_adapter.cpp`, `src/platform/win32/wgl_context_adapter.cpp`). `open()`, `make_current()`, `swap_buffers()`, `proc_address()`, `set_option()`/`option_support()` and `gpu()` are exercised for real, through the public API alone, on both platforms, by `tests/parity/gl_context_parity_test.cpp`. Exactly which effects that test asserts equal on both systems, which it only measures without asserting, and which are not yet exercised at all, is tracked row by row in [`docs/gl-loop-portability-matrix.md`](docs/gl-loop-portability-matrix.md).
- `glintfx::gltfx_loop` (`include/glintfx/platform/loop/loop.hpp`): the public shape of the main loop every consumer will eventually organize a frame around (one call that pumps events, ticks time and presents; or three separate calls for a consumer with its own loop shape) is frozen, with its guarantees written down in the header itself. **Not implemented yet** - the header declares the surface, not a working implementation, so calling it does not yet produce a running program.
- `glintfx::gltfx_vec2_world` / `gltfx_vec2_screen`, `gltfx_rect_world` / `gltfx_rect_screen`, `gltfx_transform`, `gltfx_angle`, `gltfx_mat3`, `gltfx_lerp()` (`include/glintfx/core/{vec2,rect,transform,angle,mat3,interpolate}.hpp`): the library's 2D math value types, frozen against four decisions the project leader ratified on 05/09/2026. World positions and measures (`gltfx_vec2_world`, `gltfx_rect_world`, `gltfx_transform`) use double precision, so a large map's coordinates keep their exactness; screen positions and measures (`gltfx_vec2_screen`, `gltfx_rect_screen`) use single precision, as does the one matrix that reaches the graphics card (`gltfx_mat3`), built once per frame by `gltfx_mat3_from_transform()` (scale, then rotation, then translation). An angle is its own type (`gltfx_angle`), never a bare number, so mixing degrees and radians is a compiler error instead of a silently crooked picture. A rectangle is a corner plus a size, never two opposite corners. `gltfx_lerp()` uses the interpolation form that is exact at `t == 1`, unlike the naive `a + t * (b - a)`.
- `glintfx::gltfx_duration` (`include/glintfx/core/time.hpp`): elapsed time and duration reported as an exact integer count of a tiny unit that never accumulates error, alongside a ready-made conversion to seconds - the project leader's decision of 27/08/2026, chosen over decimal seconds as the primary form specifically because that drifts over the hours-long runtime a game sits in.
- `glintfx::gltfx_fixed_step` (`include/glintfx/core/fixed_step.hpp`): the optional fixed-timestep accumulator a consumer reaches for when it wants a constant physics/game-rule step instead of the loop's own raw, variable frame time. Deliberately not something the loop itself imposes: which `dt` the physics uses is an application rule, not a framework concern, and forcing an accumulator on every consumer would tax one that only animates a UI and never wanted it.
- `glintfx::gltfx_load_file_bytes()` (`include/glintfx/platform/asset/file.hpp`): the "path to bytes" atom. Reads a file, resolves and classifies the path, and reports failure through `gltfx_rslt<T>`, with no cache of its own, on purpose - choosing how to cache a loaded asset would impose this project's own policy on every consumer.
- The `glintfx::gfui` node-view contract (`include/glintfx/gfui/node_view.hpp`): the eight-fact contract a consumer implements so the future style/layout engine can see their own UI tree, with nothing renamed or reordered from what it asks. Documented in depth in [`docs/node-view-and-matching.md`](docs/node-view-and-matching.md).

### Infrastructure

- CMake build (shared library by default, static via `-DBUILD_SHARED_LIBS=OFF`), an install target with a CMake package (`find_package(glintfx)`) and a pkg-config module (`glintfx.pc`), and support for embedding by source (`add_subdirectory`/`FetchContent`). Reference: [`PACKAGING.md`](PACKAGING.md).
- Continuous integration across five platforms (Fedora, Ubuntu, Arch Linux, CachyOS, Windows), each built and tested in both shared and static mode. The Windows job now runs at the same depth as the Linux jobs: license-header coverage, public-header hygiene, static analysis (`clang-tidy` against `src/platform/win32/`), a dedicated AddressSanitizer run, and inspection of the real compiled binary's own imports and exports.
- A `parity` CI job that unions the real `ctest -N` inventory every Linux and Windows job produced and fails on any test name present on one system and missing on the other, unless it is a declared, tracked exception (`tests/parity_aliases.txt`, `tests/parity_exceptions.txt`).
- A Wayland protocol binding (`xdg-shell`, generated by `wayland-scanner` at build time), linked into the library target on Linux. Internal plumbing only: no window, event loop, or rendering is built on it yet.
- A CI gate that fails the build when a tracked source or build file is missing its `SPDX-License-Identifier: AGPL-3.0-or-later` header, so the license stated in [`LICENSE`](LICENSE) actually covers every file a consumer receives, not just the ones a human remembered to mark.
- A pkg-config validation step that runs on every `cmake --install`, not only in this project's own CI: it confirms the installed `glintfx.pc`'s `includedir`, `libdir`, and every `-I`/`-L` token it emits actually resolve on the machine doing the install, catching a broken packaging layout before a packager's own consumer ever tries to build against it. Built on CMake's own native pkg-config format parser (`cmake_pkg_config()`), which raised this project's declared CMake floor to 4.1. `glintfx.pc` is now installed on Windows too, not only on Unix; see "Packaging on Windows" in `PACKAGING.md` for what is and is not guaranteed there specifically.
- A dedicated CI job builds and links glintfx with Clang, alongside the existing GCC and MSVC jobs. Unit tests only for now: two test-only consumption gates (not glintfx's own source or headers) make a GCC-specific assumption that does not hold under Clang; tracked as open findings in [`TODO.md`](TODO.md).
- A GL 3.3 core function loader (`glintfx::render::load_gl_functions`), generated at build time from the OpenGL API registry rather than a hand-maintained list of prototypes. Internal plumbing only: nothing in this loader is part of the public API. See the "Third-party" section below for the one exception this required to the project's usual zero-dependency policy.
- A style-sheet tokenizer and closed-vocabulary token/value/property/keyword scanner for a future style/layout engine (`include/glintfx/gfss/`). Internal groundwork only: there is no public API for styling or layout yet, other than the `gfui` node-view contract listed above.
- A dedicated container image with the real Microsoft `cl.exe` (`tools/msvc-container/`), used to cross-check claims about MSVC behavior against the actual compiler rather than assumption.

### Third-party

- `third_party/khronos/gl.xml`: the Khronos Group's own OpenGL API registry, vendored verbatim under its own Apache-2.0 license (this project's only vendored third-party file). See [`third_party/khronos/README.md`](third_party/khronos/README.md) for the full provenance record and why this one case needed an exception to glintfx's own zero-dependency policy.

## [0.2.0.0] - 2026-09-05

The first tagged version of glintfx. It marks the point where all five supported platforms were first proved equal: 21 of 21 jobs green on Fedora, Ubuntu, CachyOS, Arch, and Windows, in both build modes, plus static analysis, the sanitizer run, debugger checks, a second compiler, an isolated container test, and the license-header gate.

### Fixed

- On Windows, reading a file could report success while handing back a truncated buffer if the read failed partway through: a consumer asked for a file, received half of it, and was told everything went fine.
- The staged install-verification check constructed a path layout impossible on the platform it ran on, rejecting a correct installation and suggesting a packager disable its own validation.
- Mixing an absolute directory with a relative one produced a descriptor that sent a consumer's own compiler looking for headers in an empty location.

### Infrastructure

- The Windows test suite grew from 46 to 70 cases, closing the gap against the other four platforms from nineteen down to ten (the remaining ten named one by one in `README.md`). Every gate that only scans the tree now runs on all five supported systems.

### Notes

- glintfx is pre-1.0: the public surface can still change at any time, and any compatibility promise made today only holds within the same second version component.

[Unreleased]: https://github.com/petrinhu/GlintFx/compare/v0.19.2.0...HEAD
[0.19.2.0]: https://github.com/petrinhu/GlintFx/compare/v0.19.1.0...v0.19.2.0
[0.19.1.0]: https://github.com/petrinhu/GlintFx/compare/v0.19.0.0...v0.19.1.0
[0.19.0.0]: https://github.com/petrinhu/GlintFx/compare/v0.18.0.0...v0.19.0.0
[0.18.0.0]: https://github.com/petrinhu/GlintFx/compare/v0.17.0.0...v0.18.0.0
[0.17.0.0]: https://github.com/petrinhu/GlintFx/compare/v0.16.0.0...v0.17.0.0
[0.16.0.0]: https://github.com/petrinhu/GlintFx/compare/v0.15.0.0...v0.16.0.0
[0.15.0.0]: https://github.com/petrinhu/GlintFx/compare/v0.14.0.0...v0.15.0.0
[0.14.0.0]: https://github.com/petrinhu/GlintFx/compare/v0.13.1.0...v0.14.0.0
[0.13.1.0]: https://github.com/petrinhu/GlintFx/compare/v0.13.0.0...v0.13.1.0
[0.13.0.0]: https://github.com/petrinhu/GlintFx/compare/v0.12.0.2...v0.13.0.0
[0.12.0.2]: https://github.com/petrinhu/GlintFx/compare/v0.12.0.1...v0.12.0.2
[0.12.0.1]: https://github.com/petrinhu/GlintFx/compare/v0.12.0.0...v0.12.0.1
[0.12.0.0]: https://github.com/petrinhu/GlintFx/compare/v0.11.0.0...v0.12.0.0
[0.11.0.0]: https://github.com/petrinhu/GlintFx/compare/v0.10.0.0...v0.11.0.0
[0.10.0.0]: https://github.com/petrinhu/GlintFx/compare/v0.9.0.0...v0.10.0.0
[0.9.0.0]: https://github.com/petrinhu/GlintFx/compare/v0.8.0.0...v0.9.0.0
[0.8.0.0]: https://github.com/petrinhu/GlintFx/compare/v0.7.1.0...v0.8.0.0
[0.7.1.0]: https://github.com/petrinhu/GlintFx/compare/v0.7.0.1...v0.7.1.0
[0.7.0.1]: https://github.com/petrinhu/GlintFx/compare/v0.7.0.0...v0.7.0.1
[0.7.0.0]: https://github.com/petrinhu/GlintFx/compare/v0.6.1.0...v0.7.0.0
[0.6.1.0]: https://github.com/petrinhu/GlintFx/compare/v0.6.0.0...v0.6.1.0
[0.6.0.0]: https://github.com/petrinhu/GlintFx/compare/v0.5.2.0...v0.6.0.0
[0.5.2.0]: https://github.com/petrinhu/GlintFx/compare/v0.5.1.0...v0.5.2.0
[0.5.1.0]: https://github.com/petrinhu/GlintFx/compare/v0.5.0.0...v0.5.1.0
[0.5.0.0]: https://github.com/petrinhu/GlintFx/compare/v0.4.2.1...v0.5.0.0
[0.4.2.1]: https://github.com/petrinhu/GlintFx/compare/v0.4.2.0...v0.4.2.1
[0.4.2.0]: https://github.com/petrinhu/GlintFx/compare/v0.4.1.0...v0.4.2.0
[0.4.1.0]: https://github.com/petrinhu/GlintFx/compare/v0.4.0.0...v0.4.1.0
[0.4.0.0]: https://github.com/petrinhu/GlintFx/compare/v0.3.8.0...v0.4.0.0
[0.3.8.0]: https://github.com/petrinhu/GlintFx/compare/v0.3.7.0...v0.3.8.0
[0.3.7.0]: https://github.com/petrinhu/GlintFx/compare/v0.3.6.0...v0.3.7.0
[0.3.6.0]: https://github.com/petrinhu/GlintFx/compare/v0.3.5.0...v0.3.6.0
[0.3.5.0]: https://github.com/petrinhu/GlintFx/compare/v0.3.4.0...v0.3.5.0
[0.3.4.0]: https://github.com/petrinhu/GlintFx/compare/v0.3.3.0...v0.3.4.0
[0.3.3.0]: https://github.com/petrinhu/GlintFx/compare/v0.3.2.0...v0.3.3.0
[0.3.2.0]: https://github.com/petrinhu/GlintFx/compare/v0.3.1.0...v0.3.2.0
[0.3.1.0]: https://github.com/petrinhu/GlintFx/compare/v0.3.0.0...v0.3.1.0
[0.3.0.0]: https://github.com/petrinhu/GlintFx/compare/v0.2.0.0...v0.3.0.0
[0.2.0.0]: https://github.com/petrinhu/GlintFx/tree/v0.2.0.0
