> Registro histórico / historical record: parecer antigo, não vale como veredito de nenhuma mudança atual; conteúdo preservado, salvo o valor citado nas linhas 42 e 74 do original, trocado por uma descrição (alarme falso do detector de segredos).
# Veredito: revisão independente da trava do check verde (GL-50), PR 401

Commit revisado: 628e83a45d0f479e54e2989e4ad0ee40f14de268

Veredito: REPROVADO

Revisão: rodada 1 (GL-12), por agente que não é o autor. Critério escrito antes da leitura, sem ampliação. Somente leitura: nada foi registrado, editado, mesclado, marcado ou consultado no GitHub (sem chamadas `gh`).

Commit reviewed: 628e83a45d0f479e54e2989e4ad0ee40f14de268

Verdict: REJECTED (REPROVADO)

Review: round 1 (GL-12), by an agent that is not the author. Criterion written before reading the code, not widened. Read only: nothing was registered, edited, merged, tagged, or queried on GitHub (no `gh` calls).

---

## Critério (escrito antes da leitura)

1. O hook `tools/hooks/trava_check_verde.py` barra etiqueta, release, merge e aviso sem verde.
2. Depois de no `main`, a trava não tranca a sessão para o trabalho normal (comandos só de leitura e envio comum de ramo passam; falha fechada só onde o texto declara).
3. Nenhum segredo ou credencial; a entrada de `.gitleaksignore` só cobre o falso positivo nomeado.
4. O texto da GL-50 corresponde às ordens verbatim do líder.

## Resultado por item

### 1. Bloqueio sem verde: APROVADO COM RESSALVA

- Selftest local, Python puro, sem rede, com `TMPDIR` em `.trabalho/`: `selftest: 50 controles OK` (rc 0).
- Os controles cobrem etiqueta (`_tag_*`), envio de etiqueta e de `main` (`_push_*`), release (`_release_*`), merge (`_merge_*`), aviso no bus e wiki (`_bus_*`, `_wiki`), escrita crua na API (`_api_*`) e MCP (`_mcp_main`, `_merge_mcp`).
- Ressalva A: o merge aceita checks `skipping` como verde (`judge_merge`: "every check ... pass or skipping"). A GL-50, na leitura do orquestrador, diz "o CI do commit exato concluído com sucesso". As duas coisas não batem. Decisão do líder: aceitar `skipping` ou exigir `success` (o que bloquearia este próprio PR, que tem 4 checks `skipping`).

### 2. Não tranca o trabalho normal: APROVADO PARA O QUE O SELFTEST PROVA; NÃO PROVADO NA SESSÃO VIVA

- Os controles `_ordinary`, `_push_branch`, `_push_dry`, `_tag_reads`, `_release_reads`, `_merge_reads` e `_api_reads` passam.
- Falha fechada declarada (gh fora do ar, resposta não JSON, prazo do hook, lexer que não lê comando com verbo de liberação): bloqueia, conforme o docstring e o `pre`/`main`.
- Ressalva B (não declarada): em `main()`, uma entrada de stdin que não é JSON faz `return 0` com aviso. O docstring não declara isso como falha aberta. O princípio de falha segura do projeto pede o contrário. Ou o texto declara a exceção, ou o comportamento muda. Como o Claude Code envia sempre JSON, o risco prático é baixo, mas a regra é outra.
- Ressalva C (condição de registro, não verificável aqui): o prazo interno é `DEADLINE_S = 100` s. Se o `timeout` registrado em `.claude/settings.local.json` for menor que isso, um hook lento é morto e, com `onFailure: block`, bloqueia comandos comuns. O registro não é versionado e não foi lido nesta revisão. Confirmar o `timeout` antes de a trava valer no `main`.
- Teste ao vivo da sessão com o hook registrado: não feito, e não pode ser feito sem registrar. Fora do escopo desta revisão.

### 3. Segredos e `.gitleaksignore`: APROVADO

- `.gitleaksignore` ganhou uma entrada: `b8a8e7a959c438ac58b868327e025e033affd9a7:tools/hooks/trava_check_verde.py:generic-api-key:27`. Conferido no commit `b8a8e7a9`: a linha 27 é `FRAMEWORK_API = "<identificador público deste repositório>"`, o slug público do repositório. Não é credencial. A regra `generic-api-key` lê o nome `API` como chave. A constante foi renomeada para `FRAMEWORK_SLUG` depois, e a entrada só cobre esse commit histórico.
- `gitleaks git` no intervalo `origin/main..HEAD` (com o `.gitleaksignore` do ramo): 0 achados.
- Nenhum token, senha ou chave nos arquivos do diff (busca textual no hook).

