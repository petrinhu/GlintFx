// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/printable_escape_test.cpp - the one escape rule of core/printable_escape.hpp, checked on
// the byte level: each class of byte, the lead-byte table of UTF-8, the cut that keeps units whole,
// and the no-allocation guarantee, which is measured by counting, not assumed.
//
// Pure function, no window, no system call: this test runs on the computer, outside the queue.
//
// The global operator new below is replaced for this whole test binary (one executable per test
// case, see cmake/GlintfxTest.cmake), so the counter sees every heap call the escape could make.
// Every form is replaced, nothrow and sized included, so that the sanitizers see malloc and free
// paired with each other.

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdlib>
#include <new>
#include <span>
#include <string>
#include <string_view>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include "core/printable_escape.hpp"

using glintfx::core::printable_escape;
using glintfx::core::printable_escape_result;

namespace {

std::atomic<std::size_t> g_alloc_count{0};

void *counted_alloc(std::size_t size) noexcept {
    g_alloc_count.fetch_add(1, std::memory_order_relaxed);
    return std::malloc(size != 0 ? size : 1);
}

struct row {
    std::string in;
    std::string want;
};

// Runs the escape over in with a budget of `budget` output bytes, and returns what was written.
std::string run(std::string_view in, std::size_t budget, printable_escape_result &res) {
    std::string out(budget, '\0');
    res = printable_escape(in, std::span<char>(out.data(), out.size()));
    out.resize(res.written);
    return out;
}

} // namespace

void *operator new(std::size_t size) {
    void *p = counted_alloc(size);
    if (p == nullptr) {
        throw std::bad_alloc{};
    }
    return p;
}
void *operator new[](std::size_t size) { return ::operator new(size); }
void *operator new(std::size_t size, const std::nothrow_t & /*tag*/) noexcept {
    return counted_alloc(size);
}
void *operator new[](std::size_t size, const std::nothrow_t & /*tag*/) noexcept {
    return counted_alloc(size);
}
void operator delete(void *p) noexcept { std::free(p); }
void operator delete[](void *p) noexcept { std::free(p); }
void operator delete(void *p, std::size_t /*size*/) noexcept { std::free(p); }
void operator delete[](void *p, std::size_t /*size*/) noexcept { std::free(p); }
void operator delete(void *p, const std::nothrow_t & /*tag*/) noexcept { std::free(p); }
void operator delete[](void *p, const std::nothrow_t & /*tag*/) noexcept { std::free(p); }

// The named escapes for LF, CR and TAB, and the hex escapes for the other bytes below 0x20, DEL and
// NUL.
GLINTFX_TEST(printable_escape_writes_named_and_hex_bytes) {
    const std::string in{'a', '\x1b', 'b', '\n', 'c', '\r', '\t', '\0', '\x7f'};
    printable_escape_result res{};
    const std::string out = run(in, 256, res);

    GLINTFX_CHECK(out == "a\\x1bb\\nc\\r\\t\\x00\\x7f");
    GLINTFX_CHECK(res.consumed);
    GLINTFX_CHECK_EQ(res.written, out.size());
}

// U+0080 to U+009F, and bytes that do not form well-formed UTF-8, one escape per byte.
GLINTFX_TEST(printable_escape_writes_c1_and_malformed_utf8_per_byte) {
    const std::array<row, 9> rows{{
        {std::string{'\xc2', '\x9b'}, "\\xc2\\x9b"},
        {std::string{'\x9b'}, "\\x9b"},
        {std::string{'\xc2', '\x80'}, "\\xc2\\x80"},
        {std::string{'\xc0', '\xaf'}, "\\xc0\\xaf"},
        {std::string{'\xed', '\xa0', '\x80'}, "\\xed\\xa0\\x80"},
        {std::string{'\xf4', '\x90', '\x80', '\x80'}, "\\xf4\\x90\\x80\\x80"},
        {std::string{'\xf5', '\x80'}, "\\xf5\\x80"},
        {std::string{'\xe2', '\x82'}, "\\xe2\\x82"},
        {std::string{'\xe0', '\x80', '\x80'}, "\\xe0\\x80\\x80"},
    }};
    int checked = 0;
    for (const row &r : rows) {
        printable_escape_result res{};
        const std::string out = run(r.in, 256, res);
        GLINTFX_CHECK(out == r.want);
        GLINTFX_CHECK(res.consumed);
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, static_cast<int>(rows.size()));
}

