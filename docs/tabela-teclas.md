# Tabela de teclas de `gltfx_physical_key` (fatia INPUT-SEQUENCE-CORE)

**Fontes (fatos, nada copiado de SDL, GLFW ou kernel além dos números):**

- Linux: ``linux/input-event-codes.h` dos cabeçalhos do kernel; a coluna "linha" é a linha desse arquivo.
- Windows: Microsoft Learn, "Keyboard Input Overview", seção "Scan Codes", tabela de scan codes com a coluna HID Usage, página atualizada em 2026-07-08: https://learn.microsoft.com/windows/win32/inputdev/about-keyboard-input
- HID: página 0x07 (Keyboard/Keypad), valores da própria tabela da Microsoft, que cita a especificação HID Usage Tables (usb.org).

**Forma final, 10/12/2026: 130 teclas.** A coluna do Windows é o código das **mensagens de teclado**, não o da entrada crua.

Convenção: "0xE037" é a sequência de dois bytes E0 37; "0x37" é o byte sem prefixo.

| # | Nome | HID (pág. 0x07) | Scan Windows | Bit estendido | Macro evdev | Valor evdev | Linha | Observação |
|---|---|---|---|---|---|---|---|---|
| 1 | `letter_a` | 0x04 | 0x1E | não | KEY_A | 30 | 106 | - |
| 2 | `letter_b` | 0x05 | 0x30 | não | KEY_B | 48 | 124 | - |
| 3 | `letter_c` | 0x06 | 0x2E | não | KEY_C | 46 | 122 | - |
| 4 | `letter_d` | 0x07 | 0x20 | não | KEY_D | 32 | 108 | - |
| 5 | `letter_e` | 0x08 | 0x12 | não | KEY_E | 18 | 94 | - |
| 6 | `letter_f` | 0x09 | 0x21 | não | KEY_F | 33 | 109 | - |
| 7 | `letter_g` | 0x0A | 0x22 | não | KEY_G | 34 | 110 | - |
| 8 | `letter_h` | 0x0B | 0x23 | não | KEY_H | 35 | 111 | - |
| 9 | `letter_i` | 0x0C | 0x17 | não | KEY_I | 23 | 99 | - |
| 10 | `letter_j` | 0x0D | 0x24 | não | KEY_J | 36 | 112 | - |
| 11 | `letter_k` | 0x0E | 0x25 | não | KEY_K | 37 | 113 | - |
| 12 | `letter_l` | 0x0F | 0x26 | não | KEY_L | 38 | 114 | - |
| 13 | `letter_m` | 0x10 | 0x32 | não | KEY_M | 50 | 126 | - |
| 14 | `letter_n` | 0x11 | 0x31 | não | KEY_N | 49 | 125 | - |
| 15 | `letter_o` | 0x12 | 0x18 | não | KEY_O | 24 | 100 | - |
| 16 | `letter_p` | 0x13 | 0x19 | não | KEY_P | 25 | 101 | - |
| 17 | `letter_q` | 0x14 | 0x10 | não | KEY_Q | 16 | 92 | - |
| 18 | `letter_r` | 0x15 | 0x13 | não | KEY_R | 19 | 95 | - |
| 19 | `letter_s` | 0x16 | 0x1F | não | KEY_S | 31 | 107 | - |
| 20 | `letter_t` | 0x17 | 0x14 | não | KEY_T | 20 | 96 | - |
| 21 | `letter_u` | 0x18 | 0x16 | não | KEY_U | 22 | 98 | - |
| 22 | `letter_v` | 0x19 | 0x2F | não | KEY_V | 47 | 123 | - |
| 23 | `letter_w` | 0x1A | 0x11 | não | KEY_W | 17 | 93 | - |
| 24 | `letter_x` | 0x1B | 0x2D | não | KEY_X | 45 | 121 | - |
| 25 | `letter_y` | 0x1C | 0x15 | não | KEY_Y | 21 | 97 | - |
| 26 | `letter_z` | 0x1D | 0x2C | não | KEY_Z | 44 | 120 | - |
| 27 | `digit_1` | 0x1E | 0x02 | não | KEY_1 | 2 | 78 | - |
| 28 | `digit_2` | 0x1F | 0x03 | não | KEY_2 | 3 | 79 | - |
| 29 | `digit_3` | 0x20 | 0x04 | não | KEY_3 | 4 | 80 | - |
| 30 | `digit_4` | 0x21 | 0x05 | não | KEY_4 | 5 | 81 | - |
| 31 | `digit_5` | 0x22 | 0x06 | não | KEY_5 | 6 | 82 | - |
| 32 | `digit_6` | 0x23 | 0x07 | não | KEY_6 | 7 | 83 | - |
| 33 | `digit_7` | 0x24 | 0x08 | não | KEY_7 | 8 | 84 | - |
| 34 | `digit_8` | 0x25 | 0x09 | não | KEY_8 | 9 | 85 | - |
| 35 | `digit_9` | 0x26 | 0x0A | não | KEY_9 | 10 | 86 | - |
| 36 | `digit_0` | 0x27 | 0x0B | não | KEY_0 | 11 | 87 | - |
| 37 | `enter_key` | 0x28 | 0x1C | não | KEY_ENTER | 28 | 104 | - |
| 38 | `escape_key` | 0x29 | 0x01 | não | KEY_ESC | 1 | 77 | - |
| 39 | `backspace_key` | 0x2A | 0x0E | não | KEY_BACKSPACE | 14 | 90 | - |
| 40 | `tab_key` | 0x2B | 0x0F | não | KEY_TAB | 15 | 91 | - |
| 41 | `space_key` | 0x2C | 0x39 | não | KEY_SPACE | 57 | 133 | - |
| 42 | `minus_key` | 0x2D | 0x0C | não | KEY_MINUS | 12 | 88 | - |
| 43 | `equals_key` | 0x2E | 0x0D | não | KEY_EQUAL | 13 | 89 | - |
| 44 | `left_bracket_key` | 0x2F | 0x1A | não | KEY_LEFTBRACE | 26 | 102 | - |
| 45 | `right_bracket_key` | 0x30 | 0x1B | não | KEY_RIGHTBRACE | 27 | 103 | - |
| 46 | `backslash_key` | 0x31 | 0x2B | não | KEY_BACKSLASH | 43 | 119 | também é a tecla `#` de muitos teclados europeus (mesmo código nos dois sistemas) |
| 47 | `semicolon_key` | 0x33 | 0x27 | não | KEY_SEMICOLON | 39 | 115 | - |
| 48 | `apostrophe_key` | 0x34 | 0x28 | não | KEY_APOSTROPHE | 40 | 116 | - |
| 49 | `grave_accent_key` | 0x35 | 0x29 | não | KEY_GRAVE | 41 | 117 | - |
| 50 | `comma_key` | 0x36 | 0x33 | não | KEY_COMMA | 51 | 127 | - |
| 51 | `period_key` | 0x37 | 0x34 | não | KEY_DOT | 52 | 128 | - |
| 52 | `slash_key` | 0x38 | 0x35 | não | KEY_SLASH | 53 | 129 | - |
| 53 | `caps_lock_key` | 0x39 | 0x3A | não | KEY_CAPSLOCK | 58 | 134 | - |
| 54 | `f1` | 0x3A | 0x3B | não | KEY_F1 | 59 | 135 | - |
| 55 | `f2` | 0x3B | 0x3C | não | KEY_F2 | 60 | 136 | - |
| 56 | `f3` | 0x3C | 0x3D | não | KEY_F3 | 61 | 137 | - |
| 57 | `f4` | 0x3D | 0x3E | não | KEY_F4 | 62 | 138 | - |
| 58 | `f5` | 0x3E | 0x3F | não | KEY_F5 | 63 | 139 | - |
| 59 | `f6` | 0x3F | 0x40 | não | KEY_F6 | 64 | 140 | - |
| 60 | `f7` | 0x40 | 0x41 | não | KEY_F7 | 65 | 141 | - |
| 61 | `f8` | 0x41 | 0x42 | não | KEY_F8 | 66 | 142 | - |
| 62 | `f9` | 0x42 | 0x43 | não | KEY_F9 | 67 | 143 | - |
| 63 | `f10` | 0x43 | 0x44 | não | KEY_F10 | 68 | 144 | - |
| 64 | `f11` | 0x44 | 0x57 | não | KEY_F11 | 87 | 163 | - |
| 65 | `f12` | 0x45 | 0x58 | não | KEY_F12 | 88 | 164 | - |
| 66 | `f13` | 0x68 | 0x64 | não | KEY_F13 | 183 | 265 | - |
| 67 | `f14` | 0x69 | 0x65 | não | KEY_F14 | 184 | 266 | - |
| 68 | `f15` | 0x6A | 0x66 | não | KEY_F15 | 185 | 267 | - |
| 69 | `f16` | 0x6B | 0x67 | não | KEY_F16 | 186 | 268 | - |
| 70 | `f17` | 0x6C | 0x68 | não | KEY_F17 | 187 | 269 | - |
| 71 | `f18` | 0x6D | 0x69 | não | KEY_F18 | 188 | 270 | - |
| 72 | `f19` | 0x6E | 0x6A | não | KEY_F19 | 189 | 271 | - |
| 73 | `f20` | 0x6F | 0x6B | não | KEY_F20 | 190 | 272 | - |
| 74 | `f21` | 0x70 | 0x6C | não | KEY_F21 | 191 | 273 | - |
| 75 | `f22` | 0x71 | 0x6D | não | KEY_F22 | 192 | 274 | - |
| 76 | `f23` | 0x72 | 0x6E | não | KEY_F23 | 193 | 275 | - |
| 77 | `f24` | 0x73 | 0x76 | não | KEY_F24 | 194 | 276 | Windows: divide `0x76` com `language_5`; chega como `f24` |
| 78 | `print_screen_key` | 0x46 | 0xE037 | sim (E0) | KEY_SYSRQ | 99 | 175 | Windows: aceitar também `0x54` sem bit (Alt+Print); só a soltura é avisada. Linux: `KEY_PRINT` (210) é outra tecla |
| 79 | `scroll_lock_key` | 0x47 | 0x46 | não | KEY_SCROLLLOCK | 70 | 146 | `0x46` com bit é `pause_key` (Ctrl+Pause) |
| 80 | `pause_key` | 0x48 | 0x45 | não | KEY_PAUSE | 119 | 195 | Windows: `0x45` **sem** bit; aceitar também `0x46` com bit (Ctrl+Pause). A sequência `E1 1D 45` só existe na entrada crua |
| 81 | `insert_key` | 0x49 | 0xE052 | sim (E0) | KEY_INSERT | 110 | 186 | - |
| 82 | `home_key` | 0x4A | 0xE047 | sim (E0) | KEY_HOME | 102 | 178 | - |
| 83 | `page_up_key` | 0x4B | 0xE049 | sim (E0) | KEY_PAGEUP | 104 | 180 | - |
| 84 | `delete_key` | 0x4C | 0xE053 | sim (E0) | KEY_DELETE | 111 | 187 | - |
| 85 | `end_key` | 0x4D | 0xE04F | sim (E0) | KEY_END | 107 | 183 | - |
| 86 | `page_down_key` | 0x4E | 0xE051 | sim (E0) | KEY_PAGEDOWN | 109 | 185 | - |
| 87 | `arrow_right` | 0x4F | 0xE04D | sim (E0) | KEY_RIGHT | 106 | 182 | - |
| 88 | `arrow_left` | 0x50 | 0xE04B | sim (E0) | KEY_LEFT | 105 | 181 | - |
| 89 | `arrow_down` | 0x51 | 0xE050 | sim (E0) | KEY_DOWN | 108 | 184 | - |
| 90 | `arrow_up` | 0x52 | 0xE048 | sim (E0) | KEY_UP | 103 | 179 | - |
| 91 | `num_lock_key` | 0x53 | 0xE045 | sim (E0) | KEY_NUMLOCK | 69 | 145 | Windows: `0x45` **com** bit. Sem ele é `pause_key` |
| 92 | `keypad_divide` | 0x54 | 0xE035 | sim (E0) | KEY_KPSLASH | 98 | 174 | - |
| 93 | `keypad_multiply` | 0x55 | 0x37 | não | KEY_KPASTERISK | 55 | 131 | `0x37` com bit é `print_screen_key` |
| 94 | `keypad_minus` | 0x56 | 0x4A | não | KEY_KPMINUS | 74 | 150 | - |
| 95 | `keypad_plus` | 0x57 | 0x4E | não | KEY_KPPLUS | 78 | 154 | - |
| 96 | `keypad_enter` | 0x58 | 0xE01C | sim (E0) | KEY_KPENTER | 96 | 172 | sem bit é `enter_key` |
| 97 | `keypad_1` | 0x59 | 0x4F | não | KEY_KP1 | 79 | 155 | - |
| 98 | `keypad_2` | 0x5A | 0x50 | não | KEY_KP2 | 80 | 156 | - |
| 99 | `keypad_3` | 0x5B | 0x51 | não | KEY_KP3 | 81 | 157 | - |
| 100 | `keypad_4` | 0x5C | 0x4B | não | KEY_KP4 | 75 | 151 | - |
| 101 | `keypad_5` | 0x5D | 0x4C | não | KEY_KP5 | 76 | 152 | - |
| 102 | `keypad_6` | 0x5E | 0x4D | não | KEY_KP6 | 77 | 153 | - |
| 103 | `keypad_7` | 0x5F | 0x47 | não | KEY_KP7 | 71 | 147 | - |
| 104 | `keypad_8` | 0x60 | 0x48 | não | KEY_KP8 | 72 | 148 | - |
| 105 | `keypad_9` | 0x61 | 0x49 | não | KEY_KP9 | 73 | 149 | - |
| 106 | `keypad_0` | 0x62 | 0x52 | não | KEY_KP0 | 82 | 158 | - |
| 107 | `keypad_decimal` | 0x63 | 0x53 | não | KEY_KPDOT | 83 | 159 | - |
| 108 | `keypad_equals` | 0x67 | 0x59 | não | KEY_KPEQUAL | 117 | 193 | - |
| 109 | `keypad_comma` | 0x85 | 0x7E | não | KEY_KPCOMMA | 121 | 198 | teclado brasileiro |
| 110 | `non_us_backslash_key` | 0x64 | 0x56 | não | KEY_102ND | 86 | 162 | entre o Shift esquerdo e a posição do Z |
| 111 | `context_menu_key` | 0x65 | 0xE05D | sim (E0) | KEY_COMPOSE | 127 | 205 | - |
| 112 | `international_1` | 0x87 | 0x73 | não | KEY_RO | 89 | 165 | tecla `/ ?` do teclado brasileiro e barra invertida do japonês (notas 4 e 5) |
| 113 | `international_2` | 0x88 | 0x70 | não | KEY_KATAKANAHIRAGANA | 93 | 169 | - |
| 114 | `international_3` | 0x89 | 0x7D | não | KEY_YEN | 124 | 202 | - |
| 115 | `international_4` | 0x8A | 0x79 | não | KEY_HENKAN | 92 | 168 | - |
| 116 | `international_5` | 0x8B | 0x7B | não | KEY_MUHENKAN | 94 | 170 | - |
| 117 | `international_6` | 0x8C | 0x5C | não | KEY_KPJPCOMMA | 95 | 171 | `KEY_KPJPCOMMA`, confirmado pelo Chromium |
| 118 | `language_1` | 0x90 | 0xF2 | não | KEY_HANGEUL | 122 | 199 | Windows: só a soltura é avisada; aceitar também `0x72` |
| 119 | `language_2` | 0x91 | 0xF1 | não | KEY_HANJA | 123 | 201 | Windows: só a soltura é avisada; aceitar também `0x71` |
| 120 | `language_3` | 0x92 | 0x78 | não | KEY_KATAKANA | 90 | 166 | - |
| 121 | `language_4` | 0x93 | 0x77 | não | KEY_HIRAGANA | 91 | 167 | - |
| 122 | `language_5` | 0x94 | 0x76 | não | KEY_ZENKAKUHANKAKU | 85 | 161 | **no Windows nunca chega:** `0x76` dá `f24` |
| 123 | `left_control` | 0xE0 | 0x1D | não | KEY_LEFTCTRL | 29 | 105 | - |
| 124 | `left_shift` | 0xE1 | 0x2A | não | KEY_LEFTSHIFT | 42 | 118 | - |
| 125 | `left_alt` | 0xE2 | 0x38 | não | KEY_LEFTALT | 56 | 132 | - |
| 126 | `left_super` | 0xE3 | 0xE05B | sim (E0) | KEY_LEFTMETA | 125 | 203 | - |
| 127 | `right_control` | 0xE4 | 0xE01D | sim (E0) | KEY_RIGHTCTRL | 97 | 173 | - |
| 128 | `right_shift` | 0xE5 | 0x36 | não | KEY_RIGHTSHIFT | 54 | 130 | aceitar também com bit (`0x136`, métodos de entrada asiáticos) |
| 129 | `right_alt` | 0xE6 | 0xE038 | sim (E0) | KEY_RIGHTALT | 100 | 176 | - |
| 130 | `right_super` | 0xE7 | 0xE05C | sim (E0) | KEY_RIGHTMETA | 126 | 204 | - |

