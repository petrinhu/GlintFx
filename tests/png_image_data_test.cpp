// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "harness/check.hpp"
#include "harness/png_decode_kit.hpp"
#include "harness/test_registry.hpp"

// png_image_data_test.cpp - IMG-PNG, the image data: the refusals of the zlib stream and of the
// rows, each at the first IDAT, the ignored trailing bytes, and the checksum read only when asked
// and when the stream ends with the last row. Every record is decoded through the public calls and
// compared with its kit record (refusal, byte offset, digest). The checksum expectation comes from
// the record's zlib verdict, which an independent zlib decoder gave when the generator wrote the
// kit.

namespace {

using glintfx::test_support::decode_kit_all;
using glintfx::test_support::kit_check_record;
using glintfx::test_support::kit_decode;
using glintfx::test_support::kit_file;
using glintfx::test_support::kit_options;

// Checks every record whose refusal starts with `prefix`; returns how many there were.
std::size_t check_group(std::string_view prefix) {
    std::size_t checked = 0;
    for (const auto *record : decode_kit_all()) {
        if (std::string_view(record->refusal).substr(0, prefix.size()) != prefix) {
            continue;
        }
        const std::string mismatch = kit_check_record(*record);
        GLINTFX_CHECK(mismatch.empty());
        ++checked;
    }
    return checked;
}

} // namespace

// P-13: the image data checksum is read only when asked. A record with verify_checksums false never
// reports it, and one that asks for it reports it only when its stream ends with the last row.
GLINTFX_TEST(image_data_checksum_only_when_asked) {
    std::size_t asked_and_read = 0;
    for (const auto *record : decode_kit_all()) {
        if (record->refusal != "ok" || record->options != "default") {
            continue;
        }
        std::vector<std::byte> pixels;
        const auto decoded = kit_decode(kit_file(*record), kit_options(*record), pixels);
        GLINTFX_CHECK(decoded.has_value());
        if (!record->verify_checksums) {
            GLINTFX_CHECK(!decoded.value().zlib_checksum_checked);
            continue;
        }
        const bool expected = glintfx::test_support::kit_checksum_expected(*record);
        GLINTFX_CHECK(decoded.value().zlib_checksum_checked == expected);
        asked_and_read += expected ? 1U : 0U;
    }
    GLINTFX_CHECK(asked_and_read > 0);
}

// P-27: the checksum flag is set in each case the text names: read and matched, or not checked.
GLINTFX_TEST(checksum_checked_flag_in_each_case) {
    std::size_t cases = 0;
    for (const auto *record : decode_kit_all()) {
        if (record->refusal != "ok" || record->options != "default" || !record->verify_checksums) {
            continue;
        }
        std::vector<std::byte> pixels;
        const auto decoded = kit_decode(kit_file(*record), kit_options(*record), pixels);
        GLINTFX_CHECK(decoded.has_value());
        GLINTFX_CHECK(decoded.value().zlib_checksum_checked ==
                      glintfx::test_support::kit_checksum_expected(*record));
        ++cases;
    }
    GLINTFX_CHECK(cases > 0);
}

// P-28: bytes after the end of the zlib stream, in the last IDAT, are ignored; their checksums
// still hold. P-29: IDAT chunks after the stream ends are ignored, and checked as the walk checks
// them. P-30: a stream that goes on after the last row stops at the last row and says so (no
// checksum).
GLINTFX_TEST(trailing_bytes_in_last_idat_ignored) {
    std::size_t trailing = 0;
    for (const auto *record : decode_kit_all()) {
        if (record->zlib_verdict.substr(0, 2) != "ok" || record->zlib_verdict == "ok") {
            continue;
        }
        GLINTFX_CHECK(kit_check_record(*record).empty());
        ++trailing;
    }
    GLINTFX_CHECK(trailing > 0);
}

// Every accepted file, with or without IDAT chunks after its stream, decodes to its record's digest
// and refusal (the walk checks each of those chunks; the decode never reads past the stream's end).
GLINTFX_TEST(idat_chunks_after_stream_end_ignored_and_checked) {
    GLINTFX_CHECK(check_group("ok") > 0);
}

GLINTFX_TEST(stream_going_on_after_last_row_stops_there) {
    std::size_t going_on = 0;
    for (const auto *record : decode_kit_all()) {
        if (record->group != "P-30") {
            continue;
        }
        GLINTFX_CHECK(kit_check_record(*record).empty());
        std::vector<std::byte> pixels;
        const auto decoded = kit_decode(kit_file(*record), kit_options(*record), pixels);
        GLINTFX_CHECK(decoded.has_value());
        GLINTFX_CHECK(!decoded.value().zlib_checksum_checked);
        ++going_on;
    }
    GLINTFX_CHECK(going_on > 0);
}

// P-33: each image-data refusal by name, at the first IDAT (the record's byte offset).
GLINTFX_TEST(each_image_data_refusal_by_name_at_first_idat) {
    GLINTFX_CHECK(check_group("internal:") > 0);
}

// P-34: every filter type byte of a row: 0 to 4 decode, a larger one is refused as filter_type.
GLINTFX_TEST(every_filter_type_byte_value) {
    GLINTFX_CHECK(check_group("parse_failure:filter_type") > 0);
}

// P-35: a palette index at and past the entries of the palette: the last valid one decodes, the
// next refused.
GLINTFX_TEST(palette_index_at_and_past_entries_refused) {
    GLINTFX_CHECK(check_group("parse_failure:palette_index") > 0);
}
