# Documentation index

This folder holds the documents of the GlintFx repository. Each group is named after who reads it.

## For users of GlintFx

These documents are for the people who build against GlintFx. Their paths are stable: headers and the wiki link to them.

- [`api-conventions.md`](api-conventions.md): public API conventions and their rules.
- [`wayland-display.md`](wayland-display.md): how the Linux backend talks to the Wayland display.
- [`window-portability-matrix.md`](window-portability-matrix.md), [`gl-loop-portability-matrix.md`](gl-loop-portability-matrix.md), [`draw2d-portability-matrix.md`](draw2d-portability-matrix.md): what works on which platform.
- [`node-view-and-matching.md`](node-view-and-matching.md): node view and selector matching.
- [`gfss-property-registry-v1.md`](gfss-property-registry-v1.md): the gfss property registry, version 1.
- [`tabela-teclas.md`](tabela-teclas.md): key table.
- [`diagnostics/`](diagnostics/README.md): the diagnostic identifiers, one page per identifier.
- [`adr-udmabuf-no-conteiner-de-teste.md`](adr-udmabuf-no-conteiner-de-teste.md): decision record on the `/dev/udmabuf` device in the test container.
- [`wiki/`](wiki/): the wiki pages (getting started, concepts, and one page per API area).

## For contributors

- [`manuals/`](manuals/): the normative manuals. `CONTRACT.md` (code), `TESTES.md` (tests), `AUDITORIAS.md` (audits), `DEPLOY_CHECKLIST.md` (irreversible operations) and `ESCOPO.md` (what the product is). Next to them are the contributor notes: `isolamento-de-teste.md` (test isolation), `ferramentas-de-apoio-aos-testes.md` (the tools that support the tests) and `bus-entre-projetos.md` (the message bus between projects).
- [`decisions/`](decisions/): the decision records. `DECISOES_AUTONOMAS.md` is the index of the decisions made in the leader's absence; each month has its own `decisoes-autonomas-<year>-<month>.md`. The other decision notes live here too: the foundation decisions and the rest of the `decisoes-*.md` files, the product and reference lenses (`lente-*.md`), the research on GPU textures (`pesquisa-textura-na-placa.md`) and the history of the repository state rules (`estado-do-repositorio-historia.md`).
- [`plans/`](plans/): the design plans (`plano-*.md`).
- [`reviews/`](reviews/): the API reviews and audit reports (`auditoria-*.md`).

Older comments cite `docs/plano-*.md` and `docs/auditoria-*.md`; those files now live in `plans/` and `reviews/`, with the same names. The same holds for the notes that moved to `manuals/` and `decisions/`.

## Root-level documents

- [`../README.md`](../README.md), [`../CHANGELOG.md`](../CHANGELOG.md), [`../PACKAGING.md`](../PACKAGING.md), [`../AGENTS.md`](../AGENTS.md), [`../CLAUDE.md`](../CLAUDE.md) and [`../GODS_LAWS.md`](../GODS_LAWS.md) stay at the repository root.
