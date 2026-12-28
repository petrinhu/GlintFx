// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <concepts>
#include <cstddef>
#include <utility>

#include "app/app_impl.hpp"
#include <glintfx/app/app.hpp>
#include <glintfx/app/app_bind.hpp>
#include <glintfx/core/fixed_step.hpp>
#include <glintfx/platform/input/input_event.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// app_bind_test.cpp - APP-RUN 3 (plano w9, criterios 7, 7a, 7b, 7c, 7d), the compile-time half:
// the five method shapes, the by-name binding, the explicit form gltfx_app_methods, and the
// refusals that must stop the build. Written RED before app_bind.hpp exists (GL-20): on this
// header alone the file does not compile, which is the first red, and the runtime cases below
// are the second one.
//
// Negative cases are concepts over a requires-expression: a refused binding makes the concept
// false, so the test asserts it false. A sabotage to record: relaxing the requires-clause into
// "bind if the name exists" turns the wrong-shape negatives green, which is the failure this file
// exists to catch.

namespace {

using glintfx::gltfx_app;
using glintfx::gltfx_frame_tick;
using glintfx::gltfx_input_event;
using glintfx::gltfx_rslt;

// Positive: the shapes of plan 1.1, with the two required methods and the optional ones absent.
struct game_minimal {
    void on_frame(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    void on_render(gltfx_app &, const gltfx_frame_tick &) noexcept {}
};

// Positive: all five methods, each in its exact shape.
struct game_full {
    gltfx_rslt<void> on_start(gltfx_app &) noexcept { return gltfx_rslt<void>::ok(); }
    void on_frame(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    void on_render(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    void on_event(gltfx_app &, const gltfx_input_event &) noexcept {}
    void on_stop(gltfx_app &) noexcept {}
};

// Negative 7: each method without noexcept refuses the binding.
struct no_noexcept_frame {
    void on_frame(gltfx_app &, const gltfx_frame_tick &) {}
    void on_render(gltfx_app &, const gltfx_frame_tick &) noexcept {}
};
struct no_noexcept_render {
    void on_frame(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    void on_render(gltfx_app &, const gltfx_frame_tick &) {}
};
struct no_noexcept_start {
    gltfx_rslt<void> on_start(gltfx_app &) { return gltfx_rslt<void>::ok(); }
    void on_frame(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    void on_render(gltfx_app &, const gltfx_frame_tick &) noexcept {}
};
struct no_noexcept_event {
    void on_frame(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    void on_render(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    void on_event(gltfx_app &, const gltfx_input_event &) {}
};
struct no_noexcept_stop {
    void on_frame(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    void on_render(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    void on_stop(gltfx_app &) {}
};

// Negative 7a: on_start returning void (the shape is gltfx_rslt<void>).
struct start_returns_void {
    void on_start(gltfx_app &) noexcept {}
    void on_frame(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    void on_render(gltfx_app &, const gltfx_frame_tick &) noexcept {}
};

// Negative 7a: on_event with the wrong parameter type.
struct event_wrong_parameter {
    void on_frame(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    void on_render(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    void on_event(gltfx_app &, const gltfx_frame_tick &) noexcept {}
};

// Negative 7a: an overloaded name counts as a wrong shape.
struct overloaded_frame {
    void on_frame(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    void on_frame(gltfx_app &) noexcept {}
    void on_render(gltfx_app &, const gltfx_frame_tick &) noexcept {}
};

// Negative 7a, optional names: an overloaded OPTIONAL name must be refused, not read as absent. The
// overload with the right shape is present so the only defect is the ambiguity. A class with an
// overloaded optional name is non-final, so the detector can see it through a derived probe (see
// app_bind.hpp).
struct overloaded_start {
    void on_frame(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    void on_render(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    gltfx_rslt<void> on_start(gltfx_app &) noexcept { return gltfx_rslt<void>::ok(); }
    void on_start(gltfx_app &, int) noexcept {}
};

struct overloaded_event {
    void on_frame(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    void on_render(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    void on_event(gltfx_app &, const gltfx_input_event &) noexcept {}
    void on_event(gltfx_app &) noexcept {}
};

// A final class: the by-name form cannot see a final game's names reliably, so it is refused and
// the explicit form is the way in. Its methods are correct, so the only defect is the finality.
struct final_game final {
    void on_frame(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    void on_render(gltfx_app &, const gltfx_frame_tick &) noexcept {}
};

// Negative 7a: a required method missing.
struct missing_render {
    void on_frame(gltfx_app &, const gltfx_frame_tick &) noexcept {}
};

template <class G>
concept binds_by_name = requires(G &game) { glintfx::gltfx_bind_app_callbacks(game); };

template <class G>
concept adopts_by_name = requires(G *game) { glintfx::gltfx_adopt_app_callbacks(game); };

static_assert(binds_by_name<game_minimal>, "7: the two required methods bind by name");
static_assert(binds_by_name<game_full>, "7: the five methods bind by name");
static_assert(adopts_by_name<game_minimal>, "7: adopt takes the same shapes");

static_assert(!binds_by_name<no_noexcept_frame>, "7: on_frame without noexcept must not bind");
static_assert(!binds_by_name<no_noexcept_render>, "7: on_render without noexcept must not bind");
static_assert(!binds_by_name<no_noexcept_start>, "7: on_start without noexcept must not bind");
static_assert(!binds_by_name<no_noexcept_event>, "7: on_event without noexcept must not bind");
static_assert(!binds_by_name<no_noexcept_stop>, "7: on_stop without noexcept must not bind");
static_assert(!binds_by_name<start_returns_void>, "7a: on_start returning void must not bind");
static_assert(!binds_by_name<event_wrong_parameter>,
              "7a: on_event with the wrong type must not bind");
static_assert(!binds_by_name<overloaded_frame>, "7a: an overloaded name must not bind");
static_assert(!binds_by_name<overloaded_start>,
              "7a: an overloaded optional on_start must be refused, not absent");
static_assert(!binds_by_name<overloaded_event>,
              "7a: an overloaded optional on_event must be refused, not absent");
static_assert(!binds_by_name<missing_render>, "7: a missing required method must not bind");
// A final class is refused by name by a compiler diagnostic that carries the framework sentence:
// tests/compile_fail/app_final_by_name.cpp, run as app_final_by_name_refused_test (not a concept
// here, because the refusal is a static_assert in the body, which a requires-expression does not
// instantiate).

// 7b: a temporary and an std::move-d object are refused at compile time. The
// requires-expressions are wrapped in concepts over G, so an invalid call is a false
// constraint, not a hard error.
template <class G>
concept binds_temporary = requires { glintfx::gltfx_bind_app_callbacks(G{}); };

template <class G>
concept binds_moved = requires(G game) { glintfx::gltfx_bind_app_callbacks(std::move(game)); };

static_assert(!binds_temporary<game_minimal>, "7b: a temporary must not bind");
static_assert(!binds_moved<game_minimal>, "7b: std::move must not bind");

// 7c: the explicit form. Designators follow the declaration order of
// gltfx_app_methods, and a misspelled name, an unknown field or a missing required
// method is a refusal, never a silent null.
template <class G>
concept explicit_full_binds = requires(G &game) {
    glintfx::gltfx_bind_app_callbacks<(glintfx::gltfx_app_methods<G>{
        .on_start = &G::on_start,
        .on_frame = &G::on_frame,
        .on_render = &G::on_render,
        .on_event = &G::on_event,
        .on_stop = &G::on_stop,
    })>(game);
};

template <class G>
concept explicit_final_binds = requires(G &game) {
    glintfx::gltfx_bind_app_callbacks<(glintfx::gltfx_app_methods<G>{
        .on_frame = &G::on_frame,
        .on_render = &G::on_render,
    })>(game);
};

template <class G>
concept explicit_misspelled_method = requires(G &game) {
    glintfx::gltfx_bind_app_callbacks<(glintfx::gltfx_app_methods<G>{
        .on_frame = &G::on_evnet,
        .on_render = &G::on_render,
    })>(game);
};

template <class G>
concept explicit_misspelled_field = requires(G &game) {
    glintfx::gltfx_bind_app_callbacks<(glintfx::gltfx_app_methods<G>{
        .on_evnet = &G::on_event,
        .on_frame = &G::on_frame,
        .on_render = &G::on_render,
    })>(game);
};

template <class G>
concept explicit_missing_render = requires(G &game) {
    glintfx::gltfx_bind_app_callbacks<(glintfx::gltfx_app_methods<G>{
        .on_frame = &G::on_frame,
    })>(game);
};

static_assert(explicit_full_binds<game_full>, "7c: the five methods, explicit form");
static_assert(explicit_final_binds<final_game>,
              "7c: a final class binds through the explicit form");
static_assert(!explicit_misspelled_method<game_full>, "7c: a misspelled method must not compile");
static_assert(!explicit_misspelled_field<game_full>, "7c: a misspelled field must not compile");
static_assert(!explicit_missing_render<game_full>,
              "7c: a missing required on_render must not compile");

// C1 (CTO D-CTO-1712-08): the explicit form of ADOPT, the per-method forms of both, and the
// refusals for const games and for a missing required method. adopt(nullptr) does not deduce G, so
// a null game is only spelled as a typed null G* (see the runtime half).
struct missing_frame {
    void on_render(gltfx_app &, const gltfx_frame_tick &) noexcept {}
};

template <class G>
concept bind_required2 = requires(G &game) {
    glintfx::gltfx_bind_app_callbacks<(glintfx::gltfx_app_methods<G>{
        .on_frame = &G::on_frame,
        .on_render = &G::on_render,
    })>(game);
};

template <class G>
concept adopt_required2 = requires(G *game) {
    glintfx::gltfx_adopt_app_callbacks<(glintfx::gltfx_app_methods<G>{
        .on_frame = &G::on_frame,
        .on_render = &G::on_render,
    })>(game);
};

template <class G>
concept adopt_full5 = requires(G *game) {
    glintfx::gltfx_adopt_app_callbacks<(glintfx::gltfx_app_methods<G>{
        .on_start = &G::on_start,
        .on_frame = &G::on_frame,
        .on_render = &G::on_render,
        .on_event = &G::on_event,
        .on_stop = &G::on_stop,
    })>(game);
};

template <class G>
concept adopt_misspelled_method = requires(G *game) {
    glintfx::gltfx_adopt_app_callbacks<(glintfx::gltfx_app_methods<G>{
        .on_frame = &G::on_evnet,
        .on_render = &G::on_render,
    })>(game);
};

template <class G>
concept adopt_misspelled_field = requires(G *game) {
    glintfx::gltfx_adopt_app_callbacks<(glintfx::gltfx_app_methods<G>{
        .on_evnet = &G::on_event,
        .on_frame = &G::on_frame,
        .on_render = &G::on_render,
    })>(game);
};

// One optional method at a time, with the two required ones, so a refusal has one cause only.
template <class G>
concept bind_start_form = requires(G &game) {
    glintfx::gltfx_bind_app_callbacks<(glintfx::gltfx_app_methods<G>{
        .on_start = &G::on_start,
        .on_frame = &G::on_frame,
        .on_render = &G::on_render,
    })>(game);
};
template <class G>
concept bind_event_form = requires(G &game) {
    glintfx::gltfx_bind_app_callbacks<(glintfx::gltfx_app_methods<G>{
        .on_frame = &G::on_frame,
        .on_render = &G::on_render,
        .on_event = &G::on_event,
    })>(game);
};
template <class G>
concept bind_stop_form = requires(G &game) {
    glintfx::gltfx_bind_app_callbacks<(glintfx::gltfx_app_methods<G>{
        .on_frame = &G::on_frame,
        .on_render = &G::on_render,
        .on_stop = &G::on_stop,
    })>(game);
};
template <class G>
concept adopt_start_form = requires(G *game) {
    glintfx::gltfx_adopt_app_callbacks<(glintfx::gltfx_app_methods<G>{
        .on_start = &G::on_start,
        .on_frame = &G::on_frame,
        .on_render = &G::on_render,
    })>(game);
};
template <class G>
concept adopt_event_form = requires(G *game) {
    glintfx::gltfx_adopt_app_callbacks<(glintfx::gltfx_app_methods<G>{
        .on_frame = &G::on_frame,
        .on_render = &G::on_render,
        .on_event = &G::on_event,
    })>(game);
};
template <class G>
concept adopt_stop_form = requires(G *game) {
    glintfx::gltfx_adopt_app_callbacks<(glintfx::gltfx_app_methods<G>{
        .on_frame = &G::on_frame,
        .on_render = &G::on_render,
        .on_stop = &G::on_stop,
    })>(game);
};

// A const game is refused by both forms, through the explicit table as well.
template <class G>
concept bind_const_explicit = requires(const G &game) {
    glintfx::gltfx_bind_app_callbacks<(glintfx::gltfx_app_methods<G>{
        .on_frame = &G::on_frame,
        .on_render = &G::on_render,
    })>(game);
};
template <class G>
concept adopt_const_explicit = requires(const G *game) {
    glintfx::gltfx_adopt_app_callbacks<(glintfx::gltfx_app_methods<G>{
        .on_frame = &G::on_frame,
        .on_render = &G::on_render,
    })>(game);
};

// Positives, both forms.
static_assert(adopt_full5<game_full>, "7e: adopt, the five methods, explicit form");
static_assert(adopt_required2<game_minimal>, "7e: adopt, the two required methods");
static_assert(adopt_required2<final_game>, "7e: adopt, a final class through the explicit form");
static_assert(bind_required2<game_minimal>, "7e: bind, the two required methods");
static_assert(bind_start_form<game_full>, "7e: bind, on_start in its exact shape");
static_assert(bind_event_form<game_full>, "7e: bind, on_event in its exact shape");
static_assert(bind_stop_form<game_full>, "7e: bind, on_stop in its exact shape");
static_assert(adopt_start_form<game_full>, "7e: adopt, on_start in its exact shape");
static_assert(adopt_event_form<game_full>, "7e: adopt, on_event in its exact shape");
static_assert(adopt_stop_form<game_full>, "7e: adopt, on_stop in its exact shape");

// Negatives, both forms: the same refusals as the by-name half, through the explicit table.
static_assert(!bind_required2<missing_frame>, "7e: bind refuses a missing on_frame");
static_assert(!bind_required2<missing_render>, "7e: bind refuses a missing on_render");
static_assert(!adopt_required2<missing_frame>, "7e: adopt refuses a missing on_frame");
static_assert(!adopt_required2<missing_render>, "7e: adopt refuses a missing on_render");
static_assert(!bind_required2<no_noexcept_frame>, "7e: bind refuses a non-noexcept on_frame");
static_assert(!bind_required2<no_noexcept_render>, "7e: bind refuses a non-noexcept on_render");
static_assert(!adopt_required2<no_noexcept_frame>, "7e: adopt refuses a non-noexcept on_frame");
static_assert(!adopt_required2<no_noexcept_render>, "7e: adopt refuses a non-noexcept on_render");
static_assert(!bind_start_form<no_noexcept_start>, "7e: bind refuses a non-noexcept on_start");
static_assert(!adopt_start_form<no_noexcept_start>, "7e: adopt refuses a non-noexcept on_start");
static_assert(!bind_event_form<no_noexcept_event>, "7e: bind refuses a non-noexcept on_event");
static_assert(!adopt_event_form<no_noexcept_event>, "7e: adopt refuses a non-noexcept on_event");
static_assert(!bind_stop_form<no_noexcept_stop>, "7e: bind refuses a non-noexcept on_stop");
static_assert(!adopt_stop_form<no_noexcept_stop>, "7e: adopt refuses a non-noexcept on_stop");
static_assert(!bind_start_form<start_returns_void>, "7e: bind refuses on_start returning void");
static_assert(!adopt_start_form<start_returns_void>, "7e: adopt refuses on_start returning void");
static_assert(!bind_event_form<event_wrong_parameter>,
              "7e: bind refuses a wrong on_event parameter");
static_assert(!adopt_event_form<event_wrong_parameter>,
              "7e: adopt refuses a wrong on_event parameter");
static_assert(!explicit_misspelled_method<game_full>, "7e: bind refuses a misspelled method");
static_assert(!adopt_misspelled_method<game_full>, "7e: adopt refuses a misspelled method");
static_assert(!explicit_misspelled_field<game_full>, "7e: bind refuses a misspelled field");
static_assert(!adopt_misspelled_field<game_full>, "7e: adopt refuses a misspelled field");
static_assert(!bind_const_explicit<game_full>, "7e: bind refuses a const game, explicit form");
static_assert(!adopt_const_explicit<game_full>, "7e: adopt refuses a const game, explicit form");

} // namespace

// 7d at compile time (C1): by name and explicit give the same pointers, on a namespace-scope game
// (its address is a constant) and on a typed null G* for adopt. The table is the same one as in the
// runtime half below. If a compiler refused this, the runtime case would stay the only check.
namespace {
game_full g_namespace_game;
constexpr glintfx::gltfx_app_methods<game_full> k_namespace_methods{
    .on_start = &game_full::on_start,
    .on_frame = &game_full::on_frame,
    .on_render = &game_full::on_render,
    .on_event = &game_full::on_event,
    .on_stop = &game_full::on_stop,
};
constexpr game_full *k_null_game = nullptr;
} // namespace

static_assert(glintfx::gltfx_bind_app_callbacks(g_namespace_game).context ==
              glintfx::gltfx_bind_app_callbacks<k_namespace_methods>(g_namespace_game).context);
static_assert(glintfx::gltfx_bind_app_callbacks(g_namespace_game).on_start ==
              glintfx::gltfx_bind_app_callbacks<k_namespace_methods>(g_namespace_game).on_start);
static_assert(glintfx::gltfx_bind_app_callbacks(g_namespace_game).on_frame ==
              glintfx::gltfx_bind_app_callbacks<k_namespace_methods>(g_namespace_game).on_frame);
static_assert(glintfx::gltfx_bind_app_callbacks(g_namespace_game).on_render ==
              glintfx::gltfx_bind_app_callbacks<k_namespace_methods>(g_namespace_game).on_render);
static_assert(glintfx::gltfx_bind_app_callbacks(g_namespace_game).on_event ==
              glintfx::gltfx_bind_app_callbacks<k_namespace_methods>(g_namespace_game).on_event);
static_assert(glintfx::gltfx_bind_app_callbacks(g_namespace_game).on_stop ==
              glintfx::gltfx_bind_app_callbacks<k_namespace_methods>(g_namespace_game).on_stop);
static_assert(glintfx::gltfx_adopt_app_callbacks(k_null_game).destroy_context ==
              glintfx::gltfx_adopt_app_callbacks<k_namespace_methods>(k_null_game).destroy_context);
static_assert(glintfx::gltfx_adopt_app_callbacks(k_null_game).on_frame ==
              glintfx::gltfx_adopt_app_callbacks<k_namespace_methods>(k_null_game).on_frame);
static_assert(glintfx::gltfx_adopt_app_callbacks(k_null_game).context == nullptr);

// Runtime half: bind leaves the context pointing at the game and destroy_context null
// (the game stays the caller's), and every optional method left out is null in the
// struct. A final class binds through the explicit form, and the bound pointers reach
// its methods.
GLINTFX_TEST(final_class_binds_through_the_explicit_form) {
    final_game game;
    constexpr glintfx::gltfx_app_methods<final_game> methods{
        .on_frame = &final_game::on_frame,
        .on_render = &final_game::on_render,
    };
    const glintfx::gltfx_app_callbacks callbacks = glintfx::gltfx_bind_app_callbacks<methods>(game);

    GLINTFX_CHECK(callbacks.context == static_cast<void *>(&game));
    GLINTFX_CHECK(callbacks.destroy_context == nullptr);
    GLINTFX_CHECK(callbacks.on_frame != nullptr);
    GLINTFX_CHECK(callbacks.on_render != nullptr);
    GLINTFX_CHECK(callbacks.on_start == nullptr);
}

GLINTFX_TEST(bind_keeps_the_game_and_leaves_optionals_null) {
    game_minimal game;
    const glintfx::gltfx_app_callbacks callbacks = glintfx::gltfx_bind_app_callbacks(game);

    GLINTFX_CHECK(callbacks.context == static_cast<void *>(&game));
    GLINTFX_CHECK(callbacks.destroy_context == nullptr);
    GLINTFX_CHECK(callbacks.on_start == nullptr);
    GLINTFX_CHECK(callbacks.on_event == nullptr);
    GLINTFX_CHECK(callbacks.on_stop == nullptr);
    GLINTFX_CHECK(callbacks.on_frame != nullptr);
    GLINTFX_CHECK(callbacks.on_render != nullptr);
}

// The thunks reach the right method of the right object: the game records which slot
// ran.
GLINTFX_TEST(thunks_call_the_method_of_the_bound_object) {
    struct recorder {
        int frames = 0;
        int renders = 0;
        void on_frame(glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &) noexcept {
            ++frames;
        }
        void on_render(glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &) noexcept {
            ++renders;
        }
    };
    recorder game;
    const glintfx::gltfx_app_callbacks callbacks = glintfx::gltfx_bind_app_callbacks(game);
    // A real handle, built by the run's own factory: the thunks only forward it, so an empty
    // impl is enough and no reference is formed from a null pointer.
    glintfx::app_impl impl;
    glintfx::gltfx_app app = glintfx::app_impl::handle_of(impl);
    const glintfx::gltfx_frame_tick tick{};

    callbacks.on_frame(callbacks.context, app, tick);
    callbacks.on_render(callbacks.context, app, tick);

    GLINTFX_CHECK(game.frames == 1);
    GLINTFX_CHECK(game.renders == 1);
}

GLINTFX_TEST(adopt_hands_the_game_and_a_destroy_thunk) {
    struct adopted {
        void on_frame(glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &) noexcept {}
        void on_render(glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &) noexcept {}
    };
    adopted *const game = new adopted{};
    const glintfx::gltfx_app_callbacks callbacks = glintfx::gltfx_adopt_app_callbacks(game);

    GLINTFX_CHECK(callbacks.context == static_cast<void *>(game));
    GLINTFX_CHECK(callbacks.destroy_context != nullptr);
    // The thunk must free the game. If the binding left it null, free it here so the
    // red does not leak, and the check above already failed.
    if (callbacks.destroy_context != nullptr) {
        callbacks.destroy_context(callbacks.context);
    } else {
        delete game;
    }
}

// 7d, the runtime half: both forms give the same gltfx_app_callbacks, pointer by
// pointer, for the same game. The compile-time half cannot be a static_assert: the
// bind functions run at run time on a real object, so the comparison is made here.
GLINTFX_TEST(explicit_and_by_name_forms_give_the_same_pointers) {
    game_full game;
    const glintfx::gltfx_app_callbacks by_name = glintfx::gltfx_bind_app_callbacks(game);
    constexpr glintfx::gltfx_app_methods<game_full> methods{
        .on_start = &game_full::on_start,
        .on_frame = &game_full::on_frame,
        .on_render = &game_full::on_render,
        .on_event = &game_full::on_event,
        .on_stop = &game_full::on_stop,
    };
    const glintfx::gltfx_app_callbacks explicit_form =
        glintfx::gltfx_bind_app_callbacks<methods>(game);

    GLINTFX_CHECK(by_name.context == explicit_form.context);
    GLINTFX_CHECK(by_name.on_start == explicit_form.on_start);
    GLINTFX_CHECK(by_name.on_frame == explicit_form.on_frame);
    GLINTFX_CHECK(by_name.on_render == explicit_form.on_render);
    GLINTFX_CHECK(by_name.on_event == explicit_form.on_event);
    GLINTFX_CHECK(by_name.on_stop == explicit_form.on_stop);
}
