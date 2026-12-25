// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "compression/inflate_emit.hpp"

#include "compression/adler32.hpp"

// inflate_emit.cpp - the window is a ring of 32,768 bytes; its size is a power of two, so the wrap
// is a mask.

namespace glintfx::compression::detail {

void emit_byte(inflate_state &state, output_sink &sink, std::uint8_t value) noexcept {
    constexpr auto mask = static_cast<std::uint32_t>(k_inflate_window_size - 1);
    state.window[state.ring_position] = value;
    state.ring_position = (state.ring_position + 1U) & mask;
    if (state.history < k_inflate_window_size) {
        ++state.history;
    }
    adler32_update_byte(state.adler, value);
    ++state.work_units;
    sink.put(value);
}

} // namespace glintfx::compression::detail
