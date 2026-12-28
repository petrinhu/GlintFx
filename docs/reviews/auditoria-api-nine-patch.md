<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->
<!-- Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md -->

# Auditoria de API: R2D-NINEPATCH, a moldura de nove pedaços (N0)

**Natureza:** texto candidato, ainda não publicado. Esta fatia (N0) não toca `include/`, `src/` nem `tests/`. O texto da seção 2 entra no repositório pelas fatias N1 (o cabeçalho novo), N5 (o método) e N7 (o atlas). Cada linha `Proved by:` entra só quando o teste que ela cita já existe (seção 7).
**Plano:** `.trabalho/w9b/plano-abertura-w9b.md` (caminho relativo à raiz do projeto, fora do repositório). Partes usadas: §4.1 e §4.2 (a pesquisa e as dez dores), §5 (as perguntas Q3 a Q6) e §6 (o fatiamento N0 a N8 e a regra de reusar os motivos de recusa que já existem).
**Decisões do líder que este texto cumpre** (registro em `.trabalho/wpng1/decisoes-lider-0904b.md`, texto exato):
- Q3, 06/12 08:38: *"Só a chamada de desenho (Recomendado)"*;
- Q4, 06/12 08:40: *"Vocabulário do CSS (Recomendado)"*;
- Q5, 06/12 08:40: *"Encolher proporcional (Recomendado)"*;
- Q6, com Q7 e Q8, 06/12 08:40: *"As três como propostas (Recomendado)"*;
- as quatro perguntas deste texto (seção 10.3), 06/12 11:18, registradas na linha 120 do mesmo arquivo: Q-N1a *"rounded (Recomendado)"*, Q-N1b *"Não, como o CSS"*, Q-N3 *"Recusar acima de 65536 (Recomendado)"* e Q-N5 *"Segurar a borda (Recomendado)"*;
- a forma da leitura A, 06/12 11:40, registrada na linha 125 do mesmo arquivo: *"Formato só da moldura (Recomendado)"*. O vértice comum continua com 36 bytes, e a moldura ganha formato de 52 bytes, buffer e programa próprios. A emenda do CTO que fixa a forma está no plano, logo depois da tabela do §6.1 (linha 232, 11:41).

**Autor:** `tech-lead`. **Revisor da API:** `software-architect`, em até duas rodadas. Autor e revisor são agentes distintos (GL-12).
**Ramo e árvore:** ramo `w9b-ninepatch`, árvore `.trabalho/w9b/ninepatch`, base `b0bdb762` (`main`). **Data:** 06/12/2026.
**Revisão N7-0 (o texto do atlas):** ramo `w9b-ninepatch-n7`, árvore `.trabalho/w9b/ninepatch-n7`, base `880364d7` (`origin/main`, com a moldura e a prosa do relatório já mescladas), 09/12/2026, autor `tech-lead`. A ordem é a do CTO, `.trabalho/w9b/ordem-ninepatch-n6-n7.md`, §0 e §3.1 (fora do repositório). **Toda citação `arquivo:linha` escrita pela N7-0 é do `880364d7`.** As citações das rodadas do N0 continuam com os números da base `b0bdb762`.
**O que foi lido nesta árvore:**
- em `include/glintfx/`: `draw2d/renderer_2d.hpp` (`draw_texture`, `draw_atlas_image`, `fill_triangles`, `begin_batch`), `draw2d/texture_region.hpp`, `draw2d/texture_2d_desc.hpp` (filtros e níveis reduzidos), `draw2d/frame_2d_report.hpp` (motivos 0 a 15), `draw2d/texture_atlas.hpp`, `core/atlas_allocator.hpp` (o recibo), `draw2d/stroke.hpp` (o precedente de `rounded`) e `gfss/keyword.hpp`;
- em `src/draw2d/`: `embedded_program.cpp` (o vértice e o programa de fragmento) e `texture_sampling.hpp`;
- em `docs/`: `api-conventions.md`, `gfss-property-registry-v1.md` e `auditoria-api-shapes.md`.

---

## 1. Veredito

**N7-0, 09/12/2026: o texto do atlas volta à revisão de API.** O veredito abaixo é o do N0, e continua valendo para as seções 2.1 e 2.2, que a N7-0 não toca. A N7-0 mudou cinco coisas, e o revisor de API (`software-architect`, em até duas rodadas, GL-12) confere estas:
- a seção 2.3, refeita contra o irmão que está no `main`, `draw_atlas_quad()`, e que deixou de ser provisória;
- a seção 2.4, reescrita sobre o que a parte 1 da ordem de 08/12 já pôs no `main`: a N7 só acrescenta o nome da chamada nova em quatro lugares do relatório do quadro, dois deles achados pela varredura;
- a seção 2.5, nova: a varredura dos lugares que citam os irmãos, com a decisão de cada um;
- a seção 6: a ordem das recusas na moldura do atlas, o par de motivos que nenhuma chamada consegue juntar e a conta de memória corrigida;
- a seção 7: as duas linhas `Proved by:` novas (P-24 e P-25) e a nota datada sobre o nome do teste de paridade.

Os pontos para o revisor estão em PR-8 a PR-10 (seção 10.2), e as divergências novas em DIV-10 a DIV-12 (seção 10.1).

**Rodada 2 do revisor de API: aprovada** (`.trabalho/w9b/revisao-api-ninepatch-r2.md`, fora do repositório). A única ressalva de redação dela está fechada nesta versão: o comentário de `gltfx_nine_patch` promete só os pixels de `draw_texture()`, e a comparação dos campos comuns do vértice saiu do cabeçalho e ficou no oráculo da N5 (seção 7). A condição da DIV-3 segue antes da N1. **A rodada 1 tinha reprovado**, e o resto desta seção conta como. O autor não aprova a própria API. O revisor confere três lugares: a seção 2 (o texto), a seção 9 (R1 a R11) e a seção 10 (divergências entre o plano e o código, e os pontos marcados para ele).

O veredito da rodada 1 está em `.trabalho/w9b/revisao-api-ninepatch-r1.md`, fora do repositório. Ele reprovou por três itens e uma condição:
- duas promessas de layout sem `Proved by:` (item 1);
- a R1 dita como "não se aplica" e citada pela linha errada (item 6);
- a conta de memória feita com o vértice de hoje, e não com o da leitura escolhida (item 8);
- o custo da leitura A ausente do critério da N5 no plano (DIV-6).

Esta versão traz:
- as duas linhas `Proved by:` (seções 2.1 e 2.3, e a forma de entrar na seção 7);
- a R1 com a exceção de desenho na linha certa (seção 9);
- a conta refeita (seção 6);
- as duas ressalvas de redação: o comentário de `too_many_vertices` com os dois gatilhos (seção 2.4) e a R7 (seção 9);
- as condições da DIV-3, da DIV-6 e da DIV-8, registradas na seção 10.1;
- a grafia americana em todo o texto do cabeçalho, que era o resquício apontado no item 5;
- a forma da leitura A que o líder decidiu às 11:40, depois da rodada 1: a moldura tem formato de vértice, buffer e programa próprios. Isso muda a prova da moldura no padrão com `fill_center` (seção 2.1), fecha a promessa de lote (seção 2.2 e PR-5), tira a condicional da conta (seção 6) e fecha a DIV-6.

O item do `TODO.md` (DIV-3) fica com o main.

Quatro escolhas deste texto não cabiam ao autor nem ao revisor e foram ao líder pelo main (GL-10): o nome `rounded` no lugar de `round`, se o centro vem desenhado por padrão, o teto de ladrilhos por chamada e a leitura do "meio texel de recuo". O líder decidiu as quatro em 06/12, às 11:18 (seção 10.3). Em três, ficou a opção recomendada. Na do centro, ficou a outra: **o centro não vem desenhado por padrão**, como no CSS, e `fill_center` nasce `false`. A seção 2 já traz as quatro respostas.

---

## 2. Texto candidato do cabeçalho

O código abaixo é texto em inglês, porque é o que o consumidor externo lê (GL-21: o documento se decide pelo leitor, e o cabeçalho é a referência da API).

**Cada regra mora num lugar só, o comentário do cabeçalho.** As seções em português citam a regra pelo título do parágrafo (em maiúsculas, como `SAMPLING AT THE CUTS`) e não a reescrevem. Assim, uma fatia que copie o cabeçalho não carrega três redações que divergem com o tempo.

O texto está na forma final, depois da N7, com todas as linhas `Proved by:`. A seção 7 diz em que fatia entra cada uma. Onde um bloco cita `draw2d_nine_patch_parity_test`, a linha que entra no cabeçalho cita `draw2d_texture_parity_test`: o teste de paridade da N6 cresceu no arquivo que já existia (nota datada no fim da seção 7). Os blocos `cpp` são extraídos deste arquivo por script, compilados só de sintaxe e conferidos pelo `clang-format` do projeto (seção 11).

### 2.1 `include/glintfx/draw2d/nine_patch.hpp` (novo, N1)

```cpp
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include <glintfx/core/color.hpp>
#include <glintfx/draw2d/texture_region.hpp>

// draw2d/nine_patch.hpp - R2D-NINEPATCH (docs/auditoria-api-nine-patch.md). A frame drawn from
// one region of a texture: four corners kept whole, and four edges and a middle that stretch or
// repeat to fill a rectangle of any size, the way dialog boxes, inventory panels and speech
// bubbles are drawn. The words are those of CSS border-image (CSS Backgrounds and Borders Level
// 3, section 5), so a reader who knows CSS knows this header. draw_nine_patch()
// (renderer_2d.hpp) draws it.
//
// THE NINE PARTS. Four cuts (`slices`, in texels) split the source region into nine parts: four
// corners, four edges and the middle. Four widths (`border_widths`, in world units) split the
// destination rectangle the same way, into nine boxes. Each corner fills its box. The top and
// bottom edges are as tall as their rows and the left and right edges as wide as their columns.
// Along their length, the top and bottom edges follow repeat_horizontal, the left and right
// edges follow repeat_vertical, and the middle follows both (gltfx_nine_patch_repeat, below).
// The middle is drawn only when fill_center is set (gltfx_nine_patch, below). The widths choose
// how large the corners are drawn: a corner 6 texels wide, in a column 12 units wide, is drawn
// at twice its size.
// Proved by: nine_patch_geometry_test (the nine parts of a region whose four cuts all differ:
// the box and the source of each, against values decided in the test, nine counted).
// Proved by: draw2d_nine_patch_parity_test (on a real context, each part of a texture of nine
// colors read back in its box with fill_center set, nine counted; without it, the middle box
// keeps what was drawn under it).
//
// THE LENGTH OF A TILE. Along its length, an edge repeats a tile: the edge itself, scaled by the
// factor its thickness got, the width of its row or column divided by its cut. A top edge 16
// texels long and 4 thick, in a row 8 units tall, has tiles 32 units long. The middle takes its
// horizontal factor from the top edge, or from the bottom edge when the top one has none (its
// cut or its width is zero), or 1 world unit per texel when neither has one; and its vertical
// factor from the left edge, then the right edge, then 1 world unit per texel.
// Proved by: nine_patch_tiles_test (the tile of each edge and of the middle, with each step of
// the middle's fallback taken in turn).
//
// WHEN THE CUTS OR THE WIDTHS DO NOT FIT. A cut larger than the region counts as the region's
// size on its axis. When the left and right cuts together reach the region's width, the top and
// bottom edges and the middle draw nothing; when the top and bottom cuts reach its height, the
// left and right edges and the middle draw nothing. When the widths do not fit the rectangle,
// all four are multiplied by one factor, f = min(rect width / (left + right), rect height /
// (top + bottom)), whenever f is less than 1; a pair of widths that adds up to zero sets no
// limit. The frame shrinks with its shape kept, and no two boxes overlap. A part whose source or
// whose box has no width or no height draws nothing, so zero top and bottom cuts and widths make
// a frame of three parts: a left cap, a right cap and, with fill_center set, the middle between
// them.
// Proved by: nine_patch_geometry_test (a cut past the region; cuts that meet, on each axis;
// widths reduced by f on each axis and on both; the frame of three parts, lying and standing).
// Proved by: draw2d_nine_patch_parity_test (a rectangle smaller than its corners, and a frame of
// three parts).
//
// NO CRACK BETWEEN PARTS. The edges between neighboring parts, and between neighboring tiles
// of a part, are computed once and shared, so no crack and no overlap opens between them at any
// position, size or transform. The gaps of `space` are the only room left between tiles.
// Proved by: nine_patch_geometry_test (neighboring edges equal bit for bit, at a position and
// a size of fractions of a unit).
// Proved by: draw2d_nine_patch_parity_test (no pixel left unpainted between parts or tiles, at
// a position of a fraction of a pixel).
//
// THE BATCH TRANSFORM moves the finished frame. The parts are laid out in world units first; the
// transform of the batch (begin_batch(), renderer_2d.hpp) then moves, turns or scales every
// vertex, the corners included, as it does for fill_rect().
// Proved by: renderer_2d_impl_test (each vertex of a frame under a turning transform is the
// transform of its world position).
//
// MIRRORING (`region.mirror`). The frame is drawn as it would be without the mirror, then
// reflected inside the rectangle. The cuts and the widths keep describing the region as it is
// stored: with flip_left_right, the left cut and the left width end up on the right.
// Proved by: renderer_2d_impl_test (for each mirror, the vertices of the frame without it,
// reflected).
// Proved by: draw2d_nine_patch_parity_test (each mirror, read back part by part).
//
// SAMPLING AT THE CUTS. Along an axis whose mode is `repeat`, `rounded` or `space`, the parts
// that follow that mode (the top and bottom edges and the middle for repeat_horizontal, the left
// and right edges and the middle for repeat_vertical) read every tile as if the part were a
// texture of its own with held edges: along that axis, each sample stays at least half a texel
// inside the part (at its middle, when the part is less than one texel long). A tile never
// blends its end texels with anything outside its part, neither the corner beside it nor the
// tile next to it. Everywhere else (the corners, the edges across their thickness, and every
// part along a `stretch` axis), the frame reads the source as one image: near a cut, a sample
// may read the texels on the other side, as draw_texture() would if the region were never cut,
// so a stretched edge flows into its corner. At the outer edges of the region, the frame reads
// what draw_texture() reads at the edges of its region. All of this holds at the full-size level
// of the texture, the one read when the frame is drawn at its size or larger, or smaller without
// reduced levels (texture_2d_desc.hpp). Drawn smaller with reduced levels, a reduced texel can
// already mix the two sides of a cut, and a faint line can show there.
// Proved by: renderer_2d_impl_test (the limits each tile sends to the card: its part, less half
// a texel at each end, along a tiled axis, and the whole texture along a stretch axis).
// Proved by: draw2d_nine_patch_parity_test (with the linear filter, a tiled edge between corners
// of another color shows none of it, and a stretched edge blends into its corner; with the
// nearest filter at twice the size, each texel of a tile covers two pixels).
//
// A VALUE OUTSIDE AN ENUMERATION (a consumer's static_cast) refuses the whole call, counted as
// `unknown_option` in the frame report (draw_nine_patch(), renderer_2d.hpp). It never falls
// back to a default silently.
// Proved by: nine_patch_check_test (the mirror and each repeat mode, one past their last value).

namespace glintfx {

// How a part fills its box along one axis (CSS border-image-repeat). Append-only: a value is
// never renumbered and never reused.
// Proved by: nine_patch_tiles_test (each mode on each axis, with no room left over, with part of
// a tile left over and in a box shorter than one tile, against the rules of CSS Backgrounds 3,
// section 5.6, quoted in the test).
enum class gltfx_nine_patch_repeat : std::uint8_t {
    // One tile, scaled to the length of the box.
    stretch = 0,
    // Tiles at their own length, one of them centered in the box; the tiles at the two ends are
    // cut short where the box ends, never squeezed.
    repeat = 1,
    // Tiles scaled so that a whole number of them fill the box: the length of the box divided by
    // the length of a tile, rounded to the nearest whole number (a half rounds up) and never less
    // than 1, gives the number of tiles. CSS calls this mode `round`; that name is a macro of the
    // C library (<tgmath.h>), so here it is `rounded`. It does not round any corner.
    rounded = 2,
    // As many whole tiles as fit, at their own length; what is left over is shared equally by
    // the gaps before, between and after them, which stay empty. A box shorter than one tile
    // stays empty.
    space = 3,
};

// The four cuts, in texels, each one a distance inward from its own edge of the source region
// (CSS border-image-slice, in the order CSS writes them). A cut may fall between two texels.
struct gltfx_nine_patch_slices {
    double top = 0.0;
    double right = 0.0;
    double bottom = 0.0;
    double left = 0.0;
};

// The four widths of the frame in the destination rectangle, in world units, each one a distance
// inward from its own edge (CSS border-image-width, in the same order).
struct gltfx_nine_patch_border_widths {
    double top = 0.0;
    double right = 0.0;
    double bottom = 0.0;
    double left = 0.0;
};

// How the region is cut and laid out. Left at its defaults (no cut, no width, both modes
// stretch, no middle), a frame is drawn and covers no pixel: with no cut and no width, the
// middle is the whole frame, and it is not drawn. With fill_center set and the rest left at its
// defaults, a frame paints the pixels draw_texture() paints with the same texture, region,
// tint, rectangle and layer, for a region that has a width and a height, at the full-size level
// of the texture (SAMPLING AT THE CUTS).
// Proved by: renderer_2d_impl_test (a frame left at its defaults, counted once as drawn and
// sending nothing; with fill_center set, checked over a fake GL against draw_texture()).
// Proved by: draw2d_nine_patch_parity_test (a frame left at its defaults painting no pixel; with
// fill_center set, the pixels of draw_texture()).
struct gltfx_nine_patch {
    gltfx_nine_patch_slices slices{};
    gltfx_nine_patch_border_widths border_widths{};
    gltfx_nine_patch_repeat repeat_horizontal = gltfx_nine_patch_repeat::stretch;
    gltfx_nine_patch_repeat repeat_vertical = gltfx_nine_patch_repeat::stretch;
    // Whether the middle is drawn (the `fill` keyword of CSS border-image-slice). Not drawn by
    // default, as in CSS, where only `fill` draws it.
    bool fill_center = false;
};

// What draw_nine_patch() (renderer_2d.hpp) paints with, grouped (D-W8-354): the region of the
// texture with its mirror, the frame, and the tint, which multiplies the frame as
// texture_region.hpp says. The tint you do not choose is opaque white (D-W8-464).
// A trivially copyable value of 128 bytes.
// Proved by: nine_patch_layout_test (the size, the offset of each member, trivial copy and
// standard layout).
struct gltfx_nine_patch_paint {
    gltfx_texture_region region{};
    gltfx_nine_patch patch{};
    gltfx_rgba tint{1.0F, 1.0F, 1.0F, 1.0F};
};

} // namespace glintfx
```

