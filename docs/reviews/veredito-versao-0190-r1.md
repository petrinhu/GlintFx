# Veredito: subida de versão para 0.19.0.0 (commit 1640e780)

Commit revisado: 1640e78017e9ea41a26f528d9179062b42a973b5

Veredito: APROVADO

Revisor: o main, pelo diff `80e9eaa7..1640e780` (código de versão, guias, exemplo, teste de pacote e CHANGELOG). Este arquivo só grava o parecer dele.

## Escopo revisado

Sete arquivos, 15 inserções e 10 remoções: `CMakeLists.txt` (`project(glintfx VERSION 0.19.0.0)`), `examples/CMakeLists.txt` e `tests/package/CMakeLists.txt` (`find_package(glintfx 0.19)`), `AGENTS.md`, `README.md` e `docs/wiki/Pinning-a-Version.md` (tag de exemplo `v0.19.0.0`), e `CHANGELOG.md` (seção `[0.19.0.0] - 2027-01-01`, com os links de comparação).

## Conferido (por git, neste ramo)

- O ramo `chore-versao-0190` está em `1640e78017e9ea41a26f528d9179062b42a973b5`, e a árvore estava limpa antes deste arquivo.
- `git diff --check 80e9eaa7..1640e780` sem saída de erro.
- Nenhuma referência de versão `0.18` sobrou em `CMakeLists.txt`, `cmake/`, `include/`, `src/`, `examples/`, `tests/`, `README.md` ou `AGENTS.md`. O único casamento de `0.18` em `tests/` é literal numérico em `tests/easing_test.cpp:247`, sem relação com versão.
- `cmake/GlintfxInstall.cmake` mantém `COMPATIBILITY SameMinorVersion`, e o diff não o toca.
- Os dois símbolos que a seção 0.19.0.0 do CHANGELOG cita existem na API pública no commit revisado: `push_clip_shape()` (`include/glintfx/draw2d/clip_shape.hpp`) e `gltfx_read_stdin_bytes()` (`include/glintfx/platform/io/stdin_bytes.hpp`).
- Não existe etiqueta `v0.19*` no clone (`git tag --list 'v0.19*'` vazio), e nenhuma etiqueta aponta para `1640e780`.

## Não conferido

- Suíte e teste de pacote não foram rerodados pelo revisor. O implementador relatou `preci.sh --changed` e `preci.sh --fast` verdes sobre 1640e780.
- O CI do commit não foi consultado.
- O trecho do CHANGELOG sobre a mudança de estado GL de `gltfx_renderer_2d` não foi verificado contra o código.

## English summary

Version bump commit 1640e780 was reviewed by main over the range 80e9eaa7..1640e780. The scope is version strings, guides, the package-test consumer line, the example and the changelog section. No code behavior changed in this range. The checks above were confirmed by git. The test suite and the package test were not re-run by the reviewer. The implementer reported `preci.sh --changed` and `preci.sh --fast` green over 1640e780.
