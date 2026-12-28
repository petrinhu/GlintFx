# Veredito: revisão do conserto dos locks do CI (PR 408)

Veredito: APROVADO

Commit revisado: 54d3d892d67ce375da1b3961e73c4b39ff369df9

Rodada 2 (final), delta desde bb518c9d: um `add_test` `fonte_git_lock_selftest` em `tests/CMakeLists.txt`, dentro de `if(UNIX)`, com a mesma forma de `visibility_selftest` e `port_privacy_selftest`; exclusão do Windows declarada no comentário; e uma frase de contagem removida do veredito. Sem dependência nova.

Branch: `w9c-conserto-locks-2712` · Base de comparação: `origin/main` (be935b881) · Diff: um commit, quatro arquivos, 192 inserções e 22 remoções.

Revisor: revisão GL-12, rodada 1, sobre critério escrito antes da leitura do diff. Só leitura, mais selftests sem rede e sem contêiner.

## Critério (escrito antes)

1. Nenhuma checagem nem pin enfraquecido.
2. O novo buscador de fonte git (`tools/ci/env/lock/fonte_git.sh`) não executa nem aceita conteúdo não verificado, e declara o que não verifica (`?signed`).
3. Os selftests falham sem o conserto.

## Base da comparação

O `main` local está defasado (merge-base 93454ad31). A comparação correta é `origin/main..HEAD`, com be935b881 como base. Uma primeira leitura com o `main` local mostrou um diff de milhares de linhas que não pertencem a este PR; esse diff foi descartado.

## Critério 1: nenhuma checagem nem pin enfraquecido

- `.github/workflows/ci.yml`: a única mudança é `python3 -I ... uniao_fedora.py --selftest` antes da união. Nenhuma linha de checagem foi removida.
- União Fedora: comparei os nomes produzidos pela versão de `origin/main` e pela nova sobre os três arquivos reais (`tools/ci/env/fedora.sh`, `.github/workflows/ci.yml`, `tests/container/Containerfile`). Só existem nomes exclusivos da versão antiga que são lixo de shell (`>`, `2>&1`, `if`, `then`, `"$rc"`, `[`, `];`, `fi`), opções (`--setopt=...`) e o caminho glob de RPM local. Nenhum nome de pacote real saiu da união (47 nomes antigos, 28 novos, 19 exclusivos antigos, todos lixo). A união nova também reprova token que não é pacote nem opção (`"$PACOTE"`), que a antiga aceitava.
- RPM local (`/var/tmp/kwin-koji/*.rpm`): é descartado da união e contado no log como "declarado". Não enfraquece o lock, porque o nome `kwin` continua na união por nome, e `gerar_fedora_lock.sh` ainda confere `rpm -q` por pacote e a igualdade entre entradas do versionlock e nomes instalados.
- `gerar_cachyos_repo.sh`: a única mudança de checagem é nova (acrescenta um portão de pkgbase CachyOS). Ele é mais restritivo, não menos. Ele reprova o job CachyOS de propósito, pela decisão pendente do líder sobre o archlinux-keyring.
- Verifiquei a soma SKIP: `grep -q 'SKIP' "$trab/pares2-$pkgbase.txt" && fail ...` (linha 288 de `gerar_cachyos_repo.sh`) roda antes do laço de fontes (linha 290) e falha fechado. Fonte com soma SKIP não passa.

## Critério 2: `fonte_git.sh` não executa nem aceita conteúdo não verificado

- O arquivo faz `git clone`, `git archive` e grava um tar. Não roda hooks, filtros nem código do repositório clonado (o clone não é recursivo e o `archive` só aplica `export-subst` e `export-ignore`). Não há `eval`, `sh -c` nem expansão de conteúdo remoto.
- O conteúdo é conferido depois pela soma sha256 do `git archive` contra o `.SRCINFO`, no gerador (`case git+*` → `fonte_git_arquivo` → `cmdsoma` → comparação com `$soma`). Sem soma igual, a onda reprova.
- Declarado no cabeçalho do arquivo: `?signed` (verificação GPG da tag) não é feita. A soma prova o conteúdo, não a assinatura. A declaração também está na mensagem de commit. Não há mensagem de runtime; a declaração vive no comentário do arquivo.
- Ressalva não bloqueante (endurecimento): `git clone -q "$_fg_repo"` não usa `--` antes do argumento e não há allowlist de esquema. Um repositório começando com `-` seria lido pelo git como opção. Não consegui demonstrar execução a partir daí, e o conteúdo continua preso à soma. Recomendado: `git clone -q -- "$_fg_repo"`, allowlist `https://` (e `file://` só no selftest) e `git archive --end-of-options` ou rejeição de ref começando com `-`.
- Ressalva operacional: o `.SRCINFO` vem do `CachyOS-PKGBUILDS` clonado de `HEAD` no GitHub. A raiz de confiança do conteúdo é esse repositório, como já era antes do PR.