### 2.2 `include/glintfx/draw2d/renderer_2d.hpp`: o método (N5)

Duas mudanças no arquivo. A inclusão `#include <glintfx/draw2d/nine_patch.hpp>` entra em ordem alfabética, entre `image_resolver.hpp` e `renderer_2d_desc.hpp`. O cabeçalho inclui o tipo, em vez de só declará-lo adiante como faz com o atlas, porque `nine_patch.hpp` é leve e não forma ciclo. O método entra logo depois de `draw_atlas_image()`, na família dos desenhos texturizados.

```cpp
    // Draws the frame `paint.patch`, cut from the region `paint.region` of `texture`, into the
    // axis-aligned rectangle `rect` (world space, like fill_rect), multiplied by `paint.tint` as
    // texture_region.hpp says; nine_patch.hpp says how the frame is cut, sized, tiled, mirrored
    // and sampled. The whole frame is ONE piece, whatever the number of its parts and tiles.
    // Refused as one piece, counted in the report, never an exception, for the first of these
    // reasons, in this order:
    //   - not_a_number, then infinite: a value of the rectangle, of the source region, of the
    //     tint, of a cut or of a width that is not a finite number;
    //   - negative_size: the rectangle or the source region with a negative width or height, or
    //     a negative cut or width;
    //   - unknown_option: the mirror or a repeat mode is a value outside its enumeration;
    //   - texture_not_open: the texture is released or was never opened;
    //   - texture_other_renderer: the texture belongs to another renderer;
    //   - region_out_of_range: the source rectangle is outside the texture;
    //   - too_many_vertices: the frame would need more than 65536 tiles, each corner, each
    //     stretched part and each repetition of a tiled part counting as one;
    //   - pixel_position_out_of_range: the batch transform takes a corner of the rectangle
    //     outside the range the drawing program can scale, as for fill_rect.
    // A refused frame draws nothing, not even the parts that alone would have been valid. A
    // frame that is drawn is counted in the report as a piece of draw_texture() is, and is
    // painted in the same order as every other piece (layer, then submission). Frames of one
    // texture painted one after the other, with nothing between them, share the draw call and
    // the texture switch of the first of them. A frame never shares a draw call with a piece
    // that is not a frame, not even one of the same texture.
    // D-W8-354: texture, paint and rect with the layer; four parameters at most.
    // Proved by: nine_patch_check_test (each reason in this order, each pair of neighbors
    // crossed; 65536 tiles drawn and 65537 refused).
    // Proved by: renderer_2d_impl_test (over a fake GL: a frame is one piece, counted once,
    // drawn or refused; a refused frame sends nothing; the layer; two frames of one texture in
    // one draw call with one switch; a draw_texture() piece, a frame and another draw_texture()
    // piece, all of one texture, in three draw calls in that order).
    // Proved by: draw2d_nine_patch_parity_test (on a real context, in both values of
    // srgb_framebuffer: the four modes on each axis, the tint, a refused frame painting
    // nothing, and a frame between two draw_texture() pieces that overlap it, each overlap
    // showing the piece painted last).
    GLINTFX_API void draw_nine_patch(const gltfx_texture_2d &texture, gltfx_nine_patch_paint paint,
                                     gltfx_rect_world rect, gltfx_draw_layer layer = {}) noexcept;
```

### 2.3 O atlas (N7)

**Refeito na N7-0, 09/12/2026, e não é mais provisório.** O N0 deixou este texto provisório porque a conferência do recibo ainda ia ser isolada na A1 (plano §6.1). A A1 entrou: a leitura do recibo é um átomo puro, `refusal_of_atlas_reading()` (`src/draw2d/texture_reader_check.hpp:27-31`), que todas as chamadas do atlas dividem e que `tests/atlas_receipt_check_test.cpp` prova. O texto abaixo segue o irmão que está no `main`, `draw_atlas_quad()` (`include/glintfx/draw2d/renderer_2d.hpp:764-803`). Em relação à versão provisória, mudam cinco coisas, e nenhuma delas mexe na ordem dos motivos:
1. cada motivo do atlas e do recibo ganha uma linha, com a frase curta que `draw_atlas_quad()` usa, no lugar da linha que juntava os quatro;
2. `too_many_vertices` e `pixel_position_out_of_range` também ganham uma linha cada;
3. uma frase diz, com todas as letras, que a moldura lê só a própria imagem e nunca a vizinha (PR-9);
4. entram o parágrafo da moldura aceita antes de `release_slot()` (NOT A BARRIER) e a regra de lote. A regra é a de `draw_nine_patch()` (`renderer_2d.hpp:660-663`), e não a de `draw_atlas_quad()` (`:787-789`), que divide a chamada de desenho com a peça texturizada anterior do mesmo atlas: a moldura só divide a chamada de desenho com outra moldura;
5. o método passa de uma linha `Proved by:` para três, como `draw_atlas_quad()`, e o parêntese do `renderer_2d_impl_test` nomeia os dois pares de vizinhos que esse teste não cruza (seção 6). Com a do tipo, são as quatro da seção 7 (P-22 a P-25), e os parênteses saem do critério da N7b (G1 a G10 da ordem), e não do molde.

O que o texto **não** muda: os quatro parâmetros, o layout de 120 bytes do tipo, a lista e a ordem dos motivos (seção 6) e o teto de 65536 ladrilhos.

**Em `include/glintfx/draw2d/texture_atlas.hpp`**, a inclusão `#include <glintfx/draw2d/nine_patch.hpp>`, em ordem alfabética, antes de `texture_2d.hpp` (`:11`), e o tipo, logo depois de `gltfx_atlas_paint` (`:172-176`). O tipo é o do N0, sem mudança:

```cpp
// What draw_atlas_nine_patch() (renderer_2d.hpp) paints with, grouped (D-W8-354): the receipt
// and its mirror, the frame (nine_patch.hpp) and the tint. The cuts are in texels of the image
// of the receipt, inward from its edges, wherever in the atlas its cell is. The tint you do not
// choose is opaque white (D-W8-464).
// A trivially copyable value of 120 bytes.
// Proved by: texture_atlas_facade_test (the size, the offset of each member, trivial copy and
// standard layout).
struct gltfx_atlas_nine_patch_paint {
    gltfx_atlas_slot slot{};
    gltfx_texture_mirror mirror = gltfx_texture_mirror::none;
    gltfx_nine_patch patch{};
    gltfx_rgba tint{1.0F, 1.0F, 1.0F, 1.0F};
};
```

Mais três comentários do mesmo arquivo, que a varredura da seção 2.5 decidiu (lugares 4, 5 e 7). O texto abaixo é o de depois da N7, com as linhas medidas em até 100 colunas (seção 11). **Esses três lugares estão fora dos arquivos que a ordem dá à N7b** (§3.3 da ordem: em `texture_atlas.hpp`, só a inclusão e o tipo), e a seção 2.5 diz o que isso pede ao main.

O parágrafo de abertura, `:21-23`, que passa a quatro linhas (a primeira não muda):

```text
// region_of() says where the image is in texture(), for the other textured calls of renderer_2d.hpp
// (a part of the image, triangles), draw_atlas_quad() draws it into a free quadrilateral,
// draw_atlas_nine_patch() draws it as a frame of nine parts (nine_patch.hpp), and
// fill_atlas_triangles() draws triangles whose texels are in the image, for example
```

A conferência do recibo, `:58-60` (as chamadas de triângulos entram pelo PR-8):

```text
// a drawing call reads whatever is there then. A receipt is checked: draw_atlas_image(),
// draw_atlas_quad(), draw_atlas_nine_patch() and the atlas triangle calls refuse one that stopped
// being current, and count it in the frame report (renderer_2d.hpp).
```

O comentário do `friend`, `:218-219` (idem, PR-8):

```text
    // draw_atlas_image(), draw_atlas_quad(), draw_atlas_nine_patch() and the atlas triangle calls
    // read a receipt in the interior, as draw_texture() reads a texture.
```

**Em `include/glintfx/draw2d/renderer_2d.hpp`**, a declaração adiante `struct gltfx_atlas_nine_patch_paint;`, logo depois de `struct gltfx_atlas_paint;` (`:118`). O comentário de `:116` já diz que `texture_atlas.hpp` declara os tipos das chamadas do atlas e não muda. O método entra logo depois de `draw_nine_patch()` (`:679-680`):

