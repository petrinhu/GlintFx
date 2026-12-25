<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->
<!-- Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md -->

# Auditoria de API: R2D-TEXTURE-KEPT-BYTES, quantos bytes uma textura guarda na memória da biblioteca (P0)

**Natureza:** texto candidato, ainda não publicado. Esta fatia (P0) não toca `include/`, `src/` nem `tests/`. O texto da seção 3 entra no repositório só na P2, depois da resposta do líder (seção 7), cada frase com o teste que a prova.
**Data:** 07/12/2026, pelo relógio desta máquina. As fontes da pesquisa foram baixadas às 21:04 e fixadas por commit às 21:15 (seção 2.1). Revisto no mesmo dia, depois da rodada 1 da revisão de API e da Emenda 1 da ordem (seção 1).
**Ordem:** `.trabalho/w9b/ordem-r2d-texture-kept-bytes.md` (caminho relativo à raiz do projeto, fora do repositório), de Caetano (CTO), 07/12/2026, 20:57:12. Seções usadas: §0 (fatos), §1 (as afirmações A1 a A6), §2 (esta P0 e a pergunta ao líder), §3 (P1 e P2), §5 (o que é proibido) e a **Emenda 1** (21:40:10, base `f1258377`), que muda a P1 e o tipo recomendado.
**Item:** `R2D-TEXTURE-KEPT-BYTES` (`TODO.md:782`). Decisão do líder de 22/10/2026, por AskUserQuestion, *"Depois da W8, com revisão de API"* (`DECISOES_AUTONOMAS.md:10506`). A função é uma contagem de bytes, nunca o conteúdo: D-WP1-0267, do CTO, que ainda aguarda a ratificação do líder (`DECISOES_AUTONOMAS.md:12932`, `:12936` e `:13006`). Origem: D-W8-384 (`.trabalho/cto-w8/ordem-t3-fix1.md:63-81`).
**Autor:** `technical-writer`, que escreveu este P0. **Revisor da API:** o que o main designar. O autor não aprova a própria API (GL-12).
**Camada da revisão (GL-12):** pesada, porque o texto congela uma promessa pública (ordem, §4). Duas rodadas no máximo, só sobre as afirmações A1 a A6. A rodada 1 reprovou em cinco pontos; esta versão responde aos cinco (seção 1), e a rodada 2 é a última.
**Ramo e árvore:** ramo `w9b-kept-bytes`, árvore `.trabalho/w9b/keptbytes`, base `99ae3fa9` (`origin/main`). A ordem escreve outro nome de ramo e outra base; ver DIV-1 e DIV-2 na seção 8.1.
**Molde de forma:** `docs/auditoria-api-fill-polygon.md`, que está no ramo `w9b-fill-polygon` e não em `main` (lido por `git show`; o último commit que o tocou é `f6789e81`). A ordem das seções segue `docs/auditoria-api-atlas-draw.md`: a pesquisa vem antes do texto candidato.
**Lidos nesta árvore:** `include/glintfx/draw2d/texture_2d.hpp` e `texture_2d_desc.hpp`, inteiros; `draw2d/texture_atlas.hpp` (THE COST, LIFETIME e `texture()`); `draw2d/renderer_2d.hpp` (`create_texture()` e `update_texture()`, linhas 419 a 531). Em `src/draw2d/`: `texture_2d_impl.hpp`, `texture_2d_facade.cpp`, `kept_texels.{hpp,cpp}`, `texture_update_kept.{hpp,cpp}`, `mipmap_chain.{hpp,cpp}`, `pod_buffer.hpp` e `texture_upload.cpp` (linhas 125 a 415). Em `tests/`, os registros de `CMakeLists.txt` das linhas 1954 a 1958 e 2192 a 2302, e os casos de `texture_update_test.cpp` das linhas 577 a 606.

---

## 1. Veredito

**Rodada 1 da revisão de API (07/12/2026): reprovado em cinco pontos.** Esta versão responde aos cinco, como mostra a tabela. O autor não aprova a própria API; a rodada 2, a última (GL-12), é do revisor.

| # | O que a rodada 1 apontou | O que mudou | Onde |
|---|---|---|---|
| 1 | "allocates nothing", "never throws", "no context" e "no GL call" sem prova | "It never throws" cita o `noexcept_alloc_test`; o resto fica "By construction", sobre os dois corpos de uma linha que a Emenda 1 fixa | 3.1 e 4 (A6) |
| 2 | A2 universal ("whatever its reduced levels") com um caso só | A2 ganha três casos (1 x 1; 3 x 5 com 2 níveis; 64 x 64 sem níveis), além do 64 x 64 com 6. O gêmeo em A1 ganha um k abaixo do máximo (64 x 64 com 3 níveis). A tabela da P1 passa de 6 para 10 casos | 3.1 e 4 |
| 3 | a pergunta ao líder sem o trade-off verdadeiro | as opções seguem a Emenda 1 (`std::size_t` recomendado), e a pergunta diz o que está em jogo: F-1 (o costume `size_t`) contra F-4 (a largura fixa) | 3 e 7 |
| 4 | "the atlas's own blocks" sem prova | uma frase "By construction": a contagem lê só o bloco da própria textura | 3.1 |
| 5 | `updatable` é o campo, não quem conta | a frase diz que a contagem é a que o comentário de `gltfx_texture_2d_desc::updatable` escreve; o gêmeo publicado em `renderer_2d.hpp:506` fica registrado | 3.1 e 3.3 |

- O texto da seção 3.1 está na forma da opção 1, a que a Emenda 1 recomenda: `std::size_t`. As opções 2 e 3 mudam só o que a seção 3.2 mostra.
- **A pergunta ao líder é uma só** (seção 7): onde a contagem mora e com que tipo de número. Ela sobe depois da revisão de API, como a ordem manda.
- **A P1 mudou.** A primeira versão deste documento apontou, por leitura, três obstáculos na P1 que a ordem escrevia (K-1 a K-3, seção 8.2). A Emenda 1 aceitou os três e pôs a contagem em `kept_texels::byte_count() const`.
- **A tabela da P1 tem de crescer.** A Emenda 1 fixa o piso em 6 casos (linha 152). Com os casos da rodada 1, a tabela passa a 10, e o piso tem de subir junto. A ordem é do CTO, e este documento não a edita.

---

## 2. A pesquisa (GL-43, GL-29)

### 2.1 Como foi feita

- Só leitura. Nenhum código de outra biblioteca foi copiado, ligado ou clonado. A licença de cada uma foi lida antes de qualquer código (seção 2.7).
- Os arquivos foram baixados para fora do repositório em 07/12/2026, às 21:04, e fixados por commit às 21:15. O conteúdo baixado do ramo principal de cada repositório é igual, byte a byte, ao do commit da tabela abaixo (conferido com `cmp`).
- Todo "não achado" foi calibrado (GL-40): a mesma busca, no mesmo arquivo, acha antes um nome que existe.

