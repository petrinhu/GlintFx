# Registro: subida de versão para 0.19.2.0 (commit 697d2b48)

Commit revisado: 697d2b48cb39d0dda4e3ece2a95eb1aeb99527a5

Veredito: APROVADO

Revisor: o main, que leu o diff de `ba8918e0..697d2b48` (código de versão, guias e CHANGELOG). Este arquivo só grava o parecer dele.

## Escopo revisado

Cinco arquivos, 13 inserções e 8 remoções: `CMakeLists.txt` (`project(glintfx VERSION 0.19.2.0 LANGUAGES CXX)`), `AGENTS.md`, `README.md` e `docs/wiki/Pinning-a-Version.md` (referências de versão), e `CHANGELOG.md` (seção `[0.19.2.0]`, com o conserto que pede o `dxcore.dll` só à pasta do sistema no Windows).

## Conferido (por git, neste ramo)

- `git show --name-only 697d2b48` lista só os cinco arquivos acima. Nenhum arquivo de código, de teste ou de `cmake/` entrou no commit.
- O pai do commit é `ba8918e0`, e a árvore estava limpa antes deste arquivo.
- Não existe etiqueta `v0.19.2.0` no clone. `git tag --list 'v0.19*'` lista `v0.19.0.0` e `v0.19.1.0`.

## Não conferido

- Os conferidores de documento e os portões `tools/preci.sh` não foram rodados por este registro.
- O CI do commit não foi consultado.

## English summary

Version bump commit 697d2b48 was reviewed by main over the range ba8918e0..697d2b48. The scope is the version line in CMakeLists.txt, version references in AGENTS.md, README.md and the pinning guide, and the 0.19.2.0 changelog section for the dxcore.dll fix on Windows. No code, test or cmake file changed. The tag v0.19.2.0 does not exist yet. This record does not re-run the document checkers or the preci gates, and the CI of the commit was not consulted.
