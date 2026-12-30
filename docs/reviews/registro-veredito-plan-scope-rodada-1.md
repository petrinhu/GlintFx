# Veredito da revisão GL-12: PR 409, PLAN-SCOPE-COLUMNS (limite do --compare)

> Registro da rodada 1, copiado sem alterar o texto do parecer. Nasceu como `docs/reviews/veredito-plan-scope.md`, no commit `a104a4a2` do ramo `w9c-revisao-plan-2712`; é o arquivo que o registro de decisões de 27/12 cita por esse nome. Não vale como revisão do conteúdo atual do PR #409.
> Round 1 record, verdict text copied unchanged. It was born as `docs/reviews/veredito-plan-scope.md`, commit `a104a4a2`, branch `w9c-revisao-plan-2712`. It does not review the current content of PR #409.

Veredito: REPROVADO
Commit revisado: 9b47fbe841899a1e54c5146ebb5a6f9f08348b52
Ramo revisado: w9c-plan-scope-2712 (PR 409), rodada 1

## Critério (escrito antes da leitura do diff)

1. O diff contra `origin/main` faz o que o corpo do PR diz (entrega parcial, `PLAN-SCOPE-COLUMNS` com limite declarado) e nada fora disso.
2. O selftest do próprio checker passa, e uma entrada mutada reprova.
3. Os documentos não afirmam mais do que o código prova.
4. Os guardas de texto passam.

## Achados

### Pontos que passam

- **Escopo do diff (critério 1): passa.** São três áreas: a linha de `PLAN-SCOPE-COLUMNS` em `TODO.md` (só a descrição muda; a coluna de status continua `🔍 Pendente verificação`), o cabeçalho e a linha de escopo de `tests/tools/check_plan_scope_diff.py`, e o controle `selftest_scope_limit_is_declared`. Nada mais.
- **Selftest (critério 2): passa.** Em cópia fora da árvore do ramo (`git archive 9b47fbe8`), `--selftest` saiu com rc 0 e 38 controles OK, o número que o corpo do PR cita.
- **Auditoria (critério 2): confere o corpo do PR.** `--audit --root .` saiu com rc 0: 22 planos varridos, 11 com tabela v1, 11 de legado, 11 linhas em `tests/plan_scope_legacy.txt`.
- **Mutantes (critério 2): mortos.** Trocar o `--audit` por `--audit --compare` na registração do ctest reprova no controle `LIMITE FALHOU`. Retirar a marca `LIMITE DECLARADO` só do cabeçalho reprova no mesmo controle. A primeira tentativa de mutante mexeu no literal do controle e no cabeçalho ao mesmo tempo, por isso não conta como prova.
- **O modo `--audit` não varre nomes de teste nem caminhos (critério 3, esta parte): confere.** A checagem contra o inventário do ctest (`test_name_inventory`) e contra a árvore só aparece em `real_main`, o modo `--compare`. `real_audit_main` lê as tabelas e o arquivo de legado, nada mais.
- **Decisão do líder: registrada.** A frase "Fechar com limite (Recomendado)" aparece na memória do projeto (`project_session_atual.md`).

### Motivos do REPROVADO (critério 3)

1. **"O `--compare` roda no fechamento de cada fatia" afirma um processo que nada aplica.** A frase aparece no corpo do PR, no cabeçalho do checker e na descrição da linha do `TODO.md`. Busca no repositório: `tools/preci.sh`, `.github/workflows/ci.yml` e `tests/CMakeLists.txt` não chamam o `--compare`, e nenhum manual o descreve como passo obrigatório de fechamento. O próprio `TODO.md` (linha de `PLAN-SCOPE-COLUMNS`) diz que "portão que só roda quando alguém lembra é a mesma família da garantia acidental". O texto precisa dizer o que é verdade: o `--compare` é passo manual de fechamento de fatia, sem gatilho mecânico no repositório; a fatia que o fizer deve citar a saída. Corrigir no cabeçalho, na linha de escopo, na descrição do `TODO.md` e no corpo do PR.

