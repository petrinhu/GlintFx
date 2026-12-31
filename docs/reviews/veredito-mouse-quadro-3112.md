# Revisão do main: WIN32-MOUSE-WHEEL-FLAKE, espera de um quadro antes do primeiro SetCursorPos

Parecer do main, não do agente que gravou este arquivo. O main leu o diff de `8b25d781` (só `tests/win32_mouse_sendinput_test.cpp`) e deu APROVADO. Neste ramo o mesmo diff está em `4c80a97a` (cherry-pick, patch-id idêntico ao de `8b25d781`, conferido). O commit `f813c798` só troca a célula de status de `TODO.md`, sem código; ele entra na faixa revisada porque o veredito cita o último commit fora de `docs/reviews`.

## Critério (escrito antes da leitura do diff)

1. A medição antes e depois da linha `WIN32-MOUSE-WHEEL-FLAKE` tem cinquenta repetições ou mais, com a mesma máquina e o mesmo caso.
2. A mudança é só a espera de um quadro composto antes do primeiro `SetCursorPos` do posicionamento. O limite de 5 s, as asserções e os relatórios não mudam.
3. O teste ganha o verde no CI Windows deste PR antes de o status virar Concluído.

## Medido

Rodada `53033551942` do PR #442 (ramo `w9c-diag-roda-3112`, commit `8b25d781`), medição de diagnóstico no CI, fora do portão:

- sem a mudança: 134 falhas em 2000 processos;
- com a mudança: 0 em 2000;
- p<0,0001; critério p<=0,05 e A>=5 cumprido.

O item 1 e o item 2 estão cumpridos. O item 3 não: o CI deste PR ainda não rodou.

## Limite declarado

A causa segue não medida. As hipóteses H1 e H2 da linha continuam hipóteses. O conserto está provado pela medição antes e depois, não pela causa. Por isso a linha fica em `🔍 Pendente verificação`, e Concluído só depois do CI deste PR verde e das execuções seguintes saírem limpas.

Veredito: APROVADO
Commit revisado: f813c7983bf9126790764576d11369eea15339b0

## English summary

Main verdict, not the author of this file. The main reviewed the diff of `8b25d781`, identical here as `4c80a97a` (same patch-id). Measured before and after in diagnostic run `53033551942` of PR #442: 134 failures in 2000 processes without the change, 0 in 2000 with it, p<0.0001. The cause is still unmeasured, so the row stays pending verification until this PR's Windows CI closes green.
