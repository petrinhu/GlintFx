// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include <glintfx/core/rng/little_endian.hpp>
#include <glintfx/core/rng/pcg32.hpp>
#include <glintfx/core/rng/splitmix64.hpp>
#include <glintfx/core/rng/xoshiro_state.hpp>

// core/rng/state_bytes.hpp - saving and restoring a generator state: each 64-bit word least
// significant byte first, in field order, on any machine. Part of core/rng.hpp, which states the
// promise about this format. Proved by: rng_standalone_test.

namespace glintfx {

// Sixteen bytes: the state, then the increment. The increment is written odd, as it acts, so
// equal states give equal bytes.
[[nodiscard]] inline std::array<std::uint8_t, 16>
gltfx_pcg32_to_bytes(const gltfx_pcg32 &gen) noexcept {
    std::array<std::uint8_t, 16> bytes{};
    const std::span<std::uint8_t, 16> out{bytes};
    detail::store_le64(gen.state, out.first<8>());
    detail::store_le64(gen.inc | 1u, out.last<8>());
    return bytes;
}

// Every sixteen bytes are a state.
[[nodiscard]] inline gltfx_pcg32
gltfx_pcg32_from_bytes(const std::array<std::uint8_t, 16> &bytes) noexcept {
    const std::span<const std::uint8_t, 16> in{bytes};
    return gltfx_pcg32{detail::load_le64(in.first<8>()), detail::load_le64(in.last<8>())};
}

// Eight bytes: the counter.
[[nodiscard]] inline std::array<std::uint8_t, 8>
gltfx_splitmix64_to_bytes(const gltfx_splitmix64 &gen) noexcept {
    std::array<std::uint8_t, 8> bytes{};
    detail::store_le64(gen.state, bytes);
    return bytes;
}

// Every eight bytes are a state.
[[nodiscard]] inline gltfx_splitmix64
gltfx_splitmix64_from_bytes(const std::array<std::uint8_t, 8> &bytes) noexcept {
    return gltfx_splitmix64{detail::load_le64(bytes)};
}

// Thirty-two bytes: the words w0..w3.
[[nodiscard]] inline std::array<std::uint8_t, 32>
gltfx_xoshiro256ss_to_bytes(const gltfx_xoshiro256ss &gen) noexcept {
    std::array<std::uint8_t, 32> bytes{};
    const std::span<std::uint8_t, 32> out{bytes};
    for (std::size_t w = 0; w < gen.words.size(); ++w) {
        detail::store_le64(gen.words[w], std::span<std::uint8_t, 8>{out.subspan(w * 8u, 8u)});
    }
    return bytes;
}

// No value for thirty-two zero bytes: that state is not a xoshiro256** state (a truncated or
// blank save, never something a seeding wrote).
[[nodiscard]] inline std::optional<gltfx_xoshiro256ss>
gltfx_xoshiro256ss_from_bytes(const std::array<std::uint8_t, 32> &bytes) noexcept {
    const std::span<const std::uint8_t, 32> in{bytes};
    gltfx_xoshiro256ss gen{};
    for (std::size_t w = 0; w < gen.words.size(); ++w) {
        gen.words[w] = detail::load_le64(std::span<const std::uint8_t, 8>{in.subspan(w * 8u, 8u)});
    }
    if (gen == gltfx_xoshiro256ss{}) {
        return std::nullopt;
    }
    return gen;
}

} // namespace glintfx
