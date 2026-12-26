// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include "app/app_failure_report.hpp"

#include <cstddef>
#include <span>
#include <string_view>

#include <glintfx/core/err_code.hpp>

#include "core/printable_escape.hpp"

namespace glintfx::app {
namespace {

using core::printable_escape;
using core::printable_escape_result;

constexpr std::string_view k_open = " (";
constexpr std::string_view k_close = ")";
constexpr std::string_view k_cut = "...)";

std::size_t room_of(const failure_report &out) noexcept {
    return failure_report::capacity - out.size;
}

// Appends `text` at the end of the line, cut where the fixed buffer ends.
void append_clipped(failure_report &out, std::string_view text) noexcept {
    const std::size_t count = text.size() < room_of(out) ? text.size() : room_of(out);
    for (std::size_t i = 0; i < count; ++i) {
        out.buffer[out.size + i] = text[i];
    }
    out.size += count;
}

// The detail: the path when there is one, otherwise the rejected value. The path is already
// neutralised (gltfx_err::with_path writes it through the escape rule), so it is copied by whole
// units and never escaped twice; a rejected value is raw text and goes through the rule.
struct detail_text {
    std::string_view text;
    bool neutral = false;
    [[nodiscard]] bool empty() const noexcept { return text.empty(); }
};

detail_text detail_of(const gltfx_err &err) noexcept {
    const std::string_view path = err.path();
    if (!path.empty()) {
        return {path, true};
    }
    return {err.rejected_value(), false};
}

// Length of the unit that starts at text[at] in neutralised text: a \n, \r or \t (2 bytes), a \xHH
// with lowercase hex (4 bytes), or one well-formed UTF-8 character (its lead byte gives the
// length). Neutralised text is well-formed UTF-8, so the lead byte is enough.
std::size_t neutral_unit_length(std::string_view text, std::size_t at) noexcept {
    const auto lead = static_cast<unsigned char>(text[at]);
    if (lead == '\\' && at + 1 < text.size()) {
        const char next = text[at + 1];
        if (next == 'n' || next == 'r' || next == 't') {
            return 2;
        }
        const auto is_lower_hex = [](char c) noexcept {
            return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        };
        if (next == 'x' && at + 3 < text.size() && is_lower_hex(text[at + 2]) &&
            is_lower_hex(text[at + 3])) {
            return 4;
        }
        return 1;
    }
    std::size_t length = 1;
    if (lead >= 0xC0 && lead <= 0xDF) {
        length = 2;
    } else if (lead >= 0xE0 && lead <= 0xEF) {
        length = 3;
    } else if (lead >= 0xF0 && lead <= 0xF7) {
        length = 4;
    }
    return length < text.size() - at ? length : text.size() - at;
}

// Copies neutralised text into out, whole units only: a unit that does not fit is left out, as the
// escape rule leaves out a unit. Returns the bytes written and whether the whole text went in.
printable_escape_result copy_neutral(std::span<char> out, std::string_view text) noexcept {
    std::size_t at = 0;
    std::size_t written = 0;
    while (at < text.size()) {
        const std::size_t length = neutral_unit_length(text, at);
        if (out.size() - written < length) {
            break;
        }
        for (std::size_t k = 0; k < length; ++k) {
            out[written + k] = text[at + k];
        }
        written += length;
        at += length;
    }
    return {written, at == text.size()};
}

// Writes " (" at the start of space and the detail after it, keeping `reserve` bytes free at the
// end. Returns how the write finished; the bytes it wrote stay where they are.
printable_escape_result write_open_and_detail(std::span<char> space, const detail_text &detail,
                                              std::size_t reserve) noexcept {
    for (std::size_t i = 0; i < k_open.size(); ++i) {
        space[i] = k_open[i];
    }
    const std::span<char> body =
        space.subspan(k_open.size(), space.size() - k_open.size() - reserve);
    return detail.neutral ? copy_neutral(body, detail.text) : printable_escape(detail.text, body);
}

void write_at(std::span<char> space, std::size_t at, std::string_view text) noexcept {
    for (std::size_t i = 0; i < text.size(); ++i) {
        space[at + i] = text[i];
    }
}

// Appends " (detail)". The detail is written by the printable escape rule, and its output budget is
// the room left in the buffer. When the whole does not fit, the line ends with "...)" after the
// longest prefix of whole units that fits, so the reader sees that the line was cut. When there is
// no room even for " (" and the marker, the detail is left out and the line is the step and the
// code alone.
void append_detail(failure_report &out, const detail_text &detail) noexcept {
    const std::size_t room = room_of(out);
    const std::span<char> space(out.buffer.data() + out.size, room);

    if (room >= k_open.size() + k_close.size()) {
        const printable_escape_result whole = write_open_and_detail(space, detail, k_close.size());
        if (whole.consumed) {
            const std::size_t end = k_open.size() + whole.written;
            write_at(space, end, k_close);
            out.size += end + k_close.size();
            return;
        }
    }

    if (room < k_open.size() + k_cut.size()) {
        return;
    }
    const printable_escape_result cut = write_open_and_detail(space, detail, k_cut.size());
    const std::size_t end = k_open.size() + cut.written;
    write_at(space, end, k_cut);
    out.size += end + k_cut.size();
}

} // namespace

failure_report report_failure(std::string_view step, const gltfx_err &err) noexcept {
    failure_report report;
    report.exit_code = 1;
    append_clipped(report, "glintfx: ");
    append_clipped(report, step);
    append_clipped(report, " failed: ");
    append_clipped(report, gltfx_err_code_name(err.code()));

    const detail_text detail = detail_of(err);
    if (!detail.empty()) {
        append_detail(report, detail);
    }
    return report;
}

} // namespace glintfx::app
