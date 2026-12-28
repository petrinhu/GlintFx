<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->
<!-- Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md -->

# Auditoria de API: INPUT-EVENTS, o teclado e o mouse de uma janela

**Natureza:** parecer sobre texto candidato, ainda não publicado. Não toca `include/`, `src/` nem `tests/`. O texto da seção 12 entra no repositório pela fatia `INPUT-EVENTS`, nos commits 2 a 7 dela. Cada linha `Proved by:` entra só com o teste que ela cita (seção 7).
**Item:** `INPUT-EVENTS` (`TODO.md`), onda W9. Porta de mão única: tipos e funções públicos novos.
**Texto julgado:** a seção 10 do plano da entrada, cópia versionada em `docs/plano-w9-entrada.md`, com as mudanças das seções 1 a 5 da ordem da fatia. A ordem não está versionada. Daqui em diante são **o plano** e **a ordem**. A cópia versionada tem outra numeração de linhas que o texto original, por isso as citações de linha do plano saíram e as de seção ficaram.
**Autor do parecer:** `tech-lead`, que não escreveu o texto candidato nem o código. **Segundo leitor:** `software-architect` (o CTO). Ele leu a primeira versão, das 14:53, e a liberou com cinco trocas.
**Data:** 10/12/2026. **Esta é a segunda versão.** As cinco trocas dele já estão na seção 12. O começo dela lista cada bloco que mudou, e a seção 15.2 diz o que ele ainda não viu.
**O que foi lido:**
- `origin/main` em `ea69a232`: em `include/glintfx/`, `platform/window/window.hpp`, `platform/window/display.hpp`, `platform/loop/loop.hpp`, `platform/loop/loop_bind.hpp`, `platform/gl/context.hpp`, `core/time.hpp` e `core/fixed_step.hpp`; mais `docs/api-conventions.md`, o `ESCOPO.md` e as leis GL-04, GL-19, GL-21, GL-22, GL-35, GL-36 e GL-41;
- o núcleo da entrada, ramo `w9c-input-core`, em `c21c544d`;
- o lado Wayland, ramo `w9c-wl-pointer`, em `abef1c1c`;
- o lado Windows, ramo `w9c-win-input`, em `cf2da44a`. A parte do mouse foi escrita enquanto eu lia, e o que cito dela vale para esse commit;
- para comparar, a documentação e o código da GLFW e da SDL3, cada um com o endereço onde aparece;
- para a conexão que cai (AJU-19), os relatos do GNOME, do KDE e do Firefox, e o código da libwayland, do KWin e do Mutter.

**As entregas, por número:** a PR 1 é a do núcleo da entrada, a PR 2 é a dos teclados, e a PR 3 é a do mouse nos dois sistemas. A quarta é a desta fatia, e os commits de que falo são os dela (a ordem, seção 8).

**Atualizações posteriores ao parecer.** O texto acima ficou como estava. Cada linha abaixo diz o que mudou, com a data da decisão.

- **10/12/2026, 14:53 (D-WP1-0437):** a regra de não tocar `tests/tools/**` ganhou exceção só para dois arquivos, `loop_mark_fixture.cpp` e `check_loop_mark_precondition.py`, para o caso `event` (seções 12.6 a 12.8). Esta exceção não muda nenhuma conclusão do parecer.
- **10/12/2026, 15:17 (D-WP1-0438):** a repetição de leitura de `pump_events()` (OPC-6) foi decidida e entrou no `main` como PR #63 (`036042fc`), com teto de 64 leituras, como o parecer previa.
- **10/12/2026, 15:46 (D-WP1-0439):** a queda da conexão na escrita deixou de cancelar a leitura. Com `EPIPE` ou com a conexão já quebrada, a leitura diz o motivo, e o erro sai com `EPROTO` ou `EPIPE`, não mais com código 0. O que o parecer diz sobre a queda na escrita (AJU-19) descreve o comportamento antes dessa correção. A conclusão de que o texto não traz código de erro próprio não muda.

**Fica fora:** controle de jogo (GL-36), texto digitado, letra pelo leiaute, travar o mouse e ação configurável. Cada um tem item próprio na W11c.

---

## 1. Veredito

**Não libero o texto candidato. Libero o texto da seção 12, com uma condição.**

O desenho está certo, e nada nele muda: um tipo de evento com etiqueta, o estado e as contagens tirados dos mesmos eventos, e uma consulta que recusa quando o sistema não sabe responder. O que falta está nos comentários e em três formas pequenas: um nome, uma porta interna e um tipo de retorno. Três pontas que estavam abertas no código foram consertadas enquanto eu lia (IMP-2, IMP-4 e IMP-5).

**A condição: cada linha `Proved by:` entra junto com o teste dela.** A seção 7 diz em que commit. Promessa sem teste verde sai do cabeçalho.

**O alcance deste "libero".** A seção 12 passou por dois leitores, menos três trechos de comentário, que entraram depois da leitura do segundo: o campo `native_code` (12.2), os parágrafos da carga e da queda (12.5) e o item (d) do laço (12.6). Esses têm só o meu aval. Se precisam de uma segunda leitura, quem decide é o orquestrador. Há também uma dependência: a frase da 12.5 que diz quantas vezes chamar `pump_events()` conta com o conserto da OPC-6, que o CTO pôs antes da 0.14.

| Gravidade | O que quer dizer | Quantos |
|---|---|---|
| **IMPEDE** | o cabeçalho afirma algo falso, e a promessa nasce quebrada | 5 |
| **AJUSTAR** | entra na mesma entrega: sem isso um programa razoável erra sem aviso, a forma só se conserta depois quebrando quem usa, ou o texto publicado fica falso | 21 |
| **OPCIONAL** | melhora o texto ou o código, e não segura esta entrega | 5 |

Dos cinco que impedem, três já estão consertados no código (IMP-2, IMP-4 e IMP-5), e a IMP-3 se resolve trocando uma frase. A IMP-1 pede um acréscimo pequeno no núcleo, na PR 1. Se ele não entrar a tempo, a 12.2 traz a frase de reserva, e nada fica falso.

**FATO** é o que li no código, no protocolo ou na página citada, ou o que contei por script. **INFERÊNCIA** é conclusão minha sobre o que não vi rodar. Eu não compilei nem executei nada. O segundo leitor compilou a primeira versão com `g++` e `clang++`, e rodou a receita de arrasto e os modificadores sobre o núcleo. Onde uso o resultado dele, digo. A fachada, a lista de janelas e a entrega ao `on_event` ainda não existem em ramo nenhum: o que digo delas é o que a ordem manda fazer.

### 1.1 Os 31 achados numa tabela

Trinta são meus, e um é do segundo leitor (N-1). A OPC-4 guardou o número e subiu de gravidade por decisão dele.

| # | Achado, em uma linha | Conserto |
|---|---|---|
| IMP-1 | `events_lost` não traz o que o cabeçalho diz que todo evento traz | no núcleo, na PR 1; e texto, 12.2 |
| IMP-2 | modificadores errados nas solturas canceladas em lote | feito no código, `55019399` |
| IMP-3 | "fora da lista responde falso" é mentira para os botões 6 a 32 | texto, 12.3 |
| IMP-4 | no Windows, o código do botão do mouse não chegava ao evento | feito no código, `d5bcae95` e `f4f938ba`; e texto, 12.2 |
| IMP-5 | no Windows, o menu da janela deixava tecla presa | feito no código, `30f7ba97`; e texto, 12.3 |
| AJU-1 | arrastar e soltar pelo estado pega e larga a peça no lugar errado | receita nova, 12.3 |
| AJU-2 | `held_modifiers()` responde pelo fim do passo, e Ctrl+S rápido vira S | texto, 12.2 e 12.3 |
| AJU-3 | dentro do `on_event` a janela já responde pelo fim do passo | texto, 12.6 |
| AJU-4 | com duas janelas, a entrada para ou a contagem se perde | texto, 12.3 e 12.5 |
| AJU-5 | a referência de `input()` morre quando a variável recebe outra janela | texto, 12.3 e 12.4 |
| AJU-6 | `has_focus()` é falso para sempre num Linux sem teclado | texto, 12.3 |
| AJU-7 | a roda do touchpad chega em frações, e o sentido pode vir invertido | texto, 12.2 |
| AJU-8 | `received_at` é a hora da leitura, e não a do dedo | texto, 12.2 |
| AJU-9 | AltGr conta como Alt, e digitar "@" vira atalho | texto, 12.2 |
| AJU-10 | a tecla física não serve para escrever, e o cabeçalho não diz | texto, 12.1 |
| AJU-11 | uma linha de execução só, e nada avisa | texto, 12.3 |
| AJU-12 | a porta interna da classe fica aberta para o consumidor | forma, 12.3 |
| AJU-13 | o método ligado ao `on_event` pode devolver resposta, e ela some | forma, 12.7 |
| AJU-14 | `mouse_left` lê-se "botão esquerdo" | nome, 12.2: `mouse_exited`, decidido pelo CTO |
| AJU-15 | cinco promessas decididas não estão em cabeçalho nenhum, seis estão pela metade, e faltam dois limites | texto, 12.2 e 12.3 |
| AJU-16 | no Windows, `step()` pode não voltar enquanto se move a janela ou se abre o menu dela | texto, 12.3, 12.5 e 12.6 |
| AJU-17 | os textos do laço ainda falam só de `on_frame` e `on_render`, e a marca do terceiro não tem teste | texto, 12.6 a 12.8, e um caso de teste |
| AJU-18 | quatro provas que ninguém agendou | testes, na PR 1 e no commit 2, e as linhas de prova |
| AJU-19 | no Linux, quem carrega uma fase sem ler o sistema pode perder a janela, e o cabeçalho não ensina a saída | texto, 12.5 e 12.6 |
| N-1 | clique e roda sem o teclado na janela saem sem os modificadores, e o cabeçalho não dizia (do segundo leitor) | texto, 12.3, e um teste na PR 1 |
| OPC-4 | a forma binária de `gltfx_held_modifiers` não tem prova (agora é AJUSTAR) | um caso a mais no teste de forma |
| OPC-1 | o nome da tecla convida a ser salvo, e não há volta | texto, 12.1 |
| OPC-2 | as listas não dizem que só crescem, nem pedem `default` | texto, 12.1 e 12.2 |
| OPC-3 | `super` não se explica | texto, 12.2 |
| OPC-5 | "o tamanho pode mudar" não diz o que fazer | texto, 12.2 |
| OPC-6 | com a libwayland antiga, cada `pump_events()` lê pouco | no código, em PR própria antes da 0.14, decidido pelo CTO |

---

## 2. Três programas de consumidor

Escrevi os três de cabeça, só com o texto candidato na frente, como quem acabou de baixar a biblioteca. Eu não os compilei. O segundo leitor compilou: os três passam com o texto candidato. Com o da seção 12, só o terceiro é recusado, e por causa do `mouse_left`, que é o que a AJU-14 quer. O número em cada comentário leva à lista logo abaixo. Para encurtar, todos supõem `using namespace glintfx;`.

### 2.1 Andar com as teclas

```cpp
bool on_frame(const gltfx_frame_tick &tick) noexcept {
    using enum gltfx_physical_key;
    const gltfx_input &input = window.input();
    if (!input.has_focus()) {
        return true; // (1) pausa quando o jogador sai da janela
    }
    const double step = 200.0 * static_cast<double>(tick.elapsed.nanoseconds) / 1.0e9;
    if (input.key_is_down(letter_d)) { x += step; } // (2)
    if (input.key_is_down(letter_a)) { x -= step; }
    if (input.key_is_down(letter_s)) { y += step; }
    if (input.key_is_down(letter_w)) { y -= step; }
    return !input.key_is_down(escape_key); // (3)
}
```

1. **Erra (AJU-6).** Num Linux sem teclado, `has_focus()` nunca fica verdadeiro, e o jogo nunca sai da pausa.
2. **Surpreende (AJU-15).** O jogador segura o D, troca de janela e volta sem soltar. O boneco fica parado até ele soltar e apertar de novo. A regra é essa mesma (I6) e está certa, mas nenhum cabeçalho avisa.
3. **Sem achado.** Um toque rápido no Escape não encerra, e o parágrafo `A SHORT TAP` já avisa e mostra a forma certa.

### 2.2 Arrastar e soltar

Este segue a receita que o próprio cabeçalho candidato ensina, em `LETTING GO, OR LOSING IT`.

```cpp
bool on_frame(const gltfx_frame_tick &) noexcept {
    const gltfx_input &input = window.input();
    const gltfx_mouse_button left = gltfx_mouse_button::left;

    if (input.mouse_button_presses_this_step(left) > 0) {
        held = piece_at(input.mouse_pixel_position()); // (1)
    }
    if (held != nullptr) {
        if (input.mouse_button_releases_this_step(left) >
            input.mouse_button_canceled_releases_this_step(left)) {
            drop(held, input.mouse_pixel_position()); // (2)
            held = nullptr;
        } else if (!input.mouse_button_is_down(left)) {
            put_back(held); // (3)
            held = nullptr;
        }
    }
    return true;
}
```

1. **Erra (AJU-1).** A posição é a do fim do passo. O jogador aperta sobre a peça e puxa rápido: o programa pega a peça vizinha.
2. **Erra (AJU-1).** Na soltura é igual: a peça cai onde o mouse parou, e não onde foi largada.
3. **Erra (AJU-1).** O sistema cancela o arrasto, e o jogador aperta de novo antes do fim do passo. No fim o botão está abaixado: a linha (3) não roda, e a linha (1) já trocou a peça na mão. A primeira peça some do tabuleiro.

### 2.3 Um campo que segue os eventos

Um campo de texto com cursor, seleção com Shift, clique e roda.

```cpp
void on_event(const gltfx_input_event &event) noexcept {
    pointer = event.mouse_pixel_position; // (1)
    switch (event.kind) {
    case gltfx_input_event_kind::key_pressed:
    case gltfx_input_event_kind::key_repeated:
        if (event.physical_key == gltfx_physical_key::arrow_left) {
            move_caret(-1, window.input().held_modifiers().shift); // (2)
        } else if (is_letter(event.physical_key)) {
            insert(gltfx_physical_key_name(event.physical_key).back()); // (3)
        }
        break;
    case gltfx_input_event_kind::mouse_left:
        place_caret(event.mouse_pixel_position); // (4)
        break;
    case gltfx_input_event_kind::wheel_scrolled:
        scroll_lines(static_cast<int>(event.wheel_notches.y)); // (5)
        break;
    default:
        break;
    }
}
```

1. **Erra (IMP-1).** Se faltar memória, chega `events_lost`, com a posição zerada. O ponteiro desenhado pula para o canto da janela.
2. **Erra (AJU-2 e AJU-3).** A janela já responde pelo fim do passo. Se o Shift subiu logo depois da seta, a seleção se perde.
3. **Erra (AJU-10).** Escreve a letra do teclado americano. Num teclado francês, quem aperta A vê um Q.
4. **Erra (AJU-14).** `mouse_left` é o mouse saindo da janela. O clique não faz nada, e o cursor pula quando o mouse sai.
5. **Erra (AJU-7).** O touchpad manda frações. Cada uma vira zero, e o campo nunca rola.

---

## 3. Os cinco que impedem

### IMP-1. `events_lost` não traz o que o cabeçalho diz que todo evento traz

