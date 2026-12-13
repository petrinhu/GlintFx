# Documentation index

This folder holds the documents of the GlintFx repository. Each group is named after who reads it.

## For users of GlintFx

These documents are for the people who build against GlintFx. Their paths are stable: headers and the wiki link to them.

- [`api-conventions.md`](api-conventions.md): public API conventions and their rules.
- [`game-objects-guide.md`](game-objects-guide.md): how to organize a game's objects on top of the app module. A draft: the module is still to come.
- [`wayland-display.md`](wayland-display.md): how the Linux backend talks to the Wayland display.
- [`window-portability-matrix.md`](window-portability-matrix.md), [`gl-loop-portability-matrix.md`](gl-loop-portability-matrix.md), [`draw2d-portability-matrix.md`](draw2d-portability-matrix.md): what works on which platform.
- [`node-view-and-matching.md`](node-view-and-matching.md): node view and selector matching.
- [`gfss-property-registry-v1.md`](gfss-property-registry-v1.md): the gfss property registry, version 1.
- [`tabela-teclas.md`](tabela-teclas.md): key table.
- [`adr-udmabuf-no-conteiner-de-teste.md`](adr-udmabuf-no-conteiner-de-teste.md): decision record on the `/dev/udmabuf` device in the test container.
- [`wiki/`](wiki/): the wiki pages (getting started, concepts, and one page per API area).

## For contributors

- [`manuals/`](manuals/): the normative manuals. `CONTRACT.md` (code), `TESTES.md` (tests), `AUDITORIAS.md` (audits), `DEPLOY_CHECKLIST.md` (irreversible operations) and `ESCOPO.md` (what the product is).
- [`decisions/`](decisions/): the decision records. `DECISOES_AUTONOMAS.md` is the index of the decisions made in the leader's absence; each month has its own `decisoes-autonomas-<year>-<month>.md`.

Still in this folder, waiting for the next move: the design plans (`plano-*.md`), the audit reports (`auditoria-*.md`), and the contributor notes (`isolamento-de-teste.md`, `ferramentas-de-apoio-aos-testes.md`, `bus-entre-projetos.md`, and the decision notes `decisoes-*.md`). Until they move, their paths are the ones shown by `ls docs/`.

## Root-level documents

- [`../README.md`](../README.md), [`../CHANGELOG.md`](../CHANGELOG.md), [`../PACKAGING.md`](../PACKAGING.md), [`../AGENTS.md`](../AGENTS.md), [`../CLAUDE.md`](../CLAUDE.md) and [`../GODS_LAWS.md`](../GODS_LAWS.md) stay at the repository root.
