// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// APP-RUN 3, criterion 7a: a final class cannot be bound by name. This file MUST NOT compile, and
// its compiler output MUST carry the sentence the framework promises (tests/CMakeLists.txt,
// app_final_by_name_refused_test).
#include <glintfx/app/app_bind.hpp>

struct final_game final {
    void on_frame(glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &) noexcept {}
    void on_render(glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &) noexcept {}
};

int main() {
    final_game game;
    const glintfx::gltfx_app_callbacks callbacks = glintfx::gltfx_bind_app_callbacks(game);
    (void)callbacks;
    return 0;
}
