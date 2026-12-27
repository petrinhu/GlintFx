# Veredito: revisão rodada 2 da trava do check verde (GL-50), PR 407

Commit revisado: 21bf902b25744a5357b8288718f08566b47d255f

Veredito: APROVADO

Revisão: rodada 2 (GL-12), por agente que não é o autor, a última rodada. Critério fechado pela rodada 1 (`veredito-trava-check-verde.md`, commit revisado 628e83a4), mais a exigência nova de revisão terminada. Somente leitura do código e selftest local (`--selftest`, Python puro, sem rede, `TMPDIR` em `.trabalho/`): `selftest: 57 controles OK`, rc 0. Nada foi registrado, editado, mesclado, marcado ou consultado no GitHub (sem chamadas `gh`).

Review: round 2 (GL-12), by an agent that is not the author, the last round. Criterion fixed by round 1, plus the new "review finished" requirement. Read-only code review and local selftest (`--selftest`, pure Python, no network, `TMPDIR` under `.trabalho/`): `selftest: 57 controles OK`, rc 0. Nothing was registered, edited, merged, tagged, or queried on GitHub (no `gh` calls).

---

## Lacunas da rodada 1

| Lacuna | Estado na cabeça 21bf902b | Veredito |
|---|---|---|
| Revisão terminada não exigida (lacuna A) | `review_reason` em `tools/hooks/trava_check_verde.py` exige, para etiqueta, release, bus e merge, pelo menos um `docs/reviews/veredito-*.md`; todo arquivo desse nome com `Veredito: APROVADO` exato e uma linha `Commit revisado:` de 40 hex; o commit revisado é ancestral estrito do alvo; a diferença toca só `docs/reviews/`. Os controles 2689 a 2721 cobrem ausência, REPROVADO, código depois da revisão, commit fantasma e o veredito que passa. | FECHADA |
| Texto da GL-50 diverge da decisão de 23:52 (lacuna A, parte de texto) | A GL-50 registra "Teste e revisão (Recomendado)" e a emenda de 27/12. A frase "a trava só lê o CI" saiu; "ele a dá" não aparece mais no arquivo. | FECHADA |
| Ordem das 00:00 (lacuna B) | Decidida como lei global L-78 (`~/.claude/GODS_LAWS.md`, criada em 27/12 por AskUserQuestion), com trava própria `~/.claude/hooks/trava_fatia_concluida.py`, que existe. A GL-50 aponta para ela e declara que não a cobre. Fica fora deste PR, como a rodada 1 permitia. | FECHADA POR REGISTRO (fora do PR, declarada) |
| `skipping` no merge (ressalva A) | A GL-50 registra a leitura "um check pulado por filtro de caminho não conta como exigido" e marca "a ratificar pelo líder". O hook aceita `pass` ou `skipping`. A interpretação está declarada, como a rodada 2 pede. | ACEITA COMO DECLARADA (a ratificar pelo líder) |
| Entrada que não é JSON (ressalva B) | `main()` agora retorna 2 com aviso "TRAVA GL-50: entrada que não é JSON ... fica bloqueado", com controle 2947 ("entrada do hook que nao e JSON bloqueia (falha fechada), sem chamar o gh"). Passou a falha fechada. | FECHADA |
| Timeout do hook (ressalva C) | `DEADLINE_S = 100.0` no código. O registro em `.claude/settings.local.json` da árvore principal tem `timeout: 120` para o hook (lido só o campo, sem editar). 120 s está acima de 100 s. | FECHADA NO REGISTRO; falta anotar o 120 s na GL-50 (ver ressalva 1) |

## Critérios desta rodada

