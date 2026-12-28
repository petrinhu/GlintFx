# Revisão rodada 3 do conserto da trava do check verde (GL-50), PR 413

Commit revisado: 9f793d46a2f92f24be32f23437ecba662fad827b

Veredito: APROVADO

Revisão: rodada 3, por agente que não é o autor. A GL-12 limita a duas; esta terceira rodada vem da autorização do líder registrada na GL-50 (verbatim "Fechar e revisar (Recomendado)"), recebida aqui pela mensagem do orquestrador, e vale só para o furo A4 da rodada 2 e para os caminhos irmãos dele. Nada mais foi julgado de novo. O critério é o mesmo: a trava falha fechada, e nenhum caminho libera código sem veredito aprovado.

Review: round 3, authorized by the leader and limited to the round-2 hole A4 and its siblings. The review now reads history in an isolated bare repository that borrows only the clone's objects; every local, global and environment route tried here is blocked, and each attack was calibrated against plain git first.

## O conserto

A revisão passa a ler o histórico num repositório próprio, vazio e sem referências, que só empresta os objetos do clone (`objects/info/alternates`). Ele roda com configuração global vazia, sem a do sistema, sem atributos do sistema, sem `core.attributesFile`, sem grafts, sem referências de replace e sem commit-graph, e descarta as variáveis `GIT_*` do ambiente. Toda chamada do julgamento (`merge-tree`, `diff`, `rev-list`, `merge-base`, `show`, `rev-parse`) passa por ele. A lista de etiquetas ainda sai do clone, mas cada etiqueta só encerra a faixa se o GitHub a tiver no mesmo commit.

## Provas

O módulo real foi usado em repositórios descartáveis (`.trabalho/ataque-repos/`). Antes de cada ataque, conferi que o git comum do clone cai nele, para que a régua distinga os dois estados.

- **A4 (`c4`), fechado:** dois PRs revisados mexem no mesmo arquivo, e o segundo entra por um merge resolvido à mão. Com um `merge.<nome>.driver` local e `info/attributes`, a etiqueta agora reprova ("o merge tem mudança feita à mão"). Na rodada 2, ela passava.
- **Irmão por `core.attributesFile` (`d1`):** o `merge-tree` do clone segue o driver; a trava reprova.
- **Irmão por `merge.default` (`d2`):** o `merge-tree` do clone segue o driver; a trava reprova.
- **Irmão pela configuração global e pelos atributos de `XDG_CONFIG_HOME` (`d3`):** o `merge-tree` do clone segue o driver; a trava reprova.
- **Irmão por `GIT_CONFIG_PARAMETERS` no ambiente:** a trava reprova.
- **Irmão no diff, `diff.ignoreSubmodules=all` (`e1`):** o diff do clone esconde a mudança de um submódulo; a trava a vê e reprova ("falta o veredito").
- **Sem regressão:** os ataques da rodada 1 e as variantes de replace e grafts reprovam de novo, e a etiqueta legítima, que o GitHub tem no mesmo commit, passa. O `.git/shallow` passou a ser ignorado: o commit é julgado pelos pais reais, que estão no clone, e reprova pelo veredito que falta. Um pai que falte no clone faz o git falhar, e a trava bloqueia.
- `--selftest`: `selftest: 87 controles OK`, rc 0. Os controles novos espelham o `c4` pelas três vias (`info/attributes`, `core.attributesFile`, `merge.default`) e o diff de submódulo.
- Depois das execuções, nenhuma pasta temporária `iso-` ficou em `.trabalho/trava-verde/`.

## Limite declarado (não reprova)

Quem adulterar os próprios objetos do git em disco fica fora do alcance, como a lei agora declara. O mesmo vale para um merge feito no GitHub cuja árvore difira da do `merge-tree` isolado: a etiqueta nele bloqueia, o que é falhar fechado.

## Como conferi

As sondas só passaram eventos e chamaram funções do módulo em repositórios descartáveis, fora do git, em `.trabalho/` deste worktree. Nada foi apagado. Não houve merge, etiqueta, release nem escrita no GitHub, e não mexi em configuração nem em registro de hook.

How it was checked: module functions on throwaway repositories under this worktree's `.trabalho/`, ignored by git; each attack calibrated against plain git first; no merge, tag, release or GitHub write; no settings or hook registration touched.
