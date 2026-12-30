// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdio>

#include <memory>
#include <string_view>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include <glintfx/app/app.hpp>
#include <glintfx/app/app_bind.hpp>
#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#if !defined(_WIN32)
#include "parity/input_driver.hpp"
#endif

// app_adopt_delete_test.cpp - APP-RUN 3 (plano w9, criterios 13 and 13a), the run-time half: a game
// handed over with gltfx_adopt_app_callbacks() must be deleted exactly once on every exit path, and
// never on the refusals that happen before the game is used.
//
// DECISION (D-CTO-1712-08, the CTO's order, relayed by the coordinator): criterion 13 counts the
// game's own allocation pair, the class-scope operator new and operator delete of counted_game.
// Each one counts and forwards to the global pair, so it coexists with the container's allocation
// counter (no global substitute is defined here). The destructor count stays as a second witness.
// Every exit checks one class delete, whose pointer is the one the class new returned, and one
// destruction. On Windows the destroy_context that the adopt form hands over is checked to live in
// the program's module, not in the shared library, so the delete runs on the side that allocated
// the game.
//
// Every case that opens a window runs ONLY in the container (GL-09) or on the Windows CI runner.
// The two cases that refuse before any window (on_render empty, adopt(nullptr)) also go through
// gltfx_run_app, so they run in the same container pass.
//
// Written red first (GL-20): the checks were written before the class-scope pair existed, when the
// counts stayed at zero.

namespace {

using glintfx::gltfx_app;
using glintfx::gltfx_frame_tick;
using glintfx::gltfx_input_event;
using glintfx::gltfx_rslt;

// The counts of the counted game. g_destroyed is the destructor count; the rest belong to the
// class-scope operator new and operator delete.
int g_destroyed = 0;
int g_class_new = 0;
int g_class_delete = 0;
void *g_last_new = nullptr;
void *g_last_delete = nullptr;
// The game refused by the nested run (the running case): its destructions and the refusal seen.
int g_second_destroyed = 0;
bool g_nested_has_error = false;
bool g_nested_running = false;

// The window close, shared by both platforms. A request is sent only once the window is ready: on
// Linux, the compositor closes only the active window; on Windows, the window is found by title.
bool g_close_sent = false;
// Set when the request could not be sent (the keyboard driver refused, or PostMessageW failed). The
// callbacks are noexcept, so a failure is recorded here and read after the run.
bool g_send_failed = false;
int g_active_frame = -1;
bool g_never_active = false;
constexpr int k_active_deadline_frames = 300;
constexpr int k_close_deadline_frames = 600;

void reset_counts() noexcept {
    g_destroyed = 0;
    g_class_new = 0;
    g_class_delete = 0;
    g_last_new = nullptr;
    g_last_delete = nullptr;
    g_second_destroyed = 0;
    g_nested_has_error = false;
    g_nested_running = false;
}

void reset_close_state() noexcept {
    g_close_sent = false;
    g_send_failed = false;
    g_active_frame = -1;
    g_never_active = false;
}

// Criterion 13: the one class delete of the run is the one the class new made, and the game was
// destroyed once.
void expect_deleted_once_by_its_own_delete() {
    GLINTFX_CHECK(g_class_new == 1);
    GLINTFX_CHECK(g_class_delete == 1);
    GLINTFX_CHECK(g_last_new != nullptr);
    GLINTFX_CHECK(g_last_delete == g_last_new);
    GLINTFX_CHECK(g_destroyed == 1);
}

// A window the system opens: a fixed, valid logical size.
glintfx::gltfx_app_desc valid_desc() {
    glintfx::gltfx_app_desc desc;
    desc.window.title = "glintfx app_adopt_delete_test";
    desc.window.application_id = "glintfx.app_adopt_delete_test";
    desc.window.logical_size = {.width = 320, .height = 240};
    return desc;
}

// The game that the nested run refuses: its own destruction is counted, nothing else is needed.
struct second_game {
    second_game() = default;
    second_game(const second_game &) = delete;
    second_game &operator=(const second_game &) = delete;
    ~second_game() { ++g_second_destroyed; }

