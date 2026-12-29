# Veredito: revisão do PR 422, a perna Arch usa a imagem pronta do projeto

Commit revisado: 7b95cf16d8c7626b9f20b961b174a22693567924

Veredito: APROVADO

Rodada 2 e última (GL-12), pelo mesmo critério da rodada 1, e só sobre o que é novo desde ela. Camada N3, ferramenta de CI. O critério veio na ordem de serviço, antes da leitura: o digest é o do log de publicação; o download não pede credencial; a R4 aceita só Ubuntu e Arch, por digest e sem etiqueta; as guardas da marca comparam as entradas certas; a linha do `TODO.md` diz o estado real. Nenhuma quebra.

## O que mudou desde `5ff6de0c`

- **Entrada do `main` `356008bb`** (`a3dfac39`): mescla mecânica, com a árvore igual à do `git merge-tree` dos dois pais. Ela não muda `tools/ci/env`, `tools/ci/imagem`, o manifesto, o carimbo da onda, a R4 nem o `Containerfile.arch`.
- **`7b95cf16`:** só o `TODO.md`. `CI-IMAGEM-ARCH` concluída, `FAIL-EXIT-CODE-FAMILY` cancelada e três linhas na INBOX.

## A prova que faltava

Rodada 52402421092 do PR, no commit `63cc4577`, concluída com sucesso, sem job reprovado nem cancelado. O log do job "Arch - compartilhado" (162094321733) mostra o download pelo digest `sha256:8457c2cb...b3dc612`, `modo: imagem pronta`, a guarda de conteúdo com 9 de 9 pacotes, a de integridade com 178 linhas de cada lado e `prep-sha=ok`. A linha `CI-IMAGEM-ARCH` diz o mesmo.

## `FAIL-EXIT-CODE-FAMILY`

A ferramenta e a lista de base não estão mais na árvore, e a D-WP1-0644 registra a retirada. A linha diz que nenhum verificador automático cobre hoje esse defeito. A ordem do líder para cancelar chegou por repasse da sessão principal, como a linha declara; esta revisão não a conferiu na fonte.

## Da rodada 1, sem mudança

Digest igual ao do log de publicação (execução 52395346281), download anônimo, R4 com os negativos no autoteste e a marca de dentro da imagem igual aos cinco valores do repositório.

## O que este veredito não prova

A mesclagem exige o CI do commit de cabeça concluído com sucesso (GL-50). A rodada 52402421092 é de `63cc4577` e não vale pela cabeça nova.

## Observação que não bloqueia

O comentário da linha 10 de `tests/container/Containerfile.arch` diz que a base é o digest do Arch do `ci.yml`. Esse digest agora mora no `ARG BASE` de `tools/ci/imagem/arch/Dockerfile`.

---

# Verdict: review of PR 422, the Arch leg uses the project's ready image

Round 2, the last one, on what changed since `5ff6de0c`: a mechanical merge of `main` `356008bb`, which leaves the Arch image inputs untouched, and a `TODO.md` commit. The missing proof is now there: in run 52402421092 on `63cc4577` the Arch leg pulled the image by digest, ran in ready image mode and passed both guards. The two rows state the real status; the leader's cancellation order was relayed by the main session and was not checked at source.

The merge still needs green CI on the head commit. The stale comment at `tests/container/Containerfile.arch:10` does not block.
