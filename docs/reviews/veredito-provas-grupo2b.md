# Veredito: revisão do PR 404, trabalho `sandbox` do CI, rodada 2

Commit revisado: cbf4ae903574bc341361812e1d25c7259a757264

Veredito: APROVADO

Revisão: rodada 2 e última sobre o trabalho `sandbox` do CI, camada N3 (GL-12), por agente que não é o autor. O líder confirmou em 28/12/2026 que esta rodada vale para o trabalho novo (informado pelo coordenador da sessão). Mesmos critérios da rodada 1, só sobre o que mudou desde o commit revisado nela, `814b6f4a`. A rodada 1 está em `registro-veredito-provas-grupo2b-sandbox-rodada-1.md`.

Review: round 2, the last, on the CI `sandbox` job, layer N3 (GL-12), by an agent that is not the author. The leader confirmed on 2026-12-28 that this round applies to the new job (relayed by the session coordinator). Same criteria as round 1, only on what changed since its reviewed commit, `814b6f4a`.

---

## O que mudou

`.github/workflows/ci.yml` (o passo de instalação do trabalho `sandbox`), uma frase em `docs/reviews/provas-grupo2-2612.md` e a troca de nome do veredito da rodada 1.

## Critérios

| Critério | Resultado | Prova |
|---|---|---|
| 3. Ferramentas fixas na onda (GL-04), a falha da rodada 1 | Passa | O apt do passo só enxerga o instantâneo `ONDA_STAMP` (`Dir::Etc::sourceparts=-`), e uma guarda reprova antes de instalar se algum endereço sair dele ou se a lista vier vazia. Caso vermelho conferido no hospedeiro com a expressão da guarda: endereço do arquivo vivo reprova, outro instante reprova, lista vazia reprova, só instantâneo passa. No trabalho `162013030080` da cabeça, `bubblewrap 0.9.0-1ubuntu0.3` e `qemu-utils 1:8.2.2+ds-0ubuntu1.18` vieram de `snapshot.ubuntu.com/ubuntu/20261127T000000Z`. Alcance da prova: a guarda vê o que o apt baixa; o que já vem na imagem do executor segue a imagem. |
| 1. O trabalho não fica verde sem o grupo 2 inteiro | Passa | A conferência não mudou. No mesmo trabalho: `grupo 2: 16 controles OK (de 16; com bwrap)`. |
| 2. Nenhum portão enfraquecido | Passa | O delta só toca a instalação. `git merge-tree` com `origin/main` `77b9ffb8` sai sem conflito. |
| 4. `sysctl` e segredos | Passa | Sem mudança no `sysctl` nem nas permissões; as fontes usam a chave do arquivo do Ubuntu (`signed-by`). |
| 5. Status concluídos têm prova (GL-50) | Passa | `tests/tools/armadilha` e `tools/contido_dentro.sh` não mudam desde o que foi medido; a frase nova diz que a execução citada é anterior ao instantâneo, e o trabalho da cabeça repete 16 de 16 já com ele. |
| 6. CI da cabeça | Registrado | Execução `52378355386`: o trabalho `sandbox` concluiu com sucesso; os demais ainda rodavam quando este veredito foi escrito. A trava de mescla exige a rodada inteira verde na cabeça. |

---

## English summary

**Verdict: APROVADO** on head `cbf4ae90`.

- Round 1's failure is fixed: the job's apt sees only the wave snapshot, a guard fails on any other address or an empty list (red cases checked), and the head job installed both tools from the snapshot.
- Nothing else is affected: group 2 ran 16 of 16 on this head, no gate is weakened, and the concluded rows keep their evidence.
- Run `52378355386`: the `sandbox` job succeeded; the other jobs were still running when this was written.
