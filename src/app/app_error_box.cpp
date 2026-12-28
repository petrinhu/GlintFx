// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include "app/app_error_box.hpp"

namespace glintfx::app {

// Table of os-app-main-2.md, section 4.3. The box is asked for on Windows only, when show_error_box
// is on, the stderr does not go to a file or a pipe, and the console is not shared with another
// process. Linux never asks: there is no box there (GODS_LAWS.md GL-07).
//
// Reading of the table for a row it does not list: the stderr that is `none` (an invalid handle)
// counts as "not redirected", as the table's own "not redirected" row does; so `none` and `alone`
// consoles ask, and only `shared` does not. The rows the table lists are the ones the tests pin.
bool wants_error_box(const error_box_facts &facts) noexcept {
    if (facts.system != host_system::windows) {
        return false;
    }
    // DC-4: a window station without WSF_VISIBLE never gets the box, or its caller would wait
    // forever.
    if (!facts.desktop_visible || !facts.show_error_box ||
        facts.stderr_where == stderr_target::redirected) {
        return false;
    }
    return facts.console != console_state::shared;
}

void show_error_box_if_wanted(const error_box_facts &facts, std::string_view line,
                              error_box_text_sink show, void *context) noexcept {
    if (wants_error_box(facts)) {
        show(context, line);
    }
}

} // namespace glintfx::app
