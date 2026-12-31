# Revisão do paralelismo do ctest no Windows (CI)

Revisão feita pelo main sobre `git diff origin/main...HEAD` do ramo `w9c-ctest-paralelo-3012`. Dois arquivos mudam: `.github/workflows/ci.yml` e `tests/CMakeLists.txt`. O merge do `origin/main` no ramo trouxe só `TODO.md` e um veredito de documento, sem código.

## Fatos conferidos

- `.github/workflows/ci.yml`: os cinco trabalhos do Windows (ASan, ASan dos polígonos, Debug, Debug dos polígonos e a varredura de entrada hostil em Debug) passam a rodar `ctest --parallel`, com grau validado e recuo para execução serial.
- `tests/CMakeLists.txt`: dois testes que medem tempo de relógio rodam sozinhos: `win32_wait_events_test` e `loop_parity_test`.
- Diff: 2 arquivos, 50 linhas acrescentadas e 6 removidas.
- O código foi aprovado pela revisão do main.

## Condição do merge

A aprovação do código não libera o merge. O merge fica condicionado ao critério escrito no commit `0b398428`, antes da primeira rodada:

- Três rodadas completas deste código, uma por vez, todas com o grau de paralelismo no log dos cinco trabalhos.
- Soma das medianas do passo de testes cai pelo menos 30% contra a base de 4073 s (rodadas `52399327056`, `52395346299` e `52389635050`).
- Nenhum trabalho fica mais de 10% mais lento.
- Nada some: cada passo roda a mesma lista de testes e o mesmo total de antes.
- Zero falha falsa em qualquer das três rodadas.

Nenhuma rodada desse critério existe ainda para este código. Até ela existir e passar, o commit não entra no `main`.

## English summary

Main-thread review of `git diff origin/main...HEAD` on `w9c-ctest-paralelo-3012`. Two files change: `.github/workflows/ci.yml` (the five Windows jobs run `ctest --parallel` with a validated degree and a serial fallback) and `tests/CMakeLists.txt` (two wall-clock tests, `win32_wait_events_test` and `loop_parity_test`, run alone). The code is approved. The merge is conditional: it waits for three full green runs of this code, a test-step median sum at least 30% below the 4073 s baseline, no job more than 10% slower, identical test lists, and zero false failures, as written in commit `0b398428`. No run of that criterion exists yet for this code.

Veredito: APROVADO
Commit revisado: d2fa8bf60ca328f81b63e172150cee81939c22b2