### 4. GL-50 e as ordens do líder: REPROVADO

- A ordem verbatim de 26/12, "NUNCA mais libere NADA do framework para uso sem check verde!" e "crie a trava", está escrita certa na GL-50 do `GODS_LAWS.md`.
- Lacuna A (decisão do líder não implementada e contradita pelo texto): a memória de sessão registra, às 23:52 de 26/12, a resposta do líder à pergunta sobre o check verde: "Teste e revisão (Recomendado)": a trava GL-50 deve exigir também revisão terminada (hoje só CI); registrar no GODS_LAWS. O hook não tem nenhuma verificação de revisão (busca por "revis" no código: nada). E a GL-50 diz o contrário: "a trava só lê o CI" e "Se o líder quis a leitura que inclui o ✅ ..., ele a dá". A lei registra como pendente uma decisão que já foi tomada.
- Lacuna B (ordem registrada, fora do texto): a memória de sessão registra, às 00:00 de 27/12, a ordem "lei global: nunca juntar em main sem status concluido em todas as fatias envolvidas. Crie trava para isso também." Nem a GL-50 nem o hook a cobrem. O líder decide se ela entra neste PR ou em outro.

## Exigido para aprovar (rodada 2)

1. Incluir na trava a exigência de revisão terminada antes de etiqueta, release e merge, com a forma da marca de revisão escrita pelo C-level e decidida pelo líder (GL-10). Corrigir o texto da GL-50 para registrar a decisão de 23:52 e tirar a frase "ele a dá".
2. Decidir e registrar a ordem das 00:00 (status concluído em todas as fatias antes de juntar em `main`): incluir no PR ou abrir um item próprio.
3. Decidir a leitura de `skipping` no merge (Ressalva A) e alinhar hook e GL-50.
4. Declarar no docstring a entrada que não é JSON como falha aberta, ou fazê-la bloquear (Ressalva B).
5. Registrar o `timeout` do hook acima de 100 s, ou reduzir `DEADLINE_S`, e anotar isso no registro (Ressalva C).

## Fora desta revisão

- Não foi verificado o registro em `.claude/settings.local.json` nem o comportamento na sessão viva.
- Não foi revisado o CI do PR (sem chamadas `gh`, por limite de taxa). O número "32 pass, 4 skipping" é o informado pelo orquestrador.
- Nenhuma mesclagem, etiqueta, release ou escrita no GitHub foi feita.

---

## Verdict details (English)

**Criterion 1 (blocks without green): passes with a caveat.** Local selftest (pure Python, no network): `selftest: 50 controles OK`, rc 0. Caveat A: merge accepts `skipping` checks as green, while GL-50's reading says "concluído com sucesso". The leader decides whether to accept `skipping` or require `success` (requiring success would block this PR itself, which has 4 skipping checks).

**Criterion 2 (no lockout): passes for what the selftest covers; not proven live.** Read-only and ordinary branch-push controls pass. Caveat B (undeclared fail-open): a non-JSON stdin makes `main()` return 0 with a warning; the docstring does not declare it. Caveat C (registration condition, not verifiable here): the internal deadline is 100 s; if the registered hook timeout is shorter, `onFailure: block` blocks ordinary commands. The registration file is not versioned and was not read here.

**Criterion 3 (secrets): passes.** The `.gitleaksignore` entry is commit `b8a8e7a9`, line 27, `FRAMEWORK_API = "<public identifier of this repository>"`: the public repository slug, not a credential. `gitleaks git` over `origin/main..HEAD` with the ignore file: 0 findings.

**Criterion 4 (GL-50 matches the leader's orders): fails.** The verbatim order of 26/12 is quoted correctly. But the leader's 23:52 answer ("Teste e revisão (Recomendado)": the lock must also require a finished review) is not implemented (no review check in the hook), and GL-50 says the opposite ("a trava só lê o CI"). The 00:00 order (no merge to main without status concluído in all involved slices) is recorded in session memory and is in neither GL-50 nor the hook.

**Required for approval:** the five items in the Portuguese section above.

Commit revisado: 628e83a45d0f479e54e2989e4ad0ee40f14de268
