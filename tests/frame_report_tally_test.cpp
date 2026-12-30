// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <print>
#include <string>

#include "draw2d/frame_report_tally.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// frame_report_tally_test.cpp - R2D-BATCH, fatia B2d (docs/plano-w7d.md sec. 4.3, D-W7D-13 as
// AMENDED by docs/auditoria-api-draw2d.md B0-C2 and PLANO-errata.md sec. 3): the pure atom that
// counts what happened to one frame, decides which piece is refused and why, and produces THE
// report - the ONE place a frame reports anything (drawing calls return nothing).
//
// THE RULE, frozen in the public header of the report (B4):
//   pieces_submitted == pieces_drawn + pieces_refused + pieces_dropped_out_of_memory
// so every piece submitted while a frame is open ends in exactly one of three places. A piece
// submitted while NO frame is open is not part of any frame: it is counted in
// pieces_dropped_outside_frame of the NEXT report, never in pieces_submitted. A frame begun while
// another is open throws the open one away and is counted in frames_abandoned of the next report;
// the pieces of an abandoned frame are counted nowhere else.
//
// B0-C2: a gltfx_rslt holds a value OR an error, so an error could not carry the counts. The
// report therefore ALWAYS exists: finish() returns a status (ok, out_of_memory, no_frame_open) and
// last_report() reads the report of the last finish - also when the status was an error.
//
// THE LITERAL NUMBERS AND TOKENS asserted below are the ones frozen in the header of B0
// (gltfx_draw_2d_refusal: none = 0, not_a_number = 1, infinite = 2, negative_size = 3; tokens
// "none", "not_a_number", "infinite", "negative_size", "unknown"): never through the internal
// constants the code uses, so that the swap to the public names in B4 is caught (D-P1-5's rule).
//
// RED, SEEN: before frame_report_tally.{hpp,cpp} existed, this file's own #include line failed to
// compile; then, against a body that counted nothing, the cells below failed.

using glintfx::gltfx_draw_2d_refusal;
using glintfx::gltfx_draw_2d_refusal_name;
using glintfx::draw2d::finish_status;
using glintfx::draw2d::frame_tally;

namespace {
[[nodiscard]] int number_of(gltfx_draw_2d_refusal reason) { return static_cast<int>(reason); }
} // namespace

