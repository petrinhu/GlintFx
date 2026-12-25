// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_fact.hpp"
#include "platform/input/input_step_roster.hpp"
#include "platform/wayland/input_fact_sink.hpp"
#include "platform/wayland/mouse_button_count.hpp"
#include "platform/wayland/window_input_attachment.hpp"
#include "platform/window/display_impl.hpp"
#include "wayland_cursor_fixture.hpp"

// wayland_window_input_attachment_test.cpp - INPUT-EVENTS atom 7, Wayland half (ordem section 5:
// "Wayland: recusa, unsupported. Zero: nunca aparece"). The passage through the facade is proved
// in the facade's own test; here only the Wayland answer is proved, and it is a refusal.

namespace {

using glintfx::gltfx_err_code;
using glintfx::gltfx_time_point;
using glintfx::input_fact;
using glintfx::input_fact_kind;
using glintfx::input_step_member;
using glintfx::platform::system_mouse_button_count;

} // namespace

GLINTFX_TEST(the_button_count_is_the_one_of_the_system) {
    const glintfx::gltfx_rslt<std::uint32_t> count = system_mouse_button_count();
    GLINTFX_CHECK(count.has_error());
    GLINTFX_CHECK(count.err().code() == gltfx_err_code::unsupported);
    // The answer is the one of mouse_button_count(), not a copy of it.
    GLINTFX_CHECK(count.err().code() == glintfx::platform::mouse_button_count().err().code());
}

// The display form is the one the window facade calls: the display holds the seat and the delivery,
// so the caller passes it and the window is linked to the seat it owns.
GLINTFX_TEST(the_window_attaches_through_the_display_and_detaches) {
    wl_fake::fake_config config;
    config.shm = true;
    config.xdg = true;
    config.seat = true;
    const glintfx_test::fake_session session(config);
    GLINTFX_CHECK(session.ready());
    glintfx::display_impl display{};
    GLINTFX_CHECK(!display.connection.open().has_error());
    GLINTFX_CHECK(
        !display.backend.open(display.connection.adapter(), display.delivery.sink()).has_error());
    glintfx::platform::selected_window_adapter adapter;
    glintfx::platform::selected_window_input input = glintfx::platform::make_window_input(adapter);

    GLINTFX_CHECK(glintfx::platform::attach_window_input(display, adapter, input, 1));
    glintfx::platform::detach_window_input(display, adapter);
}

namespace {

// The roster calls this to close the window's step; the same thing the window facade gives it.
// NOLINTNEXTLINE(misc-const-correctness) reason: the callback type is void *.
void close_window_input(void *context, gltfx_time_point now) noexcept {
    static_cast<glintfx::platform::selected_window_input *>(context)->close_step(now);
}

} // namespace

// T5 (segundo leitor, auditoria da API de entrada, secao 12): depois de desligar a entrada da
// janela, um clique de mouse nao lista nada. The window facade turns the input off in two steps,
// detach and then leave (window_facade.cpp, close), and the test does the same. The control comes
// first: while the window is attached and joined, the same click is listed, so the empty list
// after the leave cannot be an accident of the setup.
GLINTFX_TEST(a_click_after_the_detach_is_not_listed) {
    wl_fake::fake_config config;
    config.shm = true;
    config.xdg = true;
    config.seat = true;
    const glintfx_test::fake_session session(config);
    GLINTFX_CHECK(session.ready());
    glintfx::display_impl display{};
    GLINTFX_CHECK(!display.connection.open().has_error());
    GLINTFX_CHECK(
        !display.backend.open(display.connection.adapter(), display.delivery.sink()).has_error());
    glintfx::platform::selected_window_adapter adapter;
    glintfx::platform::selected_window_input input = glintfx::platform::make_window_input(adapter);
    input_step_member member;
    member.context = &input;
    member.close = close_window_input;
    display.roster.join(member);
    const glintfx::platform::input_fact_sink sink = display.delivery.sink();

    input_fact click{};
    click.kind = input_fact_kind::mouse_button_pressed;
    click.button = glintfx::gltfx_mouse_button::left;
    click.received_at = gltfx_time_point{1};

    GLINTFX_CHECK(glintfx::platform::attach_window_input(display, adapter, input, member.id));
    sink.deliver(sink.context, member.id, click);
    input.close_step(gltfx_time_point{1});
    GLINTFX_CHECK(input.step().events().size() == 1); // control: attached, the click is listed

    glintfx::platform::detach_window_input(display, adapter);
    display.roster.leave(member);
    // A different button: the left one is still held from the control, and a press of a held
    // button changes nothing, so a repeat of the left click would pass for the wrong reason.
    click.button = glintfx::gltfx_mouse_button::right;
    click.received_at = gltfx_time_point{2};
    sink.deliver(sink.context, member.id, click);
    input.close_step(gltfx_time_point{2});
    GLINTFX_CHECK(input.step().events().empty());
}