```cpp
    // Draws the frame `paint.patch`, cut from the image of the receipt `paint.slot`
    // (texture_atlas.hpp), into the axis-aligned rectangle `rect` (world space, like fill_rect),
    // multiplied by `paint.tint`: the pixels draw_nine_patch() gives from atlas.texture(), with
    // atlas.region_of(paint.slot) as the region and the same mirror, frame and tint. The frame
    // reads only its own image: where a sample reaches past an edge of the image, it reads the
    // margin of the image's cell, made of copies of the image's edge texels (texture_atlas.hpp,
    // THE CELL), never another image of the atlas, not at a reduced level either (MARGIN AND
    // REDUCED LEVELS). Against the same image in a standalone texture the pixels are not promised
    // equal: the two textures differ in size, so the same texel has another coordinate, and the
    // filtered color may round to another value. Include <glintfx/draw2d/texture_atlas.hpp> to call
    // it. The whole frame is ONE piece, whatever the number of its parts and tiles. Refused as one
    // piece, counted in the report, never an exception, for the first of these reasons, in this
    // order:
    //   - not_a_number, then infinite: a value of the rectangle, of the tint, of a cut or of a
    //     width that is not a finite number;
    //   - negative_size: the rectangle with a negative width or height, or a negative cut or
    //     width;
    //   - unknown_option: the mirror or a repeat mode is a value outside its enumeration;
    //   - texture_not_open: the atlas was moved from;
    //   - texture_other_renderer: the atlas was opened on another renderer;
    //   - region_other_atlas: another atlas handed the receipt out (its owner is not 0 and not
    //     the atlas's), as draw_atlas_image() says in full;
    //   - stale_region: the receipt is not current (its owner is 0, or its rect, id and
    //     generation are not those of a cell in use now), as draw_atlas_image() says in full;
    //   - too_many_vertices: the frame would need more than 65536 tiles, counted as for
    //     draw_nine_patch();
    //   - pixel_position_out_of_range: the batch transform takes a corner of the rectangle
    //     outside the range the drawing program can scale, as for fill_rect.
    // A refused frame draws nothing, not even the parts that alone would have been valid. The
    // receipt is read at this call. Nothing reads it again: a frame accepted before
    // release_slot() waits with the other pieces until the batch is sent, and shows what the
    // texture holds then (texture_atlas.hpp, NOT A BARRIER). An accepted frame is painted,
    // counted and sent as a frame of draw_nine_patch() on atlas.texture() is: frames of one atlas
    // painted one after the other, with nothing between them, share the draw call and the texture
    // switch of the first of them, and a frame never shares a draw call with a piece that is not
    // a frame, not even an image of the same atlas.
    // D-W8-354: four parameters at most.
    // Proved by: renderer_2d_impl_test (over a fake GL: each reason in this order, counted once
    // in its own counter, sending nothing; each pair of neighboring reasons crossed, except two:
    // region_other_atlas with stale_region, which the atlas decides when it reads the receipt,
    // as draw_atlas_image() says, and stale_region with too_many_vertices, which no call can
    // hold: a receipt that is not current gives the frame no image to cut, so no tile; the
    // vertices sent, byte for byte, those of draw_nine_patch() over atlas.texture() and
    // region_of() for each of the four mirrors, in a cell that does not start at the origin, with
    // a repeat edge; the limits each tile of that cell sends, against values decided in the test;
    // a frame accepted before release_slot() sent at the flush; a call counted as one piece,
    // drawn, refused or dropped for lack of memory; two frames of one atlas in one draw call with
    // one switch; an image of the atlas, a frame and another image, in three draw calls in that
    // order).
    // Proved by: atlas_receipt_check_test (the check of the receipt this call shares with
    // draw_atlas_image(): one case per reason, and the owner's reasons before the receipt's).
    // Proved by: draw2d_texture_parity_test (on a real context, in both values of
    // srgb_framebuffer: a frame of an image whose cell sits beside a cell of another color, drawn
    // larger with the linear filter, stretched at 24x16 and 26x18 and with repeat at 40x16, its
    // pixels equal, byte for byte, to those of draw_nine_patch() over atlas.texture() and
    // atlas.region_of() for the same region, with no pixel of the neighbor's color; the same frame
    // with repeat at 40x18 and, only with srgb_framebuffer off, stretched at 26x18, equal, byte for
    // byte, to those of draw_nine_patch() over the same image in a standalone texture; a stale
    // receipt paints nothing). The equality with the standalone texture is what was measured at
    // those sizes, not a promise. It was measured different on Windows (WARP), srgb_framebuffer
    // off: 4 of 384 pixels at 24x16 and 19 of 640 at 40x16, by up to 13 levels of 255; and on Linux
    // (llvmpipe), srgb_framebuffer on: 3 of 468 at 26x18 and 4 of 180 at 18x10, by 1 level. On
    // Windows srgb_framebuffer=on is a declared absence of the test.
    GLINTFX_API void draw_atlas_nine_patch(const gltfx_texture_atlas &atlas,
                                           gltfx_atlas_nine_patch_paint paint,
                                           gltfx_rect_world rect,
                                           gltfx_draw_layer layer = {}) noexcept;
```

**Três condições para a N7b**, que o texto pressupõe:
- a linha do `atlas_receipt_check_test` só é verdadeira se a moldura do atlas receber o motivo do dono e do recibo de `refusal_of_atlas_reading()`, o átomo que as outras chamadas do atlas usam, e não de uma cópia da conferência (seção 6). É a mesma condição sob a qual `draw_atlas_quad()` cita esse teste;
- a linha do `renderer_2d_impl_test` pede dois casos que a tabela G da ordem não lista, os dois do lote no fim do parêntese (PR-10). A ordem (§3.1) pede a regra de lote no texto, e nenhum caso de G1 a G10 a prova: a N7b precisa dos dois casos, ou a regra fica sem prova;
- o mesmo parêntese diz que o par `texture_not_open` × `texture_other_renderer` se cruza, e isso só vale com um caso que os irmãos do atlas não têm (seção 6).

### 2.4 `include/glintfx/draw2d/frame_2d_report.hpp`: só prosa (N5 e N7)

Nenhum motivo novo e nenhum contador novo.

