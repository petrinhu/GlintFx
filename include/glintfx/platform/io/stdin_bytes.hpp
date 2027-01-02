// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include <glintfx/core/err.hpp>
#include <glintfx/export.hpp>

// platform/io/stdin_bytes.hpp - gltfx_read_stdin_bytes(): the whole standard input of the process,
// read to its end, in binary, on every system.
//
// WHAT COMES BACK. The bytes exactly as they arrived: nothing is translated (CR LF, 0x1A and NUL
// included), on a pipe or on a redirected file. An input that ends with no byte is a success with
// an empty vector. Nothing is returned by halves: a failure carries no byte at all.
//
// READING CONSUMES THE INPUT. The bytes a call has read are gone from the input, also when it then
// fails with limit_exceeded, out_of_memory or io_failure: they are discarded, and calling again
// (with a larger ceiling, say) does not bring them back. Choose the ceiling before the first call.
//
// THE CEILING. max_bytes is the most the input may hold; 0 selects k_default_max_stdin_bytes,
// 512 MiB. An input of exactly the ceiling passes.
//
// ERRORS:
//   limit_exceeded, rejected_value "stdin_size"       the input is over the ceiling
//   invalid_argument, rejected_value "stdin_terminal" the input is a terminal (console): it is
//                                                     refused at once, never waited on
//   out_of_memory                                     the system refused the memory
//   io_failure, os_error_code                         the read failed (errno, or GetLastError()),
//                                                     or there is no standard input: on Windows
//                                                     a null or invalid handle (a GUI program
//                                                     started without one), on Linux
//                                                     descriptor 0 closed
//
// BLOCKING. A successful call returns only when the input ends; a refusal or a failure returns
// earlier. On Linux a standard input left in non-blocking mode is waited for: the system signals
// when data arrives. On Windows only a non-blocking pipe is waited for, not other kinds of
// non-blocking handle. A non-blocking pipe offers no signal to wait on, so it is asked again every
// few milliseconds. The mode of the input is not changed.
//
// THREADS. The function keeps no state of its own, and the standard input is one for the whole
// process: calls made at the same time, or other code reading it meanwhile, may each receive only
// part of the input. Read it from one place.
//
// IT READS THE OPERATING SYSTEM'S STANDARD INPUT (descriptor 0, or the standard input handle), not
// the C or C++ stream: bytes already buffered by std::cin or stdio are not returned, and the
// stream mode of the process is left as it is.
//
// The read lives in the library (no operating-system header reaches the
// consumer). The vector is built here, inline, so it is allocated and freed on the consumer's side
// of the boundary: on Windows, memory taken by one C runtime and given back to another corrupts
// the heap.

// EXPERIMENTAL. This header is installed and usable, but it is outside
// the framework's versioning and compatibility promises: its functions
// and types may change, or be removed, in any later release, without a
// MAJOR version bump (MAJOR is the first of the four numbers of a release).

namespace glintfx::io {

inline constexpr std::uint64_t k_default_max_stdin_bytes = std::uint64_t{512} << 20U;

namespace detail {

// Where the library hands each piece of input. False when the piece cannot be kept.
using stdin_append_fn = bool (*)(void *context, const std::byte *data, std::size_t size) noexcept;

// Exported by the library. Reads the standard input to its
// end, giving each piece to append, at most ceiling bytes in all.
[[nodiscard]] GLINTFX_API gltfx_rslt<void>
read_stdin_pieces(std::uint64_t ceiling, stdin_append_fn append, void *context) noexcept;

// append for a std::vector<std::byte> named by context.
[[nodiscard]] inline bool append_to_bytes(void *context, const std::byte *data,
                                          std::size_t size) noexcept {
    try {
        auto *contents = static_cast<std::vector<std::byte> *>(context);
        contents->insert(contents->end(), data, data + size);
    } catch (...) {
        return false;
    }
    return true;
}

// The collecting step. It may throw when the allocator refuses.
[[nodiscard]] inline gltfx_rslt<std::vector<std::byte>> collect_stdin_bytes(std::uint64_t ceiling) {
    std::vector<std::byte> contents;
    const gltfx_rslt<void> read = read_stdin_pieces(ceiling, &append_to_bytes, &contents);
    if (read.has_error()) {
        return gltfx_rslt<std::vector<std::byte>>::err(read.err());
    }
    return gltfx_rslt<std::vector<std::byte>>::ok(std::move(contents));
}

} // namespace detail

[[nodiscard]] inline gltfx_rslt<std::vector<std::byte>>
gltfx_read_stdin_bytes(std::uint64_t max_bytes = 0) noexcept {
    const std::uint64_t ceiling = max_bytes == 0 ? k_default_max_stdin_bytes : max_bytes;
    try {
        return detail::collect_stdin_bytes(ceiling);
    } catch (...) {
        // The one exception reachable here is an allocation failure.
        return gltfx_rslt<std::vector<std::byte>>::err(gltfx_err(gltfx_err_code::out_of_memory));
    }
}

} // namespace glintfx::io
