// SPDX-License-Identifier: AGPL-3.0-or-later
#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/win32/mouse_button_count.hpp"

namespace {

int buttons_reader(int index) noexcept { return index == 43 ? 5 : 0; }
int no_mouse_reader(int) noexcept { return 0; }
int negative_reader(int) noexcept { return -1; }

// The reader the test swaps between two queries, as a device that comes and goes.
int changing_count = 2;
int changing_reader(int) noexcept { return changing_count; }

} // namespace

using glintfx::platform::mouse_button_count;

GLINTFX_TEST(the_count_is_what_the_system_reports_for_sm_cmousebuttons) {
    GLINTFX_CHECK_EQ(mouse_button_count(&buttons_reader), 5U);
}

GLINTFX_TEST(no_mouse_means_zero_buttons) {
    GLINTFX_CHECK_EQ(mouse_button_count(&no_mouse_reader), 0U);
}

GLINTFX_TEST(a_missing_reader_counts_as_zero_buttons) {
    GLINTFX_CHECK_EQ(mouse_button_count(nullptr), 0U);
}

GLINTFX_TEST(a_negative_answer_counts_as_zero_buttons) {
    GLINTFX_CHECK_EQ(mouse_button_count(&negative_reader), 0U);
}

GLINTFX_TEST(the_count_is_read_at_every_query_not_kept) {
    // A device that comes and goes between two queries is seen by the second one.
    changing_count = 2;
    GLINTFX_CHECK_EQ(mouse_button_count(&changing_reader), 2U);
    changing_count = 0;
    GLINTFX_CHECK_EQ(mouse_button_count(&changing_reader), 0U);
}
