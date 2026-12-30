// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/app_run_main_test.cpp - APP-MAIN 2, step 4 (os-app-main-2.md, section 6): the body of
// gltfx_run_main through the run_main_with seam, with fake ports. No window, no display, no
// operating system call: every case runs on all systems.
//
// Covered: a refused make_app (9b, exit 1), run == false with exit codes 0 and 2, with and without
// a game handed over (9d), and an engine failure with the error box off (9a, 9b, 17).
//
// RED, SEEN: the skeleton of run_main_with() answers 0 and touches no port, so the cases that
// expect another code, a stderr line or a destroy call fail at run time.

#include <cstddef>
#include <cstring>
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

constexpr int k_system_argc = 2;
constexpr const char *k_system_argv[] = {"prog", "sys-one"};

// What make_app saw in the last case. The arguments die when run_main_with returns, so the first
// one is COPIED here, into a fixed buffer, and never kept as a view: a view would read freed
// memory (AddressSanitizer: heap-use-after-free). An argument longer than the buffer is not
// truncated: its real size is kept, and seen_first_is() then answers false for every expected text.
constexpr std::size_t k_seen_capacity = 32;
constexpr std::size_t k_seen_none = static_cast<std::size_t>(-1);
int g_make_app_calls = 0;
std::size_t g_seen_count = 0;
std::size_t g_seen_first_size = k_seen_none;
char g_seen_first_buf[k_seen_capacity] = {};

void reset_record() noexcept {
    g_make_app_calls = 0;
    g_seen_count = 0;
    g_seen_first_size = k_seen_none;
}

bool seen_first_is(std::string_view expected) noexcept {
    return g_seen_first_size == expected.size() && expected.size() <= k_seen_capacity &&
           std::string_view(g_seen_first_buf, expected.size()) == expected;
}

gltfx_app_setup record_args_and_refuse(gltfx_command_line args) noexcept {
    ++g_make_app_calls;
    g_seen_count = args.size();
    if (!args.empty()) {
        const std::string_view first = args.front();
        g_seen_first_size = first.size();
        if (!first.empty() && first.size() <= k_seen_capacity) {
            std::memcpy(g_seen_first_buf, first.data(), first.size());
        }
    }
    gltfx_app_setup setup;
    setup.run = false;
    setup.exit_code = 0;
    setup.show_error_box = false;
    return setup;
}

// Fake ports: every call is counted or recorded, so a case reads what the body did.
struct fake_ports {
    int engine_calls = 0;
    int box_calls = 0;
    int read_arguments_calls = 0;
    int read_system_calls = 0;
    std::string stderr_text;
    int stderr_calls = 0;
    bool engine_fails = false;
    bool system_fails = false;

    gltfx_rslt<argument_list> read_arguments(int argc, const char *const *argv) noexcept {
        ++read_arguments_calls;
        return argument_list_from_raw(argc, argv);
    }
    // The system's list, faked: argv {"prog", "sys-one"} gives exactly {"sys-one"}.
    gltfx_rslt<argument_list> read_system_arguments() noexcept {
        ++read_system_calls;
        if (system_fails) {
            return gltfx_rslt<argument_list>::err(gltfx_err(gltfx_err_code::platform_failure));
        }
        return argument_list_from_raw(k_system_argc, k_system_argv);
    }
    // NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
    void write_stderr(std::string_view text) noexcept {
        ++stderr_calls;
        stderr_text.append(text);
    }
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

// DC-2: the line and its newline reach the port in ONE write. On Windows a process with no console
// attaches to the parent's console for each write, so a second write for the newline alone would
// attach again, and may find a stderr handle left stale by the first attach.
GLINTFX_TEST(failure_line_and_newline_go_in_one_write) {
    fake_ports ports;
    const int code = glintfx::app::run_main_with(ports, k_argc, k_argv, nullptr);
    GLINTFX_CHECK(code == 1);
    GLINTFX_CHECK(ports.stderr_calls == 1);
    GLINTFX_CHECK(ports.stderr_text == "glintfx: callbacks failed: invalid_argument\n");
}

// DC-2: the box facts are read BEFORE the line is written. On Windows the write may attach to the
// parent's console, and facts read after it would describe the attached process, not the one the
// system started.
GLINTFX_TEST(box_facts_are_read_before_the_failure_line_is_written) {
    struct ordered_ports : fake_ports {
        int writes_seen_by_box_facts = -1;
        glintfx::app::error_box_facts box_facts(bool show) noexcept {
            writes_seen_by_box_facts = stderr_calls;
            return {glintfx::app::host_system::other, glintfx::app::console_state::none,
                    glintfx::app::stderr_target::none, show};
        }
    };
    ordered_ports ports;
    const int code = glintfx::app::run_main_with(ports, k_argc, k_argv, nullptr);
    GLINTFX_CHECK(code == 1);
    GLINTFX_CHECK(ports.writes_seen_by_box_facts == 0);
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
    GLINTFX_CHECK(ports.stderr_text == "glintfx: run failed: invalid_argument\n");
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

// argv == nullptr: make_app gets the system's arguments, read once through read_system_arguments.
GLINTFX_TEST(null_argv_hands_the_system_arguments_to_make_app) {
    fake_ports ports;
    reset_record();
    const int code = glintfx::app::run_main_with(ports, k_argc, nullptr, &record_args_and_refuse);
    GLINTFX_CHECK(code == 0);
    GLINTFX_CHECK(g_make_app_calls == 1);
    GLINTFX_CHECK(g_seen_count == 1U);
    GLINTFX_CHECK(seen_first_is("sys-one"));
    GLINTFX_CHECK(ports.read_system_calls == 1);
    GLINTFX_CHECK(ports.read_arguments_calls == 0);
}

// argv != nullptr: the argv path is taken, and the system is never asked.
GLINTFX_TEST(non_null_argv_is_copied_and_the_system_is_not_read) {
    fake_ports ports;
    reset_record();
    const int code = glintfx::app::run_main_with(ports, k_argc, k_argv, &record_args_and_refuse);
    GLINTFX_CHECK(code == 0);
    GLINTFX_CHECK(g_make_app_calls == 1);
    GLINTFX_CHECK(g_seen_count == 1U);
    GLINTFX_CHECK(seen_first_is("one"));
    GLINTFX_CHECK(ports.read_arguments_calls == 1);
    GLINTFX_CHECK(ports.read_system_calls == 0);
}

// A failed system read: make_app is not called, exit 1, and the stderr line names the step.
GLINTFX_TEST(failed_system_read_gives_code_one_and_the_arguments_line) {
    fake_ports ports;
    ports.system_fails = true;
    reset_record();
    const int code = glintfx::app::run_main_with(ports, k_argc, nullptr, &record_args_and_refuse);
    GLINTFX_CHECK(code == 1);
    GLINTFX_CHECK(g_make_app_calls == 0);
    GLINTFX_CHECK(ports.stderr_text.rfind("glintfx: arguments failed:", 0) == 0);
}

// argc is ignored when argv is nullptr: a large argc still takes the system path.
GLINTFX_TEST(null_argv_ignores_argc) {
    fake_ports ports;
    reset_record();
    const int code = glintfx::app::run_main_with(ports, 5, nullptr, &record_args_and_refuse);
    GLINTFX_CHECK(code == 0);
    GLINTFX_CHECK(g_make_app_calls == 1);
    GLINTFX_CHECK(g_seen_count == 1U);
    GLINTFX_CHECK(seen_first_is("sys-one"));
    GLINTFX_CHECK(ports.read_system_calls == 1);
    GLINTFX_CHECK(ports.read_arguments_calls == 0);
}
