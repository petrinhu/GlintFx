// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_read_refusal.hpp"

namespace glintfx::image::detail {
namespace {

gltfx_err_code public_code(png_refusal_code code) noexcept {
    switch (code) {
    case png_refusal_code::parse_failure:
        return gltfx_err_code::parse_failure;
    case png_refusal_code::unsupported:
        return gltfx_err_code::unsupported;
    case png_refusal_code::invalid_argument:
        return gltfx_err_code::invalid_argument;
    case png_refusal_code::limit_exceeded:
        break;
    }
    return gltfx_err_code::limit_exceeded;
}

} // namespace

gltfx_err refusal_to_err(const png_refusal &refusal) noexcept {
    gltfx_err err{public_code(refusal.code)};
    err.with_rejected_value(refusal.token).with_byte_offset(refusal.offset);
    return err;
}

} // namespace glintfx::image::detail
