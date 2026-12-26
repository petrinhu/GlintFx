// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_idat_source.hpp"

namespace glintfx::image::detail {

namespace {

constexpr std::uint64_t k_chunk_header = 8;  // Length and Type
constexpr std::uint64_t k_chunk_trailer = 4; // CRC

// The four-byte chunk type at `at` equals `name`.
bool type_is(std::span<const std::byte> file, std::uint64_t at, const char *name) noexcept {
    for (std::size_t index = 0; index < 4; ++index) {
        if (file[at + index] != std::byte{static_cast<unsigned char>(name[index])}) {
            return false;
        }
    }
    return true;
}

// The big-endian 32-bit Length at `at`.
std::uint64_t length_at(std::span<const std::byte> file, std::uint64_t at) noexcept {
    std::uint64_t value = 0;
    for (std::size_t index = 0; index < 4; ++index) {
        value = (value << 8) | std::to_integer<std::uint8_t>(file[at + index]);
    }
    return value;
}

} // namespace

png_idat_source::png_idat_source(std::span<const std::byte> file, std::uint64_t first_idat) noexcept
    : m_file(file), m_at(first_idat) {}

std::span<const std::byte> png_idat_source::peek() noexcept {
    while (m_data.empty() && !m_ended) {
        load_next_chunk();
    }
    return m_data;
}

void png_idat_source::advance(std::size_t count) noexcept { m_data = m_data.subspan(count); }

// Steps over chunks until an IDAT is found, which becomes the current data. Chunks are walked by
// their Length only; the IEND, or the end of the file, ends the source.
void png_idat_source::load_next_chunk() noexcept {
    while (m_at + k_chunk_header <= m_file.size()) {
        const std::uint64_t length = length_at(m_file, m_at);
        const std::uint64_t data_at = m_at + k_chunk_header;
        if (data_at + length + k_chunk_trailer > m_file.size()) {
            break;
        }
        if (type_is(m_file, m_at + 4, "IDAT")) {
            m_data = m_file.subspan(data_at, length);
            m_at = data_at + length + k_chunk_trailer;
            return;
        }
        if (type_is(m_file, m_at + 4, "IEND")) {
            break;
        }
        m_at = data_at + length + k_chunk_trailer;
    }
    m_ended = true;
}

} // namespace glintfx::image::detail
