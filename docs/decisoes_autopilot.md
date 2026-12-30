# Registro de decisões do autopilot (GlintFx)

Arquivo só de acréscimo. Uma correção, ratificação ou revogação é uma nova entrada que cita o título da original. Formato e regras: `protocolo.md` do plugin bigtech, seção 6.

**Sobre as referências locais.** Este registro cita dois tipos de fonte que ficam fora do git: `.trabalho/...` é a pasta de trabalho local de cada sessão (gitignorada, uma por agente ou ramo), e `scratchpad/...` é a pasta temporária local da sessão que orquestrou a decisão. Nenhum desses arquivos é versionado, então quem lê o repositório público não os alcança; a entrada diz de onde veio a informação para quem tiver a pasta local, e o conteúdo que importa vive no próprio registro ou no ramo citado.

### 2026-12-22 13:01 -0300 | Onde mora o registro de decisões do autopilot | ratificada pelo líder
- Pergunta: o protocolo manda registrar no arquivo do campo `decisoes` da bandeira (`docs/decisoes_autopilot.md`, dentro do repositório); a regra do projeto diz que o orquestrador não escreve no repositório e que registro de decisão vai por ramo, nunca direto ao `main`. Qual vale?
- Opções: (1) seguir o protocolo e anotar neste arquivo; (2) manter o registro só no scratchpad, fora do repositório.
- Escolha: (1), com a ressalva de que este arquivo fica só na árvore de trabalho da sessão principal até um agente especialista levá-lo a um ramo de PR; nada é empurrado direto ao `main`.
- Por quê: o líder ordenou "faça o que o plugin pediu" (22/12/2026, ~13:00) depois de eu expor o conflito; a ordem expressa dele vence a minha leitura da regra do projeto.
- Porta: mão dupla
- Custo de reverter: apagar o arquivo não commitado, ou descartar o ramo que o levar.
- Decidiu: o líder (ordem expressa); anotado pelo orquestrador.
- Fontes: protocolo.md (seção 6); ordem do líder no chat.

### 2026-12-22 13:11 -0300 | PR #265: declarar a varredura do portão novo no seletor do CI | a ratificar
- Pergunta: o CI do #265 falhou no passo "Decidir o modo do envio (E3)" porque tests/tools/check_exit_code_sabotage.py percorre a árvore sem linha em tools/ci/varreduras-de-arvore.txt. Consertar com um commit mínimo ou levar à fila do líder?
- Opções: (1) commit novo só com a linha declarada, empurrado ao ramo do PR; (2) esperar o líder; (3) rerun (descartada: o log prova defeito de código, não de ambiente, GL-47).
- Escolha: (1), por um implementador, com prova local do seletor antes e depois; o líder é avisado no resumo.
- Por quê: é falta de declaração exigida pelo próprio seletor, uma linha, reversível; não é rodada de revisão nem muda critério.
- Porta: mão dupla
- Custo de reverter: reverter o commit no ramo do PR.
- Decidiu: orquestrador (classe R, escopo já ordenado pelo líder: manter os PRs aprovados mesclando com CI verde).
- Fontes: log do run 51075965617 (job 157722342492); cabeçalho de tools/ci/varreduras-de-arvore.txt.

### 2026-12-22 15:20 -0300 | Guarda G3 (lote 13): variante `if 0 > 1:` vira limite declarado | a ratificar
- Pergunta: o revisor da rodada 2 do G3 aprovou L1, L2, L4, L5 e L6 e L3 na forma literal (`if False:`), mas reprovou a variante `if 0 > 1: _check_selftest_ran(...)` (guarda desligada por expressão não constante e sempre falsa) nos 3 portões. Terceira rodada ou limite declarado?
- Opções: (1) limite declarado no PR e no TODO; (2) terceira rodada mínima (GL-12 exige o líder); (3) reprovar e não empurrar.
- Escolha: (1), pela regra do líder de 22/12 ~10:25 ("Lista fechada na rodada 2"): o que o revisor acha fora da lista escrita antes vira limite declarado, não reprovação. A variante não estava na lista (L3 dizia `if False:` ou comentar).
- Por quê: a regra já foi decidida pelo líder; o conserto é barato (comparar o `test` do If com `ast.dump` esperado), então fica registrado como item de follow-up.
- Porta: mão dupla
- Custo de reverter: um commit novo por portão no ramo w9c-lote13-guard-g3-2212 antes do push.
- Decidiu: orquestrador (classe R, aplicação de regra já ordenada pelo líder).
- Fontes: relatório do revisor a08908241d86dd35e (rodada 2, head 521d5859); ordem do líder de 22/12 ~10:25 (AskUserQuestion "Lista fechada na rodada 2").

### 2026-12-22 15:50 -0300 | Guarda G1b (lote 13): X13 e contagem de mutantes viram limite declarado | a ratificar
- Pergunta: o revisor da rodada 1 do G1b reprovou os 8 portões pelo critério C5: o mutante X13 (a chamada da guarda removida do bloco `__main__` E da cópia esperada dentro do mesmo arquivo) passa rc 0 em 7 portões, X13b idem no configure; e a contagem "16 de 17" dos commits não confere (o revisor mediu 16 de 18, e 12 de 15 no configure). Mandar rodada 2 ou declarar?
- Opções: (1) declarar X13/X13b como o corte duplo coordenado já aceito pelo líder em 22/12 12:44 e declarar a contagem no corpo do PR; (2) rodada 2 para ancorar o bloco esperado fora do arquivo (não resiste a reescrita coordenada de qualquer forma); (3) reescrever as mensagens de commit (exige commit novo, sem amend).
- Escolha: (1). X13 é a mesma classe do "corte duplo coordenado" (a guarda e a prova dela removidas juntas), que o líder aceitou como limite; a contagem errada é fato medido e fica declarada no PR.
- Por quê: o líder fechou a regra "lista fechada na rodada 2" e aceitou o desvio; ancorar fora do arquivo não elimina a reescrita coordenada e contraria a decisão de manter o molde.
- Porta: mão dupla
- Custo de reverter: abrir fatia de ancoragem externa depois, por portão.
- Decidiu: orquestrador (classe R, aplicação de decisão já tomada pelo líder).
- Fontes: relatório do revisor a331eab07e3fe3572 (G1b, rodada 1, head 80fdd430); AskUserQuestion de 22/12 ~12:44 ("Aceitar o desvio, 4 PRs por tipo de pino").

### 2026-12-22 16:25 -0300 | Guarda G2c (lote 13): corte duplo "despacho + corpo da guarda" vira limite declarado | a ratificar
- Pergunta: o revisor da rodada 1 do G2c reprovou os 5 scripts só pelo achado A1: neutralizar o despacho do `--selftest` E o corpo da guarda (`if False:` dentro dela) deixa o selftest mudo com rc 0, o que a lista de limites não nomeava (ela falava de remover a chamada). Rodada 2 ou declarar?
- Opções: (1) declarar como o corte duplo coordenado já aceito pelo líder e registrar A2 a A5 como menores no PR; (2) rodada 2 para ancorar o corpo da guarda; (3) reprovar.
- Escolha: (1). É a mesma classe do corte duplo (a guarda e a prova dela cortadas juntas) que o líder aceitou em 22/12 12:44; o revisor mediu 40 de 40 mutantes simples mortos com rc 1 e 36 deles com veredito nomeado. Menores declarados: A2 (4 de 5 scripts mostram "FALHOU (ver acima)" sem nomear o controle no mutante que reprova um controle, texto já existente na base), A3 (despacho `if False:` sai rc 1 com "usage"), A4 (o limite "sys.exit(0) antes da entrada sobrevive" está superdeclarado: a guarda o pega), A5 (as contagens "30/30" e "15 de 15" das mensagens de commit contam execuções do selftest, não controles impressos).
- Por quê: regra do líder "lista fechada na rodada 2" e aceite do desvio; mesma decisão já tomada para o G1b.
- Porta: mão dupla
- Custo de reverter: um commit novo por script no ramo w9c-lote13-guard-g2c-2212 antes do push.
- Decidiu: orquestrador (classe R, aplicação de decisão já tomada pelo líder).
- Fontes: relatório do revisor a0b53b9ea43f2d7dd (G2c, rodada 1, head fcacd202); AskUserQuestion de 22/12 ~12:44 ("Aceitar o desvio, 4 PRs por tipo de pino"); entrada do G1b de 15:50 neste arquivo.

