// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/win32/command_line_argv.hpp"

#include "platform/system_arguments.hpp"

#if defined(_WIN32)

#include <cstddef>
#include <cwchar>
#include <string_view>

#include <windows.h>

#include <glintfx/core/err.hpp>

#include "core/argument_list.hpp"
#include "core/utf16_to_utf8.hpp"

namespace glintfx::platform {

namespace {

// Frees the system's argument block when the scope ends, on every path.
class local_argv_block {
  public:
    explicit local_argv_block(LPWSTR *block) noexcept : m_block(block) {}
    local_argv_block(const local_argv_block &) = delete;
    local_argv_block &operator=(const local_argv_block &) = delete;
    ~local_argv_block() { ::LocalFree(static_cast<void *>(m_block)); }

  private:
    LPWSTR *m_block;
};

// Reads argument number index of the system block. wchar_t is 16 bits on Windows, the same width
// as char16_t, so the reinterpretation only changes the type name, not the code units.
std::u16string_view system_argument_at(const void *context, std::size_t index) noexcept {
    const auto *block = static_cast<LPWSTR const *>(context);
    // Element 0 is the program path; the list starts at element 1, so the index is shifted by one.
    const wchar_t *text = block[index + 1];
    return std::u16string_view(reinterpret_cast<const char16_t *>(text), std::wcslen(text));
}

} // namespace

gltfx_rslt<core::argument_list> command_line_argv_from_block(wchar_t **wide, int count) noexcept {
    // A refused system call is a refusal, never an empty list (GL-22, family of platform_failure).
    // The guard is built only after this check: there is no block to free on that path.
    if (wide == nullptr) {
        return gltfx_rslt<core::argument_list>::err(gltfx_err(gltfx_err_code::platform_failure));
    }
    const local_argv_block guard(wide);
    // count includes the program path at element 0, which the list never carries.
    const std::size_t typed = count > 0 ? static_cast<std::size_t>(count - 1) : 0;
    const core::utf16_argument_source source{static_cast<const void *>(wide), &system_argument_at};
    return core::argument_list_from_utf16(typed, source);
}

gltfx_rslt<core::argument_list> command_line_argv_utf8() noexcept {
    // Two statements on purpose: the argument order of one call is unspecified, so `count` must
    // be read only after CommandLineToArgvW has written it.
    int count = 0;
    wchar_t **const wide = ::CommandLineToArgvW(::GetCommandLineW(), &count);
    return command_line_argv_from_block(wide, count);
}

// The Windows definition of system_arguments(): the same system command line, as UTF-8. The Linux
// definition reads /proc/self/cmdline instead (platform/wayland/system_arguments.cpp).
gltfx_rslt<core::argument_list> system_arguments() noexcept { return command_line_argv_utf8(); }

} // namespace glintfx::platform

#endif // defined(_WIN32)
