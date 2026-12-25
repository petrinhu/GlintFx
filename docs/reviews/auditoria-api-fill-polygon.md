<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->
<!-- Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md -->

# Auditoria de API: R2D-FILL-POLYGON, preenchimento de polígono com triangulação pela biblioteca (P0)

**Natureza:** texto candidato, ainda não publicado. Esta fatia (P0) não toca `include/`, `src/` nem `tests/`. O texto da seção 2 entra no repositório só quando as fatias P1 e P8 publicarem as linhas dele, cada uma com o teste que a prova.
**Ordem:** `.trabalho/w9b/ordem-fill-polygon.md` (caminho relativo à raiz do projeto, fora do repositório). Seções que este documento usa: §2 (decisões D-WP1-0207 a 0223), §3 (P0 e o critério de pronto), §4 (arquivos), §5 (perguntas ao líder).
**Autor:** `tech-lead` (quem escreveu este P0). **Revisor da API:** `software-architect`, que confere na fonte os pontos da seção 6 marcados como pendentes para ele. Autor e revisor são distintos (GL-12).
**Ramo e árvore:** ramo `w9b-fill-polygon`, árvore `.trabalho/w9b/fill/tree`, base `f54eb01f` (`origin/main`). A ordem escreve o caminho como `.trabalho/w9b/fill-polygon/tree` (D-WP1-0222 e §4); o caminho usado é este, pedido na chamada. Registrado na seção 6.
**Camada da revisão (GL-12):** API dedicada, por ser fatia marcada PMU. A revisão N1 pesada vale para o ramo inteiro, depois do P9.
**Molde de forma:** `docs/auditoria-api-png.md`, que está no ramo `onda-wpng1-png` e não em `main`, por isso a forma foi lida daquele arquivo.
**Leitura de cabeçalhos desta árvore:** `include/glintfx/draw2d/renderer_2d.hpp` (`fill_triangles` e `fill_quad`, o comentário de `stroke_line`), `include/glintfx/draw2d/frame_2d_report.hpp` (o enum `gltfx_draw_2d_refusal` até o valor 15 e o fim da struct, na linha 201), `include/glintfx/core/segment.hpp`, `core/quad.hpp`, `core/vec2.hpp` (`gltfx_vec2_world` tem `double x, y`), `core/color.hpp` (`gltfx_rgba` tem quatro `float`).

---

## 1. Veredito

**Pendente do revisor de API.** O autor não aprova a própria API. O que o revisor precisa decidir está em três lugares: a seção 3 (cada decisão do §2 da ordem e onde ela aparece), a seção 5 (R1 a R10) e a seção 6 (divergências com a ordem, dúvidas que a ordem deixou abertas, e os pontos que pediam conferência na fonte).

Nenhuma aprovação deste documento autoriza P1. Pela ordem (§6, passo 0), P1 depende da leitura de alcance da GL-32 (§5.11 da ordem), que é do líder.

---

## 2. Texto candidato do cabeçalho

Todo o código abaixo é texto em inglês, porque é o que o consumidor externo lê (GL-21: o idioma do documento se decide pelo leitor, e o cabeçalho é o documento de referência da API). A explicação em português desta seção está na seção 3 e na seção 5.

Os blocos são extraídos por script para `.trabalho/tmp` e passam por `-fsyntax-only` (seção 7). Não é código de `src/`: é o texto que P1 e P8 vão publicar.

### 2.1 `include/glintfx/core/polygon.hpp` (novo, P1)

```cpp
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <span>

#include <glintfx/core/vec2.hpp>

// core/polygon.hpp - R2D-FILL-POLYGON. The outlines of one polygon in WORLD space: one list of
// points, and the place where each outline ends in that list. A value type, like
// gltfx_segment_world: its layout is the contract (GODS_LAWS.md GL-19, GL-26). It only borrows
// its points. The spans must stay valid for the whole call that reads them, and the library reads
// them only during that call (docs/api-conventions.md R5). Pure data: no drawing, no graphics
// card, no operating system.

namespace glintfx {

// Read by fill_polygon() (renderer_2d.hpp), under the rules of its comment. The struct is
// D-WP1-0211. The convention of the list (closing by itself, end-exclusive contour_ends, the empty
// list meaning one outline) is D-WP1-0212.
//
// `points`: every point of every outline, in order. Each outline closes by itself: its last point
// is joined to its first. Repeating the first point at the end is accepted and changes nothing.
// Repeated points, collinear points and overlapping edges are accepted. The direction of an outline
// (clockwise or counter-clockwise) is free. gltfx_fill_rule says when the direction matters.
//
// `contour_ends`: where each outline ends, as an index into `points`, the end exclusive. The first
// outline is points[0 .. contour_ends[0]), the second is points[contour_ends[0] .. contour_ends[1]),
// and so on. An EMPTY list means ONE outline made of all the points. A list that is not empty must
// not decrease, and its last value must equal points.size(). Two equal values in a row make an
// empty outline: it is accepted and has no effect. An outline of fewer than three points, or of
// zero area, covers no pixel and is not refused.
struct gltfx_polygon_world {
    std::span<const gltfx_vec2_world> points;
    std::span<const std::uint32_t> contour_ends;
};

} // namespace glintfx
```

### 2.2 `include/glintfx/draw2d/fill_rule.hpp` (novo, P1)

