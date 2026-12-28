# Auditoria de API: `push_clip_shape()` [PMU], R2D-CLIP-SHAPE F4

**Árvore revisada:** `1563818f35aa687514d265de2a209f7bb2cdd23d` (PR 380). **Regras:** `docs/api-conventions.md`. **Data:** 28/12/2026. O veredito do PR está em `docs/reviews/veredito-clip-shape.md`.

**Parecer (rodada 2, sobre `f53f1c7cda36d8ccc4735e3c0f1183c054f0b33c`): a API pode congelar, com a recusa como está agora.** Os achados A1 a A3 abaixo, escritos sobre `1563818f`, estão fechados. A quebra de compilação daquela rodada foi consertada em `8f6b0c4f`, que não muda a superfície pública (ver o veredito). O teto ainda não foi medido na placa, e o CI verde é obrigatório antes da mescla.

## Rodada 2

| Achado | Situação |
|---|---|
| A1, limite preso à tela | fechado: teto fixo de 65536 pixels, igual em qualquer tela, escolha do líder (D-WP1-0639). Todos os exemplos do A1 passam a ser aceitos. O comentário público diz o número |
| A2, recusa não dita | fechado: forma que sai da superfície não é recusada, e o comentário diz |
| A3, borda e raios desiguais | fechado pela leitura: os quatro cantos são testados; prova de pixel P20 pendente |

Regra por regra, sem mudança: a assinatura e os tipos públicos não mudaram desde a rodada 1. Mudou o comportamento (menos recusas, o que é compatível) e o texto de `invalid_value` em `frame_2d_report.hpp`.

O que se congela: publicado o teto, subir é compatível e descer não é. A recusa de forma girada com posição ou tamanho acima de 2^21 pixels continua, e está escrita.

# Rodada 1, registro (sobre `1563818f35aa687514d265de2a209f7bb2cdd23d`)

## Superfície nova

`include/glintfx/draw2d/clip_shape.hpp` (`gltfx_clip_edge`, `gltfx_clip_radius`, `gltfx_clip_corners`, `gltfx_clip_shape`) e `gltfx_renderer_2d::push_clip_shape(const gltfx_clip_shape &) noexcept`. Nenhum campo novo no relatório do quadro.

## Regra por regra

| Regra | Situação |
|---|---|
| R1, R2 | cumpre: `void`, com a recusa no relatório do quadro, como `push_clip_rect()` |
| R3 | cumpre pela leitura: o caminho da chamada não aloca |
| R4 | cumpre: valor de `gltfx_clip_edge` fora da lista é tratado como `smooth`, sem comportamento indefinido |
| R5 | cumpre: nada é alocado de um lado e solto do outro |
| R6 | o portão mecânico cobre tipos, membros e enumeradores; o resultado dele neste commit ainda não saiu |
| R7, R9 | cumpre: nenhuma frase nova, o motivo sai como `invalid_value` |
| R8, R10, R12 | não se aplicam |
| R11 | não se aplica: a forma é copiada na chamada e o comentário não precisa citar a regra |
| Layout | travado por `clip_shape_layout_test.cpp`; campo novo quebra a ABI, e o cabeçalho diz isso |
| Nomes, ordem dos cantos, valor zerado, unidade do giro | os aprovados pelo líder; coerentes com CSS e Canvas |

## Achados

### A1. O limite de raio não é o que um jogo espera

A regra: raio (depois do ajuste do CSS) maior que o maior lado da superfície mais 2 pixels devolve `invalid_value` e o recorte fica vazio.

- **CSS** reduz os raios em proporção e não tem teto: <https://www.w3.org/TR/css-backgrounds-3/#corner-overlap>.
- **Canvas `roundRect()`** só recusa raio negativo ou lista mal formada; raio grande demais é reduzido: <https://developer.mozilla.org/en-US/docs/Web/API/CanvasRenderingContext2D/roundRect>.
- **O resultado depende da tela:** o mesmo recorte vale em 1920 x 1080 e é recusado em 800 x 600, ou depois que o jogador encolhe a janela. O jogo não tem como prever isso sem refazer a conta da biblioteca.
- **Formas comuns batem no limite:** a revelação em círculo a partir de um canto em 1920 x 1080 precisa de raio até 2203, acima de 1922; um horizonte de planeta (círculo enorme com só o topo à vista) é recusado.
- **As palavras do líder** (25/12) falam em raio "gigantesco, que não tem como ser calculado exatamente na placa". Um raio de 2203 pixels não é isso. O número veio do desenho técnico, e não da decisão.
- O comentário público diz "the graphics card cannot be given exactly", o que um leitor não associa a um raio pouco maior que a tela.

### A2. Segunda recusa, sem menção pública

Forma que sai pela borda da superfície e cujos raios deixam de caber depois do encurtamento é recusada (quebra 2 do veredito).

### A3. A borda suave e a forma prometida

"As CSS scales them" hoje não vale para o desenho quando os raios são desiguais e um passa da metade do lado (quebra 1 do veredito).

## Opções para o limite de raio (decisão do líder)

1. **Recomendada:** aceitar qualquer raio até um teto fixo, grande e independente da tela, e recusar só acima dele. O teto é o maior que a placa calcula com o erro que aceitarmos, medido antes de ser escrito no cabeçalho. Custa trabalho no programa da placa: a precisão simples não é automática com raios na casa dos milhões.
2. Manter o limite de hoje e escrevê-lo por extenso no comentário público, com o caso da borda. Custa pouco, e o jogo passa a ter de contornar.
3. Não recusar: desenhar aproximado acima do que a placa calcula. Contraria a escolha de 25/12, então precisa revogá-la.

Uma vez publicado, afrouxar o limite é compatível; apertar, não. Se a escolha for a 2 por pressa, a 1 continua possível depois.
