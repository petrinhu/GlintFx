# Revisão rodada 2 do PR 425: FILE-UTF8, prova e caminho longo no Windows

Revisão: rodada 2, a última (GL-12), por agente que não é o autor. Mesmo critério da rodada 1, não ampliado. Leitura por `git diff` e pelos logs do CI. Nada pesado rodou na máquina local. O PR substitui o #405.

## Critério (tirado da ordem de revisão)

1. O caso do diretório atual longo roda de verdade no Windows do CI: uma recusa do sistema reprova, não pula.
2. O manifesto `longPathAware` vale só para o executável desse caso.
3. A mudança na máquina de teste é só a aprovada pelo líder (D-WP1-0637).
4. O mutante do caso novo (`mut/utf8-cwd`, run `52394652784`) fica vermelho em `asset_long_path_cwd_test` (GL-20).
5. O que o `TODO.md` e os documentos afirmam como medido bate com o CI (GL-40, GL-50).

## Rodada 1

Reprovada em 28/12 (commit `97366673`) só pelo item 4: o run do mutante ainda compilava. Os itens 1, 2, 3 e 5 foram cumpridos, sobre `579d0e4c`. Desde então o ramo só ganhou o arquivo deste veredito.

## Item 4, medido

Run `52394652784`, trabalho `162068888776` (`Mutante Windows`, estático), commit `f0931b09`, que difere de `579d0e4c` só em seis linhas de `src/platform/asset/file_win.cpp` (recusa todo caminho resolvido acima de `MAX_PATH`).

```text
GLINTFX_REQUIRE_LONG_CWD: 1
1/1 Test #66: asset_long_path_long_cwd_relative_path_reads_exact_bytes ...***Failed    0.02 sec
D:\a\GlintFx\GlintFx\tests\asset_long_path_test.cpp:523: failed: result.has_value()
```

O vermelho está na leitura, não na entrada do diretório: o processo entrou na pasta longa e o leitor falhou. **Cumprido.** O caso morde.

## Limite declarado

Aceito. Por inferência, não por medição: só um processo habilitado consegue ficar num diretório atual acima de `MAX_PATH`, e habilitado ele já abre o caminho sem o prefixo. O caso prova a leitura de nome relativo a partir de uma pasta longa; o prefixo continua provado pelos casos sem manifesto.

## O que a aprovação não cobre

O verde do caso, sem o mutante, no Windows. Às 19:28 de 28/12 o run `52397869775`, do head `97366673`, ainda estava na fila. Ele é o portão da GL-50, não desta revisão.

## Conferência extra do conserto de nome de dispositivo (feita pelo main, 30/12)

Liberada pelo líder (D-WP1-0649), só do que veio depois da rodada 2; a revisão é do main por fala dele em 29/12. Lidos `71a207c8`, `3b4246de` e `12d18f14`, e a junção com o main: o leitor de arquivo do Windows perde a lista própria de nomes reservados e deixa o `GetFullPathNameW` decidir o que é dispositivo; o que ele transforma em `\\.\NOME` não ganha prefixo, e a recusa de dispositivo depois de abrir continua; entra um teste que lê `COM1.txt` e `NUL.txt` de verdade por caminho curto e longo, e o CHANGELOG registra a mudança. A execução `52664578881`, completa, saiu verde em `10319053`, com o Windows.

## English summary

Round 2 of PR 425. The only open criterion was the mutant's red run. Run `52394652784` failed in `asset_long_path_long_cwd_relative_path_reads_exact_bytes` at `asset_long_path_test.cpp:523`, `result.has_value()`, with `GLINTFX_REQUIRE_LONG_CWD=1`: the process entered the long directory and the loader failed. Criteria 1 to 5 are met. The declared limit is accepted (inference). The green Windows run on the head was still queued at 19:28 and remains the GL-50 gate.

Veredito: APROVADO
Commit revisado: 4701661c39a37a7d567d0f9aab3b7993a13bf55c

Conferência da resolução de conflito com o `main` `da80f20c` (28/12/2026), só ela, sem reabrir o conteúdo: as linhas do `TODO.md` e o registro de decisões dos dois lados estão inteiros, nenhuma linha nem estado se perdeu; depois do merge, só a célula de Status de `FILE-UTF8` mudou, para listar o que ainda falta. O verde no Windows segue pendente.
