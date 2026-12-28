# Veredito: revisão do PR 403, imagem pronta do Arch (CI-IMAGEM-ARCH)

Commit revisado: 0f4e2e7477abb1a9c63621561e462dacb8652529

Veredito: REPROVADO

Rodada 1 (GL-12) sobre o conteúdo com o modo imagem pronta, que a revisão anterior (162335b9, no ramo `w9c-revisao-arch-2712`) não viu. Camada N3, com o eixo de segurança. Critério escrito antes de abrir o diff, em 28/12/2026 às 14:15: (C1) marca velha, parcial, vazia ou ilegível reprova, contou zero reprova, e sem marca vale o caminho antigo; (C2) o resolvedor limita a espera, mantém a ordem, propaga falha e não afrouxa conferência; (C3) os controles do workflow reprovam pelo motivo certo, sem publicação ou permissão nova; (C4) portões verdes e textos fiéis ao que o código faz; (C5) nenhum risco de cadeia de suprimento introduzido; (C6) commits na forma da GL-21.

## Quebra do critério (uma): a guarda 3 confere um sentido só (C1, C4)

`tools/ci/env/arch.sh`, guarda 3. O comentário diz que a lista gravada e a instalada "batem nos dois sentidos", e a mensagem de sucesso diz que "batem". A guarda chama `check_wave_manifest.py` uma vez, e a função `comparar` dele percorre só o manifesto (aqui, a lista gravada). Pacote instalado a mais, ou lista gravada incompleta, passa.

Medido com o `arch.sh` deste commit, numa cópia em `.trabalho/tmp/`, com `pacman`, `cc`, `c++` e `cmake` simulados (sem contêiner; o caminho da marca e o da lista trocados por caminhos da cópia):

| Caso | rc | Esperado |
|---|---|---|
| marca e listas íntegras | 0, sem chamada de instalação | passa |
| um pacote a mais instalado | **0**, imprime "gravada (9 linhas) e instalada (10 linhas) batem" | reprovar |
| lista gravada truncada em 1 linha | **0**, imprime "gravada (1 linhas) e instalada (9 linhas) batem" | reprovar |
| pacote da linha de instalação ausente | 1 | reprovar |
| marca velha, parcial ou vazia | 1 | reprovar |
| lista gravada ausente | 1 | reprovar |
| sem marca | 0, chama a instalação | caminho antigo |

Conserto sugerido: chamar a conferência também no sentido contrário (`--manifesto "$lista_viva" --instalado-fixture /etc/glintfx-ci/pacman-arch.txt`), como o job `comparar` já faz, e acrescentar ao `ci-imagem-arch.yml` um controle vermelho com pacote a mais ou lista truncada. Hoje a guarda 3 não tem controle vermelho (GL-40).

## O que passou

- Marca: os cinco campos e as cinco comparações falham fechado; sem marca, o diff só envolve o caminho antigo num `if`.
- `resolve_fontes.py`: `--selftest` com 44 controles, 0 falhas; somas, assinaturas, `--conferir` e `timeout-minutes` intactos; a run 52048196163 (162335b9) concluiu `construir` e `comparar` em verde.
- Workflow: publicação continua só em push ao `main`; nenhuma permissão, segredo ou `--privileged` novo; os controles rodam com `--network=none`.
- Autotestes locais de `check_wave_manifest.py`, `check_ci_system_uniformity.py` e `check_ci_timeouts.py` com rc 0 (o terceiro declara 1 controle pulado, `arvore_real`); `bash -n` do `arch.sh` limpo.
- D-WP1-0613 recebeu a ratificação do líder de 28/12/2026, repassada pelo main. A pergunta trata só da correção de tempo, não do modo imagem pronta.

## Fora do critério, para quem mescla

A descrição do PR 403 não fala do modo imagem pronta nem dos controles novos. O CI do commit final não foi esperado, e a etiqueta `ci-completo` não foi aplicada, porque o veredito é REPROVADO.

---

# Verdict: review of PR 403, prebuilt Arch image (CI-IMAGEM-ARCH)

Verdict in English: REJECTED (round 1, GL-12), one break of the written criterion.

Guard 3 in `tools/ci/env/arch.sh` claims the recorded and installed package lists match in both directions, but it calls `check_wave_manifest.py` once, which only walks the recorded list. Measured with the real script and simulated `pacman`: an extra installed package and a recorded list truncated to one line both exit 0 and print "match". Suggested fix: also run the check the other way round, as the `comparar` job does, and add a red control for it in `ci-imagem-arch.yml`.

Everything else in the criterion passed: stale, partial or empty marks fail; no mark keeps the old path; the resolver selftest has 44 controls and 0 failures; no lock, signature, timeout or permission was relaxed; publishing still happens only on a push to `main`. D-WP1-0613 now records the leader's ratification of 28/12/2026, which covers the timing fix only.

Reviewer: security review agent, not an author of this code. Nothing was merged, tagged or published.
