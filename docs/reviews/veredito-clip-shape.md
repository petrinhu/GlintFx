# Veredito: revisão N1 pesada do PR 380, recorte com cantos arredondados e giro (R2D-CLIP-SHAPE)

Commit revisado: 1563818f35aa687514d265de2a209f7bb2cdd23d

Veredito: REPROVADO

Rodada 1 de no máximo 2 (GL-12). A revisão de API dedicada está em `docs/reviews/auditoria-api-clip-shape.md`.

## Critério de pronto, escrito antes de ler a implementação

Ao escrevê-lo eu já tinha visto o cabeçalho público e o diff dos comentários públicos, e nada da implementação.

- C1: `push_clip_shape()` faz o que o comentário público promete.
- C2: o CI do commit exato executa e conta os testes novos, inclusive P11 a P19, nos sistemas que a promessa alcança.
- C3: nenhum comportamento indefinido, exceção cruzando a API ou `noexcept` falso a partir de dado do jogo.
- C4: a API cumpre R1 a R12 e a regra de recusa é a que um jogo espera.
- C5: GL-17 (40 linhas, 4 parâmetros, 3 níveis) no código de produto mudado.
- C6: a perna vermelha foi vista ou pode ser mostrada; nenhum portão conta zero como sucesso.

## Quebras

### 1. O programa da placa pinta fora do recorte quando os cantos são diferentes (C1)

`src/draw2d/clip_shape_glsl.cpp`, função `clip_shape_distance`, escolhe o raio só pelo quadrante do pixel. A regra do CSS permite que um raio passe da metade do lado, desde que o vizinho seja menor (por exemplo, só o canto superior esquerdo com raio igual ao quadrado inteiro). Nesse caso o arco atravessa o meio da forma, e os pixels do outro lado são julgados com o raio do canto errado. O código da CPU trata isso (`inside_shape`: "Every corner is tested"); o da placa não.

Conta feita com a função da placa transcrita para Python: forma de 200 x 200, canto superior esquerdo 200, os outros 0. São 1732 pixels pintados que o recorte deveria cortar. Exemplo: o pixel (105,5; 1,5) fica 19,8 pixels fora do arco, e a placa o dá como 1,5 pixel dentro.

Nenhum teste vê isso: `tests/clip_shape_glsl_test.cpp` confere só a estrutura do texto, e em P11 a P19 o oráculo usa um único par de raios nos quatro cantos.

Para fechar: testar todos os cantos na placa, como a CPU, e acrescentar um caso de pixel com quatro raios diferentes, um deles maior que a metade do lado, visto vermelho sobre o programa atual.

### 2. Recusa que o texto público não diz, em formas comuns cortadas pela borda da tela (C1, C4)

`clip_shape_reduce_for_surface` também recusa quando, depois de encurtar os lados que saem da tela, os raios deixam de caber. O texto público de `push_clip_shape()` lista só raio grande demais e forma girada acima de 2^21. Superfície de 800 x 600: um círculo de raio 500 com `x = -900` (o raio está abaixo do limite de 802) tem a largura encurtada de 1000 para 902, os dois raios somam 1000, e o recorte vira vazio, contado como `invalid_value`. Um círculo que sai pela borda esquerda simplesmente some.

Para fechar: não recusar esse caso. Se a decisão for recusar, o texto público tem de dizê-lo.

### 3. Limite de raio amarrado ao tamanho da tela (C4)

Ver o achado A1 da auditoria de API. O número do limite precisa de decisão do líder antes do conserto.

### 4. GL-17 (C5)

- `gl_frame_output::build` (`src/draw2d/gl_frame_output.cpp`) passou de 35 para 54 linhas.
- `pack_one` (`src/draw2d/clip_shape_buffer.cpp`) tem 5 parâmetros.

## CI do commit revisado (C2, C6)

Execução 52393817493 (PR, sem rótulo). Às 18:59 de 28/12 só `Mudancas` e `Gitleaks` tinham terminado; o resto estava na fila ou em andamento. **Nada aqui é verde medido.**

Pela leitura do `ci.yml` e de `tools/ci/ci_camadas.py`:

| Onde | P11 a P19 (pixels) | Como conta |
|---|---|---|
| Contêiner Wayland do Fedora, `plain` e `asan` | executa nesta execução | código de saída em `results.tsv`; piso de 79 verificações dentro do teste |
| Windows | **não executa neste PR** (só compila; camada 2 exige o rótulo `fecha-parte` ou o envio ao `main`) | na camada 2: `ctest`, mais o passo que lê as linhas `PIXELS` (piso 11, o antigo; quem segura os casos novos é o piso 79 do teste) |
| CachyOS, Ubuntu, Arch | não executam, como P1 a P10 | não há |

Antes da mescla: a rodada 2 deve rodar com o rótulo `fecha-parte`, senão a promessa de pixel vai ao `main` sem nunca ter rodado no Windows.

Perna vermelha: não foi executada, e é barata de mostrar. Um ramo mutante que apague a linha `color *= clip_coverage(...)` dos dois programas, disparado com `gh workflow run ci.yml --ref <ramo mutante> -f modo=so-o-job-pedido -f job=mutante-wayland-plain`, roda só o contêiner. Atenção: pela expressão da matriz do trabalho `wayland-container`, o `job` escolhido define qual perna sobra; conferir no log qual das duas rodou. O vermelho do caso de quatro raios (quebra 1) sai do próprio programa atual, sem mutante.

## Unidades novas e as cinco perguntas da GL-17

| Unidade | Leis que a mudariam | Frase sem "e" | Teste monta o mundo | `#include` | Quem paga a próxima |
|---|---|---|---|---|---|
| `draw2d/clip_shape.hpp` (público) | GL-26 | os valores da forma de recorte | não | só `core` | ele mesmo |
| `renderer_2d_impl_clip.cpp`, `renderer_2d_facade_clip.cpp` | GL-22 | as chamadas de recorte | usa placa falsa | curto | arquivos próprios |
| `clip_shape_buffer.cpp` | GL-31 | empacota a cadeia no bloco | não | curto | ele mesmo |
| `clip_block_binding.cpp`, `clip_chain_binding.cpp`, `clip_chain_upload.cpp` | GL-31 | liga ou envia o bloco | placa falsa | curto | ficam parados |
| `clip_chain_segment.cpp` | GL-22 | monta a carga de um trecho | não | curto | ele mesmo |
| `clip_shape_glsl.cpp` | GL-31 | o texto do programa de cobertura | não | nenhum | ele mesmo |
| `buffer_upload.hpp` | GL-31 | o único caminho de envio | placa falsa | GL e erro | ele mesmo |
| `gl_frame_output.cpp` (cresceu) | GL-31, GL-22 | emite o trecho na placa | placa falsa | vários do `draw2d` | recebeu quase toda a fatia; `build` já estourou (quebra 4) |

Fora o que está nas quebras, nenhuma unidade reprova.

## Fora deste veredito

Não rodei construção, suíte nem pixels nesta máquina (dispensa do líder de 28/12). As contas das quebras 1 e 2 são leitura do código com aritmética em Python, não execução da biblioteca. A linha do `TODO.md` não foi tocada.