GLINTFX_TEST(frame_report_tally_frame_cells) {
    int analyzed = 0;

    // A frame with one refused piece: the piece is submitted and REFUSED, with the token of the
    // FIRST reason; a second refused piece for ANOTHER reason does not change it. A refusal is NOT
    // an error of the frame.
    {
        frame_tally tally;
        tally.begin_frame();
        tally.piece_refused(gltfx_draw_2d_refusal::not_a_number);
        tally.piece_refused(gltfx_draw_2d_refusal::infinite);
        tally.piece_drawn();
        const finish_status status = tally.finish();
        GLINTFX_CHECK(status == finish_status::ok);
        const auto r = tally.last_report();
        GLINTFX_CHECK_EQ(r.pieces_submitted, std::uint64_t{3});
        GLINTFX_CHECK_EQ(r.pieces_drawn, std::uint64_t{1});
        GLINTFX_CHECK_EQ(r.pieces_refused, std::uint64_t{2});
        GLINTFX_CHECK_EQ(number_of(r.first_refusal), 1);
        GLINTFX_CHECK(gltfx_draw_2d_refusal_name(r.first_refusal) == "not_a_number");
        GLINTFX_CHECK_EQ(r.pieces_dropped_out_of_memory, std::uint64_t{0});
        ++analyzed;
    }
    // An EMPTY frame reports zero pieces of every kind, `none` for the first refusal - and the one
    // pixel-direct batch every frame starts with.
    {
        frame_tally tally;
        tally.begin_frame();
        GLINTFX_CHECK(tally.finish() == finish_status::ok);
        const auto r = tally.last_report();
        GLINTFX_CHECK(r.pieces_submitted == 0 && r.pieces_drawn == 0 && r.pieces_refused == 0);
        GLINTFX_CHECK(r.pieces_dropped_out_of_memory == 0 && r.pieces_dropped_outside_frame == 0);
        GLINTFX_CHECK(r.frames_abandoned == 0 && r.flushes == 0 && r.draw_calls == 0);
        GLINTFX_CHECK_EQ(number_of(r.first_refusal), 0);
        GLINTFX_CHECK_EQ(r.batches, std::uint64_t{1});
        ++analyzed;
    }
    // A piece whose flush failed is submitted and ends in pieces_dropped_graphics_failure: not
    // drawn, not refused, not dropped, and NOT an error of the tally (the error of the card is the
    // renderer's).
    {
        frame_tally tally;
        tally.begin_frame();
        tally.piece_drawn();
        tally.piece_dropped_graphics_failure();
        tally.piece_dropped_graphics_failure();
        const finish_status status = tally.finish();
        const auto r = tally.last_report();
        GLINTFX_CHECK(status == finish_status::ok);
        GLINTFX_CHECK_EQ(r.pieces_submitted, std::uint64_t{3});
        GLINTFX_CHECK_EQ(r.pieces_drawn, std::uint64_t{1});
        GLINTFX_CHECK(r.pieces_refused == 0 && r.pieces_dropped_out_of_memory == 0);
        GLINTFX_CHECK_EQ(r.pieces_dropped_graphics_failure, std::uint64_t{2});
        GLINTFX_CHECK_EQ(r.pieces_submitted, r.pieces_drawn + r.pieces_refused +
                                                 r.pieces_dropped_out_of_memory +
                                                 r.pieces_dropped_graphics_failure);
        ++analyzed;
    }
    // Running out of memory becomes a COUNT and ONE error at the end: the status says
    // out_of_memory, and the counts are still readable AFTER the error (B0-C2).
    {
        frame_tally tally;
        tally.begin_frame();
        tally.piece_drawn();
        tally.piece_dropped_out_of_memory();
        tally.piece_dropped_out_of_memory();
        tally.piece_refused(gltfx_draw_2d_refusal::negative_size);
        const finish_status status = tally.finish();
        GLINTFX_CHECK(status == finish_status::out_of_memory);
        const auto r = tally.last_report();
        GLINTFX_CHECK_EQ(r.pieces_submitted, std::uint64_t{4});
        GLINTFX_CHECK_EQ(r.pieces_drawn, std::uint64_t{1});
        GLINTFX_CHECK_EQ(r.pieces_dropped_out_of_memory, std::uint64_t{2});
        GLINTFX_CHECK_EQ(r.pieces_refused, std::uint64_t{1});
        GLINTFX_CHECK_EQ(number_of(r.first_refusal), 3);
        // ... and it stays readable, unchanged, however many times it is read.
        GLINTFX_CHECK_EQ(tally.last_report().pieces_dropped_out_of_memory, std::uint64_t{2});
        ++analyzed;
    }
    // The invariant of the header, over a mix: submitted == drawn + refused +
    // dropped_out_of_memory.
    {
        frame_tally tally;
        tally.begin_frame();
        for (int i = 0; i < 100; ++i) {
            if (i % 5 == 0) {
                tally.piece_refused(gltfx_draw_2d_refusal::infinite);
            } else if (i % 7 == 0) {
                tally.piece_dropped_out_of_memory();
            } else {
                tally.piece_drawn();
            }
        }
        (void)tally.finish();
        const auto r = tally.last_report();
        GLINTFX_CHECK_EQ(r.pieces_submitted, std::uint64_t{100});
        GLINTFX_CHECK_EQ(r.pieces_submitted,
                         r.pieces_drawn + r.pieces_refused + r.pieces_dropped_out_of_memory);
        ++analyzed;
    }
    // Before the FIRST frame every counter reads zero.
    {
        frame_tally tally;
        const auto r = tally.last_report();
        GLINTFX_CHECK(r.pieces_submitted == 0 && r.batches == 0 && r.frames_abandoned == 0);
        ++analyzed;
    }
    // Batches, flushes and draw calls are counted; the frame starts with ONE batch (pixel-direct).
    {
        frame_tally tally;
        tally.begin_frame();
        tally.batch_began();
        tally.batch_began();
        tally.flushed();
        tally.draw_calls_issued(3);
        tally.draw_calls_issued(2);
        (void)tally.finish();
        const auto r = tally.last_report();
        GLINTFX_CHECK_EQ(r.batches, std::uint64_t{3});
        GLINTFX_CHECK_EQ(r.flushes, std::uint64_t{1});
        GLINTFX_CHECK_EQ(r.draw_calls, std::uint64_t{5});
        ++analyzed;
    }
    // A frame begun while another is open throws the open one away: frames_abandoned of the NEXT
    // report, and the pieces of the abandoned frame are counted NOWHERE else. The next report after
    // that one starts again at zero (the counter is "since the previous report").
    {
        frame_tally tally;
        tally.begin_frame();
        tally.piece_drawn();
        tally.piece_refused(gltfx_draw_2d_refusal::infinite);
        tally.begin_frame(); // abandons the first
        tally.piece_drawn();
        (void)tally.finish();
        const auto r = tally.last_report();
        GLINTFX_CHECK_EQ(r.frames_abandoned, std::uint64_t{1});
        GLINTFX_CHECK_EQ(r.pieces_submitted, std::uint64_t{1});
        GLINTFX_CHECK_EQ(r.pieces_refused, std::uint64_t{0});
        GLINTFX_CHECK_EQ(number_of(r.first_refusal), 0);
        tally.begin_frame();
        (void)tally.finish();
        GLINTFX_CHECK_EQ(tally.last_report().frames_abandoned, std::uint64_t{0});
        ++analyzed;
    }
    // A piece submitted with NO frame open (before begin_frame, after finish) is counted in
    // pieces_dropped_outside_frame of the NEXT report, never in pieces_submitted, and only once.
    {
        frame_tally tally;
        tally.piece_outside_frame(); // before any frame
        tally.piece_outside_frame();
        tally.begin_frame();
        tally.piece_drawn();
        (void)tally.finish();
        auto r = tally.last_report();
        GLINTFX_CHECK_EQ(r.pieces_dropped_outside_frame, std::uint64_t{2});
        GLINTFX_CHECK_EQ(r.pieces_submitted, std::uint64_t{1});
        tally.piece_outside_frame(); // after finish
        // the report already made is not disturbed by a piece that belongs to no frame
        GLINTFX_CHECK_EQ(tally.last_report().pieces_submitted, std::uint64_t{1});
        GLINTFX_CHECK_EQ(tally.last_report().pieces_dropped_outside_frame, std::uint64_t{2});
        tally.begin_frame();
        (void)tally.finish();
        r = tally.last_report();
        GLINTFX_CHECK_EQ(r.pieces_dropped_outside_frame, std::uint64_t{1});
        GLINTFX_CHECK_EQ(r.pieces_submitted, std::uint64_t{0});
        ++analyzed;
    }
    // finish() with no frame open is refused by name and does not disturb the last report.
    {
        frame_tally tally;
        tally.begin_frame();
        tally.piece_drawn();
        (void)tally.finish();
        GLINTFX_CHECK(tally.finish() == finish_status::no_frame_open);
        GLINTFX_CHECK_EQ(tally.last_report().pieces_drawn, std::uint64_t{1});
        ++analyzed;
    }
    // last_report() is the report of the last frame that FINISHED, never the frame in progress
    // (B0-C2): frame A ends with known counts, frame B is opened and drawn in, and the report read
    // meanwhile is still A's; it becomes B's only when B finishes.
    {
        frame_tally tally;
        tally.begin_frame();
        tally.piece_drawn();
        tally.piece_drawn();
        tally.piece_refused(gltfx_draw_2d_refusal::infinite);
        (void)tally.finish();
        tally.begin_frame();
        for (int i = 0; i < 5; ++i) {
            tally.piece_drawn();
        }
        tally.draw_calls_issued(9);
        const auto meanwhile = tally.last_report();
        GLINTFX_CHECK_EQ(meanwhile.pieces_submitted, std::uint64_t{3});
        GLINTFX_CHECK_EQ(meanwhile.pieces_drawn, std::uint64_t{2});
        GLINTFX_CHECK_EQ(meanwhile.draw_calls, std::uint64_t{0});
        GLINTFX_CHECK_EQ(number_of(meanwhile.first_refusal), 2);
        (void)tally.finish();
        GLINTFX_CHECK_EQ(tally.last_report().pieces_submitted, std::uint64_t{5});
        GLINTFX_CHECK_EQ(tally.last_report().draw_calls, std::uint64_t{9});
        ++analyzed;
    }
    // The report of the last finished frame survives a frame that is ABANDONED: frame A finishes
    // with one piece, frame B gets three and is thrown away by a new begin_frame(); last_report()
    // is still A's. (Only finish() rewrites the report, never begin_frame(): B0-C2.)
    {
        frame_tally tally;
        tally.begin_frame();
        tally.piece_drawn();
        (void)tally.finish();
        tally.begin_frame();
        tally.piece_drawn();
        tally.piece_drawn();
        tally.piece_drawn();
        tally.begin_frame(); // abandons B
        GLINTFX_CHECK_EQ(tally.last_report().pieces_submitted, std::uint64_t{1});
        GLINTFX_CHECK_EQ(tally.last_report().pieces_drawn, std::uint64_t{1});
        ++analyzed;
    }
    // A frame open after an error frame is a clean frame: no counts leak from the failed one.
    {
        frame_tally tally;
        tally.begin_frame();
        tally.piece_dropped_out_of_memory();
        GLINTFX_CHECK(tally.finish() == finish_status::out_of_memory);
        tally.begin_frame();
        tally.piece_drawn();
        GLINTFX_CHECK(tally.finish() == finish_status::ok);
        const auto r = tally.last_report();
        GLINTFX_CHECK_EQ(r.pieces_dropped_out_of_memory, std::uint64_t{0});
        GLINTFX_CHECK_EQ(r.pieces_drawn, std::uint64_t{1});
        ++analyzed;
    }

    GLINTFX_CHECK_EQ(analyzed, 13);
    std::println("frame_report_tally_test: {} celula(s) conferida(s) (quadro)", analyzed);
}

