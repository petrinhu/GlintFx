# Veredito: revisão do PR 404 (provas do grupo 2, 2612), rodada 2

Commit revisado: 5d60677f0f92b46eaf7e475201bb3e9022d8cfb7

Veredito: APROVADO

Revisão: rodada 2 (GL-12), por agente que não é o autor, a última rodada. Cabeça revisada `5d60677f` do ramo `w9c-provas-grupo2b-2612`. A rodada 1 (commit revisado `3712da55`) reprovou por uma afirmação de CI sem execução nomeada. Esta rodada confere só o delta `3712da55..5d60677f` contra essa falha e repete os portões de texto sobre a cabeça nova. Leitura só por `git show`, `git diff` e `gh run view`, sem checkout na worktree do autor.

Review: round 2 (GL-12), by an agent that is not the author, the last round. Reviewed head `5d60677f` of branch `w9c-provas-grupo2b-2612`. Round 1 (reviewed commit `3712da55`) was REPROVADO for a CI claim with no named run. This round checks only the delta `3712da55..5d60677f` against that failure, and repeats the text gates on the new head. Read only through `git show`, `git diff` and `gh run view`, no checkout in the author's worktree.

---

## Delta da rodada 2

`git diff --stat 3712da55 5d60677f`: um arquivo, `docs/reviews/provas-grupo2-2612.md`, 2 linhas trocadas. Nenhuma outra mudança.

Os dois trechos trocados:

- Limite do grupo 2 (`Limite: o grupo 2 só prova no host; a prova em CI está pendente.`): agora cita as execuções `52052293997` e `52050292391` e diz que o `armadilha_selftest` aparece como `Passed` (Test #566) sem linha do grupo 2. A frase antiga, "No CI o bwrap não está disponível", saiu.
- Mesmo ajuste no resumo em inglês.

## Critérios

| Critério | Resultado | Prova |
|---|---|---|
| 1. Afirmações com prova conferível | Passa | `gh run view 52052293997 --log` (cabeça `3712da55`, job "Texto (pedido so de documento, Fedora estatico, sem compilar)"): `46/66 Test #566: armadilha_selftest ... Passed 0.11 sec`, e nenhuma linha `grupo 2` (0 ocorrências). `gh run view 52050292391 --log` (cabeça `e45743e2`, mesmo job): `Passed 0.17 sec`, e nenhuma linha `grupo 2` (0 ocorrências). A frase "nenhum log de CI mostra o grupo 2 pulado" confere com esses dois logs. |
| 2. Diff só o que o corpo diz | Passa | `git diff --stat be935b88 5d60677f`: um arquivo, `docs/reviews/provas-grupo2-2612.md`, +70. TODO.md intacto. |
| 3. Nenhum item feito sem prova | Passa | O documento segue sem mudar status; o item `SANDBOX-SYMLINK-CONSUMER` continua 🔍. |
| 4. Portões de texto | Passa | Ver tabela abaixo. |

Medições de host da rodada 1 seguem conferidas: `base.sh` é idêntico a `tools/contido_dentro.sh` de `origin/main`; os três mutantes diferem por uma linha cada; logs em `.trabalho/w9/provas-grupo2/` batem com o texto (90/90 base; 1 de 90, 4 de 90 e 5 de 90 nos mutantes, todos com rc 1); armadilha 8/8 e 16/16 nos dois caminhos.

### Portões de texto sobre `5d60677f` (critério 4)

Exportação de `5d60677f` numa pasta própria em `.trabalho/`, rodada com `python3 tests/tools/<nome>.py <raiz>` (ou `--check <raiz>` onde o checker pede):

| Checker | rc |
|---|---|
| check_law_prefix | 0 |
| check_machine_paths | 0 |
| check_dash_pubdoc | 0 |
| check_dup_laws | 0 |
| check_docs_count_vocab | 0 |
| check_claim_citations | 0 |

## Pontos de atenção (não reprovam)

1. As execuções citadas são de cabeças anteriores (`3712da55` e `e45743e2`), não da cabeça `5d60677f`. Servem para o fato "o grupo 2 não aparece nos logs de CI", que não depende da cabeça. Quando houver execução da cabeça `5d60677f` ela pode ser citada, mas não é exigida aqui.
2. O `origin/main` mudou para a frente (PR 407). A base de medição continua `be935b88`, e o diff do PR contra essa base é só o documento.
3. Este veredito fica em `docs/reviews/` do ramo de revisão e no ramo do PR. Como é `APROVADO`, a trava GL-50 o lê como revisão terminada.

---

## English summary

**Verdict: APROVADO** on head `5d60677f`.

- Round 1's failure is fixed. The CI claim now cites runs `52052293997` (head `3712da55`) and `52050292391` (head `e45743e2`). In both, `armadilha_selftest` is `Passed` (Test #566) with no group 2 line. The claim matches the logs.
- The delta since `3712da55` is only the two sentences in `docs/reviews/provas-grupo2-2612.md`.
- The PR diff against base `be935b88` is still that one file, +70.
- Six text checkers (law_prefix, machine_paths, dash_pubdoc, dup_laws, docs_count_vocab, claim_citations) return rc 0 on the new head.
