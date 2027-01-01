# Revisão de API dedicada: conferência UTF-8 (PUBLIC-UTF8-CHECK), 01/01/2027

Registro de fatos, sem veredito. O veredito de um ramo é do main, em `docs/reviews/veredito-*.md`; este arquivo não é esse veredito.

## Escopo

- **Item:** `PUBLIC-UTF8-CHECK` do `TODO.md`.
- **Superfície:** `gltfx_utf8_is_valid` e `gltfx_utf8_validate`, em `include/glintfx/core/text/utf8.hpp`; implementação em `src/core/text/utf8.cpp`.
- **Critério:** a seção R12 de `docs/api-conventions.md` ("Checking UTF-8 is a query").

## Achado e resultado

- O achado único da revisão era a ratificação das decisões técnicas do CTO de 24/12/2026 (entrada "24/12/2026 18:06 | PUBLIC-UTF8-CHECK", em `docs/decisions/decisoes-autonomas-2026-12.md`). A ratificação chegou em 01/01/2027 e está em `docs/decisions/decisoes-autonomas-2027-01.md`, D-WP1-0673.
- Resultado da revisão de API dedicada de 01/01/2027: aprovado. O veredito do main desta rodada (rodada 2, cabeça 965ae9d9) está em `docs/reviews/veredito-utf8-r12-3112.md`: `Veredito: APROVADO`.

## Prova de CI

- O código está em `origin/main` desde o commit `0ba40e70`, que é ancestral de `0985c2b1`.
- Rodada de push no main, commit `0985c2b1` (PR 444): `CI`, run `53101443904`, conclusão `success`, conferida com `gh run list` em 01/01/2027.

## Limitação declarada pelo próprio R12

- Só o caso `bytes_after_embedded_nul_are_still_checked` (`tests/utf8_public_api_test.cpp`, linha 78) viu a função falhar, contra uma mudança temporária que parava no NUL: falhou na checagem de `gltfx_utf8_is_valid` com `41 00 80` (linha 90). Os demais casos foram escritos antes da implementação. O R12 declara isso. "Não alocar e tempo linear" valem por construção, não por medição.
