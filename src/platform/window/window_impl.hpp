// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <optional>
#include <vector>

#include "platform/input/input_impl.hpp"
#include "platform/input/input_step_roster.hpp"
#include "platform/window/display_impl.hpp"
#include <glintfx/platform/gl/gfx_option.hpp>
#include <glintfx/platform/input/input.hpp>
#include <glintfx/platform/input/input_event.hpp>

#include "platform/window/window_input_link.hpp"

#if defined(_WIN32)
#include "platform/win32/selected_window_adapter.hpp"
#include "platform/win32/window_input_attachment.hpp"
#else
#include "platform/wayland/selected_window_adapter.hpp"
#include "platform/wayland/window_input_attachment.hpp"
#endif

// window_impl.hpp - WL-WINDOW-HANDLE + GL-CONTEXT (docs/plano-w6a-
// janela.md, docs/plano-w6b-placa-e-laco.md D-W6b-25, GODS_LAWS.md
// GL-17): the concrete type glintfx::window_impl (forward-declared,
// opaque, in the public include/glintfx/platform/window/window.hpp)
// actually IS - moved OUT of window_facade.cpp into this shared,
// INTERNAL header (never installed, never under include/glintfx/,
// invisible to a consumer the same way display_impl.hpp already is,
// one directory over) so gl_context_facade.cpp (src/platform/gl/,
// GL-CONTEXT fatia 2b) can reach the SAME definition through gltfx_
// window::internal_impl() (window.hpp's own window_internal_access
// passkey, added by this same fatia) - GODS_LAWS.md GL-17: two
// translation units that both need to know what window_impl IS share
// ONE definition, never a second copy that could drift, the exact
// precedent display_impl.hpp already set for display_facade.cpp/
// window_facade.cpp one fatia ago.
//
// fixed_open_only_gfx_options IS THE NEW FIELD (D-W6b-25, sec. 14.2's
// own "a janela guarda o conjunto em window_impl, nunca em window_
// state"): the resolved set of `open_only` graphics options (gfx_
// option.hpp) the FIRST gltfx_gl_context that ever opened on this
// window fixed - std::nullopt means no context has opened on this
// window yet. window_state (window_state.hpp) is deliberately NOT
// where this lives: window_state is the NEUTRAL, backend-shared VALUE
// TYPE both wayland_window_adapter and win32_window_adapter already
// write into for entirely different facts (size, active/maximized/
// fullscreen, close_requested) - folding an unrelated GL-CONTEXT
// concern into it would be exactly the "monolith de tabela" GODS_
// LAWS.md GL-17 already forbids gfx_option.hpp's own registry from
// becoming. This field lives on window_impl itself instead, right
// next to the adapter it has nothing to do with, because window_impl
// - unlike window_state - is not a value type shared across backends;
// it is this project's own PER-WINDOW bookkeeping struct, and D-W6b-25's
// own fixation is exactly that: a fact about ONE window, read and
// written only by gl_context_facade.cpp, through the SAME passkey
// idiom display_internal_access already established for display_impl.
namespace glintfx {

// One window, pinned on the heap. Members are destroyed in reverse order, and the order below is
// the one the input needs: input_link is LAST, so it detaches while the adapter above is still
// alive (window_input_link.hpp). The display pointer names the display this window was opened
// from, which must outlive it (window.hpp, "THE DISPLAY MUST OUTLIVE IT"); it lives on the heap,
// so moving the gltfx_display never changes its address.
// Proved by: window_input_link_test (the detach sees the surface alive), and by the commit 7 case
// that closes a window with focus and a key held under the sanitizer build
// (c5/commit7-casos.md).
struct window_impl {
    explicit window_impl(display_impl *owner) noexcept;
    window_impl(const window_impl &) = delete;
    window_impl &operator=(const window_impl &) = delete;

    platform::selected_window_adapter adapter;
    display_impl *display = nullptr;
    platform::selected_window_input input_state;
    input_step_member member{};
    input_impl input_view{};
    gltfx_input input;
    std::optional<std::vector<gltfx_gfx_option_entry>> fixed_open_only_gfx_options;
    window_input_link input_link;
};

} // namespace glintfx
