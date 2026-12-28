// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_scratch.hpp"

#include <memory>
#include <type_traits>

namespace glintfx::image::detail {

namespace {

using compression::detail::inflate_state;

// The state must fit the alignment the scratch is given: no larger than a cache line.
static_assert(alignof(inflate_state) <= 64, "the inflate state must be cache-line aligned at most");
// Building the state in the caller's scratch cannot throw: the construction is noexcept, proved
// here by the compiler, not by a comment.
static_assert(std::is_nothrow_default_constructible_v<inflate_state>,
              "the inflate state must be nothrow default constructible");

} // namespace

std::uint64_t png_scratch_bytes(std::uint64_t raw_row_bytes) noexcept {
    const std::uint64_t slack = alignof(inflate_state) - 1;
    return slack + sizeof(inflate_state) + 2 * (1 + raw_row_bytes);
}

std::optional<png_scratch_places> png_place_scratch(std::span<std::byte> scratch,
                                                    std::uint64_t raw_row_bytes) noexcept {
    if (scratch.size() < png_scratch_bytes(raw_row_bytes)) {
        return std::nullopt;
    }
    void *cursor = scratch.data();
    std::size_t space = scratch.size();
    void *aligned = std::align(alignof(inflate_state), sizeof(inflate_state), cursor, space);
    if (aligned == nullptr) {
        return std::nullopt;
    }
    // std::align above already gives `aligned` the alignment of inflate_state; construct_at does
    // not.
    auto *state = std::construct_at(static_cast<inflate_state *>(aligned));
    auto *rows = static_cast<std::byte *>(aligned) + sizeof(inflate_state);
    const auto row_size = static_cast<std::size_t>(1 + raw_row_bytes);
    return png_scratch_places{state, std::span<std::byte>(rows, row_size),
                              std::span<std::byte>(rows + row_size, row_size)};
}

} // namespace glintfx::image::detail
