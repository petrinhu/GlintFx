// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>

// Path encoding (FILE-UTF8): the path text is UTF-8 on every system. On Windows
// it is checked as UTF-8 and refused (invalid_argument) when it is not, then
// converted to UTF-16 for the wide-character open, so an accented name opens;
// on Linux the bytes are used as they are. Proved by: asset_load_test, F1
// utf8_accented_path_reads_exact_bytes, F2
// utf8_accented_missing_path_is_not_found_with_same_path, F3
// non_utf8_bytes_open_the_file_with_those_bytes (POSIX only), F4
// invalid_utf8_path_is_invalid_argument (Windows only).
//
// platform/asset/file.hpp - ASSET-LOAD (wave W3, GODS_LAWS.md
// GL-19/GL-20/GL-22/GL-40, scope §2 decisions 4 and 8): the "path to
// bytes" atom. gltfx_load_file_bytes() does exactly the three things
// scope record's own decision 4 names, and NOTHING else: reads the file,
// resolves/classifies the path, and reports failure through
// gltfx_rslt<T> - "a parte publica de carregamento faz tres coisas...
// nao guarda o que ja leu". No cache, on purpose (scope record, verbatim:
// "escolher COMO guardar seria impor a nossa politica a todo
// consumidor").
//
// UNDER include/glintfx/platform/, BY THE LIDER'S OWN RULING (28/08/2026,
// adversarial review of ASSET-LOAD): GL-19 names "arquivo" alongside
// Wayland/GL/audio/gamepad as living in the one layer that touches the
// OS, full stop. The question went to the lider, who chose to obey the
// letter of GL-19: THIS FILE MOVES, unconditionally. This is not reopened
// here, nor argued against - a future editor who wants a different answer
// asks the lider again, does not read this comment as license to move
// it back (GODS_LAWS.md GL-27).
//
// HEADER-ONLY, DELIBERATELY (docs/api-conventions.md R5(b)): the return
// type is std::vector<std::byte> BY VALUE. An EXPORTED function returning
// a container by value across the .so/.dll boundary would allocate the
// vector's buffer inside the library and free it in the CONSUMER's own
// compiled code - on Windows, mixing CRTs across that boundary corrupts
// the heap. Staying entirely inline means every allocation this file ever
// performs happens on ONE side of the boundary, the consumer's.
//
// THE NATIVE LAYER IS CHOSEN AT NAMESPACE SCOPE (ASSET-FILE-TETO, revisao 0
// M1, GL-19 trap 3): the two blocks below pick the system's file calls once,
// at file level. No #if sits inside a function body. Windows uses the Win32
// file API (CreateFileW, GetFileType, ReadFile) through windows.h, the OS API
// the dependency gate allows; io.h and share.h are refused by that gate. The
// cost is that windows.h reaches the consumer through this header; the
// WIN32_LEAN_AND_MEAN and NOMINMAX guards keep that reach small.
//
// OPEN FIRST, CHECK THE OPEN FILE (ASSET-FILE-TETO, revisao 0 T-10 and S-03):
// the file is opened, its type is read from the open descriptor, and only a
// regular file is read. The name is checked before the open only as a filter
// (POSIX stat(): a directory, FIFO or device is refused without an open;
// Windows refuses the device namespace by text). The descriptor check after the
// open decides, so a name swapped between the filter and the open cannot change
// what is read.
//
// THE CEILING (ASSET-FILE-TETO, revisao 0 S-03): gltfx_load_file_bytes() takes
// a max_bytes ceiling. It is checked on every chunk read, before the chunk is
// kept, so a file larger than the ceiling is refused with limit_exceeded and
// rejected_value "file_size", whatever size the system reports. 0 selects
// k_default_max_file_bytes (the same value the FILE-SAVE plan uses for "0:
// the library default"). The default is 512 MiB, DECIDED BY THE LEADER on
// 23/12/2026.
//
// ERROR CODES, REUSED ON PURPOSE, NOT INVENTED: err_code.hpp reserves
// 1000..1999 for "resource/asset domain (item ASSET-LOAD)", but this v1
// slice maps every failure onto the generic codes that already carry the
// right meaning: not_found (the path names nothing), invalid_argument (the
// path names something that is not a regular file), limit_exceeded (the file
// is past the ceiling), io_failure (anything else), with os_error_code()
// carrying the raw system code where one exists.
//
// noexcept AT THE PUBLIC BOUNDARY (docs/api-conventions.md R3): every
// std::filesystem call uses the (path, error_code&) overload, and
// gltfx_load_file_bytes() wraps its body in one top-level try/catch that
// translates an escaping exception into gltfx_err_code::out_of_memory (scope
// §2, CORE-ERROR decision 1: "a lib NUNCA aborta o processo do consumidor").
// OPEN, NOT DECIDED HERE: that try/catch is the last reason this header does
// not compile under -fno-exceptions (revisao 0 A10). The decision belongs to
// the leader and is recorded in the PR body.

