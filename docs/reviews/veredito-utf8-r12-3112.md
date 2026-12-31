# Veredito: revisão de API dedicada de PUBLIC-UTF8-CHECK, rodada 2

Commit revisado: 0db1eec1f7086328eff757aef752d06e6eaabe39

Veredito: APROVADO

Revisão do main (a revisão é do main desde 29/12). Este arquivo só grava o parecer dele.

## Critério

Rodada 2, a última (GL-12), da revisão de API dedicada de `PUBLIC-UTF8-CHECK`. O único critério é o defeito de documento que reprovou a rodada 1, em 29/12/2026: a R12 de `docs/api-conventions.md` não citava a prova do que promete. O parágrafo "Proved by:" da R12 entrou no commit `e30895b7`, que está no `main`. Nada além disso foi reaberto.

## O que o main conferiu

1. O parágrafo "Proved by:" da R12 cita, por arquivo e por nome, os testes que provam cada promessa da regra, e diz que "não alocar" e "tempo linear" valem pela forma do código, porque nenhum teste conta alocações nem mede tempo.
2. O caso `bytes_after_embedded_nul_are_still_checked`, acrescentado no commit `3d8d6d3c`, entra na lista com a sua descrição entre parênteses.
3. O parágrafo diz exatamente o que se viu desse caso: ele falhou contra uma mudança temporária que parava no NUL e aceitava o resto do texto, na conferência de `gltfx_utf8_is_valid` (linha 90 do teste); a de `valid_up_to`, logo depois, não rodou nessa falha. Diz também que ele veio depois da implementação, ao contrário dos outros casos da lista.

## Ressalvas

1. "two fields" não é afirmado em teste.
2. A parte "só" de `truncated` é por amostra.

---

# Verdict: dedicated API review of PUBLIC-UTF8-CHECK, round 2

Round 2, the last one (GL-12), of the dedicated API review of `PUBLIC-UTF8-CHECK`. Its only criterion is the document defect that failed round 1 on 29/12/2026: R12 in `docs/api-conventions.md` cited no proof for what it promises. The "Proved by:" paragraph of R12 came in commit `e30895b7`, which is in `main`. The main thread checked that the paragraph cites, by file and by name, the tests behind each promise, and that "allocate nothing" and "linear time" are stated as holding by construction. It checked that the case `bytes_after_embedded_nul_are_still_checked`, added in commit `3d8d6d3c`, has its own description, and that the paragraph says exactly what was seen of it: it failed against a temporary change that stopped at the NUL and accepted the rest of the text, at the `gltfx_utf8_is_valid` check (line 90 of the test), while the `valid_up_to` check after it did not run in that failure; it also says that case came after the implementation. The verdict is approved. Reviewed commit: `0db1eec1f7086328eff757aef752d06e6eaabe39`.

Reservations: "two fields" is not asserted by any test, and the "only" part of `truncated` is proved by sample.
