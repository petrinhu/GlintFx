// SPDX-License-Identifier: AGPL-3.0-or-later
#include "platform/window/window_input_link.hpp"

namespace glintfx {

window_input_link::~window_input_link() {
    if (m_linked) {
        m_ends.detach(m_ends.context);
    }
}

gltfx_rslt<void> window_input_link::link(window_input_ends ends) noexcept {
    if (!ends.attach(ends.context)) {
        return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::out_of_memory));
    }
    m_ends = ends;
    m_linked = true;
    return gltfx_rslt<void>::ok();
}

} // namespace glintfx
