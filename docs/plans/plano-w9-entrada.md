# Plano da entrega de teclado e mouse (onda W9)

Autor: CTO. Data: 10/12/2026. Base lida: `origin/main` em `835c107e` (por `git show` e `git grep`, nunca pelo checkout da raiz).
Nada foi compilado, testado ou posto em container para escrever este plano.

Marcas usadas (GL-27): **FATO** (lido no repositório ou medido nesta máquina), **FONTE** (terceiro, com link), **DECISÃO** (minha, no modo autônomo, rótulos `D-ENT-nn`; o main troca pelo número da série em uso no `DECISOES_AUTONOMAS.md`), **NÃO SEI** (falta medir).

---

## 0. Resumo

- **O que o consumidor ganha:** perguntar, a cada passo do laço, quais teclas e botões estão abaixados, quantas vezes cada um desceu, onde está o ponteiro e quanto a roda girou; e receber a mesma informação como eventos em ordem. O comportamento é o mesmo no Linux e no Windows.
- **Cinco linhas da tabela, quatro entregas (PRs):** (1) núcleo interno; (2) teclado nos dois sistemas; (3) mouse nos dois sistemas; (4) API pública com o exemplo do personagem andando.
- **A tecla é a FÍSICA.** Isso basta para andar, e não precisa do parser XKB.
- **Revisão pesada em duas:** `INPUT-SEQUENCE-CORE` e `INPUT-EVENTS`.
- **Perguntas ao líder: nenhuma agora.** Há duas condicionais, que só existem se uma sonda falhar, e um aviso (seção 7).

---

## 1. O que já está decidido, e não reabro

| Decisão | Onde |
|---|---|
| Tecla e texto são caminhos distintos; a tecla não espera o parser XKB | líder, 22/09/2026, `DECISOES_AUTONOMAS.md` |
| Dividir pela dependência real (D-W7D-01); evento **e** estado, tirados do mesmo funil (D-W7D-04); identificador físico = uso HID, página 0x07 (D-W7D-05) | ratificadas em bloco pelo líder, 24/09/2026 |
| Arrumação da tabela que criou `INPUT-SEQUENCE-CORE`, `INPUT-TEXT`, `INPUT-KEY-LOGICAL` | D-W7D-22 |
| Entrega determinística, sem duplicar e sem reordenar, como promessa pública | GL-35 |
| Cursor: tema do sistema **ou** imagem do consumidor, à escolha dele | GL-36, decisão 1 |
| O maior número de botões que o sistema registrar; falar só com o sistema, nunca com o programa do fabricante | `ESCOPO.md`, 06/09/2026 |
| A quina é da biblioteca, e mora no mapa (`MAP-STEP-RESOLVE`, W11a) | D-091201 e D-W7D-02 |
| Nenhum sistema fecha sem o outro | GL-04 |

**Fonte perdida, declarada:** o plano parcial `entrada-teclado-ponteiro.md` (decisões D1 a D10), que o `docs/plano-w7d.md` diz continuar valendo, não existe mais. Procurei o arquivo no repositório, nas pastas de trabalho locais e nos nomes de arquivo de toda a história do git (`git log --all --name-only`). Uso só o que o `plano-w7d.md` reproduz dele e refiz a pesquisa do resto. Não cito D1 a D10.

### Estado do código (FATO)

- `gltfx_input_event` está declarada e nunca definida; `on_event` existe no layout congelado de `gltfx_loop_callbacks`, e `run()` o recusa (`include/glintfx/platform/loop/loop.hpp`, promessa P9; `src/platform/loop/loop_callbacks_validation.cpp`).
- `gltfx_frame_tick` e `gltfx_loop_callbacks` têm layout congelado: **não entra campo novo em nenhum dos dois**.
- Existem adaptadores de assento nos dois sistemas, mas **nenhum está ligado à conexão pública**: `display_impl` no Linux guarda só conexão e casca (`src/platform/window/display_impl.hpp`).
- O assento do Wayland é ligado na versão 5 (`src/platform/wayland/seat_adapter.cpp`). Teclado e ponteiro herdam a versão do assento, e a roda de alta resolução só existe a partir da 8.
- No Windows, a rotina de janela encaminha só quatro mensagens, sob um argumento de segurança escrito que proíbe acrescentar outra sem refazê-lo (`src/platform/win32/window_message_route.hpp`).
- A classe de janela do Windows nasce sem cursor (`hCursor` não é preenchido em `src/platform/win32/display_adapter.cpp`), e no Wayland ninguém define a imagem do ponteiro. Pelo protocolo, ao entrar na superfície a imagem do ponteiro é indefinida até o cliente defini-la.
- O Containerfile de teste lista à mão os fontes de cada programa de prova. Ligar um arquivo novo na fachada de janela exige atualizar todas as linhas que a usam.

---

## 2. Pesquisa (GL-43, GL-44)

Licenças conferidas por `gh api` em 10/12/2026: SDL **Zlib**, GLFW **Zlib**, RmlUi **MIT**. De SDL e GLFW, li um resumo da técnica e dos comentários feito pela ferramenta de leitura da web; nenhuma linha foi copiada. O fonte do KWin é copyleft e **não** foi lido.

### 2.1 Como se faz

