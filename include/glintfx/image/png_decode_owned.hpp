// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <memory>
#include <span>
#include <utility>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/image/png_decode.hpp>

// image/png_decode_owned.hpp - the one-call form of image/png_decode.hpp: it
// asks for the memory itself, decodes into it, and hands the memory over.
//
// HEADER-ONLY, ON PURPOSE (docs/api-conventions.md R5(b)): every byte this
// form asks for is asked for, and given back, by code compiled on YOUR side
// of the library, never inside it. On Windows, memory taken by one C runtime
// and given back to another corrupts the heap. The library itself still asks
// for nothing (image/png_decode.hpp).
// Proved by: png_decode_owned_test (the allocator is replaced in the test
// executable, never inside the library: on success it sees exactly two
// requests, of min_pixels_bytes and of min_scratch_bytes; the working memory
// is given back before the call returns; the pixels are given back by the
// executable's delete[] when the gltfx_png_owned_image dies. On Windows with
// the library built shared, that allocator sees a request only when the
// request runs on your side of the library. On the other targets one
// allocator serves the whole process: the test checks the requests and their
// sizes there, not the side).
//
// MEMORY: the pixels, at the smallest row length (min_pixels_bytes of
// gltfx_png_sizes), and, during the call only, the working memory
// (min_scratch_bytes). Above the limits of `options` it asks for nothing: the
// image is refused first. Within them it asks for the pixels the file
// declares, whatever the size of `file`: a file of a few hundred bytes may
// declare 16384 x 16384 pixels, which is 1 GiB at the default limits. When
// the memory is not there, the call returns out_of_memory, with
// rejected_value() "pixels" or "scratch" as its context: each request is
// made inside a try whose catch takes the failure, and the pixels are owned
// by a std::unique_ptr, which a move never makes ask for memory. One
// exception, in a Debug build of the Microsoft library only (its iterator
// debugging on, the default of its Debug configuration): building that
// context can itself ask for memory inside a function that promised not to
// throw, and without that memory the process ends. It is a known defect of
// this library, the same for every refusal that carries a context
// (docs/api-conventions.md R3; scope decisions 13 and 15).
// Proved by: png_decode_owned_test (a small file that declares an image
// above the limits asks for nothing; one within them asks for the pixels it
// declares; each request, failed on purpose, comes back as out_of_memory by
// its name).

namespace glintfx::image {

// An image decoded by gltfx_png_decode_owned(): its pixels, and what was
// written. Rows are decoded.bytes_per_row bytes long, which here is the
// smallest, min_bytes_per_row. It can be moved, not copied.
struct gltfx_png_owned_image {
    std::unique_ptr<std::byte[]> pixels{};
    // Bytes `pixels` holds: decoded.height * decoded.bytes_per_row.
    std::size_t pixels_bytes = 0;
    gltfx_png_decoded decoded{};
};

// Decodes `file` (the whole PNG file) in `output_format` into memory this
// call asks for, and hands it over. Reads `file` only during this call.
// The refusals, the first that applies wins:
//   - every refusal of gltfx_png_decode_sizes();
//   - out_of_memory, rejected_value() "pixels": the pixels could not be had;
//   - out_of_memory, rejected_value() "scratch": the working memory could
//     not be had;
//   - every refusal of gltfx_png_decode() for the image data.
// On a refusal nothing is handed over, and everything asked for is given
// back before the call returns.
[[nodiscard]] inline gltfx_rslt<gltfx_png_owned_image>
gltfx_png_decode_owned(std::span<const std::byte> file, gltfx_png_output_format output_format,
                       const gltfx_png_read_options &options = {}) noexcept {
    using owned_result = gltfx_rslt<gltfx_png_owned_image>;
    const gltfx_rslt<gltfx_png_sizes> sizes = gltfx_png_decode_sizes(file, output_format, options);
    if (sizes.has_error()) {
        return owned_result::err(sizes.err());
    }
    gltfx_png_owned_image image{};
    std::unique_ptr<std::byte[]> working_memory{};
    try {
        image.pixels = std::unique_ptr<std::byte[]>(new std::byte[sizes.value().min_pixels_bytes]);
    } catch (...) {
        return owned_result::err(
            gltfx_err(gltfx_err_code::out_of_memory).with_rejected_value("pixels"));
    }
    try {
        working_memory =
            std::unique_ptr<std::byte[]>(new std::byte[sizes.value().min_scratch_bytes]);
    } catch (...) {
        return owned_result::err(
            gltfx_err(gltfx_err_code::out_of_memory).with_rejected_value("scratch"));
    }
    image.pixels_bytes = sizes.value().min_pixels_bytes;
    const gltfx_png_destination destination{
        .output_format = output_format,
        .pixels = std::span<std::byte>(image.pixels.get(), image.pixels_bytes),
        .bytes_per_row = sizes.value().min_bytes_per_row,
        .scratch = std::span<std::byte>(working_memory.get(), sizes.value().min_scratch_bytes),
    };
    const gltfx_rslt<gltfx_png_decoded> decoded = gltfx_png_decode(file, destination, options);
    if (decoded.has_error()) {
        return owned_result::err(decoded.err());
    }
    image.decoded = decoded.value();
    return owned_result::ok(std::move(image));
}

} // namespace glintfx::image
