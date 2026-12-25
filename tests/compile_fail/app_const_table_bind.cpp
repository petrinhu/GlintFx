// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// APP-RUN 3 (revisao do #119, item 2): an explicit table gltfx_app_methods<const Game>, bound to a
// const game, is refused by the framework's sentence, not by an error from inside the body. This
// file MUST NOT compile, and its compiler output MUST carry the sentence of the refusal
// (tests/CMakeLists.txt, app_const_table_bind_refused_test).
#include <glintfx/app/app_bind.hpp>

struct game {
    void on_frame(glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &) noexcept {}
    void on_render(glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &) noexcept {}
};

int main() {
    const game value{};
    constexpr glintfx::gltfx_app_methods<const game> methods{
        .on_frame = &game::on_frame,
        .on_render = &game::on_render,
    };
    const glintfx::gltfx_app_callbacks callbacks =
        glintfx::gltfx_bind_app_callbacks<methods>(value);
    (void)callbacks;
    return 0;
}
