// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "glintfx/image/png_decode.hpp"
#include "harness/png_decode_fixture.hpp"

// png_decode_kit.hpp - the decode test kit (IMG-PNG, ordem 2.2 and 3.2): the generated records of
// tests/fixtures/png_decode/, and the helpers every decode test uses to read them through the
// public calls. The expected values come from the record (written by the generator from the zlib
// oracle and the source samples), never from the library. The ficha table is the one of the errata
// (N4, sec. 4).

namespace glintfx::test_support {

// Every record of the kit, in the generator's order (343 of them).
std::span<const png_decode_fixture *const> decode_kit_all() noexcept;

// The record called `name`, or nullptr when there is none.
const png_decode_fixture *decode_kit_find(std::string_view name) noexcept;

// The file of a record as bytes.
std::span<const std::byte> kit_file(const png_decode_fixture &record) noexcept;

// The read options a record asks for ("default" limits, or the widest, "max_2_31_1").
glintfx::image::gltfx_png_read_options kit_options(const png_decode_fixture &record) noexcept;

// FNV-1a 64-bit (D-WP1-0081): the digest the record carries for its rgba8 output.
std::uint64_t fnv1a64(std::span<const std::byte> bytes) noexcept;

// The public ficha of an internal inflate rule (errata N4, section 4); empty when there is none.
std::string_view expected_ficha_of_rule(std::string_view rule) noexcept;

// Whether the decode must report the Adler-32 as checked for this record: the option is on, the
// zlib stream ends (its verdict starts with ok), and the record is not one whose stream goes on
// past the last row (group P-30, which stops there and never reads the checksum).
bool kit_checksum_expected(const png_decode_fixture &record) noexcept;

// Decodes `file` into rgba8 with a buffer sized by gltfx_png_decode_sizes(), rows of exactly the
// minimum length. On success `pixels` holds the image; on refusal `pixels` is left empty.
glintfx::gltfx_rslt<glintfx::image::gltfx_png_decoded>
kit_decode(std::span<const std::byte> file, const glintfx::image::gltfx_png_read_options &options,
           std::vector<std::byte> &pixels) noexcept;

// Reads one record through the public calls and compares every answer with the record: the refusal
// and its byte offset, and for a success the rgba8 digest and the label. Returns "" when all match,
// else one line naming the mismatch.
std::string kit_check_record(const png_decode_fixture &record);

} // namespace glintfx::test_support
