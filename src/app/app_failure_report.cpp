// SPDX-License-Identifier: AGPL-3.0-or-later

#include "app/app_failure_report.hpp"

// SKELETON (TDD red step, GODS_LAWS.md GL-20): compiles, and returns an empty line on purpose so
// the 9b tests fail at run time. The real body replaces this function in the next commit step.
namespace glintfx::app {

failure_report report_failure(std::string_view step, const gltfx_err &err) noexcept {
    (void)step;
    (void)err;
    return failure_report{};
}

} // namespace glintfx::app
