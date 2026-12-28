# Veredito: higiene do CI, fatia 3 (inclui os geradores de pacote do PR 408)

Commit revisado: 1b8e6a91eb93738bafea0b1c3b91d4b703eda9a7

Veredito: APROVADO

Revisão: duas rodadas (GL-12) e uma conferência extra, por agente que não é o autor. A rodada 1 leu `90780a5a..4ae76448` e aprovou, com três notas. A rodada 2 leu `4ae76448..3ba4f0e3` (a rodada de fechamento mais curta) e reprovou, com um bloqueio e duas notas. A conferência extra leu só `3ba4f0e3..1b8e6a91`, o conserto, e aprovou.

Review: two rounds (GL-12) and one extra check, by an agent that is not the author. Round 1 read `90780a5a..4ae76448` and approved it, with three notes. Round 2 read `4ae76448..3ba4f0e3` (the shorter closing run) and failed it, with one blocker and two notes. The extra check read only `3ba4f0e3..1b8e6a91`, the fix, and approved it.

O líder autorizou a conferência extra, exceção única ao limite de duas rodadas, em 28/12/2026, verbatim: *"Autorizar só esta (Recomendado)"* (informado pela sessão principal).

## Achados

| Achado | Estado | Como foi conferido |
|---|---|---|
| Rodada 2, bloqueio: a fatia que só muda arquivo de Windows com o mesmo nome de um arquivo do Linux (`src/platform/win32/window_adapter.cpp` e outros 11) deixava vermelhas as duas partes do lint do Fedora | FECHADO | Estágio real do `preci.sh`, antes e depois, com um clang-tidy falso: resultado igual ao de `4ae76448` nos 12 arquivos, nos outros 22 do projeto no mesmo caso e em 8 misturas. Um achado do clang-tidy continua reprovando. |
| Rodada 2, nota 1: a falta de um só modo das medidas do Windows passava | FECHADO | Blocos reais da paridade: a falta de cada modo do Windows reprova. A ferramenta também recusa a falta de cada modo dos outros quatro. |
| Rodada 2, nota 2: comentário apontava o job errado | FECHADO | Lido: aponta `windows-montagem`. |
| Rodada 1, nota A: a falta de um só modo das listas de testes do Windows passava | FECHADO | Mesmo método da nota 1. |
| Rodada 1, nota B: a busca de segredo não cobre mescla de três ou mais pais | LIMITE DECLARADO | O comentário agora diz isso. O histórico não tinha nenhuma dessas mesclas. |
| Rodada 1, nota C: um teste que monta build aninhado não reservava núcleos | FECHADO | Lido: `PROCESSORS 3`. |

A condição do conserto é mais estreita que a sugerida pela revisão, e está certa: na fatia, lista sem arquivo do banco passa com 0 analisados, como antes; na rodada completa, continua reprovando. O autoteste novo (18 casos) reprova tanto o código antigo quanto a condição mais larga.

## O que foi conferido na fatia

1. **Geradores de pacote.** Só rodam quando pedidos pelo nome, e pular os dois não torna a rodada incompleta. O texto da GL-04 e da GL-18 é o confirmado.
2. **Paridade.** Passam: completo, `fecha-parte`, fatia e `main` com reuso de fatia ou de completa. Reprovam: falta de qualquer lista de testes, ou da medida de qualquer modo dos cinco sistemas. Fecha o risco de reuso com origem completa, aberto na fatia 2.
3. **Busca de segredo.** Acha segredo escrito dentro do commit de mescla. O histórico real não teve achado.
4. **Testes em paralelo** no Debug e no Sanitizer: os 18 testes que saíram da trava não escrevem arquivo nem abrem processo.
5. **Lint do Fedora em duas partes.** 397 e 396 arquivos, sem repetição, com união igual aos 793 do banco. O build retirado é coberto pelo job `linux`.
6. **Lint do Windows.** A lista que ele recebe é a mesma de antes.
7. **`windows-montagem`.** Cinco testes saem da perna compartilhada e rodam uma vez, no job novo. Job novo com falha, cancelado ou pulado reprova o `final`.
8. **Comentários do `ci.yml`.** Enxugados sem mudar a estrutura do arquivo.

## Geradores de pacote (PR 408)

Revisão separada, em duas rodadas, por agente que não é o autor. A primeira reprovou com dois bloqueios: o portão aceitava o pacote mesa sem texto de licença, e um vínculo dentro de um pacote podia virar opção do `bsdtar`. A segunda aprovou `7a02294d`. Os arquivos dos geradores são idênticos em `7a02294d` e no commit revisado aqui. No servidor, os dois geradores ficaram verdes sobre `30764e71`: Fedora na rodada 52197128962, CachyOS na 52197125720.

## Limites que ficam, anteriores a esta fatia

- O clang-tidy não analisa em lugar nenhum 44 arquivos de teste: 23 `tests/win32_*` e 21 sem alvo no CMake. E o PR de fatia não analisa os arquivos de `src/platform/win32`; o lint do Windows só roda no `main` e no PR que fecha a parte.
- As duas medidas do Fedora em container (`measured-fedora-container` e a do ASan) não são cobradas: se o artefato sumir com o job verde, a paridade passa. Risco baixo.

## O que não foi provado

- O commit revisado não rodou no servidor. Só a rodada completa prova o tempo de 40 minutos ou menos, que é uma conta do autor, o `windows-montagem` no Windows e o Debug e o Sanitizer em paralelo.
- Nenhum reuso real foi observado pela revisão. Os downloads da paridade foram imitados, com artefatos reais.
- Só lidos: os cabeçalhos achados pelo lint sem o build, os scripts PowerShell e o passo do lint do Windows que recusa lista ausente.
- A revisão não compilou, não rodou a suíte completa nem o clang-tidy de verdade.
- A confirmação dos textos de lei pelo líder foi informada pela sessão principal.

## Findings and limits (English)

The round 2 blocker is closed: a slice that changes only Windows files sharing a name with a Linux file no longer turns both halves of the Fedora lint red. The result equals `4ae76448` for the 12 files, for the other 22 files in the same situation and for 8 mixes, and an empty list still fails in a complete run. Parity now fails when a test list, or the measure of any mode of the five systems, is missing. The leader authorised the extra check, a one-off exception to the two-round limit, verbatim *"Autorizar só esta (Recomendado)"* (reported by the main session).

**Package generators (PR 408):** reviewed separately; round 1 failed with two blockers and round 2 approved `7a02294d`. The generator files are identical in the commit reviewed here, and both generators passed on the server on `30764e71`.

**Limits older than this slice:** clang-tidy analyses 44 test files nowhere, a slice pull request does not analyse `src/platform/win32`, and the two Fedora container measures are not required by the parity job (low risk).

**Not proven:** the reviewed commit has not run on the server. Only a complete run proves the 40-minute goal, the new Windows job, and Debug and Sanitizer tests in parallel. The review saw no real reuse, and ran no build, no full test suite and no real clang-tidy.
