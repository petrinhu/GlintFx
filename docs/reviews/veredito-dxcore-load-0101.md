# Veredito: revisão da carga de biblioteca pela pasta de sistema no Windows

Commit revisado: aaf15c140522266c254cf17c26974082e520ce84

Veredito: APROVADO

O commit revisado passou de `9798048c` para o commit de junção `10abff1a`: o merge do tronco foi limpo fora dos dois arquivos de texto, `CHANGELOG.md` e `TODO.md`.

Revisão do main, rodada 2, sobre o ajuste feito após a rodada 1. Na rodada 1, o revisor aprovou a carga, o tratamento de erro e o teste, e pediu correções de texto. Elas foram feitas no commit `9798048c`, que é a cabeça revisada. Esta rodada confere esse ajuste. Este arquivo só grava o parecer do main.

## O que a rodada 1 aprovou

- A carga da biblioteca pela pasta de sistema.
- O tratamento de erro da carga.
- O teste que cobre a carga.

## O que o ajuste mudou

- Correções de texto pedidas pelo revisor, feitas em `9798048c`.
- Mudança de duas linhas em `tools/ci`, aceita pelo main.

## Provas

- Execuções `53252561604` e `53252564797`: verdes no commit `b3fbac8d`.
- Execuções `53252554947` e `53252557986`: reprovam sem o conserto, nos dois modos de build (compartilhado e estático).
- Execução `53252568129`: mede que o arquivo já carregado vinha da pasta de sistema.

## O que este veredito não prova

- O CI completo deste commit ainda não rodou. Ele vai rodar no PR.
- A mescla exige o CI do commit de cabeça concluído com sucesso (GL-50).

---

# Verdict: review of the loading of a shared library from the system folder on Windows

Reviewed commit: aaf15c140522266c254cf17c26974082e520ce84

Verdict: APPROVED

The reviewed commit moved from `9798048c` to the merge commit `10abff1a`: the trunk merge was clean outside the two text files, `CHANGELOG.md` and `TODO.md`.

Main review, round 2, on the adjustment made after round 1. In round 1, the reviewer approved the loading, the error handling and the test, and asked for text corrections. They were made in commit `9798048c`, which is the head reviewed here. This round checks that adjustment. This file only records the main thread's verdict.

## What round 1 approved

- Loading the library from the system folder.
- The error handling of the load.
- The test that covers the load.

## What the adjustment changed

- Text corrections requested by the reviewer, made in `9798048c`.
- A two-line change in `tools/ci`, accepted by the main thread.

## Proof

- Runs `53252561604` and `53252564797`: green on commit `b3fbac8d`.
- Runs `53252554947` and `53252557986`: fail without the fix, in both build modes (shared and static).
- Run `53252568129`: measures that the library already loaded came from the system folder.

## What this verdict does not prove

- The full CI of this commit has not run yet. It will run on the PR.
- The merge requires the CI of the head commit to finish green (GL-50).

Conferência do main sobre `1ede6e31`, um merge de dois pais: `git show 1ede6e31 --cc` sai vazio, e `git diff 1ede6e31^1 1ede6e31` traz só `README.md`, `docs/wiki/API-Core.md`, `docs/wiki/API-PNG.md` e `docs/reviews/veredito-wiki-sync-0201.md`, todos vindos do tronco.

Conferência do main sobre `aaf15c14`, conserto de um aviso do lint do Windows (const removido de typedef de ponteiro em dois testes, comportamento igual): o main leu o diff `036f2250..aaf15c14` e aprovou.

Main check on `aaf15c14`, a fix for a Windows lint warning (const removed from a pointer typedef in two tests, same behaviour): the main read the diff `036f2250..aaf15c14` and approved it.
