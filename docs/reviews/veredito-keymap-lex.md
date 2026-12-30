# Veredito: revisão do PR 423, leitor em itens do texto do mapa de teclado (KEYMAP-LEX-TOKENS)

Veredito: APROVADO

Commit revisado: af59d56a87ecf3bb6adfbc35f2b80a8b0ac5246a

Rodada 1 (GL-12), 28/12/2026. A rodada 2, a última, está em seção própria no fim da parte em português. O texto da rodada 1 fica como registro; o que envelheceu está marcado como "histórico".

## Conserto do CI depois da aprovação

A rodada 1 aprovou `099c05ce`. No servidor, o trabalho Ubuntu da rodada 52397318861 (cabeça `fb90d2aa`) reprovou no `noexcept_alloc_test`. O commit `01a14386` troca, em `without_final_nul`, o `substr` por `remove_suffix`. Não é rodada nova de revisão: é a conferência de um conserto de CI, só desse commit.

- Comportamento igual, por leitura: visão vazia e visão sem zero final saem como entraram; com zero final, saem o mesmo início e um byte a menos, inclusive quando o texto é só o zero.
- Portão executado nesta máquina (`check_noexcept_alloc.py`): reprova a árvore de `fb90d2aa`, pelo único motivo do `substr` em `without_final_nul`, e aprova a de `01a14386`.
- (histórico) O teste do leitor não foi recompilado nem rodado para `01a14386`; fica para o CI. As conferências abaixo são as da rodada 1, sobre `099c05ce`.

## O que foi conferido executando

- Os cinco defeitos: o teste deste commit, compilado contra o leitor de `e8d0796c` (antes do conserto), reprova 6 casos de 31 (os cinco defeitos, mais a barra invertida no fim do texto); contra o leitor deste commit, 31 casos e 0 falhas, com ASan e UBSan (g++, só este teste).
- Término: um mutante que deixa de consumir o byte desconhecido reprova `every_byte_value_lets_the_stream_stop` e mais 4 casos. 300 mil textos aleatórios de até 39 bytes, em buffer do tamanho exato e sob ASan/UBSan, todos param.
- Texto real: os 249 arquivos de `symbols`, `keycodes`, `types` e `compat` de `/usr/share/X11/xkb` desta máquina passam sem nenhum erro.
- Byte zero: o `wayland.xml` do sistema diz que o `xkb_v1` é um texto terminado em zero. O comportamento documentado do `libxkbcommon` (lido pela web, nada copiado) tira um zero final, descarta zero dentro de comentário, aceita zero dentro de texto entre aspas (e corta o valor ali) e recusa zero onde começaria um item. A regra daqui é compatível.
- Nome de tecla: ASCII visível menos `>`, igual ao comportamento lido; o texto entre aspas sai sem decodificar, como o cabeçalho diz.

## O que o servidor ainda não provou

(histórico, rodada 1: a rodada 52393889301 foi cancelada; a situação posterior está na seção da rodada 2.)

A rodada de `099c05ce` (52393889301) estava na fila quando isto foi escrito: nenhum trabalho que compila ou roda o teste tinha terminado. Pela configuração, essa rodada é de camada 1 (modo `completo-fatia`): Fedora compartilhado e estático, Clang compartilhado e estático, CachyOS, sanitizer e Debug; no Windows só compila o modo compartilhado, sem rodar; Windows rodando (compartilhado e estático), Arch e Ubuntu são da camada 2, que fica de fora. Verde nessa rodada não é prova do teste em todo sistema (GL-04).

## Observações que não reprovam

- (histórico: o `0a281b6b` acrescentou os dois casos) Zero dentro de comentário ou de texto entre aspas não tem caso de teste; quem fizer o `KEYMAP-PARSE-CORE` precisa decidir o que fazer com o zero dentro de um texto.
- A linha `KEYMAP-LEX-TOKENS` do `TODO.md` diz "Concluído" antes do CI; só vale depois do check verde e da mescla. (histórico: o `e2f6d508` fez a linha antiga apontar para a nova) A linha antiga `KEYMAP-LEX` segue pendente sem apontar para a nova.
- D-WP1-0636: a ordem "Terminar agora (Recomendado)" confere com o transcript (28/12, 13:57), e a "Guardar (Recomendado)" de 24/12 também (07:30; o registro diz ~07:25).

## Rodada 2 (última), 30/12

O parecer é do main ("a revisão é do main", líder, 29/12): aprovado contra o critério escrito, que é a GL-12 (funciona, os portões passam, sem risco de segurança ou privacidade) e a linha `KEYMAP-LEX-TOKENS` do `TODO.md` (sem biblioteca externa, progresso garantido, interno). Camada N1 pesada: código da biblioteca que lê dado de fora. A revisão adversarial rodou sobre `e56cefb6`; o commit citado no alto junta o main a ele, sem mudar o leitor nem o teste do leitor.

### Números medidos (revisor, sobre cópias dos arquivos de `e56cefb6`)

