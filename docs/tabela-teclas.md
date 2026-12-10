# Tabela de teclas de `gltfx_key` (fatia INPUT-SEQUENCE-CORE)

**Fontes (fatos, nada copiado de SDL, GLFW ou kernel além dos números):**

- Linux: `/usr/include/linux/input-event-codes.h` desta máquina; a coluna "linha" é a linha desse arquivo.
- Windows: Microsoft Learn, "Keyboard Input Overview", seção "Scan Codes", tabela de scan codes com a coluna HID Usage, página atualizada em 2026-07-08: https://learn.microsoft.com/windows/win32/inputdev/about-keyboard-input
- HID: página 0x07 (Keyboard/Keypad), valores da própria tabela da Microsoft, que cita a especificação HID Usage Tables (usb.org).

Convenção: "0xE037" é a sequência de dois bytes E0 37; "0x0037" é o byte sem prefixo.

| # | Nome proposto | HID (pág. 0x07) | Scan Windows | Bit estendido | Macro evdev | Valor evdev | Linha | Observação |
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
| 37 | `enter` | 0x28 | 0x1C | não | KEY_ENTER | 28 | 104 | - |
| 38 | `escape` | 0x29 | 0x01 | não | KEY_ESC | 1 | 77 | - |
| 39 | `backspace` | 0x2A | 0x0E | não | KEY_BACKSPACE | 14 | 90 | - |
| 40 | `tab` | 0x2B | 0x0F | não | KEY_TAB | 15 | 91 | - |
| 41 | `space` | 0x2C | 0x39 | não | KEY_SPACE | 57 | 133 | - |
| 42 | `minus` | 0x2D | 0x0C | não | KEY_MINUS | 12 | 88 | - |
| 43 | `equal` | 0x2E | 0x0D | não | KEY_EQUAL | 13 | 89 | - |
| 44 | `left_bracket` | 0x2F | 0x1A | não | KEY_LEFTBRACE | 26 | 102 | - |
| 45 | `right_bracket` | 0x30 | 0x1B | não | KEY_RIGHTBRACE | 27 | 103 | - |
| 46 | `backslash` | 0x31 | 0x2B | não | KEY_BACKSLASH | 43 | 119 | Windows: 0x2B compartilhado com nonus_hash (exceção nomeada) |
| 47 | `nonus_hash` | 0x32 | 0x2B | não | NÃO SEI | NÃO SEI | - | Windows: 0x2B compartilhado com backslash (exceção nomeada); sem código evdev próprio: NÃO SEI **[EMENDA 10/12/2026] FORA da primeira versão:** ver Fechamento, item 1 |
| 48 | `semicolon` | 0x33 | 0x27 | não | KEY_SEMICOLON | 39 | 115 | - |
| 49 | `apostrophe` | 0x34 | 0x28 | não | KEY_APOSTROPHE | 40 | 116 | - |
| 50 | `grave` | 0x35 | 0x29 | não | KEY_GRAVE | 41 | 117 | - |
| 51 | `comma` | 0x36 | 0x33 | não | KEY_COMMA | 51 | 127 | - |
| 52 | `period` | 0x37 | 0x34 | não | KEY_DOT | 52 | 128 | - |
| 53 | `slash` | 0x38 | 0x35 | não | KEY_SLASH | 53 | 129 | - |
| 54 | `caps_lock` | 0x39 | 0x3A | não | KEY_CAPSLOCK | 58 | 134 | - |
| 55 | `f1` | 0x3A | 0x3B | não | KEY_F1 | 59 | 135 | - |
| 56 | `f2` | 0x3B | 0x3C | não | KEY_F2 | 60 | 136 | - |
| 57 | `f3` | 0x3C | 0x3D | não | KEY_F3 | 61 | 137 | - |
| 58 | `f4` | 0x3D | 0x3E | não | KEY_F4 | 62 | 138 | - |
| 59 | `f5` | 0x3E | 0x3F | não | KEY_F5 | 63 | 139 | - |
| 60 | `f6` | 0x3F | 0x40 | não | KEY_F6 | 64 | 140 | - |
| 61 | `f7` | 0x40 | 0x41 | não | KEY_F7 | 65 | 141 | - |
| 62 | `f8` | 0x41 | 0x42 | não | KEY_F8 | 66 | 142 | - |
| 63 | `f9` | 0x42 | 0x43 | não | KEY_F9 | 67 | 143 | - |
| 64 | `f10` | 0x43 | 0x44 | não | KEY_F10 | 68 | 144 | - |
| 65 | `f11` | 0x44 | 0x57 | não | KEY_F11 | 87 | 163 | - |
| 66 | `f12` | 0x45 | 0x58 | não | KEY_F12 | 88 | 164 | - |
| 67 | `f13` | 0x68 | 0x64 | não | KEY_F13 | 183 | 265 | - |
| 68 | `f14` | 0x69 | 0x65 | não | KEY_F14 | 184 | 266 | - |
| 69 | `f15` | 0x6A | 0x66 | não | KEY_F15 | 185 | 267 | - |
| 70 | `f16` | 0x6B | 0x67 | não | KEY_F16 | 186 | 268 | - |
| 71 | `f17` | 0x6C | 0x68 | não | KEY_F17 | 187 | 269 | - |
| 72 | `f18` | 0x6D | 0x69 | não | KEY_F18 | 188 | 270 | - |
| 73 | `f19` | 0x6E | 0x6A | não | KEY_F19 | 189 | 271 | - |
| 74 | `f20` | 0x6F | 0x6B | não | KEY_F20 | 190 | 272 | - |
| 75 | `f21` | 0x70 | 0x6C | não | KEY_F21 | 191 | 273 | - |
| 76 | `f22` | 0x71 | 0x6D | não | KEY_F22 | 192 | 274 | - |
| 77 | `f23` | 0x72 | 0x6E | não | KEY_F23 | 193 | 275 | - |
| 78 | `f24` | 0x73 | 0x76 | não | KEY_F24 | 194 | 276 | - **[EMENDA 10/12/2026]** Windows: `0x76` dividido com `lang5`; chega como `f24` |
| 79 | `print_screen` | 0x46 | 0xE037 | sim (E0) | KEY_SYSRQ | 99 | 175 | Windows: E0 37 (make); Alt+Print dá 0x54. Linux: KEY_SYSRQ é a convenção do kernel; KEY_PRINT (210) é 'AC Print', outra tecla **[EMENDA 10/12/2026]** Windows avisa só a soltura: ver Fechamento, item 5 |
| 80 | `scroll_lock` | 0x47 | 0x0046 | não | KEY_SCROLLLOCK | 70 | 146 | - |
| 81 | `pause` | 0x48 | 0xE11D45 | sequência E1 | KEY_PAUSE | 119 | 195 | Windows: sequência E1 1D 45, sem o bit estendido de um byte; Ctrl+Pause dá E0 46 (Break), que não é gltfx_key **[EMENDA 10/12/2026] Código a usar nas mensagens: `0x45` SEM bit estendido.** E1 só existe na entrada crua |
| 82 | `insert` | 0x49 | 0xE052 | sim (E0) | KEY_INSERT | 110 | 186 | - |
| 83 | `home` | 0x4A | 0xE047 | sim (E0) | KEY_HOME | 102 | 178 | - |
| 84 | `page_up` | 0x4B | 0xE049 | sim (E0) | KEY_PAGEUP | 104 | 180 | - |
| 85 | `delete_forward` | 0x4C | 0xE053 | sim (E0) | KEY_DELETE | 111 | 187 | - |
| 86 | `end` | 0x4D | 0xE04F | sim (E0) | KEY_END | 107 | 183 | - |
| 87 | `page_down` | 0x4E | 0xE051 | sim (E0) | KEY_PAGEDOWN | 109 | 185 | - |
| 88 | `arrow_right` | 0x4F | 0xE04D | sim (E0) | KEY_RIGHT | 106 | 182 | - |
| 89 | `arrow_left` | 0x50 | 0xE04B | sim (E0) | KEY_LEFT | 105 | 181 | - |
| 90 | `arrow_down` | 0x51 | 0xE050 | sim (E0) | KEY_DOWN | 108 | 184 | - |
| 91 | `arrow_up` | 0x52 | 0xE048 | sim (E0) | KEY_UP | 103 | 179 | - |
| 92 | `num_lock` | 0x53 | 0x0045 | não | KEY_NUMLOCK | 69 | 145 | Windows: 0x45 sem E0 (compartilhado com o byte do Pause); a nota 3 da tabela lista também E045 **[EMENDA 10/12/2026] Código a usar nas mensagens: `0x45` COM bit estendido (`0xE045`).** O `0x0045` desta linha é o código cru |
| 93 | `kp_divide` | 0x54 | 0xE035 | sim (E0) | KEY_KPSLASH | 98 | 174 | - |
| 94 | `kp_multiply` | 0x55 | 0x0037 | não | KEY_KPASTERISK | 55 | 131 | Windows: 0x37 sem E0 (o PrintScreen é E037) |
| 95 | `kp_minus` | 0x56 | 0x004A | não | KEY_KPMINUS | 74 | 150 | - |
| 96 | `kp_plus` | 0x57 | 0x004E | não | KEY_KPPLUS | 78 | 154 | - |
| 97 | `kp_enter` | 0x58 | 0xE01C | sim (E0) | KEY_KPENTER | 96 | 172 | Windows: E0 1C; o Enter comum é 0x1C |
| 98 | `kp_1` | 0x59 | 0x004F | não | KEY_KP1 | 79 | 155 | - |
| 99 | `kp_2` | 0x5A | 0x0050 | não | KEY_KP2 | 80 | 156 | - |
| 100 | `kp_3` | 0x5B | 0x0051 | não | KEY_KP3 | 81 | 157 | - |
| 101 | `kp_4` | 0x5C | 0x004B | não | KEY_KP4 | 75 | 151 | - |
| 102 | `kp_5` | 0x5D | 0x004C | não | KEY_KP5 | 76 | 152 | - |
| 103 | `kp_6` | 0x5E | 0x004D | não | KEY_KP6 | 77 | 153 | - |
| 104 | `kp_7` | 0x5F | 0x0047 | não | KEY_KP7 | 71 | 147 | - |
| 105 | `kp_8` | 0x60 | 0x0048 | não | KEY_KP8 | 72 | 148 | - |
| 106 | `kp_9` | 0x61 | 0x0049 | não | KEY_KP9 | 73 | 149 | - |
| 107 | `kp_0` | 0x62 | 0x0052 | não | KEY_KP0 | 82 | 158 | - |
| 108 | `kp_decimal` | 0x63 | 0x0053 | não | KEY_KPDOT | 83 | 159 | - |
| 109 | `kp_equal` | 0x67 | 0x0059 | não | KEY_KPEQUAL | 117 | 193 | - |
| 110 | `kp_comma` | 0x85 | 0x007E | não | KEY_KPCOMMA | 121 | 198 | Windows: nota 4, presente em teclados brasileiros |
| 111 | `nonus_backslash` | 0x64 | 0x0056 | não | KEY_102ND | 86 | 162 | - |
| 112 | `application` | 0x65 | 0xE05D | sim (E0) | KEY_COMPOSE | 127 | 205 | - |
| 113 | `international1` | 0x87 | 0x0073 | não | KEY_RO | 89 | 165 | Windows: nota 5 (japonês) |
| 114 | `international2` | 0x88 | 0x0070 | não | KEY_KATAKANAHIRAGANA | 93 | 169 | Windows: nota 5; tecla de katakana/hiragana |
| 115 | `international3` | 0x89 | 0x007D | não | KEY_YEN | 124 | 202 | Windows: nota 5 |
| 116 | `international4` | 0x8A | 0x0079 | não | KEY_HENKAN | 92 | 168 | Windows: nota 5 |
| 117 | `international5` | 0x8B | 0x007B | não | KEY_MUHENKAN | 94 | 170 | Windows: nota 5 |
| 118 | `international6` | 0x8C | 0x005C | não | NÃO SEI | NÃO SEI | - | Windows: 0x5C sem tecla na tabela; Linux: KEY_KPJPCOMMA (95) é candidato, NÃO CONFIRMADO **[EMENDA 10/12/2026] CONFIRMADO: `KEY_KPJPCOMMA` (95).** Ver Fechamento, item 2 |
| 119 | `lang1` | 0x90 | 0x0072 | não | KEY_HANGEUL | 122 | 199 | Windows: só na soltura (nota 6); alternativa 0xF2 (nota 3) **[EMENDA 10/12/2026]** Nas mensagens chega como `0xF2`; aceitar os dois |
| 120 | `lang2` | 0x91 | 0x0071 | não | KEY_HANJA | 123 | 201 | Windows: só na soltura (nota 6); alternativa 0xF1 (nota 3) **[EMENDA 10/12/2026]** Nas mensagens chega como `0xF1`; aceitar os dois |
| 121 | `lang3` | 0x92 | 0x0078 | não | KEY_KATAKANA | 90 | 166 | - |
| 122 | `lang4` | 0x93 | 0x0077 | não | KEY_HIRAGANA | 91 | 167 | - |
| 123 | `lang5` | 0x94 | 0x0076 | não | KEY_ZENKAKUHANKAKU | 85 | 161 | - **[EMENDA 10/12/2026]** No Windows divide `0x76` com `f24` e nunca chega como `lang5` |
| 124 | `left_control` | 0xE0 | 0x001D | não | KEY_LEFTCTRL | 29 | 105 | - |
| 125 | `left_shift` | 0xE1 | 0x002A | não | KEY_LEFTSHIFT | 42 | 118 | - |
| 126 | `left_alt` | 0xE2 | 0x0038 | não | KEY_LEFTALT | 56 | 132 | - |
| 127 | `left_super` | 0xE3 | 0xE05B | sim (E0) | KEY_LEFTMETA | 125 | 203 | - |
| 128 | `right_control` | 0xE4 | 0xE01D | sim (E0) | KEY_RIGHTCTRL | 97 | 173 | - |
| 129 | `right_shift` | 0xE5 | 0x0036 | não | KEY_RIGHTSHIFT | 54 | 130 | - |
| 130 | `right_alt` | 0xE6 | 0xE038 | sim (E0) | KEY_RIGHTALT | 100 | 176 | - |
| 131 | `right_super` | 0xE7 | 0xE05C | sim (E0) | KEY_RIGHTMETA | 126 | 204 | - |

