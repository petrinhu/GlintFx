# Veredito: higiene do CI, fatia 1 (F1 a F4)

Commit revisado: b79a9922b55a4e138055f95aec808aa6a5446a97

Veredito: APROVADO

Revisão: rodada 2 (GL-12), a última, por agente que não é o autor. A rodada 1 leu `a6dd9a9c..224d139a` e reprovou com três achados. A rodada 2 leu `224d139a..b79a9922`, com critério fechado.

Review: round 2 (GL-12), the last one, by an agent that is not the author. Round 1 read `a6dd9a9c..224d139a` and failed it with three findings. Round 2 read `224d139a..b79a9922` against a closed criterion.

## Achados da rodada 1

| Achado | Estado | Como foi conferido |
|---|---|---|
| B1: PR só em `tests/raw_link/main.cpp` deixava o Clang estático vermelho | FECHADO | Os passos reais do `ci.yml` (Clang e Linux) rodaram sobre um registro ctest de brinquedo, com a saída do seletor simulada. A seleção só de teste aninhado vira pulo escrito no log na perna estática, e o teste roda na compartilhada. |
| B2: mutante de um teste pulado saía verde | FECHADO | O passo real do mutante Fedora: pulado dá rc 1, reprovado e inexistente dão rc 8, aprovado dá rc 0. A perna compartilhada agora liga o oráculo de camadas. |
| B3: comentários diziam que todo disparo manual roda tudo | FECHADO | Leitura. |

## Critérios da rodada 2

1. **O pulo novo não esconde teste.** Só a lista não vazia, com todos os testes rotulados fora da perna, é aceita como pulo. Nome desconhecido reprova no Clang e no Linux. Lista vazia reprova no Linux, pelo agregado. No Clang, lista vazia já era pulo antes desta fatia, e isso não mudou.
2. **Portão do prefixo de lei removido.** Nenhum script, teste ou lista ainda o usa. As citações que restam são histórico em `TODO.md` e em `docs/`.
3. **Leis.** O texto da GL-04 (disparo manual) e o da GL-50 (execução do próprio PR) descrevem o que o `ci.yml` e a trava fazem.
4. **Sem regressão** nos oito critérios da rodada 1. Os autotestes do seletor (98), do agregado (30), da trava (58), do verde completo (44) e da independência de passos (96) passaram.

## O que não foi provado

- Nada rodou no servidor. A primeira execução real é a do PR.
- As pernas Windows, o mutante Windows e o PowerShell foram conferidos só por leitura.
- Não houve compilação nem execução da suíte completa.
- A confirmação dos textos de lei pelo líder foi informada pela sessão principal; esta revisão conferiu só o conteúdo.

## Round 1 findings and limits (English)

All three findings are closed. B1: a selection made only of nested-build tests is now a logged skip in the static leg, and the shared leg runs them; an unknown name still fails, and an empty list still fails on Linux. B2: a skipped mutant target now fails, and the shared Fedora mutant turns the layer oracle on. B3: the comments now say `modo=completo`. The law citation gate is gone and nothing uses it. The amended texts of GL-04 (manual dispatch) and GL-50 match the workflow and the lock.

**Not proven:** nothing ran on the server; the Windows legs were checked by reading only; there was no build and no full test run. The leader's confirmation of the law texts was reported by the main session, not checked here.