// The code points listed in printable_escape.hpp, written byte by byte.
GLINTFX_TEST(printable_escape_writes_listed_code_points_per_byte) {
    const std::array<row, 8> rows{{
        {std::string{'\xe2', '\x80', '\xae'}, "\\xe2\\x80\\xae"}, // U+202E
        {std::string{'\xe2', '\x81', '\xa6'}, "\\xe2\\x81\\xa6"}, // U+2066
        {std::string{'\xe2', '\x81', '\xa9'}, "\\xe2\\x81\\xa9"}, // U+2069
        {std::string{'\xe2', '\x80', '\x8f'}, "\\xe2\\x80\\x8f"}, // U+200F
        {std::string{'\xe2', '\x80', '\x8e'}, "\\xe2\\x80\\x8e"}, // U+200E
        {std::string{'\xe2', '\x80', '\xa8'}, "\\xe2\\x80\\xa8"}, // U+2028
        {std::string{'\xe2', '\x80', '\xa9'}, "\\xe2\\x80\\xa9"}, // U+2029
        {std::string{'\xd8', '\x9c'}, "\\xd8\\x9c"},              // U+061C
    }};
    int checked = 0;
    for (const row &r : rows) {
        printable_escape_result res{};
        const std::string out = run(r.in, 256, res);
        GLINTFX_CHECK(out == r.want);
        GLINTFX_CHECK(res.consumed);
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, static_cast<int>(rows.size()));
}

// Printable ASCII, the backslash, and well-formed text outside the list pass byte for byte.
GLINTFX_TEST(printable_escape_passes_printable_and_other_utf8_unchanged) {
    const std::array<std::string, 4> rows{{
        "título-ação/שלום/日本.png",
        R"(C:\Users\a.png)",
        "emoji \xf0\x9f\x98\x80 ok",
        "\\x1b literal stays",
    }};
    int checked = 0;
    for (const std::string &in : rows) {
        printable_escape_result res{};
        const std::string out = run(in, 256, res);
        GLINTFX_CHECK(out == in);
        GLINTFX_CHECK(res.consumed);
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, static_cast<int>(rows.size()));
}

// The budget counts output bytes, and a unit is written whole or not at all.
// Text already escaped (the path an error carries) passes through unchanged, and a cut never splits
// one of its escapes: \n, \r, \t and lowercase \xHH are each one unit.
GLINTFX_TEST(printable_escape_passes_written_escapes_whole) {
    const std::string written = "a\\x1bb\\rc\\nd\\te";
    std::array<char, 64> out{};
    const printable_escape_result whole = printable_escape(written, out);
    GLINTFX_CHECK(whole.consumed);
    GLINTFX_CHECK(std::string_view(out.data(), whole.written) == written);

    std::array<char, 5> small{};
    const printable_escape_result cut = printable_escape("a\\x1bb", small);
    GLINTFX_CHECK(!cut.consumed);
    GLINTFX_CHECK(std::string_view(small.data(), cut.written) == "a\\x1b");
}

GLINTFX_TEST(printable_escape_cut_never_splits_a_unit) {
    struct cut {
        std::string in;
        std::size_t budget = 0;
        std::string want;
        bool consumed = false;
    };
    const std::array<cut, 6> rows{{
        {std::string{'x', '\xc3', '\xa9', 'y'}, 2, "x", false},         // e-acute does not fit
        {std::string{'\xc3', '\xa9'}, 1, "", false},                    // one byte of a character
        {std::string{'\x1b', 'c'}, 3, "", false},                       // escape needs 4
        {std::string{'\x1b', 'c'}, 4, "\\x1b", false},                  // the letter is left out
        {std::string{'a', '\xe2', '\x80', '\xae'}, 8, "a\\xe2", false}, // cut between two escapes
        {std::string{'\xe2', '\x80', '\xae'}, 12, "\\xe2\\x80\\xae", true}, // exact fit
    }};
    int checked = 0;
    for (const cut &c : rows) {
        printable_escape_result res{};
        const std::string out = run(c.in, c.budget, res);
        GLINTFX_CHECK(out == c.want);
        GLINTFX_CHECK_EQ(res.written, out.size());
        GLINTFX_CHECK(res.consumed == c.consumed);
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, static_cast<int>(rows.size()));
}

// The escape never touches the heap, for every class of byte at once.
GLINTFX_TEST(printable_escape_never_allocates) {
    const std::string in = std::string{'\x1b', 'a',    '\xc3', '\xa9', '\xe2', '\x80',
                                       '\xae', '\x9b', '\xc0', '\n',   '\0'};
    std::array<char, 256> out{};

    const std::size_t before = g_alloc_count.load(std::memory_order_relaxed);
    const printable_escape_result res =
        printable_escape(in, std::span<char>(out.data(), out.size()));
    const std::size_t after = g_alloc_count.load(std::memory_order_relaxed);

    GLINTFX_CHECK(res.consumed);
    GLINTFX_CHECK_EQ(after - before, std::size_t{0});
}