```cpp
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

// draw2d/fill_rule.hpp - R2D-FILL-POLYGON (D-WP1-0209). Which points of a polygon count as inside.
// Values are only appended, at the end: no value is ever renumbered or reused (APPEND-ONLY, as in
// frame_2d_report.hpp), so a new rule takes the next number.

namespace glintfx {

enum class gltfx_fill_rule : std::uint8_t {
    // A point is inside when the outlines wind around it a total number of times that is not zero,
    // counting direction: one turn one way counts +1, one turn the other way counts -1. A hole
    // therefore runs in the opposite direction to the outline around it.
    // It is the zero value of the enum. gltfx_fill_rule{} names the rule nonzero (its value is 0; D-WP1-0224).
    nonzero = 0,
    // A point is inside when a ray from it crosses the outlines an odd number of times, whatever
    // their direction. A shape drawn twice over itself is empty, and the direction of an outline
    // does not matter.
    even_odd = 1,
};

} // namespace glintfx
```

### 2.3 `include/glintfx/draw2d/renderer_2d.hpp`: o método novo (P1, com a ligação em P8)

Este bloco entra dentro da classe `renderer_2d`, logo depois de `fill_quad` (linha 227 de `origin/main`), com o `#include` dos dois cabeçalhos novos.

```cpp
    // A filled polygon (D-WP1-0211): the region of `polygon` that `rule` says is inside, painted with one
    // colour. The colour is the same for the whole call; a colour per point is not in this version,
    // and if it comes it is a new method, never a field of this one (D-WP1-0213). The outlines may
    // be concave, may have holes, and may cross each other. A polygon that crosses itself is painted
    // by `rule` as it is, and is never refused (D-WP1-0210).
    //
    // The list of points and its outlines follow D-WP1-0212. Holes and separate regions need no other argument: every outline of `polygon` belongs to the
    // same drawing, and `rule` decides what is a hole (D-WP1-0208). With even_odd the direction of
    // an outline does not matter. With nonzero, a hole runs in the opposite direction to the outline
    // around it.
    //
    // The library moves each point of the polygon to pixel coordinates with the batch transform, rounds
    // it once to single precision, and triangulates those pixel positions. The triangles are then drawn
    // under the same rules as fill_triangles() (D-WP1-0225). How it
    // triangulates is not part of this promise (D-WP1-0207). A function that hands the triangles back
    // to the consumer is not in this version (D-WP1-0219). The edge is not smoothed here; msaa_samples
    // applies as it does to the other shapes (D-WP1-0219).
    //
    // Promise, per call (D-WP1-0217, D-WP1-0225): for the triangles that the library hands to the card, at
    // the single-precision positions it hands over, no two triangles of one call overlap in area, and no
    // vertex of one triangle lies in the middle of an edge of another (no T-junction). The promise does
    // not extend across calls. Every crossing point is rounded to single precision before any decision is
    // taken on it, so the decisions are taken on the positions the card receives. Whether the card paints
    // each pixel once along a shared edge depends on the card, and is not promised: the rounding the card
    // itself does to subpixel positions is outside this promise. A triangle whose area is zero covers no pixel.
    //
    // One call is one piece (D-W8-287). An empty `points` is nothing, not a piece, and is checked
    // first (D-WP1-0218). Otherwise a refused call is refused WHOLE, counted once in the report, and
    // never an exception. The first rule that applies gives the reason (D-WP1-0214):
    //   1. more than 2^32 - 1 points: too_many_vertices. The last value of contour_ends must fit in
    //      32 bits and equal points.size(), so the count stops one short of 2^32;
    //   2. contour_ends not empty and decreasing somewhere, or its last value different from
    //      points.size(): invalid_contour_ends;
    //   3. a NaN in a point or in the colour: not_a_number; then an infinity in any of them: infinite;
    //   4. a rule outside gltfx_fill_rule: unknown_option;
    //   5. a point that the batch transform turns into a pixel coordinate larger in magnitude than
    //      about 1.7e38, where the vertex program would overflow: pixel_position_out_of_range. This
    //      comes before rule 6 (D-WP1-0225);
    //   6. more crossings than the library handles in one call: too_many_crossings. The crossings counted
    //      here are crossings between the input edges of the call, counted on the input positions after the batch transform, in single precision (D-WP1-0225): where two input edges cross, and where
    //      an overlap of two input edges starts or ends inside an edge (each end counts once). A point that
    //      two input edges already share (outlines that touch at a point) does not count. A point made by
    //      rounding to single precision does not count here. A call with more crossings than the library
    //      handles in one call is refused with too_many_crossings; that limit is not part of this promise
    //      (D-WP1-0215, D-WP1-0214, D-WP1-0282).
    // A point outside the surface is not a refusal: its triangles are drawn and cover no pixel of the
    // surface. A piece the library cannot store for lack of memory is counted in
    // pieces_dropped_out_of_memory and is not a refusal. `rule` has no default argument: the zero value
    // of gltfx_fill_rule is the rule nonzero: gltfx_fill_rule{} names it (its value is 0), and the rule is always written
    // in the call (D-WP1-0224).
    GLINTFX_API void fill_polygon(gltfx_polygon_world polygon, gltfx_fill_rule rule,
                                  gltfx_rgba color, gltfx_draw_layer layer = {}) noexcept;
```

**Nota datada (N1, Emenda 23, item 2): a frase do líder.** A frase decidida pelo líder, citada palavra por palavra:

> *"For one call, the triangles the library hands to the card are the same on all supported systems."*

