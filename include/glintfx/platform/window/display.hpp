// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/err.hpp>
#include <glintfx/export.hpp>

// platform/window/display.hpp - gltfx_display, the design decision made
// concrete: the connection to the display server is a public handle, gltfx_display, and every
// window opens from it. This is the ONE type any consumer of this library ever names to reach the
// display server, on either platform this project ships a backend for today (Wayland, Win32) -
// never a concrete adapter type, never a per-platform #ifdef in consumer code.
//
// OPAQUE, PIMPL (the layering rule for the public boundary: a handle or a
// subsystem with state is exposed as an opaque handle or a PIMPL, never as
// a public class whose layout a consumer can see).
// display_impl's full layout lives ENTIRELY inside display_facade.cpp,
// on the library's own side of the .so/.dll boundary - the exact same
// "allocation and deallocation of the same data live on the SAME side
// of the boundary" rule (on Windows, memory freed by a different C runtime
// than the one that allocated it corrupts the heap) that
// glintfx::gltfx_err already follows for its own m_context, applied here to a whole
// connection instead of a diagnostic payload. A consumer NEVER sees a
// wayland_display_adapter, a win32_display_adapter, nor (later) a
// composed backend type - swapping what display_impl wraps on either
// platform, or composing a shell/seat into it later (the planned wayland_display_backend), changes
// NOTHING about this header, because nothing here names the concrete type.
//
// RAII, NAMED-CONSTRUCTOR IDIOM (the exact same
// shape platform::display_connection<A>::connect() already documents
// one layer down, in the internal display connection): open()
// is a FALLIBLE static factory returning gltfx_rslt<gltfx_display>,
// never a bare constructor that could fail. A caller either gets a
// gltfx_display that is genuinely open, or gets a gltfx_err and no
// object at all - there is no half-open gltfx_display for a caller to
// misuse.
//
// pump_events() IS THE ONE THING BEYOND open/close/is_open THIS
// HANDLE NEEDS IN v1: the loop has to pump the display once per frame,
// and this call is the only way to do it. Backed by
// platform::display_backend_port, an internal sibling concept added
// specifically so this one extra capability does not have to widen
// platform::display_connection_port itself.
//
// noexcept throughout: every fallible signature here is noexcept. A
// failure inside the library is translated into a gltfx_err before the
// call returns, and no exception crosses the boundary. One known
// exception to "the call returns": in a Debug build of the Microsoft C++
// library (its iterator debugging on, the default of that configuration),
// building the context of an error can ask for memory inside a function
// that promised not to throw, and without that memory the process ends.

namespace glintfx {

// Opaque: the full layout - today, a platform::
// display_connection<platform::selected_display_adapter> - is a
// private implementation detail, defined ONLY in display_facade.cpp.
// A consumer never sees this type; gltfx_display below carries only a
// pointer to one.
struct display_impl;

// display_internal_access - the window handle's own internal seam,
// PASSKEY IDIOM (not a new public method on gltfx_display itself):
// window_facade.cpp's own gltfx_window::open() needs to reach the
// adapter (and, on Wayland, the already-open shell) an already-open
// gltfx_display wraps - the same reasoning (a narrow port that exposes
// only what the next caller needs, nothing more) that platform::
// display_connection<A>::adapter() already follows one layer down.
//
// WHY A FRIEND STRUCT, NOT A METHOD ON gltfx_display (a correction of an
// earlier, wrong attempt at the same goal): a
// public method on gltfx_display grows THAT class's own frozen surface
// - a promise the 1.0 review would have to honor or explicitly remove.
// This struct sits OUTSIDE gltfx_display entirely; the class's own
// public interface is exactly what it was before the window handle existed
// (open/move/dtor/is_open/pump_events).
//
// WHY get() IS DECLARED HERE BUT DEFINED ONLY IN display_facade.cpp
// (the actual defect the earlier attempt had, found live): a
// consumer's own translation unit, given ONLY this declaration, cannot
// synthesize the function's body itself - calling it requires the
// LINKER to resolve the real, out-of-line symbol. That symbol carries
// no GLINTFX_API (this project's own dllexport convention is
// per-symbol, not per-class), so it is compiled into the shared object
// but never placed in its dynamic symbol table: a consumer linking
// against the public, shared glintfx::glintfx target gets an undefined-
// reference LINK failure, not a successful call. An earlier version of
// this seam was instead an INLINE method defined directly in this
// header (`{ return m_impl; }` right in the class body) - the mistake
// or being that ANY translation unit that includes a header gets to
// compile an inline function's body itself, private-member access
// rules included, entirely independent of dynamic symbol visibility;
// a consumer probe proved this by compiling a standalone
// program, against the public headers alone, that called it and ran to
// completion (exit code 0) - the promise "a consumer... can never call
// it" was FALSE. This struct's own out-of-line get() is what actually
// makes that promise true (see window_facade.cpp's own header comment
// for the negative-compile proof against THIS version).
// Proved by: display_passkey_link_test.
//
// display_impl itself stays exactly as opaque to a consumer as before
// (still only forward-declared here, never defined in a public
// header) - display_facade.cpp and window_facade.cpp (both under
// the internal facades) share its real definition, in an internal header.
//
// INTERNAL, not for consumers: it may change or disappear without notice. The shared library does
// not export it (display_passkey_link_test); a static build can link to it
// (display_passkey_static_link_test prints the outcome).
struct display_internal_access {
    [[nodiscard]] static display_impl *get(class gltfx_display &display) noexcept;
};

// ONE THREAD. Open the display and its windows, call gltfx_loop::run() or step(), or pump_events(),
// read the windows and their input, and destroy them, all from the same thread. A pump writes the
// size, the state and the input of each window with no lock around them. On Windows the messages
// of a window go only to the thread that opened it, and the display and its windows can be closed
// only by the thread that opened them. To use the input on another thread, copy its events
// (platform/input/input.hpp, ONE THREAD).
class gltfx_display {
  public:
    // Connects to the display server and, on success, wraps the
    // NOW-OPEN connection in a gltfx_display the caller owns. On
    // failure, the gltfx_err the underlying backend reported reaches the
    // caller UNCHANGED: this factory never re-codes, wraps or replaces it,
    // and no gltfx_display is ever constructed at all.
    [[nodiscard]] GLINTFX_API static gltfx_rslt<gltfx_display> open() noexcept;

