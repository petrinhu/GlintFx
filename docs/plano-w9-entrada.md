# Plano da entrega de teclado e mouse (onda W9)

Autor: Caetano (CTO). Data: 10/12/2026. Base lida: `origin/main` em `835c107e` (por `git show` e `git grep`, nunca pelo checkout da raiz).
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

**Fonte perdida, declarada:** o plano parcial `entrada-teclado-ponteiro.md` (decisões D1 a D10), que o `docs/plano-w7d.md` diz continuar valendo, não existe mais. Procurei pelo nome em `.trabalho/` (até 4 níveis), nas pastas `/var/tmp/glintfx*`, na pasta do usuário sem sair da partição dela, e nos nomes de arquivo de toda a história do git (`git log --all --name-only`). Uso só o que o `plano-w7d.md` reproduz dele e refiz a pesquisa do resto. Não cito D1 a D10.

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
- **Windows no GitHub:** há relatos de que o executor hospedado tem área de trabalho interativa ([Dolphin](https://dolphinsoft.pl/ci/github-actions/), [win-uia#3](https://github.com/JelleBuning/win-uia/issues/3)), e nenhuma fonte oficial confirma que `SendInput` chega à janela. **NÃO SEI**; a sonda mede.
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

| # | Promessa |
|---|---|
| I1 | **Passo.** Um `gltfx_loop::step()` fecha um passo. Sem laço aberto sobre a janela, cada `gltfx_display::pump_events()` fecha um. Com laço aberto, o bombeio manual só acumula, e o próximo `step()` fecha. O retrato vale o passo inteiro. **Limite declarado:** sem laço, quem bombeia duas vezes por quadro precisa ler a entrada depois de cada bombeio, senão perde as contagens do primeiro. |
| I2 | **Ordem e número.** `sequence` cresce de um em um por janela, sem duplicar e sem reordenar (GL-35). O único salto possível é o anunciado pela I10. `run()` entrega todos os eventos do passo antes do `on_frame`. |
| I3 | **Um funil.** O estado e as contagens são calculados dos mesmos eventos que `event(i)` e `on_event` mostram. |
| I4 | **Toque curto.** Descer e subir dentro de um passo dá contagem 1 e 1, mesmo com `key_is_down` falso. |
| I5 | **Perda de foco.** Toda tecla e todo botão abaixados recebem uma soltura com `synthesized = true`, antes do `focus_lost`. A soltura real que chegar depois é ignorada. |
| I6 | **Ganho de foco.** Tecla que já estava abaixada não conta até ser solta e apertada de novo. Vale também para Shift e Ctrl. |
| I7 | **Repetição.** No máximo uma por tecla por passo, no ritmo configurado no sistema, só para a última tecla apertada e nunca para modificador. Não altera contagem. O ritmo não é prometido em número. |
| I8 | **Movimento.** Movimentos seguidos, sem outro evento no meio, viram um com a última posição, **antes de receber número**, logo sem deixar salto. Cada sistema entrega movimentos numa cadência própria (INFERÊNCIA); juntar sempre torna os dois iguais. Quem desenha traço à mão livre perde pontos intermediários: limite declarado. |
| I9 | **Arraste.** Com botão abaixado, a posição continua chegando fora da janela, e pode ser negativa. |
| I10 | **Nenhuma borda se perde por fila cheia.** A fila começa com 256 lugares por janela, reservados na abertura, e cresce quando preciso, pedindo memória sem lançar exceção. Só se o sistema **negar** memória um evento deixa de ser listado. Nesse caso o estado e as contagens do passo continuam certos, porque são somados na chegada; cada evento não listado consome o seu número; e o passo termina com um `events_lost`, também numerado. O salto em `sequence` é exatamente o que faltou. |
| I11 | **Desconhecida.** Tecla sem uso HID chega como `unknown` com `native_code`. Nunca é descartada. |
| I12 | **Sem teclado ou sem mouse.** A janela abre do mesmo jeito. Consulta de valor desconhecido devolve falso ou zero, e `event()` fora da faixa devolve um evento `unknown` (R4 das convenções). |

### 4.4 Portas de mão única

1. O valor numérico de `gltfx_key` ser o uso HID, e os nomes das teclas.
2. Os valores de `gltfx_input_event_kind` (lista que só cresce).
3. Os campos, a ordem e o **tamanho** de `gltfx_input_event`, congelados por `static_assert` como já é o `gltfx_frame_tick` (E5, ratificada). **Como cresce (D-ENT-02):** informação nova entra por etiqueta nova em `kind` ou por função de consulta nova, nunca por campo novo. O evento pode ser copiado e guardado; a referência de `event(i)` vale até o passo seguinte.
4. A numeração dos botões.
5. `gltfx_window::input()` e os nomes de `gltfx_input`.
6. O comportamento de I1 a I12.

Antes da 1.0 ainda se pode romper (GL-26), mas com custo para quem já escreveu código. Por isso a revisão de API dedicada acontece **antes** da implementação da entrega 4.

---

## 5. Fatias

### 5.1 Ordem e paralelismo

```
           trilho Linux (agente L)       trilho Windows (agente W)       núcleo e API
Tempo 0    (espera)                      (espera)                        trilhos de teste (agente N)
Tempo 1    sonda do injetor (K0)         sonda do SendInput (W0)         INPUT-SEQUENCE-CORE (N) -> PR 1
                                                                         + revisão de API, só texto
Tempo 2    WL-KEYBOARD                   WIN-INPUT, metade teclado       -> PR 2
Tempo 3    WL-POINTER                    WIN-INPUT, metade mouse         -> PR 3
Tempo 4    INPUT-EVENTS, um agente só                                    -> PR 4, marca nova
```

- **Tempo 0:** o agente N cria as pastas `tests/input/*` com os `CMakeLists.txt` vazios e o registro único em `tests/CMakeLists.txt`. É pouco, e só depois disso as sondas começam; cada uma nasce no ramo do PR 2, já sobre os trilhos. W0 é um teste comum do CTest, que o job Windows já roda: **não toca `ci.yml`**. Só K0 toca.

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
| `TODO.md`, `CHANGELOG.md` | só `INPUT-EVENTS`, ou o agente de registro do main |

Todas as fatias: TDD com a saída vermelha real no relatório (GL-20); funções de até 40 linhas, 4 parâmetros e 3 níveis (GL-17); nada de `#if` de sistema dentro de função (GL-19); teste de janela ou entrada só em container com o KWin aninhado, nunca `/dev/uinput` (GL-09). O critério de pronto comum (GL-12) vale em todas: funciona, os portões passam, sem risco de segurança. Abaixo está só o que cada uma acrescenta.

### 5.2 `INPUT-SEQUENCE-CORE` (N1 **pesada**)

**Entrega:** toda a regra das promessas I2 a I11, pura, sem sistema operacional, compilada e testada igual em todos os alvos. Nada público.

**Arquivos (novos, em `src/platform/input/`):**
- `physical_key.hpp`: uso HID interno.
- `evdev_key_usage.{hpp,cpp}` e `scan_code_key_usage.{hpp,cpp}`: as duas tabelas, dado puro. **As duas compilam e são testadas nos dois sistemas.** Fontes de fato: `linux/input-event-codes.h` e a tabela da Microsoft (seção 2.1); escritas por nós, nunca copiadas do SDL ou do kernel.
- `pointer_button_number.{hpp,cpp}`: código do Linux para número. Esquerdo 1, meio 2, direito 3, lateral 4, extra 5, os demais de `0x110` a `0x11F` em 6 a 16, e `0x100` a `0x10F` em 17 a 32.
- `input_fact.hpp`: o que um adaptador informa (tecla, botão, posição, roda, foco), sem nada do sistema.
- `held_inputs.{hpp,cpp}`: o que está abaixado.
- `input_event_sequence.{hpp,cpp}`: numera, filtra e guarda (fila que cresce, I10).
- `key_repeat_schedule.{hpp,cpp}`: quando a repetição vence, com relógio recebido de fora.
- `input_step.{hpp,cpp}`: fecha o passo e calcula estado e contagens.
- `input_target_table.{hpp,cpp}`: qual janela recebe, por identificador opaco da superfície.
- Registro em `src/platform/input/CMakeLists.txt`, `tests/CMakeLists.txt` e `tests/input/**`.

**Vermelhos (um arquivo de teste por átomo):**
- sequência: série contígua; descida duplicada ignorada; subida sem descida ignorada; ordem preservada entre teclado e ponteiro;
- foco: três teclas e um botão abaixados geram quatro solturas sintetizadas antes do `focus_lost`; a soltura real tardia não gera evento; tecla abaixada no ganho de foco não conta até nova descida;
- passo: toque curto dá 1 e 1; `WD` juntos dão os dois abaixados; duas confirmações rápidas dão contagem 2, nunca 3 (o caso do Gus Dragon, GL-35);
- repetição: depois de 5 segundos parado sai uma, não uma rajada; modificador não repete; soltar a última tecla para; taxa zero desliga;
- movimento: juntado entre bordas, nunca através de uma borda;
- fila: 10 mil bordas num passo saem todas, em ordem; com memória negada, estado e contagens certos, salto igual ao que faltou e um `events_lost` no fim; uso normal não pede memória (contador de alocação já existente na casa);
- tabelas: ida de cada uso HID pelos dois códigos chega ao mesmo uso, com piso de contagem (GL-40); as exceções nomeadas (barra invertida e cerquilha dividem um código no Windows).

**Pronto quando:** os testes acima rodam verdes em todas as pernas Linux e Windows, e a tabela de pares é a mesma nos dois sentidos.
**Por que pesada:** é onde a promessa pública da GL-35 é cumprida; um erro aqui vira contrato errado nos dois sistemas.

### 5.3 `WL-KEYBOARD` (N1 leve)

**Primeiro passo, K0 (N3), sonda do injetor:** programa de teste `tests/container/input_injector.cpp`, que fala `fake_input` com as chamadas descritas por nós. Pergunta: o KWin da imagem aceita tecla, botão, movimento e eixo, e eles chegam a uma janela nossa?
- **Plano B, se o KWin recusar:** arquivo `.desktop` dentro da imagem de teste, que é a via documentada de autorização.
- **Plano C:** o relé de protocolo da casa (`tests/container/wire_relay/`) passa a inserir eventos de teclado e ponteiro entre o compositor e o programa. Hoje ele só insere erro. Prova o nosso lado inteiro, e não prova o compositor: o relatório chama de seam, nunca de ponta a ponta.

**Arquivos:**
- `src/platform/wayland/seat_adapter.{hpp,cpp}`: liga o assento na versão **8** (D-ENT-03) e avisa quando a capacidade muda.
- `src/platform/wayland/keyboard_adapter.{hpp,cpp}`: recebe os eventos e entrega `input_fact`.
- `src/platform/wayland/seat_input.{hpp,cpp}`: abre e fecha os aparelhos conforme a capacidade.
- `src/platform/wayland/CMakeLists.txt`, `tests/input/wayland/**`, `tests/container/keyboard_test.cpp`, Containerfile, `ci.yml`.

**Por que a versão 8 e não a mais nova:** a 8 traz a roda de alta resolução e existe desde o Wayland 1.21, que é o do Rocky 9 ([espelho](https://mirror.seas.harvard.edu/rocky/9/devel/i686/os/Packages/w)). **Medido contra os alvos:** o mais antigo da lista de doze Linux do projeto (`docs/plano-ci-split-per-os.md` §3.1) é o Rocky 9, com 1.21; Ubuntu 24.04, Mint 22 e Zorin 18 partem do [1.22](https://packages.ubuntu.com/km/source/noble/wayland), Pop!_OS tem 1.23, e os que o CI roda hoje têm 1.24 e 1.26 (`tools/ci/wave-manifest/`). O [Ubuntu 22.04](https://packages.ubuntu.com/jammy/libwayland-dev), com 1.20, não é alvo. Um portão de compilação barra cabeçalho sem a versão 8, com mensagem que diz a versão mínima, e `PACKAGING.md` passa a declará-la. Compositor que só ofereça versão menor continua servido em tempo de execução: usa-se a menor das duas. A 9 (sentido físico da roda), a 10 (repetição pelo compositor) e a 11 (salto do ponteiro) pedem tratadores que cabeçalhos antigos não têm, e evento sem tratador derruba o processo.

**Detalhes obrigatórios:** o descritor do mapa de teclas é fechado assim que chega, mesmo sem ser lido; o código da tecla é o do kernel, sem somar 8; `leave` com superfície nula é válido; `modifiers` é recebido e ignorado nesta onda; o ritmo da repetição pode mudar em uso.

**Vermelhos:** tratadores chamados à mão (molde do `seat_adapter_listener_test`): `enter` com teclas na lista não gera descida; `leave` gera solturas; descritor fechado; taxa trocada em uso. No container: tecla injetada chega com o uso certo; duas ao mesmo tempo; tirar o foco com tecla abaixada solta; teclado que aparece depois da abertura funciona.

**Pronto quando:** `keyboard_test` verde nas duas pernas do container (normal e sanitizador) **e** a metade de teclado do `WIN-INPUT` verde.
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
**Pronto quando:** `pointer_test` verde nas duas pernas e a metade de mouse do `WIN-INPUT` verde.

### 5.5 `WIN-INPUT` (N1 leve, duas metades)

**Primeiro passo, W0 (N3):** teste que imprime, no executor do GitHub, se a janela consegue o primeiro plano e se uma tecla e um movimento por `SendInput` chegam. **Só mede e imprime.** Se chegar, vira prova; se não, vira ausência declarada.

**Arquivos:**
- `src/platform/win32/display_adapter.cpp`: `hCursor` com a seta do sistema, e a lista de mensagens encaminhadas.
- `src/platform/win32/window_message_route.{hpp,cpp}`: o encaminhamento novo e o argumento de segurança refeito. Deixa de ser só argumento: mensagem de teclado postada à janela interna de mensagens não pode alcançar o adaptador de janela, e um teste prova.
- `src/platform/win32/key_message.{hpp,cpp}` e `pointer_message.{hpp,cpp}`: tradução pura de mensagem para `input_fact`.
- `src/platform/win32/missed_key_release.{hpp,cpp}`: confere Shift e Win a cada passo, com o leitor de estado recebido de fora.
- `src/platform/win32/pointer_capture.{hpp,cpp}`, `window_adapter.hpp`, `CMakeLists.txt`, `tests/input/win32/**`.

**Metade teclado, vermelhos:** código de varredura e bit estendido viram o uso certo (Ctrl direito, Enter numérico, setas); repetição do sistema não vira descida; tecla já abaixada antes do foco é ignorada; `WM_KILLFOCUS` solta tudo; AltGr não gera Ctrl esquerdo; os dois Shift; Win+V; PrintScreen gera descida e subida; código zero; Alt sozinho não abre menu, e Alt+F4 continua chegando ao sistema.
**Metade mouse, vermelhos:** coordenada negativa com sinal; pixel e lógica pela escala da janela; botões 4 e 5; captura no primeiro botão e soltura no último; captura perdida solta os botões; movimento sem mudança de posição ignorado; roda nos dois eixos, com a posição convertida da tela para a janela; saída do ponteiro.

Armadilha do teste: mensagem postada à mão não deve alterar o estado de teclado que o Windows guarda (INFERÊNCIA; a [página de `GetKeyState`](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getkeystate) só diz que ele muda conforme a thread lê mensagens de tecla). Sem o leitor recebido de fora, `missed_key_release` soltaria na hora o Shift do próprio teste.
Armadilha do registro: cinco testes existentes compilam `display_adapter.cpp` sozinho; arquivo novo na rota precisa entrar neles.

**Por que não entrada crua:** a Microsoft desaconselha em biblioteca. O Windows entrega **cinco** botões pelo caminho normal ([WM_XBUTTONDOWN](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-xbuttondown)); é o máximo que o sistema registra, e o cabeçalho diz.

**Quantos botões há (`pointer_button_count`):** esta fatia é a dona. No Windows, a resposta é medida por `GetSystemMetrics(SM_CMOUSEBUTTONS)` (*"The number of buttons on a mouse, or zero if no mouse is installed"*, [Microsoft](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsystemmetrics)), relida quando um aparelho é ligado ou desligado. Vermelho: com leitor falso, 0, 3 e 5 chegam ao consumidor. No Wayland o protocolo não diz, e a resposta é sempre 0, "não sei" (E4): **ausência declarada**, com teste em `WL-POINTER`. O zero do Windows quer dizer "sem mouse"; o cabeçalho avisa que zero nunca prova que há mouse nem que não há. O limite dele não vale para o evento: botão de número maior que a contagem, se chegar, é entregue.

**O que o CI do Windows prova:**

| Prova | Situação |
|---|---|
| Tabelas e traduções puras | provado |
| Mensagem postada à nossa janela real, pela bomba real, até o passo fechado | provado **do nosso lado** (seam): não passa pelo teclado nem pelo foco do sistema, e o relatório não a chama de ponta a ponta |
| Tecla e mouse por `SendInput`, com foco de verdade | só se a sonda W0 confirmar |
| Teclado físico, AltGr num leiaute europeu, alternância real por Alt+Tab | **ausência declarada** até o laboratório Windows voltar (`WIN-LAB-LOST`; pergunta condicional 2) |

### 5.6 `INPUT-EVENTS` (N1 **pesada**, PMU)

**Antes do código:** revisão de API dedicada sobre a seção 4 (cabeçalhos, nomes contra as macros dos sistemas pela R6, I1 a I12). Pode correr durante os tempos 1 a 3. Nada público entra antes do parecer.

**Parte A, ligação interna.** Compõe conexão, casca e assento em `src/platform/wayland/display_backend.{hpp,cpp}`, o que fecha `WL-DISPLAY-BACKEND-SEAT` e apaga as duas ausências em `tests/parity_absences.txt`. Liga o núcleo à janela (`window_impl`, `window_facade.cpp`, `display_impl.hpp`, `display_facade.cpp`) e o fechamento do passo ao laço (`loop_engine.hpp`, `loop_ports.hpp`, `loop_facade.cpp`). Atualiza todas as linhas do Containerfile que usam a fachada.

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

A W11a não depende de nada público daqui para começar: `MAP-MODEL` e `MAP-COLLIDE-GRID` são núcleo puro. Só o exemplo "anda e para na parede" precisa das duas. Os itens restantes da W9 (`WL-SCALE`, `WIN-SCALE`, `WL-RELAY-FAULTS`, `CI-WIN-VSGEN`, `WIN-LAB-*`) não bloqueiam esta entrega.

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

1. **Se o KWin do container recusar a entrada falsa e os planos B e C não bastarem.** Pergunta: trocar a imagem de teste no meio da onda para ter o injetor? Efeito: sem isso, a prova do Linux mostra que a biblioteca entende os avisos do sistema, mas não que uma tecla apertada de verdade chega até ela. **Recomendado:** não trocar, declarar a lacuna e resolver na troca de onda (GL-04). O `docs/plano-w7d.md` §10.4 prometia declarar a ele o pacote de entrada falsa: pelo plano atual o pacote **não é necessário**, e é isso que se declara.
2. **Se `SendInput` não chegar à janela no GitHub.** Pergunta: autorizar agora a recriação da máquina Windows local (`WIN-LAB-LOST`)? Ele já decidiu recriá-la depois da W8, em subpasta de `~/opt/`; falta a autorização de baixar e instalar (L-51). Efeito: sem ela, ninguém viu uma tecla de verdade mover o personagem no Windows antes da publicação. **Recomendado:** sim, antes de fechar `INPUT-EVENTS`.

A biblioteca de cursor do Wayland não entra, então a fronteira da GL-07 não é tocada.

**Aviso, sem pedir resposta:** nesta entrega o ponteiro aparece como a seta do sistema. Escolher outro desenho, que o líder já decidiu que o consumidor poderá fazer, vem na linha `POINTER-CURSOR-CHOICE`.

---

## 8. Riscos e limites

| Risco | Efeito | Resposta |
|---|---|---|
| O KWin da imagem recusa a entrada falsa | sem prova de ponta a ponta no Linux | K0 vem primeiro; planos B e C |
| `SendInput` não chega no executor do GitHub | foco e teclado reais sem prova no Windows | mensagem postada prova o nosso lado; o resto é declarado |
| Containerfile com lista de fontes à mão | a construção da imagem quebra tarde | a fachada só é ligada na parte A da última entrega, por um agente; o portão de ligação local roda antes do envio |
| Teclado virtual ou remoto com mapa arbitrário | tecla física errada no Wayland | limite declarado no cabeçalho; resolve-se com o parser, na W11c |
| Compositor sem `cursor-shape` | seta simples em vez da do tema | declarado; `POINTER-CURSOR-CHOICE` |
| Só o KWin é exercitado | GNOME e outros sem prova | declarado, como já é para a janela |
| Distros futuras no CI trazem KWin 5.27 (Ubuntu 24.04, Rocky 9) e 6.3 (Debian 13), segundo `docs/plano-ci-split-per-os.md` | a autorização do injetor pode diferir em cada uma | cada imagem nova repete a sonda K0 antes de contar como prova |
| Regra I6 surpreende quem entra na janela segurando Shift | precisa soltar e apertar de novo | escolhida por ser a única igual nos dois sistemas; está no cabeçalho |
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

### O que eu não medi

Se o KWin aceita o injetor no container; se `SendInput` chega no CI; a versão de Wayland dentro das imagens de distro que ainda não estão no CI (as daqui vêm do índice de pacotes na web); se algum nome proposto colide com macro (o portão responde na entrega 4).
