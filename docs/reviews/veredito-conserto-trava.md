# Revisão rodada 1 do conserto da trava do check verde (GL-50), PR 413

Commit revisado: ad9a29b5ef75a464b905976c52007375fa84d2cf

Veredito: REPROVADO

Revisão: rodada 1 de no máximo 2 (GL-12), por agente que não é o autor. Critério escrito antes: `.trabalho/w9/proposta-conserto-trava.md`, seções 4, 6 e 7, com as respostas do líder de 27/12 (mudança da GL-50 "Aprovo"; D-3 "Entra"; D-4 "Não precisa"; D-6 "Todas"). Exigências: o texto da lei diz o que o líder aprovou, nem mais nem menos; a trava falha fechada; nenhum caminho libera código sem veredito aprovado.

Review: round 1 of at most 2 (GL-12), by an agent that is not the author. Result: two ways to release code past the review check of a tag, release or bus notice (both reproduced), and a law text that states as approved two points it also says the leader has not answered.

## O que passou

- `--selftest`: `selftest: 82 controles OK`, rc 0 (com `TMPDIR` em `.trabalho/`, sem rede).
- Verificadores do repositório, rc 0: `check_law_prefix`, `check_dup_laws`, `check_dash_pubdoc`, `check_machine_paths`, `check_spdx`, `check_claude_md_state_numbers`, `check_claim_citations --check`, `check_header_doc_refs --check`; `py_compile` limpo.
- Pela leitura do código, a regra da seção 4 está implementada: só contam os vereditos que a mudança acrescenta ou altera (`change_reason`); cobertura pela árvore líquida de X até a cabeça; merge do PR julgado contra o `main` do GitHub, com `merge-tree` limpo e só `--merge`; commit de merge do `main` julgado como mecânico; commit de um pai só com código sempre bloqueia (squash e envio direto).
- Sondas na trava real, só de julgamento (o comando não roda): `gh pr merge 413 --merge` e `gh pr merge 413 --auto --merge` bloqueiam, com "falta o veredito desta mudança". Essas sondas fizeram chamadas `gh` só de leitura.

## Achados que reprovam

### [SEV-Alta] A1. Um ramo local com o nome do corte esvazia a faixa e desliga a revisão de etiqueta, release e aviso

**Arquivo:** `tools/hooks/trava_check_verde.py:1182` (`RANGE_CUT = "be935b88"`) e `:1312`, `:1323`.
**Categoria:** CWE-706 (nome resolvido para a referência errada); falha aberta.

O corte é um prefixo de 8 caracteres. O git resolve um nome de referência antes de um prefixo de objeto. Então um ramo local chamado `be935b88` que aponte para o commit a liberar faz o `rev-list --first-parent <sha> ^be935b88` sair vazio. A faixa fica vazia, nenhum commit é julgado, nem o próprio commit liberado, e o `review_reason` devolve vazio. Sobra só o CI.

Reproduzido num repositório descartável (`.trabalho/ataque-repos/a1`), com o módulo real e o corte trocado pelo prefixo de 8 de um commit real dali: sem o ramo, um commit de código sem veredito reprova ("falta o veredito desta mudança"); depois de `git branch <prefixo> <cabeça>`, o mesmo commit passa (`''`). A trava real deixa passar o preparo: `git branch be935b88 origin/main` foi julgado com rc 0.

O `--selftest` não pega porque fixa o corte por variável de ambiente (`TRAVA_VERDE_CUT`, um sha completo). A constante curta nunca foi exercida.

**Conserto:** guardar o corte com os 40 caracteres e exigir que `commit_of` devolva exatamente a constante; se não, bloquear. Medido aqui: com um ramo cujo nome são os 40 caracteres, o git avisa que o nome é ambíguo e resolve o objeto, não o ramo. Um controle novo, vermelho antes de verde: um ramo com o nome do corte.

### [SEV-Alta] A2. Uma etiqueta local que não existe no GitHub encurta a faixa e pula um merge sem veredito (derruba a D-6, "Todas")

