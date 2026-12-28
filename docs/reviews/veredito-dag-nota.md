# Veredito: revisão do PR 421, decisão sobre o PR 200 (D-WP1-0635) e as duas notas no TODO.md

Commit revisado: 77fffb9bcdb4b2f03d2df41687e38b4d80520173

Veredito: APROVADO

Rodada 1 (GL-12), 28/12/2026, só documento, sobre quatro critérios escritos antes da leitura.

## O que foi conferido

- Registro contra o transcript da sessão `78ceddba`: a pergunta (21:37:22 UTC, 18:37 em -03), a resposta (21:38:02 UTC, 18:38), a opção escolhida, as duas recusadas e as três descrições batem letra por letra.
- Número: `D-WP1-0635` só aparece neste ramo, entre as referências remotas; no `main` a série vai até 0634.
- Tabela: 1817 linhas no `main` e no ramo, e a base do ramo é o `main` atual (`dc8d9e80`). Mudam só as duas linhas, as duas com o mesmo número de colunas. Na Descrição Técnica o texto antigo fica inteiro e a nota é acrescentada no fim. O único Status que muda é o de `CONTAINER-BUILD-PER-FIXTURE-LAYERS` (de pendente verificação para pendente), declarado no registro: sem o PR 200 não há entrega a verificar.
- `refs/pull/200/head` aponta para `f1039e5596f9503593f13be647d4572dbd19233e`; o PR 200 está fechado sem mesclar e o ramo `w9c-layers-split-2012` não existe no remoto.
- `6cdd4628` é ancestral do `main`; `copy_order_errors` não está em `tests/` no `main` e está no commit `f1039e55`.
- Cache: 10800876269 bytes em 996 entradas é a saída da API gravada no transcript. Na revisão a API já dava 11988059659 bytes em 1044 entradas; o registro data a medida, e o fato "passou de 10 GB" continua valendo.

## Fora do critério, não bloqueia

A descrição do PR 421 ainda diz que o Status das duas linhas não muda; o commit `77fffb9b` mudou um deles.

---

# Verdict: review of PR 421 (decision D-WP1-0635 and the two TODO.md notes)

APPROVED on the commit named above. Round 1 (GL-12), docs only, on four criteria written before reading. The record matches the session transcript (question, answer, the three option descriptions and both times); the number collides with nothing on the remote refs; only two table rows change, column count and earlier text intact, with one declared status change; `refs/pull/200/head`, commit `6cdd4628` and the cache figure as measured that day check out. Not blocking: the PR description still says neither status changes.