Data da decisão do líder: **07/12/2026, às 06:13**.

A frase saiu do cabeçalho de `renderer_2d.hpp` num commit próprio, porque ainda não há execução empurrada do ramo com a âncora `polygon_triangulation_test` verde nas pernas Linux e `windows` (Emenda 20, §3.6). Voltou ao cabeçalho em **08/12/2026, às 02:32**, depois do verde da rodada **47989833185** (commit `48e5b2dc`, 34 jobs verdes): a âncora `polygon_triangulation_test` passou no Windows (Release, ASan e Debug) e em todas as pernas Linux que a rodam, e `draw2d_shapes_parity_test` conferiu 68 células no contêiner Linux (plain e asan), com 0 reprovadas; no Windows o número não aparece impresso, mas o teste só passa com exatamente 68 (ele exige `g_cells == 68`).

Bloco de provas, igual ao do cabeçalho de `fill_polygon`:

```
Proved by: polygon_call_check_test (rules 0 to 4)
Proved by: polygon_crossings_test (rule 6)
Proved by: polygon_triangulation_test (the promise per call)
Proved by: renderer_2d_impl_test (one piece, refusals, rule 5, memory, borrowed lists)
Proved by: frame_report_tally_test (the counters)
Proved by: polygon_triangulation_test (the anchor of every seed, on every leg of the CI)
Proved by: draw2d_shapes_parity_test (pixels on both systems)
```

**Nota datada (N1, Emenda 23, item 6): o contorno de 1 ou 2 pontos.** A decisão do líder, verbatim: *"Aceitar e escrever (Recomendado)"*. Data da decisão: **07/12/2026, às 11:44**.

Frase escrita no cabeçalho de `renderer_2d.hpp`, em inglês: *"An outline of one or two points encloses no area: it is accepted, adds nothing to the fill, and does not change the other outlines of the call."* O comportamento não muda: o contorno não desenha nada e não conta como recusa.

Bloco de provas, igual ao do cabeçalho de `fill_polygon`, com a linha desta decisão:

```
Proved by: polygon_call_check_test (rules 0 to 4)
Proved by: polygon_crossings_test (rule 6)
Proved by: polygon_triangulation_test (the promise per call)
Proved by: renderer_2d_impl_test (one piece, refusals, rule 5, memory, borrowed lists)
Proved by: frame_report_tally_test (the counters)
Proved by: renderer_2d_impl_test (outlines of one and two points)
```

### 2.4 `include/glintfx/draw2d/frame_2d_report.hpp`: os dois motivos novos (P1)

Acréscimo no fim do enum `gltfx_draw_2d_refusal`, depois de `region_other_atlas = 15` (linha 90 de `origin/main`):

```cpp
    // Appended by R2D-FILL-POLYGON (D-WP1-0214): the outline list of fill_polygon() is malformed.
    // contour_ends decreases somewhere, or its last value is not points.size().
    invalid_contour_ends = 16,
    // Appended by R2D-FILL-POLYGON (D-WP1-0214, D-WP1-0215): the outlines of one fill_polygon() call
    // cross each other more often than the library handles in one call (rule 6 of fill_polygon()).
    too_many_crossings = 17,
```

Acréscimo no fim da struct `gltfx_frame_2d_report`, depois de `pieces_refused_stencil_unavailable` (linha 201):

```cpp
    // Appended by R2D-FILL-POLYGON (D-WP1-0214): one counter per reason, as every reason before them.
    std::uint64_t pieces_refused_invalid_contour_ends = 0;
    std::uint64_t pieces_refused_too_many_crossings = 0;
```

Mudança no comentário de `gltfx_draw_2d_refusal_name()` (texto da lista de motivos): acrescentar `"invalid_contour_ends"` e `"too_many_crossings"` à lista de tokens, depois de `"region_other_atlas"`.

Lista de peças (I-6, Adendo 2 da ordem): `fill_polygon()` entra na lista "WHAT A PIECE IS" de `frame_2d_report.hpp` (linhas 18 a 22 de `origin/main`), junto com as outras chamadas de desenho que contam como peça. Este P0 só registra isso; o arquivo não é tocado aqui.

---

## 3. As decisões do §2 da ordem, uma por uma

Pedido do critério de pronto da ordem (§3, P0): cada decisão do §2 aparece no texto, com o número. A coluna "onde" diz onde. Decisões de processo não são texto público; ficam aqui, com o número, e isto é dito como tal.

