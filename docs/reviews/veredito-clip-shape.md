# Veredito: revisão N1 pesada do PR 380, recorte com cantos arredondados e giro (R2D-CLIP-SHAPE)

Commit revisado: 03438ca764dad61d1684f1bec94565b4f45fe305

Veredito: APROVADO

**Aprovado para revisão, ainda não para mesclar: o CI verde no head, com o rótulo `fecha-parte` e os casos de pixel P1 a P21, continua obrigatório antes da mescla (GL-50 e D-WP1-0640).** Às 19:27 de 28/12 não havia CI verde.

## Conferência extra, só do que veio depois de 28/12 (feita pelo main, 30/12)

Liberada pelo líder, sem critério novo; a revisão é do main por fala dele em 29/12. Lido o diff de `8f6b0c4f` até `f0aa0716`: no código do framework muda só o programa do recorte (`clip_shape_glsl.cpp`: o arco chato conta também até meio pixel além da linha do centro do canto, e a coordenada no eixo recebe o piso de 0,0001 px antes da bisseção) e textos dos cabeçalhos de desenho; nos testes, além dos casos P21 e P22 (vistos vermelhos em contêiner antes do conserto) e das marcas para o conferidor do Windows, a faixa suave do P14 passa a ser julgada entre dois valores escritos antes (ideal e sem a segunda sombra), com a célula nova "faixa escurece menos" (não vista vermelha: sabotagem fora do escopo pela L-27). Run 52764651856: 32 trabalhos, sem falha; no Windows, compartilhado e estático, 37 linhas de pixel cada, 0 ruins, P14 suave com mais_claras=152. CachyOS, Ubuntu e Arch sem conferência por pixel do desenho 2D, dispensados pelo líder nesta data.

## Conferência do conserto (exceção à GL-12, D-WP1-0640)

O líder autorizou, em 28/12 às 19:24, "Sim, só desse conserto (Recomendado)": conferir apenas o ajuste feito depois da rodada 2. Nada mais foi reaberto.

- A mudança de código de `7a65da25` (o registro da rodada 2) até `8f6b0c4f` apaga só `same_radius` e `same_corners` de `src/draw2d/clip_shape.cpp`; o resto é a entrada D-WP1-0640 no diário de decisões.
- Nenhuma referência às duas funções sobra em `src/`.
- O arquivo compila sozinho com `-std=c++23 -Wall -Wextra -Werror` (rc 0, GCC desta máquina).
- O número `D-WP1-0640` não colide com os ramos locais e remotos.

O que esta conferência não cobre: os demais arquivos, os outros compiladores e os testes. Isso é do CI.

A parte abaixo é a rodada 2, sobre `f53f1c7c`, mantida como registro. A reprovação dela tinha uma única quebra, que este conserto fecha.

# Registro da rodada 2 (GL-12), sobre `f53f1c7cda36d8ccc4735e3c0f1183c054f0b33c`

Pelo critério da rodada 1. A rodada 1 reprovou `1563818f`; o texto dela está no commit `5d5cdcfa`, neste mesmo caminho. A revisão de API está em `docs/reviews/auditoria-api-clip-shape.md`.

## A quebra que sobrou: o commit não compila (C2)

`src/draw2d/clip_shape.cpp`, linhas 59 a 66: `same_radius` e `same_corners` ficaram sem uso depois que a redução deixou de recusar por ajuste do CSS. Medido nesta máquina, um arquivo só:

```
g++ -std=c++23 -Wall -Wextra -Werror -c src/draw2d/clip_shape.cpp
error: 'same_corners(...)' defined but not used [-Werror=unused-function]
```

O projeto compila com `-Werror`, então a biblioteca não constrói e nenhum teste roda sobre este commit, inclusive os de pixel. Uma cópia do mesmo arquivo sem as duas funções compila; `clip_shape_buffer.cpp`, `clip_shape_glsl.cpp` e `tests/clip_shape_test.cpp` compilam. Os outros arquivos mudados não foram compilados aqui.

