# Veredito: higiene do CI, fatia 2 (F5 a F9, G2 e G3)

Commit revisado: b90ce456dfeefa43659aa7611e7abb2d0f787f44

Veredito: APROVADO

Revisão: duas rodadas (GL-12), por dois agentes que não são o autor: um das camadas do CI, um de segurança. A rodada 1 leu `4aaa6ab8..e4e04591`, e os dois reprovaram, com dois achados cada. A rodada 2 leu `e4e04591..f7f30406`, com critério fechado, e os dois aprovaram. Depois, o revisor das camadas fez uma conferência extra só de `f2246aed..b90ce456`, descrita abaixo.

Review: two rounds (GL-12), by two agents that are not the author: one for the CI layers, one for security. Round 1 read `4aaa6ab8..e4e04591`, and both failed it, with two findings each. Round 2 read `e4e04591..f7f30406` against a closed criterion, and both approved it. The layers reviewer then made an extra check of `f2246aed..b90ce456` only, described below.

## Achados da rodada 1

| Achado | Estado | Como foi conferido |
|---|---|---|
| Camadas, 1: PR só com teste de Windows dava lista vazia e deixava o Debug do Fedora vermelho | FECHADO | A função real do `preci.sh`, com o seletor real e um ctest falso: a lista vazia chama a suíte da perna (648 testes), e uma falha do ctest reprova. Erro do seletor reprova. |
| Camadas, 2: o trabalho `final` aprovava PR completo com tudo pulado, e `fecha-parte` só com a camada 1 | FECHADO | A função real do `ci_camadas.py`: os dois casos reprovam, e os PRs corretos de cada modo passam. |
| Segurança, D1: o reuso no `main` não conferia se a rodada de origem testou a mesma árvore | FECHADO | Script real, git real e API falsa: a marca plantada é recusada nas duas camadas. |
| Segurança, D2: mudança no texto de status, do outro lado de uma mescla, não era vista | FECHADO | Mesmo método: a mudança aparece, e os testes de texto rodam. |

## Critérios da rodada 2

1. **Camadas.** Em 13 casos de envio, os trabalhos que rodam são os da tabela do `ci_camadas.py`. O que a fatia pula roda no `main` ou no PR que fecha a parte.
2. **Reuso.** Commit de origem ausente, outra árvore, clone raso sem o commit, mescla com squash, PR atrás do `main` e erro da API rodam tudo.
3. **Leis.** Os textos da GL-04 (camadas e pernas estáticas) e da GL-18 (reuso e os dois rótulos) descrevem o que o `ci.yml` faz. Uma linha mais antiga da GL-18 ainda diz que `ci-completo` fecha a parte; vale a emenda de 27/12/2026.
4. **Sem regressão** nos critérios da rodada 1, salvo a paridade da medida, que as duas rodadas só leram (ver a conferência extra). Os autotestes das camadas (93), do reuso (107), do verde completo (47), da paridade (74), dos sistemas (21) e da independência de passos (97) passaram.

## Conferência extra

O líder autorizou, em 27/12/2026, uma exceção única ao limite de duas rodadas, verbatim: *"Autorizar só esta (Recomendado)"* (informado pela sessão principal).

- **Defeito.** A rodada completa 52187524915, no servidor, reprovou na paridade da medida: a segunda chamada de `args-per-system` não passava a camada. As duas rodadas da revisão tinham só lido esse caminho, e o veredito anterior não dizia isso.
- **Consertos.** A chamada passa a camada. Erro nos dois passos da medida não some mais atrás do `tee`. O reuso não traz mais a lista do Windows da rodada de origem, que taparia a falta da lista atual. O `check_ci_systems_source.py` cobra os três.
- **O que foi executado.** Os blocos `run:` reais do trabalho de paridade, com os artefatos reais das rodadas 52187524915 (completa) e 52187525521 (fatia), e os downloads imitados. Passam: completo, `fecha-parte` (com os artefatos da completa), fatia e `main` com a camada 1 reaproveitada de uma fatia. Reprovam: sem a lista ou a medida do Windows, e sem a medida do Ubuntu. O `ci.yml` anterior repete o erro do servidor, e as regras novas o reprovam.