// EXPERIMENTAL. This header is installed and usable, but it is outside
// the compatibility contracts described in README.md ("Versioning and
// compatibility"): its functions and types may change, or be removed,
// in any later release, without a MAJOR version bump. See README.md,
// "Status".

namespace glintfx::asset {

// The ceiling used when a caller passes 0 (ASSET-FILE-TETO). DECIDED BY THE
// LEADER on 23/12/2026: 512 MiB. It stays above the 256 MiB PNG decode ceiling,
// so a file the decoder accepts is not refused here: a PNG of 8192 by 8192 RGBA
// pixels is 256 MiB of pixels before its filter bytes and deflate overhead.
// Research (SDL3 SDL_LoadFile, raylib LoadFileData) found no limit before the
// allocation, and raylib refuses files above INT_MAX only after reading them.
inline constexpr std::uint64_t k_default_max_file_bytes = std::uint64_t{512} << 20U;

namespace detail {

// Systems where the path text must be valid UTF-8 before it is converted
// (FILE-UTF8). Decided here, at namespace scope, so no #if sits inside a
// function body.
#if defined(_WIN32)
inline constexpr bool k_path_must_be_utf8 = true;
#else
inline constexpr bool k_path_must_be_utf8 = false;
#endif

// Bytes asked for per read call. One chunk is also the most a single read can
// overshoot the ceiling by before the check refuses it, and the check runs
// before the chunk is kept.
inline constexpr std::size_t k_read_chunk_bytes = std::size_t{1} << 16U;

// The shape of a UTF-8 sequence, decided by its lead byte alone (RFC 3629).
// valid_lead is false for a byte that starts no sequence; the other fields are
// then meaningless.
struct utf8_sequence_shape {
    std::size_t continuation_count = 0;
    std::uint32_t code_point = 0;
    std::uint32_t min_code_point = 0;
    bool valid_lead = false;
};

[[nodiscard]] inline bool is_continuation_byte(unsigned char byte) noexcept {
    return (byte & 0xC0) == 0x80;
}

// Lead bytes with the high bit set; an ASCII byte is handled by the caller.
[[nodiscard]] inline utf8_sequence_shape utf8_shape_of_lead(unsigned char lead) noexcept {
    if ((lead & 0xE0) == 0xC0) {
        return {1, lead & 0x1Fu, 0x80, true};
    }
    if ((lead & 0xF0) == 0xE0) {
        return {2, lead & 0x0Fu, 0x800, true};
    }
    if ((lead & 0xF8) == 0xF0) {
        return {3, lead & 0x07u, 0x10000, true};
    }
    return {};
}

// Reads the continuation bytes after the lead byte at lead_index into
// shape.code_point. False when the text ends early (truncated) or one of those
// bytes is not a continuation byte.
[[nodiscard]] inline bool append_continuations(std::string_view text, std::size_t lead_index,
                                               utf8_sequence_shape &shape) noexcept {
    if (lead_index + shape.continuation_count >= text.size()) {
        return false;
    }
    for (std::size_t k = 1; k <= shape.continuation_count; ++k) {
        const auto byte = static_cast<unsigned char>(text[lead_index + k]);
        if (!is_continuation_byte(byte)) {
            return false;
        }
        shape.code_point = (shape.code_point << 6) | (byte & 0x3Fu);
    }
    return true;
}

// A decoded value is refused when it is overlong, a UTF-16 surrogate half, or
// past U+10FFFF.
[[nodiscard]] inline bool is_scalar_value(const utf8_sequence_shape &shape) noexcept {
    if (shape.code_point < shape.min_code_point) {
        return false;
    }
    if (shape.code_point >= 0xD800 && shape.code_point <= 0xDFFF) {
        return false;
    }
    return shape.code_point <= 0x10FFFF;
}

// Length in bytes of the valid UTF-8 sequence starting at lead_index, or 0 when
// it is not valid.
[[nodiscard]] inline std::size_t utf8_sequence_length(std::string_view text,
                                                      std::size_t lead_index) noexcept {
    const auto lead = static_cast<unsigned char>(text[lead_index]);
    if ((lead & 0x80) == 0x00) {
        return 1;
    }
    utf8_sequence_shape shape = utf8_shape_of_lead(lead);
    if (!shape.valid_lead || !append_continuations(text, lead_index, shape) ||
        !is_scalar_value(shape)) {
        return 0;
    }
    return shape.continuation_count + 1;
}

// Pure check: no allocation, no locale. True when the whole text is valid
// UTF-8. Lives here provisionally, until the keyboard track moves it to core/
// (see platform/window/utf8_validation.hpp).
[[nodiscard]] inline bool is_valid_utf8(std::string_view text) noexcept {
    std::size_t i = 0;
    while (i < text.size()) {
        const std::size_t length = utf8_sequence_length(text, i);
        if (length == 0) {
            return false;
        }
        i += length;
    }
    return true;
}

[[nodiscard]] inline bool is_path_separator(char byte) noexcept {
    return byte == '\\' || byte == '/';
}

// True when the text at `at` opens with "X:" followed by a separator: the drive
// form of a verbatim path.
[[nodiscard]] inline bool drive_at(std::string_view path, std::size_t at) noexcept {
    if (path.size() < at + 3) {
        return false;
    }
    const char letter = path[at];
    const bool is_letter = (letter >= 'A' && letter <= 'Z') || (letter >= 'a' && letter <= 'z');
    return is_letter && path[at + 1] == ':' && is_path_separator(path[at + 2]);
}

// True when the text at `at` opens with "UNC" followed by a separator: the
// verbatim form of a UNC share.
[[nodiscard]] inline bool verbatim_unc_at(std::string_view path, std::size_t at) noexcept {
    if (path.size() < at + 4) {
        return false;
    }
    const char upper_or_lower_u = static_cast<char>(path[at] | 0x20);
    const char upper_or_lower_n = static_cast<char>(path[at + 1] | 0x20);
    const char upper_or_lower_c = static_cast<char>(path[at + 2] | 0x20);
    return upper_or_lower_u == 'u' && upper_or_lower_n == 'n' && upper_or_lower_c == 'c' &&
           is_path_separator(path[at + 3]);
}

// True when the text opens with the NT object prefix "\??\" spelled with any separators.
[[nodiscard]] inline bool is_nt_object_prefix(std::string_view path) noexcept {
    return path.size() >= 4 && is_path_separator(path[0]) && path[1] == '?' && path[2] == '?' &&
           is_path_separator(path[3]);
}

// True only for the exact backslash spelling "\\?\", the one verbatim prefix that may be exempt.
[[nodiscard]] inline bool is_exact_verbatim_prefix(std::string_view path) noexcept {
    return path.size() >= 4 && path[0] == '\\' && path[1] == '\\' && path[2] == '?' &&
           path[3] == '\\';
}

// Pure classification of the path text, no system call: true when the path names the Windows device
// namespace, which reaches volumes, physical drives and other devices rather than a file. Refused:
// the NT prefix "\??\" with any separators; every "\\.\" path; every verbatim-looking "\\?\"
// spelling except the exact backslash one naming a drive or a UNC share. Windows normalises "/" and
// mixed separators, so "//?/" and "/\?/" are refused as well. Any other shape is not a device
// namespace path.
[[nodiscard]] inline bool path_names_device_namespace(std::string_view path) noexcept {
    if (is_nt_object_prefix(path)) {
        return true;
    }
    const bool verbatim_shape = path.size() >= 4 && is_path_separator(path[0]) &&
                                is_path_separator(path[1]) && (path[2] == '.' || path[2] == '?') &&
                                is_path_separator(path[3]);
    if (!verbatim_shape) {
        return false;
    }
    if (path[2] == '.' || !is_exact_verbatim_prefix(path)) {
        return true;
    }
    return !(drive_at(path, 4) || verbatim_unc_at(path, 4));
}

// Refuses a path whose text is not UTF-8 on the systems that convert it, before
// any conversion, so the standard library never receives bytes it would reject
// by throwing. On the same systems a path that names the device namespace is
// refused too (FILE-UTF8, ASSET-FILE-TETO review 23/12/2026). The caller's try
// covers it.
[[nodiscard]] inline gltfx_rslt<void> check_path_encoding(std::string_view path_view) {
    if constexpr (k_path_must_be_utf8) {
        if (!is_valid_utf8(path_view) || path_names_device_namespace(path_view)) {
            return gltfx_rslt<void>::err(
                gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("path"));
        }
    }
    return gltfx_rslt<void>::ok();
}

// The path from UTF-8 text. char8_t is the type C++20 defines as UTF-8, so the
// bytes are read as UTF-8 on every system: on Windows the path is converted to
// UTF-16 for the wide-character API that opens the file; on Linux the bytes are
// kept as they are.
[[nodiscard]] inline std::filesystem::path path_from_utf8(std::string_view text) {
    const auto *first = reinterpret_cast<const char8_t *>(text.data());
    return std::filesystem::path(std::u8string_view(first, text.size()));
}

// ---- The native layer: one pair of definitions per system, chosen here, at
// namespace scope. ----

#if defined(_WIN32)

// A HANDLE value kept as an integer, so the shared code below reads the same on
// both systems. -1 is INVALID_HANDLE_VALUE.
using native_fd = std::intptr_t;

[[nodiscard]] inline HANDLE to_handle(native_fd fd) noexcept {
    return reinterpret_cast<HANDLE>(fd);
}

// Sets errno from a failed Win32 call, so open_failure() maps it like the POSIX
// path does.
inline void set_errno_from_win32(DWORD error) noexcept {
    switch (error) {
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND:
    case ERROR_INVALID_NAME:
        errno = ENOENT;
        break;
    case ERROR_ACCESS_DENIED:
    case ERROR_SHARING_VIOLATION:
        errno = EACCES;
        break;
    default:
        errno = EIO;
        break;
    }
}

// Opens for reading through the Win32 file API, shared for read/write/delete as
// the CRT's default was. Returns -1 and sets errno on failure. The handle is
// not inheritable. SECURITY_ANONYMOUS with SECURITY_SQOS_PRESENT stops a server
// that is reached through a named pipe from impersonating the caller or even
// learning its identity: the read of a local file needs neither (stricter than
// SECURITY_IDENTIFICATION, which would let the pipe server query the caller's
// identity).
[[nodiscard]] inline native_fd native_open_read(const std::filesystem::path &fs_path) noexcept {
    const HANDLE handle = ::CreateFileW(
        fs_path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | SECURITY_SQOS_PRESENT | SECURITY_ANONYMOUS,
        nullptr);
    if (handle == INVALID_HANDLE_VALUE) {
        set_errno_from_win32(::GetLastError());
        return -1;
    }
    return reinterpret_cast<native_fd>(handle);
}

// True when the OPEN handle is an ordinary file: a disk handle that is not a
// directory. The type and the attributes are read from the open handle, not
// from the name. FILE_TYPE_DISK excludes pipes, character devices and consoles;
// a volume or physical-drive handle is also FILE_TYPE_DISK, so the
// directory-attribute read must succeed too. Any failure of either call is a
// refusal (fail secure).
[[nodiscard]] inline bool native_fd_is_regular(native_fd fd) noexcept {
    const HANDLE handle = to_handle(fd);
    if (::GetFileType(handle) != FILE_TYPE_DISK) {
        return false;
    }
    BY_HANDLE_FILE_INFORMATION info{};
    if (::GetFileInformationByHandle(handle, &info) == FALSE) {
        return false;
    }
    return (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

// Name-based pre-check before the open. On Windows the device-namespace refusal
// in check_path_encoding is the name filter; no name-based stat is needed, and
// the handle check above is the one that holds.
[[nodiscard]] inline bool native_name_is_known_non_regular(const std::filesystem::path &) noexcept {
    return false;
}

// One read call. Returns the bytes read (0 at end of file), or -1 with errno
// set.
[[nodiscard]] inline long long native_read(native_fd fd, char *buffer, std::size_t count) noexcept {
    DWORD got = 0;
    if (::ReadFile(to_handle(fd), buffer, static_cast<DWORD>(count), &got, nullptr) == FALSE) {
        set_errno_from_win32(::GetLastError());
        return -1;
    }
    return static_cast<long long>(got);
}

inline void native_close(native_fd fd) noexcept { ::CloseHandle(to_handle(fd)); }

#else

// The descriptor of the POSIX file API.
using native_fd = int;

// Opens for reading without following a FIFO or device into a hang
// (O_NONBLOCK), without making a terminal the controlling terminal (O_NOCTTY),
// and closes on exec.
[[nodiscard]] inline native_fd native_open_read(const std::filesystem::path &fs_path) noexcept {
    return ::open(fs_path.c_str(), O_RDONLY | O_CLOEXEC | O_NONBLOCK | O_NOCTTY);
}

// First filter, by name, before the open: true when stat() on the name succeeds
// and the name is not a regular file (a directory, a FIFO, a device, a socket).
// A stat() that fails is not a refusal here: the open then reports the same
// errno it always did (ENOENT stays not_found). The descriptor check after the
// open, native_fd_is_regular(), remains the one that decides.
[[nodiscard]] inline bool
native_name_is_known_non_regular(const std::filesystem::path &fs_path) noexcept {
    struct stat info{};
    return ::stat(fs_path.c_str(), &info) == 0 && !S_ISREG(info.st_mode);
}

// True when the OPEN descriptor is a regular file (the type read from the file,
// not from the name).
[[nodiscard]] inline bool native_fd_is_regular(native_fd fd) noexcept {
    struct stat info{};
    return ::fstat(fd, &info) == 0 && S_ISREG(info.st_mode);
}

// One read call. Returns the bytes read (0 at end of file), or -1 with errno
// set.
[[nodiscard]] inline long long native_read(native_fd fd, char *buffer, std::size_t count) noexcept {
    return static_cast<long long>(::read(fd, buffer, count));
}

inline void native_close(native_fd fd) noexcept { ::close(fd); }

#endif

// Maps a failed open to what it means. errno is read first, before anything
// else can change it. The path names nothing: not_found. Anything else:
// io_failure with the system code.
[[nodiscard]] inline gltfx_err open_failure(std::string_view path_view) {
    const int code = errno;
    if (code == ENOENT || code == ENOTDIR) {
        return gltfx_err(gltfx_err_code::not_found).with_path(path_view);
    }
    return gltfx_err(gltfx_err_code::io_failure).with_path(path_view).with_os_error_code(code);
}

// The refusal of a file past the ceiling. rejected_value names the rule that
// refused it.
[[nodiscard]] inline gltfx_err ceiling_refusal(std::string_view path_view) {
    return gltfx_err(gltfx_err_code::limit_exceeded)
        .with_path(path_view)
        .with_rejected_value("file_size");
}

// Reads the open descriptor to its end, chunk by chunk, refusing as soon as the
// next chunk would pass the ceiling. errno is zeroed before each read so a
// stale value never reaches the error; a read interrupted by a signal is
// retried. Reaching end of file is success, a zero-length file included. The
// name is kept from the earlier stream reader on purpose: the noexcept
// allocation ratchet (tests/noexcept_alloc_family_a_baseline.txt) keys its two
// entries by it, and the role is the same, reading the file to its end into a
// vector.
[[nodiscard]] inline gltfx_rslt<std::vector<std::byte>>
read_stream_bytes(native_fd fd, std::uint64_t ceiling, std::string_view path_view) {
    std::vector<std::byte> contents;
    std::array<char, k_read_chunk_bytes> chunk{};
    for (;;) {
        errno = 0;
        const long long got = native_read(fd, chunk.data(), chunk.size());
        if (got == 0) {
            break;
        }
        if (got < 0) {
            if (errno == EINTR) {
                continue;
            }
            const int code = errno;
            return gltfx_rslt<std::vector<std::byte>>::err(gltfx_err(gltfx_err_code::io_failure)
                                                               .with_path(path_view)
                                                               .with_os_error_code(code));
        }
        const auto size = static_cast<std::uint64_t>(got);
        if (contents.size() + size > ceiling) {
            return gltfx_rslt<std::vector<std::byte>>::err(ceiling_refusal(path_view));
        }
        const auto *begin = reinterpret_cast<const std::byte *>(chunk.data());
        contents.insert(contents.end(), begin, begin + static_cast<std::ptrdiff_t>(size));
    }
    return gltfx_rslt<std::vector<std::byte>>::ok(std::move(contents));
}

// Refuses an open descriptor that is not a regular file, then reads it. The
// type is the one of the open file, so this is the check that holds even when
// the name changed after the open.
[[nodiscard]] inline gltfx_rslt<std::vector<std::byte>>
read_open_regular_file(native_fd fd, std::uint64_t ceiling, std::string_view path_view) {
    if (!native_fd_is_regular(fd)) {
        return gltfx_rslt<std::vector<std::byte>>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_path(path_view));
    }
    return read_stream_bytes(fd, ceiling, path_view);
}

// Owns an open descriptor and closes it when it leaves scope, on every path out
// of load_checked().
struct open_descriptor {
    native_fd fd = -1;

    explicit open_descriptor(native_fd value) noexcept : fd(value) {}
    open_descriptor(const open_descriptor &) = delete;
    open_descriptor &operator=(const open_descriptor &) = delete;
    ~open_descriptor() {
        if (fd >= 0) {
            native_close(fd);
        }
    }
};

// Opens, checks and reads one path with an already-resolved ceiling. A name
// that is known not to be a regular file is refused before the open
// (native_name_is_known_non_regular); the descriptor is then checked after the
// open, which is the check that decides. The descriptor is closed after the
// read, by open_descriptor, so the result is returned as it is built and no
// local copy of the bytes exists.
[[nodiscard]] inline gltfx_rslt<std::vector<std::byte>> load_checked(std::string_view path_view,
                                                                     std::uint64_t ceiling) {
    const gltfx_rslt<void> encoding = check_path_encoding(path_view);
    if (encoding.has_error()) {
        return gltfx_rslt<std::vector<std::byte>>::err(encoding.err());
    }
    const std::filesystem::path fs_path = path_from_utf8(path_view);
    if (native_name_is_known_non_regular(fs_path)) {
        return gltfx_rslt<std::vector<std::byte>>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_path(path_view));
    }
    errno = 0;
    const open_descriptor file(native_open_read(fs_path));
    if (file.fd < 0) {
        return gltfx_rslt<std::vector<std::byte>>::err(open_failure(path_view));
    }
    return read_open_regular_file(file.fd, ceiling, path_view);
}

} // namespace detail

// gltfx_load_file_bytes - the public entry point. `max_bytes` is the ceiling of
// the file's size; 0 selects k_default_max_file_bytes. A file past the ceiling
// is refused with limit_exceeded, the rule named in rejected_value "file_size".
// Everything else is detail::load_checked().
[[nodiscard]] inline gltfx_rslt<std::vector<std::byte>>
gltfx_load_file_bytes(std::string_view path, std::uint64_t max_bytes = 0) noexcept {
    const std::uint64_t ceiling = max_bytes == 0 ? k_default_max_file_bytes : max_bytes;
    try {
        return detail::load_checked(path, ceiling);
    } catch (...) {
        // scope §2, CORE-ERROR decision 1: "a lib NUNCA aborta o processo do
        // consumidor". The only exception genuinely reachable here is an allocation
        // failure, so that is the one translation this catch-all performs.
        return gltfx_rslt<std::vector<std::byte>>::err(
            gltfx_err(gltfx_err_code::out_of_memory).with_path(path));
    }
}

} // namespace glintfx::asset
