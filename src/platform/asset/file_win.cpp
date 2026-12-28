// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// file_win.cpp - ASSET-FILE-TETO: the Win32 layer of gltfx_load_file_bytes, compiled only on
// Windows and linked into the library. It is the one place windows.h is included for the file
// reader, so no consumer receives windows.h through include/glintfx/platform/asset/file.hpp
// (leader's decision of 23/12/2026, GL-19: the OS boundary lives in the library's own platform
// layer).
//
// Each function is the Win32 half of a declaration in file.hpp, and reports through an
// out-parameter (os_code) instead of errno: errno is set by the consumer's header code, never
// across the library boundary, where it could belong to another C runtime. None of these throws.
// win_open_read is the only one that allocates, and only from the process heap (HeapAlloc, never
// operator new), so an exhausted heap is an os_code and never an exception.
//
// Long paths (FILE-UTF8, TODO.md): CreateFileW refuses a path longer than MAX_PATH unless it
// carries the extended-length prefix. win_open_read therefore resolves a path with GetFullPathNameW
// and then opens it in prefixed form, but only in these two cases:
//   - an absolute drive path (X:\...) becomes \\?\X:\...
//   - a UNC share (\\host\share\...) becomes \\?\UNC\host\share\...
// Every other path is opened exactly as the caller gave it, and so is:
//   - a path already in the verbatim form: the exact backslash prefix \\?\ followed by a drive
//     X:\ or by UNC\ (any letter case, the separator after UNC included). The prefix means "do not
//     normalise", so the text is opened as it is;
//   - a path whose last component names a legacy device (CON, NUL, COM1...), which must not gain a
//     prefix: a prefixed device name would reach the device through another spelling.
// The other \\?\ spellings (the device namespace, a physical drive, \\?\GLOBALROOT) are not
// normalised here; they are refused by check_path_encoding in file.hpp before this file runs. The
// device refusal of win_fd_is_regular still applies after the open.

#include <cstddef>
#include <cwchar>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <glintfx/platform/asset/file.hpp>

namespace glintfx::asset::detail {

namespace {

// The ceiling of a path on Windows, with the prefix, in UTF-16 units (the terminating NUL is not
// counted). Above it the call is refused before CreateFileW runs.
constexpr std::size_t k_windows_path_units = 32767;
// The number of GetFullPathNameW calls allowed while the current directory keeps changing under
// the process. Each attempt grows the buffer to the length the last one reported.
constexpr int k_resolve_attempts = 4;
// The prefix of a drive path, and of a UNC share (the host and share follow).
constexpr wchar_t k_verbatim_drive[] = L"\\\\?\\";
constexpr wchar_t k_verbatim_unc[] = L"\\\\?\\UNC\\";
constexpr std::size_t k_verbatim_drive_units = 4;
constexpr std::size_t k_verbatim_unc_units = 8;

// A block from the process heap, freed on every exit path. No constructor throws; a failed
// allocation leaves the holder empty and the caller reports it through os_code.
class heap_buffer {
  public:
    heap_buffer() noexcept = default;
    ~heap_buffer() { release(); }
    heap_buffer(const heap_buffer &) = delete;
    heap_buffer &operator=(const heap_buffer &) = delete;
    heap_buffer(heap_buffer &&) = delete;
    heap_buffer &operator=(heap_buffer &&) = delete;

    // Replaces the block with one of units wide characters. False when the heap refuses.
    [[nodiscard]] bool allocate(std::size_t units) noexcept {
        release();
        // NOLINTNEXTLINE(cppcoreguidelines-owning-memory) reason: heap block freed by release().
        data_ = static_cast<wchar_t *>(::HeapAlloc(::GetProcessHeap(), 0, units * sizeof(wchar_t)));
        return data_ != nullptr;
    }

    [[nodiscard]] wchar_t *get() const noexcept { return data_; }

  private:
    void release() noexcept {
        if (data_ != nullptr) {
            ::HeapFree(::GetProcessHeap(), 0, data_);
            data_ = nullptr;
        }
    }

