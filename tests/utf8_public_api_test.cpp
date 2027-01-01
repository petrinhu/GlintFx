// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <initializer_list>
#include <string>
#include <string_view>
#include <type_traits>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include <glintfx/core/text/utf8.hpp>

// utf8_public_api_test.cpp - PUBLIC-UTF8-CHECK (W9): proves the public UTF-8 check
// glintfx::gltfx_utf8_is_valid and glintfx::gltfx_utf8_validate against the RFC 3629 table.
//
// The oracle is an encoder written in this file from RFC 3629 section 3 (Table 3-7 of Unicode).
// It never calls the implementation and it never comes from a port of Kuhn's utf8_check.c, which
// refuses the noncharacters that Unicode Corrigendum #9 accepts. Every "invalid" vector below is
// spelled as explicit bytes, never as a string literal, so the compiler cannot re-encode it.

namespace {

std::string bytes(std::initializer_list<unsigned char> list) {
    return std::string(list.begin(), list.end());
}

// RFC 3629 section 3: the shortest form of a scalar value. Surrogates are not scalar values and
// are never passed here by the enumerations below.
std::string encode_scalar(char32_t cp) {
    if (cp < 0x80) {
        return bytes({static_cast<unsigned char>(cp)});
    }
    if (cp < 0x800) {
        return bytes({static_cast<unsigned char>(0xC0 | (cp >> 6)),
                      static_cast<unsigned char>(0x80 | (cp & 0x3F))});
    }
    if (cp < 0x10000) {
        return bytes({static_cast<unsigned char>(0xE0 | (cp >> 12)),
                      static_cast<unsigned char>(0x80 | ((cp >> 6) & 0x3F)),
                      static_cast<unsigned char>(0x80 | (cp & 0x3F))});
    }
    return bytes({static_cast<unsigned char>(0xF0 | (cp >> 18)),
                  static_cast<unsigned char>(0x80 | ((cp >> 12) & 0x3F)),
                  static_cast<unsigned char>(0x80 | ((cp >> 6) & 0x3F)),
                  static_cast<unsigned char>(0x80 | (cp & 0x3F))});
}

bool is_surrogate(char32_t cp) { return cp >= 0xD800 && cp <= 0xDFFF; }

// The public check must agree with the definition in both directions, for every input.
bool both_functions_agree(std::string_view text) {
    const auto check = glintfx::gltfx_utf8_validate(text);
    return glintfx::gltfx_utf8_is_valid(text) == (check.valid_up_to == text.size());
}

} // namespace

// AC1: the declarations carry noexcept, and the result type is a plain value.
static_assert(noexcept(glintfx::gltfx_utf8_is_valid(std::string_view{})));
static_assert(noexcept(glintfx::gltfx_utf8_validate(std::string_view{})));
static_assert(std::is_trivially_copyable_v<glintfx::gltfx_utf8_check>);

// AC3: the empty text and the embedded NUL are valid, and NUL is not detected as an error.
GLINTFX_TEST(empty_text_is_valid_with_position_at_zero) {
    GLINTFX_CHECK(glintfx::gltfx_utf8_is_valid(std::string_view{}));
    const auto check = glintfx::gltfx_utf8_validate(std::string_view{});
    GLINTFX_CHECK(check.valid_up_to == 0);
    GLINTFX_CHECK(!check.truncated);
}

GLINTFX_TEST(embedded_nul_is_valid) {
    const std::string_view nul{"\0", 1};
    GLINTFX_CHECK(glintfx::gltfx_utf8_is_valid(nul));
    GLINTFX_CHECK(glintfx::gltfx_utf8_validate(nul).valid_up_to == 1);
}

// The NUL is valid and does not end the text: the bytes after it are checked like any others.
GLINTFX_TEST(bytes_after_embedded_nul_are_still_checked) {
    // (a) valid bytes after the NUL: "A" NUL U+00E9, and NUL U+20AC.
    const std::string valid_after_nul[] = {
        bytes({0x41, 0x00, 0xC3, 0xA9}),
        bytes({0x00, 0xE2, 0x82, 0xAC}),
    };
    for (const auto &text : valid_after_nul) {
        GLINTFX_CHECK(glintfx::gltfx_utf8_is_valid(text));
        GLINTFX_CHECK(glintfx::gltfx_utf8_validate(text).valid_up_to == text.size());
    }
    // (b) an invalid byte after the NUL: "A" NUL 80, refused at index 2.
    const std::string refused_after_nul = bytes({0x41, 0x00, 0x80});
    GLINTFX_CHECK(!glintfx::gltfx_utf8_is_valid(refused_after_nul));
    GLINTFX_CHECK(glintfx::gltfx_utf8_validate(refused_after_nul).valid_up_to == 2);
}

