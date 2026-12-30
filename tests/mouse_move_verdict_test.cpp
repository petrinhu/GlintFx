// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "harness/check.hpp"
#include "harness/mouse_move_verdict.hpp"
#include "harness/test_registry.hpp"

// mouse_move_verdict_test.cpp - the rule that reads the counts of the Windows mouse diagnostic.

namespace {

using glintfx::test::judge_move;
using glintfx::test::move_tally;
using glintfx::test::move_verdict;

GLINTFX_TEST(no_sample_gives_no_conclusion) {
    GLINTFX_CHECK(judge_move(move_tally{}) == move_verdict::not_sampled);
}

GLINTFX_TEST(samples_without_a_move_say_the_system_did_not_generate_it) {
    GLINTFX_CHECK(judge_move(move_tally{500, 0, 0}) == move_verdict::never_in_queue);
}

GLINTFX_TEST(a_move_seen_in_the_queue_and_never_taken_says_the_queue_did_not_deliver) {
    GLINTFX_CHECK(judge_move(move_tally{500, 1, 0}) == move_verdict::in_queue_not_taken);
}

GLINTFX_TEST(a_taken_move_is_delivered_even_if_no_sample_caught_it) {
    GLINTFX_CHECK(judge_move(move_tally{3, 0, 1}) == move_verdict::taken);
    GLINTFX_CHECK(judge_move(move_tally{3, 1, 1}) == move_verdict::taken);
}

} // namespace
