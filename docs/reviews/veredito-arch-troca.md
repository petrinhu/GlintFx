# Veredito: revisão do PR 422, a perna Arch usa a imagem pronta do projeto

Commit revisado: 5ff6de0c149599699ef8fbdff18d5f6a9788dfde

Veredito: APROVADO

Rodada 1 (GL-12). Camada N3, ferramenta de CI: leitura pela correção e casos vermelhos conferidos. O critério veio na ordem de serviço, antes da leitura: o digest é o do log de publicação; o download não pede credencial; a R4 aceita só Ubuntu e Arch, por digest e sem etiqueta; as guardas da marca comparam as entradas certas; a linha do `TODO.md` diz o estado real. Nenhuma quebra.

## O que foi medido

- **Digest:** `sha256:8457c2cb...b3dc612` é o que o log do job de publicação (162087469167, execução 52395346281, `push` no `main`, `cc42bad3`, verde) imprime para `glintfx-ci-arch`.
- **Sem credencial:** com o token anônimo do ghcr.io, o manifesto e as camadas pequenas baixaram, e a soma de cada um bate com o digest pedido. O manifesto da cópia das fontes também respondeu 200.
- **R4:** o `--selftest` e a conferência da árvore saem com rc 0. Os negativos (CachyOS, pacote das fontes, etiqueta, digest de 63 dígitos, `ghcr.io` em `run`) fazem parte do autoteste.
- **Guardas:** a marca lida de dentro da imagem publicada bate com os cinco valores deste commit: `ONDA_STAMP`, a base do Dockerfile e os sha256 do Dockerfile, do `arch.sh` e do manifesto da onda.
- **Outros portões que leem o `ci.yml`:** cobertura de dependências e uniformidade entre sistemas, rc 0.
- **A perna roda neste PR:** ele tem o rótulo `fecha-parte`, que liga a camada 2.
- **`TODO.md`:** a linha `CI-IMAGEM-ARCH` está em "Pendente verificação" e nomeia o que falta.

## O que este veredito não prova, e a mesclagem depende disso

Nenhuma execução mostrou ainda o job "Arch - compartilhado" usando a imagem. Falta o log dele, num CI deste PR, com `modo: imagem pronta`, as linhas de sucesso das guardas de conteúdo e de integridade, `prep-sha=ok`, e o job e o CI concluídos com sucesso no commit de cabeça (GL-50).

Depois dessa prova, a linha do `TODO.md` ainda precisa passar a concluída (L-78). Essa mudança fica fora de `docs/reviews/`, então este veredito deixa de cobrir a cabeça e precisa ser atualizado sobre o commit novo.

## Observação que não bloqueia

O comentário da linha 10 de `tests/container/Containerfile.arch` diz que a base é o digest do Arch do `ci.yml`. Com esta troca, esse digest mora no `ARG BASE` de `tools/ci/imagem/arch/Dockerfile`. É só comentário.

---

# Verdict: review of PR 422, the Arch leg uses the project's ready image

Round 1 (GL-12), CI tooling layer. The published digest matches the publishing run log, the image pulls anonymously, rule R4 accepts only the Ubuntu and Arch images by digest, the mark inside the published image matches the five inputs of this commit, and the `TODO.md` row states the real status. No break of the criteria.

Not proven here, and the merge depends on it: the "Arch - compartilhado" job log showing `modo: imagem pronta` with both guards passing, and green CI on the head commit. Marking the row concluded afterwards changes a file outside `docs/reviews/`, so this verdict must then be updated. The stale comment at `tests/container/Containerfile.arch:10` does not block.
