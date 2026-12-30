# Veredito: revisão do ramo `w9c-registro-decisoes-2912`, registro das decisões de 29/12/2026

Commit revisado: 580566030eca0a6801a24e889985146f949edfc8

Veredito: APROVADO

Revisão inteira de `30a36e61..e30895b7` (dois commits).

## Conferido

- Falas do líder: as novas batem com o transcript da sessão `78ceddba`. As que não vêm de uma pergunta são citações de leis, de linhas antigas da tabela ou do plano técnico, e nenhuma é dada como resposta nova dele.
- GL-21: as duas frases da exceção são as que o líder confirmou. GL-37 e GL-39: só o nome do sistema mudou, com a nota de emenda. As leis e os registros até a D-WP1-0659 são os do ramo local anterior, salvo a retirada das citações a commits dele.
- `TODO.md`: uma tabela só, 10 colunas, sem identificador repetido, pré-requisitos antes de quem depende deles. As linhas que passam a `Concluído` citam run verde. A linha da conferência de UTF-8 segue em verificação.
- R12 de `docs/api-conventions.md`: os onze casos, os portões e os programas citados existem. Os onze casos já estavam em `8b85f3a7`, o commit vermelho. No run 52005738640, `utf8_public_api_test`, `nodiscard_rslt_test`, `consume_test` e `consume_win_test` passaram. O teste muda só um comentário.
- Mensagens dos commits: a função de julgamento da trava da L-78, sobre `71bd4d32..e30895b7`, não recusa nada. Título e corpo do pedido precisam seguir o mesmo cuidado.
- `git merge-tree` com o `origin/main` `71bd4d32`: sem conflito (árvore `9aa7f5da`), e a árvore resultante não repete identificador nem número de decisão. A junção não foi feita.

## Junção com o `main` `56c57c3c` (conferida pelo main)

Desde o líder ter dito em 29/12 que a revisão é do main, esta conferência é dele. Medido com `git diff -U0`: o ramo acrescenta e remove as mesmas 320 linhas antes e depois da junção; as 6 linhas do `TODO.md` que a junção muda sobre a ponta do ramo são as que o `main` mudou desde `30a36e61`. Sem marcador de conflito; a tabela do `TODO.md` segue inteira e sem identificador repetido; os cabeçalhos de decisão novos sobre o `main` são só os do ramo (D-WP1-0647 a D-WP1-0661).

---

# Verdict: review of branch `w9c-registro-decisoes-2912`, the record of the decisions of 29/12/2026

APPROVED on the commit named above. Full review of `30a36e61..e30895b7`. The leader's answers match the session transcript; the GL-21 wording is the confirmed one; the pending-items table holds; every proof cited by rule R12 exists and ran green; the commit messages pass the L-78 judgement; the branch merges clean with `origin/main` `71bd4d32`.
