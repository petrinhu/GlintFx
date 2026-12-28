// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once
#include <concepts>
#include <cstddef>
#include <span>
namespace glintfx::compression::detail {
template <typename Source>
concept inflate_byte_source = requires(Source &source, std::size_t count) {
    { source.peek() } noexcept -> std::convertible_to<std::span<const std::byte>>;
    { source.advance(count) } noexcept -> std::same_as<void>;
};
} // namespace glintfx::compression::detail
