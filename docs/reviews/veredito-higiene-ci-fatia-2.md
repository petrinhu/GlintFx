# Veredito: higiene do CI, fatia 2 (F5 a F9, G2 e G3)

Commit revisado: f7f30406910f6deb45f1f5eba40d429ae63d37eb

Veredito: APROVADO

Revisão: rodada 2 (GL-12), a última, por dois agentes que não são o autor: um das camadas do CI, um de segurança. A rodada 1 leu `4aaa6ab8..e4e04591`, e os dois reprovaram, com dois achados cada. A rodada 2 leu `e4e04591..f7f30406`, com critério fechado, e os dois aprovaram.

Review: round 2 (GL-12), the last one, by two agents that are not the author: one for the CI layers, one for security. Round 1 read `4aaa6ab8..e4e04591`, and both failed it, with two findings each. Round 2 read `e4e04591..f7f30406` against a closed criterion, and both approved it.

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
4. **Sem regressão** nos critérios da rodada 1. Os autotestes das camadas (93), do reuso (107), do verde completo (47), da paridade (74), dos sistemas (21) e da independência de passos (97) passaram.

## Risco que fica aberto

Um PR cuja base é outro ramo deste repositório, com o `ci.yml` adulterado nessa base, poderia plantar uma marca de reuso. Gravidade baixa: exige escrita no repositório, que hoje só o administrador tem. Reabrir quando outra pessoa, um robô ou uma credencial ganhar escrita.

## O que não foi provado

- Nada rodou no servidor. A primeira execução real é a do PR, e o primeiro reuso real só aparece depois de uma rodada verde com este código.
- O Windows, a concorrência e a âncora YAML foram conferidos só por leitura.
- Não houve compilação nem execução da suíte completa pela revisão.
- A confirmação dos textos de lei pelo líder foi informada pela sessão principal; esta revisão conferiu só o conteúdo.

## Round 1 findings and limits (English)

All four findings are closed. Layers: a change made only of Windows tests now runs the whole suite of the Fedora Debug leg instead of failing on an empty list, and a selector error still fails; the `final` job now fails a complete pull request with everything skipped, and a `fecha-parte` one that ran only layer 1. Security: the reuse on `main` now checks that the source run tested the same tree, so a planted marker is refused; a status text change on the other side of a merge is now seen, and its text tests run. The amended texts of GL-04 and GL-18 match the workflow.

**Open risk:** a pull request whose base is another branch of this repository, with a tampered `ci.yml` in that base, could plant a reuse marker. Low severity: it needs write access, which only the administrator has today. Reopen when another person, a bot or a credential gains write access.

**Not proven:** nothing ran on the server; Windows, concurrency and the YAML anchor were checked by reading only; the review did no build and no full test run. The leader's confirmation of the law texts was reported by the main session, not checked here.