| Biblioteca | Repositório e commit | O que foi lido |
|---|---|---|
| SDL3 | `libsdl-org/SDL`, `7f2b2e7d` | `include/SDL3/SDL_render.h`, `include/SDL3/SDL_gpu.h`, `src/render/opengl/SDL_render_gl.c` |
| raylib | `raysan5/raylib`, `448c1fd2` (versão 6.5-dev) | `src/raylib.h`, `src/rtextures.c` |
| sokol_gfx | `floooh/sokol`, `55481695` | `sokol_gfx.h` |
| RmlUi | `mikke89/RmlUi`, `09cd90f3` | `Include/RmlUi/Core/RenderInterface.h` |
| bgfx | `bkaradzic/bgfx`, `aaa13c88` | `include/bgfx/bgfx.h` |
| Godot | `godotengine/godot`, `7d602a10` | `core/io/image.h`, `servers/rendering/rendering_server.h`, `servers/rendering/rendering_server_types.h` |
| Unity | documentação, versão 6000.6 (não é código), baixada às 21:14 | `https://docs.unity.com/en-us/engine/6000.6/script-reference/unityengine/profiling/profiler/getruntimememorysize` e a mesma com `getruntimememorysizelong` no fim |

### 2.2 As três bibliotecas que a ordem pede

**SDL3: não expõe.**
- **FATO:** `SDL_GetTextureProperties()` (`SDL_render.h:956-1072`) lista as propriedades de leitura: espaço de cor, formato, acesso, largura e altura em pixels, ponto branco e folga de HDR, e o identificador da textura em cada placa (Direct3D, Metal, Vulkan, OpenGL e a GPU do próprio SDL). Nenhuma diz bytes. A busca por `SIZE`, `BYTE` e `MEM` nos nomes `SDL_PROP_TEXTURE_*` deu zero; a mesma busca acha `SDL_PROP_TEXTURE_WIDTH_NUMBER`.
- **FATO:** o desenhador OpenGL do SDL guarda, sim, uma cópia do lado da CPU para a textura de acesso `SDL_TEXTUREACCESS_STREAMING`. Ele aloca a altura vezes o passo de linha, em bytes, mais os planos de cor dos formatos YUV, e guarda o ponteiro em `GL_TextureData::pixels` (`SDL_render_gl.c:553-575`, o campo na linha 141). Nenhuma função pública diz o tamanho dessa cópia.
- **FATO:** no módulo de GPU, `SDL_CalculateGPUTextureFormatSize(format, width, height, depth_or_layer_count)` devolve `Uint32`, "the size in bytes of a texture format with dimensions" (`SDL_gpu.h:5085-5099`). Ela calcula a partir dos parâmetros, um nível só, e não lê textura nenhuma.

**raylib: não expõe, e a textura não guarda nada na CPU.**
- **FATO:** `Texture` tem só `id`, `width`, `height`, `mipmaps` e `format`, com o comentário "Texture, tex data stored in GPU memory (VRAM)" (`raylib.h:272-279`). A memória da CPU é a do `Image`, "pixel data stored in CPU memory (RAM)", que o programa possui e libera (`raylib.h:263-270`). `LoadTextureFromImage()` manda os pixels à placa e copia para a textura só aqueles campos (`rtextures.c:4414-4431`).
- **FATO:** `GetPixelDataSize(int width, int height, int format)` devolve `int`, "Get pixel data size in bytes for certain format" (`raylib.h:1505`, `rtextures.c:5725`). Também é um nível só, calculado a partir dos parâmetros.

**sokol_gfx: não expõe.**
- **FATO:** `sg_query_image_info()` devolve `sg_image_info`, com o estado do lugar no pool, `num_slots` e `active_slot` (`sokol_gfx.h:5106-5110`). Nenhum campo de bytes; a mesma busca acha `active_slot`.
- **FATO:** a conta fica com o programa. A documentação de `sg_image_desc` ensina a somar cada nível com `sg_query_surface_pitch()` (`sokol_gfx.h:4300-4321`), que devolve `int` (`sokol_gfx.h:6363`). Os contadores de `sg_frame_stats` são `uint32_t` (`sokol_gfx.h:5328` em diante) e contam o trabalho de um quadro, não a memória guardada.

### 2.3 RmlUi, pela GL-43

- **FATO, não achado:** no RmlUi, a textura é criada e liberada pela interface de desenho que o aplicativo implementa: `LoadTexture`, `GenerateTexture` e `ReleaseTexture` (`RenderInterface.h:54-62`). A biblioteca não guarda os pixels e não conta memória. A busca por `memory`, `bytes` e `size` no arquivo acha só texto que não é contagem.

### 2.4 Insumo para o tipo do número (seção 7)

- **bgfx, FATO:** `calcTextureSize()` preenche `TextureInfo::storageSize`, de tipo `uint32_t`, "Total amount of bytes required to store texture" (`bgfx.h:1028-1039` e `3547`). Calcula a partir dos parâmetros, com todos os níveis ou com nenhum (`_hasMips` é um booleano). O total do programa, `Stats::textureMemoryUsed`, é `int64_t`, "Estimate of texture memory used" (`bgfx.h:1233`).
- **Godot, FATO:** `Image::get_data_size()` devolve `int64_t` (`image.h:491`), e `get_image_data_size(width, height, format, mipmaps)`, também `int64_t`, calcula antes de criar (`image.h:426`). Por textura, `RenderingServer::texture_debug_usage()` (`rendering_server.h:151`) devolve uma lista em que cada item tem `int64_t bytes` (`rendering_server_types.h:57-66`).
- **Unity, FATO (documentação):** `Profiler.GetRuntimeMemorySizeLong(Object o)` devolve `long`, de 64 bits, e "Gathers the native-memory used by a Unity object". A versão de 32 bits, `GetRuntimeMemorySize(Object o)`, que devolve `int`, traz esta marca, lida no HTML baixado: *"Deprecated. GetRuntimeMemorySize has been deprecated since it is limited to 2GB. Please use GetRuntimeMemorySizeLong() instead."*

### 2.5 Indícios: só pelo resumo da busca, páginas não abertas (não valem como fato)

