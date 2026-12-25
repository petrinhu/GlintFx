// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <concepts>
#include <type_traits>

#include <glintfx/app/app.hpp>

// app_bind.hpp: binds a game's methods to gltfx_app_callbacks.
//
// The game stays the caller's with gltfx_bind_app_callbacks(); gltfx_adopt_app_callbacks() hands it
// over: glintfx deletes it once when the run returns. The window test proves that for the run's own
// exits and for a second run refused while one is active. Both forms bind the same pointers.

namespace glintfx {

namespace detail {

template <class G, void (G::*M)(gltfx_app &, const gltfx_frame_tick &) noexcept>
void app_frame_thunk(void *context, gltfx_app &app, const gltfx_frame_tick &tick) noexcept {
    (static_cast<G *>(context)->*M)(app, tick);
}

template <class G, void (G::*M)(gltfx_app &, const gltfx_frame_tick &) noexcept>
void app_render_thunk(void *context, gltfx_app &app, const gltfx_frame_tick &tick) noexcept {
    (static_cast<G *>(context)->*M)(app, tick);
}

template <class G, gltfx_rslt<void> (G::*M)(gltfx_app &) noexcept>
gltfx_rslt<void> app_start_thunk(void *context, gltfx_app &app) noexcept {
    return (static_cast<G *>(context)->*M)(app);
}

template <class G, void (G::*M)(gltfx_app &, const gltfx_input_event &) noexcept>
void app_event_thunk(void *context, gltfx_app &app, const gltfx_input_event &event) noexcept {
    (static_cast<G *>(context)->*M)(app, event);
}

template <class G, void (G::*M)(gltfx_app &) noexcept>
void app_stop_thunk(void *context, gltfx_app &app) noexcept {
    (static_cast<G *>(context)->*M)(app);
}

template <class G> void app_delete_thunk(void *context) noexcept {
    delete static_cast<G *>(context);
}

// Name-presence probe. A name that exists in G must count as present even when it is overloaded:
// an overloaded name has no single address, so &G::name alone would read it as absent. G is
// therefore derived together with this base: a name present in G becomes ambiguous in app_probe<G>,
// and a name absent from G resolves unambiguously to the base. Only non-final classes get here
// (app_by_name_ok refuses the final ones first), because a final class cannot be a base.
struct app_name_probe {
    void on_start();
    void on_event();
    void on_stop();
};

// The second base is the detection itself: single inheritance cannot tell an overloaded name
// (present) from an absent one. app_probe<G> is only named inside requires-expressions, never
// built.
// NOLINTNEXTLINE(misc-multiple-inheritance) reason: the second base is the probe, see above
template <class G> struct app_probe : G, app_name_probe {};

template <class G> constexpr bool app_names_on_start() {
    return !requires { &app_probe<G>::on_start; };
}

template <class G> constexpr bool app_names_on_event() {
    return !requires { &app_probe<G>::on_event; };
}

template <class G> constexpr bool app_names_on_stop() {
    return !requires { &app_probe<G>::on_stop; };
}

template <class G>
concept app_has_on_start = app_names_on_start<G>();
template <class G>
concept app_has_on_event = app_names_on_event<G>();
template <class G>
concept app_has_on_stop = app_names_on_stop<G>();

template <class G>
concept app_frame_shape = std::same_as<decltype(&G::on_frame),
                                       void (G::*)(gltfx_app &, const gltfx_frame_tick &) noexcept>;
template <class G>
concept app_render_shape =
    std::same_as<decltype(&G::on_render),
                 void (G::*)(gltfx_app &, const gltfx_frame_tick &) noexcept>;
template <class G>
concept app_start_shape =
    std::same_as<decltype(&G::on_start), gltfx_rslt<void> (G::*)(gltfx_app &) noexcept>;
template <class G>
concept app_event_shape =
    std::same_as<decltype(&G::on_event),
                 void (G::*)(gltfx_app &, const gltfx_input_event &) noexcept>;
template <class G>
concept app_stop_shape = std::same_as<decltype(&G::on_stop), void (G::*)(gltfx_app &) noexcept>;

template <class G>
concept app_by_name_ok =
    !std::is_final_v<G> && app_frame_shape<G> && app_render_shape<G> &&
    (!app_has_on_start<G> || app_start_shape<G>) && (!app_has_on_event<G> || app_event_shape<G>) &&
    (!app_has_on_stop<G> || app_stop_shape<G>);

// Fills the method pointers of callbacks from a method table. Touches no object: a null G* adopted
// uses it too, so a null game still gets a well-formed callbacks struct.
template <class G, auto Methods>
constexpr void app_fill_methods(gltfx_app_callbacks &callbacks) noexcept {
    callbacks.on_frame = &app_frame_thunk<G, Methods.on_frame>;
    callbacks.on_render = &app_render_thunk<G, Methods.on_render>;
    if constexpr (Methods.on_start != nullptr) {
        callbacks.on_start = &app_start_thunk<G, Methods.on_start>;
    }
    if constexpr (Methods.on_event != nullptr) {
        callbacks.on_event = &app_event_thunk<G, Methods.on_event>;
    }
    if constexpr (Methods.on_stop != nullptr) {
        callbacks.on_stop = &app_stop_thunk<G, Methods.on_stop>;
    }
}

// By name: the thunks are taken from the names the game really has. on_start, on_event and on_stop
// are bound only when the game has the name; a wrong shape never gets here (app_by_name_ok).
template <class G> constexpr void app_fill_by_name(gltfx_app_callbacks &callbacks) noexcept {
    callbacks.on_frame = &app_frame_thunk<G, &G::on_frame>;
    callbacks.on_render = &app_render_thunk<G, &G::on_render>;
    if constexpr (app_has_on_start<G>) {
        callbacks.on_start = &app_start_thunk<G, &G::on_start>;
    }
    if constexpr (app_has_on_event<G>) {
        callbacks.on_event = &app_event_thunk<G, &G::on_event>;
    }
    if constexpr (app_has_on_stop<G>) {
        callbacks.on_stop = &app_stop_thunk<G, &G::on_stop>;
    }
}

// Always false, but dependent on G: a static_assert on it fires only when the template is
// instantiated.
template <class> inline constexpr bool dependent_false = false;

} // namespace detail

// The explicit form: a table of method pointers, the designators follow its declaration order.
template <class G> struct gltfx_app_methods {
    gltfx_rslt<void> (G::*on_start)(gltfx_app &) noexcept = nullptr;
    void (G::*on_frame)(gltfx_app &, const gltfx_frame_tick &) noexcept = nullptr;
    void (G::*on_render)(gltfx_app &, const gltfx_frame_tick &) noexcept = nullptr;
    void (G::*on_event)(gltfx_app &, const gltfx_input_event &) noexcept = nullptr;
    void (G::*on_stop)(gltfx_app &) noexcept = nullptr;
};

// A final class cannot be bound by name. This overload exists to carry the message: the explicit
// form (gltfx_app_methods) is the way in. Its body is instantiated only when a final class is
// passed, so the diagnostic names the class and the way out.
template <class G>
    requires(std::is_final_v<G> && !std::is_const_v<G>)
[[nodiscard]] constexpr gltfx_app_callbacks gltfx_bind_app_callbacks(G &) noexcept {
    static_assert(detail::dependent_false<G>,
                  "a final class cannot be bound by name; use gltfx_app_methods");
    return {};
}

// By name: on_frame and on_render are required; the other three are bound when the struct has them.
// A final class cannot be bound by name: use gltfx_app_methods, the explicit form.
template <class G>
    requires(detail::app_by_name_ok<G> && !std::is_const_v<G>)
[[nodiscard]] constexpr gltfx_app_callbacks gltfx_bind_app_callbacks(G &game) noexcept {
    gltfx_app_callbacks callbacks;
    detail::app_fill_by_name<G>(callbacks);
    callbacks.context = static_cast<void *>(&game);
    return callbacks;
}

// A const game cannot be bound by name: the run calls its methods through the context it is given,
// and a const game would have to be cast away. Refused by name, like a final class.
template <class G>
    requires std::is_const_v<G>
[[nodiscard]] gltfx_app_callbacks gltfx_bind_app_callbacks(G &) noexcept {
    static_assert(detail::dependent_false<G>,
                  "a const game cannot be bound by name; bind a non-const game");
    return {};
}

// The explicit form, by value: the table is a template argument, so a misspelled or missing
// required field is a compile error, and a wrong shape never reaches a thunk.
template <auto Methods, class G>
    requires(std::same_as<decltype(Methods), gltfx_app_methods<G>> && Methods.on_frame != nullptr &&
             Methods.on_render != nullptr && !std::is_const_v<G>)
[[nodiscard]] constexpr gltfx_app_callbacks gltfx_bind_app_callbacks(G &game) noexcept {
    gltfx_app_callbacks callbacks;
    detail::app_fill_methods<G, Methods>(callbacks);
    callbacks.context = static_cast<void *>(&game);
    return callbacks;
}

// A const game is refused through a table as well: the same refusal as by name, with a sentence
// that names the explicit form, so the way out is the one the message gives.
template <auto Methods, class G>
    requires(std::same_as<decltype(Methods), gltfx_app_methods<G>> && std::is_const_v<G>)
[[nodiscard]] gltfx_app_callbacks gltfx_bind_app_callbacks(G &) noexcept {
    static_assert(detail::dependent_false<G>,
                  "a const game cannot be bound through gltfx_app_methods; bind a non-const game");
    return {};
}

// A const game cannot be adopted by name: the same refusal as bind, for the same reason.
template <class G>
    requires std::is_const_v<G>
[[nodiscard]] gltfx_app_callbacks gltfx_adopt_app_callbacks(G *) noexcept {
    static_assert(detail::dependent_false<G>,
                  "a const game cannot be adopted by name; adopt a non-const game");
    return {};
}

// A final class cannot be adopted by name: the same message as bind, for the same reason.
template <class G>
    requires(std::is_final_v<G> && !std::is_const_v<G>)
[[nodiscard]] constexpr gltfx_app_callbacks gltfx_adopt_app_callbacks(G *) noexcept {
    static_assert(detail::dependent_false<G>,
                  "a final class cannot be adopted by name; use gltfx_app_methods");
    return {};
}

// Handed over: glintfx deletes the game once when the run returns. A null G* is not refused here:
// the run refuses it, with invalid_argument and rejected "context". As with bind, a final class
// cannot be adopted by name: use gltfx_app_methods.
template <class G>
    requires(detail::app_by_name_ok<G> && !std::is_const_v<G>)
[[nodiscard]] constexpr gltfx_app_callbacks gltfx_adopt_app_callbacks(G *game) noexcept {
    gltfx_app_callbacks callbacks;
    detail::app_fill_by_name<G>(callbacks);
    callbacks.context = static_cast<void *>(game);
    callbacks.destroy_context = &detail::app_delete_thunk<G>;
    return callbacks;
}

// The explicit form of adopt: the same table as bind, and the game is deleted once when the run
// returns. A null G* is accepted here too: the run refuses it by name.
template <auto Methods, class G>
    requires(std::same_as<decltype(Methods), gltfx_app_methods<G>> && Methods.on_frame != nullptr &&
             Methods.on_render != nullptr && !std::is_const_v<G>)
[[nodiscard]] constexpr gltfx_app_callbacks gltfx_adopt_app_callbacks(G *game) noexcept {
    gltfx_app_callbacks callbacks;
    detail::app_fill_methods<G, Methods>(callbacks);
    callbacks.context = static_cast<void *>(game);
    callbacks.destroy_context = &detail::app_delete_thunk<G>;
    return callbacks;
}

} // namespace glintfx