- Teste commitado com clang 23, ASan, UBSan e `_GLIBCXX_ASSERTIONS`: 33 casos, 0 falhas.
- Comparação com um segundo leitor escrito a partir do contrato do cabeçalho: 4.000.000 de entradas aleatórias, 49,7 milhões de itens, os 7 tipos de erro exercitados, 0 divergência, 0 relato de sanitizer.
- libFuzzer: 3.000.000 de execuções com `-max_len=4096`, cov 322, pico de 466 MB, 0 falha observada, unidade mais lenta abaixo de 1 s.
- `/usr/share/X11/xkb` (`symbols`, `types`, `compat`, `keycodes`): 252 arquivos, 251 lidos até o fim; o único erro é `compat/README:28:75`, que não é XKB.
- Entradas enormes e aninhadas com `ulimit -s 128`: 17 formas, em 16 e 64 MiB, todas terminam, a mais lenta em 493 ms.
- Mutação (10 mutantes, o teto da GL-12 para N1): a comparação pegou os 10; o teste commitado pega 7, um deles (a retirada da guarda de fim de `bump`) só com as asserções da libstdc++.
- Portões sobre a árvore do revisor: `check_noexcept_alloc`, `check_dep_zero`, `check_layers`, `check_layer_direction` e `check_spdx` com saída 0; `clang-format`, `clang-tidy` e `cppcheck` limpos nos arquivos do leitor.
- Limites da GL-17: 20 funções em `xkb_lexer.cpp`, a maior com 35 linhas (`next`, `src/core/xkb_lexer.cpp:199-233`), no máximo 1 parâmetro e 3 níveis.
- Não rodou texto de mapa gerado por um compositor real.

### As cinco perguntas da GL-17

1. Motivo de mudança: um, o formato XKB (GL-06); o erro por valor (GL-22) e a camada `core/` (GL-19) são só a moldura (`src/core/xkb_lexer.hpp:11-16`).
2. Frase sem "e": o `lexer` divide o texto do mapa em itens com posição (`src/core/xkb_lexer.hpp:56-81`); cada método de leitura trata um tipo de item (`src/core/xkb_lexer.cpp:100-197`), e `next` entrega o próximo item ou o erro já guardado (`src/core/xkb_lexer.cpp:199-233`). `skip_blank_and_comments` (`src/core/xkb_lexer.cpp:82-98`) liga dois objetos do mesmo verbo.
3. O teste não monta o mundo: só uma `string_view`, em `drain` (`tests/xkb_lexer_test.cpp:38-50`).
4. Pelo `#include`: `cstddef`, `cstdint`, `expected`, `optional` e `string_view` (`src/core/xkb_lexer.hpp:5-9`); no `.cpp`, o próprio cabeçalho e `string_view` (`src/core/xkb_lexer.cpp:3-5`).
5. Quem paga a próxima feature: um tipo novo de item toca `token_kind` (`src/core/xkb_lexer.hpp`), um método `lex_` e um ramo em `next` (`src/core/xkb_lexer.cpp:213-227`); dos arquivos compartilhados, a fatia tocou só os dois `CMakeLists.txt`.

### Lacunas de teste, sem bloqueio

Nos três casos o código se comporta como o contrato pede na comparação do revisor, e nenhum caso do teste commitado prende o comportamento (GL-20):

- `0X` maiúsculo como hexadecimal (`src/core/xkb_lexer.cpp:115`);
- `DEL` (0x7F) recusado em nome de tecla (`src/core/xkb_lexer.cpp:27`);
- repetição do erro de comentário aberto (`src/core/xkb_lexer.cpp:204`).

### Contraprova do main

Sabotagem de outra família, que o revisor não tinha feito, sobre cópia do `src/core/xkb_lexer.cpp`: a quebra de linha dentro de comentário de bloco deixa de avançar o contador de linhas. Teste commitado compilado com clang, ASan, UBSan e `_GLIBCXX_ASSERTIONS`: sem a sabotagem, 33 casos e 0 falhas; com ela, 33 casos e 1 falha (`line_comment_and_block_comment_are_skipped`, `tests/xkb_lexer_test.cpp:128`). O teste pega.

### Servidor

A rodada 52666407830, verde, é da cabeça `c7427470`, não deste commit. Este commit precisa da rodada própria antes da mescla (GL-50). Nela, o Windows só compilou o leitor no modo compartilhado, e os dois casos de byte zero do `0a281b6b` não rodaram em Windows, Arch nem Ubuntu.

---

# Verdict: review of PR 423, keyboard map tokenizer (KEYMAP-LEX-TOKENS)

APPROVED on the commit named above. Round 1 (GL-12), 28/12/2026.

CI fix after approval (not a new review round): the Ubuntu job of run 52397318861 failed `noexcept_alloc_test`, and `01a14386` replaces `substr` with `remove_suffix` in `without_final_nul`. Behaviour is identical by reading, empty view and lone NUL included. The gate, run locally, rejects the tree of `fb90d2aa` for that single reason and passes `01a14386`. The lexer test was not rebuilt or rerun for it; the checks below are those of round 1, on `099c05ce`.

Checked by running it: the test of this commit fails 6 of 31 cases against the reader of `e8d0796c` and passes 31 of 31 against this one, under ASan and UBSan; a mutant that stops consuming unknown bytes is caught; 300 thousand random inputs all stop; the 249 XKB files of this machine lex with no error. The NUL, key name and undecoded string rules are compatible with the documented behaviour of `libxkbcommon` (read on the web, nothing copied) and with `wayland.xml`.

Not yet proven by the server: run 52393889301 was still queued. By configuration it is a first layer run: Windows only compiles the shared mode, and the Windows test runs, Arch and Ubuntu are left to the second layer. A green result there does not prove the test on every system.

Non blocking: no test for a NUL inside a comment or string; the `TODO.md` row says concluded before CI; the older `KEYMAP-LEX` row does not point to the new one.