- Unreal Engine: `UTexture::Blueprint_GetMemorySize()`, um método `const` da própria textura que devolve `int64`. A página só se monta com script, e o `curl` não trouxe a declaração.
- Unreal Engine: `FRHITextureDesc::CalcMemorySizeEstimate()`, que devolve `uint64`, uma estimativa a partir das dimensões.
- Autodesk Scaleform: `Texture::GetBytes()`, que devolve `UPInt`, um inteiro do tamanho de um ponteiro.
- Um gist de terceiro para o sokol (autor `thennequin`) escreve à mão a soma dos níveis de uma imagem. Sugere que a conta faz falta a quem usa a biblioteca.

### 2.6 As buscas feitas, palavra por palavra

1. "SDL3 texture memory usage bytes query SDL_GetTextureProperties": nenhuma propriedade de bytes; aponta `SDL_CalculateGPUTextureFormatSize`; um fio do fórum do SDL, "SDL_VideoInfo in SDL2 / SDL3", sem resposta no trecho.
2. "raylib how much memory does a texture use bytes function": só `GetPixelDataSize` (por bindings de terceiros) e páginas do Unreal.
3. "sokol_gfx image memory size in bytes query sg_query_image_info": nenhum campo de bytes; o gist da seção 2.5.
4. "RmlUi texture memory usage report": nada sobre o RmlUi. Apareceram contadores de memória de textura de outros motores (Unity `currentTextureMemory`, Panda3D, o relatório de texturas do Mozilla, Unreal `FTextureMemoryStats`), nenhum aberto.
5. "API to get memory size of a single texture in bytes method on texture object 64-bit return": os indícios do Unreal e do Scaleform (seção 2.5).

### 2.7 Licenças (GL-29)

| Biblioteca | Licença, lida no arquivo do repositório | O que foi lido |
|---|---|---|
| SDL3 | zlib (`LICENSE.txt`) | dois cabeçalhos e um arquivo de código, `SDL_render_gl.c` |
| raylib | zlib/libpng (`LICENSE`) | o cabeçalho e `rtextures.c` |
| sokol | zlib/libpng (`LICENSE`, primeira linha "zlib/libpng license") | o cabeçalho |
| RmlUi | MIT (`LICENSE.txt`) | um cabeçalho |
| bgfx | BSD de 2 cláusulas (`LICENSE`) | o cabeçalho |
| Godot | MIT (`LICENSE.txt`) | três cabeçalhos |
| Unity, Unreal, Scaleform | não se aplica | só documentação, sem código |

**Nota:** a seção 2.7 de `docs/auditoria-api-atlas-draw.md` registra o sokol como MIT. O `LICENSE` lido hoje diz zlib/libpng. As duas licenças permitem a leitura. A linha de lá fica para quem editar aquele documento; este ramo não o toca.

### 2.8 A demanda

**FATO:** a contagem de queixas é a herdada da D-W8-384 (`.trabalho/cto-w8/ordem-t3-fix1.md:69-81`): 9 inteiras e 1 em parte da comunidade, sem as páginas oficiais, abaixo do piso de 10. O líder decidiu fazer a função mesmo assim, em 22/10/2026. Esta P0 não refez a contagem, e a ordem não pede.

### 2.9 O que a pesquisa diz para esta API (INFERÊNCIA do autor)

1. Nenhuma das três bibliotecas pedidas diz quanto uma textura guarda na memória do computador. O SDL guarda uma cópia (textura de fluxo no OpenGL) e não diz o tamanho dela. A função proposta não tem par direto nessas três. Entre as lidas, só os motores de jogo (Godot, Unity) contam a memória por objeto; o bgfx dá só o total do programa, como estimativa.
2. Quem conta memória por objeto usa um inteiro de 64 bits de largura fixa: o Godot (`int64_t bytes`) e a Unity (`long`). A Unity aposentou a versão de 32 bits porque ela parava em 2 GB. As funções que calculam a partir de parâmetros usam 32 bits no SDL (`Uint32`), no raylib e no sokol (`int`) e no bgfx (`uint32_t`), e 64 no Godot (`get_image_data_size()`, `int64_t`).
3. Nenhuma das consultas lidas devolve `size_t`. Ele aparece no sokol só no tamanho da memória que o programa empresta (`sg_range`, `sokol_gfx.h:2564-2567`), e no SDL só por dentro (`SDL_render_gl.c:554`). O único retorno do tamanho de um ponteiro é o do Scaleform, que é só indício.
4. O lugar da pergunta tem precedente dos dois lados. No próprio objeto: Godot, `Image::get_data_size()`, e Unreal, só indício. Num terceiro: a Unity pergunta ao `Profiler`, que recebe o objeto (`GetRuntimeMemorySizeLong(Object)`), e o Godot dá a lista de todas as texturas pelo `RenderingServer` (`texture_debug_usage()`).

---

## 3. Texto candidato do cabeçalho

Todo o código abaixo é texto em inglês, porque quem o lê é o consumidor externo (GL-21, emenda de 25/08/2026: o idioma do documento se decide pelo leitor). A explicação em português está nas seções 4 e 6.

### 3.1 `include/glintfx/draw2d/texture_2d.hpp`: o método novo (P2, forma da opção 1)

O bloco entra na classe `gltfx_texture_2d`, logo depois de `height()` (linha 55 desta base). Hoje o arquivo inclui `<cstdint>` (linha 4) e `<glintfx/export.hpp>`; com a opção 1, passa a incluir também `<cstddef>`, por causa de `std::size_t`.

```cpp
    // The bytes of texels this texture keeps in the library's memory, on the CPU, besides
    // whatever the graphics driver holds. A texture made with gltfx_texture_2d_desc::updatable
    // and with k reduced levels, k at least 1, keeps exactly 4 bytes for each texel of levels 0
    // to k, level i having max(1, width >> i) x max(1, height >> i) texels: the count that the
    // comment on gltfx_texture_2d_desc::updatable writes out, with examples
    // (texture_2d_desc.hpp). A texture made without updatable keeps nothing, whatever its
    // reduced levels, and so does an updatable texture without reduced levels: both give 0.
    //
    // The count is fixed when the texture is made: update_texture() does not change it, whether
    // the update succeeds or is refused. A handle that is not open (moved from, or the texture()
    // of a moved-from atlas) gives 0, as width() does. By construction, the count reads only the
    // size of this texture's own block of kept texels: it leaves out the memory around that
    // block (the block can be a little larger than its texels), the small record the library
    // keeps for every texture and, for the texture of an atlas, the atlas's own blocks
    // (texture_atlas.hpp, THE COST); and reading it allocates nothing, makes no context current
    // and makes no GL call. It never throws.
    // Proved by: texture_update_test (each count against a sum written in the test: 2044 bytes
    // for 256 x 1 with 8 levels, 5592404 for 1024 x 1024 with 10, 49148 for 4096 x 2 with 12,
    // 72 for 3 x 5 with 2, 21760 for 64 x 64 with 3; 0 for a texture made without updatable at
    // 1 x 1, at 3 x 5 with 2 levels and at 64 x 64 with none and with 6; 0 for an updatable
    // 1 x 1, which has no reduced levels; the same count before and after an update the library
    // accepts and one it refuses).
    // Proved by: kept_texels_test (a block of n texels counts 4n bytes; no block counts 0).
    // Proved by: texture_atlas_facade_test (through the public handle: an updatable texture
    // gives its count, a moved-from handle gives 0).
    // Proved by: noexcept_alloc_test (that it never throws: every noexcept function of the
    // library is swept for an allocation that could throw).
    [[nodiscard]] GLINTFX_API std::size_t kept_bytes() const noexcept;
```

