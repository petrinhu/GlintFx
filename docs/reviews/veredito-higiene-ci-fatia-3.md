# Veredito: higiene do CI, fatia 3 (inclui os geradores de pacote do PR 408)

Commit revisado: 7a50b0178b36375b3b343432c470ed3d721d6a20

Veredito: APROVADO

Revisão: duas rodadas (GL-12) e três conferências extras, por agente que não é o autor. A rodada 1 leu `90780a5a..4ae76448` e aprovou, com três notas. A rodada 2 leu `4ae76448..3ba4f0e3` (a rodada de fechamento mais curta) e reprovou, com um bloqueio e duas notas. A primeira conferência extra leu só `3ba4f0e3..1b8e6a91`, o conserto, e aprovou. A segunda leu só `10556e10..2b0bd78b`, o conserto do erro que a rodada no servidor achou, e aprovou. A terceira leu só `e8e5a936..7a50b017`, o conserto da guarda de reexecução, e aprovou.

Review: two rounds (GL-12) and three extra checks, by an agent that is not the author. Round 1 read `90780a5a..4ae76448` and approved it, with three notes. Round 2 read `4ae76448..3ba4f0e3` (the shorter closing run) and failed it, with one blocker and two notes. The first extra check read only `3ba4f0e3..1b8e6a91`, the fix, and approved it. The second read only `10556e10..2b0bd78b`, the fix of the error found by the server run, and approved it. The third read only `e8e5a936..7a50b017`, the fix of the rerun guard, and approved it.

O líder autorizou as três em 28/12/2026, como exceção ao limite de duas rodadas (informado pela sessão principal). A primeira, verbatim: *"Autorizar só esta (Recomendado)"*. A segunda e a terceira, para conferências só do conserto, verbatim: *"Autorizar até o merge (Recomendado)"*.

## Achados

| Achado | Estado | Como foi conferido |
|---|---|---|
| Servidor, rodada 52283418354: o lint do Fedora não compila mais, e a lista de testes dele saía com o diagnóstico "Could not find executable", que a paridade recusa | FECHADO | Ver a segunda conferência extra. |
| Servidor, rodada 52295123212: o Arch caiu no preparo e passou na reexecução, mas a guarda recusou a paridade e o `final`, um por causa do outro | FECHADO | Ver a terceira conferência extra. |
| Rodada 2, bloqueio: a fatia que só muda arquivo de Windows com o mesmo nome de um arquivo do Linux (`src/platform/win32/window_adapter.cpp` e outros 11) deixava vermelhas as duas partes do lint do Fedora | FECHADO | Estágio real do `preci.sh`, antes e depois, com um clang-tidy falso: resultado igual ao de `4ae76448` nos 12 arquivos, nos outros 22 do projeto no mesmo caso e em 8 misturas. Um achado do clang-tidy continua reprovando. |
| Rodada 2, nota 1: a falta de um só modo das medidas do Windows passava | FECHADO | Blocos reais da paridade: a falta de cada modo do Windows reprova. A ferramenta também recusa a falta de cada modo dos outros quatro. |
| Rodada 2, nota 2: comentário apontava o job errado | FECHADO | Lido: aponta `windows-montagem`. |
| Rodada 1, nota A: a falta de um só modo das listas de testes do Windows passava | FECHADO | Mesmo método da nota 1. |
| Rodada 1, nota B: a busca de segredo não cobre mescla de três ou mais pais | LIMITE DECLARADO | O comentário agora diz isso. O histórico não tinha nenhuma dessas mesclas. |
| Rodada 1, nota C: um teste que monta build aninhado não reservava núcleos | FECHADO | Lido: `PROCESSORS 3`. |

A condição do conserto do bloqueio da rodada 2 é mais estreita que a sugerida pela revisão, e está certa: na fatia, lista sem arquivo do banco passa com 0 analisados, como antes; na rodada completa, continua reprovando. O autoteste novo (18 casos) reprova tanto o código antigo quanto a condição mais larga.

## O que foi conferido na fatia

