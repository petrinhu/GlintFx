// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_frame.hpp"

#include <expected>

#include "compression/crc32.hpp"
#include "image/png_be32.hpp"
#include "image/png_format.hpp"

namespace glintfx::image::detail {
namespace {

// Length 4 + Type 4 + CRC 4: the fewest bytes a chunk can take.
constexpr std::uint64_t k_chunk_overhead = 12;

png_refusal refusal(std::string_view token, std::uint64_t offset) noexcept {
    return png_refusal{png_refusal_code::parse_failure, token, offset};
}

// The length of the chunk at `at`, checked against section 5.3 and against what is left of the
// file.
std::expected<std::uint64_t, png_refusal> framed_length(std::span<const std::byte> file,
                                                        std::uint64_t at) noexcept {
    const std::uint64_t remaining = file.size() - at;
    if (remaining < k_chunk_overhead) {
        return std::unexpected(refusal("chunk_length", at));
    }
    const std::uint64_t length = png_be32(file, static_cast<std::size_t>(at));
    if (length > k_png_chunk_length_max || k_chunk_overhead + length > remaining) {
        return std::unexpected(refusal("chunk_length", at));
    }
    return length;
}

// Every byte of the type must be an ASCII letter; the type is read from the file at `at + 4`.
std::expected<png_chunk_type, png_refusal> framed_type(std::span<const std::byte> file,
                                                       std::uint64_t at) noexcept {
    png_chunk_type type{};
    for (std::size_t index = 0; index < type.size(); ++index) {
        type[index] = std::to_integer<std::uint8_t>(file[static_cast<std::size_t>(at) + 4 + index]);
    }
    if (!png_type_is_ascii_letters(type)) {
        return std::unexpected(refusal("chunk_type", at));
    }
    return type;
}

// The CRC-32 of Type and Data, which are contiguous in the file, against the stored CRC after Data.
bool checksum_matches(std::span<const std::byte> file, std::uint64_t at,
                      std::uint64_t length) noexcept {
    const auto type_and_data =
        file.subspan(static_cast<std::size_t>(at) + 4, static_cast<std::size_t>(4 + length));
    const std::uint32_t computed = compression::crc32(type_and_data);
    const std::uint32_t stored = png_be32(file, static_cast<std::size_t>(at + 8 + length));
    return computed == stored;
}

} // namespace

std::expected<png_frame, png_refusal> png_frame_chunk(std::span<const std::byte> file,
                                                      std::uint64_t at, bool verify_checksums,
                                                      std::uint64_t &work) noexcept {
    const auto length = framed_length(file, at);
    if (!length) {
        return std::unexpected(length.error());
    }
    const auto type = framed_type(file, at);
    if (!type) {
        return std::unexpected(type.error());
    }
    png_frame frame;
    frame.offset = at;
    frame.type = *type;
    frame.data = file.subspan(static_cast<std::size_t>(at + 8), static_cast<std::size_t>(*length));
    frame.crc_ok = !verify_checksums || checksum_matches(file, at, *length);
    frame.next = at + k_chunk_overhead + *length;
    work += k_chunk_overhead + *length;
    return frame;
}

} // namespace glintfx::image::detail
