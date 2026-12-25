<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->
<!-- Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md -->

# Auditoria de API: DRAW-ATLAS-QUAD e DRAW-ATLAS-TRIANGLES, desenho a partir de um recibo do atlas (A0)

**Natureza:** texto candidato, ainda não publicado. Esta fatia (A0) não toca `include/`, `src/` nem `tests/`. O texto da seção 3 entra no repositório só quando as fatias A2 e A3 publicarem as linhas dele, cada linha com o teste que a prova.
**Data:** 06/12/2026.
**Plano:** `.trabalho/w9b/plano-abertura-w9b.md` (caminho relativo à raiz do projeto, fora do repositório). Seções usadas: §4.3 (as fontes do atlas), §4.4 (o piso de queixas, declarado não atingido para o atlas), §5, perguntas Q7 e Q8 (linhas 199 a 203), §6 (regras comuns a toda fatia) e §6.2 (as fatias A0 a A4 e os critérios de pronto).
**Decisão do líder:** 06/12/2026, 08:40, texto exato *"As três como propostas (Recomendado)"*. Pela ordem do main que abriu esta fatia, ela aprova a opção (1) da Q7 e a opção (1) da Q8 do plano, e a moldura a partir do atlas fica na fatia N7 da trilha da moldura, fora deste documento. A decisão ainda não tem número no `DECISOES_AUTONOMAS.md`: quem a numera é o main, e esta fatia não toca aquele arquivo.
**Decisão do CTO:** 06/12/2026, 09:48, Caetano (CTO), em `.trabalho/w9b/decisao-cto-atlas-p1.md` (fora do repositório), sobre a primeira versão deste documento (commit `5573cf09`): a pergunta P-1 fica decidida na forma A (seção 3.5), a camada conta nos quatro parâmetros, e as quatro divergências que o autor declarou ficam aceitas, com as condições da seção 7.1. Sem número de decisão: quem numera é o main. A forma é porta de mão única e fica marcada para a ratificação do líder no OK de merge da parte.
**Decisão do líder sobre a chamada vazia:** 06/12/2026, 11:18, texto exato *"Deixar rastro (Recomendado)"*, sobre a saída 1 do item 3 da revisão r2 (`.trabalho/w9b/revisao-api-atlas-r2.md`, fora do repositório). Pela ordem do main que a trouxe a esta fatia: "A chamada vazia com recibo que não é o atual passa a contar uma recusa no relatório do quadro, pelo motivo que já existe para recibo velho", e a prova passa a ser um teste de contador, em que o recibo velho numa chamada vazia sobe aquele contador e o recibo atual não conta nada, com os dois lados nomeados (T6 da seção 4.2). O que este documento completa por leitura própria está marcado como INFERÊNCIA na nota da seção 3.4. Sem número de decisão: quem numera é o main.
**Itens:** `DRAW-ATLAS-QUAD` e `DRAW-ATLAS-TRIANGLES` (`TODO.md`, linhas 780 e 781): porta de mão única, função pública nova, com pesquisa e revisão de API antes (D-W8-1225, D-W8-1059).
**Autor:** `tech-lead`. **Revisor da API:** `software-architect` (plano §6: revisão de API dedicada, em até duas rodadas). Autor e revisor são distintos (GL-12).
**Ramo e árvore:** ramo `w9b-atlas-draw`, árvore `.trabalho/w9b/atlasdraw`, base `b0bdb762` (`main`).
**Molde de forma:** `docs/auditoria-api-fill-polygon.md`, que está no ramo `w9b-fill-polygon` (commit `fd73355d`) e não em `main`.
**Cabeçalhos lidos desta árvore:** `include/glintfx/draw2d/renderer_2d.hpp` (as declarações antecipadas, linhas 112 a 115; `draw_texture`, linha 532; `draw_texture_quad`, linha 566; `draw_atlas_image`, linha 606; `fill_textured_triangles` e `fill_indexed_textured_triangles`, linhas 648 a 712), `draw2d/texture_atlas.hpp`, `draw2d/texture_region.hpp`, `draw2d/frame_2d_report.hpp` (o enum `gltfx_draw_2d_refusal` até o valor 15), `core/atlas_allocator.hpp` (`gltfx_atlas_rect` e `gltfx_atlas_slot`, linhas 104 a 117) e `core/image_view.hpp`. Para a ordem das recusas, também `src/draw2d/renderer_2d_facade_atlas.cpp`, `src/draw2d/renderer_2d_impl_textures.cpp` e `src/draw2d/texture_atlas_cells.cpp`.

---

## 1. Veredito

**Pendente do revisor de API, só na seção 3.4.** A revisão r2 aprovou os itens 1, 2, 4 e 5 da r1 e reprovou o 3, a chamada vazia; o líder escolheu a saída em 06/12/2026, às 11:18 (cabeçalho), e a 3.4 volta a uma revisão. O autor não aprova a própria API.

- **`draw_atlas_quad` (seção 3.2): texto firme**, pronto para a revisão.
- **`fill_atlas_triangles` e `fill_indexed_atlas_triangles` (seções 3.3 e 3.4): texto firme desde a decisão do CTO de 06/12/2026, 09:48, que escolheu a forma A da P-1 (seção 3.5).** A chamada com índice, escrita como o plano a desenhou, teria cinco parâmetros (o atlas, o recibo, os vértices, os índices e a camada), e o limite é quatro, com a camada contada (GL-17; D-W8-354). Na forma A, o recibo vai junto com os vértices em `gltfx_atlas_triangles`, e as duas chamadas ficam com três e quatro parâmetros.
- **O documento vai inteiro à revisão de API**, o quad e os triângulos. A A3 deixa de esperar pela forma e continua dependendo da A1.

---

## 2. O que a comunidade pede, e o que esta API atende (piso de 10 queixas)

O plano declarou, no §4.4, que a pesquisa do atlas reuniu 3 queixas e não chegou ao piso de 10 (emenda de 13/10/2026 citada na GL-34, `GODS_LAWS.md`, linha 1136). Esta seção completa a pesquisa.

### 2.1 Regra de contagem

Uma queixa conta quando as três condições valem: (1) a página foi aberta e lida, e não só descrita pelo resumo de uma busca; (2) quem reclama é um usuário com um problema real ou um pedido, e não um mantenedor anunciando trabalho; (3) uma cláusula do texto candidato da seção 3 atende a queixa, e a cláusula está citada na linha. Página que não abriu, ou que só o resumo da busca descreve, fica como INDÍCIO e não conta.

### 2.2 As queixas contadas