## Contagens

- Teclas propostas no total: **131** (letras 26, dígitos 10, F1 a F24 24, modificadores 8, e o resto na tabela).
- Com código no sistema Linux: **129**. Com código no Windows: **131**.
- Nos dois sistemas: **129**. Só no Windows: `nonus_hash`, `international6`. Só no Linux (dentro da lista): nenhuma.
- Linux tem duas teclas do teclado numérico, `KEY_KPLEFTPAREN` (linha 260, valor 179) e `KEY_KPRIGHTPAREN` (linha 261, valor 180), que a tabela da Microsoft não lista (HID 0xB6 e 0xB7). Ficam **fora** da lista, até o líder decidir.

## Divergências e casos especiais

1. **Um byte, dois usos no Windows:** o scan `0x2B` serve à barra invertida (`backslash`, HID 0x31) e à cerquilha não-US (`nonus_hash`, HID 0x32). É a exceção nomeada que a fatia prevê: as duas tabelas dividem o código, e o par tem de dizer qual dos dois é.
2. **`nonus_hash` só existe no Windows:** o cabeçalho do Linux não tem tecla própria para ela. Resultado: NÃO SEI qual `KEY_` o kernel usa nesse caso.
3. **`international6` (HID 0x8C, scan Windows 0x5C):** a tabela da Microsoft não dá localização da tecla. Candidata do Linux: `KEY_KPJPCOMMA` (linha 171, valor 95), mas o vínculo não está confirmado. NÃO SEI.
4. **Pause:** no Windows não é um código de um byte, é a sequência `E1 1D 45`, e a Microsoft marca com nota 2 a variante Break (`E0 46`). O Linux tem `KEY_PAUSE` (119). O Break (Ctrl+Pause, `E0 46`) não é `gltfx_key`; fica declarado como fora da lista.
5. **PrintScreen:** Windows `E0 37` (make) e `0x54` (Alt+Print, nota 1). Linux: `KEY_SYSRQ` (99) é a convenção que o kernel usa para a tecla. `KEY_PRINT` (210) é "AC Print", tecla de navegador, outra coisa: não usar.
6. **Byte compartilhado com prefixo diferente:** `0x45` é o Num Lock (sem E0), e o mesmo byte aparece no Pause, mas o Pause vem com `E1 1D`. `0x37` é o asterisco do teclado numérico (sem E0), e o PrintScreen é `E0 37`. `0x1C` é o Enter, e `E0 1C` é o Enter do numérico. Os pares se separam pelo bit estendido, não pelo byte.
7. **Teclas do numérico que o Windows tem e o Linux também, mas com nomes diferentes:** `kp_divide` (Windows `E0 35`, Linux `KEY_KPSLASH`) e `kp_comma` (Windows `0x7E`, nota 4, teclado brasileiro, Linux `KEY_KPCOMMA`). Ambos batem por função, não por nome.
8. **LANG1 e LANG2 só na soltura (nota 6):** o Windows só emite o código no evento de soltar; o par tem de tratar a tecla como borda de soltura. A tabela dá `0xF2` e `0xF1` como alternativas (nota 3).
9. **Fora da lista, e declarado aqui:** teclas de energia (`E0 5E`, `E0 5F`, `E0 63`), teclas de consumo e de navegador (página 0x0C), e `ErrorRollOver` (0x01). São outra página de uso, e a fatia não as nomeia.

