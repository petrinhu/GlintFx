# Veredito da revisão: prova vermelha de LOOP-OPEN-VALIDATION-GAP

**Veredito: REPROVADO** (rodada 1; lacuna única no critério 3, pequena e de texto)

**Commit revisado: 95e9aa9abbbcb689e1082d50fd10f145febbf14a**
**Documento revisado:** `docs/reviews/prova-vermelha-laco.md`
**Ramo:** `w9c-prova-laco-2612` (PR rascunho 410)

## Critério (escrito antes da leitura, não ampliado)

1. Cada uma das três recusas tem um mutante cuja run no servidor falhou na célula prevista, e não na compilação.
2. O documento não afirma nada sem prova; a falta de leitura do controle está declarada.
3. Sem caminho de máquina e sem texto com cara de chave.

## Conferência por critério

**1. Prova por mutante: APROVADO.** Logs salvos conferidos uma vez por run:

| Mutante | Run | Célula prevista | O que o log mostra | Compilação? |
|---|---|---|---|---|
| 1, sem `window` | 52056156234 | `recusa_open_janela_fechada` | `FALHOU`, recebido `invalid_argument/context`, esperado `window`; `FAIL - 1 de 27` | não, a fixture rodou (`rc=1`) |
| 2, sem `display` | 52056159225 | `recusa_open_display_fechado` e `recusa_open_display_antes_de_janela` | ambas `FALHOU`; recebido `context` e `window`; `FAIL - 2 de 27` | não, a fixture rodou (`rc=1`) |
| 3, ordem trocada | 52047902238 | `recusa_open_display_antes_de_janela` | `FALHOU`, recebido `invalid_argument/window`; `FAIL - 1 de 27` | não, a fixture rodou (`rc=1`) |

Nas três runs, as demais células aparecem com `OK`. As linhas de erro de compilação com `-Werror=unused-parameter` estão só na primeira rodada (runs 52047894181 e 52047897935), que o documento já declara como sem valor. Nas três runs analisadas não há erro de compilador do alvo. As linhas `MESA: error: ZINK` são ruído do Mesa e não veredito. A conferência de run ID por SHA de ramo foi feita pelo documento e não pelos logs; os SHAs de commit citados existem no repositório local.

**2. Nada sem prova: REPROVADO em parte.**
- Controle: declarado como não lido, verde não afirmado. Cumprido.
- A frase "o único mutante que foi a um build sem nenhuma correção" (linha 42) não se verifica nos logs; é histórico do ramo. Não bloqueia sozinha.
- Lacuna: a linha 8 e a linha 19 apontam para pastas locais de trabalho, fora do repositório. O leitor não consegue abrir a prova citada, e a linha 8 diz que os logs de 24/12 se perderam. Fica como alegação de evidência inacessível.

**3. Sem caminho de máquina nem chave: REPROVADO.**
- Sem caminho absoluto, sem token, sem trecho com cara de chave.
- Lacuna: os dois caminhos `.trabalho/...` das linhas 8 e 19 são caminhos de máquina, com o nome do ramo de trabalho local. Trocar por "logs locais não versionados" ou remover o caminho.

## Pendência para a rodada 2 (só isto)

1. Linhas 8 e 19: tirar os caminhos `.trabalho/...`. Dizer que os logs são locais e não versionados, e não citar a pasta.
2. Linha 42: ou remover a frase "único mutante ... sem nenhuma correção", ou marcá-la como histórico do ramo.

Nada mais. Resultados e cadeia de runs conferem com o log.

---

**Verdict: REJECTED (round 1; one small text gap under criterion 3).**

**Reviewed commit: 95e9aa9abbbcb689e1082d50fd10f145febbf14a**

Criterion 1 passes: for each of the three refusals, the predicted cell failed in the saved server log of the matching run, and the fixture ran (rc=1) without any compiler error from the test target. Mutant 1 (run 52056156234) failed on `recusa_open_janela_fechada` with `invalid_argument/context`. Mutant 2 (run 52056159225) failed on `recusa_open_display_fechado` and `recusa_open_display_antes_de_janela`. Mutant 3 (run 52047902238) failed on `recusa_open_display_antes_de_janela` with `invalid_argument/window`. The other cells show `OK`.

Criterion 2: the control on `main` is stated as not read, which is correct. The sentence that mutant 3 is the only mutant built without a fix (line 42) cannot be checked from the logs and should be removed or marked as branch history.

Criterion 3 fails: lines 8 and 19 point to local, unversioned log folders. Replace them with "local, unversioned logs" and no path.

Round 2 scope: only those two edits.

Co-Authored-By trailer and session are set on the commit that adds this file.
