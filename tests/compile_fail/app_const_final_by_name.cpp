// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// APP-RUN 3, criterion 7a (C1, CTO D-CTO-1712-08): a const FINAL game is refused by the const
// sentence, not by a second overload. This file MUST NOT compile, and its compiler output MUST
// carry the sentence of the const refusal (tests/CMakeLists.txt,
// app_const_final_by_name_refused_test).
#include <glintfx/app/app_bind.hpp>

struct final_game final {
    void on_frame(glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &) noexcept {}
    void on_render(glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &) noexcept {}
};

int main() {
    const final_game game_value{};
    const glintfx::gltfx_app_callbacks callbacks = glintfx::gltfx_bind_app_callbacks(game_value);
    (void)callbacks;
    return 0;
}