namespace {

// The counter of `reason` in `report`, read by its PUBLIC field name (never through the code's own
// switch), or null when the row names no reason.
[[nodiscard]] const std::uint64_t *field_of(const glintfx::gltfx_frame_2d_report &report,
                                            gltfx_draw_2d_refusal reason) {
    switch (reason) {
    case gltfx_draw_2d_refusal::not_a_number:
        return &report.pieces_refused_not_a_number;
    case gltfx_draw_2d_refusal::infinite:
        return &report.pieces_refused_infinite;
    case gltfx_draw_2d_refusal::negative_size:
        return &report.pieces_refused_negative_size;
    case gltfx_draw_2d_refusal::index_out_of_range:
        return &report.pieces_refused_index_out_of_range;
    case gltfx_draw_2d_refusal::count_not_multiple_of_three:
        return &report.pieces_refused_count_not_multiple_of_three;
    case gltfx_draw_2d_refusal::unknown_option:
        return &report.pieces_refused_unknown_option;
    case gltfx_draw_2d_refusal::too_many_vertices:
        return &report.pieces_refused_too_many_vertices;
    case gltfx_draw_2d_refusal::pixel_position_out_of_range:
        return &report.pieces_refused_pixel_position_out_of_range;
    case gltfx_draw_2d_refusal::texture_not_open:
        return &report.pieces_refused_texture_not_open;
    case gltfx_draw_2d_refusal::texture_other_renderer:
        return &report.pieces_refused_texture_other_renderer;
    case gltfx_draw_2d_refusal::region_out_of_range:
        return &report.pieces_refused_region_out_of_range;
    case gltfx_draw_2d_refusal::degenerate_quad:
        return &report.pieces_refused_degenerate_quad;
    case gltfx_draw_2d_refusal::stencil_unavailable:
        return &report.pieces_refused_stencil_unavailable;
    case gltfx_draw_2d_refusal::stale_region:
        return &report.pieces_refused_stale_region;
    case gltfx_draw_2d_refusal::region_other_atlas:
        return &report.pieces_refused_region_other_atlas;
    case gltfx_draw_2d_refusal::invalid_contour_ends:
        return &report.pieces_refused_invalid_contour_ends;
    case gltfx_draw_2d_refusal::too_many_crossings:
        return &report.pieces_refused_too_many_crossings;
    default:
        return nullptr;
    }
}

// The sum of EVERY per-reason counter, written field by field.
[[nodiscard]] std::uint64_t sum_of_reasons(const glintfx::gltfx_frame_2d_report &r) {
    return r.pieces_refused_not_a_number + r.pieces_refused_infinite +
           r.pieces_refused_negative_size + r.pieces_refused_index_out_of_range +
           r.pieces_refused_count_not_multiple_of_three + r.pieces_refused_unknown_option +
           r.pieces_refused_too_many_vertices + r.pieces_refused_pixel_position_out_of_range +
           r.pieces_refused_texture_not_open + r.pieces_refused_texture_other_renderer +
           r.pieces_refused_region_out_of_range + r.pieces_refused_degenerate_quad +
           r.pieces_refused_stale_region + r.pieces_refused_region_other_atlas +
           r.pieces_refused_stencil_unavailable + r.pieces_refused_invalid_contour_ends +
           r.pieces_refused_too_many_crossings;
}

} // namespace