| Assunto | Fato | Fonte |
|---|---|---|
| Tecla de movimento | Usar a posição física, lida como estado por quadro; oferecer reconfiguração | [SDL3, BestKeyboardPractices](https://wiki.libsdl.org/SDL3/BestKeyboardPractices) |
| Posição física no Windows | A Microsoft dá o WASD entre QWERTY e AZERTY como o caso do código de varredura, e publica a tabela varredura ↔ uso HID | [Keyboard Input Overview](https://learn.microsoft.com/en-us/windows/win32/inputdev/about-keyboard-input) |
| Interface gráfica | O RmlUi separa tecla de texto e exige que a aplicação o alimente; a roda dele é positiva para baixo e para a direita | [RmlUi, Input](https://mikke89.github.io/RmlUiDoc/pages/cpp_manual/input.html) |
| Grupo do ponteiro | Acumular tudo até `wl_pointer.frame` antes de agir | `wayland.xml` instalado (wayland-devel 1.26.0) |
| Roda | 120 = um dente, nos dois sistemas; no Windows, positivo = para longe do usuário; no Wayland, o eixo vertical positivo é para baixo | [WM_MOUSEWHEEL](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-mousewheel); `axis_value120` no `wayland.xml`; [SDL, eventos Wayland](https://raw.githubusercontent.com/libsdl-org/SDL/main/src/video/wayland/SDL_waylandevents.c) |
| Arrastar para fora | No Windows, capturar no primeiro botão e soltar no último; no Wayland o compositor já segue o arraste | [SetCapture](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setcapture); GLFW e SDL (idem) |
| Entrada crua do Windows | *"RegisterRawInputDevices should not be used from a library"* | [Microsoft](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-registerrawinputdevices); o nosso `seat_adapter.hpp` já a abandonou por isso |
| Movimento relativo e trava | `relative-pointer` dá deslocamento sem corte na borda; a trava pode nunca ser concedida | XMLs instalados (wayland-protocols 1.50) |

### 2.2 Armadilhas e dores, e o que cada uma vira aqui

| Dor | Fonte | Requisito |
|---|---|---|
| Toque curto some entre dois quadros | [SDL_GetKeyboardState](https://wiki.libsdl.org/SDL3/SDL_GetKeyboardState) (*"the pressed state will never show up"*); [GLFW, input guide](https://www.glfw.org/docs/latest/input_guide.html); [raylib#4591](https://github.com/raysan5/raylib/issues/4591) | R1: contagem de descidas e subidas por passo |
| Tecla presa depois do Alt+Tab | [libGDX#5134](https://www.github.com/libgdx/libgdx/issues/5134), [Blender#103722](https://projects.blender.org/blender/blender/issues/103722), [Unreal](https://forums.unrealengine.com/t/issue-with-alt-key-modifier-state-in-the-slateapplication-when-alt-tabbing-in-full-screen-mode/2463678) | R2: perder o foco solta tudo o que estava abaixado |
| Tecla já abaixada ao ganhar foco | O protocolo manda não emular descida a partir da lista de `enter`; no Windows ela chega marcada como já abaixada | R3: só conta depois de solta e apertada de novo, igual nos dois |
| Repetição em rajada ou presa depois de travada | [SDL, repetições espúrias](https://discourse.libsdl.org/t/sdl-wayland-avoid-spurious-key-repeats-when-not-pumping-events/34382), [SDL, teto](https://discourse.libsdl.org/t/sdl-wayland-cap-the-max-key-repeat-elapsed-time-ab114/59810) | R4: no máximo uma repetição por tecla por passo; nunca conta como descida |
| Windows: os dois Shift juntos perdem a soltura do primeiro; Win+V perde a do Win; PrintScreen só avisa a subida; AltGr chega como Ctrl esquerdo + Alt direito; código de varredura zero em teclas de mídia | [GLFW, win32_window.c](https://raw.githubusercontent.com/glfw/glfw/master/src/win32_window.c) | R5: cinco casos nomeados, cada um com teste |
| Windows: tocar Alt ou F10 abre o menu da janela, que o jogo não tem | GLFW e SDL engolem esse comando | R6: engolir, sem quebrar Alt+F4, Alt+Tab e Alt+Espaço |
| Coordenada do ponteiro negativa lida como positiva em dois monitores | Microsoft, página do `WM_MOUSEWHEEL` | R7: leitura com sinal |
| Teclado virtual com mapa arbitrário manda códigos que não são os do kernel | Comentários do SDL no arquivo citado | Limite declarado (seção 8) |

### 2.3 O cursor

O `cursor-shape-v1` deixa o compositor desenhar o ponteiro do próprio tema, sem biblioteca nova. Está em KWin 6.7, Mutter 51, Sway 1.11 e Hyprland, e **não** está em Weston, Cage e GameScope ([tabela de suporte](https://wayland.app/protocols/cursor-shape-v1)). No Mutter, a etiqueta 48.1 já traz consertos dele, segundo o resumo da busca (não abri a página; a versão exata em que entrou não foi confirmada) ([etiqueta 48.1](https://salsa.debian.org/simpoir/mutter/-/tags/48.1)), então o GNOME do Ubuntu 24.04, que é anterior, provavelmente não tem (INFERÊNCIA). O XML também falta em `wayland-protocols` antigos: o Rocky 9 teve 1.31 e hoje lista 1.37 ([espelho](https://mirrors.vcea.wsu.edu/rocky/9/devel/x86_64/os/Packages/w/)). Precisa haver reserva.

### 2.4 Como injetar entrada no teste

- **KWin:** existe `org_kde_kwin_fake_input` (versão 6), com tecla, botão, movimento e eixo. O evento nasce **no compositor**, dentro do container, e não no kernel. O próprio [arquivo do protocolo](https://invent.kde.org/libraries/plasma-wayland-protocols/-/raw/master/src/protocols/fake-input.xml) avisa que pode mudar sem aviso.
- **Autorização:** há relato de que o KWin 6.5 a 6.7 só o oferece a programa declarado num arquivo `.desktop` ([tide#316](https://github.com/mikelward/tide/pull/316)), e de que o 6.8 afrouxou isso ([KWin-Type](https://www.phoronix.com/news/KDE-KWin-Type), lido só pelo resumo da busca: a página devolveu 403). FATO local: o KWin 6.8.4 desta máquina contém o protocolo e não contém os nomes das duas chaves de autorização conhecidas. **NÃO SEI** se ele aceita o nosso programa no container: é a primeira coisa a medir.
- **Pacote:** `plasma-wayland-protocols-devel` não está na trava da imagem. Não é preciso: o programa de teste descreve só as chamadas que usa, escritas por nós. Assim a imagem travada não muda (GL-04) e nada se instala (GL-14).
- **Windows no GitHub:** há relatos de que o executor hospedado tem área de trabalho interativa ([Dolphin](https://dolphinsoft.pl/ci/github-actions/), [win-uia#3](https://github.com/JelleBuning/win-uia/issues/3)), e nenhuma fonte oficial confirma que `SendInput` chega à janela. **[MEDIDO 10/12/2026, W0]** Chega, com a janela em foco (11.3).
- **Laboratório Windows local:** indisponível. O disco da máquina virtual foi apagado (`WIN-LAB-LOST`, pendente).

### 2.5 O que procurei e não achei

Fonte oficial sobre `SendInput` no executor do GitHub; confirmação da chave de autorização no KWin 6.8; uma biblioteca do tipo que prometa por escrito, como contrato, série sem furo e sem duplicata.

---

## 3. Escopo mínimo

### Entra

1. Tecla física: descida, subida, repetição marcada como repetição.
2. Estado por passo, com contagem de descidas e subidas. Duas direções ao mesmo tempo saem daqui.
3. Foco ganho e perdido, com soltura automática do que estava abaixado.
4. Ponteiro: posição, entrada, saída, botões numerados, roda com fração de dente.
5. Modificadores físicos (Shift, Ctrl, Alt e Super, esquerdo e direito).
6. Seta padrão do sistema visível sobre a janela.
7. O exemplo `walk`: um quadrado que anda em oito direções com WASD ou setas e segue o clique.

**A tecla física basta?** Sim, para andar, atacar, abrir menu e navegar. O `W` é a tecla acima do `S` em qualquer teclado, inclusive no AZERTY, e os dois sistemas a entregam sem interpretar o mapa. O que ela **não** faz: dizer que letra está impressa na tecla (mostrar "aperte Z" a um francês) nem digitar um nome. O cabeçalho público diz isso com essas palavras.

### Fica fora

| O quê | Por quê | Onde está |
|---|---|---|
| Texto digitado | precisa do parser XKB no Linux; o líder já separou tecla de texto | `INPUT-TEXT`, W11c |
| Letra pelo leiaute, trava de maiúsculas, modificador lógico | idem | `INPUT-KEY-LOGICAL`, W11c |
| Travar o ponteiro, mira, movimento relativo | o compositor pode negar; no Windows pede entrada crua, que a Microsoft desaconselha a bibliotecas | `POINTER-LOCK`, W11c |
| Escolher outro cursor, esconder, usar imagem própria | o personagem anda sem isso; a decisão do líder (GL-36) continua inteira e ganha linha própria | `POINTER-CURSOR-CHOICE`, nova, W11c |
| Ação configurável e vetor com zona morta | nasce com teclado e controle juntos | `INPUT-ACTIONS`, W11c |
| Passo resolvido contra a parede | é do mapa | `MAP-STEP-RESOLVE`, W11a |
| Avisar que um teclado foi ligado ou desligado | a pergunta pendente de `SEAT-CHANGE-NOTION` continua lá; esta API não expõe a noção | W11c |
| Toque, caneta, gestos | nenhum pedido registrado | sem linha |

---

## 4. API pública

### 4.1 As formas comparadas

| Forma | Quem usa | Dor | Veredito |
|---|---|---|---|
| A. Só evento na chamada de volta | GLFW (principal) | o consumidor refaz a tabela "o que está abaixado" e erra no foco | recusada |
| B. Só consulta de estado | raylib, `SDL_GetKeyboardState` | o toque curto some | recusada |
| **C. As duas, da mesma sequência, com contagem por passo** | SDL e GLFW têm as duas, sem a contagem | é mais superfície para congelar | **escolhida** (confirma D-W7D-04) |

**De onde se lê (D-ENT-01):** `gltfx_window::input()`.
- No laço (`gltfx_loop::input()`): deixaria sem entrada quem bombeia os eventos à mão.
- Objeto separado, aberto à parte: abre espaço para dois donos da mesma janela e mais uma falha a tratar.
- Na janela: um método só, que devolve um tipo próprio de um assunto (GL-19), com a vida da janela.

### 4.2 Assinaturas propostas

**[EMENDA 10/12/2026, revisão do consumidor] SUBSTITUÍDA pela seção 10, "API final".** Fica só como registro: não copie daqui.

`include/glintfx/platform/input/key.hpp`
```cpp
// O valor É o uso HID (página 0x07). O nome é o da posição no teclado americano.
enum class gltfx_key : std::uint16_t {
    unknown = 0,
    letter_a = 0x04, /* ... */ letter_z = 0x1D,
    digit_1 = 0x1E, /* ... */ digit_0 = 0x27,
    enter = 0x28, escape = 0x29, backspace = 0x2A, tab = 0x2B, space = 0x2C,
    /* pontuação, F1..F24, navegação, teclado numérico, internacionais */
    arrow_right = 0x4F, arrow_left = 0x50, arrow_down = 0x51, arrow_up = 0x52,
    left_control = 0xE0, left_shift, left_alt, left_super,
    right_control, right_shift, right_alt, right_super,
};
```

`include/glintfx/platform/input/input_event.hpp`
```cpp
enum class gltfx_input_event_kind : std::uint16_t {
    unknown = 0, key_pressed = 1, key_released = 2, key_repeated = 3,
    focus_gained = 4, focus_lost = 5,
    pointer_entered = 6, pointer_left = 7, pointer_moved = 8,
    button_pressed = 9, button_released = 10, wheel_scrolled = 11,
    events_lost = 12,
};

struct gltfx_input_event {
    std::uint64_t sequence = 0;            // 1, 2, 3... por janela (ver I2 e I10)
    gltfx_time_point received_at{};        // quando a biblioteca recebeu
    gltfx_input_event_kind kind = gltfx_input_event_kind::unknown;
    gltfx_key key = gltfx_key::unknown;
    std::uint16_t pointer_button = 0;      // 1 esq., 2 meio, 3 dir., 4 voltar, 5 avançar, 6+
    std::uint8_t held_modifier_keys = 0;   // um bit por tecla, na ordem left_control..right_super
    bool synthesized = false;              // soltura criada pela biblioteca
    std::uint32_t native_code = 0;         // código cru do sistema
    gltfx_vec2_screen pointer_pixels{};    // mesma unidade de pixel_size() e do desenho
    gltfx_vec2_screen pointer_logical{};   // mesma unidade de logical_size()
    gltfx_vec2_screen wheel_notches{};     // 1,0 = um dente; +y para longe do usuário, +x direita
};
// static_assert: layout padrão, trivialmente copiável e sizeof fixo (E5).
```

`include/glintfx/platform/input/input.hpp`
```cpp
class gltfx_input { // não copiável, não movível; vive com a janela
  public:
    [[nodiscard]] GLINTFX_API bool has_focus() const noexcept;

    [[nodiscard]] GLINTFX_API bool key_is_down(gltfx_key key) const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t key_press_count(gltfx_key key) const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t key_release_count(gltfx_key key) const noexcept;

    [[nodiscard]] GLINTFX_API bool button_is_down(std::uint16_t button) const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t button_press_count(std::uint16_t button) const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t button_release_count(std::uint16_t button) const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t pointer_button_count() const noexcept; // 0 = o sistema não diz

    [[nodiscard]] GLINTFX_API bool pointer_is_inside() const noexcept;
    [[nodiscard]] GLINTFX_API gltfx_vec2_screen pointer_pixels() const noexcept;
    [[nodiscard]] GLINTFX_API gltfx_vec2_screen pointer_logical() const noexcept;
    [[nodiscard]] GLINTFX_API gltfx_vec2_screen wheel_notches() const noexcept; // soma do passo

    [[nodiscard]] GLINTFX_API std::uint32_t event_count() const noexcept;      // eventos deste passo
    [[nodiscard]] GLINTFX_API const gltfx_input_event &event(std::uint32_t index) const noexcept;
};
```

Acréscimos a superfície existente:
```cpp
[[nodiscard]] GLINTFX_API const gltfx_input &gltfx_window::input() const noexcept;
// gltfx_loop_callbacks::on_event passa a ser aceito (a recusa da P9 sai).
// gltfx_bind_loop_callbacks ganha uma sobrecarga com terceiro método, on_event;
// a forma de dois métodos continua igual.
```

Uso, que vira o exemplo:
```cpp
bool on_frame(const gltfx_frame_tick &tick) noexcept {
    const gltfx_input &input = window.input();
    const int right = input.key_is_down(gltfx_key::letter_d) - input.key_is_down(gltfx_key::letter_a);
    const int down  = input.key_is_down(gltfx_key::letter_s) - input.key_is_down(gltfx_key::letter_w);
    walk(right, down, tick.elapsed);
    return input.key_press_count(gltfx_key::escape) == 0;
}
```

### 4.3 O que se promete, igual nos dois sistemas

**[EMENDA 10/12/2026, revisão do consumidor] SUBSTITUÍDA pela tabela da seção 10.5.** Onde as duas divergirem, vale a 10.5.

| # | Promessa |
|---|---|
| I1 | **Passo.** Um `gltfx_loop::step()` fecha um passo. Sem laço aberto sobre a janela, cada `gltfx_display::pump_events()` fecha um. Com laço aberto, o bombeio manual só acumula, e o próximo `step()` fecha. O retrato vale o passo inteiro. **Limite declarado:** sem laço, quem bombeia duas vezes por quadro precisa ler a entrada depois de cada bombeio, senão perde as contagens do primeiro. |
| I2 | **Ordem e número.** `sequence` cresce de um em um por janela, sem duplicar e sem reordenar (GL-35). O único salto possível é o anunciado pela I10. `run()` entrega todos os eventos do passo antes do `on_frame`. |
| I3 | **Um funil.** O estado e as contagens são calculados dos mesmos eventos que `event(i)` e `on_event` mostram. **[EMENDA 10/12/2026, A1 e A6]** O estado muda quando o fato **chega**; a fila só decide se o evento aparece na lista. A soltura sintetizada entra em `key_release_count` como qualquer outra. `held_modifier_keys` é o estado **depois** do evento. |
| I4 | **Toque curto.** Descer e subir dentro de um passo dá contagem 1 e 1, mesmo com `key_is_down` falso. |
| I5 | **Perda de foco.** Toda tecla e todo botão abaixados recebem uma soltura com `synthesized = true`, antes do `focus_lost`. A soltura real que chegar depois é ignorada. **[EMENDA 10/12/2026, A1 a A3]** As solturas saem em ordem fixa: teclas pelo valor HID, depois as desconhecidas pelo código nativo, depois os botões pelo número. A regra vale também quando a janela **perde o ponteiro com botão abaixado** (o compositor tira o ponteiro no meio do arraste; no Windows, a captura é tomada): os botões recebem soltura sintetizada antes do `pointer_left`. Soltura sem descida pendente é descartada, e descida repetida sem soltura também. Exceção a "toda tecla": a da I11, para código nativo de 1024 em diante. |
| I6 | **Ganho de foco.** Tecla que já estava abaixada não conta até ser solta e apertada de novo. Vale também para Shift e Ctrl. **[EMENDA 10/12/2026, A6]** Muda para Shift, Ctrl, Alt e Super. **Motivo:** quem volta à janela segurando Shift e clica espera Shift+clique; é o que o SDL preserva. O `focus_gained` traz em `held_modifier_keys` os modificadores já abaixados, e `key_is_down` deles passa a verdadeiro ali. Não há `key_pressed` nem contagem, porque o protocolo do Wayland manda não emular descidas. A soltura deles é um `key_released` normal. As outras teclas seguem a regra original: não aparecem abaixadas, e a soltura delas é ignorada. |
| I7 | **Repetição.** No máximo uma por tecla por passo, no ritmo configurado no sistema, só para a última tecla apertada e nunca para modificador. Não altera contagem. O ritmo não é prometido em número. **[EMENDA 10/12/2026, A4 e A5]** A fonte é a de cada sistema: o temporizador nosso no Wayland, a repetição do próprio Windows no Windows; nunca as duas. Intervalos que passaram com o programa parado são descartados, e o ritmo se mantém (a próxima é o primeiro múltiplo do intervalo depois de agora). `received_at` é o instante em que a biblioteca a gerou ou recebeu. O que um modificador apertado no meio faz à repetição da outra tecla é o de cada sistema, e não é prometido. O cabeçalho público declara essa diferença; se um teste a imprimir como medida, a chave dela entra em `tests/measured_exceptions.txt`. |
| I8 | **Movimento.** Movimentos seguidos, sem outro evento no meio, viram um com a última posição, **antes de receber número**, logo sem deixar salto. Cada sistema entrega movimentos numa cadência própria (INFERÊNCIA); juntar sempre torna os dois iguais. Quem desenha traço à mão livre perde pontos intermediários: limite declarado. **[EMENDA 10/12/2026, A8]** A junção não atravessa o fim do passo, nem nenhum outro evento, inclusive tecla, roda, `pointer_entered` e `pointer_left`. |
| I9 | **Arraste.** Com botão abaixado, a posição continua chegando fora da janela, e pode ser negativa. |
| I10 | **Nenhuma borda se perde por fila cheia.** A fila começa com 256 lugares por janela, reservados na abertura, e cresce quando preciso, pedindo memória sem lançar exceção. Só se o sistema **negar** memória um evento deixa de ser listado. Nesse caso o estado e as contagens do passo continuam certos, porque são somados na chegada; cada evento não listado consome o seu número; e o passo termina com um `events_lost`, também numerado. O salto em `sequence` é exatamente o que faltou. **[EMENDA 10/12/2026, A7]** Depois da primeira negação, nenhum outro evento daquele passo é listado, então só há um buraco por passo. O `events_lost` recebe o número **seguinte** ao último perdido. Quantos faltaram, já no próprio passo: número do `events_lost` menos o número do último evento recebido antes dele, menos 1. Um lugar da fila fica sempre guardado para ele, para o aviso nunca depender de memória. O `received_at` dele é o do primeiro perdido. |
| I11 | **Desconhecida.** Tecla sem uso HID chega como `unknown` com `native_code`. Nunca é descartada. **[EMENDA 10/12/2026, novo, achado ao responder A2]** Várias teclas desconhecidas podem estar abaixadas juntas, e todas valem `unknown`. Por isso elas são distinguidas pelo `native_code`: repetição, soltura e perda de foco funcionam para cada uma. Código nativo de 1024 em diante (só teclado virtual com mapa próprio) é entregue, mas sem proteção contra duplicata e sem soltura sintetizada. O mesmo vale para botão: código fora das faixas conhecidas chega com `pointer_button = 0` e o `native_code`. |
| I12 | **Sem teclado ou sem mouse.** A janela abre do mesmo jeito. Consulta de valor desconhecido devolve falso ou zero, e `event()` fora da faixa devolve um evento `unknown` (R4 das convenções). **[EMENDA 10/12/2026, A12]** O evento devolvido fora da faixa é um objeto constante da biblioteca, com vida do programa, todo em zero. Sem teclado ligado, `has_focus()` é falso no Wayland, porque lá o foco é do teclado. |

### 4.4 Portas de mão única

1. O valor numérico de `gltfx_key` ser o uso HID, e os nomes das teclas. **[EMENDA 10/12/2026]** São 130 teclas na primeira versão (`docs/tabela-teclas.md`, seção "Fechamento"). Os nomes esperam a revisão do consumidor; os valores estão fechados. **[EMENDA 10/12/2026, revisão do consumidor]** Nomes fechados na 10.1.
2. Os valores de `gltfx_input_event_kind` (lista que só cresce).
3. Os campos, a ordem e o **tamanho** de `gltfx_input_event`, congelados por `static_assert` como já é o `gltfx_frame_tick` (E5, ratificada). **[EMENDA 10/12/2026, revisão do consumidor]** O tamanho pode mudar antes da 1.0, e o cabeçalho diz isso; o `static_assert` é o alarme. **Como cresce (D-ENT-02):** informação nova entra por etiqueta nova em `kind` ou por função de consulta nova, nunca por campo novo. O evento pode ser copiado e guardado; a referência de `event(i)` vale até o passo seguinte.
4. A numeração dos botões. **[EMENDA 10/12/2026, A9]** 1 a 5 têm o mesmo sentido nos dois sistemas. De 6 a 32 só existem onde o sistema os entrega, e hoje é só o Linux: o Windows registra cinco botões pelo caminho normal. `pointer_button_count() == 0` quer dizer "o sistema não diz", nunca "não há mais botões". **[EMENDA 10/12/2026, revisão do consumidor]** Trocado: `mouse_button_count()` recusa com `unsupported` quando o sistema não diz, e 0 é só "sem mouse". Prometidos só os botões de 1 a 5.
5. `gltfx_window::input()` e os nomes de `gltfx_input`.
6. O comportamento de I1 a I12.

Antes da 1.0 ainda se pode romper (GL-26), mas com custo para quem já escreveu código. Por isso a revisão de API dedicada acontece **antes** da implementação da entrega 4.

---

## 5. Fatias

**[EMENDA 10/12/2026, revisão do consumidor]** **Precedência:** nome, campo, promessa ou vermelho antigo daqui até a seção 9 se lê pela seção 10 (`gltfx_key` é `gltfx_physical_key`; `synthesized` é `canceled`; `pointer_*` é `mouse_*`; `*_count` por passo é `*_this_step`). A 10.5 diz qual fatia prova cada promessa nova ou mudada.

### 5.0 Tabela das cinco fatias (esquema v1 de PLAN-SCOPE-COLUMNS)

Cada linha reúne só o que as subseções 5.2 a 5.6 e a seção 10.2 já dizem da fatia: os arquivos que ela cria ou muda, e os testes que ela promete. O que ainda não existe na árvore é ausência declarada em `tests/parity_absences.txt`, com o ID da fatia no TODO; a fatia que o cria a tira quando o caminho nasce. Onde a fatia não nomeia um teste par, a célula diz `—`.

| # | Fatia | Nasce / muda | Prova | Par no portão |
|---|---|---|---|---|
| 1 | `INPUT-SEQUENCE-CORE` | `src/platform/input/input_step.hpp`, `src/platform/input/input_step.cpp`, `src/platform/input/input_event_sequence.hpp`, `src/platform/input/input_event_sequence.cpp`, `src/platform/input/held_inputs.hpp`, `src/platform/input/held_inputs.cpp`, `src/platform/input/focus_transition.hpp`, `src/platform/input/focus_transition.cpp`, `src/platform/input/evdev_key_usage.hpp`, `src/platform/input/evdev_key_usage.cpp`, `src/platform/input/scan_code_key_usage.hpp`, `src/platform/input/scan_code_key_usage.cpp`, `src/platform/input/physical_key.hpp`, `src/platform/input/input_event.hpp`, `src/platform/input/CMakeLists.txt`, `tests/CMakeLists.txt` | `input_step_test`, `input_event_sequence_test`, `held_inputs_test`, `evdev_key_usage_test`, `scan_code_key_usage_test` | — |
| 2 | `WL-KEYBOARD` | `tests/container/wl_keyboard_test.cpp`, `src/platform/wayland/CMakeLists.txt`, `tests/container/Containerfile`, `.github/workflows/ci.yml` | `wl_keyboard_test` | — |
| 3 | `WL-POINTER` | `src/platform/wayland/pointer_adapter.hpp`, `src/platform/wayland/pointer_adapter.cpp`, `tests/container/wl_pointer_test.cpp` | `wl_pointer_test` | — |
| 4 | `WIN-INPUT` | `src/platform/win32/window_input.hpp`, `src/platform/win32/window_input.cpp`, `src/platform/win32/window_keyboard.hpp`, `src/platform/win32/window_keyboard.cpp`, `src/platform/win32/window_mouse.hpp`, `src/platform/win32/window_mouse.cpp`, `src/platform/win32/pointer_message.hpp`, `src/platform/win32/pointer_message.cpp`, `src/platform/win32/key_message.hpp`, `src/platform/win32/key_message.cpp`, `src/platform/win32/window_message_route.hpp`, `src/platform/win32/window_message_route.cpp`, `src/platform/win32/missed_key_release.hpp`, `src/platform/win32/missed_key_release.cpp`, `src/platform/win32/keys_down_before_focus.hpp`, `src/platform/win32/keys_down_before_focus.cpp`, `src/platform/win32/pointer_capture.hpp`, `src/platform/win32/pointer_capture.cpp` | `key_message_test`, `win32_input_route_window_test`, `win32_keyboard_sendinput_test`, `win32_mouse_sendinput_test` | — |
| 5 | `INPUT-EVENTS` | `include/glintfx/platform/input/input_event.hpp`, `src/platform/input/input_facade.cpp`, `tests/parity/input_keyboard_test.cpp`, `tests/parity/input_windows_test.cpp`, `tests/parity/input_events_test.cpp`, `tests/parity/input_mouse_test.cpp`, `tests/parity/input_walk_test.cpp` | `input_parity_test` | — |

### 5.1 Ordem e paralelismo

**[EMENDA 10/12/2026, ordem de WIN-INPUT]** Onde este plano diz `tests/input/**`, `add_subdirectory(input)` ou `CMakeLists.txt` de teste por trilho, leia: os testes ficam direto em `tests/`, e cada fatia tem o seu bloco contíguo em `tests/CMakeLists.txt`, o único registro de testes (`check_single_test_registry.py` reprova qualquer outro). Vale para núcleo, Wayland, Windows e API pública. Os arquivos e átomos de `WIN-INPUT` são os de `ordem-win-input.md`, que vence a 5.5.

```
           trilho Linux (L)       trilho Windows (W)       núcleo e API
Tempo 0    (espera)                      (espera)                        trilhos de teste (N)
Tempo 1    sonda do injetor (K0)         sonda do SendInput (W0)         INPUT-SEQUENCE-CORE (N) -> PR 1
                                                                         + revisão de API, só texto
Tempo 2    WL-KEYBOARD                   WIN-INPUT, metade teclado       -> PR 2
Tempo 3    WL-POINTER                    WIN-INPUT, metade mouse         -> PR 3
Tempo 4    INPUT-EVENTS, uma entrega só                                    -> PR 4, marca nova
```

- **Tempo 0:** a entrega N cria as pastas `tests/input/*` com os `CMakeLists.txt` vazios e o registro único em `tests/CMakeLists.txt`. É pouco, e só depois disso as sondas começam; cada uma nasce no ramo do PR 2, já sobre os trilhos. W0 é um teste comum do CTest, que o job Windows já roda: **não toca `ci.yml`**. **[EMENDA 10/12/2026]** W0 mede antes num fluxo próprio, num ramo temporário (ver 11.3); só a prova que ficar vira teste do CTest. Só K0 toca.

- **Entregas:** PR 1 = núcleo. PR 2 = teclado dos dois lados. PR 3 = mouse dos dois lados. PR 4 = API pública. `WL-KEYBOARD` só fecha com a metade de teclado do `WIN-INPUT` provada (GL-04); `WL-POINTER` e `WIN-INPUT` fecham juntos no PR 3.
- **A GL-32 permite:** o teto de uma trilha caiu com a `DEMO-1` em ✅ (FATO, `TODO.md`). É uma entrega só, em dois trilhos; se a máquina estiver cheia, o trilho Windows espera, porque o pesado passa pela fila, um por vez.
- **Por que não mais paralelo:** teclado e ponteiro do Wayland mexem no mesmo adaptador de assento e no mesmo Containerfile; as duas metades do Windows mexem nos mesmos dois arquivos de rota. Dentro de cada trilho é em série.
- **As sondas não são item novo:** a W9 não aceita item de infraestrutura (GL-32). Elas são o primeiro passo de `WL-KEYBOARD` e de `WIN-INPUT`.

**Dono único dos arquivos que todos tocariam:**

| Arquivo | Dono |
|---|---|
| `tests/CMakeLists.txt` | `INPUT-SEQUENCE-CORE`, uma vez: acrescenta `add_subdirectory(input)`. Cada trilho tem o seu `tests/input/{core,wayland,win32,public}/CMakeLists.txt` |
| `src/platform/input/CMakeLists.txt` | `INPUT-SEQUENCE-CORE` |
| `tests/container/Containerfile`, `prepare_arch_ports_fixture.sh`, `.github/workflows/ci.yml` | trilho Linux; depois `INPUT-EVENTS` |
| `tests/parity_*.txt`, `tests/measured_exceptions.txt` | trilho Linux; o trilho Windows entrega as linhas no relatório |
| `TODO.md`, `CHANGELOG.md` | só `INPUT-EVENTS`, ou quem registra o main |

Todas as fatias: TDD com a saída vermelha real no relatório (GL-20); funções de até 40 linhas, 4 parâmetros e 3 níveis (GL-17); nada de `#if` de sistema dentro de função (GL-19); teste de janela ou entrada só em container com o KWin aninhado, nunca `/dev/uinput` (GL-09). O critério de pronto comum (GL-12) vale em todas: funciona, os portões passam, sem risco de segurança. Abaixo está só o que cada uma acrescenta.

### 5.2 `INPUT-SEQUENCE-CORE` (N1 **pesada**)

**Entrega:** toda a regra das promessas I2 a I11, pura, sem sistema operacional, compilada e testada igual em todos os alvos. Nada público. **[EMENDA 10/12/2026, N1]** Os tipos da 10.1 e da 10.2 nascem em `src/platform/input/physical_key.hpp` e `input_event.hpp`, já com o nome e a forma finais, e a entrega 4 os **move** para `include/` (`git mv`). Um tipo só, sem cópia e sem teste de igualdade, e nada instalado antes da hora. `gltfx_physical_key_name` fica para a entrega 4.

**Arquivos (novos, em `src/platform/input/`):**
- `physical_key.hpp`: uso HID interno.
- `evdev_key_usage.{hpp,cpp}` e `scan_code_key_usage.{hpp,cpp}`: as duas tabelas, dado puro. **As duas compilam e são testadas nos dois sistemas.** Fontes de fato: `linux/input-event-codes.h` e a tabela da Microsoft (seção 2.1); escritas por nós, nunca copiadas do SDL ou do kernel.
- `pointer_button_number.{hpp,cpp}`: código do Linux para número. Esquerdo 1, meio 2, direito 3, lateral 4, extra 5, os demais de `0x110` a `0x11F` em 6 a 16, e `0x100` a `0x10F` em 17 a 32.
- `input_fact.hpp`: o que um adaptador informa (tecla, botão, posição, roda, foco), sem nada do sistema.
- `held_inputs.{hpp,cpp}`: o que está abaixado.
- **[EMENDA 10/12/2026, A8, A11]** `focus_transition.{hpp,cpp}`: as solturas sintetizadas da perda de foco e de ponteiro, e os modificadores do ganho (I5, I6).
- **[EMENDA 10/12/2026, A8, A11]** `motion_coalescer.{hpp,cpp}`: a junção de movimentos (I8).
- `input_event_sequence.{hpp,cpp}`: numera, filtra e guarda (fila que cresce, I10).
- `key_repeat_schedule.{hpp,cpp}`: quando a repetição vence, com relógio recebido de fora.
- `input_step.{hpp,cpp}`: fecha o passo e calcula estado e contagens.
- `input_target_table.{hpp,cpp}`: qual janela recebe, por identificador opaco da superfície.
- Registro em `src/platform/input/CMakeLists.txt`, `tests/CMakeLists.txt` e `tests/input/**`.
- **[EMENDA 10/12/2026]** As assinaturas internas são as da ordem do núcleo (documento interno) §2, com as correções da seção 9.3 deste plano.

**Vermelhos (um arquivo de teste por átomo):**
- sequência: série contígua; descida duplicada ignorada; subida sem descida ignorada; ordem preservada entre teclado e ponteiro;
- foco: três teclas e um botão abaixados geram quatro solturas sintetizadas antes do `focus_lost`; a soltura real tardia não gera evento; tecla abaixada no ganho de foco não conta até nova descida;
- passo: toque curto dá 1 e 1; `WD` juntos dão os dois abaixados; duas confirmações rápidas dão contagem 2, nunca 3 (o caso do Gus Dragon, GL-35);
- repetição: depois de 5 segundos parado sai uma, não uma rajada; modificador não repete; soltar a última tecla para; taxa zero desliga;
- **[EMENDA 10/12/2026]** os vermelhos completos são os da ordem do núcleo (documento interno) §3, com as trocas da seção 9.4 deste plano;
- movimento: juntado entre bordas, nunca através de uma borda;
- fila: 10 mil bordas num passo saem todas, em ordem; com memória negada, estado e contagens certos, salto igual ao que faltou e um `events_lost` no fim; uso normal não pede memória (contador de alocação já existente na casa);
- tabelas: ida de cada uso HID pelos dois códigos chega ao mesmo uso, com piso de contagem (GL-40); as exceções nomeadas (barra invertida e cerquilha dividem um código no Windows).
- **[EMENDA 10/12/2026, A10]** a ida e volta vale só para teclas com código único. Nada sobra como exceção no Linux, porque a cerquilha saiu da lista. No Windows a exceção é uma: `lang5` divide o código com `f24`, e chega como `f24`.

**Pronto quando:** os testes acima rodam verdes em todas as pernas Linux e Windows, e a tabela de pares é a mesma nos dois sentidos. **[EMENDA 10/12/2026, A10]** "Nos dois sentidos" vale com a exceção `lang5`/`f24` acima.
**Por que pesada:** é onde a promessa pública da GL-35 é cumprida; um erro aqui vira contrato errado nos dois sistemas.

### 5.3 `WL-KEYBOARD` (N1 leve)

**Primeiro passo, K0 (N3), sonda do injetor:** programa de diagnóstico, fora do repositório, que fala `fake_input` com as chamadas descritas por nós. Pergunta: o KWin da imagem aceita tecla, botão, movimento e eixo, e eles chegam a uma janela nossa? **[EMENDA 10/12/2026: K0 fechada, 10 de 10 rodadas, ver 11.3. O teste do produto é outra coisa: uma peça compilada dentro de cada teste, numa segunda conexão pelo socket de fora, com trava obrigatória antes de qualquer conexão (`XDG_RUNTIME_DIR` igual a `/run/glintfx-test`, `WAYLAND_DISPLAY` igual a `glintfx-test` e a marca `ready` existente).]**
- ~~**Plano B, se o KWin recusar:**~~ **não usado: a K0 passou (10/12/2026).** Era o arquivo `.desktop` dentro da imagem de teste, a via documentada de autorização.
- ~~**Plano C:**~~ **não usado: a K0 passou (10/12/2026).** Era o relé de protocolo da casa (`tests/container/wire_relay/`) inserindo eventos de teclado e ponteiro entre o compositor e o programa. Hoje ele só insere erro. Prova o nosso lado inteiro, e não prova o compositor: o relatório chama de seam, nunca de ponta a ponta.

**Arquivos:**
- `src/platform/wayland/seat_adapter.{hpp,cpp}`: liga o assento na versão **8** (D-ENT-03) e avisa quando a capacidade muda.
- `src/platform/wayland/keyboard_adapter.{hpp,cpp}`: recebe os eventos e entrega `input_fact`.
- `src/platform/wayland/seat_input.{hpp,cpp}`: abre e fecha os aparelhos conforme a capacidade.
- `src/platform/wayland/CMakeLists.txt`, `tests/input/wayland/**`, `tests/container/wl_keyboard_test.cpp`, Containerfile, `ci.yml`.

**Por que a versão 8 e não a mais nova:** a 8 traz a roda de alta resolução e existe desde o Wayland 1.21, que é o do Rocky 9 ([espelho](https://mirror.seas.harvard.edu/rocky/9/devel/i686/os/Packages/w)). **Medido contra os alvos:** o mais antigo da lista de doze Linux do projeto (`docs/plano-ci-split-per-os.md` §3.1) é o Rocky 9, com 1.21; Ubuntu 24.04, Mint 22 e Zorin 18 partem do [1.22](https://packages.ubuntu.com/km/source/noble/wayland), Pop!_OS tem 1.23, e os que o CI roda hoje têm 1.24 e 1.26 (`tools/ci/wave-manifest/`). O [Ubuntu 22.04](https://packages.ubuntu.com/jammy/libwayland-dev), com 1.20, não é alvo. Um portão de compilação barra cabeçalho sem a versão 8, com mensagem que diz a versão mínima, e `PACKAGING.md` passa a declará-la. Compositor que só ofereça versão menor continua servido em tempo de execução: usa-se a menor das duas. A 9 (sentido físico da roda), a 10 (repetição pelo compositor) e a 11 (salto do ponteiro) pedem tratadores que cabeçalhos antigos não têm, e evento sem tratador derruba o processo.

**Detalhes obrigatórios:** o descritor do mapa de teclas é fechado assim que chega, mesmo sem ser lido; o código da tecla é o do kernel, sem somar 8; `leave` com superfície nula é válido; `modifiers` é recebido e ignorado nesta onda; o ritmo da repetição pode mudar em uso.

**Vermelhos:** tratadores chamados à mão (molde do `seat_adapter_listener_test`): `enter` com teclas na lista não gera descida; `leave` gera solturas; descritor fechado; taxa trocada em uso. No container: tecla injetada chega com o uso certo; duas ao mesmo tempo; tirar o foco com tecla abaixada solta; teclado que aparece depois da abertura funciona.

**Pronto quando:** `wl_keyboard_test` verde nas duas pernas do container (normal e sanitizador) **e** a metade de teclado do `WIN-INPUT` verde.
**Por que leve:** traduz chamada do sistema para o núcleo já revisado; não lê o conteúdo do mapa de teclas.

### 5.4 `WL-POINTER` (N1 leve)

**Arquivos:** `src/platform/wayland/pointer_adapter.{hpp,cpp}`, `pointer_frame.{hpp,cpp}` (junta até o `frame`), `default_cursor.{hpp,cpp}` e `cursor_shape_binding` em `cmake/GlintfxWaylandProtocols.cmake`; `seat_input.*` ganha o ponteiro; `tests/container/pointer_test.cpp`.

**Seta padrão (D-ENT-04):**
1. Compositor com `cursor-shape-v1`: pede a forma `default`, e ele desenha a do tema do usuário, inclusive a grande de acessibilidade.
2. Sem ele, ou sem o XML na hora de construir: uma seta simples desenhada por nós, por memória compartilhada. Não é o tema do usuário, e o cabeçalho diz isso. Ler o tema fica para `POINTER-CURSOR-CHOICE`.
3. `libwayland-cursor` **não** entra, e por isso a fronteira da GL-07 não precisa ir ao líder.

Armadilha: o código gerado do `cursor-shape-v1` cita o protocolo de caneta, que também tem de ser gerado, e o caminho do XML dele mudou entre versões do `wayland-protocols`.

**Roda:** usa `value120`; assento abaixo da versão 8 usa os passos inteiros; rolagem contínua de toque usa 10 unidades por dente, a razão que o SDL adota e atribui ao Weston num comentário (link na seção 2.1). O sinal vertical é invertido para casar com o Windows.

**Vermelhos:** botão e movimento no mesmo grupo saem juntos e em ordem; roda de 30/120 vira 0,25; `enter` pede a seta com o número de série certo; sem `cursor-shape` usa a nossa; saída do ponteiro. No container: clique injetado na posição certa, em pixel e em lógica, com escala 1 e 2; arraste para fora da janela.

**Ausência declarada:** roda de alta resolução de ponta a ponta. O injetor só manda eixo simples, então a fração é provada no tratador.
**Pronto quando:** `wl_pointer_test` verde nas duas pernas e a metade de mouse do `WIN-INPUT` verde.

### 5.5 `WIN-INPUT` (N1 leve, duas metades)

**Primeiro passo, W0 (N3):** teste que imprime, no executor do GitHub, se a janela consegue o primeiro plano e se uma tecla e um movimento por `SendInput` chegam. **Só mede e imprime.** Se chegar, vira prova; se não, vira ausência declarada. **[MEDIDO 10/12/2026, W0]** Chegou: as provas com `SendInput` entram no CTest, pelas regras de 11.3.

**Arquivos:**
- `src/platform/win32/display_adapter.cpp`: `hCursor` com a seta do sistema, e a lista de mensagens encaminhadas.
- `src/platform/win32/window_message_route.{hpp,cpp}`: o encaminhamento novo e o argumento de segurança refeito. Deixa de ser só argumento: mensagem de teclado postada à janela interna de mensagens não pode alcançar o adaptador de janela, e um teste prova.
- `src/platform/win32/key_message.{hpp,cpp}` e `pointer_message.{hpp,cpp}`: tradução pura de mensagem para `input_fact`.
- `src/platform/win32/missed_key_release.{hpp,cpp}`: confere Shift e Win a cada passo, com o leitor de estado recebido de fora.
- **[EMENDA 10/12/2026]** `src/platform/win32/keys_down_before_focus.{hpp,cpp}`: as teclas que já estavam abaixadas no ganho de foco, ignoradas até soltarem (ver 11.3, D1).
- `src/platform/win32/pointer_capture.{hpp,cpp}`, `window_adapter.hpp`, `CMakeLists.txt`, `tests/input/win32/**`.

**Metade teclado, vermelhos:** **[EMENDA 10/12/2026, A5, A6 e tabela]** acrescentam-se: mensagem repetida (bit 30) vira pedido de repetição, nunca descida; no `WM_SETFOCUS` os oito modificadores são lidos por [`GetAsyncKeyState`](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getasynckeystate), que dá o estado da tecla **no momento da chamada**, e vão no ganho de foco. **Nunca por `GetKeyState`**, que só muda quando a nossa thread lê mensagens de tecla: a soltura do Alt num Alt+Tab vai para outra janela, e o Alt voltaria preso. Vermelho com leitor recebido de fora: `returning_by_alt_tab_does_not_bring_alt_down` (nem em `key_is_down`, nem em `held_modifier_keys`). `missed_key_release` passa a conferir, do mesmo jeito, os modificadores herdados do ganho de foco; `0x145` é Num Lock e `0x45` é Pause (ver `docs/tabela-teclas.md`); Alt+PrintScreen (`0x54`), Ctrl+Pause (`0x146`) e Shift direito com bit estendido (`0x136`) caem na tecla certa; PrintScreen, `lang1` e `lang2`, que só avisam a soltura, viram descida e soltura juntas. Os originais continuam: código de varredura e bit estendido viram o uso certo (Ctrl direito, Enter numérico, setas); repetição do sistema não vira descida; tecla já abaixada antes do foco é ignorada; `WM_KILLFOCUS` solta tudo; AltGr não gera Ctrl esquerdo; os dois Shift; Win+V; PrintScreen gera descida e subida; código zero; Alt sozinho não abre menu, e Alt+F4 continua chegando ao sistema.
**Metade mouse, vermelhos:** coordenada negativa com sinal; pixel e lógica pela escala da janela; botões 4 e 5; captura no primeiro botão e soltura no último; captura perdida solta os botões; movimento sem mudança de posição ignorado; roda nos dois eixos, com a posição convertida da tela para a janela; saída do ponteiro.

Armadilha do teste: mensagem postada à mão não deve alterar o estado de teclado que o Windows guarda (INFERÊNCIA; a [página de `GetKeyState`](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getkeystate) só diz que ele muda conforme a thread lê mensagens de tecla). Sem o leitor recebido de fora, `missed_key_release` soltaria na hora o Shift do próprio teste.
Armadilha do registro: cinco testes existentes compilam `display_adapter.cpp` sozinho; arquivo novo na rota precisa entrar neles.

**Por que não entrada crua:** a Microsoft desaconselha em biblioteca. O Windows entrega **cinco** botões pelo caminho normal ([WM_XBUTTONDOWN](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-xbuttondown)); é o máximo que o sistema registra, e o cabeçalho diz.

**Quantos botões há (`mouse_button_count`):** **[EMENDA 24/12/2026, decisão do líder de 23/12/2026, "Tirar antes da 1.0"]** a função pública saiu da parte pública (PR 344, `106897fd`) e o código por sistema saiu depois (MOUSE-BUTTON-CODIGO-MORTO); o texto abaixo descreve a origem da decisão, não o estado atual. **[EMENDA 10/12/2026, revisão do consumidor]** No Wayland a resposta era a recusa `unsupported`, nunca 0; o teste que a provava saiu com a função pública (PR 369); no Windows, 0 é "sem mouse". O resto deste parágrafo vale onde não contradiz isso. esta fatia é a dona. No Windows, a resposta é medida por `GetSystemMetrics(SM_CMOUSEBUTTONS)` (*"The number of buttons on a mouse, or zero if no mouse is installed"*, [Microsoft](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsystemmetrics)), relida quando um aparelho é ligado ou desligado. Vermelho: com leitor falso, 0, 3 e 5 chegam ao consumidor. No Wayland o protocolo não diz, e a resposta é sempre 0, "não sei" (E4): **ausência declarada**, com teste em `WL-POINTER`. O zero do Windows quer dizer "sem mouse"; o cabeçalho avisa que zero nunca prova que há mouse nem que não há. O limite dele não vale para o evento: botão de número maior que a contagem, se chegar, é entregue.

**O que o CI do Windows prova:**

| Prova | Situação |
|---|---|
| Tabelas e traduções puras | provado |
| Mensagem postada à nossa janela real, pela bomba real, até o passo fechado | provado **do nosso lado** (seam): não passa pelo teclado nem pelo foco do sistema, e o relatório não a chama de ponta a ponta |
| Tecla, clique e roda por `SendInput`, com foco de verdade | **provado pelo canal** (W0): passa pela fila de entrada do sistema; os testes são de `WIN-INPUT`, pelas regras de 11.3 |
| Teclado físico, AltGr num leiaute europeu, Alt+Tab com o Alt segurado por mais tempo | **ausência declarada** até o laboratório Windows voltar (`WIN-LAB-LOST`). Não bloqueia `WIN-INPUT` |

### 5.6 `INPUT-EVENTS` (N1 **pesada**, PMU)

**Antes do código:** revisão de API dedicada sobre a seção 4 (cabeçalhos, nomes contra as macros dos sistemas pela R6, I1 a I12). Pode correr durante os tempos 1 a 3. Nada público entra antes do parecer.

**Parte A, ligação interna (aceita como está pelo líder, 25/12/2026, 01:06 (hora do date), por AskUserQuestion: a ligação fica no arquivo atual, sem mover; `WL-DISPLAY-BACKEND-SEAT` em 🔍).** Compõe conexão, casca e assento em `src/platform/wayland/display_backend.{hpp,cpp}`, o que fecha `WL-DISPLAY-BACKEND-SEAT` e apaga as duas ausências em `tests/parity_absences.txt`. Liga o núcleo à janela (`window_impl`, `window_facade.cpp`, `display_impl.hpp`, `display_facade.cpp`) e o fechamento do passo ao laço (`loop_engine.hpp`, `loop_ports.hpp`, `loop_facade.cpp`). Atualiza todas as linhas do Containerfile que usam a fachada.

**Parte B, pública.** Os três cabeçalhos da seção 4, `src/platform/input/input_facade.cpp`, `window.hpp`, `loop.hpp` (P3, P9 e a lista do que não se promete), `loop_bind.hpp`, `loop_callbacks_validation.cpp`, exemplo `examples/walk/`, `CHANGELOG.md`, versão.

**Vermelhos:**
- `tests/parity/input_parity_test.cpp`, o mesmo arquivo nos dois sistemas, só com API pública; muda apenas o acionador (injetor no KWin, mensagem ou `SendInput` no Windows), escolhido pela construção: I2, I4, I5, I6, I9 e duas direções juntas;
- `on_event` chamado em ordem e antes do `on_frame`; os casos de `tests/loop_callbacks_validation_test.cpp` que hoje exigem a recusa passam a exigir a aceitação;
- passo com laço, passo por `pump_events()`, e os dois misturados sem perder evento (I1);
- duas janelas: cada uma recebe só o seu;
- janela movida de variável: a entrada continua valendo;
- compositor sem assento: a janela abre (I12);
- `walk` no container: com `D` e `S` injetados, o quadrado está mais à direita e mais abaixo; conferência visual do `qa-engineer`.

**Pronto quando:** tudo acima verde nos dois sistemas, portões de colisão de nome, higiene de cabeçalho e exportação verdes, o exemplo construído como consumidor externo, e o parecer da revisão de API atendido.
**Por que pesada:** congela a promessa pública inteira.
**Marca:** recurso novo compatível, sobe o `B` (GL-26). Ao fechar, o main avisa o Gus Dragon, que cobrou esta garantia (GL-37).

### 5.7 O que vem depois

**[EMENDA 10/12/2026, 11:59, D-WP1-0431]** A ordem é: 0.13, as cinco fatias de entrada, o controle (`GP-EVDEV`, `GP-MAP` e `WIN-GAMEPAD`), e só então a W11a. A W11a não depende de nada público daqui para começar: `MAP-MODEL` e `MAP-COLLIDE-GRID` são núcleo puro. Só o exemplo "anda e para na parede" precisa das duas. Os itens restantes da W9 (`WL-SCALE`, `WIN-SCALE`, `WL-RELAY-FAULTS`, `CI-WIN-VSGEN`, `WIN-LAB-*`) não bloqueiam esta entrega.

---

## 6. Mudanças no `TODO.md`

| Linha | Mudança |
|---|---|
| `INPUT-SEQUENCE-CORE` | Pré-requisito continua vazio. Acrescentar: as tabelas de teclas dos dois sistemas moram aqui; revisão N1 pesada; critério na seção 5.2 deste plano. |
| `WL-KEYBOARD` | Trocar "keymap por fd (mmap)" por "recebe e fecha o descritor do mapa sem lê-lo; a leitura é da trilha `KEYMAP-*`". Acrescentar: assento na versão 8; sonda do injetor como primeiro passo; só fecha com a metade de teclado do `WIN-INPUT`. Tirar "Pós-demo". |
| `WL-POINTER` | Trocar a parte do cursor por "seta padrão do sistema; a escolha do consumidor (GL-36, decisão 1) é de `POINTER-CURSOR-CHOICE`". Só fecha com a metade de mouse do `WIN-INPUT`. Tirar "Pós-demo". |
| `WIN-INPUT` | **Apagar a nota ATOMIZA de 02/09** e a emenda de 12/10 que a cobra: fica uma linha com duas metades, cada uma entregue no PR do par (D-ENT-05). Assim `WIN-KEYTRANS`, `POINTER-LOCK` e `INPUT-EVENTS`, que apontam para ela, não mudam. |
| `INPUT-EVENTS` | Pré-requisitos: acrescentar `WL-DISPLAY-BACKEND-SEAT`. Apagar "bloqueado pela decisão de cursor" e o trecho que diz que a fatia depende da grade e que a trilha de mapa está bloqueada (a quina foi para `MAP-STEP-RESOLVE`, D-W7D-02). Apontar para a seção 4. |
| `WL-DISPLAY-BACKEND-SEAT` | Passa a ser executada como parte A de `INPUT-EVENTS`; prioridade sobe para Alta. |
| **Nova:** `POINTER-CURSOR-CHOICE` | W11c, Input Físico. O consumidor escolhe entre as formas do sistema, a própria imagem ou esconder; leitura do tema em casa onde o compositor não oferece a forma. Nenhuma linha atual cobre isso (conferido por `git grep -i cursor` no `TODO.md`). Origem GL-36, decisão 1. Pré-requisito `INPUT-EVENTS`. Porta de mão única. WSJF a pontuar pelo CPO. |

A ordem de 10/12/2026 (07:50) entra no topo da W9 com o texto do líder. Os WSJF das cinco linhas não mudam por mim: quem pontua é o CPO.

---

## 7. Perguntas ao líder

**Nenhuma agora.** Duas condicionais, que só vão a ele se a sonda correspondente falhar:

1. **[ENCERRADA em 10/12/2026: a K0 passou 10 de 10, ver 11.3; não vai ao líder]** **Se o KWin do container recusar a entrada falsa e os planos B e C não bastarem.** Pergunta: trocar a imagem de teste no meio da onda para ter o injetor? Efeito: sem isso, a prova do Linux mostra que a biblioteca entende os avisos do sistema, mas não que uma tecla apertada de verdade chega até ela. **Recomendado:** não trocar, declarar a lacuna e resolver na troca de onda (GL-04). O `docs/plano-w7d.md` §10.4 prometia declarar a ele o pacote de entrada falsa: pelo plano atual o pacote **não é necessário**, e é isso que se declara.
2. **[ENCERRADA em 10/12/2026: chegou, ver 11.3; não vai ao líder]** **Se `SendInput` não chegar à janela no GitHub.** Pergunta: autorizar agora a recriação da máquina Windows local (`WIN-LAB-LOST`)? Ele já decidiu recriá-la depois da W8, em subpasta de `~/opt/`; falta a autorização de baixar e instalar (L-51, lei global). Efeito: sem ela, ninguém viu uma tecla de verdade mover o personagem no Windows antes da publicação. **Recomendado:** sim, antes de fechar `INPUT-EVENTS`.

A biblioteca de cursor do Wayland não entra, então a fronteira da GL-07 não é tocada.

**Aviso, sem pedir resposta:** nesta entrega o ponteiro aparece como a seta do sistema. Escolher outro desenho, que o líder já decidiu que o consumidor poderá fazer, vem na linha `POINTER-CURSOR-CHOICE`.

---

## 8. Riscos e limites

| Risco | Efeito | Resposta |
|---|---|---|
| ~~O KWin da imagem recusa a entrada falsa~~ **não aconteceu (K0, 10/12/2026: 10 de 10 rodadas, tecla e ponteiro no centro)** | | |
| ~~`SendInput` não chega no executor do GitHub~~ **não aconteceu (W0)** | | |
| Containerfile com lista de fontes à mão | a construção da imagem quebra tarde | a fachada só é ligada na parte A da última entrega, por um agente; o portão de ligação local roda antes do envio |
| Teclado virtual ou remoto com mapa arbitrário | tecla física errada no Wayland | limite declarado no cabeçalho; resolve-se com o parser, na W11c |
| Compositor sem `cursor-shape` | seta simples em vez da do tema | declarado; `POINTER-CURSOR-CHOICE` |
| Só o KWin é exercitado | GNOME e outros sem prova | declarado, como já é para a janela |
| Distros futuras no CI trazem KWin 5.27 (Ubuntu 24.04, Rocky 9) e 6.3 (Debian 13), segundo `docs/plano-ci-split-per-os.md` | a autorização do injetor pode diferir em cada uma | cada imagem nova repete a sonda K0 antes de contar como prova |
| Regra I6 surpreende quem entra na janela segurando Shift | precisa soltar e apertar de novo | escolhida por ser a única igual nos dois sistemas; está no cabeçalho **[EMENDA 10/12/2026, A6]** Risco retirado para os quatro modificadores; continua para as outras teclas. |
| Imagem do CI travada | nenhum pacote novo nesta onda | o plano não precisa de nenhum |

### Decisões tomadas no lugar do líder

| # | Decisão | Alternativa recusada | Reverter |
|---|---|---|---|
| D-ENT-01 | entrada lida por `gltfx_window::input()` | no laço, ou objeto separado | barato até a entrega 4 |
| D-ENT-02 | evento de tamanho fixo; cresce por etiqueta e por consulta nova (aplica a E5) | campo novo no fim do evento, que contraria a E5 | caro depois de publicado |
| D-ENT-03 | assento na versão 8 | a mais nova disponível | barato |
| D-ENT-04 | `cursor-shape` com seta própria de reserva | `libwayland-cursor`, ou ler o tema já | barato |
| D-ENT-05 | `WIN-INPUT` numa linha só, com duas metades | criar duas linhas novas | barato |
| D-ENT-06 | juntar movimentos seguidos sempre | entregar todos | médio: muda comportamento prometido |
| D-ENT-07 | fila que cresce sem lançar, com aviso só se a memória for negada | fila de tamanho fixo, que perderia evento com o consumidor parado | barato: o tamanho não é prometido |
| D-ENT-08 | escolha de cursor sai desta entrega | fazer já em `WL-POINTER` | barato |
| D-ENT-09 | **[EMENDA 10/12/2026]** as nove respostas da seção 9.1 | a alternativa de cada uma está lá | barato até a entrega 4 |
| D-ENT-10 | **[EMENDA 10/12/2026]** 130 teclas na primeira versão; `nonus_hash` e os parênteses do numérico fora (`docs/tabela-teclas.md`) | manter nomes que nunca chegam, ou que só um sistema entrega sem aviso | barato: tecla nova entra depois sem quebrar |

### O que eu não medi

Se o KWin aceita o injetor no container; a versão de Wayland dentro das imagens de distro que ainda não estão no CI (as daqui vêm do índice de pacotes na web); se algum nome proposto colide com macro (o portão responde na entrega 4).

---

## 9. Respostas ao ataque do núcleo (10/12/2026)

Responde à ordem do núcleo (documento interno). A lista de lá tem 13 contradições (A1 a A13), e não 8; respondo todas. **Nada sobe ao líder:** nenhuma resposta muda o que ele decidiu que a biblioteca entrega (evento e estado, uso HID, o máximo de botões que o sistema registra, sem duplicar nem reordenar).

### 9.1 As nove perguntas

| # | Escolha | Motivo e fonte |
|---|---|---|
| 1. Dono do botão com duas janelas | **A janela que recebeu a descida, mas sem campo de dono no núcleo.** Cada janela tem o seu próprio livro (número, estado e fila). | Nos dois sistemas a soltura já volta à janela da descida: no Wayland pelo arraste implícito do compositor, e no Windows porque o plano já captura o ponteiro no primeiro botão (seção 2.1). A lacuna real era outra: perder o ponteiro no meio do arraste. O SDL solta todos os botões nessa hora ([eventos Wayland](https://raw.githubusercontent.com/libsdl-org/SDL/main/src/video/wayland/SDL_waylandevents.c)), e o GTK encerra o arraste no `wl_pointer.leave` com botão abaixado ([commit](https://lists.gnome.org/archives/commits-list/2021-June/msg00680.html), lido só pelo título na busca). No Windows o aviso é o [WM_CAPTURECHANGED](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-capturechanged). Virou regra na I5. |
| 2. Repetição com o passo parado | **Sem recuperar o atraso, e mantendo o ritmo.** A próxima é o primeiro múltiplo do intervalo depois de agora. | "Agora + intervalo", a recomendação, atrasa a cada passo: a 25 por segundo e 60 quadros por segundo, 40 ms viram 48. O SDL emite todas as atrasadas em laço, o que deve ser a origem das rajadas da seção 2.2 (INFERÊNCIA). |
| 3. Repetição no Windows | **Recusada a recomendação.** O Windows repete, e o núcleo só filtra: uma por tecla por passo, só de tecla abaixada, nunca de modificador. | Refazer a repetição pediria ler o ritmo do sistema, e a Microsoft avisa que ele *"may vary from a linear scale by as much as 20%"* ([SystemParametersInfo](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-systemparametersinfow)); também perderia o ajuste de acessibilidade [FilterKeys](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-filterkeys) (lido só pelo resumo da busca; que ele muda a repetição que chega à janela é INFERÊNCIA). Não há repetição dupla: no Windows o temporizador do núcleo nunca é ligado. |
| 4. Tecla abaixada no ganho de foco | **Só os modificadores aparecem abaixados**, informados pelo próprio `focus_gained`. As outras teclas, não. | O `wayland.xml` diz: *"Clients should not use the list of pressed keys to emulate key-press events"*. O SDL reaproveita da lista só os modificadores. Mostrar as outras faria o Enter que abriu o programa confirmar o primeiro menu. |
| 5. Número do `events_lost` | **O seguinte ao último perdido**, e não o primeiro perdido. | O consumidor sabe quantos faltaram no mesmo passo, sem esperar o próximo evento. A série fica crescente e cada número pertence a um evento só. |
| 6. Junção entre passos | **Não atravessa**, como recomendado. | O consumidor já leu o passo anterior. Decisão minha: não muda o que se entrega, só onde a junção para. |
| 7. Botões 6 a 32 | **Só onde o sistema os entrega**, como recomendado. | É a ordem do líder de 06/09/2026 (*"o máximo possível de botoes que o SO registrar nativamente"*), aplicada a cada sistema. A Microsoft diz *"mice with up to five buttons"* ([WM_XBUTTONDOWN](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-xbuttondown)). |
| 8. Códigos com prefixo | **Pause e PrintScreen entram na tabela comum.** O prefixo `E1` nunca aparece nas mensagens que usamos. | A tabela da Microsoft dá para as mensagens de teclado `0x45` no Pause e `0xE045` no Num Lock (nota 3). Detalhe em `docs/tabela-teclas.md`. |
| 9. Dois átomos novos | **Aprovados**, como recomendado. | GL-17: são dois assuntos que não cabem no fechamento do passo. |

### 9.2 As treze contradições

| # | Resposta |
|---|---|
| A1 | Procede. Estado e contagem mudam na chegada (I3 emendada). |
| A2 | Procede em parte. Soltura sem descida pendente é descartada. O caso da soltura antiga que derruba uma descida nova não deve ocorrer (INFERÊNCIA): sem foco a janela não recebe teclas, e cada sistema entrega a de uma tecla em ordem. |
| A3 | Pergunta 1. |
| A4 | Pergunta 2. A taxa e a espera vêm de `wl_keyboard.repeat_info`; antes dele, o temporizador está desligado. |
| A5 | Pergunta 3. |
| A6 | Pergunta 4. |
| A7 | Pergunta 5. |
| A8 | Pergunta 6, com as bordas nomeadas na I8. |
| A9 | Pergunta 7. |
| A10 | Pergunta 8. A exceção da cerquilha some, e aparece a de `lang5` com `f24`. |
| A11 | Pergunta 9. |
| A12 | Procede. O evento vazio é uma constante da fachada (entrega 4); o teste dele é de lá. O da tecla desconhecida é do núcleo. |
| A13 | Aceita: o núcleo prova o fim do passo em `input_step_test`; laço e bombeio são provados na entrega 4. |

### 9.3 Correções às assinaturas da ordem do núcleo (documento interno) §2

- **`input_fact`:** posição em pixel, posição lógica e roda são `gltfx_vec2_screen` (fração), e não inteiros. O Wayland entrega posição com fração, e um quarto de dente viraria zero. O instante é `gltfx_time_point`, e não microssegundos soltos. `input_fact_kind` ganha `key_repeat_requested` e `pointer_capture_lost`; o ganho de foco leva os oito bits de modificadores.
- **`held_inputs`:** sai o dono do botão e o `window_slot`. As teclas conhecidas são guardadas pelo uso HID; as desconhecidas, pelo código nativo abaixo de 1024.
- **`focus_transition`:** `release_all` e `release_buttons` sobre o livro de uma janela, e `gain_focus` com os bits de modificadores, e não com a lista de teclas.
- **`key_repeat_schedule`:** intervalo e espera em `gltfx_duration`. Só o trilho Wayland o liga.
- **`input_event_sequence`:** `append` marca a perda do passo; ao fechar, escreve o `events_lost` no lugar guardado. O teste que nega memória continua pela função recebida de fora.
- **Tipo do evento:** é o da 10.2, com o nome final desde o núcleo, interno em `src/` até a entrega 4 o mover para `include/` (5.2, N1): um tipo só, sem sinônimo e sem conversão.
- **`input_target_table`** fica como está: é o adaptador que descobre a janela, e só depois o fato entra no livro dela.

### 9.4 Trocas nos testes da ordem do núcleo (documento interno) §3

| Sai ou muda | Entra |
|---|---|
| `button_owner_is_the_window_that_got_the_press` e `button_owner_is_forgotten_on_release` | `two_unknown_keys_are_told_apart_by_native_code` e `release_without_a_press_is_not_a_change` |
| `release_for_a_button_owned_by_another_window_is_not_synthesized` | `losing_the_pointer_with_a_button_down_releases_it_before_pointer_left` |
| `shift_held_at_gain_is_down_but_not_counted` | fica, e ganha o par `letter_held_at_gain_is_not_down_and_its_release_is_ignored` |
| `next_due_is_now_plus_interval_not_previous_plus_interval` | `next_due_is_the_first_multiple_of_the_interval_after_now` |
| `events_lost_carries_the_first_lost_number` | `events_lost_carries_the_number_after_the_last_lost_one` e `after_a_denied_reserve_nothing_else_is_listed_in_that_step` |
| `pause_and_print_screen_are_not_single_scan_codes` | `num_lock_and_pause_are_told_apart_by_the_extended_bit` e `alt_print_screen_and_control_pause_give_their_own_keys` |
| `backslash_and_hash_share_one_scan_code_as_the_declared_exception` | `lang5_and_f24_share_one_scan_code_and_give_f24` |
| `windows_never_produces_a_button_above_5` | vai para `WIN-INPUT`: o átomo do núcleo só conhece códigos do Linux |
| (novo) | `synthesized_releases_come_out_in_a_fixed_order`, `repeat_request_for_a_key_that_is_not_down_is_dropped`, `two_repeat_requests_in_one_step_give_one_repeat`, `a_quarter_notch_stays_a_quarter` |

### 9.5 O que continua sem medir

- **[MEDIDO 10/12/2026, W0]** O bit 30 e o Alt na volta do foco foram medidos no Windows do CI: ver 11.3. A repetição do teclado físico e o Alt segurado por mais tempo continuam sem medida (11.6).
- Como cada compositor se comporta quando toma o ponteiro no meio do arraste. A regra da I5 cobre o efeito; só o KWin é exercitado.

---

## 10. API final (10/12/2026)

**Fonte única** para o cabeçalho e para o núcleo. Substitui 4.2 e 4.3. Responde à revisão do consumidor (documento interno) (seção 11.1) e à ordem do núcleo (documento interno) §3 (seção 11.2).

**Conferido:** só a sintaxe, com `g++` e `clang++` em modo de leitura (`-fsyntax-only`, avisos ligados), contra os cabeçalhos de `835c107e` e com um `export.hpp` postiço. As formas de ligar o laço, com dois e com três métodos, resolvem sem ambiguidade, e o evento ocupa 56 bytes. Nada foi compilado, ligado ou executado. Os 130 nomes de tecla não colidem com macro de `/usr/include` desta máquina. **NÃO SEI** para o SDK do Windows: o portão de colisão responde.

### 10.1 `include/glintfx/platform/input/physical_key.hpp`

```cpp
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string_view>

#include <glintfx/export.hpp>

namespace glintfx {

// The PLACE of a key on the keyboard, never the letter printed on it.
// letter_z is the key that has Z on a United States keyboard. On a French one that place prints W:
// Ctrl+letter_z there is the user pressing Ctrl+W. Use this type for movement and for actions the
// player can rebind. Shortcuts that mean a letter (undo, copy) need the layout, which this library
// does not read yet.
// The value is the HID usage of the key (page 0x07): the same on every system, safe to save.
// A key this library has no name for arrives as `unknown`, with native_code. It may get a name in a
// later version, so a screen that rebinds keys must refuse `unknown`.
enum class gltfx_physical_key : std::uint16_t {
    unknown = 0,
    letter_a = 0x04,
    letter_b = 0x05,
    letter_c = 0x06,
    letter_d = 0x07,
    letter_e = 0x08,
    letter_f = 0x09,
    letter_g = 0x0A,
    letter_h = 0x0B,
    letter_i = 0x0C,
    letter_j = 0x0D,
    letter_k = 0x0E,
    letter_l = 0x0F,
    letter_m = 0x10,
    letter_n = 0x11,
    letter_o = 0x12,
    letter_p = 0x13,
    letter_q = 0x14,
    letter_r = 0x15,
    letter_s = 0x16,
    letter_t = 0x17,
    letter_u = 0x18,
    letter_v = 0x19,
    letter_w = 0x1A,
    letter_x = 0x1B,
    letter_y = 0x1C,
    letter_z = 0x1D,
    digit_1 = 0x1E,
    digit_2 = 0x1F,
    digit_3 = 0x20,
    digit_4 = 0x21,
    digit_5 = 0x22,
    digit_6 = 0x23,
    digit_7 = 0x24,
    digit_8 = 0x25,
    digit_9 = 0x26,
    digit_0 = 0x27,
    enter_key = 0x28,
    escape_key = 0x29,
    backspace_key = 0x2A,
    tab_key = 0x2B,
    space_key = 0x2C,
    minus_key = 0x2D,
    equals_key = 0x2E,
    left_bracket_key = 0x2F,
    right_bracket_key = 0x30,
    backslash_key = 0x31, // also the # key of many European keyboards
    semicolon_key = 0x33,
    apostrophe_key = 0x34,
    grave_accent_key = 0x35,
    comma_key = 0x36,
    period_key = 0x37,
    slash_key = 0x38,
    caps_lock_key = 0x39,
    f1 = 0x3A,
    f2 = 0x3B,
    f3 = 0x3C,
    f4 = 0x3D,
    f5 = 0x3E,
    f6 = 0x3F,
    f7 = 0x40,
    f8 = 0x41,
    f9 = 0x42,
    f10 = 0x43,
    f11 = 0x44,
    f12 = 0x45,
    f13 = 0x68,
    f14 = 0x69,
    f15 = 0x6A,
    f16 = 0x6B,
    f17 = 0x6C,
    f18 = 0x6D,
    f19 = 0x6E,
    f20 = 0x6F,
    f21 = 0x70,
    f22 = 0x71,
    f23 = 0x72,
    f24 = 0x73,
    print_screen_key = 0x46, // Windows reports only its release: press and release arrive together
    scroll_lock_key = 0x47,
    pause_key = 0x48,
    insert_key = 0x49,
    home_key = 0x4A,
    page_up_key = 0x4B,
    delete_key = 0x4C, // the forward one; backspace_key is the other
    end_key = 0x4D,
    page_down_key = 0x4E,
    arrow_right = 0x4F,
    arrow_left = 0x50,
    arrow_down = 0x51,
    arrow_up = 0x52,
    num_lock_key = 0x53,
    keypad_divide = 0x54,
    keypad_multiply = 0x55,
    keypad_minus = 0x56,
    keypad_plus = 0x57,
    keypad_enter = 0x58,
    keypad_1 = 0x59,
    keypad_2 = 0x5A,
    keypad_3 = 0x5B,
    keypad_4 = 0x5C,
    keypad_5 = 0x5D,
    keypad_6 = 0x5E,
    keypad_7 = 0x5F,
    keypad_8 = 0x60,
    keypad_9 = 0x61,
    keypad_0 = 0x62,
    keypad_decimal = 0x63,
    keypad_equals = 0x67,
    keypad_comma = 0x85,
    non_us_backslash_key = 0x64, // between left_shift and the Z position, on keyboards that have it
    context_menu_key = 0x65,     // opens the context menu
    international_1 = 0x87,      // "/ ?" on Brazilian keyboards, backslash on Japanese ones
    international_2 = 0x88,
    international_3 = 0x89,
    international_4 = 0x8A,
    international_5 = 0x8B,
    international_6 = 0x8C,
    language_1 = 0x90, // Windows reports only its release: press and release arrive together
    language_2 = 0x91, // same as language_1
    language_3 = 0x92,
    language_4 = 0x93,
    language_5 = 0x94, // never arrives on Windows, where it shares a code with f24
    left_control = 0xE0,
    left_shift = 0xE1,
    left_alt = 0xE2,
    left_super = 0xE3,
    right_control = 0xE4,
    right_shift = 0xE5,
    right_alt = 0xE6,
    right_super = 0xE7,
};

// The enumerator's own name ("letter_a", "enter_key"), in English, for logs and settings files. It
// is NOT what is printed on the key. "unknown" for a value outside the list.
[[nodiscard]] GLINTFX_API std::string_view gltfx_physical_key_name(gltfx_physical_key key) noexcept;

} // namespace glintfx
```

### 10.2 `include/glintfx/platform/input/input_event.hpp`

```cpp
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <type_traits>

#include <glintfx/core/time.hpp>
#include <glintfx/core/vec2.hpp>
#include <glintfx/platform/input/physical_key.hpp>

namespace glintfx {

// 1 to 5 mean the same on every system. side_1 and side_2 are usually "back" and "forward". Higher
// numbers arrive as their own value of this type, where the system reports them.
enum class gltfx_mouse_button : std::uint16_t {
    none = 0,
    left = 1,
    middle = 2,
    right = 3,
    side_1 = 4,
    side_2 = 5,
};

// A list that only grows: ignore a kind you do not know.
enum class gltfx_input_event_kind : std::uint16_t {
    unknown = 0,
    key_pressed = 1,
    key_released = 2,
    key_repeated = 3,
    focus_gained = 4,
    focus_lost = 5,
    mouse_entered = 6,
    mouse_left = 7,
    mouse_moved = 8,
    mouse_button_pressed = 9,
    mouse_button_released = 10,
    wheel_scrolled = 11,
    events_lost = 12,
};

// Modifiers by the PLACE of the key, left and right together, never by the layout, and never the
// state of Caps Lock. Compare the whole value to ask for "only Ctrl".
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
// A release with canceled = true has native_code only when the key is `unknown` or the button is
// `none`; with a named key or a numbered button it is zero.
// The size may change before version 1.0.
struct gltfx_input_event {
    std::uint64_t sequence = 0;     // grows along one window; never repeats, never goes back
    gltfx_time_point received_at{}; // when this library received it
    gltfx_input_event_kind kind = gltfx_input_event_kind::unknown;
    gltfx_physical_key physical_key = gltfx_physical_key::unknown;
    gltfx_mouse_button mouse_button = gltfx_mouse_button::none;
    // One bit per key, after this event: left_control 0x01, left_shift 0x02, left_alt 0x04,
    // left_super 0x08, then the right ones, 0x10 to 0x80. gltfx_held_modifiers_of() reads it.
    std::uint8_t held_modifier_keys = 0;
    // The user did NOT let go: the window lost the keyboard or the mouse, or the device is gone.
    bool canceled = false;
    std::uint32_t native_code = 0; // the system's own code; differs between systems
    // Where the mouse was at this event, or last was. (0, 0) is the upper left corner of the
    // window's area, y grows DOWN.
    gltfx_vec2_screen mouse_pixel_position{};   // the unit of pixel_size() and of drawing
    gltfx_vec2_screen mouse_logical_position{}; // the unit of logical_size()
    // 1.0 is one notch. +y is AWAY from the user, the opposite sense of the positions; +x is right.
    gltfx_vec2_screen wheel_notches{};
};

static_assert(std::is_standard_layout_v<gltfx_input_event>);
static_assert(std::is_trivially_copyable_v<gltfx_input_event>);
static_assert(sizeof(gltfx_input_event) == 56);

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

### 10.3 `include/glintfx/platform/input/input.hpp`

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

namespace glintfx {

struct input_impl;
struct input_internal_access;

// The keyboard and the mouse of one window, as they were when its last step closed. Owned by the
// window: the reference stays good while the window lives, and when the window is moved.
// `unknown`, `none` and values outside the lists answer false or zero.
class gltfx_input {
  public:
    gltfx_input(const gltfx_input &) = delete;
    gltfx_input &operator=(const gltfx_input &) = delete;

    // Whether keys come to this window. gltfx_window::state(active) is another question: whether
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
    [[nodiscard]] GLINTFX_API gltfx_held_modifiers held_modifiers() const noexcept;

    [[nodiscard]] GLINTFX_API bool mouse_button_is_down(gltfx_mouse_button button) const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t
    mouse_button_presses_this_step(gltfx_mouse_button button) const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t
    mouse_button_releases_this_step(gltfx_mouse_button button) const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t
    mouse_button_canceled_releases_this_step(gltfx_mouse_button button) const noexcept;
    // How many buttons the mouse has; 0 is "no mouse". Refused with `unsupported` where the system
    // does not say, which is every Wayland system: that is not "no mouse".
    [[nodiscard]] GLINTFX_API gltfx_rslt<std::uint32_t> mouse_button_count() const noexcept;

    // Stays true while a button pressed inside is held, even with the mouse outside.
    [[nodiscard]] GLINTFX_API bool mouse_is_inside_window() const noexcept;
    // The last position known, at the END of the step. The place of a click is in its event.
    [[nodiscard]] GLINTFX_API gltfx_vec2_screen mouse_pixel_position() const noexcept;
    [[nodiscard]] GLINTFX_API gltfx_vec2_screen mouse_logical_position() const noexcept;
    // The sum of the step. Promised only while the window has the keyboard focus and the mouse is
    // over it; in any other case the system decides whether the wheel comes here.
    [[nodiscard]] GLINTFX_API gltfx_vec2_screen wheel_notches_this_step() const noexcept;

    // The events of the step, in order. Good until the next step closes: copy what you keep.
    [[nodiscard]] GLINTFX_API std::span<const gltfx_input_event> events() const noexcept;

  private:
    friend struct input_internal_access;
    explicit gltfx_input(input_impl *impl) noexcept : m_impl(impl) {}

    input_impl *m_impl = nullptr;
};

} // namespace glintfx
```

### 10.4 Acréscimos ao que já existe

`window.hpp`, em `gltfx_window`:

```cpp
    [[nodiscard]] GLINTFX_API const gltfx_input &input() const noexcept;
```

`loop.hpp`: nenhuma assinatura muda. `on_event` passa a ser aceito, a recusa por `"on_event"` sai da P9, e a P3 perde o "reserved". `loop_bind.hpp`:

```cpp
namespace detail {

template <auto OnEvent, class Object>
concept gltfx_loop_event_bindable =
    std::is_nothrow_invocable_v<decltype(OnEvent), Object &, const gltfx_input_event &>;

template <class Object, auto Method>
void gltfx_loop_event_thunk(void *context, const gltfx_input_event &event) noexcept; // o corpo é o de gltfx_loop_render_thunk

} // namespace detail

template <auto OnFrame, auto OnRender, auto OnEvent, class Object>
    requires detail::gltfx_loop_bindable<OnFrame, OnRender, Object> &&
             detail::gltfx_loop_event_bindable<OnEvent, Object>
[[nodiscard]] constexpr gltfx_loop_callbacks gltfx_bind_loop_callbacks(Object &object) noexcept {
    gltfx_loop_callbacks callbacks = gltfx_bind_loop_callbacks<OnFrame, OnRender>(object);
    callbacks.on_event = &detail::gltfx_loop_event_thunk<Object, OnEvent>;
    return callbacks;
}

template <auto OnFrame, auto OnRender, auto OnEvent, class Object>
gltfx_loop_callbacks gltfx_bind_loop_callbacks(Object &&) = delete;

template <auto OnFrame, auto OnRender, auto OnEvent, class Object>
    requires detail::gltfx_loop_bindable<OnFrame, OnRender, Object> &&
             detail::gltfx_loop_event_bindable<OnEvent, Object>
[[nodiscard]] constexpr gltfx_loop_callbacks
gltfx_adopt_loop_callbacks(Object *heap_object) noexcept {
    gltfx_loop_callbacks callbacks = gltfx_adopt_loop_callbacks<OnFrame, OnRender>(heap_object);
    callbacks.on_event = &detail::gltfx_loop_event_thunk<Object, OnEvent>;
    return callbacks;
}
```

### 10.5 Promessas, iguais nos dois sistemas

| # | Promessa |
|---|---|
| I1 | **Passo.** Janela com laço aberto fecha o passo só no **próprio** `step()`, uma vez, no fim dele. Janela sem laço fecha uma vez por `step()` de outra janela e uma vez por `gltfx_display::pump_events()` chamado pelo consumidor, nunca a cada bombeio interno do laço. O que chega entre dois fechamentos espera o próximo. **Limite:** sem laço, quem bombeia duas vezes por quadro lê a entrada depois de cada bombeio. |
| I2 | **Ordem.** `sequence` cresce ao longo da janela, sem repetir e sem voltar (GL-35). `run()` entrega todos os eventos do passo ao `on_event`, e só depois chama o `on_frame`. |
| I3 | **Um funil.** Estado e contagens saem dos mesmos eventos que `events()` e `on_event` mostram. Estado e posição são os do **fim** do passo; o que valia na hora de um clique está no evento dele. |
| I4 | **Toque curto.** Descer e subir no mesmo passo dá uma descida e uma soltura, mesmo com `key_is_down` falso. |
| I5 | **Soltura cancelada.** Perder o teclado (foco, aparelho desligado) ou o mouse com botão abaixado (o sistema toma o ponteiro) solta tudo o que estava abaixado, com `canceled = true`, antes do `focus_lost` ou do `mouse_left`. Ordem fixa: teclas pelo valor, desconhecidas pelo código nativo, botões pelo número, e por último os botões `none` pelo código nativo. A soltura real que chegar depois é ignorada. Uma soltura que o usuário fez e o sistema não avisou sai como comum, com `canceled = false`. |
| I6 | **Ganho de foco.** Shift, Ctrl, Alt e Super já abaixados aparecem abaixados, anunciados pelo `focus_gained`, sem `key_pressed` e sem contagem de descida; a soltura deles é normal e **conta**. Logo, descidas e solturas podem não emparelhar. As outras teclas já abaixadas são ignoradas até serem soltas e apertadas de novo. |
| I7 | **Repetição.** No máximo uma por tecla por passo, no ritmo do sistema, nunca para modificador, e nunca conta como descida. O ritmo não é prometido em número, nem o que um modificador apertado no meio faz a ela. |
| I8 | **Movimento.** Movimentos seguidos **podem** virar um só. A última posição é exata, e a junção nunca atravessa outro evento nem o fim do passo. |
| I9 | **Arraste.** Com um botão apertado dentro da janela, a posição continua chegando fora dela e pode ser negativa. `mouse_is_inside_window()` continua verdadeiro, e o `mouse_left` só vem depois da última soltura. |
| I10 | **Nada se perde em uso normal.** Só a falta de memória tira eventos da **lista**, e aí o passo termina com `events_lost`. O estado e as contagens continuam certos. |
| I11 | **Desconhecida.** Tecla sem nome chega como `unknown`, e botão sem número como `none`, os dois com `native_code`. Os botões 6 a 32 **têm** número e chegam com ele, sem nome no tipo: o estado e as contagens também respondem por eles. A biblioteca distingue uma da outra pelo código nativo abaixo de 1024; dali em diante entrega, sem soltura cancelada e sem proteção contra descida repetida. |
| I12 | **Sem teclado ou sem mouse** a janela abre do mesmo jeito, e valor fora da lista responde falso ou zero. |
| I13 | **A biblioteca não descarta o clique que traz a janela para a frente.** Se o sistema o entrega, é dele: o KDE, por exemplo, tem um ajuste do usuário para isso. O mouse (posição, entrada, saída, botões) não depende do foco do teclado. A ordem entre esse clique e o `focus_gained` não é prometida, e sem foco nenhum modificador aparece abaixado. **A roda só é prometida com o foco do teclado E com o mouse sobre a janela.** Fora disso a biblioteca entrega o que chegar, e o sistema decide. FATO (W0): no Windows do CI, com X em foco e o mouse sobre Y, a roda foi para Y, e X não recebeu nada; o foco sozinho, portanto, não garante a roda. A página do [WM_MOUSEWHEEL](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-mousewheel) diz *"Sent to the focus window"*, e um ajuste do usuário escolhe entre os dois ([resposta da Microsoft](https://learn.microsoft.com/en-us/answers/questions/383673/how-to-enable-disable-inactive-window-scrolling-by), lida só pelo resumo da busca). No Wayland, botão e roda são do `wl_pointer`, cujo foco é o do ponteiro, e a página dele não os liga ao foco do teclado ([protocolo](https://wayland.app/protocols/wayland)). A promessa é a parte que vale nos dois (GL-04). |
| I14 | **Mover ou redimensionar a janela não deixa tecla presa.** No Windows, o laço pode parar enquanto isso dura. |
| I16 | **A tecla é o lugar, nunca a letra.** |
| I17 | **Sentido.** (0, 0) é o canto superior esquerdo da área da janela, com y para baixo. A roda tem +y para longe do usuário, o contrário. Antes de o mouse entrar pela primeira vez, a posição é (0, 0). |

Não há I15: ela foi juntada à I5. Prometidos só os botões de 1 a 5; o número dos demais é o que o sistema der.

**Quem prova cada promessa nova ou mudada.** Sem o vermelho verde, a promessa sai do cabeçalho.

| # | Fatia dona | Vermelho |
|---|---|---|
| I1 | `INPUT-EVENTS` | `a_window_with_a_loop_closes_only_on_its_own_step`, `a_window_without_a_loop_closes_once_per_foreign_step`, `two_windows_without_loops_close_once_per_pump` |
| I5 | núcleo | `canceled_release_is_counted_in_both_counts`, `recovered_release_is_not_canceled` |
| I6 | núcleo e `WIN-INPUT` | `shift_held_at_gain_is_down_and_its_release_counts_as_release_only`; os quatro de 11.3, D1 |
| I8 | núcleo | os do `motion_coalescer` |
| I9 | `WIN-INPUT` (mensagem postada) e `WL-POINTER` (arraste no container) | `mouse_left_waits_for_the_last_release`, `mouse_stays_inside_during_a_drag_out_of_the_window` |
| I10 | núcleo | `events_lost_fits_even_when_memory_is_denied` |
| I13 | `WIN-INPUT` (com `SendInput`) e `WL-POINTER` (com o injetor, se a K0 confirmar; senão, com o fato entregue pelo tratador) | `a_click_without_focus_is_listed`, `the_wheel_with_focus_and_the_mouse_over_the_window_is_listed` |
| I14 | `WIN-INPUT` | `a_key_released_during_a_window_move_is_released_when_the_move_ends`, com leitor recebido de fora |
| I17 | núcleo; `WL-POINTER` e `WIN-INPUT` para o sinal da roda | `mouse_position_is_zero_before_the_first_entry`, `wheel_away_from_the_user_is_positive` |
| botões | `WL-POINTER` e `WIN-INPUT` | `button_count_is_refused_on_wayland`, `button_count_zero_is_no_mouse` (removidos pelo PR 369, com a função pública) |

### 10.6 Texto obrigatório no cabeçalho e exemplo `walk`

1. `input.hpp` abre com a I4. O texto de arrasto: `mouse_button_releases_this_step(left) > mouse_button_canceled_releases_this_step(left)` é "o usuário largou"; botão não abaixado sem isso é "cancelado, devolva o objeto".
2. **Passo fixo:** leia as contagens uma vez em `on_frame`, guarde, e deixe o primeiro passo fixo consumir. Lidas dentro do passo fixo, elas somem com zero passos e dobram com dois:

```cpp
if (input.key_presses_this_step(gltfx_physical_key::space_key) > 0) { jump_asked = true; }
const gltfx_fixed_step_result fixed = gltfx_fixed_step_accumulate(step, tick.elapsed);
for (std::uint32_t i = 0; i < fixed.steps; ++i) {
    if (jump_asked) { jump(); jump_asked = false; }
    simulate();
}
```

3. O exemplo `examples/walk/`:

```cpp
// A short tap counts: "down now" OR "pressed in this step".
bool wants(const gltfx_input &input, gltfx_physical_key key) noexcept {
    return input.key_is_down(key) || input.key_presses_this_step(key) > 0;
}

bool on_frame(const gltfx_frame_tick &tick) noexcept {
    using enum gltfx_physical_key;
    const gltfx_input &input = window.input();
    double right = double(wants(input, letter_d) || wants(input, arrow_right)) -
                   double(wants(input, letter_a) || wants(input, arrow_left));
    double down = double(wants(input, letter_s) || wants(input, arrow_down)) -
                  double(wants(input, letter_w) || wants(input, arrow_up));
    if (right != 0.0 && down != 0.0) { // two directions are not faster than one
        right *= std::numbers::sqrt2 / 2.0;
        down *= std::numbers::sqrt2 / 2.0;
    }
    walk(right, down, tick.elapsed);
    return input.key_presses_this_step(escape_key) == 0;
}
```

### 10.7 Onde cabem texto, composição, travas e controle (porta de mão única)

O tamanho do evento pode mudar antes da 1.0, e o `static_assert` é o alarme. Mesmo assim, nada do que está planejado pede campo novo:

| Vem depois | Forma | Por que cabe |
|---|---|---|
| Texto (`INPUT-TEXT`) | etiqueta nova `text_entered`, que marca a **ordem**, e uma consulta nova `gltfx_input::text_of(evento)` que devolve `std::string_view`, boa até o próximo passo | o compositor e o Windows podem entregar vários caracteres de uma vez: nenhum campo de tamanho fixo serviria |
| Composição em andamento | etiqueta nova, com a mesma consulta | idem |
| Travas e símbolo pelo leiaute (`INPUT-KEY-LOGICAL`) | consultas novas, e uma etiqueta para "a trava mudou" | é o que a E3 ratificada já diz |
| Controle | tipo próprio, fora deste evento | ele não pertence a uma janela |

Os nomes dessa tabela são esboço, não promessa.

---

## 11. Respostas à segunda rodada (10/12/2026)

### 11.1 Os 20 achados do consumidor

Aceitos 16 como pedidos, 4 com mudança (M1, M6, M10 e M21), nenhum recusado inteiro.

| # | Resposta e motivo |
|---|---|
| M1 | **Aceito, com outra forma no estado.** O campo vira `canceled`, só para a soltura que o usuário não fez. No estado, em vez de uma pergunta de sim ou não, uma contagem: no mesmo passo pode haver uma soltura real e outra cancelada. **Recusei** criar um evento "cancelado" separado: quem só trata o `released` ficaria com a tecla presa, que é a pior das duas falhas. |
| M2 | Aceito. O tipo é `gltfx_physical_key`, e `gltfx_key` fica livre para a letra. |
| M3 | Aceito, com os nomes pedidos. Substitui a forma "inteiro" da E4, e mantém a numeração dela. Só muda `back` e `forward` para `side_1` e `side_2`, pelo motivo que o CPO mediu. |
| M4 | Aceito: I1. Os vermelhos, em `INPUT-EVENTS`: as duas janelas com laço, uma só com laço, e nenhuma. |
| M6 | **Aceito no cabeçalho, recusado no exemplo.** A regra e o trecho entram em `input.hpp`. O `walk` não tem física, e passo fixo nele ensinaria duas coisas de uma vez. |
| M7 | Aceito: 10.6, item 3. |
| M8 | Aceito. Some também o evento constante da I12 (A12). |
| M9 | Aceito. Todo evento leva posição e modificadores; a tabela de campos por tipo está no tipo. |
| M10 | **Aceito em parte.** Prometemos não descartar o clique; entregá-lo ou não é do sistema, e há ajuste de usuário para isso. A roda sem foco não é prometida, pelo mesmo motivo. **Depois da W0:** nem com foco, se o mouse não estiver sobre a janela (I13). |
| M11 | Aceito. O campo cru fica, e há a leitura por evento e por estado. |
| M12 | Aceito: `gltfx_physical_key_name`. |
| M13 | Aceito, no comentário do tipo. |
| M14 | Aceito, a tabela 3.1 inteira. Os campos do evento levam os mesmos nomes dos métodos. |
| M15 | Aceito. |
| M16 | Aceito. `unsupported` no Wayland; 0 só para "sem mouse". |
| M17 | Aceito: I14. Em `WIN-INPUT`, ao fim do arraste (`WM_EXITSIZEMOVE`) todas as teclas abaixadas são conferidas com o sistema, e não só Shift e Win. Vermelho com leitor recebido de fora. |
| M18 | Aceito: I17. |
| M19 | Aceito. A conta exata fica nos testes do núcleo. |
| M20 | Aceito: "podem". Por dentro, continua juntando sempre. |
| M21 | **Aceito, com a resposta em 10.7.** O `static_assert` continua no cabeçalho, porque a E5 ratificada o pede, com a frase de que o tamanho pode mudar antes da 1.0. |

**Nomes de tecla (3.2 de lá): aceitos todos.** A regra vira: letra, dígito, seta, F, modificador, numérico, internacional e idioma dizem a família; as demais levam `_key`. Fecha `tab_key`, `print_screen_key` e `keypad_`. **Regra para tecla nova (seção 6 de lá): aceita.** Só ganha nome a que os dois sistemas entregam distinguível; a exceção única é `language_5`. E1 a E8 esperam, como ele propõe; a frase da E8 já entrou.

### 11.2 K1 a K11 do núcleo

| # | Resposta |
|---|---|
| K1 | Aceito, e só no Wayland. Os instantes são descida + espera + k × intervalo. Ritmo trocado com a tecla abaixada: mesma origem, intervalo novo. |
| K2 | Aceito: "último **listado**". Agora é regra interna e de teste (M19). |
| K3 | Aceito: botões sem número se distinguem pelo código nativo abaixo de 1024, num conjunto separado do das teclas. |
| K4 | Aceito: escrito na I6. |
| K5 | Confirmado. |
| K6 | Aceito: a lista fica no teste, com o motivo. |
| K7 | Aceito como está: o núcleo prova a regra, não o sistema. No Windows dá para provar sem teclado nem foco, porque outra janela do próprio teste pode tomar a captura. No Wayland fica como limite declarado. |
| K8 | **Confirmado:** o filtro mora em `input_step`, o único que conhece o passo e o que está abaixado. |
| K9 | Deixa de depender da medida: 11.3, D1. |
| K10, K11 | Confirmados. |

**O que muda no núcleo, além dos nomes:**
- `synthesized` vira `canceled`; `input_step` ganha `canceled_release_count` para tecla e botão, e `release_count` continua contando todas.
- `input_step` guarda a última posição do mouse e a carimba, com os modificadores, em **todo** evento, inclusive nos de tecla e de foco.
- Botão é `gltfx_mouse_button`; `pointer_*` vira `mouse_*` nos fatos e nos testes.
- `mouse_left` com botão abaixado sai depois das solturas. Se a saída é adiada (I9), quem adia é o adaptador; o núcleo não muda.
- Vermelhos novos: `recovered_release_is_not_canceled`, `canceled_release_is_counted_in_both_counts`, `key_event_carries_the_last_mouse_position`, `two_unknown_buttons_are_told_apart_by_native_code`, `changing_the_rate_keeps_the_origin`.
- `focus_lost` com teclado desligado segue o mesmo caminho do foco perdido.

### 11.3 As sondas

**K0: aprovada com cinco correções.**
1. O protocolo **não tem resposta** a `authenticate` ([fake-input.xml](https://invent.kde.org/libraries/plasma-wayland-protocols/-/raw/master/src/protocols/fake-input.xml), nenhum evento declarado). "Aceito ou negado" só se lê pelo efeito: global anunciado, erro de protocolo, evento que chega ou não.
2. O cliente Wayland não sabe onde a janela dele está na tela, e o arquivo não diz em que espaço é o movimento absoluto. O teste certo é a **diferença**: um ponto absoluto, ler a posição na superfície, outro ponto a +10 e +5, e conferir o deslocamento.
3. Imprimir as capacidades do assento antes e depois do injetor. Se o KWin virtual só anunciar teclado depois dele, é o caso "teclado que aparece depois da abertura".
4. O controle "programa sem `.desktop`" só **registra** o que o KWin faz. Quem ele autoriza é regra do KWin num container nosso, não falha de segurança deste projeto: não vai ao líder.
5. A sonda roda no container local. Só o teste que ficar entra no `ci.yml`.

**W0: aprovada, com job próprio.** Sim: um fluxo novo, `.github/workflows/probe-w0.yml`, que existe **só** num ramo temporário e dispara no envio a esse ramo. O `ci.yml` não dispara junto, porque só reage ao `main`, a PR e ao disparo manual (FATO, `835c107e`). Condições:
- a imagem é a do nosso CI, `windows-2025-vs2026`, e não `windows-latest`;
- `permissions: contents: read`, teto de 10 minutos, nenhum segredo, nenhuma ação além das que o `ci.yml` já usa;
- o ramo nunca vira PR; o envio e a remoção dele são do main (GL-11), depois de guardar o log fora do repositório;
- saem o controle de integridade e o `AttachThreadInput` como caminho da biblioteca: na sonda ele pode ficar, no produto não entra.

Entram três medidas baratas: clique na janela sem foco (chega? antes ou depois do foco?), roda com o mouse sobre a janela sem foco, e uma **segunda** descida de `A` depois da troca de foco, que imita a repetição do teclado (INFERÊNCIA) e mostra o bit 30.

#### W0 medida (10/12/2026, execução 48555899693, `windows-2025-vs2026`, log fora do repositório)

| O quê | FATO do log |
|---|---|
| Canal | tecla, clique e roda por `SendInput` chegam à janela. Na W0a o foco saiu de X porque o próprio clique do teste caiu fora dela, e não por falha do canal (INFERÊNCIA pela ordem das linhas) |
| Injeção por código de varredura | Enter e Enter do numérico: mesma tecla virtual 13 e mesmo `0x1C`, separados só pelo bit 24. Shift esquerdo e direito: mesma 16 genérica, separados por `0x2A` e `0x36`. Com o Enter **do numérico** abaixado, o leitor de `VK_RETURN` diz "abaixada": confirma a N4 |
| Injeção por tecla virtual | o código de varredura chega **0** |
| D1 | no `WM_SETFOCUS` de Y, o leitor já diz `A` abaixada; a soltura chega a Y sem descida |
| Segunda descida depois da troca | chega a Y com o bit 30 ligado (uma vez, com descida injetada, não a repetição do teclado) |
| D2 | 20 de 20: o Alt sobe em X antes de X perder o foco, e o leitor diz "solto" no ganho de Y. A **subida** do Tab chega a X, e a descida nunca |
| Clique de ativação | chega a Y, na ordem `WM_MOUSEACTIVATE`, perda em X, ganho em Y, descida, subida. A sonda respondia `MA_ACTIVATE` |
| Roda sem foco | chega à janela sob o mouse, com +120 para longe do usuário, e não à janela em foco |
| Movimento sem foco | chega. Depois da troca de foco vem um `WM_MOUSEMOVE` na mesma posição: o vermelho "movimento sem mudança é ignorado" tem caso real |

**O que isso fixa em `WIN-INPUT`:**
1. **Nos testes, a identidade se injeta por `KEYEVENTF_SCANCODE`**, com `KEYEVENTF_EXTENDEDKEY` nas teclas de bit estendido. Por tecla virtual, só o teste do item 2.
2. **Código de varredura 0 é caso real**, de programas que injetam por tecla virtual e das teclas de mídia ([GLFW](https://raw.githubusercontent.com/glfw/glfw/master/src/win32_window.c)). O adaptador traduz com `MapVirtualKeyW` e `MAPVK_VK_TO_VSC_EX`, que devolve o prefixo `0xE0` ([Microsoft](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-mapvirtualkeyw)); sem o `_EX`, a seta esquerda viraria o 4 do numérico. Bit 24 já ligado na mensagem é mantido. Sem tradução: `unknown`, com `native_code` = `0x200` + tecla virtual, para duas desconhecidas não virarem uma só (I11). **Limite:** Shift, Ctrl e Alt injetados assim saem como os da esquerda. Vermelhos: `a_zero_scan_code_is_translated_from_the_virtual_key`, `an_arrow_with_a_zero_scan_code_is_the_arrow_and_not_the_keypad`, `two_untranslated_keys_are_told_apart`.
3. **Clique de ativação:** o adaptador responde `MA_ACTIVATE` quando o clique é na área da janela, que é o que foi medido; a Microsoft não escreve qual é a resposta padrão. Nas bordas e no título, segue `DefWindowProcW`.
4. **Higiene do teste com entrada real:** esperar o `WM_SETFOCUS` antes de injetar, pôr o mouse dentro da janela antes de clicar, soltar tudo no fim, e rodar em série (`RUN_SERIAL`), porque foco, teclado e mouse são um só no executor. Se o foco não vier, o teste reprova com essa causa escrita; nunca pula calado.

**`WIN-INPUT` fecha sem a máquina virtual do líder.** A pergunta condicional 2 da seção 7 está encerrada.

**D1, tecla já abaixada no ganho de foco: `WIN-INPUT` fecha sem ela, e sem a máquina virtual.** A regra não depende da marca do Windows; a W0 confirmou que o leitor já a vê no ganho de foco. Ao ganhar o foco, o adaptador lê quais teclas estão abaixadas (`GetAsyncKeyState`) e ignora **toda** descida delas, com ou sem o bit 30, até subirem. **Como se lê (N4).** O leitor só aceita tecla virtual, e o Enter e o Enter do numérico dividem uma; então a tecla virtual serve só para **perguntar**, e a identidade vem sempre do código de varredura com o bit estendido:
1. No ganho, anota-se cada tecla virtual abaixada, sem dono. Modificador fica fora da lista: segue a I6, lido pelas constantes que separam esquerdo e direito (`VK_LSHIFT`, `VK_RSHIFT` e as outras quatro, [Microsoft](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getasynckeystate); o Win já tem duas).
2. A primeira descida com aquela tecla virtual dá dono à anotação (varredura e bit da mensagem) e é ignorada.
3. Daí em diante só as descidas **do dono** são ignoradas. A outra tecla com a mesma tecla virtual é entregue.
4. A soltura do dono, ou qualquer soltura se ainda não há dono, apaga a anotação e não é entregue.

Para conferir teclas já entregues (M17), o adaptador guarda a tecla virtual da descida ao lado de cada tecla; nos modificadores usa a constante do lado certo. A cada passo, as que o sistema já diz soltas saem da lista, para uma soltura perdida não calar a tecla. Vermelhos, com leitor recebido de fora: `key_down_before_focus_is_ignored_with_and_without_the_repeat_bit`, `it_works_again_after_release`, `a_lost_release_does_not_mute_the_key` e `the_other_key_with_the_same_virtual_key_is_delivered`. **Limite:** uma tecla apertada no exato instante da troca pode ser ignorada uma vez; e, entre duas com a mesma tecla virtual, a segunda também, se for apertada antes da primeira repetição da que já estava abaixada. Nunca chega uma tecla no lugar da outra (I16).

**D2, Alt+Tab:** medido com a troca rápida, 20 de 20 sem Alt preso. Nessa troca a soltura do Alt é **comum**, e não cancelada, porque chega antes da perda do foco. Com o Alt segurado enquanto o seletor aparece, o foco pode sair primeiro, e aí vale a I5 (soltura cancelada); **não medido**. O consumidor não deve contar com um dos dois. A conferência a cada passo continua, como rede. A subida do Tab sem descida é descartada (`release_without_a_press_is_not_a_change`).

### 11.4 Caps Lock como Shift (líder, 10/12/2026, 08:51, *"O jogo escolhe"*, `INPUT-CAPS-AS-SHIFT`, W11c)

**Entra depois sem quebrar a API.** A tecla `caps_lock_key` já sai na primeira versão. A trava ligada é outra informação, e chega por consulta e por etiqueta novas (10.7). Duas regras fixam isso agora:
- `held_modifier_keys`, `gltfx_held_modifiers_of()` e `held_modifiers()` falam só das teclas seguradas, e **nunca** mudam por causa da opção. Os oito bits já estão ocupados, então a trava nem caberia ali;
- a opção, quando vier, aparece numa consulta própria ("Shift segurado ou travado").

### 11.5 O que sobe ao líder

**Nada que peça resposta.** Duas respostas mudam a **letra** da E4, ratificada em bloco em 24/09, e não o que se entrega: o botão deixa de ser inteiro solto e vira um tipo com a mesma numeração (M3), e o "não sei quantos botões há" vira a recusa `unsupported` (M16). O main registra isso no `DECISOES_AUTONOMAS.md`. O aviso proposto pelo CPO sobre atalhos de letra (Ctrl+Z num teclado francês) vai na entrega, sem pedir resposta.

### 11.6 Não medido nesta rodada

Colisão de nomes com o SDK do Windows; se a janela do Windows prende mesmo a tecla durante o arraste.

**Depois da W0, continuam sem medida:**
- no Windows: teclado físico, com a repetição do próprio aparelho; Alt segurado no Alt+Tab; troca de foco com a janela de **outro programa** (na sonda, X e Y são do mesmo); AltGr; as demais teclas de bit estendido por `SendInput`; botões 4 e 5 e roda horizontal; arraste para fora da janela; a roda com o ajuste do usuário desligado; e o Windows 11, porque o CI é Windows Server 2025;
- no Wayland: tudo o que depende da K0, inclusive clique de ativação e roda sem foco no KWin. Nos outros compositores, nada é exercitado.

| # | Decisão | Alternativa recusada | Reverter |
|---|---|---|---|
| D-ENT-11 | a API final da seção 10, com as respostas de 11.1 e 11.2 | a de cada linha | barato até a entrega 4 |
| D-ENT-12 | tecla já abaixada no Windows é ignorada pelo estado lido no ganho de foco, e não pela marca de repetição | esperar a medida ou a máquina virtual | barato |
| D-ENT-13 | W0 em fluxo próprio, num ramo temporário | o CI inteiro por uma sonda | barato |
| D-ENT-14 | a roda só é prometida com foco **e** mouse sobre a janela | prometer só com foco, que a W0 desmentiu | barato até a entrega 4 |
| D-ENT-15 | código de varredura 0 se traduz por `MAPVK_VK_TO_VSC_EX`; clique na área da janela responde `MA_ACTIVATE` | entregar `unknown`; confiar na resposta padrão | barato |