### 3.2 As variantes das opções 2 e 3

- **Opção 2:** a mesma frase e o mesmo lugar, com largura fixa. Muda só a declaração, `[[nodiscard]] GLINTFX_API std::uint64_t kept_bytes() const noexcept;`, e o `<cstddef>` não entra, porque `<cstdint>` já está no arquivo.
- **Opção 3:** o método sai de `gltfx_texture_2d` e vai para `gltfx_renderer_2d`, em `renderer_2d.hpp`: `[[nodiscard]] GLINTFX_API std::size_t texture_kept_bytes(const gltfx_texture_2d &texture) const noexcept;`. O `const noexcept` segue as consultas que o desenhador já tem (`is_open()` e `last_frame_report()`, `renderer_2d.hpp:191` e `:302`). O comentário precisa de duas regras que as opções 1 e 2 não têm: o que a chamada responde para a textura de outro desenhador, e o que responde um desenhador movido. E `renderer_2d.hpp` está na lista do que a ordem proíbe (§5): a opção 3 pede uma ordem nova (DIV-3).

### 3.3 Gêmeos do texto (a P2 decide; este P0 não edita nenhum)

Três textos publicados já descrevem a contagem, sem função que a devolva: `texture_2d_desc.hpp:76-95` (a fórmula e os exemplos), `renderer_2d.hpp:419-423` e `:500-506`, e `texture_atlas.hpp:67-79` (THE COST). Se a P2 quiser que eles apontem para `kept_bytes()`, o `renderer_2d.hpp` fica de fora pela §5, e os outros dois não estão na lista de arquivos da P2. **INFERÊNCIA:** o texto novo, sozinho, não deixa nenhum deles errado, porque nenhum diz que a função não existe.

**O gêmeo do ponto 5 da rodada 1.** `renderer_2d.hpp:506` diz "gltfx_texture_2d_desc::updatable gives the exact count", a mesma forma que a rodada 1 corrigiu na seção 3.1: quem escreve a conta é o comentário do campo, não o campo. O arquivo é proibido pela §5 da ordem; a correção fica registrada para quem puder tocá-lo.

---

## 4. As afirmações A1 a A6: onde aparecem e as provas previstas

Pedido da ordem (§2): o comentário público traz a frase de cada afirmação, e cada promessa tem um `Proved by:`. **Os `Proved by:` da seção 3.1 são previstos:** os quatro testes existem (`tests/CMakeLists.txt:1954`, `:2194`, `:2290` e `:4197`), e os casos novos ainda não. Cada caso nasce na fatia da última coluna.

**Como a P1 conta, pela Emenda 1 (linhas 145 a 153).** A contagem mora em `kept_texels`, como `[[nodiscard]] std::size_t byte_count() const noexcept`, definida como `block_.size * sizeof(glintfx::gltfx_rgba8)`. A fachada da P2 chama `impl->kept.byte_count()`. Os casos ficam em dois arquivos:
- `tests/kept_texels_test.cpp`: um bloco adotado com n texels dá 4n bytes, e um valor sem bloco dá 0;
- `tests/texture_update_test.cpp`: A1 a A5, lendo `record->kept.byte_count()` das texturas que o arquivo já sabe criar.

| Afirmação | Frase do comentário (seção 3.1) | Prova prevista | Fatia |
|---|---|---|---|
| A1, a fórmula exata | "with k reduced levels, k at least 1, keeps exactly 4 bytes for each texel of levels 0 to k, level i having max(1, width >> i) x max(1, height >> i) texels" | `texture_update_test`, com o oráculo do próprio teste: um laço a partir de w, h e k, sem chamar `mipmap_chain` (ordem, §3). Os casos de A4, o 3 x 5 com os 2 níveis (72 bytes) e, **novo**, o 64 x 64 com 3 níveis (5440 texels, 21 760 bytes): um k abaixo do máximo, que nenhum outro caso tem. Mais o `kept_texels_test` (n texels dão 4n bytes) | P1 |
| A2, a não atualizável | "A texture made without updatable keeps nothing, whatever its reduced levels" | `texture_update_test`, todos com 0: o 64 x 64 com 6 níveis (ordem) e, **novos**, o 1 x 1 (que não admite nível reduzido), o 3 x 5 com os 2 níveis (lados que não são potência de 2) e o 64 x 64 sem níveis. Hoje só o caso `a_texture_made_without_updatable_keeps_no_texels_even_with_reduced_levels` (`tests/texture_update_test.cpp:599`, 4 x 2 com 2 níveis) olha isso, e ele confere o bloco vazio, não a contagem | P1 |
| A3, a atualizável sem níveis | "and so does an updatable texture without reduced levels: both give 0" | `texture_update_test`: 1 x 1 atualizável, sem níveis, dá 0 (ordem). Hoje o caso `a_texture_without_reduced_levels_keeps_no_texels` (`:577`, 4 x 4 atualizável sem níveis) confere o bloco vazio. Mais o `kept_texels_test` (sem bloco, 0) | P1 |
| A4, os números decididos | os três primeiros números do primeiro `Proved by:` | constantes escritas no teste: as da ordem (§1, A4), tiradas da regra publicada em `texture_2d_desc.hpp:76-95`, nunca de uma rodada. Os dois números novos (72 e 21 760) vêm da mesma regra (conta independente, seção 9) | P1 |
| A5, fixa desde a criação | "The count is fixed when the texture is made: update_texture() does not change it, whether the update succeeds or is refused" | `texture_update_test`: a textura 64 x 64 atualizável, antes e depois de uma atualização aceita e de uma recusada (ordem, §3). Também por construção, pela leitura do código: só a criação entrega um bloco ao registro (`kept.adopt`, `texture_upload.cpp:306` e `:343`), e a atualização troca texels dentro dele (`texture_update_kept.cpp:114-121`) | P1 |
| A6, o handle e o custo | "A handle that is not open ... gives 0, as width() does"; "reading it allocates nothing, makes no context current and makes no GL call"; "It never throws" | `texture_atlas_facade_test`: uma textura atualizável real pela costura do teste dá o valor de A1, e uma movida dá 0 (ordem, §3, P2). "It never throws": o `noexcept_alloc_test`, que varre em todo build cada função `noexcept` de `src/` e `include/` atrás de uma alocação que pode lançar (`docs/api-conventions.md`, R3). "Allocates nothing", "no context" e "no GL call": by construction, sobre os dois corpos de uma linha que a Emenda 1 fixa (linhas 145 e 147), que ainda não existem | corpos na P1 e na P2; caso na P2 |

