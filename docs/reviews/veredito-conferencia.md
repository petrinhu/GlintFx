# Revisão do PR #399 (conferência da tabela), segunda e última rodada

Veredito: APROVADO
Commit revisado: 3732fb3896ac13c7a233de26ea1044b5c56c1532

Revisão independente, por agente que não é o autor (GL-12, no máximo duas rodadas). Esta rodada julga só o que entrou depois da primeira (`registro-veredito-conferencia-rodada-1.md`): a mescla do `origin/main` `dc8d9e80`, as duas linhas que ficam com o texto do `main`, `PLAN-SCOPE-COLUMNS` e `HEADER-DOC-PATHS`.

## Conferido

| Item | Evidência | Resultado |
|---|---|---|
| Mescla do `origin/main` | A diferença entre a mescla mecânica e a cabeça está só em `TODO.md`. O que veio do `main` tem o seu próprio veredito e não foi julgado de novo. O GitHub dá o PR como `MERGEABLE`. | Cumprido |
| `SANDBOX-SYMLINK-CONSUMER` e `CONTIDO-PROVAS-POS-KILL` | Iguais às do `origin/main`, coluna por coluna. | Cumprido |
| Nenhuma linha regride | 1312 linhas nos dois lados, os mesmos identificadores, nenhum repetido; nenhum Status volta atrás em relação ao `origin/main`. | Cumprido |
| `PLAN-SCOPE-COLUMNS` | O texto reflete a D-WP1-0617 e o que falta, o PR #409, está aberto. | Cumprido |
| `HEADER-DOC-PATHS` | A D-WP1-0614 registra a exceção e diz que o item fecha; `header_doc_refs_test` e o autoteste saem `Passed` na execução `52005738640`; nenhuma exceção de paridade aponta para a linha; a contagem citada em `CADENCIA-MANUTENCAO` não muda (a linha é da W9). | Cumprido |

O CI da cabeça que se libera é conferido pela trava no momento do merge; este veredito não o substitui.

## English

Second and last round of PR #399: APPROVED. Only what landed after round 1 was judged. The merge of `main` (`dc8d9e80`) changes by hand only `TODO.md`; the two rows done on `main` keep its text; no row status regresses against `origin/main`; `PLAN-SCOPE-COLUMNS` reflects D-WP1-0617 with PR #409 still open; `HEADER-DOC-PATHS` closes as D-WP1-0614 records, with its gate passing on CI. The CI of the released head is checked by the merge lock.
