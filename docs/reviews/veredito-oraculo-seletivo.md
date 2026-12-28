# Veredito: revisão do PR 419, relatório do oráculo de camadas em envio só de texto

Commit revisado: e973291c045ac959cc5e4ad94cdfbb6b37498224

Veredito: APROVADO

Rodada 1 (GL-12), camada N3 (script de CI). Sem-fatia: conserto de defeito do CI. Critério escrito antes da leitura do diff: o passo só pula quando o build foi pulado, a `lista.txt` existe e não traz a linha exata `layers_oracle_test`; bloco de relatório vazio continua reprovando (GL-40); só publica quando houve relatório; nenhum portão enfraquecido; gêmeos cobertos.

## Conferido

Só `.github/workflows/ci.yml` muda (a sonda `f8d61365` e o seu desfazer `e973291c` se anulam: a árvore é a mesma de `b38d2024`).

Script do passo extraído do `ci.yml` e executado em casos simulados:

| Caso | rc |
|---|---|
| sem build, lista sem o oráculo (só o `layers_oracle_selftest`) | 0, pula com mensagem, sem publicar |
| sem build, lista vazia | 0, pula com mensagem |
| sem build, lista com o oráculo, log sem o bloco | 1 |
| sem build, sem lista, log sem o bloco | 1 |
| com build, log sem o bloco | 1 |
| build falhou, sem log | 1 |

- A rodada `52371239859` (envio só de texto) mostrou o pulo no Fedora compartilhado e no CachyOS, com a rodada verde.
- `rotulos_fora` só tem `so_rodada_completa` e `ferramenta_ci`, e `layers_oracle_test` tem o rótulo `consume`: ele não sai da seleção por rótulo.
- Gêmeos: `linux-camada2` usa a mesma âncora; `clang` e `windows-debug` não rodam em `so_texto`.
- A junção com o `main` `a5064d67` não tem conflito; o `main` só mudou `docs/`.

## O que este veredito não prova

O merge continua exigindo o CI verde do commit de cabeça (GL-50).

---

# Verdict: review of PR 419, layer oracle report on a text-only send

Verdict in English: APPROVED (round 1, GL-12, layer N3), covering `e973291c`. No slice: CI defect fix.

The step skips only when the build was skipped, the selection list exists and does not hold the exact name `layers_oracle_test`. An empty report block still fails, publishing runs only when a report was generated, and no gate is weakened. Six simulated cases of the real step script behaved as required, the text-only run `52371239859` showed the skip on both affected Linux systems, and the merge with `main` is clean. Merging still requires a green CI on the head commit (GL-50).

Reviewer: review agent, not the author of this code. Nothing was merged, tagged or published.
