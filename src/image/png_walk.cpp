// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_walk.hpp"

#include <cstdint>
#include <expected>
#include <optional>

#include "image/png_chunk_type.hpp"
#include "image/png_format.hpp"
#include "image/png_frame.hpp"
#include "image/png_order.hpp"
#include "image/png_remember_chunk.hpp"
#include "image/png_walk_apply.hpp"

namespace glintfx::image::detail {
namespace {

// The signature is the first eight bytes, PNG 3 section 5.2. A file shorter than that is refused
// the same.
std::optional<png_refusal> check_signature(std::span<const std::byte> file) noexcept {
    if (file.size() < k_png_signature.size()) {
        return png_refusal{png_refusal_code::parse_failure, "signature", 0};
    }
    for (std::size_t index = 0; index < k_png_signature.size(); ++index) {
        if (std::to_integer<std::uint8_t>(file[index]) != k_png_signature[index]) {
            return png_refusal{png_refusal_code::parse_failure, "signature", 0};
        }
    }
    return std::nullopt;
}

// A critical chunk with a wrong checksum refuses (while verify_checksums is on, which is what
// crc_ok already says). An unknown critical chunk refuses by name (PNG 3 section 13.1).
std::optional<png_refusal> check_critical(const png_frame &frame) noexcept {
    if (!png_type_is_critical(frame.type)) {
        return std::nullopt;
    }
    if (!frame.crc_ok) {
        return png_refusal{png_refusal_code::parse_failure, "chunk_crc", frame.offset};
    }
    if (!png_type_is_known_critical(frame.type)) {
        return png_refusal{png_refusal_code::unsupported, "critical_chunk", frame.offset};
    }
    return std::nullopt;
}

// Reads the chunk at `at`, applies every rule to it, and returns where the next one starts.
std::expected<std::uint64_t, png_refusal> walk_one(std::span<const std::byte> file,
                                                   std::uint64_t at,
                                                   const png_walk_options &options,
                                                   png_walk_state &state) noexcept {
    const auto frame = png_frame_chunk(file, at, options.verify_checksums, state.work);
    if (!frame) {
        return std::unexpected(frame.error());
    }
    if (auto refusal = check_critical(*frame)) {
        return std::unexpected(*refusal);
    }
    if (auto refusal = png_check_order(state, frame->type, frame->offset)) {
        return std::unexpected(*refusal);
    }
    if (auto refusal = png_apply_chunk(*frame, options, state)) {
        return std::unexpected(*refusal);
    }
    png_record_chunk(state, frame->type);
    png_remember_chunk(*frame, state);
    return frame->next;
}

} // namespace

std::expected<void, png_refusal> png_walk_file(std::span<const std::byte> file,
                                               const png_walk_options &options,
                                               png_walk_state &state) noexcept {
    if (auto refusal = check_signature(file)) {
        return std::unexpected(*refusal);
    }
    std::uint64_t at = k_png_signature.size();
    while (!state.iend_seen) {
        // D-WP1-0174 (leader, 04/12): a file that ends with no IEND is "iend_missing" at its size,
        // even when the file is only the signature.
        if (at == file.size()) {
            return std::unexpected(
                png_refusal{png_refusal_code::parse_failure, "iend_missing", at});
        }
        const auto next = walk_one(file, at, options, state);
        if (!next) {
            return std::unexpected(next.error());
        }
        at = *next;
    }
    return {};
}

} // namespace glintfx::image::detail
