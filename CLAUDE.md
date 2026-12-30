> **PROJETO PARA DISTRIBUIÇÃO. NUNCA raciocine sobre ele como projeto de consumidor único.** O GlintFx é framework 2D público, não biblioteca, com base de consumidores **aberta e desconhecida**. API, ABI, empacotamento, ordem de entrega e prioridade se julgam por quem ainda não conhecemos, nunca por um integrador específico. Premissa de consumidor único é **erro**, e já produziu um: em 21/08/2026 ela foi inferida sem estar escrita em lugar nenhum e quase amputou a lente de produto do planejamento.
> **Nota de equivalência de leis.** Até 28/11/2026 as leis deste projeto se chamavam `L-NN`. Desde então se chamam `GL-NN`, com o mesmo número e o mesmo texto (decisão do líder: *"Prefixar GL- e GW-"*). `L-NN` sem prefixo é lei global (`~/.claude/GODS_LAWS.md`), `GW-NN` é lei do GusWorld e `GM-NN` é lei do gusworld_mapeditor (prefixo `GM-`, decidido pelo líder pela sessão `configs`). Em registro anterior a essa data (`DECISOES_AUTONOMAS.md`, mensagens de commit, citações verbatim), `L-NN` pode ser deste projeto ou global: leia pelo assunto. `L-NN` cujo número não existe mais no arquivo global é da numeração antiga dele.

# CLAUDE.md

Framework 2D completo e reutilizável em C++23, sob AGPL-3.0 ou posterior (`AGPL-3.0-or-later`), com permissão adicional §7 para o kit Steamworks no framework todo (`STEAMWORKS-EXCEPTION.md`). O entregável é a **API pública, os cabeçalhos e o pacote CMake**, não um binário. Índice dos documentos: [`docs/README.md`](docs/README.md).

## LEIS CANÔNICAS: leia `GODS_LAWS.md` ANTES de agir

**[`GODS_LAWS.md`](GODS_LAWS.md) traz as ordens expressas do líder e vence este arquivo, os manuais e qualquer preferência sua.**

1. Antes do primeiro comando de qualquer tarefa, confira os gatilhos abaixo. Casou: **leia a lei inteira antes de agir**. O resumo da tabela só ajuda a achar a lei, não a substitui.
2. Ao despachar subagente, **cole no prompt** o texto das leis que casam, o caminho absoluto do `GODS_LAWS.md` e o dos manuais que valem. Ele não herda este contexto.
3. Ao relatar ao líder, diga qual lei aplicou e como.
4. Ordem nova do líder entra no `GODS_LAWS.md` **no instante em que ele a dá**, com data e verbatim.
5. Agente nenhum revoga, flexibiliza ou reinterpreta lei. Só o líder.