## Riscos que ficam abertos

**Reuso com origem completa, para a fatia 3.** Se a rodada de origem rodou as duas camadas e a camada 2 roda de novo no `main`, a falta da medida do Windows ou do Ubuntu, ou da lista do Ubuntu, passa: a cópia da origem ocupa o lugar. Risco baixo: exige que a marca da camada 2 não seja achada e que o artefato suma com o trabalho verde, e a árvore é a mesma. Conserto: apagar da pasta da origem os sistemas da camada 2 antes de baixar os desta rodada.

**Marca plantada por outra base.** Um PR cuja base é outro ramo deste repositório, com o `ci.yml` adulterado nessa base, poderia plantar uma marca de reuso. Gravidade baixa: exige escrita no repositório, que hoje só o administrador tem. Reabrir quando outra pessoa, um robô ou uma credencial ganhar escrita.

## O que não foi provado

- Os consertos da conferência extra não rodaram no servidor. O commit `f2246aed` rodou: a fatia (52187525521) ficou verde; na completa (52187524915), as pernas de teste ficaram verdes, e a paridade reprovou pelo defeito acima.
- Na rodada completa também falharam os dois geradores de pacotes (Fedora e CachyOS), que só rodam em disparo manual. Esta fatia não mudou esses trabalhos, e os dois já falhavam em disparos anteriores.
- Nenhum reuso real aconteceu ainda, nem o download de artefato de outra rodada.
- O cancelamento de rodadas foi conferido só por leitura.
- Não houve compilação nem execução da suíte completa pela revisão.
- A confirmação dos textos de lei pelo líder foi informada pela sessão principal; esta revisão conferiu só o conteúdo.

## Round 1 findings and limits (English)

All four findings are closed. Layers: a change made only of Windows tests now runs the whole suite of the Fedora Debug leg instead of failing on an empty list, and a selector error still fails; the `final` job now fails a complete pull request with everything skipped, and a `fecha-parte` one that ran only layer 1. Security: the reuse on `main` now checks that the source run tested the same tree, so a planted marker is refused; a status text change on the other side of a merge is now seen, and its text tests run. The amended texts of GL-04 and GL-18 match the workflow.

**Extra check:** on 27/12/2026 the leader authorised a one-off exception to the two-round limit, verbatim *"Autorizar só esta (Recomendado)"* (reported by the main session). The complete run 52187524915 failed in the measured parity step: the second `args-per-system` call did not pass the layer. Both rounds had only read that path, and the earlier verdict did not say so. The call now passes the layer, an error in the two measured steps is no longer hidden by `tee`, and the reuse no longer brings the Windows list of the source run; `check_ci_systems_source.py` enforces all three. The real `run:` blocks were executed with the real artifacts of that run and of the slice run 52187525521, with the downloads imitated: complete, `fecha-parte` (with the artifacts of the complete run), slice and `main` reusing layer 1 of a slice pass; a missing Windows list, Windows measure or Ubuntu measure fails.

**Open risk, for slice 3:** when the source run executed both layers and layer 2 runs again on `main`, a missing Windows or Ubuntu measure, or a missing Ubuntu list, passes, because the copy of the source run takes its place. Low risk: it needs the layer 2 marker not to be found and the artifact to vanish from a green job, and the tree is the same.

**Open risk:** a pull request whose base is another branch of this repository, with a tampered `ci.yml` in that base, could plant a reuse marker. Low severity: it needs write access, which only the administrator has today. Reopen when another person, a bot or a credential gains write access.

**Not proven:** the fixes of the extra check did not run on the server; no real reuse, nor a download from another run, has happened yet; run cancellation was checked by reading only. In the complete run the two package generators also failed; this slice did not change them, and both had failed in earlier manual runs. The review did no build and no full test run. The leader's confirmation of the law texts was reported by the main session, not checked here.
