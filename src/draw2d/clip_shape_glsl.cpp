// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_shape_glsl.hpp"

#include <array>
#include <cstddef>

// draw2d/clip_shape_glsl.cpp - R2D-CLIP-SHAPE, slice F3b2: the GLSL 330 core text of the clip
// coverage. The text has no #version: the caller splices it after the version line of the clip
// variant. The layout of clip_entry is the one of clip_shape_buffer.hpp (four vec4 per shape).
//
// The distance to a rounded, turned rectangle with elliptical corners: the box distance, cut by the
// distance to the ellipse of every corner that reaches the pixel, found by bisection on the
// Lagrange parameter of Eberly's normalised form, with k_clip_steps fixed steps (the count never
// depends on the pixel or on the shape). The coverage of a smooth edge is clamp(0.5 - d, 0, 1); a
// hard edge covers the pixels whose centre is inside. The chain multiplies its coverages. The pixel
// proof of these values is F5, in the container.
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
    // A coordinate at round-off level leaves the root below the bracket: keep it off the axis. The
    // distance is 1-Lipschitz, so this moves it by less than 0.0002 px. The sign stays the one of
    // the coordinate as it came.
    u = max(u, vec2(0.0001));
    float lo =inside ? -0.999999 * min(r2.x, r2.y) : 0.0;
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
    // u - closest, written without the subtraction: u - r2 u / (t + r2) = u t / (t + r2). With a
    // radius near the ceiling the two terms are tens of thousands and their difference loses it.
    float magnitude = length(u * t / (t + r2));
    return inside ? -magnitude : magnitude;
}

// Distance from a point inside the shape, at or just past the centre line of a corner (0 < u.x < r.x,
// u.y <= 0), to the arc of that corner, for r.x > r.y: the long axis runs along the line, so the arc
// can pass nearer than any side of the box. For a unit normal n of the arc's quadrant the distance to
// the tangent line, |r n| - n.u, is never under the true one and equals it at the nearest point. That
// point's normal is (u.x / (e - w), -u.y / w), with e = r.x^2 - r.y^2 and w the smallest root of
// (r.x u.x / (e - w))^2 + (r.y u.y / w)^2 = 1, found by bisection.
float clip_arc_past_line(vec2 u, vec2 r) {
    float e = r.x * r.x - r.y * r.y;
    float v = max(-u.y, 0.0001); // on the line itself the normal is the limit from just past it
    float lo = 0.0;
    float hi = e;
    for (int i = 0; i < k_clip_steps; ++i) {
        float w = 0.5 * (lo + hi);
        float rest = max(e - w, 0.000001);
        vec2 g = vec2(r.x * u.x / rest, r.y * v / w);
        if (dot(g, g) > 1.0 && g.x * g.x * w < g.y * g.y * rest) {
            lo = w;
        } else {
            hi = w;
        }
    }
    float w = 0.5 * (lo + hi);
    vec2 n = normalize(vec2(u.x * w, v * max(e - w, 0.0)));
    return length(r * n) - dot(n, u);
}

// The corner on the side `side` of the centre cuts the box with its ellipse, wherever the pixel is:
// a radius above half a side reaches past the middle of the shape, so the quadrant of the pixel
// does not name the corner. Its arc also counts just past the corner's centre line, within the half
// pixel where it can still change the coverage: a flat arc runs that close to the line for a long way.
float clip_corner(float dist, vec2 p, vec2 half_size, vec2 r, vec2 side) {
    vec2 u = side * p - (half_size - r);
    if (r.x <= 0.0 || r.y <= 0.0) {
        return dist;
    }
    if (u.x > 0.0 && u.y > 0.0) {
        return max(dist, clip_ellipse_signed(u, r));
    }
    if (r.x > r.y && u.x > 0.0 && u.x < r.x && u.y > -0.5 && u.y <= 0.0) {
        return max(dist, -clip_arc_past_line(u, r));
    }
    if (r.y > r.x && u.y > 0.0 && u.y < r.y && u.x > -0.5 && u.x <= 0.0) {
        return max(dist, -clip_arc_past_line(u.yx, r.yx));
    }
    return dist;
}

// Signed distance from the pixel centre to the edge of one shape, in pixels: the box, cut by every
// corner. Where two arcs cross at an angle, the larger of the two distances is taken. More than half
// a pixel inside, the value may name a side farther than the edge; the coverage is 1 either way.
float clip_shape_distance(clip_entry s, vec2 pixel) {
    vec2 offset = pixel - s.a.xy;
    float cs = s.b.x;
    float sn = s.b.y;
    vec2 p = vec2(cs * offset.x + sn * offset.y, -sn * offset.x + cs * offset.y);
    vec2 half_size = s.a.zw;
    float dist = max(abs(p.x) - half_size.x, abs(p.y) - half_size.y);
    dist = clip_corner(dist, p, half_size, s.c.xy, vec2(-1.0, -1.0));
    dist = clip_corner(dist, p, half_size, s.c.zw, vec2(1.0, -1.0));
    dist = clip_corner(dist, p, half_size, s.d.xy, vec2(1.0, 1.0));
    return clip_corner(dist, p, half_size, s.d.zw, vec2(-1.0, 1.0));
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
