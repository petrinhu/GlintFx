# Prova vermelha de LOOP-OPEN-VALIDATION-GAP (refeita no servidor)

**Data:** 27/12/2026
**Linha do TODO.md:** `LOOP-OPEN-VALIDATION-GAP`
**Decisão do líder:** 26/12/2026, 23:49, *"Refazer no servidor (Recomendado)"*
**Código sob teste:** `refuse_if_closed()` em `src/platform/loop/loop_facade.cpp` (checagens de `display`, `window`, `context`, nesta ordem; P10 de `docs/gl-loop-portability-matrix.md`)
**Teste:** `tests/parity/loop_parity_test.cpp`, bloco P10 (quatro checagens `check()`: `recusa_open_contexto_fechado`, `recusa_open_janela_fechada`, `recusa_open_display_fechado`, `recusa_open_display_antes_de_janela`)
**Motivo da refação:** a prova vermelha de 24/12/2026 (nota do commit `c7e9be8d`) rodou na máquina local e os logs locais, não versionados, se perderam. Esta refação roda só no CI do servidor (GL-09, GL-45): nenhuma compilação nem execução local.

## Origem dos mutantes

O commit `7ce074e7` só atualizou o texto de status da célula P10 e do comentário de `loop_parity_test.cpp`; não contém a matriz de mutantes. As três mutações vêm da nota de `TODO.md` no commit `c7e9be8d`: sem a checagem de `window`, sem a de `display`, e com a ordem trocada (`window` antes de `display`).

## Método

- Um branch descartável por mutante, criado a partir de `origin/main` (`be935b88`), um mutante por build. Nenhum PR aberto para `main`.
- Disparo por `workflow_dispatch` do `ci.yml` em cada branch, sem PR.
- O controle é o próprio `main` (`be935b88`), disparado também por `workflow_dispatch`.
- Veredito lido do log de falha de cada run (`gh run view <id> --log-failed`), para as runs listadas abaixo. Os logs salvos são locais e não versionados; a fonte verificável é a própria run no servidor.

## Primeira rodada: sem valor como prova

| Mutante | Branch | Run | Resultado |
|---|---|---|---|
| 1, sem checagem de `window` | `mut/loop-open-1` (`ef9223eb`) | 52047894181 | caiu na compilação: `loop_facade.cpp:116:85: error: unused parameter 'window' [-Werror=unused-parameter]` |
| 2, sem checagem de `display` | `mut/loop-open-2` (`94b3b3b9`) | 52047897935 | caiu na compilação: `loop_facade.cpp:116:56: error: unused parameter 'display' [-Werror=unused-parameter]` |

O CI compila com `-Werror`. Remover a checagem deixa o parâmetro sem uso, e a falha veio do compilador, não do teste. Corrigido em um segundo commit por branch com `static_cast<void>(window);` ou `static_cast<void>(display);`, sem amend nem force push: `mut/loop-open-1` em `22062b8b`, `mut/loop-open-2` em `51d0d71a`.

## Segunda rodada: veredito do teste

| Mutante | Branch (commit) | Run | Job | Célula que reprovou | Recebido | Veredito do teste |
|---|---|---|---|---|---|---|
| 1, sem `window` | `mut/loop-open-1` (`22062b8b`) | 52056156234 | Container Wayland isolado, `asan` | `recusa_open_janela_fechada` | `invalid_argument/context` (esperado `invalid_argument/window`) | `FALHOU`; `loop_parity_test: FAIL - 1 de 27 assercoes reprovaram` |
| 2, sem `display` | `mut/loop-open-2` (`51d0d71a`) | 52056159225 | Container Wayland isolado, `plain` | `recusa_open_display_fechado` | `invalid_argument/context` (esperado `invalid_argument/display`) | `FALHOU` |
| 2, sem `display` (mesma run) | idem | idem | idem | `recusa_open_display_antes_de_janela` | `invalid_argument/window` (esperado `invalid_argument/display`) | `FALHOU`; `loop_parity_test: FAIL - 2 de 27 assercoes reprovaram` |

Nas duas runs, as demais células passaram com `OK` (`recusa_open_contexto_fechado`, e as que não tocam o mutante).

## Terceira rodada: ordem trocada (mutante 3)

Branch `mut/loop-open-3` (`8563547d`), run 52047902238, job `Container Wayland isolado, asan`: a célula `recusa_open_display_antes_de_janela` falhou (`invalid_argument/window`, esperado `invalid_argument/display`); `recusa_open_contexto_fechado`, `recusa_open_janela_fechada` e `recusa_open_display_fechado` passaram com `OK`. Resultado: `loop_parity_test: FAIL - 1 de 27 assercoes reprovaram`.

## Controle

O controle é a run 52047905272 (`main`, `be935b88`). Lida em 28/12/2026: nos jobs `Container Wayland isolado` `plain` (160937165882) e `asan` (160937165840), as quatro células do P10 saíram `OK` e o teste avaliou `27 de 27` asserções. A run como um todo concluiu em `failure` por jobs fora do teste (lock Fedora, repositório CachyOS e Gitleaks).

## Falhas fora do teste (não são prova)

As runs dos mutantes também tiveram falhas em outros jobs, nos mesmos passos para todos os mutantes: `gerar_cachyos_repo` (download de `archlinux-keyring` por `git+https`), `Gera o lock Fedora da onda (CI-PIN-PKG-B)` e `Gitleaks`. São falhas de ambiente ou de outro portão, não do teste de laço. Não foram repetidas nesta prova. As linhas `MESA: error: ZINK: failed to choose pdev` que aparecem no log são a mensagem que o Mesa emite quando o Zink não acha dispositivo Vulkan no contêiner, e não o veredito do teste (busca na web de 27/12/2026: [Launchpad, Mesa ZINK failed to choose pdev](https://bugs.launchpad.net/ubuntu/+source/mesa/+bug/2066353); [Mesa, ZINK choose_pdev](https://lists.freedesktop.org/archives/mesa-commit/2022-April/131932.html)).

## O que fica provado e o que não fica

- **Provado no servidor:** com cada uma das três mutações, o teste reprova na célula prevista, e nomeia a recusa errada com o valor recebido. O teste distingue as três mutações.
- **Não provado aqui:** a prova contra janela real fora do contêiner (não aplicável, a prova é unidade do laço).

## English summary

This record redoes, on the server only, the red proof of LOOP-OPEN-VALIDATION-GAP, lost after the local run of 24/12/2026 (commit `c7e9be8d`). Three disposable mutants of `refuse_if_closed()` in `src/platform/loop/loop_facade.cpp` were run through `workflow_dispatch` on branches `mut/loop-open-1..3`, one mutation per build: no window check, no display check, and window checked before display. Mutant 3 (order swapped, run 52047902238) failed exactly on `recusa_open_display_antes_de_janela` (received `invalid_argument/window`). Mutants 1 and 2 first failed to compile under `-Werror=unused-parameter`, which is not evidence; after a second commit per branch that marks the parameter used, mutant 1 (run 52056156234) failed on `recusa_open_janela_fechada` (received `invalid_argument/context`), and mutant 2 (run 52056159225) failed on `recusa_open_display_fechado` and `recusa_open_display_antes_de_janela`. The control run on `main` (52047905272), read on 28/12/2026, shows all four P10 cells `OK` (27 of 27 assertions) in the `plain` and `asan` Wayland container jobs; the run as a whole failed on unrelated jobs. Unrelated job failures (CachyOS keyring fetch, Fedora lock, gitleaks) were observed and not rerun. No local compile or run was made (GL-09, GL-45).
