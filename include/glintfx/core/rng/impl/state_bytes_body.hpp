// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include <glintfx/core/rng/impl/little_endian.hpp>
#include <glintfx/core/rng/impl/mode.hpp>

// Compiled mode defines these functions only in the library's own unit, which sets
// GLINTFX_RNG_LIBRARY_UNIT (set by the library's rng sources). Any other unit that includes
// this body (the header hygiene test) gets nothing, so it cannot shadow the library's
// definitions (ODR, RNG-COMPILED-FN).
#if !defined(GLINTFX_RNG_COMPILED) || defined(GLINTFX_RNG_LIBRARY_UNIT)
#include <glintfx/core/rng/impl/xoshiro_state.hpp>
#include <glintfx/core/rng/pcg32.hpp>
#include <glintfx/core/rng/splitmix64.hpp>
#include <glintfx/core/rng/xoshiro256ss.hpp>

// core/rng/impl/state_bytes_body.hpp - the body of the saved-state functions. Included by
// state_bytes.hpp in header-only mode and by the library's state_bytes unit in compiled mode.

#if defined(GLINTFX_RNG_COMPILED)
#define GLINTFX_RNG_FN GLINTFX_API
#define GLINTFX_RNG_NS_BEGIN
#define GLINTFX_RNG_NS_END
#else
#define GLINTFX_RNG_FN inline
#define GLINTFX_RNG_NS_BEGIN inline namespace rng_header_only {
#define GLINTFX_RNG_NS_END }
#endif
// NOLINTBEGIN(misc-definitions-in-headers) reason: one body, two modes (RNG-COMPILED-FN).
// Header-only here; compiled once in the library's state_bytes unit.
namespace glintfx {
GLINTFX_RNG_NS_BEGIN

// Sixteen bytes: the state, then the increment. The increment is written odd, as it acts, so
// equal states give equal bytes.
[[nodiscard]] GLINTFX_RNG_FN std::array<std::uint8_t, 16>
gltfx_pcg32_to_bytes(const gltfx_pcg32 &gen) noexcept {
    std::array<std::uint8_t, 16> bytes{};
    const std::span<std::uint8_t, 16> out{bytes};
    detail::store_le64(gen.state, out.first<8>());
    detail::store_le64(gen.inc | 1u, out.last<8>());
    return bytes;
}

// Every sixteen bytes are a state.
[[nodiscard]] GLINTFX_RNG_FN gltfx_pcg32
gltfx_pcg32_from_bytes(const std::array<std::uint8_t, 16> &bytes) noexcept {
    const std::span<const std::uint8_t, 16> in{bytes};
    return gltfx_pcg32{detail::load_le64(in.first<8>()), detail::load_le64(in.last<8>())};
}

// Eight bytes: the counter.
[[nodiscard]] GLINTFX_RNG_FN std::array<std::uint8_t, 8>
gltfx_splitmix64_to_bytes(const gltfx_splitmix64 &gen) noexcept {
    std::array<std::uint8_t, 8> bytes{};
    detail::store_le64(gen.state, bytes);
    return bytes;
}

// Every eight bytes are a state.
[[nodiscard]] GLINTFX_RNG_FN gltfx_splitmix64
gltfx_splitmix64_from_bytes(const std::array<std::uint8_t, 8> &bytes) noexcept {
    return gltfx_splitmix64{detail::load_le64(bytes)};
}

// Thirty-two bytes: the words w0..w3.
[[nodiscard]] GLINTFX_RNG_FN std::array<std::uint8_t, 32>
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
[[nodiscard]] GLINTFX_RNG_FN std::optional<gltfx_xoshiro256ss>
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

GLINTFX_RNG_NS_END
} // namespace glintfx
// NOLINTEND(misc-definitions-in-headers) reason: closes the shared-body block above.
#if defined(GLINTFX_RNG_COMPILED)
#undef GLINTFX_RNG_FN
#undef GLINTFX_RNG_NS_BEGIN
#undef GLINTFX_RNG_NS_END
#else
#undef GLINTFX_RNG_FN
#undef GLINTFX_RNG_NS_BEGIN
#undef GLINTFX_RNG_NS_END
#endif
#endif // body gate (GLINTFX_RNG_LIBRARY_UNIT)