## Fechamento (10/12/2026, CTO)

Registro de por que cada caso ficou assim. Onde ele fala de "linha", "item" ou "divergência" da tabela antiga, vale a tabela acima, que já traz o resultado.

As 131 linhas foram comparadas por programa com três fontes: o cabeçalho do Linux desta máquina, a [tabela da Microsoft](https://learn.microsoft.com/en-us/windows/win32/inputdev/about-keyboard-input) e a [tabela de teclas do Chromium](https://raw.githubusercontent.com/chromium/chromium/main/ui/events/keycodes/dom/dom_code_data.inc) (licença BSD-3-Clause, conferida antes; só consultada, nada copiado). Só diferiram as linhas tratadas abaixo. **Onde este fechamento divergir do texto acima, vale este.**

**Primeira versão: 130 teclas** (as 131 menos `nonus_hash`).

1. **`nonus_hash`: fora.** Não é falta de código no Linux. É a mesma tecla física de `backslash_key` em outro formato de teclado, e os sistemas a entregam com o mesmo código: no Windows, `0x2B` para as duas (Microsoft); no Linux, o Chromium registra, em comentário sobre uma linha desativada, que *"Platforms use the same scancode as for the two keys"*. Um nome que nunca chegaria só enganaria o consumidor. A tecla ao lado do Enter em teclado europeu chega como `backslash_key` nos dois sistemas. Isso desfaz a divergência 1 e a 2.
2. **`international_6`: dentro, com `KEY_KPJPCOMMA` (95).** Confirmado pelo Chromium (HID 0x8C, evdev 0x5F, Windows 0x5C), numa linha que ele mantém comentada porque não usa a tecla; o código do Windows bate com a Microsoft. Desfaz a divergência 3.
3. **Num Lock e Pause: a tabela trocaria um pelo outro.** Os códigos das linhas 81 e 92 são os da entrada crua, que não usamos. Nas mensagens de teclado (nota 3 da Microsoft), **Pause é `0x45` sem o bit estendido, e Num Lock é `0x45` com ele**. O Chromium dá os mesmos valores. Com a tabela como estava, apertar Num Lock não seria reconhecido e apertar Pause diria Num Lock. Corrige as divergências 4 e 6.
4. **Ctrl+Pause** chega como `0x46` com bit estendido e é **`pause_key`**: é a mesma tecla física. Sem o bit, `0x46` é `scroll_lock_key`. Muda a divergência 4, que a deixava fora. O GLFW faz igual ([win32_window.c](https://raw.githubusercontent.com/glfw/glfw/master/src/win32_window.c), Zlib).
5. **PrintScreen:** `0x37` com bit estendido, e `0x54` quando há Alt; os dois são `print_screen_key`. O Windows só avisa a soltura (*"Key down is not reported for the Print Screen key"*, GLFW), então o adaptador entrega descida e soltura juntas. **Limite declarado:** no Windows não dá para saber que ela está sendo segurada. No Linux, o ambiente pode ficar com a tecla para a captura de tela (INFERÊNCIA).
6. **`language_1` e `language_2`:** mesmo caso do item 5, porque a Microsoft diz que o código sai só na soltura. Aceitar `0xF2` e `0x72`, `0xF1` e `0x71`.
7. **`language_5` e `f24` dividem `0x76` no Windows**, e a tabela não dizia. Escolho `f24`, como o Chromium, que deixa `language_5` sem código no Windows. `language_5` fica na lista porque o Linux a entrega. **Limite declarado.**
8. **Shift direito com bit estendido (`0x136`)** também é `right_shift`: métodos de entrada asiáticos o marcam assim (GLFW).
9. **Parênteses do teclado numérico: fora.** O Windows não tem código para eles (nem a Microsoft, nem o Chromium). No Linux chegam como `unknown` com `native_code` 179 e 180, e nada se perde. Podem entrar depois sem quebrar ninguém, com os valores HID 0xB6 e 0xB7. É decisão minha: não precisa ir ao líder.
10. **Contagem final:** 130 no Linux; 129 no Windows (falta `language_5`); 129 nos dois.
11. **Nomes:** os da seção 10.1 de `plano-entrada.md`, aplicados a toda a tabela em 10/12/2026. Quem tem família a diz (`letter_`, `digit_`, `arrow_`, `keypad_`, `international_`, `language_`, `f1`, `left_shift`); as demais levam `_key`. Nenhum colide com macro de `/usr/include`; **NÃO SEI** para o SDK do Windows.
12. **Fora da lista:** teclas de energia, de consumo e de navegador (outra página de uso) e `ErrorRollOver`.
