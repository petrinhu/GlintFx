# Veredito: revisão GL-12 do PR 409, limite do `--compare` do escopo de plano

Commit revisado: 3ff0cfabbdf9f50413a463740bc7989a00e7a36b

Conferência da resolução de conflito com o `main` `da80f20c` (28/12/2026), só ela, sem reabrir o conteúdo: as linhas do `TODO.md` e o registro de decisões dos dois lados estão inteiros, nenhuma linha nem estado se perdeu; depois do merge, só a célula de Status de `PLAN-SCOPE-COLUMNS` mudou, porque dizia que o limite ainda estava por entregar.

Delta até `3ff0cfab` (29/12/2026): duas junções do `main`, ambas com árvore igual à do `git merge-tree` dos pais, mais o commit do próprio veredito. Contra o `main` `1840cba8`, a mudança do ramo fora de `docs/reviews/` segue a já conferida.

Veredito: APROVADO

Rodada 2 e última (GL-12), 28/12/2026. Confere só os três motivos da rodada 1 (`docs/reviews/registro-veredito-plan-scope-rodada-1.md`), pelo critério escrito lá, o selftest do checker e a linha concluída `PLAN-SCOPE-LIMIT-DECLARED`. Diff lido: `git diff origin/main fe1db6d1`.

## Os três motivos

1. **Fechado.** O cabeçalho do checker, a linha de escopo do `--compare`, a linha `PLAN-SCOPE-COLUMNS` do `TODO.md` e o corpo do PR dizem que o `--compare` é passo manual de fechamento de fatia, sem gatilho mecânico, e que a fatia que o rodar cita a saída. O `docs/manuals/AUDITORIAS.md` diz o mesmo.
2. **Fechado, e remedido.** A varredura do clone inteiro (gitleaks 8.30.1) saiu com rc 1 e duas linhas, 42 e 74 de `docs/reviews/veredito-trava-check-verde.md`, commit `f5c0c2ec`, fora de `origin/main`. A varredura do histórico do commit atual, com as opções do `tools/preci.sh`, saiu com rc 0. O `b8a8e7a959` é ancestral de `origin/main`, está no `.gitleaksignore` de hoje e não estava no de `9b47fbe8`.
3. **Fechado.** O `TODO.md`, a docstring e o corpo do PR chamam o controle de guarda de declaração e dizem que ele não prova que alguém rode o `--compare`.

## Selftest e linha concluída

- `--selftest`: rc 0, 38 controles. `--audit --root .`: rc 0, 22 planos, 11 com tabela v1, 11 de legado.
- Três mutantes em cópia fora dos arquivos do ramo reprovaram (marca retirada do cabeçalho, marca retirada da linha de escopo, ctest com `--compare`); a cópia sem mutação passou.
- `PLAN-SCOPE-LIMIT-DECLARED`: entregue por inteiro (cabeçalho, linha de escopo, controle, manual). O que continua aberto está em `PLAN-SCOPE-COLUMNS` e `PLAN-SCOPE-COMPARE-ALL`.

## Registro que não bloqueia

A frase "nem o ctest o chamam" vale para o fechamento de fatia. O `--selftest`, que o ctest roda, chama o caminho do `--compare` numa linha fixa de `docs/plans/plano-w6a-janela.md`, como calibração. Isso não confere a fatia que está fechando.

Não rodei `preci.sh`, `ctest` nem esperei o CI (suíte local dispensada hoje por ordem do líder).

---

# Verdict: GL-12 review of PR 409, the `--compare` limit of the plan scope checker

APPROVED on the commit named above. Round 2, the last, on the three round 1 findings against their written criterion, the checker selftest and the concluded row. (1) `--compare` is now described everywhere as a manual closing step with no mechanical trigger. (2) The Gitleaks explanation was measured again and matches: the full clone scan reports only two lines of one file at `f5c0c2ec`, outside `origin/main`; the scan of the current commit history is clean. (3) The control is called a declaration guard. Selftest: 38 controls, rc 0; audit rc 0; three mutants failed and the unmutated copy passed. The row `PLAN-SCOPE-LIMIT-DECLARED` is fully delivered. Not blocking: the selftest, run by ctest, calls the `--compare` path on one fixed real row as calibration, which does not check the slice being closed.
