// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>

#include "glintfx/image/png_text.hpp"
#include "image/png_read_options.hpp"
#include "image/png_read_refusal.hpp"
#include "image/png_walk.hpp"
#include "image/png_walk_state.hpp"

// image/png_read_text.cpp - the public reader of the text chunks (image/png_text.hpp). The walk
// writes each kept text chunk into the caller's span, in file order; the answer is how many were
// kept, even past the span's end.

namespace glintfx::image {

gltfx_rslt<std::size_t> gltfx_png_read_text(std::span<const std::byte> file,
                                            std::span<gltfx_png_text> out,
                                            const gltfx_png_read_options &options) noexcept {
    detail::png_walk_state state{};
    state.text_out = out;
    const auto walked = detail::png_walk_file(file, detail::to_walk_options(options), state);
    if (!walked) {
        return gltfx_rslt<std::size_t>::err(detail::refusal_to_err(walked.error()));
    }
    return gltfx_rslt<std::size_t>::ok(state.text_count);
}

} // namespace glintfx::image
