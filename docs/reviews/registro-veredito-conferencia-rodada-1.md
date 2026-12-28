# Revisão do PR #399 (conferência da tabela), primeira rodada

Veredito: REPROVADO
Commit revisado: 12ebdf44a3276411b1ff0e646e8dc4603b0704ff

Revisão independente, por agente que não é o autor (GL-12, no máximo duas rodadas), sobre o critério escrito antes: (a) cada uma das 12 linhas fechadas está provada por teste ou artefato presente na cabeça e verde no CI; (b) o texto "o que falta" das linhas abertas, escrito contra o `main` `0ba40e70`, continua verdadeiro; (c) as exceções de alegação são justificadas e nenhum portão enfraquece; (d) a numeração das decisões segue única; (e) a mescla com o `main` (`dc8d9e80`) é limpa e nenhuma linha do `TODO.md` regride.

## O que reprova

1. **(e) A mescla com o `main` tem conflito** em `TODO.md`, nas linhas `SANDBOX-SYMLINK-CONSUMER` e `CONTIDO-PROVAS-POS-KILL` (`git merge-tree --write-tree` com saída 1).
2. **(b) e (e) As duas linhas regrediriam.** No `main` elas estão `✅ Concluído` pelo PR #404. Nesta cabeça seguem `🔍`, com "Falta (a)" que já não é verdade. Conserto: trazer o `main` e ficar com o texto dele nas duas.
3. **(b) Duas linhas pedem o que uma decisão do líder, já registrada nesta árvore, resolveu:**
   - `PLAN-SCOPE-COLUMNS`: pede o `--compare` de todas as linhas num processo só, registrado no ctest. A D-WP1-0617 fecha o item com limite (a comparação roda quando a fatia fecha; o teste automático confere só o formato). O que falta agora é entregar esse limite (PR #409, aberto).
   - `HEADER-DOC-PATHS`: pede escrever a exceção aceita em 24/12. A D-WP1-0614 a escreve no registro de decisões e diz que o item fecha. O que falta agora é a tabela refletir a decisão.

## O que foi conferido e passa

- **(a)** As 12 linhas. Na execução `52005738640` (`0ba40e70`, sucesso) os testes citados saem `Passed`; no contêiner Wayland, `draw2d_clip_parity_test` e `input_parity_test` saem com rc 0, e as linhas `PIXELS` lidas não têm ponto ruim. Os casos nomeados de `evdev_*`, o `static_assert` de `pcg32.hpp`, os PRs citados (mesclados), o veredito da revisão do sorteio e a conta 51/43/8 do corte conferem.
- **(c)** A exceção retirada de `tests/claim_exceptions.txt` vira citação de prova (`display_passkey_link_test`); nada afrouxa.
- **(d)** A entrada nova do registro de decisões não cria número.

A execução `52388875222` desta cabeça ainda rodava no momento do veredito.

## English

First round of PR #399: REJECTED. The merge with `main` (`dc8d9e80`) conflicts in `TODO.md`; two rows already done on `main` (PR #404) would go back to pending with a false "what is missing" text; `PLAN-SCOPE-COLUMNS` and `HEADER-DOC-PATHS` still ask for what the recorded decisions D-WP1-0617 and D-WP1-0614 settled. The 12 closed rows are proven, the removed claim exception weakens nothing, and no decision number is added.
