// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

// draw2d/wide_int.hpp - R2D-TEXTURE (exact_cross, T4b-A-fix4) and R2D-FILL-POLYGON P4 (D-WP1-0283):
// signed whole numbers of 32-bit limbs, the exact arithmetic that exact_cross.cpp and
// crossing_order.cpp share. Moved here from exact_cross.cpp without a change of behaviour
// (D-WP1-0283, the extraction the amendment allows, so that no second copy is born). Every double
// is read as a whole number over a common unit (whole_of), so the operations are exact for any
// finite doubles in the range the caller keeps (a limb count of 140 holds 4480 bits). The same
// integer operations on every system (GODS_LAWS.md GL-04): no __int128, no long double, no fused
// multiply-add. Pure: no allocation, no operating system.
namespace glintfx::draw2d::wide_int {

inline constexpr std::size_t k_limbs = 140; // 4480 bits
inline constexpr int k_limb_bits = 32;
inline constexpr int k_mantissa_bits = 53;

// A whole number: magnitude in limbs, least significant first, `size` of them in use (the top one
// not zero), and its sign. Zero is size 0, never negative.
struct whole {
    std::array<std::uint32_t, k_limbs> limb{};
    std::size_t size = 0;
    bool negative = false;
};

inline void trim(whole &w) noexcept {
    while (w.size > 0 && w.limb[w.size - 1] == 0U) {
        --w.size;
    }
    if (w.size == 0) {
        w.negative = false;
    }
}

// The exponent of the unit of `value`: value = M * 2^unit with M a whole number below 2^53.
[[nodiscard]] inline int unit_exponent(double value) noexcept {
    int exponent = 0;
    static_cast<void>(std::frexp(value, &exponent));
    return exponent - k_mantissa_bits;
}

// `value` (finite, its unit at or above 2^base) as the whole number value / 2^base.
[[nodiscard]] inline whole whole_of(double value, int base) noexcept {
    whole w;
    if (value == 0.0) {
        return w;
    }
    int exponent = 0;
    const double mantissa = std::frexp(std::fabs(value), &exponent);
    auto digits = static_cast<std::uint64_t>(std::ldexp(mantissa, k_mantissa_bits));
    const int shift = exponent - k_mantissa_bits - base;
    std::size_t at = static_cast<std::size_t>(shift / k_limb_bits);
    const auto bits = static_cast<unsigned>(shift % k_limb_bits);
    const std::uint64_t low = digits << bits;
    const std::uint64_t high = bits == 0U ? 0U : digits >> (64U - bits);
    for (const std::uint64_t part : {low, low >> 32U, high}) {
        w.limb[at] = static_cast<std::uint32_t>(part & 0xFFFFFFFFU);
        ++at;
    }
    w.size = at;
    w.negative = value < 0.0;
    trim(w);
    return w;
}

[[nodiscard]] inline int compare_magnitude(const whole &a, const whole &b) noexcept {
    if (a.size != b.size) {
        return a.size < b.size ? -1 : 1;
    }
    for (std::size_t i = a.size; i > 0; --i) {
        if (a.limb[i - 1] != b.limb[i - 1]) {
            return a.limb[i - 1] < b.limb[i - 1] ? -1 : 1;
        }
    }
    return 0;
}

// |a| + |b|, with the sign of a.
[[nodiscard]] inline whole add_magnitudes(const whole &a, const whole &b) noexcept {
    whole sum;
    std::uint64_t carry = 0;
    const std::size_t size = std::max(a.size, b.size);
    for (std::size_t i = 0; i < size; ++i) {
        const std::uint64_t total = std::uint64_t{a.limb[i]} + b.limb[i] + carry;
        sum.limb[i] = static_cast<std::uint32_t>(total & 0xFFFFFFFFU);
        carry = total >> 32U;
    }
    sum.limb[size] = static_cast<std::uint32_t>(carry);
    sum.size = size + 1;
    sum.negative = a.negative;
    trim(sum);
    return sum;
}

// |a| - |b| for |a| >= |b|, with the sign of a.
[[nodiscard]] inline whole subtract_magnitudes(const whole &a, const whole &b) noexcept {
    whole difference;
    std::uint64_t borrow = 0;
    for (std::size_t i = 0; i < a.size; ++i) {
        const std::uint64_t taken = std::uint64_t{b.limb[i]} + borrow;
        const std::uint64_t own = a.limb[i];
        difference.limb[i] = static_cast<std::uint32_t>((own - taken) & 0xFFFFFFFFU);
        borrow = own < taken ? 1U : 0U;
    }
    difference.size = a.size;
    difference.negative = a.negative;
    trim(difference);
    return difference;
}

// a + b, signed.
[[nodiscard]] inline whole add(const whole &a, const whole &b) noexcept {
    if (a.negative == b.negative) {
        return add_magnitudes(a, b);
    }
    return compare_magnitude(a, b) >= 0 ? subtract_magnitudes(a, b) : subtract_magnitudes(b, a);
}

[[nodiscard]] inline whole negated(whole w) noexcept {
    w.negative = w.size != 0 && !w.negative;
    return w;
}

// a * b, signed. Each limb product plus two limbs fits in 64 bits.
[[nodiscard]] inline whole multiply(const whole &a, const whole &b) noexcept {
    whole product;
    if (a.size == 0 || b.size == 0) {
        return product;
    }
    for (std::size_t i = 0; i < a.size; ++i) {
        std::uint64_t carry = 0;
        for (std::size_t j = 0; j < b.size; ++j) {
            const std::uint64_t total =
                (std::uint64_t{a.limb[i]} * b.limb[j]) + product.limb[i + j] + carry;
            product.limb[i + j] = static_cast<std::uint32_t>(total & 0xFFFFFFFFU);
            carry = total >> 32U;
        }
        product.limb[i + b.size] = static_cast<std::uint32_t>(carry);
    }
    product.size = a.size + b.size;
    product.negative = a.negative != b.negative;
    trim(product);
    return product;
}

// The bit at position `bit` of |w| (0 past either end).
[[nodiscard]] inline std::uint64_t bit_of(const whole &w, int bit) noexcept {
    if (bit < 0 || static_cast<std::size_t>(bit / k_limb_bits) >= w.size) {
        return 0U;
    }
    const auto position = static_cast<unsigned>(bit % k_limb_bits);
    return (w.limb[static_cast<std::size_t>(bit / k_limb_bits)] >> position) & 1U;
}

// The sign of a whole number: -1, 0 or +1. Exact, no rounding.
[[nodiscard]] inline int sign_of(const whole &w) noexcept {
    if (w.size == 0) {
        return 0;
    }
    return w.negative ? -1 : 1;
}

} // namespace glintfx::draw2d::wide_int