| Decisão | Assunto | Onde aparece |
|---|---|---|
| D-WP1-0207 | Algoritmo: varredura com número de voltas | §2.3, "How it triangulates is not part of this promise". O algoritmo em si não é promessa. |
| D-WP1-0208 | Furo e regiões: contornos a mais, decididos pela regra | §2.1 (`contour_ends`); §2.3, "Holes and separate regions" |
| D-WP1-0209 | Regra: as duas, `nonzero` no valor zero do enum | §2.2 (`nonzero = 0`, `even_odd = 1`); divergência DIV-1 na seção 6 sobre o argumento padrão |
| D-WP1-0210 | Auto-interseção: desenhada pela regra, nunca recusada | §2.3, "may cross each other ... never refused" |
| D-WP1-0211 | Forma da chamada: `fill_polygon(polygon, rule, color, layer)` | §2.1 (`gltfx_polygon_world`), §2.3 (assinatura exata, quatro parâmetros) |
| D-WP1-0212 | Convenção da lista: fechamento implícito, fim exclusivo, vazio é um contorno | §2.1 (`points` e `contour_ends`) |
| D-WP1-0213 | Cor única por chamada | §2.3, "The colour is the same for the whole call" |
| D-WP1-0214 | Recusas, na ordem, e dois motivos novos | §2.3, regras 0 a 6 (a regra 0 é a de `points` vazio; a ordem das regras 5 e 6 foi trocada pela D-WP1-0225); §2.4 (valores 16 e 17 e contadores) |
| D-WP1-0215 | Teto de cruzamentos: piso de 65536 sempre aceito | §2.3, regra 6: "at most 65536 such crossings is always accepted", e a faixa intermediária sem número. O teto interno não aparece no texto público. INFERÊNCIA do CTO sobre o número 65536 (seção 6) |
| D-WP1-0216 | Triangulação em coordenada de mundo, em double | **Revogada pela D-WP1-0225.** Não aparece no texto público; a seção 2.3 diz o que vale agora |
| D-WP1-0217 | Promessa: o meio-transparente pinta cada pixel uma vez | §2.3, parágrafo de "translucent colour": a promessa vale para o que a biblioteca entrega à placa, nas posições float que ela entrega; o arredondamento de subpixel da própria placa fica fora |
| D-WP1-0224 | `rule` sem argumento padrão; `nonzero` é o zero do enum | §2.2 (comentário do enum) e §2.3 (fim do comentário, antes da assinatura). Emenda a 0209 e a 0211 |
| D-WP1-0225 | Triangular nas posições float de pixel; regra 5 antes da regra 6 | §2.3, parágrafo de triangulação, parágrafo de promessa, e a ordem das regras 5 e 6. Revoga a 0216 |
| D-WP1-0218 | Uma chamada é uma peça; `points` vazio não é peça | §2.3, "One call is one piece ... checked first" |
| D-WP1-0219 | Sem borda suave; `msaa_samples` vale; sem função pública de triangulação | §2.3, "The edge is not smoothed here ..." e "A function that hands the triangles back ..." |
| D-WP1-0220 | `STROKE-FAN-ATOM` não dispara com esta linha | Processo. Fora do texto público. Registrado no `TODO.md` pelo main, não aqui |
| D-WP1-0221 | Camada N1 pesada; revisor `tech-lead` e revisão de API `software-architect` | Processo. Esta seção e a seção 7 |
| D-WP1-0222 | Ramo `w9b-fill-polygon` de `f54eb01f`, sem mescla antes da ratificação | Processo. Cabeçalho deste documento; caminho da árvore na seção 6 (DIV-5) |
| D-WP1-0223 | A prova em pixel fica em `tests/parity/draw2d_shapes_parity_test.cpp` | Processo (P9). Fora do texto público |

**Por que a seção 2 publica o que publica:** as decisões que mudam o comportamento que o consumidor vê (0208 a 0219) estão no texto. As que são de como a biblioteca trabalha por dentro (0207; a 0216 foi revogada pela 0225) aparecem só como "não é promessa", que é o que um consumidor precisa saber. As de processo (0220 a 0223) não são texto público por natureza.

**Provas previstas.** Cada frase de promessa acima precisa de um `Proved by:` real no commit que a publica (`docs/api-conventions.md`, abertura, D-W8-374). Os nomes abaixo são **propostos**, não existem hoje, e cada um nasce na fatia que o cita:

| Promessa | Prova prevista | Fatia |
|---|---|---|
| Regras 0 a 4 e a ordem entre elas | `polygon_call_check_test` (nome proposto) | P2 |
| Cruzamentos: família com exatamente 65536 cruzamentos próprios aceita; família com cerca de 2^18 recusada com `too_many_crossings`, com as comparações limitadas pelo teto interno; mesmo resultado em toda perna do CI, Linux e `windows` (critério do P4, Adendo 2, I-4b) | `polygon_crossings_test` (nome proposto) | P4 |
| Por chamada, nas posições float entregues: sem sobreposição de área e sem junção em T; mesmo resultado em toda perna do CI, Linux e `windows` (Adendo 2, I-4b) | `polygon_triangulation_test` (nome proposto) | P7 |
| Recusas no caminho de `fill_triangles`, peça única | `renderer_2d_impl_test` (existe), com os casos da P8 | P8 |
| Pixel real, nos dois sistemas | `draw2d_shapes_parity_test` (existe, `tests/parity/`) | P9 |
| Contadores somam o total | `frame_report_tally_test` (existe) | P1 |
| Nomes sem colisão nos cabeçalhos | `header_hygiene_test` (existe) | P1 |
| Escrita dentro do vetor de cortes do par (`push_split` e o laço de `cut_pair`): nunca passa do fim do vetor de tamanho fixo (D-WP1-0299, D-WP1-0305). Prova estática, sem teste de execução: a guarda é inalcançável por entrada válida, e o vermelho do analisador é o par vermelho e verde da guarda | Portão `clang-tidy` com a regra `clang-analyzer-security.ArrayBound`: rc 1 antes da guarda (`.trabalho/logs-p4/preci-final4.log`, linhas 737 e 1128), rc 0 depois dela (commit `9904b288`) | P4 |

---

## 4. Tabela de colisão R6, nome a nome

