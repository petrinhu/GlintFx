// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <concepts>
#include <cstddef>
#include <expected>
#include <span>

namespace glintfx::platform {

// Why a write to a standard stream stopped. Internal to src/platform/: the mapping to the public
// gltfx_err_code is a decision still open with the leader (STDIO-BYTES / TEXTO-SAIDA-AVISA-FALHA),
// so no public enumerator is named here.
enum class standard_stream_error : unsigned char {
    broken_pipe, // the reader is gone: POSIX EPIPE, Win32 ERROR_BROKEN_PIPE and ERROR_NO_DATA
    no_space,    // the device is full: POSIX ENOSPC and EDQUOT, Win32 ERROR_DISK_FULL
    io_failure,  // anything else, including an attempt that accepted zero bytes
};

struct standard_stream_failure {
    standard_stream_error kind;
    int os_code; // the raw errno or GetLastError() value, kept for the log; 0 when there is none
};

using standard_stream_result = std::expected<void, standard_stream_failure>;
using standard_stream_attempt = std::expected<std::size_t, standard_stream_failure>;

// A port is one write attempt: it takes a prefix of `rest` and reports how many bytes it took.
template <typename port_t>
concept standard_stream_port = requires(port_t &port, std::span<const std::byte> rest) {
    { port.write_some(rest) } noexcept -> std::same_as<standard_stream_attempt>;
};

// Writes every byte or stops at the first failure. Each attempt must take at least one byte and no
// more than it was given, so a port that stalls or overclaims ends the loop as io_failure instead
// of spinning or running past the buffer.
template <standard_stream_port port_t>
[[nodiscard]] standard_stream_result write_all(port_t &port,
                                               std::span<const std::byte> bytes) noexcept {
    while (!bytes.empty()) {
        const standard_stream_attempt attempt = port.write_some(bytes);
        if (!attempt.has_value()) {
            return std::unexpected(attempt.error());
        }
        if (*attempt == 0 || *attempt > bytes.size()) {
            return std::unexpected(standard_stream_failure{standard_stream_error::io_failure, 0});
        }
        bytes = bytes.subspan(*attempt);
    }
    return {};
}

} // namespace glintfx::platform
