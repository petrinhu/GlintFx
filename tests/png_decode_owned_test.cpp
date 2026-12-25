// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// png_decode_owned_test.cpp - IMG-PNG-LOAD, gltfx_png_decode_owned() (image/png_decode_owned.hpp):
// the one-call form that asks for its memory on the consumer's side. The oracle of each case is the
// column "Oraculo" of the P- rows of docs/auditoria-api-png.md (Apendice A), never the output of
// the form itself: the requests are counted by the replacement of the global operator new in this
// executable (harness/png_alloc_counter.cpp), and the sizes come from gltfx_png_decode_sizes(),
// called BEFORE the counting starts.
//
// Cases: P-62 (owned_success_asks_twice_on_the_executable_side,
// owned_scratch_given_back_before_return, owned_pixels_freed_by_the_executable,
// owned_allocation_failures_by_name), P-63 (owned_above_limits_asks_for_nothing,
// owned_within_limits_asks_for_declared_pixels), P-64 (owned_image_shape_and_move_only), P-65
// (owned_refusals_in_order_and_nothing_kept).
//
// DECLARED: on the Windows shared build, the replacement sees only the requests made on this side
// of the library (the form is header-only, so every request is on this side: the case runs there
// too, and must not be skipped). On the other targets one allocator serves the process: the case
// proves the requests and their sizes, not the side. Under AddressSanitizer, its own operator new
// wins over this one, so the cases that FORCE a failure are declared not applicable there, and
// counted apart (GL-40).

#include <cstddef>
#include <cstdint>
#include <print>
#include <span>
#include <type_traits>
#include <utility>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/image/png_decode.hpp>
#include <glintfx/image/png_decode_owned.hpp>

#include "harness/check.hpp"
#include "harness/png_alloc_counter.hpp"
#include "harness/png_one_call_files.hpp"
#include "harness/test_registry.hpp"

namespace {

using glintfx::image::gltfx_png_decode_owned;
using glintfx::image::gltfx_png_decode_sizes;
using glintfx::image::gltfx_png_output_format;
using glintfx::image::gltfx_png_owned_image;
using glintfx::image::gltfx_png_read_options;
using glintfx::test::png_alloc::request_log;

template <typename array_type> std::span<const std::byte> bytes_of(const array_type &array) {
    return std::span<const std::byte>(array.data(), array.size());
}

// The sizes of `file`, asked for before any count starts: the oracle's own numbers come from the
// header.
glintfx::image::gltfx_png_sizes sizes_before_counting(std::span<const std::byte> file) {
    const auto sizes = gltfx_png_decode_sizes(file, gltfx_png_output_format::rgba8);
    GLINTFX_CHECK(sizes.has_value());
    return sizes.value();
}

// ASan declares the cases that FORCE a failure not applicable: its own operator new wins over this
// one.
bool asan_declared_not_applicable() {
#if defined(__SANITIZE_ADDRESS__)
    return true;
#else
    return false;
#endif
}

} // namespace

// P-62: no-failure path asks for exactly two arrays, of the declared sizes, on the executable side.
GLINTFX_TEST(owned_success_asks_twice_on_the_executable_side) {
    const auto file = bytes_of(glintfx::test::png_files::k_good_png);
    const auto sizes = sizes_before_counting(file);
    glintfx::test::png_alloc::start(0);
    const auto decoded = gltfx_png_decode_owned(file, gltfx_png_output_format::rgba8);
    glintfx::test::png_alloc::stop();
    GLINTFX_CHECK(decoded.has_value());
    const request_log log = glintfx::test::png_alloc::requests();
    GLINTFX_CHECK_EQ(glintfx::test::png_alloc::array_count(log), std::size_t{2});
    GLINTFX_CHECK_EQ(glintfx::test::png_alloc::array_size(log, 0), sizes.min_pixels_bytes);
    GLINTFX_CHECK_EQ(glintfx::test::png_alloc::array_size(log, 1), sizes.min_scratch_bytes);
}

