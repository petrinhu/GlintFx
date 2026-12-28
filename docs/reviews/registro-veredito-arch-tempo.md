# Veredito: revisão do PR 403, imagem pronta do Arch (CI-IMAGEM-ARCH)

Commit revisado: 922aae69a1a6cae524e0a9bb58584d0a879cf068

Veredito: APROVADO

Rodada 2 e última (GL-12), pelo mesmo critério da rodada 1, escrito em 28/12/2026 às 14:15, e só sobre o que é novo desde ela: `68ce6135` (controle vermelho) e `922aae69` (guarda 3 nos dois sentidos).

## A quebra da rodada 1 está fechada

A guarda 3 de `tools/ci/env/arch.sh` agora chama `check_wave_manifest.py` uma vez em cada sentido e sai com rc 1 e `FALHOU: guarda de integridade` quando qualquer um diverge.

Medido com o `arch.sh` de `922aae69`, numa cópia em `.trabalho/tmp/`, com `pacman`, `cc`, `c++` e `cmake` simulados:

| Caso | rc |
|---|---|
| marca e listas íntegras | 0, sem chamada de instalação |
| um pacote a mais instalado | 1, guarda 3 |
| lista gravada truncada em 1 linha | 1, guarda 3 |
| lista gravada sem a primeira linha (o controle do workflow) | 1, guarda 3 |
| lista gravada ausente | 1, guarda 3 |
| versão de um pacote trocada | 1, guarda 3 |
| pacote da linha de instalação ausente | 1, guarda 2 |
| marca velha, parcial ou vazia | 1, guarda 1 |
| sem marca | 0, chama a instalação |

O controle novo do `ci-imagem-arch.yml` confere que a lista foi de fato encurtada, exige rc diferente de 0 e a mensagem da guarda 3. Ele não acrescenta permissão, segredo nem rede.

Autotestes de `check_wave_manifest.py` e `check_ci_system_uniformity.py`, `check_wave_manifest.py --piso`, `bash -n` do `arch.sh` e a leitura do YAML: rc 0.

## O que este veredito não prova

O controle em contêiner, com a imagem real, só roda no CI: a execução `ci-imagem-arch` da cabeça final é a prova, e o merge continua exigindo o CI verde do commit exato (GL-50). A descrição do PR 403 ainda não fala do modo imagem pronta; fica para quem mescla.

---

# Verdict: review of PR 403, prebuilt Arch image (CI-IMAGEM-ARCH)

Verdict in English: APPROVED (round 2 of 2, GL-12), covering `922aae69`.

The round 1 break is fixed: guard 3 now checks both directions and exits 1 with its own message. Measured with the real script and simulated `pacman`: an extra package, a truncated or missing recorded list and a changed version all fail; the intact case passes; stale, partial or empty marks fail; no mark keeps the old path. The new red control in `ci-imagem-arch.yml` adds no permission, secret or network.

Not proven here: the control against the real image runs only in CI, and merging still requires a green CI on the exact commit (GL-50). The PR body does not yet describe the ready-image mode.

Reviewer: security review agent, not an author of this code. Nothing was merged, tagged or published.