## Critério 3: selftests falham sem o conserto

- Os três casos novos da união (bloco `run: |` com laço de retry, RPM local com opção do Containerfile, token que não é pacote) passam na versão nova e produzem saída errada na versão de `origin/main`: a antiga devolve `>`, `2>&1`, `if`, `then`, `"$rc"` e o caminho RPM como pacotes.
- Mutei `fonte_git.sh` numa cópia (ref trocada por `HEAD`). O selftest reprovou: `selftest fonte git tag: FALHOU` e `selftest fonte git tag distingue v1 de v2: FALHOU`, com `fonte_git: 2 controle(s) falharam`.
- Ressalva: `fonte_git.sh --selftest` não é chamado por nenhum workflow nem script do repositório. Ele só roda se o arquivo for invocado diretamente. Um selftest que nenhum pipeline executa não é portão. Recomendado: chamar `sh tools/ci/env/lock/fonte_git.sh --selftest` num passo do CI.

## Execução local (sem rede, sem contêiner)

- `python3 -I tools/ci/env/lock/uniao_fedora.py --selftest`: `uniao_fedora: autoteste verde`, rc 0.
- `sh tools/ci/env/lock/fonte_git.sh --selftest`: `fonte_git: autoteste verde`, rc 0.

## Fatos que o veredito precisa registrar

- A evidência de servidor para o caminho git do CachyOS é zero. O portão de pkgbase reprova antes do laço de fontes, então `fonte_git_arquivo` nunca rodou na execução 52058915081. Só o selftest offline exercita esse caminho.
- O job Fedora do lock passou no servidor (run 52058915081). O job CachyOS falha por desenho, até a decisão do líder sobre republicar o código-fonte do archlinux-keyring.

## Pendências para o líder (não bloqueiam este veredito)

1. Decisão sobre republicar a fonte do archlinux-keyring (job CachyOS).
2. Endurecimento do `fonte_git.sh`: `--`, allowlist de esquema, `--end-of-options`.
3. Ligar `fonte_git.sh --selftest` ao CI.

---

# Verdict: review of the CI lock fix (PR 408)

**Verdict: APPROVED** (in pt-br terms above, "APROVADO")

**Commit reviewed: 37a9d020e8b1459a00b779ea386f52bd0efe9e3b**

Base: `origin/main` (be935b881). Scope: one commit, four files.

## Criterion

1. No check or pin weakened.
2. The new git source fetcher `tools/ci/env/lock/fonte_git.sh` cannot execute or accept unverified content, and states what it does not verify (`?signed`).
3. The selftests fail without the fix.

## Findings

- **Criterion 1 holds.** The CI change only adds the `--selftest` call. Comparing the names produced by `origin/main` and by the new union over the three real sources, no real package name was lost; every name present only in the old version is shell noise or options. The new union rejects non-package tokens that the old one accepted. The CachyOS gate adds a stricter check. The SKIP guard fails closed before the source loop.
- **Criterion 2 holds.** The fetcher only clones, archives and writes a tar; it runs no repository code. Content is then checked by sha256 against `.SRCINFO`. The unverified `?signed` is declared in the file header. Non-blocking hardening: add `--` before the repo argument, an https allowlist, and `--end-of-options` or rejection of refs starting with `-`.
- **Criterion 3 holds.** The new union fixtures fail on the `origin/main` version. Mutating the fetcher's ref to `HEAD` makes its selftest fail.
- **Facts:** the git path has no server evidence (the pkgbase gate stops the CachyOS job first). `fonte_git.sh --selftest` is not wired into any CI step.

## Open items for the leader (not blocking)

1. Decision on republishing the archlinux-keyring source (CachyOS job).
2. Hardening of `fonte_git.sh` as listed above.
3. Wire `fonte_git.sh --selftest` into CI.

## Gate

Local selftests (no network, no container): `uniao_fedora.py --selftest` rc 0; `fonte_git.sh --selftest` rc 0.

Sem-fatia: revisão do conserto do CI