1. **Geradores de pacote.** Só rodam quando pedidos pelo nome, e pular os dois não torna a rodada incompleta. O texto da GL-04 e da GL-18 é o confirmado.
2. **Paridade.** Passam: completo, `fecha-parte`, fatia e `main` com reuso de fatia ou de completa. Reprovam: falta de qualquer lista de testes, ou da medida de qualquer modo dos cinco sistemas. Fecha o risco de reuso com origem completa, aberto na fatia 2.
3. **Busca de segredo.** Acha segredo escrito dentro do commit de mescla. O histórico real não teve achado.
4. **Testes em paralelo** no Debug e no Sanitizer: os 18 testes que saíram da trava não escrevem arquivo nem abrem processo.
5. **Lint do Fedora em duas partes.** 397 e 396 arquivos, sem repetição, com união igual aos 793 do banco. O build retirado é coberto pelo job `linux`.
6. **Lint do Windows.** A lista que ele recebe é a mesma de antes.
7. **`windows-montagem`.** Cinco testes saem da perna compartilhada e rodam uma vez, no job novo. Job novo com falha, cancelado ou pulado reprova o `final`.
8. **Comentários do `ci.yml`.** Enxugados sem mudar a estrutura do arquivo.

## Segunda conferência extra

- **Defeito.** A rodada completa 52283418354, sobre `10556e10`, reprovou só na paridade. As revisões anteriores não viram: as simulações usavam listas de uma árvore compilada, e o veredito anterior não dizia isso.
- **Conserto.** O lint passa a gravar a lista com `tools/ci/inventario_paridade.py`, que as outras pernas já usavam. Mudam só esse passo do `ci.yml` e o autoteste das camadas.
- **Paridade, com os artefatos reais dessa rodada.** Blocos reais, downloads imitados. Antes, os cinco casos reprovam com o erro do servidor; depois, passam: completo, `fecha-parte`, fatia, reuso de fatia e reuso de completa. Na fatia, a lista do `windows-compila` foi a da perna Windows compartilhada.
- **Script.** Da lista real, tira só o diagnóstico e mantém os 665 testes, na mesma ordem. Reprova linha estranha e falha do ctest. Lista vazia passa no script e reprova na paridade, inclusive na fatia.
- **Controle.** Com a lista crua de volta, o autoteste das camadas reprova.
- **Nada passou testando menos.** Comparação dos registros com a rodada 52198221462, em todos os jobs: nenhum teste sumiu e nenhum passou a ser pulado. As pernas do Linux, o Clang e o Debug do Fedora têm um teste a mais. A perna Windows compartilhada foi de 654 para 649, e os cinco que saíram passaram no `windows-montagem`. O lint analisou 397 e 396 arquivos, contra 793 antes, e o do Windows, 347 nas duas rodadas.

## Terceira conferência extra

- **Defeito.** Na rodada 52295123212, sobre `e8e5a936`, só o Arch caiu, porque o servidor de pacotes parou. Na reexecução ele passou, mas `tools/ci/rerun_guard.py` recusou a paridade e o `final`: cada um contava a falha do outro como falha de teste.
- **Conserto.** Os três jobs que dependem de outros (paridade, lint do Windows e `final`) deixam de contar uns contra os outros. Mudam só a guarda, com o autoteste, e uma resposta real gravada da API.
- **Com as respostas reais da API das duas rodadas.** Na 52295123212, a paridade e o `final` passam a ser aceitos na tentativa 2. Na 52283418354, onde a paridade falhou de verdade, continuam recusados. Na tentativa 3, recusados nas duas.
- **Falha de teste em job comum.** Simulada em cada job comum que tem teste, ao lado da queda do Arch: a guarda recusa sempre.
- **Segunda chance nova, aceita como nota.** Se um job comum cai no preparo e, na mesma rodada, o lint do Windows ou a paridade acha um defeito real, esse job agora pode rodar mais uma vez. Antes, não podia. O defeito que se repete deixa o `final` vermelho, e reexecutar só outro job também. Só um defeito intermitente ficaria verde, e as duas análises usam sempre a mesma entrada. Aperto possível: aceitar a reexecução do lint do Windows só quando cai o job de que ele depende.
- **Lista dos três nomes.** O autoteste a compara com o `ci.yml`: nome mudado, job que ganhou a variável e job que a perdeu reprovam. Um job novo com a variável entre aspas simples escapa dessa comparação, mas o efeito é recusar a mais, nunca a menos.
- **Resposta gravada.** Os valores são iguais aos da API, sem token, segredo ou dado de máquina. O único nome é o do dono do repositório, já público.

## Geradores de pacote (PR 408)

Revisão separada, em duas rodadas, por agente que não é o autor. A primeira reprovou com dois bloqueios: o portão aceitava o pacote mesa sem texto de licença, e um vínculo dentro de um pacote podia virar opção do `bsdtar`. A segunda aprovou `7a02294d`. Os arquivos dos geradores são idênticos em `7a02294d` e no commit revisado aqui. No servidor, os dois geradores ficaram verdes sobre `30764e71`: Fedora na rodada 52197128962, CachyOS na 52197125720.

