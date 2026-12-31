# Veredito: revisão da conferência dos identificadores internos nos cabeçalhos públicos (HEADER-INTERNAL-IDS, rodada 2)

Commit revisado: afe0534c04d2a56c14a94f80599d7c0a651a2509

Veredito: APROVADO

Revisão do main (a revisão é do main desde 29/12). Este arquivo só grava o parecer dele.

## O que o main conferiu

1. Conferência independente: 80 arquivos de `include/` mudaram, e só comentários mudaram. A saída do pré-processador sem comentários é igual à de antes.
2. Ressalva (a), aceita: em `include/glintfx/core/log/field.hpp` a cláusula "once CL-3 lands" saiu, porque a condição já está satisfeita (`core/log/event.hpp` documenta a regra). Confirmado no commit revisado: o texto não existe mais no arquivo.
3. Ressalva (b), aceita com ponto aberto: a troca para "angle, time and cadence impact notes" e a atribuição ao backlog em `include/glintfx/gfss/token.hpp` (linhas 46 e 74 no commit revisado) não têm fonte no repositório. O main aceitou o texto, mas registra que a fonte não existe aqui. Este veredito não resolve esse ponto.

## O que fica fora deste item

O item `HEADER-INTERNAL-IDS` NÃO está concluído. Ficam fora desta rodada:

- Os textos de `static_assert` (mensagens de falha como "CORE-LOG CL-2" e "GL-19/GL-26") ainda citam identificadores internos.
- `include/glintfx/draw2d/renderer_2d.hpp` ainda cita decisões internas (`D-WP1-`, `D-W8-`, `R2D-TEXTURE`, `GODS_LAWS.md GL-19`) em vários comentários.
- O portão que impede a volta dos identificadores não foi escrito, e portanto não foi provado vermelho.

Medido em 31/12/2026 pelo padrão largo (`R2D-`, `D-W`, `D-WP`, `GL-NN`, `L-NN`, `CL-N`, `W9-` e parecidos) sobre `include/`: 69 linhas em 13 arquivos ainda contêm algum desses padrões, entre eles `core/color.hpp`, `core/err.hpp`, `core/fixed_step.hpp`, `core/log/event.hpp`, `core/log/field.hpp`, `core/log/value.hpp`, `core/rng/impl/xoshiro_state.hpp`, `core/rng/pcg32.hpp`, `core/rng/splitmix64.hpp`, `draw2d/renderer_2d.hpp`, `gfui/node_view.hpp`, `platform/loop/loop.hpp` e `platform/window/window.hpp`. Parte desses casos está nos `static_assert` acima; a contagem exata de cada caso não foi feita por este parecer.

## Decisão de status

No `TODO.md`, a linha `HEADER-INTERNAL-IDS` passa a 🟡 Parcial, com o que falta escrito na coluna `Estado Auditado`. Ela só vira ✅ quando o `Pronto quando` da descrição técnica inteiro estiver cumprido.

---

# Verdict: review of the internal identifiers in the public headers, round 2

Reviewed commit: `afe0534c04d2a56c14a94f80599d7c0a651a2509`. Verdict: APROVADO, by the main thread, with two reservations.

The main thread accepted the commit with two notes. (a) The "once CL-3 lands" clause was removed from `core/log/field.hpp`, because its condition is already met (`core/log/event.hpp` documents the rule). (b) The new wording "angle, time and cadence impact notes" and the backlog attribution in `gfss/token.hpp` have no source in the repository; this stays an open point, and this verdict does not close it. An independent check found 80 changed files in `include/`, comments only: preprocessor output without comments is unchanged.

The item `HEADER-INTERNAL-IDS` is NOT complete. Left out of this round: the `static_assert` message texts, `draw2d/renderer_2d.hpp`, and the gate that stops the identifiers from coming back (not written, not proven red). Measured on 31/12/2026: 69 lines in 13 files of `include/` still match the wide pattern. The `TODO.md` row moves to 🟡 Parcial.

Sem-fatia: entrega parcial de comentários, item segue aberto
