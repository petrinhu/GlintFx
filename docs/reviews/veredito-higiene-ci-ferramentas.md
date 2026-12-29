# Veredito: revisão do PR 432, os autotestes das ferramentas rodam em três sistemas

Veredito: APROVADO
Commit revisado: 218debc97d23c4845de57e89f772369d8ea3e4f8

Revisor: a conversa principal da sessão `configs`, que não é a autora desta mudança.

## Lido

- `.github/workflows/ci.yml`: a diferença inteira.
- `tests/CMakeLists.txt`: cada linha mudada é só o rótulo, fora as duas retiradas e o comentário.
- `tests/tools/ci_camadas_selftest.py`, `tests/tools/measured_leak_filter.cmake`, `tests/tools/selftest_scratch.py` e `tools/ci/varreduras-de-arvore.txt`.
- As decisões D-WP1-0644 a D-WP1-0646.
- `GL-04`: o texto da ressalva, com as confirmações do líder.
- A mescla com o `main` em `5a5932a2`, por `--remerge-diff`: só o `GODS_LAWS.md`, com os dois parágrafos mantidos.

## Não verificado pelo revisor

- Se cada um dos autotestes marcados pertence à lista, um por um.
- As listas dos 11 trabalhos, medidas pelo autor, três delas deduzidas.
- A rodada de fechamento.

---

# Verdict: review of PR 432, the self-tests of tools run on three systems

Verdict in English: APPROVED.

Reviewer: the main conversation of the `configs` session, not the author of this change.

Read: the whole diff of `.github/workflows/ci.yml`; `tests/CMakeLists.txt`, where each changed line is only the label, besides the two removals and the comment; `ci_camadas_selftest.py`, `measured_leak_filter.cmake`, `selftest_scratch.py` and `varreduras-de-arvore.txt`; decisions D-WP1-0644 to D-WP1-0646; the text of GL-04 with the leader's confirmations; and the merge with `main` at `5a5932a2`, by `--remerge-diff`: only `GODS_LAWS.md`, both paragraphs kept. Not verified by the reviewer: whether each of the marked self-tests belongs in the list, one by one; the lists of the 11 jobs, measured by the author, three of them deduced; and the closing run itself.