    wchar_t *data_ = nullptr;
};

// The HANDLE behind a native_fd. native_fd is an std::intptr_t that win_open_read() filled from a
// HANDLE, so the cast only undoes that round trip; the same idiom as win32/display_adapter.cpp.
HANDLE handle_of(native_fd fd) noexcept {
    // NOLINTNEXTLINE(performance-no-int-to-ptr) reason: undoes win_open_read's HANDLE cast.
    return reinterpret_cast<HANDLE>(fd);
}

[[nodiscard]] bool is_drive_letter(wchar_t c) noexcept {
    return (c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z');
}

// True when the path is already a drive path or a UNC share in the verbatim form, \\?\X:\ or
// \\?\UNC\. Only these two shapes mean "do not normalise". Every other \\?\ spelling is not exempt.
// Each index is read only after the one before it matched, so the terminating NUL stops the scan.
[[nodiscard]] bool starts_with_verbatim(const wchar_t *path) noexcept {
    if (path[0] != L'\\' || path[1] != L'\\' || path[2] != L'?' || path[3] != L'\\') {
        return false;
    }
    if (is_drive_letter(path[4]) && path[5] == L':' && path[6] == L'\\') {
        return true;
    }
    return (path[4] == L'U' || path[4] == L'u') && (path[5] == L'N' || path[5] == L'n') &&
           (path[6] == L'C' || path[6] == L'c') && path[7] == L'\\';
}

// Upper-case ASCII letter of c, for the comparison of device names (no locale is involved).
[[nodiscard]] wchar_t ascii_upper(wchar_t c) noexcept {
    return (c >= L'a' && c <= L'z') ? static_cast<wchar_t>(c - (L'a' - L'A')) : c;
}

// True for the one character that ends a legacy device number: 0 to 9, or the superscript 1, 2 and
// 3 that Windows also reserves (U+00B9, U+00B2, U+00B3).
[[nodiscard]] bool is_device_digit(wchar_t c) noexcept {
    return (c >= L'0' && c <= L'9') || c == L'\u00B9' || c == L'\u00B2' || c == L'\u00B3';
}

// True when the component [first, end) names a legacy device: its stem, the text before the first
// dot with trailing spaces left out, is CON, PRN, AUX, NUL, COMn or LPTn (n a device digit). The
// comparison ignores ASCII case. Windows applies the same rule in every directory, with or without
// an extension, so "nul", "NUL.txt" and "NUL . x" are all the device.
[[nodiscard]] bool is_reserved_device_component(const wchar_t *first, const wchar_t *end) noexcept {
    const wchar_t *stem_end = first;
    while (stem_end != end && *stem_end != L'.') {
        ++stem_end;
    }
    while (stem_end != first && *(stem_end - 1) == L' ') {
        --stem_end;
    }
    const std::size_t stem_length = static_cast<std::size_t>(stem_end - first);
    if (stem_length == 3) {
        const wchar_t a = ascii_upper(first[0]);
        const wchar_t b = ascii_upper(first[1]);
        const wchar_t c = ascii_upper(first[2]);
        return (a == L'C' && b == L'O' && c == L'N') || (a == L'P' && b == L'R' && c == L'N') ||
               (a == L'A' && b == L'U' && c == L'X') || (a == L'N' && b == L'U' && c == L'L');
    }
    if (stem_length == 4) {
        const wchar_t a = ascii_upper(first[0]);
        const wchar_t b = ascii_upper(first[1]);
        const wchar_t c = ascii_upper(first[2]);
        return ((a == L'C' && b == L'O' && c == L'M') || (a == L'L' && b == L'P' && c == L'T')) &&
               is_device_digit(first[3]);
    }
    return false;
}

// True when the last component of the path, the text after its last separator, names a legacy
// device. Such a path is opened exactly as the caller gave it, never prefixed.
[[nodiscard]] bool last_component_is_reserved(const wchar_t *path, std::size_t length) noexcept {
    const wchar_t *first = path;
    const wchar_t *end = path + length;
    for (const wchar_t *at = path; at != end; ++at) {
        if (*at == L'\\' || *at == L'/') {
            first = at + 1;
        }
    }
    return is_reserved_device_component(first, end);
}

// True when the resolved text is an absolute drive path, X:\ (the length is in UTF-16 units).
[[nodiscard]] bool is_drive_path(const wchar_t *full_text, std::size_t length) noexcept {
    return length >= 3 && is_drive_letter(full_text[0]) && full_text[1] == L':' &&
           full_text[2] == L'\\';
}

// True when the resolved text is a UNC share: two leading separators, then a host that is not a
// device spelling (. or ?).
[[nodiscard]] bool is_unc_share(const wchar_t *full_text, std::size_t length) noexcept {
    return length >= 3 && full_text[0] == L'\\' && full_text[1] == L'\\' && full_text[2] != L'\\' &&
           full_text[2] != L'.' && full_text[2] != L'?';
}

// The resolved text the prefix is put in front of: `text` and its length in UTF-16 units, without
// the NUL that follows it in the buffer.
struct text_part {
    const wchar_t *text;
    std::size_t length;
};

// Where the result goes: the heap block that holds it, the pointer CreateFileW receives, and the
// error code of a refusal. Passed as one object so no helper takes more than four parameters.
struct prefix_out {
    heap_buffer *resolved = nullptr;
    const wchar_t **open_path = nullptr;
    unsigned long *os_code = nullptr;
};

// Builds prefix followed by the text part (its NUL included) in out.resolved, and points
// out.open_path at it. Refused with out.os_code when the result passes the ceiling or the heap
// refuses.
[[nodiscard]] bool add_prefix(const wchar_t *prefix, std::size_t prefix_units, text_part part,
                              prefix_out out) noexcept {
    if (prefix_units + part.length > k_windows_path_units) {
        *out.os_code = ERROR_FILENAME_EXCED_RANGE;
        return false;
    }
    if (!out.resolved->allocate(prefix_units + part.length + 1)) {
        *out.os_code = ERROR_NOT_ENOUGH_MEMORY;
        return false;
    }
    std::wmemcpy(out.resolved->get(), prefix, prefix_units);
    std::wmemcpy(out.resolved->get() + prefix_units, part.text, part.length + 1);
    *out.open_path = out.resolved->get();
    return true;
}

// Adds the \\?\ prefix when the resolved text is a drive path. Any other shape returns true with
// out.open_path unchanged.
[[nodiscard]] bool prefix_drive(text_part full, const prefix_out &out) noexcept {
    if (!is_drive_path(full.text, full.length)) {
        return true;
    }
    return add_prefix(k_verbatim_drive, k_verbatim_drive_units, full, out);
}

// Adds the \\?\UNC\ prefix when the resolved text is a UNC share. The two leading separators are
// left out of the copy: \\host\share becomes \\?\UNC\host\share, so the tail starts after them.
// Any other shape returns true with out.open_path unchanged.
[[nodiscard]] bool prefix_unc(text_part full, const prefix_out &out) noexcept {
    if (!is_unc_share(full.text, full.length)) {
        return true;
    }
    return add_prefix(k_verbatim_unc, k_verbatim_unc_units,
                      text_part{full.text + 2, full.length - 2}, out);
}

// Resolves path with GetFullPathNameW into full, and reports its length in length (UTF-16 units,
// without the NUL). Returns false with os_code set on any failure.
[[nodiscard]] bool resolve_full_path(const wchar_t *path, heap_buffer &full, std::size_t &length,
                                     unsigned long *os_code) noexcept {
    DWORD needed = ::GetFullPathNameW(path, 0, nullptr, nullptr);
    if (needed == 0) {
        *os_code = ::GetLastError();
        return false;
    }

    // The loop repeats only while the reported length keeps growing: the current directory of the
    // process changed between the two calls, and the answer must be read again.
    DWORD got = 0;
    bool settled = false;
    for (int attempt = 0; attempt < k_resolve_attempts && !settled; ++attempt) {
        if (!full.allocate(needed)) {
            *os_code = ERROR_NOT_ENOUGH_MEMORY;
            return false;
        }
        got = ::GetFullPathNameW(path, needed, full.get(), nullptr);
        if (got == 0) {
            *os_code = ::GetLastError();
            return false;
        }
        if (got < needed) {
            settled = true;
        } else {
            needed = got + 1;
        }
    }
    if (!settled) {
        // The directory kept moving through every attempt: no stable path exists to open.
        *os_code = ERROR_BAD_PATHNAME;
        return false;
    }
    length = got;
    return true;
}

// Resolves path with GetFullPathNameW and, for a drive path or a UNC share, adds the prefix.
// open_path receives the path to pass to CreateFileW: a pointer into resolved when the prefix was
// added, or the caller's original path otherwise (a verbatim drive or UNC path, a legacy device
// name, and any shape that is neither a drive path nor a UNC share). Returns false with os_code set
// on any failure.
[[nodiscard]] bool resolve_for_open(const wchar_t *path, heap_buffer &resolved,
                                    const wchar_t *&open_path, unsigned long *os_code) noexcept {
    open_path = path;
    if (starts_with_verbatim(path)) {
        if (std::wcslen(path) > k_windows_path_units) {
            *os_code = ERROR_FILENAME_EXCED_RANGE;
            return false;
        }
        return true;
    }

    heap_buffer full;
    std::size_t length = 0;
    if (!resolve_full_path(path, full, length, os_code)) {
        return false;
    }

    // A legacy device name keeps the caller's own spelling: open_path stays the original path.
    if (last_component_is_reserved(full.get(), length)) {
        return true;
    }

    // The drive and UNC shapes exclude each other, so at most one of the two adds a prefix. A
    // shape that is neither falls through with open_path unchanged.
    const text_part full_text{full.get(), length};
    const prefix_out out{&resolved, &open_path, os_code};
    return prefix_drive(full_text, out) && prefix_unc(full_text, out);
}

// Reads only the attributes of a name, to tell a directory from a file after ERROR_ACCESS_DENIED.
// FILE_READ_ATTRIBUTES is the only access asked for; no data is read through this handle.
bool name_is_directory_by_attributes(const wchar_t *path) noexcept {
    HANDLE handle = ::CreateFileW(
        path, FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | SECURITY_SQOS_PRESENT | SECURITY_ANONYMOUS,
        nullptr);
    if (handle == INVALID_HANDLE_VALUE) {
        return false;
    }
    BY_HANDLE_FILE_INFORMATION info{};
    const bool directory = ::GetFileInformationByHandle(handle, &info) != FALSE &&
                           (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    ::CloseHandle(handle);
    return directory;
}

} // namespace

// Opens a file for reading, WITHOUT FILE_FLAG_BACKUP_SEMANTICS. A directory fails with
// ERROR_ACCESS_DENIED; only then is its attribute read, so *is_directory tells a directory apart
// from a file the caller may not read. SECURITY_ANONYMOUS with SECURITY_SQOS_PRESENT: a named-pipe
// server can neither impersonate the caller nor query its identity. The path is resolved, and
// prefixed when it is a drive path or a UNC share (see the file header); the same final path goes
// to both CreateFileW calls.
native_fd win_open_read(const wchar_t *path, unsigned long *os_code, bool *is_directory) noexcept {
    *is_directory = false;
    heap_buffer resolved;
    const wchar_t *open_path = nullptr;
    if (!resolve_for_open(path, resolved, open_path, os_code)) {
        return -1;
    }
    HANDLE handle = ::CreateFileW(
        open_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | SECURITY_SQOS_PRESENT | SECURITY_ANONYMOUS, nullptr);
    if (handle != INVALID_HANDLE_VALUE) {
        return reinterpret_cast<native_fd>(handle);
    }
    *os_code = ::GetLastError();
    *is_directory = *os_code == ERROR_ACCESS_DENIED && name_is_directory_by_attributes(open_path);
    return -1;
}

// A disk handle that is not a directory. FILE_TYPE_DISK excludes pipes, character devices and
// consoles; a volume or physical-drive handle is also FILE_TYPE_DISK, so the attribute read must
// succeed too. Any failure of either call is a refusal (fail secure).
bool win_fd_is_regular(native_fd fd) noexcept {
    HANDLE handle = handle_of(fd);
    if (::GetFileType(handle) != FILE_TYPE_DISK) {
        return false;
    }
    BY_HANDLE_FILE_INFORMATION info{};
    if (::GetFileInformationByHandle(handle, &info) == FALSE) {
        return false;
    }
    return (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

long long win_read(native_fd fd, char *buffer, std::size_t count, unsigned long *os_code) noexcept {
    DWORD got = 0;
    if (::ReadFile(handle_of(fd), buffer, static_cast<DWORD>(count), &got, nullptr) == FALSE) {
        *os_code = ::GetLastError();
        return -1;
    }
    return static_cast<long long>(got);
}

void win_close(native_fd fd) noexcept { ::CloseHandle(handle_of(fd)); }

} // namespace glintfx::asset::detail
