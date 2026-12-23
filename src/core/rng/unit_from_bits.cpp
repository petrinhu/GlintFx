// SPDX-License-Identifier: AGPL-3.0-or-later
#include "unit_from_bits.hpp"

namespace glintfx {

float unit_f32_from_bits(std::uint32_t bits) noexcept {
    return static_cast<float>(bits >> 8u) * 0x1.0p-24F;
}

double unit_f64_from_bits(std::uint64_t bits) noexcept {
    return static_cast<double>(bits >> 11u) * 0x1.0p-53;
}

} // namespace glintfx
