// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <optional>

#include <glintfx/core/err.hpp>
#include <glintfx/export.hpp>

#include "app/app_types.hpp"

// app/app_impl.hpp - APP-RUN, parte 1: the state of ONE run and the only decision it keeps.
// The first quit() or fail() (or the error of on_start) is stored; later calls change nothing
// (plan sec. 1.5: "vale a primeira"). The state lives on the run's own stack frame, never in a
// global, so two sequential runs never see each other.

namespace glintfx {

struct app_impl {
    // The run's answer once decided: ok(code) from quit(), err(error) from fail() or on_start.
    std::optional<gltfx_rslt<int>> decision{};

    void request_quit(int exit_code) noexcept {
        if (!decision.has_value()) {
            decision.emplace(gltfx_rslt<int>::ok(exit_code));
        }
    }
    void request_fail(const gltfx_err &error) noexcept {
        if (!decision.has_value()) {
            decision.emplace(gltfx_rslt<int>::err(error));
        }
    }
    [[nodiscard]] bool decided() const noexcept { return decision.has_value(); }

    // The only way to build the handle the callbacks receive; the constructor is private.
    [[nodiscard]] static gltfx_app handle_of(app_impl &impl) noexcept { return gltfx_app(&impl); }
};

} // namespace glintfx
