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

// The detail is the path when there is one, otherwise the rejected value.
std::string_view detail_of(const gltfx_err &err) noexcept {
    const std::string_view path = err.path();
    return path.empty() ? err.rejected_value() : path;
}

// Writes " (" at the start of space and the escaped detail after it, keeping `reserve` bytes free
// at the end. Returns how the escape finished; the bytes it wrote stay where they are.
printable_escape_result write_open_and_detail(std::span<char> space, std::string_view detail,
                                              std::size_t reserve) noexcept {
    for (std::size_t i = 0; i < k_open.size(); ++i) {
        space[i] = k_open[i];
    }
    const std::span<char> body =
        space.subspan(k_open.size(), space.size() - k_open.size() - reserve);
    return printable_escape(detail, body);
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
void append_detail(failure_report &out, std::string_view detail) noexcept {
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

    const std::string_view detail = detail_of(err);
    if (!detail.empty()) {
        append_detail(report, detail);
    }
    return report;
}

} // namespace glintfx::app
