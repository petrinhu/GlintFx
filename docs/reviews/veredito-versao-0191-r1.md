# Registro: subida de versão para 0.19.1.0 (commit 164cf9fa)

Commit revisado: 164cf9fa891213d861c1d30aa84efa60ba6ffc71

Veredito: APROVADO

Revisor: o main, pelo diff `HEAD~1..164cf9fa` (código de versão, guias e CHANGELOG). Este arquivo só grava o parecer dele.

## Escopo revisado

Cinco arquivos, 13 inserções e 8 remoções: `CMakeLists.txt` (`project(glintfx VERSION 0.19.1.0 LANGUAGES CXX)`), `AGENTS.md`, `README.md` e `docs/wiki/Pinning-a-Version.md` (referências de versão), e `CHANGELOG.md` (seção `[0.19.1.0] - 2027-01-02`, com o conserto de fechar ou recusar uma janela).

## Conferido (por git, neste ramo)

- O ramo `chore-versao-0191` está em `164cf9fa891213d861c1d30aa84efa60ba6ffc71`, e a árvore estava limpa antes deste arquivo.
- `git show --name-only 164cf9fa` lista só os cinco arquivos acima. Nenhum arquivo de código, de teste ou de `cmake/` entrou no commit.
- `SOVERSION` segue `0`, conforme GL-26, porque o `A` de `vA.B.C.D` não muda.
- Não existe etiqueta `v0.19.1.0` no clone. `git tag --list 'v0.19*'` lista só `v0.19.0.0`, que aponta para o commit da versão anterior.

## Não conferido

- Os portões `tools/preci.sh --changed` e `tools/preci.sh --fast` foram relatados pelo implementador como verdes, com código de saída 0 e 673/673 no `--fast`. O revisor não os rodou de novo.
- O CI do commit não foi consultado.

## English summary

Version bump commit 164cf9fa was reviewed by main over the range HEAD~1..164cf9fa. The scope is the version line in CMakeLists.txt, version references in AGENTS.md, README.md and the pinning guide, and the 0.19.1.0 changelog section. No code or test changed. The third number goes up because this is a correction (GL-26); SOVERSION stays at 0. The tag v0.19.1.0 does not exist yet. The implementer reported `preci.sh --changed` and `preci.sh --fast` green (673/673 on --fast). The reviewer did not re-run them, and the CI of the commit was not consulted.