## Colisões com macros de cabeçalho

Busca em `/usr/include` por `#define` com cada um dos 131 nomes: encontrados dois.
- `print_screen` colide com `/usr/include/term.h:345` (macro do ncurses). Alternativa: `print_screen_key`.
- `tab` colide com `/usr/include/term.h:361` (macro do ncurses). Alternativa: `tab_key`.
- No Windows: a busca foi por documentação, não por cabeçalho do SDK, que não está nesta máquina. Os nomes em minúsculas não coincidem com as macros conhecidas de `windows.h` (que são em maiúsculas), mas a verificação no SDK fica como NÃO SEI.

## Fechamento (10/12/2026, CTO)

As 131 linhas foram comparadas por programa com três fontes: o cabeçalho do Linux desta máquina, a [tabela da Microsoft](https://learn.microsoft.com/en-us/windows/win32/inputdev/about-keyboard-input) e a [tabela de teclas do Chromium](https://raw.githubusercontent.com/chromium/chromium/main/ui/events/keycodes/dom/dom_code_data.inc) (licença BSD-3-Clause, conferida antes; só consultada, nada copiado). Só diferiram as linhas tratadas abaixo. **Onde este fechamento divergir do texto acima, vale este.**

**Primeira versão: 130 teclas** (as 131 menos `nonus_hash`).

1. **`nonus_hash`: fora.** Não é falta de código no Linux. É a mesma tecla física de `backslash` em outro formato de teclado, e os sistemas a entregam com o mesmo código: no Windows, `0x2B` para as duas (Microsoft); no Linux, o Chromium registra, em comentário sobre uma linha desativada, que *"Platforms use the same scancode as for the two keys"*. Um nome que nunca chegaria só enganaria o consumidor. A tecla ao lado do Enter em teclado europeu chega como `backslash` nos dois sistemas. Isso desfaz a divergência 1 e a 2.
2. **`international6`: dentro, com `KEY_KPJPCOMMA` (95).** Confirmado pelo Chromium (HID 0x8C, evdev 0x5F, Windows 0x5C), numa linha que ele mantém comentada porque não usa a tecla; o código do Windows bate com a Microsoft. Desfaz a divergência 3.
3. **Num Lock e Pause: a tabela trocaria um pelo outro.** Os códigos das linhas 81 e 92 são os da entrada crua, que não usamos. Nas mensagens de teclado (nota 3 da Microsoft), **Pause é `0x45` sem o bit estendido, e Num Lock é `0x45` com ele**. O Chromium dá os mesmos valores. Com a tabela como estava, apertar Num Lock não seria reconhecido e apertar Pause diria Num Lock. Corrige as divergências 4 e 6.
4. **Ctrl+Pause** chega como `0x46` com bit estendido e é **`pause`**: é a mesma tecla física. Sem o bit, `0x46` é `scroll_lock`. Muda a divergência 4, que a deixava fora. O GLFW faz igual ([win32_window.c](https://raw.githubusercontent.com/glfw/glfw/master/src/win32_window.c), Zlib).
5. **PrintScreen:** `0x37` com bit estendido, e `0x54` quando há Alt; os dois são `print_screen`. O Windows só avisa a soltura (*"Key down is not reported for the Print Screen key"*, GLFW), então o adaptador entrega descida e soltura juntas. **Limite declarado:** no Windows não dá para saber que ela está sendo segurada. No Linux, o ambiente pode ficar com a tecla para a captura de tela (INFERÊNCIA).
6. **`lang1` e `lang2`:** mesmo caso do item 5, porque a Microsoft diz que o código sai só na soltura. Aceitar `0xF2` e `0x72`, `0xF1` e `0x71`.
7. **`lang5` e `f24` dividem `0x76` no Windows**, e a tabela não dizia. Escolho `f24`, como o Chromium, que deixa `lang5` sem código no Windows. `lang5` fica na lista porque o Linux a entrega. **Limite declarado.**
8. **Shift direito com bit estendido (`0x136`)** também é `right_shift`: métodos de entrada asiáticos o marcam assim (GLFW).
9. **Parênteses do teclado numérico: fora.** O Windows não tem código para eles (nem a Microsoft, nem o Chromium). No Linux chegam como `unknown` com `native_code` 179 e 180, e nada se perde. Podem entrar depois sem quebrar ninguém, com os valores HID 0xB6 e 0xB7. É decisão minha: não precisa ir ao líder.
10. **Contagem final:** 130 no Linux; 129 no Windows (falta `lang5`); 129 nos dois.
11. **Nomes: FECHADOS em 10/12/2026**, depois da revisão do consumidor. A lista final, com os 130 nomes e valores, é a seção 10.1 de `plano-entrada.md`; a coluna "Nome proposto" desta tabela fica só como registro. Regra: quem tem família a diz (`letter_`, `digit_`, `arrow_`, `keypad_`, `international_`, `language_`, `f1`, `left_shift`), e as demais levam `_key`.
12. **`international1` não é só japonesa:** é também a tecla `/ ?` do teclado brasileiro (notas 4 e 5 da Microsoft). A linha 113 citava só a nota 5.
