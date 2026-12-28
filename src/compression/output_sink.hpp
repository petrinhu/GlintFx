// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

// output_sink.hpp - the output span of one call of the inflate (IMG-INFLATE, section 2.1 of the
// order). The sink is per call and holds no memory of its own: the caller's span is the only
// buffer, and the window of the state keeps the bytes the copies need. The caller checks full()
// before each byte.

namespace glintfx::compression::detail {

struct output_sink {
    std::span<std::byte> buffer;
    std::size_t used = 0;

    [[nodiscard]] bool full() const noexcept { return used == buffer.size(); }

    // Precondition: !full(). Writes one byte and moves past it.
    void put(std::uint8_t value) noexcept {
        buffer[used] = std::byte{value};
        ++used;
    }
};

} // namespace glintfx::compression::detail
