# Revisão rodada 1 do portão de NOLINT inerte (NOLINT-INERTE), PR 412

Revisão: rodada 1 (GL-12, no máximo duas), por agente que não é o autor. Critério escrito antes: a linha `NOLINT-INERTE` do `TODO.md` e a regra aprovada pelo líder (o portão reprova a diretiva inerte cujo comentário começa com `NOLINT` ou `NOLINTNEXTLINE` seguido de `(` ou ` reason:`; prosa que só cita a palavra não reprova; zero arquivos varridos reprova, GL-40; nenhuma checagem afrouxada; vermelho antes de verde, GL-20). Leitura por `git show` e `git diff`, e execução local só dos controles que não precisam de compilador, com `TMPDIR` em `.trabalho/`. O CI do PR estava em andamento na hora da revisão; ele é o portão da GL-50, não desta revisão.

Review: round 1 (GL-12, two at most), by an agent that is not the author. Criterion written beforehand: the `NOLINT-INERTE` row of `TODO.md` and the rule the leader approved (the gate refuses an inert directive whose comment starts with `NOLINT` or `NOLINTNEXTLINE` followed by `(` or ` reason:`; prose that only mentions the word passes; zero scanned files fails, GL-40; no check weakened; red before green, GL-20). Read with `git show` and `git diff`; only the compiler-free controls were run locally, with `TMPDIR` under `.trabalho/`. The PR CI was still running at review time; it is the GL-50 gate, not this review's.

## Critérios

| Critério | Evidência | Resultado |
|---|---|---|
| Diretiva inerte na forma da regra reprova | Os três controles novos (`NEXTLINE` sobre comentário, `NEXTLINE` sobre linha vazia, `NOLINT` em linha só de comentário) dão rc 1 com a mensagem "diretiva NOLINT inerte: nao alcanca codigo", e o arquivo e a linha saem impressos. | Cumprido |
| Prosa não reprova | O controle `prosa_no_inicio_do_comentario.cpp` (três menções, rc 0) morde as duas metades da expressão: sem a âncora no primeiro `//`, a linha 4 casaria; sem o sufixo `(\(\| reason:)`, a linha 2 casaria. Os dois controles de prosa antigos seguem verdes. | Cumprido |
| Árvore real sem inerte nessa forma | `stage_nolint_justification` na cabeça do PR: 1578 arquivos, 220 diretivas reais, 6 menções inertes, rc 0. As 6 foram listadas uma a uma e são todas prosa; nenhuma casa a expressão. Nenhum `NOLINT` em comentário de bloco (`/*`) na árvore. | Cumprido |
| Zero varridos reprova (GL-40) | O controle do piso (`nolint_selftest_floor_expect`) e o da exclusão de `tests/preci_fixtures/` seguem verdes. O `--changed` reaproveita `nolint_sobre_files`, e o pulo com lista vazia do seletor já existia antes. | Cumprido |
| Nenhuma checagem afrouxada | A única mudança no ramo dos candidatos é imprimir a lista de faltosos antes; sem `reason:` continua reprovando. Com as duas listas cheias, a saída é rc 1 pela mensagem dos faltosos, e as duas listas saem impressas. | Cumprido |
| Vermelho antes de verde (GL-20) | O commit é único, então medi: o `nolint_sobre_files` do `origin/main` dá rc 0 nos três arquivos que agora reprovam. Os controles novos estariam vermelhos sem o conserto. | Cumprido |
| O servidor exerce a regra | O job lint do CI chama `tools/preci.sh --lint-only`, cujo `run_lint_only` roda o estágio 5b, e o CI roda `tools/preci.sh --selftest`, onde moram os controles novos. | Cumprido |
| Linha do `TODO.md` | A linha segue com 11 barras (10 colunas), e o status fica em 🔍 com "Falta: CI verde no PR e o merge", nunca ✅ direto. | Cumprido |

## Criteria (English)

All eight criteria above are met: the three new refusal controls give rc 1; the prose control bites both halves of the regex; the real tree (1578 files, 220 directives, 6 inert prose lines, none matching, no `/*` form) passes; the floor and fixture-exclusion controls are intact; no check was weakened; the base gate gives rc 0 on the three refusal fixtures, so the controls are red without the fix; the server runs the stage through `--lint-only` and the controls through `--selftest`; the `TODO.md` row keeps 10 columns and stays at 🔍.

## Nota que não bloqueia

A âncora no primeiro `//` deixa passar uma diretiva inerte `NOLINTNEXTLINE` posta depois de código cuja string literal contém `//` (por exemplo `f("a//b"); // NOLINTNEXTLINE(x)` sobre linha vazia). Não há caso assim na árvore, e a forma fica fora da prática que a regra mira.

Non-blocking note: anchoring on the first `//` misses an inert `NOLINTNEXTLINE` written after code whose string literal holds `//`. No such case exists in the tree.

Veredito: APROVADO
Commit revisado: 23adce967601f352e086a3938184be9e0cb5abde
