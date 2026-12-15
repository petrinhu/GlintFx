// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <type_traits>

#include <glintfx/core/err.hpp>
#include <glintfx/core/time.hpp>
#include <glintfx/export.hpp>
#include <glintfx/platform/gl/context.hpp>

// platform/loop/loop.hpp - LOOP-RUN (docs/plano-w6b-fatias-6-8.md,
// GODS_LAWS.md GL-17/GL-19/GL-20/GL-22/GL-35): the main loop every consumer
// of this library organizes its own frame around. gltfx_loop is the
// FOURTH handle this library freezes (after gltfx_display, gltfx_window
// and gltfx_gl_context) - the one that turns "pump the system, measure
// the frame, decide whether to draw, present" into one call a
// consumer's own `while` can wrap, or into three calls (step/on_frame/
// present) a consumer with its own loop shape calls by hand.
//
// THIS SLICE (6a, docs/plano-w6b-fatias-6-8.md sec. 8.1) FREEZES THE
// SURFACE BELOW, BUT DOES NOT IMPLEMENT IT: gltfx_loop::open()/step()/
// present()/run() are declared here so the promises P1..P10 below have
// a real signature to attach to, and so the pure atoms this slice DOES
// ship (core/fixed_step.hpp, platform/loop/frame_tick_state.hpp,
// platform/loop/frame_cap_schedule.hpp, platform/loop/loop_callbacks_
// validation.hpp) have a public vocabulary to build gltfx_frame_tick
// values against. The actual PIMPL (loop_impl, defined in a later
// slice's own loop_impl.hpp) and the facade that defines every method
// below land in slice 6b, once slice 7's own wait_events()/present_
// would_skip() ports exist for the facade to call - the same "header
// freezes the vocabulary before the concrete handle needs it" sequence
// this library already used once, for gltfx_window (include/glintfx/
// platform/window/window.hpp's own top comment).
//
// ============================================================
// THE EFFECT, IN ONE SENTENCE (for whoever reads this header without
// having read any plan): a consumer writes "prepare, then each frame
// do this and draw that", and the library pumps the system's own
// events, measures how much time really passed (bounded, never
// negative), tells the consumer whether THIS frame should be drawn,
// presents at whatever cadence the display can actually sustain,
// honors a frame-rate cap if one was requested, and sleeps instead of
// spinning the CPU while the window is not visible. A consumer that
// prefers its own `while` calls step() and present() by hand and gets
// every one of those same guarantees.
// ============================================================

namespace glintfx {

class gltfx_display;
class gltfx_window;

// The ceiling gltfx_frame_tick::elapsed below is clamped to - public,
// named, so a consumer reads the ACTUAL number this library enforces
// instead of a literal copied into their own code (docs/plano-w6b-
// fatias-6-8.md D-W6b-48: 250 ms is the value the prior-art survey in
// that plan's own sec. 1 names as the industry reference for "how long
// can a single frame's elapsed time be, before treating it as a
// genuine stall instead of a real frame"). A gltfx_time_point read
// after a machine suspend/resume, or after a debugger pause, produces
// an elapsed span far larger than this - clamping it here is what
// keeps core::gltfx_fixed_step_accumulate() (core/fixed_step.hpp) from
// ever seeing a multi-second `elapsed` and reporting a spiral-sized
// step count on the very next call.
//
// LOOP-CONTRATO-HEADER (c): the jump this ceiling clamps has a
// DIFFERENT origin per platform. Linux's own steady_clock does not
// count time the machine spent suspended, Windows' does count it - so
// without this ceiling, the very same suspend/resume would report a
// small `elapsed` on Linux and a multi-hour one on Windows. This
// single ceiling is what makes both systems report the same bounded
// number afterward BY CONSTRUCTION, not by per-platform measurement:
// the clamp itself is plain arithmetic in shared code, with no OS
// branch - proved by `frame_tick_state_test`'s own
// three_seconds_elapsed_clamps_to_the_public_max_frame_elapsed_constant.
inline constexpr gltfx_duration k_gltfx_max_frame_elapsed{.nanoseconds = 250'000'000};

// What one gltfx_loop::step() (or one iteration of gltfx_loop::run())
// hands the consumer - see this header's own "THE PROMISES" table
// below for what each field means and which test proves it. Value
// type of the platform layer, PLAIN, PUBLIC LAYOUT (the same opacity
// exception include/glintfx/platform/window/window.hpp's own top
// comment already documents for gltfx_window_size/gltfx_window_desc):
// this struct carries no resource and no hidden invariant a caller
// could violate by reading a field - the stable layout IS the
// contract.
struct gltfx_frame_tick {
    // Wall time since the PREVIOUS tick, per the SAME monotonic clock
    // core/time.hpp's own gltfx_now() reads - never negative (a clock
    // that appears to go backward reports zero, the same "no direction,
    // no meaningful span" rule core/time.hpp's own D8 paragraph already
    // applies to a pure conversion), never larger than
    // k_gltfx_max_frame_elapsed above. Zero on the very first tick.
    // Zero-initialized by default - never left indeterminate if a
    // caller default-constructs a gltfx_frame_tick before an atom
    // fills it in (this constructor is never called by the library
    // itself; every real tick this project builds uses full designated
    // initialization).
    gltfx_duration elapsed{};

