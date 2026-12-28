# Revisão do que entrou depois de `fd397051`, PR 412

Revisão independente, por agente que não é o autor, só do que é novo desde o commit aprovado `fd397051`. Critérios escritos antes pelo orquestrador e aplicados como dados: (a) remoção do job "Gate das leis": todo portão que o job rodava segue como `ctest` nos sistemas que a GL-04 exige, nenhum check obrigatório nem lei cita o job, nenhum controle enfraquecido; (b) o portão de NOLINT depois da mescla automática de `tools/preci.sh`, com os controles ainda reprovando as fixtures inertes; (c) `GODS_LAWS.md` idêntico ao de `ef0c7303`; (d) linhas do `TODO.md` e as duas renomeações.

Independent review, by an agent that is not the author, of what is new since the approved `fd397051`, against criteria written beforehand: (a) removal of the "Gate das leis" job: every gate it ran still runs as `ctest` on the systems GL-04 requires, no required check or law cites the job, no control weakened; (b) the NOLINT gate after the automatic merge of `tools/preci.sh`; (c) `GODS_LAWS.md` identical to `ef0c7303`; (d) the `TODO.md` rows and the two renames.

## Resultado por critério

| Critério | Evidência | Resultado |
|---|---|---|
| (a) Portões seguem como `ctest` nos sistemas | O job, em `fd397051`, só fazia o checkout, a guarda de reexecução e um `echo`. Os portões que já foram dele (`x11`, `spdx`, `vendor_purity`, `dup_laws`, `public_name_collision`, cada um com o seu autoteste) saem `Passed` no log da execução `52097518114` de `fd397051`, em Fedora, CachyOS, Arch, Ubuntu e Windows. A remoção não tira nada que era executado. | Cumprido |
| (a) Nenhum check obrigatório cita o job | A única regra do `main` no GitHub pede pull request e proíbe apagar e reescrever; não há check obrigatório. | Cumprido |
| (a) Nenhuma lei cita o job | `GODS_LAWS.md` cita o job em dois lugares. Na GL-04 (desdobramento do item de 11/12/2026): "A busca de segredo e o portão das leis rodam como sempre." Na GL-18 (emenda de 26/11/2026): "A busca de segredo e o portão das leis rodam sempre, em todo modo." As duas frases põem lado a lado os trabalhos `gitleaks` e "Gate das leis", os mesmos que `tools/ci/ci_camadas.py` marcava como `SEMPRE`. Com a remoção, a lei passa a mandar rodar um trabalho que não existe. A mensagem do commit `598da210` afirma que nenhuma lei o nomeia; isso não confere. | **Não cumprido** |
| (a) Nenhum controle enfraquecido | As tabelas de `check_ci_timeouts.py`, `ci_camadas.py` e dos dois autotestes só perderam o job removido. O autoteste da regra de verde completo ganhou `clang` no lugar do job retirado. O texto do capítulo alterado em `docs/manuals/AUDITORIAS.md` confere com o `ci.yml`. | Cumprido |
| (b) Portão de NOLINT depois da mescla | Os controles de NOLINT do `--selftest`, o piso de varredura vazia e a exclusão das fixtures passam na cabeça do ramo; as fixtures inertes dão rc 1. Com o `preci.sh` do `origin/main`, as mesmas fixtures dão rc 0. A árvore real passa. O estágio continua na parte do lint do CI que também roda o `--selftest`. | Cumprido |
| (c) `GODS_LAWS.md` igual ao de `ef0c7303` | O objeto do arquivo na cabeça é o mesmo de `ef0c7303`. | Cumprido |
| (d) Linhas do `TODO.md` e renomeações | Os portões de forma da tabela, de ordem de dependência e de fechamento de onda passam. O arquivo do bus citado existe. A linha `TEXT-VARIABLES` entra como `⏳ Pendente`, sem nota e sem onda, e `NOLINT-INERTE` fica em 🔍. As duas renomeações são puras, sem mudança de conteúdo, e tiram do padrão `veredito-*.md` registros que não cobrem a cabeça. | Cumprido |

## O que falta para aprovar

Só o terceiro item de (a). O texto de lei só muda por ordem do líder (LEI DAS LEIS). Caminhos possíveis: o líder emendar as duas frases para dizer que os portões das leis rodam pelo `ctest`, sem trabalho próprio no CI; ou o job voltar.

## English

Everything passes except one clause of (a): no law may cite the removed job, and `GODS_LAWS.md` still does, in GL-04 and in GL-18 ("the secret scan and the laws gate always run"). The job itself executed no gate any more; the gates that once lived in it pass as `ctest` on Fedora, CachyOS, Arch, Ubuntu and Windows in the `fd397051` run; no ruleset requires it; the NOLINT controls still refuse the inert fixtures; `GODS_LAWS.md` matches `ef0c7303`; the `TODO.md` rows and both renames are sound. To approve: the leader amends both law sentences, or the job comes back.

Veredito: REPROVADO
Commit revisado: 9a4d104a41f2a44b262d7541255f977e70c14bce