### 22/12/2026 17:11 -0300 | Guarda G1a (lote 13): corte duplo "controle de fiação desligado + guarda removida" vira limite declarado | a ratificar
- **Pergunta:** o revisor de rodada 1 do G1a mediu que desligar a chamada do controle de fiação (ou do controle de entrada) junto com a remoção da guarda do bloco `__main__` deixa o selftest mudo com rc 0 (4 de 4 em dois portões), e pediu aceite explícito. Reprovar ou declarar?
- **Opções:** (a) declarar como limite, mesma classe do corte duplo que o líder já aceitou em 12:44; (b) reprovar e pedir vigia da presença dos controles em 8 portões (outra rodada, sem proteção contra o corte duplo mesmo assim).
- **Escolha:** (a). O corte exige duas edições coordenadas no mesmo arquivo, o mesmo custo do limite aceito; cada corte isolado é pego ou deixa a guarda disparando.
- **Por quê:** consistência com a decisão do líder de 12:44 ("Aceitar o desvio") e com a regra de 10:25 (o que fica fora da lista fechada vira limite declarado, não reprovação).
- **Porta:** de duas vias (a guarda pode ganhar um vigia da presença dos controles depois). **Custo de reverter:** uma fatia pequena por portão.
- **Decidiu:** main (classe R, autopilot). **Fontes:** relatório do revisor do G1a (22/12 17:11), contagens 70 de 80 mortos, 24 de 80 vivos (3 por portão).

### 2026-12-22 17:54 -0300 | Guarda G1g (lote 13): ramo de falha do controle não exercitado vira limite declarado | a ratificar
- **Pergunta:** o revisor de rodada 1 do G1g reprovou (A1, "bloqueante, tautologia"): desligar sozinha a comparação da fiação (M6) ou silenciar sozinho o ramo de falha do controle (M12) deixa rc 0, e nenhum teste exercita o ramo de falha do controle; M12 mais a remoção da guarda do fim (X1) imprime FALHOU com rc 0. Reprovar e abrir rodada 2, ou declarar?
- **Opções:** (a) declarar como limite, mesma classe do corte duplo e do "controle desligado" já aceitos (G1a, G1e, G1f); (b) rodada 2 pedindo ao controle que execute o próprio ramo de falha com um caso forçado, nos 5 scripts.
- **Escolha:** (a). M6 e M12 isolados não injetam falha nenhuma (a fiação real continua correta), então rc 0 é o resultado certo, e os revisores do G1e e do G1f os trataram como mutante equivalente; X1 é corte duplo (duas edições coordenadas). Reprovar só o G1g seria critério diferente do aplicado aos outros portões do lote.
- **Por quê:** regra do líder de 10:25 (o que fica fora da lista fechada vira limite declarado) e decisão de 12:44 ("Aceitar o desvio"). O desenho mais forte (controle que testa o próprio ramo de falha) fica registrado como fatia futura para o lote inteiro.
- **Porta:** de duas vias. **Custo de reverter:** uma fatia pequena por portão, sobre todo o lote 13 e não só o G1g.
- **Decidiu:** main (classe R, autopilot). **Fontes:** relatório do revisor do G1g (22/12 17:53): 10 mortos de 14 por script, 3 execuções por script (não 30), menores A2 a A5; achado A1 acima.

### 2026-12-22 18:04 -0300 | Guarda G1c (lote 13): f1 e handler que engole SystemExit no layer_direction viram limite declarado | a ratificar
- **Pergunta:** o revisor de rodada 1 do G1c aprovou sem bloqueante, mas pediu decisão do líder sobre A3 (nenhum controle reprova `failure = None`, mutante f1, vivo nos 6 portões) e declarou A4 (no `check_layer_direction`, que não tem ramo de fim, um handler `except SystemExit: pass` deixa rc 0 com "controle GUARDA DA ENTRADA FALHOU" impresso, com um corte só). Corrigir antes de abrir o PR ou declarar?
- **Opções:** (a) declarar os dois como limite no corpo do PR; (b) rodada 2 com o desenho do G1f (`os._exit(1)` no controle) nos 6 portões.
- **Escolha:** (a). f1 é o mutante equivalente já aceito nos outros lotes (a fiação real continua correta, nada a reprovar); A4 é a classe "guarda que sai 0 engole o rc 1", declarada e aceita pelo líder em 12:44. O desenho `os._exit` fica como fatia futura para o lote inteiro (mesma lacuna que o G1g).
- **Por quê:** consistência com a regra de 10:25 e com G1e/G1f/G1g; reprovar só o G1c seria critério diferente.
- **Porta:** de duas vias. **Custo de reverter:** uma fatia pequena por portão sobre todo o lote 13.
- **Decidiu:** main (classe R, autopilot). **Fontes:** relatório do revisor do G1c (22/12 18:02): 13/14 mortos nos 5 portões com ramo de fim e 9/11 no layer_direction, GL-45 conferido com PATH falso (0 chamadas de compilador), contagens "17 de 18" e "30/30" dos commits não conferem.

### 22/12/2026 18:17 -0300 | G45 rodada 2: desfazer a docstring antes do controle e declarar o limite | a ratificar
- **Pergunta:** o revisor da rodada 2 do lote G45 reprovou o commit 24a88bb9 (docstring de `selftest_main` movida para antes do controle em check_layers_oracle.py): o `_wiring_mismatch` lê `body[0]` e passa a rejeitar a forma, então o `--selftest` do portão sairia rc 1 no CI. A causa foi a ordem do main (item A2 da lista fechada, achado cosmético da rodada 1), não o implementador.
- **Opções:** (a) reverter o commit do A2 e declarar a docstring solta como limite; (b) pôr o controle primeiro e converter a docstring em comentário; (c) fazer o `_wiring_mismatch` pular a docstring.
- **Escolha:** (a). O arquivo volta byte a byte ao estado de 0b516ac1, que o revisor da rodada 1 mediu com "controle GUARDA DA ENTRADA OK". Resta da rodada 2 só o `import os` em extract_oracle_report.py e check_nodiscard_rslt.py, confirmado pelo revisor da rodada 2 (caminho de falha sem NameError; sem o import, NameError).
- **Por quê:** (b) e (c) mexem em código novo depois de duas rodadas, e uma terceira rodada é do líder; (a) devolve um estado já medido e só carrega um defeito cosmético (docstring que vira expressão solta).
- **Porta:** de duas mãos. **Custo de reverter:** um commit.
- **Decidiu:** main (classe R, autopilot). **Fontes:** relatório do revisor da rodada 2 (a24e1bb246bf1d8ae), relatório da rodada 1 (a5a7acd4cebb32b55), GL-12.

### 22/12/2026 18:49 -0300 | Visão simétrica e passo que aceita a célula de destino (acréscimos baratos do mapa) | a ratificar
- **Pergunta:** a consulta de campo de visão do mapa deve ser simétrica (quem é visto também vê) e o passo resolvido deve aceitar a célula de destino além da direção? Surgiu das duas perguntas do GusWorld de 22/12 (inbox/glintfx, arquivada no bus às 18:39).
- **Opções:** (a) simétrica e destino aceito; (b) forma clássica e só a direção; (c) deixar para quando houver medição.
- **Escolha:** (a), só como RECOMENDAÇÃO do CTO para a especificação, sem escrever código nem mudar TODO.md agora; ambos são acréscimos que não mudam formato já publicado.
- **Por quê:** o CTO (Caetano, 22/12 18:44) as classificou como aditivas e baratas; nenhum código de mapa existe ainda (W11a pendente), então nada se perde se o líder decidir o contrário.
- **Porta:** de duas mãos. **Custo de reverter:** uma linha de especificação.
- **Decidiu:** main com o CTO (classe R). **Fontes:** relatório do CTO (a1744c6aa037d1635) e .trabalho/cto-gus-fov-2212-tmp/analise.md.

