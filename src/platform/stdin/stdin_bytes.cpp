// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

// platform/stdin/stdin_bytes.cpp - the exported half of gltfx_read_stdin_bytes(): the standard
// input of this process, through the shared loop, with each internal failure translated to the
// public error.

#include <glintfx/platform/io/stdin_bytes.hpp>

#include <glintfx/core/err_code.hpp>

#include "platform/stdin/stdin_read_to_end.hpp"

namespace glintfx::io::detail {

namespace {

// Bytes asked for per read call: the same piece as the file read.
constexpr std::size_t k_stdin_chunk_bytes = std::size_t{1} << 16U;

[[nodiscard]] gltfx_err public_error(const platform::stdin_read_error &failure) noexcept {
    using platform::stdin_read_category;
    switch (failure.category) {
    case stdin_read_category::terminal:
        return gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("stdin_terminal");
    case stdin_read_category::over_ceiling:
        return gltfx_err(gltfx_err_code::limit_exceeded).with_rejected_value("stdin_size");
    case stdin_read_category::out_of_memory:
        return gltfx_err(gltfx_err_code::out_of_memory);
    case stdin_read_category::invalid_argument:
        return gltfx_err(gltfx_err_code::invalid_argument);
    case stdin_read_category::io_failure:
        break;
    }
    return gltfx_err(gltfx_err_code::io_failure).with_os_error_code(failure.os_code);
}

} // namespace

gltfx_rslt<void> read_stdin_pieces(std::uint64_t ceiling, stdin_append_fn append,
                                   void *context) noexcept {
    const auto source = platform::process_stdin_source();
    if (!source) {
        return gltfx_rslt<void>::err(public_error(source.error()));
    }
    const auto status =
        platform::read_to_end(*source, {append, context}, k_stdin_chunk_bytes, ceiling);
    if (!status) {
        return gltfx_rslt<void>::err(public_error(status.error()));
    }
    return gltfx_rslt<void>::ok();
}

} // namespace glintfx::io::detail
