# Veredito da revisão: trava GL-51 (agente bigtech) / Verdict: GL-51 agent lock review

**Veredito: APROVADO (com ressalvas não bloqueantes)**
**Verdict: APPROVED (with non-blocking caveats)**

**Commit revisado:** b7e88ad53968011e13418fb71745d37b6c24f93e
**Commit reviewed:** b7e88ad53968011e13418fb71745d37b6c24f93e
**Ramo / Branch:** w9c-trava-bigtech-2612 (PR 411)
**Revisor / Reviewer:** agente de revisão GL-12, rodada 1 / GL-12 review agent, round 1

---

## Critérios escritos antes da leitura / Criteria written before reading

1. A trava `tools/hooks/trava_agente_bigtech.py` nega qualquer abertura de agente que não seja `bigtech:*` neste projeto, e deixa passar `bigtech:*` e as ferramentas alheias. / The hook denies any agent dispatch that is not `bigtech:*` in this project, and lets `bigtech:*` and unrelated tools pass.
2. Ela não pode trancar o trabalho normal da sessão, e o modo de falha está declarado. / It cannot lock the session out of normal work, and the failure mode is declared.
3. A resolução de conflito com `main` manteve o texto da GL-50 intacto. Diferença de `GODS_LAWS.md` e `CLAUDE.md` contra `origin/main`: só adições da GL-51. / The conflict resolution with `main` kept the GL-50 text intact. Diff of `GODS_LAWS.md` and `CLAUDE.md` against `origin/main`: only GL-51 additions.
4. O autoteste passa. / The selftest passes.

## Evidências / Evidence

**Critério 1 (negação e liberação):** `python3 -I tools/hooks/trava_agente_bigtech.py pre` com entrada `Agent` e `subagent_type` `general-purpose` retornou saída 2, com motivo em pt-br. Com `bigtech:backend-engineer` retornou 0. Com `Bash` retornou 0. Ferramentas `Task` com `bigtech:devops-sre` passam, conforme o autoteste. / Probe: `general-purpose` returned exit 2; `bigtech:backend-engineer` returned 0; `Bash` returned 0.

**Critério 2 (trancamento e modo de falha):**
- O registro em `.claude/settings.local.json` usa `matcher: "Agent|Task"`. Ferramentas como `Bash` nunca chegam ao script, o que confirmou a probe com `Bash` e a leitura do matcher. / The registration uses `matcher: "Agent|Task"`, so other tools never reach the script.
- Entrada ilegível (JSON inválido, vazia, não objeto, `tool_input` não objeto) retorna saída 2. Isso é fail closed, e só afeta `Agent` e `Task` pelo matcher. / Unreadable input returns exit 2 (fail closed), affecting only Agent and Task via the matcher.
- Falta sem `subagent_type` ou com valor vazio, nulo, não textual, `fork`, ou sem prefixo exato `bigtech:` (incluindo `bigtech:` sem nome e maiúsculas) é negado. / Missing, empty, non-string, `fork`, or non-exact prefix is denied.

**Critério 3 (conflito com main):** `git diff origin/main HEAD --stat` mostra três arquivos: `CLAUDE.md` (+1), `GODS_LAWS.md` (+16) e `tools/hooks/trava_agente_bigtech.py` (+117). Não há nenhuma remoção nos dois documentos de lei. A linha da GL-50 em `GODS_LAWS.md` e em `CLAUDE.md` está idêntica à de `origin/main`. O commit `b7e88ad5` é um merge de `3db86cf5` com `a6dd9a9c` (main), e a árvore resultante é exatamente a de main mais a GL-51. / `git diff origin/main HEAD --stat` shows three files, only additions in the two law documents; the merge result equals main plus GL-51.

**Critério 4 (autoteste):** `python3 -I tools/hooks/trava_agente_bigtech.py --selftest` saiu com código 0 e imprimiu `selftest OK: 17 controles`. / Selftest exit 0, 17 controls.

## Ressalvas (não bloqueantes) / Caveats (non-blocking)

1. **Fail open quando o arquivo some (fora deste PR).** O comando registrado em `.claude/settings.local.json` (arquivo ignorado pelo git) faz `if [ -f ... ]; then exec python3 ...; else echo AVISO ... >&2; fi`. Se o arquivo faltar, o `else` não sai com erro, então a chamada de agente passa. Hoje o arquivo ainda não existe na árvore principal, e a trava fica inerte até o merge. Recomendação: no `else`, sair com código 2 (fail closed), decisão do líder por ser configuração local. / The registered wrapper fails open when the script file is missing. Recommend exit 2 in the else branch; this is a local settings change and the leader's decision.
2. **Docstring contraditória.** O cabeçalho diz "Any other tool is never touched", mas o `decide_text` nega JSON inválido para qualquer ferramenta, se o matcher for removido. Com o registro atual (`Agent|Task`) não há efeito. Recomendação: alinhar o texto ao comportamento. / The header says other tools are never touched, but invalid JSON is denied for any tool if the matcher is ever widened. No effect with the current matcher; align the wording.
3. **Escopo declarado, não total.** A trava não vê agentes abertos por scripts de Workflow, por skills que rodam no próprio processo, nem por outra sessão do Claude Code. Isto está escrito na GL-51 e no cabeçalho do hook; não é falha, mas o "qualquer agente" da ordem não é absoluto. / Declared scope: Workflow scripts, in-process skills, and other sessions are not seen. Declared in GL-51 and in the header.
4. **Formatação.** Em `GODS_LAWS.md`, o título `## GL-51` vem logo após a linha `**Liga a:**` sem linha em branco antes. Cosmético. / Cosmetic: no blank line before `## GL-51` in `GODS_LAWS.md`.

## Itens fora de escopo desta revisão / Out of scope for this review

- Não foi verificado se os nomes `bigtech:*` existem no plugin. / Plugin agent names were not checked against the plugin catalog.
- Não foi feito merge, nem edição de configuração local. / No merge and no local config edits were made.

## Conclusão / Conclusion

A trava faz o que a GL-51 pede para o hook, nega o que deve negar, falha fechada nos próprios dados e passa no autoteste. A GL-50 segue intacta no `main`. As ressalvas 1 a 4 não bloqueiam o merge; a 1 merece decisão do líder antes de a trava ser considerada ativa. / The lock does what GL-51 asks, fails closed on its own input, passes its selftest, and leaves GL-50 intact. Caveats 1 to 4 do not block the merge; caveat 1 needs the leader's decision before the lock is treated as active.
