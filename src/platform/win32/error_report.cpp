// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include "platform/error_report.hpp"

#include <array>
#include <cstddef>
#include <string_view>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

// Windows backend of the error report (plan "caixa de erro A", DC-1, DC-2, DC-4 and DC-5).
//
// DC-1, the stderr write: the handle is read again at every write (so SetStdHandle by the program
// is honoured). A console takes the line as UTF-16 through WriteConsoleW, with invalid UTF-8 turned
// into U+FFFD; any other valid handle (file, pipe, the NUL device) takes the raw bytes through
// WriteFile. The NUL device is a character device too, so the file type alone is not enough: the
// console mode query decides it.
//
// DC-2, the attach: only when the stderr handle is invalid AND the process has no console, the line
// goes to the parent's console through CONOUT$, and the console is given back at once. The handle
// is never replaced, so no SetStdHandle and no freopen.

namespace glintfx::platform {
namespace {

// Longest line converted on the stack. The failure line is bounded well below this (512 bytes), so
// a longer text falls back to the raw bytes instead of allocating.
constexpr std::size_t k_max_wide_units = 1024;

bool is_valid_handle(HANDLE handle) noexcept {
    return handle != nullptr && handle != INVALID_HANDLE_VALUE;
}

handle_kind kind_of(HANDLE handle) noexcept {
    switch (GetFileType(handle)) {
    case FILE_TYPE_CHAR:
        return handle_kind::character;
    case FILE_TYPE_DISK:
        return handle_kind::disk;
    case FILE_TYPE_PIPE:
        return handle_kind::pipe;
    default:
        return handle_kind::unknown;
    }
}

// The console mode query: true only for a handle that really is a console.
bool console_mode_ok(HANDLE handle) noexcept {
    DWORD mode = 0;
    return GetConsoleMode(handle, &mode) != 0;
}

// Writes `text` to `handle`: UTF-16 through WriteConsoleW when it is a console, the raw bytes
// through WriteFile otherwise. A failed write has no other channel to report on.
void write_to_handle(HANDLE handle, std::string_view text, bool to_console) noexcept {
    if (to_console) {
        std::array<wchar_t, k_max_wide_units> wide{};
        // Without MB_ERR_INVALID_CHARS the system replaces each invalid UTF-8 sequence with U+FFFD.
        const int units =
            MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), wide.data(),
                                static_cast<int>(wide.size()));
        if (units > 0) {
            DWORD written = 0;
            static_cast<void>(
                WriteConsoleW(handle, wide.data(), static_cast<DWORD>(units), &written, nullptr));
            return;
        }
    }
    DWORD written = 0;
    static_cast<void>(
        WriteFile(handle, text.data(), static_cast<DWORD>(text.size()), &written, nullptr));
}

// DC-2: a process with no console and no stderr gets the line through the parent's console. The
// console is attached only for this write and given back before returning.
void write_through_parent_console(std::string_view text) noexcept {
    if (AttachConsole(ATTACH_PARENT_PROCESS) == 0) {
        return;
    }
    HANDLE out = CreateFileW(L"CONOUT$", GENERIC_WRITE, FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0,
                             nullptr);
    if (is_valid_handle(out)) {
        write_to_handle(out, text, true);
        static_cast<void>(CloseHandle(out));
    }
    static_cast<void>(FreeConsole());
}

// The window station is visible when it carries WSF_VISIBLE. A station that cannot be queried
// counts as not visible: no box is then asked for, and nothing waits on a dialog nobody can see.
bool desktop_is_visible() noexcept {
    HWINSTA station = GetProcessWindowStation();
    if (station == nullptr) {
        return false;
    }
    USEROBJECTFLAGS flags{};
    DWORD needed = 0;
    if (GetUserObjectInformationW(station, UOI_FLAGS, &flags, sizeof(flags), &needed) == 0) {
        return false;
    }
    return (flags.dwFlags & WSF_VISIBLE) != 0;
}

} // namespace

void write_error_text(std::string_view text) noexcept {
    HANDLE stderr_handle = GetStdHandle(STD_ERROR_HANDLE);
    if (is_valid_handle(stderr_handle)) {
        write_to_handle(stderr_handle, text, console_mode_ok(stderr_handle));
        return;
    }
    // An invalid stderr with no console at all: the parent's console is the only place to say it.
    if (GetConsoleCP() == 0) {
        write_through_parent_console(text);
    }
}

error_report_facts read_error_report_facts() noexcept {
    HANDLE stderr_handle = GetStdHandle(STD_ERROR_HANDLE);
    const bool valid = is_valid_handle(stderr_handle);
    const bool mode_ok = valid && console_mode_ok(stderr_handle);
    const handle_kind kind = valid ? kind_of(stderr_handle) : handle_kind::unknown;

    // GetConsoleProcessList reports the number of attached processes even when the buffer is too
    // small for them, so one slot is enough to tell alone from shared.
    DWORD first_pid = 0;
    const DWORD processes = GetConsoleProcessList(&first_pid, 1);
    const bool code_page_set = GetConsoleCP() != 0;

    return error_report_facts{console_from_process_count(processes, code_page_set),
                              stderr_from_handle(valid, kind, mode_ok), desktop_is_visible()};
}

// The message box is the next fatia (OS-B, DC-3). Until it lands, this function does nothing, and
// the Windows run only writes the line and exits.
void show_error_dialog(std::string_view) noexcept {}

} // namespace glintfx::platform
