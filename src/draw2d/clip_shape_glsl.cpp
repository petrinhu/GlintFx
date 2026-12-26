// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_shape_glsl.hpp"

#include <array>
#include <cstddef>

// draw2d/clip_shape_glsl.cpp - R2D-CLIP-SHAPE, slice F3b2: the GLSL 330 core text of the clip
// coverage. The text has no #version: the caller splices it after the version line of the clip
// variant. The layout of clip_entry is the one of clip_shape_buffer.hpp (four vec4 per shape).
//
// The distance to a rounded, turned rectangle with elliptical corners. Outside the straight part of
// the box the distance is the box distance; in a corner it is the distance to that corner's
// ellipse, found by bisection on the Lagrange parameter of Eberly's normalised form, with
// k_clip_steps fixed steps (the count never depends on the pixel or on the shape). The coverage of
// a smooth edge is clamp(0.5 - d, 0, 1); a hard edge covers the pixels whose centre is inside. The
// chain multiplies its coverages. The pixel proof of these values is F5, in the container.
namespace glintfx::draw2d {

namespace {

// The snippet is built at compile time: the C++ constant k_clip_steps is written as decimal digits
// between the two halves of the text, so the value has one source (draw2d/clip_shape_glsl.hpp) and
// the function allocates nothing and cannot throw.
constexpr std::string_view k_decl_prefix = "\nconst int k_clip_steps = ";

constexpr std::string_view k_body = R"GLSL(;

struct clip_entry {
    vec4 a; // centre x, centre y, half width, half height
    vec4 b; // cos(turn), sin(turn), hard (1) or smooth (0), padding
    vec4 c; // top left rx, top left ry, top right rx, top right ry
    vec4 d; // bottom right rx, bottom right ry, bottom left rx, bottom left ry
};

layout(std140) uniform clip_block {
    ivec4 header; // header.x is the count of shapes of the chain
    clip_entry shapes[64];
};

// Signed distance from u (u.x > 0 and u.y > 0, in the frame of the corner centre) to the ellipse of
// semi-axes r. Negative inside. The root of g(t) = |q(t)|^2 - 1 is bracketed and bisected.
float clip_ellipse_signed(vec2 u, vec2 r) {
    vec2 r2 = r * r;
    bool inside = dot(u / r, u / r) <= 1.0;
    float lo = inside ? -0.999999 * min(r2.x, r2.y) : 0.0;
    float hi = inside ? 0.0 : r.x * u.x + r.y * u.y;
    for (int i = 0; i < k_clip_steps; ++i) {
        float t = 0.5 * (lo + hi);
        vec2 g = vec2(r.x * u.x / (t + r2.x), r.y * u.y / (t + r2.y));
        if (dot(g, g) > 1.0) {
            lo = t;
        } else {
            hi = t;
        }
    }
    float t = 0.5 * (lo + hi);
    vec2 closest = vec2(r2.x * u.x / (t + r2.x), r2.y * u.y / (t + r2.y));
    float magnitude = length(u - closest);
    return inside ? -magnitude : magnitude;
}

// Signed distance from the pixel centre to the edge of one shape, in pixels.
float clip_shape_distance(clip_entry s, vec2 pixel) {
    vec2 offset = pixel - s.a.xy;
    float cs = s.b.x;
    float sn = s.b.y;
    vec2 p = vec2(cs * offset.x + sn * offset.y, -sn * offset.x + cs * offset.y);
    vec2 q = abs(p);
    vec2 half_size = s.a.zw;
    vec2 r;
    if (p.x < 0.0) {
        r = p.y < 0.0 ? s.c.xy : s.d.zw;
    } else {
        r = p.y < 0.0 ? s.c.zw : s.d.xy;
    }
    float dist = max(q.x - half_size.x, q.y - half_size.y);
    vec2 corner_centre = half_size - r;
    if (r.x > 0.0 && r.y > 0.0 && q.x > corner_centre.x && q.y > corner_centre.y) {
        dist = clip_ellipse_signed(q - corner_centre, r);
    }
    return dist;
}

// The coverage of one shape at a pixel centre: a hard edge is 1 or 0, a smooth edge is clamped.
float clip_shape_coverage_one(clip_entry s, vec2 pixel) {
    float d = clip_shape_distance(s, pixel);
    return s.b.z > 0.5 ? (d <= 0.0 ? 1.0 : 0.0) : clamp(0.5 - d, 0.0, 1.0);
}

// The coverage of the whole chain at a pixel centre: the product over its shapes, in push order.
float clip_coverage(vec2 pixel) {
    float cov = 1.0;
    for (int i = 0; i < 64; ++i) {
        if (i >= header.x) {
            break;
        }
        cov *= clip_shape_coverage_one(shapes[i], pixel);
    }
    return cov;
}
)GLSL";

constexpr std::size_t decimal_digits(int value) noexcept {
    std::size_t count = 1;
    while (value >= 10) {
        value /= 10;
        ++count;
    }
    return count;
}

constexpr std::size_t k_source_size =
    k_decl_prefix.size() + decimal_digits(k_clip_steps) + k_body.size();

constexpr std::array<char, k_source_size> build_clip_shape_glsl() noexcept {
    std::array<char, k_source_size> out{};
    std::size_t pos = 0;
    for (const char c : k_decl_prefix) {
        out[pos++] = c;
    }
    const std::size_t digits = decimal_digits(k_clip_steps);
    int value = k_clip_steps;
    for (std::size_t i = digits; i > 0; --i) {
        out[pos + i - 1] = static_cast<char>('0' + value % 10);
        value /= 10;
    }
    pos += digits;
    for (const char c : k_body) {
        out[pos++] = c;
    }
    return out;
}

constexpr std::array<char, k_source_size> k_clip_shape_glsl = build_clip_shape_glsl();

} // namespace

std::string_view clip_shape_glsl_source() noexcept {
    return std::string_view(k_clip_shape_glsl.data(), k_clip_shape_glsl.size());
}

} // namespace glintfx::draw2d