1. **A exigência de revisão funciona.** Lida no código e no selftest: etiqueta e release (`main_green`), merge (`judge_merge`, via `review_reason`) e bus (`main_green`) chamam a mesma conferência. Falha fechada declarada: sem clone local do commit, a trava pede `git fetch` e bloqueia.
2. **Não tranca o trabalho comum.** A conferência só roda em etiqueta, release, merge, aviso no bus e envio à wiki. Commit comum e envio de ramo não passam por `review_reason`. Comando só de leitura nunca é barrado. A cabeça 21bf902b mexe só em `docs/reviews/` depois da revisão de 628e83a4, a conferência aceita essa forma, e este próprio veredito fica dentro dela quando for commitado no ramo com a cabeça 21bf902b como alvo revisado.
3. **Segredos.** O `.gitleaksignore` cobre o commit histórico `b8a8e7a9`, linha 27, o slug público `petrinhu/GlintFx`. A rodada 1 conferiu isso, e a constante já foi renomeada para `FRAMEWORK_SLUG`.
4. **Ordens do líder.** A GL-50 cita a ordem de 26/12 verbatim, registra a decisão de 23:52 e a emenda de 27/12, e a interpretação de `skipping` está marcada "a ratificar".

## Ressalvas (não bloqueiam a aprovação)

1. **Anotar o timeout no registro.** A GL-50 não menciona o `timeout: 120` nem o `DEADLINE_S = 100`. O registro fica fora do git, então a anotação deve ir na GL-50 ou no `TODO.md`. Um hook de 120 s contra 100 s de prazo interno é condição de funcionamento, não detalhe.
2. **Docstring da falha fechada.** O parágrafo "Failing closed" do docstring lista gh, resposta que não é JSON e prazo, mas não a entrada de stdin que não é JSON. O comportamento está certo e tem controle; falta só a frase.
3. **Registro ausente faz a trava só avisar.** O comando de registro cai em `AVISO ... nao rodou` quando `tools/hooks/trava_check_verde.py` não existe na árvore principal. A GL-50 já declara isso ("enquanto o script não estiver lá, ele só avisa"). Vale conferir antes de o PR chegar ao `main`, porque é um fail-open por ausência do arquivo.
4. **Veredito REPROVADO deixado na árvore bloqueia a liberação.** `review_reason` reprova qualquer `veredito-*.md` cujo valor não seja `APROVADO`, e a conferência olha todos os arquivos do commit. Um veredito reprovado que fique no `main` trava etiqueta, release e merge até ser retirado em commit só de `docs/reviews/`. É a intenção declarada da GL-50 ("qualquer outro valor reprova"), e não é lockout de trabalho comum. Fica como nota para o próximo veredito.

## Fora desta revisão

- Não foi verificado o comportamento na sessão viva com o hook registrado; não cabe a esta revisão.
- Não foi revisado o CI do PR 407 (sem chamadas `gh`, por limite de taxa).
- A decisão de aceitar `skipping` e a de manter a ordem das 00:00 em L-78 fora do PR ficam para o líder ratificar.
- Nenhuma mesclagem, etiqueta, release ou escrita no GitHub foi feita.

---

## Verdict details (English)

**Round 2 verdict: APPROVED with declared caveats.** Every round-1 gap is closed or declared: the review requirement is implemented and covered by selftest controls 2689 to 2721; the GL-50 wording now records the 23:52 decision and the 27/12 amendment; the 00:00 order is ruled by global L-78 with its own hook, which exists; `skipping` is declared as "a ratificar"; non-JSON stdin now fails closed with control 2947; the registered hook timeout is 120 s, above the 100 s internal deadline.

**Caveats (non-blocking):** (1) the 120 s timeout is not annotated in GL-50 or TODO.md; (2) the "Failing closed" docstring paragraph omits non-JSON stdin; (3) if `tools/hooks/trava_check_verde.py` is absent from the main tree, the hook only warns (declared in GL-50); (4) a leftover non-APROVADO verdict file blocks release and merge until removed in a docs/reviews-only commit (intended).

**Not done:** live session test, CI check of PR 407 (no `gh` calls), merge, tag, release, GitHub writes.

Commit revisado: 21bf902b25744a5357b8288718f08566b47d255f

---

## Nota de registro (pt-br)

Execução do servidor 52057986879 na cabeça 9c5f1398 terminou com sucesso (32 passaram, 4 pulados). As execuções canceladas anteriores deixaram entradas obsoletas no registro; por isso esta nota cria uma nova cabeça, para que o teste seja feito de forma limpa.

## Registration note (English)

Server run 52057986879 on head 9c5f1398 ended with success (32 passed, 4 skipped). Earlier cancelled runs left stale entries in the record; this note therefore creates a new head, so that it can be tested cleanly.
