// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_overlap.hpp"

#include <cstdint>
#include <functional>

namespace glintfx::image::detail {

// std::less gives a total order over unrelated pointers, which the built-in < does not.
bool ranges_overlap(std::span<const std::byte> left, std::span<const std::byte> right) noexcept {
    if (left.empty() || right.empty()) {
        return false;
    }
    const auto left_begin = reinterpret_cast<std::uintptr_t>(left.data());
    const auto right_begin = reinterpret_cast<std::uintptr_t>(right.data());
    const auto left_end = left_begin + left.size();
    const auto right_end = right_begin + right.size();
    return std::less<std::uintptr_t>{}(left_begin, right_end) &&
           std::less<std::uintptr_t>{}(right_begin, left_end);
}

} // namespace glintfx::image::detail