**A tabela da P1 cresce.** Com os quatro casos novos, a tabela `constexpr` da P1 passa de 6 para 10 linhas: as 6 da ordem (§3), mais o 1 x 1, o 3 x 5 com 2 níveis e o 64 x 64 sem níveis, todos não atualizáveis, e o 64 x 64 com 3 níveis, atualizável. A Emenda 1 (linha 152) mantém o piso `static_assert(std::size(k_kept_cases) == 6)`, que tem de passar a 10. Quem muda a ordem é o CTO.

**O que o comentário diz e não é afirmação da ordem:**
- **"k at least 1".** A A1 da ordem fala de k níveis reduzidos, e a A3 dá 0 quando k é zero. Lida sozinha, a fórmula de A1 daria `width x height x 4` para k zero. O comentário diz que ela vale de k = 1 em diante, para as duas frases não se contradizerem (seção 8.3, PONTO-6).
- **O que a contagem deixa de fora** (a folga do bloco, o registro da textura e os blocos do atlas). A frase é "By construction": a contagem lê só o tamanho do bloco da própria textura (Emenda 1, linha 145), e o resto fica de fora porque não está nesse bloco. Ela fecha a leitura errada mais provável do nome (seção 8.3, PONTO-1). Não tem `Proved by:` próprio, porque não promete número: diz o que não está somado.

---

## 5. Tabela de colisão R6, nome a nome

A R6 de `docs/api-conventions.md` pede que cada nome público seja conferido contra dois catálogos antes de congelar: (a) as macros conhecidas nas plataformas do projeto; (b) os nomes que a biblioteca padrão já usa.

**Método, rodado nesta fatia.** Para cada nome: (1) procurar `#define` com a grafia exata em todos os cabeçalhos dos caminhos de busca reais do compilador (`-E -Wp,-v`), no GCC 16.2.1 e no Clang 23.1.6, com o GNU grep 3.12; (2) procurar o nome na lista de macros predefinidas (`-dM -E`), no modo padrão e com `-std=c++23`. **Calibração, rodada antes:** a mesma varredura acha `errno` (3), `minor` (1) e `stdin` (1) nos cabeçalhos do sistema, e `unix` e `linux` nas predefinidas do modo padrão. Os cinco controles saem da própria lista glibc/POSIX da R6. Sem calibração, zero acerto não seria prova de ausência (GL-40).

**Resultado:** nenhum dos nomes abaixo aparece em nenhuma das varreduras, nos dois compiladores. Foram 6 diretórios de busca e 18 504 arquivos de texto no GCC, e 6 diretórios e 18 686 arquivos no Clang. O `byte_count` da Emenda 1 foi varrido depois, à parte, com o mesmo método e os mesmos controles, que voltaram a ser achados. O catálogo (a) do Windows não roda nesta máquina e foi conferido **à mão, por leitura**, contra a lista da R6 (`min`, `max`, `interface`, `small`, `near`, `far`, `IN`, `OUT`, `CONST`, `VOID`, `TRUE`, `FALSE`, `ERROR`, `DELETE`, `STRICT`), e também contra os nomes do `gawkapi.h` que a R6 registra (`warning`, `error`, `fatal`, `nonfatal`, `lintwarn`). A grafia distingue maiúscula de minúscula, e nenhum nome da tabela casa com eles.

| # | Nome | Espécie | Onde nasceria | (a) macro, Linux (varredura) | (b) biblioteca padrão | Portão `check_public_name_collision.py` |
|---|---|---|---|---|---|---|
| N-01 | `kept_bytes` | método (opções 1 e 2) | `texture_2d.hpp` | nenhuma | nenhuma | ainda não roda: o nome não está em `include/` (P2) |
| N-02 | `texture_kept_bytes` | método (só a opção 3) | `renderer_2d.hpp` | nenhuma | nenhuma | idem |
| N-03 | `texture` | parâmetro (só a opção 3; reuso, já é parâmetro em `renderer_2d.hpp`, por exemplo em `draw_texture()`) | `renderer_2d.hpp` | nenhuma | nenhuma | não extraído: o portão não lê parâmetros (limite declarado da R6) |
| N-04 | `byte_count` | membro interno de `kept_texels`, em `glintfx::draw2d` (Emenda 1) | `src/draw2d/kept_texels.hpp` | nenhuma (varredura à parte) | não se aplica: não é nome público | não se aplica |

**Notas da tabela, para quem não estava na sessão:**
- Nenhum nome do catálogo (b) da R6 (`error`, `error_code`, `error_condition`, `result`, `expected`) aparece na tabela.
- A varredura de 05/12/2026 já tinha dado zero para `kept_bytes`, só nos 15.117 arquivos de `/usr/include` e sem a metade Windows (`docs/pesquisa-textura-na-placa.md:373-377`). Esta é mais larga: todos os caminhos de busca dos dois compiladores, mais as macros predefinidas.
- O portão `check_public_name_collision.py` não roda agora. Ele roda na P2, quando o nome entrar em `include/`. Dizer que a colisão foi medida pelo portão antes disso seria afirmar o que ainda não foi feito.
- **O vocabulário:** `kept` é a palavra que os textos publicados já usam para essa cópia ("keeps the texels", "the kept texels", em `texture_2d_desc.hpp`, `renderer_2d.hpp` e `texture_atlas.hpp`). O nome novo repete a palavra que o consumidor já leu.

---

## 6. R1 a R11 de `docs/api-conventions.md`, uma a uma

