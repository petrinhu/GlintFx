# Veredito: revisão do passo de preset release-werror no CI

Commit revisado: dea59c3eeae43b7ba5c8facbb6425b04be0e02e5

Veredito: APROVADO

Revisão do main (a revisão é do main desde 29/12). Este arquivo só grava o parecer dele.

## O que o main conferiu

1. Leu o diff do commit `82b439649c0529b3bcb8afc94c1ec6b3ecf07747`, que muda só o `.github/workflows/ci.yml`. Ele acrescenta um passo que só configura o preset `release-werror`, sem compilar. O passo roda em duas pernas: a perna compartilhada do job linux, que cobre Fedora e CachyOS, e o job Windows de compilação (`windows-compila`), depois do ambiente MSVC x64. Um preset ausente ou um configure quebrado reprovam o passo. Os passos Configurar, Compilar e de testes não mudam.
2. `tools/preci.sh` local: 672 casos, 0 falhas.
3. O commit revisado é o merge do `origin/main` sobre `82b43964`. O `main` trouxe só documentos e o `TODO.md`. O `ci.yml` não mudou no merge.

## Pendente: prova do servidor

O CI completo deste commit ainda não rodou. O merge no `main` só pode acontecer depois de uma rodada completa verde sobre o código revisado (GL-50).

---

# Verdict: review of the release-werror preset step in CI

The main thread read the diff of commit `82b439649c0529b3bcb8afc94c1ec6b3ecf07747`, which changes only `.github/workflows/ci.yml`. It adds a configure-only step for the `release-werror` preset, with no build. The step runs in the shared leg of the linux job (Fedora and CachyOS) and in the Windows compile job (`windows-compila`), after the MSVC x64 environment. A missing preset or a broken configure fails the step. The existing Configurar, Compilar and test steps are unchanged. The local `tools/preci.sh` run reported 672 cases with 0 failures. The reviewed commit merges `origin/main` into `82b43964`. That merge brought in only documents and `TODO.md` and did not touch `ci.yml`. The verdict is approved. Reviewed commit: `dea59c3eeae43b7ba5c8facbb6425b04be0e02e5`.

Pending: the server proof. The full CI for this commit has not run yet. Merging into `main` waits for a full green run on the reviewed code (GL-50).
