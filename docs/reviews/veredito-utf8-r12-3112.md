# Veredito: revisão de API dedicada de PUBLIC-UTF8-CHECK, rodada 2

Commit revisado: 7e9139a3370d3d85acc0fe25d79be0bffe22443f

O APROVADO abaixo vale para o merge 965ae9d9 com o main (0985c2b1), porque esse merge não alterou nenhum arquivo do ramo revisado.

O main leu o diff d86a7f71..7e9139a3 (fechamento de PUBLIC-UTF8-CHECK no TODO.md e o registro da revisão, sem código) e mantém o APROVADO.

Veredito: APROVADO

Revisão do main (a revisão é do main desde 29/12). Este arquivo só grava o parecer dele.

## Critério

Rodada 2, a última (GL-12), da revisão de API dedicada de `PUBLIC-UTF8-CHECK`. O único critério é o defeito de documento que reprovou a rodada 1, em 29/12/2026: a R12 de `docs/api-conventions.md` não citava a prova do que promete. O parágrafo "Proved by:" da R12 entrou no commit `e30895b7`, que está no `main`.

## O que o commit revisado traz

No parágrafo "Proved by:" da R12, sobre o commit `3d8d6d3c`, que acrescentou o caso `bytes_after_embedded_nul_are_still_checked`:

1. O caso novo tem a sua descrição entre parênteses, como os outros, e a pontuação da lista foi arrumada.
2. A frase "No case has been seen failing against a wrong implementation." saiu. No lugar dela, o parágrafo diz que o caso novo falhou contra uma mudança temporária que parava no NUL e aceitava o resto do texto, na conferência de `gltfx_utf8_is_valid` (linha 90 do teste), e que a de `valid_up_to`, logo depois, não rodou nessa falha.
3. A frase sobre os casos escritos antes da implementação agora exclui o caso novo, que veio depois.

## Ressalvas

1. "two fields" não é afirmado em teste.
2. A parte "só" de `truncated` é por amostra.

---

# Verdict: dedicated API review of PUBLIC-UTF8-CHECK, round 2

Round 2, the last one (GL-12), of the dedicated API review of `PUBLIC-UTF8-CHECK`. Its only criterion is the document defect that failed round 1 on 29/12/2026: R12 in `docs/api-conventions.md` cited no proof for what it promises. The "Proved by:" paragraph of R12 came in commit `e30895b7`, which is in `main`. On top of commit `3d8d6d3c`, which added the case `bytes_after_embedded_nul_are_still_checked`, the reviewed commit gives that case its own description and fixes the list punctuation; replaces "No case has been seen failing against a wrong implementation." with what was seen: the case failed against a temporary change that stopped at the NUL and accepted the rest of the text, at the `gltfx_utf8_is_valid` check (line 90 of the test), and the `valid_up_to` check after it did not run in that failure; and leaves that case out of the sentence about cases written before the implementation. The verdict is approved. Reviewed commit: `0db1eec1f7086328eff757aef752d06e6eaabe39`.

Reservations: "two fields" is not asserted by any test, and the "only" part of `truncated` is proved by sample.
