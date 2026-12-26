// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstddef>
#include <string>
#include <string_view>

#include "draw2d/clip_shape_glsl.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// clip_shape_glsl_test.cpp - R2D-CLIP-SHAPE, slice F3b2: the STRUCTURE of the clip coverage
// snippet. These are source rules, checked on the text: the pixel values are proved by F5 in the
// container (GL-09), not here. Each rule is written from the plan (§2 items 9 and 10, §4) before
// the snippet.

namespace {

using glintfx::draw2d::clip_shape_glsl_source;
using glintfx::draw2d::k_clip_steps;

bool has(std::string_view text, std::string_view needle) {
    return text.find(needle) != std::string_view::npos;
}

// The lines of the snippet that open a loop.
std::string loop_lines(std::string_view text) {
    std::string out;
    std::size_t start = 0;
    while (start < text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string_view::npos) {
            end = text.size();
        }
        const std::string_view line = text.substr(start, end - start);
        if (has(line, "for (")) {
            out.append(line);
            out.push_back('\n');
        }
        start = end + 1;
    }
    return out;
}

void declares_the_clip_block_of_sixty_four_shapes() {
    const std::string_view text = clip_shape_glsl_source();
    GLINTFX_CHECK(has(text, "layout(std140) uniform clip_block"));
    GLINTFX_CHECK(has(text, "shapes[64]"));
    GLINTFX_CHECK(has(text, "count"));
}

void names_the_fixed_step_count_of_sixty_four() {
    const std::string_view text = clip_shape_glsl_source();
    GLINTFX_CHECK(k_clip_steps == 64);
    GLINTFX_CHECK(has(text, "const int k_clip_steps = 64;"));
    GLINTFX_CHECK(has(text, "clip_coverage"));
}

void every_loop_has_a_literal_bound() {
    const std::string loops = loop_lines(clip_shape_glsl_source());
    GLINTFX_CHECK(!loops.empty());
    GLINTFX_CHECK(has(loops, "< 64"));
    // A loop bound that reads a uniform or the chain count is not allowed.
    GLINTFX_CHECK(!has(loops, "count"));
    GLINTFX_CHECK(!has(loops, "u_"));
}

// The bisection loop of the ellipse root takes its bound from the C++ constant, so that changing
// k_clip_steps changes the GLSL: the loop names the identifier, and the declaration carries the
// value of the constant, not a second literal.
void bisection_loop_is_driven_by_the_constant() {
    const std::string_view text = clip_shape_glsl_source();
    GLINTFX_CHECK(has(text, "for (int i = 0; i < k_clip_steps; ++i)"));
    GLINTFX_CHECK(has(text, "const int k_clip_steps = " + std::to_string(k_clip_steps) + ";"));
}

void clip_code_takes_no_derivative_and_no_texture() {
    const std::string_view text = clip_shape_glsl_source();
    GLINTFX_CHECK(
        !text.empty()); // an empty snippet has no derivative by accident: it is not a pass
    GLINTFX_CHECK(!has(text, "fwidth"));
    GLINTFX_CHECK(!has(text, "dFdx"));
    GLINTFX_CHECK(!has(text, "dFdy"));
    GLINTFX_CHECK(!has(text, "textureGrad"));
    GLINTFX_CHECK(!has(text, "texture("));
}

void adds_no_discard_of_its_own() {
    const std::string_view text = clip_shape_glsl_source();
    GLINTFX_CHECK(!text.empty()); // an empty snippet has no discard by accident: it is not a pass
    GLINTFX_CHECK(!has(text, "discard"));
}

} // namespace

GLINTFX_TEST(clip_shape_glsl_block_declared) { declares_the_clip_block_of_sixty_four_shapes(); }
GLINTFX_TEST(clip_shape_glsl_fixed_steps) { names_the_fixed_step_count_of_sixty_four(); }
GLINTFX_TEST(clip_shape_glsl_bisection_driven_by_constant) {
    bisection_loop_is_driven_by_the_constant();
}
GLINTFX_TEST(clip_shape_glsl_literal_loop_bounds) { every_loop_has_a_literal_bound(); }
GLINTFX_TEST(clip_shape_glsl_no_derivative) { clip_code_takes_no_derivative_and_no_texture(); }
GLINTFX_TEST(clip_shape_glsl_no_discard) { adds_no_discard_of_its_own(); }
