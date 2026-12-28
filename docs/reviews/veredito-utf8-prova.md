# Revisão rodada 1 do PR 425: FILE-UTF8, prova e caminho longo no Windows

Revisão: rodada 1 (GL-12, no máximo duas), por agente que não é o autor. Leitura por `git diff` contra o merge-base com `origin/main` e pelos logs do CI. Nada pesado rodou na máquina local. O PR substitui o #405.

## Critério (tirado da ordem de revisão, não ampliado)

1. O caso do diretório atual longo roda de verdade no Windows do CI: uma recusa do sistema reprova, não pula.
2. O manifesto `longPathAware` vale só para o executável desse caso.
3. A mudança na máquina de teste é só a aprovada pelo líder (D-WP1-0637).
4. O mutante do caso novo (`mut/utf8-cwd`, run `52394652784`) fica vermelho em `asset_long_path_cwd_test` (GL-20).
5. O que o `TODO.md` e os documentos afirmam como medido bate com o CI (GL-40, GL-50).

## Resultado

| Item | Evidência | Resultado |
|---|---|---|
| 1 | `prep.ps1` liga `LongPathsEnabled`, confere o valor e grava `GLINTFX_REQUIRE_LONG_CWD`; todos os trabalhos Windows do `ci.yml` chamam o `prep.ps1` antes de configurar; com a definição, a recusa cai em `GLINTFX_CHECK(false)`; o trabalho do mutante ainda reprova teste pulado. | Cumprido no código; o verde no Windows é do CI (GL-50). |
| 2 | `target_sources` do manifesto só em `asset_long_path_cwd_test`, sob `if(MSVC)`; os outros casos seguem em `asset_long_path_test`. | Cumprido |
| 3 | Um valor de registro e uma variável de ambiente, registrados na D-WP1-0637. | Cumprido |
| 4 | Às 19:18 de 28/12 o run `52394652784` ainda compilava; o passo do teste não tinha começado. | **Não medido** |
| 5 | Conferidos pelos logs: run `52050180172`, só o #62 falhou no estático, na linha 469; run `52391076981`, o #65 passou com o mutante; D-WP1-0629 existe. O `TODO.md` mantém 10 colunas, e a `FILE-UTF8` segue sem concluir. | Cumprido |

## Limite declarado do caso de diretório longo

Aceito. Por inferência da documentação do Windows, não por medição: um processo só consegue ter diretório atual acima de `MAX_PATH` se estiver habilitado, e habilitado ele já abre o caminho sem o prefixo. Nenhum teste desse cenário isola o prefixo. O caso prova a leitura de nome relativo a partir de uma pasta longa, que é o que a linha promete; o prefixo continua provado pelos casos sem manifesto. O mutante escolhido (recusar todo caminho resolvido acima de `MAX_PATH`) é largo, mas serve para mostrar que o caso reage ao que o leitor faz.

## O que falta

Nada no código. Só a medição do item 4: o run `52394652784` terminar vermelho, na checagem da leitura (`result.has_value()`), e não na entrada do diretório. Com isso, a rodada 2 aprova sem outra leitura. Se sair verde, o caso não morde e a lacuna G1 segue aberta.

## English summary

Round 1 of PR 425. Criteria 1, 2, 3 and 5 are met by reading the diff and the CI logs. Criterion 4, the red run of the new case's mutant (`52394652784`), was not measured: the job was still compiling at 19:18 on 28/12. The declared limit is accepted (inference, not measured). No code change is asked. Round 2 only has to read that run: red on the read check approves; green means the case does not bite.

Veredito: REPROVADO
Commit revisado: 579d0e4c25e5062cb090a5c178e75af7a535255e