| Lei | Dispara ao... | Em resumo |
|---|---|---|
| GL-01 | procurar prior art, base de código ou "como era antes" | projeto do zero, sem herdar do glintfx antigo |
| GL-02 | desenhar API, escopo ou entregável | é framework 2D, não biblioteca nem jogo pronto |
| GL-03 | criar build, escolher padrão de linguagem | C++23 e CMake |
| GL-04 | escrever CI, declarar suporte de plataforma, fechar qualquer fatia, escrever ramo condicional por sistema, ou trocar a imagem ou uma ferramenta do CI | comportamento igual em todo sistema, provado em cada um; modo estático provado no Fedora e no Windows (12/12 e 23/12); CachyOS próprio; imagem e ferramentas do CI fixas na onda; pedido só de documento: um trabalho leve, o completo no envio ao main (11/12) |
| GL-05 | tocar janela, input, display, ou copiar exemplo de internet | Wayland puro, sem X11 |
| GL-06 | implementar teclado, keymap ou texto digitado | parser XKB próprio, sem `libxkbcommon` |
| GL-07 | adicionar dependência, `FetchContent`, vendorizar | dependência zero |
| GL-08 | criar repo, `LICENSE`, cabeçalho, publicar qualquer coisa | público, AGPL-3.0 ou posterior, com permissão §7 para o kit Steamworks (24/12) |
| GL-09 | rodar QUALQUER teste que executa (suíte, portão, demo, sanitizer), ou abrir janela / injetar input / capturar tela | janela, entrada e tela só em contêiner, nunca na sessão viva; sem janela, pela fila `pesado` e com teto |
| GL-10 | escolher entre abordagens, decidir design ou arquitetura | opções ao líder por `AskUserQuestion` |
| GL-11 | `git push`, merge em `main`, criar tag, publicar release, apagar ramo remoto, gravar registro de decisão | uma parte por vez, com o OK do líder ou o modo autônomo dentro do prazo; registro só no ramo, nunca direto ao `main` |
| GL-12 | escrever ou revisar código de produto, ou abrir ou revisar qualquer fatia | agente especialista; revisão de no máximo duas rodadas, sobre critério escrito antes |
| GL-13 | escrever qualquer mensagem ao líder | hora real, lida do `date` |
| GL-14 | instalar, remover ou atualizar pacote de sistema | pedir autorização |
| GL-15 | fechar um marco ou notar a hora | nunca mandar descansar |
| GL-16 | abrir sessão, precisar de algo de outro projeto, receber ideia do Gus | bus `gusworld_ia_autocomm` |
| GL-17 | escrever função, arquivo, classe ou módulo novo do framework (`include/`, `src/`), ou revisar fatia que mexe nele | nem monólito nem fragmentação; o que o consumidor toca nasce atomizado e só fica pronto com o cabeçalho público, peça interna sem cabeçalho (26/12) |
| GL-18 | ir executar qualquer trabalho de produto | o main só orquestra; modelo de `/modelos_sessao` |
| GL-19 | criar módulo, tocar a fronteira do SO, desenhar API pública | camadas, portas em compile-time, fronteira opaca |
| GL-20 | escrever qualquer código com comportamento | vermelho antes de verde |
| GL-21 | nomear qualquer coisa, escrever comentário, commit ou documento | código em inglês e `snake_case`; commit em pt-br e inglês; documento pelo leitor |
| GL-22 | projetar assinatura pública ou tratar erro | nenhuma exceção cruza a API |
| GL-23 | commitar, fechar uma fatia, ou dar push | `preci.sh --changed` por fatia; `--fast` antes do envio só quando mexe em construção, ferramenta de CI ou seletor (27/12); o portão é o CI |
| GL-24 | pensar em cobertura, formatação ou auditoria | sem meta de cobertura; clang-format LLVM; dossiê na 1.0 |
| GL-25 | iniciar build pesado, ASan, teste de janela ou demo | armar o `watchcode` e desarmar ao fim |
| GL-26 | criar tag, publicar release, ou mexer na versão | tag `vA.B.C.D`; `SOVERSION` segue o `A` |
| GL-27 | escrever ordem de serviço, ou aceitar corte proposto por agente | fato separado de inferência; corte exige citação |
| GL-28 | tocar folha de estilo, tema, layout de UI ou parser de estilo | `gfui`, `gfss` e `gfml`, em casa; legível vence curto |
| GL-29 | não saber como implementar algo, ou querer ver prior art | ler e estudar pode; ligar, clonar e copiar, não |
| GL-30 | tocar mapa, grade, colisão, rota ou visibilidade | mecanismo é da lib, conteúdo de jogo fica fora |
| GL-31 | tocar contexto gráfico, shader ou carregador de GL | OpenGL 3.3 core |
| GL-32 | escolher a próxima fatia, ou pôr item novo numa onda | caminho principal e no máximo uma trilha paralela, também depois da demo (23/12); W9-I e W9 só produto, salvo as exceções da lei; manutenção em cadência com teto (23/12) |
| GL-33 | tocar qualquer coisa de mapa | avisar o `mapeditor`; fora do ar, pelo bus |
| GL-34 | começar QUALQUER fatia ou onda | brainstorm com o líder, plano do C-level, conferência do main, agentes implementam |
| GL-34 | operar em modo autônomo, ou sair dele | o C-level decide no lugar do líder; o main anota ao vivo, fora do repositório |
| GL-35 | tocar a superfície de entrada, ou a entrega de evento | determinística, sem duplicar nem reordenar |
| GL-36 | tocar cursor, áudio, gamepad ou compose | quatro decisões já fechadas |
| GL-37 | o líder aprovar, rejeitar ou mudar algo, ou fechar item de alta prioridade | avisar o Gus Dragon sem ele pedir |
| GL-38 | nomear artefato de saída, extensão de arquivo ou formato próprio | dado pode ter extensão própria; binário usa `.so` e `.dll` |
| GL-39 | ver QUALQUER coisa vinda do Gus Dragon, em qualquer canal | prioridade, sempre respondida; interrompe a onda |
| GL-40 | escrever, revisar ou confiar em qualquer portão de qualidade | contou zero, reprova |
| GL-41 | escrever qualquer coisa dirigida ao líder: mensagem, pergunta, relatório | explicar pelo efeito, não pela implementação |
| GL-42 | uma falha voltar para revisão pela segunda vez | buscar na web antes da terceira tentativa |
| GL-43 | iniciar QUALQUER onda, antes de fatiar | buscar na web, no RmlUi e no SDL3 antes da primeira linha |
| GL-44 | tiver uma dúvida, ou for decidir no lugar do líder | buscar na web, nos frameworks semelhantes e na comunidade; decidir pelo mais completo e pela melhor cobertura dos pedidos da comunidade, nunca pelo mais fácil |
| GL-45 | escrever teste que roda o compilador uma vez por fixture, ou mexer no oráculo do portão de camadas | só no CI do servidor, nunca nesta máquina |
| GL-46 | receber mensagem da sessão `claude_configs` | seguir no que é divisão da máquina; lei, produto, publicação e permissão voltam ao líder |
| GL-47 | um job do CI falha por ambiente (rede, servidor de pacotes, runner) e não por código | `gh run rerun --failed <id>` só com a linha do log que prova; falha de teste não se repete |
| GL-48 | alguma coisa do GlintFx é escrita em assembly e faz parte da v1 (escolha do líder: cadeado do save e hash com chave) | Assembly é exceção à GL-03 só nos computadores suportados hoje, com versão em C++ ao lado |
| GL-49 | tiver uma dúvida durante o trabalho: técnica, de lore, design, arquitetura, gasto ou permissão | Classificar antes de agir; técnica se resolve sem o líder, com pesquisa e 10 recomendações com fonte; o resto vai ao líder. Vale no que conflitar com GL-34 e GL-44 |
| GL-50 | dizer a um consumidor que algo está pronto, fechado ou disponível, criar ou enviar etiqueta, publicar release, mesclar no `main`, ou escrever em documento ou wiki que algo está disponível | nada do framework se libera para uso sem check verde (leitura: o CI do commit exato concluído com sucesso); a trava `tools/hooks/trava_check_verde.py` barra etiqueta, release, merge e aviso no bus sem verde (26/12) |
| GL-51 | abrir QUALQUER agente (`Agent` ou `Task`) neste projeto | só agente do plugin bigtech, com `subagent_type` começando por `bigtech:`; o resto é negado pela trava `tools/hooks/trava_agente_bigtech.py` (26/12) |

