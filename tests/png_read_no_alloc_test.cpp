// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <span>

#include "glintfx/image/png_color.hpp"
#include "glintfx/image/png_info.hpp"
#include "glintfx/image/png_text.hpp"

#include "harness/check.hpp"
#include "harness/png_chunk_builder.hpp"
#include "harness/test_registry.hpp"

// png_read_no_alloc_test.cpp - IMG-PNG-CHUNKS, the memory the readers ask for (image/png_info.hpp,
// WHATEVER THE BYTES). This file replaces the global operator new, so it is its own test binary:
// the counting covers only what the readers do. A successful read asks for no memory: every kept
// chunk is a view into the file, and the caller's span takes the text. A refused read whose context
// cannot be allocated still gives the code.

namespace {

namespace image = glintfx::image;
using glintfx::test_support::png_builder_append_chunk;
using glintfx::test_support::png_builder_ihdr_data;
using glintfx::test_support::png_builder_signature;
using glintfx::test_support::png_bytes;

std::size_t g_allocations = 0;
bool g_counting = false;
bool g_fail_allocations = false;

// The one allocation hook of the file: counts while counting is on, and throws when a refusal is
// being tested with memory unavailable.
void *allocate_or_throw(std::size_t size) {
    if (g_counting) {
        ++g_allocations;
    }
    if (g_fail_allocations) {
        throw std::bad_alloc{};
    }
    void *block = std::malloc(size == 0 ? 1 : size);
    if (block == nullptr) {
        throw std::bad_alloc{};
    }
    return block;
}

// A file with every chunk the readers keep or read, in a valid order, for an RGB image of 2 by 2.
png_bytes every_block_file() {
    auto file = png_builder_signature();
    png_builder_append_chunk(file, "IHDR", png_builder_ihdr_data(2, 2, 8, 2));
    png_builder_append_chunk(file, "cICP",
                             png_bytes{std::byte{1}, std::byte{13}, std::byte{0}, std::byte{1}});
    png_builder_append_chunk(file, "sRGB", png_bytes{std::byte{0}});
    png_builder_append_chunk(file, "gAMA", png_bytes(4, std::byte{0}));
    png_builder_append_chunk(file, "cHRM", png_bytes(32, std::byte{0}));
    png_builder_append_chunk(file, "sBIT", png_bytes{std::byte{8}, std::byte{8}, std::byte{8}});
    png_builder_append_chunk(file, "mDCV", png_bytes(24, std::byte{0}));
    png_builder_append_chunk(file, "cLLI", png_bytes(8, std::byte{0}));
    png_builder_append_chunk(file, "tRNS", png_bytes(6, std::byte{0}));
    png_builder_append_chunk(file, "bKGD", png_bytes(6, std::byte{0}));
    png_builder_append_chunk(file, "pHYs", png_bytes(9, std::byte{0}));
    png_builder_append_chunk(file, "tEXt", png_bytes{std::byte{'k'}, std::byte{0}, std::byte{'v'}});
    png_builder_append_chunk(file, "IDAT", std::array<std::byte, 1>{std::byte{0}});
    png_builder_append_chunk(file, "IEND", {});
    return file;
}

} // namespace

// Replaces the global allocation, so a read that allocates is counted by this file alone.
void *operator new(std::size_t size) { return allocate_or_throw(size); }
// The nothrow form is replaced too: the library allocates its error context with it. Without this,
// a sanitizer build (ASan) serves that call itself, the injected failure never happens, and the
// block it does hand out is later released with free(): an alloc-dealloc mismatch.
void *operator new(std::size_t size, const std::nothrow_t &) noexcept {
    try {
        return allocate_or_throw(size);
    } catch (const std::bad_alloc &) {
        return nullptr;
    }
}
void operator delete(void *block) noexcept { std::free(block); }
void operator delete(void *block, std::size_t) noexcept { std::free(block); }
void operator delete(void *block, const std::nothrow_t &) noexcept { std::free(block); }

// P-50: a successful read of a file with every block asks for no memory, for any of the three
// readers.
GLINTFX_TEST(reads_ask_for_no_memory_on_success) {
    const auto file = every_block_file();
    std::array<image::gltfx_png_text, 4> text;

    g_allocations = 0;
    g_counting = true;
    const auto info = image::gltfx_png_read_info(file);
    const auto color = image::gltfx_png_read_color(file);
    const auto texts = image::gltfx_png_read_text(file, text);
    g_counting = false;

    GLINTFX_CHECK(info.has_value());
    GLINTFX_CHECK(color.has_value());
    GLINTFX_CHECK(texts.has_value());
    GLINTFX_CHECK_EQ(g_allocations, std::size_t{0});
}

// A refused read with the context unable to allocate keeps the code and nothing else: the token is
// empty and the byte offset is zero, since both live in the context that could not be made (see
// src/core/err.cpp, ensure_context). The reader and gltfx_err are compiled into this executable
// (tests/CMakeLists.txt, png_read_no_alloc_test), so the injected failure reaches ensure_context on
// every system and in both the shared and the static build. Before that, the shared Windows leg
// allocated the context inside the DLL's own CRT, past this override, and reported a rejected value
// that the Linux leg did not: the observable was not the same, so the mechanism was made the same.
GLINTFX_TEST(read_refusal_without_memory_degrades_to_code_alone) {
    auto file = png_builder_signature();
    png_builder_append_chunk(file, "IHDR", png_builder_ihdr_data(9000, 1, 8, 2));
    png_builder_append_chunk(file, "IEND", {});
    image::gltfx_png_read_options small{};
    small.max_width = 100;

    g_fail_allocations = true;
    const auto result = image::gltfx_png_read_info(file, small);
    g_fail_allocations = false;

    GLINTFX_CHECK(result.has_error());
    if (result.has_error()) {
        GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::limit_exceeded);
        GLINTFX_CHECK(result.err().rejected_value().empty());
        GLINTFX_CHECK_EQ(result.err().byte_offset(), std::uint64_t{0});
    }
}