R6 de `docs/api-conventions.md` pede que cada nome público seja conferido contra dois catálogos antes de congelar: (a) macros de função conhecidas nas cinco plataformas; (b) nomes já usados pela biblioteca padrão.

**Método, rodado nesta fatia.** Para cada nome: (1) `#define` com a grafia exata, procurado em todos os cabeçalhos dos caminhos de busca do compilador (`c++ -E -Wp,-v`, GCC 16.2.1, e Clang 23.1.6); (2) a lista de macros predefinidas, `c++ -dM -E` e `clang++ -dM -E`. **Calibração, rodada antes:** a mesma varredura acha `errno`, `minor` e `stdin` em cabeçalhos do sistema, e `unix` e `linux` nas predefinidas. Sem calibração, zero acerto seria ausência de prova (GL-40).

**Resultado:** nenhum dos dezoito nomes abaixo aparece em nenhuma das duas varreduras. O catálogo (a) do Windows não tem como ser rodado nesta máquina: ele foi conferido **à mão, por leitura** (`min`, `max`, `interface`, `small`, `near`, `far`, `IN`, `OUT`, `CONST`, `VOID`, `TRUE`, `FALSE`, `ERROR`, `DELETE`, `STRICT`). Como a grafia é sensível a caixa, nenhum nome desta tabela casa com eles.

| # | Nome | Espécie | Onde nasce | (a) macro, Linux (varredura) | (b) biblioteca padrão | Portão `check_public_name_collision.py` |
|---|---|---|---|---|---|---|
| N-01 | `gltfx_polygon_world` | tipo (struct) | core/polygon.hpp (2.1) | nenhuma | nenhuma | ainda não roda: o nome não está em `include/` (P1) |
| N-02 | `points` | membro | core/polygon.hpp | nenhuma | nenhuma | idem |
| N-03 | `contour_ends` | membro | core/polygon.hpp | nenhuma | nenhuma | idem |
| N-04 | `gltfx_fill_rule` | tipo (enum class) | draw2d/fill_rule.hpp (2.2) | nenhuma | nenhuma | idem |
| N-05 | `nonzero` | enumerador | fill_rule.hpp | nenhuma | nenhuma | idem |
| N-06 | `even_odd` | enumerador | fill_rule.hpp | nenhuma | nenhuma | idem |
| N-07 | `fill_polygon` | método | renderer_2d.hpp (2.3) | nenhuma | nenhuma | idem |
| N-08 | `polygon` | parâmetro | renderer_2d.hpp | nenhuma | nenhuma (`std::polygon` não existe) | não extraído: parâmetro (limite declarado da R6) |
| N-09 | `rule` | parâmetro | renderer_2d.hpp | nenhuma | nenhuma | idem |
| N-10 | `color` | parâmetro (reuso de `fill_quad`) | renderer_2d.hpp | nenhuma | nenhuma | idem |
| N-11 | `layer` | parâmetro (reuso de `fill_quad`) | renderer_2d.hpp | nenhuma | nenhuma | idem |
| N-12 | `invalid_contour_ends` | enumerador (valor 16) | frame_2d_report.hpp (2.4) | nenhuma | nenhuma | idem |
| N-13 | `too_many_crossings` | enumerador (valor 17) | frame_2d_report.hpp | nenhuma | nenhuma | idem |
| N-14 | `pieces_refused_invalid_contour_ends` | membro de `gltfx_frame_2d_report` | frame_2d_report.hpp | nenhuma | nenhuma | idem |
| N-15 | `pieces_refused_too_many_crossings` | membro de `gltfx_frame_2d_report` | frame_2d_report.hpp | nenhuma | nenhuma | idem |
| N-16 | `<glintfx/core/polygon.hpp>` | caminho de `#include` | novo | não é `#define` | sem colisão: o caminho começa em `glintfx/` | n/a |
| N-17 | `<glintfx/draw2d/fill_rule.hpp>` | caminho de `#include` | novo | não é `#define` | sem colisão | n/a |
| N-18 | `too_many_vertices`, `not_a_number`, `infinite`, `unknown_option`, `pixel_position_out_of_range`, `gltfx_draw_2d_refusal_name` | reuso, já publicados | fora desta fatia | já conferidos em fatias anteriores | idem | não são nomes novos |

**Notas da tabela, para o leitor que não estava na sessão:**
- O nome `error`, `error_code`, `error_condition`, `result` e `expected` (catálogo (b) da R6) não aparece em nenhuma linha. A tabela não usa nenhum deles.
- `failure` não é usado: a ordem não o pede, e não entra aqui.
- O que o portão `check_public_name_collision.py` **não** cobre, pela própria doc dele: nomes de parâmetro. Por isso N-08 a N-11 ficam marcados como limite declarado, e a conferência deles é a leitura desta tabela e a busca de macro acima.
- O portão não roda agora. Ele roda no P1, quando os nomes entram em `include/`. Dizer que a colisão foi "medida pelo portão" antes disso seria afirmar o que ainda não foi feito.

---

## 5. R1 a R10 de `docs/api-conventions.md`, uma a uma

Para cada regra: se o texto da seção 2 a cumpre, com a linha, ou por que ela não se aplica. Onde a regra aplica e a leitura é de julgamento, marco como **pergunta ao revisor**.