| # | Fonte (data, autor) | A queixa, em uma linha | Pergunta | A cláusula que atende |
|---|---|---|---|---|
| 1 | SDL Discourse, ["Am I using SDL_RenderGeometry correctly?"](https://discourse.libsdl.org/t/am-i-using-sdl-rendergeometry-correctly/32995) (06/10/2021, thd79) | Um trapézio feito de dois triângulos mostra a imagem quebrada na diagonal, porque a leitura é afim em cada triângulo. Na mesma conversa, um mantenedor lembra que triângulos permitem "more precise cuts for atlas textures". | Q7 | `draw_atlas_quad` lê a imagem com a interpolação projetiva de `draw_texture_quad` (3.2) |
| 2 | SDL Discourse, ["Suggestion for SDL3 - RenderTextureQuad"](https://discourse.libsdl.org/t/suggestion-for-sdl3-rendertexturequad/55883) (09/12/2024, thelastninja) | Pede uma chamada de quatro cantos livres com perspectiva: "have not found a way to avoid distortion". | Q7 | a mesma (3.2) |
| 3 | sokol_gp, [issue #11](https://github.com/edubart/sokol_gp/issues/11) (23/07/2022, kariem2k) | Espelhar um retângulo com textura exige altura negativa mais um deslocamento em Y, um truque. | Q7 | o espelho com nome em `gltfx_atlas_paint`, aplicado dentro da imagem (3.2) |
| 4 | SDL Discourse, ["Flip sprites using SDL_RenderGeometry"](https://discourse.libsdl.org/t/flip-sprites-using-sdl-rendergeometry/36751) (07/06/2022, jackji), que virou a [issue #5768](https://github.com/libsdl-org/SDL/issues/5768) | Espelhar um sprite trocando as coordenadas de textura dos cantos não desenhava nada no renderizador de software: o atalho que tratava dois triângulos como um retângulo não previa a inversão. | Q7, só o quad | o espelho com nome do quad (3.2). **Para os triângulos é um aviso, não atendimento:** lá o espelho é a ordem invertida dos texels, exatamente o que quebrou no SDL, e por isso a ordem invertida ganha prova própria em A3 (seção 4.2, linha T7) |
| 5 | Godot Forum, ["How to use the AtlasTexture2D with Polygon2D"](https://forum.godotengine.org/t/how-to-use-the-atlastexture2d-with-polygon2d/39802) (27/12/2023, ughuuu) | As coordenadas de textura de um polígono não seguem a região do atlas; a saída foi um shader que o próprio autor chama de "hard-codey". | Q8 | o texel em coordenada da imagem, que a biblioteca traduz para a célula (3.4) |
| 6 | Godot, [issue #33855](https://github.com/godotengine/godot/issues/33855) (aberta em 24/11/2019 e ainda aberta) | Em malhas, "the whole AtlasTexture is used instead of the selected Region"; ainda relatada em 2024 com QuadMesh e BoxMesh. | Q8 | a mesma (3.4) |
| 7 | Defold Forum, ["How understand atlas coordinates"](https://forum.defold.com/t/solved-how-understand-atlas-coordinates/82391) (18/02/2026, boruok) | Para pôr a imagem de um atlas numa malha, o usuário escreveu à mão a conta das coordenadas (uma função `find_uvrect`); a resposta da equipe: "could definitly be in the defold API". | Q8 | a mesma (3.4) |
| 8 | sokol_gp, [issue #15](https://github.com/edubart/sokol_gp/issues/15) (17/11/2022, creikey) | Artefatos na borda dos sprites de um atlas; a resposta do mantenedor é deixar um vão transparente entre os sprites. | as duas | a extrusão da célula (`texture_atlas.hpp`, THE CELL), que as chamadas novas leem como as que já existem: a amostra que passa da borda lê a cor da própria imagem, nunca a do vizinho e nunca uma borda transparente (prova em pixel em A4) |
| 9 | html5gamedevs, ["Problem with PIXI rope and texture packer spritesheet"](https://html5gamedevs.com/topic/42116-problem-with-pixi-rope-and-texture-packer-spritesheet) (29/01/2019, Scypion) | Uma malha (rope) sobre um spritesheet mostra a cor do vizinho; o mantenedor responde que o shader "does not account for texture borders inside the atlas", e o caso se resolve com extrusão. | Q8 | a extrusão, e a recusa do texel fora da imagem: um triângulo lê só a célula da sua imagem (3.4, recusa 7) |
| 10 | three.js Forum, ["Texture atlas custom UV mapping causing artifacts/bleed at edges"](https://discourse.threejs.org/t/texture-atlas-custom-uv-mapping-causing-artifacts-bleed-at-edges/16961) (09/07/2020, JoeyMorani) | Geometria com coordenadas de textura próprias sobre um atlas sangra nas bordas; a resposta lembra que o modo de borda da textura não isola as regiões de um atlas, e a margem resolve. | Q8 | a mesma do #9 |
| 11 | SDL Discourse, ["Sprite sheet overlap when using hardware textures"](https://discourse.libsdl.org/t/sprite-sheet-overlap-when-using-hardware-textures/21150) (07/01/2015, Dark_Oppressor) | Letras pequenas de uma folha mostram pedaços das vizinhas, mesmo com o filtro do vizinho mais próximo; a saída aceita foi uma borda de um pixel em volta de cada quadro. | as duas | a extrusão da célula |
| 12 | Dear ImGui, [issue #8466](https://github.com/ocornut/imgui/issues/8466) (aberta em 05/03/2025 pelo mantenedor; a queixa é do usuário rodrigorc) | Depois de o atlas ser refeito, "the rects are invalidated, but my code can't know that"; o mantenedor planeja "pack both index and atlas "generation" in that identifier". | as duas | o recibo conferido na chamada, que já carrega a geração: `region_other_atlas` e `stale_region` (3.2 e 3.4) |

**Divisão por pergunta:** Q7, o quad, 4 queixas (#1 a #4); Q8, os triângulos, 5 queixas (#5, #6, #7, #9 e #10); as duas, 3 queixas (#8, #11 e #12).

### 2.3 Uma queixa que a decisão recusa de propósito

| Fonte (data, autor) | A queixa | Estado |
|---|---|---|
| Godot Forum, ["Proper way to tile AtlasTextures?"](https://forum.godotengine.org/t/proper-way-to-tile-atlastextures/109742) (02/05/2025, Skar) | Repetir um ladrilho de 16 x 16 de uma folha pela tela inteira; a resposta aceita: "It's not possible to tile an `AtlasTexture`". | **Não atendida, por decisão.** O texel fora da imagem é recusado, nunca repetido (Q8, opção (1); a mesma regra dos triângulos de textura, D-W8-672). Quem precisa repetir desenha uma peça por repetição. A repetição em mosaico dentro de uma região de atlas tem linha própria, `R2D-TEXTURE-TILED` (`TODO.md`, linha 765, W9-B, pendente). |

### 2.4 Abertas e não contadas

- raylib, [issue #5142](https://github.com/raysan5/raylib/issues/5142) (24/08/2025, MilesVII): os triângulos com textura de um mapa de ladrilhos saíam corrompidos depois da troca de textura no lote. É defeito de implementação do raylib, não pedido de forma de API: parcial, não conta.
- raylib, [discussion #1612](https://github.com/raysan5/raylib/discussions/1612) (25/02/2021, HoutarouOreki; seguimento de KacperKotlewski em 21/03/2021): o mantenedor responde que "raylib does not provide any direct function to map a texture into a triangle", e o seguimento pede coordenadas de atlas numa malha 3D. É 3D, e o pedido de atlas ficou sem resposta: parcial, não conta.
- SDL, [issue #13396](https://github.com/libsdl-org/SDL/issues/13396) (20/07/2025, DctrNoob): o renderizador de software tratava errado coordenadas de textura fora de [0, 1] no modo de borda CLAMPED. É evidência a favor da recusa do texel fora (o mesmo pedido deu resultados diferentes em dois caminhos da mesma biblioteca), não queixa de atlas: não conta.
- sokol, [PR #1010](https://github.com/floooh/sokol/pull/1010) (14/03/2024, elloramir): o atlas de fontes do Dear ImGui é refeito a cada fonte nova. É evidência de que a posição dentro de um atlas muda, não queixa: não conta.
- Unity, a documentação de [`Font.textureRebuilt`](https://docs.unity3d.com/ScriptReference/Font-textureRebuilt.html): depois de refeita a textura, "previous UV coordinates from the Font will no longer be valid". Evidência, não queixa: não conta.

### 2.5 INDÍCIO: só por resumo de busca, ou página que não abriu (não contados)

- Os dois rastreadores que o plano cita no §4.3: [UE-96261](https://issues.unrealengine.com/issue/UE-96261), que respondeu HTTP 403, e a [página do Unity](https://issuetracker.unity3d.com/issues/sprite-packer-does-not-repack-atlas-when-sprite-meshes-are-changed-with-sprite-dot-overridegeometry), que respondeu "Page not found". O plano não lista quais são as suas 3 queixas; pela leitura do §4.3 dele (INFERÊNCIA), são esses dois rastreadores e o pedido de um quadrilátero livre no fórum do SDL, que aqui foi aberto e é a #2 da tabela 2.2. Os dois rastreadores ficam como INDÍCIO.
- Stack Overflow: a ferramenta de busca recusa o domínio `stackoverflow.com` (erro 400, "not accessible to our user agent"), e a de leitura também. As perguntas [2986379](https://stackoverflow.com/questions/2986379) e [25945930](https://stackoverflow.com/questions/25945930) apareceram só em resumo, com o título não conferido. Uma busca restrita a `gamedev.stackexchange.com`, feita uma vez, não devolveu nenhum resultado.
- Também só em resumo de busca: as conversas do LÖVE sobre malha e quad, a issue #81627 do Godot, a issue #116815 do Flutter, e as conversas sobre repetição dentro de um atlas nos fóruns do Khronos, do Unity e do Unreal.

### 2.6 Como outras bibliotecas passam a textura, os vértices e os índices (insumo da P-1)

- **SDL3, `SDL_RenderGeometry`** ([wiki](https://wiki.libsdl.org/SDL3/SDL_RenderGeometry); [`SDL_Vertex`](https://wiki.libsdl.org/SDL3/SDL_Vertex)): uma função só, `(renderer, texture, vertices, num_vertices, indices, num_indices)`; os índices são opcionais ("if NULL all vertices will be rendered in sequential order"); a coordenada de textura é "Normalized texture coordinates", da textura passada. Não há região nem recibo: o atlas fica por conta do usuário.
- **libGDX, `PolygonRegion`** (comentário de documentação de [`PolygonRegion.java`](https://raw.githubusercontent.com/libgdx/libgdx/master/gdx/src/com/badlogic/gdx/graphics/g2d/PolygonRegion.java), lido depois de conferida a licença): um objeto agrupa a região (que "can come from an atlas"), os vértices e os triângulos (os índices), e os vértices vêm em "2D polygon coordinates in pixels relative to source region". É a mesma coordenada da Q8, e é o agrupamento da região com a geometria.
- **raylib:** não há chamada de triângulo com textura; o mantenedor manda usar o `rlgl` direto (discussion #1612, acima).

### 2.7 Licenças e o que foi lido (GL-29)

Nenhum código de outra biblioteca foi copiado, ligado ou clonado. O que foi lido: páginas de fórum, de issue e de documentação, e um comentário de documentação do libGDX.

| Biblioteca | Licença | Conferida | O que foi lido |
|---|---|---|---|
| SDL3 | zlib | já listada no plano | fórum, issues e wiki |
| raylib | zlib/libpng | já listada no plano | issue e discussion |
| sokol e sokol_gp | MIT | sokol_gp conferida nesta fatia (`LICENSE`); sokol já listada no plano | issues e um PR |
| Godot | MIT | já listada no plano | fórum e issue |
| Dear ImGui | MIT | conferida nesta fatia (`LICENSE.txt`) | issue |
| libGDX | Apache 2.0 | conferida nesta fatia (`LICENSE`), antes de abrir o arquivo de código | o comentário de documentação de `PolygonRegion.java` |
| Defold | Defold License 1.0 | conferida nesta fatia | fórum |
| PixiJS, three.js, Unity | não conferida | não se aplica: nenhum código lido | fórum e documentação |

### 2.8 Resultado

**Piso atingido: 12 queixas contadas, cada uma atendida por uma cláusula do texto candidato.** Sem a #4, que só o quad atende, são 11. A queixa da seção 2.3 é recusada de propósito, e o item que a trata é outro. As três formas da P-1 (seção 3.5) atendem as mesmas 12 queixas: a diferença entre elas é de forma, e nenhuma queixa achada separa uma da outra. Não houve busca dedicada à forma; a prior art da seção 2.6 é o insumo dela.

---

## 3. Texto candidato do cabeçalho

### 3.1 `include/glintfx/draw2d/renderer_2d.hpp`: as declarações antecipadas (linhas 112 a 115)

Hoje:

```cpp
// draw_atlas_image() takes these two; <glintfx/draw2d/texture_atlas.hpp> declares them.
class gltfx_texture_atlas;
struct gltfx_atlas_paint;
```

Candidato (forma A da P-1, decidida; a A2 troca o comentário, e a A3 acrescenta a terceira linha):

```cpp
// The calls that draw from an atlas take these; <glintfx/draw2d/texture_atlas.hpp> declares them.
class gltfx_texture_atlas;
struct gltfx_atlas_paint;
struct gltfx_atlas_triangles;
```

### 3.2 `include/glintfx/draw2d/renderer_2d.hpp`: `draw_atlas_quad` (A2), logo depois de `draw_atlas_image`

```cpp
    // Draws the image of the receipt `paint.slot` (texture_atlas.hpp) into a free quadrilateral,
    // multiplied by `paint.tint`, the whole image and nothing around it, with the PROJECTIVE
    // interpolation of draw_texture_quad(): the pixels draw_texture_quad() gives from
    // atlas.texture() and atlas.region_of(paint.slot) with the same mirror and tint. The corner
    // roles of gltfx_quad_world say where the top-left of the image lands. Mirroring is applied
    // inside the image, not to the corners, wherever in the atlas its cell is. Include
    // <glintfx/draw2d/texture_atlas.hpp> to call it. Refused as ONE piece, counted in the
    // report, never an exception, for the first of these reasons, in this order:
    //   - not_a_number, then infinite: a value of a corner or of the tint that is not a finite
    //     number;
    //   - unknown_option: the mirror is a value outside its enumeration;
    //   - texture_not_open: the atlas was moved from;
    //   - texture_other_renderer: the atlas was opened on another renderer;
    //   - region_other_atlas: another atlas handed the receipt out (its owner is not 0 and not
    //     the atlas's), as draw_atlas_image() says in full;
    //   - stale_region: the receipt is not current (its owner is 0, or its rect, id and
    //     generation are not those of a cell in use now), as draw_atlas_image() says in full;
    //   - degenerate_quad: the corners do not define a projective mapping, decided as for
    //     draw_texture_quad();
    //   - pixel_position_out_of_range: the batch transform takes a corner outside the range the
    //     drawing program can scale, as for fill_rect.
    // The receipt is read at this call. Nothing reads it again: a piece kept before
    // release_slot() stays in the frame, and shows what the texture holds when the batch is sent
    // (texture_atlas.hpp, NOT A BARRIER). A kept piece is painted, counted and sent as a piece of
    // draw_texture_quad() on atlas.texture() is: right after a textured piece of the same atlas,
    // with nothing between them, it shares that piece's draw call and texture switch.
    // Proved by: renderer_2d_impl_test (each reason in this order, each pair of neighbours
    // crossed, over a fake GL; each reason's own counter, once, and nothing painted; the vertices
    // sent, byte for byte, those of draw_texture_quad() over atlas.texture() and region_of() for
    // each of the four mirrors and a tint, in a cell that does not start at the origin; the
    // layer; a piece kept before release_slot() sent at the flush; an image and a quad of one
    // atlas, one after the other, in one draw call with one switch).
    // Proved by: atlas_receipt_check_test (the check of the receipt this call shares with
    // draw_atlas_image(): one case per reason, in this order).
    // Proved by: draw2d_atlas_draw_parity_test (on a real context: the quad of an atlas equal,
    // pixel by pixel, to draw_texture_quad() over the same region; a stale receipt paints
    // nothing).
    GLINTFX_API void draw_atlas_quad(const gltfx_texture_atlas &atlas, gltfx_atlas_paint paint,
                                     gltfx_quad_world corners,
                                     gltfx_draw_layer layer = {}) noexcept;
```

As três linhas `Proved by:` entram com a fatia que cria o teste delas: a do `renderer_2d_impl_test` e a do `atlas_receipt_check_test` em A2 (o segundo nasce em A1, com o nome que o implementador medir), e a do `draw2d_atlas_draw_parity_test` só em A4. O portão de citação (`tests/tools/test_name_inventory.py`) reprova o nome de teste que ainda não existe. A cláusula "wherever in the atlas its cell is" vale só com o caso da célula que não começa na origem (Q2 da seção 4.2): se esse caso não fechar na A2, a cláusula sai do cabeçalho, e o caso nunca se afrouxa.

### 3.3 `include/glintfx/draw2d/texture_atlas.hpp`: `gltfx_atlas_triangles` (A3, forma A da P-1, decidida), logo depois de `gltfx_atlas_paint`

```cpp
// What fill_atlas_triangles() and fill_indexed_atlas_triangles() (renderer_2d.hpp) draw: the
// receipt of one image of the atlas, and the vertices of the triangles, whose texel coordinates
// are in texels of THAT image (renderer_2d.hpp says how they are read). The vertices are read
// only during the call that receives this value, and never kept (docs/api-conventions.md R11).
struct gltfx_atlas_triangles {
    gltfx_atlas_slot slot{};
    std::span<const gltfx_textured_vertex_2d> vertices{};
};
```

O cabeçalho passa a incluir `<span>` direto (hoje o recebe por `core/image_view.hpp`). Forma medida, seção 8: 48 bytes, alinhamento 8, `slot` no deslocamento 0 e `vertices` no 32, com 4 bytes de enchimento entre eles. Pela decisão do CTO, essa forma entra no congelamento da A3. O precedente em `main` de uma struct pública que empresta um `std::span` é `gltfx_image_view` (`core/image_view.hpp`, linha 56), cujo comentário cita a R11 da mesma forma.

### 3.4 `include/glintfx/draw2d/renderer_2d.hpp`: os triângulos do atlas (A3, forma A da P-1, decidida), logo depois do par de triângulos com textura

Nota (06/12, A3): o parâmetro `triangles` virou `atlas_triangles` em todo este texto e na API, por mudança mecânica de nome. Motivo: o portão noexcept casava o nome `triangles` com o contentor `piece_list::triangles` e reprovava `add_textured_triangles()`; o tipo não mudou.

```cpp
    // Filled triangles textured from the image of the receipt `atlas_triangles.slot`
    // (texture_atlas.hpp), each vertex with its own position (world space, like fill_triangles),
    // tint and texel coordinate (gltfx_textured_vertex_2d, texture_region.hpp). The texel
    // coordinate is in texels of the IMAGE, not of the atlas: texel (0, 0) is the top-left
    // corner of the image, as fill_textured_triangles() says with the image in place of the
    // texture, so the center of its first texel is (0.5, 0.5) and (width, height) of the image
    // is its bottom-right corner, wherever in the atlas its cell is. The library moves each
    // coordinate into the cell, adding the top-left corner of atlas.region_of(atlas_triangles.slot):
    // the vertices sent are those fill_textured_triangles() sends for atlas.texture() with the
    // coordinates so moved. There is no mirror field: to mirror the image, write the texel
    // coordinates mirrored. `atlas_triangles.vertices` and `indices` are read only during this call
    // (docs/api-conventions.md R11). `fill_atlas_triangles` reads the vertices in order, three
    // at a time; `fill_indexed_atlas_triangles` reads each three indices as three vertices of the
    // span (two names, as fill_textured_triangles and fill_indexed_textured_triangles). Include
    // <glintfx/draw2d/texture_atlas.hpp> to call them.
    //
    // One call is one piece. An empty call (no vertices, or no indices) paints nothing and sends
    // nothing, and only its receipt is checked, at the call: texture_not_open if the atlas was
    // moved from, then region_other_atlas, then stale_region, as below, and never the renderer
    // the atlas was opened on. If one of them applies, the empty call is one piece, refused for
    // that reason and counted in the counter a call with vertices uses for it; if none applies,
    // it is not a piece and counts nothing. Any other call is refused WHOLE, counted once in the
    // report, never an exception, for the first of these reasons, in this order:
    //   1. more than 2^32 vertices, which a 32-bit index cannot address: too_many_vertices;
    //   2. a vertex count (no indices) or an index count that is not a multiple of three:
    //      count_not_multiple_of_three;
    //   3. an index that is not a vertex of this span: index_out_of_range;
    //   4. a NaN in any position, tint or texel coordinate: not_a_number; then an infinity in any
    //      of them: infinite;
    //   5. texture_not_open (the atlas was moved from), then texture_other_renderer (the atlas
    //      was opened on another renderer);
    //   6. region_other_atlas, then stale_region: the receipt, as draw_atlas_image() says;
    //   7. a texel coordinate outside 0..width by 0..height of the image (its edges are inside):
    //      region_out_of_range. The coordinate is checked as it was written, before it is moved
    //      into the cell. A coordinate past an edge is refused, never clamped nor repeated, so a
    //      triangle reads only the cell of its own image (texture_atlas.hpp, THE CELL);
    //   8. a position that the batch transform turns into a pixel coordinate larger in magnitude
    //      than about 1.7e38, where the vertex program would overflow: pixel_position_out_of_range.
    // The receipt is read at this call. Nothing reads it again: a piece kept before
    // release_slot() stays in the frame, and shows what the texture holds when the batch is sent
    // (texture_atlas.hpp, NOT A BARRIER). A piece of these calls is painted, counted and sent as a
    // piece of fill_textured_triangles() on atlas.texture() is: right after a textured piece of
    // the same atlas, it is drawn in the same draw call.
    // Proved by: renderer_2d_impl_test (each reason in this order but too_many_vertices, over a
    // fake GL, in a cell that does not start at the origin: a texel at each corner of the image
    // accepted, and one ulp past each edge refused; the vertices sent, byte for byte, those of
    // fill_textured_triangles() over atlas.texture() with the coordinates moved, texels in
    // reverse order on each axis included; an empty call under each of the two names, sending
    // nothing: with a stale, a default or another atlas's receipt, or a moved-from atlas, one
    // piece refused and counted in the counter of its reason, or outside the frame when none is
    // open, and an atlas of another renderer with a stale receipt counted as stale_region, not
    // as texture_other_renderer; with a current receipt, nothing counted, an atlas of another
    // renderer included, with a frame open and with none; each list overwritten right after the
    // call, while the frame is still open; a piece kept before release_slot() sent at the flush;
    // the layer, for each of the two calls; an image and triangles of one atlas, one after the
    // other, in one draw call with one switch).
    // Proved by: atlas_receipt_check_test (the check of the receipt these calls share with
    // draw_atlas_image(): one case per reason, in this order).
    // Proved by: triangle_list_check_test (too_many_vertices, from a count handed to the check
    // and not from a span).
    // Proved by: draw2d_atlas_draw_parity_test (on a real context: triangles inside a cell read
    // no colour of the neighbouring cell; a stale receipt paints nothing).
    GLINTFX_API void fill_atlas_triangles(const gltfx_texture_atlas &atlas,
                                          gltfx_atlas_triangles atlas_triangles,
                                          gltfx_draw_layer layer = {}) noexcept;
    GLINTFX_API void fill_indexed_atlas_triangles(const gltfx_texture_atlas &atlas,
                                                  gltfx_atlas_triangles atlas_triangles,
                                                  std::span<const std::uint32_t> indices,
                                                  gltfx_draw_layer layer = {}) noexcept;
```

A linha `Proved by: triangle_list_check_test` vale para estas chamadas só se a A3 usar a mesma conferência de contagem que `fill_textured_triangles` usa: a recusa não manda vértice nenhum, e por isso a igualdade byte a byte não a cobre. A revisão da A3 confere isso por leitura. As linhas `Proved by:` entram como na 3.2: a do teste de paridade só em A4.

**A chamada vazia deixa rastro do recibo que não é o atual.** É a decisão do líder de 06/12/2026, às 11:18 (cabeçalho deste documento), sobre a saída 1 do item 3 da revisão r2. As rodadas r1 e r2 mostraram que, se a chamada vazia não contasse nada, nenhum teste veria a conferência do recibo que o critério da A3 pede ("o recibo velho conferido NA chamada"), porque o resultado seria o mesmo com ou sem ela. Com o rastro, a conferência se mede por contador, e a T6 da seção 4.2 nomeia os dois lados, nas duas chamadas:

- **Conta.** Com recibo que não é o atual, a chamada vazia é uma peça recusada pelo motivo que a leitura do recibo dá (`src/draw2d/texture_atlas_cells.cpp`, linhas 120 a 136: `stale_region` para o recibo velho e o por omissão, `region_other_atlas` para o de outro atlas, `texture_not_open` para o atlas movido), contada no contador desse motivo, o mesmo que uma chamada com vértices usa, sem pintar nem mandar nada. O atlas de outro desenhador com recibo velho conta `stale_region`, e não o `texture_other_renderer` que uma chamada com vértices contaria antes, porque a chamada vazia não confere o desenhador. Sem quadro aberto, ela é contada fora do quadro, como toda peça (`frame_2d_report.hpp`, linhas 35 a 38).
- **Não conta.** Com recibo atual, a chamada vazia não é peça e não conta nada, com quadro aberto e sem quadro, também com o atlas de outro desenhador.

Nenhum motivo novo e nenhum contador novo. A ordem do main que trouxe a decisão a esta fatia fixa dois pontos: o recibo velho numa chamada vazia sobe o contador do motivo dele, e o recibo atual não conta nada. Três pontos são leitura do autor (INFERÊNCIA), e o revisor da 3.4 pode contestá-los: (1) cada recibo que não é o atual conta no contador do motivo dele (`region_other_atlas` para o de outro atlas, `texture_not_open` para o atlas movido), e não todos em `stale_region`, pela saída 1 da revisão r2 ("o mesmo contador do motivo, como numa chamada cheia"); (2) sem quadro aberto, a chamada vazia com recibo que não é o atual conta em `pieces_dropped_outside_frame`, pela regra de toda peça (`frame_2d_report.hpp`, linhas 35 a 38); (3) o rastro é só do recibo: a chamada vazia não confere o desenhador do atlas, como a de `fill_textured_triangles` não confere o da textura. A chamada vazia com recibo que não é o atual passa a ser peça: é uma exceção à regra da peça (D-W8-287), que o gêmeo 2 da seção 7.2 leva ao `frame_2d_report.hpp`.

### 3.5 A pergunta P-1: a chamada com índice tem cinco parâmetros (decidida pelo CTO: forma A)

**Decidida.** O CTO (Caetano) escolheu a opção A em 06/12/2026, às 09:48, em `.trabalho/w9b/decisao-cto-atlas-p1.md` (fora do repositório), sem número de decisão: quem numera é o main. As razões dele, em resumo: a opção A preserva a regra dos dois pares de triângulos já publicados, em que a chamada com índice difere da sem índice só pela lista `indices` solta antes da camada, e preserva a regra do atlas, em que o segundo argumento de toda chamada de atlas é uma struct que começa pelo recibo; as regras R1 a R11 não separam A de B, e o desempate é a coerência com as assinaturas publicadas. **A camada conta nos quatro parâmetros:** `draw_texture`, `draw_texture_quad`, `draw_atlas_image` e `fill_indexed_textured_triangles` já estão em quatro contando-a, e a GL-17 não abre exceção para parâmetro com valor por omissão. Na forma A, `fill_atlas_triangles` tem três parâmetros e `fill_indexed_atlas_triangles`, quatro. Os custos que o CTO registrou são os do parágrafo "Custo" abaixo, e mais um: `vertices` deixa de ser lista solta nas chamadas do atlas, diferente de `fill_textured_triangles`. A forma é porta de mão única e fica marcada para a ratificação do líder no OK de merge da parte. O texto abaixo fica como o registro das opções que foram pesadas.

**O efeito, para quem usa a biblioteca.** Os triângulos a partir do atlas precisam de cinco coisas: o atlas, o recibo da imagem, os vértices, os índices (só na chamada com índice) e a camada. A regra da casa é de no máximo quatro parâmetros por função (GL-17, "agrupe em struct"; D-W8-354). Então duas delas viram uma só. Qual par se junta muda o que o consumidor escreve:

**Opção A, recomendada e escolhida pelo CTO: o recibo junto com os vértices, `gltfx_atlas_triangles`.**

```cpp
renderer.fill_atlas_triangles(atlas, {slot, vertices});
renderer.fill_indexed_atlas_triangles(atlas, {slot, vertices}, indices);
```

**Opção B: os vértices junto com os índices, `gltfx_indexed_textured_triangles`.**

```cpp
renderer.fill_atlas_triangles(atlas, slot, vertices);
renderer.fill_indexed_atlas_triangles(atlas, slot, {vertices, indices});
```

Declarações da opção B, para o revisor (o tipo novo ficaria em `texture_region.hpp`, ao lado de `gltfx_textured_vertex_2d`):

```cpp
struct gltfx_indexed_textured_triangles {
    std::span<const gltfx_textured_vertex_2d> vertices{};
    std::span<const std::uint32_t> indices{};
};

    GLINTFX_API void fill_atlas_triangles(const gltfx_texture_atlas &atlas, gltfx_atlas_slot slot,
                                          std::span<const gltfx_textured_vertex_2d> vertices,
                                          gltfx_draw_layer layer = {}) noexcept;
    GLINTFX_API void fill_indexed_atlas_triangles(const gltfx_texture_atlas &atlas,
                                                  gltfx_atlas_slot slot,
                                                  gltfx_indexed_textured_triangles triangles,
                                                  gltfx_draw_layer layer = {}) noexcept;
```

**Opção C: cinco parâmetros, sem struct nova.** Quebra a GL-17 e a D-W8-354. Só o líder pode quebrar uma lei, e a quebra fica nomeada aqui; o autor argumenta contra ela.

```cpp
renderer.fill_atlas_triangles(atlas, slot, vertices);
renderer.fill_indexed_atlas_triangles(atlas, slot, vertices, indices);
```

**Rejeitada sem virar opção:** uma struct que junta o atlas e o recibo. Ela guardaria uma referência ou um ponteiro para o atlas, e o recibo é valor que não guarda ponteiro para o atlas (`docs/auditoria-api-texture.md`, §10, item 2); com referência, a struct não se atribui, e com ponteiro, ela aceita nulo. Também rejeitado: um nome só, que distinguisse as duas chamadas por uma lista de índices vazia (D-W8-282: dois nomes).

| Restrição | A: recibo com os vértices | B: vértices com os índices | C: cinco parâmetros |
|---|---|---|---|
| No máximo quatro parâmetros (GL-17; D-W8-354) | cumpre (3 e 4) | cumpre (4 e 4) | **quebra a lei** |
| Dois nomes, nunca um só com lista vazia (D-W8-282) | cumpre | cumpre | cumpre |
| Nenhuma struct guarda referência ao atlas (`auditoria-api-texture.md` §10, item 2) | cumpre: guarda o recibo, que é valor | cumpre | cumpre |
| O par difere só pelos índices, como `fill_textured_triangles` e `fill_indexed_textured_triangles` (o texto da Q8 pede "o par que já existe") | **sim** | não: muda o terceiro parâmetro inteiro | sim |
| A ordem (fonte, recibo, geometria, camada) de toda chamada com textura | não: recibo e vértices num parâmetro só | **sim** | sim |
| O segundo argumento de toda chamada de atlas é uma struct que começa pelo recibo (`draw_atlas_image(atlas, {slot, mirror, tint}, rect)`) | sim | não | não |
| Tipo novo | um, ao lado de `gltfx_atlas_paint` | um, que o par da textura não usa: a biblioteca passaria a ter duas formas de passar uma lista indexada | nenhum |
| Precedente em `main` de struct pública que empresta `std::span` | `gltfx_image_view` | `gltfx_image_view` | não precisa |
| Prior art (2.6) | o libGDX agrupa a região do atlas com a geometria, e os vértices vêm em pixel relativo à região | o SDL junta vértices e índices numa chamada só, sem região | o SDL, com seis parâmetros |

**Recomendação: A.** O texto da Q8 que o líder aprovou pede o par que já existe, e na opção A o par muda só pelos índices, como `fill_textured_triangles` e `fill_indexed_textured_triangles`. Os texels dos vértices são medidos na imagem do recibo e nada significam sem ele: a struct junta o que já está amarrado pelo sentido. Toda chamada de atlas passa a receber, no segundo argumento, uma struct que começa pelo recibo. A biblioteca ganha um tipo, e não uma segunda forma de lista indexada. **Custo:** a ordem (fonte, recibo, geometria, camada) se dobra, porque recibo e geometria vão juntos, e a chamada sem índice tem três parâmetros quando caberia em quatro sem struct.

**Reversibilidade:** porta de mão única. Depois de publicada, a forma só muda com versão `A` nova (GL-26). **Piso (GL-34):** as três opções atendem as mesmas 12 queixas da seção 2; ver 2.8.

---

## 4. A decisão do líder, cláusula por cláusula, e as provas previstas

### 4.1 Onde cada cláusula aparece

As opções (1) da Q7 e da Q8 do plano (linhas 200 e 203), que o líder aprovou como propostas:

| Cláusula aprovada | Onde aparece |
|---|---|
| Q7: "Um método novo, `draw_atlas_quad(atlas, gltfx_atlas_paint, gltfx_quad_world, layer)`" | a assinatura da 3.2, com esses quatro parâmetros nessa ordem |
| Q7: "irmão de `draw_atlas_image`" | a mesma forma de parâmetros, os mesmos motivos do recibo no mesmo lugar da ordem, e o mesmo "Include texture_atlas.hpp" |
| Q7: "com o recibo conferido e contado na hora" | `region_other_atlas` e `stale_region`, cada um com seu contador; "The receipt is read at this call" |
| Q7: "a mesma leitura projetiva do `draw_texture_quad`" | "with the PROJECTIVE interpolation of draw_texture_quad()", o `degenerate_quad` decidido como lá, e a igualdade byte a byte com `draw_texture_quad` |
| Q7, opção (2) recusada: sobrecarregar `draw_texture_quad` | nome novo; nenhuma sobrecarga |
| Q8: "Coordenada da IMAGEM do recibo (0 até a largura e a altura dela)" | o segundo período da 3.4 |
| Q8: "que a biblioteca traduz para a célula" | "The library moves each coordinate into the cell, adding the top-left corner of atlas.region_of(atlas_triangles.slot)" |
| Q8: "texel fora da imagem recusado, nunca preso nem repetido, como os triângulos de textura já fazem" | a recusa 7 da 3.4; a mesma regra de `fill_textured_triangles` (D-W8-672) |
| Q8: "sem espelho no paint, porque o texel por vértice já expressa qualquer espelho" | `gltfx_atlas_triangles` não tem campo de espelho; "to mirror the image, write the texel coordinates mirrored" |
| Q8: "a tinta é a de cada vértice" | `gltfx_atlas_triangles` não tem campo de tinta; a tinta é a de `gltfx_textured_vertex_2d`, branca e opaca por omissão (D-W8-464) |
| Q8: "Os dois nomes, com e sem índice, seguem o par que já existe" | `fill_atlas_triangles` e `fill_indexed_atlas_triangles` |
| Q8: o recibo protege "porque o consumidor nunca vê a posição da célula" | o consumidor escreve coordenada da imagem e nunca a da célula; a célula pode mudar de lugar (`ATLAS-GROW`, W12) sem que o código dele mude |
| Decisões que já valiam: uma chamada é uma peça, e a chamada vazia não é peça (D-W8-287) | "One call is one piece"; a chamada vazia com recibo atual não é peça e não conta nada, e a com recibo que não é o atual é uma peça recusada pelo motivo dele: exceção à D-W8-287, decidida pelo líder em 06/12/2026, às 11:18 (cabeçalho; nota da 3.4) |

### 4.2 Provas previstas

"Critério" diz de onde vem a prova: **plano** é o critério de pronto escrito no §6.2 antes das fatias; **mais exigente** é prova que este documento acrescenta, porque a frase do cabeçalho promete algo que o critério do plano não cobria. A GL-12 deixa o critério ficar mais exigente, nunca mais frouxo. A alternativa a cada linha "mais exigente" é tirar a frase do cabeçalho. As linhas QL e TL, da camada, levam letra e não número porque Q8 e Q9 já são perguntas do plano no resto deste documento.

| # | Promessa | Prova prevista | Fatia | Critério |
|---|---|---|---|---|
| C1 | A conferência do recibo é uma só para as três chamadas e para `draw_atlas_image`, na ordem de hoje | `atlas_receipt_check_test` (nome a medir pelo implementador): um caso por motivo, na ordem atual, visto vermelho antes de o átomo existir; os testes do atlas que já existem continuam verdes sem edição | A1 | plano |
| Q1 | O recibo velho, o de outro atlas e o atlas movido são recusados, contados uma vez, e não pintam nada | `renderer_2d_impl_test`, sobre o GL falso | A2 | plano |
| Q2 | Recibo válido: os vértices enviados são, byte a byte, os de `draw_texture_quad` sobre `atlas.texture()` e `region_of(slot)`, para cada um dos quatro espelhos e com uma tinta, numa célula que não começa na origem | idem | A2 | plano; a célula fora da origem é mais exigente e prova a cláusula "wherever in the atlas its cell is" (item 1 da revisão r1): se o caso não fechar, a cláusula sai do cabeçalho, e o caso nunca se afrouxa |
| Q3 | `degenerate_quad` vem depois dos motivos do recibo | idem | A2 | plano |
| Q4 | A ordem inteira dos motivos, cada par de vizinhos cruzado (o NaN e o infinito do canto e da tinta, o espelho desconhecido, o outro desenhador) | idem | A2 | mais exigente |
| Q5 | Peça guardada antes de `release_slot()` é enviada no fim do quadro | idem | A2 | mais exigente |
| Q6 | Uma imagem e um quad do mesmo atlas, um depois do outro: uma chamada de desenho e uma troca de textura | idem, pelos contadores do relatório | A2 | mais exigente; INFERÊNCIA até a A2 (7.3): teste vermelho tira a frase do lote do cabeçalho, e o teste nunca se afrouxa (condição do CTO) |
| QL | A camada: a peça aceita vai à camada pedida, e a de camada mais baixa é mandada antes, qualquer que seja a ordem das chamadas | idem, como a prova da camada de `draw_atlas_image` (`renderer_2d_impl_atlas_images_keep_their_layer_and_share_a_draw_call`) | A2 | mais exigente (pedido 4 da revisão r1) |
| Q7 | O quad do atlas é igual, pixel a pixel, ao `draw_texture_quad` da mesma região; o recibo velho não pinta nada | `draw2d_atlas_draw_parity_test`, no contêiner | A4 | plano |
| T1 | Texel nos quatro cantos da imagem, aceito; um ulp fora de cada borda, recusado; não finito, recusado | `renderer_2d_impl_test`, numa célula que não começa na origem. A conferência se faz na coordenada escrita, antes da soma: depois da soma, um ulp fora se arredonda para a borda e passa. A célula fora da origem é o que faz o teste separar as duas ordens | A3 | plano (a célula fora da origem é mais exigente) |
| T2 | O vértice traduzido é igual ao que `fill_textured_triangles` manda sobre a célula | idem, byte a byte | A3 | plano |
| T3 | O recibo velho é conferido NA chamada | idem | A3 | plano |
| T4 | As listas são lidas só durante a chamada (R11) | dois casos novos, no molde dos quatro da R11: `renderer_2d_impl_fill_atlas_triangles_reads_its_list_only_during_the_call` e `renderer_2d_impl_fill_indexed_atlas_triangles_reads_lists_only_during_the_call` | A3 | plano ("R11: nada guardado") |
| T5 | A ordem inteira dos motivos, menos `too_many_vertices` | `renderer_2d_impl_test` | A3 | mais exigente |
| T6 | A chamada vazia confere o recibo na chamada e deixa rastro: o recibo que não é o atual conta uma peça recusada pelo motivo dele, no contador dele, sem pintar nem mandar nada; o recibo atual não conta nada | idem, por contador, com os dois lados nomeados e cada caso nos dois nomes, nada mandado em nenhum. **Conta:** o recibo velho e o por omissão sobem `pieces_refused_stale_region`, o de outro atlas sobe `pieces_refused_region_other_atlas` e o atlas movido sobe `pieces_refused_texture_not_open`, uma vez cada, com `pieces_refused`, `first_refusal` e a soma do relatório fechando; o atlas de outro desenhador com recibo velho sobe `pieces_refused_stale_region`, e `pieces_refused_texture_other_renderer` fica em zero; sem quadro aberto, sobe `pieces_dropped_outside_frame`. **Não conta:** o recibo atual, também com o atlas de outro desenhador, com quadro aberto e sem quadro, não sobe contador nenhum | A3 | plano: o "recibo velho conferido NA chamada" do §6.2, agora medido por contador (decisão do líder de 06/12/2026, 11:18, no cabeçalho) |
| T7 | Texels em ordem invertida em cada eixo dão os vértices de `fill_textured_triangles` com a mesma ordem (o espelho escrito pelo consumidor; aviso da queixa #4) | idem, dentro da enumeração de T2 | A3 | mais exigente |
| T8 | Peça guardada antes de `release_slot()` é enviada no fim do quadro | idem | A3 | mais exigente |
| T9 | Uma imagem e triângulos do mesmo atlas, um depois do outro: uma chamada de desenho e uma troca | idem, pelos contadores do relatório | A3 | mais exigente; INFERÊNCIA até a A3, com a mesma condição do CTO de Q6 |
| TL | A camada, como em QL, nas duas chamadas | idem | A3 | mais exigente (pedido 4 da revisão r1) |
| T10 | Os triângulos dentro da célula não leem cor da célula vizinha; o recibo velho não pinta nada | `draw2d_atlas_draw_parity_test` | A4 | plano |
| T11 | A contagem impressa por todo teste que enumera, e zero reprova (GL-40) | cada teste acima que enumera | A1 a A4 | plano (§6) |

**A frase que saiu.** `draw_atlas_image` diz "reading it asks for no memory" sobre o recibo. As chamadas novas não repetem a frase, porque nenhuma fatia a prova para elas. Se o revisor a quiser, a A1 precisa contar a memória pedida pelo átomo, e isso é critério mais exigente da A1.

**Nota de A4 (07/12/2026).** A paridade da A4 cresceu em `draw2d_texture_parity_test` (Containerfile e CI fixos na onda). O nome `draw2d_atlas_draw_parity_test` das linhas 161, 169, 251, 371 e 382 fica como registro histórico; as provas que valem são as do cabeçalho, com o nome novo.

### 4.3 Provas herdadas: alcançam as chamadas novas só pela igualdade byte a byte

Estes testes provam o caminho de `draw_texture_quad` e de `fill_textured_triangles`, e não chamam as funções novas. Eles valem para as chamadas novas **só porque** Q2 e T2 provam que elas mandam os mesmos vértices, e só para as peças aceitas:

- `projective_quad_test` e `textured_quad_corners_test`: a decisão exata do quad degenerado e os pesos entre 2^-32 e 2^32. Para a recusa (que não manda vértice), o que liga o quad do atlas a essa decisão é ele chamar a mesma função, e a revisão da A2 confere isso por leitura; o caso Q3 cobre um quad degenerado só.
- `atlas_extrude_test` e `atlas_cell_test`: a extrusão e a regra da margem, que fazem a amostra na borda da imagem ler a cor dela mesma. A prova em pixel de que as chamadas novas leem só a própria célula é T10, em A4.
- `draw2d_texture_parity_test`: a leitura projetiva e a afim num contexto real.
- `triangle_list_check_test`: `too_many_vertices`, nas condições da 3.4.

---

## 5. Tabela de colisão R6, nome a nome

R6 de `docs/api-conventions.md` pede que cada nome público seja conferido contra dois catálogos antes de congelar: (a) macros de função conhecidas nas cinco plataformas; (b) nomes já usados pela biblioteca padrão.

**Método, rodado nesta fatia.** Para cada nome: (1) `#define` com a grafia exata, procurado em todos os cabeçalhos dos caminhos de busca do compilador (`c++ -E -Wp,-v`, GCC, e `clang++ -E -Wp,-v`, Clang); (2) a lista de macros predefinidas, `c++ -dM -E` e `clang++ -dM -E`. **Calibração, rodada antes:** a mesma varredura acha `errno`, `minor` e `stdin` em cabeçalhos do sistema, e `unix` e `linux` nas predefinidas. Sem calibração, zero acerto seria ausência de prova (GL-40).

A busca é recursiva, e por isso entra também o que está nas subpastas de `/usr/include`. Ferramentas: GNU grep 3.12, GCC 16.2.1 e Clang 23.1.6; script `.trabalho/tmp/atlasdraw-a0/r6.sh`, que grava cada lista de acertos em arquivo antes de contá-la.

**Calibração, resultado:** nos cabeçalhos, `errno` em 3 arquivos, `minor` em 1 e `stdin` em 1, nos dois compiladores; nas predefinidas, `unix` e `linux` uma vez cada, nos dois. A varredura acha o que deve achar.

**Resultado:** nenhum dos treze nomes procurados (N-01 a N-09) aparece em nenhuma das duas varreduras, nos dois compiladores. O catálogo (a) do Windows não tem como ser rodado nesta máquina: ele foi conferido **à mão, por leitura** (`min`, `max`, `interface`, `small`, `near`, `far`, `IN`, `OUT`, `CONST`, `VOID`, `TRUE`, `FALSE`, `ERROR`, `DELETE`, `STRICT`). Como a grafia é sensível a caixa, nenhum nome desta tabela casa com eles.

| # | Nome | Espécie | Onde nasce | (a) macro, Linux (varredura) | (b) biblioteca padrão | Portão `check_public_name_collision.py` |
|---|---|---|---|---|---|---|
| N-01 | `draw_atlas_quad` | método | `renderer_2d.hpp` (3.2), A2 | nenhuma | nenhuma | ainda não roda: o nome não está em `include/` |
| N-02 | `fill_atlas_triangles` | método | `renderer_2d.hpp` (3.4), A3 | nenhuma | nenhuma | idem |
| N-03 | `fill_indexed_atlas_triangles` | método | `renderer_2d.hpp` (3.4), A3 | nenhuma | nenhuma | idem |
| N-04 | `gltfx_atlas_triangles` | tipo (struct), opção A da P-1 | `texture_atlas.hpp` (3.3), A3 | nenhuma | nenhuma | idem |
| N-05 | `slot` | membro de N-04 | `texture_atlas.hpp` | nenhuma | nenhuma | a grafia já é membro publicado de `gltfx_atlas_paint` |
| N-06 | `vertices` | membro de N-04 | `texture_atlas.hpp` | nenhuma | nenhuma | a grafia já é parâmetro publicado de `fill_textured_triangles` |
| N-07 | `triangles` | parâmetro, opção A | `renderer_2d.hpp` | nenhuma | nenhuma | não extraído: parâmetro (limite declarado da R6) |
| N-08 | `atlas`, `paint`, `corners`, `indices`, `layer` | parâmetros, reuso de `draw_atlas_image`, `draw_texture_quad` e `fill_indexed_textured_triangles` | `renderer_2d.hpp` | nenhuma | nenhuma | idem |
| N-09 | `gltfx_indexed_textured_triangles` | tipo (struct), só na opção B | `texture_region.hpp` (3.5) | nenhuma | nenhuma | não nasce: o CTO escolheu a forma A; a linha fica como registro da varredura |
| N-10 | `not_a_number`, `infinite`, `unknown_option`, `texture_not_open`, `texture_other_renderer`, `region_other_atlas`, `stale_region`, `degenerate_quad`, `region_out_of_range`, `too_many_vertices`, `count_not_multiple_of_three`, `index_out_of_range`, `pixel_position_out_of_range` | reuso, já publicados | fora desta fatia | já conferidos em fatias anteriores | idem | não são nomes novos |

**Notas da tabela, para o leitor que não estava na sessão:**
- Nenhuma linha usa `error`, `error_code`, `error_condition`, `result`, `expected` ou `span` como nome (catálogo (b)); `std::span` aparece só como tipo de membro e de parâmetro.
- O portão `check_public_name_collision.py` não cobre nomes de parâmetro, pela própria doc dele: por isso N-07 e N-08 ficam marcados como limite declarado, e a conferência deles é a varredura acima.
- O portão não roda agora. Ele roda em A2 e A3, quando os nomes entram em `include/`. Dizer que a colisão foi "medida pelo portão" antes disso seria afirmar o que ainda não foi feito.

---

## 6. R1 a R11 de `docs/api-conventions.md`, uma a uma

- **R1 (retorno único `gltfx_rslt<T>`): não se aplica, pelo mesmo precedente de todo o desenhador.** As três chamadas devolvem `void`, como `draw_atlas_image` e `fill_textured_triangles`: os métodos de desenho não devolvem nada, e o problema vai ao relatório do quadro (decisão do líder de 19/09/2026, `frame_2d_report.hpp`, linhas 9 a 12).
- **R2 (`[[nodiscard]]` estrutural): não se aplica.** Não há valor devolvido.
- **R3 (`noexcept`; falha interna degrada): cumprida.** As três são `noexcept`. Guardar a peça no armazenamento do quadro é o mesmo caminho de `draw_texture_quad` e de `fill_textured_triangles`, e a falta de memória degrada como lá. A prova de família é o portão `noexcept_alloc_test`, que roda em todo build.
- **R4 (campo ou código desconhecido nunca é comportamento indefinido): cumprida.** Espelho fora do enum: `unknown_option`. Recibo por omissão (`gltfx_atlas_slot{}`, dono 0): `stale_region`, por nome, como em `draw_atlas_image`. `gltfx_atlas_triangles{}` por omissão tem o recibo por omissão e a lista vazia: é uma chamada vazia com recibo que não é o atual, que conta uma peça recusada por `stale_region` e não pinta nada (3.4). Motivo desconhecido no relatório: o token `"unknown"`.
- **R5 (alocação e liberação do mesmo lado): cumprida.** `gltfx_atlas_triangles` é valor trivial com um `std::span`: empresta, não é dono, não aloca e não libera. Nenhum contêiner cruza a fronteira.
- **R6 (nome sem colisão): seção 5.**
- **R7 (vocabulário, nunca frase): cumprida.** Nenhum motivo, contador ou token novo: as recusas reusam os nomes que já existem.
- **R8, R9 e R10: não se aplicam.** Nenhum callback, nenhum evento de log.
- **R11 (memória emprestada lida só durante a chamada): aplica-se a `atlas_triangles.vertices` e a `indices`.** O texto da 3.4 cita a R11, e o comentário de `gltfx_atlas_triangles` também, como o de `gltfx_image_view`. A lista de funções da R11 (`docs/api-conventions.md`, linha 199) e o "Proved by" dela ganham as duas chamadas e os dois casos de T4, na A3 (gêmeo 10 da seção 7.2). `draw_atlas_quad` não recebe memória emprestada: o recibo é valor, e por isso a R11 não se aplica a ele.

**Regras do `CONTRACT.md`:** no máximo 4 parâmetros (a P-1 inteira é por causa dela); o corpo ainda não existe, e linhas e níveis são da revisão de A2 e A3. A GL-21 substitui o §6.1 do `CONTRACT.md`: identificador em inglês, `snake_case`, sem `m_`.

**GL-19 (camadas):** tudo fica em `draw2d`; `gltfx_atlas_triangles` mora em `draw2d/texture_atlas.hpp`, sem include de sistema operacional. **GL-22:** as três são `noexcept`, e a recusa é relatório, não exceção. **GL-26:** três funções e um tipo novos, nenhum valor de enum e nenhum contador; acréscimo de recurso, que o plano (Q9) põe em versão `B`, com o OK do líder no merge.

---

## 7. Divergências, gêmeos e pontos para o revisor

### 7.1 Divergências com o plano

As quatro primeiras foram aceitas pelo CTO em 06/12/2026, às 09:48 (`.trabalho/w9b/decisao-cto-atlas-p1.md`), cada uma com a condição escrita na linha. As duas últimas ficaram com o revisor de API, que decidiu cada uma na revisão r1, como a linha dela diz.

- **D1. A Q8 do plano desenha a chamada com índice com cinco parâmetros**, sem dizer como caberia no limite de quatro, e por isso os triângulos trazem um tipo público novo, `gltfx_atlas_triangles`. **Aceita:** a P-1 foi decidida na forma A (3.5), e os triângulos ficam firmes na forma das seções 3.3 e 3.4. A forma medida de `gltfx_atlas_triangles` (48 bytes, alinhamento 8) entra no congelamento da A3.
- **D2. Provas mais exigentes que o §6.2**, marcadas na tabela 4.2 (Q4 a Q6, T5 a T9, e a célula fora da origem em T1). Cada uma corresponde a uma frase do cabeçalho; a alternativa é tirar a frase. **Aceita**, e a célula fora da origem em T1 fica indispensável. **Condição:** Q6 e T9 continuam INFERÊNCIA até a A2 e a A3 (7.3); teste vermelho tira a frase do lote do cabeçalho, e o teste nunca se afrouxa. Depois da revisão r1, a T6 passou a critério do plano (a chamada vazia confere o recibo, nota da 3.4), e as provas mais exigentes que o revisor pediu (a célula fora da origem em Q2; a camada em QL e TL) entram como pedidos da r1, fora desta aceitação do CTO.
- **D3. "reading it asks for no memory" não se repete** nas chamadas novas (4.2, última nota). **Aceita**, sem critério novo na A1 para recuperar a frase. A frase de `draw_atlas_image` continua valendo, provada como está.
- **D4. O sentido de `region_out_of_range` se alarga:** hoje ele diz "texel fora da textura" nos triângulos; nas chamadas novas passa a dizer também "texel fora da imagem do recibo, ainda que dentro da textura". Nenhum valor novo; os comentários do enum e do contador mudam (gêmeo 3). **Aceita.** **Condição:** o gêmeo 3 entra na A3, no mesmo commit da declaração.
- **D5. O critério da A3 diz "o recibo velho conferido NA chamada (R11: nada guardado)".** A R11 trata de memória emprestada, e o recibo é valor. Este documento separa as duas provas: T3 (o recibo conferido na chamada) e T4 (as listas lidas só durante a chamada). **Aceita pelo revisor** na revisão r1.
- **D6. Das 3 queixas do §4.4 do plano**, duas vêm de rastreadores que não abriram nesta fatia (INFERÊNCIA sobre quais são, 2.5); aqui elas são INDÍCIO, e a contagem da seção 2 é feita só com páginas abertas. Na revisão r1, o revisor a passou ao main, como pendência a numerar antes de qualquer texto da seção 2 ser publicado; ela não bloqueia a API e não entra no cabeçalho.

### 7.2 Gêmeos: o que muda junto, nas fatias A2 e A3 (A0 não edita nenhum)

1. `renderer_2d.hpp`, linhas 112 a 115: o comentário das declarações antecipadas (A2) e `struct gltfx_atlas_triangles;` (A3), como na 3.1.
2. `frame_2d_report.hpp`, linhas 18 a 22, a lista do que é uma peça: `draw_atlas_quad()` (A2), `fill_atlas_triangles()` e `fill_indexed_atlas_triangles()` (A3). E as linhas 24 e 25 ("A call that does nothing (no vertices, or no indices for the indexed one) is not a piece at all"), que ganham a exceção da chamada vazia do atlas com recibo que não é o atual, uma peça recusada (A3, decisão do líder de 06/12/2026, 11:18). As outras frases de chamada vazia que não é peça, achadas por `git grep` em `include/` e `docs/` (`renderer_2d.hpp`, linhas 313, 672 e 673; `docs/auditoria-api-shapes.md`, linha 224; `docs/auditoria-api-texture.md`, linhas 47 e 1056 a 1074), falam de `fill_triangles` e dos triângulos com textura, e continuam valendo.
3. `frame_2d_report.hpp`, linha 69 (o comentário de `region_out_of_range`) e linha 118 (o do contador): o texel fora da imagem do recibo (A3, no mesmo commit da declaração dos triângulos, pela condição do CTO em D4).
4. `frame_2d_report.hpp`, linhas 85 e 190: hoje dizem que `stale_region` e `region_other_atlas` são os motivos do recibo de `draw_atlas_image()`; passam a ser os das chamadas que recebem um recibo (A2, e A3 acrescenta as dela).
5. `texture_atlas.hpp`, linhas 17 a 22: o parágrafo de abertura manda usar `region_of()` para "a free quadrilateral, triangles"; passa a apontar as chamadas novas (A2 e A3).
6. `texture_atlas.hpp`, linhas 56 e 57: "A receipt is checked: draw_atlas_image() refuses one..." (A2).
7. `texture_atlas.hpp`, linha 164, o comentário de `gltfx_atlas_paint`: "What draw_atlas_image() (renderer_2d.hpp) paints with" passa a incluir `draw_atlas_quad()` (A2).
8. `texture_atlas.hpp`, linha 205, o comentário do `friend` (A2).
9. `texture_atlas.hpp`: `#include <span>` junto com `gltfx_atlas_triangles` (A3).
10. `docs/api-conventions.md`, R11: a lista da linha 199 e o "Proved by" (A3).
11. `docs/wiki/API-Texture-Atlas.md`, linhas 213 a 218 ("Use `draw_texture()` with a region from `region_of()` ... `draw_texture_quad()`, `fill_textured_triangles()` and `fill_indexed_textured_triangles()`") e linhas 370 e 371 ("That the textured calls other than `draw_atlas_image()` take a slot"): ficam falsas depois de A2 e A3.
12. `CHANGELOG.md`: a entrada das chamadas novas.
13. `tests/header_hygiene_test.cpp` (A2 e A3). A lista de `#include` não muda: as declarações novas entram em cabeçalhos que já estão nela (`renderer_2d.hpp`, linha 155; `texture_atlas.hpp`, linha 160), e passam a ser compiladas ali, depois dos cabeçalhos hostis, sem edição, inclusive contra o `windows.h` de verdade na perna Windows do CI, a metade da R6 que a seção 5 conferiu à mão; o contrato de cobertura (`hygiene_coverage_test`) segue cumprido. A edição é um caso de uso dos nomes novos, no molde de `core_error_use_sites_survive_hostile_system_headers` (linha 422), que hoje só existe para `CORE-ERROR` e `CORE-LOG`: `draw_atlas_quad` escrita como chamada (A2), `fill_atlas_triangles` e `fill_indexed_atlas_triangles` escritas como chamada, e `gltfx_atlas_triangles` montada pelos membros `slot` e `vertices` (A3). O caso precisa só compilar, e dá aos nomes novos a prova que a R6 dá aos de `CORE-ERROR` desde o CE-8: a da expressão de uso, e não só a da declaração. O plano (§6.3) põe o arquivo no bastão: A2 e A3 não o editam ao mesmo tempo que N5 e N7.

### 7.3 Pontos que o revisor confere na fonte

- **A ordem das recusas do quad e dos triângulos** foi derivada da leitura de `draw_atlas_image`, `draw_texture_quad` e `fill_textured_triangles` (cabeçalho e os três arquivos de `src/` citados no topo): os motivos do recibo tomam o lugar dos motivos da região. O revisor confere se essa troca é a que ele espera.
- **A chamada vazia deixa rastro do recibo que não é o atual** (3.4 e a nota abaixo dela; T6): conta uma peça recusada pelo motivo dele, e a com recibo atual não conta nada. É a saída 1 do item 3 da revisão r2, decidida pelo líder em 06/12/2026, às 11:18, e por ela a seção 3.4 volta a uma revisão. Nisso a chamada vazia difere da de `fill_textured_triangles`, que não olha a textura ("whatever the texture"), e abre uma exceção à D-W8-287 (gêmeo 2). O revisor confere os três pontos que a nota da 3.4 marca como leitura do autor: um contador por motivo, a contagem fora do quadro e o rastro só do recibo, sem o desenhador do atlas.
- **A promessa de lote do quad (Q6) é INFERÊNCIA até a A2.** `draw_batch` (`src/draw2d/vertex_stream.cpp`, linhas 341 a 352) troca de textura por sequência de mesmo estado, e o quad do atlas manda a peça de `draw_texture_quad`; o teste Q6 decide. Se ele sair vermelho, a frase do lote sai do cabeçalho, e o teste nunca se afrouxa (condição do CTO, D2). O mesmo vale para a promessa de lote dos triângulos, T9, na A3.
- **A forma de `gltfx_atlas_triangles`** foi medida no GCC e no Clang (seção 8). No Windows, por leitura: um ponteiro e um `size_t` de 8 bytes cada no x64, a mesma forma.

### 7.4 A P-1, decidida

**P-1:** a forma dos triângulos a partir do atlas (seção 3.5). **Decidida pelo CTO em 06/12/2026, às 09:48: forma A**, o recibo junto com os vértices, entre as opções (A) o recibo junto com os vértices, (B) os vértices junto com os índices e (C) cinco parâmetros, que quebraria a GL-17 e a D-W8-354. Sem número de decisão: quem numera é o main. Resta ao líder ratificar a forma no OK de merge da parte, porque ela é porta de mão única.

---

## 8. Verificação deste documento

- **Texto da seção 3 compilado só de sintaxe.** As declarações das seções 3.2 a 3.5 foram copiadas para `.trabalho/tmp/atlasdraw-a0/candidate.cpp`, dentro de classes substitutas (as reais são membros de `gltfx_renderer_2d`, que esta fatia não edita), junto com as linhas que o consumidor escreve em cada opção da P-1 (um `std::vector` de vértices e um `std::array` de índices entrando nos `span`, entre chaves onde a opção pede) e com `static_assert` da forma: `gltfx_atlas_slot` com 28 bytes e alinhamento 4; `gltfx_atlas_triangles` com 48 bytes, alinhamento 8, `slot` no deslocamento 0 e `vertices` no 32; `gltfx_indexed_textured_triangles` com 32 bytes. Passou por `-fsyntax-only -std=c++23 -Wall -Wextra -Werror -pedantic` no GCC 16.2.1 e no Clang 23.1.6, código de saída 0 nos dois, com os cabeçalhos desta árvore no caminho de busca. O `export.hpp` que a biblioteca gera no build foi substituído por um arquivo de uma linha que define `GLINTFX_API` vazio. A compilação prova a sintaxe e a forma no Linux x86_64, não a ligação; a forma no Windows foi conferida por leitura (7.3).
- **Varredura R6:** seção 5.
- **Pesquisa:** cada linha da seção 2.2 é uma página aberta e lida; o que só apareceu em resumo de busca está separado, como INDÍCIO, na 2.5.
- **Este documento não tem código de `src/`, `include/` nem `tests/`**, e o commit dele é feito com stage por caminho.
- **Espelho do CI:** `tools/preci.sh --changed --since main`, pela fila, antes do primeiro commit deste documento (`5573cf09`), com o código de saída lido de arquivo. As rodadas antes de cada commit seguinte têm o resultado registrado na mensagem do commit delas. O resultado da primeira: **8, vermelho, e o vermelho não é deste documento.** O seletor tomou o arquivo novo como caminho com leitor, escolheu 81 testes e pulou a construção ("nenhum alvo compilado selecionado"). Dos 81, 75 passaram, entre eles os portões de documento (`spdx_test`, `dash_pubdoc_test`, `docs_count_vocab_test`, `public_name_collision_test` e `test_name_inventory_selftest`) e os 48 autotestes de rótulo `selftest`; `layers_oracle_test` ficou de fora por regra, porque só roda no servidor (GL-45); e 5 falharam: 75 + 1 + 5 = 81. O estágio dos autotestes Python do índice (2b) não teve falha. Os 5 vermelhos leem o que só a construção produz: `draw2d_include_direction_test` ("objeto sem entrada no log de dependencias"), `dep_zero_test` e `dep_zero_binary_test` ("shared library not found"), `examples_consume_installed_test` e `output_name_test` (a instalação não acha `libglintfx.so`). É o defeito que o plano trata como F2 (§3.2, "`preci --changed` escolhe teste que lê o build sem construir"; INBOX `PRECI-SELETOR-SEM-BUILD`), e o conserto dele não está na base desta árvore, porque o defeito se repetiu aqui. Esta fatia não o contorna.
