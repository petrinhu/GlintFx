# Veredito: cabeçalhos autocontidos sem códigos internos

Commit revisado: 47191cbee63e95f898a03dff89420d9ed112a2bf

A árvore de código é a revisada em 3bb89629 (`c5ae13f2` e `3bb89629` têm a mesma árvore de código). O commit revisado difere de `3bb89629` só em TODO.md e na remoção deste registro. A condição abaixo vale para o commit exato `47191cbe`.

Os pareceres anteriores do mesmo trabalho (`veredito-header-ids-3112*.md`) ficam no ramo `w9c-header-selfcontained-0201` (pedido 456), por decisão do líder de 02/01/2027; este ramo não os leva.

Veredito: APROVADO

Parecer do main sobre o ramo `w9c-header-selfcontained-0201`, no merge `c5ae13f2` com `origin/main` (`6e572e10`). O merge é `--no-ff`, com dois pais: `c26e314f` (a revisão) e `6e572e10` (o main).

## O que mudou

- Os cabeçalhos de `include/` deixam de citar códigos internos do projeto (leis, decisões e itens de backlog) em comentários e em mensagens de `static_assert`. As frases passam a dizer a regra.
- Além dos comentários, mudaram textos de mensagens de `static_assert` em 12 cabeçalhos de `include/`. Nenhuma declaração, nenhum layout e nenhum comportamento mudam, e a mudança não tem efeito de ABI. O main aceita essa mudança como declarada.
- Conflito do merge: só em `CHANGELOG.md`. Resolvido mantendo a entrada "Changed" sob `[Unreleased]` e o cabeçalho `[0.19.2.0]` de `origin/main`. Nada foi movido para dentro de versão já publicada; a etiqueta mais recente é `v0.19.2.0`.

## Revisão

- Duas rodadas de revisão.
- `tools/preci.sh --fast` verde (677/677) sobre `c26e314f`, a revisão antes do merge.
- Checks sobre a árvore do merge, sem compilar, todos verdes: `check_header_doc_refs.py` (`--selftest` e `--check`), `check_header_internal_ids.py` (`--selftest` e `--check`), `check_todo_table_shape.py`, `check_dash_pubdoc.py` e `check_changelog_matches_tags.py` (`--selftest` e `--check` contra as etiquetas).

## O que este veredito cobre

- A forma dos cabeçalhos e a ausência de identificadores internos nos comentários e nas mensagens de `static_assert`.
- A resolução do conflito de `CHANGELOG.md` e a coerência entre a seção `[Unreleased]` e as etiquetas.

## O que este veredito não prova

- Não prova o CI. A condição deste parecer é CI verde no commit exato `c5ae13f2`. Até o CI concluir com sucesso, nada deste ramo se libera (GL-50).
- O `preci.sh --fast` acima vale para `c26e314f`, não para o merge `c5ae13f2`.
