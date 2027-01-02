# Registro: a wiki do repositório alcança a publicada, e o README deixa de dizer que não saiu (ramo w9c-wiki-sync-0201)

Commit revisado: 91ec055fd263c5ff8fcf955297b03884deb5ca8c

Veredito: APROVADO

Revisor: o main. Ele leu o commit `db9d0556` (páginas da wiki) e o aprovou, e em seguida revisou o commit do README acima. Este arquivo só grava o parecer dele.

## Escopo revisado

Dois commits sobre `origin/main` `a50eedfa`, só de documento:

- `db9d0556`: `docs/wiki/API-Core.md` e `docs/wiki/API-PNG.md` recebem o que a wiki publicada (commit `5aa02dd`) já trazia: a nota de estado dos números aleatórios, o retorno `std::optional<std::size_t>` de `gltfx_rng_weighted_index()`, as regras de caminho longo no Windows desde a `0.17.0.0` e as duas mudanças de Windows da `0.19.0.0`. Sai a menção a `\\?\UNC\`, porque `gltfx_png_load_file()` recusa compartilhamento de rede antes de pôr prefixo.
- `91ec055f`: duas frases do `README.md` passam a dizer que `push_clip_shape()` e `gltfx_read_stdin_bytes()` saíram na `v0.19.0.0`.

## Conferido (por git, neste ramo)

- `include/glintfx/draw2d/clip_shape.hpp` e `include/glintfx/platform/io/stdin_bytes.hpp` existem na etiqueta `v0.19.0.0` e não existem na `v0.18.0.0`. A seção `[0.19.0.0]` do `CHANGELOG.md` cita os dois.
- `git diff v0.19.0.0 HEAD` não muda nada em `include/glintfx/core/rng*` nem em `include/glintfx/platform/asset`, então as páginas que descrevem a `0.19.0.0` continuam certas na `0.19.1.0`.
- Os conferidores de documento deram saída 0: `check_dash_pubdoc.py`, `check_header_doc_refs.py --check`, `check_readme_volatile_numbers.py` e `check_readme_windows_build_anchors.py`.

## Não conferido

- Nada foi compilado, e a suíte não rodou.
- O CI dos commits não foi consultado.

## English summary

Main read and approved commit db9d0556, which brings the facts of the published wiki (commit 5aa02dd) into docs/wiki/API-Core.md and docs/wiki/API-PNG.md, checked against the headers and the CHANGELOG. Main then reviewed commit 91ec055f, where two README.md sentences now say that push_clip_shape() and gltfx_read_stdin_bytes() shipped in v0.19.0.0. Both headers are in the v0.19.0.0 tag and not in v0.18.0.0. The document checkers exited 0. Nothing was built, and the CI of the commits was not consulted.

Registro posterior ao parecer: a primeira rodada completa do CI passou (run 53269064456, verde sobre `63ad6a6d`), mas a rodada cancelada pelo rótulo (run 53269054000) ficou no mesmo commit; este commit novo, só de registro, dá à junção um commit sem rodada cancelada. / Later record: the first complete CI run passed (run 53269064456, green on `63ad6a6d`), but the run cancelled by the label (run 53269054000) stayed on the same commit; this new records-only commit gives the merge a commit with no cancelled run.