**O que já está no `main` (FATO, `880364d7`).** A prosa da N5 entrou pela parte 1 da ordem de 08/12 (commit `e0177fcf`, PR #38), junto com o polígono que a D-WP1-0393 somou. O texto aprovado no N0 dizia o mesmo sobre a lista de antes do polígono:
- `fill_polygon()` e `draw_nine_patch()` na lista do parágrafo `WHAT A "PIECE" IS` (`:18-27`), com a frase "a triangle call with a hundred triangles is one piece, and so is a frame with a hundred tiles";
- os dois trechos da moldura no comentário de `pieces_refused` (`:122-139`);
- o comentário próprio de `too_many_vertices`, com os três gatilhos (`:59-61`), pedido pela revisão r1, item 2.

**O que a N7 acrescenta: o nome `draw_atlas_nine_patch()` em quatro lugares, e nada mais.** O texto abaixo é o de depois da N7, com as linhas medidas em até 100 colunas (seção 11). Os quatro lugares estão nos arquivos da N7b (§3.3 da ordem: "nos lugares que a N7-0 decidiu"); a seção 2.5 diz por que cada um entra.

1. O fim da lista de `WHAT A "PIECE" IS` (`:22-27`). A frase "whatever the method" fica inteira numa linha, porque a prova da parte 1 acha o fim da lista por ela (ordem, §1: `sed -n '/WHAT A "PIECE" IS/,/whatever the method/p'`). Medida no `880364d7`, essa prova conta 20 métodos e 20 nomes na lista, sem diferença. A N7 soma um nome a cada lado, e a mesma prova, rodada sobre o commit da N7b, tem de dar 21 e 21:

```text
// fill_indexed_textured_triangles(), fill_atlas_triangles(), fill_indexed_atlas_triangles(),
// fill_shadow(), draw_shadow_texture(), draw_nine_patch() or draw_atlas_nine_patch()),
// whatever the method: a triangle call with a hundred triangles is one piece, and so is a frame
// with a hundred tiles; a refusal refuses the whole call, once. A call that does nothing (no
// vertices, or no indices for the indexed one) is not a piece at all. Every piece submitted while
// a frame is open ends in exactly one of four places:
```

2. O comentário de `too_many_vertices` (`:59-61`):

```text
    // One call asked for too much: more than 2^32 vertices in a triangle call, which a 32-bit
    // index cannot address (renderer_2d.hpp); more than 2^32 - 1 points in a polygon
    // (fill_polygon()); or more than 65536 tiles in a frame (draw_nine_patch() and
    // draw_atlas_nine_patch()).
    too_many_vertices = 7,
```

3. O comentário dos dois motivos do recibo, no enum (`:89-91`; a primeira linha não muda):

```text
    // Appended by R2D-TEXTURE T6-B2, the two reasons of the receipt of
    // draw_atlas_image(), draw_atlas_quad(), draw_atlas_nine_patch() and the atlas triangle
    // calls (renderer_2d.hpp), the owner read first: the owner
```

4. O comentário dos dois contadores do recibo (`:203-204`; idem):

```text
    // Appended by R2D-TEXTURE T6-B2: the counters of the two reasons of the
    // receipt of draw_atlas_image(), draw_atlas_quad(), draw_atlas_nine_patch() and the atlas
    // triangle calls.
```

**O comentário de `pieces_refused` não muda.** Ele já fala de "a frame with a negative cut or width" (`:125-126`), de "too many vertices (or, for a frame, too many tiles)" (`:127-128`) e de "an atlas receipt that is stale or of another atlas" (`:134-135`), e essas palavras cobrem a moldura do atlas sem nomear chamada.

### 2.5 A varredura dos irmãos: onde `draw_atlas_nine_patch()` entra, e onde não

**A pergunta, lugar por lugar:** a frase continua verdadeira e completa para a chamada nova? O precedente é o da A2 e da A3, que puseram o próprio nome nos lugares que listam as chamadas do atlas (`git blame` dos lugares 1 a 7 dá `af1701ad`, da A2, e `b7e0a255`, da A3; a lista que elas seguiram está em `docs/auditoria-api-atlas-draw.md:465-477`).

**Os 8 lugares** que `git grep -n 'draw_atlas_quad' -- include CHANGELOG.md` dá no `880364d7`, fora o próprio método (`renderer_2d.hpp:801`). A ordem (§3.1) cita os lugares 2 e 3 como `:86` e `:198`, do `origin/main` de antes da parte 1; a parte 1 acrescentou linhas acima deles, e no `880364d7` eles estão em `:90` e `:204`:

| # | Lugar | O que diz | Decisão | Por quê |
|---|---|---|---|---|
| 1 | `frame_2d_report.hpp:21` | a lista do que é uma peça | **entra** (texto na 2.4, item 1) | A lista nomeia todo método de desenho, e a prova da parte 1 compara a lista com os métodos de `renderer_2d.hpp`. Sem o nome, a prova dá 21 contra 20. |
| 2 | `frame_2d_report.hpp:90` | quais chamadas dão os dois motivos do recibo | **entra** (2.4, item 3) | A moldura do atlas também os dá. Sem o nome, o leitor entende que ela não recusa recibo. |
| 3 | `frame_2d_report.hpp:204` | quais chamadas contam nos dois contadores do recibo | **entra** (2.4, item 4) | O mesmo do lugar 2. |
| 4 | `texture_atlas.hpp:22` | a abertura: como desenhar uma imagem do atlas | **entra** (2.3) | É onde o consumidor do atlas descobre as chamadas que recebem o recibo. A A2 e a A3 entraram aqui. |
| 5 | `texture_atlas.hpp:59` | quais chamadas conferem o recibo | **entra** (2.3), com as chamadas de triângulos (PR-8) | A moldura confere o recibo. Os triângulos também conferem (`renderer_2d.hpp:906`), e a A3 não entrou aqui (DIV-11). |
| 6 | `texture_atlas.hpp:167` | com que tipo `draw_atlas_image()` e `draw_atlas_quad()` pintam | **não entra** | A frase fala de `gltfx_atlas_paint`. A moldura pinta com `gltfx_atlas_nine_patch_paint`, cujo comentário próprio a nomeia (2.3). Com o nome, a frase ficaria falsa. |
| 7 | `texture_atlas.hpp:218` | por que o desenhador é `friend` do atlas | **entra** (2.3), com as chamadas de triângulos (PR-8) | A fachada da moldura vai ler o interior do atlas, como as outras já leem (`src/draw2d/renderer_2d_facade_atlas.cpp:27-29`, `:40-42`, `:56-57` e `:71-72`). A A3 não entrou aqui (DIV-11). |
| 8 | `CHANGELOG.md:60` | a entrada de `draw_atlas_quad()` | **não entra** | É a seção da versão `0.10.0.0` (`CHANGELOG.md:52`), já marcada. A moldura do atlas ganha entrada própria na seção da versão dela (`0.13.0.0`, D-WP1-0392), escrita no ramo de versão depois do merge, como a `b8fd1ab0` fez para a `0.12.0.0`. |

**A varredura gêmea**, pelo outro pai da chamada: `git grep -n 'draw_nine_patch' -- include` dá 6 lugares no `880364d7`. Fora o próprio método (`renderer_2d.hpp:679`) e os dois da 2.4 (`frame_2d_report.hpp:23` e `:61`), sobram três, todos em `nine_patch.hpp`. A tabela traz também `nine_patch.hpp:64`, que não cita o nome, mas fala do espelho, um campo que muda de lugar no tipo do atlas:

| Lugar | O que diz | Decisão | Por quê |
|---|---|---|---|
| `nine_patch.hpp:13-14` | quem desenha a moldura: `draw_nine_patch()` | **entra** (texto logo abaixo) | Quem abre o cabeçalho da moldura descobre ali como desenhá-la. A frase continua verdadeira sem o nome novo, mas o leitor que usa atlas não acha a chamada dele. |
| `nine_patch.hpp:88` | o motivo `unknown_option`, apontando a lista de `draw_nine_patch()` | não entra | A frase vale para as duas chamadas e aponta onde a ordem está escrita. A chamada do atlas tem a lista dela, que repete o motivo. |
| `nine_patch.hpp:152` | com que tipo `draw_nine_patch()` pinta | não entra | O mesmo do lugar 6: a moldura do atlas pinta com outro tipo. |
| `nine_patch.hpp:64` | o parágrafo `MIRRORING`, que nomeia o campo `region.mirror` | não entra | O campo nomeado é o de `gltfx_nine_patch_paint`. A chamada do atlas diz "the same mirror", e o espelho dela é o campo `mirror` do tipo dela, sob a mesma regra. |

O texto de `nine_patch.hpp:13-14` depois da N7 (a primeira linha não muda):

```text
// 3, section 5), so a reader who knows CSS knows this header. draw_nine_patch()
// (renderer_2d.hpp) draws it, and draw_atlas_nine_patch() draws it from an image of a texture
// atlas (texture_atlas.hpp).
```

**O que isso pede ao main.** A ordem (§3.3) dá à N7b, em `texture_atlas.hpp`, só a inclusão e o tipo, e não dá `nine_patch.hpp`. Os lugares 4, 5 e 7 e o `nine_patch.hpp:13` ficam fora disso. **Nenhuma das quatro frases fica falsa se a N7b não as tocar:** todas continuam verdadeiras para as chamadas que já nomeiam, e o custo é o leitor não achar a moldura do atlas por elas. Cabe ao main alargar a lista de arquivos da N7b ou deixar os quatro lugares como estão. A frase do lugar 6 e as três que não entram em `nine_patch.hpp` não pedem nada.

**Fora de `include/`:** a página da wiki do atlas está desatualizada desde a A2 e fica mais com a N7 (DIV-10). Ela está fora dos arquivos da N7-0 e da N7b.

---

## 3. As decisões do líder e as dez dores, no texto

| Origem | Onde está na seção 2 | Nota |
|---|---|---|
| Q3: só a chamada de desenho | Nenhuma linha de gfss. Nenhuma propriedade sai de `reserved`. | Os nomes seguem o CSS para a W11 traduzir a folha nesta chamada sem mudá-la. Três coisas do registro ficam com a W11, porque são tradução da folha e não desenho: o `border-image-outset` (D5, `docs/gfss-property-registry-v1.md:105`), que alarga o retângulo antes da chamada; a porcentagem dos cortes (id 60), que vira texel pelo tamanho da imagem; e o número e o `auto` das larguras (id 61). |
| Q4: vocabulário do CSS | Os quatro tipos da 2.1 e o `paint` agrupado, com quatro parâmetros no método (D-W8-354). | Uma troca de nome: `round` virou `rounded` (seção 8, linha N-29), decidida na Q-N1a. |
| Q5: encolher proporcional | `WHEN THE CUTS OR THE WIDTHS DO NOT FIT`, o fator f. | É a regra do CSS. O texto diz também o caso da divisão por zero: um par de larguras que soma zero não limita o fator. |
| Q6: a moldura do atlas como N7 | 2.3 | Era provisório até a A1. A A1 entrou, e a N7-0 refez o texto contra `draw_atlas_quad()` (09/12). |
| Emenda (a) da linha: `round` e `space` | `gltfx_nine_patch_repeat`, valores 2 e 3 | O registro de propriedades ainda não os tem (DIV-3). |
| Emenda (b): cantos ampliados por inteiro | Fora (Q3), é a N8. | — |
| Emenda (c): a moldura de três pedaços | Última frase de `WHEN THE CUTS OR THE WIDTHS DO NOT FIT`. | Célula da N2 e da N6. |
| Dor 1: fresta com escala fracionária | `NO CRACK BETWEEN PARTS` | As fronteiras são calculadas uma vez e compartilhadas, como o plano pede. |
| Dor 2: a borda de baixo puxando pixel demais (indício, não confirmado) | `THE NINE PARTS` | Sem promessa própria. A origem de cada pedaço sai da região e dos cortes, e a N2 confere os nove numa região de cortes diferentes. |
| Dor 3: destino menor que os cantos | o fator f | Q5. |
| Dor 4: ladrilho parcial no fim | `rounded` e `space`; o `repeat` corta o ladrilho e nunca o espreme. | — |
| Dor 5: costura no ladrilho com filtro linear | `SAMPLING AT THE CUTS`: no eixo ladrilhado, a borda do pedaço fica segura. | A seção 4 explica a escolha. |
| Dor 6: vazamento entre regiões | `SAMPLING AT THE CUTS`: no esticamento, a leitura atravessa o corte (desejada). Na borda de fora, lê como `draw_texture()`. | No atlas (N7), a borda de fora lê só a imagem, pela margem da célula (`texture_atlas.hpp:27-33`, THE CELL). Desde a N7-0, a 2.3 diz isso com todas as letras (PR-9), e a célula G9 da N7b prova em pixel. O limite dos níveis reduzidos está declarado. |
| Dor 7: margens assimétricas e fracionárias | Quatro cortes independentes, em `double`. | `A cut may fall between two texels.` |
| Dor 8: a escala dos cantos | `border_widths`, em unidade de mundo. | — |
| Dor 9: escala não uniforme | `THE BATCH TRANSFORM` | O fatiamento é feito antes da transformação. |
| Dor 10: pixel art ampliado sem borrar | Fora (N8). | A N6 tem a célula do filtro `pixel_art` ampliado por 2,5, depois que o pixel art estiver no `main` (DIV-8). |

---

## 4. A regra de amostragem nas fronteiras internas

**A frase do plano** (§6.1, linha N5, e a opção 1 da Q4, que o líder escolheu): *"meio texel de recuo no ladrilho, leitura do vizinho no esticamento"*. A segunda metade tem uma leitura só, e o texto a cumpre no parágrafo `SAMPLING AT THE CUTS`. A primeira metade cabe em duas leituras:

- **Leitura A, segurar a borda (a do texto da seção 2).** A coordenada de textura de cada ladrilho vai de uma ponta à outra do pedaço, sem mudança. O que muda é a amostra: no eixo ladrilhado, ela nunca fica a menos de meio texel da borda do pedaço. É o `CLAMP_TO_EDGE` do OpenGL, que a biblioteca já usa nas bordas da textura inteira (`src/draw2d/texture_sampling.hpp:30`), aplicado a cada pedaço.
- **Leitura B, encolher a coordenada.** A coordenada de cada ladrilho passa a ir de meio texel depois do começo do pedaço até meio texel antes do fim.

**A conta que separa as duas** (filtro `nearest`, um pedaço de 4 texels desenhado no dobro, em 8 pixels; centros de pixel em 0,5, 1,5, ..., 7,5):

| Leitura | Coordenada do pixel de centro d | Texel lido em cada pixel | Pixels por texel |
|---|---|---|---|
| B | 0,5 + 3·d/8 | 0, 1, 1, 1, 2, 2, 2, 3 | 1, 3, 3, 1 |
| A | 4·d/8, presa entre 0,5 e 3,5 | 0, 0, 1, 1, 2, 2, 3, 3 | 2, 2, 2, 2 |

Na leitura B, a moldura de pixel art ampliada por inteiro sai deformada. Esse uso é comum em jogo 2D: a emenda (b) da linha `R2D-NINEPATCH` nasceu dele. Com filtro linear, B perde meio texel em cada ponta, porque o ladrilho mostra n − 1 texels no espaço de n. Na leitura A, a escala fica certa, e só o último meio texel de cada ponta fica liso. A conta foi refeita por script nesta fatia e deu as mesmas sequências.

**Recomendação: A, que o líder escolheu (Q-N5, 06/12 11:18).** O que ela custa fica na N5, e não muda o texto público. Hoje o vértice texturizado leva posição, coordenada de textura, cor e o peso projetivo, nove números (`src/draw2d/embedded_program.cpp:34-37`). O programa de fragmento lê só a coordenada (`:61-73`). Para segurar a borda, ele precisa conhecer os limites do pedaço em cada ladrilho. A leitura B não pede nada do programa. As duas opções estão na pergunta Q-N5, que ficou com a A.

**A forma, decidida pelo líder às 11:40** (*"Formato só da moldura (Recomendado)"*), entre três alternativas, depois da rodada 1. O vértice comum continua com 36 bytes, e nenhuma peça que não é moldura muda de formato, de buffer ou de programa. A moldura ganha um formato próprio: os nove números de hoje mais os quatro limites do pedaço, 52 bytes, num segundo buffer do lote, lido por uma variante do programa que prende a coordenada entre os limites. Quem não usa moldura não paga nada. A forma inteira, o critério que ela soma à N5 e as duas células que soma à N6 estão na emenda do CTO ao plano, logo depois da tabela do §6.1 (linha 232).

**Ponto para a N5 (inferência):** quando o filtro `pixel_art` entrar no `main`, o programa de fragmento ganha uma conta própria sobre a coordenada. A trava da borda tem de vir depois dessa conta, ou o bloco nítido volta a ler o vizinho.

**Níveis reduzidos (limite declarado).** Um texel do nível k é a média de uma área de 2^k por 2^k texels do nível cheio (`texture_2d_desc.hpp:47-58`). Quando o corte não cai num múltiplo de 2^k, esse texel já mistura os dois lados, e segurar a borda a meio texel do nível cheio não resolve. O texto do cabeçalho declara o limite em vez de prometer o que não cumpre. Para fugir dele, o consumidor pode dar à textura da moldura zero níveis reduzidos. Cortar em múltiplos de 2^k também deve resolver, mas isso é inferência, não medida.

**O que se aprendeu de fora (GL-29, só leitura).** O Godot desenha a moldura por fragmento, sobre um retângulo só (`drivers/gles3/shaders/canvas.glsl`, função `map_ninepatch_axis`, lida por resumo da ferramenta de busca e não linha a linha). O ladrilho dele repete por `mod`, sem segurar a borda. Por isso a documentação do `TILE` e do `TILE_FIT` exige textura sem emenda (`doc/classes/NinePatchRect.xml`, lida: *"The texture must be seamless for this to work without displaying artifacts between edges."*). A borda segura é a resposta desta biblioteca à dor 5, e não foi copiada de ninguém.

---

## 5. Geometria e ladrilhos: o que vem do CSS e o que é escolha deste texto

**Do CSS** ([CSS Backgrounds 3, §5.6](https://www.w3.org/TR/css-backgrounds-3/#border-image-process), com as definições em [`border-image-slice`](https://www.w3.org/TR/css-backgrounds-3/#border-image-slice), [`border-image-width`](https://www.w3.org/TR/css-backgrounds-3/#border-image-width) e [`border-image-repeat`](https://www.w3.org/TR/css-backgrounds-3/#border-image-repeat); o texto da norma foi lido por resumo da ferramenta de busca, em paráfrase):
- um corte maior que a imagem vale 100%;
- esquerda mais direita maior ou igual à largura esvazia as bordas de cima e de baixo e o centro;
- o fator f, quando as larguras opostas não cabem;
- o fator do centro: o da borda de cima, depois o da de baixo, depois nenhum (e, no eixo vertical, o da esquerda, depois o da direita);
- os quatro modos;
- no `repeat`, um ladrilho centrado;
- no `round`, um número inteiro de ladrilhos, como o `round` do `background-repeat`;
- no `space`, a sobra repartida antes, entre e depois dos ladrilhos;
- o centro só com `fill`.

**Escolhas deste texto, cada uma reversível até o merge:**

1. **"Sem escala" virou 1 unidade de mundo por texel (inferência).** No CSS, a imagem sem escala fica no tamanho natural, em pixel de CSS. Aqui não existe tamanho natural. A razão 1 por 1 é a que o `auto` do registro (id 61) produziria na W11. A consequência está no ponto PR-2 da seção 10.2.
2. **No `rounded`, a metade arredonda para cima.** O CSS só diz "o número natural mais próximo" e não diz o que fazer com a metade. A regra escolhida é a do `std::round`.
3. **O espelho reflete a moldura pronta** (`MIRRORING`). O plano não diz nada. O caso que decide é o balão de fala com a ponta num canto. Com `flip_left_right`, a ponta vai para o outro lado com o tamanho dela. Os cortes e as larguras continuam descrevendo a imagem como está guardada, então o consumidor não reescreve nada. Para a textura inteira, isso é o mesmo que o espelho do `draw_texture()` faz.
4. **Unidades em `double`.** São as mesmas de `gltfx_vec2_texel` e `gltfx_vec2_world` (`texture_region.hpp:34-37`, `core/vec2.hpp:98-101`).
5. **Uma recusa não desenha nada.** É o que `draw_texture()` já faz com a chamada inteira.

**Nota para a N3 (inferência):** a célula "sem sobra" precisa de números cuja divisão seja exata em binário, como potências de dois. Senão o `floor(L/X)` do `space` pode dar um ladrilho a menos por erro de arredondamento. A alternativa é escrever no texto uma tolerância, e isso seria promessa nova, que voltaria à revisão de API.

---

## 6. A ordem das recusas

A ordem foi derivada da de `draw_texture()` (`renderer_2d.hpp:536-546`), sem trocar a posição relativa de nenhum motivo que ela já tem.

| Posição | Motivo (valor no enum) | `draw_texture()` tem | `draw_nine_patch()` | Lista do §6 do plano |
|---|---|---|---|---|
| 1 | `not_a_number` (1) | sim | sim, mais os cortes e as larguras | sim |
| 2 | `infinite` (2) | sim | sim, idem | sim |
| 3 | `negative_size` (3) | sim | sim, mais corte ou largura negativos | sim |
| 4 | `unknown_option` (6) | sim (o espelho) | sim (o espelho e os dois modos) | **não** |
| 5 | `texture_not_open` (9) | sim | sim | sim |
| 6 | `texture_other_renderer` (10) | sim | sim | sim |
| 7 | `region_out_of_range` (11) | sim | sim | sim |
| 8 | `too_many_vertices` (7) | não (é dos triângulos, acima de 2^32 vértices: `renderer_2d.hpp:390-391`, `:832` e `:898`, no `880364d7`) | sim, acima de 65536 ladrilhos | **não** |
| 9 | `pixel_position_out_of_range` (8) | sim | sim | **não** |
| N7 | `region_other_atlas` (15), `stale_region` (14) | não (são de `draw_atlas_image()`) | só na moldura do atlas | sim |

**Nenhum valor novo.** Os valores 16 e 17, que o polígono acrescenta (plano §2.2), não entram em disputa com esta trilha.

**Por que o teto de ladrilhos fica na posição 8.** A contagem depende só de valores já conferidos: o tamanho da região, os cortes, as larguras, o retângulo e os modos. Ela vem depois dos motivos de textura, para que uma textura inválida seja nomeada primeiro. E vem antes do `pixel_position_out_of_range`, que já é o último em `draw_texture()` porque depende da transformação do lote.

**A ordem na moldura do atlas (N7-0, 09/12/2026).** É a de `draw_nine_patch()` com uma troca, a mesma que `draw_atlas_quad()` fez sobre `draw_texture_quad()` (`renderer_2d.hpp:772-784`): sai `region_out_of_range`, e entram os dois motivos do recibo, `region_other_atlas` e depois `stale_region`, logo depois dos dois motivos do dono. A seção 2.3 traz a frase de cada um.

| Posição | Motivo (valor no enum) | O que quer dizer na moldura do atlas |
|---|---|---|
| 1 a 3 | `not_a_number` (1), `infinite` (2), `negative_size` (3) | os de `draw_nine_patch()`, sem a região, que vem do atlas |
| 4 | `unknown_option` (6) | o espelho ou um dos dois modos fora do enum |
| 5 | `texture_not_open` (9) | o atlas foi movido |
| 6 | `texture_other_renderer` (10) | o atlas foi aberto em outro desenhador |
| 7 | `region_other_atlas` (15) | outro atlas entregou o recibo |
| 8 | `stale_region` (14) | o recibo não é o atual |
| 9 | `too_many_vertices` (7) | mais de 65536 ladrilhos, contados sobre a imagem do recibo |
| 10 | `pixel_position_out_of_range` (8) | um canto do retângulo fora do alcance do programa |

- **FATO, por que `region_out_of_range` sai:** a região vem de `region_of()`, que só dá a região de uma célula em uso, dentro da textura; e um recibo que não vale chega ao desenhador como região vazia (`src/draw2d/texture_atlas_impl.hpp:86-88`), que também não sai da textura. Nenhuma entrada do consumidor leva a região para fora.
- **FATO, por que o dono vem antes do recibo:** é o átomo que as chamadas do atlas já dividem, `refusal_of_atlas_reading()` (`src/draw2d/texture_reader_check.hpp:27-31`, com a ordem escrita em `:11-15`), provado por `tests/atlas_receipt_check_test.cpp`. A verificação pura da moldura recebe esse motivo pronto, no campo do dono (`src/draw2d/nine_patch_check.hpp:36-37`), que hoje `draw_nine_patch()` preenche com `refusal_of_texture_owner()` (`src/draw2d/renderer_2d_impl_nine_patch.cpp:93-94`). A N7b troca esse motivo pelo de `refusal_of_atlas_reading()`, e é dessa troca que depende a linha do `atlas_receipt_check_test` (condição da seção 2.3).

**Um par de vizinhos não se observa: o recibo e o teto de ladrilhos (D-WP1-0395).**
- **FATO:** um recibo velho ou de outro atlas chega ao desenhador como região vazia (`src/draw2d/texture_atlas_impl.hpp:86-88`).
- **FATO:** uma parte só desenha quando a origem dela tem largura e altura acima de zero (`src/draw2d/nine_patch_geometry.hpp:28-30`).
- **Consequência:** com esse recibo, a moldura não tem ladrilho nenhum, quaisquer que sejam os cortes, as larguras e os modos. Nenhuma chamada junta um recibo que não vale com ladrilhos demais. Perguntar o recibo antes ou depois do teto dá o mesmo motivo para toda entrada, o do recibo, e por isso nenhum teste consegue distinguir as duas ordens.
- **O texto mantém o recibo antes do teto**, que é a ordem de todas as chamadas do atlas: o recibo toma o lugar da região, junto dos motivos do dono, e o teto só se conta sobre uma região que existe.
- **Como a prova trata o par (G1 da ordem):** o teste afirma o fato, e não a ordem. Com um recibo velho e cortes e larguras que dariam 65537 ladrilhos sobre a imagem de um recibo atual, o motivo é `stale_region`, e nenhum ladrilho sai. O relatório da N7b declara o par como não observável. A sabotagem da ordem do recibo morre em outro par, que se constrói: recibo velho com um canto fora do alcance dá `stale_region`, e não `pixel_position_out_of_range`.
- **O mesmo raciocínio já tirou `region_out_of_range` da lista do atlas**, com uma diferença: aquele motivo nenhuma entrada alcança, e por isso ele sai; o teto de ladrilhos se alcança, com um recibo atual, e por isso fica, só sem vizinho de recibo que se possa cruzar.

**O outro par que o `renderer_2d_impl_test` não cruza: os dois motivos do recibo.** No desenhador, este par não se observa, e o texto o declara assim, no molde do par recibo × teto acima. Quem escolhe entre `region_other_atlas` e `stale_region` é o atlas, ao ler o recibo (`read_atlas_receipt()`, `src/draw2d/texture_atlas_impl.hpp:94-97`), e a chamada chega ao desenhador já com um motivo de recibo só (no molde de `atlas_quad_call`, `src/draw2d/renderer_2d_impl.hpp:88`). A ordem entre os dois é a frase de `draw_atlas_image()`, "whatever the other fields say" (`renderer_2d.hpp:735-737`), que o `texture_atlas_test` prova naquela chamada (`:752-753`). Por isso o parêntese do `renderer_2d_impl_test` exclui este par também, e a seção 10.1 (DIV-12) conta por que o texto dos irmãos não o exclui.

**O par dos dois motivos do dono só se cruza de um jeito, e a N7b precisa dele.** A chamada também chega ao desenhador com um ponteiro de textura só, e um ponteiro nulo não tem dono para conferir. Por isso `texture_not_open` × `texture_other_renderer` só se cruza na forma do caso B3 de `draw_nine_patch()` (`tests/renderer_2d_impl_test.cpp:4615`): uma textura aberta no primeiro desenhador é liberada, a fachada a entrega ao segundo como ponteiro nulo, e o motivo é `texture_not_open`, sem que o dono seja lido. Os testes dos irmãos do atlas não têm esse caso: a tabela de `draw_atlas_quad()` cruza o ponteiro nulo com `region_other_atlas` (`:2395`), e o atlas movido da fachada foi aberto no mesmo desenhador (`tests/renderer_2d_facade_atlas_test.cpp:269-273`). **A N7b precisa do equivalente para o atlas:** um atlas aberto no primeiro desenhador e movido, desenhado no segundo, recusado como `texture_not_open`, com o contador de `texture_other_renderer` em zero. Sem ele, o "except two" do parêntese fica falso.

**O teto existe porque a quantidade de ladrilhos não tem limite natural** (a conta é deste texto, e o plano não a fez). Exemplo: um painel de 400 unidades de largura, com bordas de 8 unidades e 8 texels de altura e um ladrilho de 16 texels, abre de baixo para cima a partir da altura zero, como acontece numa animação comum. Enquanto a altura h é pequena, f vale h/16. O ladrilho mede 16·f unidades, e as bordas de cima e de baixo pedem juntas cerca de 50/f ladrilhos: 800 mil com h = 0,001 e 800 milhões com h = 10^-6. Com o teto de 65536, a moldura só é recusada enquanto h for menor que cerca de 0,012 unidade, quando ela ainda não aparece na tela. Mas a recusa aparece no relatório desses quadros. O número 65536 é **inferência** do autor, e o líder aprovou esse teto na Q-N3.

**O que o teto custa em memória (refeita na N7-0, 09/12/2026, sobre o código do `main` em `880364d7`).** Uma moldura passa por três lugares da memória da biblioteca, e cada um guarda uma quantia fixa por ladrilho:

| Lugar | Onde (FATO) | Bytes por ladrilho | Quando está em uso |
|---|---|---|---|
| o rascunho da chamada | `src/draw2d/renderer_2d_impl_nine_patch.cpp:124-129`: um `frame_quad` por ladrilho | 112 | só durante a chamada, que o devolve no fim (`:213`) |
| a lista de peças do quadro | `src/draw2d/piece_list.hpp:199`: a cópia que `add_frame()` guarda (`renderer_2d_impl_nine_patch.cpp:205-209`) | 112 | da chamada até o envio do lote |
| o lote | `src/draw2d/triangle_batch.hpp:260-261`: 4 vértices da moldura, de 52 bytes, e 6 índices de 4 bytes (`triangle_batch.cpp:182-183`) | 4 × 52 + 6 × 4 = 232 | no envio do lote |

- **O tamanho de `frame_quad`** (`src/draw2d/triangle_batch.hpp:172-177`): 112 bytes, medido em compilação de prova fora do repositório, no GCC e no Clang (seção 11). São 28 números `float`: os quatro cantos em pixel (8), a leitura da textura em cada canto, com o peso projetivo (12), a tinta (4) e os quatro limites (4). Todos têm o mesmo alinhamento, e por isso não há enchimento.
- **Quais convivem.** Na chamada, o rascunho e a cópia da lista: `add_frame()` copia do rascunho antes de ele ser devolvido. No envio, a lista e o lote: `src/draw2d/gl_frame_output.cpp:86-93` copia os ladrilhos de cada moldura da lista para o lote, e `src/draw2d/renderer_2d_impl.cpp:355-363` só esvazia os dois depois do desenho. Os três nunca estão em uso ao mesmo tempo, porque o rascunho é devolvido antes de a chamada voltar.

A conta, refeita por script (seção 11):

| Momento | Bytes por ladrilho | No teto de 65536 ladrilhos |
|---|---|---|
| durante a chamada (rascunho e lista) | 112 + 112 = 224 | 14 680 064, cerca de 14,7 MB (14 MiB) |
| no envio (lista e lote) | 112 + 232 = 344 | 22 544 384, cerca de 22,5 MB (21,5 MiB) |

São os bytes **em uso** por uma moldura no teto, num quadro sem outra moldura. A memória reservada pode passar disso: cada um desses lugares cresce dobrando (`src/draw2d/pod_buffer.hpp:61-64`), e a lista e o lote guardam o tamanho que alcançaram quando se esvaziam (`src/draw2d/piece_list.cpp:188-193`, `src/draw2d/triangle_batch.cpp:240-245`), para o quadro seguinte não pedir memória de novo. A moldura do atlas (N7) passa pelo mesmo corpo e custa o mesmo: ler o recibo não pede memória (`src/draw2d/texture_atlas_impl.hpp:94-95`).

**A história desta conta:**
- a primeira versão deste texto dizia cerca de 11 MB, com o vértice comum de 36 bytes (4 × 36 + 6 × 4 = 168 bytes por ladrilho, 11 010 048 no teto), e a revisão r1 (item 8) apontou a diferença;
- a rodada 2 refez a conta com o vértice da moldura, de 52 bytes (seção 4), mas contou só o lote: 232 bytes por ladrilho, 15 204 352 no teto;
- a D5 da ordem da N5 (`.trabalho/w9b/ordem-ninepatch-n5.md:51-55`, fora do repositório) apontou a lista, estimou o quadrilátero guardado em cerca de 100 bytes e deixou a correção para a N7. A medida dá 112;
- o rascunho da chamada, a N7-0 achou ao ler o corpo da moldura. Nenhuma conta anterior o tinha.

Quem não usa moldura não paga nenhum byte a mais por vértice, nem nenhuma chamada de desenho a mais.

---

## 7. Cada promessa, a prova e a fatia em que o `Proved by:` entra

**A regra do portão, lida no código e conferida por execução nesta fatia.** O `claim_citations_test` (`tests/tools/check_claim_citations.py`) junta cada bloco contíguo de comentário `//`. Quando o bloco tem uma palavra do vocabulário fechado, ele exige ao menos uma citação de teste que esteja no inventário fechado. O próprio `Proved` de `Proved by:` é uma dessas palavras. O inventário (`tests/tools/test_name_inventory.py`) se monta dos `add_test`, das fixturas do contêiner e dos casos `GLINTFX_TEST`.

O portão reprova o bloco cuja única citação nomeia um teste que ainda não existe. **Mas a citação de um teste inexistente passa calada quando o mesmo bloco cita outro teste que existe:** `citation_grammar.has_cited_test_reference` devolve a primeira citação válida e não olha as outras. Uma sonda chamou a função pura do portão (`scan_claims`) com dois cabeçalhos sintéticos. O bloco com uma citação válida e uma fantasma saiu `cited_test`, e o bloco só com a fantasma saiu `unresolved`.

O comentário do topo de `nine_patch.hpp` é um bloco só, do primeiro `//` ao último, e por isso essa brecha vale para ele. Logo, a escada abaixo é disciplina da fatia e da revisão, e não do portão: uma linha `Proved by:` só entra no cabeçalho na fatia em que o teste dela passa a existir.

**Conferido sobre o próprio texto candidato.** Uma segunda sonda passou o texto da seção 2 pelo mesmo `scan_claims`, com o inventário real desta árvore (2403 nomes na base `b0bdb762`, entre eles os dois testes que a tabela abaixo chama de existentes). Se o texto final entrasse hoje em `include/`, o portão leria sete blocos (contagem refeita na rodada 2, com as duas linhas de layout). Cinco passariam: quatro só porque citam também o `renderer_2d_impl_test`, apesar de citarem testes que ainda não existem, e o do layout do atlas, que cita o `texture_atlas_facade_test`. Dois reprovariam: o do enum dos modos, que só cita o `nine_patch_tiles_test`, e o do layout de `gltfx_nine_patch_paint`, que só cita o `nine_patch_layout_test`. Pela escada abaixo, cada um deles só entra quando o teste que cita já existe: o do layout na N1, onde o teste nasce, e o do enum na N5.

**A forma de entrar:** a N1 publica a 2.1 com uma linha `Proved by:` só, a do layout de `gltfx_nine_patch_paint`, porque o `nine_patch_layout_test` nasce na própria N1 e o portão já a confere ali. A linha do layout do atlas cita o `texture_atlas_facade_test`, que já existe, e entra na N7 com o tipo. A primeira versão deste texto escrevia o layout na forma de `texture_atlas.hpp:167` (*its layout is tested (...)*), que fica fora do vocabulário do portão; a revisão r1 (item 1) pediu `Proved by:` nas duas. As linhas da N2, da N3 e da N4 entram todas de uma vez na N5. O motivo é de fluxo: a N3 e a N4 podem andar em paralelo, e assim nenhuma das duas edita o mesmo cabeçalho que a outra. Além disso, a N5 já toca os cabeçalhos. A N6 acrescenta as linhas da paridade, e a N7 acrescenta as quatro do atlas, de P-22 a P-25.

| # | Onde (parágrafo ou declaração) | Teste citado (nome proposto quando é novo) | Fatia em que o caso de teste nasce | Fatia em que a linha entra |
|---|---|---|---|---|
| P-01 | `THE NINE PARTS` | `nine_patch_geometry_test` (novo) | N2 | N5 |
| P-02 | `THE NINE PARTS` | `draw2d_nine_patch_parity_test` (novo, fixtura do contêiner) | N6 | N6 |
| P-03 | `THE LENGTH OF A TILE` | `nine_patch_tiles_test` (novo) | N3 | N5 |
| P-04 | `WHEN THE CUTS OR THE WIDTHS DO NOT FIT` | `nine_patch_geometry_test` | N2 | N5 |
| P-05 | `WHEN THE CUTS OR THE WIDTHS DO NOT FIT` | `draw2d_nine_patch_parity_test` | N6 | N6 |
| P-06 | `NO CRACK BETWEEN PARTS` | `nine_patch_geometry_test` | N2 | N5 |
| P-07 | `NO CRACK BETWEEN PARTS` | `draw2d_nine_patch_parity_test` | N6 | N6 |
| P-08 | `THE BATCH TRANSFORM` | `renderer_2d_impl_test` (existe) | N5 | N5 |
| P-09 | `MIRRORING` | `renderer_2d_impl_test` | N5 | N5 |
| P-10 | `MIRRORING` | `draw2d_nine_patch_parity_test` | N6 | N6 |
| P-11 | `SAMPLING AT THE CUTS` | `renderer_2d_impl_test` | N5 | N5 |
| P-12 | `SAMPLING AT THE CUTS` | `draw2d_nine_patch_parity_test` | N6 | N6 |
| P-13 | `SAMPLING AT THE CUTS`, níveis reduzidos | nenhum: é limite declarado, não promessa | — | — |
| P-14 | `A VALUE OUTSIDE AN ENUMERATION` | `nine_patch_check_test` (novo) | N4 | N5 |
| P-15 | `gltfx_nine_patch_repeat` (os quatro modos) | `nine_patch_tiles_test` | N3 | N5 |
| P-16 | `gltfx_nine_patch` (no padrão, desenhada sem cobrir pixel; com `fill_center`, os campos comuns dos vértices de `draw_texture()` e os limites 0 e 1) | `renderer_2d_impl_test` | N5 | N5 |
| P-17 | `gltfx_nine_patch` (idem, em pixel) | `draw2d_nine_patch_parity_test` | N6 | N6 |
| P-18 | `gltfx_nine_patch_paint` (128 bytes, cópia trivial) | `nine_patch_layout_test` (novo; a N1 pode pôr as asserções no `header_hygiene_test` existente e trocar o nome aqui) | N1 | N1 |
| P-19 | `draw_nine_patch()`: a ordem e o teto | `nine_patch_check_test` | N4 | N5 |
| P-20 | `draw_nine_patch()`: uma peça, contada uma vez, o lote só entre molduras, três chamadas de desenho para textura, moldura e textura | `renderer_2d_impl_test` | N5 | N5 |
| P-21 | `draw_nine_patch()`: os modos, a tinta, a recusa que não pinta, a ordem de pintura entre moldura e textura | `draw2d_nine_patch_parity_test` | N6 | N6 |
| P-22 | `gltfx_atlas_nine_patch_paint` (120 bytes) | `texture_atlas_facade_test` (existe) | N7 | N7 |
| P-23 | `draw_atlas_nine_patch()`: a ordem e os pares de vizinhos que o desenhador decide, fora os dois que ele não cruza (seção 6), os vértices de `draw_nine_patch()`, os limites de um ladrilho, a moldura aceita antes de `release_slot()`, uma peça por chamada e o lote (G1 a G5 da ordem, mais os dois casos do PR-10) | `renderer_2d_impl_test` | N7 | N7 |
| P-24 | `draw_atlas_nine_patch()`: a conferência do recibo, o átomo que as chamadas do atlas dividem | `atlas_receipt_check_test` (existe; os casos são da A1 e não mudam, sob a condição da seção 2.3) | A1 | N7 |
| P-25 | `draw_atlas_nine_patch()`: em pixel, a moldura do atlas igual à de `draw_nine_patch()` sobre a mesma região, sem nenhum pixel da cor da vizinha, e o recibo velho que não pinta (G9 da ordem) | `draw2d_texture_parity_test` (existe; a célula G9 é nova) | N7 | N7 |

**Os oráculos, para quem escrever os testes:**
- N2: valores decididos no teste, nunca copiados da implementação. A contagem impressa é 9, e zero regiões varridas reprova (critério da linha `R2D-NINEPATCH` e do plano).
- N3: as regras do CSS citadas no próprio teste.
- N5: as fronteiras da N2 e, para a moldura sem cortes e sem larguras com `fill_center` ligado, os campos comuns dos vértices de um `draw_texture()`: posição, coordenada de textura, cor e peso projetivo, bit a bit, com os limites 0 e 1 nos dois eixos. Os vértices inteiros não se comparam, porque a moldura tem formato próprio, de 52 bytes contra 36 (seção 4). Essa comparação de campos é do teste e desta prosa, e não do comentário público: ali a promessa é só a de pixel, os mesmos pixels de `draw_texture()`, e a linha `Proved by:` do `renderer_2d_impl_test` não descreve o vértice interno (ressalva da revisão r2). O plano recusa comparar com nove `draw_texture()`, porque cada um recalcularia a própria borda (dor 1). Comparar uma moldura sem cortes e sem larguras com um único `draw_texture()` não cai nessa armadilha, porque ali só existe um pedaço.
- N7: os vértices de `draw_nine_patch()` sobre `atlas.texture()` e `atlas.region_of(slot)` (G2). Como os dois caminhos passam pelo mesmo corpo, essa comparação sozinha seria tautologia, e por isso vem junto um valor decidido no teste: num atlas de W × H texels, com a imagem em (x0, y0) e uma parte ladrilhada de a até b, os limites de um ladrilho são (x0 + a + 0,5) / W e (x0 + b − 0,5) / W, com a conta escrita no teste (G3). Aqui (x0, y0) é o canto da imagem, o que `region_of()` dá, e não o da célula, que tem a margem em volta (`texture_atlas.hpp:27-29`); a G3 da ordem diz "célula", e a conta só fecha com o canto da imagem. Em pixel, os pixels de `draw_nine_patch()` sobre a mesma região, e nenhum pixel da cor da célula vizinha (G9).

**Nota datada, 09/12/2026: o teste de paridade da N6 tem outro nome (D-WP1-0394).** A decisão é do CTO, e o líder a ratificou em 09/12/2026 (*"confirmo decisoes"*, segundo a mensagem do main que abriu a N7-0).
- **O que mudou:** a paridade da N6 cresceu em `draw2d_texture_parity_test`, o arquivo de paridade de textura que já existe, e não num binário novo.
- **Por quê:** um binário novo mudaria o `tests/container/Containerfile` e o `.github/workflows/ci.yml` no meio da onda, e a GL-04 fixa a imagem e as ferramentas do CI durante a onda.
- **O efeito neste documento:** as sete linhas da paridade, P-02, P-05, P-07, P-10, P-12, P-17 e P-21, citam `draw2d_texture_parity_test` no lugar de `draw2d_nine_patch_parity_test`, que esta tabela e os blocos da seção 2 ainda escrevem, com o parêntese do texto aprovado. Muda o nome citado, e a promessa fica igual. A redação final de cada linha é a do commit da N6, e não a desta nota.
- **A linha nova da N7, P-25,** já nasce com o nome certo.

---

## 8. Tabela de colisão R6, nome a nome

A R6 de `docs/api-conventions.md` pede que cada nome público seja conferido, antes de congelar, contra dois catálogos: (a) as macros do sistema nas cinco plataformas; (b) os nomes já usados pela biblioteca padrão.

**Método, rodado nesta fatia.** Foram usadas as mesmas funções do portão `tests/tools/check_public_name_collision.py`, importadas dele e não reescritas: `discover_system_include_dirs_gcc` (os caminhos de busca reais do compilador), `list_files_under_dirs`, `scan_defines_in_files` (um `#define` com a grafia exata) e `name_is_undef_in_same_file`. A varredura rodou para o `g++` e para o `clang++`. À parte, as macros predefinidas foram despejadas por `-dM -E` nos dois compiladores, em C++23 ISO e GNU.

**Calibração, rodada antes de cada varredura (GL-40):**
- `g++`: 6 caminhos, 18563 arquivos, todos lidos, 0 falhas;
- `clang++`: 6 caminhos, 18745 arquivos, todos lidos, 0 falhas;
- nos dois: `errno` em 3 `#define`, `minor` em 1 e `stdin` em 1;
- predefinidas: `unix` e `linux` aparecem nos dois despejos GNU (498 e 499 macros) e não nos ISO (495 e 496), como esperado.

Sem calibração, zero acerto não provaria nada.

**Resultado:** 34 nomes varridos. Um só tem `#define`: `round`, o candidato que o texto já não usa (linha N-29). Nenhum dos 34 é macro predefinida. **O catálogo do Windows não roda nesta máquina** e foi conferido à mão contra a lista da R6 (`min`, `max`, `interface`, `small`, `near`, `far`, `IN`, `OUT`, `CONST`, `VOID`, `TRUE`, `FALSE`, `ERROR`, `DELETE`, `STRICT`). A grafia é sensível a caixa, e nenhum nome desta tabela casa com eles. **Nome de parâmetro o portão não cobre** (limite declarado do próprio portão, R6). Os desta tabela foram varridos pelo mesmo método.

| # | Nome | Espécie | Onde nasce | (a) macro, Linux (varredura) | (b) biblioteca padrão | Portão `public_name_collision_test` |
|---|---|---|---|---|---|---|
| N-01 | `gltfx_nine_patch_repeat` | tipo (`enum class`) | `nine_patch.hpp` (N1) | nenhuma | nenhuma | roda na N1 |
| N-02 | `stretch` | enumerador | idem | nenhuma | nenhuma | idem |
| N-03 | `repeat` | enumerador | idem | nenhuma | `std::views::repeat` (C++23, `<ranges>`): outro escopo, sem choque no compilador. Precedente: `gltfx_gfss_keyword::repeat` (`gfss/keyword.hpp:115`, o X-macro das linhas 146 a 150 faz dele um enumerador) | idem |
| N-04 | `rounded` | enumerador | idem | nenhuma | nenhuma | idem |
| N-05 | `space` | enumerador | idem | nenhuma | nenhuma | idem |
| N-06 | `gltfx_nine_patch_slices` | tipo | idem | nenhuma | nenhuma (`std::slice` é outra grafia) | idem |
| N-07 | `gltfx_nine_patch_border_widths` | tipo | idem | nenhuma | nenhuma | idem |
| N-08 | `top` | membro | idem | nenhuma | nenhuma | idem |
| N-09 | `right` | membro | idem | nenhuma | `std::right` (`<ios>`): outro escopo. Precedente: `gltfx_gfss_keyword::right` (`keyword.hpp:119`) | idem |
| N-10 | `bottom` | membro | idem | nenhuma | nenhuma | idem |
| N-11 | `left` | membro | idem | nenhuma | `std::left` (`<ios>`): outro escopo. Precedente: `gltfx_gfss_keyword::left` (`keyword.hpp:104`) | idem |
| N-12 | `gltfx_nine_patch` | tipo | idem | nenhuma | nenhuma | idem |
| N-13 | `slices` | membro | idem | nenhuma | nenhuma | idem |
| N-14 | `border_widths` | membro | idem | nenhuma | nenhuma | idem |
| N-15 | `repeat_horizontal` | membro | idem | nenhuma | nenhuma | idem |
| N-16 | `repeat_vertical` | membro | idem | nenhuma | nenhuma | idem |
| N-17 | `fill_center` | membro | idem | nenhuma | nenhuma (`std::fill` é outra grafia) | idem |
| N-18 | `gltfx_nine_patch_paint` | tipo | idem | nenhuma | nenhuma | idem |
| N-19 | `region` | membro (o mesmo nome de `gltfx_texture_paint`) | idem | nenhuma | nenhuma | idem |
| N-20 | `patch` | membro | idem | nenhuma | nenhuma | idem |
| N-21 | `tint` | membro (o mesmo nome de `gltfx_texture_paint`) | idem | nenhuma | nenhuma | idem |
| N-22 | `draw_nine_patch` | método | `renderer_2d.hpp` (N5) | nenhuma | nenhuma | roda na N5 |
| N-23 | `gltfx_atlas_nine_patch_paint` | tipo | `texture_atlas.hpp` (N7) | nenhuma | nenhuma | roda na N7 |
| N-24 | `slot` | membro (o mesmo nome de `gltfx_atlas_paint`) | idem | nenhuma | nenhuma | idem |
| N-25 | `mirror` | membro (o mesmo nome de `gltfx_atlas_paint`) | idem | nenhuma | nenhuma | idem |
| N-26 | `draw_atlas_nine_patch` | método | `renderer_2d.hpp` (N7) | nenhuma | nenhuma | idem |
| N-27 | `texture`, `paint`, `rect`, `layer`, `atlas` | parâmetros (os mesmos de `draw_texture()` e `draw_atlas_image()`) | N5 e N7 | nenhuma | nenhuma | não cobertos (limite declarado da R6) |
| N-28 | `<glintfx/draw2d/nine_patch.hpp>` | caminho de `#include` | N1 | não é `#define` | sem colisão: o caminho começa em `glintfx/` | n/a |
| N-29 | `round` | enumerador candidato, **recusado** | — | **colide:** `/usr/include/tgmath.h:972`, `#define round(Val) ...` da glibc. Pré-processado como C++ (`g++` e `clang++ -E -dM -xc++` sobre o arquivo), o `#define` continua lá. O `tgmath.h` do próprio Clang 23 (linha 1148) o desfaz no mesmo arquivo | `std::round` (`<cmath>`) | reprovaria: a CRI-01 de `docs/auditoria-api-shapes.md` (linhas 38 e 580) mediu rc 8 com esse nome e esse arquivo, e por isso `gltfx_line_cap` usa `rounded` (`stroke.hpp:38`) |
| N-30 | `round_to_whole_tiles`, `tile_fit` | alternativas da pergunta Q-N1a | — | nenhuma | nenhuma | — |
| N-31 | os onze motivos reusados da seção 6 e `gltfx_draw_2d_refusal_name` | já publicados | fora desta fatia | conferidos nas fatias que os criaram | idem | não são nomes novos |

**Notas, para quem não estava na sessão:**
- Nenhum nome do catálogo (b) da R6 (`error`, `error_code`, `error_condition`, `result`, `expected`) aparece aqui.
- O portão só roda quando o nome entra em `include/`. Dizer agora que a colisão foi "medida pelo portão" seria afirmar o que ainda não aconteceu. A varredura acima usa as funções dele, mas não é ele.
- **Consequência para a W11 (inferência):** a palavra `round` da folha vai cair no mesmo `tgmath.h`. Quando a gramática acrescentar o valor ao X-macro de `gltfx_gfss_keyword`, o X-macro gera o enumerador com o próprio nome da palavra (`keyword.hpp:146-150`), e a palavra da folha vai precisar de identificador diferente do texto dela.

---

## 9. R1 a R11 de `docs/api-conventions.md`, uma a uma

- **R1 (retorno único `gltfx_rslt<T>`): cumprida pela exceção de desenho, que é decisão do líder.** O texto da R1 diz que toda função pública que pode falhar devolve `gltfx_rslt<T>`, e não traz exceção para desenho. A exceção é a decisão do líder de 19/09/2026, registrada em `frame_2d_report.hpp:8-11`: uma chamada de desenho não devolve nada, e o problema é relatado uma vez, no fim do quadro. Os dois métodos seguem essa exceção, como `draw_texture()` e `draw_atlas_image()`: devolvem `void`, e a recusa vai ao relatório do quadro. A primeira versão deste texto dizia "não se aplica, pelo precedente" e citava as linhas 9 a 12; a revisão r1 (item 6) corrigiu as duas coisas.
- **R2 (`[[nodiscard]]` estrutural): não se aplica.** Não há valor de retorno.
- **R3 (`noexcept` medido; a falha interna degrada): cumprida, com prova a nascer.** Os dois métodos são `noexcept`. A geometria (N2) e o ladrilho (N3) trabalham com tamanho fixo (nove pedaços e uma conta por eixo) e não alocam. Os vértices vão ao segundo buffer do lote, o do formato da moldura (seção 4). A falta de memória nesse buffer tem de degradar como no buffer comum, para `pieces_dropped_out_of_memory`, e isso fica como exigência para a N5. A prova é o portão `noexcept_alloc_test` em todo build.
- **R4 (campo ou código desconhecido nunca é comportamento indefinido): cumprida.** Um modo ou um espelho fora do enum é recusado como `unknown_option`. O padrão de cada campo tem sentido escrito: sem corte, sem largura, `stretch`, centro não desenhado. Fica um limite da linguagem e não da API: um `bool` com um byte que não é 0 nem 1 já é comportamento indefinido no código de quem o escreveu, antes de chegar aqui.
- **R5 (alocação e liberação do mesmo lado): cumprida.** Os quatro tipos são valores de cópia trivial, sem dono e sem ponteiro, e nada atravessa a fronteira com memória.
- **R6 (nome sem colisão): cumprida no Linux, por varredura, e no Windows, por leitura.** A seção 8 traz o método. A única colisão achada (`round`) foi trocada (Q-N1a).
- **R7 (formatação é vocabulário de token, nunca frase): cumprida.** O relatório do quadro não ganha token novo: os motivos de recusa e os nomes que `gltfx_draw_2d_refusal_name()` devolve são os que já existem. Os identificadores novos são outros: os enumeradores `stretch`, `repeat`, `rounded` e `space` de `gltfx_nine_patch_repeat`, e os nomes dos tipos e dos membros. São nomes de valor, sem texto que a biblioteca devolva ao consumidor, e passaram pela R6 (seção 8).
- **R8, R9 e R10 (callbacks e eventos de log): não se aplicam.**
- **R11 (memória emprestada é lida só durante a chamada): não se aplica a nenhum `span`, porque não há nenhum.** O `paint` vem por valor. O recibo do atlas é lido na chamada e nunca mais, como em `draw_atlas_image()`.

**CONTRACT.md:** quatro parâmetros em cada método, que é o teto (D-W8-354). Os corpos ainda não existem, e a conferência de linhas é das revisões da N2 à N7. Os identificadores seguem a GL-21 (inglês, `snake_case`, sem `m_`), que substitui o §6.1 do CONTRACT.

**GL-17:** um arquivo novo em `include/` (`nine_patch.hpp`), com um assunto só. Não há fragmentação: são quatro tipos que só existem juntos. Também não há monólito: o método fica com os outros desenhos, em `renderer_2d.hpp`.

**GL-19 (camadas):** `nine_patch.hpp` fica em `draw2d/`, ao lado de `texture_region.hpp`, de que ele depende, e não inclui nada do sistema operacional.

**GL-22:** os métodos são `noexcept`, e a recusa é relatório, não exceção.

**GL-26 (os contratos de versão):**
- o enum só cresce no fim;
- o layout fica congelado na N1: 32, 32, 72 e 128 bytes, e 120 bytes no do atlas, todos conferidos por `static_assert` na seção 11;
- os motivos e os contadores não mudam.

Depois da marca de versão, mudar o layout é quebra. O plano (Q9) sobe **B** para a moldura.

---

## 10. Divergências, pontos para o revisor e perguntas

### 10.1 Divergências entre o plano (ou a tabela) e o código

- **DIV-1: a lista de motivos do plano está incompleta.** O §6 do plano lista oito motivos para reusar. O código pede mais três, todos já existentes: `unknown_option` (6) e `pixel_position_out_of_range` (8), que o `draw_texture()` já recusa, e `too_many_vertices` (7), para o teto de ladrilhos. A regra do plano, "reusar os motivos que existem", continua cumprida, e nenhum número entra em disputa com o polígono (seção 6). Como o mesmo motivo passa a ter dois gatilhos, o comentário dele no relatório nomeia os dois (seção 2.4, ressalva do item 2 da revisão r1).
- **DIV-2: o vocabulário do CSS (Q4) inclui `round`, e `round` reprova na R6.** O texto usa `rounded`, pelo precedente da CRI-01. Era a pergunta Q-N1a, decidida por `rounded`.
- **DIV-3: o registro de propriedades ainda exclui `round` e `space`.** O id 63 de `docs/gfss-property-registry-v1.md:223` diz `stretch \| repeat`, "round/space fora". A emenda (a) da linha e a Q4 puseram os quatro modos. O enum C++ tem os quatro. O registro se emenda com a gramática, na W11 (Q3), e não nesta trilha. **Condição da revisão r1:** o registro é cânone que contradiz uma decisão corrente, e por isso a contradição vira item registrado no `TODO.md` antes da N1, e não fica só como nota para a W11. Este texto não toca o `TODO.md`; o main leva o item.
- **DIV-4: a linha da tabela ficou para trás das decisões.** `TODO.md:772` ainda diz "Gramática da propriedade e pintura na mesma fatia" e lista `R2D-PIXEL-SNAP` como pré-requisito. Esse pré-requisito veio da emenda (b). A Q3 tirou as duas coisas desta onda. Esta fatia não toca o `TODO.md` (proibido na ordem): fica para quem editar a tabela.
- **DIV-5: o plano não tem teto de ladrilhos.** A quantidade não tem limite natural (a conta está na seção 6). Era a pergunta Q-N3, decidida pelo teto de 65536.
- **DIV-6: a leitura recomendada tem um custo que o plano não lista na N5.** O plano diz que a regra de amostragem se decide no N0 e "nunca dentro desta fatia", e isso se cumpre. Mas a leitura A pede que a N5 leve ao programa os limites do pedaço, e o texto da N5 no plano não listava esse custo. O oráculo da N5 ("cada vértice enviado tem a posição e o texel que a fronteira compartilhada dá") ganha os limites do pedaço por ladrilho. **Condição da revisão r1:** o critério da N5 no plano se atualiza com esse custo antes de a N5 começar, e a conta de memória acompanha a leitura escolhida. **Fechada:** o líder decidiu a forma às 11:40 (formato só da moldura, seção 4), e a emenda do CTO das 11:41 ao §6.1 do plano (linha 232) soma ao critério da N5 o formato, o buffer e o programa da moldura e a conta de memória. A seção 6 traz a mesma conta.
- **DIV-7: o portão de citação só pega em parte a citação de teste que ainda não existe.** Por isso as linhas `Proved by:` entram em escada (seção 7), e a N5 não cita o teste de paridade da N6. O portão reprova o bloco que só cita teste inexistente, mas deixa passar essa citação quando o bloco cita também um teste que existe (sonda na seção 7). Isso diverge de `docs/api-conventions.md:7`, que diz que o portão reprova "a citation naming a test that does not exist in the inventory". É achado de ferramenta. Pela GL-32, a W9-B não abre item de processo, e ele fica para a INBOX, por quem puder escrever no `TODO.md`.
- **DIV-8: o filtro `pixel_art` não está nesta árvore.** A célula da N6 com esse filtro depende dele. Nesta árvore, `gltfx_texture_filter` só tem `nearest` e `linear` (`texture_2d_desc.hpp:21-33`). O filtro está no ramo do pixel art, que entra antes, pelas entradas da onda. **Condição da revisão r1:** a célula `pixel_art` da N6 depende do merge do filtro. A N6 não fecha sem ela, ou fecha como parcial, com a falta declarada.
- **DIV-9: o plano não fala de níveis reduzidos.** O texto declara o limite em vez de prometer (seção 4).
- **DIV-10 (N7-0): a página da wiki do atlas não conhece `draw_atlas_quad()`.** `docs/wiki/API-Texture-Atlas.md:213-220` manda usar `draw_texture()` com `region_of()` para "the other textured calls", e `:372-373` diz que as chamadas texturizadas, fora `draw_atlas_image()` e as duas de triângulos do atlas, recebem uma região, e não um recibo. Desde a A2 (`af1701ad`, 06/12), `draw_atlas_quad()` recebe o recibo, e a página não a cita: `git grep -n draw_atlas_quad -- docs/wiki` volta vazio. A lista de gêmeos da A0 tinha essa página (`docs/auditoria-api-atlas-draw.md:475`). Com a N7, `draw_atlas_nine_patch()` também recebe o recibo, e a frase de `:372-373` fica falsa para duas chamadas. A página não está nos arquivos da N7-0 nem nos da N7b: o main decide se a N7b a leva ou se ela vira item à parte.
- **DIV-11 (N7-0): dois comentários de `texture_atlas.hpp` deixam de fora as chamadas de triângulos do atlas.** A frase de `:58-60` ("A receipt is checked: draw_atlas_image() and draw_atlas_quad() refuse one...") e o comentário do `friend`, em `:218-219`, nomeiam só as duas chamadas da A2. As de triângulos, da A3, também conferem o recibo (`renderer_2d.hpp:891-906`) e também leem o interior do atlas (`src/draw2d/renderer_2d_facade_atlas.cpp:56-57` e `:71-72`). A lista de gêmeos da A0 marcou esses dois lugares só para a A2 (`docs/auditoria-api-atlas-draw.md:470` e `:472`), sem dizer por quê. As duas frases continuam verdadeiras, mas incompletas. O PR-8 propõe acertar as duas na mesma edição em que a N7 entra nelas.
- **DIV-12 (N7-0): o parêntese de prova dos irmãos promete um cruzamento que o teste deles não faz.** Os textos de `draw_atlas_image()` (`renderer_2d.hpp:748`) e de `draw_atlas_quad()` (`:790-791`) dizem que o `renderer_2d_impl_test` cruza cada par de motivos vizinhos. As tabelas desse teste passam um motivo de recibo só por linha (`tests/renderer_2d_impl_test.cpp:2194-2203` e `:2390-2398`), e por isso o par `region_other_atlas` × `stale_region` não se cruza ali: quem o decide é o atlas, ao ler o recibo, e o `texture_atlas_test` prova (seção 6). A promessa ao consumidor continua verdadeira; o que está largo é só o parêntese. A N7-0 não copia a largura (2.3), e acertar os dois irmãos fica com o main, porque `renderer_2d.hpp` só está nos arquivos da N7b para a moldura do atlas. O gêmeo da mesma família está no parêntese do `atlas_receipt_check_test` em `draw_atlas_quad()` (`:796-797`): ele diz "one case per reason, in this order", e o arquivo do teste confere `stale_region` (`tests/atlas_receipt_check_test.cpp:57`) antes de `region_other_atlas` (`:65`), sem cruzar os dois. A revisão de API da N7-0 achou o mesmo no texto da moldura (rodada 1), que deixou de dizer "in this order" e passou a dizer o que o teste confere.

### 10.2 Pontos para o revisor (escolhas do autor, reversíveis até o merge)

- **PR-1: o espelho reflete a moldura pronta.** O balão de fala da seção 5 é o caso que decidiu. A alternativa seria refletir só a origem e manter as larguras presas aos lados do destino. Com ela, o canto de 12 texels da ponta do balão iria parar numa coluna de 4.
- **PR-2: o fator do centro cai em 1 unidade por texel, como no CSS literal.** Isso tem uma consequência na moldura de três pedaços deitada com `repeat`: o ladrilho do centro fica com 1 unidade por texel no comprimento, qualquer que seja a escala das pontas. Com pontas ampliadas 4 vezes, o centro sai achatado, e o CSS faz o mesmo. A alternativa é tomar o fator do outro eixo quando o eixo próprio não tem nenhum, o que mantém a proporção do ladrilho e foge do CSS.
- **PR-3: a metade arredonda para cima no `rounded`.**
- **PR-4: a posição do `too_many_vertices` na ordem** (seção 6).
- **PR-5: a promessa de lote ("Frames of one texture ... share the draw call"). Fechado pela decisão do líder das 11:40.** A moldura tem formato de vértice, buffer e programa próprios, e por isso nunca divide a chamada de desenho com `draw_texture()`, nem com outra peça que não seja moldura, mesmo com a mesma textura. A seção 2.2 agora diz isso, e diz também que a moldura é pintada na mesma ordem que toda peça (camada, depois envio), a forma que `draw_texture()` já usa (`renderer_2d.hpp:547-548`). O lote vale só entre molduras de uma textura. As provas: no `renderer_2d_impl_test`, textura, moldura e textura em três chamadas de desenho, nessa ordem; na paridade da N6, a moldura entre duas texturas que a cobrem em parte, cada sobreposição com a cor de quem foi pintado por último.
- **PR-6: a junta entre o canto e a borda ladrilhada (inferência pela conta do filtro linear).** O lado do canto mistura o último texel dele com o primeiro da borda, e o lado da borda segura o primeiro texel. Na junta sobra um degrau de metade da diferença entre esses dois texels. Numa moldura desenhada para emendar, os dois são iguais, e o degrau some. A alternativa é segurar também o lado do canto no eixo ladrilhado, e o degrau fica inteiro.
- **PR-7: os nomes `patch` e `fill_center`.** `patch` foi escolhido porque `frame` confundiria com o quadro de desenho (`begin_frame()`, `gltfx_frame_2d_report`). `fill_center` foi escolhido porque o `fill` sozinho do CSS é também o nome de `std::fill`.

Os três pontos seguintes são da N7-0 (09/12/2026), e todos são reversíveis até o merge da N7b.

- **PR-8: as chamadas de triângulos do atlas entram nas duas frases de `texture_atlas.hpp` que a N7 já edita** (`:58-60` e `:218-219`; DIV-11). Com elas, as frases nomeiam todas as chamadas que conferem o recibo e leem o interior do atlas. O acréscimo não promete nada novo: a conferência do recibo pelos triângulos já está prometida em `renderer_2d.hpp:891-906`. A alternativa é deixá-las de fora, como a A3 deixou, e as frases novas nomeiam três chamadas, com a mesma lacuna. Se o revisor recusar, as duas frases ganham só `draw_atlas_nine_patch()`.
- **PR-9: a frase de que a moldura do atlas lê só a própria imagem** (2.3). O texto provisório dizia só "the pixels draw_nine_patch() gives from atlas.texture(), with atlas.region_of(paint.slot) as the region", e a promessa de não ler a imagem vizinha ficava implícita, pela margem da célula (`texture_atlas.hpp:27-33`). A frase nova a torna explícita, como `draw_atlas_image()` faz com "the whole image and nothing around it" (`renderer_2d.hpp:723-724`). A moldura não pode copiar essa frase, porque nem sempre desenha a imagem inteira: sem `fill_center`, o meio não sai. A prova é a célula G9, que a D-WP1-0395 já pedia como acréscimo de citação, e ela prova só no nível cheio, porque amplia quatro vezes. Nos níveis reduzidos, a frase só remete à regra do atlas: o `open()` exige margem de pelo menos 2^k, e com ela toda leitura da imagem, em todo nível até k, fica na própria célula (`texture_atlas.hpp:35-45`, MARGIN AND REDUCED LEVELS), o que o `atlas_cell_test` prova no próprio atlas (`:116-123`). A alternativa é tirar a frase e deixar a promessa só pela remissão a `draw_nine_patch()` e à margem da célula.
- **PR-10: a regra de lote ganha duas provas que a tabela G da ordem não lista.** O texto promete que molduras do mesmo atlas, uma depois da outra, dividem a chamada de desenho, e que a moldura nunca divide a chamada com uma peça que não é moldura, nem com uma imagem do mesmo atlas. É a regra de `draw_nine_patch()` (`renderer_2d.hpp:660-663`), provada lá por dois casos do `renderer_2d_impl_test` (`:674-678`). O parêntese da P-23 pede os mesmos dois casos para a moldura do atlas: duas molduras de um atlas numa chamada de desenho, com uma troca de textura; uma imagem do atlas, uma moldura e outra imagem, em três chamadas de desenho, nessa ordem. Os dois casos fecham uma lacuna da ordem, e não são enfeite: o §3.1 pede a regra de lote no texto, e nenhum caso de G1 a G10 a prova, porque a G2 compara os vértices, e não as chamadas de desenho. Tirar a frase do texto quebraria o §3.1, e escrevê-la só por remissão ("as a frame of draw_nine_patch() is") a deixaria sem prova própria. Somar os dois casos ao critério da N7b o deixa mais exigente, o que a GL-12 permite; o main confirma.

### 10.3 Perguntas ao líder, decididas em 06/12/2026, às 11:18

As quatro estão decididas, e a seção 2 traz as respostas. O texto exato de cada uma está no registro de decisões (`.trabalho/wpng1/decisoes-lider-0904b.md:120`). As opções ficam abaixo como foram apresentadas, com a recomendação primeiro.

A Q-N1b não ficou com a opção recomendada. Por isso, quatro trechos da seção 2 foram reescritos e voltam à revisão de API:
- a frase do centro em `THE NINE PARTS`, com a prova de paridade dela;
- o exemplo da moldura de três pedaços em `WHEN THE CUTS OR THE WIDTHS DO NOT FIT`;
- o comentário de `gltfx_nine_patch`, com as duas provas;
- o comentário e o valor padrão de `fill_center`, que passa a `false`.

As outras três ficaram com a recomendação, que a seção 2 já trazia.

- **Q-N1a (trava a N1): o nome do modo que o CSS chama de `round`.** **Decidida às 11:18:** *"rounded (Recomendado)"*.
  1. **`rounded` (Recomendado).** O nome `round` é uma macro da biblioteca C (`tgmath.h`), e o portão de nomes reprova. Foi o mesmo caso do fim de linha arredondado, que já se chama `rounded`. Fica a uma letra do CSS, e o comentário avisa que não arredonda cantos.
  2. `round_to_whole_tiles`: mais longo e sem ambiguidade nenhuma. Também passou limpo na varredura, assim como `tile_fit`, o nome do Godot.
- **Q-N1b (trava a N1): o centro da moldura vem desenhado por padrão?** **Decidida às 11:18:** *"Não, como o CSS"*, a opção 2, que não era a recomendada.
  1. **Sim (Recomendado).** A moldura deixada no padrão desenha o mesmo que uma imagem comum, e é o que o Godot (`draw_center`, padrão `true`, lido no XML da documentação), o SDL e o raylib fazem.
  2. Não, como o CSS. A moldura no padrão sai sem miolo, e quem quer o miolo liga a opção.
- **Q-N3 (trava a N3): o teto de ladrilhos por chamada.** **Decidida às 11:18:** *"Recusar acima de 65536 (Recomendado)"*.
  1. **Recusar acima de 65536 ladrilhos, com o motivo que já existe para vértices demais (Recomendado).** Mantém o fatiamento do plano. Subir o teto depois não quebra ninguém, mas baixar quebra. Uma moldura comum usa dezenas a centenas de ladrilhos (estimativa, não medida). Quem precisa de padrão fino em área grande passa do teto: um centro ladrilhado numa tela cheia de 1920 por 1080, com ladrilho de 4 por 4 pixels, dá 129600.
  2. Nenhum teto: a placa calcula o ladrilho pixel a pixel, como o Godot, com no máximo nove retângulos por moldura. Refaz a N3 e a N5, e seria porta de mão única, porque um teto não poderia voltar depois. Se a resposta da Q-N5 for 1, esta opção custa pouco a mais, porque o programa já vai conhecer os limites do pedaço. Serviria também à `R2D-TEXTURE-TILED` (`TODO.md:765`), que tem o mesmo problema (inferência).
  3. O teto dos triângulos, 2^32 vértices. Nenhum número novo, mas uma chamada pode pedir gigabytes antes de ser recusada.
- **Q-N5 (trava a N5): como ler "meio texel de recuo no ladrilho".** **Decidida às 11:18:** *"Segurar a borda (Recomendado)"*. A forma veio às 11:40, *"Formato só da moldura (Recomendado)"* (seção 4).
  1. **Segurar a borda de cada pedaço (Recomendado).** A moldura de pixel art ampliada por inteiro sai exata (2, 2, 2, 2 pixels por texel no dobro), e o filtro linear não cria costura. Custo: o programa de desenho passa a conhecer os limites de cada pedaço.
  2. Encolher a coordenada do ladrilho em meio texel em cada ponta. Não muda o programa de desenho, mas a pixel art ampliada no dobro sai deformada (1, 3, 3, 1 pixels por texel), e o filtro linear perde meio texel em cada ponta.

---

## 11. Verificação deste documento

- **Texto da seção 2 compilado só de sintaxe.** Os blocos `cpp` foram extraídos deste próprio arquivo por script para `.trabalho/tmp/ninepatch-n0/`. A 2.1 virou o cabeçalho `glintfx/draw2d/nine_patch.hpp`, numa pasta posta antes de `include/` no caminho de busca. A struct da 2.3 entrou num `namespace glintfx`, e os dois métodos, numa classe de prova. Tudo passou por `-fsyntax-only -std=c++23 -Wall -Wextra -Werror -pedantic` no GCC 16 e no Clang 23, junto de `renderer_2d.hpp` e `texture_atlas.hpp` reais. O `export.hpp`, que só existe no build, foi trocado por um de uma linha que define `GLINTFX_API` vazio. Essa compilação prova a sintaxe e a forma das declarações, não a ligação.
- **Layout conferido por `static_assert`, na mesma compilação:**
  - `gltfx_nine_patch_slices` e `gltfx_nine_patch_border_widths` com 32 bytes;
  - `gltfx_nine_patch` com 72 bytes: `slices` em 0, `border_widths` em 32, os dois modos em 64 e 65, `fill_center` em 66, com o valor padrão `false` conferido sobre `gltfx_nine_patch{}`;
  - `gltfx_nine_patch_paint` com 128 bytes: `region` em 0, `patch` em 40, `tint` em 112;
  - `gltfx_atlas_nine_patch_paint` com 120 bytes: `slot` em 0, `mirror` em 28, `patch` em 32, `tint` em 104;
  - todos de cópia trivial e de layout padrão;
  - o enum com base `std::uint8_t` e valores 0 a 3.
- **Formatação:** os blocos extraídos passaram por `clang-format --dry-run -Werror` com o `.clang-format` do projeto (base LLVM, recuo 4, 100 colunas). Os métodos foram conferidos dentro de uma classe, com o recuo que têm no cabeçalho real.
- **As conferências morderam quando deviam (GL-40).** A mesma compilação, com 127 bytes no lugar de 128 numa asserção, reprovou com `static assertion failed`. A asserção do padrão de `fill_center`, invertida, também reprovou. Uma cópia do cabeçalho com um campo mal recuado reprovou no `clang-format`.
- **Rodada 2:** a extração, a compilação, as asserções e o `clang-format` rodaram de novo sobre o texto desta versão, todos com código 0. A sonda do portão de citação, refeita, deu os sete blocos da seção 7. A conta de memória da seção 6 foi refeita por script.
- **Varreduras da R6:** os números e o método estão na seção 8. As saídas ficaram em `.trabalho/tmp/ninepatch-n0/`, que se limpa depois do uso, e por isso os números estão copiados aqui.
- **Este documento não tem código de `src/`, `include/` nem `tests/`.** Cada commit desta fatia traz só este arquivo, posto no stage pelo caminho.
- **Portões de documento:** rodados por `tools/preci.sh --changed --since b0bdb762`, na fila do projeto, com o código de saída lido de arquivo. `b0bdb762` é a base do ramo, que era o `main` quando a fatia abriu. O `main` andou para `ab28ca31` durante a fatia, e com ele à frente o `--since main` passa ao modo completo, que refaz o build com dois compiladores e a suíte inteira para mudar um `.md`. Antes da rodada verde, o `build-preci` desta árvore nova foi compilado pela mesma fila. O seletor diz que não precisa de build quando só muda texto, mas seleciona cinco testes `consume` que leem o build.

**A verificação da N7-0 (09/12/2026), refeita sobre os blocos reescritos.** Os scripts e as saídas ficaram em `.trabalho/w9b/n7-logs/`, fora do repositório, e por isso os números estão copiados aqui.
- **Extração e sintaxe.** Um script extrai deste arquivo os dois blocos `cpp` da 2.3 e os oito blocos `text` da 2.3 à 2.5. O tipo entrou num `namespace glintfx`, depois de `texture_atlas.hpp` e `nine_patch.hpp` reais, e o método, numa classe de prova, depois de `renderer_2d.hpp` real. Os dois passaram por `-fsyntax-only -std=c++23 -Wall -Wextra -Werror -pedantic` no GCC 16.2.1 e no Clang 23.1.6, com código 0. O `export.hpp` foi trocado pelo de uma linha, como no N0.
- **Layout, na mesma compilação:** `gltfx_atlas_nine_patch_paint` com 120 bytes, `slot` em 0, `mirror` em 28, `patch` em 32 e `tint` em 104, de cópia trivial e de layout padrão.
- **Formatação:** os dois blocos passaram por `clang-format --dry-run -Werror` (clang-format 23.1.6, com o `.clang-format` do projeto), com código 0. O método foi conferido dentro de uma classe, com o recuo que tem no cabeçalho.
- **Largura dos blocos `text`:** a linha mais larga dos oito tem 100 colunas, e é a primeira linha de `texture_atlas.hpp:21`, que não muda. O script reprova acima de 100.
- **Sonda do portão de citação.** Os dois blocos `cpp` passaram pela função pura do portão, `scan_claims()`, com o inventário real de nomes de teste desta árvore (`tests/tools/check_claim_citations.py:344` e `:757`). Resultado: dois blocos varridos, dois resolvidos por teste citado, nenhum sem resolução. Por causa da DIV-7 (o portão aceita o bloco pelo primeiro nome válido), os quatro nomes citados foram conferidos um por um contra o inventário, que tem 2686 nomes: `texture_atlas_facade_test`, `renderer_2d_impl_test`, `atlas_receipt_check_test` e `draw2d_texture_parity_test` existem.
- **A conta de memória da seção 6:** `sizeof(frame_quad)` medido por `static_assert` contra 112 numa compilação de prova fora do repositório (o repositório não tem essa asserção), no GCC e no Clang, junto das partes (32, 48, 16 e 16 bytes) e do vértice da moldura (52 bytes). A conta dos três lugares e das duas convivências saiu de script.
- **A prova da lista da parte 1, sobre o `880364d7`:** 20 métodos em `renderer_2d.hpp` e 20 nomes na lista de `WHAT A "PIECE" IS`, sem diferença (seção 2.4, item 1).
- **As conferências morderam quando deviam (GL-40):**
  - 119 bytes no lugar de 120 reprovou com `static assertion failed`;
  - 111 bytes no lugar de 112, na conta de memória, reprovou igual;
  - uma linha do método com dois espaços a mais de recuo reprovou no `clang-format`;
  - uma linha de bloco `text` esticada a 101 colunas reprovou no script;
  - um nome de teste com duas letras trocadas no bloco do tipo saiu sem resolução na sonda do portão.
- **Portões de documento:** `tools/preci.sh --changed --since 880364d7`, pela fila `pesado3`, antes de cada commit da N7-0, com o código de saída lido de arquivo: código 0 em todas as rodadas. A cada mudança dos blocos, a extração, as duas compilações, o `clang-format` e a sonda do portão rodaram de novo, todos com código 0.