Para fechar: apagar as duas funções e ter o CI verde do commit resultante, com o rótulo `fecha-parte`.

## As recusas da rodada 1

| Recusa | Situação |
|---|---|
| 1. Placa pinta fora do recorte com cantos diferentes | **Fechada pela leitura e pela conta.** O programa testa os quatro cantos. A mesma transcrição em Python, forma de 200 x 200 com um canto em 200: 1732 pixels errados antes, 0 agora. P20 prova na placa, ainda sem execução |
| 2. Forma que sai da tela era recusada | **Fechada pela leitura.** O lado cortado fica com pelo menos duas vezes o teto de raio, então o ajuste do CSS nunca muda nada; a forma inteiramente fora vira forma sem área, sem contar recusa. Casos de CPU cobrem os dois; o texto público agora diz |
| 3. Limite de raio preso ao tamanho da tela | **Fechada.** Teto fixo de 65536 pixels, escolha do líder "Teto fixo e grande (Recomendado)" |
| 4. GL-17 | **Fechada.** `build` com 35 linhas, `build_clip_programs` com 14, `pack_one` com 4 parâmetros |

## O número 65536

Refiz a conta por conta própria: a função de distância à elipse do programa, em precisão simples simulada, contra a dupla, 20 mil pixels por caso, sete formas de eixo até 65536. Maior erro junto à borda: **0,0091 pixel** (círculo no teto). Confere com o "cerca de 0,01" da D-WP1-0639 e cabe na folga de 0,06 do teste. Limite da conta: ela não simula o arredondamento de uma placa real nem o do centro da forma (até cerca de 0,016 pixel numa forma encurtada). A medida na placa é o P21, que só o CI roda, em desenho por software. O líder pediu a medida no caminho da placa antes de publicar: ela **ainda não existe**.

Número da decisão: `D-WP1-0639` não colide. Os ramos abertos usam 0635 a 0638, e nenhum outro usa 0639.

## Borda suave onde dois arcos se cruzam

Aceitável sem nota no texto público. O programa toma o maior das distâncias, que num vértice pinta um pouco mais que a distância exata. Entre arcos de cantos opostos, numa amostra de 20 mil formas, não achei cruzamento no meio do arco: eles só se encontram nas pontas, em ângulo de 90 graus, como num canto reto. O excesso fica a menos de um pixel do vértice, dentro da faixa de um pixel que o texto já declara, e não passa de cerca de 0,15 de cobertura. Os cantos retos já se comportavam assim.

## CI

- `52397753998` (este commit, PR com `fecha-parte`): na fila às 19:22. **Vai reprovar na construção.**
- `52397249214` (vermelho do programa antigo, ramo `mut/clip-quadrante`, commit `d524996c`): na fila às 19:22. **Vermelho ainda não visto.** O P20 suave daquele commit não vale como prova, segundo o implementador; valem os casos duros.
- Falta, depois do conserto: construção e suíte verdes nos sistemas do `fecha-parte`; P1 a P21 no contêiner do Fedora (`plain` e `asan`) e no Windows, com o piso de 107 verificações; CachyOS, Ubuntu e Arch não rodam casos de pixel de recorte.

## Unidades e GL-17

As respostas da rodada 1 continuam valendo. Unidades novas desta rodada: `release_base` e `build_clip_programs` (mudam com a GL-31, frase sem "e", placa falsa, sem inclusão nova, ficam em `gl_frame_output.cpp`); `clip_corner` no texto do programa (GL-31, corta a caixa por um canto, sem inclusão).

## Fora deste veredito

Não rodei construção completa, suíte nem pixels (dispensa do líder de 28/12, "Confirmo (Recomendado)"). As contas em Python transcrevem o programa, não o executam. `TODO.md` não foi tocado.