// P-62: the working memory is given back before the call returns; the pixels are not.
GLINTFX_TEST(owned_scratch_given_back_before_return) {
    const auto file = bytes_of(glintfx::test::png_files::k_good_png);
    (void)sizes_before_counting(file);
    glintfx::test::png_alloc::start(0);
    auto decoded = gltfx_png_decode_owned(file, gltfx_png_output_format::rgba8);
    const std::size_t deletes_at_return = glintfx::test::png_alloc::array_deletes();
    glintfx::test::png_alloc::stop();
    GLINTFX_CHECK(decoded.has_value());
    GLINTFX_CHECK_EQ(deletes_at_return, std::size_t{1});
    GLINTFX_CHECK(decoded.value().pixels != nullptr);
}

// P-62: the pixels are given back by the executable's delete[] when the image dies.
GLINTFX_TEST(owned_pixels_freed_by_the_executable) {
    const auto file = bytes_of(glintfx::test::png_files::k_good_png);
    (void)sizes_before_counting(file);
    glintfx::test::png_alloc::start(0);
    {
        const auto decoded = gltfx_png_decode_owned(file, gltfx_png_output_format::rgba8);
        GLINTFX_CHECK(decoded.has_value());
    }
    glintfx::test::png_alloc::stop();
    GLINTFX_CHECK_EQ(glintfx::test::png_alloc::array_deletes(), std::size_t{2});
    GLINTFX_CHECK_EQ(glintfx::test::png_alloc::scalar_deletes(), std::size_t{0});
}

// P-62 and P-63: each request, failed on purpose, comes back as out_of_memory with its name.
GLINTFX_TEST(owned_allocation_failures_by_name) {
    if (asan_declared_not_applicable()) {
        std::println(
            "owned_allocation_failures_by_name: not applicable under AddressSanitizer (declared)");
        return;
    }
    const auto file = bytes_of(glintfx::test::png_files::k_good_png);
    (void)sizes_before_counting(file);

    glintfx::test::png_alloc::start(1);
    const auto pixels_failed = gltfx_png_decode_owned(file, gltfx_png_output_format::rgba8);
    glintfx::test::png_alloc::stop();
    GLINTFX_CHECK(pixels_failed.has_error());
    GLINTFX_CHECK(pixels_failed.err().code() == glintfx::gltfx_err_code::out_of_memory);
    GLINTFX_CHECK(pixels_failed.err().rejected_value() == "pixels");
    GLINTFX_CHECK_EQ(glintfx::test::png_alloc::array_count(glintfx::test::png_alloc::requests()),
                     std::size_t{1});

    glintfx::test::png_alloc::start(2);
    const auto scratch_failed = gltfx_png_decode_owned(file, gltfx_png_output_format::rgba8);
    const std::size_t deletes_after_failure = glintfx::test::png_alloc::array_deletes();
    glintfx::test::png_alloc::stop();
    GLINTFX_CHECK(scratch_failed.has_error());
    GLINTFX_CHECK(scratch_failed.err().code() == glintfx::gltfx_err_code::out_of_memory);
    GLINTFX_CHECK(scratch_failed.err().rejected_value() == "scratch");
    // The pixels taken before the failure are given back before the call returns.
    GLINTFX_CHECK_EQ(deletes_after_failure, std::size_t{1});
}

// P-63: a file declaring an image above the limits is refused before any request.
GLINTFX_TEST(owned_above_limits_asks_for_nothing) {
    const auto file = bytes_of(glintfx::test::png_files::k_bomb_png);
    glintfx::test::png_alloc::start(0);
    const auto decoded = gltfx_png_decode_owned(file, gltfx_png_output_format::rgba8);
    glintfx::test::png_alloc::stop();
    GLINTFX_CHECK(decoded.has_error());
    GLINTFX_CHECK(decoded.err().code() == glintfx::gltfx_err_code::limit_exceeded);
    GLINTFX_CHECK_EQ(glintfx::test::png_alloc::array_count(glintfx::test::png_alloc::requests()),
                     std::size_t{0});
}

