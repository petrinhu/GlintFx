// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <glintfx/core/easing.hpp>

#include "core/easing_access.hpp"

// core/easing_named.cpp - ANIM-EASING: the 35 named constructors that cannot fail. Each one is a
// fixed curve, so it builds its value directly; the four CSS keywords carry their points.
namespace glintfx {

gltfx_easing gltfx_easing_linear() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::linear, {});
}
gltfx_easing gltfx_easing_css_ease() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::css_ease, {0.25, 0.1, 0.25, 1.0});
}
gltfx_easing gltfx_easing_css_ease_in() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::css_ease_in, {0.42, 0.0, 1.0, 1.0});
}
gltfx_easing gltfx_easing_css_ease_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::css_ease_out, {0.0, 0.0, 0.58, 1.0});
}
gltfx_easing gltfx_easing_css_ease_in_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::css_ease_in_out, {0.42, 0.0, 0.58, 1.0});
}
gltfx_easing gltfx_easing_sine_in() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::sine_in, {});
}
gltfx_easing gltfx_easing_sine_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::sine_out, {});
}
gltfx_easing gltfx_easing_sine_in_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::sine_in_out, {});
}
gltfx_easing gltfx_easing_quad_in() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::quad_in, {});
}
gltfx_easing gltfx_easing_quad_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::quad_out, {});
}
gltfx_easing gltfx_easing_quad_in_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::quad_in_out, {});
}
gltfx_easing gltfx_easing_cubic_in() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::cubic_in, {});
}
gltfx_easing gltfx_easing_cubic_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::cubic_out, {});
}
gltfx_easing gltfx_easing_cubic_in_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::cubic_in_out, {});
}
gltfx_easing gltfx_easing_quart_in() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::quart_in, {});
}
gltfx_easing gltfx_easing_quart_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::quart_out, {});
}
gltfx_easing gltfx_easing_quart_in_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::quart_in_out, {});
}
gltfx_easing gltfx_easing_quint_in() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::quint_in, {});
}
gltfx_easing gltfx_easing_quint_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::quint_out, {});
}
gltfx_easing gltfx_easing_quint_in_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::quint_in_out, {});
}
gltfx_easing gltfx_easing_expo_in() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::expo_in, {});
}
gltfx_easing gltfx_easing_expo_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::expo_out, {});
}
gltfx_easing gltfx_easing_expo_in_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::expo_in_out, {});
}
gltfx_easing gltfx_easing_circ_in() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::circ_in, {});
}
gltfx_easing gltfx_easing_circ_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::circ_out, {});
}
gltfx_easing gltfx_easing_circ_in_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::circ_in_out, {});
}
gltfx_easing gltfx_easing_back_in() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::back_in, {});
}
gltfx_easing gltfx_easing_back_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::back_out, {});
}
gltfx_easing gltfx_easing_back_in_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::back_in_out, {});
}
gltfx_easing gltfx_easing_elastic_in() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::elastic_in, {});
}
gltfx_easing gltfx_easing_elastic_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::elastic_out, {});
}
gltfx_easing gltfx_easing_elastic_in_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::elastic_in_out, {});
}
gltfx_easing gltfx_easing_bounce_in() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::bounce_in, {});
}
gltfx_easing gltfx_easing_bounce_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::bounce_out, {});
}
gltfx_easing gltfx_easing_bounce_in_out() noexcept {
    return easing_access::make_fixed(gltfx_easing_kind::bounce_in_out, {});
}

} // namespace glintfx