- **R1 (retorno único `gltfx_rslt<T>`): não se aplica.** A chamada é uma consulta que não falha e devolve um valor, como `width()` e `height()` (`texture_2d.hpp:54-55`). O handle que não está aberto tem resposta definida, 0, e não é erro.
- **R2 (`[[nodiscard]]`): cumprida.** O atributo vai na própria função, porque ela é uma consulta. É a metade da R2 para consultas, acrescentada em 05/12/2026 (`NODISCARD-R2-PRACTICE`), que o `nodiscard_rslt_test` prova com as consultas de `gltfx_err`.
- **R3 (fronteira `noexcept`, falha interna degrada): cumprida.** A R3 manda a função que aloca subir um de três degraus, e o primeiro é "não alocar". Esta nem chega à escada: lê o tamanho de um bloco que já existe e não pede memória (by construction, seção 4, A6). O `noexcept_alloc_test` varre em todo build cada função `noexcept` de `src/` e `include/` atrás da alocação que pode lançar, e o comentário o cita para "It never throws".
- **R4 (campo ou código desconhecido nunca é comportamento indefinido): não se aplica.** Não há campo nem código desconhecido. O caso de borda, o handle fora de uso, tem resposta escrita.
- **R5 (alocação e liberação do mesmo lado): cumprida.** Só um inteiro cruza a fronteira. Nada alocado de um lado é liberado do outro.
- **R6 (nome sem colisão): cumprida no Linux, por varredura, e no Windows, por leitura.** Seção 5.
- **R7 (vocabulário, nunca frase): não se aplica.** Nenhum token novo.
- **R8, R9 e R10 (retornos de chamada e eventos): não se aplicam.** Nenhum retorno de chamada, nenhum evento novo.
- **R11 (memória emprestada é lida só durante a chamada): não se aplica.** A chamada não lê memória do programa; ela conta memória da própria biblioteca.

**Regras do `CONTRACT.md` que tocam o método:**
- **§12.5 (CQS):** consulta pura, sem efeito colateral.
- **§12.12 (menor surpresa):** o nome diz o que devolve, e o comentário fecha a leitura errada mais provável (seção 8.3, PONTO-1).
- **§6.2 (funções):** nenhum parâmetro, e o corpo previsto tem uma linha.
- **§6.1 (nomes):** substituído pela GL-21, que manda inglês, `snake_case` e nada de `m_`. O nome segue os exemplos da própria GL-21 (`runtime_version`, `frame_buffer`) e as consultas que a classe já tem (`width()`, `height()`).
- **§6.7 (regra de três), por analogia, porque a regra fala de código:** a fórmula passa a aparecer em dois comentários públicos. Na segunda vez, a regra manda registrar a repetição, e o registro é o PONTO-2 (seção 8.3).

**Leis:**
- **GL-19 (camadas, fronteira opaca):** o método mora no handle opaco. Acrescentar um método não virtual não muda o leiaute da classe, que continua sendo um ponteiro. Nenhum include de sistema operacional entra.
- **GL-22 (nenhuma exceção cruza a API):** `noexcept`, e não há erro a devolver.
- **GL-26 (os três contratos):** método novo é acréscimo compatível, e sobe o componente B da versão. Depois de publicado, o nome e o tipo de retorno não mudam sem quebra. É porta de mão única, e por isso a forma sobe ao líder.

---

## 7. A pergunta ao líder (GL-10)

A ordem (§2) fixa uma pergunta só, com três opções, a recomendada primeiro. A Emenda 1 (linhas 156 a 167) mudou a recomendação e a ordem das opções, e é a ordem dela que vale abaixo. O texto é o insumo; o main o converte em AskUserQuestion depois da revisão de API. A pergunta está escrita pelo efeito (GL-41).

**Pergunta:** "O programa vai poder perguntar a uma textura quanta memória do computador ela guarda. Onde ele pergunta, e em que tipo de número vem a resposta?"

**O que está em jogo entre a 1 e a 2 é uma escolha só:** seguir o costume da biblioteca, que dá todo tamanho em memória em `std::size_t` (F-1), ou dar um número de largura fixa, como fazem os motores que contam memória por objeto (F-4). Nos sistemas que o projeto suporta, os dois têm 64 bits (F-3), nenhum dos dois estoura (F-2 e F-5), e no Linux x86-64 os dois nomes dão até o mesmo tipo (F-6). A diferença está no que a assinatura promete e no que acontece fora desses sistemas. A 3 muda o lugar da pergunta, e não o número.

1. **Na própria textura, com `std::size_t` (recomendada pelo CTO na Emenda 1):** `texture.kept_bytes()`, ao lado de `width()` e `height()`.
   - **Efeito para quem usa a biblioteca:** pergunta à textura que já tem na mão, inclusive à do atlas (`atlas.texture().kept_bytes()`). O número vem no mesmo tipo de todo tamanho em memória que a biblioteca já publica (F-1), em qualquer compilação.
   - **Custo:** o tipo muda de tamanho numa compilação de 32 bits, que o projeto não constrói nem mede (F-3). Quem faz ponte para outra linguagem trata o `size_t`, como já trata nos outros tamanhos em memória.
2. **Na própria textura, com `std::uint64_t`:** a mesma chamada, com largura fixa.
   - **Efeito para quem usa a biblioteca:** o número tem 64 bits em qualquer compilação, como no Godot e na Unity (F-4), e como as contagens e as posições em arquivo que a biblioteca já publica (F-1).
   - **Custo:** vira o único tamanho em memória da API pública fora de `std::size_t` (F-1). No Linux x86-64 os dois nomes dão o mesmo tipo (F-6); numa compilação em que eles diferem, como a de 32 bits, somar este número aos outros tamanhos mistura dois tipos.
3. **No desenhador, que recebe a textura:** `renderer.texture_kept_bytes(texture)`.
   - **Efeito para quem usa a biblioteca:** precisa do desenhador à mão para perguntar, inclusive pela textura do atlas.
   - **Custo:** duas regras novas a escrever (a textura de outro desenhador e o desenhador movido). E o arquivo dele, `renderer_2d.hpp`, está proibido pela ordem (§5): a P2 pediria uma ordem nova.

### 7.1 Fatos que pesam na escolha (GL-27)