// S2b-fix1 (M8 of the N1 review survived the unit suite): every refusal reason, the closed list of
// the public enum, bumps its OWN counter and no other, and the counters add up to pieces_refused
// (D-W8-30). The k-th reason of the list (counting from 1) is refused k times, so a swap of two
// counters shows.
GLINTFX_TEST(frame_report_tally_each_reason_has_its_own_counter) {
    const std::array<gltfx_draw_2d_refusal, 17> reasons{
        gltfx_draw_2d_refusal::not_a_number,
        gltfx_draw_2d_refusal::infinite,
        gltfx_draw_2d_refusal::negative_size,
        gltfx_draw_2d_refusal::index_out_of_range,
        gltfx_draw_2d_refusal::count_not_multiple_of_three,
        gltfx_draw_2d_refusal::unknown_option,
        gltfx_draw_2d_refusal::too_many_vertices,
        gltfx_draw_2d_refusal::pixel_position_out_of_range,
        gltfx_draw_2d_refusal::texture_not_open,
        gltfx_draw_2d_refusal::texture_other_renderer,
        gltfx_draw_2d_refusal::region_out_of_range,
        gltfx_draw_2d_refusal::degenerate_quad,
        gltfx_draw_2d_refusal::stencil_unavailable,
        gltfx_draw_2d_refusal::stale_region,
        gltfx_draw_2d_refusal::region_other_atlas,
        gltfx_draw_2d_refusal::invalid_contour_ends,
        gltfx_draw_2d_refusal::too_many_crossings,
    };
    frame_tally tally;
    tally.begin_frame();
    std::uint64_t refused = 0;
    for (std::size_t k = 0; k < reasons.size(); ++k) {
        for (std::size_t times = 0; times <= k; ++times) {
            tally.piece_refused(reasons[k]);
            ++refused;
        }
    }
    GLINTFX_CHECK(tally.finish() == finish_status::ok);
    const auto r = tally.last_report();
    std::size_t looked = 0;
    for (std::size_t k = 0; k < reasons.size(); ++k) {
        const std::uint64_t *field = field_of(r, reasons[k]);
        GLINTFX_CHECK(field != nullptr);
        if (field != nullptr) {
            GLINTFX_CHECK_EQ(*field, std::uint64_t{k + 1});
        }
        ++looked;
    }
    GLINTFX_CHECK_EQ(r.pieces_refused, refused);
    GLINTFX_CHECK_EQ(sum_of_reasons(r), r.pieces_refused);
    std::println("frame_report_tally_test: motivos={}", looked);
    GLINTFX_CHECK_EQ(looked, reasons.size());
}