    // The gltfx_now() reading that closed THIS tick - the same reading
    // `elapsed` above was computed against, and the one the NEXT tick's
    // own `elapsed` will be computed from.
    gltfx_time_point now{};

    // 1 on the first tick, +1 every subsequent tick, with no gap -
    // independent of `should_render` below (a hidden window still
    // advances this counter; only drawing stops). 64 bits: at 1000
    // ticks per second, a 32-bit counter would overflow in 49 days,
    // well inside a long-running server's own realistic uptime.
    std::uint64_t frame_index = 0;

    // Whether THIS tick should call on_render()/present() - see this
    // header's own P4 below for the exact rule (the two implications
    // it proves, and why it is NOT a plain equality with `last_present`
    // below).
    bool should_render = false;

    // What the LAST present() call (this tick's own, if it ran, or a
    // previous one) returned - `presented` before the very first
    // present() this handle ever makes. Copied straight through,
    // never re-derived from anything else (the same discipline
    // include/glintfx/platform/gl/context.hpp's own gltfx_present_
    // outcome comment already documents for this exact field).
    gltfx_present_outcome last_present = gltfx_present_outcome::presented;
};

static_assert(std::is_standard_layout_v<gltfx_frame_tick>,
              "GODS_LAWS.md GL-19 item 3: gltfx_frame_tick's layout is the contract itself");
static_assert(std::is_trivially_copyable_v<gltfx_frame_tick>,
              "gltfx_frame_tick is a value type, safe to copy across the ABI boundary");

// Only declared here. Include <glintfx/platform/input/input_event.hpp> to read the event that
// gltfx_loop_callbacks::on_event below receives.
struct gltfx_input_event;

// LOOP-CALLBACK-THROW (TODO.md; docs/plano-loop-callbacks.md sec.
// 3.1, GODS_LAWS.md GL-17/GL-20/GL-22): the four function-pointer TYPES
// gltfx_loop_callbacks below is built from - PLAIN pointer plus opaque
// context, EACH carrying `noexcept` in its own type, never
// `std::function`. This is docs/api-conventions.md's own R8 rule
// applied a second time (the first was CORE-LOG's gltfx_log_sink_fn,
// include/glintfx/core/log/sink.hpp), for a DIFFERENT one of R8's own
// three reasons: not "called from any thread" (a loop callback is
// single-threaded, set once, for one gltfx_loop::run() call) but
// "`noexcept` has to live IN THE TYPE" - `std::function` erases the
// exception-specification of whatever it wraps, so nothing in the
// TYPE SYSTEM stops a consumer from handing run() a callback that
// throws; a plain `noexcept` function-pointer type cannot even be
// ASSIGNED one (P9c below) - the compiler refuses it, at the
// consumer's own line, before this library ever sees it.
using gltfx_on_frame_fn = bool (*)(void *context, const gltfx_frame_tick &tick) noexcept;
using gltfx_on_render_fn = void (*)(void *context, const gltfx_frame_tick &tick) noexcept;
// Runs once per event of the step - see gltfx_loop_callbacks::on_event below.
using gltfx_on_event_fn = void (*)(void *context, const gltfx_input_event &event) noexcept;
// LAYER 2 (optional ownership, LOOP-CONTEXT-OWNERSHIP - not yet honored by
// this slice, see gltfx_loop_callbacks::destroy_context below).
using gltfx_loop_context_destroy_fn = void (*)(void *context) noexcept;

// ============================================================
// WHAT THIS LAYER SOLVES (layer 1 - the boundary, this slice's own
// scope; the struct and the four `using` above it together):
// ============================================================
//   - The compiler refuses a callback that does not declare
//     `noexcept`, AT THE CONSUMER'S OWN ASSIGNMENT LINE, before this
//     library is ever called - proved by tests/loop_callbacks_type_
//     test.cpp's own static_assert matrix (LOOP-CALLBACK-THROW).
//   - No allocation, no standard-library type crossing the ABI: five
//     plain pointers, standard layout, trivially copyable.
//   - Callable from any binding this library ever supports (C, Rust
//     via cbindgen, ...) with no dependency on this project's own
//     C++ standard-library ABI (docs/api-conventions.md R8).
// ============================================================
// WHAT THIS LAYER DOES NOT SOLVE (truth (a), stated so nobody has to
// infer it from an absence - docs/plano-loop-callbacks.md sec.
// 5.0.2(a)):
// ============================================================
//   noexcept on your callback is a PROMISE, not a proof: the
//   compiler only refuses a callback whose OWN declared signature
//   omits `noexcept`. A function that IS declared `noexcept` and
//   THROWS ANYWAY is not caught by this layer, or by anything else in
//   this library - the C++ language itself ends the consumer's
//   process the instant the exception tries to leave a `noexcept`
//   function (std::terminate), before this library's own frame is
//   even unwound. Nobody, on either side of this boundary, can stop
//   that. What this layer buys is where the mistake surfaces: on the
//   consumer's own build, at their own compile step (if the function
//   is simply not `noexcept`) or immediately at their own call site
//   (if it lies about it) - never as an opaque crash somewhere inside
//   this library's own run().
struct gltfx_loop_callbacks {
    // Opaque, owned by the consumer, handed back BYTE-IDENTICAL to
    // every callback below - never read, never dereferenced, never
    // interpreted by this library. Proved by `loop_engine_test`'s own
    // context_pointer_is_byte_identical_in_every_callback. nullptr is
    // a legal context (a consumer whose callbacks need none).
    void *context = nullptr;

