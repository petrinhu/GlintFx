// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include <glintfx/core/rng/impl/mode.hpp>
#include <glintfx/core/rng/impl/xoshiro_state.hpp>
#include <glintfx/core/rng/pcg32.hpp>
#include <glintfx/core/rng/splitmix64.hpp>
#include <glintfx/core/rng/xoshiro256ss.hpp>

// core/rng/state_bytes.hpp - saving and restoring a generator state: each 64-bit word least
// significant byte first, in field order, on any machine. Part of core/rng.hpp, which states the
// promise about this format. Proved by: rng_standalone_test. The bodies are in
// core/rng/impl/state_bytes_body.hpp.

#if defined(GLINTFX_RNG_COMPILED)
namespace glintfx {
// Sixteen bytes: the state, then the increment (written odd, as it acts).
[[nodiscard]] GLINTFX_API std::array<std::uint8_t, 16>
gltfx_pcg32_to_bytes(const gltfx_pcg32 &gen) noexcept;

// Every sixteen bytes are a state.
[[nodiscard]] GLINTFX_API gltfx_pcg32
gltfx_pcg32_from_bytes(const std::array<std::uint8_t, 16> &bytes) noexcept;

// Eight bytes: the counter.
[[nodiscard]] GLINTFX_API std::array<std::uint8_t, 8>
gltfx_splitmix64_to_bytes(const gltfx_splitmix64 &gen) noexcept;

// Every eight bytes are a state.
[[nodiscard]] GLINTFX_API gltfx_splitmix64
gltfx_splitmix64_from_bytes(const std::array<std::uint8_t, 8> &bytes) noexcept;

// Thirty-two bytes: the words w0..w3.
[[nodiscard]] GLINTFX_API std::array<std::uint8_t, 32>
gltfx_xoshiro256ss_to_bytes(const gltfx_xoshiro256ss &gen) noexcept;

// No value for thirty-two zero bytes: that state is not a xoshiro256** state.
[[nodiscard]] GLINTFX_API std::optional<gltfx_xoshiro256ss>
gltfx_xoshiro256ss_from_bytes(const std::array<std::uint8_t, 32> &bytes) noexcept;
} // namespace glintfx
#else
#include <glintfx/core/rng/impl/state_bytes_body.hpp>
#endif
