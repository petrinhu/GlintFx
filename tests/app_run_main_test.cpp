// SPDX-License-Identifier: AGPL-3.0-or-later
// tests/app_run_main_test.cpp - APP-MAIN 2, step 4 (os-app-main-2.md, section 6): the body of
// gltfx_run_main through the run_main_with seam, with fake ports. No window, no display, no
// operating system call: every case runs on all systems.
//
// Covered: a refused make_app (9b, exit 1), run == false with exit codes 0 and 2, with and without
// a game handed over (9d), and an engine failure with the error box off (9a, 9b, 17).
//
// RED, SEEN: the skeleton of run_main_with() answers 0 and touches no port, so the cases that
// expect another code, a stderr line or a destroy call fail at run time (see the log kept in the
// scratchpad).

#include <string>
#include <string_view>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include "app/app_run_main.hpp"
#include "core/argument_list.hpp"
#include "glintfx/app/run_main.hpp"

namespace {

using glintfx::gltfx_app_setup;
using glintfx::gltfx_command_line;
using glintfx::gltfx_err;
using glintfx::gltfx_err_code;
using glintfx::gltfx_rslt;
using glintfx::core::argument_list;
using glintfx::core::argument_list_from_raw;

// Fake ports: every call is counted or recorded, so a case reads what the body did.
struct fake_ports {
    int engine_calls = 0;
    int box_calls = 0;
    std::string stderr_text;
    bool engine_fails = false;

    gltfx_rslt<argument_list> read_arguments(int argc, const char *const *argv) noexcept {
        return argument_list_from_raw(argc, argv);
    }
    void write_stderr(std::string_view text) noexcept { stderr_text.append(text); }
    void show_box(std::string_view) noexcept { ++box_calls; }
    gltfx_rslt<int> run_engine(const gltfx_app_setup &) noexcept {
        ++engine_calls;
        if (engine_fails) {
            return gltfx_rslt<int>::err(gltfx_err(gltfx_err_code::invalid_argument));
        }
        return gltfx_rslt<int>::ok(0);
    }
};

int g_destroy_calls = 0;
void count_destroy(void *) noexcept { ++g_destroy_calls; }

gltfx_app_setup refuse_run_exit_two(gltfx_command_line) noexcept {
    gltfx_app_setup setup;
    setup.run = false;
    setup.exit_code = 2;
    setup.show_error_box = false;
    return setup;
}

gltfx_app_setup refuse_run_exit_zero_with_game(gltfx_command_line) noexcept {
    gltfx_app_setup setup;
    setup.run = false;
    setup.exit_code = 0;
    setup.show_error_box = false;
    setup.callbacks.destroy_context = &count_destroy;
    return setup;
}

gltfx_app_setup would_run_with_box_off(gltfx_command_line) noexcept {
    gltfx_app_setup setup;
    setup.show_error_box = false;
    setup.callbacks.on_frame = [](void *, glintfx::gltfx_app &,
                                  const glintfx::gltfx_frame_tick &) noexcept {};
    setup.callbacks.on_render = [](void *, glintfx::gltfx_app &,
                                   const glintfx::gltfx_frame_tick &) noexcept {};
    return setup;
}

constexpr int k_argc = 2;
constexpr const char *k_argv[] = {"program", "one"};

} // namespace

// 9a: make_app == nullptr is refused: exit 1, the callbacks line on stderr, and no engine call.
GLINTFX_TEST(null_make_app_is_refused_with_code_one_and_a_line) {
    fake_ports ports;
    const int code = glintfx::app::run_main_with(ports, k_argc, k_argv, nullptr);
    GLINTFX_CHECK(code == 1);
    GLINTFX_CHECK(ports.stderr_text == "glintfx: callbacks failed: invalid_argument\n");
    GLINTFX_CHECK(ports.engine_calls == 0);
}

// 9d: run == false returns exit_code 2 at once: no engine, no stderr line, no box.
GLINTFX_TEST(run_false_returns_exit_code_two_without_touching_ports) {
    fake_ports ports;
    const int code = glintfx::app::run_main_with(ports, k_argc, k_argv, &refuse_run_exit_two);
    GLINTFX_CHECK(code == 2);
    GLINTFX_CHECK(ports.engine_calls == 0);
    GLINTFX_CHECK(ports.stderr_text.empty());
    GLINTFX_CHECK(ports.box_calls == 0);
}

// 9d: run == false returns exit_code 0, and with a game handed over, destroy_context runs once.
GLINTFX_TEST(run_false_with_game_destroys_the_game_once) {
    fake_ports ports;
    g_destroy_calls = 0;
    const int code =
        glintfx::app::run_main_with(ports, k_argc, k_argv, &refuse_run_exit_zero_with_game);
    GLINTFX_CHECK(code == 0);
    GLINTFX_CHECK(ports.engine_calls == 0);
    GLINTFX_CHECK(g_destroy_calls == 1);
}

// 9a, 9b: an engine that cannot run gives exit 1 and one stderr line; with show_error_box off the
// box is not asked for.
GLINTFX_TEST(engine_failure_gives_code_one_and_one_line_without_box) {
    fake_ports ports;
    ports.engine_fails = true;
    const int code = glintfx::app::run_main_with(ports, k_argc, k_argv, &would_run_with_box_off);
    GLINTFX_CHECK(code == 1);
    GLINTFX_CHECK(ports.engine_calls == 1);
    GLINTFX_CHECK(!ports.stderr_text.empty());
    GLINTFX_CHECK(ports.box_calls == 0);
}

// 9a: a run that ends normally gives the engine's code, and writes nothing on stderr.
GLINTFX_TEST(clean_run_returns_the_engine_code_with_no_stderr) {
    fake_ports ports;
    const int code = glintfx::app::run_main_with(ports, k_argc, k_argv, &would_run_with_box_off);
    GLINTFX_CHECK(code == 0);
    GLINTFX_CHECK(ports.engine_calls == 1);
    GLINTFX_CHECK(ports.stderr_text.empty());
}
