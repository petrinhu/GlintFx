// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <string_view>
#include <utility>
#include <vector>

#include <glintfx/core/err.hpp>
#include <glintfx/image/png_decode.hpp>
#include <glintfx/image/png_decode_owned.hpp>
#include <glintfx/platform/asset/file.hpp>

// platform/asset/png_file.hpp - a PNG file on disk to decoded pixels, in one
// call: gltfx_load_file_bytes() (file.hpp) reads the whole file into memory,
// and gltfx_png_decode_owned() (image/png_decode_owned.hpp) decodes it.
//
// MEMORY: the whole file is read first, whatever its size, and stays in
// memory until the decode ends. The limits of `options` bound the pixels,
// never the file: load only files whose size you accept, or read the file
// yourself and call image/png_decode.hpp.
//
// HEADER-ONLY, for the reason file.hpp and image/png_decode_owned.hpp give:
// every byte this call asks for is asked for, and given back, on your side
// of the library, because on Windows memory taken by one C runtime and given
// back to another corrupts the heap.
//
// A DEBUG BUILD OF THE MICROSOFT LIBRARY: the file is read by
// gltfx_load_file_bytes(), which hands its bytes over in a std::vector. With
// the iterator debugging of that library on (the default of its Debug
// configuration), moving a std::vector can ask for memory inside a function
// that promised not to throw, and without that memory the process ends. The
// read of file.hpp is a known site of that kind, tracked by the project in
// the noexcept-allocation baseline of `noexcept_alloc_test`, and this call
// inherits it. The decode
// that follows asks for its memory as image/png_decode_owned.hpp says.

// EXPERIMENTAL. This header is installed and usable, but it is outside
// the framework's versioning and compatibility promises: its functions
// and types may change, or be removed, in any later release, without a
// MAJOR version bump (MAJOR is the first of the four numbers of a release).

namespace glintfx::asset {

// Reads the file at `path` and decodes it in `output_format`. The refusals,
// the first that applies wins:
//   - every refusal of gltfx_load_file_bytes() (file.hpp): not_found,
//     invalid_argument, io_failure, out_of_memory;
//   - every refusal of gltfx_png_decode_owned().
// Every error carries `path` in path(), the PNG ones too, attached at best:
// when the memory to attach it is not there, the error keeps its code and
// whatever context it already had, which can leave path() empty.
// Proved by: png_load_file_test (a real file in a scratch folder: a success,
// a missing file, a damaged PNG with its path, a file that declares an image
// above the limits, refused before the pixels are asked for, and the request
// for the pixels failed on purpose, back as out_of_memory "pixels" with the
// path).
[[nodiscard]] inline gltfx_rslt<image::gltfx_png_owned_image>
gltfx_png_load_file(std::string_view path, image::gltfx_png_output_format output_format,
                    const image::gltfx_png_read_options &options = {}) noexcept {
    using owned_result = gltfx_rslt<image::gltfx_png_owned_image>;
    const gltfx_rslt<std::vector<std::byte>> file_bytes = gltfx_load_file_bytes(path);
    if (file_bytes.has_error()) {
        gltfx_err failure = file_bytes.err();
        failure.with_path(path);
        return owned_result::err(std::move(failure));
    }
    owned_result decoded =
        image::gltfx_png_decode_owned(file_bytes.value(), output_format, options);
    if (decoded.has_error()) {
        gltfx_err failure = decoded.err();
        failure.with_path(path);
        return owned_result::err(std::move(failure));
    }
    return decoded;
}

} // namespace glintfx::asset
