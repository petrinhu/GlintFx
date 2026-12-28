// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/input/evdev_key_usage.hpp"

#include <array>
#include <cstdint>

// platform/input/evdev_key_usage.cpp - atom 2 of INPUT-SEQUENCE-CORE. One row per named key,
// the value and the macro name of tabela-teclas.md (column "Valor evdev"); the table is data,
// outside the function (GL-17), and the lookup is a plain scan.

namespace glintfx {

namespace {

struct evdev_entry {
    std::uint16_t code;
    gltfx_physical_key key;
};

constexpr std::array<evdev_entry, 130> kEvdevTable = {{
    {30, gltfx_physical_key::letter_a},             // KEY_A
    {48, gltfx_physical_key::letter_b},             // KEY_B
    {46, gltfx_physical_key::letter_c},             // KEY_C
    {32, gltfx_physical_key::letter_d},             // KEY_D
    {18, gltfx_physical_key::letter_e},             // KEY_E
    {33, gltfx_physical_key::letter_f},             // KEY_F
    {34, gltfx_physical_key::letter_g},             // KEY_G
    {35, gltfx_physical_key::letter_h},             // KEY_H
    {23, gltfx_physical_key::letter_i},             // KEY_I
    {36, gltfx_physical_key::letter_j},             // KEY_J
    {37, gltfx_physical_key::letter_k},             // KEY_K
    {38, gltfx_physical_key::letter_l},             // KEY_L
    {50, gltfx_physical_key::letter_m},             // KEY_M
    {49, gltfx_physical_key::letter_n},             // KEY_N
    {24, gltfx_physical_key::letter_o},             // KEY_O
    {25, gltfx_physical_key::letter_p},             // KEY_P
    {16, gltfx_physical_key::letter_q},             // KEY_Q
    {19, gltfx_physical_key::letter_r},             // KEY_R
    {31, gltfx_physical_key::letter_s},             // KEY_S
    {20, gltfx_physical_key::letter_t},             // KEY_T
    {22, gltfx_physical_key::letter_u},             // KEY_U
    {47, gltfx_physical_key::letter_v},             // KEY_V
    {17, gltfx_physical_key::letter_w},             // KEY_W
    {45, gltfx_physical_key::letter_x},             // KEY_X
    {21, gltfx_physical_key::letter_y},             // KEY_Y
    {44, gltfx_physical_key::letter_z},             // KEY_Z
    {2, gltfx_physical_key::digit_1},               // KEY_1
    {3, gltfx_physical_key::digit_2},               // KEY_2
    {4, gltfx_physical_key::digit_3},               // KEY_3
    {5, gltfx_physical_key::digit_4},               // KEY_4
    {6, gltfx_physical_key::digit_5},               // KEY_5
    {7, gltfx_physical_key::digit_6},               // KEY_6
    {8, gltfx_physical_key::digit_7},               // KEY_7
    {9, gltfx_physical_key::digit_8},               // KEY_8
    {10, gltfx_physical_key::digit_9},              // KEY_9
    {11, gltfx_physical_key::digit_0},              // KEY_0
    {28, gltfx_physical_key::enter_key},            // KEY_ENTER
    {1, gltfx_physical_key::escape_key},            // KEY_ESC
    {14, gltfx_physical_key::backspace_key},        // KEY_BACKSPACE
    {15, gltfx_physical_key::tab_key},              // KEY_TAB
    {57, gltfx_physical_key::space_key},            // KEY_SPACE
    {12, gltfx_physical_key::minus_key},            // KEY_MINUS
    {13, gltfx_physical_key::equals_key},           // KEY_EQUAL
    {26, gltfx_physical_key::left_bracket_key},     // KEY_LEFTBRACE
    {27, gltfx_physical_key::right_bracket_key},    // KEY_RIGHTBRACE
    {43, gltfx_physical_key::backslash_key},        // KEY_BACKSLASH
    {39, gltfx_physical_key::semicolon_key},        // KEY_SEMICOLON
    {40, gltfx_physical_key::apostrophe_key},       // KEY_APOSTROPHE
    {41, gltfx_physical_key::grave_accent_key},     // KEY_GRAVE
    {51, gltfx_physical_key::comma_key},            // KEY_COMMA
    {52, gltfx_physical_key::period_key},           // KEY_DOT
    {53, gltfx_physical_key::slash_key},            // KEY_SLASH
    {58, gltfx_physical_key::caps_lock_key},        // KEY_CAPSLOCK
    {59, gltfx_physical_key::f1},                   // KEY_F1
    {60, gltfx_physical_key::f2},                   // KEY_F2
    {61, gltfx_physical_key::f3},                   // KEY_F3
    {62, gltfx_physical_key::f4},                   // KEY_F4
    {63, gltfx_physical_key::f5},                   // KEY_F5
    {64, gltfx_physical_key::f6},                   // KEY_F6
    {65, gltfx_physical_key::f7},                   // KEY_F7
    {66, gltfx_physical_key::f8},                   // KEY_F8
    {67, gltfx_physical_key::f9},                   // KEY_F9
    {68, gltfx_physical_key::f10},                  // KEY_F10
    {87, gltfx_physical_key::f11},                  // KEY_F11
    {88, gltfx_physical_key::f12},                  // KEY_F12
    {183, gltfx_physical_key::f13},                 // KEY_F13
    {184, gltfx_physical_key::f14},                 // KEY_F14
    {185, gltfx_physical_key::f15},                 // KEY_F15
    {186, gltfx_physical_key::f16},                 // KEY_F16
    {187, gltfx_physical_key::f17},                 // KEY_F17
    {188, gltfx_physical_key::f18},                 // KEY_F18
    {189, gltfx_physical_key::f19},                 // KEY_F19
    {190, gltfx_physical_key::f20},                 // KEY_F20
    {191, gltfx_physical_key::f21},                 // KEY_F21
    {192, gltfx_physical_key::f22},                 // KEY_F22
    {193, gltfx_physical_key::f23},                 // KEY_F23
    {194, gltfx_physical_key::f24},                 // KEY_F24
    {99, gltfx_physical_key::print_screen_key},     // KEY_SYSRQ
    {70, gltfx_physical_key::scroll_lock_key},      // KEY_SCROLLLOCK
    {119, gltfx_physical_key::pause_key},           // KEY_PAUSE
    {110, gltfx_physical_key::insert_key},          // KEY_INSERT
    {102, gltfx_physical_key::home_key},            // KEY_HOME
    {104, gltfx_physical_key::page_up_key},         // KEY_PAGEUP
    {111, gltfx_physical_key::delete_key},          // KEY_DELETE
    {107, gltfx_physical_key::end_key},             // KEY_END
    {109, gltfx_physical_key::page_down_key},       // KEY_PAGEDOWN
    {106, gltfx_physical_key::arrow_right},         // KEY_RIGHT
    {105, gltfx_physical_key::arrow_left},          // KEY_LEFT
    {108, gltfx_physical_key::arrow_down},          // KEY_DOWN
    {103, gltfx_physical_key::arrow_up},            // KEY_UP
    {69, gltfx_physical_key::num_lock_key},         // KEY_NUMLOCK
    {98, gltfx_physical_key::keypad_divide},        // KEY_KPSLASH
    {55, gltfx_physical_key::keypad_multiply},      // KEY_KPASTERISK
    {74, gltfx_physical_key::keypad_minus},         // KEY_KPMINUS
    {78, gltfx_physical_key::keypad_plus},          // KEY_KPPLUS
    {96, gltfx_physical_key::keypad_enter},         // KEY_KPENTER
    {79, gltfx_physical_key::keypad_1},             // KEY_KP1
    {80, gltfx_physical_key::keypad_2},             // KEY_KP2
    {81, gltfx_physical_key::keypad_3},             // KEY_KP3
    {75, gltfx_physical_key::keypad_4},             // KEY_KP4
    {76, gltfx_physical_key::keypad_5},             // KEY_KP5
    {77, gltfx_physical_key::keypad_6},             // KEY_KP6
    {71, gltfx_physical_key::keypad_7},             // KEY_KP7
    {72, gltfx_physical_key::keypad_8},             // KEY_KP8
    {73, gltfx_physical_key::keypad_9},             // KEY_KP9
    {82, gltfx_physical_key::keypad_0},             // KEY_KP0
    {83, gltfx_physical_key::keypad_decimal},       // KEY_KPDOT
    {117, gltfx_physical_key::keypad_equals},       // KEY_KPEQUAL
    {121, gltfx_physical_key::keypad_comma},        // KEY_KPCOMMA
    {86, gltfx_physical_key::non_us_backslash_key}, // KEY_102ND
    {127, gltfx_physical_key::context_menu_key},    // KEY_COMPOSE
    {89, gltfx_physical_key::international_1},      // KEY_RO
    {93, gltfx_physical_key::international_2},      // KEY_KATAKANAHIRAGANA
    {124, gltfx_physical_key::international_3},     // KEY_YEN
    {92, gltfx_physical_key::international_4},      // KEY_HENKAN
    {94, gltfx_physical_key::international_5},      // KEY_MUHENKAN
    {95, gltfx_physical_key::international_6},      // KEY_KPJPCOMMA
    {122, gltfx_physical_key::language_1},          // KEY_HANGEUL
    {123, gltfx_physical_key::language_2},          // KEY_HANJA
    {90, gltfx_physical_key::language_3},           // KEY_KATAKANA
    {91, gltfx_physical_key::language_4},           // KEY_HIRAGANA
    {85, gltfx_physical_key::language_5},           // KEY_ZENKAKUHANKAKU
    {29, gltfx_physical_key::left_control},         // KEY_LEFTCTRL
    {42, gltfx_physical_key::left_shift},           // KEY_LEFTSHIFT
    {56, gltfx_physical_key::left_alt},             // KEY_LEFTALT
    {125, gltfx_physical_key::left_super},          // KEY_LEFTMETA
    {97, gltfx_physical_key::right_control},        // KEY_RIGHTCTRL
    {54, gltfx_physical_key::right_shift},          // KEY_RIGHTSHIFT
    {100, gltfx_physical_key::right_alt},           // KEY_RIGHTALT
    {126, gltfx_physical_key::right_super},         // KEY_RIGHTMETA
}};

} // namespace

gltfx_physical_key evdev_key_to_physical(std::uint16_t code) noexcept {
    for (const evdev_entry &entry : kEvdevTable) {
        if (entry.code == code) {
            return entry.key;
        }
    }
    return gltfx_physical_key::unknown;
}

} // namespace glintfx