    void on_frame(gltfx_app &, const gltfx_frame_tick &) noexcept {}
    void on_render(gltfx_app &, const gltfx_frame_tick &) noexcept {}
};

// A game with one controllable behaviour per test. Nothing here is shared between tests.
struct counted_game {
    counted_game() = default;
    counted_game(const counted_game &) = delete;
    counted_game &operator=(const counted_game &) = delete;
    ~counted_game() { ++g_destroyed; }

    // Criterion 13: the game's own allocation pair. Both forward to the global pair, so the
    // container's allocation counter still sees every call; the pointer is recorded for the check.
    static void *operator new(std::size_t size) {
        void *const p = ::operator new(size);
        ++g_class_new;
        g_last_new = p;
        return p;
    }
    static void operator delete(void *p, std::size_t) noexcept {
        ++g_class_delete;
        g_last_delete = p;
        ::operator delete(p);
    }

    glintfx::gltfx_rslt<void> start_result = glintfx::gltfx_rslt<void>::ok();
    bool quit_in_frame = false;
    bool fail_in_render = false;
    // The running case: a second adopted run starts inside on_frame of this run.
    bool run_second_in_frame = false;
    // The close case: the window is asked to close once it is ready.
    bool send_close = false;
#if !defined(_WIN32)
    std::unique_ptr<glintfx::parity::input_driver> driver;
#endif
    int frames_after_close = 0;
    int frames_seen = 0;

    glintfx::gltfx_rslt<void> on_start(gltfx_app &) noexcept { return start_result; }
    void on_frame(gltfx_app &app, const gltfx_frame_tick &) noexcept {
        if (run_second_in_frame) {
            run_second_in_frame = false;
            run_second_refused();
        }
        if (quit_in_frame) {
            app.quit(0);
        }
        if (send_close) {
            close_request(app);
        }
    }

    // The nested run: while this run is active, a second adopt is refused with "running", and the
    // refused game is deleted by the engine. The result is kept in globals, read after the run.
    void run_second_refused() noexcept {
        const gltfx_rslt<int> nested = glintfx::gltfx_run_app(
            // NOLINTNEXTLINE(bugprone-unhandled-exception-at-new) reason: OOM fails the test
            valid_desc(), glintfx::gltfx_adopt_app_callbacks(new second_game{}));
        g_nested_has_error = nested.has_error();
        g_nested_running = nested.has_error() &&
                           nested.err().code() == glintfx::gltfx_err_code::invalid_argument &&
                           nested.err().rejected_value() == std::string_view("running");
    }

    // Asks the window to close, once it is ready, and quits with 7 if no close comes after the
    // request, or with 8 if the window never becomes ready. The run is expected to end with 0.
    void close_request(gltfx_app &app) noexcept {
        ++frames_seen;
        if (!g_close_sent) {
            if (!window_ready(app)) {
                if (frames_seen > k_active_deadline_frames) {
                    g_never_active = true;
                    (void)std::fprintf(stdout,
                                       "app_adopt_delete_test: window never ready in %d frames\n",
                                       frames_seen);
                    app.quit(8);
                }
                return;
            }
            g_close_sent = true;
            g_active_frame = frames_seen;
            (void)std::fprintf(stdout, "MEASURED app_adopt_delete.active_frame=%d\n",
                               g_active_frame);
            send_close_to_window(app);
        } else if (++frames_after_close > k_close_deadline_frames) {
            app.quit(7);
        }
    }

#if defined(_WIN32)
    static constexpr wchar_t k_window_title_w[] = L"glintfx app_adopt_delete_test";

    static bool window_ready(gltfx_app &) noexcept {
        return FindWindowW(nullptr, k_window_title_w) != nullptr;
    }
    static void send_close_to_window(gltfx_app &) noexcept {
        HWND window = FindWindowW(nullptr, k_window_title_w);
        if (window == nullptr || PostMessageW(window, WM_CLOSE, 0, 0) == 0) {
            g_send_failed = true;
        }
    }
#else
    // Linux: the window is ready once the compositor reports it active; Alt+F4 then closes it.
    bool window_ready(gltfx_app &app) noexcept {
        return static_cast<bool>(app.window().state(glintfx::gltfx_window_state_bit::active));
    }
    void send_close_to_window(gltfx_app &) noexcept {
        try {
            driver->newest_window_is("glintfx app_adopt_delete_test");
            driver->key(glintfx::gltfx_physical_key::left_alt, true);
            driver->tap(glintfx::gltfx_physical_key::f4);
            driver->key(glintfx::gltfx_physical_key::left_alt, false);
        } catch (const glintfx::test::case_check_failed &) {
            g_send_failed = true;
        }
    }
#endif