    // Move-only: a gltfx_display OWNS the one open connection its
    // impl holds, and closing it twice (once for the original, once
    // for a copy) is exactly the kind of double-close bug ownership
    // types exist to make unrepresentable - the same reasoning
    // platform::display_connection<A>'s own deleted copy members
    // already document, one layer down.
    gltfx_display(const gltfx_display &) = delete;
    gltfx_display &operator=(const gltfx_display &) = delete;

    GLINTFX_API gltfx_display(gltfx_display &&other) noexcept;
    GLINTFX_API gltfx_display &operator=(gltfx_display &&other) noexcept;

    // Closes on scope exit - RAII, not something the caller has to
    // remember to invoke by hand. Safe on a moved-from instance (the
    // moved-from side's m_impl is left null).
    GLINTFX_API ~gltfx_display();

    [[nodiscard]] GLINTFX_API bool is_open() const noexcept;

    // The non-blocking event pump a consumer's own main loop calls
    // once per frame (the loop) - never stalls waiting for the
    // display server, safe to call every frame unconditionally. See
    // this header's own "pump_events() IS THE ONE THING" paragraph
    // above for why this is on gltfx_display's v1 surface at all.
    // Each call that succeeds also closes the input step of every window of this display that has
    // no open gltfx_loop: read gltfx_window::input() after each call. A window with an open loop is
    // not touched: its step closes in that loop's own step() (platform/input/input.hpp, WHEN THE
    // ANSWERS CHANGE). On Windows this call may not return while the user moves or resizes a
    // window, or has the menu of one open (P1, platform/loop/loop.hpp).
    // Proved by: input_step_roster_test and input_parity_test (two windows, one step per pump).
    //
    // WHILE YOU LOAD, or do any other long work on this thread, go on calling it, about as often as
    // you would draw a frame: between two files, for example. A program that reads nothing for some
    // seconds is shown as not responding on Windows. On Linux the compositor can close its
    // connection: with a fast mouse, a fraction of a second can be enough.
    // With a loop open, every event waits for the next step() and comes once. That step brings what
    // the user pressed meanwhile too: skip its input if it should not count. Without a loop, each
    // call replaces the input of the one before.
    // Proved by: input_event_sequence_test (what arrives between two closes) and
    // input_step_roster_test (a pump leaves a window with an open loop alone).
    //
    // WHEN IT FAILS on an open display, the connection is gone, and the windows with it. On Linux
    // that happens when the compositor ends, or closes the connection of a program that read
    // nothing for too long. From then on every call fails at once, and step() and run() fail too:
    // leave your loop. Do not count on is_open(): it may still answer true. Your program goes on
    // running, so you can still save.
    // Proved by: `fatal_error_smoke` (the compositor ends, and reading keeps failing) and
    // `pump_error_returns_unchanged_before_on_frame` (that failure ends run()).
    [[nodiscard]] GLINTFX_API gltfx_rslt<void> pump_events() noexcept;

  private:
    explicit gltfx_display(display_impl *impl) noexcept : m_impl(impl) {}

    // display_internal_access::get() is the ONLY thing outside this
    // class ever granted access to m_impl - see that struct's own
    // header comment, right above this class, for why it is a friend
    // struct with an out-of-line static method and not a public method
    // on gltfx_display itself.
    friend struct display_internal_access;

    display_impl *m_impl = nullptr;
};

} // namespace glintfx
