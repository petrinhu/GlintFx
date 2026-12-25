// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include "compression/inflate_state.hpp"

// inflate_field.hpp - a field is a run of bits read least significant first into one value (RFC
// 1951 3.1.1): the block header, the dynamic counts, a stored length, the extra bits. Starting a
// field names the phase that uses its value, so each consumer is one small function.

namespace glintfx::compression::detail {

inline void start_field(inflate_state &state, std::uint32_t bits, inflate_phase next) noexcept {
    state.field_value = 0;
    state.field_have = 0;
    state.field_need = bits;
    state.field_next = next;
    state.phase = inflate_phase::read_field;
}

} // namespace glintfx::compression::detail
