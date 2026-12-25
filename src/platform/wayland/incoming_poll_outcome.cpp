// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/incoming_poll_outcome.hpp"

#include <poll.h>

namespace glintfx::platform {

incoming_poll_outcome classify_incoming_poll(int poll_result, short revents) noexcept {
    if (poll_result < 0) {
        // A real ::poll() failure - checked BEFORE any revents-based
        // branch below, on purpose: POSIX leaves revents untouched by
        // the kernel on this path, so a caller's zero-initialized
        // pollfd (or, CONT-WARMUP C-5's own added test: a STALE,
        // non-zero revents left over from a previous call reusing the
        // same pollfd) must never be read as if it meant something
        // here. Which errno it was is the CALLER's job (this header's
        // own comment on this enumerator).
        return incoming_poll_outcome::poll_call_failed;
    }
    if (poll_result == 0) {
        // Budget genuinely exhausted, nothing reported at all - the
        // ordinary "nothing arrived yet" outcome, never fatal by
        // itself.
        return incoming_poll_outcome::nothing_yet;
    }
    // NOLINTNEXTLINE(bugprone-signed-bitwise) reason: poll(2) types these flags as signed
    if ((revents & POLLNVAL) != 0) {
        // An invalid fd is never something a read could make sense of
        // - latched before any read is attempted, same as the write-
        // side twin (bounded_output_wait.cpp) folds its own POLLNVAL
        // into the same poll_failed outcome as POLLERR/POLLHUP there.
        return incoming_poll_outcome::fatal;
    }
    // NOLINTNEXTLINE(bugprone-signed-bitwise) reason: poll(2) types these flags as signed
    if ((revents & (POLLIN | POLLHUP | POLLERR)) == 0) {
        // A spurious wake with none of POLLIN/POLLHUP/POLLERR/POLLNVAL
        // set - nothing to read yet, same as a plain timeout.
        return incoming_poll_outcome::nothing_yet;
    }
    // POLLIN, or POLLHUP/POLLERR without POLLIN: poll(2)'s own
    // contract - "subsequent reads will return 0 (EOF) only after all
    // outstanding data in the channel has been consumed" - a hangup
    // can still have real buffered data ahead of the EOF, so this
    // falls through to a read attempt EXACTLY like a plain POLLIN
    // would; the caller's own read is what actually discovers whether
    // there was one more legitimate message, or nothing left at all.
    return incoming_poll_outcome::ready_to_read;
}

} // namespace glintfx::platform
