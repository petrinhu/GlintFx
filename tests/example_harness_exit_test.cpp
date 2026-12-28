// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/draw2d/frame_2d_report.hpp>

#include "common/example_harness.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// example_harness_exit_test.cpp - EXAMPLE-HARNESS-EXIT-TEST (W9, inherited from rev-t7 I-3 and
// C-8): the pure seam of examples/common/example_harness.hpp, proven with no window and no input.
// Two things the examples' exit code rests on had no permanent test: the mapping from a frame
// report to the exit code (frame_tally::count_frame and report: a refused piece or a frame that
// failed to finish is rc 1), and the range of --frames (read_command_line: 1 to 1000000 is
// accepted, 0 and 1000001 are rc 2).
//
// Every expected value is a LITERAL written here by hand from the harness's own contract (its
// header comment: EXIT 0, 1, 2; --frames 1 to 1000000), never read back from the constants under
// test. The two bounds of --frames are tested as accepted (1 and 1000000) and as refused (0 and
// 1000001), so an off-by-one in either direction is caught.

namespace {

using glintfx::gltfx_err;
using glintfx::gltfx_err_code;
using glintfx::gltfx_frame_2d_report;
using glintfx::gltfx_rslt;
using glintfx_examples::command_line;
using glintfx_examples::frame_tally;

// The harness reads argv as char **, so each case builds a mutable argv from its own words. The
// words include the program name first, as the shell hands them over.
class argv_of {
  public:
    argv_of(std::initializer_list<std::string_view> words) {
        words_.reserve(words.size());
        for (const std::string_view word : words) {
            words_.emplace_back(word);
        }
        for (std::string &word : words_) {
            pointers_.push_back(word.data());
        }
        pointers_.push_back(nullptr);
    }
    argv_of(const argv_of &) = delete;
    argv_of &operator=(const argv_of &) = delete;

    [[nodiscard]] int argc() const { return static_cast<int>(words_.size()); }
    [[nodiscard]] char **argv() { return pointers_.data(); }

  private:
    std::vector<std::string> words_;
    std::vector<char *> pointers_;
};

command_line parse(std::initializer_list<std::string_view> words) {
    argv_of args(words);
    return glintfx_examples::read_command_line(args.argc(), args.argv());
}

// A run that asks for exactly one drawn frame, as a tally the loop would hold.
frame_tally one_frame_run() {
    frame_tally tally;
    tally.example = "example";
    tally.frames_to_draw = 1;
    tally.frames_drawn = 1;
    return tally;
}

// A frame that finished with every piece drawn: the control that must exit 0.
gltfx_frame_2d_report clean_report() {
    gltfx_frame_2d_report report;
    report.pieces_submitted = 3;
    report.pieces_drawn = 3;
    return report;
}

} // namespace

// The three exit codes, by their literal values: the drivers read these numbers (CONTRACT 6.7).
GLINTFX_TEST(exit_codes_are_0_1_and_2) {
    GLINTFX_CHECK_EQ(glintfx_examples::k_exit_ok, 0);
    GLINTFX_CHECK_EQ(glintfx_examples::k_exit_failed, 1);
    GLINTFX_CHECK_EQ(glintfx_examples::k_exit_usage, 2);
}

// No argument: the example runs until the system asks it to close, so there is no frame count.
GLINTFX_TEST(no_argument_runs_until_closed) {
    const command_line parsed = parse({"example"});
    GLINTFX_CHECK(parsed.valid);
    GLINTFX_CHECK(!parsed.frames_to_draw.has_value());
}

// The lower bound is accepted: --frames 1 stops after one drawn frame.
GLINTFX_TEST(frames_one_is_accepted) {
    const command_line parsed = parse({"example", "--frames", "1"});
    GLINTFX_CHECK(parsed.valid);
    GLINTFX_CHECK_EQ(parsed.frames_to_draw.value_or(0U), std::uint64_t{1});
}

// The upper bound is accepted: 1000000 is the largest count the header allows, so it is not rc 2.
GLINTFX_TEST(frames_one_million_is_accepted) {
    const command_line parsed = parse({"example", "--frames", "1000000"});
    GLINTFX_CHECK(parsed.valid);
    GLINTFX_CHECK_EQ(parsed.frames_to_draw.value_or(0U), std::uint64_t{1000000});
}

