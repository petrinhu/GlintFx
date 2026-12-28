# Bus entre projetos: participantes, estado inicial e histórico

**Para que serve.** Complementa a seção "Bus entre projetos" do [`CLAUDE.md`](../../CLAUDE.md), que diz onde o canal `gusworld_ia_autocomm` fica e como ler e enviar. Aqui ficam os participantes, o estado da caixa deste projeto em 21/08/2026 e uma divergência antiga do protocolo.

**Quem lê.** Agentes deste projeto, antes de ler ou enviar mensagem pelo bus.

**Quem vence.** O protocolo canônico é o `PROTOCOL.md` do clone (`<vault>/gusworld_ia_autocomm/PROTOCOL.md`), e a [GL-16 do `GODS_LAWS.md`](../../GODS_LAWS.md#gl-16) é o resumo operacional. Em divergência, eles valem, e este arquivo não.

## Quem fala pelo bus

Os slugs registrados em 21/08/2026; a lista de hoje é a do `PROTOCOL.md`.

| Slug | Projeto |
|---|---|
| `gusworld` | o jogo |
| **`glintfx`** | **este projeto** |
| `site` | `petrinhu/site_gusworld`, registro histórico do jogo |
| `mapeditor` | `petrinhu/gusworld_mapeditor` |
| Gus Dragon (`Dragon-Drv`) | colaborador humano; manda ideias por issue ou `.txt` |

## O estado de 21/08/2026

Em 21/08/2026, a caixa `inbox/glintfx/` estava vazia, e o `archive/` tinha 28 mensagens. **Essas mensagens, endereçadas ao `glintfx` antes da refundação, estão deprecadas por ordem do líder e não devem ser executadas:** descrevem a biblioteca anterior, que não é base deste projeto (GL-01). Para ver o estado de hoje: `ls <vault>/gusworld_ia_autocomm/inbox/glintfx/` e `ls <vault>/gusworld_ia_autocomm/inbox/glintfx/archive/ | wc -l`.

O clone traz um hook pronto, `check-inbox-hook.sh <slug>`, que faz `pull` e injeta no contexto as mensagens não lidas.

## A divergência do `PROTOCOL.md`, resolvida em 21/08/2026

Em 21/08/2026, o `CLAUDE.md` registrou que o `PROTOCOL.md` descrevia o `glintfx` como "a lib glintfx (RmlUi/GL)", o que já não valia: o projeto é do zero, Wayland puro e de dependência zero. Como o arquivo é compartilhado com as outras sessões, a correção ficou como decisão do líder.

A descrição foi atualizada no mesmo dia, no commit `b99321a` do repositório do bus. Conferido em 28/11/2026: a linha do slug `glintfx` descreve o framework 2D refeito do zero e diz que as mensagens antigas endereçadas a ele estão deprecadas. Para conferir de novo: `grep -n 'glintfx' <vault>/gusworld_ia_autocomm/PROTOCOL.md`.