## Estado atual do repositório

**Meça, não leia.** Esta seção não carrega contador: número que muda por fatia entra como o comando que o mede, e o `check_claude_md_state_numbers.py` reprova dígito solto aqui. Fatos estruturais e história: [`docs/decisions/estado-do-repositorio-historia.md`](docs/decisions/estado-do-repositorio-historia.md).

| O quê | Comando |
|---|---|
| Commits locais | `git rev-list --count HEAD` |
| Estado do remoto | `git ls-remote origin main` comparado com `git rev-parse HEAD` |
| Commits ainda não empurrados | `git log origin/main..HEAD --oneline` |
| Casos de teste por modo (shared/estático) | `ctest --test-dir build -N` e `ctest --test-dir build-static -N` |
| Arquivos rastreados | `git ls-files` |
| Camadas e backends que existem | `ls src/` e `ls src/platform/` |
| Resultado do último CI pushado | `gh run list --limit 1` (jobs de um run: `gh run view <id> --json jobs`) |

- **Camadas (GL-19):** `core/` não toca o sistema; `platform/` é a única que toca, fora o carregador de GL em `render/` (GL-31).
- **Imagem do CI:** fixa durante a onda (GL-04). Meça com `grep -nE '(container|imagem): ' .github/workflows/ci.yml`.
- **Teste:** harness próprio em `tests/harness/`, porque a GL-07 proíbe Catch2 e GoogleTest.
- **Os quatro jobs acrescentados pela onda W1 deixaram uma regra: portão que nunca rodou no servidor não é portão.** Antes de confiar num job novo, compare a lista do `.github/workflows/ci.yml` com a da última execução empurrada (`gh run view $(gh run list --limit 1 --json databaseId -q '.[0].databaseId') --json jobs -q '.jobs[].name'`). Se a segunda for menor, o que falta ainda não foi exercido.

