// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/loop/loop_callbacks_validation.hpp"

#include <glintfx/core/err_code.hpp>

namespace glintfx::platform {

gltfx_rslt<void> validate_loop_callbacks(const gltfx_loop_callbacks &callbacks) noexcept {
    if (!callbacks.on_frame) {
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("on_frame"));
    }
    if (!callbacks.on_render) {
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("on_render"));
    }
    // on_event is optional: null means no call; a function is called once per event of the step,
    // before on_frame. Nothing to refuse here.
    if (callbacks.destroy_context && !callbacks.context) {
        // LOOP-CONTEXT-OWNERSHIP (S1b), D-LF-7: a destroy function with
        // NO context to destroy is refused by name - there is nothing
        // for it to ever be called with, so accepting it would freeze
        // in a caller's mind a promise ("this will be destroyed") this
        // library can never keep. `destroy_context` WITH a `context` is
        // no longer refused here (S1a used to refuse it unconditionally
        // - platform::owned_loop_context, owned_loop_context.hpp, and
        // store_loop_callbacks.hpp/.cpp are what honor it now, on
        // whichever of the two forms the caller used, loop.hpp's own
        // header comment on gltfx_loop_callbacks::destroy_context).
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("destroy_context"));
    }
    return gltfx_rslt<void>::ok();
}

} // namespace glintfx::platform