- **R1 (retorno único `gltfx_rslt<T>`): não se aplica, pergunta ao revisor.** `fill_polygon` devolve `void`, como `fill_triangles` e `fill_quad`. A decisão de recusar por relatório, e não por erro, é do líder (`frame_2d_report.hpp`, linhas 9 a 12, de 19/09/2026); D-W8-287 trata de peça, não de recusa. Uma recusa, aqui, não é erro da chamada: o quadro segue sem a peça, e o motivo vai ao relatório (`renderer_2d.hpp`, comentário de `fill_triangles`, e D-W8-287). Se o revisor entender que recusa é erro, a forma muda para `gltfx_rslt<void>` e a convenção de todo o desenhador muda com ela. **Pergunta ao revisor:** confirmar que a recusa por relatório segue o precedente e não é "função que pode falhar".
- **R2 (`[[nodiscard]]` estrutural): não se aplica.** Não há envelope de retorno. `fill_polygon` não devolve valor.
- **R3 (`noexcept` medido; falha interna degrada): cumprida, com prova a nascer.** `fill_polygon` é `noexcept`. A triangulação usa armazenamento de tamanho próprio (`pod_buffer`, que a ordem cita como existente, sem `std::vector`), e a falta de memória degrada para `pieces_dropped_out_of_memory`, o mesmo caminho de `fill_triangles` (degrau 2 da R3). A prova é o portão `noexcept_alloc_test` (`tests/tools/check_noexcept_alloc.py`), que roda em todo build, e o caso de falta de memória em P8. Nenhum `new` ou `std::vector` pode ficar em função `noexcept` sem `try` efetivo (família B da R3).
- **R4 (campo ou código desconhecido nunca é comportamento indefinido): cumprida.** Regra fora do enum: `unknown_option` (regra 4). Motivo fora do enum no relatório: o token `"unknown"` (`gltfx_draw_2d_refusal_name`). `gltfx_polygon_world` não tem campo opcional: a lista vazia de `contour_ends` tem sentido definido (um contorno), e isso está escrito no cabeçalho.
- **R5 (alocação e liberação do mesmo lado): cumprida.** `gltfx_polygon_world` é value type trivial de dois `std::span` (sem dono, sem alocação, sem liberação). `fill_polygon` não devolve contêiner. O texto diz que os spans só são lidos durante a chamada. A prova de lado é a mesma das outras chamadas que recebem vistas: nenhum `std::vector` cruza a fronteira.
- **R6 (nome sem colisão): cumprida no Linux, por varredura; perna Windows por leitura.** Seção 4.
- **R7 (vocabulário, nunca frase): cumprida.** `invalid_contour_ends`, `too_many_crossings` e os dois contadores novos são identificadores sem espaço. Nenhum texto de mensagem da biblioteca é lido por consumidor: o consumidor lê os tokens.
- **R8 (callback de ponteiro e contexto): não se aplica.** Nenhum callback.
- **R9 (evento de log é identificador mais campos): não se aplica.** Nenhum evento novo.
- **R10 (callbacks entregues à biblioteca): não se aplica.**

**Regras do CONTRACT.md que a ordem cita (§6.2):** no máximo 40 linhas por função, no máximo 4 parâmetros, no máximo 3 níveis. `fill_polygon` tem 4 parâmetros (o limite). O corpo ainda não existe, e a conferência de linhas é da revisão de P1 a P8. O `CONTRACT.md` §6.1 (nomes em português e `m_` nos membros) é **substituído** pela GL-21: identificador em inglês, `snake_case`, sem `m_`. Por isso o texto acima segue a GL-21, não o §6.1.

**GL-19 (camadas):** `core/polygon.hpp` fica no núcleo puro (dados de geometria, como `segment.hpp`); `draw2d/fill_rule.hpp` fica no desenhador, que é o único assunto que usa a regra. Nenhum include de sistema operacional entra nos dois cabeçalhos novos.

**GL-22 (nenhuma exceção cruza a API pública):** `fill_polygon` é `noexcept`, e a recusa é relatório, não exceção.

**GL-26 (os três contratos de versão):** os dois valores novos e os dois contadores são acréscimo no fim, permitido antes da 1.0 pelo mesmo precedente da `stale_region` e da `stencil_unavailable` (D-WP1-0214). Depois de publicado, nenhum valor é renumerado: o custo é permanente.

---

## 6. Divergências com a ordem, dúvidas em aberto e pontos para o revisor

Esta seção é para o revisor e para o CTO. Tudo que o adendo 1 da ordem decidiu (D-WP1-0224 e D-WP1-0225) está aqui com o status atualizado. O que não foi decidido continua marcado como pendente.

### 6.1 Divergências da ordem e seu estado

**DIV-1: o padrão da regra. Resolvida pela D-WP1-0224 (CTO, adendo 1, sobe ao líder).** `rule` não tem argumento padrão, como a seção 2.3 escreve. Em C++ o argumento padrão só pode vir no fim da lista, e na assinatura da D-WP1-0211 dar padrão a `rule` obrigaria a dar padrão à cor, ou reordenar os parâmetros, o que foge da forma de `stroke_line`. "Padrão `nonzero`" da D-WP1-0209 passa a significar o valor zero do enum: `gltfx_fill_rule{}` é `nonzero`. Alternativa rejeitada pelo CTO: `(polygon, color, rule = nonzero, layer = {})`. **Pendência para o líder (§5.13 da ordem):** confirmar. Reverter é barato antes da mescla.

