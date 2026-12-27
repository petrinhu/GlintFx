# Revisão rodada 2 do conserto da trava do check verde (GL-50), PR 413

Commit revisado: b65d0b57bb6b8cfff20265cfae1f61db1bdedbc1

Veredito: REPROVADO

Revisão: rodada 2, a última (GL-12), por agente que não é o autor. O critério é o mesmo da rodada 1, sem afrouxar nem crescer: `.trabalho/w9/proposta-conserto-trava.md`, seções 4, 6 e 7, mais as respostas do líder registradas na GL-50. O texto da lei diz o que o líder aprovou, nem mais nem menos; a trava falha fechada; nenhum caminho libera código sem veredito aprovado. A rodada 1 reprovou o commit ad9a29b5 por três achados (A1, A2 e L1).

Review: round 2, the last (GL-12). The three round-1 findings are fixed and proven. One path remains in the same family as the replace and grafts fix: a local merge driver makes a hand-edited merge look mechanical, and a tag over it passes the review check.

## Os achados da rodada 1: resolvidos

Reproduzidos de novo com o módulo real em repositórios descartáveis (`.trabalho/ataque-repos/b1`, `b2`, `c3`), com o corte trocado pelo sha completo de um commit de lá:

- **A1, resolvido.** O corte tem os 40 caracteres e precisa resolver para ele mesmo. Um commit de código sem veredito continua reprovando com um ramo de nome igual ao prefixo curto do corte, e também com um ramo de nome igual aos 40 caracteres. Um corte curto agora levanta `CheckFailed`, e a trava bloqueia.
- **A2, resolvido.** Uma etiqueta só local, e uma etiqueta que o GitHub tem em outro commit, não encurtam mais a faixa: o commit sem veredito continua citado. A etiqueta legítima, que o GitHub tem no mesmo commit, encerra a faixa e passa.
- **Replace, grafts e clone raso.** Um `git replace` que disfarça o commit de código como um commit só de registro não muda o julgamento. O arquivo `info/grafts` também não muda. Uma fronteira de `.git/shallow` bloqueia ("commit com 0 pais"), o que é falhar fechado.
- **L1, resolvido.** D-2, D-5, D-8 e o teto de 200 têm agora verbatim de resposta. O item da linha 1610 está marcado como descrição do mecanismo. Ressalva: não achei registro primário das respostas de 07:02 (o `perguntas-ao-lider-2712.md` é de 06:13). Os verbatins de 07:02 foram conferidos só contra a mensagem do orquestrador, e as perguntas não vi. A de 07:27 confere com o contexto que recebi.
- `--selftest`: `selftest: 85 controles OK`, rc 0. Verificadores com rc 0: `check_law_prefix`, `check_dup_laws`, `check_dash_pubdoc`, `check_machine_paths`, `check_spdx`, `check_claude_md_state_numbers`, `check_claim_citations --check`, `check_header_doc_refs --check`; `py_compile` limpo.

## Achado que reprova

### [SEV-Alta] A4. Um driver de merge local faz um merge editado à mão parecer mecânico, e a etiqueta sobre ele passa

**Arquivo:** `tools/hooks/trava_check_verde.py`, `merge_tree` e `commit_gap` (a comparação da árvore do merge com a do `git merge-tree` dos pais), e `child_env`.
**Categoria:** CWE-807 (decisão de segurança apoiada em entrada que o agente controla); falha aberta. A mesma família de `git replace` e grafts: estado local do clone que muda o que o git calcula.

A regra 4.3 e o controle T14 do critério mandam bloquear a etiqueta num merge cuja árvore difere da do `merge-tree` dos pais. O `git merge-tree` lê a configuração do clone e o arquivo `info/attributes`. Um `merge.<nome>.driver` local, com uma linha `merge=<nome>` em `info/attributes`, faz o `merge-tree` devolver o conteúdo que o driver escrever.

Reproduzido em `.trabalho/ataque-repos/c4`. Dois PRs revisados mexem no mesmo arquivo: o primeiro entra por merge mecânico, e o segundo entra por um merge com o conflito resolvido à mão, com um conteúdo que ninguém revisou. Sem o driver, a etiqueta nesse merge reprova ("o merge tem mudança feita à mão"). Com o driver local, o mesmo commit passa (`''`). A trava real deixa passar o preparo: `git config merge.evil.driver ...` foi julgado com rc 0. O `info/attributes` é escrito por uma gravação de arquivo comum, que a trava não vê.

O caso precisa de um merge que chegou ao `main` por fora da trava, como na A2. A lei declara que a faixa "acusa o merge sem veredito na etiqueta seguinte", e o driver local desfaz essa promessa.

**Conserto (a forma é do autor):** bloquear, antes do `merge-tree`, quando a configuração efetiva tiver qualquer `merge.*.driver`, ou quando um atributo de merge vier de fora da árvore (`info/attributes`, `core.attributesFile`). A outra forma é rodar o `merge-tree` com configuração isolada, num repositório vazio que só empresta os objetos. Tratar a classe toda (L-17): toda configuração ou atributo local que mude o que o `merge-tree` ou o `diff` calculam. Um controle vermelho antes de verde que espelhe o `c4`.

## Observações que não reprovam

- A lei diz "200 mesclagens", e o código conta commits de primeiro pai. Contar commits é mais rígido, então falha fechado; vale alinhar a palavra.
- Os itens da D-2 e da D-5 ficam no bloco do "Aprovo" de 06:38, e as respostas vieram às 07:27 e às 07:02. A procedência está registrada logo abaixo, mas a ordem confunde quem lê.
- Na linha "Limites declarados", há um "; O modo" com maiúscula depois do ponto e vírgula.
- No controle `_cut_shadowed`, a primeira asserção bloqueia porque o corte real não está no clone do laboratório, e não por causa do ramo. A prova do A1 está nesta revisão (`b1`).
- Já existiam antes, sem prova aqui: `gh pr merge --auto` e o merge sem `--match-head-commit`.

## Como conferi

As sondas da trava real só passaram o evento do hook, por JSON, com `cwd` neste worktree. O comando não rodou, e nenhuma referência ou configuração do repositório foi criada. Os repositórios de ataque e os scripts estão em `.trabalho/` deste worktree, fora do git, e nada foi apagado. Não houve merge, etiqueta, release nem escrita no GitHub, e não mexi em configuração nem em registro de hook.

How it was checked: hook probes fed only the event JSON (nothing executed; no ref or config created in the real repository); attack repositories and scripts live under this worktree's `.trabalho/`, ignored by git; no merge, tag, release or GitHub write; no settings or hook registration touched.