    // Runs once per tick, after on_event and BEFORE on_render() below - returning `false`
    // ends run() (P9). MUST be set: run() refuses `invalid_argument`
    // (rejected_value() == "on_frame") when this is empty, because a
    // loop with nothing to run each tick is not a loop a consumer
    // meant to call run() for. Three ways to fill this in: a free
    // function, a stateless lambda that converts directly (both
    // available today), or an object-and-method pair through
    // gltfx_bind_loop_callbacks() (platform/loop/loop_bind.hpp,
    // LOOP-CALLBACK-BIND - not yet part of this slice).
    gltfx_on_frame_fn on_frame = nullptr;

    // Runs once per tick, ONLY when gltfx_frame_tick::should_render is
    // true, immediately before present(). MUST be set: run() refuses
    // `invalid_argument` (rejected_value() == "on_render") when this is
    // empty - a tick with should_render true and no drawing code would
    // present whatever the back buffer already held, undefined content
    // from the consumer's own point of view.
    // The system may also refuse that presentation outright
    // (platform/gl/context.hpp, item 2, PRESENT-EMPTY-FRAME); run()
    // then ends with that error, unchanged (P9 below).
    // Draw in on_render every time; a clear is enough.
    gltfx_on_render_fn on_render = nullptr;

    // Optional; nullptr means no call. Runs once per event of the step, in order, all of them
    // before on_frame. Include <glintfx/platform/input/input_event.hpp> to read the event.
    // Only the window this loop was opened with: the events of another window are in its own
    // input().events(). These are the same events as window.input().events(): handle each one in
    // one place only.
    // The event is good during the call: copy what you keep. While this runs, window.input()
    // already answers for the END of the step: what was true at this event is in the event itself.
    // It returns nothing. To end run() because of an event, remember it and return false from
    // on_frame. Do not call step() from here: it closes another step, and some events of the two
    // would never reach on_event.
    // Proved by: loop_engine_test (every event once, in order, before on_frame; a null on_event is
    // never called).
    gltfx_on_event_fn on_event = nullptr;

