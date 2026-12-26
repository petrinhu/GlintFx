// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <string_view>
#include <type_traits>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/export.hpp>

#include <glintfx/app/app.hpp>

// app/app_impl.hpp - APP-RUN, parte 1: the state of ONE run and the only decision it keeps.
// The first quit() or fail() (or the error of on_start) is stored; later calls change nothing
// (the first decision stands). The state lives on the run's own stack frame, never in a
// global, so two sequential runs never see each other.

namespace glintfx {

// Which decision the run holds. The request functions below only assign plain values; the
// gltfx_rslt<int> the run returns is built once, in answer(), after the run is over and outside
// every noexcept request. So no request constructs a result, and no proof about one is needed.
enum class app_decision : std::uint8_t { none, quit, fail };

// Where the run is, for pump_events(): none outside a run, start while on_start runs, frames while
// the steps run, stop while on_stop runs. Only start and stop read the system.
enum class app_phase : std::uint8_t { none, start, frames, stop };

// The step a failure in `phase` belongs to (criterion 9b): "start" while on_start runs, "stop"
// while on_stop runs, and "run" for the loop and for the phase none.
constexpr std::string_view step_of(app_phase phase) noexcept {
    switch (phase) {
    case app_phase::start:
        return "start";
    case app_phase::stop:
        return "stop";
    case app_phase::none:
    case app_phase::frames:
        return "run";
    }
    return "run";
}

// The real pieces the run opened, for the accessors of gltfx_app. Filled by the run before
// on_start; null under scripted ports, where no accessor is called.
struct app_pieces {
    gltfx_window *window = nullptr;
    gltfx_gl_context *context = nullptr;
    gltfx_renderer_2d *renderer = nullptr;
};

struct app_impl {
    app_decision kind = app_decision::none;
    int exit_code = 0;
    gltfx_err failure{gltfx_err_code::invalid_argument};
    // The step that failed, named where the failure is recorded (criterion 9b, APP-MAIN 2 step 3).
    // Taken from `phase`, the one source of the step: a failure in on_start is "start", in on_stop
    // is "stop", and anywhere else is the loop, "run".
    std::string_view failed_step{};
    app_pieces *pieces = nullptr;
    app_phase phase = app_phase::none;
    // The reading hook of pump_events() (docs/api-conventions.md, R8): a plain function pointer
    // and its context, set by the run before on_start. No std::function, and no allocation on
    // the way.
    gltfx_rslt<void> (*pump)(void *context) noexcept = nullptr;
    void *pump_context = nullptr;

    void request_quit(int code) noexcept {
        if (kind == app_decision::none) {
            kind = app_decision::quit;
            exit_code = code;
        }
    }
    void request_fail(const gltfx_err &error) noexcept {
        if (kind == app_decision::none) {
            kind = app_decision::fail;
            failure = error;
            failed_step = step_of(phase);
        }
    }
    [[nodiscard]] bool decided() const noexcept { return kind != app_decision::none; }
    // Only fail() (or an error of on_start or of the engine) cuts the step in progress; quit() lets
    // it finish. See app_run.hpp, DECISIONS.
    [[nodiscard]] bool failed() const noexcept { return kind == app_decision::fail; }

    // The run's answer: err(error) from fail() or on_start, ok(code) from quit(), ok(0) when
    // nothing was decided. Built only here, by the run, at its end.
    [[nodiscard]] gltfx_rslt<int> answer() const {
        if (kind == app_decision::fail) {
            return gltfx_rslt<int>::err(failure);
        }
        return gltfx_rslt<int>::ok(kind == app_decision::quit ? exit_code : 0);
    }

    // The only way to build the handle the callbacks receive; the constructor is private.
    [[nodiscard]] static gltfx_app handle_of(app_impl &impl) noexcept { return gltfx_app(&impl); }
};

// The assignments the request functions use are proven not to throw, so they stay noexcept.
static_assert(std::is_nothrow_copy_assignable_v<gltfx_err>,
              "gltfx_err copy assignment must be noexcept: app_impl::request_fail assigns it");
static_assert(std::is_nothrow_assignable_v<int &, int>,
              "int assignment: app_impl::request_quit assigns the exit code");

} // namespace glintfx