// P-63: within the limits, the request is for the pixels the file declares.
GLINTFX_TEST(owned_within_limits_asks_for_declared_pixels) {
    const auto file = bytes_of(glintfx::test::png_files::k_good_png);
    const auto sizes = sizes_before_counting(file);
    glintfx::test::png_alloc::start(0);
    const auto decoded =
        gltfx_png_decode_owned(file, gltfx_png_output_format::rgba8, gltfx_png_read_options{});
    glintfx::test::png_alloc::stop();
    GLINTFX_CHECK(decoded.has_value());
    const request_log log = glintfx::test::png_alloc::requests();
    GLINTFX_CHECK(glintfx::test::png_alloc::array_count(log) >= 1);
    // The declared pixels: width x height x 4 bytes of RGBA8, at the smallest row length.
    GLINTFX_CHECK_EQ(sizes.width * sizes.height * std::uint32_t{4}, std::uint32_t{4});
    GLINTFX_CHECK_EQ(glintfx::test::png_alloc::array_size(log, 0), sizes.min_pixels_bytes);
}

// P-64: the shape of the image (pixels_bytes = height * bytes_per_row), move-only, nothrow move.
GLINTFX_TEST(owned_image_shape_and_move_only) {
    static_assert(std::is_nothrow_move_constructible_v<gltfx_png_owned_image>);
    static_assert(!std::is_copy_constructible_v<gltfx_png_owned_image>);
    static_assert(!std::is_copy_assignable_v<gltfx_png_owned_image>);
    const auto file = bytes_of(glintfx::test::png_files::k_good_png);
    auto decoded = gltfx_png_decode_owned(file, gltfx_png_output_format::rgba8);
    GLINTFX_CHECK(decoded.has_value());
    gltfx_png_owned_image image = std::move(decoded.value());
    GLINTFX_CHECK_EQ(image.pixels_bytes,
                     static_cast<std::size_t>(image.decoded.height) * image.decoded.bytes_per_row);
    GLINTFX_CHECK(image.pixels != nullptr);
    const std::byte *const pixels_before_move = image.pixels.get();
    gltfx_png_owned_image moved = std::move(image);
    GLINTFX_CHECK(moved.pixels.get() == pixels_before_move);
    GLINTFX_CHECK(moved.pixels_bytes != 0);
}

// P-65: the refusals, in order; on a refusal nothing is handed over and every request is given
// back.
GLINTFX_TEST(owned_refusals_in_order_and_nothing_kept) {
    // A refusal of the sizes call asks for nothing.
    const auto bad_signature = bytes_of(glintfx::test::png_files::k_bad_signature_png);
    glintfx::test::png_alloc::start(0);
    const auto refused_sizes =
        gltfx_png_decode_owned(bad_signature, gltfx_png_output_format::rgba8);
    glintfx::test::png_alloc::stop();
    GLINTFX_CHECK(refused_sizes.has_error());
    GLINTFX_CHECK_EQ(glintfx::test::png_alloc::array_count(glintfx::test::png_alloc::requests()),
                     std::size_t{0});
    GLINTFX_CHECK_EQ(glintfx::test::png_alloc::array_deletes(), std::size_t{0});

    // A refusal of the decode, after both requests, gives both back: requests equal deletes.
    const auto damaged = bytes_of(glintfx::test::png_files::k_damaged_zlib_png);
    glintfx::test::png_alloc::start(0);
    const auto refused_decode = gltfx_png_decode_owned(damaged, gltfx_png_output_format::rgba8);
    const std::size_t requests_made =
        glintfx::test::png_alloc::array_count(glintfx::test::png_alloc::requests());
    const std::size_t deletes_made = glintfx::test::png_alloc::array_deletes();
    glintfx::test::png_alloc::stop();
    GLINTFX_CHECK(refused_decode.has_error());
    // Both pixels and working memory were asked for (the sizes call accepted the header), and both
    // are given back.
    GLINTFX_CHECK_EQ(requests_made, std::size_t{2});
    GLINTFX_CHECK_EQ(deletes_made, std::size_t{2});
    GLINTFX_CHECK_EQ(glintfx::test::png_alloc::scalar_deletes(), std::size_t{0});
}