// AC2, refused: each vector is one malformed form named by the order.
GLINTFX_TEST(refused_vectors_are_not_valid) {
    const std::string refused[] = {
        bytes({0xC0, 0x80}),                         // overlong NUL, two bytes
        bytes({0xC1, 0xBF}),                         // overlong, lead byte C1 is never legal
        bytes({0xE0, 0x80, 0x80}),                   // overlong three bytes
        bytes({0xE0, 0x9F, 0xBF}),                   // overlong, just under U+0800
        bytes({0xF0, 0x80, 0x80, 0x80}),             // overlong four bytes
        bytes({0xF0, 0x8F, 0xBF, 0xBF}),             // overlong, just under U+10000
        bytes({0xED, 0xA0, 0x80}),                   // U+D800, first high surrogate
        bytes({0xED, 0xBF, 0xBF}),                   // U+DFFF, last low surrogate
        bytes({0xED, 0xA0, 0x80, 0xED, 0xB0, 0x80}), // CESU-8 surrogate pair
        bytes({0xF4, 0x90, 0x80, 0x80}),             // U+110000, past the last scalar
        bytes({0xF5, 0x80, 0x80, 0x80}),
        bytes({0xF8, 0x88, 0x80, 0x80, 0x80}),
        bytes({0xFE}),
        bytes({0xFF}),
        bytes({0x80}),       // continuation byte with no lead
        bytes({0xE2, 0x82}), // truncated at the end
    };
    for (const auto &text : refused) {
        GLINTFX_CHECK(!glintfx::gltfx_utf8_is_valid(text));
        GLINTFX_CHECK(both_functions_agree(text));
    }
    for (unsigned lead = 0xF5; lead <= 0xFF; ++lead) {
        const std::string single = bytes({static_cast<unsigned char>(lead)});
        GLINTFX_CHECK(!glintfx::gltfx_utf8_is_valid(single));
    }
}

// AC2, accepted at the edges, including the noncharacters that Corrigendum #9 keeps valid.
GLINTFX_TEST(boundary_vectors_are_valid) {
    const std::string accepted[] = {
        bytes({0xED, 0x9F, 0xBF}),       // U+D7FF, last before the surrogates
        bytes({0xEE, 0x80, 0x80}),       // U+E000, first after them
        bytes({0xF4, 0x8F, 0xBF, 0xBF}), // U+10FFFF, last scalar value
        bytes({0xEF, 0xBF, 0xBE}),       // U+FFFE, noncharacter, valid
        bytes({0xEF, 0xBF, 0xBF}),       // U+FFFF, noncharacter, valid
        bytes({0xEF, 0xB7, 0x90}),       // U+FDD0, noncharacter, valid
    };
    for (const auto &text : accepted) {
        GLINTFX_CHECK(glintfx::gltfx_utf8_is_valid(text));
        GLINTFX_CHECK(glintfx::gltfx_utf8_validate(text).valid_up_to == text.size());
    }
}

// AC2, full enumeration: every scalar value of the table is accepted, and every surrogate
// encoded in its three bytes is refused.
GLINTFX_TEST(every_scalar_value_is_valid_and_every_surrogate_is_refused) {
    std::size_t scalars = 0;
    for (char32_t cp = 0; cp <= 0x10FFFF; ++cp) {
        if (is_surrogate(cp)) {
            GLINTFX_CHECK(!glintfx::gltfx_utf8_is_valid(encode_scalar(cp)));
            continue;
        }
        ++scalars;
        GLINTFX_CHECK(glintfx::gltfx_utf8_is_valid(encode_scalar(cp)));
    }
    GLINTFX_CHECK(scalars == 1112064);
}

