// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include "platform/wayland/sigpipe_guard.hpp"

#include <cerrno>
#include <signal.h>

namespace glintfx::platform {

namespace {

[[nodiscard]] bool sigpipe_pending() noexcept {
    sigset_t pending{};
    if (::sigpending(&pending) != 0) {
        return false;
    }
    return ::sigismember(&pending, SIGPIPE) == 1;
}

// Consumes one pending SIGPIPE without waiting. errno is restored because the caller may still
// be reporting the failure of the write that raised it.
void consume_sigpipe() noexcept {
    sigset_t only{};
    ::sigemptyset(&only);
    ::sigaddset(&only, SIGPIPE);
    const timespec no_wait{0, 0};
    const int saved_errno = errno;
    static_cast<void>(::sigtimedwait(&only, nullptr, &no_wait));
    errno = saved_errno;
}

} // namespace

sigpipe_guard::sigpipe_guard() noexcept {
    sigset_t block{};
    ::sigemptyset(&block);
    ::sigaddset(&block, SIGPIPE);
    // Block first, then look: a SIGPIPE that arrives between the two steps is then seen as pending
    // on entry and is left alone, instead of being consumed as if our write had raised it.
    static_cast<void>(::pthread_sigmask(SIG_BLOCK, &block, &previous_mask_));
    pending_on_entry_ = sigpipe_pending();
}

sigpipe_guard::~sigpipe_guard() {
    if (!pending_on_entry_) {
        consume_sigpipe();
    }
    static_cast<void>(::pthread_sigmask(SIG_SETMASK, &previous_mask_, nullptr));
}

} // namespace glintfx::platform
