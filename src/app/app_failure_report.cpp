// SPDX-License-Identifier: AGPL-3.0-or-later

#include "app/app_failure_report.hpp"

#include <cstddef>
#include <string_view>

#include <glintfx/core/err_code.hpp>

namespace glintfx::app {
namespace {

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

// Appends " (detail)". When the whole does not fit, keeps as much of the detail as fits in front of
// "...)", so the reader sees that the line was cut. When there is no room even for the marker, the
// detail is left out and the line is the step and the code alone.
void append_detail(failure_report &out, std::string_view detail) noexcept {
    const std::size_t whole = k_open.size() + detail.size() + k_close.size();
    if (whole <= room_of(out)) {
        append_clipped(out, k_open);
        append_clipped(out, detail);
        append_clipped(out, k_close);
        return;
    }
    if (room_of(out) < k_open.size() + k_cut.size()) {
        return;
    }
    append_clipped(out, k_open);
    append_clipped(out, detail.substr(0, room_of(out) - k_cut.size()));
    append_clipped(out, k_cut);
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
