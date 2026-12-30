// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <glintfx/core/text/utf8.hpp>

#include <cstddef>
#include <string_view>

namespace glintfx {

namespace {

// Outcome of reading one sequence that starts at a lead byte.
enum class scan_outcome : unsigned char { complete, invalid, truncated };

struct scan_step {
    scan_outcome outcome;
    std::size_t length; // bytes of the sequence; meaningful only when complete
};

// What a lead byte allows: how many bytes the sequence has, and the range of the SECOND byte.
// Every later continuation byte is 0x80 to 0xBF. This is Unicode Table 3-7, which is what makes
// "E0 80", "ED A0" and "F4 90" refusals at the second byte, not after decoding.
struct sequence_rule {
    std::size_t length;
    unsigned char second_lo;
    unsigned char second_hi;
};

constexpr unsigned char k_continuation_lo = 0x80;
constexpr unsigned char k_continuation_hi = 0xBF;

// Returns false for a lead byte that never starts a sequence: 80 to C1 and F5 to FF.
bool rule_for_lead(unsigned char lead, sequence_rule &rule) noexcept {
    if (lead < 0x80) {
        rule = {1, 0, 0};
        return true;
    }
    if (lead >= 0xC2 && lead <= 0xDF) {
        rule = {2, k_continuation_lo, k_continuation_hi};
        return true;
    }
    if (lead >= 0xE0 && lead <= 0xEF) {
        rule = {3, k_continuation_lo, k_continuation_hi};
        if (lead == 0xE0) {
            rule.second_lo = 0xA0; // refuses the overlong forms below U+0800
        } else if (lead == 0xED) {
            rule.second_hi = 0x9F; // refuses the UTF-16 surrogates U+D800 to U+DFFF
        }
        return true;
    }
    if (lead >= 0xF0 && lead <= 0xF4) {
        rule = {4, k_continuation_lo, k_continuation_hi};
        if (lead == 0xF0) {
            rule.second_lo = 0x90; // refuses the overlong forms below U+10000
        } else if (lead == 0xF4) {
            rule.second_hi = 0x8F; // refuses everything past U+10FFFF
        }
        return true;
    }
    return false;
}

// Reads the sequence that starts at pos, checking each byte in order. A refusal carries no byte
// position: the caller reports the position where the refused sequence starts.
scan_step scan_sequence(std::string_view text, std::size_t pos) noexcept {
    sequence_rule rule{};
    if (!rule_for_lead(static_cast<unsigned char>(text[pos]), rule)) {
        return {scan_outcome::invalid, 0};
    }
    for (std::size_t offset = 1; offset < rule.length; ++offset) {
        if (pos + offset >= text.size()) {
            return {scan_outcome::truncated, 0};
        }
        const auto byte = static_cast<unsigned char>(text[pos + offset]);
        const unsigned char lo = offset == 1 ? rule.second_lo : k_continuation_lo;
        const unsigned char hi = offset == 1 ? rule.second_hi : k_continuation_hi;
        if (byte < lo || byte > hi) {
            return {scan_outcome::invalid, 0};
        }
    }
    return {scan_outcome::complete, rule.length};
}

} // namespace

gltfx_utf8_check gltfx_utf8_validate(std::string_view text) noexcept {
    std::size_t pos = 0;
    while (pos < text.size()) {
        const scan_step step = scan_sequence(text, pos);
        if (step.outcome != scan_outcome::complete) {
            return {pos, step.outcome == scan_outcome::truncated};
        }
        pos += step.length;
    }
    return {text.size(), false};
}

bool gltfx_utf8_is_valid(std::string_view text) noexcept {
    return gltfx_utf8_validate(text).valid_up_to == text.size();
}

} // namespace glintfx