// S2b-fix1 (I-7 of the N1 review): the eighth reason, appended (value 8, never renumbered), and its
// public token, written here as literals (never through the code's own constants).
GLINTFX_TEST(frame_report_tally_the_pixel_position_reason_is_eight_with_its_token) {
    GLINTFX_CHECK_EQ(number_of(gltfx_draw_2d_refusal::pixel_position_out_of_range), 8);
    GLINTFX_CHECK(gltfx_draw_2d_refusal_name(gltfx_draw_2d_refusal::pixel_position_out_of_range) ==
                  "pixel_position_out_of_range");
    frame_tally tally;
    tally.begin_frame();
    tally.piece_refused(gltfx_draw_2d_refusal::pixel_position_out_of_range);
    GLINTFX_CHECK(tally.finish() == finish_status::ok); // a refusal is not an error of the frame
    const auto r = tally.last_report();
    GLINTFX_CHECK_EQ(r.pieces_refused_pixel_position_out_of_range, std::uint64_t{1});
    GLINTFX_CHECK(r.first_refusal == gltfx_draw_2d_refusal::pixel_position_out_of_range);
}

// R2D-TEXTURE T4b-A (D-W8-290): the four texture reasons, appended after the eighth (values 9 to
// 12, never renumbered), and their public tokens, written here as literals.
GLINTFX_TEST(frame_report_tally_the_texture_reasons_are_nine_to_twelve_with_their_tokens) {
    GLINTFX_CHECK_EQ(number_of(gltfx_draw_2d_refusal::texture_not_open), 9);
    GLINTFX_CHECK_EQ(number_of(gltfx_draw_2d_refusal::texture_other_renderer), 10);
    GLINTFX_CHECK_EQ(number_of(gltfx_draw_2d_refusal::region_out_of_range), 11);
    GLINTFX_CHECK_EQ(number_of(gltfx_draw_2d_refusal::degenerate_quad), 12);
    GLINTFX_CHECK(gltfx_draw_2d_refusal_name(gltfx_draw_2d_refusal::texture_not_open) ==
                  "texture_not_open");
    GLINTFX_CHECK(gltfx_draw_2d_refusal_name(gltfx_draw_2d_refusal::texture_other_renderer) ==
                  "texture_other_renderer");
    GLINTFX_CHECK(gltfx_draw_2d_refusal_name(gltfx_draw_2d_refusal::region_out_of_range) ==
                  "region_out_of_range");
    GLINTFX_CHECK(gltfx_draw_2d_refusal_name(gltfx_draw_2d_refusal::degenerate_quad) ==
                  "degenerate_quad");
}

