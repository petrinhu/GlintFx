// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>

// mouse_move_verdict.hpp - what a test saw of a mouse move it asked for (WIN32-MOUSE-WHEEL-FLAKE).
// The test samples the thread's queue status before each pump and counts the WM_MOUSEMOVE the pump
// takes. The two counts separate "the system never put a move in this thread's queue" from "it did,
// and the pump never got the message". Pure arithmetic, so it is proved on every system.

namespace glintfx::test {

struct move_tally {
    std::size_t polls = 0;   // queue status samples
    std::size_t flagged = 0; // samples that showed a mouse move in the queue
    std::size_t taken = 0;   // WM_MOUSEMOVE the pump took
};

enum class move_verdict { not_sampled, never_in_queue, in_queue_not_taken, taken };

[[nodiscard]] constexpr move_verdict judge_move(const move_tally &tally) noexcept {
    if (tally.taken > 0) {
        return move_verdict::taken;
    }
    if (tally.flagged > 0) {
        return move_verdict::in_queue_not_taken;
    }
    return tally.polls > 0 ? move_verdict::never_in_queue : move_verdict::not_sampled;
}

[[nodiscard]] constexpr const char *describe(move_verdict verdict) noexcept {
    switch (verdict) {
    case move_verdict::not_sampled:
        return "the queue status was never sampled: no conclusion";
    case move_verdict::never_in_queue:
        return "no sample showed a mouse move in the queue: the system did not generate the "
               "message "
               "for this thread";
    case move_verdict::in_queue_not_taken:
        return "a mouse move was in the queue and the pump took none: the queue did not deliver it";
    case move_verdict::taken:
        return "the pump took a move: the message was delivered (check its window and point)";
    }
    return "unknown verdict";
}

} // namespace glintfx::test
