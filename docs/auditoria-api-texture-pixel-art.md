# Auditoria de API: `gltfx_texture_filter::pixel_art` (R2D-TEXTURE-FILTER-PIXELART, P0)

- **Ordem:** `.trabalho/w9b/ordem-r2d-texture-filter-pixelart.md`, passo P0.
- **Camada (GL-12):** N1 pesada, porque congela promessa pública (valor de enum append-only, GL-26; comportamento prometido).
- **Autor:** agente de implementação, na função de `tech-lead`. **Revisão r2** (`.trabalho/w9b/pixelart/revisao-r2.md`, rodada 2, GL-12; o arquivo não nomeia o revisor): veredito **REPROVADO**, motivo único o item 9 (salto de triângulo com `pixel_art` sem teste). O item 7 (texto desta auditoria) ficou fechado com ressalva, que é esta linha. **Item 9 fechado depois da r2** pelo commit `625b4bff` (teste `renderer_2d_impl_a_pixel_art_textured_triangle_reaches_the_card_as_value_3`); conferido pelo main em 06/12: com a sabotagem de `gl_frame_output.cpp` (`piece.pixel_art` trocado por `false` no ramo dos triângulos), `ctest` deu rc 8 e só esse caso falhou; sem a sabotagem, rc 0 (logs em `.trabalho/w9b/pixel-sab-logs/`).
- **Status das decisões:** D-WP1-0260 a 0264 são do CTO (Caetano), por delegação do líder de 05/12 ("Dúvidas com clevel"), e valem até a ratificação.

## 1. Fatos lidos

| Fato | Onde | Medido |
|---|---|---|
| O enum `gltfx_texture_filter` tem `nearest = 0`, `linear = 1` | `include/glintfx/draw2d/texture_2d_desc.hpp:21-33` | sim |
| O comentário do cabeçalho reserva o próximo valor com o nome antigo `R2D-SCALE-PIXEL-ART, W9-B` | `texture_2d_desc.hpp:10-13` | sim |
| A lista única de filtros conhecidos é `is_known_texture_filter` | `src/draw2d/texture_request_check.cpp:99-104` | sim |
| O par GL de cada filtro sai de `sampling_parameters_of`, com `nullopt` para filtro sem par | `src/draw2d/texture_sampling.cpp:39-50` | sim |
| O programa `u_textured` 1 lê por `textureProj`; 2 é a silhueta (alfa) | `src/draw2d/embedded_program.cpp` (fragmento, `#version 330 core`) | sim |
| O modo chega ao lote por `pending_piece` e é montado em `gl_frame_output.cpp:76` (triângulos) e `:83` (quadrilátero) em `batch_state{program, texture, 0[, stencil]}` | `src/draw2d/gl_frame_output.cpp:72-84` | sim |
| `textured_quad_paint` é montado só em `renderer_2d_impl_textures.cpp:157` e `textured_triangle_piece` em `:212` | `git grep` no ramo | sim |
| O atlas tem `filter` no descritor (`texture_atlas.hpp:159`) e o registro de textura tem `filter` (`texture_2d_impl.hpp:46`) | arquivos citados | sim |
| `u_textured` tem valores 0, 1, 2; `textured_value_of` (`vertex_stream.cpp:274-279`) os produz | sim | sim |

**Achado que para o P2:** a montagem do `batch_state` a partir de `pending_piece` mora em `src/draw2d/gl_frame_output.cpp`, que NÃO está na lista de arquivos autorizados (ordem, seção 5). Sem tocá-lo, o modo não chega ao lote. Ver a seção 6.

## 2. Técnica de pixel nítido com junta suave (derivação própria)

**Leitura de referência (GL-29, só para aprender):** o SDL 3.4 tem o modo `SDL_SCALEMODE_PIXELART` (wiki `SDL_ScaleMode`, lido nesta sessão). O arquivo `src/render/opengl/SDL_shaders_gl.c` do ramo `release-3.4.x` tem a função PIXELART. Foi lido por um resumo de ferramenta de busca, **não linha a linha**: a ordem exige arquivo e linha, e isso não foi conferido. A licença do `LICENSE.txt` no mesmo ramo tem o texto do zlib (conferido por texto, não pelo nome). Nada foi copiado: a fórmula abaixo é derivada aqui.

