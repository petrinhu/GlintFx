// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <span>
#include <vector>

#include "glintfx/image/png_decode.hpp"

#include "harness/check.hpp"
#include "harness/png_decode_kit.hpp"
#include "harness/test_registry.hpp"

// png_decode_no_alloc_test.cpp - IMG-PNG, the memory the decode asks for. This file replaces the
// global operator new, so it is its own binary: the counting covers only what the decode calls do.
// A successful size or decode asks for no memory (the caller gives every byte); a refusal with
// memory unavailable still gives its code (the caller's buffers are the only ones used).

namespace {

namespace image = glintfx::image;
using glintfx::test_support::decode_kit_all;
using glintfx::test_support::kit_file;
using glintfx::test_support::kit_options;
using glintfx::test_support::png_decode_fixture;

std::size_t g_allocations = 0;
bool g_counting = false;
bool g_fail_allocations = false;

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

} // namespace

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

// P-01: sizes and the texture view of a successful record ask for no memory.
GLINTFX_TEST(decode_sizes_and_view_ask_for_no_memory) {
    const png_decode_fixture *record = nullptr;
    for (const auto *candidate : decode_kit_all()) {
        if (candidate->refusal == "ok" && candidate->options == "default") {
            record = candidate;
            break;
        }
    }
    GLINTFX_CHECK(record != nullptr);
    std::vector<std::byte> pixels(std::size_t{record->height} * record->width * 4);
    std::vector<std::byte> scratch(65536);
    g_allocations = 0;
    g_counting = true;
    const auto sizes = image::gltfx_png_decode_sizes(
        kit_file(*record), image::gltfx_png_output_format::rgba8, kit_options(*record));
    const image::gltfx_png_destination destination{image::gltfx_png_output_format::rgba8, pixels,
                                                   std::size_t{record->width} * 4, scratch};
    const auto decoded =
        image::gltfx_png_decode(kit_file(*record), destination, kit_options(*record));
    const bool view_ok =
        decoded.has_value() && image::gltfx_png_texture_view(decoded.value(), pixels).has_value();
    g_counting = false;
    GLINTFX_CHECK(sizes.has_value());
    GLINTFX_CHECK(decoded.has_value());
    GLINTFX_CHECK(view_ok);
    GLINTFX_CHECK(g_allocations == 0);
}

// P-02: a refusal with memory unavailable still gives its code and its token.
GLINTFX_TEST(refusal_without_memory_degrades_to_code_alone) {
    const png_decode_fixture *record = nullptr;
    for (const auto *candidate : decode_kit_all()) {
        if (candidate->refusal.substr(0, 13) == "parse_failure") {
            record = candidate;
            break;
        }
    }
    GLINTFX_CHECK(record != nullptr);
    std::vector<std::byte> pixels(1024);
    std::vector<std::byte> scratch(65536);
    const image::gltfx_png_destination destination{image::gltfx_png_output_format::rgba8, pixels,
                                                   std::size_t{4} * 4, scratch};
    g_fail_allocations = true;
    const auto result =
        image::gltfx_png_decode(kit_file(*record), destination, kit_options(*record));
    g_fail_allocations = false;
    GLINTFX_CHECK(!result.has_value());
    GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::parse_failure);
}