## Limites que ficam, anteriores a esta fatia

- O clang-tidy não analisa em lugar nenhum 44 arquivos de teste: 23 `tests/win32_*` e 21 sem alvo no CMake. E o PR de fatia não analisa os arquivos de `src/platform/win32`; o lint do Windows só roda no `main` e no PR que fecha a parte.
- As duas medidas do Fedora em container (`measured-fedora-container` e a do ASan) não são cobradas: se o artefato sumir com o job verde, a paridade passa. Risco baixo.

## O que o servidor já provou

- **Tempo.** A rodada 52283418354 levou 32 minutos, contra 59 da 52198221462, e a meta era 40. A 52295123212 levou 34 na primeira tentativa, com o Arch caído; na reexecução, o Arch levou 26.
- **Jobs.** Nas duas rodadas, todos os jobs pedidos ficaram verdes, menos a paridade, o `final` e, na segunda, o Arch, que passou na reexecução. Isso inclui o `windows-montagem` (5 de 5), o Debug e o Sanitizer em paralelo e as duas partes do lint sem compilar a árvore.
- **Paridade.** Na 52295123212, a lista do lint veio limpa e a comparação entre Linux e Windows passou. A comparação por sistema parou na lista do Arch, que faltava. Com os artefatos reais dessa rodada, já com o Arch da reexecução, os blocos reais passam por inteiro nesta máquina.

## O que não foi provado

- O commit revisado não rodou no servidor. Falta ver lá a paridade por sistema, a das medidas e o `final` verdes.
- A guarda corrigida não rodou no servidor: só uma nova queda de ambiente mostra a reexecução aceita.
- Nenhum reuso real no `main` foi observado pela revisão, nem uma fatia com o lint em duas partes no servidor.
- Só lido: o passo do lint do Windows que recusa lista ausente.
- A revisão não compilou nem rodou a suíte completa nesta máquina.
- A confirmação dos textos de lei pelo líder foi informada pela sessão principal.

## Findings and limits (English)

The round 2 blocker is closed: a slice that changes only Windows files sharing a name with a Linux file no longer turns both halves of the Fedora lint red. The result equals `4ae76448` for the 12 files, for the other 22 files in the same situation and for 8 mixes, and an empty list still fails in a complete run. Parity now fails when a test list, or the measure of any mode of the five systems, is missing. The leader authorised the three extra checks on 28/12/2026, as exceptions to the two-round limit, verbatim *"Autorizar só esta (Recomendado)"* for the first and *"Autorizar até o merge (Recomendado)"* for the other two (reported by the main session).

**Second extra check:** the complete run 52283418354 failed only in parity. The Fedora lint no longer compiles, so its test list carried the "Could not find executable" diagnostic. Earlier reviews missed it because their simulations used lists from a compiled tree. The lint now writes the list with `tools/ci/inventario_paridade.py`. With the real artifacts of that run, all five cases fail before the fix and pass after it, and the selftest fails if the raw list comes back. Compared with run 52198221462, no job lost a test or skipped a new one; the five tests that left the shared Windows leg passed in `windows-montagem`.

**Third extra check:** in run 52295123212 only Arch fell, because the package server stalled. It passed on the rerun, but the rerun guard refused parity and `final`, each citing the other. The three jobs that depend on others no longer count against each other. With the real API answers, both are now allowed on attempt 2 of that run, and still refused on run 52283418354, on attempt 3, and beside a test failure in any ordinary job. Note: when an ordinary job falls during preparation, a real defect found by the Windows lint or by parity in the same run now gets one more attempt. A defect that repeats keeps `final` red; only an intermittent one could turn green.

**Package generators (PR 408):** reviewed separately; round 1 failed with two blockers and round 2 approved `7a02294d`. The generator files are identical in the commit reviewed here, and both generators passed on the server on `30764e71`.

**Limits older than this slice:** clang-tidy analyses 44 test files nowhere, a slice pull request does not analyse `src/platform/win32`, and the two Fedora container measures are not required by the parity job (low risk).

**Proven on the server:** run 52283418354 took 32 minutes, against 59 before and a goal of 40. Across the two runs, every requested job turned green except parity and `final`. In run 52295123212 parity passed the Linux and Windows comparison and stopped at the missing Arch list; with the real artifacts, Arch included, the real blocks pass on this machine.

**Not proven:** the reviewed commit has not run on the server, so parity per system, the measured parity and `final` still have to turn green there, and the fixed guard has not handled a real rerun. The review saw no real reuse on `main` and no slice with the split lint on the server, and ran no build and no full test suite.