Ideia tirada da referência, que é só ideia: a junta fica no limite do texel, com largura igual a um pixel de tela, medida na derivada da coordenada de texel.

**Derivação (coordenada de texel `T = uv * tamanho`, em unidades de texel):**

```glsl
vec2 pixel_art_uv(vec2 uv, vec2 size) {
    vec2 t = uv * size;                        // uv já dividido por q (projetivo)
    vec2 base = floor(t) + 0.5;                // centro do texel
    vec2 d = t - base;                         // em [-0.5, 0.5)
    vec2 f = fwidth(t);
    vec2 w = clamp(f - 0.125 * f * (1.0 - f), vec2(1.0 / 65536.0), vec2(1.0));  // junta, eps = 1/8 (emenda abaixo)
    vec2 r = clamp((d - 0.5) / w + 0.5, 0.0, 1.0);     // junta à direita: 0 no miolo, 1 no vizinho
    vec2 l = clamp((-d - 0.5) / w + 0.5, 0.0, 1.0);    // junta à esquerda
    return (base + r - l) / size;              // GL_LINEAR mistura só dentro da junta
}
```

Por que cada restrição de D-WP1-0261 vale:

1. **Divide por q antes de tudo:** `uv = v_texcoord.xy / v_texcoord.z`. `fwidth` e as derivadas de `textureGrad` saem desse `uv`, não do `q`.
2. **Junta na fronteira entre texels, miolo lê o texel:** para `|d| < 0.5 - w/2`, `r = l = 0` e a coordenada é `base`, o centro do texel: a cor é a do texel (frase 2).
3. **Largura igual a um pixel de tela:** a rampa de `r` vai de 0 a 1 em `d ∈ [0.5 - w/2, 0.5 + w/2]`, então ocupa exatamente `w` texels, que é um pixel de tela (frase 3).
4. **Ampliado com fator inteiro, alinhado:** com fator `k`, `w = 1/k`. Os centros dos pixels caem em `d = ±1/(2k)`, `±3/(2k)`, ...; a borda da junta é `d = 0.5 - 1/(2k)`, que coincide com o centro do último pixel do miolo. Lá `r = 0` exato. Para `k = 2`, os valores são dyádicos e a conta é exata em ponto flutuante. Para `k = 3`, o erro de arredondamento deixa o peso da mistura em torno de 1e-7, abaixo de meio passo de 8 bits. O teste vai provar isso; não há tolerância nova (frase 4).
5. **Reduzido ou do tamanho dela, como `linear`:** `fwidth(t) >= 1` (texel menor que pixel, minificação) faz `w = 1`, e então `r - l = d` exato: a coordenada volta a ser `T` e o resultado é o do `linear` por construção, não por tolerância. Para os níveis reduzidos, `textureGrad` recebe as derivadas originais de `uv` (as de `textureProj`), então o nível escolhido é o mesmo do `linear` (frase 5).
6. **Derivadas em fluxo uniforme:** o ramo fica em `if (u_textured == 3)`, que é uniforme; `fwidth` e `dFdx` ficam legais.

**Emenda de 06/12/2026: ε = 1/8 (commit `1d712864`).** O item 4 acima descreve a fórmula de antes da emenda. Com `w = 1/k`, a borda da rampa caía exatamente no centro do último pixel do miolo; qualquer erro de precisão na derivada misturava o texel vizinho e mudava o byte. A fórmula agora estreita a faixa: `w = f - (1/8)·f·(1 - f)`, com `f = fwidth(t)`. Em fator inteiro `k >= 2`, a borda fica a `(1/8)(1 - 1/k)/2` pixel de tela do centro. Com `f >= 1` o `w` segue 1, e a restrição 5 não muda. O piso passa a ser `1/65536`, como nas restrições acima.