### 22/12/2026 18:51 -0300 | Visão em leque, retorno da lista e bloqueio entre personagens: decididas PELO LÍDER | decidida pelo líder (não é classe R)
- **Pergunta:** as três decisões de API do mapa pedidas pelo GusWorld (mensagem de 22/12 18:27), levadas ao líder por AskUserQuestion às 18:51, com a recomendação do CTO.
- **Escolha do líder (verbatim das opções):** "Framework devolve tudo, jogo recorta (Recomendado)"; "Jogo reserva o espaço, framework preenche (Recomendado)"; "Sim, o jogo informa quem bloqueia em cada consulta (Recomendado)".
- **Efeito:** acrescentar o pass_mask à MAP-FOV, dar à MAP-STEP-RESOLVE o pré-requisito MAP-COLLIDE-OBJ e a lista de bloqueadores por consulta à MAP-STEP-RESOLVE e à MAP-SWEEP, no TODO.md (W11a, ainda pendente). GusWorld e mapeditor avisados pelo bus (GL-33). Simétrica e destino aceito: classe R acima (18:5x).
- **Fontes:** .trabalho/cto-gus-fov-2212-tmp/analise.md; relatório do CTO a1744c6aa037d1635.

### 22/12/2026 19:2x -0300 | Sombra de sprite pelo recibo do atlas: decidida PELO LÍDER | decidida pelo líder (não é classe R)
- **Pergunta:** a sombra projetada de sprite ganha uma chamada pelo recibo do atlas (como `draw_atlas_image`, `draw_atlas_quad` e `draw_atlas_nine_patch`), que recusa recibo vencido? Surgiu da pergunta do GusWorld de 22/12 19:04 (`R2D-SPRITE-SHADE`); o uso dele, com folha fixa, não precisa.
- **Escolha do líder (verbatim da opção):** "Chamada pelo recibo, fora da onda agora (Recomendado)".
- **Efeito:** entra no `TODO.md` como linha nova, sem data e sem onda definida agora; a linha é acrescentada por agente em PR próprio (não no #280). Pesquisa: Godot, Unity, LÖVE e libGDX deixam o recorte solto; só o Skia checa geração por célula (código-fonte); nenhuma fonte achada para sombra.
- **Fontes:** `.trabalho/cto-gus-sombra-2212-tmp/analise.md` (seção E) e `.trabalho/pesquisa-atlas-sombra-2212-tmp/pesquisa.md`.

### 2026-12-22 19:43 -0300 | Próxima fatia de produto: GP-EVDEV (EV-2) no caminho principal e ANIM-INTERPOLATE (IN-1, IN-2) na trilha paralela | a ratificar
- Pergunta: qual a próxima fatia de produto depois do lote 13, e o que despachar sem esperar o CI.
- Opções: (a) GP-EVDEV EV-2 mais ANIM-INTERPOLATE IN-1 e IN-2, todos sem API pública e sem dependência do CI (escolhida); (b) EV-1 já (adiada: o main ainda não conferiu a colisão com a revisão pesada da INPUT-EVENTS); (c) WL-SCALE e WIN-SCALE (descartada por ora: provável porta de mão única e a que mais depende da fila e do contêiner).
- Escolha: (a). EV-2 é o decodificador puro do fluxo evdev (portátil, fixture da documentação do kernel, ioctl por porta falsa); IN-1 é a tabela fechada de classe de interpolação; IN-2 interpola escalares na mesma unidade e recusa unidade mista. Implementadores haiku (regra do líder para "outros agentes"), um worktree cada, sem push; revisor separado por PR, até 2 rodadas (N1 pesada nos EV, leve nos IN).
- Por quê: plano do CTO de 22/12 19:35 (.trabalho/cto-proxima-fatia-2212-tmp/plano.md), seção 3 e 5; ordem do líder de 10/12 pôs o controle "antes do mapa"; nada disso cria API pública.
- Porta: de duas mãos (código interno até a GP-MAP e a GFSS-API).
- Custo de reverter: baixo, ramos locais sem push.
- Decidiu: CTO Caetano, conferido pelo main.
- Fontes: plano.md acima; kernel.org input/event-codes e gamepad; MDN color-interpolation-method.

### 2026-12-22 19:43 -0300 | Teto da GL-32, prova do evdev, forma pública do controle e Status do TODO | decidida pelo líder (não é classe R)
- Respostas do líder por AskUserQuestion: "Valem até eu dizer o contrário (Recomendado)" (um caminho principal e uma trilha paralela, congelamento de escopo vigente); "Fixture da documentação do kernel (Recomendado)" (gravação real do Joy-Con fica como lacuna declarada); "Escrever o documento em paralelo, decidir depois (Recomendado)" (proposta de GP-MAP e WIN-GAMEPAD com fontes, nada publicado, decide quando houver as 10 queixas citadas); "Agentes não tocam o TODO, Status em segundo commit (Recomendado)" (leitura nova da L-63: um agente por vez grava o Status num segundo commit do mesmo ramo antes do envio).
- Fontes: plano.md seção 4 (Q0, Q2, Q3) e lote-preparacao.md seção 4 (pergunta 1).

### 2026-12-22 19:59 -0300 | IN-2: renomear a implementação (value_interpolate para value_blend) em vez de mexer no oráculo facade_export_boundary_selftest | a ratificar
- Pergunta: o preci reprova o alvo gfss_value_interpolate_test porque o checker facade_export_boundary_selftest casa nomes de fonte por substring ("interpolate.cpp" está dentro de "value_interpolate.cpp") e vê a fonte de fronteira core/interpolate.cpp sem o link a glintfx::glintfx. O que fazer?
- Opções: (a) renomear os arquivos da IN-2 para um nome que não contenha o da fonte de fronteira (escolhida); (b) corrigir o casamento do checker para token (toca tests/tools, fora do escopo da fatia e arquivo disputado pelos PRs do lote 13); (c) outra forma de compilar a implementação no teste.
- Escolha: (a), nome value_blend. A causa-raiz (casamento por substring no oráculo) fica anotada como defeito para uma fatia própria de oráculo, depois do lote 13.
- Por quê: reversível, não toca arquivo em disputa, destrava a fatia hoje; o defeito real do oráculo é família conhecida (critério largo edita o alvo errado).
- Porta: de duas mãos (nome de arquivo interno).
- Custo de reverter: um git mv.
- Decidiu: main, sobre o relato do implementador IN-2.
- Fontes: relatório do agente a28a2c8cfb3844caa de 22/12 às 20:0x.

### 2026-12-22 21:00 -0300 | IN-1: oito propriedades CSS ficam DISCRETAS na tabela de classificação, porque o TODO não as enumera como interpoláveis | a ratificar
- Pergunta: a tabela de classificação do ANIM-INTERPOLATE (IN-1) deve tratar como interpoláveis as propriedades que o CSS interpola mas o TODO não enumera (transform, filter, backdrop-filter, clip-path, transform-origin, background-position, aspect-ratio, animation-iteration-count)?
- Opções: (a) discretas agora, enumerar depois por fatia própria se o líder quiser (escolhida pelo implementador, conferida pelo main); (b) interpoláveis já, com regra de lista para transform e filter.
- Escolha: (a). Mais três pontos do relatório do IN-1: text-shadow entra como lista de sombra (emenda do TODO); gltfx-Chaos_Seed é inteiro e ficou interpolável por tipo (semanticamente discutível, a revisar); gltfx-Relief_Depth não existe no registro, nada feito.
- Por quê: classificação discreta é o caminho que não promete o que o framework não implementa (GL-40); promover uma propriedade a interpolável depois é aditivo, e rebaixar depois seria quebra de comportamento publicado.
- Porta: de duas mãos enquanto nada foi publicado (a tabela é interna, sem API pública nesta fatia).
- Custo de reverter: editar uma linha da tabela e o teste que varre as 104 propriedades.
- Decidiu: main, sobre o relatório parcial do implementador IN-1 (o preci dele ainda não terminou; a fatia só segue para revisão independente depois do rc 0).
- Fontes: relatório do agente a7ccfbaafb319d600 de 22/12 às 20:5x; plano do CTO em .trabalho/cto-proxima-fatia-2212-tmp/plano.md.

### 2026-12-22 21:06 -0300 | IN-2 segue para commit com o host_alert_gate_test vermelho, porque ele reprova igual no main desta máquina | a ratificar
- Pergunta: o preci --changed da IN-2 terminou com rc 8 só em ctest (host_alert_gate_test). Commitar a fatia ou esperar o conserto desse teste?
- Opções: (a) commitar e declarar a falha no corpo do PR, porque ela é preexistente (escolhida); (b) esperar o conserto do teste e repetir o preci; (c) mexer no teste dentro da fatia (fora de escopo).
- Escolha: (a). Prova: rodei o mesmo comando do teste (check_host_alerts.py --live) num worktree limpo de origin/main e ele reprova igual: o contêiner da casa sai com rc=1 e o erro "run_compositor.sh: usage: run_compositor.sh <socket-name>"; o mesmo teste fica Skipped (exit 77) nos jobs Linux do CI, que rodam dentro de contêiner.
- Por quê: o portão da fatia é o CI (GL-23); os estágios 0 a 5d do preci passaram e a falha não toca o código da fatia. Fica um defeito real do portão de alertas de hospedeiro nesta máquina (o teste vive de uma chamada ao run_compositor.sh sem o argumento), a consertar em fatia própria.
- Porta: de duas mãos (só o commit local, ainda sem push).
- Custo de reverter: um git reset do ramo local, nenhum.
- Decidiu: main, sobre o relatório do agente a28a2c8cfb3844caa e a medição no main limpo.
- Fontes: relatório da IN-2 de 22/12 às 21:0x; saída de .trabalho/../scratchpad/hostalert-main.out.

### 2026-12-22 21:35 -0300 | Correção de texto (wiki e comentário do exemplo shapes) segue para commit com o preci cortado pelo teto, porque o CI é o portão | a ratificar
- Pergunta: o preci --changed do agente de texto terminou com rc 124 (teto de 35 min) no ctest (embed_test, 385 de 601), sem falha de teste. Commitar ou esperar um preci completo?
- Opções: (a) commitar e declarar o limite no corpo do PR (escolhida); (b) repetir o preci com a fila livre; (c) pedir ao líder.
- Escolha: (a). O diff é só texto: uma frase na wiki API-Draw-2D.md e o comentário de cabeçalho de examples/shapes/shapes.cpp (nenhuma linha de código mudou); compilação, selftests e os portões de texto (dash_pubdoc, docs_count_vocab, claim_citations, machine_paths) passaram, todos com rc 0.
- Por quê: o portão da fatia é o CI (GL-23); o teto estourou pela carga da máquina (fila do pesado), não por falha do código; repetir o preci gastaria mais 35 minutos de CPU saturada para provar o que o comentário não muda.
- Porta: de duas mãos (commit local, ainda sem push).
- Custo de reverter: um git reset do ramo local, nenhum.
- Decidiu: main, sobre o relatório do agente a5b11ec2866bdca71.
- Fontes: relatório do agente de texto de 22/12 às 21:3x.

### 2026-12-22 22:21 -0300 | ANIM-INTERPOLATE IN-1: três casos de classe (interpolável, discreta, não animável), compostas já com a classe do padrão e sementes discretas | a ratificar
- Pergunta: a IN-1 deixou 4 pontos ao C-level: (a) compostas (transform, filter, backdrop-filter, clip-path, transform-origin, background-position, aspect-ratio) e animation-iteration-count discretas só porque o TODO não as enumera; (b) text-shadow como lista de sombra; (c) gltfx-Chaos_Seed interpolável por ser inteiro; (d) gltfx-Relief_Depth ausente do registro. Qual é a classificação certa para o framework?
- Opções: (A) classe do padrão CSS já para toda composta, coerente com a sombra, com recusa nomeada enquanto faltar o interpolador (escolhida); (B) tudo sem leitor tipado fica discreto, inclusive a sombra; (C) manter como está.
- Escolha: (A), mais: classe nova not_animatable para as 12 propriedades transition-* e animation-* (padrão CSS Animations 1 e CSS Transitions 1: "not animatable"), com interpolable_time retirada do enum; visibility e display com a regra "o valor mostrado vence" (discrete_shown_wins, função shown_wins_value_at, critério novo I6, vermelho antes de verde); text-shadow mantida como lista de sombra; gltfx-Chaos_Seed discreta (semente é nome, não grandeza; contra-argumento registrado: o seed do feTurbulence é "Animatable: yes"); gltfx-Relief_Depth sem mudança na IN-1, o pedaço da emenda passa para GFSS-BORDER-RELIEF. Resultado: 104 propriedades em 11 classes.
- Por quê: o padrão separa "não animável" de "discreta"; as compostas têm classe interpolável no padrão; (A) é o caminho mais completo (GL-44) e evita que transition: transform pule para quem ainda não conhecemos; a IN-1 cresce em uma função, e a alternativa era mandá-la à IN-2.
- Porta: de duas mãos (R). FATO medido pelo CTO: o cabeçalho é src/gfss/ em namespace detail, a instalação só copia include/glintfx e a IN-2 mesclada não usa o enum; vira promessa pública só na GFSS-API (W10).
- Custo de reverter: por propriedade, uma linha da tabela no .cpp e uma do k_expected; retirar uma classe nova custa o enumerador e o teste de contagem por classe.
- Decidiu: Caetano (CTO, opus), por pesquisa na web, sobre o relatório do implementador e o do revisor independente da IN-1; main registrou. Ficam com o líder: Q-a (escala do pivô de transform-origin, já pendente), Q-b (transição de propriedade discreta corre por padrão ou só por palavra explícita; recomendação: só por palavra explícita) e Q0, que o líder já respondeu em 22/12 às 19:41 ("valem até eu dizer o contrário"), logo as emendas de escopo das fatias W10 a W15 ficam só registradas como desenho.
- Fontes: .trabalho/cto-in1-decisoes-2212-tmp/decisao.md (424 linhas, com 17 links de padrões e MDN); relatório do revisor independente da IN-1 (N1 a N3 aprovados, N4 corrigido em 8b2ee01a).

### 22/12/2026 22:54 -0300 | host_alert_gate: consertar o contêiner da casa em fatia própria | a ratificar

- Pergunta: o teste host_alert_gate_test falha nesta máquina (o ENTRYPOINT da imagem engole o comando do contêiner da casa). Consertar agora?
- Opções: consertar em fatia própria, só com prova hermética; registrar no TODO e deixar.
- Escolha: consertar em fatia própria, vermelho antes de verde no selftest, sem docker.
- Por quê: falha pré-existente desde 13/10, visível desde 20/12; o conserto é de uma linha e não muda o produto.
- Porta: mão dupla.
- Custo de reverter: um revert.
- Decidiu: main, sobre diagnóstico de agente somente leitura.
- Fontes: tests/tools/check_host_alerts.py (create_house_container), tests/container/Containerfile:1327-1328, tests/container/run_compositor.sh:59 e 772.

### 22/12/2026 23:02 -0300 | diagnóstico do teste de mouse (Windows): rótulo reprovado na rodada 2 | a ratificar

- Pergunta: a rodada 2 reprovou um rótulo de texto impresso no caminho de falha; abrir terceira rodada, fechar com limite declarado ou corrigir e conferir?
- Opções: corrigir o texto e o main confere o diff; mesclar com o limite declarado; terceira rodada (proibida pela GL-12).
- Escolha: corrigir o texto (e zerar o registro por caso) e conferir pelo diff, sem terceira rodada.
- Por quê: repete a decisão do líder em 22/12 nos casos iguais ("Corrigir o texto, eu confiro e mesclo"); não altera critério nem caminho de sucesso.
- Porta: mão dupla.
- Custo de reverter: um revert.
- Decidiu: main.
- Fontes: relatórios das revisões 1 e 2; GL-12.

### 22/12/2026 23:30 -0300 | Gamepad A: forma pública do controle (GP-MAP) | a ratificar
- Pergunta: como o jogo lê o controle: nomes dos botões, chegada e foco, analógico, jogadores e camada crua?
- Opções: o pacote recomendado da proposta (A.1a a A.5a); as alternativas de cada ponto (A.1b, A.1c, A.2b, A.2c, A.3b, A.3c, A.4b, A.4c, A.5b, A.5c).
- Escolha: o pacote recomendado, com três ajustes. O número padrão da zona morta é porta de mão única e fica para a fatia, medido. É um número só, igual em todos os sistemas. A forma não depende da P6.
- Por quê: é a forma do SDL3 (lugar e pergunta da letra, conferido no SDL_gamepad.h), da Unity e do kernel; atende as 10 queixas da seção 1; o valor limpo junta-se ao que a Unity e a Bevy dão.
- Porta: mão única (PMU); a revisão de API dedicada continua antes de congelar; a ratificação do líder vem antes de a fatia GP-MAP abrir.
- Custo de reverter: barato antes de a GP-MAP abrir; depois de publicada, quebra quem usa.
- Decidiu: Caetano (CTO), pela ordem do líder de 22/12 ("C-level decide dúvidas"). Se o main ler a resposta do líder das 19:43 ("Escrever o documento em paralelo, decidir depois") como reserva dele, esta entrada vira a recomendação da pergunta a ele.
- Fontes: .trabalho/cto-duvidas-2212-tmp/decisao.md, seção 1; .trabalho/gp-map-win-gamepad-2212-tmp/proposta.md.

### 22/12/2026 23:30 -0300 | Gamepad C: XInput para a família Xbox e leitura direta para o resto | a ratificar
- Pergunta: por onde o Windows lê o controle?
- Opções: só XInput (C1); só leitura direta (C2); Windows.Gaming.Input (C3); GameInput (C4); XInput e leitura direta (C5); Windows.Gaming.Input e leitura direta (C6).
- Escolha: C5. O "XInput" da linha WIN-GAMEPAD não é ordem do líder (commit e3bd2698).
- Por quê: é a única que vê os controles do líder, mantém os gatilhos separados e usa só API do sistema. O GameInput da versão 1 em diante exige que o jogo leve o instalador da Microsoft (página da Microsoft, 02/12/2026), o que move a fronteira da GL-07. A versão 0 vem com o sistema, mas o MinGW não tem o cabeçalho dela, e o SDL só usa da versão 3 em diante. O SDL3 não usa o WGI por padrão e desligou o Raw Input em 2025. O protocolo dos Joy-Cons pode ser aprendido pela leitura do driver zlib do SDL (GL-29).
- Porta: mão dupla.
- Custo de reverter: baixo; só a camada do sistema muda.
- Decidiu: Caetano (CTO), pela ordem do líder de 22/12.
- Fontes: decisao.md, seção 3.

### 22/12/2026 23:30 -0300 | Q-a já estava decidida pelo líder em 27/08 (corrige a entrada das 22:21) | registro de correção
- Pergunta: a escala do pivô de transform-origin estava pendente?
- Escolha: não. A linha R2D-TRANSFORM registra a decisão do líder de 27/08: as duas escalas, distinguidas pela forma do valor; a escala dele vai de -1 a 1, sem o zero; a ausência é o centro; o 0 puro é recusado. A entrada das 22:21 ("Q-a ... já pendente") e a decisão do CTO da IN-1 erraram ao dizer pendente. O erro é do CTO.
- Rotina que sobra: interpolar convertendo cada valor para o par "fração da caixa, deslocamento em pixels", como o padrão e o pivot_offset_ratio do Godot 4.6.
- Pendente do líder: se a escala dele vale no eixo vertical, e se -1 é o topo ou a base. Recomendação: a mesma escala nos dois eixos, com -1 no topo, o lado do padrão (0 %) e da tela.
- Porta: mão dupla.
- Custo de reverter: uma conversão na R2D-TRANSFORM, que ainda não existe.
- Decidiu: o líder, em 27/08; a rotina, Caetano (CTO); o eixo vertical, o líder.
- Fontes: TODO.md, linha R2D-TRANSFORM; decisao.md, seção 6.

### 22/12/2026 23:30 -0300 | Q-b: transição de propriedade discreta só com transition-behavior: allow-discrete | a ratificar
- Pergunta: a transição de propriedade discreta corre por padrão, ou só com a palavra explícita?
- Opções: só com a palavra, como o padrão; por padrão; nunca.
- Escolha: só com a palavra; o visibility corre sem ela quando um dos lados é visible, como na web. Fica só como desenho na ANIM-TRANSITION, junto do @starting-style, porque vale o congelamento de escopo da GL-32 (resposta do líder das 19:43).
- Por quê: o CSSWG pôs a palavra depois de quebrar 3 de 30 sites ligando a transição discreta por padrão (#8857). A folha copiada da web se comporta igual aqui. O truque do visibility atrasado só funciona se ele transicionar sem a palavra, e o Chromium mantém essa transição de propósito (revisão 2682603004).
- Porta: mão dupla até a revisão de API da ANIM-TRANSITION; depois, promessa de formato (PMU).
- Custo de reverter: texto, antes da revisão de API.
- Decidiu: Caetano (CTO), pela ordem do líder de 22/12.
- Fontes: decisao.md, seção 7.

### 22/12/2026 23:30 -0300 | Regra B do portão de citações: alcance, e o portão entra no CI | a ratificar
- Pergunta: qual o alcance da regra B do check_header_doc_refs para o --check entrar no CI?
- Opções: manter a lista aceita da D-WP1-0512 (escolhida); estreitar para o que o pacote instala, mais URL (reverte a D-WP1-0512, que é do líder); ampliar o universo para todo arquivo instalado; recusar por tipo, além do lugar.
- Escolha:
  - a lista aceita fica como a D-WP1-0512;
  - a regra B recusa plano-* e auditoria-* em qualquer pasta, e as duas auditorias da raiz de docs/ vão para reviews/;
  - o portão lê também cmake/version_macros.hpp.in;
  - o .pc e a configuração do CMake vão à INBOX;
  - o --check entra no CTest e no CI junto do conserto das 4 citações a auditoria da raiz (easing.hpp:12 e :115, gfx_option.hpp:121 e :164), que passam a citar a decisão pelo número.
- Por quê: o líder mandou tirar planos e auditorias dos cabeçalhos, e o portão julgava só pelo lugar; o version_macros.hpp é cabeçalho instalado e cita cmake/; o PR #109 disse que o portão entrava na suíte e ele não entrou.
- Porta: mão dupla.
- Custo de reverter: baixo, git revert.
- Decidiu: Caetano (CTO), pela ordem do líder de 22/12.
- Fontes: decisao.md, seção 8; D-WP1-0512.

### 22/12/2026 23:30 -0300 | PR #230: quem leva um arquivo ao lint pela primeira vez limpa o arquivo inteiro | a ratificar
- Pergunta: o que fazer com o PR #230, vermelho no lint do Windows (cert-err33-c, misc-const-correctness e bugprone-exception-escape em tests/parity/loop_parity_test.cpp)?
- Opções: consertar os 60 no mesmo PR, num commit próprio (escolhida); PR preparatório antes; (void) em cada chamada; e, fora do alcance do CTO porque afrouxam portão, lint só das linhas mudadas, tirar tests/parity do lint ou desligar o cert-err33-c.
- Escolha: os 4 achados das linhas do PR e os 56 herdados se consertam no PR. Se as duas rodadas de revisão do #230 já foram gastas (GL-12), os 56 herdados vão a um PR preparatório, e o #230 fica só com os 4 dele, conferidos pelo main pelo diff. Os fprintf passam pelo auxiliar que confere a escrita, no molde do tests/container/checked_stdio.hpp, e não por (void) nem NOLINT. É proibido trocar fprintf por printf para fugir do achado. A prova é o CI do Windows, sem rerun. A dívida dos irmãos (227 fprintf nos outros 17 arquivos de tests/parity/, contagem de texto) e o portão que só entrega ao Windows quando nenhum arquivo está no banco Linux vão à INBOX.
- Por quê: precedente LINT-CONTAINER-SMOKES (19/09/2026, "checking for real, not casting the return away"); a saída do teste de paridade é comparada entre sistemas (GL-40); a W9 é só produto (GL-32).
- Porta: mão dupla.
- Custo de reverter: um commit.
- Decidiu: Caetano (CTO), pela ordem do líder de 22/12.
- Fontes: decisao.md, seção 9; run 51052865424, trabalho 157665411535; run 51064423109.

### 22/12/2026 23:30 -0300 | Gamepad B, P6 e P7: não decididas pelo CTO | registro
- B: já decidida pelo líder (GL-36.3, 23/08, e D-WP1-0430, 10/12, "Manter sem lista").
- P6: exceção à GL-04, vai ao líder. Recomendação: a mesma regra nos dois sistemas.
- P7: emenda à GL-36, vai ao líder. Recomendação (GL-44): estender a exceção ao Pro Controller e a mais nenhum modelo.
- Eixo vertical da escala do pivô: vai ao líder, porque a escala é dele (seção 6).
- As perguntas estão prontas nas seções 4, 5 e 6 de decisao.md, com o argumento contra primeiro onde a pergunta mexe em lei.
- Fontes: decisao.md, seções 2, 4, 5 e 6.

### 22/12/2026 23:46 -0300 | Piso de 10 queixas: três dúvidas abaixo do piso e sem segunda opinião | registro
- Pergunta: as dúvidas regra B (alcance do portão de citações), Q-b (transição discreta) e Gamepad C (por onde o Windows lê) cumprem o piso de 10 queixas da GL-34?
- Escolha: não. As três ficaram abaixo do piso e sem segunda opinião. Regra B: 4 relatos ou lições, nenhuma queixa de usuário. Q-b: 11 citadas, 10 atendidas e 1 em parte; contando por página, 9, e falta uma. Gamepad C: 8 de 10 pela regra estreita (só página com Windows escrito); pela regra ampla, 16, mas 8 desses são Windows inferido.
- Por quê: a GL-34 e o refinamento de 13/10/2026 pedem o piso, e o registro não pode dar por cumprido o que não foi. O advisor da sessão do CTO viu a regra B e não a contestou, mas não é revisor independente; nenhuma das três teve segunda opinião de revisor separado.
- Porta: mão dupla (registro).
- Custo de reverter: uma entrada nova.
- Decidiu: Caetano (CTO), ao registrar o limite.
- Fontes: decisao.md, seções 3, 7 e 8.

### 23/12/2026 00:01 -0300 | PR #218 (CDI-UTF8-TRACEBACK): decisão de comportamento | a ratificar
- Quem decidiu: CTO (Caetano), no lugar do líder, pela ordem de 22/12 ("C-level decide dúvidas: SEMPRE busca na web, outros frameworks e comunidades e decide pelo mais completo...") e pela GL-44.
- Dúvida: especificação CDI com UTF-8 inválido junto de uma válida.
- Decisão: aprovado pular a inválida e usar a próxima que casa o driver (rc 0), como a biblioteca CDI de referência (cache.go), o containerd (oci_opt.go) e o Docker (daemon/cdi.go). Complemento no mesmo PR: aviso no stderr nomeando a especificação pulada e o motivo; arquivo ausente segue calado. Sozinha, a inválida segue rc 1 nomeada.
- Piso de queixas: não cumprido no recorte exato (nenhuma queixa pública de CDI com UTF-8 inválido); dores vizinhas citadas (especificação velha, pasta errada, "unresolvable CDI devices" sem causa).
- Merge do #218 BLOQUEADO até o complemento entrar e o CI dele passar.
- Corpo do PR: errado em "só 1 arquivo" (o diff tem 2: o CMakeLists.txt +1 -1) e desatualizado pelo merge do main na linha 9489 do CMakeLists (o registro está hoje em 9505-9512). Texto corrigido em .trabalho/cto-218-2212-tmp/decisao.md.
- Próximo passo: main despacha backend-engineer com a ordem de serviço do mesmo arquivo; sem push nem merge sem a GL-11.

### 23/12/2026 00:10 -0300 | PR #230: uma supressão de NOLINT no auxiliar de tests/harness, exceção à regra "e não por (void) nem NOLINT" | a ratificar
- Pergunta: no PR #230, o auxiliar tests/harness/checked_stdio.hpp pode levar um NOLINTNEXTLINE(cert-dcl50-cpp) na função variádica do printf, ou a regra de 22/12 23:30 ("e não por (void) nem NOLINT") vale sem exceção?
- Opções: (1) template com fprintf encaminhado, descartado pelo molde (o GCC recusa o atributo de formato num template); (2) uma supressão com justificativa, numa linha só; (3) manter a regra sem exceção e abrir mão da checagem de formato.
- Escolha: (2). Uma supressão só, em tests/harness/checked_stdio.hpp, com a justificativa escrita na linha de cima: a função é variádica C por desenho, e é ela que deixa o compilador conferir o formato de cada chamada.
- Por quê: o molde da casa (tests/container/checked_stdio.hpp) tem o mesmo achado, e um template perderia a checagem de formato do printf. A regra sem exceção trataria como bug o que é a forma escolhida. Esta entrada corrige a regra de 22/12 23:30 só neste ponto; o resto dela continua valendo.
- Porta: mão dupla
- Custo de reverter: baixo; a supressão é uma linha, num único arquivo.
- Decidiu: orquestrador (classe R, a ratificar pelo líder).
- Fontes: PR #230 (ramo w9c-loop-open-validation-2112), tests/harness/checked_stdio.hpp, comentário e NOLINTNEXTLINE das linhas 33 a 36; tests/container/checked_stdio.hpp (molde); entrada "PR #230: quem leva um arquivo ao lint pela primeira vez limpa o arquivo inteiro" deste arquivo.

### 23/12/2026 00:53 -0300 | PR #90 (lint do Windows): catraca com lista-base primeiro, conserto por lote depois | a ratificar
- Pergunta: como entregar o #90 (ramo `w9b-lint-entrega`), que reprova o lint do Windows com 455 achados em 29 arquivos de teste, sem passar do teto de duas rodadas de revisão (GL-12) e sem afrouxar o portão?
- Opções: (1) consertar os 455 antes do merge; (2) fatiar por lote, sem catraca, o que deixa os arquivos não consertados fora do universo (lista de exclusão disfarçada); (3) catraca com lista-base primeiro e conserto por lote até a lista zerar. As saídas que afrouxam o portão (lint só nas linhas tocadas, tirar `tests/parity` do lint, desligar `cert-err33-c`) ficaram fora do alcance do CTO pela decisão de 22/12 23:30.
- Escolha: (3). A fatia 0 é o #230, dependência dura. A fatia 1 é um PR novo, com o portão-catraca estreando vermelho contra a árvore real e com a lista-base gerada pelo próprio portão. As fatias 2 a 6 são lotes em fila (A a E, pela paridade primeiro). A fatia 7 abre `tests/` inteiro. Regras da catraca: chave por arquivo, checagem e contagem, sem número de linha; igualdade exata nas duas direções; a lista nunca cresce, com uma única exceção, o primeiro congelamento; só classes de estilo numa lista fechada (`cert-err33-c`, `misc-const-correctness`, `misc-misplaced-const`, `performance-enum-size`, `misc-use-internal-linkage`, `misc-unused-using-decls`, `performance-no-automatic-move`), e qualquer `bugprone-*`, `clang-analyzer-*`, `performance-no-int-to-ptr` ou `clang-diagnostic-*` reprova; só caminho de `tests/`; lista-base separada da lista de exclusões; lista vazia não é varredura vazia; quebra do clang-tidy reprova; quem tocar um arquivo da lista por outro motivo zera as chaves dele no mesmo PR.
- Ratificar 1: a catraca em si, uma catraca nova do mecanismo que o líder já escolheu na Decisão 13 do `ESCOPO.md` (família A).
- Ratificar 2: a mudança, só para o caso do #90, da regra de 22/12 23:30 ("quem leva um arquivo ao lint pela primeira vez limpa o arquivo inteiro"). Em qualquer outro PR que leve arquivo ao lint pela primeira vez, a regra segue como está. O que ela protege continua de pé: o defeito possível se conserta antes de a lista congelar, cada arquivo vai a zero num lote com dono e data, e a regra 9 obriga quem tocar o arquivo depois a zerá-lo.
- Limite declarado (GL-40): a chave por contagem não vê a troca. Se um PR conserta um achado e cria outro igual (mesmo arquivo e mesma checagem), passa calado. A família A escapa disso porque a chave inclui função e forma. O risco é baixo, porque a lista só traz estilo e o defeito possível nunca entra, mas existe até a lista zerar. ESLint e PHPStan têm a mesma fraqueza.
- Piso de 10 queixas (GL-34) não cumprido: a pesquisa achou 6 relatos ou lições (ESLint, PHPStan, habr, Ruff #1149, passt e a palestra da Apple na LLVM de 2026, ainda não publicada). Nenhum é queixa de usuário do GlintFx, e não houve segunda opinião de revisor separado. Por isso a entrada fica "a ratificar", e não como decisão fechada.
- Contagem: 455 achados sem repetição por arquivo, linha, coluna e checagem, no run 49036228255 (job 150839270546); a D-WP1-0509 diz 458, mesmo run, contagem diferente. A causa da diferença não foi medida.
- Pendente do líder (GL-32): antecipar as fatias 1 a 7 para a W9 é exceção à GL-32. Opções: (1) manter na troca de onda, como diz a D-WP1-0509 (recomendada); (2) abrir a exceção só para a fatia 1; (3) abrir para tudo.
- Porta: mão dupla. Custo de reverter: um commit por fatia.
- Decidiu: Caetano (CTO), no lugar do líder, pela ordem de 22/12 ("C-level decide dúvidas") e pela GL-44 (emenda de 12/12).
- Fontes: relatório do CTO sobre o #90 (23/12/2026 00:53, seções 0 a 5); D-WP1-0506 e D-WP1-0509; `ESCOPO.md`, Decisões 13 e 15; entrada "PR #230: quem leva um arquivo ao lint pela primeira vez limpa o arquivo inteiro" deste arquivo; links da pesquisa: https://eslint.org/docs/latest/use/suppressions , https://phpstan.org/user-guide/baseline , https://github.com/charliermarsh/ruff/issues/1149 , https://clang.llvm.org/extra/clang-tidy/checks/cert/err33-c.html .
### 23/12/2026 11:23 -0300 | D-WP1-0537, APP-MAIN (argumentos): argv nulo em gltfx_run_main lê os argumentos do sistema, igual nos dois sistemas | a ratificar
- Pergunta: o que `argv == nullptr` em `gltfx_run_main` deve querer dizer? Hoje entrega lista vazia no Windows e no Linux, e o cabeçalho público de `command_line.hpp` promete o contrário para o Windows.
- Opções: (1) argv nulo = "o framework lê do sistema os argumentos do processo", igual nos dois sistemas, com argc ignorado; (2) ler do sistema só no Windows e manter lista vazia no Linux, como a SDL3; (3) no Windows, ignorar sempre o argv e ler do sistema, como a SDL2; (4) uma função pública nova `gltfx_run_main_system`.
- Escolha: (1). Windows por `GetCommandLineW` e `CommandLineToArgvW`, em UTF-8; Linux por `/proc/self/cmdline`, com os bytes como vieram. Nos dois, o nome do programa fica de fora. Um argv não nulo é copiado como veio. Falha de leitura dá o passo `arguments`, código 1 e a linha `glintfx: arguments failed:`.
- Por quê: é a única opção que dá a mesma chamada pública o mesmo resultado nos dois sistemas (GL-04). A (2) e a (3) quebram essa paridade. A (4) aumenta a superfície pública sem necessidade, e o nulo já é o idioma que a SDL3 usa.
- Fontes (GL-44, pesquisa de 23/12/2026, plano de 23/12/2026 seção 2): SDL3, reescrita do `SDL_RunApp` no Windows (discourse.libsdl.org/t/sdl-main-rewrite-the-windows-implementation-of-sdl-runapp/64912); SDL PR #14502; SDL bug 3452; SDL `SDL_sysmain_runapp.c` (zlib, lido na fonte); Rust issue #105999; nullprogram, "The wild west of Windows command line parsing", 2022-02-18. Das 15 queixas da pesquisa, 13 são atendidas, 1 parcialmente e 1 não é atendida (surrogate sozinho, recusado com `invalid_argument`, como já estava em `command_line.hpp`).
- Porta: mão única de comportamento a partir da primeira marca que traga a porta (ainda não publicada, hoje v0.9.0.0 não a tem). O ABI e o nome exportado não mudam.
- Custo de reverter: baixo até a primeira marca com a porta. Depois, reverter é mudança de comportamento público.
- Decidiu: Caetano (CTO), por delegação do main, pela GL-44 (emenda de 12/12) e pela ordem de 22/12 ("C-level decide dúvidas"). Sobe ao líder para ratificação, porque muda uma promessa pública (PMU); a revisão de API da porta fica com a `APP-API`.
- Sem push nesta rodada. O lado Windows ainda não foi observado em CI; o C1 ainda não tem o vermelho do Windows registrado.
- Fontes da implementação: commit C1 `ced527a7` (testes), commit C2 `a72471b6` (conserto), ramo `w9c-winargs-2312`, plano `scratchpad/plano-winargs.md` seções 3 a 5.

### 23/12/2026 ~10:35 a 11:30 -0300 | D-WP1-0538, PR #222 (CHECK-LAW-PREFIX-LINK-QUEBRADO): mesclar | decidida pelo líder (não é classe R)
- Pergunta: o que fazer com o PR #222 (ramo `w9c-law-prefix-broken-link-2112`)? O texto exato da pergunta e as demais opções não foram copiados para este registro.
- Escolha: mesclar o #222 (ordem do líder, por AskUserQuestion).
- Estado na conferência: `gh pr view 222` mostrava o PR como MERGED, então a ordem já está cumprida.
- Porta: mão dupla. **Custo de reverter:** um PR de reversão.
- Decidiu: o líder.
- Fontes: resposta do líder por AskUserQuestion (23/12, entre 10:35 e 11:30); `gh pr view 222` na data desta entrada.

### 23/12/2026 ~10:35 a 11:30 -0300 | D-WP1-0539, CI: manter "Não mudar o CI" (Windows completo só em PR pronto não entra) | decidida pelo líder (não é classe R)
- Pergunta: o CTO mediu o CI. A escolha "Windows completo só em PR pronto" poupa zero como está (hoje nenhum PR abre em rascunho) e no máximo 4% se bem feita; feita do jeito natural, gasta mais. Das 13 execuções de PR que falharam, 9 envolviam o Windows. O que fazer?
- Opções: a lista completa do AskUserQuestion não foi copiada para este registro; a recomendada foi a escolhida.
- Escolha: "Não mudar o CI (Recomendado)" (verbatim da opção).
- Por quê: o ganho medido é zero como está e no máximo 4% se bem feita; o caminho natural gasta mais que o atual.
- Porta: mão dupla (a escolha pode ser revista depois de nova medição). **Custo de reverter:** nenhum commit feito; a mudança de CI, se vier, é uma fatia própria.
- Decidiu: o líder.
- Fontes: medição do CTO sobre as execuções de PR (contagens 13 e 9 não reconferidas neste registro); resposta do líder por AskUserQuestion (23/12, entre 10:35 e 11:30).

### 23/12/2026 ~10:35 a 11:30 -0300 | D-WP1-0540, leitura do controle no Linux, parte 2: entra agora | decidida pelo líder (não é classe R)
- Pergunta: a leitura do controle no Linux, parte 2, entra agora ou fica para depois? O texto exato da pergunta e as demais opções não foram copiados para este registro.
- Escolha: "Entra agora" (verbatim da opção).
- Efeito: a parte 2 entra no trabalho já, sem esperar outra fatia.
- Porta e custo de reverter: não classificados neste registro; o líder confirma se quiser a classificação.
- Decidiu: o líder.
- Fontes: resposta do líder por AskUserQuestion (23/12, entre 10:35 e 11:30).

### 23/12/2026 ~10:35 a 11:30 -0300 | D-WP1-0541, forma pública do controle (GP-MAP): pacote recomendado ratificado | ratificada pelo líder
- Pergunta: a forma pública do controle, proposta na entrada "Gamepad A: forma pública do controle (GP-MAP)" de 22/12 23:30, acima neste arquivo.
- Escolha: "Ratificar". O que fica ratificado: botões por posição; analógico cru e limpo; identidade fixa na sessão; par de Joy-Con como um controle.
- Em aberto: o número padrão da zona morta não entra aqui; fica para a implementação, medido (conforme a entrada de origem, seção "Escolha").
- Efeito: a condição da entrada de origem ("a ratificação do líder vem antes de a fatia GP-MAP abrir") está cumprida. O texto da entrada de 22/12 23:30 não foi reescrito; o status dela é este.
- Porta: mão única (PMU), como na entrada de origem. **Custo de reverter:** barato antes de a GP-MAP abrir; depois de publicada, quebra quem usa.
- Decidiu: o líder.
- Fontes: resposta do líder por AskUserQuestion (23/12, entre 10:35 e 11:30); entrada "Gamepad A: forma pública do controle (GP-MAP)" de 22/12 23:30.

### 23/12/2026 23:18 -0300 | CI-VERDE-W7B: fechamento da onda pelo servidor, com a reabertura de 20/12 cumprida | registro
- Pergunta: a linha CI-VERDE-W7B fecha agora, com a condição de 20/12 (verificar o LAYERS-GATE-GFSS-GFUI no servidor depois da mesclagem do PR #172)?
- Escolha: fecha, ✅. Runs `51302929382` (headSha `e5ab8476`, contém `d12af876`, merge do PR #172) e `51444194971` (headSha `63e6de63`, descendente de `d12af876`), ambos `success`.
- Por quê: `layers_test` Passed em 14 trabalhos do run `51302929382`, sem falha; os quatro `skipped` são por desenho (`VERSION-TAG-SYNC` só em marca, `Texto` só em pedido de documento, `CI-PIN-PKG-B` e `CI-PIN-PKG-C` só em `workflow_dispatch`).
- Porta: mão dupla. **Custo de reverter:** marcar de volta na tabela, sem commit de código.
- Decidiu: Caetano (CTO), pela condição escrita em 20/12. A pendência de decisão do líder sobre o LAYERS-GATE segue registrada para ele.
- Fontes: `gh run view 51302929382` e `gh run view 51444194971` (json e log, lidos nesta sessão); TODO.md linhas 603 e 610.

### 23/12/2026 23:18 -0300 | CI-HEADER-DOC-REFS-CHECK: o escopo da regra B já tem registro, a linha corrige o texto e fecha | registro
- Pergunta: a linha dizia que faltava registro da decisão do líder sobre o escopo da regra B. Ela existe?
- Escolha: existe. D-WP1-0512 em `docs/decisions/decisoes-autonomas-2026-12.md` ~2312 (decisão do líder de 12/12 23:07 e 23:14, incluindo a regra B) e a entrada de 22/12 23:30 em `docs/decisoes_autopilot.md` ~235. A linha foi corrigida para citar as duas, e fechou (✅).
- Por quê: o gate rodou nesta sessão com rc 0 (`mortas=0`, `outro=0`), e as quatro citações de auditoria já não estão nos cabeçalhos. Sobra fora do critério, anotada na própria linha: `docs/auditoria-api-easing.md` e `docs/auditoria-api-gfx-power-saver.md` ainda na raiz de `docs/`.
- Porta: mão dupla. **Custo de reverter:** texto da linha e status, sem código.
- Decidiu: Caetano (CTO), registro da decisão do líder já existente.
- Fontes: D-WP1-0512 e a entrada de 22/12 23:30 citadas acima; TODO.md linha 1505.

### 23/12/2026 23:18 -0300 | NOLINT-INERTE: o portão passa a reprovar diretiva inerte | a ratificar
- Pergunta: o portão de NOLINT (`tools/preci.sh` ~1127-1166) continua só descartando diretiva inerte, ou passa a reprovar?
- Opções: (1) só descartar, como hoje; (2) reprovar diretiva inerte cujo comentário começa com `NOLINT` ou `NOLINTNEXTLINE` seguido de `(` ou ` reason:`.
- Escolha: (2), proposta do CTO de 23/12/2026 23:16. Entra no lote da troca de onda (GL-32). Caso real: `src/platform/win32/display_adapter.cpp:77-78`, em que o `NOLINTNEXTLINE` cai sobre a linha de comentário seguinte e não sobre o código.
- Por quê: a supressão inerte passa verde e não protege nada; o portão atual só a descarta.
- Porta: mão dupla. **Custo de reverter:** um commit, no lote da troca de onda.
- Decidiu: Caetano (CTO), a ratificar pelo líder (GL-10).
- Fontes: TODO.md linha 722; `src/platform/win32/display_adapter.cpp:77-78`; `tools/preci.sh` ~1127-1166.

### 26/12/2026 02:57 -0300 | Oito entradas curtas de 23/12 e 24/12 que só estavam na cópia local deste registro, acrescentadas na forma original | registro do agente, a pedido do main
- 2026-12-23 23:17 [GlintFx] GlintFx 23/12 23:16, CTO, a ratificar: portao de NOLINT passa a REPROVAR diretiva inerte que comeca o comentario (entra no lote da troca de onda; mao dupla, revert). Fica para o lider: CommentPragmas '^ NOLINT' no .clang-format (linha passa de 100 colunas, GL-24).
- 2026-12-24 00:37 [GlintFx] 24/12 CTO (a ratificar): APP-FAILURE-ESCAPE sai por ramo novo com textos neutros; o comentario publico em include/ espera o merge, em PR proprio. Reversivel. Detalhe em .trabalho/revisao-2312/cto-failure-escape.md, adendo A.
- 2026-12-24 02:55 [GlintFx] GlintFx REGUA-40S-DECLARADA (CTO, a ratificar): o relógio de 40 s passa a só avisar; reprova o que o teste declara (portão estático de pesado + TIMEOUT). Implementação em ramo com PR, SEM merge até o líder ratificar, porque afrouxa um portão. Reversível: uma constante.
- 2026-12-24 03:41 [GlintFx] GlintFx, regua de 40 s (PR 346, rascunho, a ratificar): a premissa da decisao do CTO nao se confirma. Nao ha incidente de TIMEOUT no historico, e TIMEOUT por teste nao reprova no agregado (FOLGA_REPROVA_FATOR=None). Lider: ratificar so o aviso, ou fixar o fator 2 (etapa 3, depende da regra 4).
- 2026-12-24 03:52 [GlintFx] GlintFx, para o lider: RNG-DIST - o texto do item pede funcao exportada, mas as distribuicoes sao header-only (coerente com RNG-SO-CABECALHO). Recomendado: atualizar o texto do item; exportar depois e aditivo.
- 2026-12-24 03:57 [GlintFx] GlintFx, recorte C3b (a ratificar): CTO decide manter o contrato 'uma recusa por CHAMADA' e consertar o codigo (marcador por entrada da pilha; conserta tambem a dupla contagem como left_open). Sem tag e sem mudar ABI, reversivel. Continua do lider: campos novos no relatorio do quadro (quebra de layout).
- 2026-12-24 04:33 [GlintFx] GlintFx, leitor do mapa de teclado (a ratificar): CTO decide que o item nao podia ser feito agora (onda W11 decidida pelo lider, uma trilha paralela so, sem o ciclo de plano). Falha do orquestrador ao mandar pegar item livre sem conferir a onda. PR 350 fica em rascunho, sem mesclar; ha 5 defeitos apontados. Perguntar ao lider: guardar o ramo para a W11 ou descartar.
- 2026-12-24 05:24 [GlintFx] GlintFx PR 341: declaradas em tests/parity_exceptions.txt as sondas display_passkey_static_link_test e display_passkey_static_selftest como ausentes no Windows (mesmo padrão de display_passkey_link_test; modo estático só provado no Fedora). Porta de duas mãos, reverter custa 5 linhas. A ratificar.

### 30/12/2026 | Nota sobre a entrada de 23/12/2026 00:53 (catraca do PR #90): o #90 foi entregue sem a catraca | registro do agente, a pedido do main
- O #90 foi entregue consertando os achados, com supressões `NOLINT` com motivo e com a lista de exclusão `tests/lint_exclusions.txt`. A catraca com lista-base da entrada de 23/12 não foi criada. A entrada original fica como está.
- Entrada no `main` e prazo: D-WP1-0668 e D-WP1-0669 em `docs/decisions/decisoes-autonomas-2026-12.md`. Essas duas respostas do líder não tratam da catraca.