**DIV-2: a prova de 65537 cruzamentos no P4. Resolvida pelo adendo 1 (sem número novo, é a D-WP1-0215 aplicada).** A promessa continua sendo só o piso de 65536. O teto interno passa a ser constante do código, e não aparece no texto público. O critério do P4 foi trocado (ver a tabela de provas previstas, seção 3): família com exatamente 65536 cruzamentos aceita; família com cerca de 2^18 recusada com `too_many_crossings`; mesmo resultado nas duas plataformas Linux da matriz do preci. O texto da seção 2.3 diz, na regra 6, que entre o piso e o teto interno a chamada pode ser aceita ou recusada, . A frase sobre o mesmo resultado em todos os sistemas saiu do cabeçalho: o revisor (I-4b) notou que o P4 prova só as duas pernas Linux. O Adendo 2 decidiu que a perna `windows` entra no critério do P4 e do P7, e que a frase volta ao cabeçalho só no P8, com `Proved by:` no mesmo bloco.

**DIV-3: o limite de pontos. Confirmada pelo adendo 1, sem mudança.** `contour_ends` é `uint32_t` e seu último valor tem de ser igual a `points.size()`. A razão está no cabeçalho.

**DIV-4: decisões de processo fora do texto público. Aceita pelo adendo 1.** 0220 a 0223 ficam como exceção declarada, na seção 3.

**DIV-5: caminho da árvore. Aceita pelo adendo 1.** A árvore real é `.trabalho/w9b/fill/tree`, e vale no lugar de `fill-polygon/tree` no §4 e na D-WP1-0222.

**DIV-6: nomes dos contadores. Aceita pelo adendo 1.** `pieces_refused_invalid_contour_ends` e `pieces_refused_too_many_crossings`, pelo padrão da casa.

**DIV-7: o limite de 65536 é inferência do CTO. Continua pendente de ratificação do líder** (§5.9 da ordem). Marcado como INFERÊNCIA (GL-27). **Leitura aplicada ao texto (I-3):** a D-WP1-0215 e o adendo 1 pedem que o piso conte cruzamentos entre arestas de entrada; o ponto de arredondamento conta só para o teto interno, que não é público. O texto segue essa leitura, e o CTO a confirma.

### 6.2 Pontos que o revisor precisa conferir na fonte

**PONTO-1: o padrão da regra no Canvas e no Skia (D-WP1-0209).** Pendente para o revisor. O autor **não** afirmou nenhum dos dois padrões. O que a ordem registra de fonte aberta é o do SVG, que o MDN diz ser `nonzero`, e o do Cairo, pelo resumo de busca (não aberto).

**PONTO-2: a promessa de bordas (D-WP1-0217). Substituída pela D-WP1-0225 (adendo 1).** O buraco que o autor encontrou era este: o argumento cobria só os dois pontos compartilhados por duas arestas. Um terceiro ponto, não compartilhado, de um triângulo fino podia cruzar a aresta vizinha ao ser arredondado para float, e aí os triângulos se sobrepõem. O conserto do CTO muda o que é triangulado: a triangulação roda nas posições float de pixel, e cada ponto de cruzamento é arredondado antes de entrar em qualquer decisão. Assim, o que a varredura decide é exatamente o que vai para a placa. A promessa agora vale para "o que a biblioteca entrega à placa, nas posições float que ela entrega". O arredondamento de subpixel feito pela própria placa fica fora da promessa. **Pergunta ao revisor:** confirmar que o texto da seção 2.3 escreve exatamente essa condição, e que a regra 5 (fora da faixa) vem antes da regra 6 (teto), como o adendo manda. Alternativas rejeitadas pelo CTO: prometer só acima de uma área mínima (limiar arbitrário, o furo continuaria abaixo dele) e retirar a promessa (queixa Q9).

**PONTO-3: a regra R1 para a recusa (seção 5).** Pendente: o revisor confirma que a recusa por relatório segue o precedente de `fill_triangles`.

**PONTO-4: o valor de `gltfx_polygon_world` no núcleo.** Pendente: o revisor confere se o argumento de congelamento vale para um **value type** do núcleo (GL-19).

### 6.3 Pendências do autor, que fecham antes de P1

- Registrar em `TODO.md` e `DECISOES_AUTONOMAS.md` pelo main, no ramo da onda (D-WP1-0222). Nada disso é feito por este ramo.
- A ordem §5.11 (leitura de alcance da GL-32) é do líder. P1 não começa antes dela (§6, passo 0).
- **Mudança de P3 e P7 pelo adendo 1:** a triangulação passa a receber coordenadas float de pixel, não mais mundo em double. A assinatura pública não muda. O oráculo de P7 segue em inteiros pequenos, que são floats exatos.

- **Rodada 1 da revisão de API, resolvida pelo Adendo 2 da ordem:** (I-3) a unidade do piso é contada nas posições de entrada depois da transformação do lote, já em float, como está no cabeçalho. (I-4b) a perna `windows` entra no critério do P4 e do P7; a frase sobre o mesmo resultado fica fora do cabeçalho até o P8, com `Proved by:`. (I-5) os três commits do P0 viram um só, sobre `f54eb01f`, com o corpo completo em pt-br e em inglês (`git reset --soft`, sem `--hard`, sem push). (I-6) `fill_polygon()` entra na lista "WHAT A PIECE IS" de `frame_2d_report.hpp`, registrado na seção 2.4.

---

### 6.4 R_max medido: o recuo da regra 6 (D-WP1-0282, tiro único)