**Decisão do líder sobre o fator 1, de 06/12/2026, texto exato: "Trocar a prova no tamanho 1 (Recomendado)".** No fator 1 a faixa tem largura 1 e a borda cai no centro do texel. Por isso a perturbação Pt não é exigida nesse fator, e a promessa "amostrado como o `linear`" fica com a sua prova própria. Duas provas a substituem:

- **(a) Esboço local, fora do commit:** o `linear` com a mesma perturbação também falha no fator 1, nos dois modos de sRGB (4x2: 2 de 8 pixels iguais; 3x2: 3 de 6). Prova que a exigência Pt no fator 1 contradiz a promessa, e não a fórmula.
- **(b) Célula `LN1` no teste:** o `linear` é igual ao `nearest`, byte a byte, no fator 1, nas duas texturas e nos dois níveis de mip, em cada perna do CI.

Com ε = 1/8, a perturbação Pt continua obrigatória e passa nos fatores 2, 3, 4, 5 e 8 (e falha na fórmula antiga, em todos os fatores).

**Contagem:** a imagem final, sem perturbação, roda 1600 células com 0 reprovadas, nos fatores 1, 2, 3, 4, 5 e 8, com as texturas 4x2 e 3x2 e os dois níveis de mip, na perna Linux (Mesa 26.2.7, llvmpipe). A perna Windows foi medida depois, no CI do PR 27 (run `47704433039`, commit `45bfd37e`): no job "Windows - compartilhado", o `draw2d_texture_parity_test` rodou e passou (Test #218, Passed, 9,08 s); o job "Windows - estatico" e a "Paridade Linux x Windows" também passaram.

**Os limites de `w`**

- **Teto 1.0:** forçado pela restrição 5. Com `w = 1`, `r - l = d` exato e a coordenada volta a ser a do `linear`; com `w > 1` a identidade quebra (exemplo: `w = 2`, `d = 0.4` dá `r = 0.45`).
- **Piso:** o piso só existe para `(d - 0.5) / w` não dividir por zero, e não pode mudar pixel que a biblioteca desenhe. Decisão do líder, D-WP1-0295, opção 1: Valor 1/65536 (2^-16): exato em binary32, o quociente fica em no máximo 65536, e muda um pixel só quando um texel cobre mais de 65536 pixels de tela.
- **Coincidência registrada (GL-29):** a versão do P0 tinha `clamp(fwidth(t), 1e-5, 1.0)`, com os mesmos dois limites da função do SDL3 lida por resumo antes de a linha ser escrita (`src/render/opengl/SDL_shaders_gl.c`, ramo `release-3.4.x`, licença zlib conferida, nada clonado). O resto da fórmula difere: a rampa aqui é linear e de dois lados, e lá é `smoothstep` com a coordenada deslocada por meia caixa. Decisão do líder: D-WP1-0295.
- **`textureGrad` com as derivadas originais:** técnica aprendida da leitura (GL-29 permite aprender a técnica); é a única chamada do GLSL 330 que escolhe o nível reduzido pela coordenada original, e a restrição que a exige está na D-WP1-0261.

**Restrição de forma (D-WP1-0261, alcance):** a fórmula é para desenho alinhado aos eixos. Com rotação, `fwidth` alarga a faixa (a junta passa de um pixel). O texto público diz isso. Não há célula de quadrilátero girado nesta fatia.

**Suavização da junta:** a referência usa `smoothstep` na rampa; a fórmula acima usa rampa linear. A escolha é minha: a rampa linear é o que faz a identidade exata da restrição 5 e a largura de um pixel da restrição 3. Não é cópia de expressão.

## 3. Decisões (D-WP1-0260 a 0264)

- **D-WP1-0260 `pixel_art = 2` (nome).** Opções: `pixel_art` (escolhida, nome do SDL3, diz para quem serve), `pixelated` (palavra do CSS, reservada à `R2D-IMAGE-RENDERING`), `sharp_bilinear` (palavra de emulador). Valor 2, append-only (GL-26). **Conferido contra R6:** `pixel_art` é enumerador de `enum class`, escopado; não colide com macro nem com `std`. **Conferido contra R4:** valor desconhecido segue recusado por nome (`filter`).
- **D-WP1-0261 comportamento.** Ver a seção 2 e a tabela da seção 4. "Byte a byte" entra no texto da frase 5 só com prova de driver; **a frase 5 sai com "como `linear`", tolerância de um passo de 8 bits**. A frase 4 (fator inteiro, alinhado, igual a `nearest`) é provada byte a byte nos sistemas testados (llvmpipe), e o texto diz só o que o teste prova.
- **D-WP1-0262 atlas.** `is_known_texture_filter` aceita `pixel_art`; o atlas usa a mesma lista (`texture_atlas.hpp:159`). A borda estendida (`atlas_extrude.hpp`) vale para `pixel_art` como para `linear`, porque a junta lê o vizinho pelo filtro linear.
- **D-WP1-0263 silhueta e uniforme.** `u_textured` ganha 3 (textura `pixel_art`) e 4 (silhueta `pixel_art`). Valores 1 e 2 não mudam. `renderer_2d_impl_test` não é tocado. Lote quebra só quando o modo muda.
- **D-WP1-0264 camada e arquivos.** N1 pesada. O modo chega por campo novo, no fim (com valor padrão), em `textured_quad_paint`, `pending_piece`, `textured_triangle_piece` e `batch_state` (com `operator==`). **O preenchimento de `pending_piece` a partir do descritor da textura precisa de `gl_frame_output.cpp`, fora da lista (seção 6).**

## 4. Frases públicas e o teste que as prova (regra de 05/12: frase sem teste sai)

Texto candidato do comentário do valor `pixel_art` em `texture_2d_desc.hpp` (P5 o aplica):

```cpp
    // Drawn aligned to the screen axes (not rotated, not projected):
    // - larger than its size, each texel is a sharp block of its own colour, and only a band at
    //   most one screen pixel wide at each seam between two texels blends one into the other;
    // - at a whole multiple of the texel size and on the screen pixel grid, it equals `nearest`;
    // - at its size or smaller, it is sampled as `linear` is.
    // All three hold with and without reduced levels. Nothing is promised for a rotated or a
    // projected drawing.
    // Proved by: draw2d_texture_parity_test (the pixel_art cells: block centres and seam bands of a
    // 4 x 4 checkerboard at 2, 2.5 and 3.7; whole factors 1, 2 and 3 against nearest; scales 1
    // and 0.5 against linear; each with and without reduced levels).
    // Proved by: texture_desc_validation_test (the value is accepted, by name, on textures),
    // atlas_cell_test (and on atlases), texture_sampling_test (its GL pair is the linear pair).
```

> Texto aprovado pela D-WP1-0293 (ordem r2, 05/12/2026). Retiradas, com a citação de cada uma (GL-27): a frase 6 (silhueta), porque não há teste dela (regra de 05/12, "frase sem teste sai do texto"); a frase 7 (luz linear), porque a célula da junta aceita as duas ordens de conversão e a linha 7 do critério manda tirá-la nesse caso; e "a rotated quad widens that band", que é promessa de comportamento sem teste. O alcance "alinhado aos eixos" fica como limite, e não como promessa.

| # | Frase | Teste que a prova | Estado |
|---|---|---|---|
| 1 | valor `pixel_art = 2`, aceito na textura e no atlas | `texture_desc_validation_test` (P1), enumeração fechada: aceitos 0, 1, 2; recusados 3 e 255 por nome `filter` | provada: texture_desc_validation_test e atlas_cell_test (C1) |
| 2 | ampliada, o centro de cada bloco tem a cor do texel | `draw2d_texture_parity_test`: xadrez 4x4 ampliado por 2, 2,5 e 3,7; centro de cada bloco igual ao texel, tolerância de um passo de 8 bits | provada: PA2, xadrez 4x4, 96 blocos (C4) |
| 3 | só numa faixa de um pixel de tela em cada junta a cor passa ao vizinho, em luz linear | o mesmo teste: pixels fora da faixa iguais ao bloco; o pixel na faixa entre as duas cores | provada: PA3, 144 juntas (C4) |
| 4 | fator inteiro, alinhado, igual a `nearest` | o mesmo teste, fatores 1, 2, 3, 4, 5 e 8, `pixel_art` contra `nearest` byte a byte | provada: PA4, com e sem níveis, nos fatores 1, 2, 3, 4, 5 e 8, provados no llvmpipe local e no CI do Windows (run 47704433039) |
| 5 | do tamanho dela ou reduzida, como `linear`, com e sem níveis reduzidos | o mesmo teste, fatores 1 e 0,5, com 0 e com todos os níveis, `pixel_art` contra `linear`, tolerância de um passo de 8 bits | provada: PA5; o texto foi estreitado para 'do tamanho dela ou reduzida' (D-WP1-0293) |
| 6 | a silhueta de sombra segue o modo da textura | borda dura no fator 3, igual à do sprite; entra por `draw2d_texture_parity_test` (o arquivo de sombra só se o relatório pedir) | retirada (D-WP1-0293) |
| 7 | a mistura da junta é em luz linear | coberta pela frase 3: a textura é sRGB e o GL decodifica antes de misturar | retirada (D-WP1-0293) |

Frases sem linha nesta tabela não entram no texto. O comentário candidato acima não promete nada além destas linhas.

## 5. Conferência R1 a R11 (`docs/api-conventions.md`)

- R1 (tipo de retorno): nenhuma assinatura nova pública.
- R2 (`[[nodiscard]]`): as funções novas são internas (`texture_sampling`, `vertex_stream`).
- R3 (`noexcept` na fronteira): nada novo cruza a fronteira.
- R4 (campo desconhecido): valor fora do enum segue recusado por nome; o `switch` novo tem caso para `pixel_art`, sem `default`.
- R5, R8, R9, R10: não se aplicam.
- R6 (nome público): ver D-WP1-0260.
- R11 (memória emprestada): nada novo.

## 6. Parada: arquivo fora da lista

Para P2 é preciso mudar `src/draw2d/gl_frame_output.cpp`, linhas 76 e 83 (`batch_state{program.program, piece.texture, 0}` e `batch_state{program.program, piece.texture, 0, piece.stencil}` ganham `piece.pixel_art`). Sem isso, o lote nunca recebe o modo. Nenhum outro arquivo fora da lista foi necessário até aqui. Pedido: incluir `src/draw2d/gl_frame_output.cpp` na lista (duas linhas), ou o CTO decide outro caminho. Até a decisão, o P2 não é executado.

Resolvida: o main autorizou `src/draw2d/gl_frame_output.cpp`, duas linhas (commit `29e6bc82`).

## 7. Pendências declaradas

> Revisão de API (P0): feita pelo CTO (Caetano) em 05/12/2026, no lugar do `software-architect` (desvio D-WP1-0294). **APROVADA** com o texto da §4 desta versão. Conferido: **R4**, um valor fora da lista é recusado pelo nome `filter` na textura (texture_desc_validation_test) e no atlas (atlas_cell_test); **R6**, `pixel_art` é enumerador de `enum class` e não está em nenhuma das listas de macro e de nome padrão da R6, e o portão mecânico public_name_collision_test passa (log da r2); **GL-26**, o valor 2 fica no fim, append-only; **R1, R2, R3, R5 e R8 a R11**, nada novo na superfície pública. Desvios declarados: a revisão veio depois do código, e quem aprova o texto é quem o escreveu (D-WP1-0293). A conferência independente fica com o `tech-lead`, na revisão r2, e com o líder, na ratificação de D-WP1-0260, 0261 e 0293.
- Leitura linha a linha da função PIXELART do SDL: NÃO feita (só resumo).
- Prova em pixel (P4): depende do contêiner (GL-09) e da fila `pesado3`; não rodou.
- Nada disto fala por outras plataformas (GL-04): a prova é por software (llvmpipe) no contêiner; as outras plataformas esperam o CI.
