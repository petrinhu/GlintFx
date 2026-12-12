// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cassert>
#include <type_traits>

#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/loop/loop.hpp>
#include <glintfx/platform/loop/loop_context_mark.hpp>

// platform/loop/loop_bind.hpp - LOOP-CALLBACK-BIND (S1c, docs/plano-loop-callbacks.md sec. 3.3/S1c,
// GODS_LAWS.md GL-17/GL-19/GL-20/ GL-22/GL-28/L-32): layer 3 of the four-layer contract loop.hpp's
// own gltfx_loop_callbacks builds (docs/api-conventions.md R10) - the ONLY layer that is
// header-only, template-based, and buys the consumer NOTHING at the ABI boundary (it never touches
// loop_impl, never adds a symbol to the .so/.dll): it exists purely so a consumer who wants to bind
// an object and its methods to gltfx_loop_callbacks::on_frame/on_render/on_event never has to
// hand-write the thunks (a free function that casts `void *context` back and calls through a
// pointer-to-member) themselves, and never has to hand-write the delete thunk that layer 2's own
// `destroy_context` needs when they choose to hand over ownership (gltfx_adopt_loop_callbacks
// below).
//
// ============================================================
// THE EFFECT, IN ONE SENTENCE: a consumer who already has an object
// with on_frame(tick) and on_render(tick) methods, and an on_event(event) one when it wants the
// input, gets a gltfx_loop_callbacks that calls them directly - no virtual dispatch, no
// std::function, no allocation of its own - by writing
// gltfx_bind_loop_callbacks<&my_type::on_frame, &my_type::on_render>(my_object) instead of
// hand-rolled free functions.
// ============================================================

