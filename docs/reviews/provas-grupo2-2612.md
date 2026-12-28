# Provas do grupo 2 (2612): CONTIDO-PROVAS-POS-KILL e SANDBOX-SYMLINK-CONSUMER

Registro de duas medições de conferência do TODO.md (ramo `w9c-conferencia-2612`). A mudança de status das duas linhas vai no mesmo PR que este documento.

**Base medida:** `origin/main` = `be935b88`, que já contém o PR #365 (merge `b99270c1`). Ambiente: host Fedora, sem compilador e sem janela.

## Regras seguidas

- Os mutantes ficam numa cópia em `.trabalho/w9/provas-grupo2/`. Nada muda na árvore principal.
- Cada job pesado sai por `flock .trabalho/preci.lock pesado -- <comando>`, em sequência, um de cada vez.
- `TMPDIR=.trabalho/tmp`.
- **Desvio declarado:** o pedido de `systemd-run --user --scope -p TasksMax=200` por cima da fila não foi aplicado. A L-11 global manda não pôr nada por cima da fila. O `pesado` já põe cada job num escopo com `TasksMax=400` e `MemoryMax` (linha 473 de `~/.local/bin/pesado`). Esse teto por job é o que vale nesta medição.

## 1. CONTIDO-PROVAS-POS-KILL

Os dois mutantes de `tools/contido_dentro.sh` foram refeitos sobre o arquivo de `origin/main`, cada um com uma única edição de linha que casa exatamente uma vez:

| Rodada | Mutante | Edição sobre o `origin/main` | Resultado | rc |
|---|---|---|---|---|
| base | nenhum (controle) | sem edição | OK, 90 casos (3 pulados: cgroup sem escopo delegado) | 0 |
| m_lim | limiar 3000 (guarda de rotação por contagem) | `-lt 50000` para `-lt 3000` | FALHOU 1 de 90: rotation guard by count | 1 |
| m_m10a | M10 (sem espera pós-KILL) | remove a chamada `contido_wait_empty "$after" ...` | FALHOU 4 de 90: post-KILL próprio e ninho | 1 |
| m_m10b | M10 (prazo pós-KILL) | `after=$(($3 > 1 ? $3 : 1))` para `after=$3` | FALHOU 5 de 90: as 4 de post-KILL e D-C1b-6 | 1 |

**Comando:** `bash .trabalho/w9/provas-grupo2/<rodada>.sh --selftest`, pela fila.

**Veredito:** as duas provas agora mordem. Os dois mutantes morrem no `origin/main` atual. Antes, as medições eram nos logs de `mut-fecho-b`, sobre uma cópia mais antiga, e o limiar 3000 sobrevivia. Para o dono do item: a condição "medir depois do PR 365" está cumprida.

**Limite:** o controle pós-KILL com cgroup próprio roda no host; os 3 casos pulados são os que exigem escopo delegado, declarados pelo próprio script.

## 2. SANDBOX-SYMLINK-CONSUMER

**Leitura do script antes de rodar** (`tests/tools/armadilha/armadilha_selftest.sh`, `run_com_armadilha.sh`, `dentro_da_sandbox.sh`):
- Não abre janela. Não há uso de `DISPLAY`, `WAYLAND` nem de socket. O envoltório roda o comando com `bwrap --unshare-all` e `--new-session`, e desfaz `XDG_RUNTIME_DIR`.
- Não recursiona. O único controle que reinvoca o próprio script (`g1_pulo_sem_bwrap_declarado`) o faz com `GLINTFX_ARMADILHA_SELFTEST_ANINHADO=1`, e o filho sai logo no começo. Profundidade máxima: 1.
- Escreve só em `mktemp` dentro de `TMPDIR`, e remove só o próprio diretório de trabalho.

**Comandos (mesma fila, em sequência):**
1. Caminho físico: `bash .trabalho/w9/provas-grupo2-2612/tests/tools/armadilha/armadilha_selftest.sh --selftest`
2. Caminho com atalho: `bash .trabalho/w9/provas-grupo2/lnk-consumidor/tests/tools/armadilha/armadilha_selftest.sh --selftest`, onde `lnk-consumidor` é um link simbólico para a worktree acima.

