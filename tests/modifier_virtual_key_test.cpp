// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/physical_key_modifiers.hpp"
#include "platform/win32/key_state_reader.hpp"
#include "platform/win32/modifier_virtual_key.hpp"

// modifier_virtual_key_test.cpp - WIN-INPUT commit 2, atom 3 (P, pure). Each
// modifier is read from ITS OWN side: a held right Shift must not look like a
// left Shift, or the keyboard would report the wrong modifier after a focus change.

namespace {

struct held_keys {
    int down_virtual_key = -1;
};

bool only_this_is_down(void *context, int virtual_key) noexcept {
    return virtual_key == static_cast<held_keys *>(context)->down_virtual_key;
}

} // namespace

GLINTFX_TEST(each_modifier_has_the_virtual_key_of_its_own_side) {
    using glintfx::gltfx_physical_key;
    using glintfx::platform::virtual_key_of;
    GLINTFX_CHECK_EQ(virtual_key_of(gltfx_physical_key::left_control), 0xA2);
    GLINTFX_CHECK_EQ(virtual_key_of(gltfx_physical_key::right_control), 0xA3);
    GLINTFX_CHECK_EQ(virtual_key_of(gltfx_physical_key::left_shift), 0xA0);
    GLINTFX_CHECK_EQ(virtual_key_of(gltfx_physical_key::right_shift), 0xA1);
    GLINTFX_CHECK_EQ(virtual_key_of(gltfx_physical_key::left_alt), 0xA4);
    GLINTFX_CHECK_EQ(virtual_key_of(gltfx_physical_key::right_alt), 0xA5);
    GLINTFX_CHECK_EQ(virtual_key_of(gltfx_physical_key::left_super), 0x5B);
    GLINTFX_CHECK_EQ(virtual_key_of(gltfx_physical_key::right_super), 0x5C);
}

GLINTFX_TEST(a_key_that_is_not_a_modifier_has_no_modifier_virtual_key) {
    using glintfx::gltfx_physical_key;
    using glintfx::platform::virtual_key_of;
    GLINTFX_CHECK_EQ(virtual_key_of(gltfx_physical_key::letter_a), 0);
}

GLINTFX_TEST(held_modifier_bits_reads_the_right_shift_and_not_the_left) {
    using glintfx::gltfx_physical_key;
    using glintfx::modifier_bit;
    using glintfx::platform::held_modifier_bits;
    using glintfx::platform::key_state_reader;

    held_keys keys{0xA1}; // VK_RSHIFT only
    const key_state_reader reader{&keys, &only_this_is_down};
    const std::uint8_t bits = held_modifier_bits(reader);

    const auto right = modifier_bit(gltfx_physical_key::right_shift);
    const auto left = modifier_bit(gltfx_physical_key::left_shift);
    GLINTFX_CHECK(right.has_value());
    GLINTFX_CHECK(left.has_value());
    GLINTFX_CHECK_EQ(bits, right.value_or(0));
    GLINTFX_CHECK((bits & left.value_or(0)) == 0);
}

GLINTFX_TEST(held_modifier_bits_is_zero_with_no_modifier_down) {
    using glintfx::platform::held_modifier_bits;
    using glintfx::platform::key_state_reader;

    held_keys keys{0x41}; // a letter, not a modifier
    const key_state_reader reader{&keys, &only_this_is_down};
    GLINTFX_CHECK_EQ(held_modifier_bits(reader), 0);
}