    // ============================================================
    // WHAT THIS LAYER SOLVES (layer 2 - optional ownership,
    // LOOP-CONTEXT-OWNERSHIP, this field's own scope; docs/plano-loop-callbacks.md sec. 3.2):
    // ============================================================
    //   nullptr means `context` above is BORROWED - the consumer owns
    //   it and must keep it alive for at least as long as this loop can
    //   still call through it: for run(gltfx_loop_callbacks) below,
    //   until that one call returns; for set_callbacks(gltfx_loop_
    //   callbacks) below, until it is replaced by a later call or this
    //   loop itself is destroyed. This is layer 1's own promise, made
    //   concrete here. Destroying a borrowed object any earlier turns
    //   every callback call that follows into a call through freed
    //   memory; this layer cannot detect that on its own (layer 4
    //   below, gltfx_loop_context_mark, is the opt-in way to catch it
    //   in a build where NDEBUG is undefined).
    //
    //   A non-null function here means ownership was
    //   HANDED OVER: this library destroys `context` through it,
    //   exactly once, on whichever of TWO lifetimes the consumer chose
    //   BY THE METHOD THEY CALLED - never a sixth field (the leader
    //   chose this, DECISOES_AUTONOMAS.md D-091011: the five-pointer
    //   layout above stays frozen; a new method is a compatible
    //   addition, a new field is not):
    //     - gltfx_loop::run(gltfx_loop_callbacks) below: the context
    //       lives for THAT ONE CALL (see that method's own comment,
    //       truth "(b1)").
    //     - gltfx_loop::set_callbacks(gltfx_loop_callbacks) below: the
    //       context lives WITH THE LOOP, across as many run() calls as
    //       the consumer makes (see that method's own comment, truth
    //       "(b2)").
    // ============================================================
    // WHAT THIS LAYER DOES NOT SOLVE (truth (b0), stated so nobody has
    // to infer it from an absence):
    // ============================================================
    //   Once handed over, never touch the object again, whatever the
    //   call returned. This is true from the INSTANT the call is made,
    //   not from the instant it succeeds - a call this library refuses
    //   still destroys the context it was just handed (the same rule
    //   GLib's own GDestroyNotify documents for g_object_set_data_full,
    //   read to learn the TECHNIQUE, GODS_LAWS.md GL-29/L-37, never
    //   copied: "the destroy callback is not called if data is NULL").
    gltfx_loop_context_destroy_fn destroy_context = nullptr;
};

// The layout IS the contract (GODS_LAWS.md GL-19 item 3, same discipline
// gltfx_frame_tick's own static_assert above already states): five
// plain pointers, nothing else, standard layout, trivially copyable -
// safe to copy across the ABI boundary, no hidden invariant a caller
// could violate by reading a field. Proved (mechanically re-checked,
// not just declared) by tests/loop_callbacks_type_test.cpp.
static_assert(std::is_standard_layout_v<gltfx_loop_callbacks>);
static_assert(std::is_trivially_copyable_v<gltfx_loop_callbacks>);
static_assert(sizeof(gltfx_loop_callbacks) == 5 * sizeof(void *));

// loop_impl - the opaque implementation gltfx_loop below PIMPLs over,
// defined ONLY in a later slice's own src/platform/loop/loop_impl.hpp
// (the exact same "full layout is a private implementation detail"
// shape include/glintfx/platform/window/window.hpp's own window_impl
// forward declaration already documents, one directory over). No
// consumer of this header ever sees this type; gltfx_loop below only
// ever carries a pointer to one.
struct loop_impl;

// loop_internal_access - the SAME passkey idiom every other handle in
// this library already uses (display_internal_access, display.hpp;
// window_internal_access, window.hpp) - a friend struct outside
// gltfx_loop itself, get() declared here but DEFINED only in a later
// slice's own loop_facade.cpp, so a consumer's own translation unit
// can never synthesize the access itself, only ask the linker for a
// symbol this library never exports.
struct loop_internal_access {
    [[nodiscard]] static loop_impl *get(class gltfx_loop &loop) noexcept;
};

// gltfx_loop - LOOP-RUN's own handle (docs/plano-w6b-fatias-6-8.md
// D-W6b-41). Named-constructor idiom, the same shape gltfx_display::
// open()/gltfx_window::open()/gltfx_gl_context::open() already use:
// open() is a FALLIBLE static factory returning gltfx_rslt<gltfx_loop>,
// never a bare constructor that could fail.
//
// ============================================================
// THE PROMISES (each proven by the test named alongside it; docs/
// plano-w6b-fatias-6-8.md sec. 3.2 is the canonical, longer text this
// summarizes - read that section before changing any of the ten):
// ============================================================
//
//   P1. step() and present() never block indefinitely, with the
//       exceptions this library declares AND COUNTS (never audits from
//       memory - tests/wait_points.txt, a later slice's own manifest,
//       is what makes that claim provable instead of asserted): with
//       vsync on, on Windows, present() waits at most one display
//       refresh period; on a driver that refuses to honor vsync being
//       turned OFF, present() waits for the compositor's own frame
//       callback with no budget of this library's own, and a hidden
//       window can hold it until it is shown again. One more, which
//       that manifest does not count: on Windows, step() may not
//       return while the user moves or resizes the window, or has the
//       menu of the window open (Alt+Space), because the system runs a
//       loop of its own inside the pump until the user is done.
//
//   P2. frame_index starts at 1 and grows by exactly 1 every step(),
//       with no gap, independent of should_render.
//
//   P3. Order inside one step(): pump the system's own events, wait
//       (only when hidden or a frame-rate cap says so), pump again,
//       read the clock, close the input step (of this window, and of
//       every window of the same display with no open loop), return
//       the tick. A step() that returns an error closes no input step.
//       Order inside run(): step() -> on_event, once per event of this
//       window's step, in order -> on_frame -> if should_render:
//       on_render -> present().
//
//   P4. should_render is true whenever the last present() actually
//       presented; it is false ONLY when the last present() skipped a
//       hidden window AND the library's own probe still says hidden -
//       the moment the window is shown again, should_render returns to
//       true with NOTHING the consumer has to do. on_frame keeps
//       running every tick regardless; only on_render stops.
//
//   P5. elapsed is read from the monotonic clock, never negative,
//       never larger than k_gltfx_max_frame_elapsed above, zero on the
//       first tick. The real cadence (mean and worst case) is
//       MEASURED and reported, never promised as a number.
//
//   P6. This loop never simulates anything: elapsed is fine for
//       animation and for logic with no physics; physics and game
//       rules go through core/fixed_step.hpp's own gltfx_fixed_step,
//       or the result depends on the machine it happened to run on
//       (this header's own "WHAT THIS FATIA DOES NOT PROMISE" list
//       below is explicit that there is no automatic fixed step here).
//
//   P7. A frame-rate cap (the context's own frame_rate_cap option,
//       include/glintfx/platform/gl/gfx_option.hpp) is honored by THIS
//       loop: with a cap of N, run() never calls present() more than N
//       times per second, measured by DEADLINE (never accumulating
//       drift), and changing the cap live takes effect on the very
//       next tick. Coexists with vsync being on - whichever of the two
//       is slower wins, by construction. LOOP-CONTRATO-HEADER (b): a
//       cap set to the SAME rate as vsync's own refresh can visibly
//       beat (frames landing early or late by one swap, in a pattern
//       that repeats every few seconds) - this library measures that
//       cadence (P5 above) but does not smooth the beat away.
//
//   P8. A hidden window (minimized, on either platform) never draws
//       and never spins the CPU: present() returns skipped_hidden WITH
//       OR WITHOUT vsync, on_render is not called, and the process
//       sleeps between ticks instead of polling in a tight loop.
//
//   P9. run() ends when the system asks to close the window, or when
//       on_frame returns false - ok() in both cases, and whatever
//       error a failing step()/present() produced, unchanged, in every
//       other case. Refuses (by name, invalid_argument): on_frame
//       empty ("on_frame"), on_render empty ("on_render"),
//       destroy_context filled in with no context
//       ("destroy_context"), and a run()/run(callbacks)/
//       set_callbacks() called from INSIDE this consumer's own
//       on_event/on_frame/on_render ("running") -
//       LOOP-CONTEXT-OWNERSHIP, D-LF-6d (gltfx_loop_callbacks::
//       destroy_context's own header comment).
//
//   P9c. Every callback pointer's own TYPE requires `noexcept`
//        (LOOP-CALLBACK-THROW, this header's own "WHAT THIS LAYER
//        DOES NOT SOLVE" comment above gltfx_loop_callbacks for what
//        that does and does not protect a consumer from) - a function
//        that omits it does not compile as an assignment to any field
//        of gltfx_loop_callbacks.
//
//   P10. display, window and context must outlive the loop, including
//        when it is destroyed - open() refuses (by name,
//        invalid_argument) whichever of the three is not open.
//        Presenting through the context directly
//        (gltfx_gl_context::swap_buffers()) is still allowed; the loop
//        simply never finds out.
//
//   P11. LOOP-CONTEXT-OWNERSHIP, form 1 (gltfx_loop_callbacks::
//        destroy_context's own header comment, truth (b1)): a context
//        handed to run(callbacks) with destroy_context set is
//        destroyed exactly once, after the last callback, on every
//        return path - including refusal.
//
//   P12. LOOP-CONTEXT-OWNERSHIP, form 2 (truth (b2)): a context handed
//        to set_callbacks() is destroyed exactly once, when replaced
//        by a later successful set_callbacks() or when the loop is
//        destroyed, and survives any number of run() calls in
//        between; a refused set_callbacks() destroys only what it
//        refused.
//
// ============================================================
// WHAT THIS FATIA DOES NOT PROMISE, stated so nobody has to infer it
// from an absence:
// ============================================================
//
//   - A frame rate in a NUMBER - only measured, printed cadence.
//   - An automatic fixed step - core/fixed_step.hpp's own
//     gltfx_fixed_step is opt-in, never called by this loop on a
//     consumer's behalf (P6 above, and GODS_LAWS.md GL-02).
//   - Occlusion by ANOTHER window, on a compositor that does not
//     throttle frame callbacks for it (docs/plano-w6b-fatias-6-8.md
//     sec. 5's own matrix - minimizing is promised identical on both
//     platforms; being merely covered by another window is not).
//   - More than one thread - v1 is single-thread only, the same
//     restriction gltfx_gl_context::make_current() already documents.
//   - LOOP-CONTRATO-HEADER (d): a callback that takes long and reads
//     nothing meanwhile. On Linux
//     the compositor can simply drop the connection outright,
//     and step() and run() fail soon after. That is the
//     platform's own rule, and this library does not prevent it. To
//     load a level, go on calling gltfx_display::pump_events() (WHILE
//     YOU LOAD, platform/window/display.hpp).
class gltfx_loop {
  public:
    // Opens a loop over an already-open display, window and context -
    // this class's own "P10" above names the three preconditions this
    // refuses by name. `window` must have been opened FROM `display`,
    // and `context` must have been opened FROM `window` - the same
    // chain gltfx_window::open()/gltfx_gl_context::open() already
    // require of their own single parent, one level up.
    [[nodiscard]] GLINTFX_API static gltfx_rslt<gltfx_loop>
    open(gltfx_display &display, gltfx_window &window, gltfx_gl_context &context) noexcept;