    void on_render(gltfx_app &app, const gltfx_frame_tick &) noexcept {
        if (fail_in_render) {
            app.fail(glintfx::gltfx_err(glintfx::gltfx_err_code::io_failure));
        }
    }
    void on_event(gltfx_app &, const gltfx_input_event &) noexcept {}
    void on_stop(gltfx_app &) noexcept {}
};

} // namespace

// Exit 1 of the order: on_render missing. The run refuses (invalid_argument, rejected "on_render")
// and the game is still deleted once, because the handed-over context is the run's to destroy.
GLINTFX_TEST(refused_on_render_empty_deletes_the_game_once) {
    reset_counts();
    {
        auto *game = new counted_game{};
        glintfx::gltfx_app_callbacks callbacks = glintfx::gltfx_adopt_app_callbacks(game);
        callbacks.on_render = nullptr;
        const gltfx_rslt<int> result = glintfx::gltfx_run_app(valid_desc(), callbacks);
        GLINTFX_CHECK(result.has_error());
        GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::invalid_argument);
        GLINTFX_CHECK(result.err().rejected_value() == std::string_view("on_render"));
    }
    expect_deleted_once_by_its_own_delete();
}

// Exit 2: on_start returns an error. The run returns it and the game is deleted once.
GLINTFX_TEST(on_start_error_deletes_the_game_once) {
    reset_counts();
    {
        auto *game = new counted_game{};
        game->start_result =
            gltfx_rslt<void>::err(glintfx::gltfx_err(glintfx::gltfx_err_code::invalid_argument));
        const gltfx_rslt<int> result =
            glintfx::gltfx_run_app(valid_desc(), glintfx::gltfx_adopt_app_callbacks(game));
        GLINTFX_CHECK(result.has_error());
    }
    expect_deleted_once_by_its_own_delete();
}

// Exit 3: quit() inside on_frame. A normal end: the run has no error, and the game is deleted once.
GLINTFX_TEST(quit_in_frame_deletes_the_game_once) {
    reset_counts();
    {
        auto *game = new counted_game{};
        game->quit_in_frame = true;
        const gltfx_rslt<int> result =
            glintfx::gltfx_run_app(valid_desc(), glintfx::gltfx_adopt_app_callbacks(game));
        GLINTFX_CHECK(result.has_value());
    }
    expect_deleted_once_by_its_own_delete();
}

// Exit 4: fail() inside on_render. The run returns the error and the game is deleted once.
GLINTFX_TEST(fail_in_render_deletes_the_game_once) {
    reset_counts();
    {
        auto *game = new counted_game{};
        game->fail_in_render = true;
        const gltfx_rslt<int> result =
            glintfx::gltfx_run_app(valid_desc(), glintfx::gltfx_adopt_app_callbacks(game));
        GLINTFX_CHECK(result.has_error());
    }
    expect_deleted_once_by_its_own_delete();
}

// Exit 6: the window cannot be opened (a zero logical size is refused by the system). The run
// returns the open failure, and the game is deleted once.
GLINTFX_TEST(open_failure_deletes_the_game_once) {
    reset_counts();
    {
        auto *game = new counted_game{};
        glintfx::gltfx_app_desc desc = valid_desc();
        desc.window.logical_size = {.width = 0, .height = 0};
        const gltfx_rslt<int> result =
            glintfx::gltfx_run_app(desc, glintfx::gltfx_adopt_app_callbacks(game));
        GLINTFX_CHECK(result.has_error());
    }
    expect_deleted_once_by_its_own_delete();
}

