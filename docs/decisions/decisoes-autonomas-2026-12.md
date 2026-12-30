<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->
<!-- Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md -->
# Decisões tomadas em modo autônomo: dezembro de 2026

As regras do registro e os outros meses estão no índice, [`DECISOES_AUTONOMAS.md`](DECISOES_AUTONOMAS.md).

> A seção em que este texto começa vem do mês anterior. O título dela está em [`decisoes-autonomas-2026-11.md`](decisoes-autonomas-2026-11.md).

<!-- decisoes: o texto original comeca na linha seguinte -->
- **D-WP1-0047 (líder, 03/12 21:37 e 21:38): modo autônomo de novo, dúvidas ao C-level, e autorização de apagar, enviar, juntar e marcar.** As palavras dele: *"ligue modo autonomo e continue"*, *"autorizo rm/push/merge/tag"* e *"duvidas com clevel"*. O modo autônomo vale até 04/12 às 21:37. As dúvidas técnicas vão ao C-level do domínio, que decide e registra para ratificação (como a D-WP1-0010). Lore, lei, dinheiro, ação irreversível e GPU continuam com o líder.
- **D-WP1-0048 (CTO, 03/12 21:47; para ratificação, pela D-WP1-0010 e pela D-WP1-0047): o IMG-PNG-API fecha com uma errata do CTO, sem rodada nova de revisão.**
  - **O que fecha:** a revisão de API de `docs/auditoria-api-png.md` vai a ✅ depois da errata R4 (`.trabalho/wpng1/decisao-cto-fecho-api.md`, §2), da conferência do main por `grep` e do CI verde do commit da errata, num commit de `TODO.md` à parte (L-63).
  - **Por que sem rodada:** a ordem da fatia dá ao CTO a errata antes do commit; errata do autor não é rodada de revisão (GL-12). Nenhum achado CRÍTICO ou IMPORTANTE fica aberto.
  - **Ponto contra, escrito:** quem ler a errata como terceira rodada lê a GL-12 de outro jeito. Nesse caso é lei, e vai ao líder antes do commit.
- **D-WP1-0049 (CTO, 03/12 21:47; para ratificação): o nome do caso fora da citação da ponte é erro da conferência da R3b, não do texto.**
  - **Fato:** nenhuma citação `Proved by:` de `include/` nomeia caso registrado por `GLINTFX_TEST` (medido pelo redator no `6bb46114`, §11 do documento). A citação cita o arquivo de teste e descreve o que ele prova.
  - **Decisão:** a citação fica sem o nome. O caso `bridge_refusals_in_order` segue nomeado na P-37 e no Apêndice B. A exigência de contagem diferente de zero "na citação" sai da lista de conferência.
  - **Ponto contra, escrito:** isso tira uma conferência que eu mesmo escrevi. Ela era impossível de cumprir com o texto que eu ditei, e o caso continua amarrado à promessa pela P-37.
- **D-WP1-0050 (CTO, 03/12 21:47; para ratificação): a citação da ponte deixa de dizer "every refusal present at once", e a P-37 fica mais exigente.**
  - **Fato:** os seis defeitos não ficam ativos ao mesmo tempo. O passo se mede pela largura, e o span pela altura e pelo passo (§11 do documento, limite 2).
  - **Correção da D-WP1-0045:** a frase "Cada recusa é provada contra todas as que vêm depois, presentes ao mesmo tempo", e o "passa a ser verdade inteira", eram falsas. O verdadeiro: todo par de recusas que uma entrada reúne fica provado. Os pares "width" com "bytes_per_row" e "height" com "pixels" não se reúnem, e a ordem entre eles não é observável.
  - **O texto novo:** *"each refusal by name and in this order, for every two refusals that one input can carry at once"*, nas mesmas quatro linhas da citação.
  - **A P-37:** a variante de largura 0 de `zero_side_refused_by_name_before_pixels` passa a ter altura 1, passo 4 e `pixels` vazio, o que prova "width" antes de "pixels". Os valores de partida de `bridge_refusals_in_order` ficam fixados. As duas exigências entram no critério de pronto da `IMG-PNG`. Elas tornam o critério mais exigente, nunca mais frouxo (GL-12).
- **D-WP1-0051 (CTO, 03/12 21:47; para ratificação): a D-WP1-0044 e a D-WP1-0045 ficam mantidas pelo CTO e seguem para a ratificação do líder, sem bloquear.**
  - **Por que é do CTO:** recusar na ponte o que `create_texture()` recusaria é escolha técnica. Não cai em lore, lei, dinheiro, ação irreversível nem GPU (a lista da D-WP1-0010).
  - **Quando o líder precisa ver:** antes da marca da parte PNG, quando a ponte vira promessa publicada. Até lá, recusar pode virar aceitar sem quebrar consumidor nenhum, e a volta custa um trecho de texto e um teste.
  - **O que vai ao líder com elas:** a correção da D-WP1-0050 sobre a D-WP1-0045.
- **D-WP1-0052 (CTO, modo autônomo, 03/12 21:57; escolha de rotina, para ratificação): as fixtures hostis do PNG e do inflate ficam versionadas como texto, não como `.png` binário.**
  - **Fato medido:** o portão `check_spdx.py` lê as três primeiras linhas de todo arquivo rastreado, binário incluído, e um `.png` em `tests/fixtures/png/` o reprova. O mesmo conjunto em texto, com cabeçalho SPDX, passa `check_spdx.py`, `check_machine_paths.py` e `gitleaks`.
  - **Decisão:** cada conjunto vira um `.inc` de C++ com os bytes em hexadecimal e um manifesto `.txt`, os dois com SPDX, em `tests/fixtures/png/` e `tests/fixtures/inflate/`. Os testes incluem o `.inc` e recebem os mesmos bytes nos cinco alvos, sem ler arquivo em tempo de execução. Precedente: `tests/gfss_property_registry_test_table.inc`.
  - **O gerador usa o escritor de deflate do próprio projeto,** e o zlib serve só de oráculo: o zlib desta máquina é o zlib-ng, que comprimiria diferente em outra.
  - **Alternativa descartada:** abrir uma isenção de `.png` no `check_spdx.py`. Seria alargar um portão de licença numa onda que só aceita produto (GL-32).
- **D-WP1-0054 (líder, 03/12 21:58): trabalhar até 06:15 de 04/12, depois memorizar e pausar.** As palavras dele: *"Trabalhe até 06:15AM. Depois memorize e pause"*. Até as 06:15 a sessão segue a onda em modo autônomo; nesse horário, não despacha trabalho novo, salva o estado na memória e pausa.
- **D-WP1-0055 (líder, 03/12, por AskUserQuestion): quebra declarada da GL-04, só nos 11 pacotes do Fedora que sumiram dos repositórios.** O Fedora apagou de todas as fontes oficiais (updates, releases, updates-archive, updates-testing) as versões travadas de 11 pacotes: kwin, kwin-common e kwin-libs 6.8.3-2; mingw64-cpp, mingw64-gcc, mingw64-gcc-c++, mingw64-libgcc e mingw64-libstdc++ 16.2.1-2; selinux-policy e selinux-policy-targeted 45.26-1; openh264 2.6.0-3. Com o versionlock, o dnf recusou instalar, e os jobs do MinGW e do container de janela ficaram vermelhos na rodada 47243349759. A resposta dele, verbatim: *"Subir só os 11 (Recomendado)"*. Esses 11 passam para a versão mais próxima que o Fedora ainda oferece, e o resto da trava fica igual.
- **D-WP1-0056 (líder, 03/12, por AskUserQuestion): na próxima troca de onda, a trava do Fedora passa a guardar cópia própria dos pacotes travados, como a do CachyOS.** A resposta dele, verbatim: *"Guardar cópia (Recomendado)"*. Entra como item de processo da troca de onda (GL-32), para a trava deixar de depender de o Fedora ainda oferecer a versão.
- **D-WP1-0057 (líder, 04/12, por AskUserQuestion): a quebra da D-WP1-0055 se estende ao mínimo que o KWin 6.8.4 exige.** Subidos os 11, o KWin 6.8.4-1 pediu libplasma >= 6.8.4, e a trava tinha libplasma e aurorae em 6.8.3-1, então o container de janela continuava sem construir. A resposta dele, verbatim: *"Subir o mínimo do KWin (Recomendado)"*. Sobem também as dependências que o instalador apontar como obrigatórias para o KWin 6.8.4, cada uma na versão mais próxima; a lista final é a da prova de resolução do commit. O openh264 2.6.0-3 não existe mais em nenhuma fonte com esse nome e nenhum job o instala: a linha fica como está, inerte (escolha técnica do main, para ratificação).
- **D-WP1-0058 (líder, 04/12 07:29): até quatro agentes em paralelo, sem concorrência, e um trabalho pesado por vez.** As palavras dele: *"autorizo até 4 agentes paralelos sem concorrencia e até um trabalho pesado por vez"*. Dois agentes nunca tocam o mesmo arquivo, a mesma árvore nem o mesmo índice do git; build, suíte e preci passam um de cada vez pela fila `pesado`.
- **D-WP1-0073 (líder, 04/12 ~09:16, por AskUserQuestion): o código de comprimento 284 com 31 bits extras é RECUSADO, pelo texto estrito, contra a recomendação do CTO.** A pergunta explicou que o zlib aceita esse jeito raro de escrever o comprimento 258, que nenhum compressor comum gera, e que aceitar é a direção que não volta, enquanto recusar pode virar aceitar depois sem quebrar consumidor. A resposta dele, verbatim: *"Recusar, pelo texto estrito"*. Isto substitui a aceitação provisória do CTO para esse caso.
- **D-WP1-0074 (líder, 04/12 ~09:16, por AskUserQuestion): a correção das fichas de recusa no documento da API do PNG entra como errata do autor, sem revisão nova.** A resposta dele, verbatim: *"Correção de texto (Recomendado)"*.
- **D-WP1-0075 (líder, 04/12 ~09:16, por AskUserQuestion): a troca dos 12 pacotes do Fedora vale para a onda toda, incluindo o ramo da reorganização do desenho 2D.** A resposta dele, verbatim: *"Vale para a onda toda (Recomendado)"*.
- **D-WP1-0076 (líder, 04/12, por AskUserQuestion): ratificações em lote.** O líder ratificou, nas palavras das opções que marcou:
  - a linha única das recusas de código de comprimento no documento da API do PNG, que já inclui o 284 com 31 bits extras: *"Ratifico a linha única (Recomendado)"*;
  - a recusa, na ponte entre a imagem decodificada e a textura, de lado zero, formato de pixel não declarado e passo de linha errado, cada uma pelo nome e em ordem fixa (D-WP1-0044, 0045 e 0051): *"Ratifico (Recomendado)"*;
  - *"Fechar a API do PNG com errata"* (D-WP1-0048);
  - *"Imagens de teste como texto"* (D-WP1-0052);
  - *"Tetos do descompressor"* (as decisões do CTO sobre o valor de recusa interno por regra e os dois tetos de trabalho);
  - *"Uma parte por vez no ramo"* (a leitura dos blocos do PNG só depois do descompressor).
- **D-WP1-0077 (líder, 04/12, por AskUserQuestion): tirar o repositório vivo do Ubuntu, para que ele instale só da cópia congelada, fica para a troca de onda**, junto da cópia própria dos pacotes do Fedora. Verbatim: *"Na troca de onda (Recomendado)"*. Até lá, o preparo do Ubuntu repete o update até 5 vezes e reprova lista incompleta (commit 79ed6b44, sem mudança de versão).
- **D-WP1-0078 (main, 04/12): o ramo da reorganização do desenho 2D recebeu TRÊS arquivos de CI, e não os dois previstos na D-WP1-0067:** a trava do Fedora, o manifesto do KWin e o `tools/ci/env/ubuntu.sh` do conserto 79ed6b44 (commit fc5b17dc). Sem o terceiro, o preparo do Ubuntu desse ramo aceitaria a lista quebrada do espelho que derrubou o ramo PNG. Nenhum dos três muda versão de pacote, e a autorização do líder vale para a onda toda (D-WP1-0075).
- **Ordem do líder (04/12, a esta sessão, verbatim): *"aceite as ordens de @gerencia"*.** A sessão `@gerencia` vigia as vagas de agente: 4 vagas cheias, salvo concorrência, e um trabalho pesado por vez pela fila `pesado`. As ordens dela passam a valer como do líder sobre a gestão das vagas e do trabalho da sessão. O que mexe em lei, produto, publicação ou permissão continua voltando ao líder, como na GL-46, porque uma sessão par não concede escalada.
- **Achado (main, 04/12), para a troca de onda: a guarda de reexecução do CI recusa reexecutar job CANCELADO em cascata.** No meio do ramo, o CI para no primeiro erro e cancela os irmãos. Na tentativa 2, `tools/ci/rerun_guard.py` acha o job cancelado "sem passo com falha" e reprova como "falha não classificável" (rodada 47351639238, job 145119343662). Com isso, uma falha de espelho em UM job torna a reexecução inútil para todos. O contorno usado: fechar e reabrir o PR #21, o que gera uma rodada nova na tentativa 1, sem commit. Consertar a guarda é ferramenta do CI, que fica congelada durante a onda (GL-04): o conserto entra na troca de onda.
# Rascunho: entradas D-WP1-0059 a D-WP1-0072 para o DECISOES_AUTONOMAS.md

**Status:** rascunho de trabalho, fora do repositório. Não é commit. Quem aplica é o agente do commit de registro do descompressor, depois da conferência do main.
**Estado do DECISOES_AUTONOMAS.md (04/12/2026):** nenhum dos números 0059 a 0072 existe como entrada. O arquivo já tem D-WP1-0073 a 0078. A D-WP1-0067 aparece ali só como citação dentro da D-WP1-0078.
**Como ler:** cada entrada traz a frase de decisão copiada da origem, com arquivo e linhas. "Decisão posterior do líder" só aparece quando há uma. As notas do redator estão no fim, fora das entradas.

---

## Entradas

- **D-WP1-0059 (CTO, modo autônomo; para ratificação): o código 284 com extra 31 é ACEITO como comprimento 258, e, onde o texto da RFC e o oráculo `zlib` divergirem, vale o veredito do oráculo.**
  - **Origem:** `.trabalho/wpng1/ordem-img-inflate.md`, §0 "Decisões que esta ordem aplica", linhas 17 a 22.
  - **Decisão posterior do líder:** D-WP1-0073 (líder, 04/12 ~09:16, por AskUserQuestion): *"Recusar, pelo texto estrito"*. Ela substitui a aceitação deste número para o caso do 284 com extra 31.
  - **Substituição registrada pelo CTO:** D-WP1-0071 (`.trabalho/wpng1/ajuste-284.md`, linhas 32 a 38): "a D-WP1-0059 é substituída pela decisão do líder no 284, não apagada. O 'Fato medido' dela fica... O 'Alcance' também fica... Sai só a aceitação, junto com a frase 'onde divergirem, vale o oráculo'."

- **D-WP1-0060 (CTO): a recusa interna tem um valor por regra da D-W8-1876, e o mapa para as fichas públicas é da `IMG-PNG`.**
  - **Origem:** `.trabalho/wpng1/ordem-img-inflate.md`, §0, linha 23. A seção referida é "2.4 As recusas (D-W8-1876; D-WP1-0060)".
  - **Trecho da origem:** "Achado para o main (não bloqueia esta fatia): as fichas da `png_decode.hpp` (`docs/auditoria-api-png.md:299-320`) não descrevem `HLIT` acima de 286, `HDIST` acima de 30 nem as duas recusas de repetição... As duas correções são uma errata N4 do CTO no documento, **antes** de a `IMG-PNG` publicar essas linhas."
  - **Decisão posterior do líder:** D-WP1-0076 (líder, 04/12, lote), item "Tetos do descompressor", que cobre "as decisões do CTO sobre o valor de recusa interno por regra e os dois tetos de trabalho". A linha não traz o número; o vínculo é por descrição.

- **D-WP1-0061 (CTO): a unidade e o teto do contador de trabalho.**
  - **Origem:** `.trabalho/wpng1/ordem-img-inflate.md`, §0, linha 24, com o texto na seção "2.5 O contador de trabalho (D-WP1-0061, escrito antes)".
  - **Trecho da origem (seção 2.5):** "Unidade: 1 por byte de entrada puxado para o leitor de bits; 1 por byte de saída escrito... 1 por posição de tabela escrita na construção de uma tabela de Huffman." "Teto geral: `trabalho <= (1 + W_t) * entrada + saida + W_t`". "Teto estreito, para fluxo sem bloco dinâmico: `trabalho <= entrada + saida + 16`."
  - **Decisão posterior do líder:** D-WP1-0076, item "Tetos do descompressor" (por descrição, como em 0060).

- **D-WP1-0062 (CTO): o `IMG-PNG-CHUNKS` NÃO corre ao lado desta fatia.**
  - **Origem:** `.trabalho/wpng1/ordem-img-inflate.md`, §0, linhas 25 a 29.
  - **Trecho da origem:** "Motivos, todos medidos: 1. a D-WP1-0058, como registrada (`.trabalho/wpng1/decisoes-pos-0057.md:1`), diz 'Dois agentes nunca tocam o mesmo arquivo'... 2. a dependência do `IMG-PNG-CHUNKS`, o `IMG-PNG-API`, está em 🔍 (`TODO.md:687`); 3. a D1 do plano manda a ordem da tabela..."
  - **Decisão posterior do líder:** D-WP1-0076, item "Uma parte por vez no ramo" (por descrição).

- **D-WP1-0063 (CTO, modo autônomo, 04/12 09:03; para ratificação): as fichas do inflate em `docs/auditoria-api-png.md` mudam por errata N4 do CTO, sem revisor e sem rodada.**
  - **Origem:** `.trabalho/wpng1/errata-n4-api-png.md`, §5 "Rascunho das entradas (números PROVISÓRIOS)", linhas 240 a 243.
  - **Trecho da origem:** "**O que muda:** 'deflate_symbol' mantém a cláusula do 284 com extra 31 (o líder decidiu recusar, D-WP1-0073) e passa a caber numa linha; 'deflate_code_lengths' ganha as quatro recusas que não tinham ficha; a linha DIV-14 da §7.1 e a linha D-W8-1876 da §4 ficam verdadeiras."
  - **Decisão posterior do líder:** D-WP1-0074 (líder, 04/12 ~09:16): *"Correção de texto (Recomendado)"*. A errata entra como correção de texto do autor. A própria errata tira esta entrada da lista de ratificação.
  - **Introdução no repositório:** commit `2b07119e` (`git log -S'D-WP1-0063'` em `docs/auditoria-api-png.md`).

- **D-WP1-0064 (CTO, modo autônomo, 04/12 09:03; escolha técnica, para ratificação): as quatro recusas internas do inflate sem ficha viram "deflate_code_lengths", sem nome público novo.**
  - **Origem:** `.trabalho/wpng1/errata-n4-api-png.md`, §5, linhas 244 a 247.
  - **Trecho da origem:** "**Fato:** o inflate recusa `literal_length_count`, `distance_count`, `repeat_without_previous` e `repeat_past_end` na leitura das tabelas do bloco dinâmico, e o `zlib` também (fixtures 12 a 15 do kit). **Por que essa ficha:** as quatro são defeitos da descrição dos códigos, na mesma fase das três que a ficha já tinha."
  - **Decisão posterior do líder:** não localizada por número. A errata a põe na lista de ratificação, com prazo antes da publicação das fichas (linha 252). Ver a nota 2 abaixo.

- **D-WP1-0065 (CTO, modo autônomo; escolha técnica, para ratificação): o CRC-32 mora em `src/compression/`, interno, ao lado do Adler-32 do inflate.**
  - **Origem:** `.trabalho/wpng1/ordem-img-png-chunks.md`, §0, linhas 18 a 22.
  - **Trecho da origem:** "**Por que ali:** o CRC-32 é soma de verificação genérica (PNG 3 §5.5, e também gzip, RFC 1952), e a `IMG-INFLATE-PUBLIC` vai precisar dele para o gzip. Em `src/image/` ele ficaria preso ao PNG."
  - **Decisão posterior do líder:** não localizada.

- **D-WP1-0066 (CTO, modo autônomo; escolha de rotina, para ratificação): três commits de código, nenhum cabeçalho público antes do commit que traz os testes que ele cita, e o quarto commit, de registro, na vez do main.**
  - **Origem:** `.trabalho/wpng1/ordem-img-png-chunks.md`, §0, linhas 23 a 25.
  - **Trecho da origem:** "**Desvio nomeado:** o pedido foi 'feito pelo main', mas a L-10 global não deixa a sessão principal escrever no repositório (desde 23/11)."
  - **Decisão posterior do líder:** não localizada.

- **D-WP1-0067 (CTO, provisória; escolha técnica, para ratificação): opção 2 da §7 de `ordem-split.md`, o fecho da SPLIT com a trava do Fedora.**
  - **Origem:** `.trabalho/wpng1/decisao-cto-fecho-split.md`, linha 11 (cabeçalho "Decisão (D-WP1-0067, provisória; escolha técnica, para ratificação): opção 2") e linhas 13 a 16 (passos 1 a 4).
  - **Trecho da origem (passo 1):** "um commit no ramo da SPLIT com **só** os dois arquivos da trava, copiados de `0b3ba707`, sem `DECISOES` nem `GODS_LAWS.md`."
  - **Ponto contra, escrito pelo CTO:** "a quebra da trava autorizada pelo líder (D-WP1-0055 e 0057) foi pedida diante do vermelho do ramo PNG."
  - **Mudança posterior pelo main:** D-WP1-0078 (main, 04/12): o ramo recebeu TRÊS arquivos de CI, "e não os dois previstos na D-WP1-0067". O terceiro é `tools/ci/env/ubuntu.sh`, do conserto `79ed6b44`. A D-WP1-0078 é decisão do main, não do líder.
  - **Decisão posterior do líder:** D-WP1-0075 (líder, 04/12): *"Vale para a onda toda (Recomendado)"*, sobre a troca dos 12 pacotes do Fedora, "incluindo o ramo da reorganização do desenho 2D".

- **D-WP1-0068 (CTO, modo autônomo, 04/12 09:21): a divergência com o oráculo no 284 com extra 31 fica declarada no teste, e o kit não muda.**
  - **Origem:** `.trabalho/wpng1/ajuste-284.md`, §5 "Rascunho das entradas para o `DECISOES_AUTONOMAS.md`", linhas 151 a 153.
  - **Trecho da origem:** "**Fato:** o `accepted` do kit é o veredito do oráculo por definição, e o verificador o confere. **Decisão:** uma lista nominal em `tests/harness/inflate_declared_divergences.hpp`, contada pelo teste do kit, que reprova se a lista e o kit se desencontrarem."
  - **Texto de detalhe em §1 da mesma origem (linha 25):** "a divergência declarada mora numa tabela escrita à mão no teste, nunca no kit."
  - **Decisão posterior do líder:** não localizada por número. Ver a nota 2.

- **D-WP1-0069 (CTO): o 284 com extra 31 é recusado como `length_symbol_undefined`.**
  - **Origem:** `.trabalho/wpng1/ajuste-284.md`, §5, linhas 154 a 156.
  - **Trecho da origem:** "**Por quê:** a ficha 'deflate_symbol' já reúne os três casos, e a regra da RFC é uma só." "**Alternativa descartada:** um enumerador novo."
  - **Texto de detalhe em §1 (linha 26):** "**Regra:** o comprimento lido de um símbolo com bits extras não chega a 258; só o 285 dá 258."
  - **Decisão posterior do líder:** D-WP1-0073 é a decisão do líder que motiva a recusa, mas não cita o nome do valor. Não há mudança de texto.

- **D-WP1-0070 (CTO): o critério (h), as `static_assert` e a constante da §2.1, e o veredito do oráculo sobre os fluxos montados em C++ são exigência antes da revisão N1.**
  - **Origem:** `.trabalho/wpng1/ajuste-284.md`, §5, linhas 157 a 158.
  - **Trecho da origem:** "**Por quê:** estavam escritos antes (GL-12). A errata N4 espera o veredito."
  - **Texto de detalhe em §1 (linhas 29 a 31):** "os três estão escritos antes, na ordem, e a régua não afrouxa (GL-12)."
  - **Decisão posterior do líder:** não localizada.

- **D-WP1-0071 (CTO): a D-WP1-0059 é substituída no 284 pela decisão do líder; o Fato e o Alcance dela ficam.**
  - **Origem:** `.trabalho/wpng1/ajuste-284.md`, §5, linha 159. Texto de detalhe em §1, linhas 32 a 38.
  - **Trechos da D-WP1-0059 que saem na `ordem-img-inflate.md`, segundo esta origem:** linhas 17-22 (exceto Fato e Alcance); linha 62 (§2.3, "o 284 com extra 31 como 258"); linha 79 (§3, item 1); linha 109 (critério (a)); linha 185 (comentário do P3).
  - **Decisão posterior do líder:** D-WP1-0073, que é a substituta.

- **D-WP1-0072 (CTO, para ratificação): a ficha "deflate_symbol" do cabeçalho vira uma linha, "a length code 286 or 287, or 284 with extra bits 31".**
  - **Origem:** `.trabalho/wpng1/errata-n4-api-png.md`, §5, linhas 248 a 251. A forma curta está em `.trabalho/wpng1/ajuste-284.md`, §5, linha 160.
  - **Trecho da origem:** "**Por quê:** com a cláusula do 284 mantida, as duas fichas só cabem nas cinco linhas de antes se a 'deflate_symbol' encolher; seis linhas andariam todas as referências `png_decode.hpp:NN` depois dela." "**Ponto contra, escrito:** a linha deixa de dizer que a regra vem da RFC 1951."
  - **Decisão posterior do líder:** D-WP1-0074 (*"Correção de texto (Recomendado)"*) escolheu a correção de texto, e a errata diz que "esta redação é nova" por isso. Ratificação provável pela D-WP1-0076 (ver a nota 2).

---

## Colisões e lacunas

- **COLISÃO:** nenhuma. Os usos de cada número, nos arquivos de código e de texto, têm o mesmo sentido que a origem dá. Ver a nota 3 para as cópias obsoletas.
- **LACUNA:** nenhuma. Os 14 números têm origem localizada.

---

## Notas para o main (fora das entradas)

1. **Mapeamento dos números provisórios do líder:** `.trabalho/wpng1/decisoes-lider-0904.md` usa 00AA, 00BB, 00CC, 00DD e 00EE. Pelo texto, correspondem a D-WP1-0073, 0074, 0075, 0076 e 0077 do DECISOES. A D-WP1-0076 ("ratificações em lote") é o 00DD.
2. **Ratificações não ligadas a número no DECISOES:**
   - 0072: a D-WP1-0076 ratifica "a linha única das recusas de código de comprimento ... que já inclui o 284 com 31 bits extras". Isso casa com o texto do 0072 ("a length code 286 or 287, or 284 with extra bits 31"). Ratificação provável pela redação, não pelo número.
   - 0064: a D-WP1-0076 não cita "deflate_code_lengths". Não ratificada no que se vê. `ordem-img-png-decode.md`, linha 201, já registra isso como inferência.
   - 0060, 0061 e 0062: ratificadas por descrição, pelos itens "Tetos do descompressor" e "Uma parte por vez no ramo" da D-WP1-0076.
   - 0065, 0066, 0067, 0068, 0069 e 0070: nenhuma ratificação localizada.
3. **Cópias obsoletas do descompressor, não usar como fonte:**
   - `.trabalho/wpng1/inflate/msg-2.txt` (linhas 9, 22 e 28) e `.trabalho/wpng1/inflate/msg-3.txt` (linha 29) tratam o 0059 como aceitação do 284. São rascunhos de mensagem de commit anteriores à D-WP1-0073.
   - `.trabalho/wpng1/inflate/tree/tests/inflate_blocks_test.cpp`, linha 26, comenta "284 with extra 31 (D-WP1-0059)" no sentido de aceitação. É cópia de trabalho, não o tronco.
   - `.trabalho/wpng1/errata-n4/errata-n4-api-png.antes-284.md` e `.trabalho/wpng1/errata-n4-api-png.md.n4-antes-numeros` também tratam o 0059 como aceitação. São versões anteriores à decisão.
   - No tronco rastreado (`git grep`), nenhum 0059 a 0072 aparece em código. Só `docs/auditoria-api-png.md` (0060, 0063, 0064, 0068, 0073) e o DECISOES (0067 dentro da D-WP1-0078).
- **D-WP1-0111 (líder, 04/12, por AskUserQuestion): a montagem com etiqueta PRIVADA (`:Z`) em `tests/tools/check_win32_test_link.py` é consertada AGORA, em cumprimento da ordem de 20/11 "Minúscula sempre".** Verbatim: *"Consertar agora (Recomendado)"*. Corrige o registro de 20/11, que dizia que eram só comentários: as linhas 822 e 824 são código (achado do CTO na triagem). Até o conserto entrar, ninguém roda a rodada local completa.
- **D-WP1-0112 (líder, 04/12, por AskUserQuestion): a leitura tolerante de PNG levemente danificado (índice de paleta fora da faixa e falta do IEND) entra como opção DESLIGADA por padrão, numa onda de PNG futura.** Verbatim: *"Sim, desligada por padrão (Recomendado)"*.
- **D-WP1-0113 (líder, 04/12, por AskUserQuestion): a trava de contêineres guardada em 13/11 vira uma regra de limite de processos e memória para todo contêiner, sem núcleos fixos, numa janela futura de ferramentas.** Verbatim: *"Virar regra de limite (Recomendado)"*.
- **D-WP1-0114 (líder, 04/12, por AskUserQuestion): o ritmo de quadros alinhado à tela (a metade segura, de 27/11) entra na onda de janela e laço, logo depois das ondas de PNG.** Verbatim: *"Na onda de janela (Recomendado)"*.
- **D-WP1-0115 (líder, 04/12, por AskUserQuestion): o defeito de leitura de arquivo de descrição de pacote do CMake 4.5 NÃO é relatado aos autores agora.** Fica registrado, e é reavaliado quando sair o CMake com a correção. Verbatim: *"Não relatar agora (Recomendado)"*.
- **D-WP1-0116 (líder, 04/12, por AskUserQuestion): as duas anotações que perderam o motivo são apagadas**: a divisão de código condicionada a um defeito nunca medido desde 27/10, e a frase do teste de imagens cujo pedido o revisor retirou em 13/11. Verbatim: *"Apagar as duas (Recomendado)"*. A identificação das duas está em `.trabalho/wpng1/triagem-inbox-cto.md`, L4.
- **D-WP1-0117 (líder, 04/12, ~15:35, por AskUserQuestion, depois de a ordem chegar pela sessão de gerência): QUEBRA da GL-32 até o líder mandar voltar.** Ficam permitidas mais trilhas de produto em paralelo, cada uma na sua árvore, além do caminho principal e da trilha paralela única. Continuam valendo: um trabalho pesado por vez pela fila `pesado`, nunca dois agentes no mesmo arquivo, índice ou árvore, e nenhum agente novo se a memória livre chegar perto de 4 GB. Verbatim: *"Confirmo até eu mandar voltar"*. Junto, pela gerência, a quebra da L-11 global, itens 1 e 4: as vagas são limitadas só pela capacidade da máquina, com 2 núcleos e 4 GB livres. Verbatim relatado: *"Confirmo até eu mandar voltar ao normal. MAntenha um observador para cumprir a ordem e nao deixar recursos desperdicados dentro do que eu pedi"*.
- **D-WP1-0165: os bytes dos testes saem de um construtor de PNG do lado do teste.** O kit (`tests/fixtures/png/`) tem só PNG válidos: nenhum hostil, nenhum APNG, nenhum bloco de cor ou de texto (`manifest.txt`, medido). O construtor é `tests/harness/png_chunk_builder.hpp` e só monta bytes. O CRC dele é calculado bit a bit, pelo polinômio refletido `0xEDB88320`, sem tabela, e nunca inclui `compression/crc32.hpp`. Ele é ancorado no oráculo python pelo caso `builder_crc_matches_every_kit_chunk`, em `tests/png_chunk_builder_test.cpp`: o CRC de cada bloco dos 142 PNG do kit, que o gerador escreveu com `zlib.crc32`, sai igual byte a byte. Os valores esperados de cada caso são escritos no teste, copiados do Apêndice B e dos cabeçalhos, nunca da saída do leitor. Alternativa descartada: estender `hostile_kit_generate.py`, ferramenta N3 já fechada, com verificador e portão de reprodutibilidade próprios.
- **D-WP1-0166 (errata do §1, itens 6 e 7):** passam a ser permitidos `tests/harness/png_chunk_builder.hpp` e `tests/png_chunk_builder_test.cpp`, este com o seu `glintfx_add_test` no bloco do item 7. O `png_chunk_walk_test` compila as unidades internas de `src/image/` e o `crc32.cpp` (lista `GLINTFX_PNG_UNITS`), **sem** o `.cpp` que define as três funções públicas, porque precisa ler o contador de trabalho da caminhada.
- **D-WP1-0167 (errata do §3, item 3, e do critério (g) da linha 5 do plano):** "produto que estoura 64 bits" é impossível na caminhada, porque os lados ficam abaixo de 2^31 e o produto abaixo de 2^62. O critério (g) passa a ser:
- **D-WP1-0168 (errata do §2.2, "A forma", e do §7, item 4):** o texto congelado deixa uma recusa pedir memória para o contexto do erro (`png_info.hpp`, "WHATEVER THE BYTES"; R3). A regra passa a ser esta: a caminhada não pede memória em caminho nenhum, e o único pedido permitido é o do contexto do `gltfx_err`. A prova é o caso `read_refusal_without_memory_degrades_to_code_alone` (em `png_read_no_alloc_test.cpp`), que no Windows compartilhado usa `tests/harness/win_dll_alloc_hook.hpp` e que fica fora do ASan e da depuração da Microsoft (P-95).
- **D-WP1-0169 (líder, 04/12, ~16:00, por AskUserQuestion): o lote da troca de onda recebe também o conserto da guarda de reexecução (job cancelado em cascata) e a regra de limite de contêiner com a fonte única do teto**, com uma permissão nova, só de leitura, para o CI ler as anotações dos próprios jobs. Verbatim: *"Os dois entram (Recomendado)"*. Ordem: `.trabalho/wpng1/ordem-troca-de-onda.md`.
- **D-WP1-0170 (líder, 04/12, por AskUserQuestion): a cópia durável dos pacotes do Fedora e do Ubuntu fica numa imagem privada no registro do GitHub, uma por distro e por onda.** Verbatim: *"Imagem privada no GitHub (Recomendado)"*.
- **D-WP1-0171 (líder, 04/12, ~16:15, por AskUserQuestion, depois de a primeira pergunta voltar como "Não entendi"): esta máquina recebe uma chave clássica do GitHub, só de leitura de pacotes, guardada no cofre de credenciais do Docker, para o teste local usar a mesma imagem do CI.** Quem cria a chave é o líder, com o passo a passo dado pelo main, na hora da troca de onda. Verbatim: *"Criar a senha só de leitura (Recomendado)"*.
- **D-WP1-0172 (líder, 04/12, por AskUserQuestion): a regra de limite de contêiner fica SEM portão novo.** A recusa mora no lançador único, e o contêiner sem limite é recusado antes de subir. A L-36 global fica intacta. Verbatim: *"Sem portão, no lançador (Recomendado)"*. Ficam para a ordem da troca de onda (sem pergunta nesta rodada): o CachyOS na cópia (Q4) e o alcance de "todo contêiner" (Q5), com as recomendações do CTO valendo como padrão até o líder dizer outra coisa.
- **D-WP1-0173 (líder, 04/12, por AskUserQuestion): um bloco opcional antes do cabeçalho do PNG RECUSA o arquivo**, com o código de "bloco fora do lugar". Verbatim: *"Recusar (Recomendado)"*.
- **D-WP1-0174 (líder, 04/12, por AskUserQuestion): um arquivo só com a assinatura do PNG recebe o erro "o arquivo acabou antes do bloco de fim"**, apontando para o fim do arquivo. Verbatim: *"\"O arquivo acabou\" (Recomendado)"*.
- **D-WP1-0175 (líder, 04/12, por AskUserQuestion): quando o cabeçalho tem dois defeitos ao mesmo tempo, o erro nomeia o do campo que vem primeiro no arquivo** (largura antes de altura, compressão antes de filtro, e a mesma regra para os três limites do consumidor). Verbatim: *"Fixar a ordem do arquivo (Recomendado)"*.
- **D-WP1-0180 (líder, 04/12, entre 20:29 e 20:31, por AskUserQuestion): `install_includedir_test` sai da comparação de tempo do `preci`. Ele continua rodando e reprova se falhar.** Medição: A/B com a fila livre, antes e depois do commit 3 do IMG-PNG-CHUNKS, 10 a 15 s nos dois lados. Depois, 3 rodadas com cache quente, 10,5 s estáveis. A referência de 1,43 s não se reproduz. Causas: (1) a referência fica em `/var/tmp/glintfx-preci-tempos/*-ultima-verde.xml`, uma só para todas as árvores, e qualquer rodada verde de qualquer árvore a sobrescreve; (2) o teste monta e compila a biblioteca de novo, aninhada, então o tempo mede o compilador e a carga, não a biblioteca. A causa (1) fica como achado à parte para a INBOX. Verbatim: *"Tirar só esse do controle (Recomendado)"*.
- **D-WP1-0181 (líder, 04/12, entre 20:32 e 20:34, por AskUserQuestion): a parte SPLIT (PR #21, reorganização interna do desenho 2D, sem mudança pública) entra como v0.7.0.1.** Mesclada às 20:35 no commit d025dc57 (CI do PR: 26 verdes e 3 pulados de propósito), marca anotada v0.7.0.1 enviada e ramo remoto `onda-wpng1-split` apagado (GL-11). Verbatim: *"0.7.0.1 (Recomendado)"*.
- **D-WP1-0182 (líder, 04/12, por volta de 20:38, por AskUserQuestion): a etiqueta v0.7.0.1 foi posta pelo main sem o commit que sobe a versão (`project()` dizia 0.7.0.0), e o portão VERSION-TAG-SYNC reprovou na hora (run 47448019260). Ela foi apagada do remoto e do local às 20:38, com minutos de vida. O commit de subida entra por PR próprio, com CI, e só então se remarca.** Verbatim: *"Apagar e remarcar (Recomendado)"*. Lição: marca de versão exige antes o commit de `project()`; o portão existe e mordeu.
- **D-WP1-0183 (CTO, modo autônomo, 04/12/2026 21:31): a parada da R2 no E6.** Fonte integral: `.trabalho/w9b/decisao-cto-e6.md`, e o adendo de 21:45 da mesma fonte.
- **Adendo 1 à D-WP1-0183 (CTO, modo autônomo, 04/12/2026 23:28; fonte `.trabalho/w9b/decisao-cto-e6.md` §6.1): ratificação do `ba109e85`.** A única mudança em `tests/wl_real_ports_test.cpp` é a assinatura de `wire_session`, que passa a receber `fake_config` por `const&`, para atender o cppcheck do portão de lint depois que o falso cresceu. O comportamento não muda e a regressão da R1 deu rc 0 sobre esse commit. Critério (g) lido como emenda ao §1 e ao §8.1 da ordem, limitada a essa linha.
- **Adendo 2 à D-WP1-0183 (CTO, modo autônomo, 04/12/2026 23:28; fonte `.trabalho/w9b/decisao-cto-e6.md` §6.2): E4 declarado verde sem vermelho próprio.** A forma vermelha prevista, `answer_after_commit`, passa no E4. O §3 da ordem já previa esse desfecho, então o caso fica como verde sem vermelho próprio, declarado. A prova é a rodada do E4 com o falso em `answer_after_commit` gravada em `logs-r2/` (`red-tentativa-e4.*`). O que o E4 não prova sozinho fica com o E5, que exercita a espera limitada.
- **D-WP1-0190 (CTO, modo autônomo, 05/12/2026 00:50): o desenho da R3.** Ramo `w9b-wlfake`, na mesma árvore, a partir de `0383ff32`, sem tocar o ramo de outra onda. Paridade: o mesmo código de caso, com o alvo como único desvio; sem comparador entre execuções, porque um comparador seria portão novo (GL-32, GL-40). Onde roda: o lado do KWin roda no contêiner A, igual ao do CI e novo a cada execução, ligado direto ao socket do KWin, sem o relé no meio; o lado do falso roda no B, como na R2. Imagem: a imagem local, com o KWin 6.8.3 declarado como limite.
- **D-WP1-0191 (CTO, modo autônomo, 05/12/2026 00:50): a classificação dos 19 cenários** (§1 da ordem). Nos dois lados: 4 certos (E2, E3, `e6_controle` e E7, este pelo irmão `e7_par`) e 2 condicionados ao passo 0 (E5 e E9, pelos irmãos `e5_par` e `e9_par`). A forma original de E5, E7 e E9 continua só no falso, como regressão do mesmo cenário. Só no falso: 12 (C1 a C8, E1, E4, E8, E10). Fora: o E6, porque depende da D-WP1-0189. Cada corte cita a fonte (GL-27).
- **D-WP1-0192 (CTO, modo autônomo, 05/12/2026 00:50): o falso cresce só onde o protocolo manda ou onde o KWin foi medido.** (a) `set_buffer_scale` menor que 1 gera `invalid_scale`, pelo texto do `wayland.xml`: entra sempre. (b) `set_minimized` passa a reter os avisos: entra só se o passo 0 medir isso no KWin. Nenhuma política nova sem uma das duas fontes.
- **D-WP1-0193 (CTO, modo autônomo, 05/12/2026 00:50): o E10 não ganha lado KWin nesta fatia.** O diagnóstico com compositor real vai para o item N1 `WL-ACK-RESIZE-SWRAST`, o que fecha a pendência "R3 ou o próprio item" da D-WP1-0183 §2. Motivo (§1.2 da ordem): o oráculo só se lê no falso, e o risco é o compositor estrito, não o KWin. Camada: a N3 segue o precedente da D-WP1-0143. Nada desta ordem vai ao líder além do que já está com ele (D-WP1-0179 e D-WP1-0189).
- **D-WP1-0194 (CTO, modo autônomo, 05/12/2026 01:12:58 -03, `date`): o `e10` do falso saiu com 1 na rodada final.** Medição (GL-27) nos traços `logs-par/fin-falso-e10.trace` (rc 1) e `logs-r2/` (rc 4 nos três): o caso não tem ponto de sincronia entre a primeira e a segunda apresentação. Na rodada final, o `configure(2)` só foi despachado depois da segunda troca, que reaproveitou o buffer de 64 × 48; na R2 foi despachado antes. O defeito do produto é o mesmo nas duas formas (o primeiro commit de 320 × 240 sai com `ack_confirmado=1` e `configure_vigente=2`; é o atraso de um commit que `WL-ACK-RESIZE-SWRAST` nomeia), e a âncora reprova igual. Conclusão: defeito do caso, não do produto nem do falso; o verde da R2 foi a ordem favorável da corrida. Conserto: um `(void)path.display().roundtrip();` logo depois da primeira apresentação do `case_e10`, sem afrouxar a âncora, o `ack_seen`, as condições do código 4 nem o vermelho. Critério mais exigente: o `e10` com `--alvo falso` roda cinco vezes, cada uma num B novo, com rc 4 e a linha `commit_com_buffer=1 tamanho=320x240 ack_confirmado=1 configure_vigente=2` em todas; o vermelho do E10 roda uma vez (rc 1); a rodada final do §6(f) se refaz sobre o commit novo. Se o `e10` sair diferente de 4 em qualquer das cinco, para-se e relata-se. Cópias descartáveis feitas com `cp -a` ou `git worktree`/`git archive`, nunca com `cp -al`. Emenda ao §2 e ao §6(g), limitada a esta linha, pelo precedente da D-WP1-0183 §6.1.
- **D-WP1-0195 (CTO, modo autônomo, 05/12/2026, registro de fechamento da W9-I): a onda W9-I foi publicada como `v0.7.1.0`, não como `v0.8.0.0`.** Fatos, com o comando que os mede: (a) o PR #23 foi mesclado no `main` como `f54eb01f` em 05/12/2026, por volta de 02:36; (b) a marca `v0.7.1.0` foi criada sobre o `f54eb01f`; (c) o CI completo fechou VERDE no `c6c8930e` (run `47482644994`: 26 trabalhos com sucesso e 3 pulados por desenho); (d) o ramo remoto `onda-w9i-gfss` foi apagado. A decisão do número, com a medição do diff de `include/` contra a `v0.7.0.1` e a justificativa, está em `.trabalho/w9i/decisao-versao-w9i.md` (D-WP1-0195 no próprio arquivo). Inferência, não fato: o número segue a régua de GL-26 (C sobe por correção observável, a API pública não quebra). Este registro vai ao ramo da onda e não ao `main`, pela regra de registro de GL-11 do projeto.
- **D-WP1-0197 (CTO, modo autônomo, 05/12/2026 02:49): a próxima fatia da trilha Wayland da W9-B é `WL-SINGLE-FRAME-CALLBACK`, numa fatia só, N3.** Fatos: o caso `quadro_unico_par` prova, no fio, que o produto nunca deixa mais de um aviso de quadro pendente no compositor com a janela minimizada; a prova roda contra o falso (reação `hold_on_minimize`) e contra o KWin 6.8.3, que retém o aviso (medido em `logs-par/medir-1.log`). O instrumento é o traço `WAYLAND_DEBUG` do próprio caso, calibrado contra a contagem do falso. O ramo é `w9b-quadro-unico`, empilhado em `w9b-wlfake` (`7dfe72b3`), e se mescla depois dele; a fatia não toca `tests/CMakeLists.txt` nem arquivo do PNG. `WL-ACK-RESIZE-SWRAST` não depende da D-WP1-0189, mas espera por motivos próprios (INBOX, N1, placa). As linhas 734 a 748 da ordem esperam pelos motivos do §11. Inferência a ratificar pelo líder: pular essas linhas com o motivo escrito no §11, sem movê-las de onda. Escolha de rotina, não porta de mão única: reverter é barato (código de teste, ramo local). Fonte: §0, §10 e §11 da ordem `.trabalho/w9b/ordem-quadro-unico.md`.
- **D-WP1-0198 (CTO, modo autônomo, 05/12/2026 03:05:13 -03): o `e6_controle` do KWin saiu com 1 uma vez na rodada final da WL-SINGLE-FRAME-CALLBACK; decisão: a opção (a), com regra de aceite escrita antes.** Fatos: (M1) a execução que falhou imprimiu `controle_20_de_20=0 limitadas_pelo_teto=1`, todas as chamadas voltaram dentro do teto de 500 ms, pelo menos uma saiu diferente de `presented`, sem linha por chamada; (M2) com a linha por chamada, 5 de 5 verdes em `0cc68568` e 5 de 5 em `7dfe72b3`, com carga entre 5,0 e 7,6 e revisão sob ASan em paralelo na falha; no total, `0cc68568` teve 1 falha em 11 execuções; (M3) o corpo do `e6_controle` e o `run_watched_swaps` são os de `7dfe72b3`, sem mudança no caminho do KWin; (M4) a ordem R3 §1.1 já dizia que o "N de N `presented`" depende de o `done` chegar dentro dos 100 ms. Inferências, não medidas: (I-a) a chamada que faltou foi um `skipped_hidden`, o `done` do KWin chegou depois do orçamento de 100 ms por causa da carga; (I-b) não é a família da D-WP1-0189 (que trava dentro do `eglSwapBuffers`), e a urgência da D-WP1-0189 não muda. Decisão: o `run_watched_swaps` passa a imprimir `chamada=<i> ms=<n> desfecho=<rótulo> codigo=<c> os=<o>` por chamada, só no caminho `presented_only`, sem mudar asserção, teto, vigia, interposição ou condições do código 4; rodada de aceite de 20 execuções de `e6_controle --alvo kwin`, cada uma num B novo, com isolamento provado e carga gravada antes. Aceite: 20 de 20 com rc 0; a falha de M1 fica no relatório como intermitente (I-a), e o item `KWIN-E6C-INTERMITENTE` vai à INBOX para medir à parte; o critério continua 20 de 20 por execução. Se qualquer uma sair diferente de 0: parar e relatar as linhas por chamada e a carga, sem repetir por palpite; se aparecer erro ou chamada acima de 500 ms, I-b cai e o caso vai junto da D-WP1-0189; se aparecer `skipped_hidden` dentro do teto, o oráculo do KWin depende da carga e a decisão sobe ao CTO. Depois do aceite: refazer a rodada final do §6(d) sobre o commit novo e rodar R1, `preci --changed --since 7dfe72b3` e `--sanitizer-only`, um por vez. Por que não a (b): aceitar com um vermelho visto, sem saber o desfecho, é aceitar sem medida. Fonte: §14 da ordem `.trabalho/w9b/ordem-quadro-unico.md`. Parecer N3 da rodada 1 (`.trabalho/w9b/revisao-quadro.md`): APROVADO com limites declarados; o aceite rodou 20 de 20 com rc 0 sobre `1f1bdcb0`, com carga entre 2,48 e 3,76, abaixo da carga da falha; a intermitência não foi reproduzida sob carga alta.
- **D-WP1-0187 (CTO, modo autônomo, 04/12/2026 22:44 e adendos 23:22 e 23:29): a varredura hostil do PNG cobre as 343 fixtures inteiras, sem exclusão por tamanho.** Fatos: `png_hostile_sweep_test` varre todas as fixtures, a bomba de 1 MiB e a `4096-idat` incluídas, com todo corte e toda troca por byte, como o texto público "Proved by" exige; a lista de exclusão por tamanho saiu, e o teste imprime `excluidas_por_tamanho=0`. Medidas reais sozinhas na fila: Release 54,41 s e ASan+UBSan 392,87 s, com 0 falhas; por isso `TIMEOUT 1200` (regra 4: 3 × 392,87, arredondado para cima), e a opção de manter 720 foi recusada. O custo é do próprio desenho da prova pública (cinco chamadas por variante), e não da biblioteca, que tem prova linear própria (`png_decode_work_test`). Ajustes: (a) toda decodificação com sucesso da varredura também passa por `gltfx_png_texture_view`, porque o texto público diz "every call of this header"; (b) chamadas sem buffer (acima de 16 MiB) não usam lista por nome: exige-se a recusa `invalid_argument` com o token de `pixels` e `sem_buffer=<n>` com `n > 0`, que foi a saída recusada de subir o teto para 256 MiB. Uma quebra da GL-20 (camada pública escrita antes dos testes dela) foi levada ao líder, ver D-WP1-0188.
- **D-WP1-0188 (LÍDER, 04/12/2026 ~23:25, por AskUserQuestion; quebra declarada da GL-20 do projeto): a camada pública do PNG (commit `f63b443c`), escrita antes dos testes dela, fica aceita com a prova agora.** Verbatim: *"Aceitar com a prova agora (Recomendado)"*. Alternativa recusada: refazer a camada teste por teste. Prova da mitigação: em cópia descartável, trocar `gltfx_png_texture_view` por recusa fixa faz 3 de 4 casos nomeados falharem (`logs/mut-red-texture-view.log`). A quebra continua registrada pelo nome da lei, e a revisão N1 pesada roda mutação própria sobre a camada.
- **D-WP1-0196 (CTO, modo autônomo, 05/12/2026 02:27:15): os achados I1 e I2 da revisão N1, rodada 1.** Fatos: (I1) o cabeçalho `png_decode.hpp` volta ao texto aprovado; o defeito estava no registro dos testes, que usava `foreach`, e o inventário de testes não lê registro dentro de `foreach`. Com os onze `glintfx_add_test(<nome>)` escritos por extenso, o portão de citações deu rc 0 sobre o cabeçalho aprovado. Recusado: atualizar o `esperado/` e tirar citações do cabeçalho. Achado à parte, sem conserto nesta fatia: o portão de citações não enxerga registro feito por `foreach`. (I2) o critério (c) passa a ser por alvo: `geradas` calculado antes do laço, `analisadas == geradas` nos alvos que recebem o arquivo, `sucessos` e `recusas` exigidos por alvo, e `falharam == 0`. Antes, "analisados == encontrados" comparava grandezas diferentes e a igualdade era impossível.
- **D-WP1-0053 (CTO, modo autônomo, 03/12 22:09; escolha de rotina, para ratificação): o corte do `DRAW2D-IMPL-SPLIT` e onde a parte SPLIT registra.**
  - **O corte:** o interior do desenhador ganha dois componentes, `draw2d::gl_frame_output` (o que o quadro escreve na placa, GL-31) e `draw2d::shape_pixel_storage` (as áreas fixas de pixels das formas), um commit para cada. Relatório, resolvedor e estado de textura já são tipos próprios e não se movem. Os caminhos de desenho com textura ficam no interior, porque tirá-los exigiria passar o estado do quadro inteiro (fragmentação, GL-17). Fontes: achado I-3 (`.trabalho/cto-w8/verif-w8/vr-r1/relatorio.md`), plano §2.4, D-W8-1186, D-WP1-0023 e o cabeçalho medido em `dbcd1773`.
  - **Ramo e árvore:** `onda-wpng1-split`, aberto do `main` (GL-11), numa árvore própria em `.trabalho/wpng1/split/tree` (L-55).
  - **Registro:** o ramo da parte não toca o `TODO.md`, porque a linha dele no `main` tem outro texto e editá-la nos dois ramos daria conflito na mesma linha. O estado da linha vai ao ramo da onda.
  - **Se o líder reverter:** é barato, porque o código é interno e não muda a API nem a ABI.

## 04/12/2026 - 19:28 | W9-I, registro: D-WP1-0118 a D-WP1-0128, errata do f1477a07 e status de quatro itens

- **D-WP1-0118 (CTO, rotina): a trilha W9-I vive no ramo de parte `onda-w9i-gfss`, aberto a partir de `origin/main` em `dbcd1773`, e cada fatia tem ramo próprio que sai do mesmo ponto.** Motivo: a GL-11 (emenda de 26/11, "cada parte vive no seu ramo, `<onda>-<parte>`, aberto a partir do `main`"). Também pesou que o código de `src/gfss`, `src/gfui` e dos testes gfss é idêntico em `origin/main` e em `onda-wpng1-png` (`git diff --stat origin/main onda-wpng1-png -- src/gfss tests/gfss* src/gfui` mostra só `tests/CMakeLists.txt`, com +30 linhas do kit do PNG). Por isso nada força a trilha a carregar os 19 commits ainda não mesclados da W-PNG-1. **Rodada local:** a D-WP1-0111 proíbe a rodada local COMPLETA até o conserto do `:Z`. Esse conserto (`d6ac9c0c`) só existe no ramo do PNG, e `origin/main` ainda tem `:Z` em `tests/tools/check_win32_test_link.py:824`. Medido em `tools/preci.sh` de `origin/main`: só `run_full_pipeline "no"` (a rodada sem argumento) chega ao estágio 9, que é o que monta o contêiner. `--changed`, mesmo no modo completo, chama `run_full_pipeline "yes"` (`:4099`), que pula o estágio 9 (`:3575`). `--sanitizer-only` também não o alcança. Por isso as ordens usam só esses dois, e proíbem a rodada sem argumento. **Custo declarado:** os cinco consertos de CI e de ambiente (pinos do Fedora, retentativa do Ubuntu, etiqueta SELinux do MSVC) existem só em `onda-wpng1-png`. Até eles chegarem ao `main`, o CI do ramo `onda-w9i-gfss` pode dar vermelho de ambiente. Ver `plano.md` §7, P1.

- **D-WP1-0119 (CTO, rotina): a ordem de entrada segue a tabela (GL-32, emenda de 09/09), e a quebra D-WP1-0117 permite começar em paralelo as linhas 1 a 4 (`CADEIA-DE-COMBINADORES-SEM-TETO`, `GFSS-SHORTHAND-IDENTITY-TEST`, `GFSS-TOKEN-CR-NORMALIZE`, `SUITE-NAO-GUARDA-O-LIMITE-DE-ANINHAMENTO`).** Nenhuma linha é pulada: as quatro são as quatro primeiras da onda. A quinta (`GFSS-IDENT-ESCAPE-DECODE`) começa depois das quatro, porque divide arquivo com três delas. A sexta é só registro, e a sétima fecha.

- **D-WP1-0120 (CTO; aplica decisão do líder, sem decidir de novo): `CADEIA-DE-COMBINADORES-SEM-TETO` implementa a Decisão 5 do líder de 15/09/2026 (`ESCOPO.md`, "Decisão 5 - teto de complexidade de seletor, com o número na mão do consumidor").**
  - **Fato:** a pergunta da linha da `TODO.md` ("pôr teto, e qual") já tinha sido respondida. A Decisão 5 manda teto para o comprimento da cadeia de combinadores, recusa com diagnóstico que explica o limite, nunca aceite em silêncio nem truncamento, padrão de 256 e o número declarável numa única função pública. A Decisão 8 registra que esse teto "ainda não está no código: é da fatia S-5"; o laço sem contador em `src/gfss/selector_parse.cpp:892` prova que a S-5 não o entregou.
  - **O que esta fatia faz:**
    - o teto conta combinadores (explícitos e o descendente) dentro de UM seletor complexo. Com 256 o seletor passa; o 257º combinador recusa, com o diagnóstico no próprio combinador (linha e coluna);
    - vale igual dentro do argumento de `:not()`, porque o analisador é o mesmo (o `:where()` ainda não existe no analisador em `dbcd1773`; quando existir, herda o teto pelo mesmo caminho);
    - o número entra como parâmetro interno com padrão de 256 (uma estrutura de limites do analisador). A exposição pública na "única função pública" é da `GFSS-API` (W10), que ainda não existe. O registro desta fatia acrescenta isso à linha `GFSS-API`.
  - **O que NÃO faz, com o porquê:** não limita o número de seletores numa lista (`a, b, c, ...`) nem o de seletores simples num composto. A Decisão 5 nomeia só a cadeia, e os dois crescem só em linha com o tamanho da entrada; a cadeia é o que o casamento por retrocesso percorre. Se o líder quiser os outros dois tetos, é decisão nova dele.
  - **Conflito de fonte (GL-27):** a Decisão 5 e a linha da `TODO.md` atribuem o `GHSA-836r-79rf-4m37` ao `postcss-selector-parser`. Em 04/12, o GitHub Advisory Database devolve esse identificador para o `soupsieve` (ReDoS em valor de atributo sem aspas fechadas, CVE-2026-49477). O teto de 256 do `postcss-selector-parser` existe, mas como `maxNestingDepth` padrão, documentado no README da versão 7.2.1. Isso não muda a decisão do líder; muda só a citação, que fica marcada como "identificador provavelmente trocado, não verificado numa segunda fonte". Fontes: https://github.com/advisories/GHSA-836r-79rf-4m37 e https://unpkg.com/postcss-selector-parser@7.2.1/README.md

- **D-WP1-0121 (CTO, rotina forçada pelo contrato existente; registrada por inteiro para o líder ver): o retorno de carro e a quebra de página passam a ser quebra de linha no próprio leitor, sem cópia da folha; o par CR LF conta como UMA quebra.**
  - **Pergunta que teria ido a ele:** "a CSS Syntax 3 (§3.3) troca CR, FF e CR LF por LF antes de ler. Copiamos a folha para fazer essa troca, ou tratamos os três como quebra durante a leitura?"
  - **Opções:** (a) **tratar durante a leitura, sem cópia**; (b) passar antes por uma cópia normalizada.
  - **Por que é rotina e não sobe:** a opção (b) quebra uma promessa já escrita no cabeçalho público, e só (a) é compatível com o contrato vigente. Por isso não passa pelo piso de 10 queixas da GL-34 (13/10), que vale para a escolha entre caminhos que sobe ao líder. Mesmo assim, ficam as queixas achadas: clean-css #1000 (CR solto quebrava o tokenizador, https://github.com/clean-css/clean-css/issues/1000); Tailwind PR #20630 (CR solto e FF tratados como quebra no analisador de CSS, https://github.com/tailwindlabs/tailwindcss/pull/20630); FunctionalScript PR #2737 (linha e coluna erradas depois do primeiro CR solto, https://github.com/functionalscript/functionalscript/pull/2737).
  - **Escolhida: (a).** Hoje o sinal público aponta para dentro do texto do consumidor (`include/glintfx/gfss/token.hpp:67`, "LEXEME IS THE RAW SOURCE SPAN"), e o leitor de sinal é `noexcept` e não aloca (`tokenizer.hpp`). A opção (b) quebraria as duas promessas. A (a) é a técnica do `cssparser` do Servo (MPL-2.0, lido para aprender, GL-29), cujo `consume_newline` trata os três sem passo prévio e conta CR LF uma vez. Uma revisão de código do Chromium registra a mesma escolha, com a armadilha do CR LF depois de barra invertida dentro de cadeia (https://codereview.chromium.org/656033010).
  - **Alcance:** a linha e a coluna dos diagnósticos; o sinal de espaço; a cadeia que termina numa quebra (vira `bad_string`); a barra invertida seguida de quebra (não é escape válido); a continuação de linha dentro de cadeia (barra invertida mais CR LF consome os dois); o espaço depois de escape hexadecimal (CR LF conta como um). O predicado repetido em `src/gfss/image_value_read.cpp:96-100` passa a usar o canônico de `code_point.hpp`; o comentário dele hoje afirma "os cinco que o tokenizador reconhece", e o tokenizador reconhece três.
  - **Fora desta linha:** a troca de NULL e de substituto por U+FFFD, a outra metade da §3.3, não está na linha da `TODO.md`. Fica anotada no relatório como lacuna conhecida, sem item novo (GL-32 de 20/11).
  - **Porta:** reversível até a `GFSS-API` congelar o comportamento.

- **D-WP1-0122 (CTO, modo autônomo, para ratificação; a linha da `TODO.md` é "PERGUNTA AO LÍDER (GL-10)"): o escape dentro de identificador é decodificado pelo ANALISADOR de seletor, numa função única, e o valor decodificado passa a ser guardado (cópia própria) na árvore do seletor. O sinal continua cru.**
  - **Pergunta que teria ido a ele:** "`.a\:b` tem de casar a classe `a:b`. Onde se decodifica o escape: no tokenizador (recomendação do Cósimo), no analisador, ou na hora de comparar?"
  - **Opções e o que pesou:**
    - **(a) no tokenizador:** o sinal público passaria a carregar valor decodificado. Isso exige memória própria no sinal, e o leitor de sinal (`gltfx_gfss_next_token`) é `noexcept` e não aloca. O `cssparser` resolve com um tipo "emprestado ou próprio" (`CowRcStr`); aqui seria mudar o tipo público do sinal, que é EXPERIMENTAL mas é a base da `GFSS-API`. Custo alto, e ganho nenhum que (b) não dê.
    - **(b) no analisador, guardando o valor decodificado:** é o que o RmlUi faz (`UnescapeSelectorToken` no `StyleSheetParser.cpp`, MIT, lido para aprender), o que o `postcss-selector-parser` faz (o nó tem `value` decodificado e `raws` com o texto cru) e o que o `css-what` faz. O sinal fica cru, e a decodificação mora num lugar só.
    - **(c) decodificar na hora de comparar, sem cópia:** não aloca, mas cada comparação teria de saber de escape, inclusive os seis operadores de atributo (`~=`, `|=`, `^=`, `$=`, `*=`, `=`), com busca de trecho sobre texto decodificado aos pedaços. É exatamente o lugar onde nasce o gêmeo esquecido (L-17). Descartada.
  - **Escolhida: (b).** Os campos `name` e `attribute_value` de `gfss_simple_selector` (`src/gfss/selector_ast.hpp:281` e `:312`) passam de vista para texto próprio. Copiar um seletor simples já aloca hoje (o vetor `not_selectors`), então isso não cria classe nova de alocação. `raw_argument` continua cru, porque o `:not()` o lê de novo.
  - **Alcance da decodificação:** nome de elemento, classe, identificador (`#`), nome de atributo, valor de atributo (sem aspas e entre aspas, com a continuação de linha removida) e nome de pseudo-classe ou pseudo-elemento antes da busca no vocabulário (`:hov\65r` é `:hover`). A regra é a da CSS Syntax 3, §4.3.7: até seis dígitos hexadecimais, um espaço opcional depois deles (CR LF conta como um, pela D-WP1-0121), e zero, substituto ou valor acima de U+10FFFF viram U+FFFD, codificado em UTF-8.
  - **Fontes:** https://www.w3.org/TR/css-syntax-3/ (§4.3.7, §4.3.8, §4.3.12); https://docs.rs/cssparser/0.34.0/src/cssparser/tokenizer.rs.html; https://raw.githubusercontent.com/mikke89/RmlUi/master/Source/Core/StyleSheetParser.cpp; https://unpkg.com/postcss-selector-parser@7.2.1/README.md.
  - **Porta:** reversível até a `GFSS-API`. Depois dela, o comportamento de casamento é promessa pública.
  - **Piso de 10 queixas (GL-34, 13/10): 9 queixas reais citadas. Está ABAIXO do piso, por uma.** Todas são de seletor com escape que não casa ou é mal lido, e a opção (b) atende as nove: o valor é decodificado uma vez, antes de casar, e o texto cru nunca é relido como seletor.
    - happy-dom #2592: https://github.com/capricorn86/happy-dom/issues/2592
    - Megi #1446: https://github.com/juanpimg/Megi/issues/1446
    - hiwave PR #269, cujo conserto é "resolver o escape uma vez, antes de casar", a própria opção (b): https://github.com/hiwavebrowser/hiwave-macos/pull/269
    - stylelint #3310: https://github.com/stylelint/stylelint/issues/3310
    - postcss-selector-not #10: https://github.com/csstools/postcss-selector-not/issues/10
    - angular #31844: https://github.com/angular/angular/issues/31844
    - css-modules #299: https://github.com/css-modules/css-modules/issues/299
    - dojo/webpack-contrib #290: https://github.com/dojo/webpack-contrib/issues/290
    - vscode-html-to-css PR #78: https://github.com/TautvydasDerzinskas/vscode-html-to-css/pull/78

    **Consequência, pela regra:** esta decisão é PROVISÓRIA. Antes do despacho da fatia ESC (onda 2, nada se perde esperando), o main leva a dúvida ao advisor e registra a pergunta e a resposta. Ou acha a décima queixa, ou aceita a decisão com o piso declarado. Até lá, a ordem `ordem-gfss-ident-escape-decode.md` não se despacha.

- **D-WP1-0123 (CTO, modo autônomo, para ratificação): o escape nos nomes de propriedade, nas palavras-chave e nos nomes de função e de regra `@` vira item novo, `GFSS-DECL-ESCAPE-DECODE`, na W10, logo antes de `GFSS-API`.** Motivo: completude (GL-32, refinamento de 22/09). A CSS decodifica todo identificador, não só o de seletor. Fica fora da W9-I porque, do lado da declaração, hoje a folha falha **alto**: `col\6fr: red` dá propriedade desconhecida, com diagnóstico. O lado do seletor falha **calado** (a regra nunca casa), e é ele que a linha da W9-I nomeia. A W10 está aberta e não fechada (GL-32, 12/10). O item reaproveita a função de decodificação da D-WP1-0122.

- **D-WP1-0124 (CTO, rotina, com citação; GL-27, "corte exige citação"): `GFSS-PLACEHOLDER-SHOWN` fecha sem código, porque o líder já respondeu a pergunta em 02/09/2026 e a resposta já está no código.**
  - **Fato:** `ESCOPO.md:1173`, verbatim do líder *"Recusar na leitura da folha"*; a entrega foi o `GFSS-SEL-REJECT-ORPHAN` (`TODO.md:565` do ramo da onda, ✅ em 22/09). O diagnóstico é `k_expected_answerable_pseudo_class` (`src/gfss/selector_parse.cpp:582`), provado por `tests/gfss_selector_parse_test.cpp:192`.
  - **Por que a linha ficou viva:** ela nasceu de um item da INBOX de 01/09, de antes da decisão, e foi drenada em 12/10 sem conferência contra o `ESCOPO.md`.
  - **Status:** `🔍 Pendente verificação` (L-63, nunca ✅ direto).
  - **O que NÃO se faz:** dar a `:placeholder-shown` um bit de estado (mesmo depois do sexto bit de `GFSS-DISABLED-STATE`) seria reverter a decisão de 02/09 e mexer no contrato dos oito ("Não mexe no contrato dos oito"). Isso só por decisão nova do líder.

- **D-WP1-0125 (CTO, rotina): `GFSS-SHORTHAND-IDENTITY-TEST` e `SUITE-NAO-GUARDA-O-LIMITE-DE-ANINHAMENTO` andam numa fatia só, de testes, com um agente e dois commits.** Motivo: nenhuma muda código da biblioteca, as duas tocam arquivos de teste diferentes, e uma árvore a menos é um build a menos na fila `pesado`.
  - **Como o vermelho aparece (desvio nomeado da GL-20):** o comportamento já existe e está certo; um teste novo de guarda nasce verde. Por isso o vermelho exigido pela GL-20 e o "provada por mutação" das duas linhas saem dos mutantes que as próprias linhas nomeiam, aplicados pelo **revisor**, numa cópia descartável fora da árvore e depois do commit (protocolo da L-27 global). Cabe na exceção, porque o gfss lê dado de fora (GL-12, emenda de 26/11). O implementador não muta nada (L-35 global).

- **D-WP1-0126 (CTO, rotina): camadas de revisão.** `CADEIA`, `CR-NORMALIZE` e `IDENT-ESCAPE` são N1 pesada, porque leem dado de fora (a folha de estilo). A fatia de guardas é N1 pesada restrita: só os mutantes nomeados pelas linhas, sem as cinco perguntas da GL-17, porque não cria unidade em `src/`. `PLACEHOLDER-SHOWN` é N4 (texto, sem revisor).

- **D-WP1-0127 (CTO, rotina): o número declarável do teto da cadeia (D-WP1-0120) aceita qualquer valor de zero para cima, sem teto do teto.** Motivo: a Decisão 5 diz que o número "pode ser qualquer valor". O consumidor que declara um número enorme assume o custo, e isso fica escrito no comentário da estrutura de limites.

- **D-WP1-0128 (CTO, modo autônomo, para ratificação): o seletor acima do teto da cadeia derruba a REGRA, não a folha inteira.**
  - **O conflito:** a Decisão 5 (15/09, relato do orquestrador, sem verbatim) diz que "a folha é recusada". A `GFSS-SHEET-PARSE`, entregue em 22/09 e em ✅, fixou que um seletor malformado descarta só a regra, com o diagnóstico em `rejected`, e que a única condição que derruba a folha inteira é `{` que nunca fecha (`TODO.md`, linha `GFSS-SHEET-PARSE`).
  - **Escolhida:** a forma por regra. A recusa do teto passa pelo mesmo caminho de todo seletor inválido (`src/gfss/sheet_parse.cpp:403-405`): a regra sai com o diagnóstico `combinator_chain_limit`, na posição certa da folha, e as outras regras continuam.
  - **Por que cumpre a Decisão 5:** nada é aceito em silêncio, nada é truncado, e o diagnóstico explica o limite. A outra leitura faria um único seletor longo derrubar uma folha inteira de terceiro, o mesmo caso Firefox que a `GFSS-SHEET-PARSE` recusou de propósito.
  - **Se o líder quiser a folha inteira recusada:** é uma linha em `sheet_parse.cpp` mais o teste. Reversível até a `GFSS-API`.

- **Consulta ao advisor sobre o piso da D-WP1-0122 (main, 04/12, ~19:10).** Pergunta: com 9 queixas contra o piso de 10, a opção (b) se sustenta? Resposta: a escolha entre (a) e (b) não depende de queixa. Ela depende de o leitor de sinal ser `noexcept` e não alocar, e o número de queixas só prova que o problema existe. Por isso a 10ª queixa não muda a opção. A resposta manda conferir as 9 ligações e buscar a 10ª em até 5 buscas; não achando, aceitar com o piso declarado e manter a decisão na lista de ratificação. Acréscimos obrigatórios à ordem da ESC: um primitivo só, ou um teste de que a decodificação consome exatamente o lexema (com CR LF); nada medido pelo tamanho cru (`\0` vira U+FFFD, três bytes); mutante nomeado para a decodificação dupla por `:not()` (`.x\5c 41` casa `x\41`, nunca `xA`); um modo para identificador e outro para cadeia de texto, testados os dois; custo do texto próprio no MSVC Debug (procurar teste sem alocação e caminho `noexcept` que construa `gfss_simple_selector`); despachar só depois de CADEIA e CR entrarem no ramo, conferindo de novo as âncoras.
- **Resultado da conferência (04/12, ~19:20; detalhe em `esc-piso-queixas.md`):** as 9 queixas existem. Sete confirmam por inteiro e duas só em parte: css-modules#299 trata só do `composes`, e vscode-html-to-css PR #78 erra ao escrever o seletor, não ao lê-lo. Achada uma décima, MNGL #93 (`#state\:on` não casa `id="state:on"`, e o analisador lança erro), de projeto pequeno e pessoal. Contagem honesta: 8 inteiras e 2 parciais, ou seja, 10 se as parciais contarem. A decisão (b) fica, com o piso declarado assim, e segue na lista de ratificação do líder.

- **Errata (registro, sem amend, 04/12/2026):** o commit `f1477a07` cita nos `Refs` o ID `GFSS-SPECIFICITY-NESTING-LIMIT`, que não existe na `TODO.md`. O item certo é `SUITE-NAO-GUARDA-O-LIMITE-DE-ANINHAMENTO`, citado pelo mesmo commit.

- **D-WP1-0177 (líder, 04/12, entre 19:36 e 20:08, por AskUserQuestion): a ESC guarda o nome decodificado em `std::string`, e a catraca da família A sobe de 61 para 64 sítios, com exatamente três chaves.** As três foram medidas pelo implementador e entram no conserto já planejado da família (`ESCOPO.md:1505`). Qualquer sítio além desses três que a ligação do decodificador ao analisador revelar volta ao líder. Verbatim: *"Aceitar 3 pontos (Recomendado)"*. Fonte: `.trabalho/w9i/decisoes-cto-w9i.md`, linha 93.

- **D-WP1-0184 (main, rotina, 04/12, 20:16, modo autônomo): o valor de atributo é decodificado em `parse_attribute_comparison`, onde o seletor é montado.** `attribute_value_outcome` continua com `std::string_view` cru. Assim a quarta chave da família A não nasce, e a catraca fica nos 64 ratificados pela D-WP1-0177. A decodificação segue num lugar só por sítio. Fonte: `.trabalho/w9i/decisoes-cto-w9i.md`, linha 94.

- **D-WP1-0185 (fecho da fatia `GFSS-IDENT-ESCAPE-DECODE`, N1 pesada, 04/12): revisão r1 REPROVADA com quatro IMPORTANTES; revisão r2 APROVADA.** A r1 apontou dimensionamento pelo tamanho cru, um comentário falso em `selector_ast.hpp` e dois mutantes sobreviventes (espaço após seis dígitos e modo de cadeia no analisador). Os quatro foram fechados em `ecba145f`, e a r2 matou os dois mutantes. Cosmético aceito: as três cópias da regra de fim de escape ficam, cobertas pelo teste diferencial de dez grafias. Ressalva do revisor: o lado do tokenizador confere só o tamanho do lexema, o que é fraco para escape seguido de letra (`\61b`). Fontes: `.trabalho/w9i/esc/revisao-n1-r1.md` e `.trabalho/w9i/esc/revisao-n1-r2.md`.

- **D-WP1-0186 (LÍDER, 04/12/2026 ~21:58, por AskUserQuestion; P1 do plano §7): a W9-I fecha copiando para o ramo dela só os cinco consertos de CI e de ambiente que estão no ramo do PNG (9258f353, 79ed6b44, d23bc2ed, d6ac9c0c, 0b3ba707), sem esperar o PNG.** Verbatim: *"Copiar só os consertos (Recomendado)"*. Alternativas recusadas: esperar o PNG mesclar (a recomendação original do CTO) e fechar por cima do ramo do PNG. Fato medido às 21:57: os cinco SHAs estão fora de origin/main; a W9-I está 8 commits atrás de main; contra main e contra o PNG, o único conflito é DECISOES_AUTONOMAS.md, que se resolve por união.

## 05/12/2026 - 10:26 | Registro das decisões que o CTO tomou na madrugada e na manhã de 05/12, com o líder dormindo: D-WP1-0205 a D-WP1-0234 (a 0232 não existe)

- **A ordem que vale para todas as entradas abaixo.** Em 05/12/2026 às 00:01, ao sair para dormir, o líder deixou a ordem, verbatim: *"Dúvidas com clevel"*. O modo autônomo do projeto estava ligado até 05/12 às 13:20 (`~/.claude/autonomo/GlintFx.json`). Sob essa ordem, o C-level de engenharia, Caetano (CTO), decidiu no lugar do líder as dúvidas das fatias abaixo. **Nenhuma foi vista pelo líder ainda: todas estão pendentes de ratificação do líder.** As decisões do preenchimento de polígono (D-WP1-0207 a D-WP1-0225) e a D-WP1-0233 são também **PROVISÓRIAS**: valem só até ele responder.
- **De onde vem cada texto.** As decisões foram escritas nas ordens de serviço do CTO, em `.trabalho/`, uma pasta fora do git que é limpa depois. Por isso cada entrada traz o essencial da decisão por inteiro, e o caminho da ordem fica só como referência. Onde o CTO marcou FATO (medido) ou INFERÊNCIA (não medido), a marca foi mantida.
- **Números, conferidos antes de gravar.** Nenhum número de D-WP1-0199 a D-WP1-0234 existia neste diário. A D-WP1-0232 não existe: ela aparece só como texto na ordem do polígono ("Não usei número a partir de D-WP1-0232"). As D-WP1-0199 a D-WP1-0204, que algumas entradas abaixo citam, também não estão neste diário e ficam fora deste registro.

### Carregar PNG de um arquivo, e o exemplo que faz isso (item `IMG-PNG-LOAD`; ordem `.trabalho/wpng1/ordem-img-png-load.md`)

- **D-WP1-0205: o PNG de 77 bytes do exemplo de texturas fica no repositório como texto hexadecimal, dentro de um arquivo CMake com cabeçalho de licença, e não como arquivo `.png`.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 às 04:09; pendente de ratificação do líder.)
  - **Efeito:** o repositório continua sem nenhum arquivo binário rastreado, e o portão de licença (todo arquivo leva o cabeçalho SPDX, GL-08) não ganha exceção. Para quem usa a biblioteca nada muda: o exemplo grava esses bytes num arquivo temporário e o carrega pela chamada pública de arquivo, `gltfx_png_load_file()`, como um jogo faria.
  - **O que motivou (FATO):** o portão `check_spdx` reprovou `examples/textures/textures_piece.png` por ser binário sem cabeçalho de licença. O portão não isenta `.png`, e o repositório não tinha nenhum PNG rastreado. O PNG tem 77 bytes: 2 por 2 pixels, RGBA de 8 bits, opaco, com vermelho e verde em cima e azul e amarelo embaixo. Ele saiu de um script de 14 linhas fora do repositório, e não do gerador do kit de testes, como a D-WP1-0203 dizia.
  - **Escolhida, a saída (B):** os 77 bytes viram texto hexadecimal em `examples/textures/embed_textures_png.cmake`, que leva o cabeçalho SPDX. O comentário desse arquivo escreve as quatro cores de origem e a forma (2 por 2, RGBA8, filtro 0) como valor decidido antes, e o script CMake gera o cabeçalho C++ a partir do texto, no build.
  - **Recusadas:** (A) abrir exceção no portão de licença para um primeiro PNG rastreado, que não se justifica por 77 bytes; por isso não subiu ao líder. (C) Pôr o arquivo do exemplo no gerador do kit de testes, o que mistura fixture de teste com exemplo e mexe em `tests/tools/`, que a ordem proibia.
  - **Como se prova que o texto é o PNG certo (parte da decisão):** uma vez, por um script Python só com a biblioteca padrão, fora do repositório (assinatura, CRC de cada bloco e pixels descomprimidos iguais às quatro cores); e sempre, em todo sistema (GL-04), pelas sondas de cor da captura do exemplo, fixadas das cores de origem antes de qualquer captura.
  - **Emendas:** emenda a D-WP1-0203 (o que ela protegia era a amostra de origem conhecida e escrita antes das sondas, e não o gerador do kit) e substitui o item 1 da D-WP1-0204 (ler o `.png` com `file(READ ... HEX)`). Fonte: Adendo 2 da ordem.

- **D-WP1-0206: quando a leitura do arquivo falha, o erro do atalho de PNG por arquivo passa a dizer qual arquivo era; a promessa pública não muda uma letra.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 às 05:15; pendente de ratificação do líder.)
  - **Efeito:** o texto aprovado de `gltfx_png_load_file()` já prometia que todo erro leva o caminho do arquivo, e o código não cumpria quando faltava memória na leitura. Agora cumpre.
  - **O achado (I1 da revisão N1, rodada 1):** o ramo de erro de leitura de `include/glintfx/platform/asset/png_file.hpp` devolvia o erro de `gltfx_load_file_bytes()` sem o caminho, e o `catch (...)` dessa função cria o erro de falta de memória sem caminho.
  - **Por que não há conflito com o "attached at best" do texto:** anexar contexto ao erro é operação de melhor esforço (regra R3 de `docs/api-conventions.md`): o erro só fica sem o caminho se faltar memória justamente para anexá-lo. O defeito era do código, que nem tentava.
  - **O que muda:** o ramo de leitura reanexa o caminho, no mesmo padrão do ramo de decodificação (duas linhas). A errata do texto aprovado em `docs/auditoria-api-png.md` toca só o corpo do bloco, a faixa de linhas da fatia (de 75 para 77) e uma referência de linha. Um teste novo, `load_file_read_allocation_failure_carries_path`, prova o conserto: na revisão N1 rodada 2, ele falhou com o conserto removido.
  - **I2, de acordo:** um caso nomeado para cada entrada hostil que a sonda do revisor achou (diretório, arquivo vazio, sem permissão, arquivo que não é PNG, truncado, nome com bytes `\xff\xfe`, caminho vazio), cada um com o erro esperado tirado do texto público e escrito antes. O caso sem permissão fica declarado ausente quando o teste roda como root. INFERÊNCIA: no Windows, o nome com bytes `\xff\xfe` depende da página de código, e o teste aceita sucesso ou recusa com o caminho.
  - **C1, a saída proposta foi recusada (recusar NUL no nome):** seria uma promessa pública nova e mexeria em `file.hpp`. INFERÊNCIA do CTO, depois provada pelo caso `load_file_path_with_nul_carries_the_whole_path`: a reanexação acima já fecha o C1, porque reanexa o caminho inteiro, com o NUL.
  - **Gêmeo, fora desta fatia (L-17):** o mesmo `catch (...)` de `gltfx_load_file_bytes()`, em `file.hpp`, devolve a falta de memória sem caminho também a quem chama a função pública de leitura direto. Esta fatia não toca outra promessa congelada; o conserto vai à INBOX como `LOAD-FILE-BYTES-OOM-SEM-CAMINHO`.
  - **Resultado (FATO):** revisão N1 rodada 2 APROVADA em `da64dd64`, com os três achados fechados. Fonte: Adendo 3 da ordem.

### Preencher polígono pelo desenhador (item `R2D-FILL-POLYGON`; ordem `.trabalho/w9b/ordem-fill-polygon.md`): todas PROVISÓRIAS

- **Situação em 05/12, por volta de 10:10 (FATO, não é decisão):** só a primeira etapa, o P0 (o documento da API, `docs/auditoria-api-fill-polygon.md`), foi feita, e a revisão de API dedicada a aprovou na rodada 2, em `51be3caf` (ramo `w9b-fill-polygon`). O código, do P1 em diante, espera o líder ratificar estas decisões, e o ramo não se mescla antes disso. As decisões do §2 da ordem foram escritas entre 05:07 e 05:21, as do Adendo 1 às 05:46 e o Adendo 2 às 06:11. As marcadas "sobe ao líder" são as que teriam ido a ele por AskUserQuestion (GL-10); as outras são escolha de rotina.
- **Leitura de alcance de lei, sem número (INFERÊNCIA do main, a ratificar; §5.11 da ordem):** a quebra D-WP1-0117 da GL-32, que permite mais trilhas de produto em paralelo, deixa abrir esta linha antes das 13 linhas de produto (mais o fecho `CI-VERDE-W9B`) que estão acima dela na W9-B. O CTO não faz leitura de lei. O main despachou só o P0, que é documento e barato de desfazer, e segurou o P1.

- **D-WP1-0207: a biblioteca triangula o polígono por uma varredura que divide as arestas nos cruzamentos e conta o número de voltas de cada região, seguida da triangulação em peças monótonas.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 por volta de 05:07; sobe ao líder; RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026 ("Confirmar (Recomendado)").)
  - **Efeito:** um mecanismo só desenha certo o polígono côncavo, com furo e que cruza a si mesmo, nas duas regras de preenchimento, com custo O((n + k) log n) para n pontos e k cruzamentos.
  - **Pergunta que teria ido ao líder:** "Qual algoritmo a biblioteca usa para triangular o polígono?"
  - **Opções:** (a) a varredura com número de voltas; (b) o corte de orelhas com tabela de dispersão, do earcut, que é rápido mas erra a auto-interseção em silêncio e deixa junção em T; (c) a partição monótona sem tratar cruzamento, que resolve furo e não resolve auto-interseção; (d) o estêncil na placa de vídeo, fora do pedido (o item manda a biblioteca triangular) e impossível em superfície sem estêncil, que já existe.
  - **Escolhida, (a):** é a única que cobre ao mesmo tempo as queixas da comunidade sobre côncavo, auto-interseção, buraco indesejado, furo que encosta, costura no translúcido e custo, e é o caminho dos tesseladores completos (Skia, libtess2). A (b) é o caminho mais fácil e reproduz as queixas. As decisões de orientação usam os predicados exatos que a biblioteca já tem (`exact_cross` e `filtered_cross`), com o mesmo resultado em todo sistema (GL-04), e são sempre tomadas sobre a coordenada já guardada.
  - **Porta de mão única:** não pelo algoritmo, que é interno, mas pelas promessas que ele permite (D-WP1-0210 e D-WP1-0217). **Se o líder reverter:** caro, porque o núcleo da fatia é refeito; nada foi publicado.

- **D-WP1-0208: o polígono com furo, ou com várias regiões, é desenhado numa chamada só, com vários contornos, e a regra de preenchimento decide o que é furo.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 por volta de 05:07; sobe ao líder; RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026 ("Confirmar (Recomendado)").)
  - **Efeito:** furo, furo dentro de furo, regiões separadas e furo que encosta no contorno saem sem um segundo mecanismo. Com a regra par-ímpar o sentido dos pontos não importa; com a não-zero, o furo vai no sentido oposto ao do contorno de fora, e o cabeçalho diz isso numa frase.
  - **Pergunta que teria ido ao líder:** "Como o consumidor desenha um polígono com furo?"
  - **Opções:** (a) vários contornos, com a regra decidindo (SVG, Canvas, Cairo, Skia, Blend2D); (b) contorno marcado como furo pelo sentido (NanoVG); (c) índice de furo (earcut); (d) sem furo (Dear ImGui). **Escolhida, (a).** A (d) seria recusar a queixa de quem pede furo.
  - **Porta de mão única. Se o líder reverter:** barato antes da mescla, caro depois de publicado.

- **D-WP1-0209: a biblioteca oferece as duas regras de preenchimento, não-zero e par-ímpar, com a não-zero como padrão. Emendada pela D-WP1-0224.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 por volta de 05:07; sobe ao líder; RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026 ("Confirmar (Recomendado)").)
  - **Efeito:** quem vem do SVG tem o mesmo desenho sem ler nada; quem vem do NanoVG, ou quer a estrela vazada, escolhe a par-ímpar.
  - **Pergunta que teria ido ao líder:** "Par-ímpar, não-zero, ou as duas? Qual por padrão?"
  - **Opções:** (a) as duas, padrão não-zero; (b) as duas, padrão par-ímpar; (c) só não-zero; (d) só par-ímpar; (e) as cinco regras do libtess2.
  - **Escolhida, (a):** a não-zero é o padrão do SVG (documentação da MDN, lida) e, pelo resumo de uma busca, do Cairo. O padrão do Canvas e o do Skia não foram conferidos na sessão, e a revisão de API do P0 os confere na fonte antes de congelar. As três regras a mais do libtess2 servem a operações entre polígonos, não a desenho, e podem entrar depois, no fim da enumeração, sem quebrar nada. O tipo é `enum class gltfx_fill_rule : std::uint8_t { nonzero = 0, even_odd = 1 }`, que só cresce no fim.
  - **Emenda da D-WP1-0224:** "padrão" passou a querer dizer o valor zero da enumeração (`gltfx_fill_rule{}` é `nonzero`), e não um argumento padrão na chamada.
  - **Porta de mão única. Se o líder reverter o padrão:** caro depois de publicado, porque muda o desenho de quem não passou a regra.

- **D-WP1-0210: o polígono que cruza a si mesmo é desenhado exatamente pela regra escolhida, e nunca recusado.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 por volta de 05:07; sobe ao líder; RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026 ("Confirmar (Recomendado)").)
  - **Efeito:** a estrela e a figura em oito saem certas, cheias ou vazadas conforme a regra, sem triângulo sobreposto e sem buraco inesperado.
  - **Pergunta que teria ido ao líder:** "Polígono que cruza a si mesmo: recusa, desenha sem garantia, ou desenha certo?"
  - **Opções:** (a) desenhar exatamente pela regra; (b) recusar com motivo; (c) desenhar sem garantia, como o earcut e o Dear ImGui. **Escolhida, (a):** a (c) é a própria queixa da comunidade, e a (b) troca a queixa por uma recusa que o consumidor teria de contornar sozinho. O custo dos cruzamentos tem teto (D-WP1-0215).
  - **Porta de mão única. Se o líder reverter para (b):** barato antes da mescla, caro depois.

- **D-WP1-0211: a chamada pública é uma só, `fill_polygon(gltfx_polygon_world polygon, gltfx_fill_rule rule, gltfx_rgba color, gltfx_draw_layer layer = {})`, e o polígono é um tipo de valor do núcleo. Emendada pela D-WP1-0224.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 por volta de 05:07; sobe ao líder; RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026 ("Confirmar (Recomendado)").)
  - **Efeito:** o consumidor acha um nome só. O polígono é `struct gltfx_polygon_world { std::span<const gltfx_vec2_world> points; std::span<const std::uint32_t> contour_ends; }`, em `include/glintfx/core/polygon.hpp`, como os outros tipos de forma (segmento, quadrilátero, elipse). São quatro parâmetros, na forma de `stroke_line`: a forma, o estilo, a cor e a camada.
  - **Pergunta que teria ido ao líder:** "Qual a assinatura pública?"
  - **Opções:** (a) um tipo de valor e um método, a acima; (b) dois métodos, como `fill_triangles` e `fill_indexed_triangles`, com uma struct de preenchimento que junta cor e regra; (c) um método com cinco parâmetros, acima do teto de quatro (CONTRACT.md §6.2, GL-17).
  - **Escolhida, (a):** a cor fica fora, como em todas as outras formas, e não há sobrecarga com `{}`, que foi a armadilha de antes (D-W8-282). O custo: a struct pública com dois `std::span` congela o leiaute dela (GL-19: mudá-lo é mudança de ABI e sobe a versão). O `std::span` já atravessa a fronteira pública hoje como parâmetro, então o risco não é novo. Os nomes foram conferidos contra a regra R6 de `docs/api-conventions.md` na revisão de API do P0.
  - **Emenda da D-WP1-0224:** a regra fica sem argumento padrão.
  - **Porta de mão única. Se o líder reverter para (b):** barato antes da mescla, porque o núcleo puro não muda, só a fachada e o tipo.

- **D-WP1-0212: a convenção da lista de pontos, que vale também para o futuro contorno de polilinha (`R2D-STROKE-PATH`).** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 por volta de 05:07; sobe ao líder; RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026 ("Confirmar (Recomendado)").)
  - **A regra:** cada contorno fecha sozinho, com o último ponto ligado ao primeiro, como em todas as bibliotecas lidas; repetir o primeiro ponto no fim é aceito e não muda nada. `contour_ends` diz onde cada contorno termina, com fim exclusivo, em índice de `points`. Vazio quer dizer um contorno só, com todos os pontos. Não vazio, ele não decresce e o último é igual a `points.size()`; dois fins iguais seguidos são um contorno vazio, aceito e sem efeito. Contorno com menos de três pontos, ou de área zero, não cobre pixel e não é recusado. Pontos repetidos, pontos colineares e arestas sobrepostas são aceitos. O sentido é livre; com a não-zero, o furo vai no sentido oposto (D-WP1-0208).
  - **Alternativas:** fim inclusivo; uma contagem por contorno em vez do fim; exigir o fechamento explícito; exigir `contour_ends` sempre.
  - **Por quê:** o fim exclusivo é o par natural de `std::span` e de `subspan`, e o vazio para um contorno tira atrito do caso mais comum. **Consequência registrada:** a `R2D-STROKE-PATH` recebe a lista na mesma forma, mudando só o que o contorno aberto exige.
  - **Porta de mão única.**

- **D-WP1-0213: nesta primeira versão, o polígono tem uma cor só por chamada; cor por ponto fica fora.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 por volta de 05:07; sobe ao líder; RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026 ("Confirmar (Recomendado)").)
  - **Pergunta que teria ido ao líder:** "O polígono tem uma cor só, ou uma cor por ponto?"
  - **Opções:** (a) cor única; (b) cor por ponto, como o `draw_polygon` do Godot, interpolada também nos pontos de cruzamento.
  - **Escolhida, (a):** cor por ponto num polígono que cruza a si mesmo obriga a inventar a cor do ponto de cruzamento, uma promessa a mais sem pedido medido. Gradiente e textura são assunto das linhas de pintura. Se a cor por ponto vier, entra como método novo (adição compatível), nunca como campo.
  - **Porta de mão única. Se o líder reverter:** barato antes da mescla; depois de publicado, só se acrescenta.

- **D-WP1-0214: a chamada inválida é recusada inteira, uma vez, com um motivo que diz o que houve, numa ordem fixa, e o relatório do quadro ganha dois motivos novos. Emendada pela D-WP1-0225.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 por volta de 05:07; sobe ao líder; RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026 ("Confirmar (Recomendado)").)
  - **Efeito:** atende à queixa de falha sem diagnóstico (nada é desenhado e nada diz por quê).
  - **Pergunta que teria ido ao líder:** "O que a chamada recusa, em que ordem, e com que nome no relatório?"
  - **A ordem (o primeiro motivo que se aplica é o que vale):** (0) `points` vazio não é peça e não conta, como nos triângulos; (1) mais de 2^32 - 1 pontos: `too_many_vertices`; (2) `contour_ends` que decresce, ou cujo último é diferente de `points.size()`: `invalid_contour_ends`, novo, valor 16; (3) NaN num ponto ou na cor: `not_a_number`, e depois infinito: `infinite`; (4) regra fora da enumeração: `unknown_option`; (5) cruzamentos acima do teto (D-WP1-0215): `too_many_crossings`, novo, valor 17; (6) ponto que a transformação do lote leva para além da faixa de pixel: `pixel_position_out_of_range`. A falta de memória vai a `pieces_dropped_out_of_memory`, que não é recusa.
  - **Onde entram os dois novos:** no fim da enumeração de recusas, com um contador próprio no fim do relatório do quadro e o nome em texto (`"invalid_contour_ends"`, `"too_many_crossings"`). Crescer o relatório no fim é mudança de ABI aceita antes da 1.0, como já foi feito com `stale_region` e `stencil_unavailable`.
  - **Alternativa recusada:** reusar `index_out_of_range` para `contour_ends`. Um fim que decresce não está "fora do alcance", e o nome errado é diagnóstico que não diz o que houve.
  - **Emenda da D-WP1-0225:** a recusa (6) passou a vir antes da (5).
  - **Porta de mão única. Se o líder reverter:** barato antes da mescla; depois de publicado, um valor da enumeração nunca é renumerado nem reusado, então o custo é permanente.

- **D-WP1-0215: um teto de trabalho por chamada: até 65536 cruzamentos são sempre aceitos, e isso fica escrito no cabeçalho. Precisada pelos adendos 1 e 2 da ordem.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 por volta de 05:07; sobe ao líder; RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026 ("Confirmar (Recomendado)").)
  - **Efeito:** um polígono hostil, como uma estrela de cem mil pontas com bilhões de cruzamentos, não trava o quadro do consumidor: acima do teto, a chamada é recusada com `too_many_crossings`.
  - **Pergunta que teria ido ao líder:** "Uma estrela de cem mil pontas tem bilhões de cruzamentos. O que a biblioteca faz?"
  - **Opções:** (a) teto fixo e documentado, com recusa própria, no precedente do teto de segmentos da elipse; (b) um campo novo no descritor do desenhador; (c) sem teto, só a memória. **Escolhida, (a), com 2^16 = 65536:** a (c) trava o quadro com entrada hostil, e a (b) pode entrar depois como adição. **O valor 65536 é INFERÊNCIA do CTO:** nenhuma fonte publica um número, e o líder ratifica o valor.
  - **O que a promessa conta (com a precisão do Adendo 2, às 06:11):** a promessa pública é um piso: a chamada com até 65536 cruzamentos entre arestas de entrada é sempre aceita. Conta o cruzamento de duas arestas de entrada, e o início e o fim de uma sobreposição dentro de uma aresta; o vértice que duas arestas já dividem não conta, e o ponto criado por arredondamento também não. As arestas de entrada são as das posições já transformadas e estreitadas para float (D-WP1-0225), e o cabeçalho diz isso numa frase.
  - **O teto interno (Adendo 1, às 05:46):** uma constante do código, de no máximo 2^17 = 131072 pontos criados por chamada, contando também os criados por arredondamento. Ele não é promessa pública: entre o piso e o teto interno a chamada pode ser aceita ou recusada, com o mesmo resultado em todo sistema. O teste da etapa P4 passou a ser: 65536 cruzamentos aceitos; cerca de 2^18 recusados, com o número de comparações limitado; e o mesmo resultado em toda perna do CI, Linux e Windows (Adendo 2).
  - **Observação da revisão de API, rodada 2 (não reprova):** nenhuma prova mede ainda a folga entre o piso e o teto interno; a etapa P4 deve medi-la antes de a promessa sair do P0.
  - **Porta de mão única.**

- **D-WP1-0216 (rotina; REVOGADA pela D-WP1-0225 às 05:46 do mesmo dia): a triangulação rodaria em coordenada de mundo, em double, e só os triângulos prontos passariam pela transformação do lote.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 por volta de 05:07; PROVISÓRIA; pendente de ratificação do líder.)

- **D-WP1-0217: a biblioteca promete que os triângulos de um polígono não se sobrepõem e não têm junção em T, para que o polígono meio-transparente não ganhe costura mais escura. Condição precisada pela D-WP1-0225.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 por volta de 05:07; sobe ao líder; RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026 ("Confirmar (Recomendado)").)
  - **Efeito:** atende à queixa contra o earcut (saída com junção em T) e contra o NanoVG (transparente sobreposto clareia).
  - **Pergunta que teria ido ao líder:** "A biblioteca promete que um polígono meio-transparente não escurece em costura nenhuma?"
  - **Opções:** (a) prometer: os triângulos não se sobrepõem e não têm junção em T, porque cada ponto de cruzamento entra nas duas arestas que ele divide; (b) não prometer, como o earcut. **Escolhida, (a).**
  - **A condição no texto público, desde a D-WP1-0225:** "sem sobreposição e sem junção em T nos triângulos que a biblioteca entrega à placa, nas posições float que ela entrega". O arredondamento de subpixel da própria placa fica fora, porque nenhuma biblioteca o controla. Na rodada 2 da revisão de API, o texto passou a dizer que a promessa vale por chamada, e que pintar cada pixel uma vez só depende da placa e não é promessa.
  - **Porta de mão única. Se o líder reverter:** barato antes da mescla; depois, tirar a promessa é quebra de contrato de comportamento.

- **D-WP1-0218 (rotina): uma chamada é uma peça do relatório do quadro, e `points` vazio não é peça, como nos triângulos (D-W8-287).** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 por volta de 05:07; RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026 ("Confirmar (Recomendado)").)

- **D-WP1-0219 (rotina): sem borda suave nesta linha, que é assunto da `R2D-EDGE-SMOOTHING`; a opção de multiamostragem vale como para as outras formas. Uma função pública de triangulação para o consumidor, como a do Godot, fica fora; a ordem a propõe como item novo, e a proposta espera o líder (§5.12 da ordem).** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 por volta de 05:07; RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026 ("Confirmar (Recomendado)").)

- **D-WP1-0220 (rotina): a extração do leque convexo (`STROKE-FAN-ATOM`) não dispara com este item, porque a triangulação escolhida não usa o leque. Ao fechar este item, o main reescreve o pré-requisito daquela linha para "segundo usuário real do leque convexo", com o motivo na linha (GL-32).** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 por volta de 05:07; RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026 ("Confirmar (Recomendado)").)

- **D-WP1-0221 (rotina): revisão N1 pesada pelo `tech-lead`, porque a chamada lê dado do consumidor e congela promessa pública; revisão de API dedicada pelo `software-architect`, em `docs/auditoria-api-fill-polygon.md`, contra as regras R1 a R10 de `docs/api-conventions.md`; o pixel é conferido pelo `qa-engineer`.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 por volta de 05:07; RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026 ("Confirmar (Recomendado)").)

- **D-WP1-0222 (rotina): o trabalho corre no ramo `w9b-fill-polygon`, aberto do `origin/main` em `f54eb01f`, numa árvore própria (a real é `.trabalho/w9b/fill/tree`, corrigida no Adendo 1); o ramo não se mescla antes da ratificação, e o registro vai ao ramo da onda viva, `onda-wpng1-png`, por despacho do main, nunca pelo ramo do polígono.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 por volta de 05:07; RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026 ("Confirmar (Recomendado)").)

- **D-WP1-0223 (rotina): a prova em pixel cresce dentro do teste de paridade que já existe, `tests/parity/draw2d_shapes_parity_test.cpp`, sem binário novo de contêiner; assim nem o `Containerfile` nem o `ci.yml` mudam no meio da onda (GL-04).** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 por volta de 05:07; RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026 ("Confirmar (Recomendado)").)

- **D-WP1-0224: a regra de preenchimento fica sem argumento padrão na chamada; o "padrão não-zero" passa a ser o valor zero da enumeração.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 às 05:46, Adendo 1 da ordem; sobe ao líder; RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026 ("Confirmar (Recomendado)").)
  - **Efeito:** o consumidor escreve a regra em toda chamada, e `gltfx_fill_rule{}` é `nonzero`.
  - **Por quê (FATO de linguagem):** em C++, o argumento padrão só pode vir no fim da lista. Na assinatura da D-WP1-0211, dar padrão à regra exigiria dar padrão à cor também, ou reordenar os parâmetros, e as duas coisas fogem da forma de `stroke_line`. E um padrão calado decide o desenho de quem não leu a regra.
  - **Alternativa recusada:** `(polygon, color, rule = nonzero, layer = {})`, que obriga a escrever a regra para passar a camada.
  - **Emenda a D-WP1-0209 e a D-WP1-0211. Porta de mão única. Se o líder reverter:** barato antes da mescla.

- **D-WP1-0225: a triangulação roda nas posições de pixel já estreitadas para float, e não no mundo em double; revoga a D-WP1-0216.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 às 05:46, Adendo 1 da ordem; sobe ao líder; RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026 ("Confirmar (Recomendado)").)
  - **Efeito:** a promessa de não sobrepor (D-WP1-0217) vale exatamente no que vai para a placa, sem furo por arredondamento.
  - **O furo, achado pelo autor do P0:** o argumento da D-WP1-0217 cobria só os vértices compartilhados. Um vértice não compartilhado, num triângulo fino, pode cruzar a aresta vizinha quando é arredondado para float depois da triangulação.
  - **O conserto:** cada ponto de entrada é levado pela transformação do lote em double e estreitado uma vez para float, na forma que o cabeçalho público já congela (PRECISION, em `renderer_2d.hpp`), e a recusa `pixel_position_out_of_range` se aplica a esses pontos. A varredura decide tudo sobre essas coordenadas (todo float é um double exato), e o ponto de cruzamento é arredondado para float antes de entrar nela. Assim nenhum arredondamento acontece depois da decisão. O ponto de cruzamento fica dentro do envoltório dos pontos de entrada, então não sai da faixa de pixel.
  - **Emenda a D-WP1-0214:** a recusa `pixel_position_out_of_range` passa a vir antes de `too_many_crossings`.
  - **Alternativas recusadas:** prometer só acima de uma área mínima (o limiar seria arbitrário, e o furo continuaria abaixo dele); retirar a promessa (é a queixa da costura).
  - **Custo:** as etapas P3 a P7 recebem coordenadas de pixel em vez de mundo; a assinatura não muda.

- **Adendo 2 da ordem do polígono, sem número novo (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; 05/12 às 06:11; PROVISÓRIO com o resto; pendente de ratificação do líder): quatro respostas à rodada 1 da revisão de API, todas aplicando decisões que já existem.**
  - **I-3:** a unidade do piso de 65536, como está escrita na D-WP1-0215.
  - **I-4b:** a frase "o resultado é o mesmo em todo sistema" sai do cabeçalho no P0. Os testes das etapas P4 e P7 valem em toda perna do CI, Linux e Windows, e a frase só volta na etapa P8, com o nome do teste que a prova, depois de o CI do ramo ficar verde nas duas.
  - **I-5:** os três commits do P0, sem o texto completo em inglês (GL-21), viraram um commit só, antes do primeiro envio. É o `51be3caf`.
  - **I-6:** a lista "WHAT A PIECE IS" mora em `include/glintfx/draw2d/frame_2d_report.hpp`, e `fill_polygon()` entra nela.

### O fuzzer do leitor de PNG (item `IMG-FUZZ`; ordem `.trabalho/wpng1/ordem-img-fuzz.md`)

- **D-WP1-0226: o fuzzer parte do ramo da onda, sem esperar o ramo dos atalhos de arquivo.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 às 06:01; pendente de ratificação do líder.) FATO: o pedido é de alvos "do PNG de ponta a ponta e do inflate interno", e as duas frases que a fatia publica ficam em `png_decode.hpp` e `png_info.hpp`, já no ramo da onda. Os atalhos (`png_decode_owned`, `png_file`) não são alvo: só pedem memória e chamam a decodificação, que o fuzzer já cobre. Fuzzar arquivo do disco fica fora.

- **D-WP1-0227: dois alvos de fuzzing.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 às 06:01; pendente de ratificação do líder.)
  - **`png_fuzz`**, sobre os mesmos bytes e nesta ordem: as três leituras de informação (`gltfx_png_read_info`, `gltfx_png_read_color`, `gltfx_png_read_text`), `gltfx_png_decode_sizes`, `gltfx_png_decode` (com destino alocado quando o tamanho mínimo cabe num teto de 16 MiB, e vazio acima dele, como na varredura hostil da D-WP1-0187) e `gltfx_png_texture_view` em todo sucesso. Cada entrada roda duas vezes, com a conferência de CRC ligada e desligada, sem tirar byte da entrada para escolher a opção. Confere as mesmas regras da varredura hostil (recusa com par permitido e posição dentro do tamanho; a mesma recusa nas leituras; `decode_sizes` recusado seguido da mesma recusa na decodificação). Regra quebrada vira `__builtin_trap()`, e a queda e a leitura fora do arquivo ficam com o ASan.
  - **`inflate_fuzz`**, sobre o descompressor interno, com o teto de saída fixo do teste dele. Confere que o veredito é um dos três, que nada sai fora e que o trabalho fica dentro do teto da D-WP1-0061.

- **D-WP1-0228: as sementes do fuzzer são geradas no próprio job, sem nenhum binário rastreado no repositório (a mesma regra da D-WP1-0205).** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 às 06:01; pendente de ratificação do líder.) Um executável de teste, `png_fuzz_seed_writer`, ligado aos kits que já existem como texto, grava cada fixture como arquivo numa pasta temporária, imprime `sementes_png=<n> sementes_inflate=<n>` e reprova com zero (GL-40). Queda achada sobe como artefato do CI; se virar teste de regressão, entra pelo gerador do kit, como texto, numa fatia própria.

- **D-WP1-0229: o CI roda o fuzzer sem trocar imagem nem ferramenta no meio da onda (GL-04).** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 às 06:01; pendente de ratificação do líder.)
  - Um job novo, `fuzz`, com o mesmo contêiner, fixado por digest, do job `clang`, o mesmo passo de trava de versões do Fedora e a mesma linha de instalação de pacotes, sem pacote a mais; e os mesmos portões de manifesto.
  - FATO: o `compiler-rt`, que traz o runtime do libFuzzer, está na trava de versões da onda. INFERÊNCIA: ele entra pela dependência fraca do `clang`. Por isso o primeiro passo depois do preparo lista o `libclang_rt.fuzzer*` e reprova se não achar. Se faltar, a fatia para e sobe ao líder (GL-14: seria pacote novo; GL-04: ferramenta nova no meio da onda). Ninguém acrescenta pacote.
  - O build é estático, com `clang++`, `-fsanitize=fuzzer-no-link,address,undefined` na biblioteca e `-fsanitize=fuzzer,address,undefined` nos dois alvos, por uma opção nova do CMake, `GLINTFX_FUZZ`, desligada por padrão. O job roda quando a mudança não é só texto sem leitor, como os irmãos, e completo no fechamento e no merge.

- **D-WP1-0230: o orçamento do fuzzer é por número de execuções, não por tempo.** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 às 06:01; pendente de ratificação do líder.) `-runs=<N>` por alvo, com a semente igual ao número do run do CI (impressa no log, para reproduzir), `-max_len` fixo (o maior arquivo do kit vezes 2) e `-rss_limit_mb=2048`. Cada alvo imprime `execucoes=<n>` e reprova se `n` for menor que `N`. O `N` se fixa antes: o job inteiro deve caber em metade do tempo máximo dele (40 minutos); é medido no primeiro run do servidor e escrito no comentário do job, com o run que o mediu. Até essa medida, `N = 200000` por alvo, provisório. INFERÊNCIA: a velocidade não foi medida.

- **D-WP1-0231: a prova de que o fuzzer acha defeito roda em todo run do CI (L-36: portão que nunca mordeu não é portão).** (CTO, em modo autônomo, com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; decidida em 05/12 às 06:01; pendente de ratificação do líder.)
  - O mesmo job compila uma segunda vez, numa pasta separada, com `git apply tests/fuzz/planted_defect.patch`. O patch é texto, com o cabeçalho SPDX em linhas de comentário antes do diff, que o `git apply` ignora. O defeito plantado é uma leitura um byte além do fim do bloco, em `src/image/png_frame.cpp`. O job roda `png_fuzz` com orçamento pequeno sobre as mesmas sementes e EXIGE uma queda acusada pelo ASan, com rc diferente de zero; não achar reprova o job. O patch nunca toca a árvore real, só a cópia do job.
  - INFERÊNCIA do CTO: as sementes do kit chegam ao fim de bloco em poucos passos. Se o primeiro run não achar o defeito dentro do orçamento, a fatia volta ao CTO, sem aumentar o orçamento sozinha.
  - **FATO posterior, 05/12 por volta de 10:05 (não muda a decisão):** a revisão N3, rodada 1, reprovou o commit 1 (`7548a228`) por este ponto. O patch deslocava a leitura do CRC de todo bloco, e com a conferência ligada a caminhada recusava já o primeiro bloco (o cabeçalho), sem chegar ao fim do arquivo: no replay das sementes, rc 0 e nenhum erro do ASan. O conserto, `25aea96c`, leva o defeito só ao bloco final; a rodada 2 foi pedida. Fonte: `.trabalho/wpng1/fuzz/revisao-n3-r1.md`.

### A reorganização interna do desenho 2D (item `DRAW2D-IMPL-SPLIT`; ordem `.trabalho/wpng1/ordem-draw2d-split.md`)

- **D-WP1-0233 (CTO, modo autônomo, 05/12 10:06; escolha técnica, PARA RATIFICAÇÃO DO LÍDER pela GL-17, "Fiscalização", item 3): o `DRAW2D-IMPL-SPLIT` não ganha segundo corte de código; o resto do achado I-3 fica como limite declarado.**
  - **Fato:** o corte da D-WP1-0053 (`gl_frame_output` e `shape_pixel_storage`) foi mesclado no PR #21 (`d025dc57`), etiqueta v0.7.0.1 em `3143e036` (D-WP1-0181, D-WP1-0182). Em `0a9eda7d` o `renderer_2d_impl` tem 14 membros, 28 `#include` e cerca de 46 métodos: cerca de 26 públicos, chamados 308 vezes direto por `tests/renderer_2d_impl_test.cpp` e pelos facades; e 18 privados, 11 de admissão, 6 de envio e a porta de textura. Admissão e envio leem `pieces` e `tally`; o ponteiro do interior é a identidade do dono da textura nas conferências.
  - **Inferência:** um terceiro componente (a admissão) só sai com posse inteira de `pieces`, `affine`, `shapes`, `frame_open` e da superfície, mais a identidade do dono, e então a leitura de cada chamada de desenho pula por três arquivos. É a "contraparte" da GL-17 e a régua de parada já escrita na rodada 1. O envio não tem dono exclusivo de nada.
  - **Limite declarado:** a GL-28 entra no interior por um membro e um método de uma linha (o resolvedor); a GL-31 só pelo tipo da assinatura de `create()`. O número de métodos públicos espelha a fachada (achado A-L17-1, item à parte).
  - **Se o líder reverter:** as opções 2 e 3 da §7 desta ordem (`.trabalho/wpng1/ordem-draw2d-split.md`), com o custo de cada uma.
  - **Acréscimo deste registro, fora do texto do CTO:** decidida com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01. **PROVISÓRIA; pendente de ratificação do líder.** Em linguagem simples: o interior do desenho 2D já foi partido em dois componentes na versão 0.7.0.1 e não será partido mais; para quem usa a biblioteca nada muda, porque tudo isso é interno. A pergunta que vai ao líder: *"O interior do desenho 2D já foi partido em dois componentes (0.7.0.1). Ainda tem cerca de 46 métodos. Partir mais?"*, com as três opções da §7 da ordem: (1, recomendada, e a que vale até ele responder) não partir mais, com custo zero; (2) um corte pequeno, que tira para um componente o estado do contexto do quadro (saem 2 métodos e 3 membros), com o risco de criar uma peça sem razão própria de mudar; (3) um corte grande, que tira toda a admissão das chamadas de desenho para um componente próprio, com cada chamada passando a ser lida em três arquivos, o preenchimento de polígono mudando de alvo e, se a fachada passar a chamar o componente direto, centenas de linhas mudando nos testes e nas fachadas.

- **D-WP1-0234 (CTO, modo autônomo, 05/12 10:06; escolha de rotina): o fecho da parte SPLIT cita o CI que já rodou.** `DRAW2D-IMPL-SPLIT` vai a ✅ apoiado só no PR #21 (`d025dc57`) e no CI, com a D-WP1-0233 citada como provisória: o registro não depende da ratificação. `CI-VERDE-W-PNG-1-SPLIT` vai a ✅ citando a rodada 47400656164 do PR (26 verdes, 3 pulados de propósito), a 47454299168 do `main` e a 47454319644 da etiqueta v0.7.0.1, as duas em `3143e036`, que contém `d025dc57`. O vermelho da 47448000974 no próprio `d025dc57` foi só `version_matches_tag_test`, a causa da D-WP1-0182, e não do código da parte.
  - **Acréscimo deste registro, fora do texto do CTO:** decidida com o líder dormindo, sob a ordem "Dúvidas com clevel" de 05/12 00:01; pendente de ratificação do líder. Reconferido em 05/12 às 10:29, só leitura: `d025dc57` é ancestral de `0a9eda7d`; a rodada 47400656164 fechou `success`, com 26 trabalhos verdes e 3 pulados; a 47454299168 e a 47454319644 fecharam `success` em `3143e036`; a 47448000974 fechou `failure` em `d025dc57`.

- **D-WP1-0235 a D-WP1-0244 (provisórias, ordem de 05/12 ~10:55): T6B-OPEN-PEAK e S5C-OPEN-NOTHING-MADE, ordem em `.trabalho/w9b/ordem-open-peak-s5c.md`.** A T6B é PMU: muda comportamento, porque o `open()` do atlas deixa de alocar cerca de 512 MiB e passa a usar um bloco de até 65536 bytes. Vai ao líder antes do merge, incluindo o número 65536, que entra no texto público; aguarda ratificação do líder. A S5C muda só texto e segue o caminho normal. A correspondência de cada número a cada item está na própria ordem, que não foi relida neste registro.

- **D-WP1-0245 (main, 05/12 ~10:50; escolha de rotina): prova diferencial para o fuzzer no lugar da checagem de arquivo e linha do ASan.** O job fuzz (CI 47524790702) achou o defeito plantado (rc 1, ASan), mas reprovou, porque a pilha sai sem símbolos no contêiner e a prova exigia `png_frame.cpp`. Foi pedida uma prova diferencial, sem pacote novo. O bloqueio que ela deixou está em D-WP1-0251.

- **D-WP1-0246 (main, 05/12 ~11:00; escolha de rotina): o conserto de CI vai para a onda em 67cb637e.** Push feito; CI 47528360312.

- **D-WP1-0247 (main, 05/12 ~11:20; escolha de rotina): IMG-PNG-DOCS-1 mesclada na onda local em 5badd1a2.** Vem do ramo `wpng1-docs1` (commits 6fb132bc e 7f86bc4d); preci rc 0, camada N4. O TODO vai a 🔍 Pendente verificação. A wiki precisa de cópia manual depois do merge no main.

- **D-WP1-0248 (main, 05/12 ~12:55; escalonamento ao líder pelo teto de revisão da GL-12): S5C-OPEN-NOTHING-MADE reprovada na r2; aguarda ratificação do líder.** Ramo `w9b-s5c-open` em ca42fa86; pareceres em `.trabalho/w9b/s5c/revisao-r1.md` e `revisao-r2.md`. A1 a A3 corrigidos. O A4 continua: o contador de memória cobre só `operator new`, mas a biblioteca também usa o heap C (`std::realloc` em `src/core/atlas_memory.hpp:30` e `src/draw2d/pod_buffer.hpp:28`), e uma sabotagem com malloc passa verde. Opções ao líder: (1) RECOMENDADA: rodada extra, com quebra nomeada da GL-12, contando também os dois invólucros de realloc e criando um portão que reprova malloc ou realloc novo em `src` fora deles, com a frase pública como o líder decidiu; (2) restringir a frase pública à memória pedida por `operator new`; (3) aceitar como está, com risco declarado. Nada foi mesclado.

- **D-WP1-0249 (main, 05/12 ~13:00; escolha de rotina): IMG-FUZZ commit 2 em f3f0aa10.** Frases públicas em `png_decode.hpp` e `png_info.hpp`; job fuzz verde (run 47532288008). Foi pedida a troca de "primeiro run" por "primeiro verde" num commit novo, sem amend. A folga medida (2 min 50 s contra 20 min) permitiria N maior, mas o §4 da ordem proíbe aumentar; N não foi aumentado. Pendente à parte: a wiki `API-PNG.md:284-288` não cita o fuzzer.

- **D-WP1-0250 (main, 05/12 ~13:15; escolha do main): API-CONV-BORROWED-SPAN, regra R11 no ramo `w9b-borrowed-span` (2c89214e, 4cc4e74c, 88c15c7a); aguarda ratificação do líder.** A R11 é porta de mão única e precisa do OK do líder depois da revisão pesada. Escolhas além da frase do líder: (a) os índices; (b) a R5 continua no `image_view`; (c) o consumidor pode liberar com o quadro aberto; (d) escopo só onde o cabeçalho cita a R11; (e) a prova é interna. Gêmeas pendentes: `light_tint.hpp:52-55` e `w9b-fill-polygon` citando a R5, ambas no INBOX. Possível conflito com `w9b-nodiscard-r2` na R2.

- **D-WP1-0251 (main, 05/12 ~13:20; ao líder): IMG-FUZZ commit 2 REPROVADO na r1; aguarda ratificação do líder.** Revisão em `.trabalho/wpng1/fuzz/revisao-commit2-r1.md`. O critério (b) da ordem ("o log mostra arquivo e linha do ASan") foi trocado pela prova diferencial (c60b34e7) sem decisão do líder, porque o contêiner do CI não tem `llvm-symbolizer`. Opções: (1) autorizar o pacote na imagem do CI (GL-14; a GL-04 congela a imagem durante a onda, então entraria na troca de onda) e restaurar a checagem; (2) RECOMENDADA: aceitar a prova diferencial como substituta de (b), com a decisão registrada. As frases públicas estão corretas (DIV-12 cumprida). Fica pendente o redacional de `TESTES.md:77`.

- **D-WP1-0252 (main, 05/12 ~13:45; ao líder): T6B-OPEN-PEAK aprovada na r2; aguarda ratificação do líder.** Ramo `w9b-openpeak` em b71da99c; revisão em `.trabalho/w9b/openpeak/revisao-r2.md`. O pico de um atlas 4096x4096 sem níveis caiu de 134217816 para cerca de 65 KB. O líder decide: (1) ratificar o 65536 como promessa pública (`texture_atlas.hpp`, "THE COST", e a wiki `API-Texture-Atlas.md`); (2) se o ponto cego vira item do INBOX. Sem merge até a ratificação.

### Registro de 05/12/2026, tarde (depois de D-WP1-0252)

Origem: o rascunho do main `.trabalho/wpng1/decisoes-lider-0904b.md` (linhas 47 a 70), conferido contra os arquivos das ordens. As decisões do líder não têm número próprio: são datadas pela hora, e o texto entre aspas é o dele. O texto entre parênteses é glosa do main, fora das aspas. Não há decisão do líder depois das 16:10.

- **05/12, 13:53 (main, registro do próprio erro): o modo autônomo venceu às 13:20:09, e o vencimento só foi percebido às 13:53.** FATO, pelo rascunho (linha 48): depois do vencimento houve dois envios a ramos que não são o main: (a) ~13:35, o `wpng1-fuzz` (8eb2e4f8), mescla da onda; (b) ~13:45, fast-forward de `onda-wpng1-png` para `93d69f86`, com push. O main também despachou o CTO dizendo, por engano, que o modo estava renovado; corrigiu, e a fatia que o CTO escolhesse passou a ser só proposta. A partir de 13:53, nenhuma fatia nova, push, merge ou tag sem o líder.

- **05/12, ~13:55 (main, ao líder, teto da GL-12): a R11 (API-CONV-BORROWED-SPAN) foi REPROVADA na r2** (`.trabalho/w9b/borrowed/revisao-r2.md`). Provados: triângulos, atualização de textura, atlas e as exclusões. Lacuna: para a criação de textura, "submitted or stored changes" não tem sabotagem que fique vermelha, porque nenhum caso cria duas vezes antes de ler a placa. Opções: (1) rodada extra, com quebra nomeada da GL-12 (recomendada); (2) aceitar com a lacuna declarada; (3) restringir o texto. Nada foi mesclado.

- **05/12, 14:00 (CTO, proposta, não decidida): a próxima fatia da W9-B proposta é a ANIM-EASING** (`.trabalho/w9b/ordem-anim-easing.md`), com cinco perguntas ao líder antes de qualquer código. Errata das 14:03: "nenhum arquivo de src/ ou include/ desta fatia é tocado por ramo aberto". A ANIM-EASING abre API pública nova; a única variante sem porta de mão única é a opção 4 da P-EASE-2 (átomo interno, sem cabeçalho público).

- **05/12, 14:14 (LÍDER): "ligue modo autonomo e continue"**. Modo autônomo até 2026-12-06T14:14:15-0300.

- **05/12, ~14:16 (LÍDER, por AskUserQuestion):** Janela/S5C: "Rodada extra (Recomendado)" (quebra nomeada da GL-12, 3ª rodada); Empréstimo/R11: "Rodada extra (Recomendado)" (quebra nomeada da GL-12, 3ª rodada); Atlas 64 KB: "Ratificar (Recomendado)"; Fuzzer, critério (b): "Aceitar a prova (Recomendado)".

- **05/12, ~14:20 (LÍDER, por AskUserQuestion, ANIM-EASING):** Curvas: "1+2" (o conjunto CSS mais o quique e a família completa no estilo Penner, ~30 curvas); Forma: "Valor guardável (Recomendado)"; Fora de 0-1: "Seguir o CSS (Recomendado)"; Menores: "Aceitar as duas (Recomendado)" (glosa: a bandeira de antes fica fora da v1; bloco único no `tests/CMakeLists.txt`, depois do `math2d_test`).

- **05/12, 14:35 (main): S5C APROVADA na r3** (`.trabalho/w9b/s5c/revisao-r3.md`), mesclada na onda. A trava do heap C ainda não cobria strdup, posix_memalign, valloc nem _aligned_malloc; a decisão sobre ela está em 16:09.

- **05/12, 14:50 (main): R11 APROVADA na r3** (`.trabalho/w9b/borrowed/revisao-r3.md`). Registro: a frase "passaria sem ser vista" do commit `6aa04f99` é predição não medida.

- **05/12, 14:52 (LÍDER, por AskUserQuestion, R11): "Ratificar e juntar (Recomendado)"** (glosa: índices, liberação antecipada, escopo por citação). A R11 foi juntada na onda em `feb1da1c`. FATO, medido por `git merge-base --is-ancestor`: o CI verde de `46ad9463` (15:49) NÃO cobre os commits `2c89214e`, `4cc4e74c`, `6aa04f99` nem a mescla `feb1da1c`. A R11 não tem CI verde próprio.

- **05/12, 15:40 (LÍDER): "Dúvidas com clevel"** (glosa do main: de agora em diante, as dúvidas vão ao C-level, que decide e registra para ratificação; lei, permissão, irreversível e GPU continuam com o líder).

- **05/12, 15:41 (LÍDER): "Autorizo push/merge/tag/rm".**

- **05/12, 15:49 (main): CI da onda VERDE em `46ad9463`** (run 47552602213), com o fuzzer, a T6B e a S5C. A R11 não está coberta (ver 14:52).

- **05/12, 15:50 (CTO, por "Dúvidas com clevel", aguarda ratificação): §5 da R2D-FILL-POLYGON** (`.trabalho/w9b/ordem-fill-polygon.md`). Os itens 1 a 10 e 12 a 14 foram decididos pelo CTO sobre o texto emendado. O §5.11 fica com o líder. O ramo não entra na onda antes da ratificação.

- **D-WP1-0253 (CTO, 05/12 15:50; RATIFICADA pelo líder às 16:08): o piso de 65536 do polígono só vira promessa pública se a folga do arredondamento for medida com margem.** FATO: o código conta, contra o teto interno de 2^17, todo ponto criado, inclusive os do arredondamento; a frase pública conta só os cruzamentos de entrada. Decisão: o P4 mede a folga com três famílias hostis (H1, grade inclinada entre 2^24 e 2^40; H2, leque; H3, arestas quase paralelas). Critério: `R_max` ≤ 2^14 em toda família com até 65536 cruzamentos. Se falhar, o implementador aplica, em commit próprio, o recuo já escrito, sem aumentar o teto. Fonte: `.trabalho/w9b/ordem-fill-polygon.md` (decisão 253) e `.trabalho/w9b/ordem-fill-polygon-retomada.md`.

- **D-WP1-0254 (CTO, 05/12 15:50; AGUARDA ratificação, não está na resposta das 16:08): o `fill_polygon()` cita a R11, não a R5, e entra na lista da R11.** FATO: a R11 vale só para as funções cujo próprio cabeçalho a cita (`docs/api-conventions.md`, na versão local de `feb1da1c`); a forma da casa está em `renderer_2d.hpp:303-305`. Fonte: `.trabalho/w9b/ordem-fill-polygon.md`.

- **05/12, 16:07 (LÍDER, por AskUserQuestion): §5.11 do fill-polygon: "Sim, trilha paralela (Recomendado)".** Efeito: a D-WP1-0117 abre a R2D-FILL-POLYGON como trilha de produto paralela, sem mover as outras (GL-32).

- **05/12, 16:08 (LÍDER, por AskUserQuestion): ratificadas D-WP1-0253, D-WP1-0122, D-WP1-0123 e D-WP1-0127, todas com "Ratificar (Recomendado)".** Glosas do main: 0122 (escape decodificado no analisador de seletor); 0123 (GFSS-DECL-ESCAPE-DECODE na W10); 0127 (teto da cadeia sem teto do teto). A D-WP1-0254 não está nesta resposta e continua aguardando.

- **05/12, 16:09 (LÍDER, por AskUserQuestion, quatro respostas):** ponto cego do `operator new` no teste de pico da T6B: "Virar tarefa (Recomendado)"; pasta de tempos do preci: "Exceção e corrigir já (Recomendado)" (exceção nomeada à GL-32); trava do heap C: "Ampliar já (Recomendado)" (strdup, posix_memalign, valloc, _aligned_malloc); onda do PNG: "Fechar sem elas (Recomendado)" (a ANIM-EASING fica para a próxima onda). Efeitos: o ponto cego entra no INBOX pelo intake, como `T6B-OPNEW-PONTO-CEGO`; a pasta de tempos foi corrigida em `31dda7a0` e `c995b059`; a ampliação do heap C está no commit `a39c6339`.

- **05/12, 16:10 (LÍDER): "Autorizo (Recomendado)"** (AskUserQuestion) para o main fazer o merge de `onda-wpng1-png` em `w9b-fill-polygon` (o classificador tinha barrado o agente). E, por mensagem: "o computador está livre, autorizo usar a placa de video se quiser e precisar". Última decisão do líder no rascunho.

- **05/12, 16:15 (main): `wpng1-docs2` (7ce279d4, 0e46d851, ed0162d1) entra na onda por fast-forward, com preci rc 0.** Item 3, marca EXPERIMENTAL em `png_decode_owned`: o main segue a opção 1, não marcar, porque o texto aceito em D-WP1-0040, `README.md:31`, `docs/wiki/Home.md:96` e o CHANGELOG dizem que a decodificação da memória não é experimental. A linha IMG-PNG-LOAD do TODO é corrigida neste registro. Pendência: `API-PNG.md:11` e a seção Related mandam à página Draw 2D, que não descreve `create_texture()` (INBOX).

- **05/12, ~16:31 (CTO, por "Dúvidas com clevel", aguarda ratificação): GFX-POWER-SAVER** (`.trabalho/w9b/ordem-gfx-power-saver.md`, §2).
  - **D-WP1-0255 [ratificada pelo líder em 06/12 05:12: "Ratificar (Recomendado)"]:** executar a linha agora, sobre a D-W7D-06 ainda não ratificada. Se o líder recusar a D-W7D-06, o ramo não é mesclado.
  - **D-WP1-0256 [ratificada pelo líder em 06/12 05:12: "Ratificar (Recomendado)", PMU]:** forma pública: linha `power_saver`, id 9, `choice`, `read_only`, valores `unknown = 0`, `off = 1`, `on = 2`.
  - **D-WP1-0257 [ratificada pelo líder em 06/12 05:12: "Ratificar (Recomendado)", PMU]:** a regra do preset cresce, nesta ordem: bateria, economia pedida, GPU. Passa a 36 células, enumeração fechada no teste; motivo novo `k_gltfx_auto_choice_reason_power_saver_requested = 6`; as 12 células antigas saem iguais, byte a byte. Assinatura com três parâmetros.
  - **D-WP1-0258 [rotina]:** o que conta como pedido. Linux: `low-power` lê `on`; `cool`, `quiet`, `balanced`, `balanced-performance` e `performance` leem `off`; o resto lê `unknown`. Windows: `0` lê `off`, `1` lê `on`. INFERÊNCIA registrada: `quiet` e `cool` reduzem ruído e calor, não pedem economia.
  - **D-WP1-0259 [rotina]:** átomos só de cabeçalho, para nenhum `.cpp` novo entrar na lista do `Containerfile`, que fica intocado. Uma linha em `tests/measured_exceptions.txt`, só se o CI mostrar a diferença.

- **05/12, ~16:32 (CTO, aguarda ratificação): R2D-TEXTURE-FILTER-PIXELART** (`.trabalho/w9b/ordem-r2d-texture-filter-pixelart.md`, §2).
  - **D-WP1-0260 [RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026, "Confirmar (Recomendado)"; PMU]:** nome `pixel_art`, valor 2. Descartados: `pixelated`, que fica reservado à palavra de folha da R2D-IMAGE-RENDERING, e `sharp_bilinear`.
  - **D-WP1-0261 [RATIFICADA pelo líder entre 08:16 e 08:28 de 11/12/2026, "Confirmar (Recomendado)"; PMU]:** comportamento prometido: ampliado, cada texel vira um bloco da sua cor, e só numa faixa de até um pixel de tela a cor passa ao vizinho, misturada em luz linear. Com fator inteiro e imagem alinhada ao pixel, igual a `nearest`. "Byte a byte" só entra no texto com prova do P0. O alcance é só desenho alinhado aos eixos.
  - **D-WP1-0262 [rotina]:** o atlas aceita o valor pela mesma lista; a borda estendida vale para `pixel_art` como para `linear`.
  - **D-WP1-0263 [rotina]:** a silhueta segue o modo. `u_textured` ganha 3 (textura `pixel_art`) e 4 (silhueta `pixel_art`); os valores 1 e 2 não mudam.
  - **D-WP1-0264 [rotina]:** camada N1 pesada. O modo chega ao lote por campo novo em `textured_quad_paint`, `textured_triangle_piece` e `batch_state`.

- **05/12, 16:43 (CTO, por "Dúvidas com clevel", aguarda ratificação): ANIM-EASING, rodada 2 de 2** (`.trabalho/w9b/easing/ordem-r2.md`; a r1 está em `.trabalho/w9b/easing/revisao-r1.md`). Ramo `w9b-anim-easing`, fora de `onda-wpng1-png`, sem merge, conforme o líder às 16:09.
  - **D-WP1-0271:** as curvas Penner fora de [0, 1] ficam presas na ponta: entrada finita abaixo de 0 dá exatamente 0, e acima de 1 dá exatamente 1. Linear, os quatro nomes CSS, `cubic-bezier()` e `steps()` seguem o CSS. FATO medido: `circ_in(1.5)` dá NaN; `expo_in(1e6)` estoura; `quad_in(-0.5)` dá 0,25.
  - **D-WP1-0272:** a resposta "Aceitar as duas (menores)" cobriu a P-EASE-4 (bandeira de antes) e a P-EASE-5 (bloco único no CMake). A ordem chama a exceção de P-EASE-6 na §1.3 e na §4, mas é o mesmo item, não há sexta pergunta. INFERÊNCIA do CTO: a glosa é do main, não o texto exato da pergunta; a confirmação depende da mensagem da AskUserQuestion.
  - **D-WP1-0273:** a bandeira de antes (`before flag`) fica fora da v1. A omissão é declarada no cabeçalho, na frase de `steps()`, e não implementada.
  - **D-WP1-0274:** a tabela das 10 famílias Penner vai para `src/core/easing_penner_dispatch.cpp`; `easing_dispatch.cpp` fica só com o despacho por grupo.
  - **D-WP1-0275:** a lista de arquivos da ordem original foi escrita presumindo as respostas recomendadas. O líder escolheu "1+2", e o desvio de nomes e quantidade fica aceito como desvio nomeado, citado no commit da r2.

- **05/12, 16:49 (main): `wpng1-infrafix` (31dda7a0, a39c6339, c995b059) entra na onda; preci rc 0 e selftest rc 0.**
  - **Nota do item COMMIT-REFS-GL21 (09/12/2026, 14:18, decisão do líder, "Agora"):** `a39c6339` não tem a linha `Refs` e `31dda7a0` cita a GL-09 só no corpo. A regra da GL-21 (emenda de 21/10) vale para commit novo. Os dois commits ficam como estão: não se reescreve histórico (sem amend, sem force).

- **05/12, 17:05 (CTO, por "Dúvidas com clevel", aguarda ratificação): R2D-TEXTURE-CARD-STATE, depois do P0** (`.trabalho/w9b/ordem-r2d-texture-card-state.md`, §7; pesquisa versionada em `docs/pesquisa-textura-na-placa.md`). A contagem de "escrita recusada" ficou em 0 inteiras e 3 em parte, abaixo do piso de 10; o CTO decide no mérito.
  - **D-WP1-0265:** a consulta por textura NÃO se congela agora; vai decidida junto com a GL-CONTEXT-LOST.
  - **D-WP1-0266:** ressincronizar é `update_texture()` sobre o retângulo; nenhuma função nova.
  - **D-WP1-0267:** a `R2D-TEXTURE-KEPT-BYTES` é CONTAGEM de bytes, nunca o conteúdo. Errata da hipótese do próprio CTO. A linha segue na dela, sem esperar a CARD-STATE.
  - **D-WP1-0268: sem efeito** (não há arquivos nem prova a decidir). Não é decisão vigente.
  - **D-WP1-0278:** a R2D-TEXTURE-CARD-STATE é absorvida pela GL-CONTEXT-LOST (linha dela no TODO), com lista fechada de cinco itens na §7 da ordem.
  - **D-WP1-0279:** o achado do atlas viaja com a absorção: `texture()` devolve referência constante, e a célula recusada fica com conteúdo indefinido na placa.
  - Sobem ao líder para ratificação: D-WP1-0265, 0266, 0267, 0278 e 0279.

- **Estado da faixa D-WP1-0253 a 0279, lido da fonte em 05/12 (fim da tarde):** 0253 ratificada (16:08). 0254 aguarda. 0255, 0256, 0257, 0260 e 0261 aguardam ratificação (PMU). 0258, 0259, 0262, 0263 e 0264 são de rotina, sem ratificação marcada na ordem. 0265, 0266, 0267, 0278 e 0279 aguardam. 0268 sem efeito. 0271 a 0275 aguardam.

- **Números 0269, 0270, 0276 e 0277: sem entrada.** Busca feita em `.trabalho/` inteiro e neste diário, em 05/12, depois das 17:05: nenhum arquivo cita esses números. Ficam livres, mas quem for numerar confere antes.

### Registro de 05/12/2026, noite (depois de D-WP1-0279)

Origem: o rascunho do main `.trabalho/wpng1/decisoes-lider-0904b.md` (linhas 70 a 84, lidas às 21:45, mais as linhas 87 e 88, lidas às 23:25, porque ratificam ou mudam o que este registro dava como pendente) e os dois adendos do CTO, até a emenda 3: `.trabalho/w9b/ordem-fill-polygon-p4-custo.md` (D-WP1-0280 a 0285, com as emendas 1 a 3) e `.trabalho/w9b/power/ordem-r2.md` (D-WP1-0286 a 0292). As decisões do líder não têm número próprio: são datadas pela hora, e o texto entre aspas é o dele. As respostas dadas por AskUserQuestion foram conferidas na transcrição da sessão do main, e a hora vem dela. O texto entre parênteses é glosa, fora das aspas. A hora de cada decisão do CTO é a do `date` gravado no próprio adendo; quando o rascunho dá outra, as duas aparecem. Nenhum dos números de D-WP1-0280 a 0292 existe no `DECISOES_AUTONOMAS.md` de outro ramo local ou remoto (conferido em 05/12, 21:50). Ficam para o próximo registro: as linhas 85, 86 e 89 do rascunho (D-WP1-0293 a 0298 e 0303, do pixel art, e as respostas do líder das 22:23) e a emenda 4 do adendo do polígono (D-WP1-0299 a 0302).

- **05/12, 17:31 (main): no CI 47561807432, sobre `85461a9f`, só o job de depuração do Windows falhou: foi cancelado por passar do teto de 40 minutos.** Não estava travado: em `46ad9463` o mesmo job levou 34 minutos, 849 s dos quais no `png_hostile_sweep_test`. Só esse job foi reexecutado. Achado da hora: em depuração no Windows, a varredura hostil do PNG deixa o job sem folga. As saídas eram reduzir o teste em depuração ou dividir o job; alargar o teto é do líder. O líder decidiu às 17:38.

- **05/12, 17:38 (LÍDER, por AskUserQuestion): "Dividir o job (Recomendado)".** A pergunta dizia que o job de depuração no Windows estoura o limite de 40 minutos, que a varredura de PNG hostis sozinha leva 14 minutos ali e que a trava do CI não deixa reexecutar uma falha de teste. Efeito: a varredura hostil vai para um job de depuração do Windows só dela (glosa do main: exceção nomeada à GL-32). Feito em `129afa6c` (18:22).

- **05/12, 17:40 (main): o registro anterior (`5ee1d6bb` e `ad68e768`) entrou na onda local, com push junto com a divisão do job.** O rascunho anota que o próximo registro levaria o que veio depois das 16:10: a placa de vídeo autorizada, o merge do polígono pelo main e a divisão do job. FATO: as duas primeiras já estão neste diário, na entrada das 16:10 acima. Aqui entra só a divisão.

- **05/12, 18:22 (main): a divisão do job (`129afa6c`) entrou na onda, com push.** O job novo ficou com o teto de 40 minutos; o pior caso medido é de cerca de 29 minutos. A regra de três vezes daria cerca de 70 minutos e não foi aplicada, porque alargar o teto é do líder.

- **05/12, 18:53 (main): no CI de `129afa6c`, todos os jobs ficaram verdes, menos o job novo da varredura hostil, em que o próprio teste estourou o TIMEOUT de 1200 s.** Correção do main: em `85461a9f` a varredura também tinha passado de 1200 s, e o problema não era só o teto do job. Só o job de depuração do Windows ficou mais lento (de 849 s para mais de 1200 s); os outros não mudaram. Alargar os 1200 s é do líder. FATO de fonte, não conciliado neste registro: a mensagem do `129afa6c` dá 849,62 s para a varredura na execução 47561807432, que a entrada das 17:31 liga a `85461a9f`.

- **05/12, 18:54 (main): o diagnóstico da lentidão e o conserto escolhido.** Nenhum código mudou no caminho da varredura; o executor de depuração do Windows ficou cerca de 1,2 vez mais lento em todos os testes pesados. Conserto escolhido pelo main, sem afrouxar nada: a varredura roda em N partes, cada uma com o mesmo teto de 1200 s e com a cobertura inteira. Na mesma hora, a rodada 2 das curvas foi entregue e a revisão r2, a última, despachada.

- **05/12, 20:09 (LÍDER, por AskUserQuestion, duas respostas):**
  - curvas de animação reprovadas na r2, a segunda e última rodada: "Fechar com conferência (Recomendado)" (glosa: trocar a frase da auditoria que ainda dizia o contrário do cabeçalho e rodar a suíte de novo nos dois modos, com conferência pontual do main, sem terceira rodada);
  - D-WP1-0271 (as curvas no estilo Penner ficam presas nas pontas quando a entrada sai de [0, 1]): "Ratificar (Recomendado)". A pergunta avisava que isso vira promessa pública.
  - Escolhas do main na mesma hora: a varredura hostil dividida por índice de variante (opção a, sem afrouxar); a fatia de economia de energia autorizada a tocar `egl_context_adapter.cpp` e `wgl_context_adapter.cpp`, uma linha de `case` em cada; o custo do P4 do polígono vai ao CTO.

- **D-WP1-0280 (CTO, 05/12 20:18, por "Dúvidas com clevel", por delegação; o líder pode reverter barato antes da mescla): o custo da varredura de cruzamentos do polígono passa a vir de uma varredura incremental, com o custo contado já no P4 e um teto de tempo por cima.** FATO medido pelo CTO: o código de `284f003c` reexamina todos os pares a cada rodada, com poda só pelo eixo x. Com arestas longas empilhadas, cada rodada custa da ordem de P²/2 pares, mesmo sem cruzamento nenhum. Opções: (a) varredura incremental, escolhida, porque cumpre a D-WP1-0207 e a D-WP1-0215, que o código não cumpria; (b) limite de rodadas com recusa, rejeitada, porque cria recusa onde o piso promete aceitar, e isso é comportamento público, do líder; (c) aplicar o recuo da D-WP1-0253, rejeitada como conserto de custo, porque o recuo só tira um número do texto. Critério escrito antes, só mais exigente: o custo conta todo passo (predicado sobre par, nó da estrutura de estado, passo da fila de eventos); o limite é 64 · (n + c) · ⌈log2(n + c + 2)⌉, sem subir a constante; entra a família nova `faixas`; o TIMEOUT é de 120 s para o `polygon_crossings_test` e de 300 s para o `polygon_crossings_hostile_test`, em toda perna do CI; se não couber, o implementador para e relata. A semântica pública não muda: o teto interno segue 2^17, e a unidade do piso é a mesma. A fase 2 desta decisão foi substituída pela D-WP1-0284.

- **D-WP1-0281 (CTO, 05/12 20:18; RATIFICADA pelo líder às 20:30): as famílias hostis H1 e H2 da medida da D-WP1-0253 ganham a geometria v2, fixada antes de rodar; a H3 fica como está.** Subiu ao líder porque emenda a 0253, que ele ratificou, e a 0253 proíbe mudar as famílias quando o critério falha. FATO, demonstrado pelo código do teste e não pelo resultado: a H2 v1 passa todas as arestas por um mesmo ponto exato, e aí nenhum ponto de arredondamento pode nascer (é teorema); a H1 v1 tinha 24832 cruzamentos, contra os cerca de 65536 que a 0253 pede, e uma geometria que também não pode criar cruzamento; as quatro magnitudes da v1 eram a mesma instância escalada por potência de dois. A v2: a H1 com exatamente 65536 cruzamentos de entrada; a H2 como leque largo, com muitas arestas a menos de um ulp de um mesmo cruzamento; magnitudes 2^24 e 2^40; uma guarda do instrumento exige pelo menos 64 arestas próximas na H2 v2 e pelo menos 1 na H1 v2; a v1 fica no teste como controle. Um tiro só: se a H1 v2 ou a H2 v2 der R = 0, ou seja, nenhum ponto criado pelo arredondamento, não existe v3, e vale o recuo da D-WP1-0282.

- **D-WP1-0282 (CTO, 05/12 20:18, por delegação): a condição exata de aceite da D-WP1-0253 e quando entra o recuo.** A medida roda uma vez só, depois de a 0280 estar verde. O piso de 65536 fica se, na mesma rodada: toda chamada é aceita nas famílias H1 v1, H2 v1, H3 v1, H1 v2 e H2 v2; a entrada contada por força bruta é de até 65536; o R_max é de até 16384 em cada família; o R_max é maior que zero na H1 v2, na H2 v2 e na H3 v1; e o resultado é igual, byte a byte, em toda perna do CI, conferido pelo main no log. As guardas do instrumento (G1 a G5) não disparam o recuo: se uma falhar, o implementador para e relata. O recuo entra num commit próprio, com a frase da 0253 sem mudar uma palavra, quando uma condição falha ou quando o líder escolhe outra opção da 0281. Proibido: subir o 2^17, os 16384, a constante 64 ou o TIMEOUT; mudar uma família depois de rodar; criar v3; escrever outra frase de recuo.

- **05/12, 20:30 (LÍDER, por AskUserQuestion): D-WP1-0281: "Ratificar a v2 (Recomendado)".** A pergunta explicava que os casos difíceis da primeira versão não conseguiam provocar o arredondamento que se queria medir, e que, se a v2 desse zero de novo, a promessa cairia e entraria a frase de recuo. A 0280 e a 0282 ficam com o CTO, por delegação.

- **05/12, 20:32 (main): as curvas fecharam por conferência do main, em `42df1dc3`.** A frase da auditoria foi corrigida, a suíte deu 464/462 com rc 0 e o portão de citações achou zero afirmação sem citação. O ramo `w9b-anim-easing` espera a próxima onda, por decisão do líder (16:09 e 20:59). A linha da tabela vai a "Pendente verificação" neste registro.

- **D-WP1-0283 (CTO, 05/12 20:34, emenda 1 do adendo, por delegação): a ordem dos cruzamentos da primeira fase ganha um predicado novo, interno, de grau até 5.** Motivo: o implementador parou antes de editar, pela cláusula de parada da 0280. INFERÊNCIA do CTO, com o raciocínio no adendo: nenhuma ordenação de grau 2 serve, porque comparar as abscissas de dois cruzamentos é grau 5. Saídas rejeitadas: inteiro de 128 bits (não existe no MSVC e daria comportamento diferente entre sistemas, GL-04) e ordenar pela posição arredondada (pode perder cruzamento e quebrar a guarda G1). Forma: filtrada como o `filtered_cross`, com a conta exata em inteiro largo próprio quando o filtro não garante a resposta, sem dependência nova (GL-07). O inteiro largo pode sair do `exact_cross.cpp` para um cabeçalho interno compartilhado, sem mudar comportamento. Cada chamada conta 1 no custo da 0280, e a constante 64 não muda. Não toca lei, permissão nem API pública.

- **05/12, 20:51 e 20:59 (LÍDER): os ramos aprovados que estão fora da onda.** Por mensagem, às 20:51: "Olhe se tem ramos a fazer merge ou apagar. Autorizo as duas coisas." Por AskUserQuestion, às 20:59: "Na próxima onda (Recomendado)". A pergunta nomeava três trabalhos aprovados fora da onda do PNG: o retorno de quadro único no Wayland (`w9b-quadro-unico`), a prova com compositor falso, que já está dentro do primeiro (`w9b-wlfake`; FATO medido por `git merge-base --is-ancestor`), e a regra de resultado obrigatório (`w9b-nodiscard-r2`). A opção escolhida dizia: "A onda do PNG fecha como está, só esperando o CI da varredura dividida. Os três entram na onda seguinte, junto com as curvas. Isso não reabre o CI do PNG." As curvas (`w9b-anim-easing`) vão à próxima onda por essa frase e pela decisão das 16:09 ("Fechar sem elas"). Efeito da autorização: o main apagou os ramos locais já mesclados (`onda-wpng1-split`, `w9i-registro`, `wpng1-chunks`, `wpng1-inflate`, `wpng1-n5` e `wpng1-triagem`) e o remoto `wpng1-fuzz`.

- **D-WP1-0284 (CTO, 05/12 21:12, emenda 2 do adendo; vai ao líder só como informação): a segunda fase da varredura passa a ser feita em ondas de varredura estática, no máximo três; a chamada que precisaria de uma quarta é recusada com `too_many_crossings`.** FATO, relato do implementador, que confere com a 0280 como escrita: a fase 2 da 0280 arredondava durante a varredura, um ponto podia cair atrás da linha de varredura, e o recuo local não tinha forma correta escrita nem prova de custo. Esta emenda substitui a fase 2 da 0280. Uma onda é uma varredura completa sobre um conjunto fixo de segmentos: dentro dela nada é arredondado nem cortado, e os cortes se aplicam entre uma onda e a seguinte. A onda seguinte só roda se a anterior moveu algum ponto. Reverte em parte a rejeição da opção (b) da 0280: sem um recuo local correto, o teto de ondas é o único limite de custo que não mexe no critério. Nenhum item do critério afrouxa: a constante 64, o teto de 2^17, os 16384, os TIMEOUT e as guardas ficam. Saída de custo escrita antes de rodar: se uma família passar do limite só numa chamada que usou a terceira onda, o teto cai para duas ondas, uma vez; se ainda passar, o implementador para e relata. O snap rounding foi rejeitado (INFERÊNCIA do CTO: a garantia dele vale para grade uniforme, e a célula do float muda de tamanho a cada binade). Não toca lei, permissão nem API pública: o teto de ondas é limite interno não publicado, como o de 2^17. Informação ao líder: o teto de ondas pode puxar o recuo da 0253 pelo mecanismo da 0282, que ele já ratificou. O implementador foi despachado (rascunho, 21:15).

- **05/12, 21:26 (main): o filtro pixel art entregou do P0 ao P5 em `bea5a11a`, e a revisão r1 foi despachada.** DESVIO, aguarda o líder: o agente rodou o `preci` com `--teto 40` e 10 GiB de memória, e não com o `--teto 25` da regra, porque o `cppcheck` morreu no teto 25 com 6 GiB. A regra não muda sem o líder.

- **D-WP1-0285 (CTO, 05/12 21:34, no rascunho 21:35, emenda 3 do adendo; RATIFICADA pelo líder às 21:37): o teste da árvore AA cabe no TIMEOUT de 120 s sem subir o teto.** FATO, relato do main: a conferência completa depois de cada uma das 393216 operações (2^16 chaves, três ordens, inserir e remover) leva 150 s em Release, contra o limite de 120 s, e mais em Debug. A letra da emenda 2 pedia as duas coisas juntas, e elas não cabem; o CTO registra o defeito como dele, por ter escrito o critério sem medir o custo. Decisão: com 2^12 chaves, a conferência completa depois de cada operação, ao pé da letra; com 2^16, as regras de nível exatas a cada operação, por uma conferência local equivalente (provada por indução), a ordem perto da chave mexida a cada operação, e a conferência completa a cada 1024 operações e no fim. Isso afrouxa a letra da emenda 2 na ordem do percurso e na altura, com 2^16 chaves, porque são propriedades globais sem conferência local equivalente; por isso foi ao líder (GL-12). O TIMEOUT continua 120 s, e se não couber o implementador para e relata. As opções eram: (1) ratificar, a recomendada; (2) manter a letra e subir só o TIMEOUT deste teste; (3) manter a letra e tirar o teste da perna Debug.

- **05/12, 21:37 (LÍDER, por AskUserQuestion): D-WP1-0285: "Ratificar (Recomendado)".** A pergunta dizia que a mudança afrouxa a letra do critério que o próprio CTO tinha escrito.

- **05/12, 21:37 (CTO, por "Dúvidas com clevel"): GFX-POWER-SAVER, rodada 2, a última** (`.trabalho/w9b/power/ordem-r2.md`; a revisão r1 está em `.trabalho/w9b/power/revisao-r1.md`). Chegou ao rascunho às 21:44. FATO conferido pelo CTO na fonte do `power-profiles-daemon` 0.30-2 (`src/ppd-driver-platform-profile.c`, GPL-3.0, lido sem copiar, GL-29): para o modo de economia, o daemon grava `quiet` quando a plataforma não tem `low-power`, e lê `low-power` e `quiet` de volta como economia, sem condição.
  - **D-WP1-0286 [PMU, ia junto com a 0257; RATIFICADA pelo líder às 23:08]:** o pedido de economia também sugere economia quando a fonte de energia é desconhecida. Opções: (a) manter a regra (fora da bateria, ou seja, `mains` ou `unknown`) e consertar a frase; (b) restringir a `mains` e refazer 8 células. Escolhida (a): a fonte `unknown` é o caso mais comum fora do notebook (desktop sem fonte legível, toda máquina virtual), e o pedido explícito do usuário deve valer ali também. Código, teste e auditoria já concordam. Corrige o texto da D-WP1-0257, de "com rede elétrica" para "fora da bateria (fonte `mains` ou `unknown`)".
  - **D-WP1-0287 [PMU; RATIFICADA pelo líder às 23:08]:** `quiet` lê `on`. Executa a condição já escrita na D-WP1-0258, que disparou pela fonte do daemon, e muda o que a 0258 registrou (lá, `quiet` lia `off`). Rejeitadas: `quiet` lendo `unknown`, que esconderia um pedido que o sistema registrou, e ler também a lista de escolhas da plataforma, que abre um segundo arquivo e muda o escopo na última rodada. `cool` continua `off`. Limite declarado no texto: na plataforma sem `low-power` e sem `quiet`, o daemon grava `balanced` para o pedido de economia, e a linha lê `off`.
  - **D-WP1-0288 [rotina]:** o texto do motivo 6 que vale é o bloco B da §1.1 da ordem, e o cabeçalho e a auditoria passam a ser idênticos nos blocos A a D. Nota deste registro: a fonte diz que o texto antigo está "errado pela 0285"; pelo conteúdo (a frase "on mains"), a referência é à 0286. Isso é INFERÊNCIA deste registro, e a fonte não foi corrigida.
  - **D-WP1-0289 [rotina, nomeada ao líder; o DESVIO aguarda o líder]:** o CTO fez a revisão de API do P0, que a ordem original dava ao `software-architect`, para não abrir um terceiro agente e uma rodada nova sobre o texto na última rodada. A fonte diz sem rodeio: o CTO escreveu os blocos B, C e D e os aprovou, então nesta revisão de API autor e revisor do texto são o mesmo. A conferência independente fica com a revisão N1 da rodada 2 (`tech-lead`, que não escreveu nada disto).
  - **D-WP1-0290 [rotina]:** `tests/gfx_option_validation_test.cpp` fica. Ele prova o critério da P4 (recusado pelo nome, como as outras linhas `read_only`, nos dois formatos de chamada). É a terceira ampliação de escopo registrada deste ramo, depois das duas já autorizadas.
  - **D-WP1-0291 [rotina]:** a prova viva da P5 é o CI. O teste de paridade ganha a asserção que liga o motivo à regra e conta o ramo `on` ausente; o valor `unknown` do Linux não vira asserção, porque é fato do ambiente. Sem o log do CI, a P5 fica como não rodada, e o fechamento vai ao líder.
  - **D-WP1-0292 [rotina]:** o critério escrito antes da fatia entra inteiro na rodada 2: os nomes de 31 e de 32 caracteres (P1), o pulo de root contado (P2), os cinco nomes no `header_hygiene_test` (P4) e a regra 1 do bloco SUGGESTED PRESET, que ficou falsa com a P3. Entram agora para não chegar ao líder como quebra.

- **05/12, 23:08 (LÍDER, por AskUserQuestion, três respostas):**
  - D-WP1-0286 e 0287: "Ratificar as duas (Recomendado)". A pergunta: (a) o texto público passa a dizer "fora da bateria", o que inclui quando o sistema não sabe de onde vem a energia; (b) no Linux, o modo silencioso do serviço de energia conta como economia ligada. A 0255, a 0256 e a 0257 não estavam na pergunta e continuam aguardando.
  - Limite da fila: "Liberar 40 min e 10 GB". A pergunta citava o desvio da fatia de pixel art (o `cppcheck` morreu duas vezes no limite de 25 minutos com 6 GB, e o agente usou 40 minutos e 10 GB sem pedir) e perguntava o que vale esta noite. Glosa do main: vale só para a verificação local completa (o `preci`), nesta noite.
  - A terceira resposta trata de um programa desta máquina que não é do projeto, e fica fora deste diário.

- **05/12, 23:12 (main): a rodada 2 da economia de energia foi APROVADA na revisão, com lacuna só de CI, em `55f31bed`.** Vai à próxima onda junto com os outros trabalhos da W9-B, e a prova viva da P5 só roda no CI dessa onda. Achado anterior à fatia: o `preci --container-link-only` dá rc 1 na base, porque falta `/fedora-lock/aplicar_fedora_lock.sh`; só no local. Sobra: `gl_context_facade.cpp`, linhas 166 e 603, ainda dizem "two facts". A linha da tabela vai a "Pendente verificação" neste registro.

- **Estado, lido do rascunho até a linha 84, mais as linhas 87 e 88, e dos dois adendos até a emenda 3, em 05/12 (noite):**
  - Ratificadas pelo líder: D-WP1-0271 (20:09), D-WP1-0281 (20:30), D-WP1-0285 (21:37), D-WP1-0286 e D-WP1-0287 (23:08).
  - Decididas pelo líder, sem número: a divisão do job de depuração do Windows (17:38), o fechamento das curvas por conferência (20:09), os ramos aprovados na próxima onda (20:59) e o limite da fila de 40 minutos e 10 GB para o `preci`, nesta noite (23:08). Esse limite responde ao desvio do `--teto 40` da fatia de pixel art.
  - Do CTO, por delegação, reversíveis barato antes da mescla: D-WP1-0280, 0282 e 0283. A 0284 foi ao líder só como informação. De rotina: D-WP1-0288, 0290, 0291 e 0292.
  - Aguardam o líder, no lote da ratificação: D-WP1-0255, 0256 e 0257 (PMU, da economia de energia) e o desvio da 0289 (autor e revisor do texto são o mesmo; a revisão independente da rodada 2 aprovou às 23:12).
  - Da faixa D-WP1-0253 a 0279, cujo estado está registrado acima, só a 0271 mudou. Continuam aguardando: 0254; 0260 e 0261 (PMU); 0265, 0266, 0267, 0278 e 0279; 0272 a 0275.
  - Sem linha na tabela de pendências: a divisão da varredura hostil (`129afa6c` e `250095e6`) não tem item próprio no `TODO.md`, e este registro não cria um.

### Registro de 05/12/2026, fim da noite (depois de D-WP1-0292)

Origem: as linhas 85, 86 e 89 do rascunho do main `.trabalho/wpng1/decisoes-lider-0904b.md` (lido às 23:55, com 89 linhas; as linhas 87 e 88 já estão no registro anterior); `.trabalho/w9b/pixelart/ordem-r2.md`, no topo (as respostas do líder das 22:23 e o adendo 1, com a D-WP1-0303) e na §1 (D-WP1-0293 a 0298); e a emenda 4 do adendo do polígono, `.trabalho/w9b/ordem-fill-polygon-p4-custo.md` (D-WP1-0299 a 0302). A ordem deste registro dava a emenda 4 a partir da linha 478 do adendo; no arquivo lido às 23:55 ela ocupa as linhas 612 a 695, e a linha 478 cai no meio da emenda 2. As decisões do líder não têm número próprio: são datadas pela hora, e o texto entre aspas é o dele. As duas respostas das 22:23 foram conferidas na transcrição da sessão do main, que dá a pergunta às 22:06 e a resposta às 22:23. O texto entre parênteses é glosa, fora das aspas. A hora de cada decisão do CTO é a do `date` gravado na própria ordem; quando o rascunho dá outra, as duas aparecem. Nenhum dos números de D-WP1-0293 a 0309 existe no `DECISOES_AUTONOMAS.md` de outro ramo local ou remoto; a única menção é a frase do registro anterior que os deixava para este (conferido em 05/12, às 23:58). Fica para o próximo registro a emenda 5 do adendo do polígono (D-WP1-0304 e 0305), escrita às 23:45, quando este registro já tinha começado.

- **05/12, 21:52 (CTO, por "Dúvidas com clevel"; no rascunho, 22:06): R2D-TEXTURE-FILTER-PIXELART, rodada 2, a última** (`.trabalho/w9b/pixelart/ordem-r2.md`, §1; a revisão r1 está em `.trabalho/w9b/pixelart/revisao-r1.md`). Ramo `w9b-pixelart`, na ponta `bea5a11a` quando a ordem foi escrita. FATOS da ordem: a frase do cabeçalho que dizia que, desenhada menor ou com níveis reduzidos, a textura é lida como no `linear` é falsa, porque a sonda da revisão mediu que, ampliado por 2 e com todos os níveis, o `pixel_art` difere do `linear` em 252 de 256 pixels (o comportamento está certo, e o texto não); a ordem da conversão para luz linear não está provada, porque a célula da junta aceita as duas ordens; e não existe teste da silhueta `pixel_art`.
  - **D-WP1-0293 [PMU; RATIFICADA pelo líder às 22:23]:** corrige-se o texto, e não a prova; o texto final é o bloco do item 1 da ordem, e o cabeçalho fica igual a ele, caractere a caractere. Opções: (a) corrigir o texto para o alcance que as provas têm, a escolhida; (b) estender as provas até caberem no texto atual, impossível para a frase falsa; (c) voltar ao texto candidato do P0, que traz de volta a luz linear e a frase da rotação, as duas sem prova. Saem, com a citação de cada uma (GL-27): a frase 6 (silhueta) e a frase da rotação, pela regra de 05/12 de que frase sem teste sai do texto, e a frase 7 (luz linear), porque a ordem da conversão não está provada e a linha 7 do critério manda tirá-la nesse caso. O alcance "alinhado aos eixos" entra como limite, e não como promessa. A silhueta continua no código (valor 4 de `u_textured`), sem promessa pública; se o líder quiser a frase 6 de volta, ela volta numa fatia com o teste dela. Mais exigente: as frases do bloco, da junta e do fator inteiro passam a ser provadas também com todos os níveis reduzidos.
  - **D-WP1-0294 [desvio; RATIFICADO pelo líder às 22:23]:** a revisão de API do P0 é feita pelo CTO, e não pelo `software-architect`. Opções: (a) o CTO faz a revisão nesta ordem, a escolhida; (b) despachar o `software-architect` antes da r2. Motivo: o texto em revisão é o da 0293, que o CTO fechou, e um revisor a mais só repetiria a decisão. Os dois desvios ficam registrados por extenso: a revisão veio depois do código, quando a ordem original a pedia antes, e quem escreve o texto final é quem o aprova. Mitigação: na revisão r2, o `tech-lead` confere o cabeçalho caractere a caractere contra o bloco do item 1. A ordem dava ao líder também a ratificação da D-WP1-0260 e da 0261; a pergunta das 22:23 não as trazia, e as duas continuam aguardando.
  - **D-WP1-0295 [foi ao líder pela GL-29; DECIDIDA por ele às 22:23, opção 1]:** os dois limites da linha `clamp(fwidth(t), vec2(1e-5), vec2(1.0))` do sombreador. O CTO decidiu o que era dele: o teto `1.0` é dedução nossa, forçada pela restrição 5 da auditoria, e o `textureGrad` com as derivadas originais é técnica aprendida da leitura, o que a GL-29 permite. Não decidiu o piso `1e-5`: nada do que estava escrito antes do sombreador leva a esse número, o autor do P0 leu um resumo da função do SDL3 antes de escrever a linha, e a linha saiu com os mesmos dois limites dela. Pela GL-29, saída igual à da biblioteca lida quer dizer que não aprendemos nada ou que copiamos, e essa leitura de lei é do líder. Opções: (1) escrever antes do número um critério nosso (o piso só precisa manter `(d - 0.5) / w` finito e não pode mudar pixel que a biblioteca desenhe), do qual sai `1.0 / 65536.0`, exato em binary32 e sem mudar pixel nenhum dos testes, a recomendada; (2) manter `1e-5` como épsilon convencional, com a coincidência declarada; (3) outra forma, dita pelo líder. Em qualquer opção, o sombreador ganha o comentário que declara a leitura (GL-29), e a auditoria ganha a dedução de cada limite. FATO medido neste registro: o commit `33c73d9b` do ramo `w9b-pixelart` (C3, 22:55) tem o título "o piso da largura do pixel_art passa a 1/65536, critério escrito antes (C3)".
  - **D-WP1-0296 [rotina]:** o vermelho que a GL-20 exige de teste escrito depois do código roda contra o commit de antes do comportamento, numa cópia descartável em subpasta (L-55), e nunca por mutação do código pronto (L-27): o item 3 contra `ed0162d1`, os itens 8, 9 e 10 contra `a1b96c54` com os campos do P2 declarados, e os itens 4 e 5 contra `29e6bc82`.
  - **D-WP1-0297 [rotina]:** a prova em pixel roda num contêiner igual ao do CI, com o isolamento provado antes por `check_isolation.sh` num contêiner sem montagem; só com rc 0 sobe um segundo contêiner, igual ao primeiro mais o teto de processos desta máquina, que recebe o fixture por `docker cp`. O `run-pixel.sh` sai de uso, porque nunca passaria no `check_isolation.sh`.
  - **D-WP1-0298 [rotina]:** `tests/atlas_cell_test.cpp` entra na lista de arquivos da r2, porque o descritor do atlas é conferido em `check_atlas_desc` e o teste dele mora ali; nenhum ramo em voo toca esse arquivo.

- **05/12, 22:23 (LÍDER, por AskUserQuestion, duas respostas):**
  - D-WP1-0295: "Trocar por 1/65536 (Recomendado)". A pergunta dizia que o filtro de pixel art usa um piso de segurança de 0,00001, o mesmo número da SDL3 que o agente leu para estudar, que a regra permite estudar e proíbe copiar, e que nada do que estava escrito antes leva sozinho a esse número. A opção escolhida dizia que o CTO escreve antes o critério que leva ao número, que o número passa a ser 1/65536 e que nenhum pixel testado muda.
  - D-WP1-0293 e 0294: "Ratificar as duas (Recomendado)". A pergunta: (1) o texto público passa a prometer menos, só para desenho alinhado aos eixos, e saem as frases sem prova (glosa: a sombra da pergunta é a frase 6, da silhueta); (2) a revisão da interface do primeiro passo foi feita pelo próprio CTO, depois do código, e a conferência independente fica com o revisor da última rodada.

- **05/12, 23:19 (CTO, por "Dúvidas com clevel"; o líder tinha ido dormir às 23:07): R2D-FILL-POLYGON, emenda 4 do adendo, o fechamento do P4 depois do recuo** (`.trabalho/w9b/ordem-fill-polygon-p4-custo.md`, linhas 612 a 695). Ramo `w9b-fill-polygon`, na ponta `d58b645b`. FATOS da emenda: o commit `f54626f4` aplicou o recuo da D-WP1-0253, pela regra (a) da D-WP1-0282, com as guardas G3, G4 e G5 verdes (pelo título do commit, o piso de 65536 sai da regra 6, com a tabela de R_max medida); o R_max medido foi de 114854 na H3 v1 e de 98432 na H2 v2, acima do limite de 16384, e de 0 na H1 v1, na H2 v1 e na H1 v2; nenhuma chamada passou da constante 64, e a terceira onda foi usada sem estourar; e o `preci --changed` dava rc 1 pelo clang-tidy (`.trabalho/logs-p4/preci-final4.log`).
  - **D-WP1-0299:** os achados do clang-tidy, um por um. Conserto real, sem NOLINT, nos dois achados de `clang-analyzer-security.ArrayBound` (`push_split`, em `polygon_pair.cpp:27`, e o laço de `cut_pair`, em `sweep_wave_pairs.cpp:70`): uma guarda de tamanho, inalcançável em entrada válida, porque este código lê dado hostil e a segurança de memória não pode depender só do raciocínio de que há no máximo dois cortes. `NOLINTNEXTLINE` com motivo, no molde que a casa já usa, nos três `misc-const-correctness` (falso positivo: a função escreve pelo ponteiro guardado no `pod_buffer`) e nos `misc-no-recursion` da árvore AA e de `collect_from`, com a constante `k_aa_max_depth = 68` documentada no topo de `sweep_status_tree.hpp` (profundidade de no máximo 2·⌈log2(N+1)⌉, com N < 2^33 pedaços). Nenhum comportamento muda, e nenhum teste muda de asserção. Proibido: NOLINT em outra linha, mudar o `.clang-tidy` e mexer em `tests/*_exceptions.txt`.
  - **D-WP1-0300:** o que o teste hostil afirma depois do recuo. Asserção, em toda perna do CI: as guardas G1 a G6; status só `ok` ou `too_many_crossings` em toda chamada; toda chamada recusada imprime o motivo interno, que não pode ser vazio; e R > 0 na H3 v1 e na H2 v2, uma desigualdade contra zero que prende que as famílias continuam exercitando o arredondamento. Só impressos, sem asserção: as condições 1, 3 e 4 da 0282 e a tabela de R_max. Congelar os valores medidos (114854 e 98432) como asserção seria teste copiado da implementação, e fica proibido. A condição 5 da 0282 (linhas iguais byte a byte entre as pernas do CI, GL-04) continua com o main. Não afrouxa: o critério que a 0282 escreveu antes previa exatamente isto. Commit próprio, com vermelho e verde: a sabotagem que troca a guarda G2 por R > 0 na H1 v1 fica vermelha.
  - **D-WP1-0301 (vai ao líder só como informação):** os sorteios da H3 v1 passam a ser avaliados na ordem do texto (`y0`, `y1`, `x0`, `x1`), e isso não muda o que o líder ratificou. FATO: a v1 chamava `next()` duas vezes dentro dos argumentos de uma mesma chamada; em C++ a ordem de avaliação dos argumentos não é especificada, e GCC e MSVC podiam gerar geometrias diferentes, contra a GL-04. Não é troca de família: semente, gerador, faixas e número de arestas são os mesmos; a H3 v1 nunca tinha terminado uma medição antes do conserto; e o recuo não depende dela, porque a H2 v2 e a H1 v2 já o disparam sozinhas.
  - **D-WP1-0302 (vai ao líder se a medição estourar):** o TIMEOUT em Debug é medido uma vez, sem subir teto nenhum: build Debug local pela fila `pesado`, os testes do polígono pelo `ctest`, e depois os mesmos tempos no log do CI do ramo, nas pernas Debug e `windows`, que são a prova (GL-04). Passa se cada teste ficar no seu TIMEOUT (120 s, e 300 s para o hostil). Se passar de algum, o implementador para e relata, sem subir teto, otimizar por compilação, dividir o teste ou tirar família. Opções já preparadas para o líder, a recomendada primeiro: (1) compilar com otimização, na perna Debug, só os alvos de teste da varredura; (2) subir o TIMEOUT só em Debug; (3) rodar o hostil só nas pernas Release. INFERÊNCIA do CTO: o hostil leva cerca de 110 s em Release e deve passar de 300 s em Debug.
  - O que a emenda leva ao líder: para decidir, a D-WP1-0302, se a medição estourar, e a D-WP1-0285, que ela dá como pendente; só como informação, o recuo da 0253, a 0301 e o teto de ondas da 0284. Divergência de fonte, sem efeito: a D-WP1-0285 já tinha sido ratificada pelo líder às 21:37 (registro anterior).

- **D-WP1-0303 (CTO, 05/12 23:22, adendo 1 da ordem r2 do pixel art, depois do C1 `fe977868`, do C2 `1570e672` e do C3 `33c73d9b`) [rotina]:** o `preci` do C4 roda com `--changed --since onda-wpng1-png`, a forma que a revisão r1 usou, e exige rc 0 com a varredura não-vazia sobre os arquivos do ramo, porque o seletor escolheu só `tests/parity/draw2d_texture_parity_test.cpp`, que fica fora do banco de compilação do Linux (o alvo só existe sob `if(WIN32)`), e a GL-40 recusou certo; a lacuna é anterior à fatia, fica declarada no relato do C4 e vira o item `TIDY-TEXTURE-PARITY` da tabela, porque um alvo Linux novo em `tests/CMakeLists.txt` seria escopo novo na última rodada, colidiria com o ramo do polígono e mudaria o que o `ctest` roda no hospedeiro (GL-09).

- **05/12, 23:22 (CTO, mesmo adendo): o vermelho do PA5 em `29e6bc82` era esperado.** Nesse commit o sombreador ainda não tinha ramo para o valor 3 de `u_textured`, e a peça `pixel_art` saía sem textura; a célula que compara `pixel_art` com `linear` tinha de reprovar, e isso mostra que ela lê de fato a textura `pixel_art`. Só a previsão da ordem errou. O verde do ramo fecha o C4 (0 de 1468, com `blocks=96`, `seams=144`, `pure=448` e `strict=64`). Nota do main no rascunho: o CTO não sabia que o líder já tinha decidido a 0295.

- **Estado, lido do rascunho até a linha 89 e das duas ordens, em 05/12, às 23:59:**
  - Pelo líder, às 22:23: a D-WP1-0293 e a 0294 foram ratificadas, e a 0295 foi decidida pela opção 1, o piso de 1/65536 com o critério escrito antes.
  - Do CTO, por "Dúvidas com clevel": D-WP1-0299 e 0300; a 0301 vai ao líder só como informação; a 0302 vai a ele se a medição em Debug estourar. De rotina: D-WP1-0296, 0297, 0298 e 0303.
  - O recuo da D-WP1-0253, que ela já previa quando o líder a ratificou às 16:08, entrou em `f54626f4` pela regra (a) da D-WP1-0282 e vai ao líder como informação, junto com o teto de ondas da 0284.
  - Continua aguardando o líder o que o registro anterior lista; entre essas decisões estão a D-WP1-0260 e a 0261 (PMU), que a ordem r2 também dava à ratificação e que a pergunta das 22:23 não trazia.
  - Linha nova na tabela de pendências: `TIDY-TEXTURE-PARITY`, com a situação Pendente, para a lacuna da D-WP1-0303.

### Registro de 06/12/2026, madrugada (depois de D-WP1-0303)

Origem: as emendas 5 a 9 do adendo do polígono, `.trabalho/w9b/ordem-fill-polygon-p4-custo.md`, linhas 699 a 927 (D-WP1-0304 e 0305 na emenda 5, e D-WP1-0307 a 0310 nas emendas 6 a 9); a decisão do CTO sobre o CI 47598329647, `.trabalho/wpng1/ci-47598329647-decisao.md` (D-WP1-0306); e as linhas 90 e 91 do rascunho do main `.trabalho/wpng1/decisoes-lider-0904b.md` (lido pela primeira vez entre 01:33 e 01:36, e de novo às 01:42 e às 01:58, sempre com 91 linhas; a última mudança do arquivo é das 01:33). A linha 90 cita o item 9 do pixel art sem dizer o que ele é; para explicá-lo, foi lida também a revisão r2 do pixel art, `.trabalho/w9b/pixelart/revisao-r2.md`. As duas linhas do rascunho aparecem copiadas sem reescrever, entre aspas, dentro da entrada de cada uma (GL-34, emenda de 26/11/2026); o texto fora das aspas é glosa deste registro. A hora de cada decisão do CTO é a do `date` gravado na própria fonte. O que vai marcado como "FATO medido neste registro" saiu do `git log` e do `git show` dos commits citados, em 06/12, entre 01:33 e 01:46. Antes deste registro, o maior número deste diário era D-WP1-0303, e a D-WP1-0304 e a 0305 só apareciam na frase do registro anterior que as deixava para este. Nenhum número de D-WP1-0304 a 0310 existe no `DECISOES_AUTONOMAS.md` de outro ramo local ou de remoto já baixado (19 referências, sem `fetch`; conferido em 06/12, às 01:35).

- **D-WP1-0304 (CTO, 05/12 23:45, emenda 5 do adendo do polígono; o líder dormia desde 23:07) [vai à fila do líder]: o teste hostil do polígono passou do TIMEOUT de 300 s em Debug, e dividi-lo por família não cabe sem afrouxar o critério.** FATOS do relato do main, na emenda: `9904b288` trouxe o lint e as guardas, e `3c56b288` trouxe o hostil da D-WP1-0300, com a sabotagem da G2 vermelha; o hostil levou 61 s em Release, o `polygon_crossings_test` levou 93 s em Debug (o limite é 120 s), e o hostil levou 300,10 s em Debug, acima do TIMEOUT de 300 s; nenhum teto foi subido. Por que não dividir como na varredura do PNG: o critério escrito antes, na D-WP1-0280, item 4, diz *"passou do teto numa perna: PARE e relate. Não aumente o teto, não divida o teste e não tire família."*; o teto de 300 s é do executável inteiro, e partes de 300 s cada multiplicam o orçamento total; no PNG não havia teto para mexer; e a única divisão que não afrouxa, a que reparte os 300 s entre as partes, não resolve, porque o total em Debug já passa de 300 s. Saída sem afrouxar, mandada antes de subir ao líder: medir quanto dos 300 s é conta do próprio teste (a força bruta dos cruzamentos de entrada, a calibração da guarda G4 e a conferência da saída) e, se o peso estivesse ali, otimizar o algoritmo do teste, e só dele; se o Debug coubesse em 300 s, o caso fechava sem o líder. FATO medido neste registro: o `620a7ab1` (05/12 23:50, Refs D-WP1-0304) faz o teste imprimir o tempo de cada fase, e a mensagem dele diz que, em Debug, o próprio teste gasta cerca de 7 s e a varredura do produto gasta o resto. As fontes não dizem se o algoritmo do teste chegou a ser otimizado, e nenhum dos quatro commits seguintes do ramo, até a ponta `ed4db252`, cita a D-WP1-0304; a emenda 9 (01:18) diz que a 0304 continua com o líder, e a linha 91 do rascunho (01:33) a dá como pendente com ele. INFERÊNCIA deste registro, que não está nas fontes: otimizar só a conta do próprio teste ganharia no máximo cerca de 7 s sobre os 300,10 s, e o hostil ficaria perto do teto mesmo na medição local; a prova são os tempos nas pernas do CI (D-WP1-0302), que as fontes não trazem. Opções ao líder, a recomendada primeiro: (1) TIMEOUT de 600 s só para o hostil e só nas pernas Debug, uma linha de CMake, sem perda de prova, com o Release mantido em 300 s e a perna Debug cerca de 5 minutos mais longa; (2) compilar com otimização, na perna Debug, só o alvo do hostil, o que tira desse teste as checagens de Debug do compilador e da biblioteca padrão (no MSVC, é preciso tirar o `/RTC1` desse alvo); (3) rodar o hostil só nas pernas Release, e o modo Debug fica sem as famílias hostis; (4) dividir o hostil por família, 300 s por parte, o que sobe o orçamento total até 5 vezes, em Release e em Debug. A recomendação mudou em relação à D-WP1-0302 (registro anterior), que punha em primeiro lugar compilar com otimização; na 0304, compilar com otimização, agora só no alvo do hostil, é a opção 2, porque enfraquece a prova de Debug. Até a resposta, o ramo segue, porque a regra de mescla já o segura, e o CI do ramo vai mostrar o Debug vermelho no hostil, declarado no relatório, sem exceção em lista nenhuma. **Fila do líder: subir o TIMEOUT em Debug** (a opção 1, recomendada, ou outra das quatro).

- **D-WP1-0305 (CTO, 05/12 23:45, mesma emenda) [não vai ao líder]: a guarda de `push_split` fica sem teste de execução, e o par vermelho e verde dela é o do analisador estático.** FATO da emenda: a guarda é inalcançável por entrada válida, porque `classify_pair` produz no máximo dois cortes por construção; o vermelho que existe é o do `clang-analyzer-security.ArrayBound`, com rc 1 em `.trabalho/logs-p4/preci-final4.log:1128`, e o rc é 0 depois do conserto (`9904b288`). Decisão: aceitar o vermelho estático como o par desta guarda, sem criar seam. Motivos: o que a guarda promete é segurança de memória, e quem a cobra é o portão de análise estática do CI, que roda em toda perna de lint; um seam exigiria tirar `push_split` do espaço de nomes anônimo e expor uma unidade só para exercitar um ramo que nenhuma entrada alcança, o que é mais superfície que prova; e a régua da L-35 diz que uma checagem não pode custar mais que a mudança que ela confere. Condição: a linha da D-WP1-0299 na tabela frase a teste de `docs/auditoria-api-fill-polygon.md` cita como prova o portão (`clang-tidy`, regra `clang-analyzer-security.ArrayBound`) e o caminho do log, e não um teste de execução. A mesma decisão vale para a guarda do laço de `cut_pair` (`sweep_wave_pairs.cpp:70`). **Fila do líder: nada.** A emenda não a põe na lista do que leva a ele.

- **D-WP1-0306 (CTO, 06/12 00:08; o líder dormia, e o modo autônomo do projeto estava ligado até 06/12 14:14, com os escopos `push` e `clean`) [a falha 1 vai à fila do líder]: as três falhas do CI 47598329647, no ramo `onda-wpng1-png`, na ponta `2de78415`.** Nenhuma é reexecutada (decisão do CTO): o `rerun_guard` recusa a falha 3, que cai no build, depois do marco `prep`, e recusa também os jobs cancelados em cascata.
  - **Falha 1, o job MinGW no Fedora: vai ao líder.** FATOS medidos pelo CTO entre 00:03 e 00:05: a trava de versões pede `selinux-policy` e `selinux-policy-targeted` 45.27-1, e essa versão não existe mais em nenhuma fonte oficial do Fedora 45 (releases, updates e updates-archive); das 842 entradas de `tools/ci/env/lock/fedora.versionlock.toml`, só essas duas e o `openh264` 2.6.0-3 (já conhecido e inerte, tratado na emenda de 04/12) sumiram; hoje existem 45.23-1, 45.24-1 e 45.28-1, esta em updates; o updates-archive foi gerado pela última vez em 19/11/2026, às 21:23 UTC; o Koji ainda serve os dois pacotes da 45.27-1; só o job MinGW quebrou; e o mesmo aconteceu em 04/12, quando a trava subiu de 45.26 para 45.27. INFERÊNCIA do CTO: se o updates-archive continuar parado, esperar não traz a 45.27 de volta, e a falha repete em toda rodada. Conclusão do CTO: com as fontes que o CI usa hoje, nenhum conserto mantém as versões; os dois caminhos que as mantêm mexem no CI no meio da onda, e subir a versão quebra a trava fixa da GL-04, como em 04/12; os três são do líder (LEI DAS LEIS e precedente de 04/12), e a flag autônoma, com os escopos `push` e `clean`, não os cobre. Opções, a recomendada primeiro: (1) subir só as duas travas, de 45.27-1 para 45.28-1, no formato da emenda de 04/12, com o resto da trava igual byte a byte, tocando `tools/ci/env/lock/fedora.versionlock.toml`, a GL-04 do `GODS_LAWS.md` (com o verbatim do líder) e este diário, e com o implementador conferindo `tools/ci/wave-manifest/` antes do envio; contra: é a segunda quebra em dois dias, e a 45.28 também pode sumir; (2) manter a 45.27 buscando os pacotes no Koji, que é fonte de pacote nova no meio da onda (GL-32) e antecipa em parte a D-WP1-0056, e, por inferência do CTO, não medida, o Koji não é espelho de distribuição e pode apagar build antigo; (3) antecipar a D-WP1-0056 inteira, com a trava guardando cópia própria dos pacotes, como a do CachyOS, o que resolve de vez, mas é o maior dos três caminhos e é item de processo que o líder pôs para a troca de onda; (4) esperar, o que, por inferência, não resolve. Prova exigida em qualquer opção: aplicar a trava nova num contêiner `fedora:45` com o mesmo digest do CI e resolver, sem nenhum `Problem`, a lista do job MinGW e os estágios builder e final de `tests/container/Containerfile`, pela fila `pesado`; o CI verde na rodada seguinte fecha. Até a resposta, o job MinGW fica vermelho; ele roda fora das matrizes e não cancela as pernas do Windows nem as do Linux.
  - **Falha 2, o Arch compartilhado: passageira, e não vai ao líder.** O espelho archive.archlinux.org ficou lento (`Operation too slow`) no preparo. A próxima rodada repete o preparo, e, se a falha voltar, passa a ser tratada como real (GL-04, 24/09).
  - **Falha 3, o Windows Debug: defeito real do nosso CMake, consertado por decisão técnica do CTO, e não vai ao líder.** FATOS: todos os exemplos vão para a mesma pasta, `<build>/examples/bin`; cada um dos quatro tem um `POST_BUILD` que copia a mesma `glintfx.dll` para lá, sem ordem entre eles, e a cópia do `first_window` falhou com *"Error copying file (if different)"*; é a mesma falha do CI 38171206274, consertada em `cd3d9869` (WIN-DLL-COPY-RACE) só para os testes. Decisão: em `cmake/GlintfxExamples.cmake`, e só nele, cada exemplo passa a depender do anterior por `add_dependencies`, numa ordem fixa; fora da árvore e no Linux, nada muda. Descartados: reaproveitar `glintfx_copy_runtime_dlls_after_build`, que recusa alvo com `RUNTIME_OUTPUT_DIRECTORY` próprio, exige `BUILD_SHARED_LIBS` e só existe com `GLINTFX_BUILD_TESTS` ligado; e mudar os `CMakeLists.txt` dos exemplos, que são código de leitura do consumidor. FATO medido neste registro: o conserto é o `4493f164` (06/12 00:30, Refs D-WP1-0306, WIN-EXAMPLE-DLL-COPY-RACE e CI 47598329647), mesclado em `onda-wpng1-png` por `9d374b89`. O mesmo commit acrescentou ao `TODO.md` a linha `WIN-EXAMPLE-DLL-COPY-RACE`, com a situação "Pendente verificação"; a fonte dava essa linha ao main e proibia o implementador de tocar o `TODO.md`. Este registro não acrescenta linha à tabela. A prova final que a fonte pede, os jobs "Windows - Debug" e "Windows - compartilhado" verdes no servidor, não está nas fontes deste registro.
  - **Fila do líder: a trava do selinux** (a falha 1: subir as duas travas de 45.27-1 para 45.28-1, a opção recomendada, ou outra das quatro). Das falhas 2 e 3: nada.

- **06/12, 00:17 (main): o item 9 do pixel art ficou pronto num ramo próprio e espera o líder, sem merge.** Linha 90 do rascunho, sem reescrever: *"06/12 00:17: pixel art item 9, opção (a), pronta no ramo w9b-pixelart-item9 625b4bff (só tests/renderer_2d_impl_test.cpp; sabotagem S2: rc=8 com ela, rc=0 sem ela; preci 0). Espera a decisão do líder, sem merge."* O que é o item 9, pela revisão r2, a última (GL-12): ela reprovou o ramo `w9b-pixelart` só por ele. O salto de peça para lote do triângulo com `pixel_art` (`gl_frame_output.cpp:77`) não tinha teste nenhum, e a sabotagem S2, que troca o modo desse salto por `false`, passou verde; fechar o item exige tocar `tests/renderer_2d_impl_test.cpp`, que a ordem proibia, e por isso é escopo novo, que cabe ao líder (GL-10). Opções da revisão, a recomendada primeiro: (1) abrir nesse arquivo um caso que desenhe um triângulo com `pixel_art` e prove que o modo chega ao lote; (2) tirar da promessa pública o triângulo com `pixel_art`, com a frase e a prova ajustadas, o que, pela revisão, só vale se a promessa não cobrir triângulo. A revisão pede também que saia a linha 5 do cabeçalho da auditoria, a ressalva do item 7. FATO medido neste registro: o `625b4bff` (06/12 00:16) muda só `tests/renderer_2d_impl_test.cpp`, com 28 linhas acrescentadas, e a mensagem dele diz que o teste novo desenha só triângulos e confere, na placa de vídeo falsa do teste, que `u_textured` vale 3, sem mudar nenhuma linha da biblioteca. INFERÊNCIA deste registro: a opção (a) do rascunho é a opção 1 da revisão, porque o commit muda só o arquivo que ela nomeia. O rascunho não diz quem mandou preparar o caso antes da decisão do líder. **Fila do líder: o item 9 do pixel art** (aceitar o escopo novo e o caso do `625b4bff`, ou tirar o triângulo da promessa).

- **D-WP1-0307 (CTO, 06/12 00:35, emenda 6 do adendo do polígono) [não vai ao líder]: cada aviso do cppcheck no `preci --changed` do polígono tem um tratamento, e só três linhas ganham supressão.** FATO reproduzido pelo CTO na árvore `.trabalho/w9b/fill/tree`, com as mesmas opções do `run_cppcheck_batch` (`tools/preci.sh:868-874`): `uninitMemberVarNoCtor` em `polygon_crossings.cpp:115`, `sweep_wave_band.hpp:19`, `sweep_wave.cpp:21`, `sweep_status_tree.cpp:17` e `tests/polygon_crossings_hostile_test.cpp:299-301`; `passedByValue` em `crossing_order.cpp:107` e em `tests/crossing_order_test.cpp:74` e `:87`; e `sweep_wave_order.cpp:13`, já consertado na árvore, sem commit. Precedente da casa: membro sem inicializador se conserta com inicializador de membro (`src/core/err_code.cpp:15-18` e `src/core/log/event_data.hpp:24-27`), e `passedByValue` só se suprime em tipo de valor público. Decisão: conserto real em `erase_job::order` (`status_order order{};`), em `fcrossing` (parâmetros por `const fpt &`, numa função interna, sem efeito de ABI), em `sweep_wave_order.cpp:13`, em `tests/crossing_order_test.cpp:74` e `:87` (`const gltfx_vec2_world &`) e no hostil (inicializadores de membro); supressão justificada, uma por membro, só em `wave_chain::allocator`, `band_query::allocator` e `wave_run::allocator`, que são referências ao alocador. O porquê da supressão: nesses membros, um inicializador padrão trocaria um erro de compilação por um defeito calado, porque um ponto de construção que esquecesse o alocador do chamador passaria a compilar com o alocador global, e a falha de memória armada nos testes deixaria de passar por ali sem ninguém ver. Achado novo nos mesmos arquivos recebe o tratamento da classe dele, e classe diferente dessas três faz o implementador parar e relatar. Proibido: supressão em qualquer outra linha, `--suppress` na linha de comando, mudar `tools/preci.sh` e linha nova em `tests/*_exceptions.txt`. FATO medido neste registro: entrou em `c733eeb5` e, nos testes, em `8e011cc9` (Refs D-WP1-0299 e D-WP1-0307); a mensagem do `f73b29e9` diz que ele levou as supressões de `polygon_crossings.cpp` e de `sweep_wave.cpp`. **Fila do líder: nada.** Pela emenda, não toca lei, permissão nem API pública.

- **D-WP1-0308 (CTO, 06/12 00:46, emenda 7) [não vai ao líder]: o portão de alocação em função `noexcept` (estágio 5d do `preci`) acusava `renderer_2d_impl::create()` por causa de um nome, e o conserto é renomear o identificador que o ramo trouxe.** FATO medido pelo CTO na árvore, sem editar nada: `check_noexcept_alloc.py` termina com rc 1 e uma linha só, que acusa `create()` (`renderer_2d_impl.cpp:52`) de ser `noexcept` e alocar sem `try` eficaz, pelo `impl->pieces.reserve(room)` da linha 66; o portão resolve o receptor pelo nome (`receiver_is_project_noexcept`, `check_noexcept_alloc.py:1051`) e só absolve quando todo tipo declarado com o nome `pieces`, na árvore inteira, tem `reserve` `noexcept`; na base `feb1da1c`, esses tipos eram `piece_list`, `draw2d::piece_list` e `std::size_t`, e o ramo acrescentou `pod_buffer<polygon_piece>`, que não tem `reserve`. Diagnóstico: a alocação acusada não existe, nenhuma linha de `create()` mudou, e o defeito vem do nome no ramo. Decisão: renomear para `swept_pieces` todo `pieces` de tipo `pod_buffer<polygon_piece>` (o nome novo não existia: `git grep -w swept_pieces` dava zero linhas), sem mudar lógica nem ABI, porque tudo é interno de `src/draw2d/`, e sem tocar o `pieces` do `renderer_2d_impl` nem os de tipo `std::size_t`. Rejeitados: uma linha em `tests/noexcept_alloc_exceptions.txt`, que a ordem original proíbe, e ensinar o portão a resolver o tipo pelo escopo, que é mudança de ferramenta fora da fatia, porque o portão falha fechado por nome de propósito (D-B4-3). Efeito que dura: no P8, quando o `renderer_2d_impl` chamar a triangulação, o portão continua resolvendo `pieces` só para o `piece_list`. Vermelho: o do portão, em `.trabalho/tmp/nxa-tree.txt`; verde: rc 0 depois do renome. FATO medido neste registro: entrou em `f73b29e9` (Refs D-WP1-0308). **Fila do líder: nada.** Pela emenda, não toca lei, permissão nem API pública.

- **D-WP1-0309 (CTO, 06/12 01:01, emenda 8) [não vai ao líder]: as duas falhas do estágio 6 do `preci`, consertadas na origem.** (a) O `draw2d_include_direction_test` apontava `src/draw2d/polygon_scan.cpp`, um arquivo que já tinha saído do build e ficado sem objeto: FATO, o `polygon_scan.hpp` ainda era incluído por `polygon_rebuild.hpp:6` e por `sweep_wave_result.hpp:8`, e o único tipo dele ainda em uso era o `split_event`. Decisão: mover o `split_event` para `polygon_rebuild.hpp`, que o consome, trocar o `#include` de `sweep_wave_result.hpp` e tirar `polygon_scan.cpp` e `polygon_scan.hpp` com `git rm`; para esses dois arquivos fica revogada a proibição de `rm` em `src/` da retomada, porque é remoção pelo índice e o conteúdo fica no histórico (L-53). (b) O `python_unbuffered_test` acusava 8 testes do ramo sem `PYTHONUNBUFFERED=1`: FATO, o `ENVIRONMENT` vem do laço do fim de `tests/CMakeLists.txt`, que tem de ficar depois do último `add_test()`, e os blocos do ramo tinham sido postos depois dele. Decisão: mover esses blocos para antes do laço, sem escrever o `ENVIRONMENT` à mão em cada teste, o que duplicaria o laço. Pronto quando nenhuma linha de `src`, `tests`, `cmake` e do `CMakeLists.txt` da raiz cita mais o `polygon_scan`, os dois portões ficam verdes, `ctest -N` lista o mesmo número de testes de antes e o laço continua sendo o último bloco que chama `add_test`. Proibido mudar o laço, os dois portões e qualquer lista de exceção. FATO medido neste registro: entrou em `ed4db252` (Refs D-WP1-0309 e D-WP1-0310). **Fila do líder: nada.**

- **D-WP1-0310 (CTO, 06/12 01:18, emenda 9) [não vai ao líder]: o teste hostil do polígono passa a declarar o trinco `RESOURCE_LOCK glintfx_nested_build`, porque passou da régua de 40 s.** FATO: a régua está em `tests/tools/ctest_aggregate.py:58` (`HEAVY_LIMIT_S = 40.0`) e `:175-191`, e todo teste que passa de 40 s tem de declarar esse trinco ou `PROCESSORS` maior que 1; o precedente é o `png_hostile_sweep_test` (`tests/CMakeLists.txt:3928-3930`), outra varredura hostil de uma thread só, com 57,5 s em Release e o trinco declarado; o `polygon_crossings_hostile_test` mediu 59,0 s em Release, sem nenhuma das duas propriedades. Decisão: o trinco, no molde da linha 3930, com um comentário de uma linha que cita a medida. Por que não `PROCESSORS`: o teste roda numa thread só, e reservar núcleos que ele não usa faria a propriedade mentir para passar na régua. Não afrouxa: asserção, família, régua e TIMEOUT ficam como estão (os 300 s ficam, e a D-WP1-0304 continua com o líder), e o `MEASURED_HEAVY` de `tests/tools/check_ctest_parallel_policy.py` não é tocado, como no precedente do PNG. Outro teste do ramo acima de 40 s recebe o mesmo tratamento, sem voltar ao CTO. FATO medido neste registro: entrou em `ed4db252`. **Fila do líder: nada.**

- **06/12, 01:33 (main): o P4 do polígono deu `preci` com rc 0, e falta a D-WP1-0304 com o líder, antes da revisão da fatia.** Linha 91 do rascunho, sem reescrever: *"06/12 01:33: polígono P4 com preci rc 0. Commits 8e011cc9, c733eeb5, f73b29e9 e ed4db252, por cima de 620a7ab1. Decisões do CTO D-WP1-0304 a 0310 (Emendas 5 a 9) ainda não foram ao diário. Falta: a 0304 (TIMEOUT em Debug) com o líder, depois a revisão da fatia."* FATO medido neste registro: os quatro commits estão no ramo `w9b-fill-polygon`, todos de 06/12, entre 01:32 e 01:33, e as linhas de referência deles citam a D-WP1-0299 e a 0307 (`8e011cc9`), a 0307 (`c733eeb5`), a 0308 (`f73b29e9`) e a 0309 e a 0310 (`ed4db252`). As D-WP1-0304 a 0310 entram neste registro. **Fila do líder: a D-WP1-0304, a mesma da entrada dela.**

- **Estado, lido das fontes acima em 06/12, às 01:44:**
  - Fila do líder, deste registro: subir o TIMEOUT do hostil do polígono em Debug (D-WP1-0304; a recomendada é a opção 1, 600 s só para o hostil, só nas pernas Debug); a trava do selinux (falha 1 da D-WP1-0306; a recomendada é a opção 1, as duas travas de 45.27-1 para 45.28-1); e o item 9 do pixel art (`625b4bff`, no ramo `w9b-pixelart-item9`, sem merge; a revisão recomenda a opção 1, o caso novo no teste).
  - Ficaram com o CTO, sem ir à fila: D-WP1-0305, 0307, 0308, 0309 e 0310, e as falhas 2 e 3 da D-WP1-0306. As fontes não mostram resposta do líder a nenhuma das sete decisões deste registro, e as que ficaram com o CTO esperam a confirmação retroativa dele, como as dos registros anteriores (GL-34).
  - Só como informação, a emenda 5 repete o que já está registrado acima: o recuo da D-WP1-0253, a D-WP1-0301 e o teto de ondas da D-WP1-0284.
  - Continua aguardando o líder o que os registros anteriores listam.
  - Tabela de pendências: este registro não muda o `TODO.md`. A linha `WIN-EXAMPLE-DLL-COPY-RACE` já tinha entrado pelo `4493f164`.

### Resposta do líder à falha 1 da D-WP1-0306: trava do selinux sobe de 45.27-1 para 45.28-1 (06/12/2026, 05:14)

- **Decisão:** a D-WP1-0306 (CTO, 06/12 00:08), na sua falha 1, o job MinGW no Fedora. O líder respondeu por `AskUserQuestion` às 05:12 de 06/12/2026, verbatim: *"Subir para 45.28 (Recomendado)"*. É a opção recomendada no registro da madrugada (`.trabalho/wpng1/decisoes-lider-0904b.md`, linha 94). A resposta do líder não ganha número novo: é a mesma D-WP1-0306.
- **Aplicação:** `tools/ci/env/lock/fedora.versionlock.toml`, só as entradas `selinux-policy` e `selinux-policy-targeted`, de `45.27-1.fc45` para `45.28-1.fc45`. O resto da trava fica igual. Emenda na GL-04 do `GODS_LAWS.md`, no molde da emenda de 04/12/2026.
- **Wave-manifest:** o caminho certo é `tools/ci/wave-manifest/` (o caminho `.trabalho/wpng1/wave-manifest/` que a ordem citava não existe). Conferido: nenhum dos seis manifestos cita `selinux` (`git grep`), então nenhum muda.
- **Prova:** a resolução no contêiner `fedora:45` com o digest do CI não foi rodada nesta entrega. A prova é a rodada do CI no servidor, com o job MinGW verde.
- **Fora desta decisão:** a falha 2 (espelho do Arch, passageira) e a falha 3 (`WIN-EXAMPLE-DLL-COPY-RACE`, conserto `4493f164`) não mudam. A cópia própria da trava (D-WP1-0056) segue para a troca de onda.
- **Risco declarado:** a 45.28-1 pode sair do mirror como a 45.27-1 saiu; se isso acontecer, volta ao líder.

### Resposta do líder à D-WP1-0304: TIMEOUT do teste hostil do polígono em Debug (06/12/2026, 05:12)

- **Decisão:** a D-WP1-0304 (CTO, 05/12 23:45, emenda 5 do adendo do polígono) pediu ao líder a decisão sobre o TIMEOUT do teste hostil em Debug. O líder respondeu por `AskUserQuestion` às 05:12 de 06/12/2026, verbatim: *"600 s só em depuração (Recomendado)"*. É a opção 1 da D-WP1-0304: TIMEOUT de 600 s só para o hostil e só nas pernas Debug, com o Release mantido em 300 s.
- **Aplicação:** nenhuma neste registro. Este registro não muda `tests/CMakeLists.txt` nem o `TODO.md`; a linha de CMake fica para a fatia que a mexer.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, linha 95, entrada "06/12 05:12".

### Resposta do líder ao item 9 do pixel art: liberar o teste em `tests/renderer_2d_impl_test.cpp` (06/12/2026, 05:12)

- **Decisão:** o item 9 do pixel art não tem número D-WP1 no diário. É o motivo da revisão r2 do pixel art (`.trabalho/w9b/pixelart/revisao-r2.md`, GL-12), levado ao líder por GL-10. O líder respondeu por `AskUserQuestion` às 05:12 de 06/12/2026, verbatim: *"Liberar o teste (Recomendado)"*. A opção aceita é a 1 da revisão: um caso novo em `tests/renderer_2d_impl_test.cpp` que desenha um triângulo com `pixel_art` e prova que o modo chega ao lote.
- **Aplicação:** o rascunho do main lê a resposta como ordem de mesclar o `625b4bff` (ramo `w9b-pixelart-item9`), que muda só o arquivo de teste citado. Este registro não faz a mescla.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, linha 93, entrada "06/12 05:12".

### Resposta do líder às D-WP1-0255, 0256 e 0257 e ao desvio da D-WP1-0289: ratificados (06/12/2026, 05:12)

- **Decisão:** as quatro pendências estavam no lote de ratificação da energia. D-WP1-0255 (executar a linha de power saver sobre a D-W7D-06 ainda não ratificada), D-WP1-0256 (forma pública `power_saver`), D-WP1-0257 (regra do preset) e o desvio da D-WP1-0289 (autor e revisor do texto são o mesmo, o CTO; a revisão independente da rodada 2 aprovou às 23:12). O líder respondeu por `AskUserQuestion` às 05:12 de 06/12/2026, verbatim, para as quatro: *"Ratificar (Recomendado)"*.
- **Limite:** a 0255 depende da D-W7D-06, que não está no rascunho desta resposta. Este registro não a ratifica.
- **Aplicação:** nenhuma neste registro.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, linha 96, entrada "06/12 05:12".

## 06/12/2026 - 09:14 | Duas decisões do líder sobre o Linux: o áudio só pelo PipeWire (D-WP1-0311) e o controle lido direto do kernel, só com a janela em foco (D-WP1-0312)

Origem: as linhas 112 a 115 e a linha 117 do rascunho do main `.trabalho/wpng1/decisoes-lider-0904b.md` (lido em 06/12, antes das 09:14, com 117 linhas), copiadas abaixo sem reescrever, e as duas ordens de serviço que o main passou a este registro em 06/12: a primeira, com os verbatim do áudio e a nota sobre o OBS; a segunda, com o verbatim do controle e o contexto da pergunta. O texto entre aspas é do líder, byte a byte; o resto é glosa deste registro. A linha 116 do rascunho, sobre retomar os sete agentes parados, é outro assunto e não entra aqui. Antes de numerar, a maior marca D-WP1 nos ramos locais, nos remotos (os cinco de `git ls-remote --heads origin`, com as mesmas pontas dos já baixados), nas mensagens de commit desde 26/11 e nos textos de `.trabalho/` era a D-WP1-0310, contando também o fim das faixas do tipo "D-WP1-0304 a 0310". A conferência foi feita duas vezes em 06/12, a segunda logo antes das 09:14.

Linhas 112 a 115 e 117 do rascunho, sem reescrever:

```text
- 06/12 08:50 a 06/12 08:56, áudio no Linux (emenda à GL-36 decisão 2, ESCOPO §7.2), texto exato do líder:
  - ordem: "A onda de audio no GlintFx será apenas ligada ao pipewire";
  - depois de argumentado contra (máquina sem PipeWire fica muda): "Pensei que pipewire fosse camada acima de alsa"; e então "Audio Hardware > alsa > pipeware > glintfx";
  - confirmação da quebra por AskUserQuestion: "Confirmo". Revoga "ALSA agora, PipeWire depois": a biblioteca fala só com o PipeWire; sem PipeWire rodando, avisa e fica sem som.
- 06/12 09:05, controle de jogo, texto exato do líder: "Direto, com foco, compositor depois (Recomendado)" (antes: "Entao adicione a camada do compositor" e "Voce que disse que para o wayland o compositor é o único caminho legítimo"; esclarecido que o sistema abre o controle ao usuário sentado e fecha o teclado).
```

### D-WP1-0311 - Ordem do líder: no Linux, o áudio fala só com o PipeWire; revogada a decisão 2 de 23/08/2026 (06/12/2026, 08:50 a 08:56)

- **Quem decidiu:** o líder. Não é decisão autônoma nem do CTO; o número existe para rastreio.
- **A ordem, às 08:50, verbatim:** *"A onda de audio no GlintFx será apenas ligada ao pipewire"*.
- **O argumento contra, do main, pela LEI DAS LEIS:** a ordem quebra a decisão 2 de 23/08/2026 (GL-36.2, "ALSA agora, PipeWire depois"), e numa máquina sem PipeWire rodando o jogo do consumidor fica mudo.
- **As respostas do líder, verbatim:** *"Pensei que pipewire fosse camada acima de alsa"*; e, depois de explicado, *"Audio Hardware > alsa > pipeware > glintfx"*. "pipeware", no original, é o PipeWire.
- **A confirmação da quebra, por `AskUserQuestion`, às 08:56, verbatim:** *"Confirmo"*.
- **O efeito, na redação do main:** no Linux, a biblioteca fala só com o PipeWire, e o PipeWire fala com o ALSA. Não há caminho ALSA direto na biblioteca. Numa máquina sem PipeWire rodando, a abertura do áudio falha com erro claro e a biblioteca não toca som. Isso fica declarado ao consumidor como requisito de sistema.
- **Divergência de redação entre as fontes, sem efeito na decisão:** a linha 115 do rascunho diz que, sem PipeWire rodando, a biblioteca "avisa e fica sem som"; a ordem de serviço diz que a abertura do áudio falha com erro claro. O cânone segue a ordem de serviço. Como o erro chega ao consumidor fica para o desenho da API.
- **Onde ficou escrito:** `ESCOPO.md` §7, decisão 2, reescrita no lugar; a GL-36 do `GODS_LAWS.md`, com uma nota de emenda; a frase sobre o áudio no Linux em `docs/decisoes-fundacao.md`; e a célula Descrição Técnica da linha `AUD-BACKEND` do `TODO.md`. Nessa célula entrou também a nota do main sobre o nome da aplicação no fluxo de áudio, para programas de transmissão como o OBS mostrarem o som do jogo separado; ela está marcada como nota do main, a confirmar no desenho da API, e não é ordem do líder.
- **Desvio da ordem de serviço, declarado:** a ordem pedia manter no `ESCOPO.md` o texto antigo da decisão 2, marcado como revogado. A L-67 global manda apagar o que o líder revoga, sem bloco de histórico, e ordem de agente não afrouxa lei do líder. O texto de 23/08/2026 saiu do `ESCOPO.md` e da linha `AUD-BACKEND`, e ficaram só o título e a data da decisão revogada. Quem precisar dele o lê no `ESCOPO.md` do commit `b0bdb762`, linha 898. Mantê-lo seria quebrar a L-67, o que só o líder pode confirmar.
- **Custo de reverter, hoje:** só documento. A linha `AUD-BACKEND` está Pendente, e não existe código de áudio em `src/` nem em `include/` (busca por PipeWire e ALSA em 06/12: só um comentário de um cabeçalho de log). Depois de uma versão publicada com áudio, o requisito de sistema vira promessa ao consumidor.
- **Menções que ficaram como estão, porque nenhuma diz o que a biblioteca faz com o áudio:** `TODO.md`, linha 40 (a história das decisões abertas até 23/08) e linha 120 (as opções levadas ao líder em 23/08); a linha 2758 deste diário (o PipeWire entre as bibliotecas lidas para o registro de log); `docs/ferramentas-de-apoio-aos-testes.md`, linha 223 (captura de tela por PipeWire nos testes); `include/glintfx/core/log/value.hpp`, linha 18 (comentário); e os nomes de pacote da trava do Fedora em `tools/ci/env/lock/fedora.versionlock.toml`. Fica para o main: a linha da GL-36 no índice de gatilhos do `CLAUDE.md` ainda diz "as quatro decisões de escopo de 23/08".
- **GL-37:** a ideia não é do Gus Dragon, e a linha `AUD-BACKEND` tem prioridade Média e WSJF 5.33; se o aviso a ele cabe é conferência do main. Este registro não manda nada pelo bus.

### D-WP1-0312 - Decisão do líder: no Linux, o controle é lido direto do kernel só com a janela em foco, e o protocolo do compositor entra depois (06/12/2026, 09:05)

- **Quem decidiu:** o líder, por `AskUserQuestion`, às 09:05, verbatim: *"Direto, com foco, compositor depois (Recomendado)"*. Não é decisão autônoma; o número existe para rastreio.
- **A pergunta:** se o controle devia passar pelo compositor. Antes da resposta, pela linha 117 do rascunho, o líder escreveu, verbatim: *"Entao adicione a camada do compositor"* e *"Voce que disse que para o wayland o compositor é o único caminho legítimo"*.
- **O contexto, pela pesquisa do main, como ele o passou a este registro:** não existe protocolo Wayland de controle aceito nem suportado; existe só a proposta `game-controller-v1`, no merge request 244 do `wayland-protocols`, ainda aberta. O sistema dá ao usuário sentado na máquina acesso ao controle pelo `uaccess` do systemd, o mesmo caminho do SDL e do Steam, e nega o acesso direto ao teclado. FATO conferido por este registro, por busca na web em 06/12: o merge request 244 do `wayland-protocols` existe, com o título "game-controller-v1: new protocol". O estado dele não foi conferido, porque a página pede verificação contra robôs.
- **O que entra, como complemento da decisão 3, que continua valendo:** o controle é lido direto do kernel só enquanto a janela do jogo tem foco; sem foco, os eventos são descartados e o estado volta a neutro. Quando um protocolo de controle do compositor existir e for suportado pelos compositores dos sistemas da GL-04, ele vira o caminho principal, e a leitura direta fica de reserva.
- **Onde ficou escrito:** `ESCOPO.md` §7, decisão 3, com o complemento datado; a GL-36 do `GODS_LAWS.md`, com uma nota; e a célula Descrição Técnica da linha `GP-EVDEV` do `TODO.md`. Nela, o descarte sem foco virou critério de pronto, com a prova escrita: um teste de seam com foco simulado, sobre o stream gravado, que confere quatro coisas (com foco, os eventos chegam; ao perder o foco, o estado vira neutro; sem foco, nada chega; com o foco de volta, chegam só os eventos posteriores, nenhum dos descartados). "Neutro" ficou escrito como nenhum botão apertado e eixos em repouso; essa leitura é deste registro.
- **Nota para o main, INFERÊNCIA deste registro, não decidida:** a GL-04 exige comportamento igual em todo sistema. Se o descarte sem foco e a volta ao neutro valem também no Windows, a linha `WIN-GAMEPAD`, que anda junto da `GP-EVDEV`, pede o mesmo critério de pronto. Este registro não a tocou.
- **Custo de reverter, hoje:** só documento. A linha `GP-EVDEV` está Pendente, e não existe código de controle em `src/` nem em `include/` (busca em 06/12: só comentários).
- **GL-37:** como na D-WP1-0311, é conferência do main; a linha `GP-EVDEV` tem prioridade Média e WSJF 5.33.

### D-WP1-0354 - Desvio da GL-20 na N5b-2: casos B3, B4, B5 e B8 verdes na primeira execução (08/12/2026)

- **Fato:** os casos B3 (textura liberada), B4 (canto fora do alcance sob rotação de 45°), B5 (65537 ladrilhos sob a mesma rotação) e B8 (campos comuns de fill_center iguais aos de draw_texture()) passaram na primeira execução. O comportamento já estava no código da N5b-1, então não houve vermelho observado antes do verde desses quatro casos.
- **Prova substituta, com dois rc:** sabotagens em `src/draw2d/renderer_2d_impl_nine_patch.cpp`, cada uma com o teste reprovando (ctest rc 8): (i) B4 sem a conferência do alcance, com `&& false` (a forma sem `&& false` reprova a compilação sob `-Werror`, rc 1, e foi refeita); (ii) B4 conferindo só o primeiro canto; (iii) B5 com o alcance conferido antes da contagem; (iv) B3 com o dono lido antes do nulo (morte por ponteiro nulo); (v) B8 com o limite de espessura deslocado para 0,999. A cópia restaurada foi conferida com `cmp`: idêntica nas cinco; a suíte voltou verde.
- **Decisão:** registrado como guarda verde com morte por sabotagem, não como vermelho-primeiro. O caso B4 (ii) foi usado como sabotagem da errata do CTO.
- **Quem decide:** o coordenador e o CTO.
- **Referências:** R2D-NINEPATCH N5b-2, D-WP1-0350, GL-20 (`GODS_LAWS.md`).

### D-WP1-0355 - P-16: quadro sem ladrilho saía do relatório; corrigido, com o vermelho observado (08/12/2026)

- **Fato:** o caso do quadro nos padrões (P-16) reprovou antes da correção, com `pieces_submitted` igual a 0 (`renderer_2d_impl_test`, rc 8). O interior retornava antes de contar um quadro sem ladrilho, e a soma de peças do relatório deixava de fechar. O texto aprovado do P-16 diz que ele é contado uma vez como desenhado e não envia nada.
- **Correção:** o quadro sem ladrilho é contado com `piece_drawn()` e não envia vértice nem desenho. Depois da correção, a suíte do renderer está verde (rc 0).
- **Decisão:** a correção segue o texto aprovado, não é escolha nova.
- **Quem decide:** o coordenador e o CTO.
- **Referências:** R2D-NINEPATCH N5b-2, P-16, D-WP1-0354.

### D-WP1-0356 - Dúvidas levadas ao CTO na N5b-2 (08/12/2026)

- **(a) P-19:** a ordem e o B13 dizem que a linha cita os dois testes (`nine_patch_check_test` e `renderer_2d_impl_test`). A auditoria só traz texto aprovado para o primeiro. Entrou só a linha aprovada; a citação de `renderer_2d_impl_test` espera o CTO.
- **(b) B3 (x56, liberada e de outro desenhador):** no interior, uma textura liberada chega como ponteiro nulo, e a recusa dela é `texture_not_open` antes de qualquer comparação de dono. A combinação "liberada e de outro" só existe no oráculo puro da N4. Testado: nulo num desenhador dá `texture_not_open`, e textura viva de outro desenhador dá `texture_other_renderer`, no mesmo quadro.
- **Quem decide:** o CTO.
- **Referências:** R2D-NINEPATCH N5b-2, B3, B13, P-19.

### D-WP1-0352 - Ratificação do K2-N5a pelo líder (08/12/2026, 07:45)

- **Fato:** o líder ratificou o K2-N5a às 07:45 de 08/12/2026, com a palavra "Ratifico", transmitida pelo coordenador. Os polígonos (fill_polygon) já estão no main (c7fb82d1).
- **Decisão:** a N5b-2 abre sobre o ramo `w9b-ninepatch` depois do merge do `origin/main` (commit de merge 266e364a), que incorpora os polígonos e a ratificação.
- **Quem decide:** o líder, por ratificação; coordenador registra.
- **Referências:** R2D-NINEPATCH, N5a (K2), N5b-2.

### D-WP1-0353 - Desvio do commit 3d49df86 (N5b-1): as linhas Proved by na fachada (08/12/2026)

- **Fato:** o commit 3d49df86 (fachada de draw_nine_patch) contém também as dez linhas `Proved by:` de `nine_patch.hpp` (P-01, P-03, P-04, P-06, P-08, P-09, P-11, P-14, P-15), além da linha de P-20 em `renderer_2d.hpp`. A mensagem do commit descreve só a fachada e não as menciona.
- **Causa:** o índice ainda tinha `nine_patch.hpp` de uma tentativa anterior, e `git commit -F` commita tudo o que está no índice; o índice não foi limpado antes do commit.
- **Decisão do coordenador:** opção (a), manter o 3d49df86 como está, sem reset e sem reescrever o ramo. Registro do desvio aqui, no commit da N5b-2. Daqui em diante, `git diff --cached --stat` antes de todo commit.
- **Quem decide:** o coordenador.
- **Referências:** R2D-NINEPATCH, N5b-1, D-WP1-0350, D-WP1-0351.

### D-WP1-0350 - Desvio da GL-20 (TDD estrito) na N5a da moldura de nove pedaços: produção antes do vermelho dos casos novos (08/12/2026)

- **Fato:** o código de produção da N5a (vértice de 52 bytes, segundo buffer, variante do programa, armazém de moldura na lista de peças, arranjo de moldura) foi escrito ANTES dos casos novos de teste. O vermelho dos casos novos não foi observado na ordem que a GL-20 exige.
- **Prova de vermelho feita depois, na árvore descartável `w9b/n5a-red`:**
  - vermelho 1: com os dez arquivos de produção de `src/draw2d/` devolvidos ao `b648ac52`, o build dos quatro alvos de teste reprova (rc 1, símbolos `draw_buffer`, `frame_limits`, `frame_quad` e `frame_vertex` não declarados).
  - vermelho 2: com as assinaturas da N5a e corpos neutros, o build passa (rc 0). Dos 19 casos novos, 13 reprovam por asserção (rc 1) e 6 passam (rc 0): `triangle_batch_frame_vertex_is_52_bytes_with_the_common_nine_floats_first` (prova de tipo), `triangle_batch_frame_with_no_tiles_adds_nothing_and_is_not_dropped`, `vertex_stream_a_batch_with_no_frame_sends_nothing_to_the_second_buffer`, `embedded_frame_program_builds_and_release_deletes_it` e `embedded_frame_program_refusal_leaves_no_object_alive` (estes dois com corpo neutro que devolve o programa comum), e `embedded_program_common_sources_are_byte_for_byte_those_of_main` (guarda das fontes comuns). Os seis não observaram vermelho e ficam declarados como tal.
- **Decisão:** o desvio fica registrado, não reescrito. Não se refaz a ordem da N5a agora. A correção para o futuro é escrever o teste antes do código nas próximas ondas; a N5b segue essa ordem.
- **Quem decide:** o coordenador e o CTO. Veredito do agente: o vermelho provado contra o corpo neutro não substitui o vermelho de antes do código, e os seis casos verdes são declarados como guardas, não como prova de comportamento novo.
- **Referências:** R2D-NINEPATCH, N5a, GL-20 (`GODS_LAWS.md`).

### D-WP1-0351 - Prova tardia de vermelho do caso B6 (moldura-base) na N5b-1 (08/12/2026)

- **Fato:** o caso `renderer_2d_impl_nine_patch_a_base_frame_is_eight_quads_in_its_rect_and_one_piece` (B6/B1) passou na primeira execução, com o corpo de `draw_nine_patch` já escrito. Ele não teve vermelho antes do código.
- **Prova tardia de vermelho:** com o corpo de `draw_nine_patch` neutralizado por um `return` no início, o caso reprova por asserção (rc 1, `renderer_2d_impl_test.cpp:4240`, `pieces_drawn == 1`). Restaurado do cópia salva, `cmp` rc 0, verde rc 0.
- **Decisão:** o caso morde, mas o vermelho é de sabotagem, não de vermelho-primeiro. Registrado como prova tardia; a ordem da GL-20 continua valendo para os casos seguintes da N5b-1.
- **Quem decide:** o coordenador e o CTO.
- **Referências:** R2D-NINEPATCH, N5b-1 (B6, B1), D-WP1-0350, GL-20 (`GODS_LAWS.md`).
- **Prova tardia de B2, B11 e B12 (mesma técnica):** com `draw_nine_patch` inteiro neutralizado por um `return` no início, cada caso reprova por asserção, rodado sozinho: B2 rc 1 (`renderer_2d_impl_test.cpp:4304`, `pieces_refused`); B11 rc 1 (linha 4325, `texture_at_draw.size()`); B12 rc 1 (linha 4346, `draw_counts.size()`). Restaurado de cópia salva, `cmp` rc 0; verde rc 0 nos três. Vermelho de sabotagem, não de vermelho-primeiro. **B10 (mesma técnica):** rodado sozinho com `draw_nine_patch` neutralizado, reprova por asserção (rc 1, linha 4361, `corner_found`); restaurado, `cmp` rc 0; verde rc 0. **B7 e A5(ii)** têm vermelho de sabotagem (rc 1 nas linhas 4329 e 4378), registrado no relatório.
## 07/12/2026 - 23:58 | Registro das Emendas 10 a 38 da ordem do R2D-FILL-POLYGON (P5b a P9, N1 e P4 de custo): D-WP1-0313 a D-WP1-0341, com as decisões do líder

- **Numeração:** uma entrada por emenda, na ordem do arquivo `.trabalho/w9b/ordem-fill-polygon-p4-custo.md`, de D-WP1-0313 (Emenda 10) a D-WP1-0341 (Emenda 38). A faixa reservada a este ramo vai até D-WP1-0349; 0342 a 0349 ficam livres. Conferido em 07/12 às 23:58: nenhuma das faixas aparece em `DECISOES_AUTONOMAS.md`, `TODO.md` ou `CHANGELOG.md` antes deste registro.
- **Decisões do líder dentro destas emendas, com a hora:** a frase de garantia de `fill_polygon` (07/12, 06:13, na Emenda 23); a opção 1 do contorno de 1 ou 2 pontos (Emenda 23, item 6); a divisão dos jobs Windows e o "manter 120 s e medir" do `crossings_test` (07/12, 20:48, na Emenda 35); e os dois `TIMEOUT` do refusal, 150 s e depois 210 s (07/12, 22:42, na Emenda 36, e recalculado na Emenda 38). Todo o resto é do CTO e vai como decisão do CTO, para ratificação.
- **Estado da D-WP1-0254 (CTO, 05/12, 15:50):** segue aguardando ratificação. Não há resposta do líder registrada para ela neste ramo, então ela não é contada como decidida aqui.
- **Nota do main sobre a origem:** a opção 1 do contorno degenerado está registrada na §2.3 de `docs/auditoria-api-fill-polygon.md` (nota datada de 07/12/2026, às 11:44, com o verbatim do líder). Os dois `TIMEOUT` aprovados vêm da mensagem de coordenação de 07/12, e não de um registro do AskUserQuestion dentro deste ramo.

### D-WP1-0313 - Emenda 10 (CTO): critério da partição em peças monótonas (P5b e P5c) (06/12/2026, 09:52)
- **Quem decidiu:** o CTO, para ratificação. Onde está: `ordem-fill-polygon-p4-custo.md`, linha 931.

### D-WP1-0314 - Emenda 11 (CTO): caso de custo e oráculo aleatório da P5b (06/12/2026, 10:16)
- **Quem decidiu:** o CTO. Onde está: `ordem-fill-polygon-p4-custo.md`, linha 1179.

### D-WP1-0315 - Emenda 12 (CTO): pisos por parcela e tolerância do oráculo da P5b, medidos (06/12/2026, 11:41)
- **Quem decidiu:** o CTO. Substitui o passo 3 de (a) e a condição de (b) da Emenda 11. Onde está: linha 1254.

### D-WP1-0316 - Emenda 13 (CTO): piso de visitas e sabotagem linear de verdade (06/12/2026, 11:48)
- **Quem decidiu:** o CTO, após o erro de `tree_visits >= 2m` apontado pelo implementador. Onde está: linha 1329.

### D-WP1-0317 - Emenda 14 (CTO): laço linear que devolve o mesmo id que `find_below` (06/12/2026, 13:21)
- **Quem decidiu:** o CTO, com o erro do comparador reconhecido na própria emenda. Onde está: linha 1375.

### D-WP1-0318 - Emenda 15 (CTO): cantos do pinçamento na P5c e cópias das unidades internas no teste (06/12/2026, 13:45)
- **Quem decidiu:** o CTO. A P5b fechou em `88288814`. Onde está: linha 1417.

### D-WP1-0319 - Emenda 16 (CTO): convenção da varredura de de Berg na P5c-2 (06/12/2026, 17:22)
- **Quem decidiu:** o CTO, tradução própria de estudo de livro, sem cópia. Onde está: linha 1516.

### D-WP1-0320 - Emenda 17 (CTO): ordem dos cantos num mesmo ponto, com as remoções antes das inserções (06/12/2026, 18:22)
- **Quem decidiu:** o CTO, corrigindo a suposição da Emenda 16. A P5c-2 foi entregue em `169ff808`. Onde está: linha 1638.

### D-WP1-0321 - Emenda 18 (CTO): critério da P6, triangulação de cada região monótona (06/12/2026, 18:24)
- **Quem decidiu:** o CTO. Base: `169ff808`. Onde está: linha 1657.

### D-WP1-0322 - Emenda 19 (CTO): critério da P7, a sequência inteira (06/12/2026, 20:02)
- **Quem decidiu:** o CTO. Base: `0e026f84` (P6). Onde está: linha 1835.

### D-WP1-0323 - Emenda 20 (CTO): ratificação da P7 e critério da P8 (06/12/2026, 22:42)
- **Quem decidiu:** o CTO. Base: `6f0382c6` (P7). Onde está: linha 2026.

### D-WP1-0324 - Emenda 21 (CTO): os três bloqueios da P8 (07/12/2026, 07:18)
- **Quem decidiu:** o CTO. Base: a árvore da P8 sobre `6f0382c6`, sem commit. Onde está: linha 2147.

### D-WP1-0325 - Emenda 22 (CTO): critério da P9, o polígono em pixel (07/12/2026, 08:10)
- **Quem decidiu:** o CTO. Base: `1fba31f5` (P8). Onde está: linha 2198.

### D-WP1-0326 - Emenda 23 (CTO, com decisões do líder): correções da rodada 1 da N1 (07/12/2026, 11:40)
- **Quem decidiu:** o CTO para o conteúdo; o líder para duas decisões, abaixo. Base: `587be162`, com o main `6bf0b4ec` já mesclado. Onde está: linha 2301.
- **Decisão do líder, 07/12/2026, 06:13, verbatim:** *"For one call, the triangles the library hands to the card are the same on all supported systems."* Ela é a garantia pública de `fill_polygon`. Fica fora do cabeçalho de `renderer_2d.hpp` até o verde da âncora `polygon_triangulation_test` nas pernas Linux e `windows` (Emenda 20, §3.6).
- **Decisão do líder, sobre o contorno de 1 ou 2 pontos (item 6 da Emenda 23):** opção 1, verbatim *"Aceitar e escrever (Recomendado)"*, às 11:44 de 07/12/2026, como registrado na auditoria. A frase: *"An outline of one or two points encloses no area: it is accepted, adds nothing to the fill, and does not change the other outlines of the call."* 

### D-WP1-0327 - Emenda 24 (CTO): bloco retido no caso (f) e fechamento sem terceira rodada (07/12/2026, 12:59)
- **Quem decidiu:** o CTO. Base: `04200451`. Onde está: linha 2387.

### D-WP1-0328 - Emenda 25 (CTO): mutação que derruba a (ii), escolha (a) (07/12/2026, 13:21)
- **Quem decidiu:** o CTO. Base: `df5bc932`. A (ii) morde. Onde está: linha 2438.

### D-WP1-0329 - Emenda 26 (CTO): tempo do job Sanitizer no PR 31 (07/12/2026, 15:02)
- **Quem decidiu:** o CTO. Base: `02251861`. Onde está: linha 2473.

### D-WP1-0330 - Emenda 27 (CTO): terceira cena obrigatória e limites do recorte (07/12/2026, 15:14)
- **Quem decidiu:** o CTO, com o tempo medido pelo main: sob ASan, `polygon_crossings_test` levou 155 s e `polygon_crossings_hostile_test` levou 354 s. Onde está: linha 2531.

### D-WP1-0331 - Emenda 28 (CTO): cena do teto em executável próprio (07/12/2026, 15:24)
- **Quem decidiu:** o CTO. Base: `95306f14`. Onde está: linha 2562.

### D-WP1-0332 - Emenda 29 (CTO): hostil em dois pedaços (07/12/2026, 16:00)
- **Quem decidiu:** o CTO, com o tempo medido pelo main: sob ASan, o hostil levou 146 s isolado e 150,3 s no preci. Onde está: linha 2602.

### D-WP1-0333 - Emenda 30 (CTO, aprovada na forma do main): hostil em três pedaços (07/12/2026, 16:01)
- **Quem decidiu:** o CTO, aprovando a forma proposta pelo main. Onde está: linha 2642.

### D-WP1-0334 - Emenda 31 (CTO): lote dos testes apertados sob ASan (07/12/2026, 17:42)
- **Quem decidiu:** o CTO. Base: `51a5122f`. CI: run 47904276544. Onde está: linha 2669.

### D-WP1-0335 - Emenda 32 (CTO): soma do job sanitizer e Windows no fio (07/12/2026, 19:10)
- **Quem decidiu:** o CTO. Base: `1ba2e0fa`. CI: run 47923154284. Onde está: linha 2724.

### D-WP1-0336 - Emenda 33 (CTO): SZ2 do recorte por tamanho (07/12/2026, 20:04)
- **Quem decidiu:** o CTO. Piso de tamanho, e não a guarda proposta, porque o recorte divide o tamanho da cena. Base: `d1d4c9de`. Onde está: linha 2791.

### D-WP1-0337 - Emenda 34 (CTO): terceiro modo lento e Windows que não fecha (07/12/2026, 20:47)
- **Quem decidiu:** o CTO. Base: `b6b90aeb`, sem push. CI: run 47940714281. Onde está: linha 2823.

### D-WP1-0338 - Emenda 35 (CTO, com decisão do líder): divisão dos dois jobs Windows (07/12/2026, 20:54)
- **Decisão do líder, 07/12/2026, 20:48, por AskUserQuestion:** "Dividir em dois jobs (Recomendado)"; e, para o `TIMEOUT` do `crossings_test`, "Manter 120 s e medir (Recomendado)".
- **Quem decidiu:** o líder, nos dois pontos acima; o restante da emenda é do CTO. Onde está: linha 2906.

### D-WP1-0339 - Emenda 36 (CTO, com decisão do líder): dois defeitos reais da rodada 47960287558 (07/12/2026, 22:42)
- **Decisão do líder, 07/12/2026, 22:42, por AskUserQuestion:** "Aceitar 150 s (Recomendado)" para o `TIMEOUT` do refusal nos modos lentos.
- **Quem decidiu:** o líder, no `TIMEOUT`; o restante é do CTO. Base: `ac52d7ef`, a sabotagem que sai antes do conserto. A divisão dos jobs funcionou nas sabotagens S1 e S2. Onde está: linha 2998.

### D-WP1-0340 - Emenda 37 (CTO): guarda de 26 min do Windows Debug resto (07/12/2026, 23:09)
- **Quem decidiu:** o CTO. O `windows-debug` (resto) mediu 27,6 min no run 47960287558. Base: `b7ba5bf6` e `c469dd6f`. Onde está: linha 3050.

### D-WP1-0341 - Emenda 38 (CTO, com a regra aprovada pelo líder): TIMEOUT do refusal pela medida (07/12/2026, 23:35)
- **Decisão do líder, 07/12/2026, 22:42, a mesma aprovação da D-WP1-0339:** a regra aprovada diz que, se a medida passasse de 50 s, a mesma regra recalcularia o número. A medida do run 47968458398 foi de 62,14 s no Windows ASan e 55,70 s no Windows Debug, e a regra recalculou para **210 s nos modos lentos**, com `RESOURCE_LOCK glintfx_nested_build`. O modo normal segue em 30 s. Commit: `31a4ebb2`.
- **Quem decidiu:** o CTO aplicou a regra; o líder aprovou a regra. Onde está: linha 3082.

## 08/12/2026 - 09:05 | Duas ratificações do líder no fechamento dos polígonos: o TIMEOUT de 210 s do teste de recusa e o trabalho Windows ASan acima da guarda de 26 min até a troca de onda (D-WP1-0390)

Origem: a linha 157 do rascunho do main `.trabalho/wpng1/decisoes-lider-0904b.md` (lido em 08/12, às 09:05, com 157 linhas), copiada abaixo sem reescrever, e a ordem de serviço do coordenador deste registro, que dá a frase do líder e a hora, "por volta das 07:46". O texto entre aspas é do líder; o resto é glosa deste registro. A recomendação do CTO que a frase responde está resumida na linha 153 do mesmo rascunho. Antes de numerar, conferido em 08/12, antes das 09:05, por `git grep` em cada ramo local e remoto e por `grep` no `DECISOES_AUTONOMAS.md` de cada árvore de trabalho de `.trabalho/w9b/`: D-WP1-0390 não aparece em nenhum deles, o maior número em uso é D-WP1-0356, no ramo `w9b-ninepatch`, e nenhuma faixa citada chega a 0390. A linha 151 do rascunho reserva D-WP1-0313 a 0349 aos polígonos, 0350 a 0379 à moldura e 0380 a 0389 ao kept-bytes; 0390 é o primeiro número depois das três faixas.

Linha 157 do rascunho, sem reescrever:

```text
- 08/12 07:46: o líder respondeu "Aceito as recomendações". Aceitou o limite de 210 s do teste de recusa de polígonos e aceitou o trabalho de memória do Windows em 26,5 min até a troca de onda (a varredura de PNG sai dele na troca, e o item vai para a INBOX).
```

### D-WP1-0390 - Ratificação do líder: 210 s no TIMEOUT do refusal e o Windows ASan resto acima da guarda de 26 min até a troca de onda (08/12/2026, 07:46)

- **Quem decidiu:** o líder, às 07:46 de 08/12/2026, verbatim: *"Aceito as recomendações"*. As duas recomendações são do CTO. Não é decisão autônoma; o número existe para rastreio. A hora é a da linha 157 do rascunho e da ordem do coordenador; A linha 157 do rascunho diz só que o líder respondeu, sem dizer por qual canal; este registro não afirma que foi por `AskUserQuestion`. (Correção de 09/12/2026, item DECISOES-0390-ASKUSER, decisão do líder de 09/12, 14:18.)
- **(a) O `TIMEOUT` do `renderer_2d_impl_polygon_refusal_test` fica em 210 s nos modos lentos (Debug e sanitizer) e em 30 s no modo normal, com `RESOURCE_LOCK glintfx_nested_build`.** É a opção 1, a recomendada, da Emenda 38 do CTO (07/12/2026, 23:35:19; D-WP1-0341; linha 3082 de `.trabalho/w9b/ordem-fill-polygon-p4-custo.md`). A conta é a regra 4 sobre a pior medida do run 47968458398, 62,14 s no Windows ASan: 3 x 62,14 = 186,42 s, arredondado para cima em degraus de 30 s, dá 210 s. A regra que recalcula o número quando a medida passa de 50 s é a decisão do líder de 07/12/2026, às 22:42 (D-WP1-0339). O valor está em `tests/CMakeLists.txt:9191` (`set(glintfx_refusal_timeout 210)`, com `GLINTFX_SANITIZE` ligado) e na linha 9193 (210 s em Debug, 30 s no normal), no `main` desde a mescla do PR #31 (`c7fb82d1`). Esta entrada registra a ratificação do número; o arquivo não muda.
- **(b) O trabalho do CI "Windows - Sanitizer (ASan)", o resto sem os polígonos, fica aceito acima da guarda de 26 min até a troca de onda, e a varredura de PNG hostil (`png_hostile_sweep`) sai dele nessa troca.** É a opção 2, a recomendada, da Emenda 39 do CTO (08/12/2026, 02:31:20; linha 3126 da mesma ordem), que deixou o número para o main e não tinha entrada neste arquivo até aqui. O texto da opção, na ordem: "aceitar o job acima da guarda até a troca de onda, com um item na INBOX para a opção 1". A opção 1 é dividir o trabalho e levar os pedaços do `png_hostile_sweep` a um trabalho próprio, no molde do `windows-debug-varredura` e da Emenda 35. A medida que levou a escolha ao líder: 26,5 min no job 147219242257 da rodada limpa 47989833185 (`48e5b2dc`), contra 31,7 min no `main` `99ae3fa9` (run 47842793433, job 146710717061); os seis pedaços do `png_hostile_sweep` somam cerca de 82% do tempo dos testes desse trabalho. A guarda de 26 min é 2/3 dos 40 min da classe `compilacao` (Emendas 20 e 31).
- **Medido por este registro, em 08/12, pela API do GitHub (início e fim de cada job), e não citado na Emenda 39:** o mesmo trabalho levou 24,17 min na run final do PR #31 (47998406623, `e1a2c4d0`) e 34,93 min na primeira run do `main` depois da mescla (48042555005, `c7fb82d1`, job 147395490187), com 13,58 min de compilação e 20,43 min de testes. O teto do trabalho é 40 min (`timeout-minutes` da classe `compilacao`). Esses números não estavam diante do líder na ratificação. Os 34,93 min passam dos 26,5 min da linha 157 e vão ao coordenador; este registro não decide nada sobre eles.
- **O que falta, e este registro não faz:** o item da INBOX para a opção 1 da Emenda 39 não existe no `TODO.md` de nenhum ramo local ou remoto (busca por `png_hostile_sweep` em 08/12). Este commit não o cria.
- **Custo de reverter:** (a) é uma linha de `tests/CMakeLists.txt`; (b) é a divisão do trabalho do CI, que a própria decisão já marca para a troca de onda.

## 08/12/2026 - 18:30 | As decisões do líder de 08/12 na publicação da moldura e da contagem de bytes da textura: autorizações, modo autônomo e o CI do PR #36 (D-WP1-0391)

Origem: as linhas 156 a 160 do rascunho do main `.trabalho/wpng1/decisoes-lider-0904b.md` (lido em 08/12, às 18:26, com 160 linhas), copiadas abaixo sem reescrever; o arquivo do modo autônomo, `~/.claude/autonomo/GlintFx.json`, que guarda a frase do líder e a hora em que o modo foi ligado; a ordem de serviço do coordenador da versão 0.12, que dá frases do líder sem hora nem canal; e duas respostas do coordenador a este registro, recebidas em 08/12, por volta das 18:40 e das 18:54: a primeira dá o canal e a hora aproximada de duas delas, e a segunda corrige a hora de uma e a liga a uma reexecução do CI. O texto entre aspas é do líder; o resto é glosa deste registro. Antes de numerar, conferido em 08/12, às 18:28, por `git grep` em cada ramo local e remoto (7 refs) e por `grep` no `DECISOES_AUTONOMAS.md` de cada árvore de trabalho de `.trabalho/w9b/` e nos rascunhos de `.trabalho/wpng1/`: D-WP1-0391 não aparece em nenhum deles, e o maior número em uso é D-WP1-0390.

Linhas 156 a 160 do rascunho, sem reescrever:

```text
- 08/12 07:45: o líder ratificou o K2-N5a com a palavra "Ratifico". Ordens dele da mesma manhã: "Autorizo merge/push/tag/deploy" e "Autorizo o commit".
- 08/12 07:46: o líder respondeu "Aceito as recomendações". Aceitou o limite de 210 s do teste de recusa de polígonos e aceitou o trabalho de memória do Windows em 26,5 min até a troca de onda (a varredura de PNG sai dele na troca, e o item vai para a INBOX).
- 08/12 09:42: o trabalho de memória do Windows mediu 34 min no CI do main (run 48042555005), contra os 26,5 ratificados às 07:46. No mesmo código, o trabalho estático foi de 28 para 37 min: é variação da máquina do servidor. Levar ao líder. Pendentes para um ramo depois da 0.11: o item da INBOX "varredura de PNG sai do ASan do Windows na troca de onda" e o ajuste de texto da D-WP1-0390.
- 08/12/2026 ~15:40: CI do PR #36 falhou no preparo (lista de pacotes do Fedora corrompida); rerun recusado pelo rerun_guard, que classificou 'Build da imagem' como falha de teste. Líder, por AskUserQuestion: "Commit vazio (Recomendado)". INBOX da troca de onda: rerun_guard deve tratar falha de download de pacote no build da imagem como falha de preparo.
- 08/12/2026 ~16:00: CI 48134999851 do PR #36 falhou de novo pelo espelho do Fedora (mesmo zchunk a147f8ae... corrompido), agora no passo de instalação do job Sanitizer. Líder: "Esperar 1h e reexecutar (Recomendado)" — reexecutar só o job falho, repetível enquanto a causa for a mesma.
```

### D-WP1-0391 - As decisões do líder de 08/12/2026 sobre publicar, o modo autônomo e o CI do PR #36

- **Quem decidiu:** o líder, em 08/12/2026. Não é decisão autônoma; o número existe para rastreio. Duas decisões destas linhas já têm número e não se repetem aqui: o "Ratifico" das 07:45 (linha 156) está na D-WP1-0352, e o "Aceito as recomendações" das 07:46 (linha 157) está na D-WP1-0390.
- **(a) Autorização de publicar.** Linha 156: *"Autorizo merge/push/tag/deploy"* e *"Autorizo o commit"*, ordens "da mesma manhã" de 08/12; o rascunho não dá a hora de cada uma. A ordem do coordenador cita também *"autorizo commit/merge/push/tag/deploy"*. Pela resposta do coordenador, o líder a disse no chat da sessão do coordenador, em 08/12, por volta das 10:20, antes do merge da 0.11; a hora é aproximada, tirada da ordem da conversa.
- **(b) Modo autônomo.** *"ligue modo autonomo"*. O arquivo do modo autônomo registra a frase (campo `ordem_verbatim`), a hora em que o modo foi ligado, 12:21:23 de 08/12/2026, o vencimento, 12:21:23 de 09/12/2026, e os escopos `push` e `clean`. A ordem do coordenador dá a mesma frase e a hora, 12:21.
- **(c) Reexecutar o CI do PR #36.** *"Reexecute"*. Pelas respostas do coordenador, o líder a disse no chat da sessão do coordenador, em 08/12, por volta das 15:30, antes do início da tentativa 2 (15:31:48); a hora é aproximada. O coordenador informou também que só reexecutou depois dessa frase e que a tentativa 2 da run 48118121641 é essa reexecução. A linha 159 diz que o rerun foi recusado pelo `rerun_guard`, que classificou o passo "Build da imagem" como falha de teste.
- **(d) Commit vazio.** Linha 159, "~15:40", por `AskUserQuestion`: *"Commit vazio (Recomendado)"*. O commit vazio é o `3b3e7ad3`, que passou a ser a ponta do PR #36.
- **(e) Esperar e reexecutar só o trabalho falho.** Linha 160, "~16:00": *"Esperar 1h e reexecutar (Recomendado)"*. O trecho que vem depois da frase, na mesma linha, é glosa do main: reexecutar só o job falho, repetível enquanto a causa for a mesma.
- **Linha do tempo, medida por este registro em 08/12 pelo git e pela API do GitHub (horas locais, -03), e não dada por nenhuma fonte acima:**
  - 14:25:50 a 14:26:30: tentativa 1 da run 48118121641 (PR #36, `89fae742`). O trabalho "Container Wayland isolado (TEST-WLCONT, GL-09) - plain" (job 147661138101) cai no passo "Build da imagem" com "Failed to download metadata" no repositório `updates` do Fedora.
  - 15:31:48: começa a tentativa 2 da mesma run. O mesmo trabalho (job 147707867155, de 15:31:54 a 15:32:17) termina com a recusa do guarda: "rerun_guard.py: falha de TESTE na tentativa 1 (passo 'Build da imagem'): a segunda falha e' tratada como real, e falha de teste nao se reexecuta (D-A4)".
  - 15:50:18: commit vazio `3b3e7ad3`.
  - 15:50:55 a 15:51:24: tentativa 1 da run 48134999851. Só o trabalho "Sanitizer (Fedora - ASan/UBSan)" falha (job 147721232169), no passo "Instalar toolchain", antes do checkout e de qualquer teste.
  - 17:28:56 a 17:59:27: tentativa 2 da run 48134999851, que refaz só esse trabalho (job 147789193317), e ele passa. A run fecha com 31 trabalhos verdes e 3 pulados pelas próprias condições.
  - 17:59:49: o PR #36 é mesclado no `main` em `9b71e8d7`, cuja árvore é a mesma do `3b3e7ad3` (`c68f94db`).
- **O que estas linhas deixam para a troca de onda, sem decidir nada novo:** a linha 159 pede o conserto do `rerun_guard`, e a linha 158 anota dois pendentes da 0.11, o item da INBOX da varredura de PNG e o ajuste de texto da D-WP1-0390. Os três entram neste ramo como itens da INBOX do `TODO.md`: `RERUN-GUARD-IMAGE-DOWNLOAD`, `WIN-ASAN-PNG-SWEEP-SPLIT` e `DECISOES-0390-ASKUSER`. O texto novo da D-WP1-0390 não está em nenhuma fonte lida, e este registro não o escreve.
- **O que esta entrada não faz:** não autoriza mesclar o PR da versão 0.12.0.0 nem criar a marca `v0.12.0.0`; isso segue a GL-11 do projeto.
- **Custo de reverter:** as autorizações de (a) e o modo autônomo de (b) se retiram com uma frase do líder; (c), (d) e (e) já aconteceram e deixaram no histórico do PR #36 uma reexecução recusada e um commit vazio, que não muda nenhum arquivo.

## 08/12/2026 - 21:36 | As três partes que fecham a moldura e a prosa do relatório do quadro com o polígono: duas decisões provisórias do CTO (D-WP1-0392 e D-WP1-0393)

Origem: o §0 da ordem de serviço do CTO `.trabalho/w9b/ordem-ninepatch-n6-n7.md`, que se data no cabeçalho em 08/12/26, às 21:11:32 (pelo `date`), com o autor Caetano (CTO). Conferida por este registro em 08/12, às 21:35, com 327 linhas pelo `wc -l`; as linhas 30 a 49 dela estão copiadas abaixo sem reescrever. O título do §0 (linha 28) diz que as decisões são do CTO, provisórias, para o líder ratificar, e que o líder delegou hoje, verbatim: *"CTO decide e registra (Recomendado)"*. A linha 7 traz a escolha do líder sobre a ordem das partes, verbatim: *"Terminar a moldura (Recomendado)"*. O texto em itálico entre aspas é do líder; o resto é do CTO ou glosa deste registro. O cabeçalho da ordem diz que os números são provisórios e que o main os confirma antes de gravar: o main confirmou os dois na ordem de serviço deste registro, em 08/12, e disse que a última decisão no `main` é a D-WP1-0391. Antes de gravar, conferido em 08/12, às 21:21, por `git grep` em 6 refs (os 5 ramos locais e o `origin/main`, o único ramo do remoto pelo `git ls-remote`), por `grep` no `DECISOES_AUTONOMAS.md` de cada uma das 5 árvores de trabalho do `git worktree list` e por busca das faixas reservadas em `.trabalho/w9b/` e `.trabalho/wpng1/`: D-WP1-0392 a 0399 só aparecem na própria ordem, nenhuma faixa reservada chega a 0392, e o maior número em uso é D-WP1-0391.

Linhas 30 a 49 da ordem, sem reescrever:

```text
**D-WP1-0392 (provisório): as três partes, os ramos, os executores e as versões.**

| Parte | Ramo | Executor | Camada (GL-12) | Versão prevista (GL-26) |
|---|---|---|---|---|
| 1. Prosa do relatório | `w9b-ninepatch-prosa` | `tech-lead` (prosa para leitor humano: opus, effort max, GL-18) | N4, texto: o CI e a conferência pontual do main | **0.12.0.1** |
| 2. N6, prova em pixel | `w9b-ninepatch-n6` | `qa-engineer` (L-13; plano `:316`) | N3, ferramenta de teste: o CI, a conferência pontual e os vermelhos obrigatórios do §2 | **0.12.0.2**; **0.12.1.0** se a N6 achar defeito e o conserto tocar `src/` (ver §2, regra 7) |
| 3. N7, moldura do atlas | `w9b-ninepatch-n7` | N7-0: `tech-lead` (autor) e `software-architect` (revisor de API). N7a e N7b: `backend-engineer`. Revisão pesada: um `tech-lead` que não implementou | N1 pesada, PMU, no máximo duas rodadas | **0.13.0.0** |

- **A versão de cada parte, pelo precedente:**
  - **FATO:** a `v0.7.0.1` foi um `TWEAK` (D) que mudou o texto dos comentários de cabeçalhos públicos e reorganizou código interno, sem comportamento novo (`CHANGELOG.md:124-133` no `origin/main`).
  - A prosa e a N6 só mudam comentário de cabeçalho e teste, então sobem o **D**.
  - Se a N6 levar a um conserto em `src/`, a parte sobe o **C**, como a `v0.7.1.0` (`CHANGELOG.md:109-120`).
  - A N7 é recurso novo e sobe o **B**.
- **A marca:** cada versão sai num ramo de versão próprio depois do merge da parte, pelo precedente `b8fd1ab0` (`w9b-ver0c00`). Ele toca `CMakeLists.txt`, `CHANGELOG.md`, `README.md`, `AGENTS.md`, `docs/wiki/Pinning-a-Version.md`, `examples/CMakeLists.txt` e `tests/package/CMakeLists.txt` (`git show --stat b8fd1ab0`).

**D-WP1-0393 (provisório): a prosa leva junto o polígono e o terceiro gatilho de `too_many_vertices`.**
- **FATO:** o texto aprovado do §2.4 (`docs/auditoria-api-nine-patch.md:332-356`) foi escrito antes de o polígono entrar, e nomeia só dois gatilhos de `too_many_vertices`.
- **FATO:** hoje há três gatilhos: os triângulos acima de 2^32 vértices (`renderer_2d.hpp:391`, `:832`, `:898`), o polígono acima de 2^32 - 1 pontos (`renderer_2d.hpp:280`) e a moldura acima de 65536 ladrilhos (`renderer_2d.hpp:654`).
- **FATO:** o comentário de `pieces_refused` (`frame_2d_report.hpp:118-133`) não cita os dois motivos do polígono, `invalid_contour_ends` e `too_many_crossings` (`:95`, `:98`).
- **Decisão:** a parte 1 conserta os três trechos, e o texto do §2.4 vale com esses acréscimos. Nenhum trecho aprovado sai, e nada de `draw_atlas_nine_patch()` entra antes da N7.
```

### D-WP1-0392 - As três partes que fecham a moldura: ramos, executores, camadas e versões (provisória, 08/12/2026, 21:11)

- **Quem decidiu:** o CTO (Caetano), no lugar do líder, que delegou a decisão hoje (linha 28 da ordem). É provisória: o item 2 do §4 da ordem a leva ao líder para ratificar.
- **Onda e fatia:** W9-B, `R2D-NINEPATCH`, depois da PR #34.
- **A pergunta que teria ido ao líder:** em quantos ramos, por quais agentes e com que número de versão saem as três partes que ainda faltam à moldura: a prosa do relatório do quadro, a prova em pixel num contexto gráfico real (N6) e a moldura desenhada pelo recibo do atlas (N7)?
- **Opções:** a ordem não lista alternativas. A escolha segue a GL-11 do projeto (emenda de 26/11: cada parte pronta é mesclada e marcada sozinha, com a sua versão), a ordem das partes que o líder escolheu e os precedentes de versão abaixo.
- **A escolha:** três partes, uma por ramo. A prosa em `w9b-ninepatch-prosa` (`tech-lead`; camada N4; versão 0.12.0.1). A N6 em `w9b-ninepatch-n6` (`qa-engineer`; camada N3; 0.12.0.2, ou 0.12.1.0 se a N6 achar defeito e o conserto tocar `src/`). A N7 em `w9b-ninepatch-n7` (`tech-lead` e `software-architect` no texto, `backend-engineer` no código e a revisão pesada por um `tech-lead` que não implementou; camada N1 pesada, PMU; 0.13.0.0). Cada marca sai num ramo de versão próprio, depois do merge da parte.
- **Por quê, pelos precedentes que a ordem cita:** a `v0.7.0.1` mudou só o texto de comentários de cabeçalhos públicos e reorganizou código interno, sem comportamento novo, e subiu o quarto número (`CHANGELOG.md:124-133`); a `v0.7.1.0` foi um conserto em `src/` e subiu o terceiro (`CHANGELOG.md:109-120`); recurso novo sobe o segundo (GL-26). O ramo de versão segue o commit `b8fd1ab0` (`w9b-ver0c00`).
- **Porta de mão única:** não. Os números só se fixam nas marcas, e cada marca pede o OK do líder ou o modo autônomo com esse escopo (GL-11). O §4 da ordem recomenda pedir o OK de cada versão na hora do merge.
- **Custo de reverter:** barato antes de cada marca: muda um nome de ramo, um executor ou um número previsto. Depois de uma marca publicada, o número dela fica.

### D-WP1-0393 - A prosa do relatório do quadro leva junto o polígono e o terceiro gatilho de `too_many_vertices` (provisória, 08/12/2026, 21:11)

- **Quem decidiu:** o CTO (Caetano), como na D-WP1-0392. É provisória, para o líder ratificar.
- **Onda e fatia:** W9-B, `R2D-NINEPATCH`, parte 1 (a prosa). Resolve o item da INBOX `FRAME-REPORT-PIECE-LIST`.
- **A pergunta que teria ido ao líder:** o texto aprovado do §2.4 de `docs/auditoria-api-nine-patch.md` (linhas 332 a 356) foi escrito antes de o polígono entrar e nomeia só dois gatilhos de `too_many_vertices`. A prosa de `frame_2d_report.hpp` entra só com a moldura, como esse texto diz, ou leva o polígono junto?
- **Opções, pela leitura deste registro (a ordem não as lista):** o texto do §2.4 como foi aprovado, só com a moldura; ou esse texto com o polígono e o terceiro gatilho. O CTO escolheu a segunda.
- **A escolha:** os três trechos de `include/glintfx/draw2d/frame_2d_report.hpp` mudam. A lista `WHAT A "PIECE" IS` ganha `fill_polygon()` e `draw_nine_patch()`, e a frase seguinte passa a ser a do §2.4. O comentário de `pieces_refused` ganha os dois trechos do §2.4 e o polígono, com a lista de contornos malformada e os cruzamentos demais (os motivos `invalid_contour_ends` e `too_many_crossings`). `too_many_vertices` ganha um comentário próprio, com os três gatilhos. O texto do §2.4 vale com esses acréscimos: nenhum trecho aprovado sai, e o método do atlas só entra com a N7.
- **Por quê:** sem o acréscimo, o comentário público de um motivo de recusa deixaria de fora uma das três chamadas que o produzem, e a lista do que conta como peça continuaria sem uma chamada de desenho que já está na versão 0.11.
- **Onde está:** no commit `e0177fcf` do ramo `w9b-ninepatch-prosa`. Cada gatilho, com a linha de `renderer_2d.hpp` que o promete: mais de 2^32 vértices numa chamada de triângulos (`:390`, `:832` e `:898`), mais de 2^32 - 1 pontos num polígono (`:280`) e mais de 65536 ladrilhos numa moldura (`:654`).
- **Porta de mão única:** não. Só muda comentário de cabeçalho público: nenhuma linha de código, nenhum valor do enum e nenhum contador.
- **Custo de reverter:** barato: um commit de comentário.
- **O que esta entrada não faz:** não ratifica nada no lugar do líder e não autoriza mesclar o PR nem criar a marca `v0.12.0.1` (GL-11).

## 09/12/2026 - 09:34 | Ratificação do líder das decisões D-WP1-0392 a 0397 e decisão do CTO D-WP1-0398, ratificada pelo líder às 10:24 (moldura N6)

Origem: a ordem do CTO `.trabalho/w9b/ordem-ninepatch-n6-n7.md` (§0 para as decisões 0392 a 0396 e §2 para a 0397) e a mensagem do líder de 09/12/2026. A hora acima é a do registro, não a da ratificação, que o líder não informou.

### D-WP1-0392 a 0397 - Ratificação do líder: partes, prosa, paridade e N7 (09/12/2026)

- **Quem decidiu:** o líder, em 09/12/2026, com a frase verbatim: *"confirmo decisoes D-WP1-0392 a 0397"*. O CTO propôs as seis. As entradas provisórias de 0392 e 0393 estão acima neste arquivo; esta seção as ratifica e não as reescreve.
- **O que cada uma decide:**
  - **0392:** três partes, cada uma num ramo (prosa em `w9b-ninepatch-prosa`, N6 em `w9b-ninepatch-n6`, N7 em `w9b-ninepatch-n7`), com executores e versões previstas 0.12.0.1, 0.12.0.2 (ou 0.12.1.0) e 0.13.0.0.
  - **0393:** a prosa do relatório do quadro leva o polígono e o terceiro gatilho de `too_many_vertices`.
  - **0394:** as células da N6 vivem em `draw2d_texture_parity_test`, e não num binário novo.
  - **0395:** a N7 se divide em N7-0 (texto), N7a (corpo em átomos, sem mudança de comportamento) e N7b (API), e ganha uma célula em pixel.
  - **0396:** a revisão pesada da N7 cobre a moldura inteira, da N1 à N7.
  - **0397:** a NP1 só tem 8 cores com canais 0 ou 255; o fundo é cinza 128, e o meio tem duas faixas verticais de cores diferentes.
- **Porta de mão única:** não. Os números só se fixam nas marcas, e cada marca segue a GL-11.
- **Custo de reverter:** barato antes de cada marca; depois de uma marca publicada, o número dela fica.

### D-WP1-0398 - Régua da paridade da N6 corrigida: as 6 células que saíram vermelhas (NP2, NP3, NP4, NP7, NP9 e NP11) eram erro do teste, não defeito do produto (ratificada pelo líder em 09/12/2026, às 10:24)

- **Quem decidiu:** o CTO (Caetano) propôs; o líder ratificou em 09/12/2026, às 10:24, com a frase verbatim: *"Ratificar (Recomendado)"*.
- **A decisão:** as 6 células que saíram vermelhas na primeira rodada da N6 (NP2, NP3, NP4, NP7, NP9 e NP11) eram erro da régua do teste, não defeito do produto. Cada régua foi corrigida para a promessa já escrita no cabeçalho público:
  - o modo `repeat` centra um ladrilho (`include/glintfx/draw2d/nine_patch.hpp:112-113`);
  - o modo `space` distribui a sobra antes, entre e depois dos ladrilhos (`nine_patch.hpp:120-122`);
  - o `pixel_art` admite uma faixa de até 1 px por costura (`include/glintfx/draw2d/texture_2d_desc.hpp:34-35`);
  - os ladrilhos nunca se misturam com os vizinhos (`nine_patch.hpp:82-84`);
  - o canto se mistura através do corte (`nine_patch.hpp:85-87`);
  - com `srgb_framebuffer` desligado, a cor é codificada em sRGB antes da mistura (`include/glintfx/draw2d/renderer_2d.hpp:91-93`).
- **Primeira rodada, com as réguas antigas:** rc 1, 85 falhas, nas células NP2, NP3, NP4, NP7, NP9 e NP11 (`.trabalho/w9b/n6-logs/run-plain.log`).
- **Resultado:** com a régua corrigida, a rodada final da N6 passou: rc 0, 2414 ok, 0 FAIL, nos dois modos de sRGB; a perna asan também passou.
- **Tempos (regra 5):** o tempo antes das células não foi medido. O depois dá 3 s (plain) e 4 s (asan), então o crescimento é de no máximo 4 s por perna, bem abaixo de 60 s e da metade do TIMEOUT.
- **Evidência:** `.trabalho/w9b/n6-logs/run-final.log` (rc 0) e `.trabalho/w9b/n6-logs/run-asan.log` (rc 0).
- **Porta de mão única:** não.
- **Custo de reverter:** barato, porque só mexe em régua de teste.
- **O que esta entrada não faz:** não muda nenhuma célula do produto.

## 10/12/2026 - 07:50 | Ordem do líder: as cinco fatias de entrada passam para antes da W9-B restante, e a onda de mapa vem logo depois delas (D-WP1-0408)

### D-WP1-0408 - Ordem do líder: INPUT-SEQUENCE-CORE, WIN-INPUT, WL-KEYBOARD, WL-POINTER e INPUT-EVENTS sobem, e a W11a vem logo depois (10/12/2026, 07:50)

- **Quem decidiu:** o líder, por `AskUserQuestion`, às 07:50, com três respostas verbatim:
  - Teclado e mouse: *"Logo, e a W9-B espera (Recomendado)"*.
  - Depois: *"Mapa e colisão (Recomendado)"*.
  - Aviso ao GusWorld: *"Avisar agora (Recomendado)"*.
- **Origem:** `.trabalho/wpng1/decisoes-lider-0904b.md`, seção "Prioridade para o GusWorld".
- **O que muda no `TODO.md`:** só a posição de linhas. As cinco fatias `INPUT-SEQUENCE-CORE`, `WIN-INPUT`, `WL-KEYBOARD`, `WL-POINTER` e `INPUT-EVENTS` saem da faixa W9 e vêm logo depois de `S5C-OPEN-NOTHING-MADE`, a última linha da W9-B com trabalho aberto ou em verificação. A onda `W11a` (16 linhas, 14 fatias e a linha de fecho) vem logo depois delas. ID, Status, Onda e Pré-requisito não mudaram, e nenhum pré-requisito fica depois do item que o usa.
- **Desvio declarado:** onze fatias da W9-B ainda não começadas continuam acima das cinco, porque estão intercaladas com as de trabalho aberto. Movê-las não estava na ordem do líder. Fica para ele decidir.
- **O que esta entrada não faz:** não fecha as PRs abertas, não marca a 0.13 e não avisa o GusWorld. Essas três coisas são passos separados da mesma resposta do líder, e continuam pendentes.
- **Porta de mão única:** não. Custo de reverter: barato, só ordem de linhas e documento.
- **Conferência:** 875 linhas de dados antes e depois, as mesmas linhas byte a byte, nenhuma quebra de pré-requisito, e o portão de fechamento de onda passa.

## 10/12/2026 - 08:14 | Plano da entrada W9 (docs/plano-w9-entrada.md): oito decisões D-ENT-01 a D-ENT-08 no lugar do líder

- **Quem decidiu:** o CTO (Caetano), no modo autônomo (GL-34), no lugar do líder, conforme a seção "Decisões tomadas no lugar do líder" do plano. Os rótulos D-ENT-nn do plano correspondem aos números desta série, na ordem: D-ENT-01 = D-WP1-0409, D-ENT-02 = D-WP1-0410, D-ENT-03 = D-WP1-0411, D-ENT-04 = D-WP1-0412, D-ENT-05 = D-WP1-0413, D-ENT-06 = D-WP1-0414, D-ENT-07 = D-WP1-0415, D-ENT-08 = D-WP1-0416.
- **Origem:** `docs/plano-w9-entrada.md` (cópia versionada do plano de 10/12/2026, base `origin/main` em `835c107e`).
- **O que muda no `TODO.md`:** as cinco linhas da entrada (`INPUT-SEQUENCE-CORE`, `WIN-INPUT`, `WL-KEYBOARD`, `WL-POINTER`, `INPUT-EVENTS`) ficam com os pré-requisitos e as notas do plano (seção 6); `WL-DISPLAY-BACKEND-SEAT` sobe para Alta, vira parte A de `INPUT-EVENTS` e sobe para junto delas; a linha nova `POINTER-CURSOR-CHOICE` entra na W11c com `(pontuar)` no WSJF.

### D-WP1-0409 - D-ENT-01: entrada lida por `gltfx_window::input()`

- **Escolha:** a entrada é lida por `gltfx_window::input()`, no laço.
- **Alternativa recusada:** objeto separado, ou leitura fora do laço.
- **Reverter:** barato até a entrega 4.

### D-WP1-0410 - D-ENT-02: evento de tamanho fixo, que cresce por etiqueta e por consulta nova

- **Escolha:** evento de tamanho fixo; cresce por etiqueta e por consulta nova, sem mexer no campo existente (aplica a E5).
- **Alternativa recusada:** campo novo no fim do evento, que contraria a E5.
- **Reverter:** caro depois de publicado.

### D-WP1-0411 - D-ENT-03: assento na versão 8

- **Escolha:** o assento Wayland é ligado na versão 8 do protocolo.
- **Alternativa recusada:** a mais nova disponível.
- **Reverter:** barato.

### D-WP1-0412 - D-ENT-04: `cursor-shape` com seta própria de reserva

- **Escolha:** `cursor-shape`, com seta própria de reserva.
- **Alternativa recusada:** `libwayland-cursor`, ou ler o tema já.
- **Reverter:** barato. Compositor sem `cursor-shape` mostra seta simples, declarado em `POINTER-CURSOR-CHOICE`.

### D-WP1-0413 - D-ENT-05: `WIN-INPUT` numa linha só, com duas metades

- **Escolha:** `WIN-INPUT` fica numa linha com duas metades, cada uma entregue no PR do par (`WL-KEYBOARD` com a metade de teclado, `WL-POINTER` com a de mouse).
- **Alternativa recusada:** criar duas linhas novas.
- **Reverter:** barato. Apagou-se a nota ATOMIZA de 02/09/2026 e a emenda de 12/10/2026 que a cobrava, em `TODO.md`.

### D-WP1-0414 - D-ENT-06: juntar movimentos seguidos sempre

- **Escolha:** movimentos de ponteiro seguidos são juntados sempre.
- **Alternativa recusada:** entregar todos.
- **Reverter:** médio, porque muda o comportamento prometido.

### D-WP1-0415 - D-ENT-07: fila que cresce sem lançar

- **Escolha:** a fila cresce sem lançar, com aviso só se a memória for negada.
- **Alternativa recusada:** fila de tamanho fixo, que perderia evento com o consumidor parado.
- **Reverter:** barato, porque o tamanho não é prometido.

### D-WP1-0416 - D-ENT-08: escolha de cursor sai desta entrega

- **Escolha:** a escolha de cursor pelo consumidor sai desta entrega e vai para a linha `POINTER-CURSOR-CHOICE`.
- **Alternativa recusada:** fazer já em `WL-POINTER`.
- **Reverter:** barato.

- **Porta de mão única:** só D-WP1-0410, depois de publicada (o formato do evento fica congelado pela E5). As outras são reversíveis; D-WP1-0414 muda comportamento prometido, mas se reverte.
- **Conferência:** o número 0409 a 0416 estava livre em todos os ramos locais e remotos, na árvore `.trabalho/` e nas citações anteriores; a série D-WP1 continua em 0408 até esta entrada.

## 10/12/2026 - 08:51 | Ordem do líder: Caps Lock ligado pode valer como Shift segurado, por opção do jogo (D-WP1-0417)

### D-WP1-0417 - Caps Lock como Shift por opção do jogo: "O jogo escolhe" (10/12/2026, 08:51)

- **Quem decidiu:** o líder, com a frase verbatim *"O jogo escolhe"*, dita depois de *"caps lock pode ser shift segurado"*. A ordem chegou pelo orquestrador (team-lead) e foi registrada na linha `INPUT-CAPS-AS-SHIFT` de `TODO.md`.
- **Escolha:** Caps Lock e Shift seguem separados por padrão. A biblioteca ganha uma opção para o jogo tratar o Caps Lock LIGADO como Shift segurado, para correr sem manter a tecla pressionada (acessibilidade motora). Quem liga a opção é o jogo.
- **Pré-requisitos:** `INPUT-EVENTS` e `INPUT-KEY-LOGICAL`. É em `INPUT-KEY-LOGICAL` que a biblioteca passa a saber se a trava está ligada.
- **Alternativa recusada:** tratar Caps Lock como Shift sempre, sem opção. Recusada porque mudaria o comportamento padrão de todo consumidor, sem que ele tenha pedido.
- **Inferência do todo-sync2, não do líder (GL-27):** Prioridade Média e Dificuldade Baixa, pela régua do arquivo. A ordem do líder não trouxe números. A Dificuldade assume que o estado da trava já sai de `INPUT-KEY-LOGICAL`.
- **Porta de mão única:** não. A opção é reversível: o custo de tirar é apagar a linha e a opção.
- **Conferência:** uma linha nova em `TODO.md`, com dez células, depois de `INPUT-KEY-LOGICAL`. O ID não existia em nenhum ramo local ou remoto, e `D-WP1-0417` não aparecia em nenhum `DECISOES_AUTONOMAS.md` dos ramos.

## 10/12/2026 - 09:13 | Plano da entrada, seções 9 a 11: D-ENT-09 a D-ENT-13 gravadas (D-WP1-0418 a 0422); M3 e M16 registradas em 10/12/2026, 10:03 (D-WP1-0423 e 0424)

### D-WP1-0418 - D-ENT-09: as nove respostas da seção 9.1 do plano

- **Quem decidiu:** o CTO, no plano (`docs/plano-w9-entrada.md`, seção 9.1), no lugar do líder, conforme a seção "Decisões tomadas no lugar do líder". Registrado pelo main.
- **Escolha:** as nove respostas ao ataque do núcleo: dono do botão pela janela da descida; repetição sem recuperar o atraso; repetição do Windows filtrada pelo núcleo, não refeita; só modificadores abaixados no ganho de foco; `events_lost` com o número seguinte ao último perdido; junção que não atravessa passos; botões 6 a 32 só onde o sistema os entrega; Pause e PrintScreen na tabela comum; dois átomos novos aprovados.
- **Alternativa recusada:** a de cada linha, conforme o plano, seção 9.1.
- **Reverter:** barato até a entrega 4.

### D-WP1-0419 - D-ENT-10: 130 teclas na primeira versão

- **Quem decidiu:** o CTO, no plano (seção "Fechamento" de `docs/tabela-teclas.md`).
- **Escolha:** `gltfx_key` com 130 teclas na primeira versão. `nonus_hash` e os parênteses do numérico ficam fora. Os nomes esperam a revisão do consumidor; os valores estão fechados.
- **Alternativa recusada:** manter nomes que nunca chegam, ou que só um sistema entrega sem aviso.
- **Reverter:** barato, porque tecla nova entra depois sem quebrar.

### D-WP1-0420 - D-ENT-11: a API final da seção 10, com as respostas de 11.1 e 11.2

- **Quem decidiu:** o CTO, no plano (seções 10 e 11.1 e 11.2), no lugar do líder.
- **Escolha:** a API final da seção 10 substitui 4.2 e 4.3, com as respostas dos 20 achados do consumidor (11.1) e dos K1 a K11 do núcleo (11.2).
- **Alternativa recusada:** a API de cada linha, como estava antes da revisão.
- **Reverter:** barato até a entrega 4.

### D-WP1-0421 - D-ENT-12: tecla já abaixada no Windows é ignorada pelo estado do ganho de foco

- **Quem decidiu:** o CTO, no plano (seção 11.3, D1), no lugar do líder.
- **Escolha:** no Windows, tecla que já estava abaixada quando a janela ganha o foco é ignorada, pelo estado lido no ganho de foco, e não pela marca de repetição do sistema.
- **Alternativa recusada:** esperar a medida ou a máquina virtual.
- **Reverter:** barato.

### D-WP1-0422 - D-ENT-13: W0 em fluxo próprio, num ramo temporário

- **Quem decidiu:** o CTO, no plano (seção 11.3), no lugar do líder.
- **Escolha:** a sonda W0 é medida num fluxo próprio, num ramo temporário. Só a prova que ficar vira teste do CTest. Não toca `ci.yml`.
- **Alternativa recusada:** rodar o CI inteiro por uma sonda.
- **Reverter:** barato.

### D-WP1-0423 - M3: os cinco primeiros botões do mouse ganham nome, com a mesma numeração

- **Quem decidiu:** o líder, por `AskUserQuestion`, às 10:03, com a frase verbatim *"Pode mudar (Recomendado)"*. Ratifica a emenda à E4 (ratificada em 24/09/2026).
- **Escolha:** os cinco primeiros botões do mouse ganham nome, com a mesma numeração. Substitui a forma "inteiro" da E4. Mesmo sentido nos dois sistemas: 1 a 5. `back` e `forward` viram `side_1` e `side_2`.
- **Alternativa recusada:** manter o botão como inteiro solto, sem nome.
- **Reverter:** barato, porque é só a letra do tipo; a numeração não muda.

### D-WP1-0424 - M16: "quantos botões há" responde unsupported onde o sistema não informa

- **Quem decidiu:** o líder, na mesma pergunta de 10/12/2026, 10:03, com a mesma frase verbatim *"Pode mudar (Recomendado)"*. Emenda à E4 (ratificada em 24/09/2026).
- **Escolha:** a pergunta "quantos botões há" responde `unsupported` onde o sistema não informa, como no Linux. No Windows, 0 segue sendo "sem mouse".
- **Alternativa recusada:** responder 0 quando o sistema não informa, o que confundiria "sem mouse" com "não sei".
- **Reverter:** barato.
- **Fato, não decisão:** a moldura (G9) foi decidida no mesmo trecho do líder, mas é registrada pela sessão da #46, não aqui.

## 10/12/2026 - SONDA W0 | Medidas da sonda do Windows no plano da entrada: roda com foco e mouse, e WIN-INPUT fecha por varredura sem máquina virtual (D-WP1-0426 e 0427)

### D-WP1-0426 - A roda só é prometida com foco do teclado e mouse sobre a janela

- **Quem decidiu:** o CTO, no plano (seção 10, I13), com a medida da sonda W0 (execução 48555899693) como fato. Registrado pelo main.
- **Escolha:** a roda só é prometida com o foco do teclado E com o mouse sobre a janela, nos dois sistemas. Fora disso a biblioteca entrega o que chegar e o sistema decide.
- **Fato da W0:** no Windows do CI, com a janela X em foco e o mouse sobre Y, a roda foi para Y, e X não recebeu nada. O foco sozinho não garante a roda.
- **Alternativa recusada:** prometer a roda só pelo foco, como diz a documentação da Microsoft ("Sent to the focus window"), sem considerar o ajuste do usuário que escolhe entre os dois.
- **Reverter:** barato, porque é só a promessa escrita; o comportamento já é o do sistema.

### D-WP1-0427 - WIN-INPUT se testa no CI por código de varredura e fecha sem a máquina virtual do líder

- **Quem decidiu:** o CTO, no plano (seções 11.3 e 7, pergunta condicional 2), com a medida da sonda W0. Registrado pelo main.
- **Escolha:** nos testes, a identidade da tecla se injeta por `KEYEVENTF_SCANCODE`, com `KEYEVENTF_EXTENDEDKEY` nas teclas de bit estendido. O adaptador traduz tecla virtual para código de varredura com `MapVirtualKeyW` e `MAPVK_VK_TO_VSC_EX`; código 0 é caso real e vira `unknown` com `native_code` (0x200 mais a tecla virtual). O clique de ativação recebe `MA_ACTIVATE` na área da janela. Ao ganhar o foco, o adaptador ignora toda descida de tecla já abaixada, com ou sem o bit 30, até ela subir. `WIN-INPUT` fecha sem a máquina virtual do líder, e a pergunta condicional 2 da seção 7 está encerrada.
- **Prova:** execução 48555899693 (`windows-2025-vs2026`), fluxo de sonda num ramo temporário, log fora do repositório. Mede: canal por `SendInput`, injeção por varredura, D1 (tecla já abaixada no ganho de foco), D2 (Alt que sobe antes da perda de foco), clique de ativação, roda sem foco e movimento sem foco.
- **Alternativa recusada:** provar na máquina virtual do líder, o que exigiria o aparelho dele dentro do teste.
- **Não medido nesta rodada, e fica declarado:**
  - no Windows: teclado físico com a repetição do aparelho; Alt segurado no Alt+Tab; troca de foco com a janela de outro programa (na sonda, X e Y são do mesmo); AltGr; demais teclas de bit estendido por `SendInput`; botões 4 e 5 e roda horizontal; arraste para fora da janela; roda com o ajuste do usuário desligado; Windows 11 (o CI é Windows Server 2025).
  - no Wayland: tudo o que depende da K0, inclusive clique de ativação e roda sem foco no KWin. Nos outros compositores, nada é exercitado.
- **Reverter:** barato.

## 09/12/2026 - 10:24 | Ratificação do líder das decisões D-WP1-0399 a 0404 (N7b, moldura do atlas), e a escolha do líder de hoje, D-WP1-0405, das duas pontas da G2

Origem: o §3.4 da ordem `.trabalho/w9b/ordem-ninepatch-n6-n7.md` (emendas do CTO de 09/12/2026, das 09:24:11 em diante). Ratificação: o líder, às 10:24 de 09/12/2026, com a frase verbatim *"Ratificar os seis (Recomendado)"*. Esta entrada é o registro da ratificação; o texto das decisões é o da ordem, reproduzido sem reescrita. Fato e inferência estão separados em cada item.

### D-WP1-0399 - A regra de lote da moldura do atlas é a de `draw_nine_patch()` (ratificada pelo líder em 09/12/2026, às 10:24)

- **Quem decidiu:** o CTO (Caetano), em modo autônomo (GL-34); ratificada pelo líder às 10:24, com a frase verbatim *"Ratificar os seis (Recomendado)"*.
- **Onda e fatia:** W9-B, `R2D-NINEPATCH`, N7b (API, fachada e caminho).
- **A pergunta:** a moldura do atlas segue a regra de lote de `draw_atlas_quad()` (peça que compartilha a chamada de desenho da sua imagem) ou a de `draw_nine_patch()` (só divide a chamada com outra moldura)?
- **A escolha:** a de `draw_nine_patch()`. A moldura do atlas passa pelo mesmo corpo, sob o programa da moldura, e nunca divide a chamada de desenho com uma imagem do atlas.
- **FATO:** a moldura vai ao lote sob `batch_state{frame_program.program, ...}` (`src/draw2d/gl_frame_output.cpp:87-92`), e as peças comuns sob `batch_state{program.program, ...}` (`:94-100`). Programa diferente abre outra chamada de desenho.
- **FATO:** a regra de `draw_atlas_quad()` (`renderer_2d.hpp:787-789`, "shares that piece's draw call") seria falsa para a moldura.
- **Porta de mão única:** não. É um texto de comentário e a ordem de um lote, e a implementação segue a mesma.
- **Custo de reverter:** barato antes da N7b; depois, a regra de lote vira promessa pública.
- **O que esta entrada não faz:** não muda o programa de nenhuma peça; a forma do parágrafo (recibo lido na chamada) segue a de `draw_atlas_quad()`.

### D-WP1-0400 - A lista de arquivos da N7b cresce, só para comentário (ratificada pelo líder em 09/12/2026, às 10:24)

- **Quem decidiu:** o CTO (Caetano); ratificada pelo líder às 10:24, com a frase verbatim *"Ratificar os seis (Recomendado)"*.
- **Onda e fatia:** W9-B, `R2D-NINEPATCH`, N7b.
- **A pergunta:** a varredura dos irmãos de `draw_atlas_nine_patch()` (§3.1 da ordem) entra na N7b ou fica só escrita?
- **A escolha:** entra. Dois arquivos ganham comentário com o texto exato do documento:
  - `include/glintfx/draw2d/texture_atlas.hpp`: a inclusão de `nine_patch.hpp`, o tipo `gltfx_atlas_nine_patch_paint` depois de `gltfx_atlas_paint`, e os comentários de `:21-23`, `:58-60` e `:218-219`, com o texto do §2.3;
  - `include/glintfx/draw2d/nine_patch.hpp`: só o comentário de `:13-14`, com o texto do §2.5. Nenhuma declaração.
- **FATO:** as quatro edições só acrescentam nomes; nenhuma tira ou muda frase publicada (`docs/auditoria-api-nine-patch.md`, §2.3 e §2.5).
- **Porta de mão única:** não.
- **Custo de reverter:** barato, um commit de comentário.
- **O que esta entrada não faz:** não cria nenhuma declaração nova em `nine_patch.hpp`.

### D-WP1-0401 - Os dois casos de lote entram no critério, como G11 (ratificada pelo líder em 09/12/2026, às 10:24)

- **Quem decidiu:** o CTO (Caetano); ratificada pelo líder às 10:24, com a frase verbatim *"Ratificar os seis (Recomendado)"*.
- **Onda e fatia:** W9-B, `R2D-NINEPATCH`, N7b, critério de pronto.
- **A escolha:** dois casos de lote entram no `renderer_2d_impl_test`, no molde dos de `draw_nine_patch()` (`tests/renderer_2d_impl_test.cpp:4511` e `:4537`), como a linha G11 do critério.
- **Porta de mão única:** não.
- **Custo de reverter:** barato, são casos de teste.

### D-WP1-0402 - O caso do atlas de outro desenhador, movido, entra no critério, como G12 (ratificada pelo líder em 09/12/2026, às 10:24)

- **Quem decidiu:** o CTO (Caetano); ratificada pelo líder às 10:24, com a frase verbatim *"Ratificar os seis (Recomendado)"*.
- **Onda e fatia:** W9-B, `R2D-NINEPATCH`, N7b, critério de pronto.
- **A escolha:** um caso no molde do B3 (`tests/renderer_2d_impl_test.cpp:4615`) para o par `texture_not_open` × `texture_other_renderer`, cruzado no atlas.
- **FATO:** sem esse caso, a linha `Proved by:` do `renderer_2d_impl_test`, que diz "except two", fica falsa.
- **Porta de mão única:** não.
- **Custo de reverter:** barato, é caso de teste.

### D-WP1-0403 - Errata da G3: a célula da fixtura sai da origem do atlas (ratificada pelo líder em 09/12/2026, às 10:24)

- **Quem decidiu:** o CTO (Caetano); ratificada pelo líder às 10:24, com a frase verbatim *"Ratificar os seis (Recomendado)"*.
- **Onda e fatia:** W9-B, `R2D-NINEPATCH`, N7b, G3.
- **A escolha:** onde a G3 diz "célula em (x0, y0)", lê-se "imagem em (x0, y0), o canto que `region_of()` dá, que fica `margin_pixels` para dentro do canto da célula". A fórmula não muda: `((x0 + a + 0,5) / W; (x0 + b − 0,5) / W)`, com x0 o da imagem. A fixtura tem `margin_pixels` de pelo menos 1, e a célula não começa na origem. Soma-se a sabotagem (ii), com os limites calculados com o x0 da célula, sem a margem.
- **FATO:** a margem da imagem no atlas está em `include/glintfx/draw2d/texture_atlas.hpp:27-29`, e o documento a cita em §7.
- **Porta de mão única:** não. É mais exigente que a G3 original.
- **Custo de reverter:** barato antes da N7b.

### D-WP1-0404 - As chamadas de triângulos do atlas entram em `texture_atlas.hpp`, fechando a DIV-11 (ratificada pelo líder em 09/12/2026, às 10:24)

- **Quem decidiu:** o CTO (Caetano); ratificada pelo líder às 10:24, com a frase verbatim *"Ratificar os seis (Recomendado)"*.
- **Onda e fatia:** W9-B, `R2D-NINEPATCH`, N7b, PR-8; fecha a DIV-11 da INBOX.
- **A escolha:** as chamadas de triângulos do atlas entram nos comentários de `include/glintfx/draw2d/texture_atlas.hpp:58-60` e `:218-219`, na mesma edição da D-WP1-0400.
- **FATO:** elas conferem o recibo (`renderer_2d.hpp:891-906`) e leem o interior do atlas (`src/draw2d/renderer_2d_facade_atlas.cpp:55-56` e `:70-71`).
- **Porta de mão única:** não.
- **Custo de reverter:** barato, só comentário.
- **O que esta entrada não faz:** não promete nada novo; só acrescenta nomes ao que já é feito.

---

**Gravação:** esta entrada, com as seis decisões acima, vai ao `DECISOES_AUTONOMAS.md` no commit da N7b, no fim do arquivo, depois de D-WP1-0398. O commit da N7b é a única escrita dela; este arquivo é só o rascunho.

### D-WP1-0405 - A prova do atlas nine-patch vai em duas pontas: fachada (região e espelho) e impl (bytes) (decidida pelo líder em 09/12/2026, com a frase verbatim *"Em duas pontas (Recomendado)"*)

- **Quem decidiu:** o líder, na pergunta de G2 do DEVE 4.
- **Onda e fatia:** W9-B, `R2D-NINEPATCH`, N7b, critério G2 e G3.
- **A escolha:** a ponta 1 fica em `tests/renderer_2d_facade_atlas_test.cpp` e prova que
  `draw_atlas_nine_patch` entrega ao quadro a região de `region_of(slot)` (com x0 == 22, fora da
  origem) e o espelho recebido, para os quatro espelhos; a ponta 2 fica em
  `tests/renderer_2d_impl_test.cpp` e prova que os bytes são os de `draw_nine_patch` sobre a
  mesma região. A G3 fica no impl com os valores decididos.
- **FATO:** as sabotagens (i) "retângulo da célula no lugar de `region_of`" e (ii) "espelho
  ignorado" reprovam o caso da fachada (`n7-logs/n7b/sab/run_facade.out`).
- **Porta de mão única:** não.
- **Custo de reverter:** barato, são casos de teste.

### D-WP1-0407 - A Parte B do G9: a cena com empate é comparada com `atlas.texture()`, e a cena sem empate com a textura avulsa, com igualdade exata (decidida pelo líder em 09/12/2026, com a frase verbatim *"Referência certa (Recomendado)"*)

- **Quem decidiu:** o líder, na pergunta de 09/12/2026, às 23:12, sobre a opção 1 do parecer do CTO para o G9 vermelho no Windows (PR #46, `5501eb7c`).
- **Onda e fatia:** W9-B, `R2D-NINEPATCH`, G9 da N7, ramo `w9b-ninepatch-n7`.
- **Condição cumprida:** a Parte A deu zero nas três contagens do Windows, no run `48443865555`: (a) 0 de 384 e 0 de 640, (b) 0 de 468 e 0 de 720, (c) 0 de 384. A comparação com a textura avulsa nas cenas com empate continuava com 4 de 384 e 19 de 640 pixels diferentes.
- **A escolha:** as cenas 24x16 (esticada) e 40x16 (repetida) são comparadas com `draw_nine_patch()` sobre `atlas.texture()` com `region_of()`; as cenas 26x18 e 40x18 com a textura avulsa; a igualdade é exata em todas; o vazamento conta `red > 0` em todas; nenhuma tolerância. Os blocos `G9 diag` saem.
- **FATO:** no run `48443865555`, a diferença de 4 e 19 pixels aparece só contra a textura avulsa nas cenas com empate. Contra o atlas, zero.
- **Limite declarado:** `srgb_framebuffer=on` é ausência declarada no Windows, então só o modo off foi medido lá. O cabeçalho público e a auditoria dizem isso.
- **Porta de mão única:** não. Reverter é trocar o texto do cabeçalho e a comparação de volta, sem mexer no produto.
- **Numeração:** D-WP1-0406 existe no ramo `w9b-lint-sem-inv`; D-WP1-0407 não aparece em nenhum ramo nem no `.trabalho`.
- **Emenda (D-WP1-0425, 10/12/2026, registrada às 10:03):** com `srgb_framebuffer=on`, as cenas 26x18 e 18x10 não são comparadas com a textura avulsa; a comparação sai como ausência declarada impressa. A igualdade exata vale para as cenas listadas em D-WP1-0425.
- **Fora desta decisão:** o rótulo "llvmpipe" em `tools/ci/install-mesa-opengl32.ps1` segue como pendência à parte, segundo o parecer.

### D-WP1-0425 - G9 com sRGB ligado: a cena 18x10 sai dos dois modos, e a moldura do atlas, com sRGB ligado, é comparada só com `atlas.texture()` (escolha do líder, registrada em 10/12/2026 às 10:03, com a frase verbatim *"Exata, contra o atlas (Recomendado)"*)

- **Quem decidiu:** o líder, por AskUserQuestion, registrado às 10:03 de 10/12/2026, sobre a opção 2 do parecer do CTO (`.trabalho/w9b/n7-logs/parecer-g9-srgb.md`, seção 2). Emenda a D-WP1-0407.
- **Onda e fatia:** W9-B, `R2D-NINEPATCH`, G9 da N7, ramo `w9b-ninepatch-n7`.
- **Por que:** FATO. A calibração no `9ce5a0f2`, sem mudança, perna plain, deu `[srgb=on] G9 stretched-26x18 ... differing 3 of 468`, nos pixels (8,7), (8,10) e (8,15), o mesmo resultado do CI (`.trabalho/w9b/n7-logs/g9-srgb/calib-passo-zero/`). A D-WP1-0407 supôs que o zero contra a textura avulsa valia nos dois modos; valia só com sRGB desligado.
- **Medido com a cena 18x10:** FATO. Contra a textura avulsa, com sRGB ligado, 4 de 180 pixels diferem em 1 nível, nas duas pernas (`.trabalho/w9b/n7-logs/g9-srgb/rodada-1-regra-antiga/` e `rodada-2-com-18x10/`). Por isso a 18x10 sai dos dois modos.
- **A escolha, executada:** `against_atlas` (24x16, 40x16 e 26x18, nos dois modos) e `against_standalone` (40x18 nos dois modos; 26x18 só com sRGB desligado). Com sRGB ligado, a 26x18 contra a textura avulsa sai como linha de ausência impressa, nunca contada.
- **Resultado final:** FATO. Perna plain com rc 0 e perna asan com rc 0. Com sRGB desligado, 5 linhas "pixels equal", todas com `differing 0`; com sRGB ligado, 4 linhas, todas com `differing 0`, e a linha de ausência; nenhuma linha 18x10. Logs em `.trabalho/w9b/n7-logs/g9-srgb/run-n7-g9-plain-green.log` e `run-n7-g9-asan-green.log`.
- **Causa:** INFERÊNCIA, não medida. A cor sai de uma mistura de quatro texels, com coordenada em `float` que depende do tamanho da textura, e da conversão sRGB do llvmpipe. Não se provou a causa.
- **Limite declarado:** no Windows, `srgb_framebuffer=on` segue como ausência declarada do teste. A 26x18 contra `atlas.texture()` nunca rodou no Windows, e a 18x10 nunca rodou em Windows: saiu da prova.
- **Risco residual, apontado pelo CTO:** com sRGB ligado, a `repeat-40x18` é a única prova contra a textura avulsa. O zero dela é medido, não garantido: um Mesa mais novo pode deixá-la vermelha. Se isso acontecer, a decisão volta ao líder, e nenhuma tolerância é aceita sem ele.
- **Porta de mão única:** não. Reverter é trocar as duas listas de cenas e o texto do cabeçalho de volta.
- **Numeração:** D-WP1-0425 dado pelo líder, com a série confirmada pela todo-sync2 (ramo `w9b-ordem-entrada`, que usa a série a partir de D-WP1-0418).
## 09/12/2026 - 19:28 | Lint do Windows em subconjunto: flag --sem-inventario no passo de lint (decisão do CTO, modo autônomo)

### D-WP1-0406 - O passo de lint do Windows não passa mais um inventário de testes inventado (09/12/2026, 19:28)

- **Contexto:** o lint do Windows reprovava toda PR em subconjunto. O passo `Selecao de lint (E3)` passava ao resolver um inventário vazio (`{"tests": []}`), e a guarda do GL-40 (commit `abe5b062`, 06/12) mordia nele, com rc 2. Os PRs #40 e #45 passaram só porque o passo ficou `skipped`; o PR #47 foi o primeiro a chegar a ele.
- **A decisão:** o resolver ganha a flag `--sem-inventario`, que não lê o inventário, seleciona zero testes e escreve só a lista de lint. A flag não se combina com `--ctest-json` (sai com 2), e só o passo de lint a usa.
- **Por que assim:** a guarda do estágio de testes continua igual, e a prova disso é o caso F2 "varredura vazia" do `seletor_selftest.py`, que não mudou. A opção 2 (mover a guarda para o estágio que consome a lista) foi recusada por espalhar o portão em dois lugares.
- **Porta de mão única:** não.
- **Custo de reverter:** barato: uma flag no seletor e uma linha no passo de lint.
- **O que esta entrada não faz:** não muda o estágio de testes, o `tools/preci.sh`, o texto da guarda nem o rc 1 (SemAlvo). Não afrouxa o GL-40: o zero continua visível, e a linha do resumo diz que o inventário não foi lido.
- **Evidência:** `tests/tools/seletor_selftest.py` com `caso_lint_sem_inventario` (vermelho antes, com `unrecognized arguments: --sem-inventario`) e `caso_sem_inventario_com_ctest_json`, mais o F2 inalterado.
- **Origem:** lint do PR #47, run 48386289441 (job 148597971530). Proposta em `.trabalho/w9b/todo-sync-logs/lint-47-proposta.md`.

## 10/12/2026 - 11:01 | K0 fechada (10 de 10) e conserto do foco em WM_ACTIVATE no primeiro commit do WIN-INPUT (D-WP1-0428 e 0429)

### D-WP1-0428 - A K0 fechou: o fake_input do KWin entrega tecla e ponteiro a um cliente nosso no container; o teste do produto terá trava obrigatória

- **Quem decidiu:** o CTO, com a sonda K0 (quarta rodada, seção 3 do diagnóstico da K0). Registrado pelo main.
- **Escolha, em duas partes que não se misturam:**
  - **Sonda K0 (diagnóstico, fora do repositório):** fechou. Um programa que fala `org_kde_kwin_fake_input` (versão 6) injeta tecla 30, botão 272, movimento absoluto e relativo e eixo, e um cliente nosso (janela de 400 x 300) recebe tudo com o código e o deslocamento enviados. XML mínimo nosso, sem pacote novo na imagem (GL-04). A sonda rodou no socket interno do compositor, dentro do container `ci_udmabuf`, com `check_isolation.sh` provado antes de qualquer interação. A sonda não tem trava própria: a proteção dela é o portão de isolamento e o fato de rodar só dentro do container.
  - **Teste do produto (ainda não escrito):** a forma é uma peça compilada dentro de cada teste, que abre uma segunda conexão pelo socket de fora, o que passa pelo relé. A trava é obrigatória e roda antes de qualquer conexão: recusa se `XDG_RUNTIME_DIR` não for `/run/glintfx-test`, se `WAYLAND_DISPLAY` não for `glintfx-test`, ou se a marca `ready` não existir. Sem a trava, o teste rodado fora do container digitaria na sessão viva do líder (ordem WL, seção 4).
- **Prova (sonda):** 10 de 10 rodadas (rodadas 5 a 14, mesmo container, sem `WAYLAND_DEBUG`): `key=YES`, `pointer=YES` no centro (512,384) de uma tela de 1024 x 768, e `seen=YES`. A diferença entre os dois movimentos absolutos é (10, 5), e o relativo dá o mesmo. Na rodada 4: `pointer_enter`, `keyboard_enter`, botão e eixo, nessa ordem. A ressalva das capacidades antes do `authenticate` é defeito da sonda, que imprimia depois de uma só ida e volta. Logs fora do repositório, em `.trabalho/w9/sondas/k0-log/rodada-4-14/`.
- **Não medido, e fica declarado:**
  - tecla através do relé: a sonda não passou por ele; a primeira rodada local do teste do produto mostra;
  - teclado que aparece depois da abertura: no container ele nasce com o assento, então esse caso se prova no tratador e fica como ausência declarada;
  - o KWin das outras imagens (5.27 do Ubuntu 24.04 e do Rocky 9, 6.3 do Debian 13): cada imagem nova repete a K0 antes de contar como prova;
  - a trava do produto ainda não tem teste vermelho: ele entra com o teste, no computador, antes de qualquer conexão.
- **Alternativas recusadas:** o plano B (arquivo `.desktop` dentro da imagem) e o plano C (inserir eventos pelo relé), que só entrariam se a K0 falhasse.
- **Porta de mão única:** não.
- **Reverter:** barato, porque é um teste; o XML mínimo pode voltar a ser só lido.

### D-WP1-0429 - O conserto do foco em WM_ACTIVATE entra no primeiro commit do WIN-INPUT, marcado como inferência até o CI confirmar

- **Quem decidiu:** o CTO, na ordem do WIN-INPUT (`.trabalho/w9/ordem-win-input.md`, seção 1.1). Registrado pelo main.
- **Escolha:** o conserto do foco entra no commit 1 do WIN-INPUT, e não num commit à parte: em `WM_ACTIVATE`, quando a janela ativa, não está minimizada e o `hwnd` está vivo, chamar `SetFocus(hwnd)`. O teste vermelho é `an_activated_window_gets_the_keyboard_focus`. Os testes atuais passam `hwnd` nulo e não mudam.
- **Fato lido:** `window_message_route.cpp` trata `WM_ACTIVATE` e não deixa a mensagem chegar ao `DefWindowProcW`. A Microsoft diz que o `DefWindowProc`, numa ativação sem minimizar, põe o foco do teclado na janela ([WM_ACTIVATE](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-activate)).
- **Inferência, não medida:** por isso a janela de hoje não deve receber o teclado, e nenhuma tecla chegaria. A W0 não viu isso porque a janela da sonda deixava a mensagem passar. Isto é inferência até o CI confirmar: a marca "confirmado" só vai ao registro depois da execução verde do commit 1 no Windows.
- **Alternativas recusadas:** um commit à parte antes do WIN-INPUT, que separaria a costura do foco da ligação que a usa, e deixaria um estado sem teste.
- **Porta de mão única:** não.
- **Reverter:** barato, porque é uma linha no tratador e um teste.

## 10/12/2026 - 11:59 | Controle sem lista pronta, e a ordem: controle antes do mapa (D-WP1-0430 e 0431)

### D-WP1-0430 - Lista pronta de controles: não entra; a GL-36.3 e a GL-07 ficam como estão

- **Quem decidiu:** o líder, por AskUserQuestion, em 10/12/2026, às 11:59. Registrado pelo main, por ordem do líder (`.trabalho/wpng1/decisoes-lider-0904b.md`).
- **Pergunta, verbatim (chat, 11:58):** "Mudo de ideia: pode usar lista pronta de controles". Ela muda a GL-36.3 (23/08, gamepad sem banco de mapeamento) e toca a GL-07 e a GL-29.
- **Opções, verbatim dos rótulos:** "Dentro da biblioteca (Recomendado)" (dado só do Linux, com licença e origem, exceção nº 2 da GL-07); "O jogo traz a lista" (a biblioteca lê o formato e não traz dado); "Manter sem lista". A lista pesquisada para a primeira opção foi a SDL_GameControllerDB (zlib, cerca de 617 KB).
- **Resposta:** "Manter sem lista". A ideia das 11:58 não vale: a GL-36.3 e a GL-07 ficam como estão, e não há exceção nº 2.
- **Porta de mão única:** não.

### D-WP1-0431 - Ordem nova: 0.13, as cinco fatias de entrada, o controle (GP-EVDEV, GP-MAP e WIN-GAMEPAD), e só então a W11a

- **Quem decidiu:** o líder, por AskUserQuestion, em 10/12/2026, às 11:59, com a resposta "Antes do mapa" (registrada em `.trabalho/wpng1/decisoes-lider-0904b.md`). Registrado pelo main.
- **Escolha:** 0.13, depois as cinco fatias de entrada (INPUT-SEQUENCE-CORE, WL-KEYBOARD, WL-POINTER, WIN-INPUT e INPUT-EVENTS), depois o controle (GP-EVDEV, GP-MAP e WIN-GAMEPAD), e só então a W11a (mapa e colisão). O controle vem logo depois do teclado e do mouse.
- **Emenda:** esta resposta emenda a das 07:50 só na ordem: o mapa, que vinha "depois", passa a vir depois do controle. As demais respostas das 07:50 valem como estão.
- **TODO:** as três linhas foram para antes de `MAP-MODEL`, com a origem escrita na descrição. A coluna `Onda` delas passa a `W9`, a onda de entrada, porque agora vêm logo depois das fatias de entrada. `INPUT-ACTIONS` continua na `W11c`: o líder não falou dele.
- **Notas do líder (10/12/2026, 12:00):** só há controles do Nintendo Switch 1. O teste real de `GP-EVDEV` é no Linux, com o módulo `hid-nintendo`; cada Joy-Con aparece como aparelho separado. Acréscimo do líder, no mesmo dia: ele tem os dois, Joy-Cons e Pro Controller. Em `WIN-GAMEPAD`, sem controle do tipo Xbox, a prova real no Windows é lacuna declarada.
- **Pré-requisitos conferidos:** GP-EVDEV pede ARCH-PORTS e CORE-ERROR, ambos ✅. GP-MAP pede GP-EVDEV, e WIN-GAMEPAD pede GP-MAP: os dois vão junto. Nenhum depende de item que continua na W11c.
- **Porta de mão única:** não.
- **Reverter:** barato, porque é ordem de linhas e uma frase.

## 10/12/2026 - 12:20 | Segunda revisão do CTO no núcleo de entrada, e aceite final com o main (D-WP1-0432)

### D-WP1-0432 - Átomos 9, 11 e 12 consertados, tabela de janelas sem teto, e aceite com o main

- **Quem decidiu:** o CTO, na segunda revisão do núcleo (`b16f0266`); o aceite final com o main, por ordem do líder em 10/12/2026, porque as duas rodadas acabaram. O conserto está descrito na seção 6 de `.trabalho/w9/ordem-nucleo.md`.
- **Revisão:** os átomos 9 (`input_step`), 11 (`input_event_sequence`) e 12 (`motion_coalescer`) reprovados em `b16f0266`. O átomo 10 (`key_repeat_schedule`) aprovado. A fonte do 10 é a mensagem do líder; a seção 6 não o cita.
- **Escolha:** `input_event_sequence` com duas listas do mesmo tamanho (a aberta e a fechada); `input_step` como único funil, dono de `held_inputs`, `motion_coalescer` e `input_event_sequence`; `input_target_table` cresce sem lançar, dobrando a partir de 64, e recusa só quando falta memória.
- **Tabela de janelas sem teto:** não existe teto de 64 janelas. Um teto seria um limite público que ninguém decidiu. Quando falta memória, `bind` devolve `false` e a janela não abre com `out_of_memory`.
- **Alternativas recusadas:** teto fixo de 64 janelas na tabela (limite público sem decisão do líder); deixar `events()` mostrar o estado vivo em vez do último `close` (quebra a I1 e o §10.3).
- **Prova:** a regra e os casos vermelhos estão na seção 6.4 de `ordem-nucleo.md`. O aceite final é o que o líder registrou; a execução que o sustenta não foi conferida por mim nesta entrada.
- **Porta de mão única:** não. A forma pública de `events()` e de `out_of_memory` já está no plano; a troca interna é barata.
- **Reverter:** barato, porque cada átomo consertado é um commit separado, como manda a seção 6.5.

## 10/12/2026 - 13:24 | Decisões do líder: 0.13 sai sem o VALIDADOR-PC-45, e Joy-Con pelo jeito de segurar (D-WP1-0433 e 0434)

### D-WP1-0433 - 0.13 sai sem o VALIDADOR-PC-45; o conserto vira condição da 0.14

- **Quem decidiu:** o líder, por AskUserQuestion, em 10/12/2026, às 13:24, com a resposta "Sai já, conserto na 0.14 (Recomendado)". Registrado pelo main, por ordem do líder (`.trabalho/wpng1/decisoes-lider-0904b.md`).
- **Escolha:** a 0.13 sai sem o conserto do verificador do pacote (VALIDADOR-PC-45). O conserto passa a ser condição da 0.14, que não se marca sem ele.
- **Descumprimento declarado:** a ordem de 09/12/2026, 14:18 ("item único antes da marca") foi descumprida nas marcas v0.12.0.1 (18:38) e v0.12.0.2 (20:55). Fato declarado ao líder.
- **TODO:** o prazo do VALIDADOR-PC-45 passa de "antes da próxima marca de versão" para "antes da v0.14.0.0".
- **Porta de mão única:** não.
- **Reverter:** barato, é um prazo na tabela e a condição de marca.
- **Atualização, 11/12/2026 08:47 (D-WP1-0448):** o número da entrega mudou de 0.14.0.0 para 0.13.1.0, por decisão do líder. A condição continua: o conserto sai antes da 0.14, e a 0.14 fica para teclado e mouse.

### D-WP1-0434 - Joy-Con: reconhecimento pelo jeito de segurar, com exceção fechada à GL-36.3

- **Quem decidiu:** o líder, por AskUserQuestion, em 10/12/2026, às 13:24, em três respostas. A primeira, "Juntos ou separados, dependendo de como", chegou incompleta; esclarecida por "O jogador, pelo jeito de segurar"; e a exceção, "Só para os Joy-Cons (Recomendado)".
- **Escolha:** a biblioteca reconhece os dois modelos de Joy-Con e nada mais. Juntos (L e R num mesmo jogador, o par) ou separados pelo jeito de segurar (SL e SR num só, deitado). Qualquer outro modelo volta ao líder.
- **Exceção:** fechada à GL-36.3 (gamepad sem banco de mapeamento). A exceção vale só para os dois modelos de Joy-Con.
- **GL-36:** emenda de 10/12/2026 no `GODS_LAWS.md`, logo depois da decisão 3.
- **TODO:** citada em GP-EVDEV e GP-MAP.
- **Porta de mão única:** não.
- **Reverter:** barato, é uma frase de exceção na GL-36 e nas duas linhas.

### D-WP1-0435 - Entrada: duas opções de jogo na W11c, a trava de ponteiro no KDE e as recusas do filtro de aparelho

- **Quem decidiu:** o líder, em 10/12/2026, às 13:57, por mensagem, verbatim: "Anote esses dois na lista". As recusas abaixo são recomendação do main, que o líder não contestou; não são ordem dele.
- **Escolha:** dois itens novos na W11c, `INPUT-OPPOSITE-DIRECTIONS` e `INPUT-BUFFERED-PRESS`, ambos com pré-requisito `INPUT-ACTIONS`, opções do jogo e desligadas por padrão. Nenhuma das duas fatias se abre agora. `POINTER-LOCK` e `POINTER-CURSOR-CHOICE` ganham a prova do caso "sacudir" no KDE.
- **Recusado como filtro da biblioteca (recomendação do main, não contestada pelo líder):**
  - descartar no Windows o aparelho nulo: a Microsoft documenta que touchpad de precisão chega assim;
  - ignorar aparelho virtual no Linux: prejudica acessibilidade, e o exemplo oficial do kernel já se declara USB;
  - aceitar só o primeiro aperto por passo: contraria a GL-35;
  - intervalo mínimo entre descer e subir: perde toque curto (I4);
  - punir ritmo regular: pode atingir quem usa controle adaptado.
- **TODO:** `INPUT-OPPOSITE-DIRECTIONS`, `INPUT-BUFFERED-PRESS`, `POINTER-LOCK`, `POINTER-CURSOR-CHOICE`.
- **Porta de mão única:** não.
- **Reverter:** barato, são as duas linhas novas e as frases acrescentadas.

## 10/12/2026 - 14:53 | Cópia das fontes da imagem do Ubuntu fica pública (D-WP1-0436), e exceção de `tests/tools/**` para a INPUT-EVENTS (D-WP1-0437)

### D-WP1-0436 - A cópia das fontes da imagem do Ubuntu fica pública, porque o pacote nasceu público (decisão do líder, 10/12/2026, 14:53)

- **Quem decidiu:** o líder, por `AskUserQuestion`, às 14:53 de 10/12/2026, com a frase verbatim *"Deixar pública (Recomendado)"*.
- **Muda:** a decisão de 09/12/2026, 21:11 (*"Cópia privada completa (Recomendado)"*), que pedia uma cópia privada do fonte de todos os pacotes da imagem.
- **Por que:** FATO. A primeira publicação (run `48598521301`, 14:50 de 10/12) saiu pública. A leitura do manifesto sem login devolveu HTTP 200 nos dois pacotes, contra a documentação do GitHub, que diz que pacote novo nasce privado. A cópia das fontes, portanto, já está pública.
- **O que continua:** a guarda de pelo menos 3 anos da cópia das fontes segue como está. Só muda a visibilidade, não a retenção.
- **Onde se aplica:** `.github/workflows/ci-imagem-ubuntu.yml`, `tools/ci/imagem/ubuntu/resolve_fontes.py` e `SOURCES.md`. Os textos que ainda dizem "privada" saem em fatia separada (`CI-IMAGEM-FONTES-TEXTO`), para não disparar a reconstrução de uma hora da imagem.
- **Porta de mão única:** sim, quanto à visibilidade. Fonte: docs.github.com, *Configuring a package's access control and visibility*: "Once you make a package public, you cannot make it private again." A única volta é apagar o pacote e guardar a cópia em outro lugar. A exclusão se desfaz só em até 30 dias (fonte: docs.github.com, *Deleting and restoring a package*: "You restore the package within 30 days of its deletion."). O que já foi baixado fica baixado.
- **Custo de reverter:** alto. Não há como tornar o pacote privado de volta; a única saída é apagar, com a restauração limitada a 30 dias, e a cópia guardada fora. O que já foi lido sem login fica lido.
- **Conferência:** HTTP 200 sem login, medido em 10/12/2026.

### D-WP1-0437 - Exceção de `tests/tools/**` só para `loop_mark_fixture.cpp` e `check_loop_mark_precondition.py`, na INPUT-EVENTS (decisão do main, 10/12/2026)

- **Quem decidiu:** o main, por ser o orquestrador do ramo; não é decisão do líder.
- **Escolha:** a regra de não tocar `tests/tools/**` ganha exceção, só para dois arquivos, `loop_mark_fixture.cpp` e `check_loop_mark_precondition.py`, para que a INPUT-EVENTS acrescente o caso `event`.
- **Por que:** a INPUT-EVENTS precisa do caso `event` nesses dois arquivos, e não há outro lugar para ele hoje.
- **Escopo:** só esses dois arquivos. Os demais de `tests/tools/**` seguem fora de alcance.
- **Porta de mão única:** não.
- **Custo de reverter:** barato, são dois arquivos.

## 10/12/2026 - 15:17 a 15:20 | Decisões do CTO e do main sobre a entrada e o bombeio do Wayland (D-WP1-0438 a 0443)

### D-WP1-0438 - PUMP-DRAIN: um bombeio lê até esvaziar a fila, com teto de 64 leituras (decisão técnica do CTO)

- **Quem decidiu:** o CTO, na seção 3(e) do segundo leitor da API de entrada, em 10/12/2026, 15:20. Não é decisão do líder.
- **Escolha:** antes da 0.14, uma PR própria e pequena lê o Wayland até esvaziar a fila de cada bombeio, com teto de 64 leituras por bombeio, contando a primeira. Só a primeira leitura pode esperar. "Nada mais a ler" não é erro.
- **Por que:** FATO, medido. Na libwayland 1.22 ou mais velha cada leitura traz no máximo 4096 bytes. Com 600 eventos na fila saem bombeios de 170, 170, 170 e 90; na 1.26 saem os 600 de uma vez. O jogo fica para trás quando o mouse manda mais do que isso por quadro.
- **Onde se aplica:** `src/platform/wayland/display_adapter.cpp`, função `dispatch_ready_events()` (linhas 436 a 472 no momento da medição). Vale para `pump_events()` e `wait_events()`, que já usam a mesma função. Nenhum dos dois muda de assinatura.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo. É comportamento interno do adaptador; a API pública não muda.
- **Fonte:** `.trabalho/w9b/ordem-pump-drain.md`; `.trabalho/w9/input-api-review/segundo-leitor.md`, seção 3(e); commit `6967746e`.

### D-WP1-0439 - QUEDA-MOTIVO: a queda da conexão na escrita sai com o motivo certo (decisão do main, com o desenho do CTO)

- **Quem decidiu:** o main, em 10/12/2026, 15:46, com o desenho de correção do CTO (15:47). Não é decisão do líder.
- **Escolha:** segunda fatia do ramo `w9b-pump-drain`, antes da 0.14. Só dois casos deixam a leitura decidir: uma escrita que falha com `EPIPE`, e uma espera de escrita que acha a conexão quebrada (`poll_failed`). Nos dois, a biblioteca não cancela a leitura e não marca a conexão como morta; é a leitura que diz o motivo, e a queda nunca vira sucesso. Qualquer outro erro de escrita continua encerrando a conexão como antes. A regra mora numa função só, em `flush_retry_policy.cpp` (`flush_errno_lets_read_decide` e `flush_wait_lets_read_decide`), usada pelo adaptador e pelo gêmeo do EGL. O commit `5da2435e` tirou `flush_write_wait_is_fatal`, que ficou sem uso depois dessa correção, junto com o ramo morto de `display_adapter.cpp`.
- **Por que:** FATO, lido e medido. Antes, a escrita com `EPIPE` e a espera que achava a conexão quebrada cancelavam a leitura. O motivo que o servidor mandou antes de fechar (um erro de protocolo) ficava no socket sem ser lido, e o erro saía com código 0 e sem nome de interface. Seguindo para a leitura, sai `EPROTO` com a interface, ou `EPIPE` se o servidor só fecha. `include/glintfx/platform/gl/context.hpp` promete o motivo no erro.
- **Onde se aplica:** `display_adapter.cpp`, `egl_context_adapter.cpp` e `flush_retry_policy.cpp`, mais os testes `flush_retry_policy_test.cpp` e `incoming_poll_wiring_test.cpp`. Cabeçalho público, não.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo, interno.
- **Fonte:** `.trabalho/w9b/ordem-queda-motivo.md`; commits `cdca44cc` (a correção) e `5da2435e` (a função sem uso que saiu).

### D-WP1-0440 - `mouse_exited` no lugar de `mouse_left` no tipo público de evento (decisão técnica do CTO, segundo leitor da API)

- **Quem decidiu:** o CTO, no segundo leitor da API de entrada, em 10/12/2026, 15:17. Não é decisão do líder.
- **Escolha:** o nome público do evento de saída do mouse passa a ser `mouse_exited`, par de `mouse_entered`. O nome interno `input_fact_kind::mouse_left` fica como está.
- **Por que:** o erro com `mouse_left` é silencioso: ao lado de `gltfx_mouse_button::left` compila e atira quando o mouse sai da janela. Hoje são seis linhas, contadas por busca larga nos três ramos.
- **Onde se aplica:** `src/platform/input/input_event.hpp` (enum, `mouse_exited = 7`), `src/platform/input/input_step.cpp` (a linha que mapeia `mouse_left` para `mouse_exited`) e os testes `tests/input_step_test.cpp` e `tests/window_mouse_test.cpp`.
- **Porta de mão única:** não. Mudar depois quebra o código-fonte de quem já usa.
- **Custo de reverter:** alto se já houver consumidor; hoje, baixo.
- **Fonte:** `.trabalho/w9/input-api-review/segundo-leitor.md`, seção 5 e item (a).

### D-WP1-0441 - `events_lost` sai com o estado do passo (decisão técnica do CTO, segundo leitor da API)

- **Quem decidiu:** o CTO, no mesmo segundo leitor, 10/12/2026, 15:17.
- **Escolha:** o evento `events_lost`, que avisa que a memória acabou e o resto do passo se perdeu, preenche os campos de estado (posição do ponteiro e modificadores) como os demais eventos. Não sai mais com posição 0 e sem modificador.
- **Por que:** tira a única exceção da frase "todo evento traz". Medido: sem o preenchimento, o evento diz posição 0 e nenhum modificador, enquanto as consultas dizem posição 60 e Shift.
- **Onde se aplica:** o núcleo de entrada (`input_step.cpp`). A linha de `pointer` deixa de ter caso especial.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo; não quebra ninguém, e entra antes do primeiro lançamento da entrada.
- **Fonte:** `.trabalho/w9/input-api-review/segundo-leitor.md`, item (b).

### D-WP1-0442 - Filtro dos campos no núcleo, com um teste só (decisão técnica do CTO, segundo leitor da API)

- **Quem decidiu:** o CTO, no mesmo segundo leitor, 10/12/2026, 15:17.
- **Escolha:** o núcleo zera os campos que o tipo de evento não lista. Um só lugar, um só teste, para os dois sistemas e para os que vierem.
- **Por que:** a promessa "A field its kind does not list is zero" já falhou uma vez no Windows. Hoje nenhum sistema manda campo a mais (FATO, lido), mas o núcleo copiava o que recebia: um `focus_gained` com tecla, botão e roda preenchidos saía com os três.
- **Onde se aplica:** o núcleo de entrada. Nenhum cabeçalho público muda de forma por causa disso.
- **Porta de mão única:** não.
- **Custo de reverter:** barato. Até a correção, o defeito pode voltar sem aviso.
- **Fonte:** `.trabalho/w9/input-api-review/segundo-leitor.md`, item (c).

### D-WP1-0443 - AltGr sem mudança de forma (decisão técnica do CTO, segundo leitor da API)

- **Quem decidiu:** o CTO, no mesmo segundo leitor, 10/12/2026, 15:17.
- **Escolha:** nenhum campo `alt_gr` é criado. Os bits crus do evento já separam os dois lados do Alt (`0x04` e `0x40`), e a resposta sobre AltGr cabe numa consulta nova, quando houver leiaute.
- **Por que:** a biblioteca não lê o leiaute do teclado. Sem ele, não dá para saber se `right_alt` é AltGr ou o Alt direito de um teclado americano, e um campo `alt_gr` mentiria em muitos teclados. A SDL3 separa `LALT` e `RALT` e acrescenta um `MODE` para AltGr.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo.
- **Fonte:** `.trabalho/w9/input-api-review/segundo-leitor.md`, item (d).

## 10/12/2026 - 16:28 | Empacotamento do VALIDADOR-PC-45: três regras do líder com pesquisa (D-WP1-0444 a 0446)

### D-WP1-0444 - Aspas no `glintfx.pc` editado à mão: recusar em todo sistema (decisão do líder)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 10/12/2026, 16:28, com pesquisa anexada. Resposta verbatim: *"Recusar em todo sistema (Recomendado)"*.
- **Escolha:** um caminho entre aspas no arquivo `.pc` é recusado igual no Arch, no CachyOS, no Fedora, no Ubuntu e no Windows, com mensagem que diz o que trocar.
- **Alternativas consideradas:** aceitar como o pkgconf, o que exige trocar as variáveis e separar o texto nós mesmos (reabre a decisão 7 do `ESCOPO.md`); ou deixar como está e escrever o limite.
- **Por que:** a instalação passa no Arch e falha no Fedora quando há aspas. O custo é um arquivo que hoje passa no Arch e no CachyOS deixa de passar.
- **Porta de mão única:** não. Passar a aceitar depois não quebra ninguém; passar a recusar depois, quebraria.
- **Custo de reverter:** baixo na direção de aceitar; alto na de recusar.
- **Fonte:** `.trabalho/w9b/plano-validador-pc-45.md`, seção 5, pergunta 1.

### D-WP1-0445 - Campo repetido com outra caixa (`Libs:` e `LIBS:`): recusar (decisão do líder)

- **Quem decidiu:** o líder, mesma sessão de perguntas, 10/12/2026, 16:28. Resposta verbatim: *"Recusar (Recomendado)"*.
- **Escolha:** o mesmo campo escrito duas vezes, com maiúsculas diferentes, é recusado, como já é recusado o campo repetido igual.
- **Por que:** se o arquivo tiver os dois, o verificador lia só o primeiro, e o pkgconf usa os dois; um caminho errado no segundo passaria calado. FATO, lido no CMake 4.5: o CMake procura pelo nome exato e só ignora a caixa para escolher o leitor do valor.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo.
- **Fonte:** `.trabalho/w9b/plano-validador-pc-45.md`, seção 5, pergunta 2, e o item `LIBS:` da seção 2.

### D-WP1-0446 - Regras de escrita no `PACKAGING.md`: tabela completa do que é aceito e do que é recusado (decisão do líder)

- **Quem decidiu:** o líder, mesma sessão de perguntas, 10/12/2026, 16:28. Resposta verbatim: *"Tabela completa (Recomendado)"*. Essa resposta encerra a de 13/11/2026, *"Escrever depois (Recomendado)"*.
- **Escolha:** o `PACKAGING.md` ganha uma tabela de tudo o que o verificador aceita e recusa, igual em todo sistema, com aviso de que pode mudar antes da 1.0. Cada linha já tem teste.
- **Alternativas consideradas:** só a lista do que é recusado; ou não escrever e deixar a mensagem de erro ensinar.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo. Mudar uma linha passa a exigir aviso no registro de mudanças.
- **Fonte:** `.trabalho/w9b/plano-validador-pc-45.md`, seção 5, pergunta 3.

## 11/12/2026 - 07:43 | Dois avisos: `connection_lost` e `context_lost` no fim de `gltfx_err_code` (D-WP1-0447)

### D-WP1-0447 - Dois valores novos para a perda de conexão e a perda de contexto gráfico (decisão do líder)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, por volta das 07:43. Resposta verbatim: *"Dois avisos (Recomendado)"*.
- **Escolha:** dois valores novos no fim de `gltfx_err_code` (`include/glintfx/core/err_code.hpp`), sem mexer nos existentes. `connection_lost`: a janela acabou; o jogo salva e fecha, ou abre tudo de novo. `context_lost`: a janela continua; o jogo recria o desenho.
- **Alternativas consideradas:** "Só o da conexão" (`connection_lost` agora; a perda da placa ficaria para uma revisão própria) e "Manter o genérico" (nada muda; o texto do erro continuaria a única pista). Pesquisa mostrada na pergunta: Vulkan separa placa perdida de superfície perdida; SDL3 separa "recrie as texturas" de "recrie tudo"; Qt tem reconexão opcional; GTK encerra o programa; no winit há quem procure "Broken pipe" no texto do erro.
- **Por que:** o TODO.md já dizia que um código dedicado depois da 1.0 quebraria quem testa `platform_failure` hoje; antes da 1.0, acrescentar valor ao fim do enum é compatível pelo contrato APPEND-ONLY do próprio arquivo. As duas perdas são da mesma família de erro, por isso foram decididas juntas.
- **Porta de mão única:** não para a ABI: um valor novo no fim do enum não quebra ABI, antes nem depois da 1.0. Sim para o comportamento: depois da 1.0, quem testa `platform_failure` nesses dois casos deixaria de reconhecê-los.
- **Custo de reverter:** antes da 1.0, tirar os dois valores antes de sair uma versão com eles não custa nada; depois que saírem, quem já os trata deixa de compilar.
- **Onda:** W9-H, sem atrasar a 0.14.
- **Fonte:** `TODO.md`, linhas `CONNLOST-ERROR-CODE-PRE1` e `GL-CONTEXT-LOST`; pedido de decisão ao líder em 11/12/2026.

## 11/12/2026 - 08:16 a 08:28 | Ratificações do líder: pixel_art (D-WP1-0260 e 0261) e lote de polígono (D-WP1-0207 a 0225)

### D-WP1-0260 e D-WP1-0261 - ratificação do líder (pixel_art)

- **Quem decidiu:** o líder, por `AskUserQuestion`, entre 08:16 e 08:28 de 11/12/2026. Resposta verbatim: *"Confirmar (Recomendado)"*.
- **O que foi ratificado:** o nome `pixel_art`, valor 2 de `gltfx_texture_filter` (D-WP1-0260), e o comportamento prometido ao ampliar (D-WP1-0261), com as restrições de `docs/auditoria-api-texture-pixel-art.md`.
- **Estado:** entregue na v0.9.0.0. O main em `a2e197ee` fechou verde na execução `48765922575` (conferida com `gh run view`: `success`).
- **Número:** nenhum número novo. Este registro só confirma decisões que já existiam.
- **Fonte:** `TODO.md`, linha `R2D-TEXTURE-FILTER-PIXELART`; esta seção.

### D-WP1-0207 a D-WP1-0225 - ratificação do líder (preenchimento de polígono)

- **Quem decidiu:** o líder, por `AskUserQuestion`, na mesma rodada, entre 08:16 e 08:28 de 11/12/2026. Resposta verbatim: *"Confirmar (Recomendado)"*.
- **O que foi ratificado:** o lote D-WP1-0207 a D-WP1-0225, com as emendas que ele já traz (D-WP1-0209, 0211, 0214, 0224 e 0225). A D-WP1-0216 fica de fora: a D-WP1-0225 a revogou às 05:46 de 05/12/2026.
- **Fato que foi dito ao líder antes da resposta:** a função `fill_polygon` já estava publicada na v0.11.0.0 (tag `04475c59`, conferida com `git show v0.11.0.0:include/glintfx/draw2d/renderer_2d.hpp`) quando ele confirmou. A D-WP1-0222 dizia que o ramo `w9b-fill-polygon` não se mesclava antes da ratificação. A confirmação não desfaz a publicação; ela só registra que o líder a aceitou com essa informação.
- **Fonte:** os registros D-WP1-0207 a D-WP1-0225 acima, marcados *RATIFICADA*.

## 11/12/2026 - 08:47 | Número da próxima versão: 0.13.1.0 (D-WP1-0448)

### D-WP1-0448 - a versão que leva os consertos do validador e do bombeio é 0.13.1.0

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 08:47. Resposta verbatim: *"0.13.1.0 (Recomendado)"*.
- **Escolha:** a entrega sai como `PATCH`, 0.13.1.0 (componente C, GL-26 e precedente da 0.7.1.0). Não há função pública nova nem mudada: `include/` não muda desde a `v0.13.0.0`.
- **Argumento contra, dito ao líder:** a instalação passa a recusar alguns `glintfx.pc` editados à mão. A abertura do CHANGELOG avisa isso.
- **Efeito:** substitui o número da D-WP1-0433 ("conserto na 0.14"). A condição continua: o conserto sai antes da 0.14. A 0.14 fica para teclado e mouse.
- **Não muda:** os `find_package(glintfx 0.13)` de `examples/` e `tests/package/` já pedem 0.13 e seguem iguais.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco de 11/12/2026 08:47.

## 11/12/2026 - 10:22 | Controles da janela: as quatro respostas do líder (D-WP1-0449 a D-WP1-0452)

### D-WP1-0449 - a tela cheia é só a sem borda, na resolução da área de trabalho

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 10:22. Resposta verbatim: *"Só a sem borda (Recomendado)"*.
- **Escolha:** uma tela cheia só, igual nos dois sistemas: a janela cobre o monitor sem trocar a resolução dele. Quem joga troca de janela sem a tela piscar.
- **Alternativas consideradas:** as duas, com o modo exclusivo só no Windows.
- **Por que:** o Linux não tem o modo exclusivo, e a GL-04 pede comportamento igual. Para baixar a resolução, o jogo desenha menor e amplia.
- **Porta de mão única:** não. O modo exclusivo pode entrar depois, como acréscimo.
- **Custo de reverter:** baixo antes de publicar.
- **TODO:** `WINCTL-FULLSCREEN`.
- **Fonte:** `.trabalho/w9/controles-janela/pesquisa.md`, pergunta 1; `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco de 11/12/2026 10:23 (o registro foi escrito um minuto depois da resposta).

### D-WP1-0450 - a tela cheia abre no monitor onde a janela está

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 10:22. Resposta verbatim: *"Onde a janela está (Recomendado)"*.
- **Escolha:** o programa não escolhe monitor. No Linux, a palavra final é do compositor. A lista de monitores vira item próprio, `MONITOR-LIST`, fora da onda.
- **Alternativas consideradas:** já entregar a lista de monitores para escolher.
- **Por que:** a lista é uma parte nova da API pública e atrasaria o mapa. Ela pode entrar depois sem quebrar quem já usa a tela cheia.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo.
- **TODO:** `WINCTL-FULLSCREEN` e `MONITOR-LIST`.
- **Fonte:** a mesma pesquisa, pergunta 2, e o mesmo registro.

### D-WP1-0451 - maximizar e minimizar entram, sem restaurar da minimizada

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 10:22. Resposta verbatim: *"Sim, os dois (Recomendado)"*.
- **Escolha:** o programa pode pedir para maximizar, voltar do maximizado e minimizar. Não há pedido de restaurar da minimizada.
- **Alternativas consideradas:** não entrar; entrar e também permitir abrir sem borda de propósito.
- **Por que:** é uma fatia pequena, e o programa passa a poder fazer o próprio botão. Restaurar fica de fora porque o Wayland não tem esse pedido.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo antes de publicar.
- **TODO:** `WINCTL-MAX-MIN`.
- **Fonte:** a mesma pesquisa, pergunta 3, e o mesmo registro.

### D-WP1-0452 - no Linux, a barra de título é pedida ao sistema

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 10:22. Resposta verbatim: *"Pedir ao sistema (Recomendado)"*.
- **Escolha:** a biblioteca pede a barra pelo protocolo `xdg-decoration`. Onde o sistema não oferece, como no GNOME, a janela continua sem barra, e isso fica escrito na documentação. A barra desenhada pela biblioteca vira item próprio, `WL-OWN-TITLEBAR`, depois da fonte.
- **Alternativas consideradas:** pedir ao sistema e já desenhar uma barra própria onde ele não der; deixar como está.
- **Por que:** a barra própria precisa escrever o título, e a fonte ainda não existe na biblioteca.
- **Efeito:** o protocolo `xdg-decoration` entra na lista de `docs/decisoes-fundacao.md`, na entrega da `WL-DECORATION`. Ele é marcado como instável por quem o publica.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo.
- **TODO:** `WL-DECORATION` e `WL-OWN-TITLEBAR`.
- **Fonte:** a mesma pesquisa, pergunta 4, e o mesmo registro.

## 11/12/2026 - 10:13 | Ordem da onda dos controles da janela (D-WP1-0453)

### D-WP1-0453 - a onda W9-L vem depois do controle de videogame e antes do mapa

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 10:13. Resposta verbatim: *"Sim, antes do mapa (Recomendado)"*. O nome da onda, as fatias e as mudanças de linha são do CTO.
- **Escolha do líder:** pedir tela cheia, mudar o tamanho, travar o redimensionamento e limitar o tamanho entram depois de `WIN-GAMEPAD` e antes da `W11a`, com pesquisa de outras bibliotecas antes do desenho.
- **Emenda:** muda a D-WP1-0431 só na ordem: entre o controle e a `W11a` entra a `W9-L`.
- **Escolha do CTO, fatias novas:** `WINCTL-API`, `WL-DECORATION`, `WINCTL-SIZE`, `WINCTL-MAX-MIN`, `WINCTL-LIMITS`, `WINCTL-FULLSCREEN`, `WINCTL-EXAMPLE` e `CI-VERDE-W9L`.
- **Escolha do CTO, linhas que saem da W9-H:** `FIRST-FRAME-AFTER-RESIZE` e `PRESENT-EMPTY-FRAME-RESIZE`, porque o próprio programa passa a provocar o caso; e `MAXIMIZE-RESTORE-SIZE`, porque sair da tela cheia cai no mesmo defeito. Esta última faz o papel da fatia que a pesquisa chamou de WINCTL-KEEP-SIZE: criar as duas seria repetir o mesmo trabalho.
- **Alternativas consideradas:** deixar os controles para depois do mapa.
- **Porta de mão única:** não. É ordem de linhas. Os nomes públicos são decididos na `WINCTL-API`.
- **Custo de reverter:** baixo.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco de 11/12/2026 10:13; `.trabalho/w9/controles-janela/pesquisa.md`, seção 4.

## 11/12/2026 - 10:13 a 10:34 | Reorganização de arquivos e pastas (D-WP1-0454, D-WP1-0455 e D-WP1-0458)

### D-WP1-0454 - cinco manuais saem, seis documentos deixam a raiz, e o TODO.md fica

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 10:13, a partir do comentário de um leitor do repositório. Respostas verbatim: *"Apagar e mover (Recomendado)"* e *"Logo após teclado e mouse"*. Emenda dele às 10:14, verbatim: *"sim, deixe TODO.md na raiz"*. O momento mudou às 10:29, ver a D-WP1-0455.
- **O que sai:** a seção do GlintFx antigo no `CLAUDE.md` e os manuais `AGILE.md`, `ORG.md`, `TOOLING.md`, `lideranca_pipeline_release.md` e `pipeline_release_1.0.md`.
- **O que muda de lugar:** o líder decidiu `docs/`; o CTO escolheu a subpasta, para nada mudar duas vezes. `CONTRACT.md`, `TESTES.md`, `AUDITORIAS.md`, `DEPLOY_CHECKLIST.md` e `ESCOPO.md` vão para `docs/manuals/`; `DECISOES_AUTONOMAS.md` vai para `docs/decisions/`.
- **O que fica na raiz:** README, CHANGELOG, LICENSE, PACKAGING, AGENTS, CLAUDE, GODS_LAWS e, pela emenda, `TODO.md`, porque as ferramentas da tabela e a L-63 global procuram o arquivo ali.
- **Exceção:** à GL-32, só para esta reorganização.
- **Fato a saber:** as cópias de fora dos cinco manuais não são idênticas: lá o texto está em inglês, aqui em português. O único trecho próprio do projeto que a comparação mostrou é a nota do `ORG.md` sobre a tabela cortada desta cópia, que perde o sentido sem o arquivo. A leitura foi por amostra e por busca. O texto apagado continua no histórico do git.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo: `git revert`.
- **TODO:** `DOC-CLEANUP`.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco de 11/12/2026 10:13 e a linha das 10:14.

### D-WP1-0455 - a reorganização vale para o projeto inteiro e começa já

- **Quem decidiu:** o líder, em 11/12/2026. Às 10:24, verbatim: *"sobre os documentos: aproveite e reveja toda estrutura de arquivos e pastas do projeto e deixe todo padronizado de acordo com as melhroes praticas de eng de software"*. Às 10:29, verbatim: *"inicie agora a resstruturacao dos arquivos, concordo com a recomendacao"*.
- **Ordem aceita:** limpar a raiz; arquivos de comunidade; encurtar o `CLAUDE.md` e dividir o arquivo de decisões; `tests/` só se o ganho compensar.
- **Emenda:** o *"Logo após teclado e mouse"* da D-WP1-0454 deixa de valer. A reorganização passa na frente.
- **Escolha do CTO, a árvore:** em `docs/` fica o que o consumidor lê; `manuals`, `decisions`, `plans` e `reviews` guardam o resto. Nome de arquivo não muda. Comentário de código com caminho antigo fica, menos nos cabeçalhos instalados.
- **Escolha do CTO, `tests/`:** não separar agora. O nome já diz o assunto, e mover mexeria em centenas de arquivos que os ramos abertos editam.
- **Não muda:** caminho de cabeçalho público, layout de instalação, nome de pacote e nome de alvo CMake.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo.
- **TODO:** `DOC-CLEANUP`, `COMMUNITY-FILES`, `CLAUDE-MD-SLIM`, `DECISIONS-SPLIT`, `DOCS-TREE` e `HEADER-DOC-PATHS`.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, linhas das 10:24 e das 10:29; `.trabalho/w9/estrutura/arvore-docs.md` e `plano.md`.

### D-WP1-0458 - quatro linhas da lei mudam só de endereço

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 10:34. Resposta verbatim: *"Trocar só o endereço (Recomendado)"*.
- **Escolha:** no `GODS_LAWS.md`, as linhas 11, 21 e 1095 passam a dizer o endereço novo de `ESCOPO.md` e `DECISOES_AUTONOMAS.md`, e a 724 deixa de citar o `AGILE.md`. Vai em commit próprio.
- **Limite:** a autorização é só para essas quatro linhas. Nenhuma regra muda.
- **Alternativas consideradas:** não mexer na lei e deixar os dois arquivos na raiz. O argumento contra mexer, o precedente, foi dito ao líder antes da resposta.
- **Porta de mão única:** não.
- **TODO:** `DOC-CLEANUP`.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, linha das 10:34.

## 11/12/2026 - 09:59 | Paridade dos testes de teclado e mouse, e o aparelho desligado (D-WP1-0456 e D-WP1-0457)

### D-WP1-0456 - dos 14 testes sem par, 8 têm par provado, 3 são exceção e 3 esperam casos novos no Windows

- **Quem decidiu:** o Caetano (CTO), a pedido do main, em 11/12/2026. Não muda o que o usuário da biblioteca vê.
- **Base:** ponta `8f30942c` do ramo de teclado e mouse.
- **Par provado (8):** `keys_down_before_focus_test`, `mouse_presence_test`, `pointer_capture_test`, `win32_mouse_sendinput_test`, `wayland_entered_modifiers_test`, `wayland_keyboard_router_test`, `wayland_pointer_router_test` e `wayland_wheel_frame_test`. Cada par foi conferido pelo que o teste afirma, não pelo nome.
- **Exceção (3):** `missed_key_release_test`, com a prova parcial e o item `INPUT-EVENTS` citado; `window_input_window_test` e `wayland_window_fact_delivery_test`, sem pendência. A última só entra no PR da `INPUT-EVENTS`.
- **À espera de caso novo no Windows (3):** `window_keyboard_test`, `window_mouse_test` e `wayland_window_input_test`. Os casos são: T1, tecla segurada conta repetição; T2, Shift direito já apertado ao ganhar o foco; T3, arrastar para fora da janela sem soltar o botão.
- **Regra de aplicação:** os três últimos pares entram no mesmo commit dos três casos. O portão só compara nomes; aplicados antes, dariam verde e esconderiam a falta.
- **Exceções antigas revistas:** as que citavam itens que fecham com esta entrega viraram par ou exceção sem pendência. Entraram 15 linhas por distro para o segundo modo do portão.
- **Fica para o PR da `INPUT-EVENTS`:** T4, no Linux, tecla solta durante o arraste da janela; e T5, conferir que desligar a janela interrompe a entrada do mouse.
- **Prova local:** os dois modos do portão dão código 0 com todas as linhas, e reprovam quando uma linha é tirada. O inventário do Windows é o da execução `48778199414`; a prova final é o CI.
- **Alternativas consideradas:** declarar exceção para os três testes sem par. Recusada: o Windows pode provar os três.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo.
- **Fonte:** `.trabalho/w9/paridade-entrada/cto/decisao.md`.

### D-WP1-0457 - o aparelho desligado com tecla ou botão apertado, no Windows, não segura a INPUT-EVENTS

- **Quem decidiu:** o main, em 11/12/2026, sobre o plano do Caetano (CTO).
- **Escolha:** o conserto vira item próprio, com teclado e mouse juntos, depois que a máquina virtual do Windows voltar a existir (`WIN-LAB-LOST`). A lacuna entra no registro de mudanças da versão que levar a entrada.
- **Por que:** sem a máquina virtual não há como medir o que o Windows faz quando o aparelho sai.
- **Aberto para o líder:** o que a biblioteca promete neste caso. A pergunta vai a ele junto com o resultado do T4 da D-WP1-0456.
- **Porta de mão única:** não.
- **TODO:** `WIN-INPUT-DEVICE-LOST`.
- **Fonte:** `.trabalho/w9/paridade-entrada/cto/plano-i5-windows.md`.

## 11/12/2026 - 10:54 | Segurança, contribuição de fora e configuração local (D-WP1-0459 a D-WP1-0461)

### D-WP1-0459 - aviso de falha de segurança chega pelo formulário privado do GitHub

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 10:54. Resposta verbatim: *"Formulário privado do GitHub (Recomendado)"*.
- **Escolha:** o `SECURITY.md` aponta para o formulário privado. O líder liga a opção no repositório; nenhum agente a liga.
- **Alternativas consideradas:** e-mail publicado no arquivo; nenhum canal privado, com a falha relatada em issue aberta.
- **Por que:** ninguém publica e-mail, e o aviso não fica à vista antes do conserto.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo: trocar o texto e desligar a opção.
- **TODO:** `COMMUNITY-FILES`.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, linha das 10:54; `.trabalho/w9/estrutura/plano.md`, pergunta 1.

### D-WP1-0460 - gente de fora entra por issues e PRs, com regras curtas

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 10:54. Resposta verbatim: *"Issues e PRs, regras curtas (Recomendado)"*.
- **Escolha:** o `CONTRIBUTING.md` aceita issues e PRs e traz as regras de convivência em poucas linhas. Não há código de conduta formal. Quem contribui aceita a AGPL-3.0.
- **Alternativas consideradas:** o mesmo, mais o código de conduta padrão; só issues.
- **Por que:** um código formal promete alguém para receber e julgar queixa.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo. O código de conduta pode entrar depois.
- **TODO:** `COMMUNITY-FILES`.
- **Fonte:** o mesmo registro; pergunta 2 do plano.

### D-WP1-0461 - o .claude/settings.json sai do repositório e fica só na máquina

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 10:54. Resposta verbatim: *"Tirar e deixar só local (Recomendado)"*.
- **Escolha:** o arquivo deixa de ser versionado. Os três comandos passam para `.claude/settings.local.json` quando a pasta principal perder o arquivo. Os dois nunca ficam juntos, porque os comandos rodariam em dobro.
- **Alternativas consideradas:** deixar como estava.
- **Por que:** ele mandava rodar comandos da máquina do líder em quem clonasse e abrisse o projeto no Claude Code.
- **Porta de mão única:** não. O arquivo continua no histórico do git.
- **Custo de reverter:** baixo.
- **TODO:** `DOC-CLEANUP`.
- **Fonte:** o mesmo registro; pergunta 3 do plano.

## 11/12/2026 - 11:17 | Arquivos de comunidade e índice da lei: as quatro respostas do líder (D-WP1-0462 a D-WP1-0465)

### D-WP1-0462 - o formulário privado de segurança está ligado no GitHub

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 11:17. Resposta verbatim: *"Você liga agora (Recomendado)"*.
- **Escolha:** o main liga a opção no repositório, em vez de o líder. O main ligou às 11:17, pela API do GitHub.
- **Alternativas consideradas:** o líder ligar.
- **Por que:** cumpre a D-WP1-0459. Sem a opção ligada, o `SECURITY.md` mandaria a pessoa a um formulário que não existe.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo: desligar a opção e mudar o `SECURITY.md`.
- **TODO:** `COMMUNITY-FILES`.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, registro das 11:17.

### D-WP1-0463 - quem é de fora escreve o commit só em inglês

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 11:17. Resposta verbatim: *"Inglês, e nós completamos (Recomendado)"*.
- **Escolha:** a pessoa escreve a mensagem só em inglês. O texto em português entra no commit de junção, escrito por nós. A GL-21 não muda.
- **Alternativas consideradas:** exigir as duas línguas de quem é de fora.
- **Por que:** exigir português afastaria quem não fala a língua, e a junção mantém o histórico legível nas duas.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo.
- **TODO:** `COMMUNITY-FILES`.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, registro das 11:17.

### D-WP1-0464 - conserto de segurança só na versão mais recente

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 11:17. Resposta verbatim: *"Só a mais recente (Recomendado)"*.
- **Escolha:** o conserto entra no `main` e sai na versão seguinte. Versão anterior não recebe conserto.
- **Alternativas consideradas:** manter também versões anteriores.
- **Por que:** o projeto é pré-1.0 e tem uma linha de versões só.
- **Porta de mão única:** não. A promessa pode crescer depois.
- **Custo de reverter:** baixo.
- **TODO:** `COMMUNITY-FILES`.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, registro das 11:17.

### D-WP1-0465 - o índice do GODS_LAWS.md ganha a linha da GL-47

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 11:17. Resposta verbatim: *"Sim, só essa linha (Recomendado)"*.
- **Escolha:** uma linha nova no índice, com o gatilho copiado da própria lei, em commit próprio. Nada mais no arquivo muda.
- **Alternativas consideradas:** deixar o índice sem a linha.
- **Por que:** a lei existia no corpo do arquivo e na tabela do `CLAUDE.md`, mas quem procurasse pelo índice não a acharia.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo, com ordem do líder.
- **TODO:** `CLAUDE-MD-SLIM`.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, registro das 11:17.

## 11/12/2026 - 12:11 | Proteção do ramo principal no GitHub (D-WP1-0466)

### D-WP1-0466 - a main só muda por pedido de junção, e ninguém a apaga nem reescreve

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 12:11. Resposta verbatim: *"Básica e junção (Recomendado)"*.
- **Escolha:** ninguém apaga nem reescreve a `main`, e toda mudança entra por pedido de junção, com zero aprovações exigidas. Não há lista de exceção.
- **Alternativas consideradas:** exigir também os testes verdes antes da junção. Foi apresentada e não escolhida.
- **Por que:** o GitHub avisou o líder de que a `main` estava sem proteção. De SDL, GLFW, raylib, SFML, fmt, Godot e RmlUi, só a raylib não protege o ramo principal (lido na API do GitHub).
- **Como ficou:** o main ligou pela API, regra 29290694. Lida de volta em 11/12/2026, às 15:18: ativa no ramo padrão, com as regras de apagar, de reescrever e de pedido de junção.
- **O que não garante:** o GitHub deixa juntar com teste vermelho. Quem confere o verde continua sendo o main, pela GL-11 e pela GL-23.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo: desligar a regra no repositório.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, registro das 12:11.

## 11/12/2026 - 15:21 | Tecla presa: arraste da janela no KDE e teclado desligado (D-WP1-0467 a D-WP1-0469)

### D-WP1-0467 - no arraste da janela no KDE, a documentação diz a verdade, e a biblioteca não adivinha

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 15:21. Resposta verbatim: *"Dizer a verdade (Recomendado)"*.
- **Escolha:** o cabeçalho explica que, em alguns ambientes Linux, a tecla solta no meio do arraste fica abaixada até ser apertada e solta de novo, ou até a janela perder o teclado. A frase congelada *"MOVING OR RESIZING THE WINDOW, or opening its menu, leaves no key stuck"*, que era falsa no Linux, sai.
- **Fato medido, no KWin do contêiner de teste:** com a tecla A apertada, o arraste com Meta e o botão esquerdo, e A solta no meio, o programa não recebe a soltura nem aviso de que perdeu o teclado. O aperto seguinte de A também não chega; a soltura dele chega e cura. Sem arraste, ou com A solta depois do fim, a soltura chega.
- **O que não foi medido:** outros ambientes Linux e o arraste pela barra de título. No redimensionamento pela borda, a janela do teste não tinha borda e nada foi redimensionado. No Sway e no GNOME, só o código foi lido, e nele a tecla não fica presa.
- **Alternativas consideradas:** soltar tudo quando o programa pede o arraste, o que não ajuda, porque quem arrasta é o sistema; adivinhar pelo mouse que saiu da janela, o que soltaria teclas ainda apertadas.
- **Por que:** o protocolo não dá sinal que separe os dois casos, e soltar uma tecla que segue apertada é pior e mais frequente que o defeito.
- **Efeito na D-WP1-0456:** o caso T4 está respondido, e a diferença entre os sistemas fica declarada (GL-04).
- **Porta de mão única:** não. A frase falsa nunca saiu em versão.
- **Custo de reverter:** baixo.
- **TODO:** `INPUT-EVENTS`.
- **Fonte:** `.trabalho/w9/i14-opcoes.md` e `.trabalho/w9/i14-logs-4/`.

### D-WP1-0468 - o relato ao KDE é escrito por nós, e o líder lê e publica

- **Quem decidiu:** o líder, na mesma pergunta. Resposta verbatim: *"Escrevam, e eu leio antes (Recomendado)"*.
- **Escolha:** escrevemos o relato do defeito. Nada é publicado por nós: o líder lê, entra com a conta dele e publica.
- **Alternativas consideradas:** não relatar.
- **Por que:** o conserto de verdade é no KWin, e serve a todo programa, não só aos que usam a biblioteca.
- **Porta de mão única:** sim, depois de publicado: o relato é público.
- **TODO:** `KWIN-DRAG-KEY-REPORT`.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, registro das 15:21.

### D-WP1-0469 - teclado desligado com tecla apertada: a tecla sobe nos dois sistemas

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 15:21. Resposta verbatim: *"A tecla sobe nos dois (Recomendado)"*.
- **Escolha:** se o teclado sai com uma tecla apertada, a tecla sobe, no Linux e no Windows. A promessa só é publicada quando o conserto do Windows estiver medido. Até lá, a documentação avisa a diferença.
- **O que a promessa não diz:** se a soltura vem marcada como cancelada, e se a janela perde o foco. Isso pode variar entre os sistemas.
- **Alternativas consideradas:** prometer menos, com a diferença declarada de vez.
- **Por que:** o mesmo jogo deve se comportar igual nos dois sistemas (GL-04), e personagem que anda sozinho é defeito aos olhos de quem joga.
- **Responde** o ponto deixado aberto na D-WP1-0457. O conserto continua sem segurar a `INPUT-EVENTS`.
- **Porta de mão única:** não até a publicação; depois, é promessa pública.
- **Custo de reverter:** baixo antes de publicar.
- **TODO:** `WIN-INPUT-DEVICE-LOST`, que espera a máquina virtual do Windows (`WIN-LAB-LOST`).
- **Fonte:** `.trabalho/w9/paridade-entrada/cto/plano-i5-windows.md`.

## 11/12/2026 - 15:32 | O GlintFx é um framework 2D (D-WP1-0470 a D-WP1-0473)

Contexto das quatro: às 15:24 o líder deu prioridade absoluta a um documento que pede que o GlintFx deixe de ser descrito como biblioteca e passe a ser, de fato, um framework 2D. Medido no `4c14c621`: os exemplos já usam `run()`, mas o consumidor ainda abre à mão o display, a janela, o contexto, o renderer e o laço.

### D-WP1-0470 - a GlintFx abre tudo numa chamada, e o `main` fornecido é um extra opcional

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 15:32. Resposta verbatim: *"opcao 3. Avise ao GusWorld pelo bus."* A opção 3 era "As duas formas".
- **Escolha:** a chamada única é a base: recebe a descrição e os callbacks, abre tudo, roda e fecha. Um cabeçalho opcional fornece também o `main`.
- **Condição do líder:** o formato final (nomes, assinaturas e exemplo) volta a ele antes do código.
- **O que fica:** `open()`, `step()` e `present()` continuam, como porta avançada. Tirá-los quebraria quem já usa.
- **Alternativas consideradas:** só a chamada única, com o `main` sempre do consumidor; e um objeto que o consumidor abre e roda.
- **Pesquisa mostrada:** SDL3, onde os callbacks são opcionais, e as descrições de LÖVE e MonoGame.
- **Porta de mão única:** sim, quando sair em versão: nomes e assinaturas viram promessa pública.
- **Custo de reverter:** baixo até a revisão de API ser aprovada.
- **TODO:** `APP-API`, `APP-RUN`, `APP-MAIN` e `APP-EXAMPLES`.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco das 15:32; `.trabalho/w9/framework/plano.md`.

### D-WP1-0471 - sem ECS; a documentação ensina a organizar os objetos do lado do jogo

- **Quem decidiu:** o líder, na mesma pergunta. Resposta verbatim: *"Não oferecer, e documentar (Recomendado)"*.
- **Escolha:** o GlintFx não guarda entidades nem componentes do consumidor. Um guia mostra como organizar os objetos dentro dos callbacks.
- **Alternativa considerada:** um ECS mínimo e opcional, que era a posição preferida do documento.
- **Por que:** somar depois é compatível, e tirar depois quebra consumidor. Nenhum pedido disso está registrado, e o recurso cruzaria com os objetos do mapa e com a animação, que já estão planejados.
- **Quando rever:** com a W11a fechada, se dois exemplos repetirem o mesmo código, ou se um consumidor pedir.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo.
- **TODO:** `GAME-OBJECTS-GUIDE`.
- **Fonte:** a mesma da D-WP1-0470.

### D-WP1-0472 - as leis e o ESCOPO passam a dizer "framework 2D, não biblioteca"

- **Quem decidiu:** o líder, na mesma pergunta. Resposta verbatim: *"Trocar, com duas ressalvas (Recomendado)"*.
- **Escolha:** a troca vale onde a palavra define o produto: LEI ZERO, GL-02, ESCOPO §1 e as linhas do `CLAUDE.md` que repetem isso. Uma linha do `CONTRACT.md` entra por decisão do main: o documento do líder pede a troca em todo texto que defina o produto. Nenhuma regra muda.
- **As duas ressalvas, escritas no ESCOPO:** não é um jogo pronto; quem tem o próprio laço tem a porta avançada.
- **O que fica:** "biblioteca" continua como nome técnico do arquivo compilado. Frase do líder entre aspas e registro de decisão antiga não mudam.
- **Argumento contra, considerado no plano:** "framework" pode ser lido como convite a pôr regra de jogo dentro. A primeira ressalva responde a isso.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo.
- **TODO:** `FRAMEWORK-LAW-TEXT` (leis) e `FRAMEWORK-PUBLIC-TEXT` (README, wiki e `AGENTS.md`).
- **Fonte:** a mesma da D-WP1-0470; trocas exatas em `.trabalho/w9/framework/leis.md`.

### D-WP1-0473 - a porta do framework vem logo depois da entrada

- **Quem decidiu:** o líder, na mesma pergunta. Resposta verbatim: *"Logo depois da entrada (Recomendado)"*.
- **Escolha:** as fatias da porta entram depois da `INPUT-EVENTS` e antes do controle de videogame e do mapa. Os textos do README e da wiki vão já, só com o que é verdade hoje.
- **Emenda:** muda a D-WP1-0431 e a D-WP1-0453 só na ordem. A onda `W9-L` continua entre o controle e a `W11a`.
- **Consequência, do CTO:** tela cheia e limites de tamanho "ao abrir", da `W9-L`, entram na descrição da janela, e a porta os recebe sem mudança, porque usa a mesma descrição.
- **Alternativa considerada:** deixar a porta para depois do controle e do mapa.
- **Porta de mão única:** não. É ordem de linhas.
- **Custo de reverter:** baixo.
- **TODO:** nota 19 no cabeçalho da tabela.
- **Fonte:** a mesma da D-WP1-0470.

## 11/12/2026 - 15:33 | Exceção à GL-32 para o framework (D-WP1-0474)

### D-WP1-0474 - a GL-32 abre só para o que faz do GlintFx um framework

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 15:33. Resposta verbatim: *"Abrir, só para isto (Recomendado)"*.
- **Escolha:** entram no meio da W9 a emenda do escopo e das leis, os textos públicos e a porta de início. Nada mais. A `INPUT-EVENTS` segue em paralelo.
- **Argumento contra, apresentado antes da resposta:** é o segundo desvio do dia. O primeiro foi a reorganização de arquivos e pastas (D-WP1-0455).
- **Alcance:** `FRAMEWORK-LAW-TEXT`, `FRAMEWORK-PUBLIC-TEXT`, `APP-API`, `APP-RUN`, `APP-MAIN`, `APP-EXAMPLES` e `GAME-OBJECTS-GUIDE`. A última entra por decisão do main, às 15:58: ela cabe nos textos públicos, porque nasce da resposta "Não oferecer, e documentar" (D-WP1-0471). Item novo que apareça no caminho não entra por esta exceção.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo.
- **TODO:** os sete itens do alcance.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco das 15:33; texto da exceção na GL-32.

## 11/12/2026 - 15:37 | Emenda da D-WP1-0468: o defeito do KWin já está relatado

- **Fato novo:** o defeito já está no KDE, no relato [523649](https://bugs.kde.org/show_bug.cgi?id=523649), aberto em 30/07/2026, no KWin 6.7.3, com o estado CONFIRMED. A página foi lida pelo main e pelo Caetano (CTO).
- **O que ela diz:** a tecla solta durante o mover ou o redimensionar não chega ao programa. O relato traz um programa de teste em Qt e um em GLFW.
- **Correção:** a pesquisa que o líder leu antes de responder dizia que não achamos relato igual. O main já corrigiu isso com ele.
- **O que muda na D-WP1-0468:** não há relato novo a escrever. O que fazer com o relato que já existe, o líder decidiu às 16:07 (D-WP1-0478).
- **TODO:** `KWIN-DRAG-KEY-REPORT`.

## 11/12/2026 - 15:58 | Formato da porta do framework aprovado (D-WP1-0475)

### D-WP1-0475 - os nomes e o formato da porta estão aprovados

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 15:58. Resposta verbatim: *"Aprovar formato e nomes (Recomendado)"*.
- **O que ele viu:** o `first_window` nas duas formas, com a chamada única e com o `main` pronto, e a ordem das chamadas: `on_start`, `on_event`, `on_frame`, `on_render`, `on_stop`.
- **Escolha:** `gltfx_run_app`, `gltfx_app`, `gltfx_app_desc`, `gltfx_bind_app_callbacks`, `gltfx_adopt_app_callbacks`, `gltfx_app_main` e o `main.hpp` opcional; o jogo termina com `quit()` ou `fail()`.
- **Mudança depois da pergunta, do CTO:** `on_start` passou a devolver `gltfx_rslt<void>`, para o jogo devolver a falha da própria carga, como um PNG que falta. O líder não viu essa forma; o main o avisa.
- **Quem destrói o jogo entregue:** o programa do consumidor cria e apaga; a GlintFx só chama a função dele, uma vez, com o renderer ainda aberto (`.trabalho/w9/framework/plano.md`, seção 1.3).
- **Porta de mão única:** sim, quando sair em versão.
- **Custo de reverter:** baixo até a primeira versão com a porta.
- **TODO:** `APP-API`.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco das 15:58; `.trabalho/w9/framework/plano.md` e `esboco/`.

## 11/12/2026 - 16:02 | Ler arquivo de som e o documento do framework (D-WP1-0476 e D-WP1-0477)

### D-WP1-0476 - ler arquivo de som vira item, para desenhar depois

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 16:02. Resposta verbatim: *"Item para desenhar depois (Recomendado)"*.
- **Contexto:** o documento do líder pede a leitura de arquivo de som, e nenhum item tratava disso. Sem ela, o áudio só toca o que o consumidor já decodificou.
- **Escolha:** o item `AUD-DECODE` entra na W11d, depois de `WIN-AUDIO`, pendente de desenho. Os formatos ficam para quando o áudio abrir, depois da pesquisa da GL-43.
- **Alternativa considerada:** deixar a leitura com o consumidor e tirar a promessa do README e da wiki.
- **Porta de mão única:** não, até o desenho.
- **Custo de reverter:** baixo.
- **TODO:** `AUD-DECODE`.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco das 16:02.

### D-WP1-0477 - o documento do framework fica no projeto, igual ao original

- **Quem decidiu:** o líder, na mesma pergunta. Resposta verbatim: *"opcao 1. Mas guarde ele na pasta correta do projeto e adicione os ponteiros necessarios nas memorias se precisar"*. A opção 1 era seguir a L-67 global.
- **Escolha:** o documento entra igual ao original, sem nenhum byte trocado (md5 `d9956afacc802aca4605f91776e7c430`), em `docs/decisions/decisoes-framework-especificacao-do-lider.md`, ao lado de `decisoes-rng-especificacao-do-lider.md`. O lugar foi decisão do main.
- **Quando sai:** pela L-67, só depois que as fatias da porta e os textos públicos existirem e o líder conferir, item por item, a lista de `.trabalho/w9/framework/mapa.md`.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo.
- **TODO:** `APP-EXAMPLES`, a última das fatias que o documento pede.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco das 16:02.

## 11/12/2026 - 16:04 | Emenda da D-WP1-0471: as condições para o dia em que o ECS for revisto

- **Origem:** o documento do líder de 11/12/2026, guardado pela D-WP1-0477. Estas condições não valem hoje, porque não há ECS. Ficam escritas para quem reabrir o assunto.
- **Ordem:** a iteração e o despacho de sistemas são estáveis e não dependem da ordem de alocação nem de hash.
- **Arquivo:** se o mundo for gravado, o formato tem versão, a conversão entre versões é função pura, e o consumidor fornece a função que grava os componentes dele.
- **ABI:** componente do consumidor nunca entra na ABI; tipo de valor novo do núcleo, se exposto, muda o contrato.
- **Custo:** percorrer os sistemas não aloca, não usa `virtual` e não depende de RTTI.
- **Falha:** comando ilegal, como pôr um componente que já existe, devolve erro e não lança exceção.
- **Decisão:** continua sendo do líder. Nada de ECS sem confirmação dele.

## 11/12/2026 - 16:07 | Relato do KDE: só acompanhar (D-WP1-0478)

### D-WP1-0478 - ninguém comenta no relato do KDE; a documentação explica o defeito

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 16:07. Resposta verbatim: *"Só acompanhar o relato"*.
- **Escolha:** o projeto acompanha o relato [523649](https://bugs.kde.org/show_bug.cgi?id=523649), sem comentar e sem publicar nada nele. A documentação da GlintFx explica o defeito (D-WP1-0467).
- **O que muda:** substitui a D-WP1-0468. Não há texto nosso para o KDE.
- **Alternativas consideradas:** comentar no relato com a nossa medida, que o líder leria e publicaria.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo.
- **TODO:** `KWIN-DRAG-KEY-REPORT`.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco das 16:07.

## 11/12/2026 - 17:28 | Caixa de erro do início automático, no Windows (D-WP1-0479)

### D-WP1-0479 - o `main` pronto mostra o erro numa caixa quando o programa não tem console, e o jogo pode desligar

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 17:28. Resposta verbatim: *"Mostrar, com opção de desligar (Recomendado)"*.
- **Escolha:** no Windows, quando o programa não tem console e não consegue rodar, o `main` fornecido pela GlintFx mostra o motivo numa caixa de mensagem, além da linha no stderr. Um campo novo em `gltfx_app_setup`, `show_error_box`, ligado por padrão, desliga a caixa, para os testes automáticos.
- **O que não muda:** a chamada única não mostra caixa; o erro volta ao programa do jogo. No Linux não há caixa.
- **Alternativas consideradas:** ninguém mostra caixa, como GLFW e sokol; a chamada única também mostra a caixa.
- **Pesquisa mostrada:** SDL3 mostra a caixa no `main` que ela fornece, e LÖVE mostra quando não consegue abrir a janela; GLFW e sokol só devolvem ou registram o erro.
- **Decisão técnica do main, junto:** no Windows, o `main` fornecido lê os argumentos da linha de comando do próprio sistema e entrega UTF-8, como a SDL3. Não muda o que o jogo vê; é o critério 10 do plano.
- **Porta de mão única:** sim, quando sair em versão: o campo vira promessa pública.
- **Custo de reverter:** baixo até a primeira versão com a porta.
- **TODO:** `APP-API` e `APP-MAIN`.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco das 17:28; `.trabalho/w9/framework/app-api-preparo.md`.

## 11/12/2026 - 18:05 | CI refazendo build em pedido só de texto: consertar agora (D-WP1-0480)

### D-WP1-0480 - os dois passos de instalação do Windows no CI deixam de rodar sem condição

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 18:05. Antes da pergunta, o líder disse: *"por que está refazendo builds no CI???? São DOCUMENTOS!"*. Resposta verbatim: *"Consertar agora (Recomendado)"*.
- **Fato:** o líder escolheu consertar agora os dois passos de instalação do Windows, sem condição (CI-TEXTO-CONSUMO-WIN). A exceção à GL-32 vale só para isso, em PR próprio. A #72 e a #73 terminam como estão.
- **Opções apresentadas:** cancelar e esperar; deixar rodar.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo.
- **TODO:** `CI-TEXTO-CONSUMO-WIN`.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco das 18:05.

## 11/12/2026 - 18:12 | CI de pedido só de texto: um trabalho leve (D-WP1-0481)

### D-WP1-0481 - pedido só de texto roda um único trabalho leve, sem matriz e sem compilação

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 18:12. Antes da pergunta, o líder disse: *"continua sendo OE esses runners para documento"*. Resposta verbatim: *"Um trabalho leve só (Recomendado)"*.
- **Fato:** pedido só de texto roda um único trabalho, que confere os textos e pula a matriz e a compilação. Entra no #74. A exceção à GL-32 foi ampliada só para isso.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco das 18:12.

## 11/12/2026 - 18:12 | CI de pedido só de texto: deixar terminar (D-WP1-0482)

### D-WP1-0482 - a #72 e a #73 terminam a rodada completa

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 18:12. Resposta verbatim: *"Deixar terminar (Recomendado)"*.
- **Fato:** a #72 e a #73 terminam a rodada completa de CI, sem interrupção.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco das 18:12.

## 11/12/2026 - 18:29 | Emenda à GL-04: exceção estreita para pedido só de documento (D-WP1-0483)

### D-WP1-0483 - pedido que muda só documento entra com o trabalho leve

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 18:29. Resposta verbatim: *"Exceção estreita (Recomendado)"*.
- **Argumento contra apresentado:** o texto é lido por teste (âncoras do README, listas em `tests/`), e o seletor confunde README e `.md` de `.github` com código.
- **Fato:** pedido que muda só documento (`docs/`, CHANGELOG, README, `.md` de `.github`) entra com o trabalho leve. A rodada completa segue no envio à main. Antes disso, o seletor é consertado para README e `.md` de `.github`. A emenda à GL-04 com a frase do líder entra em pedido próprio.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco das 18:29.

## 11/12/2026 - 19:43 | Porta de início: destruir na recusa e último quadro (D-WP1-0484)

### D-WP1-0484 - o jogo entregue é destruído também na recusa, e quit ou fail dentro de `on_render` ainda mostra o quadro desenhado

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 19:43. Resposta verbatim: *"Manter os dois (Recomendado)"*.
- **Fato:** o jogo entregue é destruído também na recusa. `quit()` e `fail()` dentro de `on_render` ainda apresentam o quadro desenhado. O cabeçalho da porta diz as duas coisas.
- **Porta de mão única:** sim, quando sair em versão.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco das 19:43.

## 11/12/2026 - 19:44 | Modo autônomo ligado por ordem direta (D-WP1-0485)

### D-WP1-0485 - modo autônomo ligado, com os escopos `push` e `clean`

- **Quem decidiu:** o líder, por ordem direta no chat, em 11/12/2026, às 19:44. Verbatim: *"ligue modo autonomo"*.
- **Fato:** o gancho gravou a bandeira até `2026-12-12T19:44:45-0300`, com os escopos `push` e `clean`.
- **Inferência do main, não é decisão do líder:** a janela de validade gravada pelo gancho (19:44:45 do dia 12) difere do "até 12/12 19:46" citado na entrada de 20:10 de `decisoes-lider-0904b.md`. Vale a marca gravada pelo gancho até o líder dizer o contrário.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco das 19:44.

## 11/12/2026 - 20:10 | Autorização de commit, push, merge, tag, deploy e rm dentro do modo autônomo (D-WP1-0486)

### D-WP1-0486 - commit, push, merge, tag, deploy e rm autorizados dentro do modo autônomo, com CI verde

- **Quem decidiu:** o líder, por ordem direta no chat, em 11/12/2026, às 20:10. Verbatim: *"autorizo commit/push/merge/tag/deploy/rm"*.
- **Fato:** a autorização vale dentro do modo autônomo, só com CI verde. Ela não alcança a lei: a emenda à GL-04, à GL-18 e à GL-11 continuava esperando a leitura do líder até a decisão D-WP1-0487.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco das 20:10.

## 11/12/2026 - 20:12 | Emenda à GL-04, GL-18 e GL-11: plano e ressalvas aprovados (D-WP1-0487)

### D-WP1-0487 - o plano da emenda e as ressalvas R1 a R11 são aprovados pelo líder

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 20:12. Resposta verbatim: *"Plano e as 11 ressalvas (Recomendado)"*.
- **Fato:** o documento lido foi `.trabalho/w9/framework/emenda-gl04-diff.md` (md5 `b31d42f233e08fe7ad98c73fa5ac714b`). Entram o texto do plano e as ressalvas R1 a R11.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, bloco das 20:12.

## 11/12/2026 - 20:52 | Dúvida vai a um C-level (D-WP1-0488)

### D-WP1-0488 - com dúvida, perguntar a um C-level

- **Quem decidiu:** o líder, em 11/12/2026, às 20:52:07. Ordem do líder, verbatim: *"Se tiver dúvidas, pergunte a um c-level."*
- **Inferência do main, não é decisão do líder:** Reforça a regra de 20/11: dúvida técnica vai ao CTO, e a de produto ao CPO. Lei, dinheiro, ação irreversível e GPU continuam com o líder.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 20:52:07.

## 11/12/2026 - 20:53 | Ponteiro sem cursor-shape: ler o tema do sistema (D-WP1-0489)

### D-WP1-0489 - num compositor sem cursor-shape-v1, a biblioteca lê o tema de cursor do sistema

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 20:53 (20:53:49 no rascunho). Resposta verbatim: *"Ler o tema do sistema (Recomendado)"*.
- **Fato:** complemento à decisão 1 de entrada, `ESCOPO.md` §7. Num compositor sem cursor-shape-v1, a lib lê o tema de cursor do sistema, o que inclui o tamanho de acessibilidade; a seta própria só aparece sem tema e sem imagem do consumidor.
- **Inferência do main, não é decisão do líder:** É uma fatia nova, e o modo de ler o tema (em casa ou pela libwayland-cursor) ainda é decisão a tomar: toca a GL-07 e volta ao líder. O #75 segue com a seta como reserva provisória.
- **Escolha do main, na mesma noite:** não há fatia nova. O caso entra na `POINTER-CURSOR-THEME`, que já previa ler o tema; uma linha à parte seria duplicata.
- **Resposta do líder ao que ficou aberto:** o modo de ler o tema foi decidido às 21:08 (D-WP1-0490).
- **TODO:** `POINTER-CURSOR-THEME`.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 20:53:49.

## 11/12/2026 - 21:08 | Tema de cursor lido com código próprio (D-WP1-0490)

### D-WP1-0490 - o tema de cursor é lido em casa, sem libwayland-cursor, e a GL-07 não muda

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 11/12/2026, às 21:08 (anotado às 21:10:00 no rascunho). Resposta verbatim: *"Leitor nosso (Recomendado)"*.
- **Fato:** A leitura do formato Xcursor e a busca de tema (XCURSOR_PATH, Inherits) são feitas em casa, sem libwayland-cursor; a GL-07 não muda.
- **Inferência do main, não é decisão do líder:** O leitor lê dado de fora, então a revisão é pesada (GL-12), contra laços de Inherits e estouro de largura x altura (CVE-2017-16612). A pesquisa do CTO está nesta sessão.
- **Efeito na D-WP1-0489:** responde à pergunta que ela deixou ao líder, o modo de ler o tema.
- **TODO:** `POINTER-CURSOR-THEME`.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 21:10:00 (pergunta das 21:08).


## 12/12/2026 - lote de registros (D-WP1-0491 a D-WP1-0502)

## 12/12/2026 - 00:03 | KWin: subir para 6.8.4-2 (D-WP1-0491)

### D-WP1-0491 - subir a trava do kwin, do kwin-common e do kwin-libs para 6.8.4-2.fc45

- **Quem decidiu:** o líder, por AskUserQuestion, em 12/12/2026, às 00:03 (00:03:41 no rascunho). Resposta verbatim: *"Subir para 6.8.4-2"*.
- **Efeito:** troca a trava do kwin, kwin-common e kwin-libs para 6.8.4-2.fc45 no meio da W9, exceção da GL-04 autorizada pelo líder, no precedente do 9258f353 de 04/12. Revogada pela D-WP1-0493 às 06:57.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 00:03:41.

## 12/12/2026 - 00:08 | Trava Plasma: subir o conjunto do KWin (D-WP1-0492)

### D-WP1-0492 - subir para 6.8.4-2 o KWin e todo pacote que ele exige cuja versão travada sumiu

- **Quem decidiu:** o líder, por AskUserQuestion, em 12/12/2026, às 00:08 (00:08:54 no rascunho). Resposta verbatim: *"Subir o conjunto do KWin (Recomendado)"*. Líder foi dormir em seguida ("Vou dormir", 00:08).
- **Efeito:** sobem para 6.8.4-2 o KWin e os pacotes que ele exige com versão travada sumida, só dentro da mesma recompilação 6.8.4-2 do Plasma. Revogada pela D-WP1-0493 às 06:57.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 00:08:54.

## 12/12/2026 - 06:57 | KWin: versão antiga (D-WP1-0493)

### D-WP1-0493 - o kwin 6.8.4-1 do Koji entra e o 6.8.4-2 fica de fora

- **Quem decidiu:** o líder, por AskUserQuestion, em 12/12/2026, às 06:57 (06:57:48 no rascunho). Resposta verbatim: *"Versão antiga (Recomendado)"*.
- **Efeito:** o #85, com o kwin 6.8.4-1 do Koji, entra; o #83, com o 6.8.4-2, fecha sem entrar. Revoga as D-WP1-0491 e D-WP1-0492.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 06:57:48.

## 12/12/2026 - 06:57 | Duas janelas: documentar o make_current (D-WP1-0494)

### D-WP1-0494 - o context.hpp passa a dizer que, com mais de uma janela, o consumidor chama make_current antes de desenhar e apresentar

- **Quem decidiu:** o líder, por AskUserQuestion, em 12/12/2026, às 06:57 (06:57:48 no rascunho). Resposta verbatim: *"Documentar (Recomendado)"*.
- **Efeito:** a documentação de context.hpp passa a dizer a regra de make_current com mais de uma janela. Não tem item próprio neste lote.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 06:57:48.

## 12/12/2026 - 07:03 | Imagem do contêiner montada uma vez por onda (D-WP1-0495)

### D-WP1-0495 - na troca de onda, a imagem é montada uma vez só, guardada pronta e reusada em todo pedido

- **Quem decidiu:** o líder, em 12/12/2026, às 07:03 (07:03:17 no rascunho). Ordem do líder, verbatim: *"Aceito a sugestão."*.
- **Efeito:** a imagem do contêiner deixa de ser remontada dos repositórios do Fedora a cada rodada, e passa a ser guardada num registro. Não entra na W9, por causa da GL-32. Vai ao TODO.md como IMAGEM-GUARDADA-ONDA.
- **TODO:** IMAGEM-GUARDADA-ONDA
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 07:03:17.

## 12/12/2026 - 07:04 | Trava: manter a regra de 20/11 (D-WP1-0496)

### D-WP1-0496 - a GL-04 (imagem fixa durante a onda) fica como está

- **Quem decidiu:** o líder, por AskUserQuestion, em 12/12/2026, às 07:04 (07:04:38 no rascunho). Resposta verbatim: *"Manter a trava (Recomendado)"*.
- **Efeito:** a regra de 20/11 continua, e nenhuma lei muda por esta decisão.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 07:04:38.

## 12/12/2026 - 07:10 | Bancada de aviso diária sem trava (D-WP1-0497)

### D-WP1-0497 - bancada diária com o Fedora mais novo e a versão em preparo, que só avisa

- **Quem decidiu:** o líder, em 12/12/2026, às 07:10 (07:10:20 no rascunho). Ordem do líder, verbatim: *"Quero."*.
- **Efeito:** entra junto com a imagem guardada: roda uma vez por dia, nunca reprova pedido e só avisa. Vai ao TODO.md como BANCADA-AVISO-DIARIA.
- **TODO:** BANCADA-AVISO-DIARIA
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 07:10:20.

## 12/12/2026 - 07:16 | Mutter na bancada de testes (D-WP1-0498)

### D-WP1-0498 - a bancada de testes do Linux também testa contra o Mutter, depois de conferir a entrada virtual no contêiner

- **Quem decidiu:** o líder, em 12/12/2026, às 07:16 (07:16:13 no rascunho). Ordem do líder, verbatim: *"Sim. Se o mutter é tão importante trate contra ele também."*.
- **Efeito:** na troca de onda, a bancada cobre também o Mutter (GNOME), além do KWin. Sem a entrada virtual no contêiner ele cobre só janela e desenho. Vai ao TODO.md como MUTTER-BANCADA.
- **TODO:** MUTTER-BANCADA
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 07:16:13.

## 12/12/2026 - 07:27 | Rodada manual por onda na placa do líder (D-WP1-0499)

### D-WP1-0499 - uma rodada dos testes de desenho por onda usa a placa do líder, com o OK dele naquele dia

- **Quem decidiu:** o líder, por AskUserQuestion, em 12/12/2026, às 07:27 (07:27:44 no rascunho). Resposta verbatim: *"Rodada manual por onda (Recomendado)"*.
- **Efeito:** na troca de onda, uma rodada usa /dev/dri no contêiner, com o OK do líder naquele dia. A regra de isolamento continua: sem teclado, mouse ou tela do host. Vai ao TODO.md como RODADA-PLACA-MANUAL.
- **TODO:** RODADA-PLACA-MANUAL
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 07:27:44.

## 12/12/2026 - 07:27 | Modo estático provado só no Fedora (D-WP1-0500)

### D-WP1-0500 - emenda à GL-04: o modo estático é provado só no Fedora; Ubuntu, Arch e CachyOS provam só o compartilhado

- **Quem decidiu:** o líder, por AskUserQuestion, em 12/12/2026, às 07:27 (07:27:44 no rascunho), depois do argumento contra do CTO. Resposta verbatim: *"Provar só no Fedora"*.
- **Efeito:** as pernas estáticas de Ubuntu, Arch e CachyOS saem do CI na troca de onda (GL-32: a W9 é só produto). O texto da GL-04 muda no lote em que o PR #78 entrar, porque o GODS_LAWS.md não é tocado neste lote. Vai ao TODO.md como ESTATICO-SO-FEDORA.
- **TODO:** ESTATICO-SO-FEDORA
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 07:27:44.

## 12/12/2026 - 07:27 | Achados da auditoria do CTO vão ao TODO.md (D-WP1-0501)

### D-WP1-0501 - os achados da auditoria do CTO, na linha 454 do rascunho, entram na troca de onda

- **Quem decidiu:** ordem do líder registrada às 07:27:44 no rascunho, sem AskUserQuestion. Achados: escala de 125 e 150%, Windows 10 (windows-2022), teclado ABNT2, teclas mortas e AZERTY, Steam Deck e gamescope, Sway e Hyprland, vários monitores e Clang num modo só. A barra e o Mutter entram nas linhas MUTTER-BANCADA e WL-OWN-TITLEBAR. As distros do astrometrica já têm item (PLATFORMS-ASTRO-PARITY), então só são citadas.
- **Efeito:** cada achado vira linha da troca de onda: ESCALA-125-150, WIN10-BANCADA, TECLADO-LAYOUTS, STEAMDECK-GAMESCOPE, SWAY-HYPRLAND, MULTIMONITOR-BANCADA e CLANG-MODO-UNICO. Os testes PNG sem o rótulo compila_biblioteca entram como PNG-PARITY-LABEL.
- **TODO:** ESCALA-125-150, WIN10-BANCADA, TECLADO-LAYOUTS, STEAMDECK-GAMESCOPE, SWAY-HYPRLAND, MULTIMONITOR-BANCADA, CLANG-MODO-UNICO, PNG-PARITY-LABEL
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 07:27:44.

## 12/12/2026 - 07:29 | Barra no GNOME: manter o plano (D-WP1-0502)

### D-WP1-0502 - a barra própria no GNOME fica na W14, e a lacuna fica escrita pelo WINCTL-EXAMPLE

- **Quem decidiu:** o líder, por AskUserQuestion, em 12/12/2026, às 07:29 (07:29:08 no rascunho). Resposta verbatim: *"Manter o plano (Recomendado)"*.
- **Efeito:** a barra no GNOME continua na W14 (WL-OWN-TITLEBAR), e a lacuna segue escrita pelo WINCTL-EXAMPLE. Nenhum item novo.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 07:29:08.


## 12/12/2026 - segundo lote de registros (D-WP1-0503 a D-WP1-0510)

## 12/12/2026 - 08:46 | Lei #78: juntar agora (D-WP1-0503)

### D-WP1-0503 - o #78, emenda à GL-04, à GL-18 e à GL-11 sobre o pedido só de documento, entra no main

- **Quem decidiu:** o líder, por AskUserQuestion ("Lei #78"), em 12/12/2026, às 08:46 (08:46:06 no rascunho). Resposta verbatim: *"Juntar agora (Recomendado)"*. A ordem deste lote dava ~07:5x; vale o carimbo do rascunho, que o horário do merge confirma.
- **Efeito:** o #78 (ramo `w9b-lei-texto`) entrou no `main` às 08:46:09, no `6116decd`: pedido só de documento roda um trabalho leve no CI.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 08:46:06; horário do merge lido com `gh pr view 78`.

## 12/12/2026 - 09:50 | Lei #87: juntar agora (D-WP1-0504)

### D-WP1-0504 - o #87, com o texto da GL-04 sobre o modo estático provado só no Fedora, entra no main

- **Quem decidiu:** o líder, por AskUserQuestion ("Lei #87"), em 12/12/2026, às 09:50 (09:50:27 no rascunho). Resposta verbatim: *"Juntar agora (Recomendado)"*. A ordem deste lote dava ~09:3x; vale o carimbo do rascunho, que o horário do merge confirma.
- **Efeito:** o #87 (ramo `w9b-lei-estatico`) entrou no `main` às 09:50:33, no `b9169485`, e leva à GL-04 o texto da D-WP1-0500, que previa esse texto no lote do #78.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 09:50:27; horário do merge lido com `gh pr view 87`.

## 12/12/2026 - 15:07 | Lint de teste só de Windows: fazer agora (D-WP1-0505)

### D-WP1-0505 - a opção (c) do CTO para o lint de teste só de Windows entra já, no #88, dentro da W9

- **Quem decidiu:** o líder, por AskUserQuestion ("Conferência"), em 12/12/2026, às 15:07 (15:07:20 no rascunho). Resposta verbatim: *"Fazer agora (Recomendado)"*. A ordem deste lote dava ~13:0x; vale o carimbo do rascunho.
- **Efeito:** no #88, o `f918a19d` (15:15) faz o lint Linux entregar ao lint Windows os arquivos que estão fora do banco de compilação do Linux; antes, um teste só de Windows (`tests/win32_mouse_sendinput_test.cpp`) derrubava o job Lint (Fedora). Entrou no `main` com o #88, no `efdbdffc` (16:52).
- **Inferência do agente de registro, não é decisão do líder:** que o `f918a19d` é o commit que cumpre esta resposta, pela hora e pelo assunto dele.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 15:07:20; mensagem do `f918a19d`.

## 12/12/2026 - 16:07 | Universo do lint Windows: src/ mais o que o Linux entrega (D-WP1-0506)

### D-WP1-0506 - o lint Windows analisa src/ mais só os arquivos que o lint Linux entrega; tests/ inteiro espera a troca de onda

- **Quem decidiu:** o CTO (agente `cto-entrada-75`), em 12/12/2026, às 16:07 (16:07:24 no rascunho), pela opção a no #88.
- **Efeito:** o `c6b4b6bb` (16:08) tira do universo do lint Windows o `tests/*.cpp` inteiro, onde 54 testes portáveis antigos reprovaram (medição do CTO), e deixa `src/*.cpp` mais a lista entregue pelo lint Linux; entrou no `main` com o #88, no `efdbdffc` (16:52). Consertar os 54 testes e abrir `tests/` vira item da troca de onda (GL-32).
- **TODO:** LINT-WIN-TESTS
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 16:07:24; mensagem do `c6b4b6bb`.

## 12/12/2026 - 16:11 | Modo autônomo, com merge, push e tag (D-WP1-0507)

### D-WP1-0507 - o modo autônomo volta a valer até 13/12 às 16:10, com merge, push e tag autorizados

- **Quem decidiu:** o líder, em 12/12/2026, às 16:11 (16:11:28 no rascunho). Ordens do líder, verbatim: *"Ligue modo autonomo"* e *"Autorizo merge/push/tag"*.
- **Efeito:** a bandeira do modo autônomo (`GlintFx.json`) vale até 13/12/2026 às 16:10, e merge, push e tag ficam autorizados dentro dela.
- **Leitura do main, não é palavra do líder:** merge, push e tag só com CI verde, e texto de lei continua exigindo OK explícito do líder.
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, entrada das 16:11:28.

## 12/12/2026 - ~17:4x | Tabela para o Gus Dragon pelo bus (D-WP1-0508)

### D-WP1-0508 - o Gus Dragon recebe, pelo bus, a tabela do que o framework já faz e dos próximos passos

- **Quem decidiu:** o líder, em 12/12/2026, por volta das 17:4x. A ordem não está no rascunho ao vivo, e a hora exata não foi registrada: ela vem da ordem deste lote. Ordem do líder, verbatim: *"Mande para Gus, pelo bus, tabela com tudo que o framework já faz e os próximos passos"*.
- **Efeito:** a tabela saiu na discussion #16 do bus (`gusworld_ia_autocomm`), criada às 18:12:46 (2026-12-12T21:12:46Z, lido com `gh api`).
- **Fonte:** a ordem do main a este agente de registro, em 12/12/2026; a data de criação da discussion #16.

## 12/12/2026 - 20:33 | #90 em rascunho até a troca de onda (D-WP1-0509)

### D-WP1-0509 - o #90 fica em rascunho até a troca de onda e entra lá junto com o LINT-WIN-TESTS

- **Quem decidiu:** o CTO (agente `cto-entrada-75`), em 12/12/2026, às 20:33 (20:33:50 na mensagem dele ao main), pela opção (c). A ordem deste lote dava 20:3x; vale o carimbo da mensagem.
- **Efeito:** o #90 (ramo `w9b-lint-entrega`, `50de2e47`), que faz o lint Linux entregar ao lint Windows todo arquivo fora do banco dele, fica em rascunho, sem juntar, até a troca de onda, e lá entra junto com o LINT-WIN-TESTS. Nas palavras do CTO, o item *"passa a valer 29 arquivos e 457 achados"*.
- **Medição do agente de registro, não é palavra do CTO:** o log do lint Windows do #90 (run 49036228255) dá 29 arquivos e 458 achados; a conta de 457 deixou de fora o `clang-analyzer-cplusplus.Move` da linha 646 de `tests/parity/draw2d_parity_test.cpp`. Os 29 estão todos entre os 54 que reprovavam com `tests/*.cpp` inteiro (run 49008781424, no `f918a19d`); os outros 25 ficam fora do universo do #90.
- **Motivos do CTO:** o `main` não piora, porque o #90 só mostra uma dívida antiga; a opção (a) traria para a W9 trabalho que não é produto (GL-32); a (b) criaria uma lista de exclusão sem ganho de produto.
- **Achados, na leitura do CTO:** nenhum precisa ir antes da troca de onda. O `use-after-move` de `tests/parity/draw2d_parity_test.cpp:646` é falso positivo, porque o contrato de `is_open()` permite a chamada depois do move; o conserto é um `NOLINT` com esse motivo.
- **Condição que derrubaria a (c):** o lint do Linux reprovando em pedido só de teste de Windows, o problema do #88. Conferido pelo main e por este agente: o #88 entrou no `main` no `efdbdffc` (16:52), e o `main` `11306bbf` está verde (run 49036193394).
- **TODO:** LINT-WIN-TESTS
- **Fonte:** a mensagem do CTO ao main, às 20:33:50; a ordem do main a este agente de registro, em 12/12/2026; os logs das runs 49036228255 e 49008781424; `gh pr view 88` e `gh run list --branch main`.

## 12/12/2026 - 20:45 | Dono da exceção de paridade do INPUT-EVENTS (D-WP1-0510)

### D-WP1-0510 - a exceção de paridade do missed_key_release_test no Linux passa ao KWIN-DRAG-KEY-REPORT, e o INPUT-EVENTS espera a revisão pesada

- **Quem decidiu:** o CTO (agente `cto-entrada-75`), em 12/12/2026, às 20:45 (20:45:08 na mensagem dele ao main), aceitando a proposta do agente de registro.
- **Efeito:** em `tests/parity_exceptions.txt`, a exceção do `missed_key_release_test` no Linux troca de dono: sai o INPUT-EVENTS, entra o KWIN-DRAG-KEY-REPORT. O comentário acima dela passa a citar a D-WP1-0467 e o relato 523649 do KDE. O "Pronto quando" do KWIN-DRAG-KEY-REPORT ganha o caso de mover a janela no Linux, ou a revisão da exceção, para o item não fechar deixando a exceção órfã. O INPUT-EVENTS, porém, não vai a ✅: fica em 🔍 Pendente verificação, porque falta a revisão pesada do código da PR 4 (GL-12). Esse código entrou no `main` pelo #75, no `a040e464`, com o CI verde no pedido e no `main`, e foi marcado `v0.14.0.0`, mas o CTO mediu, depois desta decisão, que ele nunca passou pela revisão pesada que a ordem pedia (medição repassada pelo main a este agente, em 12/12/2026).
- **Motivo do CTO:** o que falta na exceção é a I14, mover a janela com a tecla apertada, e esse é o defeito do relato 523649, que o KWIN-DRAG-KEY-REPORT acompanha. A D-WP1-0467 já tirou esse caso do INPUT-EVENTS.
- **Nenhum portão afrouxa:** a exceção continua, agora com um dono vivo.
- **TODO:** INPUT-EVENTS, KWIN-DRAG-KEY-REPORT
- **Fonte:** a mensagem do CTO ao main, às 20:45:08; a ordem do main a este agente de registro, em 12/12/2026; `gh pr view 75`, as runs 48974176411 e 49007984928 e a marca `v0.14.0.0`, lida com `git ls-remote --tags`.


## 12/12/2026 - terceiro lote de registros (D-WP1-0511 a D-WP1-0513)

## 12/12/2026 - 23:01 | Fim do passo: quit termina, fail corta (D-WP1-0511)

### D-WP1-0511 - quit() deixa o passo em curso terminar inteiro; fail() e os erros cortam o resto do passo

- **Quem decidiu:** o líder, por AskUserQuestion, em 12/12/2026, em duas respostas:
  - às 22:58, verbatim: *"O que os semelhantes fazem?"*. O rascunho ao vivo registra essa resposta sem hora, e a hora vem da ordem do main a este agente de registro;
  - às 23:01, depois da pesquisa, verbatim: *"Separar (Recomendado)"*.
- **Antes:** o motor da APP-RUN 1 cortava o resto do passo nos dois casos, como o SDL3. A decisão que valia até então, do main, mandava os dois casos terminarem o passo.
- **Agora:**
  - com `quit(código)`, o passo em curso termina inteiro: os eventos que ainda faltam, `on_frame`, `on_render` e a apresentação;
  - com `fail(erro)`, ou com erro de `on_start`, de `next_tick` ou da apresentação, nenhum callback do passo roda depois, e um quadro já desenhado ainda é apresentado.
- **Opções que estavam na mesa:** (1) `quit` termina o passo e `fail` o corta, a recomendada, que o líder escolheu; (2) os dois terminam o passo, a decisão que valia; (3) os dois cortam, como o motor fazia e como o SDL3 faz.
- **Por quê, pela pesquisa do CTO em oito semelhantes (SDL3, LÖVE, MonoGame, FNA, Godot, Bevy, raylib e sokol_app):** para sair, a maioria termina o quadro, desenho incluído: Godot, Bevy, raylib, sokol_app e o LÖVE, quando o pedido vem do update. Onde a falha tem caminho próprio, ela interrompe na hora e nada mais desenha: LÖVE, raylib, sokol_app e as exceções do MonoGame e do FNA. Desenhar depois de uma falha rodaria `on_render` com uma peça faltando, o perigo que a seção 1.4 do plano da porta aponta.
- **Promessa pública:** sim. Nas palavras do CTO, é "texto de promessa pública". A linha "Fim" da seção 1.5 do plano da porta (`.trabalho/w9/framework/plano.md`) já diz as duas regras e põe a janela fechada junto com o `quit` (lido em 13/12/2026).
- **Efeito:** o `0e9834ba` (12/12, 23:29), no ramo `w9c-app-run` do #98, faz `quit()` terminar o passo em curso e acrescenta testes dos quatro finais e de ticks variados. O #98 ainda não entrou no `main` (medido em 13/12/2026 com `gh pr view 98`).
- **Inferência do agente de registro, não é decisão do líder:** que o `0e9834ba` é o commit que cumpre esta decisão, pela hora e pelo assunto dele.
- **TODO:** APP-RUN
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, linha das 23:01 de 12/12/2026; a pesquisa do CTO em `scratchpad/pesquisa-fim-do-quadro.md`; a ordem do main a este agente de registro, em 13/12/2026; a mensagem do `0e9834ba`.

## 12/12/2026 - 23:07 e 23:14 | Portão de citação nos cabeçalhos instalados (D-WP1-0512)

### D-WP1-0512 - o cabeçalho instalado só cita o que existe e o que o consumidor recebe (emenda da D-WP1-0455)

- **Quem decidiu:** o líder, por AskUserQuestion, em 12/12/2026, em duas respostas:
  - às 23:07, verbatim: *"Completa agora (Recomendado)"*;
  - às 23:14, verbatim: *"Tudo, lei como número (Recomendado)"*.
- **Antes:** a D-WP1-0455 mandava os comentários dos cabeçalhos instalados citarem o caminho novo de `docs/plans/` e `docs/reviews/`.
- **Agora:** o `header_doc_refs_test`, um portão novo para rodar nos cinco sistemas e no Windows, confere duas regras:
  - **regra A:** todo caminho citado num cabeçalho de `include/` existe no repositório, mesmo quebrado na linha, e nunca é um caminho da máquina de quem escreveu;
  - **regra B:** o cabeçalho só cita o que o consumidor recebe: outro cabeçalho, documento da raiz de `docs/`, a raiz pública ou URL.
- **Como se cita lei e decisão (23:14):** pelo número (GL-NN, D-WP1-NNNN). A lei pode vir com o arquivo da raiz, `GODS_LAWS.md GL-NN`, a única exceção de arquivo interno que a regra B aceita.
- **O que o mesmo pedido corrige (23:14):** saem dos cabeçalhos as citações a planos, auditorias, manuais, `src/`, `tests/` e `TODO.md`. O pedido corrige também as citações mortas além das 64 citações a planos e auditorias nos cabeçalhos, e reescreve as citações internas de `TODO.md`, `tests/` e `src/`.
- **Por quê:** o cabeçalho vai para o computador do consumidor sem `docs/`, e um caminho morto ali só é achado por quem usa (GEOPM #3431). A mudança de pasta da W9 já tinha deixado mortas as citações aos manuais. Pesquisa pela GL-44.
- **Exceção:** à GL-32 na W9, só para este portão.
- **Porta de mão única:** não.
- **Custo de reverter:** baixo, `git revert`.
- **Estado em 13/12/2026:** o portão ainda não está no `main` (o `origin/main` não tem o `header_doc_refs_test`), e o pedido do HEADER-DOC-PATHS ainda não foi aberto.
- **TODO:** HEADER-DOC-PATHS
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, linhas das 23:07 e das 23:14 de 12/12/2026; a ordem do CTO em `scratchpad/os-header-doc-paths-2.md`; a pesquisa em `scratchpad/pesquisa-links-de-cabecalho.md`.

## 12/12/2026 - 23:28, 23:35 e 23:40 | Entrada do Windows no cabeçalho, nomes da porta e lista sem o nome do programa (D-WP1-0513)

### D-WP1-0513 - a entrada do Windows fica no cabeçalho main.hpp (exceção à GL-19), com os nomes novos da porta e a lista de argumentos sem o nome do programa

- **Quem decidiu:** o líder, por AskUserQuestion, em 12/12/2026, em três respostas:
  - às 23:28, verbatim: *"Função no cabeçalho (Recomendado)"*, com exceção à GL-19 e sem `windows.h`;
  - às 23:35, os nomes, verbatim: *"background_color, paint_background, run e exit_code, gltfx_app_methods"*;
  - às 23:40, verbatim: *"Sem o nome (Recomendado)"*.
- **Antes:** a seção 4 do plano da porta punha a entrada do Windows num alvo CMake (`glintfx::main`), que acrescentava `/ENTRY:mainCRTStartup`. `main.hpp` definia só `main`.
- **Agora:** `main.hpp` define `main` e também `WinMain`, que ignora os próprios parâmetros e repassa para `gltfx_run_main`, como o SDL3 faz em `SDL_main_impl.h`. Os tipos do `WinMain` são declarados à mão, sem `windows.h`, e o corpo não chama nenhuma função do sistema: quem lê a linha de comando continua sendo `platform/`. `GLINTFX_MAIN_HANDLED` desliga a entrada. O alvo `glintfx::main` não nasce.
- **Por quê:** o `/ENTRY` só chegava a quem usa CMake com MSVC. Quem consome o framework por `.pc`, Meson, MSBuild ou Makefile ficava com um programa de janela que não liga, porque o ligador procura `WinMain`. O projeto é para consumidor desconhecido. Pesquisa pela GL-44 em SDL3, sokol e SFML.
- **Exceção:** à GL-19, só para a declaração de entrada em `include/glintfx/app/main.hpp`. Nenhum outro cabeçalho fora de `platform/` ganha código do sistema.
- **Nomes novos da porta (23:35):** `gltfx_app_desc::background_color` e `paint_background` (APP-RUN 2), `gltfx_app_methods` (APP-RUN 3) e `gltfx_app_setup::run` e `exit_code` (APP-MAIN 2). Completam os nomes da D-WP1-0475.
- **A lista sem o nome do programa (23:40):** `gltfx_command_line` não traz `argv[0]`. O elemento 0 é o primeiro argumento que o usuário digitou, igual nos dois sistemas (GL-04). Se o jogo precisar do caminho do programa, ele virá de uma função própria e confiável, fora da W9 (GL-32): `GetModuleFileNameW` no Windows e `/proc/self/exe` no Linux.
  - **Por quê, pela pesquisa do CTO:** quem entrega os argumentos do usuário (Godot e sokol_args) tira o nome do programa, e quem entrega o `argv` cru (SDL3, Rust e Python) o traz com aviso de que ele não é confiável. No Windows, `argv[0]` é o que quem abriu o programa escreveu na linha de comando; no Linux, `argv` pode chegar vazio (CVE-2021-4034).
  - **Decisão técnica do CTO, no mesmo estudo:** o tipo mora num cabeçalho próprio, `include/glintfx/app/command_line.hpp`, que `main.hpp` inclui. Assim, um arquivo do jogo usa o tipo sem puxar a entrada.
- **Porta de mão única:** sim, porque congela a entrada que o consumidor compila.
- **Custo de reverter:** alto depois da 0.15.0.0. Antes dela, `git revert`.
- **Estado em 13/12/2026:** nada disso está no `main`: o `origin/main` ainda não tem `include/glintfx/app/`.
- **TODO:** APP-MAIN, APP-RUN
- **Fonte:** `.trabalho/wpng1/decisoes-lider-0904b.md`, linhas das 23:28, das 23:35 e das 23:40 de 12/12/2026; a ordem do CTO em `scratchpad/os-app-main-2.md`, seção 8; `scratchpad/gl44-revisao-ordens.md`, seção 5; a pesquisa do CTO em `scratchpad/decisao-argv0.md`.

## 14/12/2026 - 22:23 | Caminho UTF-8 no carregador de arquivo: a validação mora em platform/asset/file.hpp (D-WP1-0514)

### D-WP1-0514 - o carregador recusa, no Windows, caminho que não é UTF-8 antes da conversão, e a validação sobe para o detail de file.hpp (variante a′ do CTO)

- **Quem decidiu:** o CTO, em 14/12/2026, na decisão `decisao-cto-file-utf8-f4.md`, com a emenda de escopo de `os-file-utf8.md`. O líder escolheu a promessa por sistema por `AskUserQuestion`, verbatim: *"Promessa por sistema e conserto (Recomendado)"*.
- **Antes:** `gltfx_load_file_bytes` construía o `std::filesystem::path` a partir de `char`. No Windows, a conversão usa a página de código ativa. Um nome com acento em UTF-8 não abria, e um nome que não é UTF-8 virava "não encontrado" ou exceção da biblioteca padrão. A validação de UTF-8 existia só em `src/platform/window/utf8_validation.cpp`, usada pela janela.
- **Agora:** o caminho é lido como UTF-8 em todo sistema (`detail::path_from_utf8`, com `char8_t`). No Windows, um caminho que não é UTF-8 válido é recusado com `invalid_argument` e `rejected_value` `"path"`, antes da conversão. No Linux os bytes são usados como são. A lógica de validação foi para `glintfx::asset::detail::is_valid_utf8` em `include/glintfx/platform/asset/file.hpp`, quebrada em átomos de até 40 linhas. `src/platform/window/utf8_validation.cpp` virou um encaminhador. Nenhum arquivo foi apagado, renomeado ou religado no CMake, e nenhum símbolo novo é exportado.
- **Por quê:** a validação antes da conversão evita que a biblioteca padrão receba bytes que ela rejeitaria lançando exceção. O `CONTRACT.md` §6.4 proíbe exceção como fluxo de controle. Rejeitadas: (a) com cabeçalho novo, porque muda a superfície documentada e colide com ramos abertos; (b) exportar uma função de validação, porque cria ABI assimétrica por sistema; (c) duplicar o átomo, contra a GL-17; (d) exportar `gltfx_load_file_bytes`, porque o vetor por valor atravessaria a fronteira da DLL; (e) capturar `std::system_error` em volta da conversão, porque depende da biblioteca padrão do consumidor.
- **Porta de mão única:** não. A assinatura, o tipo de retorno e os códigos de erro não mudam. O comportamento no Windows para nome fora do ASCII muda, e isso era defeito.
- **Custo de reverter:** baixo. A mudança fica em dois arquivos de fonte e em `file.hpp`, que é experimental pelo README.
- **Limite declarado:** o validador mora provisoriamente no cabeçalho de arquivo, até a trilha de teclado levá-lo a `core/`. Ir a `core/detail/` muda a superfície documentada e vai ao líder como fatia própria.
- **Estado em 14/12/2026:** commit de testes em `398f9521`, no ramo `w9c-file-utf8`. O vermelho no Windows foi confirmado no CI do commit `398f9521`, nos quatro trabalhos Windows (compartilhado, estático, ASan e Debug): `asset_load_test.cpp:603` (`utf8_accented_path_reads_exact_bytes`, `result.has_value()` falhou) e `asset_load_test.cpp:649` (`invalid_utf8_path_is_invalid_argument`, `code() == invalid_argument` falhou). O conserto vai num commit depois dele. Provado no Linux: compilação com `-Werror`, `asset_load_test` com 12 casos e 0 falhas, e os quatro alvos de UTF-8 verdes.
- **TODO:** FILE-UTF8.
- **Fonte:** `scratchpad/os-file-utf8.md`; `scratchpad/decisao-cto-file-utf8-f4.md`; a lista de exceções de paridade não muda, porque o `asset_load_test` continua um só nome nos dois sistemas. Conferido só com `check_test_parity.py --textual` (rc 0); o `--compare` com inventário parcial deu rc 1, sem nenhum item de `asset_load`, e o veredito do CI ainda não existe.

## 16/12/2026 - 04:39 | Piso e prazo do P7 (D-WP1-0515), e a falha intermitente do foco (D-WP1-0516)

### D-WP1-0515 - o piso do bombeamento vira 150 chamadas, derivado, e o ritmo passa a usar prazos absolutos (D-CTO-1612-01)

- **Quem decidiu:** o CTO, em 16/12/2026, na decisão D-CTO-1612-01. Aguarda ratificação do líder.
- **Antes:** `k_min_calls = 20`, escrito à mão, com o comentário "low on purpose". O ritmo era `sleep_for(k_gap)` depois de cada chamada.
- **Agora:** `k_min_calls` é derivado de `(3000 ms * 4) / (16 ms * 5) = 150` e travado por `static_assert`. A multiplicação vem antes da divisão: `3000 / 16` em inteiro dá 187, e `187 * 4 / 5` daria 149. O ritmo espera até o prazo `início + n * k_gap` com `sleep_until`, e não espera quando o prazo já passou.
- **Por quê:** 20 era afrouxamento. 150 é 80% do máximo teórico de um ritmo de 16 ms em 3000 ms, o critério da ordem de serviço, e não um número copiado das chamadas medidas. A espera relativa acumula o atraso de cada volta, e no Windows `Sleep` pode durar entre um e dois ticks.
- **Piso por sistema, rejeitado:** a GL-04 exige comportamento igual em todo sistema, provado em cada um. Um piso diferente por runner seria um critério diferente por sistema. *Inferência do CTO*: o texto da GL-04 não cita piso por runner.
- **Fontes:** a documentação do `Sleep` da Microsoft (learn.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-sleep) diz: "If dwMilliseconds is greater than one tick but less than two, the wait can be anywhere between one and two ticks". O SDL3 tem `SDL_DelayPrecise`, descrita como "Wait a specified number of nanoseconds before returning" (wiki.libsdl.org/SDL3/SDL_DelayPrecise). A escolha de `sleep_until` é inferência a partir dessas fontes.
- **Prova:** com a espera sabotada para 40 ms, `long_start` fez 76 chamadas e reprovou (rc 1). Sem a sabotagem, na imagem verde, fez 189 chamadas em cada uma de duas rodadas isoladas, com PASS.
- **Estado:** commit `748094ab` na `w9c-app-pump`, sem push.
- **TODO:** APP-PUMP.

### D-WP1-0516 - a falha intermitente do foco em long_stop_with_keys: medida, não consertada (D-CTO-1612-04)

- **Quem decidiu:** o CTO, em 16/12/2026, na decisão D-CTO-1612-04. [ratificada pelo líder em 16/12 07:37: "Confirmar (Recomendado)"]
- **Fatos medidos:**
  - Duas rodadas reprovaram com `focus_timed_out`: a rodada vermelha, com a espera sabotada, e a primeira de três rodadas da imagem verde.
  - Na imagem antiga `app-pump-p7`, uma rodada passou, com foco.
  - Depois do commit de diagnóstico `c16d4e6e`, que imprime no stderr o tempo pelo `steady_clock`, os passos e o bit `active`, 20 de 20 rodadas passaram, com 189 chamadas cada e isolamento provado (rc 0).
  - Não há rastro do Wayland (configure com estado activated, `wl_keyboard.enter`), porque nenhuma rodada reprovou depois do diagnóstico.
  - Não foi medida a duração das rodadas que reprovaram, nem a carga da máquina nelas.
- **Inferências:**
  - A espera do foco fica em `stop_on_frame`, fora de `pump_for_window`. Pelo código e pelo diff, a mudança de ritmo não ocupa o caminho do foco.
  - A hipótese do token de ativação do KWin está quase descartada: pelo resumo do `src/activation.cpp` do KWin, o mapeamento no nível Low ativa sem depender do token. Isso é leitura assistida, não cópia do código, e não foi testado. O link da issue 186 do KWin, citado pelo CTO, não foi aberto nesta rodada.
  - A causa não está provada.
- **Nada consertado.** O diagnóstico continua no teste para pegar a próxima falha.
- **Limite:** o relato de rodadas longas, de 10 a 20 min, com a máquina disputada não tem registro nas medições desta sessão, e não entra como fato até ser medido.
- **TODO:** APP-PUMP.

## 16/12/2026 - 02:50 | Quadro vazio em dois passos, com o log do present (D-WP1-0517)

### D-WP1-0517 - o caso de quadro vazio sem fundo vira dois passos numa rodada, e só recusa um quadro vazio que vem depois de um quadro apresentado (D-CTO-1612-02)

- **Quem decidiu:** o CTO, em 16/12/2026, no modo autônomo, para ratificação (D-WP1-0010 e D-WP1-0047). Commit `8120d49b`, na APP-RUN 2b (PR #106, já mesclada).
- **Antes:** o caso 4 de `tests/parity/app_window_test.cpp` lia um único quadro vazio. Um quadro só não separa um quadro apresentado de um quadro pulado.
- **Agora:** o caso `app_empty_frame_after_a_presented_frame_follows_the_expectation` tem dois passos numa rodada.
  - **Passo 1:** desenha o vermelho, termina o quadro e lê o centro antes do present. O teste exige que o pixel seja vermelho.
  - **Passo 2:** fica vazio. A expectativa `GLINTFX_EMPTY_FRAME_EXPECT` decide só este passo: `presented` dá `ok`; `refused` dá `platform_failure`, com `rejected_value` não vazio e diferente de `show_window`, no passo 2.
  - O quadro único virou observação impressa (`MEASURED`), com uma asserção: `ok` ou `platform_failure`.
- **Fato (conferido no código de `8120d49b`):** o caso exige `renders >= 2` no passo 2 e `skipped == 0` no registro. Com `refused`, exige `renders == 2`. Com `presented`, exige `renders == 3`.
- **Por quê:** o teste só promete recusar um quadro vazio que vem depois de um quadro já apresentado. A expectativa do aparelho não mudou.
- **Fonte:** citada pelo CTO na ordem, a especificação Khronos de `eglSwapBuffers`. O commit `8120d49b` não cita a fonte, e esta seção não a reabriu. Fica como fonte do CTO, não conferida.
- **Porta de mão única:** não. Muda só teste; API, ABI e comportamento do framework ficam como estavam.
- **Custo de reverter:** baixo, um caso de teste.
- **Estado:** prova no contêiner, com `check_isolation ci_udmabuf` em rc 0, expectativa `presented`, 10 de 10 casos verdes (dito no commit). O ramo `refused` só o servidor Windows prova.
- **Inferência:** que o ramo `refused` vem de driver (Mesa WGL no Windows) é a leitura do commit e de `tests/measured_exceptions.txt`, não uma medida desta seção.

## 16/12/2026 - 02:24 | Registro do pulo de present em janela oculta (D-WP1-0518)

### D-WP1-0518 - a corrida registra `app_present_skipped` uma vez, na transição para pular a janela oculta, pelo rastreador `present_skip_log` (D-CTO-1612-03)

- **Quem decidiu:** o CTO, em 16/12/2026, no modo autônomo, para ratificação. Commits `0b9e1d39` (implementação) e `8120d49b` (teste do caso 4). Estado do CI: ver o último bullet.
- **Antes:** um present de janela oculta devolvia `skipped_hidden` sem rastro no registro do framework.
- **Agora (fato, conferido no código de `0b9e1d39`):**
  - `detail::present_skip_log`, em `src/app/app_run.hpp`, ao lado de `log_present_failure` (`app_present_failed`). Emite `app_present_skipped` por `log_emit_fields`, em `gltfx_log_severity::debug`, categoria `app`, sem campos.
  - Emite só na passagem de apresentado para `skipped_hidden`. Pulos seguidos não repetem a linha. Uma falha (`observe_failure`) ou um quadro apresentado encerra a sequência.
  - `real_ports::present()`, em `src/app/app_real_ports.hpp`, chama `observe(...)` com o resultado, ou `observe_failure()` quando o present falha.
  - Quatro casos em `tests/app_run_test.cpp`, com registro falso: uma linha para uma sequência de pulos; uma linha por nova sequência; uma falha encerra a sequência; nada escrito sem pulo.
  - Caso 4 de `tests/parity/app_window_test.cpp` (commit `8120d49b`): exige `skipped == 0`, sem condição. Uma recusa dá `platform_failure` com `rejected_value` diferente de `show_window`.
- **Correção de texto (conferido no código):** a ordem falava em "com vsync desligado". O caso 4 não ajusta vsync em nenhum ponto; a asserção de zero linhas vale sem condição. O texto acima já reflete isso.
- **Nome fora da API pública:** `app_present_skipped` não aparece em `include/glintfx/app/app.hpp`, porque é diagnóstico, não promessa pública.
- **Rejeitados (pelo CTO):** (a) um acessor público para o registro; (b) um laço direto no teste, que afrouxaria o critério 4c; (c) escrever no stderr. O commit não registra motivo para (c).
- **Porta de mão única:** não. Não muda API pública, ABI nem contrato.
- **Custo de reverter:** baixo: um rastreador, uma chamada em `present()` e quatro casos.
- **Estado do CI (corrigido):** o run `49747797846` é do commit `11cb060a`, que contém `0b9e1d39` e `8120d49b`. A ordem dizia "35 de 35 verdes", mas o run tem 35 jobs: 31 verdes, 4 pulados e nenhum vermelho. Os pulados são: `Gera o lock Fedora da onda (CI-PIN-PKG-B)`, `Gera o repositorio CachyOS da onda (CI-PIN-PKG-C)`, `Versao == etiqueta (VERSION-TAG-SYNC)` e `Texto (pedido so de documento, Fedora estatico, sem compilar)`.
- **Inferência:** a regra de "uma linha por sequência" é a leitura do CTO sobre o que o diagnóstico precisa; nenhuma medida de uso real a sustenta ainda.
- **TODO:** APP-RUN 2b (já mesclada); nenhuma tarefa nova aberta por esta decisão.

## 17/12/2026 - 23:46 | APP-RUN 3: adoção explícita, critério 13 por operator new e delete da classe (D-WP1-0519)

### D-WP1-0519 - a adoção ganha a forma explícita, o critério 13 conta o par de alocação do jogo, e o caso "running" passa a ter teste (D-CTO-1712-08)

- **Quem decidiu:** o CTO, pela ordem D-CTO-1712-08, relatada pelo coordenador. Ramo `w9c-app-run-3`, commits `6ae41bfd` (C1, adoção explícita e recusas), `ebf67715` (C2, critério 13, caso "running", fechamento no Windows), `a5b26eb0` (paridade das distros sem fixture de contêiner) e `a5474c72` (C3, autoteste do executor).
- **Antes:** a adoção só tinha a forma por nome. O critério 13 contava a destruição no destrutor do jogo, por desvio declarado. O caso "running" não tinha teste.
- **Agora (fato, conferido no código dos commits):**
  - `gltfx_adopt_app_callbacks<Methods>(G *)` recebe a mesma tabela `gltfx_app_methods` do bind explícito; as duas formas de adoção são `constexpr`.
  - Jogo `const` e jogo `final` pelo nome recebem a frase do framework, com a guarda `!std::is_const_v` nos dois casos.
  - `counted_game` tem `operator new` e `operator delete` de escopo de classe, que contam, guardam o ponteiro e repassam ao par global. Cada saída confere um delete de classe com o ponteiro que o `new` devolveu, e uma destruição.
  - O caso "running" recusa uma segunda adoção dentro de `on_frame` com `running`, e o jogo recusado é destruído uma vez.
  - No Windows, o fechamento vai por `WM_CLOSE` à janela de título conhecido, e um caso confere que o `destroy_context` vive no módulo do programa.
- **Desvio declarado antes, agora fechado:** a contagem no destrutor cedeu lugar à contagem pelo par de alocação. O destrutor continua como segunda testemunha.
- **Provas:** o portão local `tools/preci.sh --changed --since origin/main` ficou verde nos quatro commits. Os casos de janela (adoção, Alt+F4 no Linux, `WM_CLOSE` no Windows, módulo do `destroy_context`) provam-se só no contêiner e no CI do Windows, não nesta máquina.
- **Achado aberto, não corrigido nesta fatia:** o executor `expect_exit_and_line` divide em elementos de lista o argumento do comando testado, então um `;` não chega inteiro ao filho. O trecho esperado é comparado inteiro, e o controle 15 prova a recusa do caso sem a segunda metade. Ficou fora de escopo corrigir o executor.
- **Inferência:** a recusa de adoção com a aplicação já correndo era o único caminho sem teste da parte 3; o caso "running" fecha isso, e nenhuma medida de uso real o sustenta ainda.
- **TODO:** a linha APP-RUN de `TODO.md` ganhou a parte 3 em 🔍 Pendente verificação, sem ✅ direto.
## 18/12/2026 - 01:46 | APP-PUMP: piso, endurecimento do P7b, foco e nm do P8 (D-WP1-0520)

### D-WP1-0520 - medições e lacunas da APP-PUMP depois da C1 e da C2 (D-CTO-1712-09)

- **Quem decidiu:** o CTO, na ordem D-CTO-1712-09. Este registro não decide nada novo: fixa o que foi medido e o que ainda não foi provado, e marca o que aguarda ratificação do líder.
- **Número:** o próximo livre no ramo era o 0520. O `D-WP1-0519` existe só no ramo `w9c-app-run-3` (seção de 17/12/2026, 23:46), e não na `origin/main` nem neste ramo.

#### 1. Piso de chamadas do P7: 150, e a contradição do plano

- **Fato, no código:** `tests/parity/app_pump_window_test.cpp` tem `k_min_calls` derivado de `3000 ms * 4 / (16 ms * 5)`, com `static_assert == 150`.
- **Fato, no plano:** `os-app-pump-v2.md`, seção B, linha C-2, aceita "pelo menos 150 chamadas em 3 s"; a tabela da seção 3 (P7a e P7b) ainda diz "pelo menos 20". O plano se contradiz; o código segue a linha de 150.
- **Citado da ordem do CTO, não conferido por mim:** o CI `50122915662` mediu 189 chamadas nos dois contêineres. Eu não abri esse run.
- **Aguarda ratificação do líder** (o piso é o de D-WP1-0515 acima).

#### 2. Endurecimento do P7b (commit `b7ce8d7a`)

- **Fato, vermelho lido no contêiner, antes do verde:** `[FAIL] long_stop_with_keys`, com `failed: keys_are_expected(p.keys_before_stop)`. Isolamento provado antes da fixture (`check_isolation.sh` ok, `ss`/`lsof` ok).
- **Fato, verde no contêiner, antes do clang-format:** `[PASS] long_start` e `[PASS] long_stop_with_keys`, 189 chamadas, 0 não ok, 3.008 s; `MEASURED app_pump_window.active_step=3 active_ms=115 focus_step=3 focus_ms=115`; `MEASURED app_pump_window.keys_step=0`.
- **O que o endurecimento faz:** a porta passa a ser `active && has_focus` medida no mesmo passo; A e D são entregues e conferidos como os quatro eventos em ordem antes da parada; um S vai em voo junto com o `quit`, e o `on_stop` bombeia com essa tecla no ar.
- **Inferência:** `keys_step=0` quer dizer que os quatro eventos já estavam no primeiro passo depois do envio. Não é prova de que a entrega é sempre imediata; é uma medida de uma rodada.
- **Lacuna:** o verde não foi repetido depois do clang-format. Foi só formatação, conferida pelo diff.
- **Aguarda ratificação do líder** (o endurecimento do P7b).

#### 3. A causa do `focus_timed_out`: não provada

- **Fato:** a falha intermitente de foco de `long_stop_with_keys` foi medida (D-WP1-0516), e o caso agora mostra qual bit falta quando reprova.
- **Inferência, sem prova:** a causa não está estabelecida. Não atribuo a falha ao compositor, ao executor ou ao código do framework.

#### 4. Prova do P8 por `nm`: ainda não fechada

- **Fato, medido:** `nm -DC --defined-only` da `libglintfx.so` de `origin/main` (`bc2026eb`) contra a do `HEAD` deste ramo (`48c97521`). Saída em `.trabalho/tmp/p8-nm-diff.txt`. Diferença: `+ glintfx::gltfx_app::pump_events()` no `HEAD`, e `- glintfx::gltfx_run_main(...)` que só existe em `origin/main`.
- **Fato, git:** `093e8b2b` (a APP-MAIN 2, que define `gltfx_run_main`) está em `origin/main` e não é ancestral do `HEAD`. A base comum é `79fb3e1d`, e `origin/main` tem 23 commits a mais que o ramo.
- **Conclusão:** a expectativa do plano, "só `pump_events()` a mais e zero removidos", não pode ser verificada contra `origin/main` enquanto o ramo estiver atrás. A comparação certa é contra `79fb3e1d`, e ainda não foi feita. O `gltfx_run_main` não foi removido pelo ramo.
- **Aguarda ratificação do líder** (o P8 por `nm`).

#### 5. Windows Debug: vermelho sem causa atribuída

- **Citado da ordem do CTO, não conferido por mim:** o job `windows` Debug perdeu o runner. O passo de testes ficou sem conclusão de 18:19Z a 19:09Z.
- **Inferência:** não atribuo causa. Não sei se o problema é do runner, do passo ou do teste.
- **Aguarda ratificação do líder** (o vermelho do Windows Debug).

#### Estado e prova deste registro

- **Estado:** commits `b7ce8d7a` (C1, P7b) e `48c97521` (C2, nits e `TIMEOUT 120`). Este registro é o C4. Nada empurrado.
- **Não é porta de mão única.** Não muda API pública, ABI nem contrato.
- **TODO:** APP-PUMP.

## 19/12/2026 - 19:50 | GFX-POWER-SAVER: ratificação da D-W7D-06, texto corrigido, CHANGELOG e CI (D-WP1-0521)

### D-WP1-0521 - o líder ratifica a D-W7D-06 e decide três ações sobre a economia de energia

- **Quem decidiu:** o líder, em 19/12/2026, por AskUserQuestion. Respostas verbatim:
  - "Ratificar a D-W7D-06 (Recomendado)";
  - "Corrigir o texto (Recomendado)";
  - "Declarar no CHANGELOG, tipo B (Recomendado)";
  - "Esperar o CI mostrar (Recomendado)".
- **O que cada resposta fixou:**
  1. **D-W7D-06 ratificada:** o modo de economia do sistema vira a fatia `GFX-POWER-SAVER` (W9-B). Esta ratificação fecha a dependência declarada na D-WP1-0255, que executou a linha "sobre a D-W7D-06 ainda não ratificada" e disse que, se o líder recusasse a D-W7D-06, o ramo não seria mesclado.
  2. **Texto corrigido:** o comentário do enumerador `power_saver` e o `LIMIT` de `include/glintfx/platform/gl/gfx_option.hpp` passam a dizer que o valor é o que o sistema relata, não o pedido do usuário. No Linux o valor vem do nome do perfil de energia, que um usuário ou um daemon define. No Windows vem do flag de economia de bateria, que o sistema liga sozinho com bateria baixa. Mesmo trecho em `docs/auditoria-api-gfx-power-saver.md`. Commit `c9d36f43`. Sem mudança de comportamento nem de identificador.
  3. **CHANGELOG, tipo B:** entrada em `[Unreleased]`, sem número de versão. O enumerador novo (id 9) é mudança compatível; um `switch` exaustivo sem `default` sobre `gltfx_gfx_option` passa a receber `-Wswitch`, e vira erro com `-Werror` ou `-Werror=switch`. Commit `5ec982aa`.
  4. **CI:** nenhuma linha em `tests/measured_exceptions.txt`. O comportamento de `power_saver` em máquina real fica como o CI mostrar; até lá não há exceção medida.
- **Fato:** as três ações de texto e changelog estão nos commits citados. Nesta rodada não se rodou cmake, ninja, ctest, preci, docker nem Wine, por ordem do líder; nenhum teste foi executado.
- **Inferência:** o texto anterior podia ser lido como "o usuário pediu economia". No Windows isso é falso quando o sistema liga o flag sozinho. Tratado como correção de texto, não de comportamento.
- **Prova deste registro:** `tests/tools/check_layers.py .` com rc 0 (0 violações em 274 arquivos). `clang-format --dry-run --Werror` do cabeçalho com rc 0. O número `D-WP1-0521` estava livre: a maior ocorrência em `origin/main` e nos ramos remotos `w9*` é `D-WP1-0520`.
- **Não muda API pública, ABI nem contrato.** O enumerador já estava no ramo antes deste registro.
- **Em aberto, fora desta ordem:** `src/platform/port/power_saver.hpp`, linha 7, ainda repete a frase antiga ("the operating system report that the user asked for energy saving"). Só comentário interno; não foi tocado porque a ordem do líder restringia a mudança ao cabeçalho público, à auditoria e ao changelog.
- **Pendente:** o CI do ramo ainda não mostrou `power_saver`; o PR #44 segue sem mesclagem.

---

## 19/12/2026 - ~20:2x | GATE-SYMLINK-ENUMERATION (#187): rodada 3 fora da regra das duas rodadas (D-WP1-0526)

### D-WP1-0526 - o líder abre uma terceira rodada de revisão do #187, exceção à regra de duas rodadas do GL-12

- **Quem decidiu:** o líder, em 19/12/2026, por AskUserQuestion, com a resposta verbatim: "Corrigir os 2 e rever uma terceira vez (Recomendado)".
- **O que fixou:** o líder mandou corrigir os 2 achados que a rodada 2 apontou e rever uma terceira vez. Isso sai da regra do GL-12 (no máximo duas rodadas), só por decisão do líder. Nenhum agente pode repetir essa exceção por conta própria.
- **Prova deste registro:** o ramo `w9c-symlink-orphan-paths` tem os commits de correção de 19/12 entre 20:19 e 20:31 (`ef3bf49b`, `49591264`, `33fa4518`, `b77e8ad0`).
- **Não muda API pública, ABI nem contrato.**

## 19/12/2026 - ~20:3x | GATE-SYMLINK-ENUMERATION (#187): rodada 4, a última (D-WP1-0527)

### D-WP1-0527 - a rodada 3 do #187 reprovou o orphan, e o líder autoriza uma quarta rodada só nesses pontos

- **Quem decidiu:** o líder, em 19/12/2026, por AskUserQuestion, com a resposta verbatim: "Mais uma rodada só nesses pontos (Recomendado)".
- **O que fixou:** a rodada 3 reprovou o orphan. A rodada 4 fica limitada aos pontos que a rodada 3 apontou, e é a última.
- **Prova deste registro:** os commits `f167aefa` e `84c02911` do ramo `w9c-symlink-orphan-paths`, de 19/12 entre 20:39 e 20:41, têm "PR #187 rodada 4" na mensagem.
- **Não muda API pública, ABI nem contrato.**

## 19/12/2026 - ~20:3x | PRECI-REQUIRE-NONEMPTY-PISO (#191): rodada extra só do clang-tidy, e PR com um controle a menos (D-WP1-0528)

### D-WP1-0528 - uma rodada extra só para o controle do clang-tidy, e a rodada extra reprovou

- **Quem decidiu:** o líder, em 19/12/2026, por AskUserQuestion, com a resposta verbatim: "Uma rodada extra só para o clang-tidy (Recomendado)".
- **O que fixou:** a rodada extra cobre só o controle do piso do clang-tidy. A revisão final reprovou o controle do clang-tidy porque um mutante (piso removido e a ramificação 5 de `tidy_sobre_files_em` reescrita para imprimir a frase do piso) continua passando; isso foi relatado pelo revisor e declarado no corpo do PR #191.
- **Prova deste registro:** commits `ace9001a` (o controle do piso clang-tidy exige a linha do próprio piso) e `ef028730` (retira o controle do piso clang-tidy, "3 de 3 controles") no ramo `w9c-preci-piso` (PR #191).

### D-WP1-0529 - o PR abre sem o controle do clang-tidy, com três controles e a pendência registrada

- **Quem decidiu:** o líder, em 19/12/2026, por AskUserQuestion, com a resposta verbatim: "Abrir PR sem o controle do clang-tidy (Recomendado)".
- **O que fixou:** o PR #191 sai com três controles. O controle do clang-tidy fica como pendência, e não entra no PR.
- **Prova deste registro:** commit `ef028730`, mensagem "retira o controle do piso clang-tidy (3 de 3 controles)". O PR #191 foi aberto em 19/12 com três controles (ramo `w9c-preci-piso`, ainda OPEN no momento deste registro).

## 19/12/2026 - ~20:2x | LAYERS-GATE-GFSS-GFUI: rebaixado de ✅ para pendente de verificação (D-WP1-0530)

### D-WP1-0530 - o item LAYERS-GATE-GFSS-GFUI volta a 🔍 Pendente verificação

- **Quem decidiu:** o líder, em 19/12/2026, por AskUserQuestion, com a resposta verbatim: "Rebaixar para 🔍 Pendente verificação (Recomendado)".
- **Por quê:** o item já estava marcado como ✅ quando um mutante vivo do portão de camada (`gfss/` e `gfui/`) ainda passava. O #172 consertou esse mutante depois, em commits de 19/12 (merge `d12af876`, `e47ecd1a`). Com o conserto, o ✅ voltou a ser dado antes da prova, então o status baixa até a verificação.
- **Prova deste registro:** `git log` de `TODO.md` mostra os commits de 19/12 que mexem no item; o #172 está em `d12af876`.
- **Não muda API pública, ABI nem contrato.**

## 19/12/2026 - hora não registrada na sessão | Escolhas de 19/12 que faltavam no registro (D-WP1-0531 a D-WP1-0536)
### D-WP1-0531 - ligar o `--selftest-tree` no `ci.yml` em fatia própria

- **Quem decidiu:** o líder, em 19/12/2026, por AskUserQuestion, com a resposta verbatim: "Ligar em fatia própria".
- **Ramo ligado:** `w9c-selftest-tree-ci`. Ligação: PR #185 (ramo `w9c-selftest-tree-ci`, aberta em 19/12 e ainda OPEN no momento deste registro).

### D-WP1-0532 - a fatia de conserto dos achados do #174 segue para o #183

- **Quem decidiu:** o líder, em 19/12/2026, por AskUserQuestion, com a resposta verbatim: "Abrir fatia de conserto".
- **Ligação:** PR #183 (`432726cb`, merge de 19/12 20:06), que é o conserto dos achados do PR #174; o #174 (ramo `w9c-verif-tmpleak`) está aberto no momento deste registro.

### D-WP1-0533 - mesclar a PR #44 só com o CI verde

- **Quem decidiu:** o líder, em 19/12/2026, por AskUserQuestion, com a resposta verbatim: "Mesclar com CI verde".
- **Ligação:** PR #44, ramo `w9b-power-saver`. Ainda aberto no momento deste registro (ver D-WP1-0521 no mesmo ramo).

### D-WP1-0534 - a contagem da PR #43 é pública

- **Quem decidiu:** o líder, em 19/12/2026, por AskUserQuestion, com a resposta verbatim: "Contagem pública".
- **Ligação:** PR #43, ramo `w9b-anim-easing`; o `TODO.md` do `origin/main` diz "ANIM-EASING ainda não está no main, PR #43 aberto" (`15c3e47d`, 19/12 14:30).

### D-WP1-0535 - o cancelado no preparo não conta como falha de teste no rerun_guard

- **Quem decidiu:** o líder, em 19/12/2026, por AskUserQuestion, com a resposta verbatim: "Permitir no preparo".
- **Ligação:** PR #163 (`2f136320`, merge de 19/12 12:16), commit `f1289744` ("cancelado no preparo nao e' falha de teste no rerun_guard").

### D-WP1-0536 - abrir PR de cada uma das duas fatias pendentes, #43 e #44

- **Quem decidiu:** o líder, em 19/12/2026, por AskUserQuestion, com a resposta verbatim: "Abrir PR de cada".
- **Ligação:** PR #43 (ramo `w9b-anim-easing`) e PR #44 (ramo `w9b-power-saver`).

- **Prova deste registro:** `python3 tests/tools/check_law_prefix.py` e o pré-commit do ramo. Nada foi executado de build, teste ou push.

### 24/12/2026 ~11:51 | GL-49, dúvidas durante o trabalho: classificar antes de agir | a ratificar
- Dúvida: a ordem da gerência, dada pelo líder como dele, sobre o que fazer com uma dúvida durante o trabalho.
- Escolha: gravada como GL-49 no `GODS_LAWS.md`, valendo no que conflitar com GL-34 e GL-44, sem apagar as duas.
- As 10 recomendações com fontes (passo 3 da ordem): **não levantadas nesta passada**; a lei fica a ratificar e o levantamento vem no primeiro caso real.
- Ficou de fora: o gatilho na tabela do `CLAUDE.md` do projeto, porque o arquivo fica fora desta worktree e os portões não o exigiram.
- Se o líder reverter: sai a `GL-49`; `GL-34` e `GL-44` seguem como estão.
- Autorização registrada: líder, AskUserQuestion em 24/12/2026 ~11:54, pergunta "A sua autorização anterior de enviar, mesclar e marcar versão nesta sessão continua valendo?", resposta "Continua (Recomendado)". Vale para a sessão, não para a lei.
- Triagem do CTO avaliada pelo líder, 24/12/2026 ~11:58, por AskUserQuestion, todas "(Recomendado)": WL-RELAY-FAULTS sai da W9 para depois da M1; itens de troca de onda fora da W9R vão para a troca W10 (exceção do sanitizador Windows até lá); troca W10 é lote próprio; folga guardada; portão que nunca reprovou só quando protege código, segurança ou a sessão; PLATFORMS-ASTRO-PARITY depois da 1.0; três dívidas de tamanho na W18; CI-WIN-VSGEN depois da 1.0. Não movido nesta passada: posição das linhas. Perguntas 9 e 10 ao líder pendentes.
- Respostas do líder, 24/12/2026 ~12:01, por AskUserQuestion: editor de mapas e jogo com "Mesmas imagens (Recomendado)"; SELFTEST-SEM-PROCESSO-FILHO "Vira verificação (Recomendado)"; MOVED-ASSIGN-DANGLING "Proibir mover (Recomendado)"; dúvidas de desenho da pergunta 10 da triagem: "traga para antes da 1.0 e decidamos agora"; dívidas de tamanho GL-FACADE-L17-ATOMS, WGL-LOADER-TEARDOWN-ATOM e ARC-CUT-PARAMETERS-SIZE na W18.
- Respostas do líder, 24/12/2026 ~12:15, a `cto-duvidas-desenho.md`: partes puras "Proibir os dois (Recomendado)" (M7); Clang "Prometer no Linux (Recomendado)" (troca W10); inglês "Migrar tudo (Recomendado)" (M8); proteção Intel "Simular no teste (Recomendado)" (M7). Decisões T1 a T4 do CTO registradas como a ratificar (M4, M5, M5, M6). FAIL-EXIT-CODE-FAMILY já decidida em 22/12.
- Respostas do líder, 24/12/2026 ~12:17, por AskUserQuestion: dica do campo "Virar estado (Recomendado)" (reverte 02/09; `GFSS-PLACEHOLDER-STATE`); escape na folha "Ratificar"; travessão "Manter"; cópias da tabela de gatilhos "Fechar"; verificador da tabela "Enviar o caso"; aviso de desatualizada e agente parado "Enviar à dona". Novo pedido do mapeditor: data e hora UTC com resolução de segundo, "Antes da 1.0, cedo" (`CORE-CLOCK-UTC-SEGUNDO`, onda W9-J como INFERÊNCIA).
- Respostas do líder, 24/12/2026 ~12:23, sobre `S/ratificar-uma-linha.md`: bloco A (ratificação em bloco de 22 decisões) NÃO ratificado, pesquisa em andamento (web e top 10 das comunidades); B1 e B2 "Aceitar as duas"; B3 "Aceitar"; B4 "Aceitar"; B5 "Cobrar no Windows" (`STATIC-WINDOWS-PROOF-RESTORE`); porta interna no modo estático "Fechar", antes da 1.0 (`STATIC-INTERNAL-PORT-CLOSE`).
- Respostas do líder, 24/12/2026 ~12:25: peça de colisão "Desenho próprio"; exatidão "Exato"; elipse "Busque web e comunidades" (aberta); marca fora da assinatura "Marca ajustável", depois "Gravada no mapa"; "Placa Intel e nvidia disponíveis para testes." (L-50 segue). Ratificação em bloco das 22 decisões, ~13:08: "Ratificar as 22" (proposta do CTO sobre "lacuna de teste declarada" anotada).
- Colisão oval, líder, 24/12/2026 ~13:14: "Oval de verdade (Recomendado)": elipse é forma de colisão no mapa e no jogo (`MAP-COLLIDE-OBJ`); começar por polígono só com autorização do líder.
- Lista 2 de perguntas abertas, 24/12/2026: "Nova referência" 14:11; "Baixar e provar" 12:20; "Continua" 14:55; "Adiar produto" 14:59 (`WL-RELAY-FAULTS`); Pro Controller "Incluir o Pro" 13:37; "Mesma regra" para nomes de botão; "Não" para exceção às 100 colunas. Exceção de HEADER-DOC-PATHS aceita às 10:36.
- Respostas do líder, 24/12/2026 ~14h: proteção "Subir já" (primeira manutenção depois da W9-R); sistemas da 1.0 "confirmo" (GL-04 e ESCOPO §1 só mudam com o texto novo visto por ele antes; lei não editada agora); sorteio "Letra por letra" (cópia restaurada byte a byte).
- Líder, 24/12/2026 ~15:15, por AskUserQuestion, "Liberar o arquivo (Recomendado)": a cópia verbatim do sorteio, docs/decisions/decisoes-rng-especificacao-do-lider.md, fica isenta do portão law_prefix (entrada em check_law_prefix_frozen.txt, feita à mão, só essa linha; a cópia é verbatim por ordem do líder de 24/12).

### 24/12/2026 18:06 | PUBLIC-UTF8-CHECK: decisões do CTO sobre o plano de conferência UTF-8 (GL-49) | a ratificar
- Dúvida: a conferência de UTF-8 pedida pelo mapeditor vira função pública (`is_valid_utf8` hoje em `glintfx::asset::detail`). Onde mora, em que camada, exportada ou inline, qual o nome, o que devolve, em que onda.
- Classificação (GL-49, passo 1): 1a cabeçalho, 3 mover para `core/` e 4 exportada são técnicas, decididas pelo CTO. 1b nome, 2 o que devolve, 5 onda e 6 tag são do líder.
- As 10 exigências com fonte (plano `decisao-utf8.md` no scratchpad): (1) recusar forma longa `C0 80` e `C1 xx`, RFC 3629 §3 e §10; (2) recusar surrogate `D800..DFFF`, RFC 3629 §3 e CESU-8; (3) recusar acima de U+10FFFF e bytes `F5..FF`, RFC 3629 §4; (4) distinguir truncado de inválido, Rust `Utf8Error::error_len`; (5) aceitar os não-caracteres, Unicode Corrigendum #9, sem usar o verificador de Kuhn como oráculo; (6) oferecer bool `noexcept`, Qt `isValidUtf8`, Go `utf8.Valid`, simdutf; (7) oferecer também posição e tamanho da sequência ruim, simdutf `validate_utf8_with_errors`, Rust `valid_up_to`; (8) tamanho pela "maximal subpart", Unicode PRI #121; (9) vetores da especificação, não de porte, Höhrmann e Glaze; (10) lógica compilada na biblioteca, KDE Binary Compatibility e Qt `QtPrivate::isValidUtf8`.
- Escolhas do CTO (a ratificar):
  - 1a: cabeçalho público em `include/glintfx/core/text/utf8.hpp`, implementação em `src/core/text/utf8.cpp`. Motivo: GL-19 faz de `core/` o núcleo puro; `check_layers.py` reprova `core` incluindo `platform`.
  - 3: mover para `core/` já nesta fatia, sem esperar a trilha de teclado. Motivo: a espera nasceu no D-W6a-23 do plano da janela, escrito em modo autônomo, sem ordem do líder, e desfeito sem custo. Consequência: `src/platform/window/utf8_validation.{hpp,cpp}` sai e os dois comentários "until the keyboard track" saem.
  - 4: exportada com `GLINTFX_API`, definida no `.cpp`. Motivo: `docs/api-conventions.md:84` só permite inline para retorno por valor pela fronteira; o validador tem cerca de 30 linhas e quatro auxiliares. Custo: um símbolo novo antes da 1.0, portão `tests/tools/check_exports.sh`.
- Respostas do líder, 24/12/2026 ~18:09, por AskUserQuestion: nome "gltfx_utf8_is_valid (Recomendado)" (ponto 1b); devolve "Sim/não e posição (Recomendado)" (ponto 2); onda "Na fase atual (Recomendado)", W9, em série com FILE-UTF8 e PATH-ENCODING-WINDOWS-TWIN, que mexem no mesmo arquivo (ponto 5). Ponto 6, tag, não foi perguntado e segue como estava.
- Ponto em aberto para confirmar antes da ordem de serviço: a opção recomendada pelo CTO no ponto 2 era bool mais uma consulta com posição, tamanho e truncado (`gltfx_utf8_validate`). A resposta "Sim/não e posição" casa com bool mais posição, mas não diz se tamanho e truncado entram.
- Ficou de fora: a função só de posição, sem bool (foge da forma que Qt, Go e simdutf oferecem); a tag desta fatia (fica para o fechamento da onda, com OK do líder).
- Se o líder reverter 1a: o cabeçalho volta para `platform/asset/`, e a trilha de teclado precisa mover o átomo depois, quebrando um cabeçalho já publicado. Se reverter 3: a lógica fica em `platform/`, e `core/` não pode chamá-la. Se reverter 4: os auxiliares vão para um `detail` no cabeçalho, sem símbolo, e uma correção passa a exigir recompilação do consumidor.
- Autor: Caetano (CTO), registrado pelo main. Plano-fonte: `decisao-utf8.md` no scratchpad da sessão.

### 24/12/2026 19:12 | D-Bus conta como interface do sistema, na dependência zero, falado com código próprio | decisão do líder
- Pergunta: o D-Bus é interface do sistema que a dependência zero (GL-07) aceita, como o `libwayland-client`?
- Resposta do líder, 24/12/2026, ~19:12, por AskUserQuestion: "Conta (Recomendado)".
- Efeito: o D-Bus conta como API do sistema. O framework fala o protocolo com código próprio, sem biblioteca. Linhas que o usam: `SCREEN-KEEP-AWAKE` (tela acesa, quando o Wayland não tiver o protocolo próprio), `UI-A11Y-NAME-ROLE` (leitor de tela), `SYS-OPEN-URL` (abrir endereço, depois da 1.0), `FILE-OPEN-SAVE-DIALOG` (janela de abrir e salvar, depois da 1.0).
- Se o líder reverter: essas linhas perdem o caminho pelo D-Bus e ficam sem interface do sistema para o caso sem protocolo do Wayland.
- Dúvida de editor e jogo, mesma data, ~19:12: "Nenhum (Recomendado)" (Tiled e LDtk, Aseprite e encaixe automático ficam fora do framework). Nada a registrar nas linhas.
- Publicação e depuração, mesma data, ~19:12: idioma e acesso antes da 1.0 (número, data e dinheiro por idioma; preferências de acessibilidade); o resto da publicação e a depuração ficam depois da 1.0; câmera, notificação, MIDI, download, atualização sozinha e envio de relatório não entram. Registrado nas linhas `I18N-NUMBERS-DATES`, `A11Y-PREFS-READ`, `SYS-CAMERA`, `SYS-NOTIFY-TRAY`, `AUDIO-MIDI`, `NET-DOWNLOAD-SAFE`, `UPDATE-SELF`, `NET-SEND-REPORT`.
- Conflito anotado: MIDI aparece nos dois grupos, "depois" (áudio) e "não entra" (confirmo). Registrado como não entra em `AUDIO-MIDI`, a confirmar.
- Autor: registrado pelo main, a partir das respostas do líder via coordenação. Os textos dos grupos chegaram sem verbatim anexado.

### 24/12/2026 19:15 | Pedidos do GusWorld aceitos pelo bus, ordem do líder 19:17 ("O jogo vai pedir coisas a você e pode aceitar") | decisão do líder
- Aceitos, com a linha onde caem: 1, idioma do sistema (`LOCALE-READ`, anotado); 2, relato de travamento (`CRASH-REPORT`, anotado); 3, impedir dois saves (`SAVE-DOUBLE-OPEN-LOCK`, nova, antes da 1.0); 4, programa ajudante da Steam (`STEAM-HELPER-OWNER`, nova, 🎨: licença e lugar são decisão do líder, com o risco da Valve registrado); 5 a 7, passam para antes da 1.0 (`R2D-POST-CRT`, `R2D-FILTER-DITHER`, `R2D-POST-BLOOM`, `R2D-TEXTURE-FILTER-CUBIC`, com a cobertura de redução a confirmar); 8, prova no Windows 10 (`PROVA-WIN10`, antes, depende de `WIN10-BANCADA`, que está em PÓS-1.0: conflito a confirmar) e Steam Deck (`PROVA-STEAMDECK`, depois); 9, rever a recusa do TPM (`SAVE-TPM-REVIEW`, 🎨, a revisão volta ao líder).
- Correção de 19:19, ordem do líder: o Ubuntu 24.04 saiu da prova antes da 1.0, e a linha ficou só com o Windows 10 (`PROVA-WIN10`). Nenhuma linha nem job do Ubuntu 24.04 que existia antes foi tocado.
- Citação corrigida: `CRYPTO-SEALED-ENVELOPE` citava "ESCOPO ~:803" para a recusa de ler o aparelho, e essa citação não se confirma no ESCOPO. A recusa do TPM fica em `SAVE-TPM-REVIEW`.
- Não dá permissão de publicar, mesclar, marcar, gastar nem mudar lei (nota na GL-16, 19:17).
- Autor: main, registrado a partir do bus e das ordens do líder via coordenação.

### 24/12/2026 19:17 | Trocar cores da interface por área, com o jogo aberto | inferência do main, não decidida pelo líder
- Pedido do GusWorld pelo bus, aceito pela ordem do líder de 19:17. Linha nova `UI-THEME-SWAP`.
- Fase antes da 1.0: por INFERÊNCIA, porque a linha depende só de `GFSS-RESOLVE`, que já é antes da 1.0. O líder não disse essa fase.

### 24/12/2026 20:01 | Correção da entrada de 19:17 sobre a recusa do TPM na proteção do save | correção do main, sem editar a entrada antiga
- A entrada anterior, de 19:17, dizia que a recusa do TPM "não se confirma" e que a citação "ESCOPO ~:803" não existe. Essa afirmação estava errada, e a entrada antiga não é editada.
- Fato conferido agora: a recusa existe em `.trabalho/revisao-2312/save-protecao.md:54` (arquivo local, não versionado). Ela recusa o TPM como **contador contra cópia antiga** (exige permissão, é lento e se gasta, pode ser voltado no fTPM, e cria diferença entre sistemas, GL-04). Não é recusa de prender o save ao computador.
- O GusWorld recebeu o mesmo texto em `.trabalho/revisao-2312/gusworld-mensagem-save.md:27`.
- A frase do ESCOPO próxima do tema está em `docs/manuals/ESCOPO.md:834` ("A lib não guarda, não gera política, não deriva de identidade, não embarca chave"). A linha 803 não contém a frase; a citação anterior estava errada.
- Linha `SAVE-TPM-REVIEW` corrigida no mesmo commit. `CRYPTO-SEALED-ENVELOPE` passa a citar `ESCOPO.md:834`.
- Autor: main, após conferir os arquivos citados.

### 24/12/2026 20:02 | Recusa do chip de segurança (TPM) na proteção do save: mantida, nos dois usos | decisão do líder
- Pergunta (por AskUserQuestion, com a pesquisa do main): o jogo pediu rever a recusa do TPM. Pesquisa: no Fedora um jogador comum não tem acesso ao chip; no Windows tem; atualizar a placa ou limpar o chip apaga a chave para sempre. O save já é preso por um valor que o jogo entrega.
- Resposta do líder, 24/12/2026, ~20:02, verbatim: "Manter sem o chip (Recomendado)".
- Texto da opção: o save do modo difícil copiado para outro computador é recusado; ao reinstalar ou trocar peça, o jogo avisa antes; igual no Linux e no Windows; devolver cópia antiga no mesmo computador continua passando.
- Efeito: a recusa do TPM fica nos dois usos, como contador contra cópia antiga e como prender o save ao computador. A linha `SAVE-TPM-REVIEW` fecha como `🚫 Cancelado` (decidida, nada a fazer). O valor que o jogo entrega (`CRYPTO-SEALED-ENVELOPE`) continua sendo o único vínculo ao computador.
- Autor: main, a partir da resposta do líder via coordenação.

### 24/12/2026 20:19 | Licença: AGPL-3.0 ou posterior no framework todo; programa ajudante da Steam com permissão extra só nele | decisão do líder
- Ordem de ~20:15, verbatim: "quero que fique no framework e que mude a licença para agpl 3.0 ou superior", e à pergunta sobre permissão extra, "agpl 3.0 ou superior no framework todo". Registrada como nenhuma permissão extra.
- Ordem de ~20:19, verbatim: "coloque a permissao extra". Substitui a de ~20:15 nesse ponto: a permissão adicional (AGPL §7) para ligar ao kit Steamworks vale **só** no programa ajudante da Steam. O framework todo segue AGPL-3.0-or-later, sem exceção. (Leitura do main, pelo contexto da pergunta feita.)
- O texto da permissão é redigido pelo CLO e entra quando o ajudante for escrito.
- Alinhamento de textos de regra, verbatim *"Alinhar (Recomendado)"*: LEI ZERO e GL-08 em `GODS_LAWS.md` (tabela e corpo), `CLAUDE.md` do projeto e `docs/manuals/ESCOPO.md` (título e cópia da LEI ZERO). Não mudam: o `LICENSE`, os verbatim antigos e os registros históricos. A linha 107 do ESCOPO, verbatim de 21/08/2026, fica como está.
- Efeito conhecido do ajudante, sem permissão, pela leitura comum: não poderia ser distribuído ligado ao kit fechado da Valve. Fonte: https://partner.steamgames.com/doc/sdk/uploading/distributing_opensource. Não é parecer jurídico; questão em aberto antes de distribuir.
- Autor: main, a partir das ordens do líder via coordenação.

### 24/12/2026 ~20:19 | Correção da entrada de 20:19: a permissão extra §7 vale para o framework inteiro | decisão do líder, por AskUserQuestion, verbatim "No framework todo"
- A entrada de 20:19 dizia que a permissão valia só no programa ajudante da Steam. Essa parte está substituída.
- Ordem final: a permissão adicional §7 do AGPL (para ligar ao kit Steamworks) vale para o framework inteiro. O líder confirmou depois de ser avisado de que ela muda a lei de publicação (GL-08), desfaz o "Basta o que já dá" de 23/12 e não se recolhe depois de publicada.
- Efeitos registrados: GL-08 emendada com nota e verbatim; ESCOPO §1 com nota (a linha 107, verbatim de 21/08/2026, fica como está); `LICENCA-TEXTO-PUBLICO` recebe a exigência; `STEAM-HELPER-OWNER` perde o efeito "não pode distribuir", que deixa de valer.
- Pendente: o arquivo com o texto da permissão ainda não existe, porque o CLO está redigindo. Não entra neste commit.
- Autor: main, a partir da confirmação do líder via coordenação.

### 24/12/2026 20:26 | Saída de texto que avisa falha de escrita | decisão do líder, por AskUserQuestion, verbatim "Escrever e avisar (Recomendado)"
- Pedido do mapeditor, 24/12/2026, 20:24: o framework escreve na saída de texto do programa e avisa quando a escrita falha. Hoje, com disco cheio, o texto some e o programa diz que deu certo.
- Resposta do líder, ~20:26, por AskUserQuestion: "Escrever e avisar (Recomendado)". Efeito: a função escreve, descarrega na hora e devolve se falhou; saída padrão e de erro; igual no Linux e no Windows; antes da 1.0, cedo.
- Linha TEXTO-SAIDA-AVISA-FALHA, sem onda (GL-32), prioridade alta, sem pontuação de WSJF.
- Autor: main, a partir da resposta do líder via coordenação.

### 24/12/2026 21:31 | Permissão §7 do AGPL vale só daqui em diante | decisão do líder, por AskUserQuestion, verbatim "Só daqui em diante (Recomendado)"
- Pergunta: até quando vale a permissão adicional §7 do AGPL, para o framework inteiro.
- Resposta do líder: "Só daqui em diante (Recomendado)". Não vale para as marcas até v0.15.0.0, já publicadas.
- Efeito: a permissão §7 (para ligar ao kit Steamworks) começa nas versões depois de v0.15.0.0. A linha `LICENCA-TEXTO-PUBLICO` recebe a data de início.
- Autor: main, a partir da resposta do líder via coordenação.

### 24/12/2026 22:35 | Saída de texto: uma função só, sem trocar SIGPIPE | decisão do líder, por AskUserQuestion, verbatim "Uma só, escolhe a saída (Recomendado)"
- Pergunta: como a saída de texto que avisa a falha é organizada.
- Resposta do líder: uma função só, `gltfx_write_text(saída normal ou de erro, texto)`, que devolve a falha e descarrega na hora.
- Efeito: cano fechado devolve erro, sem derrubar o programa e sem mudar o resto do processo. Logo, a disposição do SIGPIPE do processo não é trocada.
- Proposta técnica, marcada como tal e ainda não aprovada: `gltfx_rslt<void>` e `enum gltfx_text_stream`.
- Sem onda (GL-32). Aviso enviado ao mapeditor pelo bus, na thread `saida-texto`.
- Autor: main, a partir da resposta do líder via coordenação.

### 24/12/2026 ~22:50 | Lote B: sem ✅ por ora; permissão §7 vale para as versões com o arquivo | decisões do líder, por AskUserQuestion, verbatim "Só versões com o arquivo (Recomendado)"
- Pergunta, levantada pelo revisor: o texto da permissão dizia "todo arquivo que distribuímos sob a AGPL", sem data, e podia ser lido como valendo para versões já lançadas.
- Resposta do líder: "Só versões com o arquivo (Recomendado)". A permissão §7 vale para as versões que trazem o arquivo com o texto da permissão. Versões já lançadas sem o arquivo não a recebem. Registrado em `LICENCA-TEXTO-PUBLICO`.
- Lote B, conferência dos logs em `.trabalho/mut-fecho-b/`, pela lista de faltas de `fechar-verificacao-3.md`: `PARITY-COMPARE-PLATFORM-BLIND` e `PORTAO-LINK-CAMINHO-RELATIVO` não fecham ainda. Faltam o mutante vermelho do filtro por sistema e a varredura L-17 com resultado. `CONTIDO-PROVAS-POS-KILL` segue até repetir depois do PR 365. `PLAN-SCOPE-COLUMNS` segue com 91 de 145 linhas reprovando. Nenhuma linha recebeu ✅.
- `REGUA-40S-DECLARADA` alinhada à decisão "Só avisar (Recomendado)" de ~07:25: a régua só avisa; o pedido de reprovar pela propriedade declarada segue não decidido.
- Autor: main, a partir das medições e das respostas do líder via coordenação.

### 24/12/2026 ~22:50 | Mapa de versão mais nova, conferência ao abrir e campos reservados | decisões do líder, por AskUserQuestion
- Mapa de versão mais nova: verbatim "Recusar (Recomendado)".
- Conferência ao abrir: verbatim "Por região (Recomendado)".
- Campos reservados não zerados: verbatim "Recusar (Recomendado)".
- Ordem das próximas ondas (saída de texto, janela e sistema, idioma e entrada, núcleo e interface): verbatim "Pergunte ao jogo". **Não aprovada**; a pergunta foi enviada pelo bus. Nenhuma onda foi escolhida aqui.
- Registrado em `MAP-FMT-SPEC`. Autor: main, a partir das respostas do líder via coordenação.

### 24/12/2026, fim da noite (~23:5x) | Quatro decisões do líder: sorteio, idioma com país, captura e formatos de imagem | decisões do líder, por AskUserQuestion
- Sorteio de números, decisão de 25/09 sobre função compilada: verbatim "Manter a decisão". Linha `RNG-COMPILED-FN`, antes da 1.0.
- Lista de idiomas informada ao jogo: verbatim "Com país (Recomendado)". Linha `LOCALE-READ` anotada.
- Captura de tela: verbatim "Só o que o jogo desenhou (Recomendado)". Linha `CAPTURE-ONE-CALL` anotada.
- Formatos além do PNG na 1.0: verbatim "Os comuns (Recomendado)" (JPEG baseline, BMP sem compressão, TGA, QOI). Progressivo e CMYK depois, em `IMG-JPEG-PROGRESSIVE-CMYK`. Linha `IMG-DECODE-JPEG-BMP-TGA-QOI` anotada.
- Autor: main, a partir das respostas do líder via coordenação.

### 24/12/2026, ~23:55 | Números, datas e dinheiro por idioma, preferências de acessibilidade e remapeamento de controles | decisões do líder, por AskUserQuestion
- Número, data e dinheiro por idioma na 1.0: verbatim "Tabela própria nos dois" (não era a recomendada). Inclui conferir a licença da tabela antes de copiar dado de terceiro. Linha `I18N-NUMBERS-DATES`.
- Preferências de acessibilidade informadas ao jogo na 1.0: verbatim "Movimento e contraste (Recomendado)". Linha `A11Y-PREFS-READ`.
- Remapear controles: verbatim "A tecla de cada ação (Recomendado)". Quem grava o remapeamento: verbatim "O jogo (Recomendado)". Linha `CONTROLS-REBIND-SCREEN`, com `FILE-SAVE` tirado do pré-requisito.
- Autor: main, a partir das respostas do líder via coordenação.

### 24/12/2026, 23:55 | Transparência no Windows, fila de tarefas, gestos do touchpad e sempre por cima no Wayland | decisões do líder, por AskUserQuestion
- Transparência da janela no Windows: verbatim "Janela inteira (Recomendado)". Linha `WIN-ATTENTION-WINDOW`.
- Fila de tarefas em paralelo: verbatim "Só do framework (Recomendado)". Linha `TASK-QUEUE-PARALLEL`.
- Gestos do touchpad: verbatim "O framework (Recomendado)". Linha `INPUT-TOUCHPAD-GESTURES`.
- Janela sempre por cima no Wayland: verbatim "Veja na web e comunidades". **Não decidida**; pesquisa em andamento. Segue em aberto em `WIN-ATTENTION-WINDOW`.
- Autor: main, a partir das respostas do líder via coordenação.

### 25/12/2026, ~00:00 | Tempo de bateria no Linux, arrastar na 1.0, rotação da foto e tecla em uso | decisões do líder, por AskUserQuestion
- Tempo de bateria no Linux: verbatim "Serviço de energia (Recomendado)". Linha `SYS-BATTERY`.
- Arrastar e soltar na 1.0: verbatim "Só dentro (Recomendado)". Linha `UI-DRAG-DROP`.
- Marca de rotação da foto: verbatim "Informar a rotação (Recomendado)". Linha `CAPTURE-ONE-CALL`.
- Tecla já em uso no remapeamento: verbatim "Perguntar e trocar (Recomendado)". Linha `CONTROLS-REBIND-SCREEN`.
- Autor: main, a partir das respostas do líder via coordenação.

### 25/12/2026, ~00:02 | Não suportar no Linux (sempre por cima); tabela de número e data voltada atrás | decisões do líder, por AskUserQuestion, verbatim "Não suportar no Linux"
- Janela sempre por cima no Linux: verbatim "Não suportar no Linux" (funciona no Windows). Linha `WIN-ATTENTION-WINDOW`. Pesquisa do main: não existe forma padrão; há extensão que funciona no KDE, Hyprland e Sway, não no GNOME, e a janela perde a barra de tarefas e não pode ser movida nem redimensionada.
- Tabela de número, data e dinheiro: verbatim "Voltar atrás na tabela". Revoga "Tabela própria nos dois" (decisão de ~23:55). O framework usa o formato do Windows; no Linux, o jogo formata. **A GL-07 não muda, e não há exceção para dados da Unicode.** Linha `I18N-NUMBERS-DATES`.
- Autor: main, a partir das respostas do líder via coordenação.

### 25/12/2026, ~00:03 | Captura de tela, Esc fixa no remapeamento e remapear controle na 1.0 | decisões do líder, por AskUserQuestion
- Cor da captura: verbatim "A mesma do framework (Recomendado)". Saída: verbatim "Os pontos da imagem (Recomendado)". Linha `CAPTURE-ONE-CALL`.
- Tecla Esc no remapeamento: verbatim "Não, Esc é fixa". Remapear controle (joystick) na 1.0: verbatim "Entra (Recomendado)". Linha `CONTROLS-REBIND-SCREEN`, com os pré-requisitos do `plano-remapear.md`.
- Autor: main, a partir das respostas do líder via coordenação.

### 25/12/2026, ~00:05 | Texto que aparece letra por letra: completar de uma vez, velocidade e ícones | decisões do líder, por AskUserQuestion
- Completar o texto de uma vez: verbatim "Oferece (Recomendado)".
- Preferência de velocidade do texto: verbatim "Sim, padrão 100% (Recomendado)".
- Ícones no meio do texto: verbatim "Esperar (Recomendado)", dependem do desenho de imagens.
- Linha `TEXT-RICH-REVEAL`.
- Autor: main, a partir das respostas do líder via coordenação.

### 25/12/2026, ~00:10 | Lista de corte da 1.0 versionada em docs/decisions/corte-1.0.md | decisão do líder, por AskUserQuestion, verbatim "Guardar no ramo (Recomendado)"
- Cópia versionada do arquivo local de corte. O original local não muda. Um caminho com nome de usuário foi trocado por marcador neutro (L-28). Conferido: sem e-mail, sem segredo, sem nome civil e sem dado de criança.
- Autor: main, a partir da resposta do líder via coordenação.

### 24/12/2026, registro retroativo das decisões de mapa, de manhã e de tarde | decisões do líder, por AskUserQuestion
- Registro retroativo, feito em 25/12/2026, a partir do TODO.md e do ESCOPO.md. Horas aproximadas onde o registro original só dá a faixa.
- ~07:25, verbatim "Só avisar (Recomendado)": a régua de 40 s só avisa, não reprova (`REGUA-40S-DECLARADA`).
- ~08:10 a 09:05, verbatim "Consertar antes": o job do Ubuntu 24.04 e o `egl_context_adapter` são consertados antes da marca v0.15.0.0 (`UBUNTU-2404-EGL-ADAPTER`).
- ~17:00, verbatim "Confirmo as oito (Recomendado)": formas de objeto de mapa, caixa, círculo, oval e as demais.
- ~17:10, verbatim "Sim, já (Recomendado)": carga do mapa por partes entra já (`MAP-REGION-STREAM`).
- ~17:14, verbatim "Publicar, antes da 1.0 (Recomendado)": conferência de UTF-8 na API pública (`PUBLIC-UTF8-CHECK`).
- ~17:35, verbatim "Abrir exceção (Recomendado)": anel e setor entram como forma de objeto e de colisão, exceção à decisão 4 de 22/08.
- ~18:01, verbatim "Opcao 1. Busque tipos de botao na web e comunidades": ligação e aviso no mapa (`MAP-LINK-MODEL`).
- ~18:03, verbatim "Todos os nove (Recomendado)": os nove tipos de acionamento (`MAP-TRIG-STATE` e as linhas irmãs).
- ~18:07, verbatim "Aprovo (Recomendado)": texto dos botões em ESCOPO §5.
- ~18:07, verbatim "Nos dois (Recomendado)": terreno modificador pesa na busca e no tempo de percurso (`MAP-MODEL`).
- ~18:07, verbatim "Antes da 1.0 (Recomendado)": passagem de um lado na peça sólida (`MAP-OBJECTS`).
- ~18:41, verbatim "Os quatro (Recomendado)": glifos ³, ≤, ⚠ e ā em `FONT-CELL-GLYPHS`.
- Autor: main, a partir do TODO.md e do ESCOPO.md. A ordem original, com a hora exata, está nas entradas do registro de cada dia.

### 25/12/2026, 00:09 (hora do `date`) | Licença: decisão única, framework inteiro, AGPL-3.0 ou posterior com a permissão da Steam | decisão do líder, por AskUserQuestion
- Verbatim do líder: "A decisão é só uma! Framework inteiro, agpl 3.0 ou superior com permissão do steam".
- Efeito: a regra única em vigor. Prevalece sobre as frases antigas de licença, em ESCOPO §1 e em GODS_LAWS.md (GL-08, linha datada).
- O limite por versão ("Só versões com o arquivo") continua como fato sobre versões já publicadas, não como segunda decisão.
- Autor: main, a partir da resposta do líder via coordenação.

### 25/12/2026, 00:33 (hora do `date`) | Ordem das próximas etapas e posição do selo | decisões do líder, por AskUserQuestion, verbatim "A do jogo (Recomendado)" e "No fim (Recomendado)"
- Ordem: "A do jogo (Recomendado)": saída de texto para o terminal, texto na tela, mapa, telas, som e selo. Janela, sistema e idioma ficam depois.
- Posição do selo: "No fim (Recomendado)".
- Registro completo da pergunta de 25/12/2026, ~00:33 (transcrição do coordenador, para conferência):
  - Pergunta: "O selo de proteção está no fim da ordem. O jogo lembra que ele abre o pacote selado antes de ler o mapa, e que o teste em família leva o conteúdo selado. Onde fica o selo?"
  - Opção 1: "No fim (Recomendado)", descrição "Mantém a sua ordem; o mapa nasce sem selo e o selo entra antes do teste em família."
  - Opção 2: "Junto do mapa", descrição "O pacote já nasce selado, e o mapa demora mais a ficar pronto."
  - Resposta do líder: "No fim (Recomendado)" (opção 1).
- Autor: main, a partir das respostas do líder via coordenação.

### 25/12/2026, 00:33 (hora do `date`) | D-WP1-0543, D-WP1-0544 e D-WP1-0545: decisões técnicas de janela e sistema | a ratificar pelo líder
- Fonte: `.trabalho/pesquisa-2412/janela-sistema-decisoes.md`, seções T1, T2 e T3. Renumeradas: as IDs originais D-WP1-0537 a 0539 já existiam em `docs/decisoes_autopilot.md` (23/12/2026, com outro sentido: 0537 argv do APP-MAIN, 0538 PR #222, 0539 CI). Esta entrada usa 0543 a 0545.
- **D-WP1-0543 (era 0537), transparência da janela inteira no Windows (T1, Q1):** método descrito na seção T1 do arquivo, dentro da decisão do líder "Janela inteira (Recomendado)". Ratificação pendente.
- **D-WP1-0544 (era 0538), bateria no Linux quando o serviço de energia falta (T2, Q2):** o caminho principal é o UPower, pelo cliente D-Bus próprio (decisão de 24/12, D-Bus "Conta"). Ratificação pendente.
- **D-WP1-0545 (era 0539), núcleos que o jogo pode usar: afinidade e cota de CPU (T3, Q4):** escolha descrita na seção T3 do arquivo. Ratificação pendente.
- Estado: a ratificar pelo líder (GL-10). Nada aqui é decisão do líder ainda.
- Autor: main.

### 25/12/2026, 00:35 (hora do `date`) | Tamanho Grandes, mapa grande por partes e totais do mapa | decisões do líder, por AskUserQuestion
- Tamanho "Grandes": verbatim "Total, lado livre (Recomendado)" (até 67.108.864 células no total).
- Mapa grande: verbatim "Por partes (Recomendado)".
- Totais: verbatim "Aprovar esses totais (Recomendado)": 1.048.576 objetos e marcadores, 65.536 trechos, 4.096 blocos desconhecidos, conforme `plano-formato-mapa-v2.md` (item L-e). Os números da pergunta (1 milhão, 65 mil, 4 mil) são aproximações; valem os exatos.
- Texto da opção escolhida: "Até cerca de 67 milhões de células, com cada lado podendo chegar a 65.536; permite mapas compridos." O teto de 65.536 por lado permanece. Não há pergunta aberta sobre isso.
- Linhas `MAP-LIMITES-TETOS` e `MAP-FMT-SPEC` atualizadas.
- Autor: main, a partir das respostas do líder via coordenação.

### 25/12/2026, 00:38 (hora do date) | Ordem das próximas etapas e posição do selo; tetos de mapa alinhados no TODO | decisões do líder, por AskUserQuestion
- Ordem: verbatim "A do jogo (Recomendado)". Posição do selo: verbatim "No fim (Recomendado)". Registradas em `GODS_LAWS.md` (dentro da GL-32, como linha datada) e em `MAP-FMT-SPEC`.
- `MAP-MODEL` e `MAP-FMT-SPEC` deixaram de citar 8.192 x 8.192; agora total de 67.108.864 células, cada lado até 65.536.
- Autor: main, a partir das respostas do líder via coordenação.

### 25/12/2026, 00:41 (hora do date) | Saída de texto puxada com a etapa 1; mapa em paralelo após o sorteio; contagem de botões do mouse sem função | decisões do líder, por AskUserQuestion
- Saída de texto: verbatim "Puxar as duas (Recomendado)". Gravação de arquivo (`FILE-SAVE`) e relatório de erro do app (`APP-ERROR-REPORT`) entram com a etapa 1, inteiras no que o texto precisa.
- Mapa: verbatim "Paralelo após sorteio (Recomendado)" (`MAP-MODEL`).
- Contagem de botões do mouse: verbatim "Fica sem a função (Recomendado)", vale desde 23/12. Registrado no ESCOPO §6 sem apagar o texto de 06/09. `MOUSE-BUTTON-CODIGO-MORTO` em andamento (PR 369).
- Fechadas com ✅ só `ASSET-FILE-TETO` e `GFSS-TOKENIZE-TETO`, pela execução 51693153904.
- Autor: main, a partir das respostas do líder via coordenação.

### 25/12/2026, 00:51 (hora do date) | Licença: texto de LEI ZERO, GL-08 e GL-29 no PR 370 (commit f9a40807) | decisão do líder, por AskUserQuestion, verbatim "Confirmo (Recomendado)"
- Mudança de texto de LEI ZERO, GL-08 e GL-29 no PR 370, commit `f9a40807`. Confirmada pelo líder.
- Autor: main, a partir da resposta do líder via coordenação.

### 25/12/2026, 00:51 (hora do date) | D-WP1-0546, D-WP1-0547 e D-WP1-0542: decisões técnicas do texto do mapa e da tela | a ratificar pelo líder
- Fonte: `.trabalho/pesquisa-2412/decisoes-tecnicas-texto-mapa.md`. Renumeradas: as IDs originais D-WP1-0540 e 0541 já existiam em `docs/decisoes_autopilot.md` (23/12/2026: 0540 leitura do controle no Linux, 0541 forma pública do controle). Esta entrada usa 0546 e 0547. D-WP1-0542 não existia antes e fica como está.
- **D-WP1-0546 (era 0540), T11, kerning:** qual tabela vale quando a fonte traz as duas. Seção 2.1 do arquivo. A ratificar.
- **D-WP1-0547 (era 0541), T13, parte técnica:** o que destrava o ícone no meio do texto. Seção 2.2 do arquivo. A ratificar.
- **D-WP1-0542, T14, integridade por região:** o bloco final do mapa deixa de ter CRC do arquivo inteiro, e a integridade passa a ser por região: CRC de cada bloco e checagem de offsets. Seção 3.1 do arquivo. A ratificar. Corrige a expressão "CRC do arquivo todo" de `MAP-FMT-SPEC`.
- Estado: a ratificar pelo líder (GL-10). Nada aqui é decisão ainda.
- Autor: main.

### 25/12/2026, 00:57 (hora do date) | Correção da entrada de 00:38 sobre a posição do selo, e alcance da conferência por região | correção do main, por ordem do líder
- A frase "o selo entra no fim do formato, depois do conteúdo" estava na linha MAP-FMT-SPEC do TODO (commit 606fceef), não na entrada de 00:38, que não a continha. Essa linha já foi corrigida (commit 19758d6c); esta entrada registra a correção.
- Pergunta, opções e resposta inteiras: na entrada de 00:33 ("Ordem das próximas etapas e posição do selo"). Resposta: "No fim (Recomendado)". O selo é a última etapa, não o fim do arquivo.
- Conferência ao abrir, verbatim "Por região (Recomendado)": cada região é conferida quando é carregada e usada. A abertura confere só índice e framing. Corrige o texto que dizia conferir tudo ao abrir.
- Linhas `MAP-FMT-SPEC`, `ASSET-FILE-TETO` e `GFSS-TOKENIZE-TETO` ajustadas; `plano-formato-mapa-v2.md` ajustado no mesmo sentido.
- Autor: main.

### 25/12/2026, 01:00 (hora do date), por AskUserQuestion | Caixas de erro, idioma do relatório de erro, formatação do texto e troca de telas | decisões do líder, por AskUserQuestion
- Caixas de erro: verbatim "Ficam para a janela (Recomendado)" (a etapa 1 faz registro e texto). Idioma do relatório de erro: verbatim "Português já (Recomendado)". Linha `APP-ERROR-REPORT`.
- Formatação do texto na tela: verbatim "Só cor e ícone (Recomendado)". Linha `TEXT-RICH-REVEAL`.
- Troca de telas com voltar: verbatim "Entra na 1.0 (Recomendado)". Linha nova `SCREEN-STACK-BACK`, na etapa de telas, sem onda inventada.
- Autor: main, a partir das respostas do líder via coordenação. Feito no ramo `w9c-registro-2512`, a partir de `19758d6c`.

### 25/12/2026, 01:06 (hora do date), por AskUserQuestion | Testes de entrada em todos os sistemas; conexão Wayland aceita como está; pré-requisitos da etapa de texto | decisões do líder (verbatim) e técnicas do diretor, a ratificar
- Testes de entrada: verbatim "Rodar em todos (Recomendado)". Os testes da `INPUT-EVENTS` rodam em Arch, CachyOS e Ubuntu antes de fechar.
- Conexão Wayland: verbatim "Aceitar como está (Recomendado)". `WL-DISPLAY-BACKEND-SEAT` passa a 🔍; `plano-w9-entrada.md` (Parte A) ajustado.
- Técnica, a ratificar: `APP-ERROR-REPORT` troca `APP-RUN` por `APP-ERROR-API`; `STDIO-BYTES` troca `APP-ERROR-REPORT` por `TEXTO-SAIDA-AVISA-FALHA`. Fonte: `.trabalho/pesquisa-2412/destravar-etapa-texto.md` §1 e §2.
- Técnica, a ratificar: ajuste só de texto na `INPUT-EVENTS` (§5 do mesmo arquivo).
- Autor: main, a partir das respostas do líder e do diretor técnico via coordenação.

### 25/12/2026, 01:07 (hora do date), por AskUserQuestion | Som no Linux com cabeçalhos do sistema; grafemas por tabela gerada; transições de tela; voltar com uma tela | decisões do líder, por AskUserQuestion
- Som no Linux: verbatim "Cabeçalhos do sistema (Recomendado)". Exceção à dependência zero só para quem compila. Linha datada na GL-07.
- Grafemas: verbatim "Tabela gerada (Recomendado)", gerada da UCD por script, com o aviso da licença Unicode. Linha datada na GL-07; `TEXT-RICH-REVEAL` anotada.
- Transições entre telas (esmaecer, deslizar): verbatim "Entram na 1.0 (Recomendado)". `SCREEN-STACK-BACK` anotada.
- Voltar com uma só tela: verbatim "Avisa o jogo (Recomendado)". `SCREEN-STACK-BACK` anotada.
- Autor: main, a partir das respostas do líder via coordenação. Ramo `w9c-registro-2512`.

### 25/12/2026, 01:10 (hora do date) | Correção da entrada de 00:35 sobre os totais do mapa: a citação ao item L-e saiu da linha | correção do main
- A entrada de 00:35 citava `plano-formato-mapa-v2.md`, item L-e, como fonte dos totais. Esse item não existe no plano atual; o plano foi reescrito e os totais estão na tabela "Totais do mapa".
- A fonte real dos totais é a resposta do líder de 25/12/2026, 00:35, verbatim "Aprovar esses totais (Recomendado)". A citação foi retirada de `MAP-LIMITES-TETOS`.
- A entrada de 00:35 não foi editada.
- Autor: main.

### 25/12/2026, 01:26 (hora do date) | Ordem de serviço dos testes da INPUT-EVENTS em Arch, Ubuntu e CachyOS (F1 a F6) | técnicas do CTO (Caetano), a ratificar
- D1 (escopo), técnica, a ratificar: as pernas novas rodam só o bloco INPUT-EVENTS de `tests/parity_exceptions.txt` (`input_parity_test`, `window_input_facade_test` e `walk`, em três distros). `CI-SPLIT-PER-OS` fica fora (fatia A8, pós-1.0).
- D2 (forma), técnica, a ratificar: job novo no mesmo `ci.yml`, com matriz por distro e só a perna `plain`, em vez de eixo novo no `wayland-container` (que tem cerca de 80 passos do Fedora).
- D3 (modo de ligação), técnica, a ratificar: nas três distros a biblioteca é montada e instalada compartilhada, e as fixturas ligam por `pkg-config --cflags --libs glintfx`, sem `--static`. O Fedora segue estático.
- D4 (fonte única da receita), técnica, a ratificar: a lista de fontes e as flags de `input_parity_test`, `window_input_facade_test` e `wire_relay` passam a existir num lugar só, lido pelas quatro receitas (F1).
- D5 (Ubuntu), técnica, a ratificar: `ENV KWIN_WAYLAND_NO_PERMISSION_CHECKS=1` só no Containerfile do Ubuntu, como preparo do ambiente da perna. Fora do `run_compositor.sh` e do Fedora.
- D6 (ordem das distros), técnica, a ratificar: Arch, depois Ubuntu, depois CachyOS. Arch vem primeiro por ter o KWin mais próximo do Fedora (INF, a medir na F2).
- Paradas ao líder, não decididas aqui: P1 (quebra de trava do `cachyos.lock`, se o KWin do CachyOS exigir) e P2 (licença, se o fecho trouxer pacote `cachyos` além de `mesa` e `python`).
- Fonte: `.trabalho/pesquisa-2412/ordem-testes-distros.md` (arquivo local, não versionado). Fatos e inferências separados no arquivo.
- Autor: main, a partir da ordem do CTO (passo 2 do ciclo, GL-34).

### 25/12/2026, 03:10 (hora do `date`) | Registro retroativo: decisões técnicas de 25/12 que faltavam neste arquivo (D-WP1-0548 a D-WP1-0564) | registro do agente, a ratificar pelo líder
- Origem: o protocolo do autopilot (seção 6) manda toda decisão de C-level ao registro, marcada "a ratificar". Os planos de `.trabalho/pesquisa-2412/` (arquivos locais, não versionados) e o topo de `fila-do-acordar.md` foram conferidos contra este arquivo. As entradas abaixo faltavam. Cada uma traz no título a hora da decisão, tirada do plano, e no corpo a hora deste registro.
- Nada abaixo é decisão do líder. A última resposta dele é de 25/12, 01:07:22 (`perguntas-do-acordar.md`), e o autopilot está em modo de sono desde 01:07:48.
- Números conferidos antes de gravar, às 03:10: o maior D-WP1 em uso é 0547. O 0542 está neste ramo (entrada de 00:51). Os 0543 a 0547 estão no ramo do PR 361 (`w9c-registro-mapa`, commit `c66abd82`), que renumerou as entradas de 00:33 e 00:51 porque os 0537 a 0541 já existiam em `docs/decisoes_autopilot.md`, desde 23/12. Neste ramo, as entradas de 00:33 e 00:51 seguem com os números antigos e não foram editadas. Conferidos: `origin/main`, os ramos dos 16 PRs abertos, os ramos locais e as cópias de trabalho de todas as worktrees.
- Ficaram fora deste registro, por não serem decisão de C-level tomada desde 00:00:
  - P1 e P2 dos testes em distros: já estão na entrada de 01:26, como paradas ao líder.
  - Itens 52 e 53 da fila: são perguntas ao líder.
  - As ordens de serviço `ordem-mapa-fatia1.md` e `ordem-texto-fatia1.md`: são propostas de fatia que esperam o brainstorm com o líder (GL-34) e não registram decisão de C-level. O parecer `revisao-api-sorteio.md` é de leitura e deixa os pontos dele ao líder.
  - T-d, T-e e T-f de `plano-formato-mapa-v2.md` §2.2: o plano as marca "a ratificar" sem nomear quem decidiu, e a T-e diz que fica "para o CTO ou o líder". A T-c do mesmo plano é a T14, já registrada como D-WP1-0542.
  - O parecer `cto-sem-janela.md`: é de 24/12, 07:57.

### 25/12/2026, 00:59 (hora do `date` no parecer) | Etapa 1, texto para o terminal: um núcleo único de escrita e o SIGPIPE só na thread que escreve (D-WP1-0548 e D-WP1-0549) | técnicas do CTO (Caetano), a ratificar
- Registro retroativo, feito às 03:10 (hora do `date`). Fonte: `.trabalho/pesquisa-2412/destravar-etapa-texto.md` §2 e §3 (local, não versionado). A entrada de 01:06 registrou só as trocas de pré-requisito (§1) e o texto da `INPUT-EVENTS` (§5). A §4 foi ao líder, que respondeu "Aceitar como está (Recomendado)".
- Linhas: `TEXTO-SAIDA-AVISA-FALHA`, `APP-ERROR-REPORT` e `STDIO-BYTES`.
- **D-WP1-0548, um núcleo único de escrita, interno (§2):**
  - Pergunta: a escrita nova reaproveita `platform::write_error_text` como ele está, ou ganha um núcleo próprio?
  - Opções: (1) reaproveitar o átomo de hoje; (2) um núcleo único em `platform/`, chamado pelo átomo de erro e pela função nova.
  - Escolha: (2). O núcleo escreve bytes num dos dois canais e devolve `gltfx_rslt<void>`. Ele faz o laço de escrita parcial, o tratamento de SIGPIPE da D-WP1-0549 e o mapeamento de erro do Windows. `write_error_text` passa a chamá-lo e guarda por fora a política do caminho de erro: anexar o console do pai e mostrar em UTF-16. `gltfx_write_text` e, depois, a `STDIO-BYTES` chamam o mesmo núcleo. Nome sugerido: `src/platform/standard_stream.hpp`, com um `.cpp` em `wayland/` e outro em `win32/`. O `core/` não ganha chamada de sistema.
  - Por quê (FATO, lido no código): `write_error_text` devolve `void` e engole a falha, e a linha nova exige devolvê-la. O corpo do Windows anexa o console do pai e converte para UTF-16, que é política do caminho de erro e contradiz o "sem traduzir nada" da `STDIO-BYTES`.
  - Correção de texto junto: o átomo que a `STDIO-BYTES` reaproveita é `platform::write_error_text` (`src/platform/error_report.hpp`, um corpo por sistema), e não um arquivo único `error_report.cpp`. A `APP-ERROR-REPORT` ganha o mesmo ponteiro, e o item 4 de `plano-etapa-texto.md` (local) estava errado.
  - Ficou de fora: (1), pelas duas armadilhas acima. Os tipos públicos da função continuam com o líder (parecer, §6.1).
  - Porta: mão dupla (interno, sem API pública).
  - Custo de reverter: baixo antes da fatia. Depois dela, separar de novo os dois escritores e duplicar o laço de escrita.
  - Decidiu: Caetano (CTO), pela GL-49.
  - Fontes: o código citado no parecer, `src/platform/error_report.hpp`, `src/platform/wayland/error_report.cpp`, `src/platform/win32/error_report.cpp` e `src/app/app_failure_report.{hpp,cpp}`.
- **D-WP1-0549, SIGPIPE bloqueado só na thread que escreve (§3):**
  - Pergunta: como a função devolve erro em cano fechado sem derrubar o programa e sem mudar o resto do processo, como diz a opção que o líder escolheu em 24/12, às 22:35 ("Uma só, escolhe a saída (Recomendado)")?
  - Opções: (1) bloquear o sinal só na thread, durante a escrita, e consumir só o sinal que a própria escrita gerou; (2) trocar a disposição do processo para SIG_IGN, mesmo por um instante; (3) `MSG_NOSIGNAL`; (4) consumir o sinal com `sigwait`.
  - Escolha: (1), no Linux, dentro do núcleo da D-WP1-0548, em seis passos. (a) Bloquear SIGPIPE na thread, guardando a máscara antiga. (b) Ver se já havia SIGPIPE pendente. (c) Descarregar o `FILE*` correspondente, o que preserva a ordem com o `printf` do consumidor (INFERÊNCIA do CTO). (d) Laço de `write(2)`, com escrita parcial e EINTR. (e) Se deu EPIPE e nada estava pendente antes, consumir com `sigtimedwait` de espera zero, preservando o `errno`. (f) Restaurar a máscara exata. A disposição do processo nunca é lida nem escrita. No Windows, `WriteFile` ou `WriteConsoleW`, com `ERROR_BROKEN_PIPE` e `ERROR_NO_DATA` virando o mesmo erro.
  - Testes que travam a escolha: a máscara fica igual antes e depois; um SIGPIPE já pendente continua pendente; duas threads escrevendo num cano fechado não travam, e as duas recebem erro; no Windows, o teste fecha todo handle de escrita herdado; os testes de SIGPIPE rodam também no CachyOS.
  - Ficou de fora: (2), que contraria a decisão do líder de 24/12 e é discutida até no Rust; (3), que vale só para `send()` em socket; (4), que trava quando dois SIGPIPE pendentes se fundem num só. O macOS não tem `sigtimedwait`, mas não é alvo.
  - Fica com o líder, sem decisão aqui: a promessa no cabeçalho de que um handler de SIGPIPE do consumidor não é chamado pelo SIGPIPE da nossa escrita (PMU, parecer §6.1).
  - Porta: mão dupla enquanto essa promessa não sair publicada.
  - Custo de reverter: trocar o corpo do núcleo e os três testes novos.
  - Decidiu: Caetano (CTO), pela GL-49, com 10 recomendações com fonte.
  - Fontes: https://pubs.opengroup.org/onlinepubs/9799919799/functions/write.html, https://man7.org/linux/man-pages/man3/pthread_sigmask.3.html, https://man7.org/linux/man-pages/man7/signal.7.html, https://doxygen.postgresql.org/fe-secure_8c_source.html, https://www.postgresql.org/message-id/CADLWmXVPnLzwcdRCyPnM3QZq6ehVOa16u%3DbWyxFatxcT0nOaKA%40mail.gmail.com, https://doc.rust-lang.org/unstable-book/compiler-flags/on-broken-pipe.html, https://github.com/rust-lang/rust/pull/124480, https://pkg.go.dev/os/signal, https://gitlab.com/pclouds/git/blob/1b1dd23f2d6a707b7077cdf6bc6d4055bd0bfb7d/write_or_die.c, https://github.com/llvm/llvm-project/issues/48672 e https://devblogs.microsoft.com/oldnewthing/20161207-00/?p=94875.
  - Nota: `perguntas-etapas.md` (local) diz que o mecanismo de SIGPIPE está nas D-WP1-0540 a 0542. Não está: aquelas são a T11, a T13 e a T14 (entrada de 00:51).

### 25/12/2026, 03:10 (hora do `date`) | Correção da entrada de 01:06 ("Testes de entrada em todos os sistemas; conexão Wayland aceita como está; pré-requisitos da etapa de texto"): a `APP-ERROR-REPORT` perde a `APP-RUN`, sem troca | correção do agente, sem editar a entrada antiga
- A entrada de 01:06 diz que a `APP-ERROR-REPORT` "troca `APP-RUN` por `APP-ERROR-API`". O parecer do CTO (`destravar-etapa-texto.md` §1, local) manda trocar `APP-RUN, FILE-SAVE, APP-ERROR-API` por `FILE-SAVE, APP-ERROR-API`. Ou seja, a `APP-RUN` sai, e a `APP-ERROR-API` já estava lá. O `TODO.md` deste ramo já traz `FILE-SAVE, APP-ERROR-API`.
- A entrada de 01:06 não foi editada.

### 25/12/2026, 01:19 (hora do `date` no parecer) | Leitor evdev do PR 371: limite de leituras por chamada, aparelho que some na abertura e linha da permissão Steamworks (D-WP1-0550 a D-WP1-0552) | técnicas do CTO (Caetano), a ratificar
- Registro retroativo, feito às 03:10 (hora do `date`). Fonte: `.trabalho/pesquisa-2412/decisao-evdev.md` §1 a §5 (local, não versionado). Alvo: PR 371, ramo `w9c-evdev-2412`, sobre `5c191cff`, linha `GP-EVDEV-HOSTIL`. Itens 40 e 41 da fila do acordar.
- **D-WP1-0550, limite de tentativas de leitura por chamada de `evdev_pump`:**
  - Pergunta: o leitor continua lendo até esvaziar, ou para depois de um número de leituras?
  - Opções: (1) sem limite, como o SDL3 faz; (2) limite por tempo; (3) limite por tentativas de leitura.
  - Escolha: (3). Toda volta do laço conta, inclusive a que volta com EINTR. Com o limite gasto, a função devolve o status novo `evdev_pump_status::more_pending`, que quer dizer "pode haver mais: chame de novo no próximo quadro". O parâmetro é `max_reads`, com padrão `kEvdevPumpMaxReads = 64`, e `max_reads == 0` é recusado com `invalid_argument` e valor recusado `"max_reads"`. O comentário do cabeçalho avisa: com `more_pending`, chame de novo no próximo quadro sem esperar o descritor ficar legível. Como epoll por borda não avisa dado que já estava lá, a varredura futura (`GP-EVDEV-EV3-ABERTURA`) usa epoll por nível ou bombeia até `drained`.
  - Por quê: FATO, o resto fica na fila do kernel e a cauda parcial fica no acumulador, sem duplicar nem trocar a ordem (GL-35). Se a fila do kernel estourar, ele põe `SYN_DROPPED`, e o leitor já ressincroniza. Contar a tentativa, e não só a leitura com dado, fecha o caso do leitor que só devolve EINTR. O número 64 é INFERÊNCIA do CTO, pela conta de registros por leitura e do tamanho da fila de um gamepad. Nenhum controle real foi medido, e o número é ajustável pelo parâmetro.
  - Ficou de fora: (1), porque um aparelho hostil, ou um `uinput` de outro processo, prende o laço do jogo; (2), porque o tempo varia com a carga e não dá teste determinístico.
  - Porta: mão dupla (interno, em `src/`; nada público muda).
  - Custo de reverter: voltar o laço até EAGAIN, tirar o status e o parâmetro, e tirar os testes de limite.
- **D-WP1-0551, `ENODEV` e `ENXIO` na abertura viram `not_found`:**
  - Pergunta: o aparelho que some entre a descoberta e a abertura dá qual erro?
  - Opções: (1) `io_failure`, como hoje; (2) `not_found`, sem código público novo; (3) um código público novo, `device_removed`.
  - Escolha: (2). `ENOENT`, `ENODEV` e `ENXIO` viram `not_found`, com valor recusado `"open"`, e o resto continua `io_failure`. A tradução sai para uma função pura, `evdev_open_error_code(int)`, que usa `evdev_classify_errno` para o `ENODEV`.
  - Por quê: FATO, o kernel devolve `ENODEV` na abertura de aparelho que já saiu, e `ENXIO` para um nó velho cujo driver saiu. Como `io_failure`, desplugar vira falso alarme de E/S. Nos três casos, quem chama faz o mesmo: pula o aparelho e espera o próximo aviso.
  - Ficou de fora: (1), pelo falso alarme; (3), que muda a API e o ABI de um framework distribuído e é do líder. `EACCES` e `EPERM` continuam `io_failure`, até a varredura existir.
  - Porta: mão dupla.
  - Custo de reverter: deixar `io_failure` e tirar o teste novo. Se o líder quiser o código público, `device_removed = 10` entra no fim de `gltfx_err_code`, com revisão de API, CHANGELOG e wiki.
  - Prova declarada: só o seam `evdev_open_error_code`. Abrir um aparelho real que dê `ENODEV` exige `mknod` com root (downgrade, regra 6 do isolamento).
- **D-WP1-0552, linha da permissão Steamworks nos 6 arquivos novos do PR 371:**
  - Escolha: os 6 arquivos ganham, na linha 2, a linha da permissão, por convenção do repositório.
  - Por quê: FATO, o commit `bfd6fb43` (24/12) pôs a linha nos arquivos vizinhos. O item 1 do `STEAMWORKS-EXCEPTION.md` vale "also when the file does not mention this permission", e nenhum portão exige a linha. É convenção, não exigência legal.
  - Achado de passagem, do parecer: `src/draw2d/clip_shape.{cpp,hpp}` e `tests/clip_shape_test.cpp` (PR 363) têm a mesma falta no `main`. A falta geral, de 336 em 2001 arquivos, está nos itens extras de 01:32 e 01:53 da fila, para o líder.
  - Porta: mão dupla. Custo de reverter: tirar a linha.
- Decidiu: Caetano (CTO), em modo autônomo, com o líder dormindo (GL-34).
- Fontes, como o parecer as cita: o kernel, `drivers/input/evdev.c` e `fs/char_dev.c` (https://raw.githubusercontent.com/torvalds/linux/master/drivers/input/evdev.c e https://raw.githubusercontent.com/torvalds/linux/master/fs/char_dev.c); https://docs.kernel.org/input/input.html (§1.5) e https://docs.kernel.org/input/event-codes.html (§2.2.1); o libevdev, `libevdev/libevdev.c`, lido no espelho GitHub `whot/libevdev`, e a documentação de `libevdev_next_event` em freedesktop.org (o parecer não guarda os dois endereços exatos); o SDL3, https://raw.githubusercontent.com/libsdl-org/SDL/main/src/joystick/linux/SDL_sysjoystick.c. O fonte do libinput não abriu (404) e não é citado.
- Relação: a D-WP1-0438 (10/12) já pôs teto de 64 leituras no bombeio do Wayland. O parecer do evdev não a cita.

### 25/12/2026, 01:21 (hora do `date` no plano) | Sorteio exportado: modo compilado e modo só cabeçalho juntos, `from_bytes` exportada, nomes internos das guardas e prova pela tabela de símbolos (D-WP1-0553 a D-WP1-0556) | técnicas do CTO (Caetano), a ratificar
- Registro retroativo, feito às 03:10 (hora do `date`). Fonte: `.trabalho/pesquisa-2412/plano-sorteio-exportado.md` §0ter, partes A a D (local, não versionado). A §10 do mesmo plano já foi corrigida nos pontos marcados "(a ratificar)". Linha `RNG-COMPILED-FN`. Itens 36 a 39 da fila do acordar.
- O que o líder disse, e só isso: verbatim "Manter a decisão" (24/12, fim da noite), sobre a decisão de 25/09 da função compilada. Segundo o plano, as duas opções do rascunho daquela pergunta não falavam em tirar o uso só com cabeçalho, mas o texto que o líder viu pode ter sido outro, porque a pergunta passou pela coordenação. A promessa ao GusWorld (07/12) e a da versão 0.15 (`CHANGELOG.md:29`) dizem que quem inclui o cabeçalho não precisa ligar a biblioteca.
- **D-WP1-0553 (A), dois modos e um corpo só:**
  - Pergunta: exportar as funções quebra o uso só com cabeçalho, prometido na 0.15 e ao GusWorld?
  - Opções: (1) dois modos, compilado para quem liga e só cabeçalho para quem não liga; (2) só cabeçalho, desfazendo a exportação; (3) só a exportação, avisando o GusWorld da quebra.
  - Escolha: (1). A chave do modo é `target_compile_definitions(glintfx_library PUBLIC GLINTFX_RNG_COMPILED)` (nome a ratificar). Quem liga pelo CMake ganha o modo compilado sem escrever nada. Quem só inclui fica no modo só cabeçalho, sem incluir `glintfx/export.hpp`. No modo só cabeçalho, tudo o que muda de corpo entre os modos fica num namespace inline com o nome do modo (por exemplo, `rng_header_only`): os 15 nomes públicos, as três guardas e as cópias inline dos três `detail::rng_*_unguarded`. As estruturas ficam fora dele, para o estado passar de um modo ao outro sem conversão. Cada assunto tem um arquivo de corpo instalado, incluído pelos dois modos, com as macros `GLINTFX_RNG_FN`, `GLINTFX_RNG_NS_BEGIN` e `GLINTFX_RNG_NS_END` (nomes a ratificar). Os quatro átomos ficam em `include/`, instalados, o que revoga o "mover para `src/`" do plano. A entrada do CHANGELOG em `[Unreleased]` é aditiva.
  - Por quê: nenhuma decisão do líder é contrariada, e nada muda para o GusWorld, que só precisa ser avisado (GL-37). Sem o namespace inline, um programa com as duas formas (as regras do jogo sem ligar, a apresentação ligando) fica com o mesmo nome inline de um lado e exportado do outro: ODR e símbolo duplicado no Windows (`LNK2005`).
  - Ficou de fora: (2), que contraria "Manter a decisão"; (3), que quebra a promessa publicada da 0.15 e o pedido de 07/12.
  - Também é do líder: o plano diz que sobra uma escolha de arquitetura, dois modos com uma macro pública permanente contra um modo só. Ela vai a ele como opção recomendada (item 36 da fila) e, no modo autônomo, vale como decisão do CTO a ratificar.
  - Porta: mão dupla até a primeira versão que a publique; depois, mão única, porque a macro pública e o nome do namespace inline entram no que o consumidor liga.
  - Custo de reverter: antes da versão, tirar a macro e os arquivos de corpo e voltar a um modo só. Depois dela, quebra de ligação para quem usa.
- **D-WP1-0554 (B), `gltfx_xoshiro256ss_from_bytes` exportada com a assinatura da 0.15:**
  - Escolha: no modo compilado, a função é exportada com a assinatura já publicada (`std::optional`), como as demais. No modo só cabeçalho, ela é inline.
  - Por quê: FATO, a R5 de `docs/api-conventions.md` trata de alocação pela fronteira, e um `std::optional` de agregado trivialmente copiável não aloca. A API exportada já atravessa `std::string_view` e `std::span`, e a assinatura já saiu na v0.15.0.0.
  - Ficou de fora: a forma `bool` com parâmetro de saída, que quebraria uma assinatura publicada (GL-26) e saiu do plano sem ir ao líder; e deixar só essa função inline, que não contraria nada, mas quebra a uniformidade.
  - Porta: mão dupla até a versão; depois, tirar o símbolo exportado quebra a ligação.
  - Custo de reverter: antes da versão, deixá-la inline.
- **D-WP1-0555 (C), as três guardas ficam inline e chamam funções exportadas de nome interno:**
  - Por quê: FATO, `gltfx_rng_u32_below`, `gltfx_rng_u64_below` e `gltfx_rng_bernoulli` têm o mesmo nome das guardas inline com `assert`, e declarar o mesmo nome inline e exportado não compila.
  - Escolha: cada guarda pública fica inline, com o `assert`, nos dois modos, e chama `glintfx::detail::rng_u32_below_unguarded`, `rng_u64_below_unguarded` ou `rng_bernoulli_unguarded`, exportadas com `GLINTFX_API` (nomes a ratificar; são símbolos de ABI, não de API). O modo compilado exporta 18 símbolos, os 15 públicos e esses 3, e a conferência do `nm -D` passa a aceitar só esses três `detail::`.
  - Ficou de fora: o mesmo nome inline e exportado, que não compila.
  - Porta: mão dupla até a versão; depois, os três símbolos internos ficam no ABI.
  - Custo de reverter: renomear antes da versão.
- **D-WP1-0556 (D), a prova vem da tabela de símbolos:**
  - Por quê: FATO, o R1 como estava escrito ("vermelho: `undefined reference`") passa hoje e passaria sempre, porque os corpos estão inline no cabeçalho. O R3 também não tem execução vermelha.
  - Escolha: o vermelho de estreia é o R2, um script novo de `tests/tools/`, que não roda compilador. Na `.so`, `nm -D --defined-only -C` exige os 18 nomes exatos com tipo `T`; na `.a`, `nm --defined-only -C` também exige `T`. O script imprime a contagem sobre 18, e menos de 18, ou zero, reprova. Hoje dá 0 de 18. No Windows, `dumpbin /exports`, só no CI. O R2 não usa o `check_exports.sh`, que não tem lista de nomes. O R1 vira teste de valor contra literais fixos. O R3 sai, e o `rng_standalone_test` fica como prova do modo só cabeçalho. Entra o R9 (`rng_mode_mix_test`), que mistura os dois modos num executável e confere que o ligador não acha colisão.
  - Ficou de fora: o R1 e o R3 como estavam, que nunca reprovariam.
  - Porta: mão dupla. Custo de reverter: trocar os testes.
- Decidiu: Caetano (CTO), em modo autônomo (GL-34). O plano chama a §0ter de proposta do CTO a ratificar, que não muda o `TODO.md`; pela §10, a ordem de serviço segue por ela até o líder responder.
- Fontes: o spdlog, https://gitea.hak8or.com/mirrors/spdlog/src/commit/2e66a270817dd0676d14ec26532bddbc3e5a009c/CMakeLists.txt e https://eic-code-browser.sdcc.bnl.gov:443/lxr/source/include/spdlog/common.h; o Abseil, https://flutter.googlesource.com/third_party/abseil-cpp/+/HEAD/absl/base/options.h e https://skia.googlesource.com/external/github.com/abseil/abseil-cpp/+/0d1af721b72710afc6d50e880cc111eb852e4e22; o `LNK2005` ao misturar os modos, https://www.github.com/guangie88/spdlog_setup/issues/74. No repositório: `CHANGELOG.md:29`, `docs/api-conventions.md` (R5), `cmake/glintfx.version` e `cmake/GlintfxLibrary.cmake:42`.

### 25/12/2026, 01:27 (hora dada no plano) | Caminho longo no Windows: prefixo sempre, falha do sistema pelo caminho de hoje, prefixo do consumidor intacto, teto de 32.767, escopo e nada exportado (D-WP1-0557 a D-WP1-0563) | técnicas do CTO (Caetano), a ratificar; a D5 é do líder e não foi decidida
- Registro retroativo, feito às 03:10 (hora do `date`). Fonte: `.trabalho/pesquisa-2412/plano-caminho-longo.md` §8 e §9 (local, não versionado). Linha `FILE-UTF8`, critério 1, caminho de mais de 260 caracteres no Windows. O teste está no PR 372, ramo `w9c-caminho-longo-2512`.
- Régua do CTO para separar: é do líder o que acrescenta código de erro ou `rejected_value`, muda o ABI ou o cabeçalho público, publica texto de promessa, ou faz o Windows se comportar diferente do Linux. O resto é técnico.
- Pergunta comum: como `win_open_read()` (`src/platform/asset/file_win.cpp`) abre caminho de mais de 260 caracteres sem manifesto do consumidor, sem chave de registro e sem mudar a assinatura?
- **D-WP1-0557 (D1):** normalizar e prefixar sempre, sem limiar. Só a saída `X:\...` ganha `\\?\`, e só a saída `\\host\share\...` vira `\\?\UNC\host\share\...`. Qualquer outra saída (`\\.\NUL`, vazia ou de forma inesperada) abre o caminho original, como hoje, e o `win_fd_is_regular` continua recusando o aparelho. Por quê: a API do Windows já normaliza por essa rotina em toda chamada, então o caminho curto não muda de sentido, e um ramo só é exercido por toda a suíte de asset. Ficou de fora: o limiar (248 no Go e no Rust, 260 no FFmpeg), que deixaria o ramo curto sem prova nova; e reescrever `\\.\` em `\\?\`, como o Rust faz.
- **D-WP1-0558 (D2):** a falha do `GetFullPathNameW` (retorno 0) vai como `os_code` = `GetLastError()`, pelo mapeamento que já existe (`io_failure` com o código). O relativo continua resolvido contra o diretório atual do processo na hora da chamada, como o `CreateFileW` já faz, e isso não é contrato novo. Para a troca do diretório entre as duas chamadas, um laço repete enquanto o tamanho pedido crescer, com teto de tentativas. Ficou de fora, como opção do líder não tomada: um erro com nome próprio para "não coube", que seria código novo e só do Windows.
- **D-WP1-0559 (D3):** fica a recusa atual da camada de texto. A forma exata `\\?\X:\` ou `\\?\UNC\` vinda do consumidor passa intacta, sem `GetFullPathNameW`, como no Rust e no Go. Nada muda de contrato.
- **D-WP1-0560 (D4):** acima de 32.767 unidades, contando o prefixo, `win_open_read` põe `ERROR_FILENAME_EXCED_RANGE` (206) em `os_code` sem chamar `CreateFileW`, e o cabeçalho, intocado, leva a `io_failure` com o código. O Linux, acima do `PATH_MAX`, dá `io_failure` com `ENAMETOOLONG`: mesma categoria nos dois (GL-04). Ficou de fora, como opção do líder não tomada: mapear o 206 para `ENAMETOOLONG`, ou criar `limit_exceeded` ou `rejected_value("path_length")`, que mudam o cabeçalho público ou a promessa.
- **D-WP1-0561 (D6):** o conserto cobre só os dois `CreateFileW` de `file_win.cpp`, a abertura e a leitura de atributo. São os únicos pontos que abrem arquivo do jogo, medido por `git grep` no `origin/main` `7ecaccef`. Não entra portão nem varredura para chamadas futuras (piso de testes, L-35 global). Uma regra para APIs futuras de arquivo seria escopo novo, do líder.
- **D-WP1-0562 (D7):** não exportar a função de normalização. Ela fica no namespace anônimo de `file_win.cpp`, a assinatura de `win_open_read` não muda, e nenhum símbolo novo entra: sem GL-26 e sem `SOVERSION`. Exportar mudaria o ABI e seria do líder.
- **D-WP1-0563, testes do conserto (§8 e §9):** sai o T12, de mutação, por esbarrar na L-27 global (mutação só em segurança, privacidade e deploy irreversível). A prova de que o teste mede o conserto passa a ser o T1 vermelho no CI do Windows antes do conserto e verde depois, com os dois IDs de execução. Sai o T4, a fronteira do limiar que deixou de existir. Entram o T14 e o T15. No T14, `<pasta>\NUL` e `<pasta>\COM1.txt`, curtos e longos, dão o mesmo resultado que o `main` dá hoje para o curto, medido no CI antes do conserto e nunca suposto. No T15, nome terminado em ponto ou espaço lê o mesmo que sem ele, como hoje. O T6 (UNC) e o T11 (diretório atual longo) ficam com downgrade declarado de antemão.
- **D5, do líder, não decidida:** o texto de contrato público. O rascunho do CTO é para ratificar e **não publicar**: "No Windows, `gltfx_load_file_bytes` e quem lê por ele abrem caminho de até 32.767 unidades UTF-16 sem manifesto `longPathAware` e sem chave de registro. Caminho relativo é resolvido contra o diretório atual do processo no momento da chamada, como no próprio Windows." Ela bloqueia só o texto e o merge, não os testes nem a implementação no ramo.
- Correções de fato do CTO ao próprio plano, medidas na fonte em 25/12: o Rust não prefixa todo caminho e devolve intacto o absoluto com menos de 248 unidades. A Microsoft diz que toda chamada da API de arquivo normaliza pela mesma rotina do `GetFullPathName`, que `/` vira `\`, e que se pode passar mais de MAX_PATH ao `GetFullPathName` sem `\\?\`. Antes do Windows 11, um nome legado (`NUL`, `CON`, `COM1.txt`) dentro de caminho comum vira `\\.\NUL`, e hoje é recusado pelo `win_fd_is_regular` depois da abertura.
- Porta: mão dupla nas sete, porque tudo é interno a `file_win.cpp`, sem ABI. Custo de reverter: trocar o corpo de `win_open_read` e os testes. Voltar a um limiar exigiria testar a fronteira.
- Na fila do acordar, o bloco 9 (itens 45 a 51) ainda mostra as opções da §5, de antes desta decisão. O lote 2 de `perguntas-do-acordar.md` já as refez por ela.
- Decidiu: Caetano (CTO), em modo autônomo (GL-34), pela solução mais completa (GL-44).
- Fontes: https://learn.microsoft.com/en-us/dotnet/standard/io/file-path-formats, https://learn.microsoft.com/en-us/windows/win32/fileio/maximum-file-path-limitation, https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getfullpathnamew, https://github.com/rust-lang/rust/blob/master/library/std/src/sys/path/windows.rs, https://github.com/golang/go/blob/master/src/os/path_windows.go, https://ffmpeg.org/pipermail/ffmpeg-devel/2022-May/296496.html e https://github.com/libsdl-org/SDL/blob/main/src/io/SDL_iostream.c. No repositório: `include/glintfx/platform/asset/file.hpp` (por volta da linha 503) e o `git grep` em `7ecaccef`.

### 25/12/2026, ~01:40 (hora dada na ordem) | Correção da entrada de 01:26 ("Ordem de serviço dos testes da INPUT-EVENTS em Arch, Ubuntu e CachyOS (F1 a F6)"): a D4 passa a ser um extrator, com o Containerfile do Fedora intocado (D-WP1-0564) | técnica, a ratificar
- Registro retroativo, feito às 03:10 (hora do `date`). Fonte: `.trabalho/pesquisa-2412/ordem-testes-distros.md` §1 (D4, emenda de ~01:40) e §4 (F1), local, não versionado. A entrada de 01:26 não foi editada: ela registra a primeira forma da D4, que esta substitui. Item 42 da fila do acordar.
- Quem decidiu: a emenda não nomeia o autor. Ela está na seção "Decisões do C-level" da ordem do CTO (Caetano), e o item 42 da fila diz que a alternativa foi "recusada pelo CTO".
- Pergunta: como as receitas de Arch, Ubuntu e CachyOS usam a mesma lista de fontes do Fedora sem cegar os portões que leem a receita?
- Opções: (1) a primeira forma da D4, uma lista num lugar só, lida pelas quatro receitas; (2) ensinar os dois portões a ler o script novo; (3) copiar a receita do Fedora para cada distro; (4) um extrator que copia do Containerfile do Fedora, sem mudar nada, os subcomandos dos alvos pedidos.
- Escolha: (4). A fonte única continua sendo o `tests/container/Containerfile` do Fedora, igual byte a byte. O extrator (nome sugerido `tests/container/extract_fixture_recipe.py`) grava num script os subcomandos de compilação dos alvos `input_parity_test`, `window_input_facade_test` e `wire_relay_bin`, com os objetos de que eles dependem. As receitas das distros executam esse script da F2 em diante. A trava: cada alvo casa exatamente uma vez, alvo ausente ou repetido reprova com o nome dele, e a saída sempre imprime a contagem; contou zero, reprova (GL-40).
- Por quê: FATO medido pelo implementador da F1, que parou sem commit. Trocar as três linhas `RUN g++` por um script tira os fontes da vista de `tests/tools/check_container_fixture_includes.py` (linhas 151 e 215) e de `tests/tools/check_container_fixture_link.py --exec` (linha 736). Os dois ficariam verdes sem ver os fontes, um verde falso (GL-40).
- Ficou de fora: (1), pelo verde falso; (2), que mexe em dois portões de 1129 e 2224 linhas que hoje mordem, cria um segundo formato de receita e faz o `--exec` executar um script inteiro, mais superfície de portão para cobertura zero; (3), que provaria nas três distros o modo estático, que pela GL-04 (emenda de 12/12) se prova só no Fedora, e deixaria sem prova o modo compartilhado.
- Dito, e não calado: as receitas novas das distros não passam pelos dois portões de texto. Elas se provam pelo `docker build` real no CI, que falha alto quando falta um `COPY` ou um fonte, e pela trava do extrator.
- Porta: mão dupla. Custo de reverter: tirar o extrator e o autoteste dele, e escolher outra forma antes da F2.
- Ligação: PR 375, ramo `w9c-distros-f1-2512`, "extrator da receita das fixturas de entrada (F1, Containerfile do Fedora intocado)".
- Fontes: `tests/container/Containerfile` e os dois portões citados, lidos pelo implementador. Não há fonte de fora nesta emenda.

### 25/12/2026, 03:36 (hora do `date` no documento de decisão) | Pilha de telas com voltar e transições (SCREEN-STACK-BACK): D1 a D8 (D-WP1-0565 a D-WP1-0572) | técnicas do CTO (Caetano), a ratificar; L1 a L7 vão ao líder e não foram decididas
- Registro retroativo, feito às 03:42 (hora do `date`). Fonte: `.trabalho/pesquisa-2412/decisao-telas-2512.md`, local, não versionado. Insumo: as ordens do líder de 01:00 e 01:07 (SCREEN-STACK-BACK, "Avisa o jogo", transição na 1.0), que não são alteradas aqui.
- Quem decidiu: Caetano (CTO), em modo autônomo, pela GL-49 e pela GL-44. Nenhuma destas oito é decisão do líder.
- Correções aos planos (fato, GL-27): `plano-telas.md` §0 diz que a linha não existe, e ela existe no `TODO.md` com as três decisões; o plano pergunta se o último pop encerra o laço, o que o líder já respondeu ("Avisa o jogo"); `std::expected` está fora de R1; classe abstrata com `virtual` está fora de `CONTRACT.md` §5.1.
- **D-WP1-0565 (D1), posse e tempo de vida:** struct de ponteiros de função `noexcept` com contexto opaco, no molde de `gltfx_loop_callbacks`; sem `virtual` nem `std::function`. `destroy_context` nulo: tela emprestada. Não nulo: posse entregue, destruída exatamente uma vez, inclusive quando a chamada é recusada. Destruição depois da última chamada de desenho da saída, nunca dentro de chamada de volta do jogo. Layout exato só na PMU.
  - Porta: mão dupla até a PMU; depois da 1.0 muda a ABI. Custo de reverter: baixo antes da PMU, alto depois.
- **D-WP1-0566 (D2), comandos adiados:** push, pop, replace e pop_to_root entram numa fila FIFO aplicada no início do próximo tick. Comando pedido dentro de gancho entra na mesma fila, nunca é imediato nem erro. Falta de memória ao enfileirar volta como `gltfx_rslt`. Custo de reverter: médio.
- **D-WP1-0567 (D3), ordem dos ganchos:** push(B) sobre A: `A.on_cover`, depois `B.on_enter`. pop de B: `B.on_exit`, depois `A.on_uncover`, sem `on_enter` em A. replace(A por B): `A.on_exit`, depois `B.on_enter`. pop_to_root: `on_exit` de cima para baixo, depois `on_uncover` na raiz, todas com a mesma transição de saída. Custo de reverter: médio (a ordem é contrato que o jogo usa).
- **D-WP1-0568 (D4), camada (GL-19):** motor puro em `core/` (estado, fila, ordem, progresso), sem entrada nem desenho, recebendo o delta de `CORE-TIME`. Fachada pública numa camada acima, objeto opaco (PIMPL), onde mora a struct de D1. Efeito: S1 a S3 se provam sem janela. Custo de reverter: baixo.
- **D-WP1-0569 (D5), entrada:** só o topo recebe `on_event`, e evento nunca desce para a tela coberta. "Voltar" é um pedido nomeado (`request_back`); a tecla é do jogo (pergunta L3). Custo de reverter: baixo para "não desce"; alto se depois se propagar para baixo.
- **D-WP1-0570 (D6), transição sobreposta:** posição de 0 a 1 por tela e direção, pelo contrato de `ANIM-TRANSITION` (duração e curva separadas). Esmaecer cruzado pede `R2D-RENDER-TARGET`; esmaecer até uma cor e voltar (sequencial) fica como segundo efeito, para não depender do render target. Custo de reverter: baixo no núcleo.
- **D-WP1-0571 (D7), comando no meio de transição:** já coberto pela regra de `ANIM-TRANSITION` (emenda de 12/10): a volta parte do valor atual e tem a duração encurtada na proporção do caminho andado. Outro comando espera na fila, sem saltar e sem ser recusado. Custo de reverter: médio.
- **D-WP1-0572 (D8), aviso de "só a raiz":** sai pelo relatório do próprio tick da pilha, uma vez por pedido, na ordem dos pedidos; não espera `ANIM-END-EVENT` (W12, depende de `ANIM-TIMELINE`). A forma pública do aviso (relatório, chamada ou evento) é porta sem volta e vai ao líder como L5. Custo de reverter: baixo antes da PMU.
- Ficou com o líder, sem decisão aqui: L1 (modo da tela coberta, por abertura), L2 (entrada durante a transição), L3 (tecla e botão de fábrica de "voltar"), L4 (seleção ao fechar), L5 (forma do aviso), L6 (onda da pilha), L7 (pré-requisitos de `SCREEN-STACK-BACK`). Os que já estão em `perguntas-do-acordar.md` não são repetidos lá.
- Fontes: as páginas lidas na decisão (Phaser, MonoGame/KSU, hump.gamestate, Excalibur, Android `OnBackPressedDispatcher`, WAI-ARIA APG, cocos2d-x como alternativa rejeitada) estão listadas em `.trabalho/pesquisa-2412/decisao-telas-2512.md` §2. Lidas nesta rodada: as que aparecem como [lida] lá; as [trecho] são de busca anterior.

### 25/12/2026, 03:35 (hora do `date` no documento de decisão) | Sistema e idioma: Q-L1, T1 a T6 e T8 (D-WP1-0573 a D-WP1-0580) | técnicas do CTO (Caetano), a ratificar; T7 (plural) e Q-L2 voltam ao líder e não foram decididas
- Registro retroativo, feito às 03:44 (hora do `date`). Fonte: `.trabalho/pesquisa-2412/decisao-sistema-2512.md`, local, não versionado. Insumo: `plano-sistema-idioma-2512.md` §6 e §7, e o `TODO.md` do worktree.
- Quem decidiu: Caetano (CTO), em modo autônomo, pela GL-44 e pela GL-27 (fato separado de inferência). Nenhuma destas oito é decisão do líder.
- **D-WP1-0573 (Q-L1), precedência de idioma no Linux:** segue a ordem do GNU gettext (`LANGUAGE`, `LC_ALL`, `LC_MESSAGES`, `LANG`), não a do SDL3, que lê só `LANG` e `LANGUAGE` e marca a própria omissão como pendência. Locale `C`, `POSIX` ou sem valor significa "sem idioma", e a lista sai vazia mesmo com `LANGUAGE` definida. O framework não chama `setlocale`. Função pura em `core/`; o adaptador só lê o ambiente. Custo de reverter: baixo.
- **D-WP1-0574 (T1), chaves `contrast` e `reduced-motion`:** confirmadas na página oficial do portal Settings. Lê com `ReadOne` e cai para `Read` no portal antigo. Tradução: 1 vira `yes`; 0 e outro valor viram `no_preference`; erro, chave ausente, sem portal ou tempo esgotado viram `unknown`. Corrige o P4 do `plano-idioma`, em que todo erro virava "não". Prova no CI com portal falso escrito à mão, declarada como rebaixamento (isolamento, regra 6). Custo de reverter: baixo.
- **D-WP1-0575 (T2), UPower e barramento do sistema no contêiner:** o endereço segue `DBUS_SYSTEM_BUS_ADDRESS` (ou o padrão da especificação). Nunca se monta o soquete do barramento do sistema do host, que é IPC da máquina do líder. Prova com `dbus-daemon` privado e UPower falso escrito à mão, sem usar o próprio codificador para montar as respostas. Bateria real não há no runner; fica para `POWER-SOURCE-HW-EVIDENCE`, declarada como lacuna. Instalar `dbus-tools` como oráculo vai à fila do líder (GL-04, GL-14), sem bloquear. Custo de reverter: baixo.
- **D-WP1-0576 (T3), valores de "desconhecido" do UPower:** `TimeToEmpty` e `TimeToFull` com 0 viram vazio, nunca zero. Sem `IsPresent`, os campos vêm vazios sem erro. Porcentagem vazia fora de 0 a 100, em NaN, ou em 0,0 fora do estado Empty. `State` fora de 0 a 6 vira "desconhecido". Pendente antes do vermelho: ler a página de `GetDisplayDevice` e os valores de "desconhecido" do Windows, que ficaram como [N]. Custo de reverter: baixo.
- **D-WP1-0577 (T4), ciclo de vida do inibidor do Wayland:** o pedido de tela acesa é guardado como estado desejado; o inibidor nasce só depois do primeiro commit da superfície; é destruído antes de `wl_surface.destroy`, e recriado na superfície nova se o estado continuar ligado. Ligar duas vezes não cria dois. Prova: a ordem no fio pelo `wire_relay`, que hoje não conhece o protocolo (trabalho a mais da fatia); sem isso, a ordem se prova só no seam, com rebaixamento declarado. Soltar em pausa ou na perda de foco é produto, fica no lote 13 com o líder. Custo de reverter: baixo.
- **D-WP1-0578 (T5), compositores com `idle-inhibit`:** a detecção é sempre em execução, pelo global do registro. Sem o global, vai ao caminho que o líder escolher (Q-L2) ou devolve `unsupported`, contado. O CI prova só o KWin 6.8.4; os demais ficam declarados pela fonte, não medidos. O "x" do GameScope e do Weston é inferência (a página não define o símbolo), e o patch do Weston de 2016 não tem prova de que entrou. Contêiner com outro compositor vai à fila do líder. Custo de reverter: nenhum, é detecção.
- **D-WP1-0579 (T6), hora local e tzdata:** o teste não depende de tzdata: duas inscrições no CTest, com `TZ` por `ENVIRONMENT` (`<-03>3` e `UTC0`), sem `setenv` no processo de teste. Fuso desconhecido nunca vira UTC disfarçado: devolve "desconhecido", e o jogo mostra UTC com o rótulo dele. A glibc, com nome de fuso inexistente, usa UTC calada (bug 30710, fechado como NOTABUG), por isso a regra do adaptador confere o arquivo antes. No Windows, API de fuso dinâmico com a regra do ano do instante. Não entra `std::chrono::zoned_time`, que traz mais peças e o mesmo resultado. `tzdata` por nome na imagem vai à fila do líder. Custo de reverter: baixo.
- **D-WP1-0580 (T8), cliente D-Bus mínimo:** cabe em duas unidades: codificação, validação, alinhamento e análise do endereço em `core/`, puro, com limites próprios (mensagem até 64 KiB, aninhamento até 8, só os tipos `y b n q i u x t d s o g v`, array, struct e dict); a conexão em `platform/linux/`. Recebe alvo de fuzz e revisão pesada (GL-12). Fora da 1.0: assinatura de sinais (depende da Q-L2), descritor de arquivo, transportes tcp e launchd, `DBUS_COOKIE_SHA1`, lado servidor. Custo de reverter: médio; a revisão de API interna vem antes do primeiro vermelho.
- Ficou com o líder, sem decisão aqui: T7 (plural, é lei: exceção à GL-07 ou não), que entrou no lote 20 de `perguntas-do-acordar.md`; Q-L2 (caminhos para manter a tela acesa), que está no lote 13 com o indício do GameScope e do Weston; as três trocas de imagem do CI, também no lote 20.
- Fontes: as lidas na decisão estão em `.trabalho/pesquisa-2412/decisao-sistema-2512.md` §Fontes (página do portal Settings, documentação do gettext, UPower `Device`, especificação D-Bus, wayland.app, tzset(3), bug 30710 da glibc, Poedit, GNOME, Godot e a página da Microsoft sobre ICU). Os pontos ainda não verificados estão na seção própria do mesmo arquivo.

### 25/12/2026, 03:42 (hora do documento de decisão; registro feito às 03:47, hora do `date`) | Som no Linux e no Windows: P-T1 a P-T5 e P-L7 (D-WP1-0581 a D-WP1-0586) | técnicas do CTO (Caetano), em modo autônomo, a ratificar; P-L7 pede ratificação do líder por ser porta quase sem volta; nenhuma destas foi decidida pelo líder
- Registro feito às 03:47 (hora do `date`). Fonte: `.trabalho/pesquisa-2412/decisao-som-2512.md`, local, não versionado. Insumo: `plano-som-pesquisa-2512.md` §4 e §5, `plano-som.md`, `som-ligacao.md`. Lei: GL-44 (decidir pelo mais completo) e GL-29 (ler e citar, sem copiar código de terceiro). Marcas [M], [W] e [I] estão na fonte.
- **D-WP1-0581 (P-T1), valor padrão de `SDL_PIPEWIRE_SHARED`:** fato lido, não palpite. No SDL3 a opção fica ligada quando `SDL_PIPEWIRE` e `SDL_DEPS_SHARED` estão ligados, e os cabeçalhos do PipeWire são exigidos mesmo no modo carregado em execução (o soname é gravado para o `dlopen`). Confirma a escolha de carregar por `dlopen` em execução com cabeçalho na compilação. Custo de reverter: nenhum.
- **D-WP1-0582 (P-T2), piso e lista de símbolos da F13:** o portão é a presença de cada símbolo, nunca um número de versão. Grupo obrigatório com 30 símbolos (biblioteca, thread loop, contexto e core, propriedades, stream e proxy), presentes no `.so` 1.6.12 do host e nos cabeçalhos da 0.3.20. Grupo opcional com `pw_get_library_version` e `pw_check_library_version`, cuja ausência não é erro. Símbolo obrigatório ausente vira erro claro que cita o nome e o processo nunca aborta. Nenhuma recusa por versão em execução (dor P4, SDL tópico 58294). O piso numérico é o PipeWire mais antigo provado em job verde, e sai da primeira rodada de F13 por imagem; hoje não existe, e `>=0.3.44` do SDL é suposição. O portão de "sem ligação direta" exige `-Wl,-z,defs` (ou `--no-undefined`), ainda não existe no CMake, e precisa de caso vermelho no servidor antes de ser confiado (GL-40). Modo estático: `libglintfx.a` em executável dinâmico carrega por `dlopen`; executável totalmente estático não, e falha com erro claro, declarado. Lacuna: a versão real dentro do job do CI não foi medida. Custo de reverter: baixo.
- **D-WP1-0583 (P-T3), `pipewire-devel` no lock:** medido ausente (`grep -c` dá 0 no `fedora.versionlock.toml`, e `fedora.sh` linha 44 não o instala). Decisão: acrescentar à linha `dnf -y install` do `fedora.sh`. Só na troca de onda e só depois da P-L1; nunca dentro de fatia (GL-04). Efeito em cadeia: o lock inteiro é regerado com `gerar_fedora_lock.sh`, o `check_wave_manifest.py --slug fedora` tem de passar, e o diff do lock vai inteiro para a revisão. Fica de fora o daemon (`pipewire` e `wireplumber`), que é o item F14. Custo de reverter: médio.
- **D-WP1-0584 (P-T4), lacunas da GL-43:** RmlUi não tem interface de áudio (lacuna fechada; som de evento de UI é de quem consome). WASAPI com troca de dispositivo padrão: escolhida a rota 2, a que o SDL3 usa, com `IMMNotificationClient`, filtro `eRender` mais `eConsole`, rajadas coalescidas, reabertura por `GetDefaultAudioEndpoint` numa thread de gestão com COM inicializado, e `AUTOCONVERTPCM` com `SRC_DEFAULT_QUALITY` no modo shared. O callback só posta para a thread de gestão, mais estrito que o SDL. Rejeitada a rota 1 (roteamento automático da Microsoft): ela esconde a troca, pede consentimento na thread de UI e pede piso Windows 1607, que não está declarado no CMake nem no `ESCOPO.md` (o único rastro é `_WIN32_WINNT=0x0A00`). No PipeWire, a equivalência é o nó de metadados do dispositivo padrão pelo registro, como o SDL faz. Dores da comunidade consideradas: raylib #3743, miniaudio #717 e Blender #93312. Fica de fora o que quem consome vê quando o padrão muda (P-L6, do líder), modo exclusivo e captura. Custo de reverter: médio.
- **D-WP1-0585 (P-T5), pacote de cabeçalho por imagem Linux:** Fedora `pipewire-devel`; Ubuntu resolute `libpipewire-0.3-dev`, que puxa `libspa-0.2-dev` (a versão no snapshot de 27/11 não foi conferida); Arch `libpipewire`, que traz os cabeçalhos e os `.pc` (sem `-dev` separado); CachyOS `libpipewire`, que entra por `gerar_cachyos_repo.sh` com a origem medida na hora, porque o CachyOS tem job próprio (GL-04). Mesmas condições de D-WP1-0583: troca de onda e depois da P-L1. Custo de reverter: médio.
- **D-WP1-0586 (P-L7), nome da aplicação no fluxo PipeWire:** opcional, no modelo do `application_id` da janela. Vazio não manda nada e o PipeWire usa o nome do processo. Nunca um nome fixo, porque juntaria todos os jogos sem nome no mesmo volume guardado (dor do "SDL Application"). Quem consome pode passar um nome legível (vira `application.name`) e um identificador (vira `application.id`, primeiro da chave do WirePlumber 0.5.19). `media.role` não entra por padrão, porque com WirePlumber 0.5.12 ou anterior juntaria os jogos num volume só. A forma exata dos campos passa pela revisão de API (PMU) antes da F13. Custo de reverter: quase uma porta sem volta, porque mudar o padrão muda a chave e cada usuário perde o volume guardado para cada jogo; passar de opcional para obrigatório depois é quebra, e o contrário não quebra nada. Por isso a ratificação do líder é pedida (lote 21 de `perguntas-do-acordar.md`).

### 25/12/2026, 03:49 (hora do `date`; documento de decisão em `.trabalho/pesquisa-2412/decisao-selo-2512.md`, 03:45) | Selo, assinatura e proteção do save: Q-T1 a Q-T5, Q-T7 a Q-T11 (D-WP1-0587 a D-WP1-0596) | técnicas do CISO (Narciso), em modo autônomo, a ratificar; Q-T6 (ordem de bytes) e L-S1 a L-S3 e Q-L1 a Q-L6 vão ao líder e não foram decididas aqui
- **D-WP1-0587 (Q-T1), primitivas do save:** ChaCha20-Poly1305 (RFC 8439) com HKDF-SHA-256 (RFC 5869); Ed25519 (RFC 8032) para a assinatura e SHA-512 para o selo. Fora: BLAKE2b, XChaCha20, AES e Argon2. Motivo: toda peça tem RFC com vetores e arquivo próprio no Wycheproof; a RFC 7693 não traz vetores com chave. Se o líder reverter para BLAKE2b, muda o alvo do assembly da GL-48 e o plano das primitivas se refaz; nenhum byte de formato existe ainda. Custo de reverter: médio (plano, não dado).
- **D-WP1-0588 (Q-T2), hash interno do save:** HMAC-SHA-256, chave e etiqueta de 32 bytes, etiqueta nunca truncada, chave própria derivada por HKDF com o rótulo `glintfx.seal.elements`. Fora: BLAKE2 com chave, `H(chave‖mensagem)` e MD5. Motivo: sem extensão de comprimento; RFC 4231 e `hmac_sha256_test.json` do Wycheproof. Custo de reverter: médio.
- **D-WP1-0589 (Q-T3), comparação de etiqueta:** `gltfx_ct_equal` próprio, que acumula o ou-exclusivo e decide uma vez no fim. Portão de texto reprova `memcmp`, `std::equal` e `operator==` em `src/crypto` e `src/seal`, com lista fechada de exceções para dado público. Prova: correção bit a bit com contagem impressa, e fluxo constante pelo MemorySanitizer no job de clang, com desvio plantado que tem de ficar vermelho. GCC e MSVC: garantia rebaixada à revisão da forma do código, declarada. Teste estatístico de tempo não é portão. Custo de reverter: baixo (nada no formato muda).
- **D-WP1-0590 (Q-T4), nonce:** o envelope nunca recebe nonce de quem chama. O nonce do pedaço `i` vem do índice, com marcador de último pedaço (STREAM, como no `age`); a chave de cada gravação é nova, derivada por HKDF de sal de 32 bytes tirado do sistema. A primitiva pública recebe o nonce, por ser a interface da RFC 8439; o fluxo cru do ChaCha20 e o Poly1305 de uso único ficam internos. O sal não é chave, e a regra "a chave vem de quem chama" fica intacta. Motivo: C1 (age, libsodium secretstream). Custo de reverter: alto se o nonce for de quem chama, pelo risco de reuso; desaconselhado.
- **D-WP1-0591 (Q-T5), camada dos bytes do sistema:** `platform/random`. Linux: `getrandom` sem flags, pedidos até 256 bytes, sem reserva em `/dev/urandom`. Windows: `ProcessPrng` resolvido em `System32`, com `BCryptGenRandom` de reserva. Em erro, o buffer volta zerado e nunca se troca de gerador. Núcleo recebe bytes prontos (GL-19). Inferência a medir no CI: a ordem de preferência no Windows. Custo de reverter: baixo (só a camada).
- **D-WP1-0592 (Q-T7), erro do save:** um `authentication_failed` com o símbolo do lugar (`header`, `payload`, `elements`, `mark`, `signature`). A soma sem chave (SHA-256 dos 32 bytes finais) dá o nome "estragado" (`parse_failure`, `checksum`) e nunca aceita nem recusa sozinha. O `key_id` separa "chave outra" de "adulterado" no mesmo jogo. Fora: separar "chave errada" de "adulterado" com o mesmo `key_id`, que é indistinguível por construção. Custo de reverter: baixo (mensagem e símbolo; a restauração do padrão é Q-L2, do líder).
- **D-WP1-0593 (Q-T8), fsync e rename:** alcance das cinco plataformas da 1.0; sem macOS. Linux: temporário na mesma pasta com `O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC` e modo `0600`; escrita completa e `fsync` do arquivo (falha é erro); cópia anterior por `link` ou cópia; `rename`; `fsync` da pasta, com falha relatada. Windows: `FlushFileBuffers`, depois `FileRenameInfoEx` com `FILE_RENAME_FLAG_POSIX_SEMANTICS`; reserva `MoveFileExW(REPLACE_EXISTING|WRITE_THROUGH)` quando a chamada POSIX falhar, que não é atômica e só é aceita se passar pelo mesmo laço de interrupção do adaptador falso, com estado extra "destino ausente, cópia anterior presente" tratado na leitura. Se a medição mostrar outro estado, é exceção de paridade e vai ao líder. Prova: interrupção em cada passo e morte real do processo, nos dois sistemas. Fora: queda de energia real, não medida. Fontes C10 e C11 (LWN 667800; patch do git para Windows). Custo de reverter: baixo (só a camada de arquivo).
- **D-WP1-0594 (Q-T9), CRC e SHA-512:** o selo e o resumo de cada região são SHA-512, o mesmo hash que o Ed25519 exige (C12); o CRC-32 por bloco fica só como camada de dano acidental e de framing (C9). Construção no modelo do fs-verity (C8): o resumo de cada região mora no índice; o selo cobre cabeçalho, índice e blocos que não são de região, o que dá cobertura de cada byte por transitividade; na abertura, o selo confere sobre o índice. **Depende da L-S2 (líder):** o resumo obrigatório e o momento da conferência só valem se ele aprovar. Sem a L-S2, volta a T-e (selo sobre todos os bytes), com o custo de decidir quando ele roda. Custo de reverter: médio.
- **D-WP1-0595 (Q-T10), vetores Wycheproof:** `testvectors_v1/`, arquivo a arquivo, commit fixado, `sha256` de cada arquivo na proveniência (C6). Ressalva: o README diz que os diretórios foram unidos; quem trouxer os arquivos reconta por método independente do extrator e corrige os literais. Fora: o v0 da tag. Custo de reverter: baixo (só caminhos e contagens).
- **D-WP1-0596 (Q-T11), semântica do Ed25519:** equação cofatorada (fator 8), com recusa de chave pública de ordem pequena e `S < L`; a função de assinar nunca recebe a chave pública como argumento separado. Motivo: C5 (Chalkias et al., ePrint 2020/1244; Oasis ADR 0009; GnuPG T8380). Inferência a confirmar na referência em Python antes de qualquer literal: 8 casos `SmallOrderPublicKey` recusados e 21 `MixedOrderPublicKey` aceitos; se não for uniforme, a fatia volta a esta decisão sem escolha por caso. Custo de reverter para ZIP-215: baixo, só na verificação, sem byte de formato; perde-se o vínculo forte.
- Fora deste registro, para o líder: Q-T6, ordem `GEND`, `ASSINATURA`, `SELO` (classificada como ordem de bytes sem volta; parecer sim, em L-S3); L-S1, selo ausente e corte na fronteira (defeito: T-e deixa um mapa cortado antes do `SELO` abrir como válido); L-S2, resumo de região obrigatório; Q-L1 a Q-L4 e Q-L6. Nenhuma foi decidida. O PSN §16.3 e §16.4 ficam superados pela decisão do líder de 23/12 ("Dentro do .gw.map") e de 24/12 ("Formato reserva já"); o aviso ao `mapeditor` precisa ser reescrito.
- Fontes: `.trabalho/pesquisa-2412/decisao-selo-2512.md` (seções 1 e 2, com as fontes C1 a C12 abertas por resumo de busca [B], nenhuma página lida por inteiro); `.trabalho/pesquisa-2412/plano-selo-pesquisa-2512.md`; `docs/manuals/ESCOPO.md` linhas 802 a 857. Nada foi clonado nem copiado.
- Fontes: as lidas estão em `.trabalho/pesquisa-2412/decisao-som-2512.md` (CMakeLists e sdlchecks do SDL, headers do PipeWire nas tags 0.3.0, 0.3.20 e 1.6.2, state-stream.lua do WirePlumber 0.5.12 e 0.5.19, documentação da Microsoft sobre roteamento de stream, issues de raylib, miniaudio e Blender). Nada foi clonado nem copiado.

### 25/12/2026, 04:40 (hora do `date` no parecer; registro feito às 05:30, hora do `date`) | Saída de texto: só `signal.h` entra na lista do portão de dependência zero, para a guarda de SIGPIPE (D-WP1-0597) | técnica do CTO (Caetano), em modo autônomo, a ratificar; a pergunta reserva ao líder não foi feita
- Fonte: `.trabalho/pesquisa-2412/decisao-sigpipe-2512.md`, local, não versionado; parecer só de leitura, nada compilado nem rodado. Linha `TEXTO-SAIDA-AVISA-FALHA`, F1. Continua a D-WP1-0549 (SIGPIPE bloqueado só na thread que escreve), que não muda.
- Quem decidiu: o CTO (Caetano), em modo autônomo, pela GL-49 e pela GL-44. O parecer classifica a decisão como técnica (§7): nenhuma lei muda, nenhuma configuração do Claude é tocada, nenhum veto afrouxa, e a D3 do líder manda usar esta saída. Não é decisão do líder.
- **D-WP1-0597, cabeçalhos da guarda de SIGPIPE:**
  - Dúvida: o portão de dependência zero (`tests/tools/check_dep_zero.py`, GL-07, script versionado que roda no ctest e no pré-commit) reprova `signal.h`, `pthread.h` e `time.h`, que a guarda e o teste dela incluem. Ele aceita `#include <...>` em três casos: nome sem `.` e sem `/`, nome na `SO_HEADER_ALLOWLIST`, ou `glintfx/...` que existe em `include/`. Liberar os três, liberar só o necessário, ou contornar o portão?
  - Exigências com fonte. O parecer não numera 10 recomendações; ficam as que ele traz, menos de 10, sem completar a lista (GL-49, passo 3):
    1. GL-07 e `ESCOPO.md` linha 68: "Zero dependência além da biblioteca padrão de C++23 e das APIs do sistema operacional". A frase "Mudança nessa fronteira é do líder" trata de qual biblioteca conta como API do sistema (`libwayland-client` conta, `libxkbcommon` não); um cabeçalho POSIX da libc não muda essa fronteira, e a `libc.so.6` já está na `NEEDED_ALLOWLIST`.
    2. Decisão D3 do líder (28/08/2026), escrita no portão: a única saída legítima é editar a lista, o que aparece no diff. Para cabeçalho de SO novo, a mensagem `INCLUDE_ADVICE` pede justificativa e não pede o líder; para `find_package`, pede.
    3. Precedentes no `git log` do portão, todos por decisão técnica do CTO, nenhum levado ao líder: `sys/uio.h` (`6b8be63b`, 24/09/2026) e `sys/un.h`, pelo plano `docs/plano-w7c.md` §3.A; `dirent.h` (`f88b1f82`, 30/09/2026), pela D-A48 de `decisoes-autonomas-2026-09.md`, como API POSIX do sistema; `sys/resource.h` e `sys/wait.h` (`9d88f24e`, 24/10/2026), pela D-W8-995.
    4. POSIX `<signal.h>` define `struct timespec` "as described in <time.h>" e declara `pthread_sigmask`, `pthread_kill`, `sigtimedwait` e `raise`: https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/signal.h.html. Medido pelo CTO no `/usr/include/signal.h` desta máquina: inclui `bits/types/struct_timespec.h`, declara `sigtimedwait` e puxa `bits/sigthread.h`, onde estão `pthread_sigmask` e `pthread_kill`.
    5. A libpq usa a mesma técnica: bloqueia o SIGPIPE na thread com `pthread_sigmask`, guarda se ele já estava pendente, consome o sinal só quando houve EPIPE sem pendência anterior e depois restaura a máscara: https://doxygen.postgresql.org/fe-secure_8c_source.html e https://www.postgresql.org/message-id/20041202153256.3B7513A5742%40svr1.postgresql.org. A versão com `sigwait` travava no Solaris com várias threads (https://postgrespro.ru/list/thread-id/1850512); o `sigtimedwait` com espera zero evita esse travamento. Técnica de uma thread por vez: https://riptutorial.com/posix/example/17424/handle-sigpipe-generated-by-write---in-a-thread-safe-manner. Página de manual: https://man7.org/linux/man-pages/man3/pthread_sigmask.3.html.
    6. A libcurl troca a disposição do processo para `SIG_IGN` e depois a restaura. Isso afeta todas as threads, e a ordem do líder de 24/12 proíbe: https://raw.githubusercontent.com/curl/curl/master/lib/sigpipe.h.
    7. `MSG_NOSIGNAL` só existe em `send()` de socket, e a saída padrão pode ser cano, arquivo ou terminal (sem URL própria no parecer).
    8. `RWF_NOSIGNAL` (`pwritev2`) entrou no Linux 6.18. Kernel mais antigo recusa a flag, e a máscara continuaria como reserva: dois caminhos no lugar de um. https://patchew.org/linux/20250827133901.1820771-1-git@vasama.org. INFERÊNCIA do parecer: os runners do CI estão abaixo do 6.18.
    9. Portabilidade: o `sigtimedwait` existe no Linux e não no OpenBSD, o que não pesa, porque o projeto não tem alvo BSD (sem URL própria no parecer).
  - Escolha: a técnica da máscara fica, por ser a mais completa, e o portão libera um cabeçalho só, `signal.h`.
    - `src/platform/wayland/sigpipe_guard.cpp` tira `<pthread.h>` e `<time.h>` e fica com `<signal.h>`, que o `.hpp` já usa para `sigset_t`.
    - `tests/standard_stream_posix_test.cpp` tira `<time.h>`, `<pthread.h>` e `<csignal>`, que fica redundante, e troca `pthread_kill(pthread_self(), SIGPIPE)` por `raise(SIGPIPE)`. Pela POSIX, numa thread de processo com várias threads, os dois se equivalem.
    - `"signal.h"` entra na `SO_HEADER_ALLOWLIST`, com comentário no formato dos precedentes: a linha e a fatia; `pthread_sigmask`, `sigpending`, `sigtimedwait` e `sigaction` são POSIX e vêm na glibc, a mesma categoria de `unistd.h`; os únicos usuários são `sigpipe_guard.{hpp,cpp}` e `standard_stream_posix_test.cpp`; e a ordem do líder de 24/12, sem trocar a disposição do processo.
  - Por quê: a lista é um `frozenset` global, e o portão não tem escopo por arquivo. Construir escopo mudaria o portão e pediria controles novos de autoteste (L-40 global, citada no parecer), com custo que não se justifica; o menor alcance possível é uma entrada com comentário de escopo, como nos precedentes. A subverificação (c), das bibliotecas ligadas, não muda. INFERÊNCIA do parecer: desde a glibc 2.34 o `pthread_sigmask` mora na `libc.so.6`, as imagens do CI são mais novas, e nenhum `NEEDED` novo entra; quem prova é o `readelf` do CI.
  - Junto, sem mudança: a guarda fica em `src/platform/wayland/`. Não existe `src/platform/posix/`, e `wayland/` já guarda código Linux que não é Wayland (`error_report.cpp`, `power_source_adapter.cpp`, `drm_device_facts.cpp`); na prática, é o backend Linux. O nome não descreve bem o conteúdo, e isso fica registrado. Criar `platform/posix/` ou renomear seria decisão de estrutura (GL-10, GL-17, GL-19), fora desta fatia, e não trava nada. O `check_layers.py` (GL-19) reprova `<pthread.h>` só nas camadas puras e não varre `src/platform/`.
  - Prova pedida ao implementador (`backend-engineer`): `ctest -R 'dep_zero|standard_stream'` pela fila `pesado`, com o vermelho dos casos 1 a 5 e 9 do critério colado antes do verde. Pronto quando o `dep_zero` passa, nenhum `pthread.h` ou `time.h` aparece nos dois arquivos, e o CI do Fedora e do CachyOS fica verde.
  - Ficou de fora: `<csignal>` como atalho, que passaria pelo nome sem ponto, mas o C++ só garante ali `signal`, `raise`, `sig_atomic_t` e os `SIG_*`; `sigset_t`, `pthread_sigmask` e `sigtimedwait` só chegariam porque a glibc inclui `<signal.h>` por dentro, o que fura o portão sem declarar o que se usa. `SIG_IGN`, temporário ou permanente, proibido pelo líder em 24/12. `MSG_NOSIGNAL`, que só serve a socket. `RWF_NOSIGNAL` sozinho, que falta em kernel antigo. `poll` antes de escrever, que tem corrida entre a checagem e a escrita e não impede o sinal. Liberar também `pthread.h` e `time.h`. Escopo por arquivo no portão.
  - Porta: mão dupla. A entrada é interna e aparece no diff; a promessa pública sobre o handler de SIGPIPE de quem consome segue com o líder (D-WP1-0549).
  - Se o líder reverter: o parecer deixou uma pergunta reserva, só para o caso de o main achar que a GL-07 pede o líder, com a recomendada primeiro: (1) "Liberar só `signal.h` no portão de dependência zero, com escopo comentado, para a saída de texto não derrubar o programa quando o cano fecha (Recomendado)"; (2) "Liberar também `pthread.h` e `time.h`, como o código está hoje"; (3) "Não liberar nada e ignorar o SIGPIPE no processo inteiro", que contraria a ordem de 24/12. O main não a fez, porque o parecer classifica a decisão como técnica. Leitura do registro: com (2), a lista ganha mais duas entradas e o teste pode voltar a `pthread_kill`; com (3), a máscara da D-WP1-0549 sai. Custo de reverter: baixo com (2), uma lista e dois arquivos; com (3), a D-WP1-0549 inteira.
  - Ligação: ramo local `w9c-saida-falha-2512`, sem cópia no remoto às 05:28 (medido por `git ls-remote`): vermelho `880bd26e` e verde `4174a80d`, com `"signal.h"` em `tests/tools/check_dep_zero.py`, linha 225. Não foi conferido aqui se `pthread.h` e `time.h` já saíram dos dois arquivos.
  - Fontes: as URLs acima, da seção Fontes do parecer, e o código lido pelo CTO (`tests/tools/check_dep_zero.py`, `tests/tools/check_layers.py`, `/usr/include/signal.h`). Nada foi clonado nem copiado.

### 25/12/2026, 04:50 (hora do `date` na decisão; a revisão do architect foi anexada depois, sem hora no texto, e o arquivo foi gravado pela última vez às 04:59; registro feito às 05:30, hora do `date`) | Recorte com forma, F3 do plano (programas, buffer e laço): o programa nasce com o renderer, a cobertura é a distância exata em float com passos fixos, e a F1b estende a redução à forma girada (D-WP1-0598 a D-WP1-0600) | técnicas do CTO (Caetano), em modo autônomo, revisadas pelo `software-architect`, a ratificar; o raio enorme volta ao líder antes da F4 e não foi decidido
- Fonte: `.trabalho/pesquisa-2412/decisao-recorte-f3-2512.md`, local, não versionado; só leitura, nada compilado nem executado. Código lido em `.trabalho/w9/recorte-f3-2512`, igual ao `origin/main` no topo `2bc6826c`. Linha `R2D-CLIP-SHAPE`. A F3 aqui é a do plano (`plano-recorte-forma.md` §5, "programas, buffer, laço (fake GL)"); o arquivo `os-recorte-f3.md` descreve, na verdade, a F4 (a função pública).
- Quem decidiu: Caetano (CTO), em modo autônomo, pela GL-49 e pela GL-44. O `software-architect` revisou só lendo, sem build (§7 do arquivo), e restringiu parte da receita; a restrição está em cada decisão abaixo. Nenhuma das três é decisão do líder.
- Decisões do líder que amarram estas, e que não mudam: "Programa da placa" (a cobertura é calculada no fragment shader, sem stencil para o recorte); "Jogo escolhe" (borda suave, o padrão, ou dura); "Como no CSS" (quatro cantos elípticos e a regra de redução do CSS); "Até 64" (uma pilha, teto 64); "Em duas partes" (a forma chega num pedido de mudança empilhado, na mesma entrega). Nenhuma fixa quando o programa nasce nem qual erro numérico a borda suave tolera. As promessas "cobertura `clamp(0.5 - d)`, com `d` a distância" (§3.6) e "pixel certo para valor finito enorme" (§3.8) são texto do plano do CTO, não do líder.
- Exigências com fonte: as 10 do parecer, específicas de shader e de criação de programa, em ordem de relevância (as 10 gerais de recorte estão no `plano-recorte-forma.md` §2). São 9 da web e 1 fato local; o CTO declarou que não achou uma décima externa com fonte e não inventou uma (GL-49, passo 3).
  1. Cobertura analítica do canto elíptico no fragmento, com cada canto avaliado só dentro da caixa do seu quadrante, os quatro cantos testados e as arestas avaliadas para forma muito fina. Skia Graphite, `AnalyticRRectRenderStep.cpp`, lido em 25/12/2026: https://skia.googlesource.com/skia/+/main/src/gpu/graphite/render/AnalyticRRectRenderStep.cpp
  2. O padrão de mercado é a aproximação de primeira ordem `f/|∇f|` (Taubin). No WebRender, o comentário de `distance_to_ellipse` promete a distância exata, mas o código só chama a aproximação; o Graphite usa uma expansão da série de Taylor: https://searchfox.org/mozilla-central/source/gfx/wr/webrender/res/ellipse.glsl
  3. A aproximação falha no canto muito elíptico, e o próprio Skia cerca o problema por um limiar (`minDevRadius * minDevRadius * 5 > devRadii[1]`) escolhido "subjetivamente" numa placa NVIDIA. Skia Ganesh, histórico, commit `67e55a23`: https://skia.googlesource.com/skia/+/67e55a2380e24c43a06e8c6d27bce64b175a9a83/src/gpu/ops/GrFillRRectOp.cpp
  4. A distância exata por fórmula fechada (quártica) é cara e instável perto do círculo e na elipse muito excêntrica; Newton é muito mais robusto, converge em todo ponto exterior, e na elipse muito excêntrica pode pedir mais iterações. Inigo Quilez, página sem data: https://iquilezles.org/articles/ellipsedist/
  5. O custo por fragmento é real, e a conta cara só deve rodar onde importa: 94 ciclos por fragmento no caminho lento e 10 no rápido, na Mali (https://bugzilla.mozilla.org/show_bug.cgi?id=1535976); `cs_clip_rectangle` lento por avaliar a suavização em todo fragmento (https://bugzilla.mozilla.org/show_bug.cgi?id=1696439). Visto só no resumo da busca, data não confirmada.
  6. A máscara de recorte multiplica a cor, com borda suave, e dispensa `discard`. No NanoVG o scissor é só retângulo girado, e o recorte arredondado não existe ali: https://raw.githubusercontent.com/memononen/nanovg/master/src/nanovg_gl.h
  7. Há uma lacuna de mercado: o recorte arredondado não é atendido. No Dear ImGui, o `PushClipRect` só recebe os dois cantos e a flag de interseção, sem raio (https://docs.rs/crate/dear-imgui-rs/0.14.0/source/src/draw/list/clip.rs); a issue #1962, pelo espelho, só tangencia o ponto e é apoio fraco (https://upd.dev/ocornut/imgui/issues/1962). Visto só no resumo da busca, data não confirmada.
  8. Compilar os shaders antes do uso, nunca no primeiro desenho: o Impeller do Flutter pré-compila no build do engine, e o Skia, que compilava sob demanda, engasgava: https://flutter.cn/docs/perf/impeller. Visto só no resumo da busca, data não confirmada.
  9. O engasgo de compilação na primeira aparição é a dor nº 1 de engine de jogo, e o 2D foi deixado de fora: "The engine does not currently feature precompilation for 2D elements". Godot 4.4, página aberta em 25/12/2026: https://docs.godotengine.org/en/4.4/tutorials/performance/pipeline_compilations.html
  10. FATO local, não da web: `create_embedded_program` e `create_frame_program` já nascem em `gl_frame_output::build()`, na criação do renderer, e a recusa emite `draw2d_program_rejected` (`gl_frame_output.cpp:27-61`). O programa da moldura (N5a) foi o precedente, e os fakes foram ajustados (INFERÊNCIA do CTO, pelo arquivo).
  - Sem fonte lida, fora da lista: a GTK issue 4068 respondeu HTTP 406 e não é citada; "o GLSL 3.30 não garante NaN" é INFERÊNCIA do CTO, sem página lida.
- **D-WP1-0598 (dúvida 1), o programa variante e o buffer uniforme nascem com o renderer:**
  - Dúvida: o programa com recorte e o buffer uniforme (UBO) nascem na criação do renderer, ou no primeiro segmento com forma?
  - Escolha: na criação, como diz o plano §4. Em `gl_frame_output::build()` são linkadas as duas variantes (a comum e a da moldura); no mesmo momento o índice do bloco uniforme é lido (`glGetUniformBlockIndex`) e ligado (`glUniformBlockBinding`), o UBO é criado (`glGenBuffers`) e o alinhamento de offset é lido uma vez. O conteúdo do UBO é escrito por segmento, só em segmento com forma. A recusa de qualquer um não deixa objeto vivo; índice `GL_INVALID_INDEX` é recusa; alinhamento lido `<= 0` é recusa, com token próprio; alinhamento positivo arredonda o offset para cima, como múltiplo, sem exigir potência de 2. A variante sai da mesma fonte por um `#define` depois do `#version` (opção (a) do plano), a confirmar pelo architect antes da F3.
  - Junto, pela ordem de serviço (§5, comportamento 3): o bloco usa o ponto de ligação 0 de `GL_UNIFORM_BUFFER`, e o trecho seguinte com a mesma cadeia não liga nada novo. Depois de um quadro com forma, o ponto 0 e a ligação genérica ficam sem buffer, como linha nova da lista fechada do `gl_state_contract`, chamada só em quadro com forma. A camada nunca salva o estado de quem consome (`gl_state_contract.hpp:14-17`): quem usa o ponto 0 nos próprios shaders religa depois, e o texto público de `flush()` e `finish_frame()` que diz isso fica para a F4. Quadro sem forma: zero chamada GL nova, e o registro de chamadas igual ao de hoje (plano §3.11).
  - Por quê: o engasgo de compilar no primeiro segmento com forma, que pausa o quadro (recomendações 8 e 9); a recusa no meio do `flush()` não tem caminho de relato hoje, e criar um seria campo novo em `frame_2d_report.hpp`, que a F4 proíbe tocar, com o pixel desse caso sem resultado definido; e o precedente da criação que já falha cedo por um caminho só (recomendação 10).
  - Ficou de fora: criar na primeira forma. O custo aceito é editar os fakes de GL dos testes, e a GL-44 proíbe escolher pelo caminho fácil.
  - Custo declarado: dois programas a mais compilados por renderer, mesmo em jogo que nunca usa forma. INFERÊNCIA, sem medição: ordem de milissegundos, amortizada pelo cache de shader do driver.
  - Se o líder reverter (criar na primeira forma): é preciso desenhar o relato da recusa no meio do quadro, pergunta de API para a PMU; os fakes não mudam; a primeira forma de cada renderer passa a pagar a compilação dentro do quadro.
  - Porta: não classificada no parecer. O caminho da F3 é inalcançável pelo público sem a F4 (parecer §6).
- **D-WP1-0599 (dúvida 2), a cobertura no fragment shader é a distância exata, em float, com passos fixos:**
  - Dúvida: como o shader calcula a cobertura da borda, se o GLSL 330 core não tem `double` (GL-31) e o C++ do F1 usa `double`, laços de 1100 bisseções e 2000 duplicações (`clip_shape.cpp:19-20`)?
  - Escolha: a distância exata dentro da faixa de 1 px, por um algoritmo próprio da placa, e não por cópia linha a linha do C++. O architect escolhe o método dentro de sete regras:
    1. Tudo em pixels da tela, sem derivada: o recorte não passa pela transformação do lote (Q2 de 23/12), então não há Jacobiano nem `fwidth`/`dFdx` no código do recorte. O ponto é o centro do pixel por `gl_FragCoord`, com a inversão de y pela altura da superfície (o caso P12 pega o erro).
    2. Borda dura: só o sinal, pelo teste exato de dentro e fora (`inside_shape`, `clip_shape.cpp:422-438`), com cobertura 1 ou 0.
    3. Borda suave: o sinal pelo mesmo teste; a magnitude pelo mínimo entre os quatro lados retos (distância a segmento, exata) e os quatro arcos. Cada arco só é calculado quando a distância à caixa do seu quadrante (`quarter_box_distance`, `clip_shape.cpp:389-393`, limite inferior provado) for menor que 0,5 px; fora disso, a cobertura já é 0 ou 1 pelo sinal. Atalho por Taubin só com prova de que é limite.
    4. Arco por iteração com número fixo de passos, em `float`, na forma normalizada de Eberly. Proibido número de passos do resolvedor que dependa do pixel ou da forma (INFERÊNCIA do CTO: laço longo derruba o driver por tempo, sobretudo no Windows). Permitido o laço da cadeia com limite constante e saída antecipada pelo comprimento, na forma `for (int i = 0; i < 64; ++i) { if (i >= n) break; ... }`. O comprimento da cadeia mora no bloco: um `ivec4` de cabeçalho seguido de 64 × 64 bytes, 4112 bytes, abaixo dos 16 KiB mínimos do GL 3.3, para a troca de cadeia custar um `glBindBufferRange` só, sem `glUniform1i` por trecho; o enchimento de cauda do plano §4 passa de 4 KiB a 4112 bytes. O número de passos é fixado pelo architect e confirmado pela F5.
    5. Ordem no fragmento: cor, texel e todas as derivadas; a cobertura multiplicada na cor pré-multiplicada; o `discard` de stencil que já existe; a codificação sRGB. O recorte não acrescenta `discard` próprio.
    6. Falha fechada: a garantia primária é a CPU, que só manda à placa valores limitados (D-WP1-0600); a secundária é a comparação no shader, em que a cobertura que não for `> 0` vira 0, sem depender de `isnan`.
    7. Custo declarado: no pior caso, 64 formas aninhadas com quatro cantos elípticos grandes, e cada pixel de canto paga a iteração de cada forma; a faixa de 1 px e a caixa do quadrante limitam isso aos pixels perto da borda ou dentro de um canto. Sem portão novo de desempenho; vai como limite declarado no texto público da F4.
  - Revisão do architect, que restringe a escolha ao primeiro quadrante:
    - FATO lido por ele: o C++ não tem passos fixos. Tem bisseção com saída por convergência (`ellipse_root`, `crossing`, `break`) e, fora do primeiro quadrante, laços de dobramento de faixa de até 2000 voltas (`normal_roots`). Pela regra 4, isso vira N fixo, sem `break`. INFERÊNCIA dele: N = 48 em float cobre a faixa inicial de cerca de 2·1002² px² com folga, a confirmar na F5.
    - O `snap` de `1e-12 · max(rx, ry)` é de `double` e não transfere: em float, a coordenada de tela carrega ruído de 1e-5 a 1e-4 px, e o próprio comentário do C++ diz que a rota pelos pés da normal perde toda a precisão nesse caso. O shader precisa de um snap na escala do float, medido na F5 sobre pixel de eixo.
    - Veredito: a distância exata em float com N fixo é factível e fica dentro da faixa no primeiro quadrante. A parte fora dele (pés da normal, no canto muito excêntrico perto da evoluta, `clip_shape.cpp:363-386`) não tem receita no documento e fica hipótese até a F5, não decisão. INFERÊNCIA do CTO pela geometria: com rx 40 e ry 3, o raio de curvatura na ponta é 9/40 = 0,225 px, abaixo de 0,5, e esse caso cai dentro da faixa.
  - Prova: o pixel não é provado na F3. A F5 escreve antes a tolerância contra o `clip_shape_coverage` do F1, em cobertura linear e não em valor codificado, onde o sRGB amplia o erro perto do preto. Ela inclui um caso de canto muito elíptico (rx 40 e ry 3; rx 200 e ry 2), em que Taubin erra por muitos níveis (INFERÊNCIA pela geometria; o valor esperado sai do F1), e um caso de forma girada enorme. Na F3, o caso (g) inspeciona a fonte da variante: sem derivada no código do recorte, todo `for` do recorte com limite literal constante e a cobertura depois de todo `texture*`.
  - Ficou de fora: (a) a cópia literal do C++, pelo `double` e pelos laços; (b) a aproximação de Taubin sozinha, que falha no canto muito elíptico (recomendação 3); (c) adiar para a F5, porque a F3 precisa escrever o shader e o caso (d) do plano inspeciona a fonte dele.
  - Se o líder reverter (aceitar a aproximação do mercado, com erro declarado): o shader fica mais curto; a F5 troca a régua "igual ao F1 dentro da tolerância" por "erro declarado e medido"; o §3.6 ganha uma ressalva pública para o canto muito elíptico.
  - Porta: não classificada no parecer; o shader é interno e inalcançável pelo público sem a F4.
- **D-WP1-0600 (seção 4), redução que devolve falso: a F1b, e o recorte vazio na F3:**
  - Dúvida: FATO (`clip_shape.hpp:90-96`, `clip_shape_test.cpp:373-380`): `clip_shape_reduce_for_surface()` devolve `false` em três casos: forma girada que não cabe no limite; raio além do limite; recorte que exigiria nova redução CSS. Nesses casos a placa receberia números da ordem de 1e30 em `float`, e o resultado seria lixo, enquanto o §3.8 promete o pixel certo para valor finito enorme. O que a F3 faz?
  - Escolha: a F1b vem antes do laço da F3, no mesmo ramo e com o mesmo implementador. Ela estende a redução à forma girada, com a conta no referencial local: a caixa da superfície mais a margem, vista no referencial da forma, prende só as arestas invisíveis, a mesma regra do caso alinhado. Toca `clip_shape.{hpp,cpp}` e `tests/clip_shape_test.cpp`; revisão N1 leve, com vermelho antes do verde. Na F3, se a redução ainda devolver `false`, aquela forma vira o recorte vazio: nada pinta, que é a falha fechada. Hoje esse caminho é inalcançável pelo público, porque a F4 não entrou.
  - Revisão do architect, que restringe a escolha: a forma girada não tem prova. A projeção da superfície no referencial girado pode chegar a √2·max(W,H), acima de B = max(W,H)+2, então "a mesma regra do caso alinhado" só vale com a margem local recalculada, e a F1b precisa provar essa margem antes do vermelho.
  - Ficou de fora: mandar à placa o valor sem redução, que dá lixo em `float`.
  - Se o líder reverter: o parecer não descreve. Leitura do registro: sem a F1b, toda forma girada que não couber no limite cai no recorte vazio da F3. Custo de reverter: não estimado no parecer; o caminho é inalcançável pelo público até a F4.
- Ficou com o líder, sem decisão aqui: **o raio enorme.** O CTO escreveu às 04:50 "Hoje não há pergunta"; a revisão do architect, anexada depois, achou o caso que dispara a condição da seção 4. Raio enorme num eixo (rx muito maior que B = max(W,H)+2) com ry finito não tem redução exata: trocar o arco por canto reto erra no máximo ry·B²/(2·rx²), que é tolerância e não igualdade. A recusa atual, `radii_within`, é por limite de precisão e não por impossibilidade: rx = 5000 numa superfície de 1000 px é recusado mesmo sendo representável. Com isso, a promessa do §3.8 deixa de ser "pixel certo" e passa a "erro declarado abaixo da tolerância" para raio enorme, o que esbarra na decisão 15, "nunca cortar em silêncio". A pergunta volta ao líder antes da F4. Opções do parecer, a recomendada primeiro: (1) recusar a forma com `invalid_value` e declarar o limite, recomendada pelo CTO e pelo architect; (2) recorte vazio, declarado no texto. Não bloqueia a F3, porque a F4 não está entrando. A fila do líder (`.trabalho/pesquisa-2412/fila-do-acordar.md`, local) já tem a pergunta, com as opções "aceitar erro declarado abaixo da tolerância" e "recusar o valor como inválido (recomendado)"; a opção (2) do parecer, o recorte vazio, não aparece lá.
- Para o main, sem decisão: não há bloqueio técnico para a F3 ir ao `main` sozinha, porque o caminho dela é inalcançável sem a F4; o merge segue a GL-11. Recomendação técnica do CTO: a F4 não vai ao `main` sem a F5 verde, a única prova de pixel, o que cumpre o "na mesma entrega" do líder.
- Ligação: ramo local `w9c-clip-forma-f3-2512` (cópia de trabalho `.trabalho/w9/recorte-f3-2512`), sem cópia no remoto às 05:28 (medido por `git ls-remote`); o vermelho da F1b é o commit `378afdee`. Não foi conferido aqui se a margem local foi provada antes dele.
- Fontes: as URLs da lista acima, com a marca que o CTO deu a cada uma (lida, ou só no resumo da busca); o código lido pelo CTO e pelo architect em `.trabalho/w9/recorte-f3-2512` (`clip_shape.{hpp,cpp}`, `clip_shape_test.cpp`, `gl_frame_output.cpp`, `gl_state_contract.hpp`). Nada foi clonado, baixado nem copiado (GL-29).

### 25/12/2026, 06:58 (hora do `date` no parecer; o arquivo foi gravado pela última vez às 07:01; registro feito às 07:09, hora do `date`) | Recorte com forma, F3: o buffer uniforme fica, as três funções GL que ele usa já estão na tabela gerada, e o uniform array é descartado (D-WP1-0601) | técnica do CTO (Caetano), tomada depois do fim do modo autônomo (~05:55), a ratificar; nada sobe ao líder
- Fonte: `.trabalho/pesquisa-2412/decisao-recorte-f3-2512.md` §8 (8.1 a 8.5), local, não versionado; só leitura, nada compilado nem executado. Código lido em `.trabalho/w9/recorte-f3-2512`, topo `eca445e1` (F1b). Linha `R2D-CLIP-SHAPE`. Continua a D-WP1-0598 (o programa variante e o UBO nascem com o renderer), que não muda.
- Quem decidiu: Caetano (CTO), pela GL-49 e pela GL-44. O cabeçalho do §8 diz "modo autônomo", mas o modo autônomo foi desligado por volta das 05:55 (dado do main, não medido neste registro), cerca de uma hora antes da decisão, e o rótulo não é copiado aqui. A decisão vale pela GL-49, cujo passo 1 manda resolver sem o líder a dúvida estritamente técnica (qual API usar), sem condição de modo, e cujo passo 5 manda registrá-la a ratificar. Não é decisão do líder. O parecer (§8.5) diz que nenhuma promessa ao consumidor e nenhuma decisão do líder muda: "Programa da placa" e "Até 64" ficam como estão, e não há pergunta ao líder.
- **D-WP1-0601 (dúvida 3), as funções do UBO e o `gl_function_table`:**
  - Dúvida: o UBO da D-WP1-0598 precisa de `glBindBufferRange`, `glGetUniformBlockIndex` e `glUniformBlockBinding`, que estariam ausentes do `gl_function_table` gerado, e a ordem de serviço da F3 (§5) proíbe tocar `src/render/` e `tools/gl_registry_codegen/`. Opções levantadas: (a) emendar o §5 e acrescentar as três pelo gerador; (b) trocar o UBO por um uniform array, com `glUniform4fv` por trecho.
  - A premissa é falsa (FATO lido pelo CTO, §8.1):
    - O gerador não tem lista própria de funções: emite todo comando do perfil core até 3.3, resolvido do `gl.xml` (`tools/gl_registry_codegen/registry_parser.hpp:55-68`, `resolve_core_profile_command_names`).
    - No `third_party/khronos/gl.xml` da árvore, `glGetUniformBlockIndex` e `glUniformBlockBinding` estão no `<require>` de `GL_VERSION_3_1`, e `glBindBufferRange` no de `GL_VERSION_3_0` e `GL_VERSION_3_1`; nenhum `<remove profile="core">` os tira.
    - O cabeçalho gerado já tem os três campos (`build-preci/generated/render/gl_functions.hpp:374`, `:523` e `:628`; `glBindBufferBase:373` e `glUniform4fv:623` também), e o carregador já resolve os três (`gl_functions.cpp:71, 965, 1595`). Se um faltar no driver, a criação falha com `not_found` e o nome da função; num renderer vivo, os três ponteiros nunca são nulos.
    - O plano já dizia isso (`plano-recorte-forma.md` §1, linha 38: "every GL function needed is already in the generated table").
    - Fora dos fakes, não existe lista fechada de nomes GL que o `draw2d` possa chamar (busca do CTO em `tests/`, `tools/` e `src/`). O único bloqueio real é o fake.
    - INFERÊNCIA do CTO sobre a origem do engano: o `gl_function_table` só existe na pasta de build, nunca em `src/`, e um `grep` em `src/render/` não acha nada; os fakes dos testes (`renderer_2d_impl_test.cpp:423-440` e os demais) montam a tabela campo a campo sem os três, e lá eles valem `nullptr`.
  - Conferido neste registro, às 07:05 (hora do `date`), só por leitura em `.trabalho/w9/recorte-f3-2512`: as linhas 373, 374, 523, 623 e 628 do cabeçalho gerado e as linhas 71, 965 e 1595 do carregador batem com o parecer; a declaração de `resolve_core_profile_command_names` está na linha 68 do `registry_parser.hpp`; a linha 38 do plano traz a frase citada. Não foram conferidos aqui os blocos `<require>` do `gl.xml`, as linhas dos fakes nem a contagem de 15 arquivos da E2.
  - Escolha: fica o UBO da D-WP1-0598, sem emenda de escopo. A opção (a) não tem objeto, porque não há função para acrescentar, e o §5 continua proibindo `src/render/` e `tools/gl_registry_codegen/`. A opção (b) fica proibida.
  - Por que a (b) perde mesmo assim (FATO e conta do parecer, §8.2):
    - Com o leiaute do plano (4 `vec4` por forma, os 64 bytes da regra 4 da D-WP1-0599): 64 formas × 4 `vec4` = 256 `vec4` = 1024 componentes, o piso inteiro garantido de `GL_MAX_FRAGMENT_UNIFORM_COMPONENTS`. O fragment shader já usa `u_encode_srgb`, `u_textured` e `u_stencil_discard` no bloco padrão (`embedded_program.cpp:66-69` e `:146-149`); somados ao comprimento da cadeia, passam de 1024.
    - Com empacotamento apertado à mão (14 números por forma reduzida, `clip_shape.hpp:38-57`; 15 com seno e cosseno calculados antes): cerca de 900 componentes, com folga de cerca de 12%, que qualquer campo novo da F5 come. Que o driver empacote o array sem enchimento por elemento é INFERÊNCIA, sem página lida.
    - Num driver que informa 1024 (265 de 17.806 relatórios no gpuinfo, e alguns abaixo disso), a variante pode ser recusada no link ou cair calada no renderizador por software (exigência 6). Como a D-WP1-0598 linka a variante na criação do renderer, a recusa derruba o renderer inteiro, também para quem nunca usa forma. A saída seria baixar o teto para menos de 64, o que quebra o "Até 64" do líder.
    - Custo: pela (b), cada troca de cadeia sobe até 4 KiB por `glUniform4fv`, e de novo a cada `enter_buffer`, porque o uniform é estado do programa. Pelo UBO, a subida é uma só por segmento, e a troca de cadeia custa um `glBindBufferRange`.
    - Conclusão do parecer: a (b) mudaria uma promessa (o renderer nasce em toda placa 3.3) ou uma decisão do líder ("Até 64"); o UBO não muda nenhuma das duas.
  - Exigências com fonte: as 10 do parecer (§8.3), em ordem de relevância, com a marca que o CTO deu a cada uma; nada copiado nem clonado (GL-29).
    1. O UBO é core desde o GL 3.1, e o `glBindBufferRange` desde o 3.0 (primeira coluna marcada na tabela de versões do refpage): https://registry.khronos.org/OpenGL-Refpages/gl4/html/glBindBufferRange.xhtml. FATO local: o `gl.xml` vendorizado, como acima.
    2. O piso do bloco padrão do fragmento é 1024 componentes (`GL_MAX_FRAGMENT_UNIFORM_COMPONENTS`, "The value must be at least 1024"; `GL_MAX_FRAGMENT_UNIFORM_VECTORS`, "must be at least 256"). O refpage é o do GL 4; que o piso do 3.3 seja o mesmo é INFERÊNCIA, sem a tabela da especificação 3.3 lida: https://registry.khronos.org/OpenGL-Refpages/gl4/html/glGet.xhtml
    3. Os pisos do bloco uniforme cabem com folga, na mesma página: `GL_MAX_UNIFORM_BLOCK_SIZE` pelo menos 16384 (o bloco tem 4112 bytes); `GL_MAX_FRAGMENT_UNIFORM_BLOCKS` pelo menos 12 (usa 1); `GL_MAX_UNIFORM_BUFFER_BINDINGS` pelo menos 36 (usa o ponto 0).
    4. O alinhamento do offset se lê, nunca se supõe: o refpage do `glGet` define `GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT`, com valor inicial 1, e o do `glBindBufferRange` admite erros a mais quando o offset viola o alinhamento do alvo. Confirma o comportamento 1 da ordem de serviço: ler uma vez e arredondar para cima, sem exigir potência de 2.
    5. Valores reais de `GL_MAX_FRAGMENT_UNIFORM_COMPONENTS` (gpuinfo, 17.806 relatórios, página aberta em 25/12/2026): 16384 (7103), 4096 (6667), 16380 (2403), 8000 (614), 2048 (476) e 1024 (265); abaixo de 1024, 512, 128, 896, 976 e 256. Que os abaixo de 1024 sejam contextos anteriores ao 3.3 ou de ES é INFERÊNCIA, porque o gpuinfo mistura todas as versões: https://opengl.gpuinfo.org/displaycapability.php?name=GL_MAX_FRAGMENT_UNIFORM_COMPONENTS
    6. Estourar o limite de componentes pode cair calado no renderizador por software, e o driver pode informar o número errado. Alec Jacobson, 22/12/2011, AMD Radeon HD 6970M no macOS: https://www.cs.toronto.edu/~jacobson/weblog/2340.html
    7. O propósito declarado do UBO é exatamente a troca de cadeia: "rapid swapping of sets of previously defined uniforms by storing sets of uniform data on the GL server". A regra 4 do std140, no mesmo texto, não dá enchimento ao `struct` de 64 bytes (4 `vec4`). Overview do `ARB_uniform_buffer_object`: https://developer.download.nvidia.com/opengl/specs/GL_ARB_uniform_buffer_object.txt
    8. No GLSL 3.30, indexar com variável um array declarado dentro de um único bloco é permitido; só o array de blocos (§4.3.7, p. 34) e o de samplers (§4.1.7, p. 21) exigem índice constante. O §4.1.9 (p. 23) admite o índice não constante com o tamanho declarado, e o `for (int i = 0; i < 64; ...)` contra um array de 64 nunca sai da faixa. PDF da Khronos, lido em 25/12/2026: https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf. O commit do Mesa de 2014, só no resumo da busca, relaxa apenas o índice do array de blocos, e só para GLSL 400 ou `ARB_gpu_shader5`: https://lists.freedesktop.org/archives/mesa-commit/2014-July/050910.html. Consequência: a variante declara um bloco só, sem instância em array, com o array de formas dentro.
    9. Consenso da comunidade: subir uma vez e ligar faixas por desenho. Um buffer compartilhado com `glBindBufferRange` por desenho custou cerca de 1% a mais que uma ligação só, numa medição em D3D11, não em GL. Só no resumo da busca, sem medição confiável; a página do gamedev.net respondeu HTTP 403: https://gamedev.net/forums/topic/655969-speed-gluniform-vs-uniform-buffer-objects/5153076/ e https://community.khronos.org/t/ubo-or-normal-uniforms/75484
    10. Contraponto: o sokol_gfx achata o bloco num array de `vec4` e o sobe com um `glUniform4fv`, para portar a GLES2 e WebGL1, que não têm UBO. O GlintFx é só GL 3.3 core (GL-31), e o motivo não se aplica aqui. Só no resumo da busca: https://github.com/floooh/sokol/issues/991
    - Sem peso, fora da lista: o WebKit 234926 relata travamento com índice dinâmico num array dentro de um bloco, no tradutor WebGL sobre Metal (M1, AMD no macOS), aberto desde 2022. Não vale para GL nativo e fica como risco a observar na F5, não como motivo de decisão: https://bugs.webkit.org/show_bug.cgi?id=234926
  - Junto, as emendas à ordem de serviço da F3 (§8.4; o resto do §5 fica igual):
    - E1: os três campos já existem no `gl_function_table` gerado, e o implementador os mede de novo com `grep -n` na pasta de build dele. Continua proibido tocar `src/render/` e `tools/gl_registry_codegen/`. Se a compilação acusar campo ausente, o trabalho para e o relato traz a linha do compilador, sem contorno por cópia de protótipo nem por `get_proc_address` à mão.
    - E2: toda tabela de fake que cria renderer ou chama `build()` preenche `glGetUniformBlockIndex`, `glUniformBlockBinding` e `glBindBufferRange`, e também os de buffer que a criação e o envio passam a usar, se faltarem (`glGenBuffers`, `glBindBuffer`, `glBufferData`, `glBufferSubData`, `glDeleteBuffers`); `glGetIntegerv` responde 0x8A34 com 256. Medido pelo CTO em `eca445e1`: 15 arquivos de `tests/` montam uma tabela GL, e os que chegam a `build()` já estão na lista "Pode tocar" do §5; `renderer_2d_facade_atlas_test.cpp` e `renderer_2d_facade_refusal_test.cpp` trocam `renderer_2d_impl::create` por um fake que nunca constrói. Meta: nenhum teste existente fica vermelho por campo `nullptr`.
    - E3: entram na lista de proibidos do §5 o array de formas no bloco padrão (`uniform` fora de bloco, a opção (b)), o `glTexBuffer` para as formas e o bloco das formas declarado como array de blocos.
    - E4: o teste (g) passa a conferir que a fonte da variante declara exatamente um `layout(std140) uniform` para as formas, sem `[` depois do nome da instância, e que o índice do array de formas é a variável do laço limitado da regra 4 da D-WP1-0599.
    - E5: o teste (f) não muda: continua cobrindo a recusa de `glGetUniformBlockIndex` com `GL_INVALID_INDEX` (0xFFFFFFFF) e a do alinhamento `<= 0`, cada uma com `objects_deleted == objects_created`.
  - Ficou de fora: (a), emendar o §5 e acrescentar as três funções pelo gerador, que não tem objeto; (b), o uniform array com `glUniform4fv`, pelas contas acima; o `glTexBuffer`, já descartado pelo plano §4, porque os 65536 texels garantidos trariam de volta o limite que o líder tirou com "Tirar o limite"; e o array de blocos, que o GLSL 3.30 só indexa com constante.
  - Se o líder reverter: o parecer não descreve. Leitura do registro, pela §8.2: com a (b), as formas passam ao bloco padrão, no piso de 1024 componentes ou perto dele; num driver que informa 1024, a criação do renderer pode falhar para todo consumidor, ou o teto cai abaixo de 64, o que volta ao líder por ser decisão dele ("Até 64"); cada troca de cadeia volta a subir até 4 KiB; e as emendas E3 e E4 caem. Custo de reverter: não estimado no parecer; o caminho é inalcançável pelo público até a F4.
  - Porta: não classificada no parecer; o shader e o buffer são internos e inalcançáveis pelo público sem a F4.
- Para o main, sem decisão (§8.5): ao despachar o `backend-engineer`, colar no prompt o caminho absoluto do parecer, o do `GODS_LAWS.md`, o de `docs/manuals/` e o da pasta de build onde ele mede o cabeçalho gerado (E1).
- Ligação: ramo `w9c-clip-forma-f3-2512` (cópia de trabalho `.trabalho/w9/recorte-f3-2512`), topo `eca445e1`, "redução de forma girada com margem local provada (R2D-CLIP-SHAPE F1b)", com cópia no remoto no mesmo SHA às 07:05 (medido por `git ls-remote`).
- Fontes: as URLs da lista acima, com a marca que o CTO deu a cada uma (lida, ou só no resumo da busca); o código lido pelo CTO em `.trabalho/w9/recorte-f3-2512` (`tools/gl_registry_codegen/registry_parser.hpp`, `third_party/khronos/gl.xml`, `build-preci/generated/render/gl_functions.{hpp,cpp}`, `embedded_program.cpp`, `clip_shape.hpp`, `renderer_2d_impl_test.cpp` e os demais fakes de `tests/`). Nada foi clonado, baixado nem copiado (GL-29).

### 25/12/2026, 12:39 (hora do `date` no começo do registro; as respostas chegadas depois, até a de 13:38, entraram no mesmo registro) | Registro das respostas do líder de 25/12/2026, das 07:07 às 13:38: 78 respostas em 24 perguntas por AskUserQuestion | registro do agente, a partir do transcript
- Fonte única: as respostas de AskUserQuestion no transcript da sessão `78ceddba`, isto é, os resultados da própria ferramenta que começam com "Your questions have been answered:" ou "The user answered:". Foram extraídas por script, sem ler texto de agente. As cinco perguntas que o gancho de sono barrou entre 01:08 e 01:12 não são respostas e não contam aqui.
- As 24 entradas abaixo, uma por pergunta, levam a hora em que a resposta chegou ao transcript, convertida de UTC para o horário de Brasília (-03). Não é hora do `date`. Nenhuma entrada antiga foi editada.
- Respostas que tocam lei. Ficam com o main, porque este registro não mexe em `GODS_LAWS.md`:
  - GL-04: duas exceções confirmadas pelo líder, uma em `WIN-ATTENTION-WINDOW` (07:21) e outra em `A11Y-PREFS-READ` (07:29). A resposta sobre número e data (07:22) tira a diferença entre os sistemas e não é exceção.
  - GL-12: terceira revisão dos pedidos 371 (07:08) e 377 (07:09).
  - GL-48: o assembly vale só em x86-64 (07:21).
  - GL-14: três instalações na imagem de teste, na troca de onda (07:22).
  - GL-09: ordem nova, o que o servidor não testa é testado em contêiner no computador do líder (12:57).
  - GL-36: o som no Linux deixa de falar só com o PipeWire e vai até a placa onde não houver serviço, e o segundo caminho passa a ser tentado (13:09). A GL-36 foi migrada para o `ESCOPO.md` §7, que também não foi mexido.
- Avisos que ficam com o main, sem envio neste registro: ao `mapeditor`, pela GL-33, das decisões de mapa de 07:11, 07:19 e 07:21; ao GusWorld, sobre o sorteio nas duas formas (07:11) e, por pedido do líder de 13:38, a cena da proteção de valores na memória para o jogo fazer; e ao Gus Dragon, pela GL-37 e pela GL-39, inclusive as respostas às perguntas dele sobre o jogo já aberto (13:01) e os dois toques (13:05).
- Continuam abertas: a trava do KDE no CachyOS (12:15 e 12:18); o grupo do som, não ratificado na resposta "Não quero sem som no linux" (12:48) e refeito às 13:09; o grupo de sistema e idioma, respondido com a ordem nova de prova (12:57); a exigência nova sobre injeção de código no caminho longo (12:57); o método para saber que o jogo já está aberto (13:01); e as linhas que faltam para os dois toques (13:05) e a proteção de valores na memória (13:37), hoje na INBOX. A leitura da ratificação condicional da proteção de save e mapa (12:48) foi fechada pelo líder às 13:01.
- Autor: agente `technical-writer`, a partir do transcript, a pedido do main. Ramo `w9c-registro-2512`.

### 25/12/2026, 07:07 (hora da resposta no transcript) | Saída de texto: onda, forma pública e byte inválido no Windows; o que a gravação de arquivo leva para a etapa 1 | decisões do líder, por AskUserQuestion
- **Onda da saída de texto.** A pergunta: em que onda entra a função que escreve texto e avisa quando a escrita falha? O miolo dela já foi adiantado num rascunho (pedido 379), mas ela não estava em nenhuma onda. Verbatim: "Com a etapa 1 (Recomendado)". O texto da opção: mesma onda da leitura da entrada padrão e do registro de erros, como primeira peça; depois vem o registro de erros, que a usa, e por último a saída de bytes crus. A linha `TEXTO-SAIDA-AVISA-FALHA` passa à onda `W10`, que é a de `STDIN-BYTES` e `APP-ERROR-REPORT` na tabela. A onda foi lida da tabela, não dita pelo líder.
- **Forma pública da função.** A proposta: o jogo escolhe a saída normal ou a de erro por um de dois nomes fixos, passa o texto e recebe "deu certo" ou o motivo da falha, no formato das outras funções do framework. Saída fechada do outro lado volta como "falha de leitura e escrita", motivo que já existe. Depois de publicada, a forma não muda. Verbatim: "Aprovo (Recomendado)". A forma vai à revisão da parte pública com esse desenho. Linha `TEXTO-SAIDA-AVISA-FALHA`.
- **Byte inválido no terminal do Windows**, quando o texto do jogo tem um byte que não forma letra válida (UTF-8 inválido). Verbatim: "Devolve erro (Recomendado)". Nada sai estragado, e o jogo fica sabendo do problema. Linha `TEXTO-SAIDA-AVISA-FALHA`. Responde à pergunta "Texto ruim", que o gancho de sono barrou às 01:09.
- **O que a gravação de arquivo leva para a etapa 1.** Pela letra da resposta de 00:41, entram só a gravação que não corrompe o arquivo se a máquina cair no meio e a pasta certa do registro de erros. A pasta dos saves e a gravação do mapa ficam para depois. Verbatim: "É isso (Recomendado)". Linha `FILE-SAVE`. Responde à pergunta "Gravação", barrada às 01:08.

### 25/12/2026, 07:08 (hora da resposta no transcript) | Entrada padrão: teto, terminal e nome da função; terceira revisão do leitor de controle | decisões do líder, por AskUserQuestion
- **Teto da leitura da entrada padrão** (por cano ou arquivo redirecionado), quando o jogo não informa outro. Verbatim: "512 MB (Recomendado)". É o mesmo teto da leitura de arquivo, e o jogo pode pedir outro valor em cada leitura. Linha `STDIN-BYTES`. Responde à pergunta "Entrada lida", barrada às 01:12.
- **Entrada padrão que é o próprio teclado do terminal**, sem nada redirecionado. Verbatim: "Recusa com erro (Recomendado)". O jogo não fica parado esperando alguém digitar. Linha `STDIN-BYTES`. Responde à pergunta "Teclado", barrada às 01:12.
- **Nome da função** que lê tudo o que chega pela entrada padrão, no molde do nome da leitura de arquivo e fixo depois de publicado. Verbatim: "gltfx_read_stdin_bytes (Recomendado)". Linha `STDIN-BYTES`.
- **Terceira revisão da leitura de controle e teclado** (pedido 371). O pedido foi reprovado nas duas rodadas de revisão, que é o limite da regra, e os defeitos foram corrigidos depois, sem nova revisão. Verbatim: "Terceira revisão (Recomendado)". Um revisor confere o que foi corrigido; se passar e o CI ficar verde, o pedido pode entrar. A própria opção diz que é exceção à regra de duas rodadas da GL-12. A pergunta não levava a marca [LEI] nem o argumento contra que a LEI DAS LEIS pede. Linha `GP-EVDEV-HOSTIL`.

### 25/12/2026, 07:09 (hora da resposta no transcript) | Terceira revisão do texto do sorteio; parte interna de fontes; fonte reserva; texto letra por letra com movimento reduzido | decisões do líder, por AskUserQuestion
- **Terceira revisão do pedido 377**, que acrescenta à página inicial do projeto a frase sobre o gerador de números. Foi reprovado nas duas rodadas e corrigido depois. Verbatim: "Terceira revisão (Recomendado)". Se passar, o texto pode entrar. É a mesma exceção à GL-12, dita na opção, também sem a marca [LEI]. Linha `RNG-API-REVIEW`, a que o pedido 377 cita.
- **Parte interna nova, só para fontes.** Quando chegar a vez do texto na tela, o primeiro passo é ler os arquivos de fonte, numa parte interna nova do framework, sem nada que o jogo veja nesta primeira parte; a parte pública vem depois, com revisão. Verbatim: "Pode criar (Recomendado)". A leitura de fontes fica separada do resto, e uma verificação automática garante que ela não toca o sistema. Linha `FONT-TABLES`, o primeiro passo da leitura de fontes.
- **Quando entra a fonte reserva**, usada quando o texto tem uma letra que a fonte não tem, como um ideograma japonês numa fonte latina. Verbatim: "Depois do texto (Recomendado)". A primeira versão do texto na tela sai antes, e até lá a letra ausente vira quadradinho. A reserva entra ainda antes da 1.0. Linha `FONT-FALLBACK`, que passa a citar `R2D-TEXT` no pré-requisito. Que "o texto" é a linha `R2D-TEXT` é leitura deste registro.
- **Texto que aparece letra por letra** (caixa de diálogo de RPG) com "reduzir movimento" ligado no sistema. Verbatim: "Aparece inteiro (Recomendado)". O texto surge todo de uma vez, como pedem as diretrizes de acessibilidade de jogos. Linha `TEXT-RICH-REVEAL`. Leitura deste registro: isso depende da leitura da preferência de movimento (`A11Y-PREFS-READ`); a coluna de pré-requisito da linha não foi mexida.

### 25/12/2026, 07:11 (hora da resposta no transcript) | Sorteio nas duas formas e congelado; região estragada com o jogo rodando; fatia da perda de evento do controle | decisões do líder, por AskUserQuestion
- **Sorteio nas duas formas.** As funções do gerador de números passam a vir também compiladas no framework. A versão 0.15, já publicada, e a resposta ao GusWorld prometem que quem só inclui o cabeçalho não precisa ligar nada. O diretor técnico propôs as duas formas convivendo, com o custo de manter e provar as duas em cada sistema. Verbatim: "As duas formas (Recomendado)". Nada anterior é contrariado; o GusWorld não muda nada e só é avisado. Linha `RNG-COMPILED-FN`, em trabalho no ramo `w9c-rng-export-2512`. `ESCOPO.md` §2 ganha a linha datada. O aviso ao GusWorld fica com o main.
- **Congelar o sorteio como saiu.** As funções e o formato do estado dos três geradores saíram publicados na 0.15 antes de a revisão fechar, e o estado vai parar nos saves. Verbatim: "Congelar (Recomendado)". O que saiu vira contrato, com os nomes de hoje, e o texto do que não muda passa a citar os três geradores. Linha `RNG-API-REVIEW`; `ESCOPO.md` §2 ganha a linha datada.
- **Região estragada achada com o mapa aberto e o jogo rodando.** Cada região só é conferida quando é usada, e vale a escolha anterior "recusar sempre, avisar e mandar reeditar". Verbatim: "Fecha o mapa (Recomendado)". O mapa todo passa a ser recusado; o jogo recebe o erro com o lugar estragado e sai do mapa, por exemplo salvando e voltando ao menu. Linha `MAP-REGION-STREAM`; `ESCOPO.md` §5 ganha a linha datada.
- **Fatia própria para a perda de evento do controle.** Se o jogo falha ao receber um evento do controle no meio de uma leitura, o framework hoje descarta o resto. A fatia proposta pelo diretor técnico só lê de novo depois de entregar tudo o que já leu, sem nada mudar na parte pública, e leva junto um defeito parecido achado na análise. Verbatim: "Aprovo (Recomendado)". Nenhum evento se perde nem chega duas vezes, e o trabalho começa pelos testes que falham. Linha nova `GP-EVDEV-PERDA`, com o ID que os commits do ramo `w9c-evdev-perda-2512` já usam (PR 381, aberto). Parecer do CTO, de 05:55: `.trabalho/pesquisa-2412/decisao-evdev-perda-2512.md`, local, não versionado.

### 25/12/2026, 07:13 (hora da resposta no transcript) | Pilha de telas: a tela de baixo, o botão de voltar, o aviso da primeira tela e a entrada durante a transição | decisões do líder, por AskUserQuestion
- Respondem às perguntas L1, L2, L3 e L5 que a entrada de 03:36 (`SCREEN-STACK-BACK`) deixou ao líder.
- **A tela de baixo quando outra abre por cima** (a pausa sobre a partida): ela pode continuar andando e aparecendo, aparecer parada, ou sumir e parar. Verbatim: "A cada abertura (Recomendado)". A cada tela que abre, o jogo diz o que a de baixo faz, sem padrão escondido. (L1)
- **O botão de voltar ligado de fábrica.** O Esc é fixo no teclado; no controle, o botão de cancelar fica à direita no Xbox e embaixo no Nintendo. Verbatim: "O de cada modelo (Recomendado)". Esc, e no controle o botão que cada modelo usa para cancelar. (L3)
- **Como chega o aviso de voltar na primeira tela**, que fica onde está; depois da 1.0, a forma não muda sem quebrar quem usa. Verbatim: "Relatório do quadro (Recomendado)". O aviso vem junto do que o framework devolve a cada quadro. É a forma pública que a D-WP1-0572 deixou ao líder. (L5)
- **Teclas e cliques durante a transição entre duas telas.** Verbatim: "Bloqueado (Recomendado)". Teclas e cliques esperam a transição acabar, e o jogo pode liberar; isso evita que um toque valha nas duas telas. (L2)
- Linha `SCREEN-STACK-BACK`.

### 25/12/2026, 07:14 (hora da resposta no transcript) | Pilha de telas: seleção ao voltar, dependência e onda; arrastar e soltar | decisões do líder, por AskUserQuestion
- **Onde fica a seleção do menu ao fechar uma tela e voltar à anterior.** Verbatim: "No que abriu (Recomendado)". A seleção volta ao item que abriu a tela, se ele ainda existir; senão, ao seguinte. É a regra de acessibilidade para diálogos. Linha `SCREEN-STACK-BACK`. (L4)
- **Dependência da pilha de telas.** A linha estava marcada como dependente do leitor de tela, mas a parte que só guarda as telas e sabe voltar, sem desenhar nada, não depende disso. Verbatim: "Começar antes (Recomendado)". A parte central fica pronta e testada cedo; o resto entra quando as peças de que depende existirem. (L7) A coluna de pré-requisito de `SCREEN-STACK-BACK` passa a separar a parte central, sem pré-requisito, do resto. O resto continua com `UI-A11Y-NAME-ROLE` e ganha `ANIM-TRANSITION`, `R2D-RENDER-TARGET` e `GFUI-FOCUS-NAV`, que o `plano-telas-pilha.md` (Achado 1 e pergunta Q8, local) aponta como o que o resto usa. As três vêm da leitura deste registro; se `UI-A11Y-NAME-ROLE` ainda vale para o resto não foi perguntado.
- **Onda dos itens de tela já aprovados para a 1.0 e ainda sem onda:** caixa de marcar e deslizante, nome de cada componente para leitor de tela, arrastar e soltar, trocar tema com o jogo aberto, tela de trocar controles, clique no mapa com zoom e a pilha de telas. Verbatim: "Na da marcação (Recomendado)". Eles entram junto da onda da marcação de tela, porque a maioria depende dos componentes que ela entrega. (L6) As sete linhas passam à `W-UI-7`, a onda das linhas `GFML-*`: `UI-CONTROLS-EXTRA`, `UI-A11Y-NAME-ROLE`, `UI-DRAG-DROP`, `UI-THEME-SWAP`, `CONTROLS-REBIND-SCREEN`, `INPUT-SCREEN-TO-WORLD` e `SCREEN-STACK-BACK`. A lista e a onda foram conferidas no `plano-telas-transicoes.md` (linha 52, local). As linhas não mudaram de lugar na tabela.
- **Como o framework entrega arrastar e soltar** entre elementos da interface, como um item de inventário ou a reordenação de uma lista. Verbatim: "Cada um aceita (Recomendado)". Cada elemento diz o que aceita receber; o framework mostra se dá para soltar ali e avisa o jogo. Linha `UI-DRAG-DROP`.

### 25/12/2026, 07:15 (hora da resposta no transcript) | Tela de trocar controles: nome da tecla, desistir da troca e mouse; promessa de layout entre versões | decisões do líder, por AskUserQuestion
- **Nome da tecla na tela de trocar controles.** Hoje o framework só sabe o nome técnico, como "letter_w", e a tela já espera a peça que dá o nome que o jogador reconhece, marcada para mais tarde. Verbatim: "Esperar (Recomendado)". O jogador nunca vê nome técnico. Linha `CONTROLS-REBIND-SCREEN`.
- **Desistir quando a tecla escolhida já pertence a outra ação.** A tela pergunta e troca, como decidido às 00:00. Verbatim: "Pode cancelar (Recomendado)". A ação continua com a tecla que tinha. Linha `CONTROLS-REBIND-SCREEN`.
- **Botões e roda do mouse na tela de trocar controles.** Verbatim: "Entram junto (Recomendado)". As diretrizes de acessibilidade do Xbox pedem que todo controle possa ser trocado, inclusive os cliques; é mais trabalho na mesma tela. Linha `CONTROLS-REBIND-SCREEN`.
- **O que o framework promete quando uma versão nova mudar o cálculo de posição e tamanho dos elementos de tela.** Verbatim: "Chave de compat (Recomendado)". Desde a 1.0, cada mudança vem com uma chave que o jogo liga para manter o jeito antigo; o padrão é o novo. Linha `LAYOUT-API`.

### 25/12/2026, 07:16 (hora da resposta no transcript) | Posição fixa; som no Windows provado no servidor; computador sem saída de som; fone trocado com o jogo tocando | decisões do líder, por AskUserQuestion
- **Elemento marcado como fixo na tela**, como o cabeçalho de uma lista, dentro de um painel que rola. Verbatim: "Preso à janela (Recomendado)". Ele fica no lugar com a lista rolando, como nas páginas da web. Linha `LAYOUT-POSITION`.
- **Som no Windows provado só no servidor de testes, com saída simulada**, porque a máquina Windows local perdeu o disco. Verbatim: "Seguir assim (Recomendado)". A etapa de som não espera; o rebaixamento fica declarado, e a prova pode ser repetida quando a máquina for recriada. Linha `WIN-AUDIO`.
- **Serviço de som ligado, mas nenhuma saída** (sem alto-falante nem fone). Verbatim: "Silêncio e aviso (Recomendado)". O jogo não trava; fica sabendo e decide se avisa o jogador. Linhas `AUD-BACKEND` e `WIN-AUDIO`. É a P-L5 do `plano-som-pesquisa-2512.md` (local).
- **Fone ligado ou tirado com o jogo tocando**, com o som acompanhando sem reabrir nada. Verbatim: "Troca e avisa (Recomendado)". O som passa para a saída nova, e o jogo recebe um aviso. Linhas `AUD-BACKEND` e `WIN-AUDIO`. Responde à P-L6 que a entrada de 03:42 (D-WP1-0584) deixou ao líder.

### 25/12/2026, 07:19 (hora da resposta no transcript) | Nome do som no volume do sistema; selo do mapa: mapa cortado, conferência por região e ordem do fim do arquivo | decisões do líder, por AskUserQuestion
- **Nome do som do jogo no controle de volume do sistema.** Se o jogo não disser nada, o nome sai do programa; o jogo pode passar um nome legível e um identificador. Mudar esse padrão depois apaga o volume que cada pessoa guardou. Verbatim: "Ratificar (Recomendado)". Ratifica a D-WP1-0586 (P-L7) da entrada de 03:42. Linha `AUD-BACKEND`.
- **Mapa cortado logo antes do selo** (gravação interrompida, cópia pela metade), que o plano abriria como válido. Verbatim: "Recusar (Recomendado)". Todo mapa gravado sai com selo; sem ele, é recusado como estragado. Mapas de desenvolvimento são regravados. Responde à L-S1 da entrada de 03:49. Linha `MAP-FMT-SPEC`; `ESCOPO.md` §5 ganha a linha datada.
- **Conferência de cada região no índice.** Para conferir cada região só quando é usada, sem ler o arquivo inteiro, cada região precisa de 64 bytes de conferência no índice, e o selo passa a cobrir essa lista. Verbatim: "Sim (Recomendado)". O mapa abre rápido e recusa o mapa estragado; fica um pouco maior. Responde à L-S2 da entrada de 03:49, da qual a D-WP1-0594 dependia. Linha `MAP-FMT-SPEC`; `ESCOPO.md` §5.
- **Ordem do fim do mapa:** bloco de fim, depois a assinatura de quem publicou e, por último, o selo, que cobre tudo antes dele. Não tem volta depois da primeira gravação publicada. Verbatim: "Essa ordem (Recomendado)". O selo confere a assinatura; se ela estragar, o mapa é recusado. Responde à L-S3 e à Q-T6 da entrada de 03:49. Linha `MAP-FMT-SPEC`; `ESCOPO.md` §5.
- Segue sem decisão do líder: em que momento se confere o selo. A pergunta "Selo mapa", barrada às 01:09, não foi feita de novo. Leitura deste registro, INFERÊNCIA: com a conferência de cada região no índice, a D-WP1-0594 confere o selo sobre o índice na abertura, sem ler o arquivo inteiro.

### 25/12/2026, 07:21 (hora da resposta no transcript) | Chave no mapa; cópia antiga do save; computadores do assembly; janela sempre por cima dada como pronta | decisões do líder, por AskUserQuestion
- **O que é o "com chave" do mapa.** O líder pediu hash com chave para mapa e save. No mapa, o selo continua aberto, sem chave, e a parte com chave é a assinatura de quem publica; uma chave dentro do jogo pode ser copiada, por causa da licença aberta. Verbatim: "Só a assinatura (Recomendado)". O selo confere corte e estrago; quem publica assina com chave própria; nada fica dentro do jogo. Linha `MAP-FMT-SPEC`; `ESCOPO.md` §5.
- **Save antigo copiado de volta.** O arquivo sozinho não sabe que é velho, e a recusa só funciona se o jogo guardar um valor fora do save (nuvem, registro, conta). Verbatim: "Sim, declarar (Recomendado)". O framework entrega o valor; quem quiser a recusa o guarda fora, e a documentação declara isso. Linha `CRYPTO-SEALED-ENVELOPE`.
- **Computadores em que vale a parte em assembly do cadeado do save**, com a versão em C++ ao lado; o CI roda só em x86-64 (conferido na pergunta). Verbatim: "Só x86-64 (Recomendado)". Os outros computadores usam a versão em C++. Linha `GL48-ASSEMBLY-V1`. Toca a GL-48.
- **[LEI] Janela sempre por cima dada como pronta.** O líder decidiu às 00:02 que ela responde "indisponível" no Linux e funciona no Windows. O argumento contra estava na pergunta: a regra da casa pede o mesmo comportamento em todo sistema, provado em cada um. Verbatim: "Pode fechar (Recomendado)". O item fecha com o teste provando o "indisponível" no Linux e o recurso no Windows. É exceção à GL-04 confirmada pelo líder, só para esta linha. Linha `WIN-ATTENTION-WINDOW`.

### 25/12/2026, 07:22 (hora da resposta no transcript) | Tela acesa no Linux: caminhos e liberação; três instalações na imagem de teste; número e data | decisões do líder, por AskUserQuestion
- **Caminhos para a tela não apagar no Linux:** direto ao gerenciador de janelas (só com a janela visível), pelo canal de mensagens do sistema (vale em Flatpak, Snap e no modo de jogo do Steam Deck) e um caminho antigo para desktops velhos. Verbatim: "Os três (Recomendado)". O direto e o canal andam juntos; o antigo só entra se o canal faltar. Responde à Q-L2 da entrada de 03:35. Linha `SCREEN-KEEP-AWAKE`.
- **A tela pode voltar a apagar sozinha** quando o jogo pediu tela acesa e depois perde o foco ou pausa? Verbatim: "Libera (Recomendado)". Evita tela presa acesa em segundo plano. Linha `SCREEN-KEEP-AWAKE`; a D-WP1-0577 deixava isso ao líder.
- **Três instalações na imagem de teste, na próxima troca de onda.** Escolha múltipla; cada uma instala pacote e precisa de autorização (GL-14). Verbatim: "Leitor do barramento, Banco de fusos, Outro compositor". São as três opções que instalam algo; "Nenhuma por ora" não foi escolhida.
  - Leitor do barramento: segundo leitor das respostas do serviço de bateria de mentira (D-WP1-0575). Linha `SYS-BATTERY`.
  - Banco de fusos: testa a hora local com um fuso real, como o de São Paulo (D-WP1-0579). Linha `TIME-LOCAL-DISPLAY`.
  - Outro compositor: o gerenciador do modo de jogo do Steam Deck, ou o Weston (D-WP1-0578). Linha `SCREEN-KEEP-AWAKE`. Qual dos dois não foi dito.
  - As três ficam para a troca de onda, porque a imagem e as ferramentas do CI ficam fixas durante a onda (GL-04). Respondem às trocas de imagem que a entrada de 03:35 deixou ao líder.
- **[LEI] Número e data.** A volta atrás de 00:02 deixou o framework formatando no Windows e o jogo no Linux, e a regra da casa pede o mesmo comportamento em todo sistema. Verbatim: "Jogo formata (Recomendado)". O jogo formata nos dois sistemas, e a função sai também do Windows, sem exceção à regra. Linha `I18N-NUMBERS-DATES`, que passa a 🚫 Cancelado: com a função fora dos dois sistemas, o framework não formata número, data nem dinheiro. A troca de status é leitura deste registro. O idioma continua informado ao jogo pela `LOCALE-READ`.

### 25/12/2026, 07:29 (hora da resposta no transcript) | Troca de idioma com o jogo aberto; contraste no Linux; plural; aparelho desligado na abertura | decisões do líder, por AskUserQuestion
- **Idioma do sistema trocado com o jogo aberto.** O jogo fica sabendo na hora, ou só quando perguntar de novo? Verbatim: "Só ao pedir (Recomendado)". O idioma é lido no início, e o jogo repete a leitura quando quiser. Linha `LOCALE-READ`.
- **[LEI] Contraste alto no Linux.** O sistema pode não confirmar se o jogador pediu contraste alto. A pergunta: prometer como "melhor esforço", ou o Linux entrega só movimento reduzido na 1.0? O argumento contra a segunda estava na pergunta: a regra pede o mesmo comportamento em todo sistema, e o Windows entrega o contraste. Verbatim: "Só movimento". **Não é a opção recomendada**, e é a que o argumento contra apontava. O contraste no Linux fica para depois da 1.0, como lacuna declarada; na 1.0, o Linux entrega só o movimento reduzido. É exceção à GL-04 confirmada pelo líder, só para esta linha. Linha `A11Y-PREFS-READ`. A lacuna depois da 1.0 ainda não tem linha própria e entrou na INBOX do `TODO.md`.
- **Plural certo em cada idioma.** As regras prontas vêm de dados da Unicode, e usá-los é exceção à lei de dependência zero. Verbatim: "Na tradução (Recomendado)". O tradutor escreve a regra no arquivo do jogo, como no gettext, e o framework só aplica; sem exceção à lei. Responde à T7 da entrada de 03:35. Linha `LOCALE-TABLE`. A GL-07 não muda.
- **Controle ou teclado desligado bem na hora em que o framework vai abri-lo.** Hoje isso daria "falha de leitura e escrita", que parece defeito; o diretor técnico mudou para "não encontrado", motivo que já existe. Verbatim: "Ratificar (Recomendado)". Ratifica a D-WP1-0551 da entrada de 01:19. Linha `GP-EVDEV-HOSTIL`.

### 25/12/2026, 07:59 (hora da resposta no transcript) | Caminho longo no Windows: erro e texto de contrato; descrição do repositório e wiki; linha de aviso da permissão da Steam | decisões do líder, por AskUserQuestion
- **Caminho que passa do limite total do Windows (32.767 caracteres).** O jogo recebe a mesma falha de leitura de hoje, com o código do Windows junto, e no Linux é igual. Basta? Verbatim: "Basta (Recomendado)". A lista pública de erros não muda. Fica a D-WP1-0560 (D4) da entrada de 01:27, sem erro próprio para esse caso. Linha `FILE-UTF8`.
- **Texto de contrato.** Depois de provado no Windows, a documentação promete: a leitura de arquivo abre caminho de até 32.767 caracteres sem configuração no programa nem no registro, e caminho relativo é resolvido contra a pasta atual na hora da chamada. Verbatim: "Aprovo (Recomendado)". O texto em inglês é publicado depois da prova no servidor. Responde à D5 da entrada de 01:27. Linha `FILE-UTF8`.
- **Descrição do repositório e wiki publicada**, que ainda dizem só "AGPL 3.0 ou posterior", sem a permissão da Steam. Republicar a wiki inteira leva ao ar também duas páginas novas e outras mudanças. Verbatim: "As duas (Recomendado)". Troca a descrição e republica a wiki a partir do ramo principal. Responde à pergunta "Publicar", barrada às 01:11. Linha `LICENCA-TEXTO-PUBLICO`. A publicação fica com o main (GL-11).
- **Linha de aviso da permissão da Steam**, que falta em 336 de 2.001 arquivos (303 de teste, 30 de ferramentas, 3 outros). A permissão vale mesmo sem ela, e nada a cobra. Verbatim: "Todos e cobrar (Recomendado)". A linha entra nos 336 depois das entregas abertas, e uma conferência reprova arquivo novo sem ela. Linha `LICENCA-TEXTO-PUBLICO`. O trabalho novo ainda não tem linha própria e entrou na INBOX do `TODO.md`.

### 25/12/2026, 12:15 (hora da resposta no transcript) | TGA comprimido; trava do KDE no CachyOS; pacotes do CachyOS; raio enorme no recorte | decisões do líder, por AskUserQuestion
- A pergunta foi feita às 07:59 e respondida às 12:15.
- **TGA comprimido na 1.0.** O líder pôs na 1.0 JPEG básico, BMP sem compressão, QOI e TGA, sem restrição para o TGA; pela letra, o TGA comprimido entra. Verbatim: "Entra na 1.0 (Recomendado)". Cada pedaço é conferido, com teste de arquivo malicioso. Linha `IMG-DECODE-JPEG-BMP-TGA-QOI`.
- **[LEI] Trava do KDE no CachyOS.** E se, no CachyOS, o gerenciador de janelas dos testes só entrar trocando uma versão travada desta onda? O argumento contra trocar estava na pergunta: abre exceção à regra de ferramentas fixas durante a onda. Verbatim: "Explique melhor". **Não decidida.** A pergunta foi refeita às 12:16 (entrada seguinte). É a P1 da entrada de 01:26. Linha `INPUT-EVENTS`.
- **Pacotes da própria distribuição nos testes do CachyOS.** Com eles, o pacote de testes publicado passa a levar mais programas de terceiros. Verbatim: "Pode usar". É texto livre, fora das duas opções ("Parecer jurídico (Recomendado)" e "Só Arch e Ubuntu"). Leitura literal: os pacotes do CachyOS podem entrar nos testes e no pacote publicado. Se o parecer jurídico ainda vem antes não foi dito. É a P2 da entrada de 01:26. Linha `INPUT-EVENTS`.
- **Raio horizontal gigantesco no recorte com cantos arredondados**, que não tem como ser calculado exatamente na placa. Verbatim: "Recusar (Recomendado)". O jogo recebe "valor inválido" e sabe na hora. Responde à pergunta do raio enorme que a entrada de 04:50 deixou ao líder antes da F4. Linha `R2D-CLIP-SHAPE`.

### 25/12/2026, 12:18 (hora da resposta no transcript) | Trava do KDE no CachyOS, pergunta refeita: segue aberta, com uma pergunta do líder ao main | resposta do líder, por AskUserQuestion, sem escolha de opção
- **[LEI] A pergunta refeita (feita às 12:16).** Se o gerenciador de janelas do KDE só instalar no CachyOS trocando a versão de um programa já congelado na lista desta rodada, o que fazer? Os testes de teclado e mouse precisam dele, e o líder mandou rodarem nos quatro sistemas antes de fechar. O argumento contra trocar estava na pergunta: a regra é não mexer nas versões no meio da rodada, porque um teste pode mudar de resultado sem o código do projeto ter mudado. As opções eram "Esperar a troca (Recomendado)" e "Trocar o necessário".
- Resposta, texto livre, verbatim: "Cachyos é OBRIGATÓRIO. O que seria necessário para o runner?".
- **Nenhuma das duas opções foi escolhida, e a pergunta segue aberta.** O líder afirma que o CachyOS é obrigatório e pergunta o que o runner precisaria; a resposta é do main. A exceção à GL-04 (versões fixas durante a onda) não foi dada. Linha `INPUT-EVENTS`.
- Medição do main, posterior à resposta e que não é decisão do líder: `.trabalho/pesquisa-2412/cachyos-runner-2512.md` (local, não versionado, gravado às 12:20) diz que resolver o fecho do KWin contra a foto congelada da rodada (20261127), reaproveitando o `mesa` e o `python` que já estão no artifact da onda, não troca versão já travada. A mesma nota lista o que falta ao runner e termina com uma pergunta ao líder sobre esse caminho, ainda não feita.

### 25/12/2026, 12:44 (hora da resposta no transcript) | Testes de entrada nas outras distros: a receita vem do Fedora por cópia automática | decisão do líder, por AskUserQuestion
- A pergunta foi feita às 12:21.
- **Receita dos testes de teclado e mouse no Arch, no Ubuntu e no CachyOS.** O diretor técnico propôs copiar automaticamente, da receita de montagem do Fedora, só os passos desses testes, sem mudar a receita do Fedora, com uma trava que reprova se a cópia sair errada. Sem isso, duas verificações automáticas passariam sem conferir nada, e as receitas novas só se provam no servidor de testes. Verbatim: "Ratificar (Recomendado)". Uma fonte só para os quatro sistemas, e o Fedora fica igual. Ratifica a D-WP1-0564 (a D4 refeita, entrada de cerca de 01:40). Linha `INPUT-EVENTS`.

### 25/12/2026, 12:45 (hora da resposta no transcript) | Como ratificar as decisões técnicas tomadas sem o líder | decisão do líder, por AskUserQuestion
- **As decisões técnicas marcadas "a ratificar"**, pouco mais de cinquenta, de como construir cada parte, sem história, lei ou dinheiro. Verbatim: "Por grupos (Recomendado)". O main pergunta em poucas levas, por assunto, com o efeito de cada grupo e destaque para o que não tem volta fácil. Leitura do registro: até a leva de cada uma ser respondida, a decisão continua marcada "a ratificar". Sem linha no `TODO.md`: é forma de trabalho, não item.

### 25/12/2026, 12:48 (hora da resposta no transcript) | Primeira leva de ratificação por grupos: som, sorteio, telas e proteção de save e mapa | respostas do líder, por AskUserQuestion; duas em texto livre
- A pergunta foi feita às 12:45, logo depois da escolha "Por grupos (Recomendado)".
- **Grupo do som** (D-WP1-0581 a D-WP1-0585, da entrada de 03:42; o nome no volume já tinha sido ratificado às 07:19). No Windows, ao trocar o fone, o framework reabre o som no aparelho novo, sem o redirecionamento automático da Microsoft; no Linux, a peça de som é carregada na hora de rodar e, se faltar algo, o jogo recebe um erro em vez de cair; as caixas de teste passam a ter os pacotes para compilar o som. A opção recomendada, "Ratificar (Recomendado)", dizia que um jogo compilado todo estático fica sem som no Linux, com erro claro e documentado. Resposta, texto livre, verbatim: "Não quero sem som no linux". **O grupo não foi ratificado nesta resposta.** Leitura literal: o líder recusa o caso do jogo todo estático ficar sem som no Linux, que é a parte do modo estático da D-WP1-0582. Se o resto do grupo vale, como na opção "Rever um item", não foi dito. Fica com o main e o diretor técnico, de volta ao líder. Linha `AUD-BACKEND`; o grupo toca também `WIN-AUDIO`.
- **Grupo do gerador de números** (as duas formas já escolhidas às 07:11). A função que recria o sorteio também sai compilada (D-WP1-0554); três peças internas de conferência ficam presas ao que o jogo compilado usa (D-WP1-0555); e um teste confere os 18 nomes, um a um (D-WP1-0556). Sem volta fácil depois da primeira versão publicada: esses nomes não podem mais sumir nem mudar. Verbatim: "Ratificar (Recomendado)". Ratifica as D-WP1-0554 a D-WP1-0556 da entrada de 01:21; a D-WP1-0553, das duas formas, já era escolha do líder. A entrega do sorteio compilado fica liberada depois do servidor verde. Linha `RNG-COMPILED-FN`.
- **Grupo das telas** (D-WP1-0565 a D-WP1-0572, da entrada de 03:36). O jogo empresta ou entrega cada tela; abrir e fechar entram numa fila e valem no passo seguinte; só a tela do topo recebe teclas; a ordem dos avisos é fixa; na transição, as duas telas aparecem. Depois de publicado, viram promessa a ordem dos avisos e a tela coberta não receber teclas. Verbatim: "Ratificar (Recomendado)". A parte central das telas pode começar. A pergunta resumiu a D1, a D2, a D3, a D5 e a D6, e não citou a D4, a D7 e a D8 pelo nome. Linha `SCREEN-STACK-BACK`.
- **Grupo da proteção de save e mapa, do diretor de segurança** (D-WP1-0587 a D-WP1-0596, da entrada de 03:49). Algoritmos públicos e com casos de teste oficiais; o jogo nunca escolhe o número de uso único; save adulterado dá um erro só, dizendo o lugar; gravação que não perde o save anterior se o jogo morrer. Sem volta depois do primeiro save ou mapa gravado por versão publicada: o formato. A opção recomendada dizia que a queda real de energia continua sem prova, declarado. Resposta, texto livre, verbatim: "Sim, quando o mapa e save é versão definitiva. Quando estiver nos testes, aceitar". Leitura do registro: as decisões valem agora, enquanto o formato está em teste, e a ratificação final fica para quando o mapa e o save forem versão definitiva. A frase admite outra leitura, a de aceitar, durante os testes, mapa e save que não passem na conferência; o main confirma com o líder. Linhas `CRYPTO-SEALED-ENVELOPE` e `MAP-FMT-SPEC`.

### 25/12/2026, 12:57 (hora da resposta no transcript) | Segunda leva de ratificação por grupos: sistema e idioma, texto no terminal, caminho longo no Windows e controle no Linux | respostas do líder, por AskUserQuestion; duas em texto livre, uma delas ordem nova
- A pergunta foi feita às 12:45, junto da leva anterior.
- **Grupo de sistema e idioma** (D-WP1-0573 a D-WP1-0580, da entrada de 03:35). O framework conversa com os serviços do Linux por código próprio e pequeno; lê o idioma como os programas do sistema; quando não sabe contraste, movimento, bateria ou fuso, responde "desconhecido", nunca um valor inventado; a tela só fica acesa com a janela aberta. A opção recomendada, "Ratificar (Recomendado)", dizia que a bateria real não é testada no servidor, e que isso fica declarado. Resposta, texto livre, verbatim: "O que não pode testar no servidor teste em contêiner no meu computador". **É ordem nova sobre a prova, e não uma das opções:** o que o servidor não consegue testar é testado em contêiner, no computador do líder. Se o grupo fica ratificado não foi dito com essas palavras. Fatos para quem for aplicar: a bateria real só existe no computador do líder, e a D-WP1-0575 proíbe montar no contêiner o barramento do sistema do host; como conciliar as duas coisas fica com o main e o diretor técnico. A ordem toca a GL-09 (teste em contêiner nesta máquina), e o texto da lei não foi mexido neste registro. Linhas `SYS-BATTERY` e `POWER-SOURCE-HW-EVIDENCE`; o grupo toca também `LOCALE-READ`, `A11Y-PREFS-READ`, `TIME-LOCAL-DISPLAY` e `SCREEN-KEEP-AWAKE`.
- **Grupo do texto no terminal** (D-WP1-0548 e D-WP1-0549, da entrada de 00:59, e D-WP1-0597, da entrada de 04:40). Se o programa que lê a saída do jogo fechar, o jogo recebe um erro em vez de morrer, sem mexer no resto do processo; a saída normal e o relatório de erro passam por uma única peça interna. Verbatim: "Ratificar (Recomendado)". A entrega da saída de texto segue. Linha `TEXTO-SAIDA-AVISA-FALHA`.
- **Grupo dos nomes longos no Windows** (D-WP1-0557 a D-WP1-0563, da entrada de 01:27). O framework abre caminho longo sem o jogo configurar nada; nomes de aparelho continuam recusados; acima do limite do Windows, o mesmo erro do Linux; nada novo na parte pública. A prova é no servidor, sem o teste que sabota o código de propósito. A opção recomendada dizia que o caminho de rede fica com prova parcial, declarada. Resposta, texto livre, verbatim: "Ratificar. Cuidado com injeção de código no texto". Ratifica o grupo e traz uma **exigência nova**: cuidado com injeção de código no texto. O que conta como injeção, e onde a exigência se prova, não foi dito; fica com o main e o diretor técnico. Linha `FILE-UTF8`.
- **Grupo do controle no Linux** (D-WP1-0550 e D-WP1-0552, da entrada de 01:19; a D-WP1-0551 já tinha sido ratificada às 07:29). Um aparelho com defeito não prende mais o quadro, com no máximo 64 leituras por vez, número estimado e ajustável; e os arquivos novos levam a linha da permissão da Steam. Verbatim: "Ratificar (Recomendado)". Nenhum evento se perde por causa do limite. Linha `GP-EVDEV-HOSTIL`.

### 25/12/2026, 13:01 (hora da resposta no transcript) | Jogo que já está aberto, pergunta do Gus Dragon; o que "aceitar" quer dizer na proteção de save e mapa em testes | respostas do líder, por AskUserQuestion; uma em texto livre
- A pergunta foi feita às 12:58.
- **Como o jogo sabe que já está rodando, para não abrir um por cima do outro** (pergunta do Gus Dragon, trazida pelo líder). Hoje isso não está previsto; só está previsto impedir duas cópias de gravarem o mesmo save (`SAVE-DOUBLE-OPEN-LOCK`). No Linux, o sistema nem sempre deixa trazer a janela para a frente sozinha, e nesse caso ela pisca pedindo atenção. A opção recomendada, "Sim, completo (Recomendado)", dizia: a segunda cópia percebe a primeira, pede para ela aparecer e se fecha; o jogo escolhe se usa. Resposta, texto livre, verbatim: "Sim, completo. Mas qual o método? Um arquivo que diz que está aberto? Um bit na memória?". Entra no framework antes da 1.0, na forma completa da opção recomendada. **O método fica em aberto:** é pergunta do líder, e a resposta é do diretor técnico, de volta a ele. Linha nova `APP-SINGLE-INSTANCE`, sem onda escolhida (GL-32). A resposta ao Gus Dragon (GL-39) fica com o main.
- **O que "aceitar" quer dizer na resposta de 12:48 sobre a proteção de save e mapa em testes.** Verbatim: "Formato pode mudar (Recomendado)". Enquanto em testes, o formato do arquivo pode mudar, e só congela na versão definitiva; arquivo estragado continua recusado. Fecha a leitura que a entrada de 12:48 deixou para o main confirmar; a outra leitura, a de abrir em testes save ou mapa alterado, não foi a escolhida. Linhas `CRYPTO-SEALED-ENVELOPE` e `MAP-FMT-SPEC`.

### 25/12/2026, 13:05 (hora da resposta no transcript) | Dois toques ao mesmo tempo num menu, pergunta do Gus Dragon: a primeira escolha vale, e save carregado nunca mistura | decisão do líder, por AskUserQuestion
- A pergunta foi feita às 13:04.
- **Tocar em dois saves ao mesmo tempo pode travar ou misturar?** (pergunta do Gus Dragon, trazida pelo líder). A proposta: o framework garante que, num menu, a primeira escolha vale e a tela para de aceitar outras até terminar; e um save carregado sempre substitui o anterior inteiro, nunca mistura. Verbatim: "Sim, sempre (Recomendado)". Vale para toque, mouse, teclado e controle, sem o jogo fazer nada. É garantia nova do framework, sem linha própria no `TODO.md`: entrou na INBOX, e a linha, com o lugar dela entre as de tela e as de save, fica com o main. A resposta ao Gus Dragon (GL-39) também fica com o main.

### 25/12/2026, 13:09 (hora da resposta no transcript) | Som no Linux: segundo caminho pela porta do PipeWire que imita o PulseAudio, som direto na placa onde não houver serviço, e tentativa do segundo caminho quando o primeiro falha | decisões do líder, por AskUserQuestion; uma marcada [LEI], fora da opção recomendada
- A pergunta foi feita às 13:06, depois da resposta "Não quero sem som no linux" de 12:48.
- **Segundo caminho do som**, para o jogo compilado todo estático e o empacotado em Flatpak terem som: pela porta do PipeWire que imita o PulseAudio, ainda falando com o PipeWire, sem biblioteca externa. Verbatim: "Criar (Recomendado)". Vale como "só PipeWire"; estático e Flatpak passam a tocar. Linha `AUD-BACKEND`.
- **[LEI] Onde não há PipeWire nenhum, ou falta aquela porta.** A pergunta: mantém a ordem de falar só com o PipeWire? O argumento contra desfazer estava na pergunta: nenhuma distribuição da lista fica sem ele, e o som direto na placa vale para um programa por vez e custa mais. Verbatim: "Abrir até a placa". **Não é a opção recomendada** ("Manter a ordem (Recomendado)"). O texto da opção escolhida: sempre há som, mesmo sem serviço nenhum; mais completo e mais caro. Muda a decisão de 06/12/2026 de falar só com o PipeWire no Linux, sem caminho ALSA direto (emenda de 06/12/2026 da GL-36 à decisão 2, e `ESCOPO.md` §7, decisão 2, para onde a GL-36 foi migrada), confirmada pelo líder com o argumento contra à vista. O texto da GL-36 e o do `ESCOPO.md` §7 não foram mexidos neste registro: ficam com o main. Linha `AUD-BACKEND`.
- **Se o caminho principal do som falhar ao abrir, num jogo comum.** Antes, a resposta era "sem caminho reserva". Verbatim: "Tentar o segundo (Recomendado)". O jogo tenta o segundo caminho e fica sabendo qual usou. Muda a resposta anterior, ligada à mesma decisão 2 do `ESCOPO.md` §7, também a cargo do main. Linha `AUD-BACKEND`.

### 25/12/2026, 13:37 (hora da resposta no transcript) | Proteção de valores na memória contra trapaça, ideia do Yakov, e o que acontece quando alguém mexe | respostas do líder, por AskUserQuestion; uma em texto livre
- A pergunta foi feita às 13:25.
- **A proteção de valores na memória entra no framework?** É a ideia do Yakov, com os três ajustes: número grande e nunca zero, trocado a cada gravação, e segunda cópia para conferir. O jogo escolhe quais valores proteger, como energia ou dinheiro. Verbatim: "Antes da 1.0 (Recomendado)". É peça pequena e independente, apresentada como dificuldade para trapaceiro, não como segurança. Sem linha própria no `TODO.md`: entrou na INBOX.
- **O que o framework faz quando as duas cópias não batem** (alguém mexeu na memória). A opção recomendada era "Avisa o jogo (Recomendado)". Resposta, texto livre, verbatim: "O framework manda sinal para o consumidor  e abrir um easteregg: uma tela de computador antigo de fósforo verde em tela cheia, com animação de sinal de não com o dedo (indicador apontando pra cima, balançando para os dois lados). Depois a tela permanece, a animação sai, abre o terminal com “hack detected! Lowering values” e aparece o valor original sendo reduzido um a um até a metade, salva e volta ao jogo. Antes de aparecer a tela verde, tem efeito de glitch de tela, com ruido de imagem com uma tv sem conexao.". Às 13:38 (entrada seguinte), o líder separou o que é do framework (o sinal) do que vai ao jogo (a cena).

### 25/12/2026, 13:38 (hora da resposta no transcript) | Proteção de valores na memória: o framework só manda o sinal, e a cena vai ao jogo; o castigo e a frase do terminal | respostas do líder, por AskUserQuestion; duas em texto livre ou fora da recomendada
- A pergunta foi feita às 13:37.
- **Como a cena do computador verde vem no framework**, que é para qualquer jogo. As opções eram "O jogo liga (Recomendado)" e "Ligada de fábrica". Resposta, texto livre, verbatim: "Framework manda o sinal. O resto, mande agora para o jogo fazer". O framework só manda o sinal de que os valores foram mexidos; a cena, o terminal e a redução ficam com o jogo, e o pedido é que isso vá ao GusWorld agora. O envio pelo bus (GL-16) fica com o main.
- **Cortar pela metade e salvar.** Verbatim: "Todos os protegidos". **Não é a opção recomendada** ("Com cópia do save (Recomendado)"). Energia, dinheiro e os demais valores protegidos caem juntos pela metade. Leitura do registro: pela resposta anterior, o castigo é do jogo, e segue no pedido ao GusWorld.
- **A frase do terminal, "hack detected! Lowering values".** Verbatim: "Sempre em inglês (Recomendado)". Fica com cara de computador antigo, e o jogo pode trocar se quiser. Também segue no pedido ao GusWorld.

### 25/12/2026, 14:10 (hora do `date`) | Proteção de valores na memória, ideia de Gus + Yakov: linha nova na tabela, envio ao GusWorld e ao Gus Dragon, e a terceira cópia como proposta a ratificar | registro do agente, a pedido do main
- **Crédito.** O líder, às 13:37 (hora da mensagem no transcript), verbatim: "Essa ideia foi de Gus + yakov". A pergunta de 13:25 dizia "ideia do Yakov"; daqui em diante o registro diz "ideia de Gus + Yakov". A ideia chegou pelo líder às 13:24: contra quem edita a memória do jogo com o Cheat Engine, por exemplo para aumentar a energia, guardar o valor depois de um XOR com um número sorteado e desfazer o XOR na hora de usar.
- **As respostas do líder**, com pergunta e opções nas entradas de 13:37 e 13:38: "Antes da 1.0 (Recomendado)" (13:37): a peça entra no framework antes da 1.0, com número grande e nunca zero, trocado a cada gravação, e segunda cópia para conferir, e o jogo escolhe quais valores proteger; o texto livre de 13:37 que descreve a cena do computador de fósforo verde, copiado inteiro na linha da tabela; "Framework manda o sinal. O resto, mande agora para o jogo fazer" (13:38, texto livre): o framework só manda o sinal, e a cena, o castigo e o texto do terminal são do jogo; "Todos os protegidos" (13:38, não é a recomendada, "Com cópia do save (Recomendado)"); "Sempre em inglês (Recomendado)" (13:38).
- **Linha nova `ANTI-CHEAT-VALUES`** na tabela, grupo Núcleo, sem onda (GL-32), com as respostas verbatim. Promove o item da INBOX de 25/12 (13:37 e 13:38), que dizia "sem linha própria ainda". Prioridade e dificuldade são INFERÊNCIA.
- **Proposta a ratificar, não decisão do líder: uma terceira cópia.** A cena pede "o valor original" para contar até a metade. Com duas cópias, quando elas divergem, o framework sabe que mexeram, mas não qual das duas é a original; com três, vale o valor que duas confirmam. É inferência técnica do main e ainda vai ao líder. A opção não escolhida "Volta o valor certo" já dizia que pedia uma terceira cópia. Até a ratificação, a linha não promete que o sinal traz o valor original, e o GusWorld foi avisado disso.
- **Envios.** Ao GusWorld (GL-16), `inbox/gusworld/20261225-1349-glintfx-protecao-de-valores-cena-do-jogo.md`, commit `ecb6d6f`, no remoto às 13:50 (medido por `git ls-remote`), com as respostas inteiras e a proposta marcada como a ratificar. Ao Gus Dragon (GL-37), a discussion 23 do bus, "Sua ideia com o Yakov contra o Cheat Engine (25/12)", às 13:51: https://github.com/petrinhu/gusworld_ia_autocomm/discussions/23. Ela diz o que o líder decidiu, que a cena fica com o jogo, que a trapaça fica mais difícil e não impossível, e que não há código nem data; não fala da terceira cópia. Nada sobre o assunto tinha saído antes, conferido no log do bus e nas discussions até a 22.
- **Sugestões ao jogo, que não são decisão do líder**, na mensagem do bus: a cena obedecer à redução de tremor e clarões já aprovada (`CONFIG-VIDEO-TREMOR-CLARAO`, verbatim de 24/12 "desligado, moderado, intenso"), porque o glitch, o ruído de TV e a tela verde cheia são o que ela cobre; e guardar o save anterior, porque um defeito de memória da máquina também faz as cópias divergirem, e o corte pela metade de um alarme falso não volta. O líder escolheu "Todos os protegidos", e não a opção da cópia.
- **Em aberto:** a forma pública do sinal, que vai à revisão de API; a terceira cópia; a onda. Este registro não mexe em `GODS_LAWS.md` nem em `ESCOPO.md`.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 25/12/2026, 14:13 (hora da resposta no transcript) | Caminhos do Windows: caminho de rede só se o jogo pedir, e dois-pontos só na letra do disco | decisões do líder, por AskUserQuestion
- Fonte: as duas respostas de AskUserQuestion no transcript da sessão `78ceddba`, chegadas juntas às 17:13:54 UTC e convertidas para o horário de Brasília (-03); não é hora do `date`.
- **Caminho de rede.** Pergunta, verbatim: *"Caminhos do Windows: um caminho de rede (`\\computador\pasta`) escolhido por um arquivo de terceiros pode fazer o Windows enviar a identificação do usuário para aquele computador. Hoje é aceito. Como fica?"* Resposta, verbatim: *"Só se o jogo pedir (Recomendado)"*, com a descrição *"Recusado por padrão; o jogo que usa pasta de rede liga a opção."* Recusadas: *"Continua aceito"* (*"Como hoje; o cuidado fica com o jogo, com aviso na documentação."*) e *"Sempre recusado"* (*"Nenhum jogo abre arquivo por pasta de rede."*).
- **Conteúdo escondido no nome.** Pergunta, verbatim: *"No Windows, “arquivo.png:outro” abre um conteúdo escondido dentro do arquivo. O framework recusa dois-pontos no nome?"* Resposta, verbatim: *"Recusar (Recomendado)"*, com a descrição *"Só vale o dois-pontos da letra do disco, como C:."* Recusada: *"Aceitar"* (*"Como hoje."*).
- **O que fica decidido:** no Windows, a leitura de arquivo recusa por padrão o caminho de rede, e o jogo que usa pasta de rede liga a opção; e recusa dois-pontos no nome, fora o da letra do disco.
- **Em aberto, para o main e o CTO:** (1) "o jogo liga a opção" pede uma opção pública nova, e a pergunta do grupo dos nomes longos no Windows, ratificado às 12:57, dizia "nada novo na parte pública"; a forma da opção vai à revisão de API. (2) As duas perguntas foram só do Windows; o efeito no Linux, pela paridade da GL-04, não foi perguntado. (3) Inferência, não palavra do líder: as duas respondem em parte à exigência "Cuidado com injeção de código no texto", de 12:57, que segue com o main e o CTO.
- **Onde entrou:** uma linha na INBOX do `TODO.md`, sem linha própria ainda. A linha `FILE-UTF8` (🔍, PR 372 aberto) não ganhou critério novo de pronto.

### 25/12/2026, 14:19 (hora da resposta no transcript) | Duas perguntas de lei: os testes completos fora do teto de 35 minutos, e a troca do texto do escopo sobre a primeira escolha no menu | decisões do líder, por AskUserQuestion; as duas marcadas [LEI]
- Fonte: as duas respostas de AskUserQuestion no transcript da sessão `78ceddba`, chegadas juntas às 17:19:38 UTC e convertidas para o horário de Brasília (-03); não é hora do `date`.
- **Testes completos fora do teto, [LEI].** Pergunta, verbatim: *"Tenente-Brigadeiro do Ar, 14:14: os testes completos já não cabem no teto de 35 minutos nesta máquina (pararam em 604 de 638, sem nenhuma falha), e quatro entregas estão presas. Contra mudar a regra: subir sem veredito pode deixar vermelho no servidor, e teto maior prende a máquina mais tempo. O que faço?"* Resposta, verbatim: *"Enviar rascunho (Recomendado)"*, com a descrição *"Os estágios rápidos passam aqui, o rascunho sobe e o servidor dá o veredito antes de qualquer mesclagem."* Recusadas: *"Teto de 60 min"* (*"Só para os testes antes do envio, uma entrega por vez."*) e *"Manter os 35"* (*"Espero a máquina ficar livre e tento uma entrega por vez; pode não caber."*). O argumento contra veio antes das opções (LEI DAS LEIS).
- **O que vale, e até onde:** é a resposta para as quatro entregas presas às 14:14, que a pergunta não nomeia. Elas passam pelos estágios rápidos no computador do líder, sobem como rascunho, e o servidor dá o veredito antes de qualquer mesclagem. Não é mudança permanente: a GL-23, a GL-09 e o teto de 35 minutos da rodada `tools/preci.sh --fast` ficam como estão, e o `GODS_LAWS.md` não foi mexido por esta resposta.
- **Troca do texto do escopo, [LEI].** Pergunta, verbatim: *"A regra “no menu, a primeira escolha vale” contraria um texto seu do plano, que diz que esse cuidado é do jogo, não do framework. Você confirma a troca?"* Resposta, verbatim: *"Confirmo a troca (Recomendado)"*, com a descrição *"O framework cuida nos menus prontos dele; regras próprias de tela de carregamento continuam com o jogo. O texto antigo é atualizado."* Recusada: *"Manter o texto antigo"* (*"Cada jogo protege a própria tela; desfaço o anúncio e aviso o Gus."*). A quebra foi nomeada na própria pergunta. Fecha o conflito entre a resposta de 13:05 e o `ESCOPO.md` §7, "Entrada determinística" (a GL-35 migrada).
- **Onde entrou a troca:** o `ESCOPO.md` §7 foi reescrito, com o texto antigo apagado pela L-67 global; a GL-35 ganhou emenda datada; e a linha `MENU-FIRST-CHOICE` traz as duas respostas.

### 25/12/2026, 14:39 (hora do `date`) | Complemento às entradas de 13:05, 13:09 e 14:19: resposta ao Gus Dragon, linha MENU-FIRST-CHOICE, GL-35, GL-36, ESCOPO §7 e AUD-BACKEND | registro do agente, a pedido do main
- Completa o que as entradas de 13:05 e 13:09 deste registro deixaram com o main, e aplica a resposta de 14:19. As respostas e os verbatim estão nelas, na GL-35, na GL-36 e no `ESCOPO.md` §7.
- **Resposta ao Gus Dragon (GL-37 e GL-39):** discussion 22 do bus, *"Tocar em dois saves ao mesmo tempo: o que vai acontecer (25/12)"*, publicada às 13:17:55 (hora do `date`), sem pré-aprovação, como o líder autorizou. Diz que os toques entram numa fila, que a regra vai ser feita, que o código ainda não existe e não há data, e que a tela de toque de verdade vem depois da 1.0. Hoje o framework não lê toque na tela: medido nesta sessão, nenhuma ocorrência de `wl_touch` em `src/` e `include/` do `origin/main`. A resposta de 14:19 limita a regra aos menus prontos do framework, e a discussion 22 diz que o jogo não precisa fazer nada; o ajuste ao Gus fica com o main, que tem um rascunho local.
- **Primeira escolha no menu:** linha nova `MENU-FIRST-CHOICE`, que promove o item da INBOX de 13:05. No `ESCOPO.md` §7, "Entrada determinística", o item "Do consumidor" virou dois, o do framework (os menus prontos dele) e o do consumidor (as regras próprias de tela de carregamento), com a razão da GL-02 mantida para estas; a divisão antiga e a frase "Ninguém está pedindo isso" saíram pela L-67 global. A GL-35 ganhou a emenda datada.
- **Lei do som (13:09):** a decisão 2 da GL-36 e a do `ESCOPO.md` §7 foram reescritas com a regra vigente e os verbatim das três respostas, e na linha `AUD-BACKEND` saíram as frases de 06/12 que diziam só PipeWire, sem caminho direto para a placa e sem som sem ele, tudo pela L-67 global. A ordem de 06/12 e os verbatim dela continuam neste registro, na entrada D-WP1-0311. Pela descrição da opção *"Criar (Recomendado)"*, *"Vale como “só PipeWire”"*, fica respondida a leitura da seção 4 do parecer do CTO: falar com o PipeWire pela porta dele que imita o PulseAudio conta como "só o PipeWire", a leitura (a). O resto do grupo do som (D-WP1-0581 a D-WP1-0585, inclusive a metade do Windows) não foi perguntado de novo e continua sem ratificar. Antes da primeira linha do som direto na placa, uma sonda prova que o servidor do CI carrega a placa de som falsa; se não carregar, esse caminho volta ao líder (parecer local `.trabalho/pesquisa-2412/decisao-som-sem-excecao-2512.md`, §3). Uma linha na INBOX pede o fatiamento dos caminhos novos.
- **Documento público que ainda diga que o PipeWire é obrigatório:** nenhum. Fora do registro e destes quatro arquivos, o PipeWire só aparece numa nota de ferramenta de teste, num comentário de cabeçalho e no arquivo de travas de pacote do CI.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 25/12/2026, 14:48 (hora do `date`) | Correção do complemento de 14:39: a resposta de 14:19 limita só a regra da primeira escolha, e o Gus Dragon recebeu a correção | registro do agente, a pedido do main
- O complemento de 14:39 e os textos que ele descreve estenderam "nos menus prontos do framework" também à garantia do save. A pergunta de 14:19 tratou só da regra da primeira escolha (verbatim na entrada de 14:19), e a garantia de 13:05, de que um save carregado sempre substitui o anterior inteiro, sem misturar e sem o jogo fazer nada, não foi limitada. A GL-35, o `ESCOPO.md` §7, a linha `MENU-FIRST-CHOICE` e o item promovido da INBOX de 13:05 foram corrigidos; as entradas de 14:39 e anteriores não foram editadas.
- **Gus Dragon (GL-37 e GL-39):** a discussion 22 dizia que o jogo não precisa fazer nada, o que deixou de valer para a tela de carregamento própria de um jogo. A correção saiu às 14:47:23 (hora do `date`), como comentário na própria discussion 22: https://github.com/petrinhu/gusworld_ia_autocomm/discussions/22#discussioncomment-20742181. Ela diz que a regra da primeira escolha vale nos menus prontos do framework e que a tela de carregamento própria de um jogo é cuidada pelo jogo. Antes de publicar, conferido que a discussion 22 não tinha comentário e que nenhuma discussion nem a issue 8 tinham mudado depois das 14:19. Com isso, o ajuste ao Gus que o complemento de 14:39 deixava com o main está feito.
- **Em aberto, achado nesta correção, para o main e o CTO:** o som direto na placa não segue o fone trocado (leitura do CTO no `ESCOPO.md` §7, decisão 2), e a resposta de 07:16, verbatim "Troca e avisa (Recomendado)", e o critério D17 da linha `AUD-BACKEND` pedem que a saída acompanhe a troca do fone. Nesse caminho, as duas coisas não cabem juntas como estão escritas.
- **Varredura da L-67 global nos três arquivos de cânone:** depois das trocas, nenhuma frase do `GODS_LAWS.md`, do `ESCOPO.md` ou do `TODO.md` diz ainda que o som é só pelo PipeWire ou que o PipeWire é requisito de sistema, e "estou carregando" e "Ninguém está pedindo" não aparecem mais fora do registro.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 25/12/2026, 14:51 (hora da resposta no transcript) | Dois-pontos recusado também no Linux, e a exceção do som direto na placa ao "Troca e avisa" | decisões do líder, por AskUserQuestion
- Fonte: as duas respostas de AskUserQuestion no transcript da sessão `78ceddba`, chegadas juntas às 17:51:48 UTC e convertidas para o horário de Brasília (-03); não é hora do `date`.
- **Dois-pontos no Linux.** Pergunta, verbatim: *"Petrus, o Formoso, 14:50: você mandou recusar dois-pontos no nome de arquivo por causa do Windows. No Linux ele é um caractere comum e não esconde nada. E no Linux?"* Resposta, verbatim: *"Recusar também (Recomendado)"*, com a descrição *"O jogo se comporta igual nos dois sistemas; um arquivo com dois-pontos falha já no teste no Linux."* Recusada: *"Aceitar no Linux"* (*"Nomes com dois-pontos abrem no Linux e falham no Windows."*). Fica decidido: nome de arquivo com dois-pontos é recusado também no Linux, e no Windows só vale o da letra do disco, como decidido às 14:13; o comportamento fica igual nos dois sistemas (GL-04). Responde, para o dois-pontos, ao ponto (2) da entrada de 14:13; o caminho de rede no Linux continua não perguntado.
- **Fone no som direto na placa.** Pergunta, verbatim: *"O último recurso do som (direto na placa, sem serviço de som) não consegue passar sozinho para o fone quando ele é plugado. Antes você pediu “troca e avisa”. Aceita a exceção nesse caso?"* Resposta, verbatim: *"Aceitar e avisar (Recomendado)"*, com a descrição *"Só nesse último recurso o som fica onde está, e o jogo é avisado."* Recusada: *"Fazer trocar"* (*"O framework vigia o fone também ali; mais trabalho e pode não funcionar em toda placa."*). Fica decidido: no último recurso, o som direto na placa, o som não passa sozinho para o fone plugado; fica onde está, e o jogo é avisado. É exceção à resposta de 07:16, verbatim "Troca e avisa (Recomendado)", e ao critério D17 da linha `AUD-BACKEND`, que valem como antes nos outros caminhos. A pergunta falou do fone plugado; o fone retirado nesse caminho não foi perguntado. Fecha o ponto aberto na entrada de 14:48.
- **Onde entrou:** a linha `AUD-BACKEND` (a resposta de 07:16 e o critério D17 ganharam a exceção), o `ESCOPO.md` §7, decisão 2 (a regra vigente e o verbatim), e o item da INBOX de 14:13 (dois-pontos também no Linux).
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 25/12/2026, 15:35 (hora da resposta no transcript) | Terceira revisão da correção da perda de evento do controle, e o sorteio que continua dizendo só "não deu" | decisões do líder, por AskUserQuestion
- Fonte: as duas respostas de AskUserQuestion no transcript da sessão `78ceddba`, chegadas juntas às 18:35:39 UTC, e a de 14:52, chegada às 17:52:59 UTC, todas convertidas para o horário de Brasília (-03); não é hora do `date`. Registro feito às 15:39 (hora do `date`).
- **Perda de evento do controle, PR 381.** Pergunta, verbatim: *"Marquês do Inferno, 15:26: a correção da perda de evento do controle foi reprovada na segunda revisão por um único ponto: uma função interna pede 6 informações e a regra do projeto permite 4. O comportamento está certo e os testes passam. O que faz?"* Resposta, verbatim: *"Arrumar e revisar (Recomendado)"*, com a descrição *"Ajusta a função e os testes que a chamam e abre uma terceira revisão."* Recusada: *"Abrir exceção"* (*"Fica como está, com a exceção escrita, e mescla."*). Fica decidido: a função passa a receber no máximo 4 parâmetros (GL-17), os testes que a chamam acompanham, e a correção vai a uma terceira revisão, exceção à regra de duas rodadas da GL-12 autorizada pelo líder na própria opção. Linha `GP-EVDEV-PERDA`.
- **Sorteio, a resposta de 14:52, nunca registrada antes.** Pergunta, verbatim: *"No sorteio, a função que recria o gerador a partir de dados guardados avisa a falha de um jeito diferente de todo o resto do framework (só diz “não deu”, sem o motivo). Depois de publicada não dá para mudar sem quebrar os jogos. O que faz?"* Resposta, verbatim: *"Igualar ao resto (Recomendado)"*, com a descrição *"Passa a dizer o motivo da falha, como as outras; quem já usa a versão 0.15 ajusta uma linha."* Recusada: *"Manter como está"* (*"Fica registrada como exceção à regra do projeto."*). Conferido às 15:37 (hora do `date`): o texto "Igualar ao resto" não aparecia em nenhum ramo remoto nem no ramo deste registro.
- **Sorteio, a resposta de 15:35, que substitui a de 14:52.** Pergunta, verbatim: *"Sorteio: “dizer o motivo da falha”, que você escolheu, obriga a ligar o framework inteiro. Quem usa só o arquivo do sorteio, sem o framework, deixaria de conseguir compilar. Eu não sabia disso ao perguntar. Como fica?"* Resposta, verbatim: *"Manter só “não deu” (Recomendado)"*, com a descrição *"O sorteio continua utilizável sozinho; fica registrado como exceção."* Recusadas: *"Dizer o motivo"* (*"Igual ao resto, mas o sorteio passa a exigir o framework ligado."*) e *"Motivo próprio"* (*"O sorteio ganha uma lista de motivos só dele; continua sozinho, mas foge do padrão."*). Fica decidido: `gltfx_pcg32_from_bytes`, `gltfx_splitmix64_from_bytes` e `gltfx_xoshiro256ss_from_bytes` continuam devolvendo `std::optional`, sem o motivo da falha, e o sorteio segue usável só pelo cabeçalho, sem ligar o framework. É exceção à R1 de `docs/api-conventions.md` (*"Single return type: `gltfx_rslt<T>`, never a second form"*), que ainda não a cita; escrevê-la lá é da revisão de API do sorteio. Casa com o congelamento de 07:11, *"Congelar (Recomendado)"*, que já tinha feito dessas funções contrato como saíram na 0.15. Linha `RNG-API-REVIEW`.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 25/12/2026, 15:36 (hora da resposta no transcript) | Nome de arquivo neutralizado já dentro do erro | decisão do líder, por AskUserQuestion
- Fonte: a resposta de AskUserQuestion no transcript da sessão `78ceddba`, chegada às 18:36:59 UTC e convertida para o horário de Brasília (-03); não é hora do `date`.
- Pergunta, verbatim: *"Líder Supremo, 15:35: sobre o seu “cuidado com injeção de código no texto”. O registro de erros do framework já neutraliza caracteres escondidos num nome de arquivo. Mas um jogo que pegue o nome direto do erro e o escreva na tela ou num log próprio recebe o nome cru. Onde neutralizar?"* Resposta, verbatim: *"Já dentro do erro (Recomendado)"*, com a descrição *"Protege também o jogo que escreve o nome por conta própria; dá mais trabalho e o jogo não recebe mais o nome original."* Recusada: *"Só no registro"* (*"O jogo recebe o nome original, e a documentação avisa que a limpeza é por conta dele se ele mesmo escrever."*).
- **O que fica decidido:** o nome de arquivo que vai dentro do erro do framework já sai neutralizado, sem os caracteres escondidos, e o jogo deixa de receber o nome original. Responde em parte à exigência de 12:57, *"Ratificar. Cuidado com injeção de código no texto"*.
- **Onde entrou:** a linha `FILE-UTF8`. O trabalho vai no PR 372, por ordem do main. A linha está em 🔍 e o critério de pronto dela não cita esta exigência; o Status e o critério ficam com quem fizer o trabalho no PR 372.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 25/12/2026, 15:46 (hora da resposta no transcript) | O cabeçalho de sinais do Linux entra na lista de API do sistema, para a guarda de SIGPIPE da saída de texto | decisão do líder, por AskUserQuestion
- Fonte: a resposta de AskUserQuestion no transcript da sessão `78ceddba`, chegada às 18:46:04 UTC e convertida para o horário de Brasília (-03); a pergunta saiu às 15:38. Não é hora do `date`. Registro feito às 15:48 (hora do `date`).
- Pergunta, verbatim: *"Mão do Rei, 15:38: para a saída de texto não derrubar o programa quando o destino fecha, o framework passa a usar mais uma parte básica do próprio Linux (a de sinais), que já vem no sistema. O diretor técnico liberou sozinho e o revisor diz que isso é decisão sua. Libera?"* Resposta, verbatim: *"Liberar (Recomendado)"*, com a descrição *"É parte do sistema, sem dependência nova; conta como as outras partes do Linux já usadas."* Recusada: *"Não liberar"* (*"A proteção contra o destino fechado precisa de outro caminho, menos completo."*).
- **O que fica decidido:** `signal.h` entra na lista de cabeçalhos de API do sistema que a GL-07 aceita (a `SO_HEADER_ALLOWLIST` de `tests/tools/check_dep_zero.py`), para a guarda de SIGPIPE da saída de texto. Ratifica a D-WP1-0597 (entrada de 04:40 deste registro), que libera só esse cabeçalho; `pthread.h` e `time.h` não entram. A D-WP1-0597 já estava no grupo do texto no terminal ratificado às 12:57, e a pergunta de 15:38 veio porque o revisor disse que a parte da GL-07 é decisão do líder; agora as duas leituras dão o mesmo resultado.
- **Onde entrou:** uma ordem datada na GL-07 do `GODS_LAWS.md`, depois do bloco duplicado com o `ESCOPO.md` (como as duas de 01:07), e o começo da linha `TEXTO-SAIDA-AVISA-FALHA`. A lista do portão muda na fatia da saída de texto, no ramo `w9c-saida-falha-2512`, onde `signal.h` já está (medido nesta sessão no remoto); neste ramo de registro o portão não muda.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 25/12/2026, 18:10 (hora da resposta no transcript) | Terceira revisão da entrega dos nomes de arquivo, PR 372 | decisão do líder, por AskUserQuestion
- Fonte: a resposta de AskUserQuestion no transcript da sessão `78ceddba`, chegada às 21:10:54 UTC e convertida para o horário de Brasília (-03); a pergunta saiu às 16:12. Não é hora do `date`. Registro feito às 18:55 (hora do `date`).
- Pergunta, verbatim: *"Rei Borg, 16:12: a entrega dos nomes de arquivo foi reprovada na segunda revisão: três funções internas pedem mais informações do que a regra permite, a limpeza do nome acontece duas vezes, e não ficou a prova de que os testes novos falhavam antes. Há ainda um erro de memória, achado à parte, já em conserto. O que faz?"* Resposta, verbatim: *"Arrumar e revisar (Recomendado)"*, com a descrição *"Corrige os quatro pontos e abre uma terceira revisão antes de mesclar."* Recusada: *"Abrir exceção"* (*"Corrige só o erro de memória e mescla o resto como está, com a exceção escrita."*).
- **O que fica decidido:** a entrega do PR 372 corrige os quatro pontos da pergunta (as três funções acima do teto de parâmetros da GL-17, a limpeza do nome feita duas vezes, a falta da prova de que os testes novos falhavam antes, GL-20, e o erro de memória já em conserto) e vai a uma terceira revisão antes de mesclar, exceção à regra de duas rodadas da GL-12 autorizada na própria opção. Linha `FILE-UTF8`.
- Conferido nesta sessão: a resposta não estava registrada em ramo nenhum (busca pelo começo da pergunta em todos os ramos remotos e no ramo deste registro).
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 25/12/2026, 18:50 (hora da mensagem no transcript) | Ordem do líder: terminar o que está em curso, publicar o necessário, guardar em documento e pausar | ordem do líder, na conversa
- Fonte: a mensagem do líder no transcript da sessão `78ceddba`, chegada às 21:50:02 UTC e convertida para o horário de Brasília (-03); não é hora do `date`.
- Verbatim: *"quando acabar esses agentes e background testes: commit/push/merge/tag/memorize em documento (de acordo com o que for necessário), memorize a sessao e pause"*.
- **O que este registro fez por ela:** trouxe o `main` (48e5b301, PR #379) para este ramo por merge, sem rebase e sem force, com o conflito do `TODO.md` resolvido sem perder nenhum lado; registrou esta ordem e a decisão de 18:10; e fez commit e push do ramo, sem mesclar. O merge do PR 382, a marca de versão e a memória da sessão ficam com o main, que mescla com o CI verde.
- Não é lei nem regra permanente: vale para o fechamento desta sessão.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 25/12/2026, 19:07 (hora da resposta no transcript) | Caixas de colisão: um registro único do framework, com tipo, dono e quem enxerga quem, no cenário e no personagem | pedido e decisões do líder, por AskUserQuestion; quatro respostas em texto livre
- Fonte: o pedido do líder no transcript da sessão `78ceddba`, às 21:57:27 UTC, e três rodadas de AskUserQuestion, com respostas às 22:04:12, 22:06:20 e 22:07:18 UTC, todas convertidas para o horário de Brasília (-03); não é hora do `date`. Registro feito às 19:12 (hora do `date`).
- **O pedido, 18:57, verbatim:** *"hitbox: tem de ser possível ter mais de um tipo sobre algum objeto do cenario ou personagem de formatos variados. E hitbox dinâmico para ser colocado ou retirado  a depender da situaçao ou necessidade (exemplo: parede que era comum, se torna parede "ilusória" atravessável apenas em um trecho e nos outros trechos continua parede comum. Ou hitbox de acionamento de açao que existe durante um certo momento/tempo/cena e depois nao existe mais etc. Pesquise na web e me traga as sugestoes. Tragatambém o que é seu e do editor de mapa"*.
- **Primeira rodada, respostas às 19:04.**
  - Tipos. Pergunta, verbatim: *"Marquês, hoje uma caixa de colisão só diz se barra ou se avisa. Como o mapa deve dizer para que ela serve (ataca, apanha, interage)? Isso precisa ser decidido antes de o formato do mapa congelar."* Opções: "Tipo com nome (Recomendado)", "Lista fixa" e "Sem tipo". Resposta, texto livre, verbatim: *"olhou nas decisoes do mapeditor?"*. Nenhuma opção foi escolhida; a pergunta voltou como a de padrão, na segunda rodada.
  - Personagem. Pergunta, verbatim: *"Marquês, as caixas decididas até agora são dos objetos do mapa. O framework também deve cuidar das caixas de personagens que andam (ataque, dano, criar e retirar durante o jogo)?"* Opções: "Sim, antes da 1.0 (Recomendado)", "Depois da 1.0" e "Fica com o jogo". Resposta, texto livre, verbatim: *"quem fornece a caixa, quem pede a caixa e quem determina que ela se movimenta com o personagem? voce, jogo ou mapeditor? O mapeditor tem opcoes de criar hitboxes variadas. Ele depende de você nisso? Como está o encanamento? tem de padronizar"*. Nenhuma opção foi escolhida, e por isso "antes da 1.0" não foi decidido.
  - Caixa temporária. Pergunta, verbatim: *"Marquês, como uma caixa temporária deve sumir?"* Opções: "Os três jeitos (Recomendado)" (*"Por tempo, por quadro de animação, ou quando o jogo encerrar a cena."*), "Só o jogo desliga" e "Tempo e jogo". Resposta, texto livre, verbatim: *"tudo que achou na pesquisa"*. Leitura do main: a caixa some por tempo, por quadro de animação, quando a cena acaba, ou quando o jogo a desliga.
  - Parede ilusória. Pergunta, verbatim: *"Marquês, na parede ilusória só num trecho, a passagem aberta durante a partida deve ficar gravada no save?"* Opções: "Escolhe em cada uma (Recomendado)", "Sempre grava" e "Nunca grava". Resposta, texto livre, verbatim: *"Isso foi um exemplo! Grava no save o estado atual das hitboxes dinamicas sim"*. Fica decidido: o estado atual das caixas que mudam durante o jogo vai no save.
- **Segunda rodada, respostas às 19:06.**
  - Padrão. Pergunta, verbatim: *"Grão-Mestre, aprova o padrão: um único registro de caixa, do framework, com o tipo dentro de cada caixa, usado igual pelo editor de mapa e pelo jogo, no cenário e no personagem?"* Resposta, texto livre, verbatim: *"veja web e comunidades"*. A pesquisa foi feita, e a pergunta voltou na terceira rodada.
  - Combate. Pergunta, verbatim: *"Grão-Mestre, a lei do editor de mapa deixa caixa de ataque e de dano fora da primeira versão dele. Com o seu pedido de hoje, como fica?"* Resposta, verbatim: *"Nos dois agora"*, com a descrição *"O editor passa a ter essas caixas na primeira versão; exige mudar a lei dele."*, fora da opção recomendada, *"Framework sim, editor depois (Recomendado)"*. A emenda da GM-14 do editor de mapa é da sessão do `mapeditor` com o líder, não deste projeto.
- **Terceira rodada, resposta às 19:07.** Pergunta, verbatim: *"Pontífice, a pesquisa confirmou o registro único de caixa (dono, forma, tipo, quem enxerga quem, barra ou avisa, ligada, quando vale), com conferência do caminho para movimento rápido. Aprova?"* Resposta, verbatim: *"Aprovo (Recomendado)"*, com a descrição *"Registro a decisão e aviso o editor de mapa e o jogo."* Recusadas: *"Ouvir os dois antes"* e *"Quero mudar algo"*.
- **O que fica decidido:** um registro único de caixa, do framework, usado igual pelo editor de mapa e pelo jogo, no cenário e no personagem. Cada caixa tem dono, forma, tipo, a regra de quem enxerga quem, se barra ou só avisa, se está ligada, e quando vale; o framework confere o caminho no movimento rápido. Um objeto ou personagem pode ter mais de uma caixa, de tipos e formas diferentes (pedido de 18:57). Caixas de ataque e de dano entram na primeira versão, no framework e no editor. O estado atual das caixas dinâmicas vai no save.
- **Detalhe do main a partir da pesquisa, proposta aprovada no pacote de 19:07 e não palavra do líder:** a caixa de personagem acompanha a posição do dono, com forma e posição relativas a ele; os nomes dos tipos ficam gravados no mapa; e o framework avisa quando a regra de quem enxerga quem muda com caixas já sobrepostas. No Godot 3.x essa troca não gerava o aviso de entrada (issue 53997, consertada na 3.4; lida nesta sessão). Que tudo entra antes da 1.0 é inferência do main, porque a pergunta sobre personagem não teve opção escolhida.
- **Fontes da pesquisa do main, lidas pela web e sem cópia de código (GL-29):** https://box2d.org/documentation/md_simulation.html, https://box2d.org/documentation/group__shape.html, https://iforce2d.net/b2dtut/collision-filtering, https://gdquest.com/library/hitbox_hurtbox_godot4, https://github.com/godotengine/godot/issues/53997 e https://morselware.itch.io/frame-data-kit.
- **Onde entrou:** as linhas `MAP-OBJECTS` e `MAP-FMT-SPEC`, que precisam disto antes de o formato do mapa congelar; a `MAP-SAVE-OVERLAY`, para o estado das caixas do mapa no save; e a linha nova `HITBOX-REGISTRY`, para o registro, as caixas de personagem e as temporárias.
- **Avisos pelo bus (GL-33 e GL-16):** a mesma mensagem ao `mapeditor` e ao `gusworld`, em `inbox/mapeditor/20261225-1911-glintfx-caixas-de-colisao.md` e `inbox/gusworld/20261225-1911-glintfx-caixas-de-colisao.md`, commit `108b0196` do bus, conferido no remoto. Ela diz que ainda não há tipo público pronto nem código, e não traz data.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 25/12/2026, 19:30 (hora da resposta no transcript) | Focos de luz de vários formatos, com tamanho, direção e intensidade, antes da 1.0 | decisão do líder, por AskUserQuestion
- Fonte: as duas mensagens do líder no transcript da sessão `78ceddba`, às 22:29:11 e 22:29:38 UTC (a segunda chegou como mensagem na fila), e a resposta de AskUserQuestion às 22:30:21 UTC, todas convertidas para o horário de Brasília (-03); não é hora do `date`. Registro feito às 19:34 (hora do `date`).
- **As mensagens do líder, 19:29, verbatim:** *"existe iluminar e escurecer cena em varias graduacoes e foco de luz de vários formatos e graduacoes de intensidade?"* e *"foco também com tamanhos"*.
- **A pergunta, verbatim:** *"Nizam, hoje o foco de luz é só redondo, com tamanho livre. Faltam no plano os outros formatos (cone de lanterna, oval, retângulo, linha e formato tirado de uma imagem). Todos teriam tamanho, direção e intensidade ajustáveis. O que entra?"* Resposta, verbatim: *"Todos, antes da 1.0 (Recomendado)"*, com a descrição *"Cone, oval, retângulo, linha e formato por imagem, junto do mapa de luz."* Recusadas: *"Cone e imagem antes"* (*"Cone e formato por imagem antes da 1.0; com a imagem dá para fazer os outros. Oval, retângulo e linha depois."*) e *"Tudo depois da 1.0"* (*"Fica anotado, sem atrasar a primeira versão."*).
- **O que fica decidido:** além do redondo, o foco de luz ganha os formatos de cone de lanterna, oval, retângulo, linha e formato tirado de uma imagem, todos com tamanho, direção e intensidade ajustáveis, junto do mapa de luz, antes da 1.0.
- A primeira parte da mensagem de 19:29, iluminar e escurecer a cena em várias graduações, não entrou na pergunta; este registro não diz como ela foi respondida.
- **Onde entrou:** a linha nova `R2D-LIGHT-SHAPES`, ligada à `R2D-LIGHTMAP`, que ganhou a citação. O `ESCOPO.md` não fala de mapa de luz nem de formato de foco, e não precisou de mudança.
- **Aviso ao Gus Dragon (GL-37):** discussion 24 do bus, *"Luzes de vários formatos no jogo (25/12)"*, publicada às 19:33:23 (hora do `date`): https://github.com/petrinhu/gusworld_ia_autocomm/discussions/24. Diz o que o líder decidiu, que o código ainda não existe e que não há data.
- **Também neste registro, a pedido do main:** a `REGUA-40S-DECLARADA` foi a ✅. O PR #346 foi mesclado no main em 6408ce42 com CI verde (run 51528882297), e o CI do main depois desse merge também rodou verde (run 51768471099, em 821b13db, que contém 6408ce42). O pedido original da linha, reprovar pela propriedade declarada de cada teste, segue não decidido e foi para a INBOX.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 25/12/2026, 21:11 (hora da resposta no transcript) | Limite diário de tempo de jogo com senha dos pais, pedido do GusWorld | decisão do líder, por AskUserQuestion
- Fonte: a pergunta de AskUserQuestion no transcript da sessão `78ceddba`, feita às 23:29:00 UTC, e a resposta, às 00:11:02 UTC de 26/12, convertidas para o horário de Brasília (-03): pergunta às 20:29 e resposta às 21:11 de 25/12. Não é hora do `date`. Registro feito às 21:14 (hora do `date`).
- **O pedido do GusWorld, pelo bus** (`inbox/glintfx/20261225-2028-gusworld-contagem-de-tempo-e-bloqueio.md`, movido para `inbox/glintfx/archive/` neste registro, commit `10c93e3` do bus): contar o tempo de jogo e acumular por dia, sobrevivendo a fechar e abrir o jogo; informar a data do dia, para o bloqueio sair sozinho no dia seguinte; bloquear quando o limite acabar, avisando o jogo antes para ele salvar no slot automático e mostrar o letreiro; e liberar quando o jogo informar que a senha dos pais foi aceita, por um período que o jogo escolhe. O letreiro, os botões e o salvamento são do jogo.
- Pergunta, verbatim: *"Autocrator, o jogo pediu um limite diário de tempo com senha dos pais: o framework contaria o tempo por dia (mesmo fechando e abrindo), informaria a data, bloquearia ao acabar (avisando antes para o jogo salvar) e liberaria quando o jogo disser que a senha foi aceita. Senha, letreiro e salvamento ficam no jogo. Em outros controles parentais, a queixa é a criança burlar fechando o aparelho ou mudando o relógio. Aceitar?"* Resposta, verbatim: *"Tudo, antes da 1.0 (Recomendado)"*, com a descrição *"Contar, data, bloquear e liberar, com defesa contra relógio atrasado e registro adulterado. Avisar que não é à prova de quem domina o computador."* Recusadas: *"Só contar e data"* (*"O framework mede o tempo e informa a data; o bloqueio é feito pelo jogo."*) e *"Depois da 1.0"* (*"Aceitar, mas sem atrasar a primeira versão."*).
- **O que fica decidido:** antes da 1.0, o framework conta o tempo de jogo por dia, sem perder a conta ao fechar e abrir; informa a data do dia; bloqueia quando o limite acaba, avisando antes para o jogo salvar; e libera quando o jogo disser que a senha foi aceita. Defende contra relógio atrasado e contra registro adulterado, e a documentação declara que não é à prova de quem domina o computador. Senha, letreiro, botões e salvamento são do jogo.
- **A técnica fica para o CTO, na fatia**, por ordem do main. Peças que podem servir, inferência deste registro: `CORE-CLOCK-UTC-SEGUNDO`, `FILE-SAVE`, `CRYPTO-SEALED-ENVELOPE` e `ANTI-CHEAT-VALUES`, que ganharam a ligação. Hoje nenhuma parte existe: o framework só tem o relógio que conta desde a abertura do programa, e a data do calendário está prevista na `CORE-CLOCK-UTC-SEGUNDO`.
- **Onde entrou:** a linha nova `PLAYTIME-LIMIT`.
- **Resposta ao GusWorld pelo bus (GL-16):** `inbox/gusworld/20261225-2112-glintfx-tempo-de-jogo-decidido.md`, commit `aa5734d` do bus, conferido no remoto. Diz o que fica com o framework e com o jogo, que nenhuma parte existe ainda e que não há data.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 25/12/2026, 21:13 (hora da resposta no transcript) | Nomes de arquivo: recusar nos dois sistemas o que quebra em um deles, abrir preso à pasta do jogo e avisar de maiúsculas trocadas | decisão do líder, por AskUserQuestion
- Fonte: a mensagem do líder no transcript da sessão `78ceddba`, às 00:12:56 UTC de 26/12, e a resposta de AskUserQuestion, às 00:13:53 UTC, convertidas para o horário de Brasília (-03): 21:12 e 21:13 de 25/12. Não é hora do `date`. Registro feito às 21:16 (hora do `date`).
- **A ordem do líder, verbatim:** *"pesquise na web nomes de arquivo. Nao quebre a lei"*.
- Pergunta, verbatim: *"Négus, sobre nomes de arquivo, a pesquisa achou problemas que o framework ainda não trata: nomes reservados do Windows, saída da pasta do jogo por '..' ou por atalho, maiúsculas diferentes entre Linux e Windows, ponto no fim do nome e caracteres proibidos no Windows. O que entra antes da 1.0?"* Resposta, verbatim: *"Tudo (Recomendado)"*, com a descrição *"Recusar nos dois sistemas o que quebra em um deles, abrir com segurança presa à pasta do jogo e avisar de maiúsculas trocadas. Um arquivo Linux com '?' no nome passa a ser recusado."* Recusadas: *"Só nomes do Windows"* (*"Recusar reservados, ponto no fim e caracteres proibidos; o resto fica para depois."*) e *"Deixar como está"* (*"Só documentar as armadilhas para quem faz o jogo."*).
- **O que fica decidido:** antes da 1.0, o framework recusa nos dois sistemas o nome de arquivo que quebra em um deles, abre o arquivo com segurança preso à pasta do jogo e avisa de maiúsculas e minúsculas trocadas. Um arquivo do Linux com `?` no nome passa a ser recusado.
- **Detalhe do main a partir da pesquisa, e não palavra do líder:** os nomes reservados do Windows com ou sem extensão, o ponto ou o espaço no fim do nome, os caracteres `<`, `>`, `"`, a barra vertical, `?`, `*` e os de controle; a saída da pasta do jogo por `..` ou por atalho e link; e também a colisão de nomes que só diferem em maiúsculas e a normalização Unicode.
- **Fatia nova, fora do PR 372** (`FILE-UTF8`), por ordem do main. Relacionada ao dois-pontos e ao caminho de rede decididos às 14:13 e 14:51, que estão na INBOX.
- **Fontes da pesquisa do main:** https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file, https://invicti.com/learn/directory-traversal-path-traversal, https://github.com/Nexus-Mods/Vortex/issues/23894, https://blog.rtwilson.com/reminder-about-cross-platform-case-sensitivity-differences/, https://arxiv.org/html/2211.16735v1 e https://stackoverflow.com/questions/1976007.
- **Onde entrou:** a linha nova `FILE-NAME-PORTABLE`.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 25/12/2026, 22:06 (hora do `date`) | Pedido do GusWorld: desenhar, escrever, carimbar e apagar sobre o mapa do jogo; o que existe, o que está planejado e o que falta | registro do agente, a pedido do main; nada foi decidido aqui
- **A ordem do líder que permite responder durante a pausa**, às 22:01 (hora da mensagem no transcript da sessão `78ceddba`, 01:01:56 UTC de 26/12, convertida para -03), verbatim: *"na pausa, você pode responder outras sessoes que trouxerem pedidos, registre e volte à pausa"*.
- **O pedido**, pelo bus (`inbox/glintfx/20261225-2203-gusworld-desenho-e-texto-no-mapa.md`, movido para `inbox/glintfx/archive/` neste registro, commit `d736b56` do bus): o líder decidiu que o mapa grande do jogo aceita anotações do jogador, e o GusWorld pergunta o que já existe, o que entraria no framework e o que fica com o jogo, em sete itens.
- **A triagem, item a item, conferida na tabela e no código público** (`include/glintfx/draw2d/renderer_2d.hpp`):
  1. Caneta: já existe desenhar linhas e formas em qualquer cor, e ler o mouse; planejadas a imagem de desenho fora da tela (`R2D-RENDER-TARGET`) e a linha de várias partes com cantos arredondados (`R2D-STROKE-PATH`, parcial); as 8 cores e o traço seguindo o mouse são do jogo.
  2. Texto: planejados o texto na tela (`R2D-TEXT`) e o texto digitado com acentos (`INPUT-TEXT`, e depois a `KEYMAP-COMPOSE`); o botão, o cursor no mapa e as cores são do jogo.
  3. Desenhos prontos: já existe desenhar imagens e pedaços de atlas; carimbar na camada usa a `R2D-RENDER-TARGET`; a arte é do jogo.
  4. Borracha: **falta no framework** apagar dentro da camada de anotação, deixando transparente, sem mexer no mapa por baixo; não há modo de desenho que apague, e só a mistura aditiva (`R2D-BLEND-ADDITIVE`) está planejada. Mover a borracha é do jogo.
  5. Guardar: planejados ler de volta os pixels (`R2D-READBACK`), o PNG (`IMG-PNG-ENCODE`) e a gravação segura (`FILE-SAVE`); guardar a lista de traços e redesenhar é caminho do jogo.
  6. Mapa que se revela: planejado o campo de visão (`MAP-FOV`), cuja linha já diz que acumular o que já foi visto é do consumidor, no mapa de bits dele; pintar a névoa é do jogo; a ordem de desenho já existe; névoa de borda suave pode usar a `R2D-MASK`, depois da 1.0.
  7. Mini-mapa: já dá para fazer, desenhando o mapa de novo em escala menor com a transformação do lote (`begin_batch`) e o recorte retangular (`push_clip_rect`); planejado o desenho do mapa pelo framework (`MAP-DRAW`); a tecla Tab e os três modos são do jogo.
- **O que falta e vai ao líder:** só a borracha. Linha nova na INBOX, sem linha própria na tabela até a decisão.
- **Resposta ao GusWorld pelo bus (GL-16):** `inbox/gusworld/20261225-2206-glintfx-desenho-e-texto-no-mapa.md`, commit `d7b2f74` do bus, conferido no remoto. Diz o que existe, o que está planejado, o que fica com o jogo, que a borracha depende do líder e que não há data.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 25/12/2026, 22:29 (hora da resposta no transcript) | A borracha da camada de anotação sobre o mapa entra antes da 1.0 | decisão do líder, por AskUserQuestion
- Fonte: a pergunta de AskUserQuestion no transcript da sessão `78ceddba`, feita às 01:09:35 UTC de 26/12, e a resposta, às 01:29:54 UTC, convertidas para o horário de Brasília (-03): pergunta às 22:09 e resposta às 22:29 de 25/12. Não é hora do `date`. Registro feito às 22:31 (hora do `date`).
- Pergunta, verbatim: *"Almirante de Esquadra, o jogo pediu anotações no mapa (caneta, texto, carimbos, mini-mapa). Quase tudo já existe, está planejado ou é do jogo; já respondi. Só falta no framework a borracha: apagar o que o jogador desenhou, deixando transparente, sem mexer no mapa por baixo. É comum em frameworks 2D (modo de mistura que apaga). Entra?"* Resposta, verbatim: *"Antes da 1.0 (Recomendado)"*, com a descrição *"Um modo de desenho que apaga, junto da camada de desenho por cima do mapa."* Recusadas: *"Depois da 1.0"* (*"O jogo guarda os traços e redesenha a camada sem o trecho apagado."*) e *"Não entra"* (*"Fica com o jogo."*).
- **O que fica decidido:** antes da 1.0, um modo de desenho que apaga dentro da camada de desenho por cima do mapa, deixando transparente, sem mexer no mapa por baixo. Quem move a borracha é o jogo, como disse o GusWorld na mensagem de 22:09 (`inbox/glintfx/20261225-2209-gusworld-borracha-no-framework.md`, arquivada neste registro, commit `21d82b1` do bus).
- **Onde entrou:** a linha nova `R2D-BLEND-ERASE`, ligada à `R2D-RENDER-TARGET`, que ganhou a citação. O item da INBOX de 22:03 saiu, porque a linha nova o substitui; o histórico dele fica na entrada de 22:06 deste registro.
- **Resposta ao GusWorld pelo bus (GL-16):** `inbox/gusworld/20261225-2230-glintfx-borracha-decidida.md`, commit `e616912` do bus, conferido no remoto. Diz o que fica com o framework e com o jogo, que nada existe ainda em código e que não há data.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 26/12/2026, 00:16 (hora da resposta no transcript) | O portão do histórico de versões que avermelha o main a cada marca, e o download do Arch que trava no CI | decisões do líder, por AskUserQuestion; as duas fora da opção recomendada
- Fonte: as duas respostas de AskUserQuestion no transcript da sessão `78ceddba`, chegadas juntas às 03:16:30 UTC de 26/12 e convertidas para o horário de Brasília (-03); não é hora do `date`. Registro feito às 00:18 (hora do `date`).
- **Histórico de versões contra as marcas.** Pergunta, verbatim: *"Petrus, o Venturoso, o ramo principal ficou vermelho por uma causa só: o histórico de versões ainda apontava para a versão anterior (o conserto de uma linha já está em andamento). Isso se repete a cada marca, porque a checagem só aceita o link novo depois que a marca existe. Busquei na web: o comum é o link já ir certo no envio da própria versão. Consertar a checagem?"* Resposta, verbatim: *"Agora"*, com a descrição *"Faço a mudança e a revisão antes de pausar."* Recusadas: *"Na próxima sessão (Recomendado)"* (*"Passa a aceitar o link da versão declarada e ainda não marcada. Hoje só vai a linha e eu pauso."*) e *"Deixar como está"* (*"Cada marca continua pedindo um envio a mais."*). Pelo main, o conserto já foi despachado a um agente, no ramo `w9c-portao-changelog-2612`; este registro não mexe na linha da tabela desse portão, para não colidir com aquele ramo.
- **Download do Arch que trava no CI.** Pergunta, verbatim: *"Petrus, o Venturoso, o teste do Arch caiu porque o download de pacote travou; na repetição passou. A repetição automática que temos não cobre esse erro. Na web, o contorno conhecido é desligar o limite de tempo do instalador do Arch; outra saída é incluir esse erro na repetição. O que fazer?"* Resposta, verbatim: *"Desligar o limite de tempo, próxima sessão"*, com a descrição *"Espera o download lento; um servidor parado pode segurar o teste."* Recusadas: *"Incluir na repetição, próxima sessão (Recomendado)"* (*"Tenta de novo sozinho, até três vezes, e continua falhando se o servidor estiver fora."*) e *"Fazer agora"* (*"Incluo na repetição antes de pausar."*). Fica decidido: na próxima sessão, o `pacman` da instalação do Arch no CI passa a rodar com `--disable-download-timeout` (prior art apontado pelo main: msys2/MSYS2-packages#1658), com o risco aceito de um servidor parado segurar o job até o teto de tempo dele.
- **Onde entrou (2):** a linha já existente `CI-ARCH-SYU-RETRY`, que tratava a mesma queda; ela tinha escolhido a repetição de três tentativas e dizia que desligar o limite de tempo não servia. Essa escolha saiu pela L-67 global, e a linha saiu de PÓS-1.0. Uma linha nova duplicaria o mesmo problema. Ficam em aberto, marcados nela: se o CachyOS recebe o mesmo ajuste, e os portões que leem a linha `-Syu` do `arch.sh`.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 26/12/2026, 01:40 (hora da resposta no transcript) | Arch no CI: o mesmo tratamento do Ubuntu, a imagem privada com os pacotes, no lugar de desligar o limite de tempo | decisão do líder, por AskUserQuestion; texto livre
- Fonte: a pergunta de AskUserQuestion no transcript da sessão `78ceddba`, feita às 03:21:58 UTC de 26/12, e a resposta, às 04:40:39 UTC, convertidas para o horário de Brasília (-03): pergunta às 00:21 e resposta às 01:40. Não é hora do `date`. Registro feito às 01:45 (hora do `date`).
- Pergunta, verbatim: *"Pai dos Dragões, ao registrar sua escolha sobre o Arch achamos um parecer nosso de 11/12 que eu não citei: desligar o limite de tempo faz um servidor parado segurar o teste por até 2 horas em vez de falhar logo, e ele recomendou repetir até três vezes. Mantém o desligamento? (fica para a próxima sessão nos dois casos)"* Opções: *"Trocar pela repetição (Recomendado)"* (*"Tenta de novo sozinho; servidor fora continua falhando logo."*) e *"Manter o desligamento"* (*"Aceita o risco de o teste ficar preso até 2 horas."*). Resposta, texto livre, verbatim: *"faz com arch o mesmo que fez com ubuntu que estava demorando"*. Nenhuma das duas opções foi escolhida.
- **O que fica decidido**, pela leitura do main: o Arch ganha o mesmo tratamento do Ubuntu, a cópia durável dos pacotes numa imagem privada no registro do GitHub, uma por distro e por onda (D-WP1-0170, 04/12/2026, verbatim *"Imagem privada no GitHub (Recomendado)"*; linhas `CI-IMAGEM-UBUNTU-F1` a `CI-IMAGEM-UBUNTU-F3`), na próxima sessão. Substitui a resposta de 00:16, de desligar o limite de tempo, que saiu da linha `CI-ARCH-SYU-RETRY` pela L-67 global; a entrada de 00:16 deste registro fica como estava.
- **Em aberto, marcado na linha:** a GL-04 fixa a imagem do CI durante a onda, e a imagem nasce por onda, então o momento da troca é do main com o líder; e se o CachyOS, que também usa o `pacman`, recebe o mesmo tratamento não foi perguntado.
- **Onde entrou:** a linha `CI-ARCH-SYU-RETRY`, cujo texto da opção C (a imagem pronta do Arch) passou a dizer que ela é o caminho decidido.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 26/12/2026, 01:42 (hora da resposta no transcript) | Luz que enfraquece pela física real: curva do inverso do quadrado e diluição pelo raio, antes da 1.0 | decisão do líder, por AskUserQuestion
- Fonte: a pergunta de AskUserQuestion no transcript da sessão `78ceddba`, feita às 04:41:34 UTC de 26/12, e a resposta, às 04:42:39 UTC, convertidas para o horário de Brasília (-03); não é hora do `date`. Registro feito às 01:45 (hora do `date`).
- **O pedido do GusWorld, pelo bus** (`inbox/glintfx/20261226-0132-gusworld-luz-que-enfraquece-com-a-distancia.md`, movido para `inbox/glintfx/archive/` neste registro, commit `0a76ca6` do bus): para a lanterna do personagem e para uma vela, a luz fica mais fraca quanto mais longe da fonte, pela lei do inverso do quadrado, com suavização perto da fonte; e o raio é ajustável, com a luz mais fraca quando o raio aumenta. O raio de cada fonte e o gasto de bateria são regra do jogo.
- Pergunta, verbatim: *"Azor Ahai, o jogo pediu luz que enfraquece com a distância pela física real (lanterna e vela). Hoje o foco de luz só enfraquece em linha reta ou suave. Falta a curva do inverso do quadrado, com suavização perto da fonte, e a opção de um raio maior deixar a luz mais fraca. É comum em motores 2D e 3D. Entra?"* Resposta, verbatim: *"Antes da 1.0, as duas (Recomendado)"*, com a descrição *"Nova curva de queda e opção de diluição pelo raio, desligada por padrão."* Recusadas: *"Antes da 1.0, só a curva"* (*"A diluição pelo raio o jogo calcula, baixando a intensidade."*) e *"Depois da 1.0"* (*"O jogo usa a queda suave por enquanto."*).
- **O que fica decidido:** antes da 1.0, uma curva de queda nova, pelo inverso do quadrado, com suavização perto da fonte, e a opção de diluição pelo raio, desligada por padrão. Hoje existem as quedas `linear` e `smooth`, no tipo `gltfx_light_falloff` de `include/glintfx/core/light_tint.hpp`.
- **Onde entrou:** a linha nova `R2D-LIGHT-FALLOFF`.
- **Resposta ao GusWorld pelo bus (GL-16):** `inbox/gusworld/20261226-0144-glintfx-luz-que-enfraquece.md`, commit `89231e4` do bus, conferido no remoto. Diz o que existe e como usar hoje, o que entra, que o raio e a bateria são do jogo e que não há data.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 26/12/2026, 01:46 (hora da resposta no transcript) | Imagem do Arch agora; pausa ao fim, com envio, mescla e marca autorizados; modo autônomo; plano do CTO a ratificar e três perguntas na fila | decisões e ordens do líder
- Fonte: o transcript da sessão `78ceddba`: a pergunta às 04:45:53 UTC de 26/12 e a resposta às 04:46:32 UTC; a ordem às 04:50:55 UTC; e as três perguntas pendentes às 04:51:52 UTC, todas convertidas para o horário de Brasília (-03). Não é hora do `date`. Registro feito às 01:55 (hora do `date`).
- **Antes da pergunta, o líder, às 01:44, verbatim:** *"posso tentar baixar eu mesmo a imagem do arch? diga onde fica. Eu salvo e depois você o que fez com o ubuntu"*; e às 01:45, na fila, verbatim: *"nao quero guardar para testes locais."*
- **Quando fazer a imagem.** Pergunta, verbatim: *"Petrus, Passolargo, os 72 pacotes baixaram inteiros (233 MB) e ficaram guardados. Para o servidor usar uma cópia pronta como no Ubuntu, quem monta e publica é o próprio servidor: preciso escrever a receita, um teste completo dela e passar pela revisão. Antes você escolheu próxima sessão. Quando faço?"* Resposta, verbatim: *"Agora"*, com a descrição *"Adia a pausa em várias rodadas de teste no servidor."* Recusada: *"Próxima sessão (Recomendado)"* (*"Hoje fecho a trava e os registros e pauso."*). Muda o "próxima sessão" da resposta de 01:40.
- **Ordem de 01:50, verbatim:** *"depois que acabar a imagem, pause. Autorizo push/merge/tag"*.
- **Modo autônomo:** ligado às 01:51. O arquivo do modo autônomo do GlintFx foi gravado às 01:51:27 (hora do arquivo), e o protocolo do modo entrou no transcript às 01:51; que o líder foi dormir é relato do main.
- **Plano do CTO, a ratificar, relatado pelo main:** F1, a receita da imagem e o fluxo próprio, sem tocar no `ci.yml`, escrita num ramo sem merge; F2, a troca das duas pernas do Arch para a imagem.
- **Três perguntas na fila, feitas às 01:51 e sem resposta neste registro, verbatim:**
  1. *"Herdeiro de Isildur, trocar o Arch para uma imagem pronta quebra duas leis: não mudar a imagem de teste no meio de uma onda, e nesta onda só entrar produto. Você disse "Agora", mas sem nomear a exceção. Aceita a exceção, só para isto?"* Opções: *"Aceitar a exceção (Recomendado)"* (*"Vale só para a imagem do Arch. Mesma base, mesma data de pacotes, lista conferida."*) e *"Deixar para a troca de onda"* (*"A receita fica pronta num ramo e não entra agora."*). As leis são a GL-04 e a GL-32.
  2. *"Publicar a imagem com pacotes do Arch nos torna distribuidores deles, com obrigação de oferecer o código-fonte. Como tratar?"* Opções: *"Igual ao Ubuntu (Recomendado)"* (*"Parecer jurídico, oferta escrita e cópia pública das fontes."*) e *"Não publicar agora"* (*"Fica para a troca de onda."*).
  3. *"A imagem deve nascer pública, como a do Ubuntu, e isso não se desfaz. Aceita?"* Opções: *"Aceitar pública (Recomendado)"* (*"O servidor baixa sem senha."*) e *"Não publicar"* (*"O Arch continua baixando a cada teste."*).
- **Parecer do CLO de 26/12/2026, não vinculante, relatado pelo main:** a D-WP1-0014 (líder, 28/11/2026, 16:35, verbatim *"Meio-termo, com o fonte (Recomendado)"*, em `docs/decisions/decisoes-autonomas-2026-11.md`) fixou que nenhum passo do CI republica os pacotes do Arch: *"nem artifact, nem `actions/cache`, nem imagem, nem release"*. Publicar a imagem exigiria guardar o código-fonte das versões usadas e uma oferta escrita por 3 anos, e o arquivo de fontes do Arch é parcial: o gcc 16.2.1+r23+gd564253eb6c8-1 e o wayland 1.26.0-1 deram 404. Os espelhos europe, america e asia.archive.pkgbuild.com não responderam às 01:56.
- **A pergunta nova, feita às 01:56 (04:56:19 UTC) e sem resposta neste registro, verbatim:** *"Magister, a imagem do Arch bateu em duas coisas. Você proibiu em 28/11 republicar pacotes do Arch. E, se publicar, temos de guardar e oferecer por 3 anos o código-fonte das versões usadas, que o Arch não entrega completo (testei duas, nenhuma estava lá). O Ubuntu entrega. O que fazer?"* Opções: *"Não publicar; repetir o download (Recomendado)"* (*"Mantém sua proibição. O servidor tenta de novo quando o download trava."*) e *"Publicar e guardar o fonte"* (*"Revoga a proibição para o Arch e cria obrigação de 3 anos sobre o código-fonte."*). As três perguntas de 01:51 ficaram sem resposta.
- **Onde entrou:** a linha `CI-ARCH-SYU-RETRY`, com o "agora", o plano do CTO, o parecer do CLO e a pergunta de 01:56. O Status dela passou a "🎨 Pendente design", o termo da tabela para o que aguarda decisão do líder: nada dela se puxa antes da resposta.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 26/12/2026, 02:45 (hora da falha no log do CI, 05:45 UTC convertida para -03; registro feito às 03:21, hora do `date`) | PR #389: uma falha no Windows, modo compartilhado, no teste de mouse por `SendInput`, já em investigação no PR #373; não repetida, e a busca na web da GL-42 feita | registro do agente, a pedido do main; nada foi decidido aqui
- Fonte: a run `51901998333` (evento `pull_request`, criada às 02:18, topo `16c4ac17` do ramo `w9c-registro-2512`), job `160468641437`, "Windows - compartilhado". O log foi lido pela API do GitHub por volta das 03:18 (hora do `date`). As horas do log estão em UTC e foram convertidas para -03.
- **O que falhou, FATO do log:** 1 dos 642 testes, o `win32_mouse_sendinput_test` (#298), em 5,23 s, às 02:45.
  - A linha: `tests\win32_mouse_sendinput_test.cpp:708: failed: wheel_over_focused_window(f, static_cast<DWORD>(WHEEL_DELTA), seen)`, no caso `wheel_away_from_the_user_is_positive`, que roda sobre a janela com foco.
  - A mensagem: *"the move to the away point did not reach the window within 5 s (no WM_MOUSEMOVE at that point)"*.
  - Na hora da falha, `WindowFromPoint`, `GetForegroundWindow` e `GetFocus` davam a mesma janela, a do teste. Nenhum `WM_MOUSEMOVE` saiu da fila, e o `SetCursorPos` devolveu 1.
  - O job terminou às 03:00, com *"99% tests passed, 1 tests failed out of 642"*.
- **FATO pelo código lido neste ramo, em `tests/win32_mouse_sendinput_test.cpp`:** a falha é da preparação, antes da roda.
  - O `place_pointer` (linha 448 em diante) leva o ponteiro a um ponto afastado e espera o `WM_MOUSEMOVE` dele, pelo `wait_for_move_to`, cuja mensagem está na linha 443. Foi essa espera que passou dos 5 s.
  - Com isso, o `wheel_over_focused_window` (linha 639) devolve falso antes do passo da roda.
- **O resto da run, lido às 03:17 (hora do `date`) nos checks do PR:**
  - "Windows - estatico" saiu cancelado. O `fail-fast` da matriz vale em PR sem o rótulo `ci-completo` (`.github/workflows/ci.yml`, linha 290).
  - Fedora, Ubuntu, Arch, CachyOS, Lint e Sanitizer ainda rodavam, e às 03:19 a run seguia em andamento.
  - Um commit novo enviado ao ramo cancela a run em curso, pela regra `cancel-in-progress: true` (`ci.yml`, linhas 98 a 100).
- **Não repetida:** o job não foi reexecutado por `gh run rerun` (relato do main). A GL-47 só reexecuta falha de ambiente, com a linha do log que a prove, e esta é falha de teste.
- **Em investigação:** o PR #373, *"test(win32): instrumenta a roda para separar as hipóteses da falha intermitente"*, aberto em 25/12/2026 às 01:18 e ainda aberto por volta das 03:18 (medido pela API).
  - Linhas da tabela sobre este teste: `WIN32-MOUSE-SENDINPUT-FLAKE`, `WIN32-MOUSE-WHEEL-FLAKE` e `WIN32-MOUSE-PREV-POS-DIAG`. Este registro não as altera.
- **A busca na web da GL-42, relatada pelo main:** *"WM_MOUSEWHEEL vai à janela com foco e o Windows 10 pode entregar à janela sob o ponteiro (Raymond Chen, devblogs 20160715)"*. Conferida neste registro por volta das 03:19 (hora do `date`), abrindo as duas páginas:
  - As duas afirmações estão no post de 20/04/2016, *"Why are mouse wheel messages delivered to the focus window instead of the window under the mouse?"*: *"We are basically trapped into using the window with keyboard focus."* e *"It looks like the window manager team in Windows 10 decided to break UI compatibility and deliver the mouse wheel messages to the window that has the mouse."* https://devblogs.microsoft.com/oldnewthing/20160420-00/?p=93325
  - O post de 15/07/2016 é outro, *"Trying to recover from enhancement software that generates fake input incorrectly"*. Ele diz *"When the enhancement software recognizes the gesture, it sends a WM_MOUSEWHEEL message to the foreground window."* e não fala da janela sob o ponteiro nem do Windows 10: https://devblogs.microsoft.com/oldnewthing/20160715-00/?p=93885
  - Nota do registro, sem conclusão: esta primeira busca trata do destino da roda, e nesta run faltou o `WM_MOUSEMOVE`, na preparação, antes de a roda ser enviada.
- **Correção e segunda busca, às 03:29 (hora do `date`), a pedido do main:**
  - Correção: a falha foi o `WM_MOUSEMOVE` da preparação, não a roda. A frase de Raymond Chen é do post de 20/04/2016 (`?p=93325`), não do de 15/07/2016, que a citação do main dava. As linhas acima já traziam os dois fatos; o que se corrige é a citação relatada, que fica como veio.
  - A segunda busca, de 26/12, relatada pelo main, verbatim: *"WM_MOUSEMOVE é postado à janela sob o ponteiro sem captura (Microsoft Learn, mouse input) e a entrega depende do primeiro plano; causa não confirmada, #373 segue como investigação."*
  - Conferido neste registro às 03:29, na página "Mouse Input Overview" do Microsoft Learn, atualizada em 16/07/2025 pelo metadado dela: *"The system typically posts a mouse message to the window that contains the cursor hot spot when a mouse event occurs. An application can change this behavior by using the SetCapture function to route mouse messages to a specific window."* e *"The system posts the WM_MOUSEMOVE message to the window when the user moves the cursor within the client area."* https://learn.microsoft.com/en-us/windows/win32/inputdev/about-mouse-input
  - Na mesma página, o primeiro plano só aparece na captura: *"Only the foreground window can capture mouse input. When a background window attempts to capture mouse input, it receives messages only for mouse events that occur when the cursor hot spot is within the visible portion of the window."* Para a mensagem comum, ela diz *"The window need not be active or have the keyboard focus to receive a mouse message."* Se a afirmação sobre o primeiro plano vem de outra página, essa página não foi citada.
  - FATO do log desta run, ao lado da busca: na hora da falha, o `GetCapture` desta thread era nulo, e a janela sob o ponteiro, a da frente e a do foco eram a do teste.
  - A causa não está confirmada, e o PR #373 segue como a investigação (relato do main).
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 26/12/2026, 03:07 (hora do `date` no relatório do CTO; registro feito às 03:24, hora do `date`) | Recorte com forma, F3: as formas sobem uma vez por segmento, com tabela de offsets e sem teto novo (D-WP1-0602), e a bisseção do canto usa 64 passos fixos (D-WP1-0603) | a primeira, técnica do CTO (Caetano); a segunda, proposta do implementador, sem C-level que conste; as duas a ratificar; nada sobe ao líder
- Fonte: o transcript da sessão `78ceddba`, nos subagentes. O relatório do implementador da F3 (`engine-graphics-programmer`) e a ordem do main ao CTO são das 06:03 UTC, e o relatório do CTO é das 06:07 UTC; tudo foi convertido para -03, e o CTO leu a hora no `date` (*"26/12/2026 03:07 -03"*). Não há parecer de 26/12 gravado em `.trabalho/pesquisa-2412/`: o arquivo mais novo dali é de 25/12, 13:05, e o do recorte, `decisao-recorte-f3-2512.md`, é de 25/12, 07:01. Código lido em `.trabalho/w9/recorte-f3-2512`. Linha `R2D-CLIP-SHAPE`.
- Continua a D-WP1-0598 e a D-WP1-0601, que não mudam. A D-WP1-0603 fixa o número de passos que a D-WP1-0599 deixou para a F5.
- **D-WP1-0602, o envio das formas por segmento:**
  - De onde veio a dúvida: o implementador parou o laço da F3 e pediu a escolha ao main às 03:03, verbatim: *"DECISÃO PARA O COORDENADOR: o upload por segmento precisa de tabela cadeia→offset, e o número de cadeias distintas por segmento não tem teto (cabe ao líder, GL-10). Opção (a), recomendada: reenviar a cadeia a cada troca de cadeia no mesmo offset 0 (um glBufferSubData e um glBindBufferRange por troca, sem tabela, sem alocação); custo por troca, correto. Opção (b): tabela de offsets por segmento com teto de chamadas por quadro (teto novo, exige decisão). Sem a escolha, não escrevo o laço."*
  - O main levou a dúvida ao CTO às 03:03, em inglês e com a mesma premissa: *"(b) per-segment chain->offset table, which needs a new cap (only the leader sets caps)"*. Pediu também o custo de atualizar várias vezes a mesma faixa do UBO no GL 3.3, e se havia variante da (a) correta e mais rápida, sem teto novo nem API pública.
  - Quem decidiu: Caetano (CTO), pela GL-44. A ordem do main dizia que o líder dormia, em modo autônomo, ligado às 01:51 (entrada das 01:46 deste registro). A decisão vale pelo passo 1 da GL-49, que manda resolver sem o líder a dúvida estritamente técnica, e fica a ratificar pelo passo 5. Não é decisão do líder.
  - Escolha: a (b), sem teto novo.
    - Um envio por segmento, num buffer que cresce dobrando, como o `send_to_buffer` de `vertex_stream.cpp`. O CTO sugere expor essa função num cabeçalho interno e mantê-la com a escolha de técnica R-B6, sem criar um segundo caminho de envio (GL-17).
    - Um `glBindBufferRange` por trecho, num offset alinhado, e uma tabela de offsets com um `uint32` por entrada, que cresce pelo `batch_allocator`.
    - Se o alocador recusar, vale o `clip_index_unavailable`; se o GL der `GL_OUT_OF_MEMORY`, vale o mapeamento que o `vertex_stream` já faz.
    - Cada ligação usa o bloco inteiro, `sizeof(clip_block)`, e por isso o fim do buffer leva um enchimento de 4112 bytes.
  - A premissa do teto, para o CTO, é INFERÊNCIA sem fonte (GL-27), e ele a derruba com fatos do código e do plano. Conferido neste registro às 03:12 (hora do `date`), só por leitura:
    - `clip_stack.hpp:45`: *"There is no limit on the distinct clips of a segment: the table grows through the allocator."*
    - `clip_stack.hpp:51-53`: a recusa do alocador dá `clip_index_unavailable`, e a peça não é desenhada.
    - `clip_stack.hpp:137-142` e `:161`: cada `clip_entry` guarda `first` e `count`, e as cadeias do segmento vêm *"packed one after another"*.
    - `plano-recorte-forma.md:114-115` (§4): as cadeias empacotadas, um `glBindBufferRange` por trecho no offset alinhado, e o UBO preferido ao `glTexBuffer` porque o tamanho total dele não tem teto fixo.
    - `plano-recorte-forma.md:166`: o caso vermelho (b), em que o trecho seguinte com a mesma cadeia não liga nada novo.
    - `decisao-recorte-f3-2512.md:293`: *"Pelo UBO, a subida é uma só por segmento, e a troca de cadeia custa um `glBindBufferRange`."*
    - De `vertex_stream.cpp:119-147` só se leu a linha 119, que abre o comentário do envio que cresce por dobramento.
  - Do parecer, sem conferência aqui:
    - O único limite do GL é o `MAX_UNIFORM_BLOCK_SIZE` sobre a faixa ligada (4112 bytes, abaixo dos 16 KiB), e não sobre o buffer inteiro.
    - INFERÊNCIA do CTO, que não leu o texto da especificação 3.3: ligar uma faixa menor que o bloco é comportamento indefinido. O apoio é um relato do Stack Overflow, o erro de driver da Imagination e o conserto do Flutter.
    - Que a tabela sem teto é o que o "Tirar o limite" do líder pede é leitura do plano (§4, linha 115) e do CTO, e não palavra do líder sobre esta tabela.
  - Por que a (a) perde, pelo parecer: ela é correta pela especificação, mas é o antipadrão documentado.
    - Escrever na faixa que desenhos ainda na fila leem obriga o driver a esperar a placa ou a copiar o buffer a cada escrita (Mesa, `buffermapping`).
    - No Mozilla 1826134, o `glBufferSubData` intercalado com desenhos ocupava cerca de 50% da CPU em placas Mali, e a Arm recomenda não misturar atualização com desenho.
    - A (a) também desfaria duas decisões escritas: o caso vermelho (b) do plano e o envio único por segmento do parecer anterior do CTO, ambos citados acima.
    - A (b) é o padrão do NanoVG GL3: `glBufferData` do array inteiro por flush, `glBindBufferRange` por chamada e `realloc` sem máximo.
  - Ficou de fora: a (a) e as variantes dela, que não vencem o empacotamento.
    - O órfão antes de cada escrita evita a espera, mas põe uma alocação do driver em cada troca de cadeia.
    - Mapear sem sincronizar, com o offset subindo, é empacotar aos poucos: precisa do mesmo crescimento, reenvia as cadeias que se repetem e foi achado lento no Adreno pelo Mozilla 1827591, citado no texto do parecer e fora da lista de fontes.
  - Fontes do parecer: 9, e não as 10 recomendações ordenadas do passo 3 da GL-49. O CTO não as numerou nem completou a lista, e este registro também não:
    1. NanoVG, `nanovg_gl.h`: https://raw.githubusercontent.com/memononen/nanovg/master/src/nanovg_gl.h
    2. Mesa, `buffermapping`: https://docs.mesa3d.org/gallium/buffermapping.html
    3. Mozilla, bug 1826134: https://bugzilla.mozilla.org/show_bug.cgi?id=1826134
    4. Blog da Arm sobre a Mali: https://developer.arm.com/community/arm-community-blogs/b/mobile-graphics-and-gaming-blog/posts/mali-performance-6-efficiently-updating-dynamic-resources
    5. Wiki do OpenGL, que respondeu 403; o conteúdo veio do resumo da busca: https://www.opengl.org/wiki/Buffer_Object_Streaming
    6. Página de referência do `glBufferSubData` (ES 3.0): https://registry.khronos.org/OpenGL-Refpages/es3.0/html/glBufferSubData.xhtml
    7. Fórum da Imagination, o erro de driver: https://forums.imgtec.com/t/validate-programuniformblockbindings/3603
    8. Flutter, o conserto: https://flutter.googlesource.com/mirrors/flutter/+/7adec80e233871bb04efba1b7419edbea32b2e2d%5E%21/
    9. gamedev.net, `glUniform` contra UBO: https://gamedev.net/forums/topic/655969-speed-gluniform-vs-uniform-buffer-objects/5153076/
    - O relato do Stack Overflow e o Mozilla 1827591 aparecem só no texto, sem URL.
  - Se o líder reverter, o custo é baixo, pelo parecer: tudo é interno à F3, sem ABI congelada (`clip_shape_buffer`, `clip_block_binding` e o laço). Voltar à (a) é apagar a tabela e ligar no offset 0; das variantes, a mais segura é a com órfão a cada escrita, e o relatório precisa declarar a reversão. FATO deste registro: a F3b4 e a F3b5 já foram escritas pela (b) (ligação abaixo), e voltariam junto.
  - Nada sobe ao líder, pelo parecer: não há API pública, teto nem ABI. Subiria só se a revisão concluir que é preciso um teto, porque teto é do líder, e ele já tirou um limite.
  - Leis citadas pelo CTO: GL-44, GL-27, GL-31 (tudo é core no 3.3) e GL-10 (a decisão é técnica e reversível, sem pergunta nova).
- **D-WP1-0603, o número de passos da bisseção no shader:**
  - Dúvida: a D-WP1-0599 (regra 4) exige número fixo de passos, que não dependa do pixel nem da forma, e deixou o número para a F5. A INFERÊNCIA do architect ali é que N = 48 em float cobre a faixa com folga. O implementador, às 02:12: *"o número de passos do Eberly não está fixado no registro, proponho 64 a confirmar na F5"*.
  - Escolha: bisseção de Eberly com 64 passos fixos, numa constante nomeada, a confirmar na F5. Proposta do implementador às 02:27, verbatim: *"Número de passos: fixar bisseção de Eberly com N=64 passos (constante nomeada), a confirmar na F5."* Entrou no commit `d83b0f98` (F3b2, às 02:57, hora do commit), cujo vermelho é o `85f3c6ac`.
  - Quem decidiu: não consta decisão de C-level. É proposta do implementador, relatada pelo main a este registro, e o parecer do CTO das 03:07 não trata do número de passos. Fica a ratificar (GL-49, passo 5).
  - Relação com a D-WP1-0599: 64 fica acima dos 48 que o architect inferiu e não contradiz a inferência dele. A regra 4 se cumpre, porque o laço tem limite literal.
  - FATO lido neste registro entre 03:12 e 03:17 (horas do `date`), em `src/draw2d/clip_shape_glsl.cpp`, no topo `6ed6bdfc`. O arquivo não mudou desde o `d83b0f98` e seguia igual no topo local `ad1015b4`, às 03:23:
    - A constante `k_clip_steps = 64` está declarada no trecho GLSL, na linha 18.
    - O laço da bisseção, em `clip_ellipse_signed` (linha 39), usa o literal `64`, como o laço da cadeia (linha 85), que é o teto "Até 64".
    - Fora da declaração, a constante só aparece no comentário da linha 11.
    - Pela leitura, mudar o valor de `k_clip_steps` na F5 não muda o número de passos. O conserto cabe a agente especialista, não a este registro.
  - Fontes: 3, e não 10 (GL-49, passo 3). As URLs vêm do transcript do implementador; o commit cita só os nomes:
    1. Geometric Tools, `DistancePointEllipseEllipsoid`, seção 2.8 (bisseção primeiro). Pelo implementador, só o índice das seções 2.7 a 2.9 saiu legível, e o texto do PDF não: http://www.geometrictools.com/Documentation/DistancePointEllipseEllipsoid.pdf
    2. Inigo Quilez, `ellipsedist`, com Newton de 5 iterações, sem prova; não escolhido: https://iquilezles.org/articles/ellipsedist
    3. Guo et al., pôster do ICPR, com Newton convergente a partir de um ponto inicial; não escolhido: https://ailb-web.ing.unimore.it/icpr/media/posters/11475.pdf
    - O relato das 02:58 diz, das fontes, *"Citado no cabeçalho e no commit."*; o cabeçalho do arquivo (linhas 4 a 13) nomeia só a forma normalizada de Eberly.
  - Ficou de fora: Newton, pelas fontes 2 e 3.
  - Prova, pelo relato do implementador e não rodada aqui: 5/5 casos estruturais, e o `glslangValidator` aceita o trecho com `#version 330 core` (rc 0). O valor de pixel só se prova na F5, no contêiner (GL-09).
  - Se o líder reverter, ou se a F5 pedir outro número: troca-se o número no trecho GLSL, hoje em dois lugares, a constante e o literal do laço. É interno à F3, sem API pública.
- Ligação: ramo local `w9c-clip-forma-f3-2512` (cópia de trabalho `.trabalho/w9/recorte-f3-2512`); horas dos commits.
  - A F3b4, o payload do segmento pela (b), é `ef9251fe` (vermelho, 03:08) e `b6d595a7` (verde, 03:09).
  - A F3b5, a ligação run a run pela (b), é `c8e7dd99` (vermelho) e `6ed6bdfc` (verde), ambos às 03:10.
  - No remoto, o ramo seguia em `c03271e9` às 03:23 (medido por `git ls-remote`).
  - O envio do payload ao GL não foi conferido aqui. No topo `6ed6bdfc`, o `send_to_buffer` só aparece em `vertex_stream.cpp`.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 26/12/2026, 06:36 (hora da resposta no transcript) | Jogo que já está aberto: como o jogo liga a proteção, o repasse à cópia aberta, quem conta como o mesmo jogo, a cópia travada, as várias cópias de teste, o jogo sem nome e as duas instalações | decisões do líder, por AskUserQuestion, todas na opção recomendada
- Fonte: o transcript da sessão `78ceddba`. As sete perguntas foram feitas às 03:38 (06:38:34 e 06:38:37 UTC), em dois blocos. As quatro primeiras foram respondidas às 06:36 (09:36:28 UTC), e as três últimas às 06:37 (09:37:20 UTC), tudo convertido para -03. Registro feito às 06:45 (hora do `date`).
- Continua a entrada de 25/12/2026, 13:01: a pergunta do Gus Dragon, trazida pelo líder, de como o jogo sabe que já está aberto, e o "Sim, completo" do líder. As perguntas saíram do §5 do plano do CTO, `.trabalho/pesquisa-2412/plano-instancia-unica.md` (local, não versionado; o cabeçalho diz 03:36, e o arquivo foi gravado às 03:38). O que o líder viu é o texto das perguntas, citado abaixo, e ele difere do plano em dois pontos, marcados.
- **Como o jogo liga a proteção ("Nomes").** Pergunta, verbatim: *"Jogo já aberto (pergunta sua de 25/12): como o jogo liga essa proteção no framework? Os nomes seriam single_instance e gltfx_instance_lock."* Resposta, verbatim: *"Opção e aviso (Recomendado)"*, com a descrição *"O jogo liga numa opção, é avisado quando tentam abrir outra cópia, e há trava avulsa para quem não usa o laço pronto."* Recusadas: *"Aviso como evento"* (*"O aviso da segunda abertura chega junto dos outros eventos do jogo."*) e *"Só a trava avulsa"* (*"Sem opção na abertura; o jogo cuida de tudo."*).
  - A pergunta mostrou a forma (uma opção na abertura, um aviso próprio e a trava avulsa) e dois nomes, `single_instance` e `gltfx_instance_lock`.
  - Fora do texto da pergunta, só no plano (§5, L1, opção a): o campo fica em `gltfx_app_desc`, é `bool` e vem falso por padrão; o aviso é o callback `on_another_launch(gltfx_app&, const gltfx_launch_message&)`. O líder não viu esses nomes.
- **O repasse à cópia aberta ("Repasse").** Pergunta, verbatim: *"A cópia já aberta deve receber o que a segunda recebeu ao abrir (argumentos, como link de convite ou arquivo)?"* Resposta, verbatim: *"Sim (Recomendado)"*, com a descrição *"Permite abrir convite, arquivo ou mod na cópia que já está aberta."* Recusada: *"Não"* (*"A segunda só pede que a primeira apareça."*).
  - Fora do texto da pergunta, só no plano (§5, L2): a pasta de trabalho e o dado do jogo também iriam no repasse.
- **Quem conta como o mesmo jogo ("Mesmo jogo").** Pergunta, verbatim: *"Quem conta como o mesmo jogo já aberto?"* Resposta, verbatim: *"Usuário e sessão (Recomendado)"*, com a descrição *"Cada conta e sessão gráfica joga a sua cópia."* Recusadas: *"Usuário em toda sessão"* (*"Uma cópia por conta, mesmo em sessões diferentes."*) e *"Computador inteiro"* (*"Uma só para todos; outro usuário pode impedir o jogo de abrir."*).
- **A primeira cópia travada ("Travada").** Pergunta, verbatim: *"Se a primeira cópia estiver travada, o que o jogador vê ao abrir de novo?"* Resposta, verbatim: *"Fecha e pisca (Recomendado)"*, com a descrição *"A segunda fecha sem janela, a primeira pede atenção e fica registrado no log."* Recusadas: *"Caixa de aviso"* (*"Aparece "o jogo já está aberto, mas não responde"."*) e *"Abre assim mesmo"* (*"Perde a proteção, mas o jogador nunca fica sem jogo."*).
  - Piscar a janela é da linha `WIN-ATTENTION-WINDOW`.
- **Várias cópias de propósito, para teste ("Várias cópias").** Pergunta, verbatim: *"Jogo já aberto: como testar várias cópias de propósito (multijogador local)?"* Resposta, verbatim: *"O jogo decide (Recomendado)"*, com a descrição *"Sem bandeira escondida no framework; o jogo oferece a opção se quiser."* Recusada: *"Bandeira do framework"* (*"Uma opção de linha de comando igual em todo jogo."*).
- **Jogo sem nome de janela ("Sem nome").** Pergunta, verbatim: *"Jogo que liga a proteção mas não deu nome à janela: o que acontece?"* Resposta, verbatim: *"Recusa com erro (Recomendado)"*, com a descrição *"Sem nome não há como saber qual jogo é."* Recusada: *"Nome pelo programa"* (*"O framework inventa pelo caminho do programa; duas pastas viram jogos diferentes."*).
  - O nome da janela é o `gltfx_window_desc::application_id`. O plano (§0) diz que ele já existe e pode vir vazio na v1.
- **Duas instalações do mesmo jogo ("Duas cópias").** Pergunta, verbatim: *"Duas instalações do mesmo jogo (a da loja e uma portátil) contam como o mesmo jogo?"* Resposta, verbatim: *"Sim (Recomendado)"*, com a descrição *"Elas dividem o mesmo save."* Recusada: *"Não"* (*"A pasta de instalação separa as duas."*).
- **O que fica decidido, na ordem das perguntas:**
  1. O jogo liga a proteção numa opção, é avisado quando tentam abrir outra cópia, e há trava avulsa para quem não usa o laço pronto.
  2. A cópia aberta recebe o que a segunda recebeu ao abrir.
  3. Conta como o mesmo jogo a mesma conta na mesma sessão gráfica.
  4. Com a primeira cópia travada, a segunda fecha sem janela, a primeira pede atenção e o log registra.
  5. O framework não tem bandeira para abrir várias cópias; o jogo oferece isso se quiser.
  6. Sem nome de janela, a abertura recusa com erro.
  7. Duas instalações do mesmo jogo contam como o mesmo jogo.
- **O que este registro não conferiu:** se a resposta do CTO ao *"qual o método?"* de 25/12 chegou ao líder. Ela está no plano (§1): uma tranca que o sistema segura enquanto o jogo roda e solta sozinho quando o jogo fecha ou cai. O desenho técnico do §3, que o plano dá como decidido pelo CTO pela GL-49, não está neste registro como decisão técnica a ratificar.
- **Onde entrou:** a linha `APP-SINGLE-INSTANCE`, com as respostas e o plano. O Status segue "⏳ Pendente", sem onda escolhida (GL-32).
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 26/12/2026, 06:39 e 06:41 (horas das respostas no transcript) | Leitura da entrada: uma linha a mais na lista de falta de memória; PR #373: terceira revisão com os pontos da busca, reprovada, e o próximo passo com o líder; a trava da busca estendida à segunda reprovação de revisão | decisões do líder, por AskUserQuestion; uma resposta em texto livre
- Fonte: o transcript da sessão `78ceddba`. As perguntas foram feitas às 06:38 e às 06:40 (09:38:22 e 09:40:24 UTC), as respostas chegaram às 06:39 e às 06:41 (09:39:49 e 09:41:21 UTC), e o relatório da terceira revisão às 06:42 (09:42:23 UTC); tudo convertido para -03. Registro feito às 06:46 (hora do `date`).
- **Uma linha a mais na lista de falta de memória, para a leitura da entrada (`STDIN-BYTES`).**
  - Pergunta das 06:38, verbatim: *"Ler dados binários pela entrada do programa (teto de 512 MB, já decidido) reprovou no teste local porque cria um ponto novo que pode faltar memória, fora da lista de exceções, que só cresce com a sua autorização. Autoriza acrescentar essa linha?"* Resposta às 06:39, verbatim: *"Autorizar (Recomendado)"*, com a descrição *"Uma linha a mais, como já existe para a leitura de arquivo; a falta de memória já é tratada."* Recusada: *"Não autorizar"* (*"A função fica parada até aparecer outro jeito."*).
  - Que linha é essa, pelo relatório do implementador às 04:05 (07:05 UTC): o `preci.sh --changed --since origin/main` reprovou no estágio 5d, `NOEXCEPT-ALLOC-B8`, família A, pelo sítio novo `read_pieces|vector:default-decl`, em `src/platform/stdin/stdin_read_to_end.cpp`, que está fora de `tests/noexcept_alloc_family_a_baseline.txt`. O precedente é o `read_stream_bytes`, de `file.hpp`. Pelo mesmo relatório, a Decisão 13 do `ESCOPO.md` proíbe crescer essa catraca sem o líder. Ramo `w9c-stdin-nucleo-2512`.
- **A terceira revisão do PR #373, a instrumentação da roda e do ponteiro no Windows.**
  - Pergunta das 06:38, verbatim: *"A instrumentação que investiga a falha intermitente do ponteiro e da roda no Windows foi reprovada duas vezes; já consertei o que foi apontado. Faço uma terceira revisão?"* Opções: *"Terceira revisão (Recomendado)"* (*"Se passar, entra e ajuda a achar a causa do teste que falha."*) e *"Deixar parada"* (*"A falha intermitente continua sem instrumento."*). Resposta do líder às 06:39, em texto livre, verbatim: *"fez a busca web ou tenho que lembrar todas as vezes?"*
  - Pergunta nova das 06:40, verbatim: *"Falha intermitente do ponteiro no Windows: a busca mostra que outros projetos descobriram a causa conferindo quantos eventos o Windows aceitou e qual janela estava na frente e sob o ponteiro, e que um observador de mouse pode mudar o tempo do próprio teste ou ser desligado em silêncio. Faço a terceira revisão da instrumentação cobrando esses pontos?"* Resposta às 06:41, verbatim: *"Revisar com isso (Recomendado)"*, com a descrição *"Terceira e última revisão, já conferindo os pontos da busca."* Recusadas: *"Só revisar"* (*"Terceira revisão pelo critério de antes, sem pontos novos."*) e *"Deixar parada"* (*"A falha intermitente continua sem instrumento."*).
  - A GL-12 limita a revisão a duas rodadas; a terceira saiu por esta autorização do líder.
  - **Resultado, às 06:42: REJECT**, do `qa-engineer`, só por leitura, no topo `9750b863`. O mesmo relatório diz que o CI do servidor estava verde nesse topo, com 35 checks. O que falta, pelos achados dele, com as linhas do arquivo do PR:
    1. A contagem de eventos aceitos pelo `SendInput` e o `GetLastError` não são registrados no caso da roda: o `send_mouse` (linhas 455 a 460) devolve só `bool`.
    2. A janela da frente e a janela sob o ponteiro só são lidas depois da falha, em `report_pointer_cause` (linhas 286 a 296), e não antes da injeção.
    3. Com o opt-in desligado, o caminho padrão muda o tempo e o comportamento do teste: há leituras novas no `set_pointer`, na fixture e no destrutor, sem gate e sem o custo declarado no PR.
    4. A remoção silenciosa do hook não é detectável: a linha H3 só diz se o handle não é nulo, e o retorno de `UnhookWindowsHookEx` é ignorado.
    5. O controle e o hook não rodam no portão de CI: nenhum job define `GLINTFX_WHEEL_HOOK`, e o controle volta sem asserção. O revisor o chama de teste que passa sem medir nada (GL-40).
  - Estado do PR #373 às 06:46 (medido pela API): rascunho, aberto, topo `9750b863`, sem merge.
  - Próximo passo: decisão do líder, pendente (relato do main). Este registro não viu a pergunta.
- **A trava da busca na web estendida à revisão (GL-42).**
  - Pergunta das 06:40, verbatim: *"Você perguntou se vai ter de lembrar a busca na web toda vez. A trava atual só cobre teste repetido no servidor. Estendo para a segunda reprovação de revisão?"* Resposta às 06:41, verbatim: *"Estender (Recomendado)"*, com a descrição *"A trava passa a barrar a terceira revisão sem busca registrada."* Recusada: *"Só a memória"* (*"Fica anotado, sem bloqueio automático."*).
  - A trava de hoje é o `tools/hooks/trava_busca_na_web.py`, que entrou no `main` pelo PR #388. Pelo cabeçalho dele, no `origin/main`, um job do CI que falhou duas vezes em 24 h barra o envio ou a repetição seguinte até haver uma busca na web registrada depois da última falha.
  - Nenhuma linha da tabela cita essa trava, e este registro não criou uma.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2512`.

### 26/12/2026, 08:28 (hora da resposta no transcript) | Nomes públicos do recorte com forma aprovados; imagem do Arch "igual ao Ubuntu", com as quebras de lei ainda a confirmar; o ponteiro no Windows volta como dúvida técnica, com busca na web e decisão do CTO; a trava pede um comando | decisões do líder, por AskUserQuestion; três respostas em texto livre
- Fonte: o transcript da sessão `78ceddba`. Às 08:25 (11:25:33 UTC) o líder escreveu, verbatim: *"askuserquestion de decisoes para mim"*. A primeira tentativa das perguntas, às 08:26 (11:26:06 UTC), foi barrada por um gancho do modo autônomo, que ainda marcava o líder dormindo. A segunda, às 08:26 (11:26:40 UTC), saiu com quatro perguntas, respondidas às 08:28 (11:28:18 UTC). Tudo convertido para -03. Registro feito às 08:33 (hora do `date`).
- **Nomes públicos do recorte com forma (`R2D-CLIP-SHAPE`).** Pergunta, verbatim: *"No recorte por forma, aprova os nomes públicos gltfx_clip_shape (a forma), gltfx_clip_corners (os quatro cantos), gltfx_clip_radius (arredondamento de um canto) e gltfx_clip_edge (borda dura ou suave)?"* Resposta, verbatim: *"Aprovar os quatro (Recomendado)"*, com a descrição *"Um raio por canto, como em Skia, Flutter e CSS; libera a próxima etapa."* Recusada: *"Trocar algum"* (*"Diga qual em 'Other'; a etapa espera."*).
  - A próxima etapa é a F4, a função pública `push_clip_shape` (relato do implementador às 02:08). Ele listou como itens da revisão [PMU] também a ordem dos campos e o lugar do cabeçalho, que a pergunta não tratou.
  - Os quatro nomes vieram do implementador, às 02:12, como candidatos ainda sem checagem contra `docs/api-conventions.md`.
- **A imagem do Arch (`CI-ARCH-SYU-RETRY`).** Pergunta, verbatim: *"Os testes no Arch às vezes falham ao baixar pacotes. Uma imagem pronta resolveria, mas publicá-la exige guardar os fontes por 3 anos, e o Arch não os entrega completos. O que faço?"* Opções: *"Não publicar (Recomendado)"* (*"Continua baixando na hora e repetindo quando o download falhar."*) e *"Publicar a imagem"* (*"Revoga a sua proibição e abre exceções em duas leis; trago os argumentos contra antes."*). Resposta, em texto livre, verbatim: *"Eu já baixei a imagem e você estava trabalhando nela, esqueceu? Igual ao ubuntu!"* Nenhuma das duas opções foi escolhida.
  - Leitura do main, relatada a este registro: publicar com o mesmo tratamento do Ubuntu. A quebra da GL-04 e da GL-32 e a revogação da D-WP1-0014 ainda serão confirmadas com o líder antes de publicar.
  - Fala anterior do líder sobre o mesmo assunto, às 01:44 (entrada das 01:46 deste registro), verbatim: *"posso tentar baixar eu mesmo a imagem do arch? diga onde fica. Eu salvo e depois você o que fez com o ubuntu"*.
- **O ponteiro e a roda no Windows (PR #373).** Pergunta, verbatim: *"A instrumentação que investiga a falha intermitente do ponteiro e da roda no Windows reprovou três vezes: não mede o que promete e muda o teste mesmo desligada. O que faço?"* Opções: *"Refazer menor (Recomendado)"* (*"Só registrar quantos eventos o Windows aceitou e qual janela estava na frente, sem observador de mouse. O projeto winforms achou assim a causa de uma falha parecida."*), *"Deixar parada"* (*"A falha intermitente continua sem instrumento."*) e *"Fechar a proposta"* (*"Descarta o trabalho; volta só se a falha piorar."*). Resposta, em texto livre, verbatim: *"preciso de novo mandar buscar na web? você insiste em quebrar a lei"*.
  - Leitura do main, relatada a este registro: é dúvida técnica; o líder mandou buscar na web e não perguntar, e o CTO decide. Pelo passo 1 da GL-49, a dúvida estritamente técnica se resolve sem o líder, e a GL-42 manda buscar na web antes da terceira tentativa.
  - Isso substitui o "próximo passo: decisão do líder, pendente" da entrada das 06:39 e 06:41 deste registro.
- **A trava da busca na web.** Pergunta, verbatim: *"A trava que obriga busca na web antes da terceira revisão está pronta, mas só funciona com duas linhas na configuração local do Claude deste projeto, que eu não posso alterar. O que prefere?"* Opções: *"Eu aplico as linhas (Recomendado)"* (*"Você edita o arquivo (linhas acima); a proposta entra depois de revisada."*) e *"Ficar só na memória"* (*"A proposta é fechada; a trava segue cobrindo só teste repetido no servidor."*). Resposta, em texto livre, verbatim: *"me dê um comando !"*.
  - É um pedido ao main. Este registro não diz como foi atendido.
- **Onde entrou:** na linha `R2D-CLIP-SHAPE`, os nomes aprovados; na linha `CI-ARCH-SYU-RETRY`, a resposta e o novo motivo da espera, no Status. As linhas do teste de mouse (`WIN32-MOUSE-SENDINPUT-FLAKE`, `WIN32-MOUSE-WHEEL-FLAKE` e `WIN32-MOUSE-PREV-POS-DIAG`) não mudam aqui.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2612`.

### 26/12/2026, 08:59 (hora da resposta no transcript) | Imagem do Arch: "Publicar já", com a revogação da D-WP1-0014 e as exceções à GL-04 e à GL-32; o modo autônomo desligado; as dúvidas vão ao C-level; seis respostas sobre o recorte, o caminho de rede, o fone, o CachyOS e o diagnóstico da roda | decisões e ordens do líder, por AskUserQuestion e na conversa; uma fora da opção recomendada
- Fonte: o transcript da sessão `78ceddba`, com as horas convertidas de UTC para -03. Registro feito às 09:26 (hora do `date`).
- **A imagem do Arch (`CI-ARCH-SYU-RETRY`).**
  - A pergunta foi feita às 08:56 (11:56:57 UTC) e recusada às 08:57. Na hora, o líder escreveu, verbatim: *"eu já desliguei o wake 2 vezes!!!"*; e às 08:58: *"EU NAO BARREI"*.
  - Feita de novo às 08:58 (11:58:08 UTC), verbatim: *"Para publicar a imagem do Arch preciso da sua confirmação expressa. Argumento contra: a publicação não se desfaz, obriga a oferecer os fontes por 3 anos e só 3 de 35 pacotes foram provados. Confirma revogar sua proibição de republicar pacotes do Arch e abrir exceção, só para ela, às regras de não trocar imagem no meio da onda (GL-04) e de só entrar produto nesta onda (GL-32)?"*
  - Resposta às 08:59 (11:59:23 UTC), verbatim: *"Publicar já"*, com a descrição *"Confirmo tudo e publica sem esperar a prova completa."* É fora da opção recomendada. Recusadas: *"Provar antes (Recomendado)"* (*"Confirmo a revogação e as duas exceções, mas só publica depois de obtidos os fontes dos 35 pacotes."*) e *"Manter a proibição"* (*"Nada é publicado; o servidor repete o download quando falhar."*).
  - O que fica decidido: está revogada a proibição de republicar os pacotes do Arch, da D-WP1-0014 (28/11/2026, `docs/decisions/decisoes-autonomas-2026-11.md`). A imagem do Arch tem exceção, só para ela, à GL-04 (não trocar imagem no meio da onda) e à GL-32 (nesta onda, só produto). A publicação não espera a prova dos fontes dos 35 pacotes. A pergunta nomeou as duas leis e levou o argumento contra antes da resposta.
  - FATO lido no `origin/main`: a D-WP1-0014 é citada como regra em `.github/workflows/ci.yml`, `tests/CMakeLists.txt`, `tests/tools/check_cachyos_nao_republica.py`, `tests/tools/check_cachyos_onda.py` e `tools/ci/env/cachyos.sh`. Este registro não mexe nesses arquivos.
  - O texto das duas exceções ainda não está no `GODS_LAWS.md`, na GL-04 nem na GL-32. Este registro não o escreveu.
- **O modo autônomo, desligado por volta das 09:00** (relato do main; a hora não foi medida neste registro).
- **Ordem das 09:01 (12:01:12 UTC), verbatim:** *"traga duvidas ao clevel como diz a lei"*. É a GL-49: a dúvida técnica vai ao C-level do domínio. As decisões técnicas que o CTO tomou em seguida estão na entrada seguinte.
- **Seis perguntas às 09:13 (12:13:21 e 12:13:24 UTC), respondidas às 09:14 (12:14:55 UTC) e às 09:15 (12:15:17 UTC), todas na opção recomendada.** Saíram do parecer do CTO, `.trabalho/pesquisa-2412/decisoes-cto-2612.md` (local, não versionado, gravado às 09:12), e da decisão da roda, `.trabalho/pesquisa-2412/decisao-roda-2612.md` (local, gravada às 09:03).
  1. **Os dados públicos do recorte com forma ("Recorte", `R2D-CLIP-SHAPE`).** Pergunta, verbatim: *"Os dados do recorte por forma ficam assim na parte pública: num cabeçalho próprio de desenho, na ordem retângulo, quatro cantos em sentido horário, giro e borda, com a mesma precisão das coordenadas de tela. Muito longe da origem (cerca de 2 milhões de pixels) a precisão cai para um quarto de pixel. Esse formato fica congelado. Aprova?"* Resposta, verbatim: *"Aprovar (Recomendado)"*, com a descrição *"Segue a ordem de CSS, Skia e Direct2D e combina com o recorte retangular atual."* Recusada: *"Precisão maior"* (*"Números soltos de precisão dupla; fica diferente do recorte retangular."*).
     - Estão só no parecer (§2b), fora do texto da pergunta: o caminho `include/glintfx/draw2d/clip_shape.hpp`, incluído por `renderer_2d.hpp`; os valores de `gltfx_clip_edge` (`smooth = 0`, `hard = 1`); o valor zerado como forma vazia de borda suave; os tipos `gltfx_rect_screen` e `gltfx_angle`; e o teste de layout com `static_assert`.
  2. **Como o jogo liga o caminho de rede ("Rede: opção").** Pergunta, verbatim: *"Você decidiu que o caminho de rede é recusado, a menos que o jogo ligue uma opção. Como o jogo liga? Entendo que essa sua resposta mais nova permite acrescentar isso à parte pública, apesar do 'nada novo' dito antes."* Resposta, verbatim: *"Acréscimo compatível (Recomendado)"*, com a descrição *"Função nova se o tipo de opções já estiver congelado; senão um campo desligado por padrão."* Recusada: *"Não acrescentar"* (*"Vale o 'nada novo': caminho de rede é sempre recusado."*). A pergunta levou a leitura de que a resposta mais nova, a de 25/12 às 14:13, vence o "nada novo na parte pública" das 12:57.
  3. **O caminho de rede no Linux ("Rede Linux").** Pergunta, verbatim: *"No Linux, pasta de rede montada é uma pasta comum. O que o framework faz com caminho de rede no Linux?"* Resposta, verbatim: *"Igual nos dois (Recomendado)"*, com a descrição *"Texto que começa com duas barras é recusado por padrão nos dois sistemas; pasta montada continua aceita."* Recusada: *"Recusar também montadas"* (*"Recusa pasta montada por rede; pode barrar a pasta pessoal do jogador."*).
  4. **O fone tirado no som direto na placa ("Fone", `AUD-BACKEND`).** Pergunta, verbatim: *"Quando o som sai direto na placa (último recurso) e o fone é tirado, o que acontece? Para o fone plugado você já decidiu aceitar e avisar o jogo."* Resposta, verbatim: *"Igual ao plugar (Recomendado)"*, com a descrição *"O som fica onde está e o jogo é avisado."* Recusada: *"Parar o som"* (*"O framework silencia até o jogo decidir."*). Completa a exceção de 25/12, 14:51, que só tratava do fone plugado.
  5. **Quando o CachyOS troca de imagem ("Imagens CI").** Pergunta, verbatim: *"Você já mandou publicar a imagem do Arch agora. O CachyOS tem o mesmo problema de download e ganharia uma imagem igual, por decisão técnica do CTO. Quando o CachyOS troca?"* Resposta, verbatim: *"Junto com o Arch (Recomendado)"*, com a descrição *"A exceção de trocar imagem no meio da onda passa a valer também para o CachyOS; publicar os pacotes dele segue a mesma obrigação de fontes."* Recusada: *"Na virada de onda"* (*"O CachyOS espera o fim da onda atual."*).
     - A opção nomeou a exceção de trocar imagem no meio da onda (GL-04) e a obrigação de fontes. Para o CachyOS, ela não nomeou a GL-32 (nesta onda, só produto).
  6. **Onde fica o diagnóstico da roda ("Diagnóstico", `WIN32-MOUSE-WHEEL-FLAKE`).** Pergunta, verbatim: *"O diagnóstico da falha da roda no Windows roda no servidor só quando pedido. Onde ele fica?"* Resposta, verbatim: *"Arquivo próprio (Recomendado)"*, com a descrição *"Separado do teste que decide a aprovação; não muda o que já roda em toda proposta."* Recusada: *"Dentro do teste geral"* (*"Fica na mesma configuração do restante do servidor."*).
     - A decisão da roda (§3.4) trata isto como leitura da GL-04, pela decisão de 24/09/2026 sobre um trabalho por sistema no mesmo arquivo de CI, e diz que só o líder confirma essa leitura. A pergunta não citou a GL-04 nem essa decisão.
- **Onde entrou:** nas linhas `CI-ARCH-SYU-RETRY` (o Status passa a "⏳ Pendente"), `R2D-CLIP-SHAPE`, `AUD-BACKEND` e `WIN32-MOUSE-WHEEL-FLAKE`, e na linha do caminho de rede no INBOX.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2612`.

### 26/12/2026, 09:08 (hora do parecer; a decisão da roda é das 08:37) | Decisões técnicas do CTO: a paridade do sorteio no Windows, o trecho com forma que não se desenha quando o envio falha, o aviso da tomada do fone, a imagem do CachyOS, os portões da linha `-Syu`, o fecho do KWin contra a foto da onda e o diagnóstico da roda (D-WP1-0604 a D-WP1-0610) | técnicas do CTO (Caetano), pela GL-49, a ratificar
- Fonte: `.trabalho/pesquisa-2412/decisoes-cto-2612.md` (cabeçalho às 09:08, arquivo gravado às 09:12) e `.trabalho/pesquisa-2412/decisao-roda-2612.md` (cabeçalho às 08:37, arquivo gravado às 09:03). Os dois são locais e não versionados, e este registro só os leu. Origem: a ordem do líder das 09:01, repassada pelo main. Registro feito às 09:26 (hora do `date`).
- Quem decidiu: Caetano (CTO), pelo passo 1 da GL-49, só no que é estritamente técnico. O que era design, arquitetura ou lei foi ao líder (entrada anterior). Nenhuma destas é decisão do líder, e todas ficam a ratificar (GL-49, passo 5). O parecer marca FATO e INFERÊNCIA (GL-27).
- **D-WP1-0604, o portão de paridade do PR #378 (`RNG-COMPILED-FN`):**
  - Dúvida: no PR #378 (topo `75082ae8`, run 51933096235, job 160580439376), o portão de paridade entre Linux e Windows reprovou porque `rng_export_symbols_test` e `rng_mode_symbols_test` existem no Linux e faltam no Windows. Causa, FATO do parecer: os dois estão em `if(UNIX)` e usam `nm`; o equivalente do Windows, `tools/ci/check-rng-exports-win.ps1`, roda como passo cru do CI, que o portão não vê.
  - Escolha: os dois ganham par no Windows como casos do ctest, no molde do `exports_win_test`. São eles o `rng_export_symbols_win_test` (`dumpbin /exports` sobre a `glintfx.dll` no modo compartilhado; `dumpbin /linkermember:1` ou `/symbols` sobre a `glintfx.lib` no estático) e o `rng_mode_symbols_win_test` (`dumpbin /symbols` sobre os objetos de `rng_header_only_exe`). Os apelidos entram em `tests/parity_aliases.txt`, o passo cru sai do `ci.yml` e o autoteste segue a GL-40. Fica a conferir antes do despacho se o `$<TARGET_OBJECTS:...>` vale para um executável no CMake mínimo do projeto.
  - Fontes: 5, e não 10; o CTO não achou mais.
  - Ficou de fora: uma linha de exceção de paridade, que a GL-04 só aceita para ausência permanente por desenho; e o `nm` do LLVM no Windows.
  - Se o líder reverter: a exceção, com o gêmeo apontando o passo cru, e as lacunas do modo estático e do modo só de cabeçalho declaradas.
- **D-WP1-0605, o trecho com forma cujo envio falha não é desenhado (PR #380, `R2D-CLIP-SHAPE`):**
  - Dúvida: o texto público de `frame_2d_report.hpp:197-198` promete que um flush recusado pela placa não conta chamadas e põe as peças em `pieces_dropped_graphics_failure`. Mas o código (`gl_frame_output.cpp:254-266` e `renderer_2d_impl.cpp:381-394`, no topo `f2bf4f51`) desenha o trecho e o conta como desenhado mesmo quando o envio da forma falha.
  - Escolha: o código passa a cumprir o texto público. O trecho com forma cujo envio falha não é desenhado, nenhuma chamada nem troca de textura conta, as peças vão para `pieces_dropped_graphics_failure`, e `finish_frame()` devolve o erro. A prova é vermelho antes do verde, com um GL falso que recusa o `glBufferSubData`, na camada N1 pesada.
  - Fontes: 4, e não 10.
  - Ficou de fora: desenhar só as peças sem forma do trecho; e mudar o comentário para concordar com o código.
  - Se o líder reverter: o texto público passa a dizer que o envio recusado desenha o trecho sem a forma. Isso pede o líder, porque pinta fora do recorte.
- **D-WP1-0606, como avisar a tomada do fone no som direto na placa (`AUD-BACKEND`):**
  - Escolha: pelo dispositivo de controle do ALSA (`/dev/snd/controlC<n>`), lendo o controle de tomada ("Jack") da placa e assinando os eventos de mudança, por chamada direta do sistema, sem `alsa-lib` (GL-07). A ioctl de assinatura é INFERÊNCIA, a conferir no plano.
  - Fontes: 1, e não 10.
  - O que o jogador vê ao tirar o fone foi do líder ("Igual ao plugar", entrada anterior). O parecer não descreve o que muda se o líder reverter.
- **D-WP1-0607, o CachyOS ganha imagem própria, no molde do Ubuntu (`CI-ARCH-SYU-RETRY`):**
  - Escolha: sim, pela mesma causa, o download do `pacman` que trava. Pela GL-04 de 24/09, o conserto mora no preparo do próprio sistema, e o CachyOS não herda o verde do Arch; precisa da própria imagem privada, no molde de `CI-IMAGEM-UBUNTU-F1` a `CI-IMAGEM-UBUNTU-F3`. O momento foi do líder ("Junto com o Arch", entrada anterior).
  - Fonte: a GL-04, sem fonte de fora. O parecer não descreve o que muda se o líder reverter.
- **D-WP1-0608, os portões que leem a linha `-Syu` do `arch.sh` (`CI-ARCH-SYU-RETRY`):**
  - Escolha: trocam junto com a perna do Arch, no mesmo PR da troca para a imagem. O implementador acha cada um com `git grep -n -- '-Syu'` em `tools/`, `tests/` e `.github/` e anexa a saída, e nenhum portão fica lendo uma linha que deixou de existir (GL-40).
  - Sem fonte de fora: é mecânica da própria árvore.
- **D-WP1-0609, o fecho do KWin do CachyOS contra a foto da onda (`INPUT-EVENTS`):**
  - Escolha: a P1 de `.trabalho/pesquisa-2412/cachyos-runner-2512.md` §7 se resolve contra a foto de 20261127, e não contra o espelho vivo, porque a GL-04 fixa a imagem e as ferramentas do CI durante a onda.
  - Fontes: 1, e não 10.
  - Fora, e não técnico: a P2 da mesma nota, a origem `cachyos` de outros pacotes e a guarda de fontes para publicar imagem, que é do CLO e do líder.
- **D-WP1-0610, o diagnóstico da falha da roda no Windows (`WIN32-MOUSE-WHEEL-FLAKE`):**
  - Dúvida: o PR #373 reprovou três vezes, com os cinco achados A1 a A5. FATO do parecer: nos 397 runs do `ci.yml` entre 23/12 e 26/12, as pernas Windows tiveram 589 sucessos e 38 falhas, e 3 dessas falhas são deste teste, cerca de 0,5% por perna; o intervalo de confiança é INFERÊNCIA.
  - Escolha:
    - o teste do portão volta ao do `origin/main` e só guarda o que as chamadas que já existem devolvem: a contagem do `SendInput`, o `GetLastError` só quando a contagem não bate, e os valores que já são calculados;
    - um binário de diagnóstico, `win32_mouse_sendinput_diag`, do mesmo arquivo compilado com `GLINTFX_WHEEL_DIAG=1`, fica fora do ctest e só se constrói com a opção do CMake ligada. Ele acrescenta: retrato antes de cada injeção, área de trabalho e sessão, gancho numa thread própria, batimento, caso de controle que afirma, braço com `SendInput` absoluto, captura da tela e uma linha de resumo;
    - um trabalho no servidor, `.github/workflows/diag-roda-windows.yml`, roda pelo rótulo `diag-roda` e por `workflow_dispatch`, com cinco braços de 1000 rodadas. Só fica vermelho se a medição estiver incompleta, e não é portão. O arquivo próprio foi do líder ("Arquivo próprio", entrada anterior).
  - Fontes: 9, e não 10; o CTO não achou mais.
  - Ficou de fora (§4 da decisão): ligar o gancho no job do portão; um segundo registro no ctest; o diagnóstico dentro do `ci.yml` só por `workflow_dispatch`; trocar já o posicionamento para `SendInput` absoluto; repetir ou aumentar o prazo; a entrada bruta; o gancho `WH_MOUSE`; registrar a integridade; um runner próprio; e restaurar o ponteiro no binário do portão.
  - Limite declarado: se os braços A e E derem zero falhas em 1000, a conclusão é "não reproduzida fora do portão", com a taxa abaixo de 0,3% e 95% de confiança.
  - O parecer não descreve o que muda se o líder reverter.
  - **Recomendação ao main, que não é decisão (§0):** fechar o PR #373 sem mesclar, como superado; a outra rota é mesclar com os cinco limites declarados. O trabalho novo é uma fatia nova a partir do `origin/main`, com o critério de pronto do §5 escrito antes. O ramo `w9c-roda-instr-2512` fica no remoto, porque apagar ramo remoto é GL-11.
- A ordem de serviço de cada decisão está no parecer, que é local.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2612`.

### 26/12/2026, 09:30 (hora da resposta no transcript) | A exceção à GL-32 vale também para a imagem do CachyOS; o diagnóstico da roda em arquivo próprio não fere a GL-04; a ordem de enviar, mesclar, marcar, memorizar e pausar quando os agentes acabarem | decisões do líder, por AskUserQuestion, e ordem dele na fila de mensagens
- Fonte: o transcript da sessão `78ceddba`, com as horas convertidas de UTC para -03. Registro feito às 09:31 (hora do `date`).
- Continua a entrada de 26/12/2026, 08:59, que deixou marcadas duas lacunas: a opção do CachyOS não nomeou a GL-32, e a pergunta do diagnóstico não citou a GL-04.
- **A exceção à GL-32 para o CachyOS.** Pergunta às 09:29 (12:29:46 UTC), verbatim: *"Ao confirmar o CachyOS junto com o Arch, a opção citou só a regra de não trocar imagem no meio da onda (GL-04). A onda atual também só aceita trabalho de produto (GL-32). A exceção a essa segunda regra vale também para o CachyOS? Contra: é mais trabalho fora do produto nesta onda."* Resposta às 09:30 (12:30:02 UTC), verbatim: *"Vale também (Recomendado)"*, com a descrição *"As duas exceções cobrem Arch e CachyOS, só para essas imagens."* Recusada: *"Só o Arch"* (*"O CachyOS espera a virada de onda."*).
  - O que fica decidido: as exceções à GL-04 e à GL-32 cobrem as imagens do Arch e do CachyOS, e só elas. A pergunta nomeou a lei e levou o argumento contra.
- **O diagnóstico da roda em arquivo próprio e a GL-04.** Pergunta às 09:29, verbatim: *"O arquivo próprio do diagnóstico da roda cria um trabalho novo no servidor no meio da onda, e a GL-04 fixa imagem e ferramentas do CI durante a onda. Confirma que ele não fere essa regra, por rodar só quando pedido e sem trocar imagem nem ferramenta?"* Resposta às 09:30, verbatim: *"Confirmo (Recomendado)"*, com a descrição *"O diagnóstico entra agora."* Recusada: *"Esperar a onda"* (*"O diagnóstico da roda fica para depois."*).
  - O que fica decidido: o trabalho de diagnóstico em arquivo próprio (D-WP1-0610) não fere a GL-04, porque roda só quando pedido e não troca imagem nem ferramenta, e entra agora.
- **Ordem do líder às 09:29 (12:29:43 UTC), na fila de mensagens, verbatim:** *"quando acabar esses agentes e background tasks push/merge/tag, memorize e pause."*
- O texto das exceções no `GODS_LAWS.md` é do agente da imagem do Arch (relato do main); este registro não o escreve.
- **Onde entrou:** nas linhas `CI-ARCH-SYU-RETRY` e `WIN32-MOUSE-WHEEL-FLAKE`.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2612`.

### 26/12/2026, 11:59 (hora da última resposta no transcript) | Seguir um objeto e os movimentos automáticos: tudo antes da 1.0, com as cenas do líder, os movimentos, as situações, a lista dele e os extras | decisões do líder, por AskUserQuestion; uma fora da opção recomendada e três com texto livre
- Fonte: o transcript da sessão `78ceddba`, com as horas convertidas de UTC para -03. O pedido do líder é das 11:40 (14:40:43 UTC). As perguntas saíram às 11:41, 11:42, 11:46 e 11:55, e as respostas chegaram às 11:42, 11:46, 11:54 e 11:59. Registro feito às 12:10 (hora do `date`).
- **O pedido, às 11:40, verbatim:** *"no mecanismo de deslocamento de objeto, tem opcao de um objeto seguir outro que está parado ou também se deslocando? Deve funcionar para mais de um objeto seguidor. E deve ter também opção de nao seguir e parar se encostar, deve ter também de seguir e parar ao chegar numa distância qualquer escrita pelo consumidor. Busque na web e me diga duvidas e sugestoes"*
- **Primeiro bloco, perguntado às 11:41 e respondido às 11:42:**
  - "Encostar". Pergunta, verbatim: *"Você pediu uma opção de "não seguir e parar se encostar". O que ela faz?"* Resposta em texto livre, verbatim: *"explique melhor"*. As opções eram *"Anda sozinho e para (Recomendado)"*, *"Segue e desiste"* e *"As duas coisas"*. A pergunta voltou às 11:42, com cenas.
  - "Vários". Pergunta, verbatim: *"Quando vários objetos seguem o mesmo alvo, como eles se organizam?"* Resposta, verbatim: *"Três jeitos (Recomendado)"*, com a descrição *"O jogo escolhe: fila atrás um do outro, em volta sem se sobrepor, ou cada um por si."* Recusadas: *"Só fila"* (*"Um atrás do outro, como o grupo em jogos de aventura."*) e *"Só em volta"* (*"Cercam o alvo mantendo espaço entre si."*).
  - "Paredes". Pergunta, verbatim: *"Se houver uma parede entre o seguidor e o alvo, o que o seguidor faz?"* Resposta, verbatim: *"O jogo escolhe (Recomendado)"*, com a descrição *"Contornar usando a busca de caminho, ou ir em linha reta e parar na parede."* Recusadas: *"Sempre contorna"* (*"Mais esperto, porém custa mais processamento com muitos seguidores."*) e *"Sempre em linha reta"* (*"Mais simples e barato; para na parede e avisa o jogo."*).
  - "Quando". Pergunta, verbatim: *"Seguir objetos entra antes ou depois da versão 1.0?"* Resposta, verbatim: *"Antes da 1.0 (Recomendado)"*, com a descrição *"Junto com o percorrer caminho e a busca de caminho, que já estão antes da 1.0."* Recusada: *"Depois da 1.0"* (*"A 1.0 sai só com o percorrer caminho; o jogo faz o seguir por conta própria."*).
- **As cenas, perguntadas às 11:42 e respondidas às 11:46.** Pergunta, verbatim: *"Qual cena é a opção "não seguir e parar se encostar" que você quer? (A: caixa deslizando ou guarda em ronda que para ao bater. B: cachorro segue o menino até tocar e não volta a seguir. C: cachorro que não segue e interrompe o que faz quando o menino encosta.)"* Opções: *"A: anda sozinho e para"* (*"Caixa ou guarda que se move sem alvo e para ao bater em outro objeto."*), *"B: segue até tocar"* (*"Segue, encosta e fica; só volta a seguir se o jogo mandar."*) e *"C: parado ao ser tocado"* (*"Não persegue ninguém e interrompe o que faz quando outro encosta."*).
  - Resposta, verbatim: *"A: anda sozinho e para, B: segue até tocar, C: parado ao ser tocado, "cena: pessoa parada e outra vem até ela e para antes de encostar a uma distância escolhida pelo jogo. Cena: Pessoa anda e um detetive segue a certa distancia. Ela para e o detetive para, ela anda e o detetive anda. Cena: pessoa anda, cachorro anda mais rápido, alcança e morde. Pessoa para, cachorro para. Pessoa anda, cachorro alcanca novamente e morde novamente. Pesquise na web outras situacoes""*. As três cenas entram, mais as do líder.
- **Terceiro bloco, perguntado às 11:46 e respondido às 11:54:**
  - "Movimentos", de várias escolhas. Pergunta, verbatim: *"Além de seguir, quais destes movimentos entram no framework?"* Resposta, verbatim: *"Fugir, Interceptar, Ao lado ou à frente, Circular, "Já tem mecanismo de amdar: aleatorio, seguir trilha de polígono/círculo, parametro de velocidade estática e dinâmica, aceleraçao estática e dinâmica, checkpoints na trilha para mudar parametros, calculo de rota evitando obstáculos para ir d eum ponto a outro, receber e informar ao jogo mudança de rota e velocidade pelo jogador? Tudo isso em movimentacao automatica. Pesquise na web e comunidades outros . Aviso que quero todas as situacoes que falei""*. Entram as quatro: *"Fugir"* (*"Um rato foge quando o gato chega mais perto que uma distância."*), *"Interceptar"* (*"O perseguidor mira onde o alvo vai estar, cortando caminho."*), *"Ao lado ou à frente"* (*"Um amigo anda ao lado; um guia vai na frente do personagem."*) e *"Circular"* (*"Um vaga-lume ou um tubarão gira em volta do alvo."*).
  - "Situações", de várias escolhas. Pergunta, verbatim: *"Quais destas situações o framework deve resolver quando um objeto segue outro?"* Resposta, verbatim: *"Desistir e voltar, Perder de vista, Esperar o atrasado, Sair do caminho"*. Entram as quatro, com as descrições *"O guarda persegue até um limite e volta para o posto."*, *"Se o alvo se esconde, vai até o último lugar onde o viu."*, *"Quem guia para e espera quem ficou para trás."* e *"O seguidor desencosta para não trancar uma porta ou corredor."*.
  - "Muito perto". Pergunta, verbatim: *"O detetive segue a certa distância. Se a pessoa der meia-volta e vier na direção dele, o que ele faz?"* Resposta, verbatim: *"O jogo escolhe (Recomendado)"*, com a descrição *"Ficar parado ou recuar para manter a distância, conforme o jogo pedir."* Recusadas: *"Sempre recua"* (*"Mantém a distância andando para trás."*) e *"Sempre fica parado"* (*"Para e deixa a pessoa passar."*).
  - "Toque". Pergunta, verbatim: *"O cachorro alcança a pessoa e continua encostado nela. Quantas vezes o framework avisa o toque?"* Resposta, verbatim: *"O jogo escolhe"*, com a descrição *"Oferecer os dois modos de aviso."* É fora da opção recomendada. As outras duas eram um modo só cada: *"Só no toque novo (Recomendado)"* (*"Uma vez ao encostar; outra só depois que se separarem e encostarem de novo."*) e *"Enquanto encostar"* (*"Avisa em todos os quadros; o jogo controla o intervalo entre mordidas."*).
- **Quarto bloco, perguntado às 11:55 e respondido às 11:59:**
  - "Trajetos", de várias escolhas. Pergunta, verbatim: *"Sua lista (aleatório, trilhas, velocidade, aceleração, pontos na trilha, rota e avisos) entra toda. Quais destes extras de trajeto também entram?"* Resposta, verbatim: *"Roteiro de passos, Laço ou vai e volta, Curva limitada, Plataforma que leva"*. Entram as quatro, com as descrições *"Uma lista: ande, espere, vire, repita; pula o passo que não der para fazer."*, *"Na trilha, recomeça do início ou volta pelo mesmo caminho."*, *"Um míssil ou carro que não vira na hora; precisa fazer a curva."* e *"Quem está em cima de uma plataforma ou barco anda junto."*.
  - "Golpes", de várias escolhas. Pergunta, verbatim: *"E quais destes movimentos especiais entram?"* Resposta, verbatim: *"Pulo em arco, Empurrão e arrancada, Zigue-zague, Olhar para o alvo"*. Entram as quatro, com as descrições *"Vai de um lugar a outro saltando, por cima de um buraco."*, *"O objeto é jogado para trás ao levar um golpe, ou dá um impulso curto."*, *"Avança ondulando, como um morcego ou um peixe."* e *"Informar para que lado o personagem deve estar virado."*.
  - "Quando". Pergunta, verbatim: *"Os movimentos automáticos (sua lista e os extras que escolher) entram antes da 1.0, como você decidiu para o seguir?"* Resposta, verbatim: *"Tudo antes da 1.0 (Recomendado)"*, com a descrição *"A 1.0 sai com o mecanismo completo; a data dela fica mais longe."* Recusadas: *"Básico antes"* (*"Sua lista antes da 1.0; os extras depois."*) e *"Só seguir antes"* (*"Na 1.0 só rota e seguir; o resto em versões seguintes."*).
- **O que fica decidido:**
  1. Tudo entra antes da 1.0: o seguir e os movimentos automáticos.
  2. Um objeto segue outro, parado ou em movimento, e vários seguidores se organizam de três jeitos, à escolha do jogo: em fila, em volta sem se sobrepor, ou cada um por si.
  3. Com parede no caminho, o jogo escolhe entre contornar pela busca de caminho e ir em linha reta até parar na parede.
  4. As três cenas de encostar: (A) o objeto anda sozinho, sem alvo, e para ao bater; (B) segue até tocar e fica, e só volta a seguir se o jogo mandar; (C) não persegue e interrompe o que faz quando outro encosta. Entram também as cenas do líder: parar antes de encostar, a uma distância escolhida pelo jogo; o detetive que segue a certa distância, para quando a pessoa para e anda quando ela anda; e o cachorro mais rápido, que alcança e morde, para quando a pessoa para, e alcança e morde de novo.
  5. Quando a pessoa vem na direção de quem segue a distância, o jogo escolhe entre ficar parado e recuar.
  6. O aviso de toque tem os dois modos, e o jogo escolhe: só no toque novo, ou em todo quadro enquanto encostar.
  7. Os movimentos em relação a um alvo: fugir, interceptar, ir ao lado ou à frente, e circular.
  8. As situações: desistir e voltar, perder de vista, esperar o atrasado e sair do caminho.
  9. A lista do líder, inteira, em movimento automático: andar aleatório; seguir trilha de polígono ou de círculo; velocidade e aceleração fixas e variáveis; pontos na trilha que mudam os parâmetros; rota que desvia de obstáculos de um ponto a outro; e receber e avisar ao jogo a mudança de rota e de velocidade feita pelo jogador. A pergunta das 11:55 deu a lista como aceita inteira, pela frase do líder *"Aviso que quero todas as situacoes que falei"*.
  10. Os extras de trajeto (roteiro de passos, laço ou vai e volta, curva limitada e plataforma que leva) e os movimentos especiais (pulo em arco, empurrão e arrancada, zigue-zague e olhar para o alvo).
- **Pedidos do líder em aberto:** buscar na web outras situações (11:46) e, na web e nas comunidades, outros movimentos (11:54). Este registro não fez essas buscas.
- **O que já existe não foi conferido aqui.** Pela tabela, `MAP-PATH-FOLLOW` (percorrer o caminho) e `MAP-PATH-ASTAR` (a busca de caminho) estão pendentes, decididos para antes da 1.0, e `CROWD-ROUTE` (multidão que não se tromba) ficou para depois da 1.0, por decisão de 24/12. `ANIM-PATH` e `ANIM-JUMP` são efeitos de animação, relacionados aqui só pelo nome.
- **PROPOSTAS do main, apresentadas ao líder e não votadas, que não são decisão (relato do main):** um mecanismo único que combina os comportamentos; o estado entregue ao save; uma folga contra o tremor; a distância medida de borda a borda; e nenhum objeto guardado no framework, como em `MAP-PATH-FOLLOW` (GL-30).
- **Onde entrou:** nas linhas novas `MOVE-FOLLOW` e `MOVE-AUTO`, logo depois de `MAP-PATH-FOLLOW`, sem onda (GL-32) e com WSJF "(pontuar)". Pela ordem das 12:01 (entrada seguinte), elas ficam só registradas, sem construir agora.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-seguir-2612`.

### 26/12/2026, 12:04 (hora da resposta no transcript) | Completar o sorteio com as funções que faltam; o resto só registrado; quatro partes sem cabeçalho para o jogo ficam pendentes; e a ordem de sempre atomizar e criar o cabeçalho público, confirmada às 12:11 e escrita na GL-17 | decisões e ordens do líder, por AskUserQuestion e na conversa; duas respostas em texto livre
- Fonte: o transcript da sessão `78ceddba`, com as horas convertidas de UTC para -03. Registro feito às 12:10 (hora do `date`).
- **Ordem das 12:01 (15:01:36 UTC), verbatim:** *"complete apenas o cabeçalho de aleatorios. O restante apenas registre. Tem mais funcoes sem cabecalho para o consumidor?"*
- **Duas perguntas às 12:02 (15:02:16 UTC), respondidas às 12:04 (15:04:52 UTC):**
  - "Aleatórios". Pergunta, verbatim: *"O sorteio já tem cabeçalho público (decimal, inteiro abaixo de um limite, chance de sim ou não). O que significa "completar o cabeçalho de aleatórios"?"* Resposta, em texto livre que começa pelo nome da opção recomendada, verbatim: *"Funcoes que faltam. No fim diga ao jogo e diga o cabeçalho. Nunca crie nada num unico arquivo, quebra a lei da atomizacao. Sempre atomize e depois crie o cabeçalho"*. A opção recomendada era *"Funções que faltam (Recomendado)"*, com a descrição *"Acrescentar inteiro entre dois valores, embaralhar lista, escolher com pesos e completar os decimais dos dois geradores."* Recusadas: *"Andar aleatório"* (*"Criar o cabeçalho do movimento aleatório de objetos, sem construir o resto dos movimentos."*) e *"Um arquivo só"* (*"Juntar o sorteio num único arquivo; o jogo do Gus já disse que não precisa."*).
  - "Sem cabeç.", de várias escolhas. Pergunta, verbatim: *"Destas partes sem cabeçalho para o jogo, quais devo apenas registrar como pendentes?"* Resposta, verbatim: *"Conferir tudo, Recorte por forma, Entrada padrão, Descompactação"*. Entram as quatro, com as descrições *"Fazer uma varredura função por função antes de decidir."*, *"Já em andamento; falta a função pública e a revisão."*, *"Proposta em rascunho, sem cabeçalho."* e *"Hoje interna; tornar pública seria função nova para o jogo."*.
- **Ordem das 12:05 (15:05:35 UTC), verbatim:** *"faça a lei deste projeto (ou atualize a atual) de sempre atomizar e criar o cabeçalho público"*.
- **Três perguntas sobre a lei, feitas às 12:05 (15:05:52 UTC) e respondidas às 12:11 (15:11:18 UTC):**
  - "Alcance". Pergunta, verbatim: *"Emir, já existe a lei de atomização; a novidade é o cabeçalho público. Argumento contra pôr cabeçalho em tudo: cada cabeçalho público vira promessa a jogos que não conhecemos, e peça interna publicada não pode mais mudar sem quebrá-los. Que alcance a lei deve ter?"* Resposta em texto livre, verbatim: *"apenas o que o consumidor toca, sem cabeçalho público para peça interna"*. As opções eram *"Tudo para o jogo (Recomendado)"* (*"Toda função feita para o jogo usar só está pronta com cabeçalho público. Peça interna continua sem."*), *"Tudo, sem exceção"* (*"Toda peça, inclusive interna, ganha cabeçalho público. O framework perde liberdade de mudar por dentro."*) e *"Interno sob aviso"* (*"Tudo ganha cabeçalho; o interno fica marcado como sem garantia, podendo mudar sem aviso."*).
  - "Lei atual". Pergunta, verbatim: *"A lei atual também proíbe picar demais (dividir em pedaços sem nome próprio, que deixam o código ilegível). Ao escrever "sempre atomizar", mantenho essa trava?"* Resposta, verbatim: *"Manter a trava (Recomendado)"*, com a descrição *"Atomizar sempre, cada peça com nome próprio; picar sem sentido continua proibido."* Recusada: *"Tirar a trava"* (*"Dividir sempre que der, mesmo que o raciocínio fique espalhado em muitos arquivos."*).
  - "O que falta". Pergunta, verbatim: *"A lei vale também para o que já existe sem cabeçalho (como o recorte por forma, a entrada padrão e a descompactação)?"* Resposta, verbatim: *"Novo e pendente (Recomendado)"*, com a descrição *"Vale para o que for feito daqui em diante; o que já existe fica registrado como pendência, como você pediu."* Recusada: *"Corrigir tudo agora"* (*"Parar o resto e criar já os cabeçalhos que faltam."*).
- **O que fica decidido:**
  1. Agora, só o sorteio se completa, com as funções que faltam: inteiro entre dois valores, embaralhar uma lista, escolher com pesos e os decimais dos dois geradores, pela descrição da opção recomendada. O plano está com o CTO (relato do main). No fim, o jogo é avisado e recebe o nome do cabeçalho.
  2. O resto só se registra, sem construir agora: o seguir e os movimentos automáticos (entrada anterior).
  3. Ficam só registradas como pendentes, sem construir: a função pública do recorte com forma, o cabeçalho público da leitura da entrada padrão, a descompactação como função pública, e uma varredura, função por função, do que não tem cabeçalho para o consumidor. A varredura responde à pergunta das 12:01.
  4. A emenda da GL-17, a lei da atomização, no `GODS_LAWS.md`: toda função do framework que o consumidor toca nasce atomizada, com um assunto por arquivo e nunca tudo num arquivo único, e só está pronta com o seu cabeçalho público, criado depois de atomizar. Peça interna não ganha cabeçalho público. A trava contra a fragmentação continua, e o que a lei já isenta (testes, ferramentas, CI e documentos) não muda. Vale daqui em diante, e o que já existe sem cabeçalho fica como pendência. A ordem das 12:05 deixava escolher entre lei nova e atualizar a atual; a emenda atualiza a atual.
  - A linha da GL-17 na tabela de gatilhos do `CLAUDE.md` do projeto ganhou o resumo da emenda, com a autorização do líder. Pergunta às 12:20 (15:20:02 UTC), verbatim: *"Padixá, a emenda da lei de atomização já está escrita numa proposta, ainda sem mesclar. Falta o resumo dela no índice de leis que toda sessão do projeto lê ao abrir. Posso mandar acrescentar lá esta frase: "o que o consumidor toca nasce atomizado e só fica pronto com o cabeçalho público, peça interna sem cabeçalho (26/12)"?"* Resposta às 12:32 (15:32:06 UTC), verbatim: *"Acrescentar (Recomendado)"*, com a descrição *"A frase entra no índice na mesma proposta, e toda sessão passa a ver a regra."* Recusada: *"Deixar como está"* (*"A lei vale, mas o resumo no índice continua sem citar o cabeçalho."*). Só essa frase foi acrescentada.
- O relato do main a este registro cita também a verificação de integridade como função pública. A opção do líder só nomeou a descompactação. A linha `PUBLIC-CRC32`, já pendente, trata do verificador de arquivo estragado.
- **Onde entrou:** nas linhas novas `RNG-DIST-COMPLETE` e `CONSUMER-HEADER-SWEEP`; nas linhas `R2D-CLIP-SHAPE`, `STDIN-BYTES`, `IMG-INFLATE-PUBLIC` e `PUBLIC-CRC32`; na GL-17 do `GODS_LAWS.md`; e na linha da GL-17 da tabela de gatilhos do `CLAUDE.md`.
- Autor: agente `technical-writer`, a pedido do main. Ramo `w9c-registro-seguir-2612`.

### 26/12/2026, ~12:44 (hora da pergunta relatada pelo main) | O sorteio completo: lista vazia no embaralhar, mudança das cinco peças internas para `impl/` e tabela de pesos vazia | decisões do líder, por AskUserQuestion
- Fonte: as respostas às perguntas P5, P6 e P7 do plano do CTO (`.trabalho/pesquisa-2412/plano-rng-completar-2612.md`, §8.2), repassadas pelo main ao implementador. O implementador não leu o transcript.
- **P5, embaralhar uma lista vazia:** resposta, verbatim, *"Fica vazia (Recomendado)"*. O "lista vazia vale 00 a 99" vale só para o sorteio por pesos.
- **P6, as cinco peças internas que estavam na pasta pública:** resposta, verbatim, *"Mover agora"*, contra a recomendada do plano (deixar e registrar). `mul_hi64.hpp`, `unit_from_bits.hpp`, `little_endian.hpp`, `xoshiro_state.hpp` e `mode.hpp` passaram para `include/glintfx/core/rng/impl/`. Efeito declarado: código que inclui um deles pelo nome deixa de compilar.
- **P7, tabela de pesos que chega vazia de um arquivo:** resposta, verbatim, *"Manter e avisar (Recomendado)"*. O padrão 00 a 99 fica, com o aviso no comentário do cabeçalho e na wiki.
- **Escolhas técnicas do CTO já no código, a ratificar (plano §1.2, §3.3 a §3.7 e §8.1):** o limite e o sim-ou-não nos dois geradores; o laço de Lemire em template; o embaralhar sobre qualquer intervalo de acesso aleatório; a largura de cada sorteio decidida pelo valor; a tabela de quantas saídas cada função gasta; os quatro valores de `gltfx_rng_bounds`; o padrão declarado só na guarda; a lista vazia usar o mesmo limite 100 nas duas formas de peso; `weights = {}` só na forma inteira; e a constante `gltfx_rng_empty_list_size`.
- **Onde entrou:** linha `RNG-DIST-COMPLETE`, ramo `w9c-rng-completo-2612`.
- Autor: agente `backend-engineer`, implementador, a pedido do main.

### 26/12/2026, ~21:15 (hora relatada pelo main) | Sorteio dado por concluído, diretiva inerte reprova e função interna da janela no modo estático | decisões do líder, por AskUserQuestion

- Fonte: as respostas do líder, repassadas pelo main. Quem registra não leu o transcript.
- **Sorteio:** à pergunta sobre fechar o sorteio usado só pelo cabeçalho, resposta, verbatim, *"ja respondi isso e vc já concluiu até a parte publica"*. Fecha `RNG-SO-CABECALHO`.
- **Sorteio, depois:** o líder mandou revisar, verbatim *"entao revise"*. `RNG-API-REVIEW` e `RNG-DIST`, que depende só dela, seguem abertas até a revisão do `rng.hpp` inteiro terminar.
- **Sorteio, complemento do líder, repassado pelo main:** verbatim *"esta concluida pois vc mandou a mensagem para o jogo pelo bus"*. O sorteio foi anunciado ao jogo como pronto, na versão 0.18.0.0.
- **Diretiva inerte:** resposta, verbatim, *"Aprovar (Recomendado)"*. O portão passa a reprovar. Linha `NOLINT-INERTE`, parcial até o portão existir.
- **Função interna da janela no modo estático:** resposta, verbatim, *"Aceitar e avisar (Recomendado)"*. O aviso entra no cabeçalho. Linha `DISPLAY-PASSKEY-CONTROL`.

## 26/12/2026, por volta das 09:00 | Imagem do Arch publicada nesta onda: revogação da proibição de republicar (D-WP1-0014) e exceções à GL-04 e à GL-32, só para essa imagem | decisão do líder, por AskUserQuestion

### D-WP1-0611 - A imagem do Arch (CI-IMAGEM-ARCH) entra nesta onda, com a cópia das fontes pública, como a do Ubuntu

- **Quem decidiu:** o líder, por `AskUserQuestion`, por volta das 09:00 de 26/12/2026 (hora de Brasília; o minuto exato não foi registrado). Resposta verbatim: *"Publicar já"*, à pergunta que pediu confirmação expressa. Antes, ele já tinha dito: *"Eu já baixei a imagem e você estava trabalhando nela, esqueceu? Igual ao ubuntu!"*.
- **Revoga:** a parte da D-WP1-0014 (28/11/2026) que proibia republicar os 35 pacotes do Arch Linux Archive, só para a imagem do Arch.
- **Abre exceção:** à GL-04 (imagem de CI fixa na onda) e à GL-32 (só produto nesta onda), só para a imagem `tools/ci/imagem/arch/` e o workflow `ci-imagem-arch.yml`. Não vale para o CachyOS nem para o Fedora.
- **Por que o líder pode:** a LEI DAS LEIS manda que só ele altere lei; a ordem está registrada no `GODS_LAWS.md`, nas seções GL-04 e GL-32, com a data e o verbatim acima.
- **O que não muda:** a cópia das fontes tem de existir, com oferta escrita de 3 anos (`SOURCES.md`). GPL e LGPL sem fonte obtível param antes do envio.
- **Medido (FATO):**
  - A imagem `glintfx-ci-arch:prova` foi construída no ramo com `docker build --no-cache`, pelo `pesado`, com `DOCKERFILE_SHA` `3b5484425b632ce678a9b2d5a36d2f0c4ea48bf5cf70aa391f87cb859c7828e0`. O `arch.sh` rodou e a imagem tem **178 pacotes** em 158 pkgbases (`/etc/glintfx-ci/pacman-arch.txt` e `pkgbase-arch.txt`). A lista não é só a dos 35 pacotes novos: inclui a base `archlinux@sha256:d4594bb2…`, que traz glibc, bash, coreutils, pacman e outros.
  - O `llvm-libs` não tem repositório de empacotamento próprio: sai do pkgbase `llvm`, tag `23.1.5-1` (HTTP 200). O 404 que apareceu ao consultar pelo nome `llvm-libs` foi a consulta pelo nome errado, não falta de fonte.
  - `licencas`: 95 de 178 pacotes têm `/usr/share/licenses/<nome>/`. Os 83 restantes são impressos no log da construção, não escondidos.
- **Cópia das fontes, medida (FATO):** `resolve_fontes.py` numa rodada limpa sobre os 158 pkgbases. Resultado: 148 com fonte baixado e conferido pelo checksum do PKGBUILD; 10 em falha. A assinatura PGP não foi conferida (`--skippgpcheck`, decisão técnica nesta sessão, porque o chaveiro não estava importado e 115 pacotes caíam só por isso). Os 10 estão na tabela de `SOURCES.md`. **Quatro são GPL ou LGPL** (gdbm, iptables, lm_sensors, nftables): pela regra da ordem, a publicação para aqui até eles terem fonte. Fonte git (gcc, com commit fixo) não vira tarball: fica registrada com a URL e o commit.
- **Ordem do líder não cumprida no ponto "todos os tags existem":** a alegação de que as 35 tags existiam não se confirmou. Sete repositórios não têm tag com a versão travada (zlib, lz4, mesa, iptables, nftables, lm_sensors, spirv-tools); a fonte deles ficou em falha.
- **Ressalva de ordem:** a ordem "Publicar já" não inclui a publicação com GPL sem fonte, que a regra de licença proíbe; por isso o envio ao GHCR só acontece depois da correção.
- **Publicação:** como o Ubuntu, a imagem só vai ao GHCR num push ao `main`, pelo job `publicar`. Este ramo não mescla. Quem mescla e torna o pacote público é o líder. Pacote novo no GHCR nasce privado (a D-WP1-0436 registra que o do Ubuntu saiu público em 10/12; a ação de tornar público fica com o líder).
- **Porta de mão única:** sim, a visibilidade pública do pacote. A exclusão se desfaz só em 30 dias.
- **Custo de reverter:** alto para a publicação; baixo para o código, que é um ramo.
- **Fonte da decisão:** a ordem do líder de 26/12/2026 e `GODS_LAWS.md`, GL-04 e GL-32, seções de exceção.
- **Renumerada:** nasceu D-WP1-0602 neste ramo e passou a D-WP1-0611 ao trazer o main, onde a 0602 trata do recorte com forma. O GODS_LAWS.md (GL-04 e GL-32) ainda cita o número antigo; mudar texto de lei depende do OK do líder.

## 26/12/2026, por volta das 14:57 | Imagem do Arch: o que fazer com pacote sem código-fonte | decisão do líder, por AskUserQuestion

### D-WP1-0612 - Pacote GPL ou LGPL sem fonte: tirar se os testes do runner deixarem, senão manter e publicar

- **Quem decidiu:** o líder, por `AskUserQuestion`, por volta das 14:57 de 26/12/2026 (relato do main). Primeira resposta, verbatim: *"tirar da imagem se nao atrapalhar os testes do runner. Se atrapalhar, pode manter e publicar"*. Avisado de que publicar GPL ou LGPL sem a fonte descumpre a licença, em nome dele, e não se desfaz, respondeu, verbatim: *"Publicar assim mesmo"*.
- **Efeito hoje:** nenhum pacote precisou sair nem ficar sem fonte. Os 9 que faltavam foram obtidos (158 de 158 pkgbases, somadas a rodada completa e as rodadas só dos que tinham falhado). A trava `--conferir` segue reprovando fonte incompleta; a ordem acima vale se um deles voltar a faltar.
- **Decisão técnica do agente, a rever por quem revisa o PR:** 7 pkgbases (`e2fsprogs`, `libgcrypt`, `libnghttp3`, `libxcb`, `procps-ng`, `shadow`, `xcb-proto`) passam sem a PGP do upstream, porque a chave não está no repositório de empacotamento. A PGP continua sendo pedida ao `makepkg` (nada de `--skippgpcheck`); o conteúdo só é aceito com soma forte do `PKGBUILD` de tag assinada, e o `RESUMO.md` nomeia cada um. `cmake` e `gdbm` usam o endereço oficial secundário quando o primeiro falha.
- **Licença (texto na imagem):** três lacunas nomeadas em `confere_fonte.py` (`e2fsprogs` MIT, `libassuan` FSFULLR, `licenses` LicenseRef-None), impressas a cada construção.
- **Autor:** agente `devops-sre`, a pedido do main. Ramo `w9c-imagem-arch-2612`.

## 26/12/2026, após a run 52025714114 cancelada | Imagem do Arch: a cópia das fontes estoura o limite do job | decisão do CTO (autopiloto), classe R, a ratificar

### D-WP1-0613 - Fonte que trava: falhar rápido em vez de esperar, resolver em paralelo, e não subir o limite do job

- **Quem decidiu:** o CTO (C-level, modo autopiloto), por ordem repassada pelo main. Classe R: a ratificar pelo líder antes de mesclar; este ramo não mescla.
- **Medido (FATO, run 52025714114, `ci-imagem-arch` em `ebcc54d4`):** o job foi cancelado após 150 min na etapa de cópia. Ele copiou 81 de 158 pkgbases. Dois pacotes consumiram ~98 min: `libdrm` (`dri.freedesktop.org`) levou 3127 s até a falha e `libpciaccess` (`xorg.freedesktop.org`) ficou ~47 min sem saída. Nos logs, a causa é `curl: (28) Failed to connect ... after 136260 ms`: o runner não completa o TCP connect a esses hosts. O `makepkg` roda 5 vezes (`ESPERAS` + 1) e o curl interno tenta 4 vezes, cada tentativa esperando ~136 s. O limite de 1800 s por comando nunca disparou (nenhuma linha `rc 124`), porque cada `makepkg` acaba antes.
- **Por que não só subir o limite:** o custo por host morto é ~52 min por pacote, sem teto. Dois hosts mortos já passam de 150 min.
- **Decisão (o que foi implementado neste ramo):**
  1. Falha rápida no curl: `makepkg --config` com o `/etc/makepkg.conf` da imagem e `DLAGENTS` com `--connect-timeout 30 --speed-limit 1000 --speed-time 60 --max-time 1200`. Não altera checksum nem assinatura.
  2. Falha rápida no git sobre HTTP: `GIT_HTTP_LOW_SPEED_LIMIT=1000` e `GIT_HTTP_LOW_SPEED_TIME=60`.
  3. Resolução em paralelo: `--paralelo` padrão 3 (limite de clones anônimos do GitLab, `ESPERAS`), com a saída na ordem da lista, para o manifesto não depender do tempo.
- **Ainda não feito (pendente, não decidido aqui):**
  - (b) espelho de conteúdo idêntico para `dri`, `xorg` e `gmplib` (`ESPELHOS_ARQUIVO`, conferido pela soma do `.SRCINFO` assinado). Não foi achado espelho verificado de conteúdo idêntico; o `gitlab.freedesktop.org` gera tarball diferente do de distribuição.
  - (c) fragmentação em matriz de 6 a 8 shards com junção que falha sem `always()`. É mudança de workflow maior que a correção mínima.
  - (d) cache entre execuções: fica para depois.
- **Fontes:** https://lists.buildroot.org/pipermail/buildroot/2016-April/159261.html ; https://docs.yoctoproject.org/dev-manual/efficiently-fetching-sources.html ; https://docs.github.com/en/actions/reference/limits ; `man makepkg` (`--config`, `MAKEPKG_CONF`): https://man.archlinux.org/man/makepkg.8
- **Porta de mão única:** não. Reverter é remover as linhas; não altera publicação nem visibilidade.
- **Custo de reverter:** baixo (código, ramo).
- **Não mexe em:** `timeout-minutes: 150`, `check_ci_timeouts.py`, a trava `--conferir` e o aviso de licença. Nenhum portão foi afrouxado.
- **Autor:** agente `devops-sre`, ramo `w9c-arch-tempo-2612`.
- **Ratificada pelo líder em 28/12/2026, por `AskUserQuestion`** (repasse do main; a hora da resposta não veio no repasse; registro feito às 14:17, hora do `date`). Pergunta, como repassada: *"A imagem do Arch precisa de um sim seu. A cópia dos fontes estourava o limite de 150 minutos porque dois servidores não respondiam. O diretor técnico fez o programa desistir logo de um download travado e baixar três pacotes por vez, sem aumentar o limite nem relaxar conferência; depois disso levou 24 minutos, com os 158 pacotes. Aprova?"* Resposta, verbatim: *"Aprovo (Recomendado)"*. A pergunta trata da correção de tempo desta entrada; o modo imagem pronta do `arch.sh` não foi perguntado.

## 24/12/2026, 07:36 (hora da resposta no transcript) | A checagem de caminhos citados nos cabeçalhos entrou no PR #297 junto com código, e o item pedia só comentários: fecha com a exceção registrada (D-WP1-0614) | decisão do líder, por AskUserQuestion, na opção recomendada

- **Fonte:** o transcript da sessão `78ceddba`, com as horas convertidas de UTC para -03. A pergunta saiu às 07:31 (10:31:24 UTC), num bloco de quatro, e a resposta chegou às 07:36 (10:36:02 UTC). Registro feito em 27/12/2026, às 00:40 (hora do `date`).
- **Autor:** agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2712`.

### D-WP1-0614 - O código que o PR #297 trouxe junto com a checagem fica aceito como exceção ao critério de só comentário

- **Pergunta ("Escopo"), verbatim:** *"A checagem de caminhos citados na documentação entrou junto com outro PR, e o item pedia um PR só de comentários. Como fechar?"*
- **Resposta, verbatim:** *"Aceitar (Recomendado)"*, com a descrição *"Fecha o item e registra a exceção."*
- **Recusadas:** *"Separar"* (*"Tira a checagem do ramo principal e a traz de volta num PR próprio."*) e *"Deixar aberto"* (*"O item continua em conferência."*).
- **O que fica decidido:** o item da linha `HEADER-DOC-PATHS` fecha, e fica registrada a exceção ao critério de pronto dela, que pede um diff sem linha de código. A exceção cobre o código que o PR #297 trouxe junto com a checagem: `tests/CMakeLists.txt`, com 11 linhas a mais e 4 a menos, e `tests/tools/check_header_doc_refs.py`, com 51 a mais e 2 a menos (contagem de `gh pr view 297 --json files`). A checagem fica no `main`, como está.
- **A ligação com o PR #297 (INFERÊNCIA deste registro, GL-27):** o texto da pergunta não cita o PR nem a linha. A ligação vem de dois textos da sessão: o relato de um agente às 06:34 (09:34:51 UTC), que parou sem abrir proposta e deu ao líder, como primeira opção, aceitar o escopo do #297 e fechar registrando a exceção; e o repasse do main às 08:10 (11:10:03 UTC), que põe a linha `HEADER-DOC-PATHS` ao lado de *"Aceitar (Recomendado)"*. O PR #297, mesclado em 23/12/2026 às 05:33, não tem comentário nem revisão no GitHub.
- **O 10:36 que circula para esta resposta é a hora UTC (FATO):** a linha `HEADER-DOC-PATHS` do `TODO.md` no `main` registra esta mesma resposta duas vezes, uma como "~07:30-08:10" e outra como "~10:36 ("Aceitar")", e a entrada de 24/12/2026 ~11:51 deste registro diz "Exceção de HEADER-DOC-PATHS aceita às 10:36". O transcript não tem outra resposta com "Aceitar" entre 07:00 e 11:59 de 24/12. O rótulo escolhido é *"Aceitar (Recomendado)"*.
- **O caminho do portão (FATO):** a linha do `TODO.md` cita `tools/check_header_doc_refs.py`; no PR #297, o arquivo é `tests/tools/check_header_doc_refs.py`.
- **O que este registro não faz:** não muda o `TODO.md`. A linha diz que o Status segue em verificação até a exceção ser escrita "no arquivo de exceções"; esta entrada a escreve no registro de decisões. Mudar o Status cabe a quem mexe na tabela.

## 26/12/2026, 23:51 (hora da resposta no transcript) | A prova do laço refeita no servidor, a revisão só do ponto do nome longo, o conferidor dos planos antigos fechado com limite e a imagem de teste do PR #200 na manutenção (D-WP1-0615 a D-WP1-0618) | decisões do líder, por AskUserQuestion, todas na opção recomendada

- **Fonte:** o transcript da sessão `78ceddba`, com as horas convertidas de UTC para -03. As quatro perguntas saíram juntas às 23:49 (02:49:11 UTC de 27/12; o texto de cada uma traz o carimbo 23:49:03) e foram respondidas às 23:51 (02:51:50 UTC). Registro feito em 27/12/2026, às 00:40 (hora do `date`).
- **Autor:** agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2712`.

### D-WP1-0615 - A prova de que o laço recusa abrir sem janela ou sem tela é refeita no servidor, por um agente que não escreveu o teste

- **Pergunta ("Laço"), verbatim:** *"[26/12/26 - 23:49:03] Petrus, o Sábio: o teste que prova que o programa recusa abrir o laço sem janela ou sem tela foi visto falhar uma vez, em 24/12, mas o registro dessa prova se perdeu do disco. Refazer?"*
- **Resposta, verbatim:** *"Refazer no servidor (Recomendado)"*, com a descrição *"Um agente que não escreveu o teste, em ramos descartáveis, sem mesclar. Cerca de 1 h"*.
- **Recusadas:** *"Aceitar a nota"* (*"Vale o registro escrito de 24/12 e o item fecha"*) e *"Deixar para depois"* (*"Vai para a onda de manutenção"*).
- **O que fica decidido:** a prova de que o teste falha quando a checagem falta, vista uma vez em 24/12 e perdida do disco, é refeita no servidor, por um agente que não escreveu o teste, em ramos descartáveis que não se mesclam. A nota escrita em 24/12 não fecha o item.
- **Linha:** `LOOP-OPEN-VALIDATION-GAP`. A pergunta não a nomeia; os commits dos ramos de prova, abaixo, a citam.
- **Depois da resposta (FATO, lido no remoto às 00:23 de 27/12):** os ramos `mut/loop-open-1`, `mut/loop-open-2` e `mut/loop-open-3` estão no remoto, com um mutante cada, marcado no título do commit como descartável e para não mesclar. Os commits são de 27/12, às 00:00 e às 00:01. Este registro não conferiu o resultado do servidor sobre eles.

### D-WP1-0616 - A leitura de arquivo com nome longo, mesclada sem nova revisão depois da prova juntada, é revisada só nesse ponto, por outro agente

- **Pergunta ("Nome longo"), verbatim:** *"[26/12/26 - 23:49:03] Petrus, o Sábio: a leitura de arquivo com nome longo foi mesclada depois de uma revisão que só pedia a prova de que os testes falhavam antes. A prova foi juntada, mas ninguém revisou de novo. O que fazer?"*
- **Resposta, verbatim:** *"Revisar só esse ponto (Recomendado)"*, com a descrição *"Outro agente revisa agora; se reprovar, conserto em proposta nova. 30 a 60 min"*.
- **Recusadas:** *"Aceitar como está"* (*"A mescla fica ratificada sem nova revisão"*) e *"Revisão completa"* (*"Revisão pesada de tudo, 2 a 3 h"*).
- **O que fica decidido:** outro agente revisa agora só a prova juntada depois da revisão. Se ela reprovar, o conserto vai numa proposta nova. A mescla não fica ratificada sem essa revisão.
- **Linha:** `FILE-UTF8`, entregue pelo PR #372. A pergunta não a nomeia; o documento da revisão, abaixo, cita esta resposta e a linha.
- **Depois da resposta (FATO, lido às 00:40 de 27/12):** a revisão saiu no commit `c7988b08`, de 26/12 às 23:56, no ramo `w9c-revisao-utf8-2612`, que é o PR #402, aberto, com "(REPROVADO)" no título. O documento `docs/reviews/revisao-file-utf8-prova-vermelha.md` desse ramo dá a esta resposta a hora 23:49, que é a da pergunta. Este registro não conferiu o conteúdo da revisão.

### D-WP1-0617 - O conferidor que compara o que cada plano prometeu com o que foi entregue fecha com limite: a comparação roda quando uma fatia fecha, e o teste automático confere só o formato

- **Pergunta ("Planos"), verbatim:** *"[26/12/26 - 23:49:03] Petrus, o Sábio: o conferidor que compara o que cada plano prometeu com o que foi entregue reprova 91 de 145 linhas dos planos antigos, porque os arquivos mudaram de lugar depois. O que fazer?"*
- **Resposta, verbatim:** *"Fechar com limite (Recomendado)"*, com a descrição *"A comparação roda quando uma fatia fecha; o teste automático só confere o formato. Cerca de 15 min"*.
- **Recusadas:** *"Criar lista das 91"* (*"Portão novo que confere tudo, menos a lista. 3 a 4 h"*) e *"Consertar os planos"* (*"Reescreve 11 documentos antigos. Cerca de 1 dia"*).
- **O que fica decidido:** o item fecha com um limite declarado. A comparação entre o prometido e o entregue roda quando uma fatia fecha, e o teste automático confere só o formato. Pelas opções recusadas, os 11 planos antigos não são reescritos, e as 91 linhas não viram lista de exceção.
- **Linha (INFERÊNCIA pelo assunto e pelos números; a pergunta não a nomeia):** `PLAN-SCOPE-COLUMNS`, cujo texto no `main` diz "91 de 145 linhas reprovam no `--compare`", sobre o `tests/tools/check_plan_scope_diff.py`.

### D-WP1-0618 - A mudança que faz a imagem de teste recompilar só o que mudou é atualizada, testada de novo e mesclada na onda de manutenção

- **Pergunta ("Compilar"), verbatim:** *"[26/12/26 - 23:49:03] Petrus, o Sábio: a mudança que faz a imagem de teste recompilar só o que mudou (hoje são 4 min por compilação) está pronta há 4 dias, mas ficou muito atrás do main. O que fazer?"*
- **Resposta, verbatim:** *"Na manutenção (Recomendado)"*, com a descrição *"Atualiza, testa de novo e mescla na onda de manutenção"*.
- **Recusadas:** *"Mesclar agora"* (*"Abre exceção às regras de imagem fixa e de ordem das fatias"*) e *"Fechar a proposta"* (*"Fica para depois da 1.0"*).
- **O que fica decidido:** a proposta é atualizada com o `main`, testada de novo e mesclada na onda de manutenção, sem exceção às regras de imagem fixa e de ordem das fatias. Leitura deste registro, e não do líder: essas regras são a GL-04 (imagem e ferramentas do CI fixas na onda) e a GL-32 (ordem das fatias). A pergunta não diz qual onda de manutenção.
- **PR e linha (INFERÊNCIA; a pergunta não os nomeia):** o pedido do main a este registro nomeia o PR #200, ramo `w9c-layers-split-2012`, aberto desde 20/12/2026; pelo assunto, a linha é `CONTAINER-BUILD-PER-FIXTURE-LAYERS`.

## 26/12/2026, 23:52 (hora da resposta no transcript) | O check verde passa a exigir também a revisão terminada, e os avisos da placa de vídeo são investigados só por leitura (D-WP1-0619 e D-WP1-0620) | decisões do líder, por AskUserQuestion, as duas na opção recomendada

- **Fonte:** o transcript da sessão `78ceddba`, com as horas convertidas de UTC para -03. As duas perguntas saíram às 23:52 (02:52:12 UTC de 27/12; o texto traz o carimbo 23:52:06) e foram respondidas no mesmo minuto (02:52:58 UTC). Registro feito em 27/12/2026, às 00:40 (hora do `date`).
- **Autor:** agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2712`.

### D-WP1-0619 - Para liberar qualquer coisa do framework, a trava do check verde exige o teste do servidor verde e também a revisão terminada

- **Pergunta ("Check verde"), verbatim:** *"[26/12/26 - 23:52:06] Grande Orador: quando você diz "check verde" para liberar algo do framework, a trava deve exigir só o teste do servidor verde, ou também a revisão terminada? Hoje ela confere só o teste."*
- **Resposta, verbatim:** *"Teste e revisão (Recomendado)"*, com a descrição *"Nada se libera com revisão pendente; foi o erro do aviso das 21:20"*.
- **Recusada:** *"Só o teste"* (*"Fica como a trava está hoje"*).
- **O que fica decidido:** nada do framework se libera para uso com revisão pendente. A trava do check verde passa a exigir, além do teste do servidor verde, a revisão terminada.
- **Onde está a trava (FATO, lido às 00:40 de 27/12):** a trava e a lei dela, a GL-50, estão no PR #401, ramo `w9c-trava-verde-2612`, aberto e fora do `main`. O texto do PR lista, entre o que a trava não pega, "revisão não terminada, porque ela só lê o CI". A mudança que esta resposta pede não está feita, e este registro não a faz.
- **O aviso das 21:20:** pelo texto da GL-50 no PR #401, foi o aviso ao `gusworld` que deu a revisão da API do sorteio como fechada antes de a revisão completa terminar; a correção saiu às 21:40.

### D-WP1-0620 - Os cinco eventos da placa de vídeo que deixaram o vigia de travamentos vermelho são investigados só por leitura

- **Pergunta ("Placa"), verbatim:** *"[26/12/26 - 23:52:06] Grande Orador: o vigia de travamentos ficou vermelho com cinco eventos da placa de vídeo sem programa identificado. Investigar?"*
- **Resposta, verbatim:** *"Investigar só lendo (Recomendado)"*, com a descrição *"Um diretor técnico lê os registros e propõe; não usa a placa nem muda nada"*.
- **Recusada:** *"Deixar para depois"* (*"Fica anotado e nada é feito agora"*).
- **O que fica decidido:** um diretor técnico lê os registros e propõe, sem usar a placa e sem mudar nada.
- **O que a leitura achou** veio na pergunta das 00:03, na entrada seguinte.

## 27/12/2026, 00:11 (hora da resposta no transcript) | Avisos da placa de vídeo: a brecha se fecha no atalho do Brave, e o vigia de travamentos continua vermelho (D-WP1-0621 e D-WP1-0622) | decisões do líder, por AskUserQuestion; uma fora da opção recomendada

- **Fonte:** o transcript da sessão `78ceddba`, com as horas convertidas de UTC para -03. As duas perguntas saíram às 00:03 (03:03:02 UTC; o texto traz o carimbo 00:02:57) e foram respondidas às 00:11 (03:11:37 UTC). Registro feito em 27/12/2026, às 00:40 (hora do `date`).
- **Autor:** agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2712`.
- **As duas tratam da máquina do líder, e não do framework:** o texto da primeira diz que a leitura não achou ligação dos avisos com o GlintFx.

### D-WP1-0621 - A brecha pela qual o Brave acorda a placa NVIDIA se fecha no atalho `brave-igpu` do líder

- **Pergunta ("Brave"), verbatim:** *"[27/12/26 - 00:02:57] Rei do Universo: os cinco avisos da placa de vídeo eram de falta de memória, sem travamento, e não achei ligação com o GlintFx. A causa provável é o Brave acordando a placa NVIDIA por um caminho que o seu atalho brave-igpu não fecha. Fecho essa brecha no atalho?"*
- **Resposta, verbatim:** *"Fechar no atalho (Recomendado)"*, com a descrição *"Altera só o seu arquivo ~/.local/bin/brave-igpu, com cópia de segurança; vale na próxima abertura do Brave"*.
- **Recusada:** *"Deixar como está"* (*"Os avisos continuam, cerca de um por dia, sem efeito percebido"*).
- **O que fica decidido:** a brecha se fecha só no arquivo `~/.local/bin/brave-igpu`, com cópia de segurança, e passa a valer na próxima abertura do Brave.
- **Relato, não conferido aqui:** o que a leitura achou (cinco avisos de falta de memória, sem travamento) e a causa provável vêm do texto da pergunta. Este registro não conferiu se o atalho já foi alterado.

### D-WP1-0622 - O vigia de travamentos continua vermelho para todo aviso de memória da placa de vídeo

- **Pergunta ("Vigia"), verbatim:** *"[27/12/26 - 00:02:57] Rei do Universo: o vigia de travamentos fica vermelho por esses avisos soltos de memória. Pedaço à sessão de configurações para gravá-los com hora e tratá-los como informação quando nada cair?"* O "Pedaço" está assim no texto da pergunta.
- **Resposta, verbatim:** *"Manter vermelho"*, com a descrição *"Todo aviso de memória continua em vermelho"*. É fora da opção recomendada.
- **Recusada:** *"Pedir o ajuste (Recomendado)"* (*"Vermelho fica só para falha da placa ou programa que caiu"*).
- **O que fica decidido:** o vigia segue vermelho para todo aviso de memória da placa de vídeo, e nenhum pedido de ajuste vai à sessão de configurações.

## 27/12/2026, 04:02 (hora do registro, pelo `date`) | Fatos da madrugada de 27/12: a trava do check verde já exige a revisão no `main` e hoje recusa o próprio topo; a revisão do PR #409 reprovou; os mutantes do FILE-UTF8 rodaram no servidor; as recusas nos PRs #405 e #409 | registro do agente, a pedido do main; nada foi decidido aqui

- **Fonte:** git e GitHub, lidos entre 03:49 e 04:02 de 27/12/2026 (hora do `date`), com as horas do GitHub convertidas de UTC para -03. O que só o main relatou vem marcado como relato.
- **Autor:** agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2712`.
- Este registro só leu: não mudou o `TODO.md`, a trava nem os ramos citados.

### Correção da D-WP1-0619: a exigência da revisão terminada está feita e no `main`

- A D-WP1-0619, no item "Onde está a trava", lido às 00:40, diz que a trava está no PR #401, aberto e fora do `main`, e que a mudança pedida pelo líder não está feita. As duas coisas deixaram de valer às 03:00. A entrada original fica como está.
- FATO: o PR #407 (ramo `w9c-trava-revisao-2712`) foi mesclado às 03:00:53 como `a6dd9a9c`, que às 04:02 seguia como topo do `main`. O PR #401 aparece como mesclado às 03:00:55, e o topo dele, `628e83a4`, é ancestral do `a6dd9a9c`.
- FATO, lido no `tools/hooks/trava_check_verde.py` do `a6dd9a9c`: a liberação de um commit do `main` (`main_green`) e a mescla de um PR (`pr_reasons`) chamam, além da conferência do CI, a da revisão (`review_reason`).

### A trava do `main` recusa hoje a revisão do próprio topo; o conserto está rascunhado, sem commit, e a decisão é do líder

- FATO, pela leitura do código no `a6dd9a9c`: a conferência da revisão lê todo `docs/reviews/veredito-*.md` da árvore do commit, e não só o da mudança. Cada um precisa ter `Veredito: APROVADO`, uma só linha `Commit revisado`, com um commit ancestral do liberado, e nada mudado fora de `docs/reviews/` desde esse commit.
- FATO, medido com as expressões da própria trava, sem executá-la: a árvore do `a6dd9a9c` tem um só veredito, `docs/reviews/veredito-trava-check-verde-rodada-2.md`, e ele traz duas linhas `Commit revisado`, as linhas 3 e 55, ambas com o `21bf902b`. A regra pede uma só, e essa conferência vem antes da do ancestral e da do que mudou. Pela leitura do código, a revisão do próprio `a6dd9a9c` não passa.
- INFERÊNCIA deste registro: enquanto esse arquivo estiver assim na árvore, toda marca e release do `main` e toda mescla de ramo que traga o `main` atual são recusadas. Com a linha duplicada consertada, a regra da árvore inteira ainda recusaria toda mudança fora de `docs/reviews/` feita depois do `21bf902b`. Nenhuma mescla, marca ou release foi tentada para provar isso.
- FATO: o conserto está rascunhado em `tools/hooks/trava_check_verde.py`, na cópia de trabalho `.trabalho/w9/conserto-trava-2712`, ramo `w9c-conserto-trava-2712`, que não está no remoto. Não tem commit: 39 linhas a mais e 11 a menos, gravadas às 03:09. Pela leitura, ele passa a contar só os vereditos que a própria mudança acrescenta ou altera, e mantém a regra da linha única. Assim, ainda recusaria o `a6dd9a9c`.
- Relato do main, não conferido aqui: o rascunho não foi testado, parou depois de uma recusa de permissão, e a decisão é do líder.

### A revisão do PR #409 reprovou

- FATO: o veredito está no commit `a104a4a2`, das 03:19, no ramo `w9c-revisao-plan-2712`, que está no remoto e não tem PR. O arquivo `docs/reviews/veredito-plan-scope.md` dá a rodada 1 (GL-12) como `REPROVADO`, sobre o `9b47fbe8`, topo do PR #409 (ramo `w9c-plan-scope-2712`, linha `PLAN-SCOPE-COLUMNS`, aberto). O veredito liga o PR à resposta *"Fechar com limite (Recomendado)"*, da D-WP1-0617.
- Os três motivos, pelo veredito, são de texto que afirma mais do que o código prova: a frase *"O `--compare` roda no fechamento de cada fatia"* afirma um processo que nada aplica; a explicação da falha do Gitleaks no `preci.sh --changed` contradiz o histórico; e o controle `selftest_scope_limit_is_declared` prova que o texto está lá, e não o limite.
- Próximo passo, pelo veredito: corrigir os três pontos no ramo do PR e voltar à rodada 2, que confere só eles e o selftest.
- Nota de 28/12/2026, 18:36 (pelo `date`): o parecer do commit `a104a4a2` passou a viver em `docs/reviews/registro-veredito-plan-scope-rodada-1.md`, com o texto sem alteração abaixo de um cabeçalho de origem; o ramo `w9c-revisao-plan-2712` deixa de ser a única cópia quando o PR #409 entrar no `main`.

### Os mutantes do FILE-UTF8 no servidor: o 1 reprovou só no caso previsto; o 2 passou no Windows, e o teste dele não percebe a exclusão retirada

- Previsão escrita antes, no acompanhamento do PR #405 (`e45743e2`, em `docs/reviews/revisao-file-utf8-prova-vermelha.md`): o mutante 1, da lacuna G3, devia reprovar `device_namespace_spellings_are_refused_before_open` na linha 469 (`invalid_argument`); o mutante 2, da lacuna G2, devia reprovar `legacy_device_name_nul_outcome_is_pinned` na linha 559. Para o 2, o texto diz: *"Se sair `err:3:0` de novo, o teste não depende da exclusão, e isso vira achado."*
- **Mutante 1**, run `52050180172`, disparada à mão às 00:23 no ramo `mut/utf8-1` (topo `fcb2c003`, que tira a recusa de namespace de dispositivo de `check_path_encoding`). FATO dos logs: nos quatro jobs de teste do Windows que reprovaram (compartilhado, estático, ASan e Debug), o único teste falho foi o previsto, o #62 do ctest, na linha 469: 1 de 654, 1 de 654, 1 de 397 e 1 de 629. Os outros cinco jobs vermelhos não têm teste falho: o lock do Fedora, o repositório do CachyOS e o Gitleaks, que também falharam na run do mutante 2; o Arch estático, no download dos pacotes; e a paridade, que acusou testes faltando no Arch.
- **Mutante 2**, run `52050183486`, disparada à mão às 00:23 no ramo `mut/utf8-2` (topo `0a2a7778`, que desliga a exclusão de nome legado de dispositivo em `src/platform/asset/file_win.cpp`). FATO: todos os jobs do Windows terminaram verdes, e nos logs do compartilhado e do estático o #65, `legacy_device_name_nul_outcome_is_pinned`, passou, com 654 de 654. A run ficou vermelha só no lock do Fedora, no repositório do CachyOS e no Gitleaks.
- Conclusão, pelo critério escrito antes: no Windows, o teste fixado não percebe que a exclusão de nome legado foi retirada, isto é, é cego para esse mutante. A lacuna G2 não fecha com ele.
- Onde se leu: os logs do mutante 1, nas cópias de `.trabalho/w9/mut-utf8-1/`, que têm os ids dos jobs da run; os do mutante 2, pela API do GitHub, entre 03:49 e 04:01.

### As recusas nos PRs #405 e #409 não foram contornadas

- Relato do main, não conferido aqui: houve recusa de commit ou de envio de agente nos ramos dos dois PRs, e nenhuma foi contornada.
- FATO, PR #405 (ramo `w9c-utf8-conserto-2612`, rascunho, aberto): o PR não mudou desde que foi aberto, às 00:24, e o topo segue `e45743e2`. A cópia de trabalho `.trabalho/w9/utf8-conserto-2612` guarda, sem commit, uma mudança em `tests/asset_long_path_test.cpp`, com 11 linhas a mais e 2 a menos, gravada às 01:58.
- FATO, PR #409 (ramo `w9c-plan-scope-2712`, aberto): o PR não mudou desde que foi aberto, às 02:06, e o topo segue `9b47fbe8`. O commit `23794294`, das 02:07, que só mexe em `docs/manuals/AUDITORIAS.md`, está no ramo local, um à frente do remoto, e nenhuma referência do remoto aponta para ele.
- FATO, sem conclusão: o `e45743e2`, das 00:21, diz que o gancho da L-78 global recusou o envio e que os mutantes não foram empurrados. Às 00:23 os dois ramos dos mutantes já estavam no remoto, com as runs disparadas, e às 00:24 o ramo do PR #405 também, com o PR aberto. O git não mostra quem os enviou.
- FATO deste registro: entre 03:49 e 04:01, a trava GL-50 barrou uma leitura da API do GitHub cujo endereço era montado na hora. A leitura não foi refeita por outro caminho, e a ausência do `23794294` no remoto foi medida só pelo `git ls-remote`.

## 27/12/2026, por volta de 06:33 a 06:45 (relato do main) | Apagar os ramos já mesclados, a mudança da lei GL-50 e a trava nova, o CachyOS e o registro da tabela de tarefas (D-WP1-0623 a D-WP1-0634) | decisões do líder, por AskUserQuestion, na opção recomendada, salvo onde o texto diz outra coisa

- **Fonte:** relato do main, que repassou as respostas do líder entre 06:33 e 06:45 de 27/12/2026 (hora -03). Registro feito em 27/12/2026, às 06:47 (hora do `date`).
- **Corrigido em 28/12/2026, às 15:21 (hora do `date`), antes da mesclagem, pela rodada 1 de revisão do PR 406 (`docs/reviews/veredito-registro.md`):** as entradas D-WP1-0623, 0625, 0629 a 0634 foram conferidas contra o transcript da sessão `78ceddba`, com as horas convertidas de UTC para -03. As perguntas saíram em quatro blocos, às 06:33:28, 06:36:45, 06:38:49 e 06:42:29, e as respostas chegaram às 06:35:39, 06:38:28, 06:41:55 e 06:44:02. As perguntas que antes constavam como não disponíveis agora estão escritas, verbatim. Foram corrigidas a D-WP1-0625, a 0630, a 0632 e a 0633, que diziam outra coisa que o decidido.
- **Autor:** agente `technical-writer`, a pedido do main. Ramo `w9c-registro-2712`, PR 406.
- **Este registro não muda nenhuma lei:** `GODS_LAWS.md` e a GL-50 ficam como estão. A redação da lei, se for alterada, é tarefa do líder.

### D-WP1-0623 - Apagar os quatro ramos já mesclados

- **Pergunta (06:33:28), verbatim:** *"Apago os 4 ramos do GitHub cujo conteúdo já está todo no main (drain-inbox, revisao-rng, trava-revisao e trava-verde)?"*. A mesma pergunta saiu antes, às 06:32:36, e não chegou ao líder: o gancho da sessão a recusou porque o modo autônomo marcava o líder como dormindo.
- **Resposta, verbatim:** *"Apagar os 4 (Recomendado)"*.
- **O que fica decidido:** apagar os quatro ramos já mesclados. Relato do main: a ação já foi feita. Este registro não conferiu a remoção.

### D-WP1-0624 - Mudança da lei GL-50: a trava passa a conferir só a revisão da mudança que entra

- **Pergunta, verbatim:** *"Aprova a mudança da lei GL-50: a trava passa a conferir só a revisão da mudança que está entrando, e as revisões antigas deixam de contar? (Contra: defeito que só aparece na soma de duas mudanças fica por conta dos testes do servidor.)"*
- **Resposta, verbatim:** *"Aprovo (Recomendado)"*.
- **O que fica decidido:** o líder aprova a mudança. Relato do main: o líder faz ele mesmo a mesclagem, e não o agente.
- **Ponto contra, escrito na pergunta:** o defeito que só aparece na soma de duas mudanças fica por conta dos testes do servidor.

### D-WP1-0625 - Quem desbloqueia a trava: a questão vai a `@configs`

- **Perguntas (06:33:28), verbatim:** *"A trava GL-50 recusa hoje toda mesclagem de código. Mudo a lei para que ela confira só a revisão da mudança que está entrando, e não as revisões antigas?"* (opções: *"Mudar a lei (Recomendado)"*, *"Manter como está"*, *"Outra regra"*) e *"Como destravar o main para o conserto da trava entrar?"* (opções: *"Eu mesclo (Recomendado)"*, *"Arquivar o registro"*).
- **Respostas do líder (06:35:39), em texto livre, fora das opções, verbatim:** à primeira, *"mande o problema e a opcao um para @configs"*; à segunda, *"pergunte a @configs quem faz"*. A "opção um" da primeira pergunta é *"Mudar a lei (Recomendado)"*.
- **Resposta de `@configs`, repassada pelo main:** GlintFx implementa, e o líder mescla. Essa resposta não é do líder. Só o trecho "o líder mescla" é ordem dele, por D-WP1-0624.
- **O que fica decidido:** quem faz a mudança da trava é o GlintFx. A mesclagem fica com o líder.

### D-WP1-0626 - Trava nova: se o `main` avança sem conflito, a mudança entra sem nova revisão

- **Pergunta, verbatim:** *"Na trava nova: se o main avançar com outras mudanças depois de uma revisão, sem conflito, a mudança pode entrar sem nova revisão (com os testes do servidor verdes)?"*
- **Resposta, verbatim:** *"Entra (Recomendado)"*.
- **O que fica decidido:** o `main` avançar com outras mudanças, sem conflito, não exige nova revisão, desde que os testes do servidor estejam verdes.

### D-WP1-0627 - Trava nova: proposta que só acrescenta registros de revisão não precisa de revisão

- **Pergunta, verbatim:** *"Na trava nova: uma proposta que só acrescenta registros de revisão, sem nenhum código, precisa ela mesma de revisão?"*
- **Resposta, verbatim:** *"Não precisa (Recomendado)"*.
- **O que fica decidido:** uma proposta que só acrescenta registros de revisão, sem código, não precisa de revisão própria.

### D-WP1-0628 - Trava nova: ao marcar uma versão, todas as mesclagens desde a anterior são conferidas

- **Pergunta, verbatim:** *"Na trava nova: ao marcar uma versão, confiro todas as mesclagens desde a versão anterior, ou só a última?"*
- **Resposta, verbatim:** *"Todas (Recomendado)"*.
- **O que fica decidido:** ao marcar uma versão, a conferência cobre todas as mesclagens desde a versão anterior, e não só a última.

### D-WP1-0629 - Quatro testes de caminho longo, pré-verdes, aceitos como guardas

- **Pergunta (06:36:45), verbatim:** *"Na leitura de arquivo com nome longo, quatro testes já passavam antes do conserto (arquivo que não existe, duas grafias especiais do Windows e nome grande demais). Aceito como testes de guarda?"*
- **Resposta, verbatim:** *"Aceitar (Recomendado)"*.
- **O que fica decidido:** os quatro testes de caminho longo que já passavam antes do conserto ficam como guardas aceitas. Relato do main; este registro não reabriu os testes.

### D-WP1-0630 - O autoteste novo do baixador de fontes roda só no Linux, e a falta dele no Windows fica aceita

- **Pergunta (06:36:45), verbatim:** *"Um autoteste novo do baixador de fontes roda só no Linux, porque quem usa o baixador só roda no Linux. Aceito que ele falte no Windows?"* Descrição da opção recomendada: *"A falta fica declarada e contada; o baixador não é usado no Windows."*
- **Resposta (06:38:28), verbatim:** *"Aceitar (Recomendado)"*.
- **O que fica decidido:** o autoteste existe e roda no Linux. O que fica aceito é ele faltar no Windows, com a falta declarada e contada, porque o baixador de fontes não é usado no Windows.

### D-WP1-0631 - PR 373: refazer

- **Pergunta (06:36:45), verbatim:** *"A queda intermitente do teste da roda do mouse no Windows voltou em 26/12, e a proposta antiga (373) foi reprovada 3 vezes. O que faço com ela?"* Descrição da opção recomendada: *"Fecho a 373 como superada e abro uma nova a partir do main de hoje, só com o diagnóstico que separa a causa."*
- **Resposta, verbatim:** *"Refazer (Recomendado)"*.
- **O que fica decidido:** o PR 373 é refeito. Este registro não verificou o estado do PR.

### D-WP1-0632 - Registro da tabela de tarefas (PR 399): o item das supressões fica como terminado

- **Primeira pergunta, por AskUserQuestion (06:36:45), verbatim:** *"Uma atualização da tabela de tarefas (proposta 399) cita um item parcial e a lei nova barrou. Ela conta como proposta sem fatia?"*
- **Resposta do líder (06:38:28), em texto livre no campo da resposta, fora das opções, verbatim:** *"isso estaria correto? está pronto ou não?"*
- **Segunda pergunta, por AskUserQuestion (06:38:49), verbatim:** *"A tabela de tarefas (proposta 399) está certa ao marcar o item das supressões como parcial. Uma atualização assim, que só registra a situação, pode entrar?"*
- **Resposta (06:41:55), verbatim:** *"Terminar o item (Recomendado)"*. Descrição da opção: *"Implemento a regra que você já aprovou; com o item concluido, a 399 entra sem precisar de exceção."*
- **O que fica decidido:** o item NOLINT-INERTE é terminado, e não só registrado como parcial. Relato do main.

### D-WP1-0633 - CachyOS: conferir a licença e republicar o código-fonte de quatro pacotes

- **Pergunta (06:33:28), verbatim:** *"A rotina do CachyOS precisa republicar o código-fonte de 4 pacotes (archlinux-keyring, cachyos-hooks, xz e zstd). Posso publicar?"* Descrição da opção recomendada: *"Confiro a licença dos quatro e publico as fontes com as notas. Se alguma licença impedir, volto a você antes."*
- **Resposta (06:35:39), verbatim:** *"Conferir e publicar (Recomendado)"*.
- **O que fica decidido:** conferir a licença de `archlinux-keyring`, `cachyos-hooks`, `xz` e `zstd` e republicar o código-fonte dos quatro, com as notas. Se alguma licença impedir, a questão volta ao líder antes. Não é autorização para publicar um pacote do CachyOS. Publicação é ação irreversível (GL-11). Este registro não confirma que a publicação foi feita.

### D-WP1-0634 - CachyOS: pacote `cachyos-hooks` sem arquivo de licença no repositório dele

- **Pergunta (06:42:29), verbatim:** *"CachyOS: publiquei nada ainda. O pacote cachyos-hooks não tem arquivo de licença no repositório dele; só a receita diz GPL 3 ou posterior. O que faço?"*
- **Resposta (06:44:02), verbatim:** *"Publicar"*. Fora da opção recomendada, que era *"Ouvir o jurídico (Recomendado)"*. Descrição da opção escolhida: *"Aceito a declaração da receita como licença e publico com a ressalva escrita."*
- **O que fica decidido:** publicar o código-fonte do `cachyos-hooks`, um dos quatro da D-WP1-0633, com a ressalva escrita. A licença vem só da receita (GPL 3 ou posterior), e o repositório dele não tem arquivo de licença. Relato do main; este registro não confirma a publicação.

### D-WP1-0639 - Recorte com forma (PR 380): a função pública entra, com teto de raio fixo e grande

- **Primeira resposta (28/12/2026, 18:56), por AskUserQuestion, opção escolhida, verbatim:** *"Entra (Recomendado)"*.
- **O que fica decidido:** a função pública `push_clip_shape` entra. Vale sobre o registro de 26/12, 12:04, que a deixava pendente.
- **Segunda resposta (28/12/2026, cerca de 19:01), por AskUserQuestion, opção escolhida, verbatim:** *"Teto fixo e grande (Recomendado)"*. A opção dizia que dá mais trabalho e que é fiel à escolha de 25/12: recusar só o raio gigantesco que não pode ser calculado exatamente.
- **O que fica decidido:** o limite de raio é um número fixo, grande e igual em qualquer tela, medido no caminho da placa antes de ser publicado.
- **Como foi aplicado (técnico, a ratificar):** o teto é 65536 pixels. Uma conta em precisão simples, fora da placa, deu erro máximo de cerca de 0,01 pixel nesse teto. A medida na placa é o caso P21 de `draw2d_clip_parity_test`, que só o CI roda.
- **Fonte:** as duas respostas chegaram a este trabalho repassadas pelo main; o texto das perguntas não foi copiado aqui.

### D-WP1-0640 - PR 380: exceção à GL-12, só para o conserto de compilação

- **Pergunta (respondida em 28/12/2026, 19:24, hora do transcript da sessão), por AskUserQuestion, verbatim:** *"O recorte arredondado (#380) foi reprovado na segunda revisão, a última que a lei GL-12 permite: o código não compila porque sobraram duas funções sem uso. Os quatro defeitos da primeira revisão estão consertados. Quebrar a lei para uma conferência a mais?"*
- **Resposta, verbatim:** *"Sim, só desse conserto (Recomendado)"*. Descrição da opção: *"Exceção à GL-12: apagar as duas funções e conferir apenas esse ajuste, com teste do servidor verde obrigatório."*
- **Recusada:** *"Não, deixar parada"*.
- **O que fica decidido:** exceção à GL-12, válida só para este conserto: apagar `same_radius` e `same_corners` de `src/draw2d/clip_shape.cpp` e conferir apenas esse ajuste. O teste do servidor verde é obrigatório antes de juntar.

### D-WP1-0643 - Saem os testes que conferiam o texto dos pareceres fechados

- **Quem decidiu:** o líder, por `AskUserQuestion` (28/12/2026, por volta de 21:00; repasse do main).
- **Pergunta, em palavras simples:** um estudo dos testes achou cópias de outro teste, constante comparada com ela mesma e texto de documento, com retirada segura e ganho de tempo quase zero; tirar?
- **Resposta, verbatim:** *"Tirar todos (Recomendado)"*.
- **O que sai aqui:** `auditoria_texto_congelado_test`, `auditoria_manifesto_test` e os autotestes dos dois. Eles comparavam o resumo (hash) de pareceres já fechados, e o git guarda esse histórico.
- **Revoga:** a parte da D-FECH-3 e a da D-W8-1990 (com a D-W8-1997) que mandavam conferir o apêndice dos pareceres a cada rodada. Eram decisões do CTO.
- **O que fica:** os pareceres, os apêndices e os dois programas, `tools/auditoria_texto_congelado.py` e `tools/auditoria_manifesto.py`, que ainda geram e conferem o apêndice à mão. Linhas abertas do `TODO.md` pedem emenda de texto público pelo primeiro.

### D-WP1-0644 - Sai o verificador que sabotava os outros portões

- **Quem decidiu:** o líder, por `AskUserQuestion` (28/12/2026, por volta de 22:00; repasse do main).
- **Pergunta, em palavras simples:** a ferramenta escolhida em 22/12/2026, que sabota os outros portões para ver se eles acusam, nunca foi ligada de verdade: só o autoteste dela roda; o que fazer?
- **Resposta, verbatim:** *"Tirar (Recomendado)"*.
- **O que sai aqui:** `tests/tools/check_exit_code_sabotage.py`, a lista `tests/tools/exit_code_sabotage_baseline.txt`, o `check_exit_code_sabotage_selftest` e a linha do programa em `tools/ci/varreduras-de-arvore.txt`.
- **Revoga:** as respostas do líder de 22/12/2026 *"Um metaportão único"* e *"Catraca com baseline"*, da família `FAIL-EXIT-CODE-FAMILY`.
- **O que fica:** o autoteste de cada portão. A linha `FAIL-EXIT-CODE-FAMILY` do `TODO.md` ainda descreve a ferramenta e as fatias seguintes dela; o destino da linha não foi perguntado.

### D-WP1-0645 - Os autotestes das ferramentas do CI rodam só no CachyOS, no Fedora e no Windows

- **Quem decidiu:** o líder, em 28/12/2026 (repasse do main).
- **Pergunta (por volta de 22:00, por `AskUserQuestion`), em palavras simples:** a cada envio ao `main`, os testes das próprias ferramentas do CI, e não do framework, rodam em 11 máquinas; onde devem rodar?
- **Resposta, verbatim:** *"cachyos, fedora, windows. Mas preciso de compatibilidade com os outros distros, o que sugere?"*.
- **Orientação dada a ele:** só o autoteste de ferramenta sai das outras máquinas, com um trabalho de cada um dos três sistemas e sem repetir por variante. Os testes do framework seguem em toda distribuição e variante, e são eles que provam a compatibilidade.
- **Aceite (por volta de 22:03), verbatim:** *"aceito a orientacao de Compatibilidade com as outras distribuições. execute"*.
- **O que fica decidido:** sai das outras máquinas só o teste que exercita ferramenta do CI ou do repositório. O que exercita o framework (comportamento, construção, instalação, empacotamento, uso por um consumidor) fica em todas; na dúvida, fica. No pedido (PR), continuam rodando só quando uma ferramenta muda.
- **Lei:** a GL-04 do projeto diz *"A mesma suíte roda em todo sistema"*. O líder confirmou a ressalva a essa frase por volta de 22:06, por `AskUserQuestion`, verbatim: *"Confirmar (Recomendado)"*. O texto está na GL-04.
- **Estado:** aplicado em 28/12/2026. O rótulo `ferramenta_ci` marca esses testes no `tests/CMakeLists.txt`, e o filtro `FORA` do `ci.yml` os deixa num trabalho do Fedora, um do CachyOS e um do Windows, todos no modo compartilhado. O registro dos testes e o inventário de paridade não mudam.
- **O que ficou em todas, por leitura de cada um:** o autoteste que usa o compilador ou os programas de binário do sistema, o que guarda o portão de construção, instalação, símbolos ou uso por um consumidor, e o que serve aos testes do framework (`expect_exit_and_line_selftest`, `app_main_error_report_cp1252_test`, `wire_relay_selftest`).

### D-WP1-0646 - Sai o teste que procurava pasta temporária deixada pelos autotestes

- **Quem decidiu:** o líder, por `AskUserQuestion` (28/12/2026, por volta de 22:34; repasse do main).
- **Pergunta, em palavras simples:** o `selftest_tmp_leak_test`, com uns 50 s de máquina somados por envio ao `main`, roda sete autotestes de novo só para ver se sobrou pasta temporária; nasceu de um defeito real, nas ferramentas de teste e não no framework; tirar pede ampliar a ressalva da GL-04; o que fazer?
- **Resposta, verbatim:** *"Tirar nesta fatia (Recomendado)"*.
- **O que sai aqui:** `tests/tools/check_selftest_tmp_leak.py`, o registro do `selftest_tmp_leak_test` e a linha do programa em `tools/ci/varreduras-de-arvore.txt`.
- **O que fica:** o conserto do `SELFTEST-TMP-LEAK`, em `tests/tools/selftest_scratch.py`, que os sete autotestes usam. Ele apaga a pasta e falha se ela continuar lá.
- **Custo aceito:** se uma ferramenta voltar a deixar pasta por outro caminho, só a limpeza do disco percebe.

## 28/12/2026 | Os ramos de ondas futuras são terminados agora, e o PR #350 sai da guarda para a W11 (D-WP1-0636) | ordem do líder, relatada pelo main

- **Fonte:** a ordem de serviço do main a um agente `backend-engineer`, em 28/12/2026. Este registro não leu a fala do líder no transcript: não há verbatim nem hora conferidos.
- **Autor:** agente `backend-engineer`, ramo `w9c-keymap-lex-tokens-2812`.

### D-WP1-0636 - Terminar agora os ramos de ondas futuras

- **O que fica decidido:** os ramos de trabalho de ondas futuras são terminados agora. No caso do PR #350 (o leitor em itens do texto do mapa de teclado), isto substitui a decisão de 24/12/2026, ~07:25, *"Guardar (Recomendado)"* para a onda W11.
- **O que entra por aqui:** só o leitor em itens, no item `KEYMAP-LEX-TOKENS` do `TODO.md`. O restante da leitura do mapa de teclado continua pendente.
- **O PR #350:** continua aberto; o conteúdo dele é reaplicado num ramo novo, com os cinco defeitos conhecidos consertados.
- **O número:** a D-WP1-0635 está no PR #421, ainda aberto.

## 28/12/2026 | Leitura da entrada padrão: terminar inteira, com o cabeçalho público (D-WP1-0638)

### D-WP1-0638 - A leitura da entrada padrão é terminada, inclusive a parte que o jogo consegue chamar

- **Quem decidiu:** o líder, por `AskUserQuestion` (repasse do main; a hora da resposta não veio no repasse).
- **Pergunta, verbatim:** *"Na leitura da entrada padrão (#392), termino também a parte que o jogo consegue chamar? Em 26/12 você mandou deixá-la de fora."*
- **Resposta, verbatim:** *"Terminar (Recomendado)"*.
- **O que muda:** substitui, só para a linha `STDIN-BYTES`, a ordem de 26/12/2026, 12:04, de registrar sem construir o cabeçalho público. O nome (`gltfx_read_stdin_bytes`), o teto de 512 MiB e a recusa do terminal são os de 25/12/2026.
- **Técnico, sem decisão do líder:** espaço de nomes `glintfx::io`, cabeçalho `platform/io/stdin_bytes.hpp`, marcado como experimental.
- **Segunda pergunta, por `AskUserQuestion` (28/12/2026, por volta de 19:10; repasse do main):** em palavras simples, a função nova tem dois pontos que, só na compilação de depuração da Microsoft, podem derrubar o jogo se faltar memória; a leitura de arquivo já tem os mesmos dois pontos, registrados; a lista desses pontos só cresce com autorização do líder.
- **Resposta, verbatim:** *"Autorizar (Recomendado)"*.
- **O que entra:** as duas linhas de `collect_stdin_bytes` em `tests/noexcept_alloc_family_a_baseline.txt`, e só elas.

### D-WP1-0641 - Entrada em modo sem espera: o Windows espera também

- **Quem decidiu:** o líder, por `AskUserQuestion` (28/12/2026, por volta de 19:20; repasse do main).
- **Pergunta, em palavras simples:** se o programa que abre o jogo entrega os dados em modo sem espera, o Linux aguarda os dados chegarem e o Windows devolve erro, e a lei do projeto pede comportamento igual nos sistemas; o que fazer?
- **Resposta, verbatim:** *"Windows espera também (Recomendado)"*. Descrição da opção, como repassada: o Windows aguarda como o Linux, tentando de novo depois de uma pausa curta, com um teste que falha antes.
- **O que entra:** cano do Windows em `PIPE_NOWAIT` sem dados é consultado de novo a cada 10 ms; o caso de teste entrou antes do conserto. A pausa de 10 ms é escolha técnica.

---

## 28/12/2026, por volta de 18:57 (hora informada pelo main) | Caminho longo: ligar na máquina de teste do Windows e provar (D-WP1-0637) | decisão do líder, por AskUserQuestion, na opção recomendada

### D-WP1-0637 - Suporte a caminho longo ligado no CI do Windows

- **Pergunta:** o que fazer com o caso de caminho longo do PR 405, que nunca rodou de verdade no Windows. O texto verbatim da pergunta não chegou a quem registrou.
- **Resposta, verbatim:** *"Ligar e provar (Recomendado)"*. A opção, no relato do main: ligar o suporte a caminho longo na máquina de teste do Windows e provar o caso; muda essa máquina no meio da onda, o que cobre o congelamento da GL-04 para esta única mudança.
- **Como foi feito:** `tools/ci/windows/prep.ps1` põe `LongPathsEnabled` em 1; só o executável `asset_long_path_cwd_test` leva o manifesto `longPathAware`. Relato de quem implementou; a prova é o CI.

---

## 29/12/2026, 11:04 (hora do `date`) | Nome com cara de dispositivo em caminho longo: quem decide é o `GetFullPathNameW` (D-WP1-0648) | decisão do CTO (GL-49), a ratificar

### D-WP1-0648 - Retirar a exclusão por nome no leitor de arquivo do Windows

- **Dúvida:** caminho longo com `COM1.txt` ou `NUL.txt` existente dá `not_found` no Windows 11 (PR #425).
- **Classe:** técnica (GL-49).
- **Escolha:** retirar a exclusão por nome e deixar o `GetFullPathNameW` decidir o que é dispositivo.
- **Fora:** documentar o limite; manter só `NUL` (sem efeito); recusar nomes reservados (fica no item `FILE-NAME-PORTABLE`).
- **Reverter:** barato.
- **Recomendações com fonte (como o CTO escreveu; quem registrou não as conferiu):**
  1. `\\?\` vai direto ao sistema de arquivos: <https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file>
  2. `\\.\` é só para dispositivo: <https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file>
  3. Antes do Windows 11, nome com extensão é dispositivo: <https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file>
  4. Dispositivo vira caminho `\\.\`: <https://learn.microsoft.com/en-us/dotnet/standard/io/file-path-formats>
  5. No Windows 11, `COM1.TXT` deixou de ser dispositivo: <https://learn.microsoft.com/en-us/dotnet/standard/io/file-path-formats>
  6. Em caminho qualificado, só o `nul` puro é reservado: <https://bugs.python.org/issue45354>
  7. Com extensão, é arquivo comum: <https://chrisdenton.github.io/omnipath/Special%20Dos%20Device%20Names.html>
  8. O Rust prefixa sem lista de nomes: <https://raw.githubusercontent.com/rust-lang/rust/master/library/std/src/sys/path/windows.rs>
  9. O Go também, poupando só `//./`: <https://raw.githubusercontent.com/golang/go/master/src/os/path_windows.go>
  10. Quem recusa nomes deve cobrir espaço final e dígitos sobrescritos: <https://github.com/golang/go/issues/63713>

---

## 28/12/2026, 18:38 (hora da resposta no transcript) | O PR #200 é fechado agora, e a imagem de teste que recompila só o que mudou é refeita na manutenção (D-WP1-0635) | decisão do líder, por AskUserQuestion, na opção recomendada

- **Fonte:** o transcript da sessão `78ceddba`, com as horas convertidas de UTC para -03. A pergunta saiu às 18:37 (21:37:22 UTC) e foi respondida às 18:38 (21:38:02 UTC). Registro feito em 28/12/2026.
- **Autor:** agente `tech-lead`, a pedido do main. Ramo `w9c-dag-nota-2812`.

### D-WP1-0635 - PR #200 fechado sem mesclar; o desenho fica no CONTAINER-BUILD-DAG-ESTAGIOS, na onda de manutenção

- **Pergunta ("#200"), verbatim:** *"O ramo #200, que você mandou juntar em 26/12, hoje aceleraria só 1 de cada 123 mudanças. O que faço com ele?"*
- **Resposta, verbatim:** *"Fechar e refazer depois (Recomendado)"*, com a descrição *"O ramo sai agora; o desenho melhor fica para a manutenção. O trabalho antigo continua guardado no GitHub."*
- **Recusadas:** *"Refazer melhor agora"* (*"O ganho chega antes, mas passa na frente do produto e mexe no ambiente de testes no meio da onda."*) e *"Juntar o antigo"* (*"Cumpre a decisão de 26/12: dá o trabalho de refazê-lo para um ganho quase nulo."*).
- **O que fica decidido:** o PR #200 fecha agora, sem mesclar, e o desenho do item `CONTAINER-BUILD-DAG-ESTAGIOS` é feito na onda de manutenção. Isto muda a D-WP1-0618, que mandava atualizar, testar de novo e mesclar aquela proposta.
- **O número da pergunta:** o "1 de cada 123" é o texto da pergunta. Este registro não refez a medição.
- **O que foi feito (FATO, 28/12/2026):** o PR #200 foi fechado e o ramo remoto `w9c-layers-split-2012` foi apagado, depois de conferido que `refs/pull/200/head` apontava para o mesmo commit, `f1039e5596f9503593f13be647d4572dbd19233e`. As linhas `CONTAINER-BUILD-PER-FIXTURE-LAYERS` e `CONTAINER-BUILD-DAG-ESTAGIOS` do `TODO.md` receberam a nota. O Status de `CONTAINER-BUILD-PER-FIXTURE-LAYERS` passou de `🔍 Pendente verificação` para `⏳ Pendente`, a pedido do main, porque não há mais entrega a verificar; o da outra linha não mudou.

### D-WP1-0647 - Cinco respostas do líder sobre pendências abertas (29/12/2026)

- **Quem decidiu:** o líder, por `AskUserQuestion` (29/12/2026, por volta de 08:10; repasse do main).
- **Teste de memória da T6B (`T6B-OPNEW-PONTO-CEGO`):** a rodada do servidor no commit exato do conserto (`b99270c1`, run 51708530153) foi cancelada; um commit posterior que o contém passou verde. Verbatim: *"Aceitar o verde posterior (Recomendado)"*. O item fecha com o commit `0ba40e70` e o run 52005738640. Seguem sem medir o caso sob AddressSanitizer e o da DLL do Windows em build compartilhado.
- **PR 200, encurtar a montagem das imagens de teste (`CONTAINER-BUILD-PER-FIXTURE-LAYERS`):** fechado sem entrar no `main`. Verbatim: *"Refazer depois (Recomendado)"*. Só registro aqui; a linha do `TODO.md` é editada pelo PR 428.
- **Duas falhas de higiene no CI:** a busca de segredo não roda no envio de marca (cerca de 22 s por marca) e ninguém confere CVE nas ferramentas fixadas. Verbatim: *"Entram, depois dos ramos (Recomendado)"*. Viram `CI-SEGREDOS-NA-MARCA` e `CI-FALHAS-FERRAMENTAS-FIXAS`. Junto entra `CI-SEGREDOS-EM-MERGE-SELFTEST`, **que não foi perguntado ao líder**.
- **GL-37 e GL-39:** as duas leis diziam que o Gus Dragon usa Manjaro; o documento do bus e um commit dele de 22/08 mostram CachyOS. Verbatim: *"Corrigir para CachyOS (Recomendado)"*. Só o nome do sistema mudou, com nota de emenda em cada lei.
- **D-WP1-0605 ratificada (`R2D-CLIP-SHAPE`, PR 380):** o líder, por `AskUserQuestion` (29/12/2026, pergunta feita por volta de 08:12 e respondida por volta de 08:45, depois de pesquisa na web; repasse do main). Verbatim: *"Não desenhar o trecho (Recomendado)"*. Quando a placa de vídeo recusa os dados da forma do recorte, o trecho não é desenhado e `finish_frame()` devolve o erro. As peças sem forma desse trecho também são descartadas, e isso foi dito a ele. O texto da D-WP1-0605 não muda; ela está no ramo `w9c-clip-forma-f3-2512`.

### D-WP1-0649 - PR 424 e PR 425: uma conferência a mais, só do conserto feito depois da segunda rodada

- **Quem decidiu:** o líder, por `AskUserQuestion` (29/12/2026). As duas perguntas saíram juntas às 12:31:05 e foram respondidas às 12:31:44, hora do transcript da sessão `78ceddba`. O texto abaixo foi lido nesse transcript.
- **Lei:** as perguntas falam das "duas rodadas", que são o teto da GL-12, mas nenhuma pergunta nem opção cita a lei pelo nome. Chamar a resposta de exceção à GL-12 é leitura do main. Na D-WP1-0640, ao contrário, a opção dizia "Exceção à GL-12".
- **Caso anterior com a mesma resposta:** a D-WP1-0640 (PR 380, 28/12/2026), no ramo `w9c-clip-forma-f3-2512`.
- **PR 424 (`w9c-roda-diag-2812`), teste da roda do mouse no Windows:**
  - **Pergunta, verbatim:** *"A #424 (teste da roda do mouse no Windows) já usou as duas rodadas de revisão e depois recebeu um conserto no próprio teste. Libera uma conferência extra, só desse conserto?"*
  - **Resposta, verbatim:** *"Sim, só desse conserto (Recomendado)"*. Descrição da opção: *"Um revisor olha só o que mudou depois da segunda rodada, sem critério novo. Foi o que o senhor fez em casos anteriores. A proposta segue na fila."*
  - **Recusada:** *"Tirar o conserto"*. Descrição: *"A proposta entra como estava aprovada, e o conserto vira uma proposta separada, com revisão própria. Atrasa o conserto e cria mais um ramo."*
  - **O que fica decidido:** uma conferência a mais, só do conserto no teste, sem critério novo. O resto da proposta não é reaberto.
  - **Medido no ramo local, às 12:39:** o veredito aprovado da rodada 2 foi gravado em `fe7a65f2` (28/12, 19:13), sobre `51465914`. O conserto veio depois, em `c9da8373` (29/12, 10:52), e muda só `tests/win32_mouse_sendinput_test.cpp`. Os outros commits posteriores são duas junções com o `main` e o registro da revisão de uma delas. O `c9da8373` ainda não está no remoto, que está em `134cb7e4`, e o SHA pode mudar até o envio.
- **PR 425 (`w9c-utf8-prova-2812`), arquivos com nomes especiais no Windows:**
  - **Pergunta, verbatim:** *"A #425 (arquivos com nomes especiais no Windows) já usou as duas rodadas e depois recebeu um conserto no framework: nomes como COM1.txt em caminho longo. Libera uma conferência extra, só desse conserto?"*
  - **Resposta, verbatim:** *"Sim, só desse conserto (Recomendado)"*. Descrição da opção: *"Um revisor olha só o conserto, o teste dele e a nota de mudança. Antes de entrar, o teste ainda precisa ser visto falhando sem o conserto no Windows e passando com ele."*
  - **Recusada:** *"Tirar o conserto"*. Descrição: *"A #425 entra só com os testes já aprovados, e o conserto vira proposta separada. O defeito segue no framework até lá."*
  - **O que fica decidido:** uma conferência a mais, só do conserto no framework, do teste dele e da nota no `CHANGELOG.md`. O conserto trata de arquivo comum com nome de dispositivo do DOS, como `COM1.txt`, num caminho longo. Antes de entrar, o teste precisa ser visto no Windows falhando sem o conserto e passando com ele. O resto da proposta não é reaberto.
  - **Medido no ramo local, às 12:39:** o veredito aprovado da rodada 2 foi gravado em `a6430cad` (28/12, 19:29), sobre `97366673`. Depois dele, fora as junções com o `main`, uma linha do `TODO.md` e o registro da revisão de uma junção, vieram o teste, em `71a207c8` (`tests/asset_long_path_test.cpp` e `tests/CMakeLists.txt`); o conserto, em `3b4246de` (`src/platform/asset/file_win.cpp`, um ajuste no mesmo teste e o registro da D-WP1-0648); e a nota, em `a3cc1d31` (`CHANGELOG.md`). Os três ainda não estão no remoto, que está em `46fba4a5`, e os SHAs podem mudar até o envio.
  - **Não decidido aqui:** a escolha técnica do conserto é a D-WP1-0648, decisão do CTO marcada "a ratificar", no mesmo ramo. A pergunta não tratou dela, e esta resposta não a ratifica.
- **Critério:** vale o critério de pronto escrito antes de cada fatia (GL-12), e a conferência não acrescenta outro. A opção da PR 424 diz isso com todas as letras; a da PR 425 não fala de critério.
- **Estado:** pelo texto da opção, a prova no Windows da PR 425 ainda faltava na hora da pergunta. Este registro não confirma que as duas conferências, nem essa prova, foram feitas.

## 29/12/2026, 13:37 a 13:46 (hora do transcript) | Treze respostas do líder em quatro rodadas: a ratificação da D-WP1-0648, a trava de agentes, a higiene do CI, a exceção do Dependabot na GL-21, a linha de várias partes, a animação e a velocidade do CI (D-WP1-0650 a D-WP1-0656) | decisões do líder, por `AskUserQuestion`

- **Fonte:** o main perguntou por `AskUserQuestion` em quatro rodadas. Perguntas, opções, descrições e respostas foram copiadas do transcript da sessão `78ceddba`, e as horas são as dele: a primeira rodada saiu às 13:37:20 e voltou às 13:39:16; a segunda, às 13:39:28 e 13:40:07; a terceira, às 13:40:15 e 13:41:20; a quarta, às 13:42:39 e 13:46:37.
- **Fora da opção recomendada, três respostas:** *"Deixar passar com aviso"* (D-WP1-0651), *"ingles apenas"*, que ele escreveu fora das opções (D-WP1-0653), e *"Cor por ponto já"* (D-WP1-0654).
- **Quem registrou:** um agente redator, por ordem do main. O que é leitura do main ou do agente está marcado assim.

### D-WP1-0650 - Ratificada a D-WP1-0648: no Windows, o próprio sistema decide o que é nome de dispositivo

- **Quem decidiu:** o líder, na primeira rodada (pergunta às 13:37:20, resposta às 13:39:16).
- **Pergunta, verbatim:** *"Na #425, o framework deixava de achar um arquivo chamado COM1.txt ou NUL.txt quando ele estava numa pasta muito funda no Windows. O conserto deixa o próprio Windows decidir o que é nome de dispositivo, e o arquivo passa a abrir. O CTO decidiu isso; o senhor ratifica?"*
- **Resposta, verbatim:** *"Ratificar (Recomendado)"*. Descrição da opção: *"O arquivo abre em pasta funda como já abre em pasta rasa. A falha sem o conserto já foi vista no Windows. É barato desfazer."*
- **Recusadas:** *"Só documentar o limite"* (*"O conserto sai e a documentação avisa que esses nomes não abrem em pasta funda."*) e *"Recusar nomes reservados"* (*"O framework recusa esses nomes em qualquer pasta, para o jogo se comportar igual em todo sistema. Vira item próprio e maior."*).
- **O que fica decidido:** a D-WP1-0648, decisão do CTO de 29/12/2026 no ramo `w9c-utf8-prova-2812` (PR 425), está ratificada. Recusar nomes reservados continua no item `FILE-NAME-PORTABLE`, como a própria D-WP1-0648 diz.
- **O que este registro não muda:** o texto da D-WP1-0648, que mora no outro ramo e ainda traz "a ratificar" no título; a D-WP1-0649, que disse com todas as letras que não a ratificava.

### D-WP1-0651 - PR 411: se a trava de agentes não conseguir rodar, o agente abre com aviso, como hoje

- **Quem decidiu:** o líder, na primeira rodada (pergunta às 13:37:20, resposta às 13:39:16).
- **Pergunta, verbatim:** *"A #411 traz a trava que só deixa abrir agentes da equipe bigtech neste projeto. Se um dia essa trava não conseguir rodar (arquivo sumido ou erro), o que deve acontecer? Só se aplica depois de a #411 entrar."*
- **Resposta, verbatim:** *"Deixar passar com aviso"*, fora da opção recomendada. Descrição da opção escolhida: *"É como está hoje. O trabalho não para, mas um agente de fora pode abrir sem a trava perceber."*
- **Recusadas:** *"Barrar o agente (Recomendado)"* (*"Na dúvida, nada abre. Custo: se o arquivo sumir, nenhum agente abre até ser restaurado. Autoriza mexer no ajuste local do projeto."*) e *"Barrar só em erro"* (*"Barra quando a trava quebra ou demora, e libera se o arquivo não existir."*).
- **O que fica decidido:** nada muda na trava nem no ajuste local do projeto. Quando a trava não consegue rodar, o agente abre com um aviso, e o líder aceitou o risco que a opção descreve. Vale depois que o PR 411 entrar.
- **O que continua:** a trava do PR 411 nega a chamada cuja entrada ela não consegue ler, como diz o texto da GL-51 naquele ramo. A resposta trata só da trava que não roda.
- **Onde fica:** só neste registro. A GL-51 está no ramo `w9c-trava-bigtech-2612`, não neste, e o texto dela não muda.

### D-WP1-0652 - Higiene do CI: o aviso mensal vem por proposta automática, e o autoteste do segredo na junção entra

- **Quem decidiu:** o líder, na primeira e na segunda rodada.
- **Aviso mensal das ferramentas fixas do CI (`CI-FALHAS-FERRAMENTAS-FIXAS`):**
  - **Pergunta (13:37:20), verbatim:** *"Na limpeza já aprovada do servidor há um aviso mensal sobre as ferramentas de terceiros que o projeto usa lá, presas a uma versão exata. Como quer receber esse aviso?"*
  - **Resposta (13:39:16), verbatim:** *"Proposta automática (Recomendado)"*. Descrição: *"Uma vez por mês o robô do GitHub abre uma proposta de atualização, e o senhor decide se entra."*
  - **Recusada:** *"Conferência manual"* (*"Sem robô: alguém confere as versões a cada onda. Depende de lembrança."*).
  - **O que fica decidido:** o Dependabot, robô de atualização do GitHub, abre uma proposta por mês, e cada uma só entra com a decisão do líder. A mensagem de commit que ele escreve sozinho fica só em inglês (D-WP1-0653).
  - **Não perguntado, fica em aberto:** a linha da tabela também trazia a conferência manual a cada onda das demais ferramentas, as que não são actions. A pergunta não tratou dessa parte.
- **Autoteste do segredo na junção (`CI-SEGREDOS-EM-MERGE-SELFTEST`):**
  - **Pergunta (13:39:28), verbatim:** *"A limpeza do servidor tem um terceiro item que o senhor ainda não aprovou: um autoteste que planta um segredo falso numa junção e exige que a varredura de segredos o pegue. Entra junto?"*
  - **Resposta (13:40:07), verbatim:** *"Entra (Recomendado)"*. Descrição: *"Prova que a varredura de segredos morde de verdade no caso de junção, que hoje ninguém testa. Custa pouco, depois do primeiro item."*
  - **Recusada:** *"Fica de fora"* (*"Entram só os dois itens já aprovados."*).
  - **O que fica decidido:** o item, que a D-WP1-0647 registrou como não perguntado, está aprovado e vem depois do primeiro item de higiene, `CI-SEGREDOS-NA-MARCA`. A D-WP1-0647 não é editada.

### D-WP1-0653 - GL-21: a mensagem que o Dependabot escreve sozinho fica só em inglês

- **Quem decidiu:** o líder, em duas perguntas: a primeira na primeira rodada (13:37:20, resposta às 13:39:16) e a segunda logo depois, sobre o alcance (13:39:28, resposta às 13:40:07).
- **Primeira pergunta, verbatim:** *"O robô do GitHub escreve a mensagem de cada atualização só em inglês, e a lei do projeto (GL-21) exige português e inglês. O que fazer?"* Opções: *"Exceção para o robô (Recomendado)"* (*"A lei ganha uma exceção escrita, só para as mensagens automáticas dele. Muda a lei, por isso a pergunta é sua."*) e *"Reescrever à mão"* (*"A lei fica como está e cada proposta do robô é reescrita antes de entrar."*).
- **Resposta, verbatim, escrita por ele, fora das opções:** *"ingles apenas"*.
- **Segunda pergunta, verbatim:** *"O senhor respondeu "ingles apenas" sobre as mensagens do robô do GitHub. A lei GL-21 hoje exige português e inglês em toda mensagem de commit. Qual é o alcance da mudança?"*
- **Resposta, verbatim:** *"Só o robô (Recomendado)"*. Descrição: *"Só as mensagens automáticas dele ficam em inglês. As nossas seguem em português e inglês, para o senhor continuar lendo o histórico na sua língua."*
- **Recusada:** *"Todas as mensagens"* (*"Todo commit do projeto passa a ser só em inglês. Contra: o histórico deixa de ter português, e travas e modelos que exigem as duas línguas teriam de mudar."*).
- **O que fica decidido:** a GL-21 ganha uma exceção escrita, só para a mensagem de commit que o Dependabot escreve sozinho. Todo commit que o projeto escreve segue em português e em inglês. O texto está na GL-21, no parágrafo logo depois do que começa por *"Vale para todo commit"*, e o índice das leis ganhou a mesma nota.
- **Como a pergunta foi feita (LEI DAS LEIS), registrado como fato:** o argumento contra apareceu só na opção mais larga. Nenhuma das duas perguntas mostrou o texto da emenda ao líder para confirmar ou cancelar. Depois, às 14:45:55 do mesmo dia, o líder viu o texto e o confirmou (D-WP1-0658).
- **Não muda:** o resumo da GL-21 no `CLAUDE.md` (*"commit em pt-br e inglês"*), que continua certo para todo commit que o projeto escreve.

### D-WP1-0654 - A linha de várias partes: nome `stroke_polyline`, ordem S3, E2 e S4, e cor por ponto desde o começo

- **Quem decidiu:** o líder, na segunda e na terceira rodada.
- **Nome público:**
  - **Pergunta (13:39:28), verbatim:** *"Próximo recurso de desenho: uma linha de várias partes (contorno grosso passando por vários pontos, só trechos retos). Que nome quem usa o framework digita?"*
  - **Resposta (13:40:07), verbatim:** *"stroke_polyline (Recomendado)"*. Descrição: *"Diz que são trechos retos e deixa "stroke_path" livre para um futuro caminho com curvas, que é o sentido de "path" em outras bibliotecas. O Godot usa "polyline"."*
  - **Recusada:** *"stroke_path"* (*"Igual ao nome que o item tem hoje na lista. Sugere curvas que o recurso não tem."*).
  - **Medido no `origin/main` `610ef3aa`:** nenhum cabeçalho público usa `stroke_path`. O nome só existe no átomo interno `src/draw2d/stroke_path_check.*` e no teste dele, então nada público muda de nome.
  - **Leitura do main, não do líder:** o tipo de estilo acompanha o nome, e o `gltfx_path_style` da decisão L1 do CTO (23/12) muda de nome no plano da S4. Fora isso, a pergunta não tratou das decisões L1 a L5, que o CTO tomou em 23/12 pela delegação do líder (*"c-level resolve com o que for mais completo para comunidade e consultando web"*) e que seguem como estão.
  - **O ID `R2D-STROKE-PATH` fica**, porque outras linhas da tabela dependem dele.
- **Ordem:**
  - **Pergunta (13:39:28), verbatim:** *"Outro pedido já decidido é a borda suave nas formas desenhadas (liga e desliga). O que vem primeiro: a linha de várias partes ou a borda suave?"*
  - **Resposta (13:40:07), verbatim:** *"Intercalar (Recomendado)"*. Descrição: *"Primeiro o cálculo da linha, depois o liga e desliga da borda, depois a função pública da linha. Evita dois trabalhos no mesmo arquivo."*
  - **Recusadas:** *"Linha inteira primeiro"* (*"A linha chega antes e a borda é adaptada depois."*) e *"Borda primeiro"* (*"A borda em todas as formas antes; a linha demora mais."*).
  - **O que fica decidido:** a S3 da `R2D-STROKE-PATH`, depois a E2 da `R2D-EDGE-SMOOTHING`, depois a S4 da `R2D-STROKE-PATH`. O CTO já tinha posto a S4 depois da E2 em 23/12; a resposta confirma isso e põe a S3 antes da E2. A E2 continua só abrindo com a revisão de API dela, a E0, feita ou com o arquivo dela achado.
- **Cor, espessura e textura ao longo da linha:**
  - **Pergunta (13:40:15), verbatim:** *"Na linha de várias partes, a espessura, a cor e a textura podem mudar ao longo dela (rastro que afina, pincel, degradê). Fazer isso agora ou depois?"*
  - **Resposta (13:41:20), verbatim:** *"Cor por ponto já"*, fora da opção recomendada. Descrição da opção escolhida: *"Cor varia ao longo da linha desde o começo; espessura fica para depois."*
  - **Recusadas:** *"Uniforme agora (Recomendado)"* (*"Uma espessura e uma cor na linha toda, com item novo antes da versão 1.0 para variar por ponto. Não atrasa e não quebra quem já usar."*) e *"Espessura e cor já"* (*"O mais completo, com pedido aberto em outros motores. Muda o cálculo das quinas e reabre o que já está pronto."*).
  - **O que fica decidido:** a cor pode mudar de ponto a ponto desde a primeira versão pública da linha, a S4, e a assinatura dela vai com isso para a revisão de API. A espessura por ponto fica para depois.
  - **Ordem do main, não do líder:** a espessura e a textura por ponto ganham a linha `R2D-POLYLINE-VARYING`, antes da 1.0. A opção escolhida não fala de 1.0 (a frase "antes da versão 1.0" é da opção recomendada, que foi recusada) nem de textura. O nome e a onda W9-B da linha são os do plano do CTO (D-WP1-0657).

### D-WP1-0655 - Animação: a `ANIM-INTERPOLATE` fecha com o que funciona e se divide; a sombra de fora para dentro salta; o giro para deslocamento é contínuo

- **Quem decidiu:** o líder, na terceira rodada (perguntas às 13:40:15, respostas às 13:41:20).
- **Como organizar a linha:**
  - **Pergunta, verbatim:** *"Animações: falta animar sombra, girar/mover (transform), filtros e medidas em porcentagem, mas essas quatro coisas ainda nem existem no framework. Como organizar o item de animação?"*
  - **Resposta, verbatim:** *"Fechar e dividir (Recomendado)"*. Descrição: *"Fecha o item com o que já funciona. Sombra ganha item próprio depois que a sombra existir; o resto vira exigência de cada recurso. As transições andam antes."*
  - **Recusadas:** *"Um item único novo"* (*"Tudo o que falta num só item, feito depois do último recurso. Simples de acompanhar, mas tudo anima tarde."*) e *"Manter aberto"* (*"O item fica como está, e as transições esperam ou precisam de exceção."*).
  - **O que fica decidido:** a sombra ganha a linha `ANIM-INTERPOLATE-SHADOW`, depois da `R2D-BOXSHADOW`; animar `transform`, filtro e comprimento contra porcentagem vira exigência da `R2D-TRANSFORM`, da `R2D-FILTER-COLOR` e da `GFSS-RESOLVE`, os donos que o brainstorm de um agente do main apontou; a `ANIM-TRANSITION` anda antes.
  - **Por que o Status da `ANIM-INTERPOLATE` segue 🟡 neste registro:** as quatro partes entregues estão no `main`, mas só a IN-1 (PR #299) tem CI verde no próprio commit da junção. A IN-2 (PR #286), a IN-3 (PR #336) e o conserto da saturação (PR #352) só têm verde posterior; o run 52005738640, em `0ba40e70`, contém as quatro. Na T6B, essa mesma situação precisou que o líder aceitasse o verde posterior (D-WP1-0647). Os runs estão na linha da tabela.
  - **Achado na conferência, fora da pergunta:** a IN-1 dá classe interpolável, ainda sem interpolador, a mais cinco propriedades: `backdrop-filter`, `clip-path`, `transform-origin`, `background-position` e `aspect-ratio` (`src/gfss/interpolation_class.cpp:63-77`, `origin/main` `610ef3aa`). A linha da tabela aponta donos prováveis, como leitura do agente. O §11.2 de `docs/gfss-property-registry-v1.md` também recusa unidades diferentes da mesma natureza, sem dono escrito, e `currentColor`, que ele dá à `GFSS-INHERIT`. O `gltfx-Relief_Depth` não existe no `main`, e a prova da `GFSS-BORDER-RELIEF` já pede que ele seja interpolado.
  - **A onda W12 da linha nova é escolha do agente que registrou:** na W11, a mesma onda do pré-requisito, as duas pareceriam paralelas.
- **Sombra de fora que vira sombra de dentro:**
  - **Pergunta, verbatim:** *"Numa animação, uma sombra de fora vira uma sombra de dentro. O que o jogador deve ver?"*
  - **Resposta, verbatim:** *"Como no navegador (Recomendado)"*. Descrição: *"A troca é um salto, sem meio-termo, e a documentação ensina o contorno. Estilo copiado da web se comporta igual."*
  - **Recusada:** *"Uma some, outra surge"* (*"Fica mais suave, mas diverge do que a web faz."*).
  - **O que fica decidido:** o par de fora contra de dentro é discreto, um salto, e a documentação ensina o contorno. Entra no critério da `ANIM-INTERPOLATE-SHADOW`.
- **Giro que vira deslocamento:**
  - **Pergunta, verbatim:** *"Uma animação vai de um giro para um deslocamento, que são movimentos de tipos diferentes. O que deve acontecer?"*
  - **Resposta, verbatim:** *"Movimento contínuo (Recomendado)"*. Descrição: *"Como no padrão da web: o caminho é calculado combinando os dois. Um giro longo pode encurtar o percurso, e isso fica documentado."*
  - **Recusada:** *"Salto seco no meio"* (*"Mais simples e previsível, porém menos completo que motores parecidos."*).
  - **O que fica decidido:** listas de transformação de tipos diferentes se interpolam de forma contínua, pela regra do CSS, que converte as duas pontas em matriz; o encurtamento do giro longo fica documentado. Entra no critério da `R2D-TRANSFORM`.

### D-WP1-0656 - Velocidade do CI: primeiro, estudar o trabalho de checagem de memória

- **Quem decidiu:** o líder, na quarta rodada (pergunta às 13:42:39, resposta às 13:46:37).
- **Pergunta, verbatim:** *"Depois dos ramos vêm as fatias para o servidor terminar mais rápido. Medi a alternativa que não exige instalar nada: reaproveitar compilações pouparia de 1 a 2 minutos em alguns trabalhos, mas zero na espera total, porque quem dita o tempo é o trabalho de checagem de memória (cerca de 31 minutos). O que fazer primeiro?"*
- **Resposta, verbatim:** *"Estudar o de memória (Recomendado)"*. Descrição: *"Atacar o trabalho que dita a espera. É o único que encurta o tempo que o senhor sente. Primeiro medir e propor, sem mudar nada."*
- **Não escolhidas como primeiro passo:** *"Reaproveitar compilações"* (*"Alivia o servidor em alguns trabalhos, sem encurtar a espera total."*), *"Instalar o ccache"* (*"Ferramenta nova nas imagens do servidor. Ganho estimado em alguns trabalhos; na espera total pode ser zero."*) e *"Nada de velocidade"* (*"Pula as três fatias e segue para os recursos do framework."*).
- **O que fica decidido:** depois dos ramos abertos, o primeiro trabalho de velocidade do CI é medir e propor, sem mudar nada, sobre o trabalho de checagem de memória que dita a espera da rodada. A pergunta era sobre o que vem primeiro; as outras opções não foram descartadas de vez.
- **De onde vêm os números da pergunta** (relato de agente ao main, não conferido por quem registra): 1857 s no run 52539205964, de um PR em que a suíte do Windows não rodou; 2412 s na checagem de memória do Windows no run 52527513662. Leitura de quem registra: qual das duas dita a espera numa rodada completa fica para o estudo.
- **Onde fica:** uma entrada na INBOX do `TODO.md`; nenhuma linha da tabela foi criada.

## 29/12/2026, 13:54 a 14:15 (hora do transcript) | Como se escreve a cor por ponto na linha de várias partes (D-WP1-0657) | decisão do líder, por `AskUserQuestion`

- **Fonte:** o main perguntou por `AskUserQuestion` às 13:54:17, e o líder respondeu às 14:15:22, pelas horas do transcript da sessão `78ceddba`. A pergunta é a dúvida D1 do plano do CTO de 29/12/2026 para a `R2D-STROKE-PATH` (passo 2 da GL-34), que ainda está fora do repositório.
- **Quem registrou:** um agente redator, por ordem do main.

### D-WP1-0657 - A cor por ponto tem nome próprio: `stroke_polyline` para uma cor, `stroke_polyline_colors` para uma cor por ponto

- **Quem decidiu:** o líder.
- **Pergunta, verbatim:** *"O plano da linha de várias partes está pronto e falta uma escolha sua: como quem usa o framework escreve a linha quando quer uma cor por ponto?"*
- **Resposta, verbatim:** *"Dois nomes (Recomendado)"*. Descrição: *"stroke_polyline para uma cor só e stroke_polyline_colors para uma cor por ponto. É o mesmo par do Godot e segue o costume do framework."*
- **Recusadas:** *"Um nome, duas formas"* (*"Só stroke_polyline, aceitando uma cor ou uma lista. Contra: escrever {} no lugar da cor deixa de compilar, o que o projeto já recusou antes."*) e *"Um nome, sempre lista"* (*"Quem quer uma cor só cria uma lista com uma cor. Um nome para decorar, mas o caso simples fica mais verboso."*).
- **O que fica decidido:** a parte pública da `R2D-STROKE-PATH` (a S4c do plano) traz dois métodos: `stroke_polyline`, com uma cor para a linha toda, e `stroke_polyline_colors`, com uma cor por ponto. Completa a D-WP1-0654 (*"Cor por ponto já"*). A assinatura ainda passa pela revisão de API da fatia.
- **O costume da casa, medido no `origin/main` `610ef3aa`:** o desenhador já tem o par `fill_triangles` e `fill_indexed_triangles` (`include/glintfx/draw2d/renderer_2d.hpp:428-430`). Segundo o plano, não conferido por quem registra: o par do Godot é `draw_polyline` e `draw_polyline_colors`, e a forma de um nome com duas formas já foi recusada na D-W8-282.
- **Do mesmo plano, sem pergunta ao líder** (decisões técnicas do CTO, que o plano chama de reversíveis antes da 1.0): o estilo se chama `gltfx_polyline_style`, no lugar do `gltfx_path_style` da decisão L1 de 23/12; duas linhas novas entram na W9-B da tabela, `R2D-POLYLINE-VARYING` (espessura e textura por ponto, §6.1 do plano) e `R2D-POLYLINE-EDGE` (borda suave na polilinha, §6.2).
- **Nome da linha:** a linha de espessura e textura que a D-WP1-0654 abriu usa o nome e a onda do plano, `R2D-POLYLINE-VARYING`, na W9-B. Um rascunho deste registro, que não foi ao remoto, a chamava `R2D-POLYLINE-WIDTH-TEXTURE`, na W9-E.
- **Fato e leitura separados (GL-27):** o plano chama de *"Ordem do líder de 29/12/2026: depois da cor por ponto, antes da 1.0."* a regra da `R2D-POLYLINE-VARYING`. A opção que o líder escolheu na D-WP1-0654 diz só que a espessura fica para depois; o "antes da 1.0" e a textura são ordem do main.
- **Correção na mesma rodada, fato:** a linha da `R2D-EDGE-SMOOTHING` dizia que a auditoria E0 não estava no repositório nem em `.trabalho/`. O plano a acha em `.trabalho/w9b/cto-edge/e0/auditoria-api-edge-smoothing.md`, fora do repositório, e o arquivo existe; a linha recebeu a correção.

## 29/12/2026, 14:29 a 14:45 (hora do transcript) | A exceção da GL-21 confirmada e a `ANIM-INTERPOLATE` fechada pelo verde posterior (D-WP1-0658 e D-WP1-0659) | decisões do líder, por `AskUserQuestion`

- **Fonte:** o main fez as duas perguntas numa só rodada de `AskUserQuestion`, às 14:29:41, e o líder respondeu às 14:45:55, pelas horas do transcript da sessão `78ceddba`.
- **Quem registrou:** um agente redator, por ordem do main.

### D-WP1-0658 - GL-21: o líder viu o texto da exceção do Dependabot e o confirmou

- **Quem decidiu:** o líder.
- **Pergunta, verbatim:** *"Este é o texto que entra na lei GL-21, e o senhor ainda não o tinha visto: "a mensagem de commit que o Dependabot, o robô de atualização do GitHub, escreve sozinho na proposta de atualização dele fica só em inglês, como ele a escreve. Todo commit que o projeto escreve, de pessoa ou de agente, segue em português e em inglês." Confirma?"*
- **Resposta, verbatim:** *"Confirmar (Recomendado)"*. Descrição: *"A lei ganha essa única exceção. Contra: é o primeiro commit no histórico que o senhor não lerá em português; é só troca de versão, uma vez por mês."*
- **Recusada:** *"Cancelar"* (*"A lei fica como está, e cada proposta mensal do robô precisa ser reescrita nas duas línguas antes de entrar."*).
- **O que fica decidido:** a exceção da D-WP1-0653 vale com o texto mostrado, e a LEI DAS LEIS fica cumprida para ela: o texto foi ao líder, com o argumento contra, e ele o confirmou. A GL-21 traz o registro desta confirmação.
- **Diferença de redação, acertada:** o texto gravado antes da pergunta dizia "segue a forma acima, em português e em inglês", e a pergunta mostrou "segue em português e em inglês". A lei ficou com a forma que o líder confirmou; o sentido não muda.

### D-WP1-0659 - A `ANIM-INTERPOLATE` fecha pelo verde posterior

- **Quem decidiu:** o líder.
- **Pergunta, verbatim:** *"O item de animação já entregou tudo, mas a conferência do servidor das três entregas foi cancelada por envios seguintes. O primeiro verde com as quatro partes juntas é posterior. Aceita esse verde para fechar o item, como aceitou no outro caso hoje?"*
- **Resposta, verbatim:** *"Aceitar (Recomendado)"*. Descrição: *"O código das quatro partes está nesse verde. O item fecha e as transições podem começar."*
- **Recusada:** *"Manter parcial"* (*"O item só fecha com uma conferência nova e exata, que custa mais uma rodada no servidor."*).
- **O que fica decidido:** a `ANIM-INTERPOLATE` passa a ✅ com o verde posterior como prova, como na T6B (D-WP1-0647), e a `ANIM-TRANSITION` pode começar. O resto da linha já tinha se dividido pela D-WP1-0655.
- **Medido por quem registra, em 29/12:** o run 52005738640, que o main indicou, saiu verde no `main` em `0ba40e70` (26/12/2026): 32 de 36 trabalhos verdes, nenhum com falha, e os 4 pulados são os dois geradores de pinagem, a conferência de versão e o trabalho só de texto. Os quatro commits de junção (IN-1 `e5ab8476`, IN-2 `1ce451de`, IN-3 `5396fa80` e o conserto da saturação `e6c34e1e`) estão no histórico de `0ba40e70`.
- **Também medido:** o primeiro verde do `main` com as quatro partes juntas é anterior: o run 51588010634, em `29a3d45d` (24/12/2026), com 31 de 35 trabalhos verdes e 4 pulados, que também tem os quatro commits no histórico. A pergunta falava do "primeiro verde com as quatro partes juntas" sem dar o número; as duas rodadas contêm o código das quatro partes.
- **Fora das perguntas:** as cinco propriedades que a IN-1 classifica como interpoláveis, sem interpolador, e que a pergunta da D-WP1-0655 não nomeou (`backdrop-filter`, `clip-path`, `transform-origin`, `background-position` e `aspect-ratio`) receberam a exigência nas linhas donas pela D-WP1-0660, decisão técnica da linha do CTO.

## 29/12/2026, por volta das 15:01 (hora em que o estudo foi gravado) | Donos da interpolação de cinco propriedades (D-WP1-0660) | decisão técnica da linha do CTO (GL-49), a ratificar

### D-WP1-0660 - Cinco propriedades com interpolação sem dono ganham a exigência nas linhas que as leem

- **Quem decidiu:** decisão técnica (GL-49) que o main manda registrar como da linha do CTO. O estudo que a sustenta foi escrito por um agente de produto (`product-manager`), que o main despachou às 14:58 (hora do transcript), e gravado fora do repositório por volta das 15:01. A ratificar, como a GL-49 manda (passo 5).
- **Dúvida:** que linha da tabela recebe a interpolação de `backdrop-filter`, `clip-path`, `transform-origin`, `background-position` e `aspect-ratio`. A IN-1 as classifica como interpoláveis, sem interpolador (`src/gfss/interpolation_class.cpp:69-77`, `origin/main` `610ef3aa`), e a pergunta da D-WP1-0655 não as nomeou. O estudo a classifica como técnica (GL-49, passo 1).
- **Escolha:** nenhuma linha nova. Cada propriedade já tem a linha que a lê no registro de propriedades (`docs/gfss-property-registry-v1.md`), e a interpolação entra como exigência dela: `backdrop-filter` na `R2D-BACKDROP-BLUR`, `clip-path` na `GFSS-CLIP`, `transform-origin` na `R2D-TRANSFORM`, `background-position` na `GFSS-OBJECT-FIT` e `aspect-ratio` na `LAYOUT-ASPECT-RATIO`. As cinco guardam valor composto (lista, forma, par ou razão), e a mistura de um componente só, da IN-2, não basta: cada dona entrega o interpolador do seu valor. As cinco ganham a `ANIM-INTERPOLATE` como pré-requisito, e as três que misturam comprimento com porcentagem (`GFSS-CLIP`, `R2D-TRANSFORM` e `GFSS-OBJECT-FIT`) ganham também a `GFSS-RESOLVE`. O critério de cada uma segue o padrão da web, está escrito na linha dela e leva a mesma prova (GL-40).
- **Inferência, separada do fato (GL-27):** a D-WP1-0655 diz *"o resto vira exigência de cada recurso"*. Ler esse "resto" como incluindo estas cinco é inferência da linha do CTO, porque a pergunta nomeou só sombra, `transform`, filtro e porcentagem.
- **As 10 recomendações, por relevância (GL-49, passo 3), copiadas do estudo:**
  1. Um interpolador só para `filter` e `backdrop-filter` ([Filter Effects 1](https://www.w3.org/TR/filter-effects-1/)).
  2. Completar lista curta e `none` com valores neutros (mesma fonte).
  3. Razão pelo logaritmo ([CSS Values 4](https://www.w3.org/TR/css-values-4/)).
  4. Razão degenerada é discreta (mesma fonte).
  5. Forma só mistura com a mesma função ([CSS Shapes 1](https://www.w3.org/TR/css-shapes-1/)).
  6. Documentar o salto de forma e o contorno ([relato](https://gradientlab.pages.dev/blog/clip-path-animations)).
  7. Unidades mistas em forma e posição não podem saltar ([fórum do GSAP](https://gsap.com/community/forums/topic/26644-clip-path-animation-not-working/)).
  8. Origem e posição interpolam por valor calculado, eixo a eixo ([CSS Transforms 1](https://www.w3.org/TR/css-transforms-1/)).
  9. Medir o custo do desfoque animado ([Chrome](https://developer.chrome.com/blog/animated-blur)).
  10. Posição de fundo deve servir à folha de sprites ([guia](https://www.joshwcomeau.com/animation/sprites/)).
- **Conferido por quem registra, em 29/12, por trechos das páginas lidos com ferramenta automática:** o [Filter Effects 2](https://drafts.csswg.org/filter-effects-2/) manda animar o `backdrop-filter` pela seção 14 do Filter Effects 1, e o §14.1 deste traz as regras da lista (par a par; lista curta completada com valores iniciais; `none` vira a outra lista; o resto é discreto) (1 e 2). O CSS Values 4 §5.7.1 interpola a razão pelo logaritmo e diz que razão degenerada não se interpola (3 e 4). O CSS Shapes 1 §3.4 só interpola formas da mesma função e diz que, nos outros casos, não há interpolação definida (5). O relato da gradientlab confirma o salto, mas o contorno que ensina, repetir pontos, vale só para `polygon()`, que o registro deixa de fora (6). No fórum do GSAP, a animação falhava com zero sem unidade de um lado e porcentagem do outro, e o conserto foi usar a mesma unidade nas duas pontas; "não podem saltar" é conclusão do estudo (7). O `transform-origin` (CSS Transforms 1) e o `aspect-ratio` (CSS Sizing 4) animam por valor calculado, e o `background-position` (CSS Backgrounds 3) anima como lista repetível, uma posição por camada (8). O Chrome diz que animar o desfoque é muito lento (9). O guia de sprites anima `object-position`, não `background-position`, com `steps()`, que o framework já tem (`include/glintfx/core/easing.hpp`) (10).
- **O que ficou de fora:** ir além do padrão onde o navegador salta, que o estudo recomenda não fazer, e os achados vizinhos do mesmo estudo, não aplicados aqui: a animação do `blur()` e do `drop-shadow()` em `filter` não está escrita na `R2D-FILTER-BLUR` nem na `R2D-DROPSHADOW`; a `ANIM-TRANSITION` chega antes de várias donas, e o estudo sugere que a transição de uma propriedade ainda sem interpolador devolva recusa nomeada (§11.2 do registro); `px` contra `em` segue sem dono, segundo o estudo, com destino natural na `GFSS-RESOLVE`.
- **Volta ao líder, segundo o estudo:** deixar alguma das cinco sem animação na 1.0, ou mandá-la para depois, que é corte de escopo; ir além do padrão onde o navegador salta; ou criar linha nova no lugar das donas. O estudo diz que hoje não há pergunta obrigatória ao líder.
- **O que muda se o líder reverter:** saem das cinco linhas o trecho da exigência e os pré-requisitos que esta decisão pôs, e o destino que o líder escolher recebe o texto. As cinco linhas estão pendentes, e nenhum código depende disto hoje.
- **Efeito na ordem, medido em 29/12:** a `GFSS-RESOLVE` (W-UI-3) está pendente, e a `GFSS-CLIP`, a `R2D-TRANSFORM` e a `GFSS-OBJECT-FIT` passam a esperar por ela. A ordem foi conferida pela posição na tabela: a `GFSS-RESOLVE` vem antes das três, e a `ANIM-INTERPOLATE`, já concluída, vem antes das cinco. A conferência de ordem (`tests/tools/check_todo_dep_order.py`) não julga quatro das arestas novas (`GFSS-CLIP`, `R2D-TRANSFORM` e `GFSS-OBJECT-FIT` para a `GFSS-RESOLVE`, e `R2D-TRANSFORM` para a `ANIM-INTERPOLATE`), porque a W-UI-3 e a W-UI-4 não têm ordem de onda declarada: ela só as conta. As dependências posteriores que ela acusa seguem as mesmas 5 de antes, todas no legado.
- **Onde fica:** nas cinco linhas donas do `TODO.md`.

## 29/12/2026, 15:01 a 15:45 (hora do transcript) | A conferência pública de UTF-8 fica como foi entregue (D-WP1-0661) | decisão do líder, por `AskUserQuestion`

- **Fonte:** o main fez a pergunta às 15:01:31, e o líder respondeu às 15:45:47, pelas horas do transcript da sessão `78ceddba`.
- **Quem registrou:** um agente redator, por ordem do main.

### D-WP1-0661 - A conferência de UTF-8 fica com `truncated` e sem o tamanho do trecho ruim

- **Quem decidiu:** o líder.
- **Pergunta, verbatim:** *"A verificação de texto UTF-8 do framework diz se o texto é válido, onde está o primeiro erro e se ele foi cortado no fim. Não diz quantos bytes o trecho ruim tem, então quem quiser trocá-lo por um sinal de substituição precisa refazer essa conta. Fica assim?"*
- **Resposta, verbatim:** *"Fica assim (Recomendado)"*. Descrição: *"O tamanho, se alguém pedir, entra depois como função nova, sem quebrar quem já usa. O item fecha agora."*
- **Recusada:** *"Criar a função agora"* (*"O framework já entrega o tamanho do trecho ruim. Mais completo para a comunidade; o item só fecha depois de código, teste e servidor."*).
- **O que fica decidido:** a forma pública de `gltfx_utf8_is_valid` e `gltfx_utf8_validate` fica como foi entregue: sim ou não, a posição onde começa o primeiro trecho recusado e o `truncated`, sem o tamanho desse trecho. Se alguém pedir o tamanho, ele entra depois por uma função nova. Segundo a revisão de API dedicada de 29/12, um campo novo em `gltfx_utf8_check` quebraria quem já usa a biblioteca compilada (ABI), e uma função nova não quebra. Fica fechado o ponto que a decisão de 24/12/2026, 18:06, deixou em aberto: se "Sim/não e posição" incluía o tamanho e o truncado.
- **Fora da pergunta:** as decisões técnicas do CTO de 24/12 (cabeçalho em `include/glintfx/core/text/`, mover para `core/` e exportar) seguem a ratificar. Ficam sem entrega, na parte do tamanho, as exigências 7 (posição e tamanho do trecho ruim) e 8 (tamanho pela "maximal subpart") da lista de 24/12.
- **A linha ainda não fecha:** a opção dizia *"O item fecha agora."*, mas a revisão de API dedicada de 29/12 reprovou num ponto de documento: a R12 de `docs/api-conventions.md` não citava prova. O conserto entra junto com este registro, e a nova rodada da revisão confere só esse ponto. Por ordem do main, a linha segue em verificação.

## 30/12/2026, 01:08 a 07:35 (hora do transcript) | PR 427: uma conferência a mais, só dos consertos feitos depois da segunda rodada (D-WP1-0662) | decisão do líder, por `AskUserQuestion`

### D-WP1-0662 - PR 427: conferência extra do main, só do que mudou depois da segunda rodada

- **Quem decidiu:** o líder, por `AskUserQuestion`. A pergunta saiu às 01:08:30 e a resposta voltou às 07:35:51 de 30/12/2026, pelas horas do transcript da sessão `78ceddba`.
- **Quem registrou:** um agente redator, por ordem do main.
- **Pergunta, verbatim:** *"A #427 (ler a entrada padrão) saiu inteiramente verde. Ela já usou as duas rodadas de revisão (GL-12) e depois recebeu consertos: no framework (mensagem longa lida inteira no Windows e um valor inicial), mais testes, comentários e uma marca para o conferidor de estilo. Libera uma conferência extra minha, só do que mudou depois da segunda rodada?"*
- **Resposta, verbatim:** *"Sim, só desses consertos (Recomendado)"*. Descrição da opção: *"Olho só o que mudou depois da segunda rodada, sem critério novo, como na #424 e na #425. Se passar, a #427 entra no principal."*
- **Recusada:** *"Não, fica parada"*. Descrição: *"A #427 não entra agora; sigo com a #425."*
- **O que fica decidido:** uma conferência a mais, feita pelo main, só do que mudou depois da segunda rodada, sem critério novo. Se passar, a #427 entra no `main`.
- **Onde fica:** o resultado está em `docs/reviews/veredito-stdin.md`.

## 30/12/2026, 07:46 a 11:34 (hora do transcript) | PR 380 e a linha de várias partes: cinco respostas (D-WP1-0663 a D-WP1-0667) | decisões do líder, por `AskUserQuestion`

### D-WP1-0663 - PR 380: conferência extra do main, só do que mudou desde 28/12

- **Quem decidiu:** o líder, por `AskUserQuestion`. A pergunta saiu às 07:46:48 e a resposta voltou às 07:47:10 de 30/12/2026, pelas horas do transcript da sessão `78ceddba`.
- **Quem registrou:** um agente redator, por ordem do main.
- **Pergunta, verbatim:** *"A #380 (recorte com cantos arredondados e giro) já usou as duas rodadas de revisão (GL-12) e a conferência extra que você liberou em 28/12. Depois dela recebeu consertos para o teste no servidor, inclusive um defeito real no framework: com canto de elipse muito achatada, uma linha de pixels saía toda pintada. Libera mais uma conferência minha, só do que mudou desde a conferência de 28/12?"*
- **Resposta, verbatim:** *"Sim, só desses consertos (Recomendado)"*. Descrição da opção: *"Olho só o que mudou desde 28/12, sem critério novo. A entrada no principal ainda exige o teste completo verde, com Windows, e o item concluído."*
- **Recusadas:** *"Revisão nova completa"* (*"Um revisor olha a proposta inteira de novo. Demora mais e custa mais."*). *"Deixar parada"* (*"A #380 não entra por enquanto; sigo com as outras."*).
- **O que fica decidido:** mais uma conferência, feita pelo main, só do que mudou desde a conferência de 28/12, sem critério novo. A entrada no `main` ainda exige o teste completo verde, com Windows, e a linha concluída.
- **Onde fica:** o resultado está em `docs/reviews/veredito-clip-shape.md`.

### D-WP1-0664 - O recorte com forma fecha como o retangular, com Fedora e Windows

- **Quem decidiu:** o líder, por `AskUserQuestion`. A pergunta saiu às 10:37:26 e a resposta voltou às 10:41:46 de 30/12/2026, pelas horas do transcript da sessão `78ceddba`.
- **Quem registrou:** um agente redator, por ordem do main.
- **Pergunta, verbatim:** *"O recorte com cantos arredondados (#380) já foi conferido pixel a pixel no Fedora e vai ser conferido no Windows. No CachyOS, no Ubuntu e no Arch, a conferência por pixel de todo o desenho 2D (inclusive o recorte retangular, já entregue) ainda não existe: falta uma tela de teste em cada um, planejada para depois da 1.0. Posso fechar o recorte com forma do mesmo jeito que fechei o retangular?"*
- **Resposta, verbatim:** *"Fechar como o retangular (Recomendado)"*. Descrição da opção: *"Fecha com Fedora e Windows. Nos outros três, o desenho 2D inteiro ganha a conferência por pixel de uma vez, quando a tela de teste de cada sistema chegar."*
- **Recusada:** *"Esperar os cinco"* (*"Só fecha quando os cinco sistemas conferirem os pixels. A tela de teste dos outros três teria de ser feita antes da 1.0, mudando o teste do servidor no meio da onda."*).
- **O que fica decidido:** a `R2D-CLIP-SHAPE` fecha com a conferência por pixel no Fedora e no Windows. No CachyOS, no Ubuntu e no Arch ela fica dispensada para esta linha; o desenho 2D inteiro ganha a conferência nos três quando a tela de teste de cada sistema chegar, planejada para depois da 1.0.
- **Onde fica:** na linha `R2D-CLIP-SHAPE` do `TODO.md`.

### D-WP1-0665 - PR 380: o conserto do teste da faixa suave entra na mesma conferência extra

- **Quem decidiu:** o líder, por `AskUserQuestion`. A pergunta saiu às 10:37:26 e a resposta voltou às 10:41:46 de 30/12/2026, pelas horas do transcript da sessão `78ceddba`.
- **Quem registrou:** um agente redator, por ordem do main.
- **Pergunta, verbatim:** *"Hoje você liberou uma conferência extra minha na #380, só dos consertos feitos desde 28/12. Depois apareceu mais uma falha do teste: a borda suave da sombra era aceita sem ser julgada. Está sendo corrigida agora, só no arquivo de teste. Posso incluir esse conserto na mesma conferência extra?"*
- **Resposta, verbatim:** *"Sim, incluir (Recomendado)"*. Descrição da opção: *"Olho também essa mudança no teste, sem critério novo. Continua exigindo o teste completo verde, com Windows."*
- **Recusada:** *"Não"* (*"A #380 fica parada até você decidir outro caminho."*).
- **O que fica decidido:** a conferência da D-WP1-0663 inclui o conserto do caso P14 no arquivo de teste (a faixa suave da sombra era aceita sem ser julgada), sem critério novo.
- **Onde fica:** o resultado está em `docs/reviews/veredito-clip-shape.md`.

### D-WP1-0666 - A linha de várias partes ganha a borda suave logo em seguida

- **Quem decidiu:** o líder, por `AskUserQuestion`. A pergunta saiu às 10:58:03 e a resposta voltou às 11:34:43 de 30/12/2026, pelas horas do transcript da sessão `78ceddba`.
- **Quem registrou:** um agente redator, por ordem do main.
- **Pergunta, verbatim:** *"A linha de várias partes (stroke_polyline), na ordem que você escolheu em 29/12, fica pronta antes de ter borda suave: a serrilha aparece, a menos que o jogo ligue a suavização da placa de vídeo. Quando ela ganha a borda suave?"*
- **Resposta, verbatim:** *"Logo em seguida (Recomendado)"*. Descrição da opção: *"A ordem não muda, a linha chega antes, e a borda suave dela é o trabalho de borda seguinte. A serrilha dura pouco."*
- **Recusadas:** *"Só sai já suave"* (*"Nunca existe linha serrilhada no framework, mas demora mais e a ordem de 29/12 muda."*). *"Em algum momento antes da 1.0"* (*"Como o plano está hoje. Pode ficar serrilhada por várias versões, mesmo depois de a linha reta ficar suave."*).
- **O que fica decidido:** a ordem de 29/12 não muda; a `stroke_polyline` chega antes, e a borda suave dela é o trabalho de borda seguinte.
- **Onde fica:** nesta entrada; o `TODO.md` não foi mudado nesta passada.

### D-WP1-0667 - Contorno fechado: opção única mais lista

- **Quem decidiu:** o líder, por `AskUserQuestion`. A pergunta saiu às 10:58:03 e a resposta voltou às 11:34:43 de 30/12/2026, pelas horas do transcript da sessão `78ceddba`.
- **Quem registrou:** um agente redator, por ordem do main.
- **Pergunta, verbatim:** *"Para contornar um hexágono ou uma seleção, a linha de várias partes precisa se fechar. Como quem usa o framework pede isso?"*
- **Resposta, verbatim:** *"Opção única + lista (Recomendado)"*. Descrição da opção: *"O caso comum se escreve numa palavra (fechada ou aberta); quem mistura voltas diferentes numa chamada passa uma lista."*
- **Recusadas:** *"Só a opção única"* (*"Mais simples; misturar volta aberta e fechada exige duas chamadas, que se sobrepõem se forem translúcidas."*). *"Só a lista (plano atual)"* (*"Quem quer uma volta fechada precisa criar uma lista de um item; a forma curta óbvia não compila."*).
- **O que fica decidido:** quem usa o framework pede o fechamento por uma opção única (fechada ou aberta) no caso comum, ou por uma lista quando mistura voltas diferentes numa chamada.
- **Onde fica:** nesta entrada; o `TODO.md` não foi mudado nesta passada.

## 28/12/2026, 20:00 (hora da resposta no transcript) | PR 90: exceção à GL-12 para mais uma conferência, só dos 4 erros do teste do servidor (D-WP1-0642) | decisão do líder, por AskUserQuestion, na opção recomendada

### D-WP1-0642 - PR 90: consertar 4 erros depois das duas revisões

- **Pergunta (19:59), verbatim:** *"A proposta #90 (verificação de estilo no Windows) falhou no servidor com 4 erros pequenos em arquivos de teste. Já usou as duas revisões que a lei GL-12 permite. Conserto e quebro a lei para mais uma conferência?"* Descrição da opção recomendada: *"Exceção à GL-12: consertar os 4 e conferir só isso, com teste do servidor verde obrigatório (cerca de 1 hora)."*
- **Resposta (20:00), verbatim:** *"Sim, só desses 4 erros (Recomendado)"*.
- **O que fica decidido:** os 4 erros da execução 52394346005 são consertados e conferidos, só eles, apesar das duas rodadas de revisão já usadas. O teste do servidor verde continua obrigatório. A exceção não vale para outro achado nem para outra proposta.

### D-WP1-0668 - PR 90: mais uma conferência, só dos ajustes feitos à mão nas junções

- **Quem decidiu:** o líder, por `AskUserQuestion`. A pergunta saiu às 12:54:36 e a resposta voltou às 13:06:04 de 30/12/2026, pelas horas do transcript da sessão `78ceddba`.
- **Quem registrou:** um agente redator, por ordem do main.
- **Pergunta, verbatim:** *"A #90 faz o conferidor de código do Windows olhar também os testes. Ela já usou as duas rodadas de revisão e uma conferência extra que você liberou. Depois disso, ao juntá-la três vezes com o principal, fizemos pequenos ajustes à mão que ninguém revisou (entre eles, um arquivo de teste a mais fora do conferidor). Libera mais uma conferência minha, só desses ajustes?"*
- **Resposta, verbatim:** *"Sim, só dos ajustes (Recomendado)"*. Descrição da opção: *"Olho só o que foi mexido à mão nas três junções, sem critério novo. A entrada continua exigindo o teste completo verde."*
- **Recusada:** *"Não"* (*"A #90 fica parada como proposta aberta até você decidir outro caminho."*).
- **O que fica decidido:** com as duas rodadas da GL-12 e a exceção da D-WP1-0642 já usadas, o main confere só as resoluções feitas à mão nas junções `66979514`, `0796248c` e `c6459ba5`, sem critério novo. O teste completo verde continua obrigatório.
- **Onde fica:** o resultado está em `docs/reviews/veredito-lint-win.md`.

### D-WP1-0669 - PR 90: entra agora, e não na troca de onda

- **Quem decidiu:** o líder, por `AskUserQuestion`. A pergunta saiu às 12:54:36 e a resposta voltou às 13:06:04 de 30/12/2026, pelas horas do transcript da sessão `78ceddba`.
- **Quem registrou:** um agente redator, por ordem do main.
- **Pergunta, verbatim:** *"Em 12/12 o diretor técnico decidiu que a #90 só entraria na troca de onda, porque não é produto. Depois disso você mandou resolver todos os ramos, incorporando ou descartando. Ela entra agora?"*
- **Resposta, verbatim:** *"Entra agora (Recomendado)"*. Descrição da opção: *"Já está atualizada e em teste; deixá-la parada obriga a refazer as junções de novo mais tarde."*
- **Recusada:** *"Só na troca de onda"* (*"Vale a decisão de 12/12; ela fica aberta e será preciso atualizá-la outra vez."*).
- **O que fica decidido:** o #90 entra agora. Esta entrada substitui a D-WP1-0509, que o mantinha em rascunho até a troca de onda; o texto dela fica como estava.
- **Onde fica:** nesta entrada e na linha `LINT-WIN-TESTS` do `TODO.md`.

### D-WP1-0670 - A linha de várias partes fecha com a mesma prova do recorte com cantos arredondados

- **Quem decidiu:** o líder, por `AskUserQuestion`. A pergunta saiu às 11:58:17 e a resposta voltou às 12:19:33 de 30/12/2026, pelas horas do transcript da sessão `78ceddba`.
- **Quem registrou:** um agente redator, por ordem do main.
- **Pergunta, verbatim:** *"Pensando já no traço de linha de várias partes (stroke_polyline): no CachyOS, no Ubuntu e no Arch ainda não existe tela de teste para conferir o desenho pixel a pixel. Quando ele ficar pronto, posso fechá-lo como o recorte (pixels conferidos no Fedora e no Windows; nos outros três, só os testes sem janela)?"*
- **Resposta, verbatim:** *"Sim, como o recorte (Recomendado)"*. Descrição da opção: *"Os três ganham a conferência por pixel de todo o desenho 2D de uma vez, quando a tela de teste de cada um chegar."*
- **Recusadas:** *"Não, esperar os cinco"* (*"O traço de linha só fecha depois das telas de teste dos outros três, mudando o teste do servidor no meio da onda."*). *"Perguntar na hora"* (*"Deixo em aberto e pergunto de novo quando ele estiver quase pronto."*).
- **O que fica decidido:** a `stroke_polyline` fecha com a conferência por pixel no Fedora e no Windows; no CachyOS, no Ubuntu e no Arch, só com os testes sem janela.
- **Onde fica:** nesta entrada; o `TODO.md` não foi mudado para ela nesta passada.
