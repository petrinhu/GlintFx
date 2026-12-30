# Veredito: revisão do PR 428, registro do fechamento do PR 200 (D-WP1-0635)

Commit revisado: c224297dd86fc1c01ab7f6a9ab907a995e5aff2d

Conferência da resolução de conflito com o `main` `da80f20c` (28/12/2026), só ela, sem reabrir o conteúdo: as linhas do `TODO.md` e o registro de decisões dos dois lados estão inteiros; em `CONTAINER-BUILD-PER-FIXTURE-LAYERS` ficou o `⏳ Pendente` do ramo, no lugar da nota do `main` que ainda dava o PR 200 como aberto.

Delta até `c224297d` (29/12/2026): duas junções do `main`. A de `a9d40ed9` resolveu conflito no registro de decisões; a de `c224297d` é mecânica. Contra o `main` `71bd4d32`, as linhas acrescentadas e retiradas do registro são as já conferidas, e as duas linhas do `TODO.md` têm o mesmo texto de antes.

Veredito: APROVADO

Rodada 1 (GL-12), 28/12/2026, só documento, sobre três critérios dados antes da leitura. O PR 428 substitui o 421.

## O que foi conferido

- Conteúdo: as linhas acrescentadas e retiradas em `TODO.md` e em `docs/decisions/` são idênticas às de `b8beda5e` (mesmo sha256 das duas listas de linhas `+` e `-`, cada uma contra a sua base). A única diferença é o veredito antigo (`docs/reviews/veredito-dag-nota.md`), que ficou de fora.
- "Sem-fatia: registro de decisão": o diff contra o `main` (`cc42bad3`) são esses dois arquivos, sem código. As duas linhas da tabela continuam abertas, em `⏳ Pendente`; só uma mudou de Status, de `🔍 Pendente verificação`, e o registro diz por quê.
- Número: `D-WP1-0635` não existe no `main`, onde a série vai até 0634. Entre as referências remotas, o título com esse número só aparece neste ramo e no ramo do PR 421, que este substitui; o ramo `w9c-keymap-lex-tokens-2812` apenas o cita.
- Fatos reconferidos agora: `refs/pull/200/head` é `f1039e55`, o ramo `w9c-layers-split-2012` não está no remoto e `6cdd4628` é ancestral do `main`.
- O confronto do registro com o transcript é o do veredito do PR 421 (em `b8beda5e`) e não foi refeito, porque o texto é o mesmo.

## Fora do critério, não bloqueia

A linha "Autor" do registro cita o ramo `w9c-dag-nota-2812`, onde o texto foi escrito.

---

# Verdict: review of PR 428 (record of the closing of PR 200, D-WP1-0635)

APPROVED on the commit named above. Round 1 (GL-12), docs only, on three criteria given before reading. The added and removed lines of `TODO.md` and the decision record are identical to those of `b8beda5e`; only the old verdict file was dropped. The diff is record only, and both table rows stay open. `D-WP1-0635` does not collide with `main` (series ends at 0634); the only other heading with it is on the branch of PR 421, which this one replaces. Not blocking: the "Autor" line of the record names the branch where the text was first written.

Delta up to `c224297d`: two merges of `main`, one with a conflict resolved in the decision record (`a9d40ed9`), one mechanical. The record lines and the two table rows are unchanged. The verdict stands.