// AC15: the index where the first refused sequence starts. The expected value comes from the
// index where the test put the vector, never from the implementation.
GLINTFX_TEST(position_of_first_error_follows_the_ascii_prefix) {
    const std::string refused[] = {
        bytes({0xC0, 0x80}),
        bytes({0xE0, 0x80, 0x80}),
        bytes({0xED, 0xA0, 0x80}),
        bytes({0xF4, 0x90, 0x80, 0x80}),
        bytes({0xF5, 0x80, 0x80, 0x80}),
        bytes({0x80}),
        bytes({0xE2, 0x82, 0x41}),
    };
    for (std::size_t k = 0; k <= 5; ++k) {
        for (const auto &vector : refused) {
            const std::string text = std::string(k, 'a') + vector;
            GLINTFX_CHECK(glintfx::gltfx_utf8_validate(text).valid_up_to == k);
        }
    }
}

GLINTFX_TEST(position_of_first_error_fixed_cases) {
    // 'a' 'n' (C3 B1 = U+00F1) 'B' then a stray 80: the first bad byte is at index 4.
    const std::string first = bytes({0x41, 0xC3, 0xB1, 0x42, 0x80});
    GLINTFX_CHECK(glintfx::gltfx_utf8_validate(first).valid_up_to == 4);
    // E0 9F 80 is an overlong three-byte form that starts at index 1.
    const std::string second = bytes({0x41, 0xE0, 0x9F, 0x80, 0x41});
    GLINTFX_CHECK(glintfx::gltfx_utf8_validate(second).valid_up_to == 1);
}

// AC16: every well-formed 2..4 byte sequence, cut anywhere before its end at the end of the text,
// is reported as truncated, with the position at the start of the cut sequence.
GLINTFX_TEST(proper_prefix_at_end_is_truncated_at_its_start) {
    for (char32_t cp = 0x80; cp <= 0x10FFFF; ++cp) {
        if (is_surrogate(cp)) {
            continue;
        }
        const std::string sequence = encode_scalar(cp);
        for (std::size_t cut = 1; cut < sequence.size(); ++cut) {
            const std::string text = std::string("ABC") + sequence.substr(0, cut);
            const auto check = glintfx::gltfx_utf8_validate(text);
            GLINTFX_CHECK(check.valid_up_to == 3);
            GLINTFX_CHECK(check.truncated);
        }
    }
}

// AC16, the refusals of the table that must be read as "not truncated".
GLINTFX_TEST(refusals_that_are_not_truncations) {
    struct case_t {
        std::string text;
        bool expect_truncated{false};
    };
    const case_t cases[] = {
        {bytes({0xC2}), true},
        {bytes({0xE2, 0x82}), true},
        {bytes({0xF0, 0x90, 0x80}), true},
        {bytes({0xE0, 0x80}), false},
        {bytes({0xED, 0xA0}), false},
        {bytes({0xF4, 0x90}), false},
        {bytes({0xC0}), false},
        {bytes({0xE2, 0x82, 0x41}), false},
    };
    for (const auto &item : cases) {
        const auto check = glintfx::gltfx_utf8_validate(item.text);
        GLINTFX_CHECK(check.truncated == item.expect_truncated);
        GLINTFX_CHECK(!glintfx::gltfx_utf8_is_valid(item.text));
    }
}

GLINTFX_TEST(valid_text_is_never_truncated) {
    const auto check = glintfx::gltfx_utf8_validate(bytes({0x41, 0xC3, 0xA7, 0xE2, 0x82, 0xAC}));
    GLINTFX_CHECK(check.valid_up_to == 6);
    GLINTFX_CHECK(!check.truncated);
}

// AC17: one logic. The two functions agree on every vector above and on a sweep of short inputs
// made of the interesting bytes.
GLINTFX_TEST(is_valid_is_the_same_definition_as_validate) {
    const unsigned char interesting[] = {0x00, 0x41, 0x7F, 0x80, 0xBF, 0xC0, 0xC2, 0xDF,
                                         0xE0, 0xED, 0xEF, 0xF0, 0xF4, 0xF5, 0xFF};
    for (const unsigned char first : interesting) {
        for (const unsigned char second : interesting) {
            const std::string text = bytes({first, second});
            GLINTFX_CHECK(both_functions_agree(text));
        }
    }
}