| Caminho | Grupo 1 | Grupo 2 (com bwrap) | rc |
|---|---|---|---|
| físico | 8 de 8 | 16 de 16 | 0 |
| com atalho | 8 de 8 | 16 de 16 | 0 |

Ambas as linhas incluem `g2_comando_por_atalho_resolve`, o controle do próprio SANDBOX-SYMLINK-CONSUMER. Com o caminho com atalho, o script calcula `DIR` com `pwd` sem `-P`, então o envoltório é chamado pelo caminho com atalho. Os controles do grupo 2 montam as próprias raízes falsas.

A saída também declara o limite conhecido: o link simbólico `.trabalho/` não é coberta por tmpfs (condição `! -L`, controle E2c). Isso é declarado, não é falha.

**Veredito:** passa no host, pelo caminho físico e pelo caminho com atalho, na mesma fila.

**Prova em CI (28/12/2026):** o trabalho `sandbox` do `ci.yml` roda o selftest no executor `ubuntu-24.04`, fora de contêiner, com `bubblewrap` e `qemu-utils` do instantâneo da onda (`ONDA_STAMP`), e reprova se o grupo 2 não rodar inteiro. A execução citada abaixo é anterior ao instantâneo e instalou do arquivo vivo. Execução `52357907099`, trabalho `161942573023`, commit `5a7947d7`: `grupo 1: 8 controles OK (de 8)`, `grupo 2: 16 controles OK (de 16; com bwrap)`. A contagem 16 de 16 inclui `g2_comando_por_atalho_resolve`. A mesma expressão que o trabalho usa reprova no host quando o `bwrap` é simulado como ausente (`GLINTFX_ARMADILHA_SIMULAR_SEM_BWRAP=1`: o selftest sai 0 e a conferência sai 1).

**Limite:** o `ctest` dos contêineres Linux continua pulando o grupo 2 por falta de `bwrap` utilizável; a prova dele no CI é o trabalho `sandbox`. O controle de `reflink` só exerce onde o sistema de arquivos do hospedeiro o suporta.

## Logs

Em `.trabalho/w9/provas-grupo2/`: `base.log`, `m_lim.log`, `m_m10a.log`, `m_m10b.log`, `armadilha_fisico.log`, `armadilha_link.log`, cada um com o `.rc` ao lado.

---

## English summary

Two verification items were re-measured on the host, against `origin/main` `be935b88` (which includes PR #365):

- **CONTIDO-PROVAS-POS-KILL:** both mutants that the TODO row said were never measured as dead are now killed. Threshold 3000 fails 1 of 90 cases. M10 (no post-KILL wait) fails 4 of 90, and M10 (`after=$3`) fails 5 of 90. The control run is green at 90 of 90. Mutants were built as single-line edits of the `origin/main` file, each matching exactly once. Base measured: `be935b88`.
- **SANDBOX-SYMLINK-CONSUMER:** `armadilha_selftest.sh` was read before running. It opens no window and recurses at most one level. Run by physical path and by symlinked path, both pass: group 1 8 of 8, group 2 16 of 16 with bwrap, rc 0. Base measured: `be935b88`.

**CI proof (2026-12-28):** the `sandbox` job of `ci.yml` runs the selftest on the `ubuntu-24.04` runner, outside any container, and fails unless group 2 runs in full. Run `52357907099`, job `161942573023`, commit `5a7947d7`: group 1 8 of 8, group 2 16 of 16 with bwrap, which includes `g2_comando_por_atalho_resolve`. With bwrap simulated as missing, the job's assertion fails on the host.

**Limit:** `ctest` inside the Linux containers still skips group 2 for lack of a usable bwrap; the `sandbox` job is its CI proof.

**Deviation:** the requested `systemd-run --user --scope -p TasksMax=200` was not added on top of the queue (law L-11 global). `pesado` already applies `TasksMax=400` per job.
