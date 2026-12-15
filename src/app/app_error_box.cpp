// SPDX-License-Identifier: AGPL-3.0-or-later

#include "app/app_error_box.hpp"

// SKELETON (TDD red step, GODS_LAWS.md GL-20): compiles, and always answers "do not ask", so the
// "yes" rows of the table fail at run time. The real decision replaces this in the next step.
namespace glintfx::app {

bool wants_error_box(const error_box_facts &facts) noexcept {
    (void)facts;
    return false;
}

void show_error_box_if_wanted(const error_box_facts &facts, std::string_view line,
                              error_box_text_sink show, void *context) noexcept {
    (void)facts;
    (void)line;
    (void)show;
    (void)context;
}

} // namespace glintfx::app