// R2D-SPRITE-SHADE H3b-2 (D-W8-1328): the reason of the shadow, value 13, never renumbered, and its
// public token, written here as a literal.
GLINTFX_TEST(frame_report_tally_the_stencil_reason_is_thirteen_with_its_token) {
    GLINTFX_CHECK_EQ(number_of(gltfx_draw_2d_refusal::stencil_unavailable), 13);
    GLINTFX_CHECK(gltfx_draw_2d_refusal_name(gltfx_draw_2d_refusal::stencil_unavailable) ==
                  "stencil_unavailable");
}

// R2D-TEXTURE T6-B2: the two reasons of the receipt, appended (values 14 and 15, never renumbered;
// 13 is the shadows'), and their public tokens, written here as literals.
GLINTFX_TEST(frame_report_tally_the_receipt_reasons_are_fourteen_and_fifteen_with_their_tokens) {
    GLINTFX_CHECK_EQ(number_of(gltfx_draw_2d_refusal::stale_region), 14);
    GLINTFX_CHECK_EQ(number_of(gltfx_draw_2d_refusal::region_other_atlas), 15);
    GLINTFX_CHECK(gltfx_draw_2d_refusal_name(gltfx_draw_2d_refusal::stale_region) ==
                  "stale_region");
    GLINTFX_CHECK(gltfx_draw_2d_refusal_name(gltfx_draw_2d_refusal::region_other_atlas) ==
                  "region_other_atlas");
    // 16 and 17 are the fill_polygon() reasons now (see the test below); 18 is still unknown (R4).
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: the cast is the case
    GLINTFX_CHECK(gltfx_draw_2d_refusal_name(static_cast<gltfx_draw_2d_refusal>(18)) == "unknown");
}

// R2D-TEXTURE T6-B2: the layout only grows at its end (frame_2d_report.hpp, LAYOUT IS THE
// CONTRACT), held by the place of the older fields, in bytes: nothing was inserted before
// texture_switches, and the two counters come after it, next to each other. The same in every data
// model the library targets: every field is 8 bytes, and the one of 1 byte, first_refusal, is
// padded to 8.
GLINTFX_TEST(frame_report_tally_the_receipt_counters_are_appended_after_the_switches) {
    using report = glintfx::gltfx_frame_2d_report;
    static_assert(offsetof(report, first_refusal) == 24);
    static_assert(offsetof(report, pieces_dropped_out_of_memory) == 32);
    static_assert(offsetof(report, texture_switches) == 184);
    static_assert(offsetof(report, pieces_refused_stale_region) >=
                  offsetof(report, texture_switches) + sizeof(std::uint64_t));
    static_assert(offsetof(report, pieces_refused_region_other_atlas) ==
                  offsetof(report, pieces_refused_stale_region) + sizeof(std::uint64_t));
    frame_tally tally;
    tally.begin_frame();
    tally.piece_refused(gltfx_draw_2d_refusal::stale_region);
    tally.piece_refused(gltfx_draw_2d_refusal::region_other_atlas);
    tally.piece_refused(gltfx_draw_2d_refusal::stale_region);
    GLINTFX_CHECK(tally.finish() == finish_status::ok); // a refusal is not an error of the frame
    const auto r = tally.last_report();
    GLINTFX_CHECK_EQ(r.pieces_refused_stale_region, std::uint64_t{2});
    GLINTFX_CHECK_EQ(r.pieces_refused_region_other_atlas, std::uint64_t{1});
    GLINTFX_CHECK(r.first_refusal == gltfx_draw_2d_refusal::stale_region);
}

