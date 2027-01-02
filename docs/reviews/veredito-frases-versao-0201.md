# Veredito: frases que diziam "não lançado" passam a dizer a partir de qual versão

Commit revisado: c29522dea4c096d05a3d43842a5234a575e81cab

Veredito: APROVADO

Parecer do main, camada N4 (texto). Só documento, sem código. O main leu o diff líquido contra `origin/main`: quatro arquivos em `docs/`. A junção com o `origin/main` só trouxe o que já está no main: o main já leu o diff líquido desses quatro arquivos, e a junção não acrescenta nada a ele.

## O que mudou

- **`docs/draw2d-portability-matrix.md`:** a linha do recorte com clip de forma diz "a partir de `v0.19.0.0`" no lugar de "não lançado". O mesmo vale para a linha de `clip_upload`.
- **`docs/wiki/API-Draw-2D.md`:** `push_clip_shape()`, a seção de clipping, os códigos `clip_block` e `clip_upload` e o parágrafo de `open()` passam a dizer "a partir de `v0.19.0.0`".
- **`docs/wiki/Home.md`:** o guia de objetos diz que toda etiqueta a partir de `v0.15.0.0` tem o módulo de aplicação. A data de referência passa a `2027-01-02`. A parte experimental diz "a partir de `v0.19.0.0`" para a leitura de stdin em binário.
- **`docs/wiki/Organizing-Game-Objects.md`:** o aviso do topo e as marcas de nome passam a dizer "a partir de `v0.15.0.0`". As frases sobre o que está ou não lançado saem; fica o que um teste mede: nenhum teste compila ou roda os exemplos da página.

## O que este veredito cobre

- O texto novo diz a partir de qual etiqueta cada recurso existe. Nenhuma frase de comportamento mudou.
- Nenhum arquivo de código, de CI ou de teste entra neste commit.

## O que este veredito não prova

- Não confere as etiquetas `v0.15.0.0` e `v0.19.0.0` na fonte. A revisão vale pelo texto do diff.
- A publicação de qualquer etiqueta exige check verde no commit exato (GL-50). Este commit não libera nada.

---

# Verdict: the phrases that said "not released" now say from which version they exist

Reviewed commit: 1651872b4d28e28fda08ca922906255d049edd37. Docs only. The main read the net diff against `origin/main`, four files under `docs/`: the portability matrix, the Draw 2D API page, the Home page and the game-objects guide. Each "not released" phrase now names the first tag that has the feature. No code changed, and the version tags were not checked at source.