**Arquivo:** `tools/hooks/trava_check_verde.py:1313` a `:1331` (`range_gap`).
**Categoria:** CWE-345 (dado não verificado na origem); falha aberta.

A faixa para na primeira `refs/tags/vA.B.C.D` local alcançável, e nada confere essa etiqueta no GitHub. Uma etiqueta local criada por `git fetch . <sha>:refs/tags/v9.9.9.9` (a trava real deixou passar, rc 0, porque `fetch` não é julgado) pula todo commit abaixo dela. Também acontece sem má-fé: uma etiqueta apagada no GitHub continua no clone depois de um `git fetch` comum, porque o git não poda etiqueta sem `--prune-tags`.

Reproduzido em `.trabalho/ataque-repos/a2`: um commit de código sem veredito no `main`, depois um merge revisado e mecânico. Sem a etiqueta falsa, a etiqueta no merge reprova, citando o commit sem veredito. Com a etiqueta falsa sobre esse commit, ela passa (`''`). É justamente o caso que a D-6 manda pegar, o merge feito fora da trava antes do merge revisado.

**Conserto:** só parar numa etiqueta que o GitHub tem no mesmo commit (`remote_tag_commit`); se não tiver, seguir andando, o que falha fechado e deixa o teto de 200 pegar o excesso. Um controle novo: uma etiqueta local que não existe no `gh` falso.

### [Lei] L1. O texto da GL-50 dá como aprovado o que ele mesmo diz não ter resposta do líder

**Arquivo:** `GODS_LAWS.md:1616`, `:1617` e `:1627`.

Os itens logo abaixo do verbatim "Aprovo (Recomendado)" (linha 1613) trazem como regra a D-2 (linha 1616: "uma ou mais linhas `Commit revisado` ... todas com o mesmo valor") e a D-5 (linha 1617: squash ou rebase não é aceito). A linha 1627 diz que essas mesmas escolhas, e a D-8, são "Recomendação aplicada, ainda sem resposta própria do líder". As respostas do líder que valem como critério são a mudança da GL-50, a D-3, a D-4 e a D-6; a D-2, a D-5 e a D-8 não estão entre elas. A mesma escolha aparece como aprovada num lugar e como não aprovada em outro, e isso é mais do que o líder aprovou. Na mesma linha: o teto de 200 commits (linha 1629) é um número que nem a proposta nem as respostas trazem, e a linha 1610 reescreve um item da primeira emenda ("nunca chama o `gh`") sem resposta própria.

**Conserto (escolha do líder, não do agente):** ou o líder responde D-2, D-5, D-8 e o teto, e o verbatim entra no lugar da linha 1627, ou os itens sem resposta saem do bloco aprovado e ficam marcados como pendentes. A trava pode manter o comportamento recomendado enquanto isso, desde que a lei não o dê por aprovado.

## Não conta contra este PR (já existia, sem prova aqui)

- `gh pr merge --auto` sobre uma cabeça revisada e verde liga o merge automático no GitHub; se outra cabeça chegar depois, o GitHub pode mesclá-la sem passar pela trava. Não testei no GitHub. A faixa da etiqueta seguinte pegaria o merge.
- Sem `--match-head-commit`, a cabeça pode mudar entre o julgamento e o merge. Sugestão para depois: exigir a opção no framework.

## Como conferi

As sondas da trava real só passaram o evento do hook, por JSON, com `cwd` neste worktree. O comando não rodou, e nenhuma referência do repositório foi criada. Os repositórios de ataque e os scripts ficaram em `.trabalho/` deste worktree (fora do git), e nada foi apagado. Não houve merge, etiqueta, release nem escrita no GitHub, e não mexi em configuração nem em registro de hook.

How it was checked: hook probes fed only the event JSON (nothing executed, no ref created in the real repository); attack repositories and scripts live under this worktree's `.trabalho/`, ignored by git; no merge, tag, release or GitHub write; no settings or hook registration touched.