2. **A explicação da falha do `preci.sh --changed` na etapa 5c (gitleaks) contradiz o histórico.** O corpo do PR diz que os dois achados "vêm de commits que não estão no histórico de `origin/main`". Verificado: `21bf902b` e `d999cd9d` são ancestrais de `origin/main`, e `tools/hooks/trava_check_verde.py` está na árvore de `origin/main`. Só `docs/reviews/veredito-trava-check-verde.md` não está na árvore de `origin/main`. A causa da falha, portanto, não está explicada. Corrigir o texto com o que foi medido (nomear o arquivo que o gitleaks acusa e o commit de origem) ou repetir o 5c com o escopo declarado. Não é preciso rodar o restante do `preci.sh`.

3. **O controle `selftest_scope_limit_is_declared` prova presença de texto, não o limite.** O `TODO.md` diz "com a prova no controle". O controle só verifica se as strings estão no cabeçalho, na linha de escopo e na registração do ctest. Ele morde os mutantes do item 2 do critério, então é um guarda de texto válido, mas o texto do `TODO.md` deve chamá-lo de guarda de declaração, não de prova do limite.

### Não bloqueia (registro)

- O comentário de `tests/CMakeLists.txt` (linha ~10680) ainda diz "28 controles"; agora são 38. Fora do diff, não exige correção nesta rodada.
- `docs/manuals/AUDITORIAS.md` (linhas 360-372) continua dizendo que o checker não tem `add_test`. O corpo do PR já declara isso como fora de escopo.

## Execução

- Árvore de revisão: `git archive 9b47fbe8` em pasta nova do scratchpad, com repositório descartável só para o `git ls-files` do selftest. A árvore do ramo não foi alterada.
- Mutantes: cópias descartáveis no scratchpad.
- Carga pesada: só pela fila `pesado` sob `flock .trabalho/preci.lock`. Sem suíte completa.
- Não rodei o `ctest` completo, o `preci.sh` completo nem `gh run watch`.

## Próximo passo

Corrigir os itens 1 a 3 no ramo `w9c-plan-scope-2712` e reenviar para a rodada 2. A rodada 2 confere só esses três pontos e o selftest.

---

Verdict: REJECTED
Reviewed commit: 9b47fbe841899a1e54c5146ebb5a6f9f08348b52
Reviewed branch: w9c-plan-scope-2712 (PR 409), round 1

Criteria (written before reading the diff): (1) the diff does what the PR body says and nothing else; (2) the checker's selftest passes and mutated input fails; (3) the documents claim no more than the code proves; (4) text guards pass.

Passed: (1) the diff touches only the `PLAN-SCOPE-COLUMNS` row in `TODO.md` (status unchanged), the header and scope line of `tests/tools/check_plan_scope_diff.py`, and the control `selftest_scope_limit_is_declared`. (2) `--selftest` exits 0 with 38 OK controls, matching the PR body. `--audit --root .` gives 22 plans, 11 with v1 table, 11 legacy, as stated. Mutant "ctest runs `--compare`" is killed by `LIMITE FALHOU`; mutant "header marker removed alone" is killed the same way. (3, audit scope) `--audit` does not sweep test names or paths; the inventory check is only in `--compare`. The leader's decision "Fechar com limite" is in the project memory.

Rejected on (3), three items:
1. "The `--compare` runs at the close of each slice" is stated as fact in the PR, the checker header and the TODO row, but nothing in `tools/preci.sh`, `.github/workflows/ci.yml` or `tests/CMakeLists.txt` invokes it. Say it is a manual closing step with no mechanical trigger.
2. The PR says the two gitleaks findings (5c, rc 1) come from commits outside `origin/main`. False for `tools/hooks/trava_check_verde.py`: commits `21bf902b` and `d999cd9d` are ancestors of `origin/main`. Only `docs/reviews/veredito-trava-check-verde.md` is outside it. Correct the explanation or repeat 5c with the declared scope.
3. The control `selftest_scope_limit_is_declared` checks text presence only; the TODO calls it "a prova". Call it a declaration guard.

Not blocking: the `tests/CMakeLists.txt` comment (~line 10680) still says "28 controles" (now 38); `docs/manuals/AUDITORIAS.md` lines 360-372 still say the checker has no `add_test` (acknowledged out of scope in the PR).

Execution: tree extracted with `git archive 9b47fbe8` into a scratchpad folder; mutants in scratchpad copies; heavy runs only via `flock .trabalho/preci.lock ~/.local/bin/pesado`. No full suite, no `preci.sh` full run, no merge, no push of PR branch.

Next: fix items 1-3 on `w9c-plan-scope-2712` and submit round 2, which checks only those three items and the selftest.