    // Move-only - a live loop is a resource (it holds pointers into the
    // three handles above, and its own scheduling state), the same
    // reasoning every other handle in this library already gives for a
    // live resource.
    gltfx_loop(const gltfx_loop &) = delete;
    gltfx_loop &operator=(const gltfx_loop &) = delete;

    GLINTFX_API gltfx_loop(gltfx_loop &&other) noexcept;
    GLINTFX_API gltfx_loop &operator=(gltfx_loop &&other) noexcept;

    // Closes on scope exit - RAII, the same contract every other
    // handle in this library already gives. Never closes display,
    // window or context themselves (P10 above: the loop never owns
    // them).
    GLINTFX_API ~gltfx_loop();

    [[nodiscard]] GLINTFX_API bool is_open() const noexcept;

    // One tick: pumps the system, waits when appropriate, and returns
    // the tick that describes it - see this class's own P2/P3/P4/P5
    // above. Never calls on_event/on_frame/on_render/present() itself -
    // those are run()'s own job, below; a consumer calling step()
    // directly finds the input of the step in gltfx_window::input(),
    // reads gltfx_frame_tick::should_render itself and decides whether
    // to draw and call present() below.
    [[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_frame_tick> step() noexcept;

    // Presents the current frame through this loop - the ONLY way to
    // present INSIDE this loop's own contract (P1 above): unlike
    // calling gltfx_gl_context::swap_buffers() directly, this call's
    // own result feeds the NEXT step()'s gltfx_frame_tick::last_present
    // and should_render (P4 above). Calling the context directly
    // instead is still allowed (P10) - this loop simply never learns
    // the outcome.
    // A frame with nothing drawn: platform/gl/context.hpp, item 2.
    [[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_present_outcome> present() noexcept;

    // Sugar over step()/on_event/on_frame/on_render/present() - see this
    // class's own P3/P9/P11 above for the exact order and the exact refusal
    // rules. BY VALUE (five trivial pointers, cheap to copy, and "by
    // value" is what tells a reader that ownership of `context` may be
    // changing hands, docs/plano-loop-callbacks.md sec. 3.1).
    //
    // LOOP-CONTRATO-HEADER (a): the tick that received the close
    // request is still delivered in full before run() returns -
    // on_event runs for every event of the step, on_frame runs, and
    // on_render/present() run too if should_render was true, and only
    // THEN does run() return ok(). A consumer that watches for the
    // close request inside its own on_frame never sees a tick cut short
    // because the window is about to close.
    //
    // Callbacks handed to run(callbacks) live for that call only:
    // destroyed on every return path, refusal included. What this does
    // NOT give you: there is no way to run the SAME handed-over state a
    // second time - a fresh call needs a fresh (or still-borrowed)
    // context. See set_callbacks() below for the OTHER lifetime
    // (ownership by the loop), and gltfx_loop_callbacks::destroy_context's
    // own header comment for the rule both forms share.
    [[nodiscard]] GLINTFX_API gltfx_rslt<void> run(gltfx_loop_callbacks callbacks) noexcept;

    // LOOP-CONTEXT-OWNERSHIP, form 2 (docs/plano-loop-callbacks.md
    // sec. 3.2, D-091011): stores `callbacks` for THIS loop, replacing
    // whatever was stored before - validated the SAME way run(callbacks)
    // above validates its own argument (loop_callbacks_validation.hpp).
    // Refused by name ("running") when called from INSIDE this
    // consumer's own on_event/on_frame/on_render (P9) - a re-entrant call here
    // would otherwise destroy the very context the outer run() call is
    // still using.
    //
    // Callbacks handed to set_callbacks() live with the loop: destroyed
    // when replaced, or when the loop is destroyed, never earlier. What
    // this does NOT give you: there is no way to release the context
    // EARLIER than that (the same lifetime rule GLib's own
    // GDestroyNotify documents for g_object_set_data_full - read to
    // learn the technique, GODS_LAWS.md GL-29/L-37, never copied) - a
    // consumer who wants to release earlier has only one answer:
    // borrow instead of handing over. Substituting a stored, owned
    // context destroys the PREVIOUS one, even if the consumer still
    // holds a pointer to it.
    [[nodiscard]] GLINTFX_API gltfx_rslt<void>
    set_callbacks(gltfx_loop_callbacks callbacks) noexcept;

    // Runs the callbacks set_callbacks() above last stored - refused by
    // name ("callbacks") if none were ever stored. Otherwise the same
    // as run(gltfx_loop_callbacks) above in every other respect (P3,
    // the refusal rules of P9, the re-entrance refusal) - the ONLY
    // difference between the two overloads is WHICH lifetime governs
    // the context, never how a tick itself behaves. Same precondition
    // as step()/present()/run(callbacks) above: never called on a
    // moved-from handle.
    [[nodiscard]] GLINTFX_API gltfx_rslt<void> run() noexcept;

  private:
    explicit gltfx_loop(loop_impl *impl) noexcept : m_impl(impl) {}

    // loop_internal_access::get() is the ONLY thing outside this class
    // ever granted access to m_impl through the passkey - see that
    // struct's own header comment, above, for why.
    friend struct loop_internal_access;

    loop_impl *m_impl = nullptr;
};

} // namespace glintfx