- **F-1 (FATO, a casa):** os tamanhos em memória publicados são `std::size_t`: `gltfx_image_view::bytes_per_row` (`core/image_view.hpp:63`); `min_bytes_per_row`, `min_pixels_bytes` e `min_scratch_bytes` de `gltfx_png_sizes` (`image/png_decode.hpp:151-158`); `bytes_per_row` de `gltfx_png_destination` (`image/png_decode.hpp:196`); e `pixels_bytes` de `gltfx_png_owned_image` (`image/png_decode_owned.hpp:60`). O `std::uint64_t` aparece em contagens, como as do relatório do quadro (`draw2d/frame_2d_report.hpp:108-203`), e em posições no dado lido: `gltfx_err::byte_offset()` (`core/err.hpp:274`, ao lado do caminho, da linha e da coluna) e `chunk_offset`, "Where the chunk starts in `file`" (`image/png_text.hpp:56-57`). A Emenda 1 (linha 141) escreve que nenhum cabeçalho público usa `uint64_t` para bytes; a forma exata é que nenhum o usa para tamanho em memória, porque essas duas posições contam bytes em `uint64_t`.
- **F-2 (FATO, por leitura):** os dois tipos comportam qualquer número que a função possa dar. O bloco só existe se o alocador o entregou, e o tamanho dele em bytes cabe em `std::size_t`, porque `ensure_room()` recusa antes o crescimento que passaria disso (`src/draw2d/pod_buffer.hpp:65`).
- **F-3 (FATO, o CI):** o CI constrói só sistemas de 64 bits. As cinco preparações do MSVC no arquivo pedem x64 (`.github/workflows/ci.yml:1028`, `:3730`, `:4533`, `:4880` e `:5181`); os jobs rodam em `ubuntu-24.04` e `windows-2025-vs2026`; e `-m32`, `-A Win32`, `i686` e `i386` não aparecem (contagem zero). A palavra `Win32` aparece três vezes, sempre como nome do backend de janela (`ci.yml:3972`, `:3982` e `:3997`). Nesses sistemas, pelas ABIs x86-64 do Linux e x64 do Windows, `std::size_t` tem 8 bytes. O código da biblioteca é escrito para valer também em 32 bits (`core/err.hpp:302-305`), mas nenhuma compilação de 32 bits é medida.
- **F-4 (FATO, a pesquisa, seção 2.4):** quem conta memória por objeto usa 64 bits de largura fixa (Godot `int64_t`, Unity `long`), e a Unity aposentou a versão de 32 bits porque ela parava em 2 GB. Isso separa 64 bits de 32; não separa `std::size_t` de `std::uint64_t` num sistema de 64 bits.
- **F-5 (conta):** uma textura de 32768 x 32768 com os 15 níveis, se a placa a aceitar, guarda 5 726 623 060 bytes, mais que 2^32 (4 294 967 296).
- **F-6 (FATO, medido nesta máquina, Linux x86-64):** no GCC 16.2.1 e no Clang 23.1.6, as macros predefinidas `__SIZE_TYPE__` e `__UINT64_TYPE__` são as duas `long unsigned int` (`-dM -E`, só pré-processamento). Ali, `std::size_t` e `std::uint64_t` são o mesmo tipo. No Windows isso não foi conferido.

### 7.2 Por que a recomendação mudou (Emenda 1)

A ordem justificava os 64 bits fixos com dois motivos: o tamanho igual em todo sistema, e "uma textura grande passa de 2^32 bytes". A primeira versão deste documento mostrou que o segundo não separa as duas larguras, e a Emenda 1 aceitou (linha 158): `std::size_t` tem 64 bits em todo alvo suportado (F-3), e a contagem é memória do próprio processo, que não passa do espaço de endereços (F-2). Sobra a largura fixa, que só pesa quando o número cruza processo, arquivo ou rede (linha 159), e este número, pela Emenda 1, não cruza nenhum dos três. A casa já segue essa linha: tamanho em memória em `std::size_t`, posição em arquivo em `std::uint64_t` (F-1). O costume decide (linha 160), e a recomendação passa à opção 1, com `std::size_t`.

---

## 8. Divergências, achados e pontos para o revisor

### 8.1 Divergências com a ordem

- **DIV-1, o nome do ramo.** A ordem escreve `w9b-texture-kept-bytes`. O ramo criado, e pedido na chamada desta fatia, é `w9b-kept-bytes`. Vale o da chamada.
- **DIV-2, a base.** A ordem diz `main` em `869ed260`. A árvore está em `99ae3fa9` (`origin/main`), que traz duas mesclas depois daquela: a PR #29 (desenho por atlas) e a PR #30 (versão 0.10.0.0). O `main` local ainda aponta `869ed260`. Reconferido nesta base:
  - as linhas que a ordem cita: `texture_2d_desc.hpp:76-95` e `:58-67` (a regra dos níveis está na linha 64), `texture_2d_impl.hpp:50-51`, `tests/CMakeLists.txt:2299` e `TODO.md:782`. Entre as duas bases, `texture_2d_desc.hpp`, `texture_2d.hpp`, `texture_2d_impl.hpp`, `texture_2d_facade.cpp`, `kept_texels.{hpp,cpp}` e `texture_update_kept.{hpp,cpp}` não mudaram (`git diff --stat 869ed260 99ae3fa9`);
  - a lista de arquivos da §0 continua fora dos dois ramos abertos (`git diff --name-only 869ed260...w9b-fill-polygon` e `869ed260...w9b-ninepatch`, às 21:29). O primeiro deu 112 arquivos, e não os 111 da ordem: o ramo `w9b-fill-polygon` ganhou um commit às 21:21 (`ed9205e5`), que acrescenta `tests/harness/slow_build.hpp`. O segundo deu 36;
  - a mescla do atlas tocou `CHANGELOG.md`, `tests/CMakeLists.txt`, `tests/header_hygiene_test.cpp`, `tests/texture_atlas_facade_test.cpp`, `src/draw2d/CMakeLists.txt` e `include/glintfx/draw2d/texture_atlas.hpp`, e também `include/glintfx/draw2d/renderer_2d.hpp` (100 linhas a mais), que a §5 já proíbe. Os dois ramos abertos tocam os seis primeiros: os cinco da §0 e `texture_atlas.hpp`. A P2 continua presa a eles, como a ordem diz.
- **DIV-3, a opção 3 e o proibido.** A opção 3 põe o método em `renderer_2d.hpp`, que a §5 proíbe. Se o líder a escolher, a P2 pede uma ordem nova.

### 8.2 Achados para a P1 e a P2, por leitura, e o que a Emenda 1 fez com eles

- **K-1, a referência constante.** `kept_texels::texels()` não é `const` (`src/draw2d/kept_texels.hpp:32`), e a `kept_byte_count(const texture_2d_impl &)` da ordem não conseguia chamá-la. **Procede** (Emenda 1, linha 135). **Resolvido:** a contagem vira `kept_texels::byte_count() const`, e `texels()` não muda (linhas 145 e 146).
- **K-2, o cabeçalho de GL.** Em `texture_update_kept.cpp`, a função teria de incluir `texture_2d_impl.hpp`, que puxa o `gl_functions.hpp` gerado, e o `texture_update_kept_test` só enxerga `src` (`tests/CMakeLists.txt:2216-2226`). **Procede** (linha 136). **Resolvido:** `texture_2d_impl.hpp` e `texture_update_kept.*` saem da P1 (linha 153).
- **K-3, a ligação da P2.** O `texture_atlas_facade_test` não compila `texture_update_kept.cpp` (`tests/CMakeLists.txt:2297-2301`), e a biblioteca esconde os nomes internos (`cmake/GlintfxLibrary.cmake:40`). **Procede para a P2 original** (linha 137). **Resolvido:** `kept_texels.cpp` já entra nos três alvos que importam (linhas 138 a 140), e nenhuma linha nova entra em `tests/CMakeLists.txt` (linha 148).
- **K-4, o `static_assert`.** A Emenda 1 põe o `static_assert(sizeof(gltfx_rgba8) == 4)` em `kept_texels.cpp` (linha 145). Ele é gêmeo do que já está no cabeçalho público (`include/glintfx/core/color.hpp:142`), que vale para todo arquivo que inclui `color.hpp`. O novo é redundante, e não custa nada.
- **K-5, o bloco e a contagem.** O bloco nasce com espaço para pelo menos 16 texels (`src/draw2d/pod_buffer.hpp:41` e `:61`; `texture_upload.cpp:135-143`). Numa cadeia de menos de 16 texels, o bloco é maior que a contagem: 2 x 2 com 1 nível dá 5 texels, 20 bytes, num bloco de 64 bytes. A contagem de A1 é a dos texels, e o comentário da seção 3.1 diz isso. A proposta de origem previa comparar a função com "a alocação real" (`.trabalho/cto-w8/ordem-t3-fix1.md:65`); essa comparação reprovaria nas cadeias pequenas, e a ordem atual não a pede.

