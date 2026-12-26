// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdlib>
#include <new>
#include <string_view>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>

#include "core/argument_list.hpp"
#include "core/utf16_to_utf8.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// utf8_arguments_alloc_failure_test.cpp - APP-MAIN 1 (criterion 10 of the w9 plan, CTO order of
// 12/12/2026, GL-22 and docs/api-conventions.md R3): the conversion of the program's arguments is
// noexcept, and when the heap refuses it, it returns out_of_memory, never std::terminate().
//
// Same technique as tests/loop_open_alloc_failure_test.cpp: this TU's own operator new overrides
// force the refusal, and the test first proves the override was actually reached.
//
// RED, SEEN: before argument_list_from_utf16() existed, this file failed to compile at the call
// below (no such function in core/utf16_to_utf8.hpp).

namespace {

bool g_force_alloc_failure = false;
std::size_t g_override_new_call_count = 0;

struct one_argument {
    std::u16string_view items[1];
};

std::u16string_view one_at(const void *context, std::size_t index) noexcept {
    return static_cast<const one_argument *>(context)->items[index];
}

} // namespace

void *operator new(std::size_t size) {
    ++g_override_new_call_count;
    if (g_force_alloc_failure) {
        throw std::bad_alloc();
    }
    if (void *p = std::malloc(size); p != nullptr) {
        return p;
    }
    throw std::bad_alloc();
}

void *operator new(std::size_t size, const std::nothrow_t & /*tag*/) noexcept {
    ++g_override_new_call_count;
    if (g_force_alloc_failure) {
        return nullptr;
    }
    return std::malloc(size);
}

void *operator new[](std::size_t size) { return operator new(size); }

void *operator new[](std::size_t size, const std::nothrow_t &tag) noexcept {
    return operator new(size, tag);
}

void operator delete(void *p) noexcept { std::free(p); }

void operator delete(void *p, std::size_t /*size*/) noexcept { std::free(p); }

void operator delete(void *p, const std::nothrow_t & /*tag*/) noexcept { std::free(p); }

void operator delete[](void *p) noexcept { std::free(p); }

void operator delete[](void *p, std::size_t /*size*/) noexcept { std::free(p); }

GLINTFX_TEST(utf8_arguments_degrade_to_out_of_memory_when_the_heap_refuses) {
    const one_argument list{{u"a\u00E7\u00E3o"}};
    const glintfx::core::utf16_argument_source source{&list, &one_at};
    const std::size_t calls_before = g_override_new_call_count;
    g_force_alloc_failure = true;
    const auto converted = glintfx::core::argument_list_from_utf16(1, source);
    g_force_alloc_failure = false;

    // The forcing mechanism reached the allocator; a failure here means the override did not
    // work on this platform, not that the library mishandled a real refusal.
    GLINTFX_CHECK(g_override_new_call_count > calls_before);
    GLINTFX_CHECK(converted.has_error());
    GLINTFX_CHECK(converted.err().code() == glintfx::gltfx_err_code::out_of_memory);
}

GLINTFX_TEST(utf8_arguments_succeed_with_a_healthy_heap) {
    const one_argument list{{u"a\u00E7\u00E3o"}};
    const glintfx::core::utf16_argument_source source{&list, &one_at};
    const auto converted = glintfx::core::argument_list_from_utf16(1, source);
    GLINTFX_CHECK(converted.has_value());
    GLINTFX_CHECK(converted.value().views()[0] == std::string_view("a\xC3\xA7\xC3\xA3o"));
}

// A lone surrogate is refused before any allocation: the counter must not move.
GLINTFX_TEST(lone_surrogate_is_refused_before_allocating) {
    const one_argument list{{u"\xD800"}};
    const glintfx::core::utf16_argument_source source{&list, &one_at};
    const std::size_t calls_before = g_override_new_call_count;
    const auto converted = glintfx::core::argument_list_from_utf16(1, source);
    GLINTFX_CHECK(converted.has_error());
    GLINTFX_CHECK(converted.err().code() == glintfx::gltfx_err_code::invalid_argument);
    GLINTFX_CHECK(g_override_new_call_count == calls_before);
}
