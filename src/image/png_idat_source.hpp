// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

// image/png_idat_source.hpp - the byte source of the inflate: the data of the IDAT chunks of a PNG
// file in file order, their headers skipped (IMG-PNG, ordem 2.2). It satisfies the
// compression::detail::inflate_byte_source concept. The file has already been walked, so its chunk
// structure is known good; this class reads only the Length and Type of each chunk it steps over.
// Internal to the library.

namespace glintfx::image::detail {

class png_idat_source {
  public:
    // `file` is the whole PNG file; `first_idat` is the byte offset of the first IDAT chunk.
    png_idat_source(std::span<const std::byte> file, std::uint64_t first_idat) noexcept;

    // The unread data of the current IDAT chunk, moving to the next non-empty IDAT chunk when it is
    // used up; empty when the IDAT chunks are over.
    [[nodiscard]] std::span<const std::byte> peek() noexcept;

    // Consumes `count` bytes of what peek() returned.
    void advance(std::size_t count) noexcept;

  private:
    void load_next_chunk() noexcept;

    std::span<const std::byte> m_file;
    std::uint64_t m_at = 0;
    std::span<const std::byte> m_data{};
    bool m_ended = false;
};

} // namespace glintfx::image::detail