// R2D-FILL-POLYGON (D-WP1-0214): the two reasons of fill_polygon(), appended at 16 and 17, never
// renumbered, with their public tokens written here as literals.
GLINTFX_TEST(frame_report_tally_the_polygon_reasons_are_sixteen_and_seventeen_with_their_tokens) {
    GLINTFX_CHECK_EQ(number_of(gltfx_draw_2d_refusal::invalid_contour_ends), 16);
    GLINTFX_CHECK_EQ(number_of(gltfx_draw_2d_refusal::too_many_crossings), 17);
    GLINTFX_CHECK(gltfx_draw_2d_refusal_name(gltfx_draw_2d_refusal::invalid_contour_ends) ==
                  "invalid_contour_ends");
    GLINTFX_CHECK(gltfx_draw_2d_refusal_name(gltfx_draw_2d_refusal::too_many_crossings) ==
                  "too_many_crossings");
    // The value after them is still unknown to this build (R4).
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: the cast is the case
    GLINTFX_CHECK(gltfx_draw_2d_refusal_name(static_cast<gltfx_draw_2d_refusal>(18)) == "unknown");
}

// R2D-TEXTURE T4b-B1 (D-W8-471): the texture switches of each flush add up in the frame's report;
// they start at zero every frame, and an empty frame has none.
GLINTFX_TEST(frame_report_tally_texture_switches_add_up_per_frame) {
    frame_tally tally;
    tally.begin_frame();
    tally.texture_switched(2);
    tally.texture_switched(3);
    (void)tally.finish();
    GLINTFX_CHECK_EQ(tally.last_report().texture_switches, std::uint64_t{5});
    GLINTFX_CHECK_EQ(tally.last_report().draw_calls, std::uint64_t{0}); // its own counter
    tally.begin_frame();
    (void)tally.finish();
    GLINTFX_CHECK_EQ(tally.last_report().texture_switches, std::uint64_t{0});
}

// R2D-SPRITE-SHADE H3b-2 (D-W8-322): the segments with a shadow add up, and start at zero every
// frame. The two fields of this slice are the last of the struct, in this order, right after the
// counters of the receipt: the layout only grows at its end.
GLINTFX_TEST(frame_report_tally_shadow_segments_add_up_per_frame) {
    using report = glintfx::gltfx_frame_2d_report;
    // D-WP1-0214: the two counters of fill_polygon() are appended after the stencil one, so the
    // tail of the struct is: shadow_segments, stencil, invalid_contour_ends, too_many_crossings.
    // R2D-CLIP-RECT C3b appended clip_calls_refused and first_clip_refusal after them: the tail
    // counters are now counted back from clip_calls_refused.
    static_assert(offsetof(report, clip_calls_refused) ==
                  sizeof(report) - 2 * sizeof(std::uint64_t));
    static_assert(offsetof(report, pieces_refused_too_many_crossings) ==
                  offsetof(report, clip_calls_refused) - sizeof(std::uint64_t));
    static_assert(offsetof(report, pieces_refused_invalid_contour_ends) ==
                  offsetof(report, clip_calls_refused) - 2 * sizeof(std::uint64_t));
    static_assert(offsetof(report, pieces_refused_stencil_unavailable) ==
                  offsetof(report, clip_calls_refused) - 3 * sizeof(std::uint64_t));
    static_assert(offsetof(report, shadow_segments) ==
                  offsetof(report, clip_calls_refused) - 4 * sizeof(std::uint64_t));
    static_assert(offsetof(report, pieces_refused_region_other_atlas) ==
                  offsetof(report, clip_calls_refused) - 5 * sizeof(std::uint64_t));
    frame_tally tally;
    tally.begin_frame();
    tally.shadow_segments_closed(1);
    tally.shadow_segments_closed(0);
    tally.shadow_segments_closed(1);
    (void)tally.finish();
    GLINTFX_CHECK_EQ(tally.last_report().shadow_segments, std::uint64_t{2});
    tally.begin_frame();
    (void)tally.finish();
    GLINTFX_CHECK_EQ(tally.last_report().shadow_segments, std::uint64_t{0});
}