## Decisões fechadas pelo líder (21/08/2026)

São o ponto de partida, e só o líder as muda. Registro: [`ESCOPO.md` §1](docs/manuals/ESCOPO.md#1--identidade-e-distribuição); detalhe técnico: [`docs/decisions/decisoes-fundacao.md`](docs/decisions/decisoes-fundacao.md).

- **Linux é Wayland puro (GL-05):** nada de Xlib, XCB, XTest, Xvfb ou `xdotool`, nem em teste. Exemplo da internet que use X11 não serve aqui.
- **`libwayland-client` conta como API do sistema; `libxkbcommon` não**, mesmo instalado.
- **CachyOS não é Arch:** tem job próprio, e verde no Arch não vale para ele.
- **Fedora é o alvo primário.** Os demais sistemas e as regras estão na GL-04.

## Autoridade documental

Os manuais vencem a preferência do agente e perdem para o `GODS_LAWS.md`. **Leia antes de decidir:**

| Manual | Antes de |
|---|---|
| [`docs/manuals/CONTRACT.md`](docs/manuals/CONTRACT.md) | escrever, mudar ou revisar código |
| [`docs/manuals/TESTES.md`](docs/manuals/TESTES.md) | planejar ou rodar teste, análise estática, fuzzing, sanitizer ou auditoria de suíte |
| [`docs/manuals/AUDITORIAS.md`](docs/manuals/AUDITORIAS.md) | fazer auditoria técnica |
| [`docs/manuals/DEPLOY_CHECKLIST.md`](docs/manuals/DEPLOY_CHECKLIST.md) | mexer em login, permissão, token, segredo, dado apagado, schema de banco ou rotação de chave (L-70 global); a marca de versão não é uma delas e segue a GL-11 |
| [`docs/api-conventions.md`](docs/api-conventions.md) | fechar revisão de API dedicada (PMU) |

## Comandos

Modo shared; para o estático, acrescente `-DBUILD_SHARED_LIBS=OFF`. Antes: `export TMPDIR=<projeto>/.trabalho/tmp`. A história destes comandos e a diferença entre os dois modos: [`docs/decisions/estado-do-repositorio-historia.md`](docs/decisions/estado-do-repositorio-historia.md).

- Configurar: `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release`
- Compilar: `cmake --build build`
- Suíte completa: `ctest --test-dir build --output-on-failure`
- Um único teste: `ctest --test-dir build -R <nome> --output-on-failure` (ex.: `-R version_test`)
- Lint / análise estática: `tools/preci.sh --lint-only` (espelha o job `lint` do CI: clang-format, clang-tidy, cppcheck)

## Fila do CI: leia antes de enviar ou de pôr rótulo num PR

**Ordem do líder, 28/12/2026, por volta das 21:01**, por `AskUserQuestion`, verbatim: *"Gravar nos dois (Recomendado)"*. Todos os projetos da conta dividem as mesmas máquinas, e o GlintFx usa a maior parte delas: rodada cancelada, ou dois fechamentos ao mesmo tempo, faz os outros esperarem.

1. **Com uma rodada do PR em andamento, não envie o veredito da revisão nem ponha rótulo.** Qualquer um dos dois cancela a rodada e começa outra do zero. Espere o verde e mande o veredito e o rótulo juntos. O rótulo vai primeiro, e o envio do veredito logo depois: assim a rodada cancelada fica no commit antigo. Na ordem inversa, ela fica no mesmo commit da rodada de fechamento, e a trava de merge (L-78 global) recusa o PR mesmo com o fechamento verde. Só o conserto de um defeito real pode cancelar a rodada.
2. **Um fechamento por vez.** O rótulo `fecha-parte` vai só no próximo PR a mesclar, com a base atualizada logo antes. Os outros esperam sem ele, porque cada mescla de código move o `main` e invalida a prova deles. O custo, aceito pelo líder: os merges passam a ser em série.

## Isolamento obrigatório de teste (teclado, mouse, tela)

**Ordem do líder, 21/08/2026: teste que toca teclado, mouse ou tela roda em contêiner. Nunca na sessão viva.** Vale para toda a área que o projeto ocupa: janela, tela cheia, foco, minimização (iconify), captura de entrada, cursor, atalho global, screenshot e GL na tela. O porquê e o detalhe de cada regra: [`docs/manuals/isolamento-de-teste.md`](docs/manuals/isolamento-de-teste.md).

1. **O compositor vive dentro do contêiner:** suba `kwin_wayland` lá dentro e conecte o app nele. Nada de Xvfb.
2. **NUNCA monte o `XDG_RUNTIME_DIR` nem o socket `wayland-0` do host.** Desfazer a variável de ambiente não protege; só a ausência do socket protege.
3. **NUNCA monte `/dev/uinput` nem use injetor baseado nele.** Ele injeta no kernel, e a tecla cai na sessão real do líder. Entrada sintética sai do compositor aninhado.
4. **O único dispositivo que o contêiner do compositor recebe por padrão é `--device /dev/udmabuf:/dev/udmabuf:rw`.** `/dev/dri` só por decisão consciente de cada teste que exija GL real, nunca como padrão.
5. **Prove o isolamento antes de interagir:** `ss -xp` aponta para o socket do contêiner, e `lsof -p <pid>` não mostra caminho do `XDG_RUNTIME_DIR` do host.
6. Sem como testar ponta a ponta, **teste o seam de decisão e declare o downgrade**. Nunca venda seam como e2e.
7. A imagem local é a do CI. Teste que só passa fora do contêiner não conta.

## Bus entre projetos: `gusworld_ia_autocomm`

Clone privado em `<vault>/gusworld_ia_autocomm/`. Antes de usar, leia o `PROTOCOL.md` dele e a GL-16.

- **Ler:** agir no que está em `inbox/glintfx/`, `git mv` para `inbox/glintfx/archive/`, commit `read: <arquivo>`, push. O que já estava no `archive/` em 21/08/2026 não se executa.
- **Enviar:** `git pull`, e um `.md` em `inbox/<destinatario>/` com `de`/`para`/`assunto`/`data`, sem classificar prioridade.
- Participantes e histórico: [`docs/manuals/bus-entre-projetos.md`](docs/manuals/bus-entre-projetos.md).

## Restrições desta máquina que mordem este projeto

- **Build, temporários e provas em `<projeto>/.trabalho/`, nunca em `/tmp`** (GL-09). O orquestrador limpa depois de cada uso.
- **Trabalho pesado só por `~/.claude/bin/pesado -- <comando>`** (L-11 global), com o código de saída lido de variável. Só `tools/preci.sh --fast` usa `--teto 35`. Teste de um arquivo só roda fora da fila: `taskset -c 2-$(( $(nproc) - 1 )) nice -n 19`.
- **Espaço em disco:** `btrfs filesystem usage /`, sem `sudo`, lendo `Device unallocated` e o `min` de `Free (estimated)`; o `df` mente em btrfs.
- **Montagem em contêiner sempre com `:z` ou `:ro,z`, nunca `:Z`**, e nunca `semodule` nem `audit2allow` (L-58 global). A decisão do líder e o porquê: [`docs/manuals/isolamento-de-teste.md`](docs/manuals/isolamento-de-teste.md).
- **Entregável visual é conferido pelo `qa-engineer`**, independente de quem implementou, e o orquestrador reconfere o relatório.

## Pendências

A tabela é o [`TODO.md`](TODO.md): 10 colunas, na ordem de execução, `WSJF` na primeira. As seções "Proveniência (GL-27)" e "Marcas usadas na coluna Descrição Técnica" dele explicam como ler.