// Below the lower bound is rc 2: the usage line is printed and the example exits 2.
GLINTFX_TEST(frames_zero_is_a_usage_error_rc_2) {
    const command_line parsed = parse({"example", "--frames", "0"});
    GLINTFX_CHECK(!parsed.valid);
    GLINTFX_CHECK_EQ(glintfx_examples::print_usage("example"), 2);
}

// Above the upper bound is rc 2: one past 1000000 is refused.
GLINTFX_TEST(frames_one_million_and_one_is_a_usage_error_rc_2) {
    const command_line parsed = parse({"example", "--frames", "1000001"});
    GLINTFX_CHECK(!parsed.valid);
    GLINTFX_CHECK_EQ(glintfx_examples::print_usage("example"), 2);
}

// Only whole, unsigned digits are a count: a sign, a suffix, an empty text, a missing value, a
// misspelled flag, or an extra word are all rc 2.
GLINTFX_TEST(malformed_frame_counts_are_usage_errors_rc_2) {
    GLINTFX_CHECK(!parse({"example", "--frames", "-1"}).valid);
    GLINTFX_CHECK(!parse({"example", "--frames", "+1"}).valid);
    GLINTFX_CHECK(!parse({"example", "--frames", "1x"}).valid);
    GLINTFX_CHECK(!parse({"example", "--frames", ""}).valid);
    GLINTFX_CHECK(!parse({"example", "--frames"}).valid);
    GLINTFX_CHECK(!parse({"example", "--frame", "5"}).valid);
    GLINTFX_CHECK(!parse({"example", "--frames", "5", "extra"}).valid);
}

// A frame with every piece drawn is a clean run: rc 0. This control keeps a mutant that always
// returns 1 from passing the rc-1 cases below.
GLINTFX_TEST(clean_frame_exits_rc_0) {
    frame_tally tally = one_frame_run();
    tally.count_frame(gltfx_rslt<gltfx_frame_2d_report>::ok(clean_report()));
    GLINTFX_CHECK_EQ(tally.pieces_lost, std::uint64_t{0});
    GLINTFX_CHECK(!tally.frame_failed);
    GLINTFX_CHECK_EQ(tally.report(), 0);
}

// A piece the library refused is a frame that did not show the whole scene: rc 1. This is the case
// that no example scene reached before, so it is built here by hand.
GLINTFX_TEST(refused_piece_exits_rc_1) {
    frame_tally tally = one_frame_run();
    gltfx_frame_2d_report report = clean_report();
    report.pieces_submitted = 1;
    report.pieces_drawn = 0;
    report.pieces_refused = 1;
    tally.count_frame(gltfx_rslt<gltfx_frame_2d_report>::ok(report));
    GLINTFX_CHECK_EQ(tally.pieces_lost, std::uint64_t{1});
    GLINTFX_CHECK_EQ(tally.report(), 1);
}

// Each other lost-piece counter, alone, is also rc 1: each one is summed by count_frame, so a
// mutant that drops any one of them from the sum is caught by its own case.
GLINTFX_TEST(each_other_lost_counter_exits_rc_1) {
    for (std::uint64_t gltfx_frame_2d_report::*const field :
         {&gltfx_frame_2d_report::pieces_dropped_out_of_memory,
          &gltfx_frame_2d_report::pieces_dropped_graphics_failure,
          &gltfx_frame_2d_report::pieces_dropped_outside_frame,
          &gltfx_frame_2d_report::frames_abandoned}) {
        frame_tally tally = one_frame_run();
        gltfx_frame_2d_report report = clean_report();
        report.*field = 1;
        tally.count_frame(gltfx_rslt<gltfx_frame_2d_report>::ok(report));
        GLINTFX_CHECK_EQ(tally.pieces_lost, std::uint64_t{1});
        GLINTFX_CHECK_EQ(tally.report(), 1);
    }
}

// A frame that failed to finish at all (an error result, not a report) is rc 1 even with no piece
// counted.
GLINTFX_TEST(frame_that_failed_to_finish_exits_rc_1) {
    frame_tally tally = one_frame_run();
    tally.count_frame(
        gltfx_rslt<gltfx_frame_2d_report>::err(gltfx_err(gltfx_err_code::invalid_argument)));
    GLINTFX_CHECK(tally.frame_failed);
    GLINTFX_CHECK_EQ(tally.report(), 1);
}