// R2D-CLIP-RECT C3b (L3 a, L2 A): the clip calls of a frame, one count per call, with the first of
// them in time. The pushes left open are counted at the close by the renderer (clip_frame_closed).
using glintfx::gltfx_clip_refusal;

GLINTFX_TEST(frame_report_tally_clip_calls_are_counted_at_close_with_their_first_reason) {
    frame_tally tally;
    tally.begin_frame();
    tally.clip_frame_closed(2, gltfx_clip_refusal::left_open);
    (void)tally.finish();
    GLINTFX_CHECK_EQ(tally.last_report().clip_calls_refused, std::uint64_t{2});
    GLINTFX_CHECK_EQ(static_cast<int>(tally.last_report().first_clip_refusal),
                     static_cast<int>(gltfx_clip_refusal::left_open));
    tally.begin_frame();
    (void)tally.finish();
    GLINTFX_CHECK_EQ(tally.last_report().clip_calls_refused, std::uint64_t{0});
    GLINTFX_CHECK_EQ(static_cast<int>(tally.last_report().first_clip_refusal),
                     static_cast<int>(gltfx_clip_refusal::none));
}

GLINTFX_TEST(frame_report_tally_clip_calls_outside_a_frame_wait_for_the_next_report_first) {
    frame_tally tally;
    tally.clip_call_outside_frame();
    tally.clip_call_outside_frame();
    tally.begin_frame();
    tally.clip_frame_closed(1, gltfx_clip_refusal::too_deep);
    (void)tally.finish();
    GLINTFX_CHECK_EQ(tally.last_report().clip_calls_refused, std::uint64_t{3});
    GLINTFX_CHECK_EQ(static_cast<int>(tally.last_report().first_clip_refusal),
                     static_cast<int>(gltfx_clip_refusal::outside_frame));
    tally.begin_frame();
    (void)tally.finish();
    GLINTFX_CHECK_EQ(tally.last_report().clip_calls_refused, std::uint64_t{0});
}

GLINTFX_TEST(frame_report_tally_abandoned_frame_drops_its_clip_calls_and_keeps_the_outside_ones) {
    frame_tally tally;
    tally.clip_call_outside_frame();
    tally.begin_frame();
    tally.clip_frame_closed(4, gltfx_clip_refusal::pop_on_empty);
    tally.begin_frame(); // the open frame is thrown away, undrawn
    (void)tally.finish();
    GLINTFX_CHECK_EQ(tally.last_report().frames_abandoned, std::uint64_t{1});
    GLINTFX_CHECK_EQ(tally.last_report().clip_calls_refused, std::uint64_t{1});
    GLINTFX_CHECK_EQ(static_cast<int>(tally.last_report().first_clip_refusal),
                     static_cast<int>(gltfx_clip_refusal::outside_frame));
}

GLINTFX_TEST(frame_report_tally_clip_refusal_names_are_the_tokens) {
    using glintfx::gltfx_clip_refusal_name;
    GLINTFX_CHECK_EQ(std::string(gltfx_clip_refusal_name(gltfx_clip_refusal::none)),
                     std::string("none"));
    GLINTFX_CHECK_EQ(std::string(gltfx_clip_refusal_name(gltfx_clip_refusal::invalid_value)),
                     std::string("invalid_value"));
    GLINTFX_CHECK_EQ(std::string(gltfx_clip_refusal_name(gltfx_clip_refusal::outside_frame)),
                     std::string("outside_frame"));
    // A value read at run time, not a constant: the analyzer does not judge a cast it cannot see.
    const volatile int unknown_code = 99;
    GLINTFX_CHECK_EQ(
        // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: bad value under test
        std::string(gltfx_clip_refusal_name(static_cast<gltfx_clip_refusal>(unknown_code))),
        std::string("unknown"));
}