**Registro:** a primeira versão deste documento sugeriu pôr a contagem como membro `const` de `kept_texels`. A Emenda 1 adotou a sugestão.

### 8.3 Pontos para o revisor da API

- **PONTO-1, o que a contagem soma.** A frase "By construction, the count reads only the size of this texture's own block of kept texels: it leaves out the memory around that block (the block can be a little larger than its texels)" é a promessa certa? A outra forma seria contar o bloco. Nesse caso, A1 ("exatamente") e o texto já publicado em `texture_2d_desc.hpp:83-86` ("4 bytes for each texel") deixariam de valer.
- **PONTO-2, a fórmula repetida.** A fórmula aparece de novo no comentário de `kept_bytes()`, além de `texture_2d_desc.hpp`. A ordem pede a frase de cada afirmação no comentário. O risco é os dois textos se separarem com o tempo. A outra forma é só apontar para `texture_2d_desc.hpp`, como `renderer_2d.hpp:506` já faz.
- **PONTO-3, o nome.** `kept_bytes` repete a palavra dos textos publicados (seção 5, notas). O risco de leitura errada é achar que o número soma toda a memória da textura, e o comentário fecha isso.
- **PONTO-4, A2 e A3 como promessa.** Escritas como estão, elas amarram o que a biblioteca guarda. A pesquisa de 05/12/2026 dá como ganho da função continuar certa se uma versão futura mudar o que se guarda, "por exemplo se a frente da perda de contexto decidir guardar cópia de todas as texturas" (`docs/pesquisa-textura-na-placa.md:208`). Nesse caso, a função continua certa, mas o texto de A2 e A3 muda, e um programa que confie no 0 deixa de valer.
- **PONTO-5, o portão de citação.** O comentário não usa o vocabulário fechado do `claim_citations_test` ("identical", "same on all", "every platform", "measured" e os outros da lista em `docs/api-conventions.md:7`). A única palavra da lista que aparece é "Proved", nas quatro frases de citação `Proved by:`, cada uma seguida, na mesma frase, do nome inteiro de um teste que existe (`tests/CMakeLists.txt:1954`, `:2194`, `:2290` e `:4197`). O "By construction" abre a frase sem "proved" antes, para não ser lido como citação de teste. O portão roda na P2.
- **PONTO-6, "k at least 1".** A ordem escreve A1 para k níveis e A3 para nenhum nível. O comentário diz que a fórmula vale de k = 1 em diante (seção 4, notas). O revisor confirma se a frase fica, ou se basta a exceção que vem logo depois, como em `texture_2d_desc.hpp` ("A texture without reduced levels keeps nothing either way").

---

## 9. Verificação deste documento

- **Varredura R6:** script em `scratchpad` (fora do repositório), com GNU grep 3.12, GCC 16.2.1 e Clang 23.1.6. Os controles positivos foram achados (`errno` 3, `minor` 1, `stdin` 1; `unix` 1 e `linux` 1 nas predefinidas do modo padrão), e os nomes candidatos deram zero, no modo padrão e com `-std=c++23` (seção 5). O `byte_count` rodou depois, à parte, com o mesmo resultado nos controles e zero para ele.
- **Números:** refeitos por uma soma independente dos níveis (Python). A4: 2044; 5 592 404, que é 4 x (4^11 - 1)/3; 49 148, que é 4 x (8192 + 4095). Casos da seção 4: 3 x 5 com 2 níveis, 18 texels, 72 bytes; 64 x 64 com 3 níveis, 5440 texels, 21 760 bytes; 64 x 64 com 6 níveis (a textura de A5), 5461 texels, 21 844 bytes. Seção 8.2: 2 x 2 com 1 nível, 20 bytes, num bloco de 64. Seção 7: 32768 x 32768 com 15 níveis, 5 726 623 060.
- **Tipos (F-6):** `g++ -dM -E` e `clang++ -dM -E` sobre uma entrada vazia, só pré-processamento: `__SIZE_TYPE__` e `__UINT64_TYPE__` saem `long unsigned int` nos dois.
- **Fontes:** cada arquivo baixado é igual, byte a byte, ao do commit citado na seção 2.1 (`cmp`, 07/12/2026, 21:15).
- **Citações de linha:** as deste repositório foram relidas nesta base (`99ae3fa9`), as da Emenda 1 na própria ordem, e as das outras bibliotecas nos arquivos fixados, antes de cada commit deste documento.
- **O bloco C++ da seção 3.1 não foi compilado:** a chamada desta fatia proíbe build. A sintaxe fica provada na P2, quando o bloco entrar no cabeçalho e passar pelo build e pelo `header_hygiene_test`.
- **Portões, rodados depois do primeiro commit deste documento (`f1258377`):**
  - o hook do commit (SPDX, dependência zero, travessão, formato) passou, e o de SPDX leu este arquivo;
  - o seletor (`tools/ci/seletor.py classificar`) pôs o arquivo na classe C5, texto com 69 leitores, no modo subconjunto. Nesse modo o `tools/preci.sh --changed` selecionaria testes que pedem build, e a chamada desta fatia proíbe build: ele **não rodou**;
  - `check_machine_paths.py`, pela fila `pesado3`: leu os 1599 arquivos rastreados, este incluído, e deu rc 0;
  - `check_docs_count_vocab.py`, pela mesma fila: deu rc 0, mas este arquivo é isento dele (o `is_exempt` do `check_dash_pubdoc.py`), e esse verde não diz nada sobre ele.
- **Este documento não tem código de `src/`, `include/` nem `tests/`.**
