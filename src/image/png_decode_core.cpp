// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_decode_core.hpp"

#include <limits>
#include <optional>

#include "image/png_colour_decide.hpp"
#include "image/png_decode_rows.hpp"
#include "image/png_scratch.hpp"
#include "image/png_walk.hpp"

namespace glintfx::image::detail {

namespace {

// png_colour_decide.cpp: the interpretation that means linear light.
constexpr std::uint8_t k_linear_interpretation = 2;

// The byte offset of the IHDR chunk, the one place an interlace refusal points to.
constexpr std::uint64_t k_ihdr_offset = 8;

std::optional<png_refusal> refuse_argument(const char *token) noexcept {
    return png_refusal{png_refusal_code::invalid_argument, token, 0};
}

// Unknown and unspecified forms are refused by name; this version only writes rgba8.
std::optional<png_refusal> check_form(std::uint8_t output_format) noexcept {
    if (output_format != k_form_rgba8) {
        return refuse_argument("output_format");
    }
    return std::nullopt;
}

std::optional<png_refusal> check_interlace(const png_header &header) noexcept {
    if (header.interlace != 0) {
        return png_refusal{png_refusal_code::unsupported, "interlace_method", k_ihdr_offset};
    }
    return std::nullopt;
}

// The geometry of the header, or limit_exceeded "pixels" when a count does not fit size_t.
std::expected<png_decode_geometry, png_refusal>
geometry_of_or_refusal(const png_header &header) noexcept {
    const auto geometry = png_geometry_of(header, std::numeric_limits<std::size_t>::max());
    if (!geometry) {
        return std::unexpected(png_refusal{png_refusal_code::limit_exceeded, "pixels", 0});
    }
    return *geometry;
}

// The walk of the file, once. Its refusal wins over every argument refusal.
std::expected<png_walk_state, png_refusal> walk_once(std::span<const std::byte> file,
                                                     const png_walk_options &options) noexcept {
    png_walk_state state{};
    const auto walked = png_walk_file(file, options, state);
    if (!walked) {
        return std::unexpected(walked.error());
    }
    return state;
}

// The checks that come before the destination: form, interlace, and the size of the image.
std::expected<png_decode_geometry, png_refusal>
image_checked(std::uint8_t output_format, const png_walk_state &state) noexcept {
    if (auto refusal = check_form(output_format)) {
        return std::unexpected(*refusal);
    }
    if (auto refusal = check_interlace(state.header)) {
        return std::unexpected(*refusal);
    }
    return geometry_of_or_refusal(state.header);
}

std::expected<png_decode_outcome, png_refusal>
run_rows(const png_decode_request &request, const png_walk_state &state,
         const png_decode_geometry &geometry) noexcept {
    const auto places = png_place_scratch(request.destination.scratch, geometry.raw_row_bytes);
    if (!places) {
        // Built directly: the refusal of a scratch that does not fit is always present, and no
        // optional is unwrapped here, so no exception can leave this noexcept function.
        return std::unexpected(png_refusal{png_refusal_code::invalid_argument, "scratch", 0});
    }
    const png_row_source source{request.file, &state, geometry, request.walk.verify_checksums};
    const auto rows = png_decode_rows(source, request.destination.pixels,
                                      request.destination.bytes_per_row, *places);
    if (!rows) {
        return std::unexpected(rows.error());
    }
    png_decode_outcome outcome{};
    outcome.geometry = geometry;
    outcome.linear_label =
        png_decide_colour(state.collected.colour).interpretation == k_linear_interpretation;
    outcome.checksum_checked = rows->checksum_checked;
    outcome.work = rows->work;
    return outcome;
}

} // namespace

std::expected<png_decode_geometry, png_refusal>
png_sizes_of_file(std::span<const std::byte> file, std::uint8_t output_format,
                  const png_walk_options &options) noexcept {
    const auto state = walk_once(file, options);
    if (!state) {
        return std::unexpected(state.error());
    }
    return image_checked(output_format, *state);
}

std::expected<png_decode_outcome, png_refusal>
png_decode_file(const png_decode_request &request) noexcept {
    const auto state = walk_once(request.file, request.walk);
    if (!state) {
        return std::unexpected(state.error());
    }
    const auto geometry = image_checked(request.destination.output_format, *state);
    if (!geometry) {
        return std::unexpected(geometry.error());
    }
    if (auto refusal = png_check_destination(request.destination, request.file, *geometry)) {
        return std::unexpected(*refusal);
    }
    return run_rows(request, *state, *geometry);
}

} // namespace glintfx::image::detail
