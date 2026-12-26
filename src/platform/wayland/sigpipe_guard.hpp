// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <signal.h>

namespace glintfx::platform {

// sigpipe_guard - for the life of the object, the calling thread blocks SIGPIPE. A write to a
// closed pipe then leaves SIGPIPE pending in this thread instead of running the default action
// (process death). On destruction, when SIGPIPE was not pending on entry, the one our own write
// raised is consumed with a zero-timeout sigtimedwait, and the thread mask is restored.
//
// Invariant, named: this object protects the process from the SIGPIPE caused by the write of the
// calling thread, and nothing else. It never reads or writes the process disposition of SIGPIPE,
// and a SIGPIPE that was already pending on entry is left pending.
//
class sigpipe_guard {
  public:
    sigpipe_guard() noexcept;
    ~sigpipe_guard();

    sigpipe_guard(const sigpipe_guard &) = delete;
    sigpipe_guard &operator=(const sigpipe_guard &) = delete;
    sigpipe_guard(sigpipe_guard &&) = delete;
    sigpipe_guard &operator=(sigpipe_guard &&) = delete;

  private:
    sigset_t previous_mask_{};
    bool pending_on_entry_ = false;
};

} // namespace glintfx::platform
