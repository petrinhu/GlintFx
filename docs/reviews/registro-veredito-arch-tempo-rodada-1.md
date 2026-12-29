> Registro histórico / historical record: parecer antigo, guardado sem alteração; não vale como veredito de nenhuma mudança atual.
# Veredito: revisão rodada 1 do PR 403, correção de tempo da imagem Arch (CI-IMAGEM-ARCH)

Commit revisado: 162335b9c518cb86f9d8e4c49c5ffb0bc3261e47

Veredito: APROVADO

Revisão: rodada 1 (GL-12), critério escrito antes da leitura do diff. Quatro itens:

1. **Diff faz só o que o corpo do PR diz.** O diff contra `origin/main` toca dois arquivos: `tools/ci/imagem/arch/resolve_fontes.py` (`makepkg --config` com `DLAGENTS` limitado por curl, limites de baixa velocidade do git, resolução em paralelo com saída na ordem da lista, `--paralelo` padrão 3) e `docs/decisions/decisoes-autonomas-2026-12.md` (registro D-WP1-0613). Nenhum arquivo de `.github/` muda, e nenhuma trava, `timeout-minutes` ou checagem é afrouxada.
2. **Publicação continua só em push à `main`.** O job `publicar` de `ci-imagem-arch.yml` mantém `if: github.event_name != 'pull_request' && github.ref == 'refs/heads/main' && needs.comparar.result == 'success'`, com `packages: write` restrito a ele. Como os workflows são idênticos aos do `main`, não há segredo nem permissão nova.
3. **Documentos não afirmam mais do que a run prova.** A run 52048196163 (`ci-imagem-arch`, `headSha` 162335b9, igual ao PR) concluiu `construir` (18m33s) e `comparar` em verde, com `resolver: 158 de 158 pkgbase sem FALHA`, abaixo do limite de 150 min que a run 52025714114 estourou. O registro D-WP1-0613 só afirma fatos medidos na run cancelada e marca a correção como "a ratificar". O corpo do PR diz "não validado no runner real" antes dessa run; hoje a run existe, mas o corpo não foi atualizado. Isso é defasagem, não exagero.
4. **Guardas de texto e de código.** Local, sem build e sem compilador: `python3 -B tools/ci/imagem/arch/resolve_fontes.py --selftest` deu `selftest: 44 controle(s), 0 falha(s)`, rc 0; o `ast.parse` do arquivo passou. A saída com `python3 -I` mostrou 10 falhas de `ModuleNotFoundError: confere_fonte`; isso vem do modo isolado, que tira o diretório do script do `sys.path`. O CI não usa `-I` e passou. O job `Texto` está em skipping porque o PR não é só documento, como o modo do CI prevê. O job `Gate das leis` passou.

**Ressalva que não reprova este PR:** o job `Gitleaks (scan de segredo)` está vermelho na run 52048196220. A varredura é `gitleaks detect --source .` sobre todo o histórico (5013 commits) e acusa `leaks found: 1`. O achado vem do commit `b8a8e7a9` (`tools/hooks/trava_check_verde.py`, linha 27, `generic-api-key`), que já é ancestral de `origin/main`, e não deste diff. O PR não introduz o achado. Ele continua bloqueando o verde do PR e do `main`, e precisa de decisão própria (falso positivo marcado ou remoção da chave). Não cabe a este PR resolvê-lo.

Revisor: agente de QA, sem autoria neste PR. Nada foi mesclado, marcado, empurrado para `main`, apagado ou consultado no GitHub além da leitura dos checks e das runs.

---

Review: round 1 (GL-12), criterion written before reading the diff. Four items:

1. **The diff does only what the PR body says.** The diff against `origin/main` touches two files: `tools/ci/imagem/arch/resolve_fontes.py` (`makepkg --config` with `DLAGENTS` capped per curl, git low-speed limits, parallel resolution with output in list order, `--paralelo` default 3) and `docs/decisions/decisoes-autonomas-2026-12.md` (record D-WP1-0613). No file under `.github/` changes, and no lock, `timeout-minutes` or check is relaxed.
2. **Publication still happens only on a push to `main`.** The `publicar` job in `ci-imagem-arch.yml` keeps `if: github.event_name != 'pull_request' && github.ref == 'refs/heads/main' && needs.comparar.result == 'success'`, with `packages: write` limited to that job. The workflows are identical to `main`, so there is no new secret or permission.
3. **Documents claim no more than the run proves.** Run 52048196163 (`ci-imagem-arch`, `headSha` 162335b9, same as the PR) passed `construir` (18m33s) and `comparar`, with `resolver: 158 de 158 pkgbase sem FALHA`, under the 150 min limit that run 52025714114 exceeded. Record D-WP1-0613 states only facts measured in the cancelled run and marks the fix as "a ratificar". The PR body still says "não validado no runner real" from before this run; that is stale, not an overclaim.
4. **Text and code guards.** Locally, with no build and no compiler: `python3 -B tools/ci/imagem/arch/resolve_fontes.py --selftest` gave `selftest: 44 controle(s), 0 falha(s)`, rc 0; `ast.parse` of the file passed. Running with `python3 -I` showed 10 failures (`ModuleNotFoundError: confere_fonte`); this is the isolated mode removing the script directory from `sys.path`. CI does not use `-I` and passed. The `Texto` job is skipped because the PR is not document-only, as the CI mode expects. `Gate das leis` passed.

**Caveat that does not reject this PR:** the `Gitleaks (scan de segredo)` job is red on run 52048196220. The scan is `gitleaks detect --source .` over the full history (5013 commits) and reports `leaks found: 1`. The finding comes from commit `b8a8e7a9` (`tools/hooks/trava_check_verde.py`, line 27, `generic-api-key`), which is already an ancestor of `origin/main`, not from this diff. The PR does not introduce it. It still keeps the PR and `main` from being green and needs its own decision (false positive marked, or key removed). Resolving it is outside this PR.

Reviewer: QA agent, not an author of this PR. Nothing was merged, tagged, pushed to `main`, deleted, or queried on GitHub beyond reading checks and runs.