- **Onde:** `input_event.hpp`, comentário de `gltfx_input_event` (texto candidato): *"Every event carries sequence, received_at, kind, held_modifier_keys and the two mouse positions."*
- **FATO:** o núcleo preenche só três campos desse evento: o número, a hora e a etiqueta (`src/platform/input/input_event_sequence.cpp:35-41`). Os modificadores e as duas posições saem zerados.
- **Quem erra:** `pointer = event.mouse_pixel_position;` em todo evento, como no programa 2.3. Quando falta memória, o ponteiro pula para (0, 0) e o Shift parece solto. É raro, e por isso difícil de achar.
- **Há duas saídas:** o núcleo preencher os três campos, ou o cabeçalho declarar a exceção. **Recomendo o núcleo, na PR 1.** Por quê:
  - só ele conserta o programa. Com a exceção escrita e o núcleo como está, o ponteiro do programa 2.3 continua pulando para (0, 0), na mão de quem não leu a exceção;
  - o cabeçalho fica sem exceção: todo evento traz os mesmos campos comuns;
  - a PR 1 ainda não entrou, e a AJU-18 já abre esse trecho do núcleo.
- **Mudei de opinião.** Na primeira versão eu ficava com o texto, para não mexer em código revisado. Essa razão caiu, porque a AJU-18 mexe nele de qualquer jeito.
- **O segundo leitor decidiu o mesmo, e provou** numa cópia do núcleo: antes, o evento dizia posição 0 e nenhum modificador, e as consultas diziam posição 60 e Shift. Depois, os dois dizem o mesmo, e os 50 casos de teste vizinhos passam (FATO dele).
- **Conserto, no texto (12.2):** a frase volta a valer para todos, e a parte de `events_lost` diz de que momento é cada campo: *"Its received_at is the one of the first event missing; its modifiers and positions are the ones after the last."*
- **Prova:** `events_lost_carries_the_state_after_the_last_one_lost`, em `input_event_sequence_test`, na PR 1.
- **Reserva:** se a PR 1 fechar sem esse acréscimo, entra o texto com a exceção. Ele está no fim da 12.2, e é verdadeiro para o código de hoje.

### IMP-2. As solturas canceladas em lote saíam com os modificadores errados. Consertado

- **Onde:** `input_event.hpp`, campo `held_modifier_keys` (texto candidato): *"One bit per key, after this event"*.
- **FATO:** até `b3bcdefe`, a janela que perdia o teclado com Ctrl, Shift e A abaixados entregava as três solturas com os modificadores já em zero, inclusive a do A, que sai primeiro. O `55019399` consertou: cada soltura leva o que ainda estava abaixado naquele ponto (`focus_transition.cpp:52-74` e `input_step.cpp:188-190`).
- **Prova:** `a_canceled_release_carries_the_modifiers_still_held`, em `tests/input_step_test.cpp:433`. Li o conserto e o teste, e não rodei.
- **Quem erraria:** quem desfaz uma ação ao receber `canceled` e olha o Shift para saber qual foi.
- **Conserto:** nada a mudar no texto, que agora é verdadeiro.

### IMP-3. "Fora da lista responde falso ou zero" é mentira para os botões 6 a 32

- **Onde:** `input.hpp`, comentário da classe (texto candidato): *"`unknown`, `none` and values outside the lists answer false or zero."*
- **FATO:** o tipo só tem nome para os botões 1 a 5. O núcleo conta até o 32 (`input_step.cpp:20` e `:28-31`), o teste `button_7_is_counted_and_down_until_released` exige isso, e a promessa I11 do mesmo plano também.
- **Quem erra:** o dono de um mouse de nove botões. O autor do jogo lê a frase e não oferece o botão 7 na tela de configuração, porque o cabeçalho diz que a consulta dele responde falso.
- **Conserto, no texto (12.3):** *"`unknown`, `none` and any value that no key and no button has answer false or zero. Buttons 6 to 32 have no name and are answered like the others: static_cast<gltfx_mouse_button>(6)."*
- **O teste acompanha.** `values_outside_the_lists_answer_false_or_zero`, previsto para o commit 5, usa a tecla `0x32` e a `0xFFFF`, e os botões 33 e `0xFFFF`. Com o botão 6 ele reprovaria.

### IMP-4. No Windows, o código do botão do mouse não chegava ao evento. Consertado

- **Onde:** `input_event.hpp`, a lista de campos por etiqueta (texto candidato), a regra dos campos vazios e a frase sobre a soltura: *"A release with canceled = true has native_code only when the key is `unknown` or the button is `none`"*.
- **FATO, no Linux:** um botão sem número era descartado. O `1e8f0eb6` consertou, e hoje ele chega como `none`, com o código (`src/platform/wayland/pointer_event_router.cpp:78-91`).
- **FATO, no Windows:** nenhuma peça dava o código, e ele sairia zero. O `d5bcae95` pôs o código de tecla virtual do botão: 1, 2, 4, 5 e 6, da tabela da Microsoft. Ela só documenta dois botões laterais ([WM_XBUTTONDOWN](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-xbuttondown)). Um terceiro chega como `none`, com o número dele mais `0x100`: o mesmo na descida e na soltura, e diferente dos cinco (`src/platform/win32/pointer_message.cpp:59-84`).
- **FATO, no Windows, o excesso:** a primeira versão da peça que monta os eventos punha esse código também na entrada e na saída do mouse que vinham de um clique, contra a frase *"A field its kind does not list is zero."* O `f4f938ba` consertou (`src/platform/win32/window_mouse.cpp:142-145`).
- **Prova:** `each_button_carries_its_virtual_key_code` e `an_undocumented_side_button_keeps_one_code_for_press_and_release`, em `tests/pointer_message_test.cpp`; e `a_click_that_enters_the_window_gives_no_code_to_the_entry`, em `tests/window_mouse_test.cpp`, que só roda no CI. Li os três, e não rodei.
- **FATO, na soltura:** a frase candidata só fala da soltura cancelada. No Windows há outra que vem com zero: a de um modificador que já estava abaixado quando a janela ganhou o teclado, recuperada depois pela biblioteca (`src/platform/win32/missed_key_release.cpp:53-61`).
- **Quem erraria:** a tela que mostra "botão 0" para todo botão sem nome, e o programa que casa descida com soltura pelo `native_code` e fica com a tecla presa.
- **Conserto, no texto (12.2):** *"A release may come with native_code zero, unless the key is `unknown` or the button is `none`: match a release with its press by physical_key or by mouse_button."*
- **E o campo passa a dizer que código é esse no Windows,** para o botão que tem nome: *"On Windows, a button with a name here has its virtual-key code (VK_LBUTTON and so on)."* Ficam de fora, de propósito:
  - a metade do Linux. Lá o código é o que o sistema manda (FATO, `src/platform/wayland/pointer_event_router.cpp:84`), mas nenhum teste confere o de um botão com nome, e promessa sem teste não entra;
  - no Windows, o código das teclas e o dos botões sem nome. Uma parte deles é número que a biblioteca inventou, e pode mudar.

### IMP-5. No Windows, o menu da janela deixava tecla presa. Consertado

