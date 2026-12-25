// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// APP-RUN 3, criterion 7a: the twin of app_final_by_name.cpp. The same program with a NON-final
// class MUST compile, so the refusal above is about finality and not about a broken include or a
// broken call.
#include <glintfx/app/app_bind.hpp>

struct plain_game {
    void on_frame(glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &) noexcept {}
    void on_render(glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &) noexcept {}
};

int main() {
    plain_game game;
    const glintfx::gltfx_app_callbacks callbacks = glintfx::gltfx_bind_app_callbacks(game);
    (void)callbacks;
    return 0;
}