// The refusal of criterion 13a: a null game (the allocation that failed) is refused before anything
// else, with invalid_argument and rejected "context", and no allocation, deletion or
// destroy_context call happens. The real destroy_context of the adopt form deletes a null pointer,
// which proves nothing, so this case replaces it with a counting function: any call would show in
// the count.
GLINTFX_TEST(adopt_null_is_refused_with_context_and_calls_no_destroy) {
    reset_counts();
    static int null_destroys = 0;
    null_destroys = 0;
    counted_game *const none = nullptr;
    glintfx::gltfx_app_callbacks callbacks = glintfx::gltfx_adopt_app_callbacks(none);
    callbacks.destroy_context = [](void *) noexcept { ++null_destroys; };
    const gltfx_rslt<int> result = glintfx::gltfx_run_app(valid_desc(), callbacks);

    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::invalid_argument);
    GLINTFX_CHECK(result.err().rejected_value() == std::string_view("context"));
    GLINTFX_CHECK(g_class_new == 0);
    GLINTFX_CHECK(g_class_delete == 0);
    GLINTFX_CHECK(g_destroyed == 0);
    GLINTFX_CHECK(null_destroys == 0);
}

// Exit 5 of the order: a close request from the window. On Linux, Alt+F4 goes through the
// container's keyboard driver and the compositor closes the focused window; on Windows, WM_CLOSE is
// posted to the window found by title. Either way the run returns without a decision: ok(0), not
// quit(7). The game is deleted once.
GLINTFX_TEST(window_close_request_deletes_the_game_once) {
    reset_counts();
    reset_close_state();
    {
        auto *game = new counted_game{};
        game->send_close = true;
#if !defined(_WIN32)
        game->driver = glintfx::parity::make_platform_driver();
        GLINTFX_CHECK(game->driver != nullptr);
        if (game->driver == nullptr) {
            delete game;
            return;
        }
#endif
        const gltfx_rslt<int> result =
            glintfx::gltfx_run_app(valid_desc(), glintfx::gltfx_adopt_app_callbacks(game));
        GLINTFX_CHECK(result.has_value());
        GLINTFX_CHECK(result.value() == 0);
    }
    GLINTFX_CHECK(!g_never_active);
    GLINTFX_CHECK(g_close_sent);
    GLINTFX_CHECK(!g_send_failed);
    expect_deleted_once_by_its_own_delete();
}

// The running case: inside on_frame of an adopted run, a second adopt is refused with
// invalid_argument and rejected "running", and the second game is deleted once by the engine. The
// first game is still deleted once, by its own run.
GLINTFX_TEST(second_run_while_one_is_active_is_refused_and_deletes_the_second_game) {
    reset_counts();
    {
        auto *game = new counted_game{};
        game->run_second_in_frame = true;
        game->quit_in_frame = true;
        const gltfx_rslt<int> result =
            glintfx::gltfx_run_app(valid_desc(), glintfx::gltfx_adopt_app_callbacks(game));
        GLINTFX_CHECK(result.has_value());
    }
    GLINTFX_CHECK(g_nested_has_error);
    GLINTFX_CHECK(g_nested_running);
    GLINTFX_CHECK(g_second_destroyed == 1);
    expect_deleted_once_by_its_own_delete();
}

// The bind mode (no ownership): the game stays the caller's, so no exit deletes it and no
// allocation of the pair happens. Checked while the game is still alive, so the count can only come
// from the run.
GLINTFX_TEST(bind_mode_never_deletes_the_game) {
    reset_counts();
    counted_game game;
    game.quit_in_frame = true;
    const gltfx_rslt<int> result =
        glintfx::gltfx_run_app(valid_desc(), glintfx::gltfx_bind_app_callbacks(game));
    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(g_destroyed == 0);
    GLINTFX_CHECK(g_class_new == 0);
    GLINTFX_CHECK(g_class_delete == 0);
}

#if defined(_WIN32)
// Criterion 13 on Windows: the destroy_context the adopt form hands over lives in the program's
// module, not in a shared library, so the delete runs on the same side that allocated the game. A
// null game is enough: the destroy_context is set regardless of the pointer.
GLINTFX_TEST(destroy_context_lives_in_the_program_module) {
    const glintfx::gltfx_app_callbacks callbacks =
        glintfx::gltfx_adopt_app_callbacks(static_cast<counted_game *>(nullptr));
    HMODULE owner = nullptr;
    const BOOL found = GetModuleHandleExW(
        GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(callbacks.destroy_context), &owner);
    GLINTFX_CHECK(found != FALSE);
    GLINTFX_CHECK(owner == GetModuleHandleW(nullptr));
}
#endif