- **Onde:** `input.hpp`, comentário de `key_is_down()` (texto candidato): *"The state at the END of the step."*
- **FATO:** até `c7f58cb2`, as teclas comuns só eram conferidas com o sistema no fim do arraste da janela (`WM_EXITSIZEMOVE`). O fim do menu ([WM_EXITMENULOOP](https://learn.microsoft.com/en-us/windows/win32/menurc/wm-exitmenuloop)) não era tratado, e a biblioteca deixa o Alt+Espaço abrir esse menu, de propósito (`src/platform/win32/key_message.hpp:50-53`). O `30f7ba97` consertou: as teclas são conferidas também quando o menu fecha (`src/platform/win32/window_keyboard.cpp:51-55`).
- **FATO, fora daqui:** a SDL3 diz que nenhuma soltura chega à janela durante esses laços do sistema: *"Reset the keyboard, as we won't get any key up events during the modal loop"*. Ela trata o arraste e o menu no mesmo caso ([SDL_windowsevents.c](https://github.com/libsdl-org/SDL/blob/main/src/video/windows/SDL_windowsevents.c)), e a GLFW também ([win32_window.c](https://github.com/glfw/glfw/blob/master/src/win32_window.c)). Um jogo feito com a SDL 1.2.14 já contou o efeito: *"causing the game to stop and any keys that were pressed at the time to become stuck until the application is switched away from"* ([fórum da SDL](https://discourse.libsdl.org/t/1-2-14-alt-space-opens-windows-application-system-menu/16831)).
- **Prova:** `a_key_released_with_the_window_menu_open_is_released_when_it_closes`, em `tests/window_keyboard_test.cpp:140`. Li o conserto e o teste, e não rodei.
- **Quem erraria:** o programa 2.1, sem culpa dele: quem abre o menu andando volta com o boneco andando sozinho. E todo atalho que compara `held_modifiers()` deixa de casar, porque o Alt parece abaixado.
- **Conserto, no texto (12.3):** *"MOVING OR RESIZING THE WINDOW, or opening its menu, leaves no key stuck."*

---

## 4. Os vinte e um que entram na mesma entrega

### 4.1 O programa erra, e nada avisa

#### AJU-1. Arrastar e soltar pelo estado pega e larga a peça no lugar errado

- **Onde:** `input.hpp`, parágrafo `LETTING GO, OR LOSING IT` (a ordem).
- **O que acontece:** a receita usa as contagens e a posição, que é a do fim do passo. O mouse anda entre o aperto e o fim do passo. E as contagens não guardam a ordem: uma soltura cancelada seguida de nova descida deixa o botão abaixado, e a regra *"A button that is no longer down without that was canceled"* não a vê. FATO, lido em `input_step.cpp:99-113` e `:299-314`.
- **Quem erra:** o programa 2.2, nas três linhas marcadas.
- **Conserto (12.3):** a receita passa a seguir os eventos, e cada um traz o lugar do mouse no seu momento (`DRAG AND DROP`). Quando falta memória e a soltura pode ter se perdido (`events_lost`), ela devolve a peça ao lugar. Essa parte é do segundo leitor: a minha primeira receita deixava a peça na mão, se a soltura e uma nova descida se perdessem juntas. O parágrafo das contagens fica, e diz o que elas não dizem: *"The counts tell the two apart, without the place and the order"*.

#### AJU-2. `held_modifiers()` responde pelo fim do passo, e Ctrl+S rápido vira S

- **Onde:** `input.hpp`, `held_modifiers()` (texto candidato), sem comentário nenhum.
- **Quem erra:** `if (input.key_presses_this_step(letter_s) > 0 && input.held_modifiers().control) { save(); }`. Num quadro lento, Ctrl e S descem e sobem no mesmo passo. No fim nada está abaixado, e o arquivo não é salvo.
- **Conserto (12.3):** *"At the END of the step too. For a shortcut, ask gltfx_held_modifiers_of() on the event of the key: Ctrl can be up again by now."* O aviso espelhado vai em `gltfx_held_modifiers_of()` (12.2).

#### AJU-3. Dentro do `on_event`, a janela já responde pelo fim do passo

- **Onde:** `loop.hpp`, campo `on_event` (a ordem).
- **O que acontece:** pela ordem (seção 3.3), o passo fecha antes de o laço entregar os eventos. O texto candidato não diz isso, nem que só chegam os eventos da janela deste laço, nem como encerrar o programa dali, nem que os mesmos eventos estão em `events()`.
- **Quem erra:** o programa 2.3, linha (2). E quem trata o clique no `on_event` e de novo em `events()`: a ação acontece duas vezes.
- **Conserto (12.6):** o comentário inteiro do campo. O centro dele: *"While this runs, window.input() already answers for the END of the step: what was true at this event is in the event itself."*

#### AJU-4. Com duas janelas, a entrada para ou a contagem se perde

- **Onde:** `input.hpp`, parágrafo `WHEN THE ANSWERS CHANGE` (a ordem), e `display.hpp`, `pump_events()`.
- **O que acontece:** (a) a janela com laço aberto só fecha o passo no `step()` desse laço. Se ninguém o chama, as respostas dela param, e a lista de eventos cresce a cada evento (FATO, `input_event_sequence.cpp:61-72`). (b) Pela ordem, a janela sem laço fecha a cada `step()` alheio. Com dois laços no mesmo quadro, ela fecha duas vezes, e o segundo fechamento apaga as contagens do primeiro.
- **Quem erra:** um editor com a janela do mapa e a de ferramentas. No caso (a), quem abriu um laço para cada uma e só roda o do mapa fica com a segunda muda. No caso (b), quem lê a terceira janela uma vez por quadro perde o que entrou no primeiro fechamento.
- **Conserto (12.3 e 12.5):** *"and nowhere else: while nobody calls that step(), the answers stay the same."* e *"When that is more than once per frame (two loops, or two pumps), read the input after each one: the next close replaces the counts and the events."*

#### AJU-5. A referência de `input()` morre quando a variável recebe outra janela

- **Onde:** `window.hpp` (a ordem) e `input.hpp` (texto candidato): *"the reference stays good while the window lives"*.
- **FATO:** a atribuição apaga a janela antiga (`src/platform/window/window_facade.cpp:199-206`). Pela ordem (seção 3), a entrada mora dentro dela e vai junto. Para quem escreve o programa, a variável `window` continua viva.
- **Quem erra:** quem guarda `const gltfx_input &input = window.input();` no começo e, mais tarde, troca a janela com `window = std::move(other);`. Dali em diante `input` lê memória devolvida.
- **Conserto (12.4):** *"It ends when the window is destroyed, and when another window is assigned to the same variable: call input() again after that."*

#### AJU-6. `has_focus()` é falso para sempre num Linux sem teclado

- **Onde:** `input.hpp`, `has_focus()` (texto candidato). O texto compara a consulta com `state(active)` e não diz qual das duas serve para pausar.
- **FATO:** no Linux, o foco só nasce do aviso do teclado (`src/platform/wayland/keyboard_event_router.cpp:44-49`). No Windows ele vem da janela, com ou sem teclado (`src/platform/win32/window_keyboard.cpp:28-37`). A GLFW e a SDL3 fazem igual no Wayland: numa janela comum, só o aviso do teclado dá o foco (lido em [wl_window.c](https://github.com/glfw/glfw/blob/master/src/wl_window.c), [SDL_waylandevents.c](https://github.com/libsdl-org/SDL/blob/main/src/video/wayland/SDL_waylandevents.c) e [SDL_waylandwindow.c](https://github.com/libsdl-org/SDL/blob/main/src/video/wayland/SDL_waylandwindow.c)). A diferença entre os sistemas vai ao líder (seção 14).
- **Quem erra:** o programa 2.1, linha (1). INFERÊNCIA: é o caso de um aparelho de tela de toque, ou de uma TV com controle.
- **Conserto (12.3):** *"Without a keyboard it stays false on Linux. To pause when the user leaves the window, ask gltfx_window::state(gltfx_window_state_bit::active)"*.

#### AJU-7. A roda do touchpad chega em frações, e o sentido pode vir invertido

- **Onde:** `input_event.hpp`, campo `wheel_notches` (texto candidato).
- **FATO, frações:** no Linux, o valor fino é dividido por 120 e o contínuo por 10 (`src/platform/wayland/wheel_frame.cpp:52-61`). Um movimento contínuo menor que 10 vira fração de dente, e é o que o dedo devagar produz (INFERÊNCIA). A Microsoft também diz que rodas finas mandam menos de 120 por vez ([WM_MOUSEWHEEL](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-mousewheel)).
- **FATO, sentido (Wayland):** com a "rolagem natural" ligada, o sistema manda o valor já invertido. O aviso disso (`axis_relative_direction`) só existe a partir da versão 9 do assento, e a biblioteca pede a 8 (`src/platform/wayland/seat_adapter.hpp:60`). Que o Windows faça igual é INFERÊNCIA.
- **Quem erra:** `scroll_lines(static_cast<int>(event.wheel_notches.y));`, que no touchpad dá zero para sempre. E quem lê *"+y is AWAY from the user"* como lei da física, e vê o zoom ao contrário na máquina do colega.
- **Conserto (12.2):** *"A touchpad and a fine wheel send fractions: add them up, and never round each one."* e *"A setting of the system ("natural scrolling") can turn both around."*

#### AJU-8. `received_at` é a hora da leitura, e não a do dedo

- **Onde:** `input_event.hpp`, campo `received_at` (texto candidato): *"when this library received it"*.
- **FATO:** a hora é lida quando a biblioteca trata o evento, nos dois sistemas (`pointer_event_router.cpp:89`, no Linux; `src/platform/win32/window_input.cpp:23`, `:33` e `:46`, no Windows). Tudo o que esperou durante um quadro lento sai com quase a mesma hora.
- **Quem erra:** o duplo clique feito por tempo: `gltfx_duration_between(last_click, event.received_at)` menor que 400 ms. Dois cliques dados com 900 ms de intervalo, durante uma carga de um segundo, viram um duplo clique.
- **Conserto (12.2):** *"and not the moment of the finger: events that waited during a slow frame carry almost the same time."*

#### AJU-9. AltGr conta como Alt, e digitar "@" vira atalho

- **Onde:** `input_event.hpp`, comentário de `gltfx_held_modifiers` (texto candidato).
- **FATO:** AltGr é a tecla `right_alt`, e a máscara de `alt` junta as duas (texto candidato). Ele existe em muitos teclados, entre eles o brasileiro, o alemão e o francês.
- **Quem erra:** `if (event.physical_key == letter_q && held.alt) { quit(); }`. Num teclado alemão, "@" é AltGr+Q: escrever um e-mail fecha o programa.
- **Conserto (12.2):** *"AltGr is right_alt, so it counts as `alt` here: on a keyboard that has it, typing "@" can look like Alt plus a key. For a shortcut with the left Alt only, test 0x04 in held_modifier_keys."*

#### AJU-10. A tecla física não serve para escrever, e o cabeçalho não diz

- **Onde:** `physical_key.hpp`, comentário do tipo (texto candidato). O próprio plano (seção 3) diz que a tecla física não serve para *"digitar um nome"*, e que *"O cabeçalho público diz isso com essas palavras"*. Não diz.
- **Quem erra:** o programa 2.3, linha (3), e a tela de "digite seu nome" de qualquer jogo.
- **Conserto (12.1):** *"It does not say what was typed (a name, a chat line), nor which key prints a given letter (the shortcuts undo and copy): both need the layout, which this library does not read yet."*

#### AJU-11. Uma linha de execução só, e nada avisa

- **Onde:** nem `input.hpp`, nem `window.hpp`, nem `display.hpp` falam disso. Dos cabeçalhos desta entrega, só `loop.hpp:429-430` fala.
- **FATO:** fechar o passo troca as listas de lugar, sem trava (`input_event_sequence.cpp:76-90`). E no Windows o sistema põe o teclado e o mouse na fila *"of the thread that created the destination window"* ([About Messages and Message Queues](https://learn.microsoft.com/en-us/windows/win32/winmsg/about-messages-and-message-queues)).
- **Quem erra:** quem abre a janela no `main` e roda o laço numa linha de execução do jogo. No Windows, nenhuma tecla chega. E quem lê `events()` numa linha de execução enquanto o laço roda em outra lê memória que está sendo trocada.
- **Conserto (12.3):** parágrafo `ONE THREAD`: *"Open the window, call step() or pump_events(), and read the input, all from the same thread."* A mesma frase falta em `window.hpp` e em `display.hpp` desde antes desta entrega, e vale um item à parte.

### 4.2 Só se conserta depois quebrando quem usa

#### AJU-12. A porta interna da classe fica aberta para o consumidor

- **Onde:** `input.hpp` (texto candidato). O candidato só declara `struct input_internal_access;` e a faz amiga da classe.
- **FATO (regra da linguagem):** quem inclui o cabeçalho pode completar uma estrutura que só foi declarada. Como ela é amiga, alcança o construtor privado e o ponteiro interno.
- **Quem erra:**

```cpp
namespace glintfx {
struct input_internal_access {
    static gltfx_input fake(input_impl *any) noexcept { return gltfx_input(any); }
};
} // namespace glintfx
```

- **Por que agora:** esse programa compila com o texto candidato, e é recusado com o da seção 12 (FATO, compilado pelo segundo leitor). Completar a estrutura mais tarde quebraria quem já tivesse feito isso.
- **Precedente:** os cinco vizinhos já trazem a estrutura completa no cabeçalho (`display.hpp:105-107`, `window.hpp:179-181`, `loop.hpp:306-308`, `gl/context.hpp:201-203` e `draw2d/renderer_2d.hpp:125-127`). O motivo está escrito em `display.hpp:78-98`.
- **Conserto (12.3):** a estrutura vem completa, só com `make()`, que é definida dentro da biblioteca e nunca exportada.

#### AJU-13. O método ligado ao `on_event` pode devolver resposta, e ela some

- **Onde:** `loop_bind.hpp`, `gltfx_loop_event_bindable` (texto candidato).
- **Quem erra:** `bool on_event(const gltfx_input_event &event) noexcept { return event.physical_key != gltfx_physical_key::escape_key; }`. Compila e liga (FATO, compilado pelo segundo leitor). O Escape não encerra o jogo, e nada avisa. O engano é natural, porque no mesmo laço o `on_frame` devolve `bool` justamente para encerrar.
- **Por que agora:** exigir `void` depois quebra quem já devolve algo. Aceitar mais coisa depois não quebra ninguém.
- **Conserto (12.7):** o conceito passa a exigir `void`, com um caso de `static_assert` em `loop_bind_test`, ao lado dos que a ordem já prevê.

#### AJU-14. `mouse_left` lê-se "botão esquerdo"

- **Onde:** `input_event.hpp`, `gltfx_input_event_kind::mouse_left = 7` (texto candidato).
- **Quem erra:** `if (event.kind == gltfx_input_event_kind::mouse_left) { shoot(); }`. Compila, e atira quando o mouse sai da janela. No mesmo cabeçalho existe `gltfx_mouse_button::left`.
- **Contra esta troca (FATO):** a SFML usa `MouseLeft` para a saída ([documentação](https://www.sfml-dev.org/documentation/3.0.0/structsf_1_1Event_1_1MouseLeft.html)), ao lado de `sf::Mouse::Left`, e não achei relato de confusão. O CPO propôs `mouse_left`, e o CTO tinha aceitado. Que o leitor se engane é INFERÊNCIA minha.
- **A favor:** a SDL3 usa `MOUSE_LEAVE` ([documentação](https://wiki.libsdl.org/SDL3/SDL_EventType)), que não tem o duplo sentido. O nome fica para sempre.
- **Decidido: `mouse_exited = 7` (12.2).** Quem decide nome público é o CTO, e ele confirmou a troca como segundo leitor.
- **Custo, contado por ele:** seis linhas. A do enum, a `:64` de `input_step.cpp`, a `:235` e a `:248` de `input_step_test.cpp`, e a `:407` e a `:473` de `window_mouse_test.cpp` (no `2bb466f9`). Entra nas PRs 1 e 3, antes desta entrega (a ordem, adendo das 15:17). O nome interno `input_fact_kind::mouse_left` fica.

### 4.3 O texto publicado fica devendo, ou fica falso

#### AJU-15. Cinco promessas decididas não estão em cabeçalho nenhum, seis estão pela metade, e faltam dois limites

- **Onde:** o bloco de abertura de `input.hpp` (a ordem). A ordem diz que ele traz a I2 e a I13, e o bloco não as traz.
- **Faltam inteiras:** I6 (o que acontece ao ganhar o teclado), I7 (repetição), I8 (movimentos que se juntam), I10 (o que é `events_lost`) e I14 (mover a janela).
- **Faltam também** os dois limites que a ordem do Windows manda declarar: o AltGr já abaixado no ganho do teclado, e o Shift com o teclado numérico. São INFERÊNCIA daquela ordem, e por isso o texto diz *"may"*.
- **Pela metade:** I2 (cada evento uma vez só, que é a GL-35), I5 (as solturas vêm antes do `focus_lost`), I9 (posição negativa durante o arraste), I12 (a janela abre sem teclado e sem mouse), I13 (o clique que traz a janela para a frente) e I17 (posição zero antes da primeira entrada).
- **Quem erra:** o programa 2.1, linha (2). E quem guarda a própria lista de teclas abaixadas somando descidas e solturas: elas podem não emparelhar (I6), e a lista fica com uma tecla presa.
- **Conserto (12.2 e 12.3):** os parágrafos `ORDER`, `GAINING AND LOSING THE KEYBOARD`, `KEY REPEAT`, `MOVES`, `THE CLICK THAT BRINGS THE WINDOW TO THE FRONT`, `MOVING OR RESIZING THE WINDOW` e `TWO LIMITS ON WINDOWS`, e as frases dos campos. A seção 7 mostra onde cada promessa ficou.

#### AJU-16. No Windows, `step()` pode não voltar enquanto o usuário move a janela ou abre o menu dela

- **Onde:** `loop.hpp:322-330`, a promessa P1: *"step() and present() never block indefinitely, with the exceptions this library declares AND COUNTS"*. O gêmeo está em `display.hpp:138-140`: *"never stalls waiting for the display server"*.
- **FATO:** o bombeio entrega as mensagens com `DispatchMessageW` (`src/platform/win32/display_adapter.cpp:317-321`). Quando o usuário segura a barra de título, o sistema roda um laço próprio ali dentro: *"The operation is complete when DefWindowProc returns"* ([WM_ENTERSIZEMOVE](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-entersizemove)). O menu da janela (Alt+Espaço) tem outro laço do sistema ([WM_ENTERMENULOOP](https://learn.microsoft.com/en-us/windows/win32/menurc/wm-entermenuloop)), e o ramo do Windows o deixa abrir de propósito (`src/platform/win32/key_message.hpp:50-53`). Nenhuma das duas esperas está na P1 nem em `tests/wait_points.txt`.
- **FATO, fora daqui:** a GLFW avisa do mesmo: *"a window move, resize or menu operation will cause event processing to block"* ([glfwPollEvents](https://www.glfw.org/docs/latest/group__window.html)). A SDL3 também: *"may block during resizing or dragging"* ([wiki](https://wiki.libsdl.org/SDL3/AppFreezeDuringDrag)). Na nossa biblioteca eu não medi.
- **Quem erra:** o jogo em rede que confia na P1 e manda o sinal de vida dentro do `on_frame`. O jogador arrasta a janela, o sinal para, e o servidor o derruba.
- **Não nasce aqui.** O texto já é falso hoje no `main`. Ele entra nesta entrega porque a promessa I14 manda o cabeçalho dizer.
- **Conserto (12.3, 12.5 e 12.6):** a P1 declara as duas e diz que o manifesto não as conta; `pump_events()` e a entrada apontam para a P1. O conserto do comportamento é outra conversa (seção 14).

#### AJU-17. Os textos do laço ainda falam só de dois callbacks, e a marca do terceiro não tem teste

- **Onde:** além do que a ordem já lista (P3, P9, P10, o campo e os três "RESERVED"), ficam falsos ou incompletos: `step()` (`loop.hpp:465-471`), `run()` (`:483-494`), `set_callbacks()` (`:509-512`), dez lugares de `loop_bind.hpp` e cinco da R10 em `docs/api-conventions.md`. A tabela da 12.8 traz cada um.
- **A marca de depuração.** `loop_bind.hpp` promete que um objeto já destruído é apanhado na hora, em qualquer encaixe. A prova roda dois casos, `frame` e `render` (`tests/tools/fixtures/loop_mark_fixture.cpp:24-46` e `tests/tools/check_loop_mark_precondition.py:105-108`). Com três encaixes, o terceiro fica sem prova. A casa já teve este mesmo defeito, quando só o primeiro era provado (o relato está no próprio `loop_mark_fixture.cpp:32-41`).
- **Quem erra:** ninguém no primeiro dia. Se a conferência do terceiro encaixe sumir numa mudança, nenhum teste avisa, e quem herda da marca para achar um objeto morto fica sem o aviso. Pelo texto, erra quem chama `step()` por conta própria e fica esperando o `on_event`: o comentário de hoje só avisa que `step()` não chama *"on_frame/on_render/present()"*.
- **Conserto (12.6 a 12.8):** as trocas de texto, e o caso `event` nos dois arquivos de teste. A ordem proibia `tests/tools/**`, e o orquestrador abriu a exceção para esses dois às 14:54.

#### AJU-18. Quatro provas que ninguém agendou

| Frase do cabeçalho | O que falta | Onde entra |
|---|---|---|
| as 130 teclas chegam com o valor certo no Linux | `evdev_key_usage_test` confere 6 das 130. O do Windows confere 129 (a que falta não chega lá) | `every_named_key_comes_from_its_own_linux_code`, no mesmo arquivo. Entrou no ramo da PR 1 às 15:23 (`a940b68b`), com as 130, uma a uma |
| `gltfx_held_modifiers_of()` lê os oito bits | nenhum teste a chama (FATO, busca nos três ramos) | oito casos em `input_event_layout_test`, commit 2 |
| *"A field its kind does not list is zero."* | nenhum teste confere nos dois sistemas, a receita de arrasto depende disso, e no Windows a frase já falhou uma vez (IMP-4) | `a_field_its_kind_does_not_list_is_zero`, em `input_step_test`, na PR 1: fatos com todos os campos preenchidos, e no evento só os da etiqueta. **O núcleo passa a filtrar, decidido pelo segundo leitor.** Hoje ele copia tudo o que recebe (`input_step.cpp:186-195`): um `focus_gained` com tecla, botão e roda preenchidos saiu com tudo (FATO, executado por ele) |
| toda promessa do bloco de abertura | o candidato não tem nenhuma linha `Proved by:` | as linhas da seção 12, na escada da seção 7 |

**Quem erraria:** com uma linha trocada na tabela do Linux, o jogador aperta uma tecla e outra responde. Com uma máscara trocada, `gltfx_held_modifiers_of(event).control` fala do Shift. Hoje as duas estão certas, e nada no repositório impede que deixem de estar.

Os testes da PR 1 cabem lá porque o núcleo ainda não entrou no `main` e é dono dos dois arquivos. A tabela de teclas do Linux eu conferi por script contra os `KEY_*` do kernel instalado e contra a tabela HID do kernel: nenhuma diferença. A prova que falta é a que fica no repositório. A tabela do teste se escreve à mão a partir da norma HID, e não se copia do kernel, que é GPL-2.0.

---

### 4.4 A conexão que cai no Linux

#### AJU-19. Quem carrega uma fase sem ler o sistema pode perder a janela, e o cabeçalho não ensina a saída

- **Onde:** `pump_events()`, em `display.hpp:138-142`, que não diz para que serve chamá-lo no meio de uma carga. E o item (d) de `loop.hpp:431-435`, que avisa da queda, mas fala em *"a callback that blocks for seconds"* e não diz o que fazer.
- **O que acontece.** O compositor guarda os avisos que o programa ainda não leu. Passou do limite, ele fecha a conexão, e a janela some.
- **RELATOS de fora. Na nossa biblioteca ninguém mediu:**
  - no GNOME, com mouse de 1000 Hz: *"it's enough to block window for only 200ms to trigger this"* ([relato 2234](https://gitlab.gnome.org/GNOME/mutter/-/issues/2234));
  - no KDE, com mouse de 8000 Hz: *"Lost connection to Wayland compositor with 8000hz mouse poll rate"* ([relato 486091](https://bugs.kde.org/show_bug.cgi?id=486091));
  - no Firefox: *"if the main thread is blocked long enough and does not read from the wayland socket, the buffer will fill up. Once that happens, the connection gets terminated."* ([relato 1743144](https://bugzilla.mozilla.org/show_bug.cgi?id=1743144), comentário 14).
- **FATO, os limites,** lidos no código de cada um. O tempo é conta minha, com 28 bytes por movimento:

| Compositor | Guarda até | Enche com 1000 por segundo em | Com 8000 por segundo em |
|---|---|---|---|
| Mutter até a 46, que é a do Ubuntu 24.04 | 4 KiB, mais o que couber no sistema | fração de segundo, pelo relato | menos ainda |
| Mutter da 47 em diante, KWin da 6.1.2 em diante | 1 MiB ([a mudança no KWin](https://invent.kde.org/plasma/kwin/-/merge_requests/5984)) | 37 s | 4,7 s |

- **Quem erra:** `if (next != nullptr) { level = load_level(next); }` dentro do `on_frame`, com três segundos de carga. O jogador mexe o mouse enquanto espera, a janela some, e `run()` volta com erro. O autor não vê isso na máquina dele, se o mouse for comum ou o sistema for novo.
- **Por que agora (FATO):** no `main` de hoje a biblioteca não pede o mouse nem o teclado ao sistema. Começa a pedir com as PRs 2 e 3. É aí que o mouse passa a encher essa fila, e este é o primeiro cabeçalho público depois disso.
- **O conserto (12.5 e 12.6):** dois parágrafos em `pump_events()`, `WHILE YOU LOAD` e `WHEN IT FAILS`, e o item (d) aponta para eles. O item (d) guarda a frase *"the compositor can simply drop the connection outright"*, porque `tests/tools/check_loop_callback_truths.py:227-234` a exige ali.

**As três perguntas do orquestrador**

**1. O que o cabeçalho deve dizer a quem carrega uma fase demorada?** Para chamar `pump_events()` durante a carga, mais ou menos tantas vezes quanto desenharia um quadro. Conferi a regra do fecho do passo:
- **Com laço aberto, nada some e nada se repete,** a não ser que falte memória, e aí vem `events_lost`. `pump_events()` não fecha o passo dessa janela (a ordem, seção 3.3), e os avisos esperam o próximo `step()`. Os movimentos seguidos se juntam num só, e por isso a lista não cresce enquanto só o mouse anda (FATO, `input_step.cpp:88-97`).
- **O que já está provado:** a metade do núcleo, em `an_event_between_two_closes_comes_out_in_the_next_step_and_the_closed_list_stays` e em `ten_thousand_edges_in_one_step_all_come_out_in_order`. A metade da fachada ainda não existe: é INFERÊNCIA, pela ordem, até o commit 3.
- **Peço um roteiro a mais** em `a_window_with_a_loop_closes_only_on_its_own_step`, do commit 7: aperta, bombeia, solta, bombeia, clica, bombeia, e só então `step()`. Os eventos saem uma vez cada, e na ordem.
- **Sem laço é diferente:** cada chamada troca a lista. Quem carrega assim precisa ler a entrada depois de cada uma, e o texto diz isso.

**2. Como o jogo fica sabendo que a conexão caiu, e o que existe basta?** Fica sabendo pelo erro que a chamada devolve. Basta para agir, e faltava estar escrito.
- **FATO:** depois da queda, `pump_events()`, `step()` e `run()` falham, e continuam falhando na hora (`display_adapter.cpp:474-488`). O `present()` nem sempre, e por isso o texto não o cita: se a queda aparece na escrita, e não na leitura, nenhum erro fica guardado. Com o vsync desligado, basta então o último quadro estar há mais de 100 ms sem resposta para ele responder `skipped_hidden`, que é sucesso (`egl_context_adapter.cpp:1100` e `:1121-1138`). O primeiro `pump_events()` depois da queda ainda pode dar certo, e o erro vem no segundo (medido em `fatal_error_smoke`). Por isso o item (d) troca *"the very next step()/present() call"* por *"soon after"*.
  - **Atualização (10/12/2026, 15:46, D-WP1-0439):** a escrita que falha com `EPIPE`, ou que acha a conexão quebrada, já não cancela a leitura. A leitura diz o motivo, e o erro sai com `EPROTO` ou `EPIPE`, não mais com código 0. Esta frase descreve o comportamento antes da correção.
- **FATO:** `is_open()` hoje continua respondendo que sim (`display_adapter.hpp:94`). O texto avisa com *"may still answer true"*, e continua verdadeiro se um dia isso mudar.
- **FATO:** o processo continua vivo. A biblioteca não o encerra, ao contrário do Qt, que avisa *"The Wayland connection broke. Did the Wayland compositor die?"* e sai ([código](https://github.com/qt/qtbase/blob/dev/src/plugins/platforms/wayland/qwaylanddisplay.cpp)). O jogo ainda pode salvar.
- **O que não existe é um código de erro próprio.** Quem precisa separar "a conexão caiu" de "só o desenho falhou" chama `pump_events()` depois do erro: se ele falhar também, foi a conexão. O código próprio já é pergunta ao líder, no item `CONNLOST-ERROR-CODE-PRE1`. O texto proposto não fala em código nenhum, e continua verdadeiro com qualquer resposta.

**3. Vale um teste no container, com a janela parada e o mouse andando sem parar?** Para medir a partir de quando cai, não. O número é do compositor, muda com a versão, e já se sabe pela tabela: com 1 MiB e 1000 movimentos por segundo, seriam 37 s parados. Como portão ele mediria o KWin, e não a nossa biblioteca.
- **Vale um teste pequeno da nossa metade,** como item próprio, depois do commit 7. Baixa-se o limite do KWin para 4 KiB (`KWIN_WAYLAND_DEFAULT_MAX_CONNECTION_BUFFER_SIZE=4096`), e algumas centenas de movimentos bastam (INFERÊNCIA).
- **São duas rodadas, e uma não vale sem a outra.** Sem chamar nada: `step()` falha, e o processo segue vivo. Chamando `pump_events()` no meio: não cai, e cada clique chega uma vez. Sem a primeira, a segunda não prova nada.
- **Três cuidados:** a variável vale para o compositor inteiro, e por isso pede um contêiner só deste teste, e mexe na partida do compositor, que a ordem desta fatia manda não tocar; a imagem do CI não tem a libwayland antiga, e não mostra a OPC-6; e o teste é só de Linux, com ausência declarada para o Windows. O item `WL-HUNG-COMPOSITOR-FIXTURE`, do compositor que não responde, é o vizinho natural.

### 4.5 Os dois que vieram do segundo leitor

#### N-1. Clique e roda sem o teclado na janela saem sem os modificadores

- **Onde:** `input.hpp`, parágrafo `THE CLICK THAT BRINGS THE WINDOW TO THE FRONT`. O plano já decidia isso na I13, e a minha primeira versão deixou cair.
- **FATO, executado por ele:** um clique sem o foco sai com os modificadores em zero, mesmo quando o sistema manda o Ctrl junto. O código é o mesmo que li: os modificadores vêm das teclas que a janela viu descer (`input_step.cpp:190`).
- **Quem erra:** Ctrl e roda para dar zoom, com o mouse sobre a janela que não está em uso: a página rola. Ctrl e clique para somar à seleção: a seleção inteira é trocada. Nada avisa.
- **Conserto (12.3):** *"Without the focus the window does not know the modifiers: Ctrl held during such a click or wheel shows as not held."*
- **Prova:** `a_mouse_event_without_focus_has_no_modifiers`, em `input_step_test`, na PR 1. Nasce verde, porque o comportamento já existe.

#### OPC-4. A forma binária de `gltfx_held_modifiers` não tem prova

- **Por que subiu:** ele decidiu que o tipo fica em quatro `bool` para sempre. Um campo a mais mudaria o tamanho e o sentido de `==`. Forma que não pode mudar precisa de teste.
- **Conserto:** um caso no `input_event_layout_test`, commit 2: quatro `bool`, na ordem, quatro bytes. A ordem já o tornou obrigatório (adendo das 15:17).

---

## 5. Os cinco opcionais

- **OPC-1. O nome da tecla convida a ser salvo.** `gltfx_physical_key_name()` diz *"for logs and settings files"* (texto candidato), e nenhuma função lê o nome de volta. Quem grava `letter_w` no arquivo de configuração não consegue carregar. Texto (12.1): *"No function reads the name back: in a settings file, save the number."*
- **OPC-2. As listas não dizem que só crescem.** Só a das etiquetas diz (texto candidato). Texto (12.1 e 12.2): *"Append-only: a value is never renumbered and never reused."* nas três. Nas etiquetas, *"give every switch a `default`"*: sem ele, a próxima etiqueta vira aviso do compilador no programa de quem tratou todas, e quem compila com `-Werror` fica sem compilar. E, no botão sem número, *"It may get a number in a later version"*, como a tecla sem nome já avisa: quem salvou `none` com o código do sistema perde a escolha do jogador nesse dia.
- **OPC-3. `super` não se explica.** `input_event.hpp`, `gltfx_held_modifiers`. Quem só conhece o Windows não acha "a tecla Windows" na lista. Texto (12.2): *"`super` is the key with the logo of the system, such as the Windows key."*
- **OPC-4 subiu de gravidade:** está na 4.5.
- **OPC-5. "O tamanho pode mudar" não diz o que fazer.** `input_event.hpp` (texto candidato). Quem troca só a biblioteca, sem compilar o programa de novo, lê cada campo no lugar errado. Texto (12.2): *"build your program again with each new version."*
- **OPC-6. Com a libwayland antiga, cada `pump_events()` lê pouco.** Cada chamada faz uma leitura só (`display_adapter.cpp:436-472`), e na libwayland 1.22, a do Ubuntu 24.04, uma leitura traz no máximo 4096 bytes, ou 146 movimentos.
  - **FATO, medido pelo segundo leitor:** com 600 eventos de 24 bytes na fila, a 1.22 entrega 170 por chamada. A 1.26 entrega os 600 na primeira.
  - **Quem sofre (conta):** com mouse de 8000 Hz, quem chama menos de 55 vezes por segundo fica para trás, mesmo tendo seguido o cabeçalho.
  - **Decidido por ele:** repetir a leitura enquanto houver o que ler, com teto de 64, em PR própria, antes da 0.14. Não segura esta entrega.
  - **Atualização (10/12/2026, 15:17, D-WP1-0438):** o conserto entrou no `main` como PR #63 (`036042fc`), com teto de 64 leituras, e a 0.13.1.0 o leva. A conclusão de que não segura esta entrega continua valendo.
  - **Uma ressalva minha:** ele disse que nenhuma frase do cabeçalho muda por isso, e julgou a 12.5 sem o parágrafo da carga. Com ele, *"about as often as you would draw a frame"* conta com esse conserto. Por isso os dois saem na mesma versão.

---

## 6. Nome a nome e tipo a tipo

O que está certo tem uma linha. O resto aponta para o achado.

| Nome | Veredito | Observação |
|---|---|---|
| `gltfx_physical_key`, 131 valores | fica | li os 131. O valor é o da norma HID, igual nos dois sistemas. A regra de nome é uma só, conferida por script: a família na frente (`letter_`, `arrow_`, `keypad_`, `f1`), ou `_key` no fim |
| `gltfx_physical_key_name()` | fica | devolve identificador, nunca frase (R7); o texto muda (OPC-1) |
| `gltfx_mouse_button` | fica | 1 a 5 firmes; 6 a 32 com número e sem nome; `none` com o código (IMP-4) |
| `gltfx_input_event_kind` | mudou um nome | `mouse_left` virou `mouse_exited` (AJU-14) |
| `gltfx_held_modifiers` e `gltfx_held_modifiers_of()` | ficam | comparar com `== gltfx_held_modifiers{.control = true}` é a forma que o consumidor acerta. São quatro `bool` para sempre (OPC-4) |
| `gltfx_input_event` | fica | um tipo só com etiqueta; 56 bytes; quem trata pouca coisa lê pouca coisa |
| `sequence`, `received_at`, `kind`, `canceled`, `native_code` | ficam | `received_at` e `native_code` mudam de texto (AJU-8 e IMP-4) |
| `gltfx_input` | fica | um ponteiro só, sem cópia: o que há atrás muda à vontade |
| `has_focus()` | fica | o texto muda (AJU-6) |
| `key_is_down()` e as três contagens de tecla | ficam | `_this_step` no nome evita ler "desde o começo" |
| `held_modifiers()` | fica | ganha comentário (AJU-2) |
| as quatro consultas de botão | ficam | a mesma forma das de tecla |
| `mouse_button_count()` | fica | separa "não há mouse" de "o sistema não diz", e cumpre a ordem do líder de 06/09 (`ESCOPO.md` §6: a resposta *"é medida, nunca fixa"*) |
| `mouse_is_inside_window()`, `mouse_pixel_position()`, `mouse_logical_position()` | ficam | casam com `pixel_size()` e `logical_size()` da janela |
| `wheel_notches_this_step()` | fica | "dente" é a unidade que os dois sistemas sabem dar |
| `events()` | fica | lista emprestada, com prazo dito (R11) |
| `gltfx_window::input()` | fica | o texto muda (AJU-5) |
| `gltfx_on_event_fn` e o campo `on_event` | ficam | nenhum tamanho muda em `gltfx_loop_callbacks` |
| `gltfx_bind_loop_callbacks` e `gltfx_adopt_loop_callbacks` com três métodos | ficam | dois e três métodos se resolvem sem ambiguidade; a trava do retorno entra (AJU-13) |
| `input_internal_access`, `input_impl` | ficam | a primeira vem completa (AJU-12) |

**`unknown` existe em dois tipos**, a tecla e a etiqueta. Quem escreve `using enum` dos dois no mesmo escopo não compila (INFERÊNCIA). O erro aparece na hora e se resolve sozinho: nada a mudar.

---

## 7. Cada promessa, a prova e quando a linha entra

O número do commit é o da seção 8 da ordem. As PRs 1, 2 e 3 entram no `main` antes dela. "Existe" quer dizer que o teste já está em algum dos ramos lidos. Não há I15.

| # | Onde ficou no cabeçalho | Prova | A linha entra no commit |
|---|---|---|---|
| I1 | `WHEN THE ANSWERS CHANGE`; `pump_events()` | `input_step_roster_test` (a nascer, 3); `loop_engine_test` (casos novos, 6); `input_parity_test` (a nascer, 7) | 5, 6 e 7 |
| I2 | `ORDER`; campo `on_event` | `input_event_sequence_test` (existe); `loop_engine_test` (casos novos, 6) | 5 e 6 |
| I3 | `WHAT TO READ` | `input_step_test` (existe) | 5 |
| I4 | `A SHORT TAP`; `key_is_down()` | `input_step_test` (existe); `input_parity_test` (a nascer, 7) | 5 e 7 |
| I5 | `DRAG AND DROP`; `LETTING GO, OR LOSING IT`; `GAINING AND LOSING THE KEYBOARD`; campo `canceled` | `input_step_test` e `focus_transition_test` (existem); `input_parity_test` (a nascer, 7) | 2, 5 e 7 |
| I6 | `GAINING AND LOSING THE KEYBOARD` | `focus_transition_test` (existe); `input_parity_test` (a nascer, 7) | 5 e 7 |
| I7 | `KEY REPEAT` | `key_repeat_schedule_test` (existe) | 5 |
| I8 | `MOVES` | `motion_coalescer_test` (existe) | 5 |
| I9 | `MOVES`; `mouse_is_inside_window()` | `mouse_left_waits_for_the_last_release` (existe); `a_drag_pressed_inside_and_moved_to_negative_stays_inside_until_release` (Windows, `tests/window_mouse_test.cpp`, existe); `a_drag_out_of_the_window_keeps_the_mouse_inside_until_released` (Windows, `tests/parity/input_mouse_test.cpp`, existe); `case_mouse_stays_inside_during_a_drag` (Linux, contêiner, `tests/container/wl_pointer_test.cpp`, existe) | 5 |
| I10 | comentário do evento, parte de `events_lost` | `input_event_sequence_test` (existe, e ganha na PR 1 o caso do estado, IMP-1) | 2 |
| I11 | `gltfx_mouse_button`, `gltfx_physical_key`, o comentário do evento e o campo `native_code` | `pointer_button_number_test`, `evdev_key_usage_test`, `scan_code_key_usage_test`, `side_buttons_are_4_and_5`, `windows_never_produces_a_button_above_5`, `each_button_carries_its_virtual_key_code` e `an_undocumented_side_button_keeps_one_code_for_press_and_release` (existem) | 2 |
| I12 | comentário da classe; `mouse_button_count()` | `a_display_without_a_seat_opens_a_window` (a nascer, 4); `values_outside_the_lists_answer_false_or_zero` (a nascer, 5); `button_count_is_refused_on_wayland`, `button_count_zero_is_no_mouse` e `button_count_follows_the_system_at_each_call` (existiam; removidos pelo PR 369, com a função pública) | 5 |
| I13 | `THE CLICK THAT BRINGS THE WINDOW TO THE FRONT`; `wheel_notches_this_step()` | `a_click_without_focus_is_listed` e `the_wheel_with_focus_and_the_mouse_over_the_window_is_listed` (a nascer, PR 3); `a_mouse_event_without_focus_has_no_modifiers` (a nascer, PR 1) | 5 |
| I14 | `MOVING OR RESIZING THE WINDOW`; P1 do laço | `window_keyboard_test` (existe, com o caso do arraste e o do menu) | 5, e a P1 no 6 |
| I16 | comentário de `gltfx_physical_key` | é o sentido do tipo, e não um comportamento: as tabelas de tecla da I11 o sustentam | 2 |
| I17 | campos de posição e de roda; `mouse_pixel_position()` | `input_step_test` e `wheel_away_from_the_user_is_positive` (existem) | 2 e 5 |

Fora da numeração:
- a forma do evento, os valores das etiquetas e os oito bits dos modificadores: `input_event_layout_test` (a nascer, 2);
- o nome das teclas: `every_key_has_its_own_enumerator_as_name` e `a_value_outside_the_list_is_unknown` (a nascer, 2);
- a janela movida: `input_survives_moving_the_window` (a nascer, 7);
- a carga demorada, em `pump_events()`: `input_event_sequence_test` (existe) e `input_step_roster_test` (a nascer, 3). A linha entra no commit 5;
- a conexão que caiu, em `pump_events()`: `fatal_error_smoke` (existe, e só roda no contêiner) e `pump_error_returns_unchanged_before_on_frame` (existe). A linha entra no commit 5.

**A escada é disciplina, e não do portão.** O portão de citação aceita um comentário pela primeira citação válida, e não olha as outras (`tests/tools/check_claim_citations.py`). Se a linha sair com um teste que ainda não existe ao lado de um que existe, ele passa calado. Por isso:
- a frase que cita dois testes entra primeiro só com o que já existe, e ganha o outro no commit dele;
- `gltfx_window::input()` entra no commit 5 sem linha de prova, e a ganha no 7.

**Duas notas de nome:**
- o plano prova a I14 com `a_key_released_during_a_window_move_is_released_when_the_move_ends`; no código o caso se chama `a_lost_release_of_an_ordinary_key_waits_for_the_size_loop_end`, dentro de `window_keyboard_test`;
- os testes internos continuam dizendo `mouse_left`, mesmo que o nome público mude.

**O que o texto não promete, de propósito:**
- que um `pump_events()` que falha não fecha nada. A regra está na ordem (seção 3.3), mas nenhum teste previsto a prova. Só o `step()` tem o dele;
- depois de quanto tempo a conexão cai, nem quantas chamadas por segundo bastam. Os dois números são do compositor e do mouse (AJU-19).

---

## 8. Casos de borda

| Caso | O que acontece | Onde o cabeçalho diz |
|---|---|---|
| Valor fora da lista | responde falso ou zero; o nome é `"unknown"` | comentário da classe e `gltfx_physical_key_name()` |
| Tecla sem nome, botão sem número | chegam como `unknown` e `none`, com o código do sistema; as consultas não respondem por eles | `gltfx_physical_key`, `gltfx_mouse_button` |
| Sem memória para a lista | a lista termina em `events_lost`, que traz o estado de depois do último evento; as consultas continuam certas | comentário do evento |
| Sem memória ao abrir | `gltfx_window::open()` recusa com `out_of_memory`, sem nada pela metade | já é a regra de `open()` |
| Sem teclado ou sem mouse | a janela abre, e nada está abaixado | comentário da classe |
| Janela movida | a referência continua boa | `gltfx_window::input()` |
| Janela de onde se moveu | chamar `input()` é erro de quem usa, como em `logical_size()`. Só `is_open()` responde, com falso (`src/platform/window/window_facade.cpp:210-240`) | `gltfx_window::input()` |
| Variável que recebe outra janela | a referência antiga morre (AJU-5) | `gltfx_window::input()` |
| Duas janelas, dois laços | cada uma fecha no seu `step()` (AJU-4) | `WHEN THE ANSWERS CHANGE` |
| Duas janelas, um laço | a outra fecha a cada `step()` alheio | `WHEN THE ANSWERS CHANGE` |
| Duas janelas, nenhum laço | as duas fecham a cada `pump_events()` | `pump_events()` |
| Duas linhas de execução | não pode; copie os eventos e entregue a cópia (AJU-11) | `ONE THREAD` |
| `step()` dentro do `on_event` | não derruba o programa, mas eventos se perdem | campo `on_event` |
| `run()` ou `set_callbacks()` dentro do `on_event` | recusados com `"running"` | P9 |
| O passo que recebeu o pedido de fechar | os eventos dele ainda são entregues | `run()` |
| Carga demorada sem chamar nada | no Windows, a janela aparece como "não responde" e volta; no Linux, o compositor pode fechar a conexão | `pump_events()`, e o item (d) de `loop.hpp` |
| Carga demorada com `pump_events()` no meio, laço aberto | os eventos esperam o próximo `step()`, e chegam uma vez cada | `pump_events()` |
| A mesma, sem laço | cada chamada troca a lista: leia depois de cada uma | `pump_events()` |
| A conexão caiu | toda chamada falha na hora, `is_open()` ainda pode responder que sim, e o programa segue vivo | `pump_events()` |

As linhas sobre falta de memória ao abrir, janela movida, duas janelas, `on_event` e carga com laço aberto vêm da ordem, e não de código: essa parte ainda não existe em ramo nenhum. A carga sem chamar nada vem de relatos e da documentação da Microsoft, e nós não a medimos.

---

## 9. O que muda depois sem quebrar quem já usa

**Não quebra:**
- etiqueta nova, que é como o texto digitado vai entrar (texto candidato, seção 10.7): o cabeçalho manda ignorar a que não se conhece, e pôr `default` em todo `switch`;
- nome de tecla novo, e consulta nova em `gltfx_input`;
- tudo o que está atrás do ponteiro de `gltfx_input`.

**Quebra, e por isso se decide agora:**
- renomear qualquer coisa (AJU-14);
- exigir do `on_event` um retorno que hoje é livre (AJU-13);
- completar a porta interna (AJU-12);
- dar código de erro próprio à conexão que caiu. É a pergunta `CONNLOST-ERROR-CODE-PRE1`, que já está com o líder;
- mudar o tamanho do evento. Até a 1.0 pode, e o cabeçalho manda compilar de novo. Sobram quatro bytes no fim, só de alinhamento: um campo de até quatro bytes cabe sem mudar o tamanho.

**Compila igual, e muda o que o programa recebe:** dar nome a uma tecla que hoje chega como `unknown`, ou número a um botão que hoje chega como `none`. O cabeçalho avisa dos dois, e manda a tela de configuração recusar `unknown`.

---

## 10. R1 a R11 de `docs/api-conventions.md`, uma a uma

- **R1 (retorno único `gltfx_rslt<T>`): cumprida.** Só `mouse_button_count()` pode falhar, e devolve `gltfx_rslt<std::uint32_t>`, com a recusa `unsupported`. As outras consultas não têm como falhar.
- **R2 (`[[nodiscard]]`): cumprida.** Está em toda consulta nova, e no `make()` interno.
- **R3 (`noexcept`; a falha interna degrada): cumprida.** Tudo é `noexcept`. A lista usa alocação que não lança, e a falta de memória vira `events_lost` em vez de derrubar o programa. O portão `noexcept_alloc_test` confere em todo build.
- **R4 (valor desconhecido nunca é comportamento indefinido): cumprida desde `b3bcdefe`**, com a frase da IMP-3 trocada. Tecla, botão e nome fora da lista têm resposta escrita.
- **R5 (aloca e libera do mesmo lado): cumprida.** Nada atravessa a fronteira com dono. O evento é valor de cópia trivial, e `gltfx_input` mora dentro da janela.
- **R6 (nome sem colisão): cumprida por varredura,** na seção 11. No CI, quem responde são `public_name_collision_test` e `header_hygiene_test`.
- **R7 (identificador, nunca frase): cumprida.** `gltfx_physical_key_name()` devolve o nome do enumerador, sem espaço e sem idioma.
- **R8 (callback é ponteiro simples com contexto): cumprida.** `gltfx_on_event_fn` tem a forma dos outros dois, com `noexcept` no tipo.
- **R9 (evento de log): não se aplica.** O evento de entrada não passa pelo log.
- **R10 (as quatro camadas do laço): cumprida no desenho, devendo no texto e numa prova.** As camadas 1 a 3 servem ao `on_event` sem mudança de forma. Faltam as trocas da 12.8 e o caso `event` da camada 4 (AJU-17).
- **R11 (memória emprestada à biblioteca só durante a chamada): não se aplica, e o contrário dela aparece aqui.** Em `events()` quem empresta é a biblioteca, e o consumidor é quem não pode guardar. O cabeçalho diz o prazo, e a R11 ganha uma frase para ninguém confundir os dois sentidos (12.8).

**As leis do projeto que pesam aqui:**
- **GL-17:** três cabeçalhos novos, um assunto em cada: a tecla, o evento e a consulta.
- **GL-19:** `gltfx_input` é opaca. O evento, os modificadores e os enums são tipos de valor, e neles a forma é o contrato.
- **GL-21:** nomes em inglês e `snake_case`.
- **GL-22:** nenhuma exceção atravessa.
- **GL-35:** a promessa está no parágrafo `ORDER`: cada evento uma vez, na ordem em que a biblioteca o recebeu. O jogador que aperta confirmar duas vezes numa tela de carga dá duas descidas, nunca três e nunca fora de ordem.
- **GL-36:** controle de jogo não entra neste tipo. Ele não pertence a uma janela.

---

## 11. Colisão de nomes (R6)

Varri 208 nomes distintos: as teclas, os botões, as etiquetas, os tipos, os campos, os métodos, as funções, os parâmetros e os nomes que este parecer propõe, entre eles `mouse_exited` e `make`. A busca é por `#define` com a grafia exata.

| Onde | Arquivos lidos | Achados | O instrumento enxerga? |
|---|---|---|---|
| Linux: `/usr/include`, GCC 16 e Clang 21 a 23 | 18817 (8 não abriram) | 1: `key`, em `p11-kit/pkcs11.h:282` | sim: achou `errno`, `minor`, `stdin`, `tab` e `print_screen` |
| MinGW x86_64 | 3107 | 0 | sim: `near`, `far`, `small`, `interface`, `min`, `IN` |
| MinGW i686 | 203 | 0 | sim: `interface`, `min` |
| SDK da Microsoft 10.0.26100.0 e VC 14.51 | 5107 | 0 | sim: `near`, `far`, `small`, `interface`, `min`, `IN`, `TRUE` |

- **`key` não quebra nada.** Aqui ele só é nome de parâmetro. A macro troca a palavra dos dois lados, e a declaração continua a mesma. Lembro que o portão da casa não varre nome de parâmetro.
- **O SDK real já foi lido**, dentro da imagem de build, sem rede e sem montagem. A ordem tratava essa resposta como coisa só do CI. O CI continua sendo quem decide, porque inclui os arquivos em vez de só procurar texto.

---

## 12. O texto final

Este é o texto que libero. Cada bloco veio por script dos arquivos que passaram no `clang-format` do projeto e na sonda do portão de citação (seção 13). Onde o bloco mostra só o que entra ou o que muda numa classe, a legenda diz.

As linhas `Proved by:` aparecem todas, como ficam no fim da fatia. Entram na escada da seção 7.

**O que mudou desde a primeira versão, das 14:53.** Quem já copiou algum bloco troca só estes. T1 a T5 são os nomes que o segundo leitor deu às trocas dele, e já estão aplicadas aqui.

| Bloco | O que mudou | De onde veio | O segundo leitor viu |
|---|---|---|---|
| 12.2, comentário do evento | T1 e T2: `events_lost` traz os campos comuns | segundo leitor (IMP-1) | sim |
| 12.2, campo `native_code` | diz que código é o do botão no Windows | orquestrador (IMP-4) | sim |
| 12.3, `DRAG AND DROP` | T5: no `events_lost` a peça volta ao lugar, e `drop()` também aceita a mão vazia | segundo leitor | sim |
| 12.3, `THE CLICK THAT BRINGS THE WINDOW TO THE FRONT` | T3: sem o foco não há modificadores | segundo leitor (N-1) | sim |
| 12.3, `TWO LIMITS ON WINDOWS` | T4: depois da soltura falsa vem uma descida falsa | segundo leitor | sim |
| 12.5, `pump_events()` | dois parágrafos novos: a carga e a queda. A linha de prova da queda é a do segundo leitor, e o texto não cita `present()` | AJU-19 | sim |
| 12.6, item (d) | a saída para quem carrega, e as chamadas que falham, sem `present()` | AJU-19 | sim |

A 12.1, a 12.4, a 12.7, a 12.8 e o resto da 12.6 não mudaram.

**Copie daqui, e não de `prova/C`.** Aquela pasta é a bancada em que o segundo leitor compilou: traz a 12.1, a 12.2 e a 12.3 com as trocas, e só o código da 12.4 e da 12.7. Os comentários da 12.4, a 12.5 inteira, a 12.6 inteira, o exemplo da 12.7 e as trocas da 12.8 não estão lá (FATO, comparei às 15:24).

### 12.1 `include/glintfx/platform/input/physical_key.hpp` (novo, commit 2)

As 131 linhas do enum são as do núcleo, em `c21c544d`, sem nenhuma diferença (conferido por `diff`). Aqui vai o que está antes e depois delas.

```cpp
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string_view>

#include <glintfx/export.hpp>

// platform/input/physical_key.hpp - which key of the keyboard was pressed, by its place
// (docs/auditoria-api-input.md).

namespace glintfx {

// The PLACE of a key on the keyboard, never the letter printed on it.
// letter_z is the key that has Z on a United States keyboard. On a French one that place prints W:
// Ctrl+letter_z there is the user pressing Ctrl+W. Use this type for movement and for actions the
// player can rebind. It does not say what was typed (a name, a chat line), nor which key prints a
// given letter (the shortcuts undo and copy): both need the layout, which this library does not
// read yet.
// The value is the HID usage of the key (page 0x07), the same on every system: save this value, and
// never native_code. Append-only: a value is never renumbered and never reused.
// A key this library has no name for arrives as `unknown`, with native_code. It may get a name in a
// later version, so a screen that rebinds keys must refuse `unknown`.
// 16 bits: gltfx_input_event carries this type, and its layout is public;
// a narrower type would change that layout.
// Proved by: evdev_key_usage_test (the key of each Linux code) and scan_code_key_usage_test (the
// key of each Windows code).
enum class gltfx_physical_key : std::uint16_t { // NOLINT(performance-enum-size) reason: see the
                                                // paragraph above
    unknown = 0,
    letter_a = 0x04,
```

Seguem as outras teclas, na ordem do núcleo, até a última:

```cpp
    right_super = 0xE7,
};

// The enumerator's own name ("letter_a", "enter_key"), in English, for logs. It is NOT what is
// printed on the key. "unknown" for a value outside the list. No function reads the name back: in a
// settings file, save the number.
// Proved by: `every_key_has_its_own_enumerator_as_name`, `a_value_outside_the_list_is_unknown`.
[[nodiscard]] GLINTFX_API std::string_view gltfx_physical_key_name(gltfx_physical_key key) noexcept;

} // namespace glintfx
```

### 12.2 `include/glintfx/platform/input/input_event.hpp` (novo, commit 2)

```cpp
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <type_traits>

#include <glintfx/core/time.hpp>
#include <glintfx/core/vec2.hpp>
#include <glintfx/platform/input/physical_key.hpp>

// platform/input/input_event.hpp - one thing that happened to the keyboard or to the mouse of a
// window (docs/auditoria-api-input.md). gltfx_input::events() (input.hpp) lists them, and
// gltfx_loop_callbacks::on_event (platform/loop/loop.hpp) hands them over one at a time.

namespace glintfx {

// 1 to 5 mean the same on every system. side_1 and side_2 are usually "back" and "forward".
// Buttons 6 to 32 have a number and no name here: where the system reports them, they arrive as
// static_cast<gltfx_mouse_button>(6) and so on, and the queries of gltfx_input answer for them.
// Which button gets which of these numbers is up to the system.
// `none` is a button with no number at all: native_code tells one from another. It may get a number
// in a later version.
// Append-only: a value is never renumbered and never reused.
// 16 bits: gltfx_input_event carries this type, and its layout is public;
// a narrower type would change that layout.
// Proved by: pointer_button_number_test (the number of each Linux code).
// Proved by: `side_buttons_are_4_and_5`, `windows_never_produces_a_button_above_5` (Windows).
enum class gltfx_mouse_button : std::uint16_t { // NOLINT(performance-enum-size) reason: see the
                                                // paragraph above
    none = 0,
    left = 1,
    middle = 2,
    right = 3,
    side_1 = 4,
    side_2 = 5,
};

// More kinds will come: ignore a kind you do not know, and give every switch a `default`.
// Append-only: a value is never renumbered and never reused.
// 16 bits: gltfx_input_event carries this type, and its layout is public;
// a narrower type would change that layout.
enum class gltfx_input_event_kind : std::uint16_t { // NOLINT(performance-enum-size) reason: see the
                                                    // paragraph above
    unknown = 0,
    key_pressed = 1,
    key_released = 2,
    key_repeated = 3,
    focus_gained = 4,
    focus_lost = 5,
    mouse_entered = 6,
    mouse_exited = 7,
    mouse_moved = 8,
    mouse_button_pressed = 9,
    mouse_button_released = 10,
    wheel_scrolled = 11,
    events_lost = 12,
};

// Modifiers by the PLACE of the key, left and right together, never by the layout, and never the
// state of Caps Lock. Compare the whole value to ask for "only Ctrl". `super` is the key with the
// logo of the system, such as the Windows key.
// AltGr is right_alt, so it counts as `alt` here: on a keyboard that has it, typing "@" can look
// like Alt plus a key. For a shortcut with the left Alt only, test 0x04 in held_modifier_keys.
struct gltfx_held_modifiers {
    bool shift = false;
    bool control = false;
    bool alt = false;
    bool super = false;

    friend constexpr bool operator==(const gltfx_held_modifiers &,
                                     const gltfx_held_modifiers &) noexcept = default;
};

// Every event carries sequence, received_at, kind, held_modifier_keys and the two mouse positions.
// Beyond those:
//   key_pressed, key_repeated                       physical_key, native_code
//   key_released                                    physical_key, native_code, canceled
//   mouse_button_pressed                            mouse_button, native_code
//   mouse_button_released                           mouse_button, native_code, canceled
//   wheel_scrolled                                  wheel_notches
// A field its kind does not list is zero.
// A release may come with native_code zero, unless the key is `unknown` or the button is `none`:
// match a release with its press by physical_key or by mouse_button.
// events_lost: memory ran out, and the rest of the events of the step are missing from the list. It
// is always the last one there. Its received_at is the one of the first event missing; its
// modifiers and positions are the ones after the last. The queries of gltfx_input counted them all,
// so read the state again from them.
// The size may change before version 1.0: build your program again with each new version.
// Proved by: input_event_layout_test (the place of each field, the number of each kind), and
// input_step_test (the fields of each kind).
// Proved by: input_event_sequence_test (events_lost, with memory denied at the start and later).
struct gltfx_input_event {
    // Grows along one window; never repeats, never goes back. It skips the numbers of lost events.
    std::uint64_t sequence = 0;
    // When this library read it from the system, on the clock of gltfx_now(), and not the moment of
    // the finger: events that waited during a slow frame carry almost the same time.
    gltfx_time_point received_at{};
    gltfx_input_event_kind kind = gltfx_input_event_kind::unknown;
    gltfx_physical_key physical_key = gltfx_physical_key::unknown;
    gltfx_mouse_button mouse_button = gltfx_mouse_button::none;
    // One bit per key, after this event: left_control 0x01, left_shift 0x02, left_alt 0x04,
    // left_super 0x08, then the right ones, 0x10 to 0x80. gltfx_held_modifiers_of() reads it.
    std::uint8_t held_modifier_keys = 0;
    // The user did NOT let go: the window lost the keyboard or the mouse, or the device is gone.
    bool canceled = false;
    // The system's own code; differs between systems. On Windows, a button with a name here has its
    // virtual-key code (VK_LBUTTON and so on).
    // Proved by: `each_button_carries_its_virtual_key_code`.
    std::uint32_t native_code = 0;
    // Where the mouse was at this event, or last was. (0, 0) is the upper left corner of the
    // window's area, y grows DOWN. (0, 0) also before the mouse first enters the window.
    gltfx_vec2_screen mouse_pixel_position{};   // the unit of pixel_size() and of drawing
    gltfx_vec2_screen mouse_logical_position{}; // the unit of logical_size()
    // 1.0 is one notch. A touchpad and a fine wheel send fractions: add them up, and never round
    // each one. +y is AWAY from the user, the opposite sense of the positions; +x is right. A
    // setting of the system ("natural scrolling") can turn both around.
    gltfx_vec2_screen wheel_notches{};
};

static_assert(std::is_standard_layout_v<gltfx_input_event>);
static_assert(std::is_trivially_copyable_v<gltfx_input_event>);
static_assert(sizeof(gltfx_input_event) == 56);

// What was held at this event. For a shortcut, ask this, and not gltfx_input::held_modifiers():
// Ctrl can be up again at the end of the step.
// Proved by: input_event_layout_test (each of the eight bits, one at a time).
[[nodiscard]] constexpr gltfx_held_modifiers
gltfx_held_modifiers_of(const gltfx_input_event &event) noexcept {
    const unsigned keys = event.held_modifier_keys;
    return gltfx_held_modifiers{.shift = (keys & 0x22U) != 0U,
                                .control = (keys & 0x11U) != 0U,
                                .alt = (keys & 0x44U) != 0U,
                                .super = (keys & 0x88U) != 0U};
}

} // namespace glintfx
```

**Reserva: só se a PR 1 fechar sem o acréscimo da IMP-1.** Nesse caso entram estes dois trechos, no lugar do começo do comentário do evento e da parte de `events_lost`:

```cpp
// Every event except events_lost carries sequence, received_at, kind, held_modifier_keys and the
// two mouse positions. Beyond those:

// events_lost carries only sequence, received_at and kind. Memory ran out, and the rest of the
// events of the step are missing from the list: it is always the last one there. The queries of
// gltfx_input counted them all, so read the state again from them.
```

### 12.3 `include/glintfx/platform/input/input.hpp` (novo, commit 5)

```cpp
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <span>

#include <glintfx/core/err.hpp>
#include <glintfx/core/vec2.hpp>
#include <glintfx/export.hpp>
#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/input/physical_key.hpp>

// platform/input/input.hpp - the keyboard and the mouse of one window
// (docs/auditoria-api-input.md). gltfx_window::input() (platform/window/window.hpp) gives it.
//
// WHAT TO READ. The state (key_is_down(), the positions) is what was true at the END of the step:
// use it to walk and to point. The counts say how many times something happened in the step: use
// them for a jump or for a choice in a menu. The events say in which order it happened, and where
// the mouse and the modifiers were each time: use them to drag and drop and for shortcuts. The
// state and the counts are made from the same events.
// Proved by: input_step_test (the state and the counts against the list of the same step).
//
// WHEN THE ANSWERS CHANGE. Every query below answers about the last CLOSED step, and nothing here
// changes between two closes, except mouse_button_count(), which asks the system when you call it.
//   A window with an open gltfx_loop closes its step once, at the end of that loop's own step(),
//   and nowhere else: while nobody calls that step(), the answers stay the same.
//   A window without one closes once per step() of another window's loop on the same display, and
//   once per gltfx_display::pump_events() you call. When that is more than once per frame (two
//   loops, or two pumps), read the input after each one: the next close replaces the counts and
//   the events.
// What arrives between two closes waits for the next one. A step() that fails closes nothing.
// Proved by: input_step_roster_test (which windows close, with and without a loop).
// Proved by: loop_engine_test (once per step, after its last pump, and not when it fails).
// Proved by: input_parity_test (two windows on a real system).
//
// ORDER. Each event arrives once, in the order this library received it, and run() hands every
// event of the step to on_event before it calls on_frame.
// Proved by: input_event_sequence_test (the list) and loop_engine_test (on_event, then on_frame).
//
// A SHORT TAP. A key pressed and released inside one step is not down at its end, and is still
// counted: ask for `key_is_down(k) || key_presses_this_step(k) > 0`.
// Proved by: input_step_test and input_parity_test (one press, one release, and the key up).
//
// DRAG AND DROP. Follow the events. Each one has the place of the mouse at its own moment; the
// queries have only the last place of the step.
//   for (const gltfx_input_event &event : window.input().events()) {
//       if (event.kind == gltfx_input_event_kind::events_lost) { put_back(); }
//       if (event.mouse_button != gltfx_mouse_button::left) { continue; }
//       if (event.kind == gltfx_input_event_kind::mouse_button_pressed) {
//           grab(event.mouse_pixel_position);
//       }
//       if (event.kind == gltfx_input_event_kind::mouse_button_released) {
//           if (event.canceled) { put_back(); } else { drop(event.mouse_pixel_position); }
//       }
//   }
// On events_lost the release can be one of the events that are missing, so the piece goes back.
// With nothing in the hand, put_back() and drop() must do nothing: a click on an empty place gets
// there.
// LETTING GO, OR LOSING IT. The counts tell the two apart, without the place and the order:
// `mouse_button_releases_this_step(b) > mouse_button_canceled_releases_this_step(b)` is the user
// letting go. Otherwise, `mouse_button_canceled_releases_this_step(b) > 0` means it was canceled.
// Proved by: input_step_test (a canceled release is in both counts, a real one in the first only).
//
// GAINING AND LOSING THE KEYBOARD. When the window loses it, every key and every button held is
// released first, with canceled = true, and focus_lost comes after. When the window gains it,
// Shift, Ctrl, Alt and Super already held are down from focus_gained on, with no press; any other
// key already held is ignored until the user lets it go and presses it again. So presses and
// releases may not pair: ask key_is_down(), and do not keep your own list of held keys.
// Proved by: focus_transition_test and input_parity_test (a key and a Shift held across it).
//
// KEY REPEAT. While a key is held, key_repeated comes at the rate the user chose in the system, at
// most once per key in a step, and never for a modifier. With several keys held, count on it only
// for the last one pressed. It is not counted as a press: to walk, ask key_is_down().
// Proved by: key_repeat_schedule_test (once per step, never a modifier, the last key pressed).
//
// MOVES in a row may arrive as one, with the exact last position. While a button pressed inside is
// held, the mouse is followed outside the window too: its position can be negative, and
// mouse_exited comes only after the last release.
// Proved by: motion_coalescer_test (never across another event, nor across the end of the step).
// Proved by: `mouse_left_waits_for_the_last_release`, `a_drag_pressed_inside_and_moved_to_negative_stays_inside_until_release`
// (Windows), `a_drag_out_of_the_window_keeps_the_mouse_inside_until_released` (Windows, parity) and
// `case_mouse_stays_inside_during_a_drag` (Linux, container).
//
// THE CLICK THAT BRINGS THE WINDOW TO THE FRONT arrives like any other when the system sends it (in
// some systems the user chooses), before or after focus_gained. The mouse does not wait for the
// keyboard: it enters, moves, clicks and exits with has_focus() false too. Without the focus the
// window does not know the modifiers: Ctrl held during such a click or wheel shows as not held.
// Proved by: `a_click_without_focus_is_listed`, `a_mouse_event_without_focus_has_no_modifiers`.
//
// MOVING OR RESIZING THE WINDOW, or opening its menu, leaves no key stuck. On Windows, step() and
// pump_events() may not return while the user does it (P1, platform/loop/loop.hpp).
// Proved by: window_keyboard_test (a release lost in the move, or in the menu, comes at its end).
//
// TWO LIMITS ON WINDOWS. AltGr already held when the window gains the keyboard may show
// left_control down too, until AltGr is let go. Shift held while a number of the keypad is pressed,
// with Num Lock on, may give a release of Shift, and then a press, that the user did not make.
//
// FIXED STEP. Read the counts once in on_frame, keep the answer, and let the first fixed step use
// it. Read inside the fixed step, they vanish with zero steps and double with two.
//   if (input.key_presses_this_step(gltfx_physical_key::space_key) > 0) { jump_asked = true; }
//   const gltfx_fixed_step_result fixed = gltfx_fixed_step_accumulate(physics, tick.elapsed);
//   for (std::uint32_t i = 0; i < fixed.steps; ++i) {
//       if (jump_asked) { jump(); jump_asked = false; }
//       simulate();
//   }
//
// ONE THREAD. Open the window, call step() or pump_events(), and read the input, all from the same
// thread. A step that closes replaces the answers and the list while another thread may be reading
// them, and on Windows the input of a window goes only to the thread that opened it. To use the
// input elsewhere, copy the events (they are plain values) and hand over the copy.

namespace glintfx {

struct input_impl;
class gltfx_input;

// Lets this library build a gltfx_input, and nobody else: make() is declared here and defined only
// inside the library, never exported (why: display_internal_access, platform/window/display.hpp).
struct input_internal_access {
    [[nodiscard]] static gltfx_input make(input_impl *impl) noexcept;
};

// The keyboard and the mouse of one window, as they were when its last step closed. Owned by the
// window: the reference stays good when the window is moved, and ends when the window is destroyed
// or replaced by another one (gltfx_window::input(), platform/window/window.hpp).
// A window opens without a keyboard and without a mouse too: nothing is down, nothing is counted.
// `unknown`, `none` and any value that no key and no button has answer false or zero. Buttons 6 to
// 32 have no name and are answered like the others: static_cast<gltfx_mouse_button>(6).
// Proved by: `values_outside_the_lists_answer_false_or_zero`, `input_survives_moving_the_window`.
// Proved by: `a_display_without_a_seat_opens_a_window` (Linux).
class gltfx_input {
  public:
    gltfx_input(const gltfx_input &) = delete;
    gltfx_input &operator=(const gltfx_input &) = delete;

    // Whether keys come to this window. Without a keyboard it stays false on Linux. To pause when
    // the user leaves the window, ask gltfx_window::state(gltfx_window_state_bit::active): whether
    // the system shows the window as the one in use.
    [[nodiscard]] GLINTFX_API bool has_focus() const noexcept;

    // The state at the END of the step. A key pressed and released inside one step is not down, and
    // its press is still counted: ask for both when a short tap must not be missed.
    [[nodiscard]] GLINTFX_API bool key_is_down(gltfx_physical_key key) const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t
    key_presses_this_step(gltfx_physical_key key) const noexcept;
    // Every release, canceled ones included. The second answers how many of them were canceled.
    [[nodiscard]] GLINTFX_API std::uint32_t
    key_releases_this_step(gltfx_physical_key key) const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t
    key_canceled_releases_this_step(gltfx_physical_key key) const noexcept;
    // At the END of the step too. For a shortcut, ask gltfx_held_modifiers_of() on the event of the
    // key: Ctrl can be up again by now.
    [[nodiscard]] GLINTFX_API gltfx_held_modifiers held_modifiers() const noexcept;

    [[nodiscard]] GLINTFX_API bool mouse_button_is_down(gltfx_mouse_button button) const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t
    mouse_button_presses_this_step(gltfx_mouse_button button) const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t
    mouse_button_releases_this_step(gltfx_mouse_button button) const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t
    mouse_button_canceled_releases_this_step(gltfx_mouse_button button) const noexcept;
    // How many buttons the mouse has; 0 is "no mouse". Refused with `unsupported` where the system
    // does not say, which is every Wayland system: that is not "no mouse". Asked to the system at
    // each call, not at the close of the step.
    // Proved by (removed with the public function, PR 369): `button_count_is_refused_on_wayland`,
    // `button_count_zero_is_no_mouse` and `button_count_follows_the_system_at_each_call`.
    [[nodiscard]] GLINTFX_API gltfx_rslt<std::uint32_t> mouse_button_count() const noexcept;

    // Stays true while a button pressed inside is held, even with the mouse outside.
    [[nodiscard]] GLINTFX_API bool mouse_is_inside_window() const noexcept;
    // The last position known, at the END of the step; (0, 0) before the mouse first enters. The
    // place of a click is in its event.
    [[nodiscard]] GLINTFX_API gltfx_vec2_screen mouse_pixel_position() const noexcept;
    [[nodiscard]] GLINTFX_API gltfx_vec2_screen mouse_logical_position() const noexcept;
    // The sum of the step, in notches, with fractions (wheel_notches, input_event.hpp). Promised
    // only while the window has the keyboard focus and the mouse is over it; in any other case the
    // system decides whether the wheel comes here.
    // Proved by: `the_wheel_with_focus_and_the_mouse_over_the_window_is_listed`,
    // `wheel_away_from_the_user_is_positive`.
    [[nodiscard]] GLINTFX_API gltfx_vec2_screen wheel_notches_this_step() const noexcept;

    // The events of the step, in the order they were received. The library owns this memory, and it
    // is good until the next step closes: copy the events you keep, and never keep the list.
    [[nodiscard]] GLINTFX_API std::span<const gltfx_input_event> events() const noexcept;

  private:
    friend struct input_internal_access;
    explicit gltfx_input(input_impl *impl) noexcept : m_impl(impl) {}

    input_impl *m_impl = nullptr;
};

} // namespace glintfx
```

### 12.4 `include/glintfx/platform/window/window.hpp` (commit 5)

Só o que entra. Sai também a expressão "input delivery" do comentário de `:274-275`, como a ordem manda.

```cpp
class gltfx_input; // <glintfx/platform/input/input.hpp> defines it

class gltfx_window {
  public:
    // The keyboard and the mouse of this window. Include <glintfx/platform/input/input.hpp> to use
    // it. The reference stays good after the window is moved. It ends when the window is destroyed,
    // and when another window is assigned to the same variable: call input() again after that. On a
    // moved-from window this call is a precondition violation, like logical_size().
    // Proved by: `input_survives_moving_the_window`.
    [[nodiscard]] GLINTFX_API const gltfx_input &input() const noexcept;
};
```

A ordem comparava com *"every other query here"*. Troquei por `logical_size()`, porque `is_open()` é uma consulta e responde falso numa janela de onde se moveu.

### 12.5 `include/glintfx/platform/window/display.hpp` (commit 5)

O comentário entra depois do que já existe em `:138-142`. São três assuntos: quem fecha o passo, o que fazer enquanto o programa carrega, e o que quer dizer uma falha.

```cpp
class gltfx_display {
  public:
    // Each call that succeeds also closes the input step of every window of this display that has
    // no open gltfx_loop: read gltfx_window::input() after each call. A window with an open loop is
    // not touched: its step closes in that loop's own step() (platform/input/input.hpp, WHEN THE
    // ANSWERS CHANGE). On Windows this call may not return while the user moves or resizes a
    // window, or has the menu of one open (P1, platform/loop/loop.hpp).
    // Proved by: input_step_roster_test and input_parity_test (two windows, one step per pump).
    //
    // WHILE YOU LOAD, or do any other long work on this thread, go on calling it, about as often as
    // you would draw a frame: between two files, for example. A program that reads nothing for some
    // seconds is shown as not responding on Windows. On Linux the compositor can close its
    // connection: with a fast mouse, a fraction of a second can be enough.
    // With a loop open, every event waits for the next step() and comes once. That step brings what
    // the user pressed meanwhile too: skip its input if it should not count. Without a loop, each
    // call replaces the input of the one before.
    // Proved by: input_event_sequence_test (what arrives between two closes) and
    // input_step_roster_test (a pump leaves a window with an open loop alone).
    //
    // WHEN IT FAILS on an open display, the connection is gone, and the windows with it. On Linux
    // that happens when the compositor ends, or closes the connection of a program that read
    // nothing for too long. From then on every call fails at once, and step() and run() fail too:
    // leave your loop. Do not count on is_open(): it may still answer true. Your program goes on
    // running, so you can still save.
    // Proved by: `fatal_error_smoke` (the compositor ends, and reading keeps failing) and
    // `pump_error_returns_unchanged_before_on_frame` (that failure ends run()).
    [[nodiscard]] GLINTFX_API gltfx_rslt<void> pump_events() noexcept;
};
```

### 12.6 `include/glintfx/platform/loop/loop.hpp` (commit 6)

As quatro promessas que mudam, inteiras. As outras ficam como estão.

```cpp
//   P1. step() and present() never block indefinitely, with the
//       exceptions this library declares AND COUNTS (never audits from
//       memory - tests/wait_points.txt, a later slice's own manifest,
//       is what makes that claim provable instead of asserted): with
//       vsync on, on Windows, present() waits at most one display
//       refresh period; on a driver that refuses to honor vsync being
//       turned OFF, present() waits for the compositor's own frame
//       callback with no budget of this library's own, and a hidden
//       window can hold it until it is shown again. One more, which
//       that manifest does not count: on Windows, step() may not
//       return while the user moves or resizes the window, or has the
//       menu of the window open (Alt+Space), because the system runs a
//       loop of its own inside the pump until the user is done.

//   P3. Order inside one step(): pump the system's own events, wait
//       (only when hidden or a frame-rate cap says so), pump again,
//       read the clock, close the input step (of this window, and of
//       every window of the same display with no open loop), return
//       the tick. A step() that returns an error closes no input step.
//       Order inside run(): step() -> on_event, once per event of this
//       window's step, in order -> on_frame -> if should_render:
//       on_render -> present().

//   P9. run() ends when the system asks to close the window, or when
//       on_frame returns false - ok() in both cases, and whatever
//       error a failing step()/present() produced, unchanged, in every
//       other case. Refuses (by name, invalid_argument): on_frame
//       empty ("on_frame"), on_render empty ("on_render"),
//       destroy_context filled in with no context
//       ("destroy_context"), and a run()/run(callbacks)/
//       set_callbacks() called from INSIDE this consumer's own
//       on_event/on_frame/on_render ("running") -
//       LOOP-CONTEXT-OWNERSHIP, D-LF-6d (gltfx_loop_callbacks::
//       destroy_context's own header comment).

//   P10. display, window and context must outlive the loop, including
//        when it is destroyed - open() refuses (by name,
//        invalid_argument) whichever of the three is not open.
//        Presenting through the context directly
//        (gltfx_gl_context::swap_buffers()) is still allowed; the loop
//        simply never finds out.
```

O item (d) da lista do que o laço não promete, no lugar de `:431-435`. A frase do compositor fica inteira, numa linha só: um portão a procura ali (AJU-19).

```cpp
//   - LOOP-CONTRATO-HEADER (d): a callback that takes long and reads
//     nothing meanwhile. On Linux
//     the compositor can simply drop the connection outright,
//     and step() and run() fail soon after. That is the
//     platform's own rule, and this library does not prevent it. To
//     load a level, go on calling gltfx_display::pump_events() (WHILE
//     YOU LOAD, platform/window/display.hpp).
```

Os tipos, o campo e `step()`.

```cpp
// Only declared here. Include <glintfx/platform/input/input_event.hpp> to read the event that
// gltfx_loop_callbacks::on_event below receives.
struct gltfx_input_event;

// Runs once per event of the step - see gltfx_loop_callbacks::on_event below.
using gltfx_on_event_fn = void (*)(void *context, const gltfx_input_event &event) noexcept;

struct gltfx_loop_callbacks {
    // Optional; nullptr means no call. Runs once per event of the step, in order, all of them
    // before on_frame. Include <glintfx/platform/input/input_event.hpp> to read the event.
    // Only the window this loop was opened with: the events of another window are in its own
    // input().events(). These are the same events as window.input().events(): handle each one in
    // one place only.
    // The event is good during the call: copy what you keep. While this runs, window.input()
    // already answers for the END of the step: what was true at this event is in the event itself.
    // It returns nothing. To end run() because of an event, remember it and return false from
    // on_frame. Do not call step() from here: it closes another step, and some events of the two
    // would never reach on_event.
    // Proved by: loop_engine_test (every event once, in order, before on_frame; a null on_event is
    // never called).
    gltfx_on_event_fn on_event = nullptr;
};

class gltfx_loop {
  public:
    // One tick: pumps the system, waits when appropriate, and returns
    // the tick that describes it - see this class's own P2/P3/P4/P5
    // above. Never calls on_event/on_frame/on_render/present() itself -
    // those are run()'s own job, below; a consumer calling step()
    // directly finds the input of the step in gltfx_window::input(),
    // reads gltfx_frame_tick::should_render itself and decides whether
    // to draw and call present() below.
    [[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_frame_tick> step() noexcept;
};
```

`run()` e `set_callbacks()`: só os parágrafos que mudam. O resto do comentário de cada um fica.

```cpp
class gltfx_loop {
  public:
    // Sugar over step()/on_event/on_frame/on_render/present() - see
    // this class's own P3/P9/P11 above for the exact order and the
    // exact refusal rules.
    //
    // LOOP-CONTRATO-HEADER (a): the tick that received the close
    // request is still delivered in full before run() returns -
    // on_event runs for every event of the step, on_frame runs, and
    // on_render/present() run too if should_render was true, and only
    // THEN does run() return ok().
    [[nodiscard]] GLINTFX_API gltfx_rslt<void> run(gltfx_loop_callbacks callbacks) noexcept;

    // Refused by name ("running") when called from inside this
    // consumer's own on_event/on_frame/on_render (P9) - a re-entrant
    // call here would otherwise destroy the very context the outer
    // run() call is still using.
    [[nodiscard]] GLINTFX_API gltfx_rslt<void>
    set_callbacks(gltfx_loop_callbacks callbacks) noexcept;
};
```

### 12.7 `include/glintfx/platform/loop/loop_bind.hpp` (commit 6)

O conceito e o encaixe do evento. As três funções de ligação são as da seção 10.4 do plano, letra por letra.

```cpp
namespace detail {

// OnEvent must be callable on `Object &` with a `const gltfx_input_event &`, WITHOUT throwing, and
// must return void: run() has no use for an answer, so a method that returns one (a bool meaning
// "handled", or "stop") would be ignored in silence.
template <auto OnEvent, class Object>
concept gltfx_loop_event_bindable =
    std::is_nothrow_invocable_v<decltype(OnEvent), Object &, const gltfx_input_event &> &&
    std::is_void_v<std::invoke_result_t<decltype(OnEvent), Object &, const gltfx_input_event &>>;

template <class Object, auto Method>
void gltfx_loop_event_thunk(void *context, const gltfx_input_event &event) noexcept {
    auto *object = static_cast<Object *>(context);
#ifndef NDEBUG
    if constexpr (std::is_base_of_v<gltfx_loop_context_mark, Object>) {
        assert(gltfx_loop_context_mark_is_live(*object) &&
               "gltfx_loop_event_thunk: the bound object no longer carries its mark - it "
               "was destroyed before, or while, the loop was still calling it");
    }
#endif
    (object->*Method)(event);
}

} // namespace detail
```

O terceiro exemplo, no lugar de `:226-227`.

```cpp
//     // 3. An object-and-method pair - what THIS header is for:
//     callbacks = gltfx_bind_loop_callbacks<&app::on_frame, &app::on_render>(my_app);
//     // with the events of the keyboard and the mouse too, through
//     // `void on_event(const gltfx_input_event &event) noexcept`:
//     callbacks =
//         gltfx_bind_loop_callbacks<&app::on_frame, &app::on_render, &app::on_event>(my_app);
```

### 12.8 As trocas pequenas

As linhas são de `ea69a232`.

| Arquivo e linha | Hoje | Passa a dizer |
|---|---|---|
| `loop.hpp:206` | `Runs once per tick, BEFORE on_render() below` | `Runs once per tick, after on_event and BEFORE on_render() below` |
| `loop.hpp:421` | `Input event delivery (reserved for INPUT-EVENTS, W7).` | a linha sai |
| `loop_bind.hpp:14-17` | `bind an object-and-method pair to gltfx_loop_callbacks::on_frame/ on_render never has to hand-write the two thunks` | `bind an object and its methods to gltfx_loop_callbacks::on_frame/on_render/on_event never has to hand-write the thunks` |
| `loop_bind.hpp:22-27` | `an object with an on_frame(tick)/on_render(tick) pair of methods`; `instead of two hand-rolled free functions` | `an object with on_frame(tick) and on_render(tick) methods, and an on_event(event) one when it wants the input`; `instead of hand-rolled free functions` |
| `loop_bind.hpp:52-55` | `The three thunks`; a lista `gltfx_on_frame_fn/gltfx_on_render_fn/gltfx_loop_context_destroy_fn` | `The four thunks`; a lista ganha `gltfx_on_event_fn` |
| `loop_bind.hpp:72-77` | `any of the three thunks below`; `on_frame/on_render/destroy_context` | `any of the four thunks below`; `on_frame/on_render/on_event/destroy_context` |
| `loop_bind.hpp:79` | `in BOTH thunks below` | `in the THREE thunks below that call a method` |
| `loop_bind.hpp:116-117` | `(gltfx_loop_frame_thunk / gltfx_loop_render_thunk)` | `(gltfx_loop_frame_thunk / gltfx_loop_render_thunk / gltfx_loop_event_thunk)` |
| `loop_bind.hpp:180-181` | `an OnFrame/OnRender that is not noexcept` | `an OnFrame/OnRender/OnEvent that is not noexcept, or an OnEvent that returns a value` |
| `loop_bind.hpp:190-191` | `both thunks below assert` | `the three thunks that call a method assert` |
| `loop_bind.hpp:214` | `gltfx_loop_callbacks::on_frame/on_render` | `gltfx_loop_callbacks::on_frame/on_render/on_event` |
| `loop_bind.hpp:226-227` | o exemplo de dois métodos | o bloco da 12.7 |
| `api-conventions.md:151` (R10) | `from INSIDE your own on_frame/on_render` | `from INSIDE your own on_event/on_frame/on_render` |
| `api-conventions.md:165` (R10) | `never has to hand-write the two thunks` | `never has to hand-write the thunks`; antes, a frase `Both take a third method too, &Type::on_event, for the input events.` |
| `api-conventions.md:167` (R10) | `gltfx_loop_callbacks::on_frame/on_render` | `gltfx_loop_callbacks::on_frame/on_render/on_event` |
| `api-conventions.md:179` (R10) | o exemplo de dois métodos | ganha o de três, como na 12.7 |
| `api-conventions.md:182` (R10) | `Both refuse a candidate OnFrame/OnRender missing noexcept` | `Both refuse a candidate OnFrame/OnRender/OnEvent missing noexcept, and an OnEvent that returns a value` |
| `api-conventions.md:207` (R11) | a frase final, sobre o log | acrescentar: `So are the list gltfx_input::events() returns, good until the next step closes, and the event your on_event receives, good during that call.` |

---

## 13. Verificação deste documento

- **Formato.** Os blocos da seção 12 passaram no `clang-format` 23.1.6, com o `.clang-format` de `origin/main`. Nenhuma linha passa de 100 colunas.
- **Portão de citação.** Passei os blocos pelas funções de `tests/tools/check_claim_citations.py`. São 13 comentários com palavra que pede prova. Com os testes que existem hoje, 9 se resolvem e 4 esperam teste a nascer. Com a escada da seção 7 cumprida, resolvem-se os 13.
- **Portão das frases do laço.** Passei por `tests/tools/check_loop_callback_truths.py` uma cópia de `loop.hpp` com as promessas e o item (d) da 12.6. As 16 frases que ele exige continuam lá.
- **Nomes de teste.** Os 31 nomes citados na seção 12 foram procurados em `origin/main` e nos três ramos, nos commits da abertura: 19 existem e 12 estão para nascer.
- **Trechos.** Um script conferiu que cada bloco da seção 12 é igual ao arquivo formatado, e que cada frase em inglês citada neste texto existe no plano, na ordem, no código ou na página apontada.
- **As 131 linhas de tecla.** Comparadas por script com o plano e com o núcleo: mesma lista, mesmos valores.
- **Nomes que colidem.** Seção 11, com o instrumento calibrado em cada árvore.

**O que não foi feito:**
- eu não compilei nada. O segundo leitor compilou a primeira versão e as cinco trocas dele, com `g++` e `clang++`. O que entrou depois é só comentário;
- eu não rodei teste nenhum: os que cito como existentes eu li;
- a queda da conexão (AJU-19) não foi medida na nossa biblioteca. São relatos de fora, leitura de código e conta. A OPC-6 é leitura e conta;
- os testes da parte do mouse do Windows precisam de uma janela real, e só rodam no CI;
- a fachada, a lista de janelas e a entrega ao `on_event` não existem em ramo nenhum, e o que digo delas é o que a ordem manda;
- a AJU-16 não foi medida num Windows, e os consertos da IMP-4 e da IMP-5 eu só li.

**Itens que peço para abrir no `TODO.md`,** que eu não edito. A OPC-6 fica fora da lista, porque já tem ramo próprio:
- a biblioteca continuar lendo sozinha enquanto o jogo está parado, no Linux (seção 14, ponto 3);
- o teste da conexão que cai, com o limite do compositor baixado, em duas rodadas (AJU-19, pergunta 3);
- o jogo não parar enquanto se move a janela, no Windows (seção 14, ponto 1);
- a frase sobre a linha de execução única em `window.hpp` e em `display.hpp` (AJU-11).

---

## 14. Para o líder

Nada aqui espera resposta para a entrega seguir. São três pontos em que o mesmo programa se comporta de um jeito no Windows e de outro no Linux. A lei que pede comportamento igual (GL-04) é dele, e por isso vêm para cá. O cabeçalho traz ainda dois limites do teclado no Windows, que a ordem daquele lado já mandou declarar.

**1. No Windows, o jogo para enquanto o jogador move ou redimensiona a janela, ou abre o menu dela. No Linux, não.** Já é assim hoje, antes desta entrega. A parte do Linux é INFERÊNCIA, pelo protocolo. Não achei item sobre isso no `TODO.md`.

- **O que os outros fazem.** A GLFW avisa na documentação, e oferece um callback só para redesenhar a janela. A SDL3 avisa que a parada *"might be several seconds or more"*, e deixa o jogo continuar durante o arraste quando ele usa os callbacks dela ([wiki](https://wiki.libsdl.org/SDL3/AppFreezeDuringDrag)).
- **Recomendo** avisar no cabeçalho agora, o que a seção 12 já faz, e abrir um item para o jogo não parar, pelo caminho da SDL3. O nosso laço também trabalha com callbacks. O mesmo item põe as duas esperas na contagem de `tests/wait_points.txt`.
- **Se não abrir,** quem fizer um jogo em rede descobre sozinho, no dia em que um jogador arrastar a janela e cair do servidor.
- **Resposta registrada:** sem resposta até esta data. O `TODO.md` do `main` não tem item para o arraste, e DECISOES_AUTONOMAS.md não tem registro sobre ele.

**2. Num Linux sem teclado, a pergunta "as teclas vêm para esta janela?" responde sempre que não. No Windows sem teclado, responde que sim.** É o `has_focus()` (AJU-6). Um jogo que pausa por essa pergunta nunca sai da pausa numa TV com Linux e só um controle, por exemplo.

- **O que os outros fazem.** O mesmo: no Linux, a GLFW e a SDL3 também só respondem que sim depois do aviso do teclado (FATO, lido no código Wayland das duas, para uma janela comum).
- **Recomendo** manter a diferença e avisar no cabeçalho, com a pergunta certa para pausar. A seção 12 faz as duas coisas.
- **Se ele quiser igual nos dois,** o Linux sem teclado passa a responder pela janela ativa. Cabe no item `SEAT-CHANGE-NOTION`, da W11c.
- **Resposta registrada:** sem resposta até esta data. A pergunta está como `SEAT-CHANGE-NOTION` (W11c) no `TODO.md` do `main`, marcada como pergunta ao líder.

**3. No Linux, um jogo que passa tempo demais sem ler o sistema perde a janela. No Windows, a janela aparece como "não responde" e volta.** São relatos de fora (AJU-19), e nós não medimos. Acontece com mouse rápido durante uma carga, e é pior nos sistemas mais antigos, como o Ubuntu 24.04, que suportamos.

- **O que os outros fazem.** O Firefox passou a ler o sistema numa linha de execução separada, e com isso fechou o relato dele. Na queda, a GLFW pede para fechar a janela ([código](https://github.com/glfw/glfw/blob/master/src/wl_window.c)), e a SDL3 tenta reconectar uma vez e depois manda o aviso de sair ([código](https://github.com/libsdl-org/SDL/blob/main/src/video/wayland/SDL_waylandvideo.c)).
- **Recomendo** ensinar a saída no cabeçalho agora, o que a seção 12 já faz, e abrir um item para a biblioteca continuar lendo sozinha enquanto o jogo está parado, sem mudar a API. O desenho é do CTO.
- **Se não abrir,** o autor que esquecer a chamada faz o jogador perder a janela no meio da carga, só em algumas máquinas, e não vê o defeito na dele.
- **Pesa numa pergunta que já está com ele:** se a conexão perdida ganha código de erro próprio (`CONNLOST-ERROR-CODE-PRE1`). Este caso é mais uma razão para o sim. Quem perde a conexão salva e sai. Quem só perde o desenho pode tentar de novo.
- **Resposta registrada:** sem resposta até esta data. `CONNLOST-ERROR-CODE-PRE1` está no `TODO.md` do `main` como pergunta ao líder. A decisão de 10/12/2026, 15:46 (D-WP1-0439) faz a queda sair com o motivo certo, mas não responde se a conexão ganha código próprio.

---

## 15. Para o `software-architect`

### 15.1 O que ele já respondeu

O segundo leitor atacou os doze pontos da primeira versão. Onde diz "executado" ou "compilado", foi ele quem fez.

| # | Pergunta | Resposta | O que mudou aqui |
|---|---|---|---|
| 1 | as duas mudanças de forma (AJU-12 e AJU-13) | confirma, compilado | nada |
| 2 | a receita de arrasto | corrige, executado: num caso de falta de memória a peça ficava na mão | T5 |
| 3 | os modificadores das solturas em lote (IMP-2) | confirma, executado com os dois Shift e com 22 teclas | nada |
| 4 | `events_lost`: o texto ou o núcleo (IMP-1) | o núcleo | T1 e T2, e um acréscimo na PR 1 |
| 5 | `mouse_left` ou `mouse_exited` (AJU-14) | `mouse_exited` | o custo da troca, corrigido |
| 6 | o menu da janela no Windows (IMP-5) | confirma, por leitura; que Escape, clique fora e Alt deem a mesma mensagem é INFERÊNCIA | nada |
| 7 | onde travar os campos vazios (AJU-18) | no núcleo, com um teste só | a PR 1 |
| 8 | AltGr conta como Alt (AJU-9) | nenhuma mudança de forma | a OPC-4 subiu |
| 9 | cada frase nova contra a prova dela | confirma, com uma correção | T4 |
| 10 | as quatro provas sem dono e o caso `event` | confirma | a exceção da ordem já foi aberta, e a primeira das quatro já entrou |
| 11 | a vida da referência na atribuição (AJU-5) | confirma, por leitura | nada |
| 12 | o tamanho do evento travado no cabeçalho | fica: 56 bytes em todos os alvos, e 52 só no Linux i386 | nada |
| extra | a leitura curta da libwayland antiga (OPC-6) | confirma, medido na 1.22 e na 1.26 | vira PR própria, antes da 0.14 |

**Registro das respostas.** A revisão do segundo leitor não tem registro próprio em DECISOES_AUTONOMAS.md. As decisões que dela saíram estão em D-WP1-0437 (10/12/2026, 14:53, exceção de `tests/tools/**`), em D-WP1-0438 (15:17, o conserto da OPC-6, extra da tabela) e em D-WP1-0440 (15:17, nome `mouse_exited`, pergunta 5).

**Uma sobra que ele aceitou, e eu também:** quem escrever de propósito o corpo de `input_internal_access::make()` no próprio programa ainda compila. É a mesma proteção das cinco classes vizinhas.

### 15.2 O que ele ainda não viu

Ele deu a revisão por encerrada (GL-12), e isto chegou depois. São três trechos de comentário, marcados com "não" na tabela que abre a seção 12, e duas perguntas de desenho. Na ordem em que eu atacaria:

1. **Os dois parágrafos de `pump_events()` (12.5), frase a frase.** As mais fracas: *"with a fast mouse, a fraction of a second can be enough"*, que é relato, e não medida nossa; e *"every event waits for the next step() and comes once"*, em que a metade da fachada é INFERÊNCIA até o commit 3.
   - **Resposta registrada:** sem resposta até esta data.
2. ***"about as often as you would draw a frame"* conta com o conserto da OPC-6.** Com ele, a frase tem folga. Ele decidiu o conserto sem ter visto esta frase. Se a 0.14 saísse sem ele, no Ubuntu 24.04 com mouse de 8000 Hz ela só valeria a partir de 55 chamadas por segundo.
   - **Resposta registrada:** a decisão de 10/12/2026, 15:17 (D-WP1-0438) fez o conserto da OPC-6, que é a premissa desta frase. Ele entrou no `main` como PR #63 (`036042fc`).
3. **A queda deveria contar também como pedido de fechar, como na GLFW?** Fico com o erro. Sem conexão não há tela para perguntar "quer salvar?", e um `run()` que volta com sucesso esconderia a queda.
   - **Resposta registrada:** a decisão de 10/12/2026, 15:46 (D-WP1-0439) mantém a queda como erro, que nunca vira sucesso, e faz a leitura dizer o motivo. A pergunta sobre pedido de fechar não é respondida por ela.
4. **A leitura em segundo plano (seção 14, ponto 3).** A libwayland aceita que outra linha de execução leia e deixe a entrega para a nossa. Cabe atrás da API de hoje? E o que acontece com a memória quando o programa fica muito tempo parado?
   - **Resposta registrada:** sem resposta até esta data.
5. **O comentário de `native_code` (12.2).** Ele só fala do botão que tem nome, no Windows, pelas razões escritas na IMP-4.
   - **Resposta registrada:** sem resposta até esta data.