**Decisão:** D-WP1-0282, condição de aceite da D-WP1-0253. A medição rodou **uma vez**, depois de a varredura por ondas estar verde (D-WP1-0280, com o contador do custo completo) e com as famílias da D-WP1-0281 fixadas antes da primeira rodada. Os guardas G1 a G6 passaram em toda chamada, então a medição vale. Três condições falharam, e a regra 0282 (a) manda o recuo: a regra 6 deixa de prometer o piso de 65536 e passa a dizer a frase da 0253.

**Como ler a tabela.** O R de uma chamada recusada é contado com o teto interno de 2^17 no lugar de `created_points` (D-WP1-0280, item 2). Ele serve para o custo e para a comparação, mas não é uma medida do arredondamento: a chamada não terminou. A família H1 v1 e a H2 v1 são **controle** (D-WP1-0281): o R delas tem de ser exatamente zero, e é.

| Família | Magnitudes | Sementes | n | Entrada (força bruta) | Criados | R (pior) | Ondas (pior) | Aceita | Custo / limite (pior) |
|---|---|---|---|---|---|---|---|---|---|
| H1 v1 (controle) | 2^24, 2^30, 2^36, 2^40 | 1 | 512 | 24832 | 24832 | 0 | 2 | sim | 8918713 / 24330240 |
| H2 v1 (controle) | 2^24, 2^30, 2^36, 2^40 | 1 | 256 | 32640 | 32640 | 0 | 2 | sim | 257654 / 33685504 |
| H3 v1 | 2^24, 2^30, 2^36, 2^40 | 1 a 4 | 256 | 16218 a 16570 | 131072 (teto) | 114854 (por teto) | 3 (limite) | não | 9369139 / 151289856 |
| H1 v2 | 2^24, 2^40 | 1 | 512 | 65536 | 65536 | 0 | 2 | sim | 22804873 / 71860224 |
| H2 v2 | 2^24, 2^40 | 1 | 256 | 32640 | 131072 (teto) | 98432 (por teto) | 3 (limite) | não | 5791614 / 151289856 |

**Guardas (todos verdes):**
- G1: a contagem da primeira onda é igual à força bruta em toda chamada.
- G2: R = 0 exato em H1 v1 e H2 v1.
- G3: as duas magnitudes de H1 v2 e de H2 v2 dão as mesmas contagens (entrada, criados, R, ondas e custo).
- G4 (calibração, por cálculo independente da varredura): incidências quentes máximas 4 em H1 v2 (exige 1) e 130 em H2 v2 (exige 64).
- G5: o custo ficou dentro de 64 (n + c) ceil(log2(n + c + 2)) em toda chamada. A pior razão foi a da H1 v2, com 0,32 do limite. A terceira onda foi usada nas famílias H3 v1 e H2 v2, sem estourar o 64, então o teto de três ondas não caiu para duas.
- G6: a falha interna de ordem nunca apareceu.

**Condições da D-WP1-0282:**
1. Toda chamada aceita: **falhou** (H3 v1 e H2 v2 recusadas com `too_many_crossings`).
2. Entrada no piso de 65536 em toda chamada: valeu.
3. R_max no máximo 16384 em cada família: **falhou** (H3 v1 deu 114854 e H2 v2 deu 98432).
4. R_max maior que zero em H1 v2, H2 v2 e H3 v1: **falhou** em H1 v2 (R = 0 exato, o arredondamento não criou ponto).
5. Mesmo resultado em toda perna do CI, Linux e `windows`: **não medida aqui**, é do CI do ramo.

**Veredito:** o recuo entra, pela condição 0282 (a). O piso de 65536 sai da regra 6. A frase é a da D-WP1-0253, sem mudança de palavra, e as famílias e os parâmetros não mudaram depois de rodar.

**Observações de conduta, para a auditoria:**
- A H3 v1 teve uma correção antes da primeira medição completa: a ordem de avaliação dos argumentos de uma chamada com duas chamadas ao gerador é indeterminada em C++, e a família podia sair diferente entre GCC e MSVC. A ordem agora é explícita (y0, y1, x0, x1). Os parâmetros do gerador não mudaram.
- A H3 v1 e a H2 v2 saturam o teto de criados, então o R delas diz que o teto foi atingido, não qual é o número real de pontos criados. O veredito não depende disso, porque a condição 1 já reprova.

## 7. Verificação deste documento

- **Texto da seção 2 compilado só de sintaxe:** os blocos C++ foram extraídos deste arquivo para `.trabalho/tmp` e passaram por `-fsyntax-only -std=c++23 -Wall -Wextra -Werror -pedantic`, no GCC 16.2.1 e no Clang 23.1.6, com os cabeçalhos da árvore no caminho de busca. O `export.hpp` que a biblioteca gera no build foi substituído por um arquivo de uma linha que define `GLINTFX_API` vazio. A compilação prova a sintaxe e a forma das declarações, não a ligação.
- **Contagem dos números de decisão:** a seção 3 lista as dezenove decisões (D-WP1-0207 a 0225), uma por linha. Conferido por `grep -o 'D-WP1-02[0-9][0-9]' | sort -u | wc -l`.
- **Este documento não tem código de `src/`, `include/` nem `tests/`.** Está no commit do adendo 1, com stage por caminho.
- **Portões de documento:** rodados pelo `tools/preci.sh --changed --since f54eb01f` depois do commit. A saída vai no relatório com o código de saída lido de arquivo.
