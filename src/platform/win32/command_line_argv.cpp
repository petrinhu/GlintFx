// SPDX-License-Identifier: AGPL-3.0-or-later
#include "platform/win32/command_line_argv.hpp"

#if defined(_WIN32)

#include <cstddef>
#include <string_view>
#include <utility>

#include <windows.h>

#include "core/utf16_to_utf8.hpp"

namespace glintfx::platform {

namespace {

// Converts the first `count` system arguments to UTF-8, or nullopt if any one is not UTF-16.
[[nodiscard]] std::optional<std::vector<std::string>> convert_all(LPWSTR *wide, int count) {
    std::vector<std::string> out;
    out.reserve(static_cast<std::size_t>(count));
    for (int index = 0; index < count; ++index) {
        // wchar_t is 16 bits on Windows, the same width as char16_t, so the reinterpretation
        // only changes the type name, not the code units.
        const std::u16string_view unit_text(reinterpret_cast<const char16_t *>(wide[index]));
        std::optional<std::string> utf8 = core::utf8_from_utf16(unit_text);
        if (!utf8) {
            return std::nullopt;
        }
        out.push_back(std::move(*utf8));
    }
    return out;
}

} // namespace

std::optional<std::vector<std::string>> command_line_argv_utf8() {
    int count = 0;
    LPWSTR *wide = ::CommandLineToArgvW(::GetCommandLineW(), &count);
    if (wide == nullptr) {
        return std::nullopt;
    }
    std::optional<std::vector<std::string>> out = convert_all(wide, count);
    ::LocalFree(wide);
    return out;
}

} // namespace glintfx::platform

#endif // defined(_WIN32)
