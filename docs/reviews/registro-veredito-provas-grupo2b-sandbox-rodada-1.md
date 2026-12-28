# Veredito: revisão do PR 404, trabalho `sandbox` do CI

Commit revisado: 814b6f4a28f80a8803de738f94214a314ae1b240

Veredito: REPROVADO

Revisão: primeira rodada sobre o trabalho `sandbox` do CI, camada N3 (GL-12), por agente que não é o autor. As duas rodadas anteriores deste PR olharam só o documento de provas, antes de o trabalho existir. Os critérios foram escritos antes da leitura do diff. Comparação com `origin/main` `a5064d67`.

Review: first round on the CI `sandbox` job, layer N3 (GL-12), by an agent that is not the author. The two earlier rounds of this PR looked only at the proof document, before the job existed. The criteria were written before reading the diff. Compared with `origin/main` `a5064d67`.

---

## A falha

**O trabalho novo instala ferramenta sem versão fixa (GL-04, "ferramentas fixas na onda").** Em `.github/workflows/ci.yml`, o passo "Instalar bubblewrap e liberar o namespace de usuario" faz `apt-get update` e `apt-get install -y bubblewrap qemu-utils` contra o arquivo vivo do Ubuntu. Uma atualização publicada no meio da onda entra sozinha e pode derrubar um trabalho que estava verde, que é o efeito que a lei proíbe. A série da distribuição não fixa a versão: nos logs das execuções `52357907099` e `52362970418` saíram `bubblewrap 0.9.0-1ubuntu0.3` e `qemu-utils 1:8.2.2+ds-0ubuntu1.20`, ambos já com revisões posteriores ao lançamento. O `ci.yml` não tem outro `apt-get` no executor, e o `gitleaks` foi fixado por versão e sha256 justamente para sair do apt do executor. Não há ordem do líder que cubra a instalação solta.

Conserto possível (inferência, não exigência): apontar o apt do trabalho para o instantâneo da onda (`ONDA_STAMP` de `tools/ci/wave-stamp.env`, como faz `tools/ci/env/ubuntu.sh`), ou fixar as duas versões. Manter a instalação solta só com ordem do líder.

## Critérios

| Critério | Resultado | Prova |
|---|---|---|
| 1. O trabalho não fica verde sem o grupo 2 inteiro | Passa | A conferência exige `N de N` com N maior que zero. Caso vermelho conferido no hospedeiro, com o GNU grep, sobre a saída com o `bwrap` simulado como ausente: o selftest sai 0 e a conferência sai 1. Linhas `15 de 16` e `0 de 0` também saem 1; `16 de 16` sai 0. O `final` exige `sandbox` quando a camada 1 roda. Limite já declarado no documento de provas: o controle de `reflink` só exerce onde o sistema de arquivos do hospedeiro o suporta. |
| 2. Nenhum portão enfraquecido | Passa | Contra `origin/main`, o `ci.yml` só ganha o trabalho e o nome dele em `needs` do `final`; `CAMADA1` e a tabela de tetos só ganham `sandbox`; o trabalho `leis` não voltou. `git merge-tree` com `a5064d67` sai sem conflito. |
| 3. Ferramentas fixas na onda (GL-04) | **Falha** | Acima. |
| 4. `sysctl` e segredos | Passa | Só no executor hospedado e descartável `ubuntu-24.04`; o `bwrap` é conferido logo depois; permissões do fluxo só de leitura; nenhuma expressão de entrada de terceiro dentro de `run:`. |
| 5. Status concluídos têm prova (GL-50) | Passa | `SANDBOX-SYMLINK-CONSUMER`: execução `52357907099`, commit `5a7947d7`, concluída com sucesso, `grupo 2: 16 controles OK (de 16; com bwrap)`; os arquivos de `tests/tools/armadilha` não mudam até a cabeça, e a execução `52362970418` da cabeça repete o resultado. `CONTIDO-PROVAS-POS-KILL`: `tools/contido_dentro.sh` é o mesmo de `be935b88` até a cabeça e até `a5064d67`; registros do hospedeiro com controle em 0 e os três mutantes em 1; os autotestes `contido_dentro_selftest_*` passam na execução `52362970418`. |
| 6. CI da cabeça | Registrado | Execução `52362970418` (`pull_request`), sucesso. |

O rótulo `ci-completo` não foi aplicado.

---

## English summary

**Verdict: REPROVADO** on head `814b6f4a`.

- One failure: the new `sandbox` job installs `bubblewrap` and `qemu-utils` with a floating `apt-get` from the live Ubuntu archive, so their versions can change during the wave (GL-04, tools fixed per wave). No leader order covers it.
- Everything else passes: the job cannot go green without group 2 running whole (red case checked), no gate is weakened, the `sysctl` stays on the disposable runner, and both concluded rows have evidence.
- Head CI run `52362970418` succeeded. The `ci-completo` label was not applied.