namespace glintfx {

namespace detail {

// gltfx_loop_bindable - THE compile-time gate both public functions
// below share (used exactly three times: here, once per `requires`
// clause below - CONTRACT.md's own "rule of three" for extracting a
// helper, GODS_LAWS.md GL-17 DRY, L-32 against inventing an abstraction
// nobody needs twice yet). Object::*OnFrame must be callable on
// `Object &` with a `const gltfx_frame_tick &`, returning something
// convertible to `bool`, WITHOUT throwing; Object::*OnRender the same,
// except its return value is discarded (void).
// std::is_nothrow_invocable_r_v/std::is_nothrow_invocable_v are what
// F17 (docs/plano-loop-callbacks.md) found, proved by
// `loop_bind_test`'s own static_assert matrix: they accept a
// const method, a non-const method, and reject one missing `noexcept`,
// with NO special-casing needed for either.
template <auto OnFrame, auto OnRender, class Object>
concept gltfx_loop_bindable =
    std::is_nothrow_invocable_r_v<bool, decltype(OnFrame), Object &, const gltfx_frame_tick &> &&
    std::is_nothrow_invocable_v<decltype(OnRender), Object &, const gltfx_frame_tick &>;

// OnEvent must be callable on `Object &` with a `const gltfx_input_event &`, WITHOUT throwing, and
// must return void: run() has no use for an answer, so a method that returns one (a bool meaning
// "handled", or "stop") would be ignored in silence.
template <auto OnEvent, class Object>
concept gltfx_loop_event_bindable =
    std::is_nothrow_invocable_v<decltype(OnEvent), Object &, const gltfx_input_event &> &&
    std::is_void_v<std::invoke_result_t<decltype(OnEvent), Object &, const gltfx_input_event &>>;

// The four thunks - EACH a plain free-function template, called
// through the SAME `void *context` calling convention layer 1 already
// fixes (loop.hpp's own gltfx_on_frame_fn/gltfx_on_render_fn/
// gltfx_on_event_fn/gltfx_loop_context_destroy_fn). `Method` is a template NON-TYPE
// parameter (a pointer-to-member VALUE baked into the template
// instantiation, not a runtime field this library stores anywhere) -
// the call inside each thunk is a DIRECT `(object->*Method)(...)`,
// never a lookup through a pointer-to-member kept in a struct. That is
// what "tipado e sem custo em execucao" means.
//
// WHY `detail`, FOUND, NOT GUESSED (L-32: never invent a namespace
// "for later"): `grep -rn 'namespace .*detail' include/` found exactly
// one precedent already in this tree - `glintfx::asset::detail`
// (include/glintfx/platform/asset/file.hpp) - hiding a helper a
// consumer never names either. Loop's own public surface has no
// per-domain namespace to nest under the way asset's does (loop.hpp
// itself declares gltfx_loop/gltfx_loop_callbacks straight in
// `glintfx`, the SAME flat shape window.hpp and gl/context.hpp already
// use) - so the equivalent nesting here is `glintfx::detail`, the same
// idiom one level shallower, not a new namespace shape invented for
// this file. A consumer NEVER writes the name of any of the four thunks below - they call
// gltfx_bind_loop_callbacks()/gltfx_adopt_loop_callbacks() further down, and the address a thunk
// instantiation happens to have is an implementation fact those two functions hand
// back through gltfx_loop_callbacks::on_frame/on_render/on_event/
// destroy_context, never an API surface of its own.
// CAMADA 4 (LOOP-CONTEXT-MARK, S1d, docs/plano-loop-callbacks.md
// sec. 3.4/S1d) hooks in RIGHT HERE, in the THREE thunks below that call a method, and nowhere
// else: `if constexpr (std::is_base_of_v<gltfx_loop_context_mark,
// Object>)` is a COMPILE-TIME branch (an Object that never inherits
// from the mark costs nothing - the branch does not even exist in the
// compiled code for that instantiation), and the `assert()` inside it
// is itself compiled to nothing whenever the CONSUMER'S OWN
// translation unit defines NDEBUG (loop_context_mark.hpp's own top
// comment, "WHERE THE CHECK LIVES" - this header is the only place in
// the whole four-layer contract that CAN make this check, because it
// is the only layer the consumer themselves compiles). An Object that
// does inherit from the mark, in a build where NDEBUG is undefined,
// gets a deterministic, named abort() the instant it is called
// through after its own destructor already ran - proved live by
// `loop_mark_precondition_test`'s own subprocess-based portal
// (tests/tools/check_loop_mark_precondition.py, the SAME "the metade
// Debug is what mutation review kills" discipline
// `rslt_precondition_test` already proves for core/err.hpp's own
// precondition guard, F22).
//
// THE THUNK NAME LIVES INSIDE THE assert()'S OWN STRING LITERAL, NOT
// IN A NAME THE PLATFORM PRINTS AROUND IT (CONSERTO, 13/09/2026, run
// 34777846858, job "Windows - compartilhado", GODS_LAWS.md GL-04/L-36):
// the first version of this guard put ONLY "gltfx_loop: ..." in the
// literal and relied on the surrounding assert() diagnostic to name
// the failing FUNCTION - true on the four POSIX targets, where glibc's
// own __assert_fail() prints the enclosing function's signature
// (measured live: "bool glintfx::detail::gltfx_loop_frame_thunk(...)")
// but FALSE on MSVC: the standard assert() macro there stringizes only
// the CONDITION EXPRESSION as it appears in the source
// (learn.microsoft.com's own documented shape, confirmed by the real
// failure this run produced - "Assertion failed:
// gltfx_loop_context_mark_is_live(*object) && \"gltfx_loop: the bound
// object no longer carries...\"", no function name anywhere in it) -
// the check_loop_mark_precondition.py's own discriminating check
// (LOOP-CONTEXT-MARK-BOTH-THUNKS, that file's own header) failed on
// EVERY Windows job for a fact of the platform's assert() shape, never
// a fact of which thunk actually fired. Each thunk's own literal now
// OPENS with its own plain name (gltfx_loop_frame_thunk / gltfx_loop_render_thunk /
// gltfx_loop_event_thunk) before any other text, so the SAME bytes
// that are always part of the printed expression on every one of the
// five targets (MSVC's stringized condition included) carry the
// discriminating fact directly - nothing here depends any more on
// which name, if any, a given libc/CRT chooses to print around the
// assert() call. Kept at the very FRONT of the literal, never the
// back, in case any target's own report path truncates a long
// expression - see that Python file's own header for the declared,
// not-yet-Windows-measured scope of this fix.
template <class Object, auto Method>
bool gltfx_loop_frame_thunk(void *context, const gltfx_frame_tick &tick) noexcept {
    auto *object = static_cast<Object *>(context);
#ifndef NDEBUG
    if constexpr (std::is_base_of_v<gltfx_loop_context_mark, Object>) {
        assert(gltfx_loop_context_mark_is_live(*object) &&
               "gltfx_loop_frame_thunk: the bound object no longer carries its mark - it "
               "was destroyed before, or while, the loop was still calling it");
    }
#endif
    return (object->*Method)(tick);
}

template <class Object, auto Method>
void gltfx_loop_render_thunk(void *context, const gltfx_frame_tick &tick) noexcept {
    auto *object = static_cast<Object *>(context);
#ifndef NDEBUG
    if constexpr (std::is_base_of_v<gltfx_loop_context_mark, Object>) {
        assert(gltfx_loop_context_mark_is_live(*object) &&
               "gltfx_loop_render_thunk: the bound object no longer carries its mark - it "
               "was destroyed before, or while, the loop was still calling it");
    }
#endif
    (object->*Method)(tick);
}

template <class Object, auto Method>
void gltfx_loop_event_thunk(void *context, const gltfx_input_event &event) noexcept {
    auto *object = static_cast<Object *>(context);
#ifndef NDEBUG
    if constexpr (std::is_base_of_v<gltfx_loop_context_mark, Object>) {
        assert(gltfx_loop_context_mark_is_live(*object) &&
               "gltfx_loop_event_thunk: the bound object no longer carries its mark - it "
               "was destroyed before, or while, the loop was still calling it");
    }
#endif
    (object->*Method)(event);
}

// gltfx_loop_delete_thunk - the ONLY thing gltfx_adopt_loop_callbacks()
// below buys over layer 2 alone: without it, the only typed way to
// use layer 2's own destroy_context would be for the consumer to
// write this exact one-liner themselves - which is precisely what
// layer 3 exists to remove (D-LF-8). `noexcept` here carries the SAME
// promise gltfx_loop_context_destroy_fn's own type already requires
// (loop.hpp): if Object's destructor throws, the C++ language ends the
// process at this boundary (std::terminate) before this library's own
// run() is even reached - the same "noexcept is a promise, not a
// proof" truth layer 1's own header comment already states, applied
// here to a destructor instead of a per-frame callback.
template <class Object> void gltfx_loop_delete_thunk(void *context) noexcept {
    delete static_cast<Object *>(context);
}

} // namespace detail

// ============================================================
// WHAT THIS LAYER SOLVES:
// ============================================================
//   - Binds an object-and-method pair to gltfx_loop_callbacks without
//     the consumer writing a single thunk by hand - gltfx_bind_loop_
//     callbacks() (borrow) or gltfx_adopt_loop_callbacks() (hand over,
//     typed, layer 2's own destroy_context filled in for you).
//   - Refuses a temporary at the consumer's OWN call site, in
//     compilation (the `gltfx_bind_loop_callbacks(Object &&) = delete`
//     overload below) - std::move(local_object) or a prvalue argument
//     never compiles.
//   - Refuses, again in compilation, an OnFrame/OnRender/OnEvent that is not `noexcept`, or an
//     OnEvent that returns a value (gltfx_loop_bindable and gltfx_loop_event_bindable above) - the
//     SAME "the mistake surfaces on YOUR build, not as a crash inside this library"
//     property layer 1 already gives a plain function pointer,
//     extended here to a pointer-to-member.
//   - Costs NOTHING beyond layer 1's own five pointers: no allocation,
//     no virtual dispatch, a constant expression when `object` has
//     static storage duration (tests/loop_bind_test.cpp's own
//     constexpr case).
//   - Opt-in liveness checking, layer 4 (loop_context_mark.hpp): when `Object` inherits from
//     `gltfx_loop_context_mark`, the three thunks that call a method assert, in a build where
//     NDEBUG is undefined, that the bound object still carries its mark before calling through -
//     see that header's own top comment for what this catches and
//     what it does not. An `Object` that does not inherit from the
//     mark pays nothing for this: the check is an `if constexpr`
//     branch that does not exist in the compiled code otherwise.
// ============================================================
// WHAT THIS LAYER DOES NOT SOLVE - truth (c), stated so nobody has to
// infer it from an absence (docs/plano-loop-callbacks.md sec.
// 3.3):
// ============================================================
//   Borrowing (gltfx_bind_loop_callbacks) makes YOU responsible for
//   `object` outliving the loop - exactly as layer 1's own bare
//   `void *context` already required; layer 3 changes nothing about
//   WHO is responsible, only HOW the pointer is produced. The
//   temporary refusal above catches only the single most common
//   mistake (passing `my_type{}` directly): it does NOT catch a local
//   object that goes out of scope before run() is called, and it does
//   NOT catch a std::unique_ptr<my_type> reset to something else
//   partway through the loop's own lifetime - both stay the
//   consumer's own responsibility to avoid, the same way an ordinary
//   dangling pointer always is in C++.
//
//   Three ways to fill in gltfx_loop_callbacks::on_frame/on_render,
//   side by side - layer 3 (this header) is needed for ONLY the
//   third:
//
//     // 1. A free function - plain assignment, no layer 3:
//     callbacks.on_frame = &my_free_on_frame;
//
//     // 2. A stateless lambda that converts directly (layer 1's own
//     //    property, tests/loop_callbacks_type_test.cpp) - still no
//     //    layer 3, as long as it is declared `noexcept`:
//     callbacks.on_frame = [](void *, const gltfx_frame_tick &) noexcept { return true; };
//
//     // 3. An object-and-method pair - what THIS header is for:
//     callbacks = gltfx_bind_loop_callbacks<&app::on_frame, &app::on_render>(my_app);
//     // with the events of the keyboard and the mouse too, through
//     // `void on_event(const gltfx_input_event &event) noexcept`:
//     callbacks =
//         gltfx_bind_loop_callbacks<&app::on_frame, &app::on_render, &app::on_event>(my_app);
// ============================================================

// gltfx_bind_loop_callbacks - BORROWS `object`: `context` is
// `&object`, `destroy_context` is left null (layer 2's own "nullptr
// means borrowed", loop.hpp). Never allocates, never copies `object` -
// the returned gltfx_loop_callbacks::context is the SAME address as
// `&object`, byte for byte (tests/loop_bind_test.cpp's own constexpr
// case (i)).
template <auto OnFrame, auto OnRender, class Object>
    requires detail::gltfx_loop_bindable<OnFrame, OnRender, Object>
[[nodiscard]] constexpr gltfx_loop_callbacks gltfx_bind_loop_callbacks(Object &object) noexcept {
    return gltfx_loop_callbacks{
        .context = &object,
        .on_frame = &detail::gltfx_loop_frame_thunk<Object, OnFrame>,
        .on_render = &detail::gltfx_loop_render_thunk<Object, OnRender>,
        .on_event = nullptr,
        .destroy_context = nullptr,
    };
}

// The overload the compiler actually PICKS for a temporary (F15,
// docs/plano-loop-callbacks.md) - NOT what refuses it. The
// non-const lvalue reference above already refuses an rvalue argument
// on its own: proved by `loop_bind_test` (S1c red-before-green, this
// sub-slice's own implementation step) by compiling
// gltfx_bind_loop_callbacks() with ONLY the `Object &` overload above
// and no deleted overload at all - its own `binds_temporary`/
// `binds_rvalue` static_assert(s) were already green. This overload
// exists ONLY for
// the MESSAGE a consumer reads: without it, a temporary produces a
// generic "no matching function" from the `Object &` overload's own
// failed reference binding; with it, the temporary becomes the BEST
// match (an rvalue binds an rvalue reference exactly), so the
// diagnostic becomes "use of deleted function
// 'gltfx_bind_loop_callbacks(Object&&)'", pointing at the consumer's
// own call site instead of a generic deduction failure. Keep this
// comment - a future reader who deletes this overload "as dead code"
// would be right that nothing stops compiling, and wrong that nothing
// was lost.
template <auto OnFrame, auto OnRender, class Object>
gltfx_loop_callbacks gltfx_bind_loop_callbacks(Object &&) = delete;

// The same borrowing form with the input method too: on_event is called once per event of the
// step. The two-method form above stays as it is, and its on_event is still null.
template <auto OnFrame, auto OnRender, auto OnEvent, class Object>
    requires detail::gltfx_loop_bindable<OnFrame, OnRender, Object> &&
             detail::gltfx_loop_event_bindable<OnEvent, Object>
[[nodiscard]] constexpr gltfx_loop_callbacks gltfx_bind_loop_callbacks(Object &object) noexcept {
    return gltfx_loop_callbacks{
        .context = &object,
        .on_frame = &detail::gltfx_loop_frame_thunk<Object, OnFrame>,
        .on_render = &detail::gltfx_loop_render_thunk<Object, OnRender>,
        .on_event = &detail::gltfx_loop_event_thunk<Object, OnEvent>,
        .destroy_context = nullptr,
    };
}

template <auto OnFrame, auto OnRender, auto OnEvent, class Object>
gltfx_loop_callbacks gltfx_bind_loop_callbacks(Object &&) = delete;

// gltfx_adopt_loop_callbacks - HANDS OVER `heap_object`: `context` is
// `heap_object`, `destroy_context` is the typed delete thunk above -
// layer 2's own "non-null means handed over" (loop.hpp) - so `run()`
// (or `set_callbacks()`) destroys it exactly once, through `delete`,
// on whichever lifetime the consumer's own call chooses (gltfx_loop_
// callbacks::destroy_context's own header comment). `heap_object` MUST
// already be on the heap (`new Object(...)`) - this function never
// allocates one; it only fills in the typed thunk that will eventually
// `delete` it (D-LF-8: the only alternative, without this function, is
// the consumer hand-writing that exact one-liner themselves for every
// type they adopt). Takes a raw pointer, never `std::unique_ptr` or
// anything else from the standard library, on purpose - the same
// boundary-extended-to-the-header-by-coherence rule the plan's own
// sec. 3.3 states for this exact signature (GODS_LAWS.md GL-07/GL-22).
template <auto OnFrame, auto OnRender, class Object>
    requires detail::gltfx_loop_bindable<OnFrame, OnRender, Object>
[[nodiscard]] constexpr gltfx_loop_callbacks
gltfx_adopt_loop_callbacks(Object *heap_object) noexcept {
    return gltfx_loop_callbacks{
        .context = heap_object,
        .on_frame = &detail::gltfx_loop_frame_thunk<Object, OnFrame>,
        .on_render = &detail::gltfx_loop_render_thunk<Object, OnRender>,
        .on_event = nullptr,
        .destroy_context = &detail::gltfx_loop_delete_thunk<Object>,
    };
}

// Hands over `heap_object` with the input method too (see gltfx_bind_loop_callbacks above).
template <auto OnFrame, auto OnRender, auto OnEvent, class Object>
    requires detail::gltfx_loop_bindable<OnFrame, OnRender, Object> &&
             detail::gltfx_loop_event_bindable<OnEvent, Object>
[[nodiscard]] constexpr gltfx_loop_callbacks
gltfx_adopt_loop_callbacks(Object *heap_object) noexcept {
    return gltfx_loop_callbacks{
        .context = heap_object,
        .on_frame = &detail::gltfx_loop_frame_thunk<Object, OnFrame>,
        .on_render = &detail::gltfx_loop_render_thunk<Object, OnRender>,
        .on_event = &detail::gltfx_loop_event_thunk<Object, OnEvent>,
        .destroy_context = &detail::gltfx_loop_delete_thunk<Object>,
    };
}

} // namespace glintfx
