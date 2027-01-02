<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->
<!-- Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md -->
# Decisões de janeiro de 2027

As regras do registro e os outros meses estão no índice, [`DECISOES_AUTONOMAS.md`](DECISOES_AUTONOMAS.md).

> Estas entradas não vêm do modo autônomo. São respostas do líder por `AskUserQuestion`, dadas em 01/01/2027 e registradas pelo main por ordem de serviço. A ordem não informou a hora de cada resposta, e este registro não a inventa.

<!-- decisoes: o texto original comeca na linha seguinte -->
### D-WP1-0673 - Ratificadas as três decisões técnicas do CTO sobre a conferência UTF-8 (PUBLIC-UTF8-CHECK)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027. Hora não informada na ordem do main.
- **O que estava pendente:** as decisões técnicas do CTO da entrada "24/12/2026 18:06 | PUBLIC-UTF8-CHECK" de `docs/decisions/decisoes-autonomas-2026-12.md`, que pedia ratificação. Ponto 1a: cabeçalho em `include/glintfx/core/text/utf8.hpp` e implementação em `src/core/text/utf8.cpp`. Ponto 3: mover para `core/` já nesta fatia. Ponto 4: exportada com `GLINTFX_API`.
- **Resposta, verbatim:** *"Aprovar as três (Recomendado)"*.
- **O que fica decidido:** os pontos 1a, 3 e 4 ficam ratificados. Os demais pontos já tinham resposta do líder em 24/12/2026 e em 29/12/2026 (D-WP1-0661), e não mudam com esta.
- **Onde fica:** esta entrada e a linha `PUBLIC-UTF8-CHECK` do `TODO.md`.

### D-WP1-0674 - Windows mínimo do cronômetro de precisão fina: Windows 10 ou mais novo (CORE-TIMER)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027. Hora não informada na ordem do main.
- **Pergunta, verbatim:** *"Cronômetros: no Windows, um timer que não conta o tempo com o computador suspenso, com precisão fina, exige Windows 10 ou mais novo. Qual é o Windows mínimo?"*
- **Resposta, verbatim:** *"Windows 10 ou mais novo (Recomendado)"*.
- **O que fica decidido:** o timer de precisão fina, que conta com o computador suspenso, exige Windows 10 ou mais novo. Nenhum manual ou README do projeto declarava versão mínima do Windows quando esta resposta chegou; a declaração nasce aqui.
- **Onde fica:** esta entrada e a linha `CORE-TIMER` do `TODO.md`.

### D-WP1-0675 - Relógio do jogo limitado a 250 ms por quadro, como o laço do framework (CORE-TIMER)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027. Hora não informada na ordem do main.
- **Pergunta, verbatim:** *"Cronômetros: quando o jogo trava por alguns segundos (ou fica parado no depurador), o relógio do jogo deve contar só até um quarto de segundo, como o laço do framework já faz?"*
- **Resposta, verbatim:** *"Sim, limitar (Recomendado)"*.
- **O que fica decidido:** quando o jogo trava ou fica parado no depurador, o relógio do jogo conta no máximo 250 ms, como o laço já faz.
- **Onde fica:** esta entrada e a linha `CORE-TIMER` do `TODO.md`.

### D-WP1-0676 - Câmera lenta vale para o relógio do jogo (CORE-TIMER)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027. Hora não informada na ordem do main.
- **Pergunta, verbatim:** *"Cronômetros: a câmera lenta vale para um relógio do jogo inteiro ou cada timer tem a própria velocidade?"*
- **Resposta, verbatim:** *"No relógio do jogo (Recomendado)"*.
- **O que fica decidido:** a câmera lenta é propriedade do relógio do jogo. Cada timer não tem velocidade própria.
- **Onde fica:** esta entrada e a linha `CORE-TIMER` do `TODO.md`.

### D-WP1-0677 - Parar na mão não dispara aviso de fim; somar tempo a regressivo zerado reativa a contagem (CORE-TIMER)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027. Hora não informada na ordem do main.
- **Pergunta, verbatim:** *"Cronômetros: parar um timer na mão deve disparar o aviso de fim? E somar tempo a uma contagem regressiva que já zerou deve fazer ela voltar a contar?"*
- **Resposta, verbatim:** *"Não avisa; volta (Recomendado)"*.
- **O que fica decidido:** parar um timer na mão não dispara o aviso de fim. Somar tempo a uma contagem regressiva que já zerou a faz voltar a contar.
- **Onde fica:** esta entrada e a linha `CORE-TIMER` do `TODO.md`.

### D-WP1-0678 - Leitura do tempo no meio do quadro devolve o valor do último avanço (CORE-TIMER)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027. Hora não informada na ordem do main.
- **Pergunta, verbatim:** *"Cronômetros: quando o programa pergunta quanto tempo falta, no meio de um quadro, o que o framework responde?"*
- **Resposta, verbatim:** *"Valor do último avanço (Recomendado)"*.
- **O que fica decidido:** ler o timer no meio do quadro devolve o valor do último avanço do relógio.
- **Onde fica:** esta entrada e a linha `CORE-TIMER` do `TODO.md`.

### D-WP1-0679 - Diagnósticos amigáveis para pessoa e para LLM, sem comportamento indefinido calado (DIAGNOSTICOS-AMIGAVEIS, CRASH-REPORT)

- **Quem decidiu:** o líder, em 01/01/2027. Hora não informada na ordem do main.
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido):** os erros do framework são amigáveis de depurar por uma LLM, como no compilador Rust ou no compilador Blood, e por um depurador humano? Num crash, o que fica gravado? Tem modo de log de execução para LLM e para usuário?
- **Resposta, verbatim:** *"Quero tudo isso. Não adianta ser ótimo se quem usa não sabe o que acontece"*.
- **O que fica decidido:** o framework inclui os diagnósticos amigáveis para pessoa e para LLM. O escopo que a ordem traz: identificador único de cada erro, com explicação e conserto; receptor de log pronto em texto ou JSON, escolhido por variável de ambiente; trecho marcado nos arquivos; relatório de queda, que é a linha `CRASH-REPORT`; e o fim do comportamento indefinido calado. O item novo é `DIAGNOSTICOS-AMIGAVEIS`, no INBOX do `TODO.md`, com status ⏳ Pendente e sem onda até o plano. O plano do C-level (GL-34) e a pesquisa na web (GL-43) ainda não foram feitos.
- **Onde fica:** esta entrada, a linha `CRASH-REPORT` e a entrada `DIAGNOSTICOS-AMIGAVEIS` do INBOX do `TODO.md`.

### D-WP1-0680 - Os diagnósticos são a trilha paralela agora; CORE-TIMER espera a vez (DIAGNOSTICOS-AMIGAVEIS, CORE-TIMER)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027. Hora não informada na ordem do main.
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido):** quando fazer os diagnósticos? O trabalho principal agora é o desenho 2D, e a regra do projeto permite só uma trilha paralela.
- **Resposta, verbatim:** *"Trilha paralela, já (Recomendado)"*.
- **O que fica decidido:** `DIAGNOSTICOS-AMIGAVEIS` é a trilha paralela, já. O caminho principal continua o desenho 2D, e o limite de uma trilha paralela da GL-32 fica como está. `CORE-TIMER` espera a vez, e a linha dele traz essa nota. Nenhum status mudou por esta decisão.
- **Onde fica:** esta entrada, a linha `CORE-TIMER` e a entrada `DIAGNOSTICOS-AMIGAVEIS` do INBOX do `TODO.md`.

### D-WP1-0681 - Alteração da decisão de 25/08: o framework pode levar frase em inglês; a explicação por identificador vai à wiki (DIAGNOSTICOS-AMIGAVEIS)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027. Hora não informada na ordem do main.
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido):** você pediu erros que se explicam. Em 25/08 você decidiu que o framework nunca traz frases prontas, só nomes e valores, porque quem o usa escreve no próprio idioma. Como conciliar?
- **Resposta, verbatim:** *"Todas as opcoes. Pode alterar a decisao de 25/08, eu nao tinha entendido ela."*
- **Opções oferecidas, como a ordem do main as listou:** frase em inglês no log pronto e no relatório de queda; explicação na wiki por identificador; frase em inglês em todo erro. A resposta marca as três.
- **Decisão original, de 25/08, e onde está:** "Formatação de erro: vocabulário de token, nunca frase; sem catálogo de mensagem", em `docs/manuals/ESCOPO.md` §2 (linhas 200 a 204, com a regra R7 de `docs/api-conventions.md` como origem, e a linha `CORE-ERROR` do `TODO.md`, que a cita com data de 25/08/2026). Ela está como "Decisão do líder, permanente". Não está em `GODS_LAWS.md`: a busca por "nunca frase", "catálogo de mensagem" e "frase" não achou a decisão lá; as entradas de 25/08 de `GODS_LAWS.md` são a emenda de idioma e a GL-40. Por isso a alteração vai só a este registro e ao `TODO.md`, como a ordem pede.
- **O que fica decidido:** a decisão de 25/08 fica alterada. O framework pode levar frase em inglês no log pronto e no relatório de queda; pode ter a explicação de cada identificador na wiki; e pode ter frase em inglês em todo erro.
- **Pendente, não feito nesta entrada:** o texto permanente de `docs/manuals/ESCOPO.md` §2 e a regra R7 de `docs/api-conventions.md` ainda dizem "nunca frase" e "nenhum catálogo de mensagens". Atualizar esses dois textos é um manual canônico, que fica com o main e com o líder; esta entrada não os toca.
- **Onde fica:** esta entrada e a entrada `DIAGNOSTICOS-AMIGAVEIS` do INBOX do `TODO.md`.

### D-WP1-0682 - Menu, janela, sala com paredes e música viram prioridade, por ordem do líder trazida pelo bus (SALA-JOGAVEL)

- **Quem decidiu:** o líder, em 01/01/2027, de manhã, na sessão do GusWorld. A ordem chegou a este projeto pelo bus, no arquivo `inbox/glintfx/20270101-1036-gusworld-primeira-sala-jogavel-prioridade.md` do `gusworld_ia_autocomm`, enviado pela sessão `gusworld`. O `10:36` do nome e do campo `data` é a hora da mensagem, não a hora em que o líder deu a ordem; essa hora a mensagem não informa.
- **Ordem, verbatim, como a mensagem a transcreve:** *"mande ao glintfx e gwme agora tudo o que voce precisa de um framework 2d de grande porte para abrir um menu clicavel com texto de opções uma janela tela cheia ou restaurada no desktop, o menu iniciar o jogo e eu ter um sprite ou um placeholder andando numa sala pequena com paredes, chao simples, paredes que detem o personagem e musica de fundo. Essas necessidades se ainda nao prontas serão as prioridades. Flintfx e gwme devem calcular a ordem de fazer cada um por metodologia ja da tabela de pendências. O texto deve ter opcao de negrito italico e sublinhado e emojis coloridos da tabela mais atual e deve ser atualizável quando a tabela padrao de emojis crescer."* ("Flintfx" e a falta de acentos estão no original.)
- **O que fica decidido:** o que ainda não está pronto, entre o necessário para abrir um menu clicável com texto, uma janela em tela cheia ou restaurada, iniciar o jogo pelo menu, um sprite ou uma forma andando numa sala pequena com chão e paredes que detêm o personagem, e música de fundo, passa a ser prioridade. A ordem entre os itens é deste projeto, pelo método da tabela de pendências. A mensagem do bus lista o que o jogo precisa em oito grupos (janela, texto, menu clicável, troca de tela, personagem, sala, música, abrir e fechar), com os nomes de linha que a sessão `gusworld` achou no `TODO.md` do `origin/main`; esses nomes são relato dela e não foram conferidos nesta entrada.
- **Não feito nesta entrada:** o cálculo da ordem. Outro agente o faz. Nenhuma linha do `TODO.md` mudou de onda, de status, de WSJF nem de lugar por esta entrada.
- **Onde fica:** esta entrada e a entrada `SALA-JOGAVEL` do INBOX do `TODO.md`.

### D-WP1-0683 - Encaixe da ordem da sala: sala primeiro, diagnósticos ao lado (SALA-JOGAVEL, DIAGNOSTICOS-AMIGAVEIS)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027. Hora não informada na ordem do main.
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido), verbatim:** *"Chegou pelo canal entre projetos, enviada pela sessão do GusWorld, uma ordem sua de hoje: menu clicável, janela e tela cheia, personagem numa sala com paredes, música, negrito, itálico, sublinhado e emojis coloridos viram prioridade. Como isso entra junto do que está em andamento?"*
- **Resposta, verbatim:** *"Sala primeiro, diagnósticos ao lado (Recomendado)"*.
- **O que fica decidido:** a sala jogável da D-WP1-0682 vem primeiro, e os diagnósticos (`DIAGNOSTICOS-AMIGAVEIS`) seguem ao lado. INFERÊNCIA, pelo rótulo da opção, porque a ordem do main não trouxe a descrição dela: a sala ocupa o caminho principal, e os diagnósticos continuam a única trilha paralela da D-WP1-0680, dentro do limite de uma trilha paralela da GL-32, que não muda.
- **Onde fica:** esta entrada, a entrada `SALA-JOGAVEL` e a entrada `DIAGNOSTICOS-AMIGAVEIS` do INBOX do `TODO.md`.

### D-WP1-0684 - Negrito, itálico, sublinhado e emoji colorido atualizável pedidos no texto; conflito com a decisão de 25/12 e com o registro de propriedades (TEXT-RICH-REVEAL, EMOJI-COLOR)

- **Quem decidiu:** o líder, na mesma ordem da D-WP1-0682, trazida pelo bus.
- **Trecho da ordem, verbatim:** *"O texto deve ter opcao de negrito italico e sublinhado e emojis coloridos da tabela mais atual e deve ser atualizável quando a tabela padrao de emojis crescer."*
- **O que fica decidido:** o texto na tela tem opção de negrito, itálico e sublinhado, e mostra emojis coloridos da tabela de emojis mais atual, atualizável quando a tabela padrão crescer.
- **Conflito com decisão anterior, achado e não resolvido aqui:**
  - em 25/12/2026, 01:00, por `AskUserQuestion`, o líder respondeu, verbatim, *"Só cor e ícone (Recomendado)"*: a formatação do texto na tela se limita a cor e ícone. Está na entrada "25/12/2026, 01:00" de `docs/decisions/decisoes-autonomas-2026-12.md` e na linha `TEXT-RICH-REVEAL` do `TODO.md`;
  - `docs/gfss-property-registry-v1.md` deixa `font-weight` e `font-style` fora da v1 (linhas 93 e 292) e `text-decoration-*` para depois da 1.0 (linha 293).
  - A ordem de 01/01/2027 é mais nova, mas não diz que altera a de 25/12, ao contrário da D-WP1-0681. Se ela revoga a de 25/12 é pergunta do main ao líder; esta entrada não declara nada revogado e não toca no registro de propriedades.
- **Pendente de decisão do líder, segundo a mensagem do bus:** a origem dos desenhos dos emojis e a licença deles; e o itálico, porque a fonte do jogo, segundo a mensagem, só tem os arquivos normal e negrito (o framework inclina a letra ou o jogo traz um arquivo próprio).
- **Relato, não conferido:** a mensagem do bus diz que a tabela oficial mais nova é a Emoji 18.0, de setembro de 2026, e pede que se confirme na fonte oficial.
- **Onde fica:** esta entrada, a linha `TEXT-RICH-REVEAL`, a linha `EMOJI-COLOR` e a entrada `SALA-JOGAVEL` do INBOX do `TODO.md`.

### D-WP1-0685 - Causa e conserto de cada erro em inglês (DIAGNOSTICOS-AMIGAVEIS, APP-ERROR-REPORT)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027. Hora não informada na ordem do main.
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido), verbatim:** *"Diagnósticos: em 25/12 você pediu o relatório de erro em português. Agora cada erro vai trazer causa e conserto. Em que idioma?"*
- **Resposta, verbatim:** *"Causa e conserto em inglês (Recomendado)"*.
- **O que fica decidido:** a causa e o conserto que cada erro traz ficam em inglês.
- **Decisão anterior citada pela pergunta:** em 25/12/2026, 01:00, por `AskUserQuestion`, idioma do relatório de erro, verbatim *"Português já (Recomendado)"*, na entrada "25/12/2026, 01:00" de `docs/decisions/decisoes-autonomas-2026-12.md` e na linha `APP-ERROR-REPORT` do `TODO.md`. A resposta de hoje fala da causa e do conserto; ela não diz que o resto do relatório de erro deixa de ser em português, e esta entrada não o declara.
- **Sujeita a revisão:** a D-WP1-0687 manda pesquisar na web e nas comunidades todas as perguntas já respondidas, para rever as decisões sobre erros. Esta decisão vale até essa revisão.
- **Onde fica:** esta entrada, a linha `APP-ERROR-REPORT` e a entrada `DIAGNOSTICOS-AMIGAVEIS` do INBOX do `TODO.md`.

### D-WP1-0686 - Relatório de queda no Linux grava o caminho completo até a queda (CRASH-REPORT)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027. Hora não informada na ordem do main.
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido), verbatim:** *"Relatório de queda no Linux: quanto do caminho até a queda gravar?"*
- **Resposta, verbatim:** *"Caminho completo (Recomendado)"*.
- **O que fica decidido:** no Linux, o relatório de queda grava o caminho completo até a queda.
- **Sujeita a revisão:** como a D-WP1-0685, vale até a revisão que a D-WP1-0687 manda fazer.
- **Onde fica:** esta entrada e a linha `CRASH-REPORT` do `TODO.md`.

### D-WP1-0687 - Despejo de memória sem decisão; pesquisa na web e nas comunidades para rever as decisões sobre erros (DIAGNOSTICOS-AMIGAVEIS, CRASH-REPORT)

- **Quem respondeu:** o líder, por `AskUserQuestion`, em 01/01/2027. Hora não informada na ordem do main.
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido), verbatim:** *"Despejo de memória: o framework grava o seu próprio, além do relatório em texto?"*
- **Resposta, verbatim:** *"veja web e comunidades para todas perguntas que respondi e veja os top 20 pedidos se tiver para rever decisoes sobre erros e o que fazer"*.
- **O que fica decidido:** o despejo de memória continua sem decisão. Antes dela, pesquisar na web e nas comunidades todas as perguntas que o líder já respondeu sobre erros, e os 20 pedidos mais frequentes, se existir essa lista, para rever as decisões sobre erros e o que fazer (GL-44).
- **Alcance:** a resposta diz "todas perguntas que respondi". INFERÊNCIA pela leitura do texto: entram pelo menos a D-WP1-0685 e a D-WP1-0686, e podem entrar as decisões sobre erros anteriores a elas.
- **Não feito nesta entrada:** a pesquisa, e a pergunta do despejo de memória que volta ao líder depois dela.
- **Onde fica:** esta entrada, a linha `CRASH-REPORT` e a entrada `DIAGNOSTICOS-AMIGAVEIS` do INBOX do `TODO.md`.

### D-WP1-0688 - Despejo de memória opcional no Windows, com exceção à GL-04 e o dbghelp na lista da GL-07 (CRASH-REPORT, DIAGNOSTICOS-AMIGAVEIS)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre 11:20 e 11:29 (hora informada pelo orquestrador).
- **Pergunta, verbatim:** *"Gravar um próprio no Windows quebraria a lei de comportamento igual nos dois sistemas (GL-04). O que faz o framework?"*. Contexto registrado pela sessão coordenadora, sem autor estabelecido: a mesma pergunta começa dizendo que a pesquisa da D-WP1-0687 foi feita e não muda nada do que o líder já respondeu sobre erros.
- **Resposta, verbatim:** *"Despejo opcional no Windows"*.
- **Descrição da opção, no relato do orquestrador:** autoriza a quebra da GL-04; vem desligado, o jogo liga, o arquivo leva memória do jogo e nunca é enviado. A opção também põe o `dbghelp` na lista fechada da GL-07.
- **O que fica decidido:** no Windows, o framework pode gravar um despejo de memória próprio na queda, além do relatório em texto. O despejo vem desligado e só o jogo o liga. O arquivo leva memória do jogo e nunca é enviado. É quebra declarada da GL-04, só nesse despejo, e o `dbghelp` entra na lista da GL-07 só para ele. Fica fechada a pendência do despejo de memória da D-WP1-0687. Pela pergunta, a D-WP1-0685 e a D-WP1-0686 continuam valendo depois da pesquisa.
- **Não decidido aqui:** o que o framework faz no Linux quanto a despejo de memória próprio. A pergunta e a resposta falam do Windows.
- **Onde fica:** esta entrada; a exceção de 01/01/2027 na GL-04 e a nota de mesma data junto da GL-07, em `GODS_LAWS.md`, com o texto ainda não mostrado ao líder para confirmação (LEI DAS LEIS); a linha `CRASH-REPORT` e a entrada `DIAGNOSTICOS-AMIGAVEIS` do INBOX do `TODO.md`.

### D-WP1-0689 - O cabeçalho unwind.h entra na lista fechada da GL-07, para o caminho completo da queda no Linux (CRASH-REPORT)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre 11:20 e 11:29 (hora informada pelo orquestrador).
- **Pergunta, verbatim:** *"O caminho completo até a queda no Linux precisa de um cabeçalho do próprio compilador (unwind.h). Eu não disse isso na pergunta anterior: ele entra na lista fechada do que o framework pode usar (GL-07)?"*
- **Resposta, verbatim:** *"Sim, entra (Recomendado)"*.
- **O que fica decidido:** o `unwind.h`, que vem com o compilador, entra na lista fechada da GL-07, só para gravar o caminho completo até a queda no Linux (D-WP1-0686). A `SO_HEADER_ALLOWLIST` de `tests/tools/check_dep_zero.py` não mudou nesta entrada; ela muda na fatia que usar o cabeçalho.
- **Onde fica:** esta entrada; a nota de 01/01/2027 junto da GL-07 em `GODS_LAWS.md`, com o texto ainda não mostrado ao líder para confirmação (LEI DAS LEIS); a linha `CRASH-REPORT` do `TODO.md`.

### D-WP1-0690 - A auditoria final antes da v1 confere que todo módulo do framework está coberto pelos diagnósticos (AUDIT-DIAG-COVERAGE-1.0, DIAGNOSTICOS-AMIGAVEIS)

- **Quem decidiu:** o líder, em 01/01/2027. Hora não informada na ordem do main.
- **Ordem, verbatim:** *"ponha na aditoria final, antes da v1, checar se todos os modulos do framework estão contemplados pelo checador de erros"* ("aditoria" está no original).
- **Leitura do orquestrador, registrada como tal:** "checador de erros" é o sistema de diagnósticos da `DIAGNOSTICOS-AMIGAVEIS`. A leitura é do orquestrador, não do líder.
- **O que fica decidido:** a auditoria final, antes da v1, confere que todos os módulos do framework estão cobertos pelos diagnósticos.
- **Critério, redigido pelo orquestrador a partir da ordem:** os módulos são todas as pastas de `include/` e de `src/`, enumeradas por comando na hora da auditoria, nunca por lista fixa. Cada módulo precisa de cobertura nos diagnósticos: código e frase em cada recusa, eventos de log e relatório. Módulo sem cobertura reprova a auditoria, e contagem zero também reprova (GL-40).
- **Item:** o dossiê de auditoria da 1.0 não é item do `TODO.md` (GL-24; cabeçalho do `TODO.md`, "dossiê de auditoria pré-1.0 não são item"). Por isso o critério entra como entrada nova `AUDIT-DIAG-COVERAGE-1.0` no INBOX, no molde da linha `AUDIT-ATOMIC-1.0`, sem onda e sem ordem.
- **Onde fica:** esta entrada e as entradas `AUDIT-DIAG-COVERAGE-1.0` e `DIAGNOSTICOS-AMIGAVEIS` do INBOX do `TODO.md`.

### D-WP1-0691 - A sala anda uma frente por vez, mais os diagnósticos (SALA-JOGAVEL)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre 11:40 e 11:49 (hora informada pelo orquestrador).
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido), verbatim:** *"Sala: janela, texto, mapa e som podem ser feitos ao mesmo tempo? A lei do projeto (GL-32) pede um caminho principal e no máximo uma trilha ao lado, que hoje são os diagnósticos."*
- **Resposta, verbatim:** *"Uma de cada vez"*.
- **O que fica decidido:** janela, texto, mapa e som da sala andam uma frente por vez, mais os diagnósticos como trilha ao lado (D-WP1-0683). A GL-32 não muda.
- **Onde fica:** esta entrada e a entrada `SALA-JOGAVEL` do INBOX do `TODO.md`.

### D-WP1-0692 - Criar uma onda própria da sala (SALA-JOGAVEL)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre 11:40 e 11:49 (hora informada pelo orquestrador).
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido), verbatim:** *"Posso juntar na tabela os itens da sala numa onda própria? Vários deles estão hoje em ondas que você mesmo escolheu (texto e som, por exemplo)."*
- **Resposta, verbatim:** *"Criar a onda da sala (Recomendado)"*.
- **O que fica decidido, como o orquestrador descreveu a opção:** uma onda própria, `W-SALA`, para onde vão só as linhas da sala, cada uma com o motivo da mudança. As ondas que o líder tinha escolhido para essas linhas mudam por esta decisão.
- **Não feito nesta entrada:** a criação da onda e a mudança das linhas. Outro agente revisa a ordem antes; nenhuma linha do `TODO.md` mudou de onda aqui.
- **Onde fica:** esta entrada e a entrada `SALA-JOGAVEL` do INBOX do `TODO.md`.

### D-WP1-0693 - Tela cheia sobe com a sala, mas os consertos da W9-R vêm antes (SALA-JOGAVEL, WINCTL-FULLSCREEN)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre 11:40 e 11:49 (hora informada pelo orquestrador).
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido), verbatim:** *"Tela cheia sobe na fila junto com a sala? Em 25/12 você tinha deixado a janela para depois, e em 23/12 mandou fazer os consertos pendentes antes de tudo."*
- **Resposta, verbatim:** *"Sobe, mas consertos primeiro"*.
- **O que fica decidido, como o orquestrador descreveu a opção:** a tela cheia sobe na fila junto com a sala, e a `W9-R`, a onda dos consertos, continua antes.
- **Onde fica:** esta entrada, a linha `WINCTL-FULLSCREEN` e a entrada `SALA-JOGAVEL` do INBOX do `TODO.md`.

### D-WP1-0694 - Negrito, itálico, sublinhado e riscado entram na primeira versão do texto; alteração da decisão de 25/12 (TEXT-RICH-REVEAL, SALA-JOGAVEL)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre 11:40 e 11:49 (hora informada pelo orquestrador).
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido), verbatim:** *"Negrito, itálico e sublinhado entram na primeira versão do texto? Em 25/12 você escolheu só cor e ícone; a ordem de hoje pede os três."*
- **Resposta, verbatim:** *"Entram na primeira (Recomendado)"*.
- **O que fica decidido, como o orquestrador descreveu a opção:** negrito, itálico, sublinhado e riscado entram na primeira versão do texto, inclusive num trecho só da frase. Isto altera a decisão de 25/12/2026, 01:00, *"Só cor e ícone (Recomendado)"* (entrada "25/12/2026, 01:00" de `docs/decisions/decisoes-autonomas-2026-12.md`, linha `TEXT-RICH-REVEAL`), e resolve o conflito que a D-WP1-0684 deixou aberto. O riscado não estava na ordem da D-WP1-0682; entra pela descrição da opção.
- **Pendente, não feito nesta entrada:** `docs/gfss-property-registry-v1.md`, linhas 93, 292 e 293, ainda deixa `font-weight`, `font-style` e `text-decoration-*` fora da v1. É documento de especificação, que fica com o main; esta entrada não o toca. A decisão de 25/12 não está em `GODS_LAWS.md`, e por isso nada muda lá.
- **Onde fica:** esta entrada, a linha `TEXT-RICH-REVEAL` e a entrada `SALA-JOGAVEL` do INBOX do `TODO.md`.

### D-WP1-0695 - Sem arquivo de itálico ou de negrito, o framework inclina ou engrossa a letra sozinho (TEXT-RICH-REVEAL, SALA-JOGAVEL)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre 11:40 e 11:49 (hora informada pelo orquestrador).
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido), verbatim:** *"Quando a fonte do jogo não tem o arquivo de itálico ou de negrito, o que o framework faz?"*
- **Resposta, verbatim:** *"Inclina ou engrossa sozinho (Recomendado)"*.
- **O que fica decidido, como o orquestrador descreveu a opção:** quando a fonte não tem o arquivo de itálico ou de negrito, o framework inclina ou engrossa a letra sozinho, e o jogo pode desligar isso. Isto altera a nota do registro de propriedades (`docs/gfss-property-registry-v1.md`, linha 93: a trilha de fonte "não fabrica negrito"; e linha 292: "sem síntese de negrito (D8)").
- **Pendente, não feito nesta entrada:** o texto de `docs/gfss-property-registry-v1.md`, que fica com o main.
- **Onde fica:** esta entrada, a linha `TEXT-RICH-REVEAL` e a entrada `SALA-JOGAVEL` do INBOX do `TODO.md`.

### D-WP1-0696 - O texto sai primeiro só com a letra desenhada direto; alteração em parte da decisão 36 de 26/08 (FONT-RASTER, SALA-JOGAVEL)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre 11:40 e 11:49 (hora informada pelo orquestrador).
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido), verbatim:** *"Em 26/08 você pediu os dois modos de desenhar letra desde o começo. Posso entregar o texto primeiro só com o modo direto?"*
- **Resposta, verbatim:** *"Direto primeiro (Recomendado)"*.
- **O que fica decidido:** o texto é entregue primeiro só com o modo direto de desenhar letra. Isto altera em parte a decisão 36, de 26/08/2026, verbatim *"Híbrido desde o começo"* (letra desenhada nos corpos pequenos, campo de distância nos grandes), registrada em `docs/manuals/ESCOPO.md`, "Decisão 36", e na linha `FONT-RASTER` do `TODO.md`. INFERÊNCIA pela palavra "primeiro": o campo de distância continua decidido e vem depois; a resposta não o tira.
- **Pendente, não feito nesta entrada:** o texto de `docs/manuals/ESCOPO.md`, "Decisão 36", que é manual canônico e fica com o main; e a nota de `docs/decisions/corte-1.0.md` sobre `FONT-HYBRID-THRESHOLD`. A decisão 36 não está em `GODS_LAWS.md`, e por isso nada muda lá.
- **Onde fica:** esta entrada, a linha `FONT-RASTER` e a entrada `SALA-JOGAVEL` do INBOX do `TODO.md`.

### D-WP1-0697 - No mapa da sala, o arquivo do editor vem antes da parede que segura o personagem (SALA-JOGAVEL)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre 11:40 e 11:49 (hora informada pelo orquestrador).
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido), verbatim:** *"No mapa, o que vem antes: o arquivo do editor ou a parede que segura o personagem?"*
- **Resposta, verbatim:** *"Arquivo antes (Recomendado)"*.
- **O que fica decidido:** o arquivo de mapa gravado pelo editor vem antes da parede que segura o personagem.
- **Onde fica:** esta entrada e a entrada `SALA-JOGAVEL` do INBOX do `TODO.md`.

### D-WP1-0698 - O menu da primeira sala é montado pelo jogo com peças soltas (SALA-JOGAVEL)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre 11:40 e 11:49 (hora informada pelo orquestrador).
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido), verbatim:** *"O menu da primeira sala: peças soltas que o jogo monta, ou esperar o botão pronto do framework?"*
- **Resposta, verbatim:** *"Peças soltas (Recomendado)"*.
- **O que fica decidido:** o menu da primeira sala é montado pelo jogo com peças soltas do framework, sem esperar o botão pronto.
- **Onde fica:** esta entrada e a entrada `SALA-JOGAVEL` do INBOX do `TODO.md`.

### D-WP1-0699 - Confirmado o texto das exceções de 01/01/2027 da GL-04 (despejo de memória no Windows) e da GL-07 (`unwind.h` e `dbghelp`)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027. Hora não informada na ordem do main.
- **O que estava pendente:** o texto das exceções de 01/01/2027 em `GODS_LAWS.md` (D-WP1-0688 na GL-04; D-WP1-0689 e D-WP1-0688 nas notas da GL-07) foi redigido pelo agente a partir das respostas, e as duas frases "ainda não foi mostrado ao líder para confirmação" pediam a confirmação (LEI DAS LEIS).
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido):** a pergunta citou os dois textos e o argumento contra: é a primeira diferença de comportamento aceita entre os sistemas em produto, e pode virar precedente. Começa com *"Gravei nas leis a sua autorização de hoje e preciso da confirmação do texto."*
- **Resposta, verbatim:** *"Confirmo o texto (Recomendado)"*.
- **O que fica decidido:** o texto das duas notas fica confirmado como está. Esta confirmação supera a frase "ainda não foi mostrado ao líder para confirmação" nas duas notas. O texto antigo não foi apagado.
- **Onde fica:** `GODS_LAWS.md`, logo após a exceção da GL-04 e logo após as notas da GL-07. Esta entrada.

### D-WP1-0700 - Os consertos da `W9-R` começam já, sem esperar o fechamento do grupo anterior (SALA-JOGAVEL)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027. Hora não informada na ordem do main.
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido):** *"Você mandou fazer os consertos antes da sala. Mas a decisão de 23/12 só libera essa leva de consertos depois de fechar o grupo anterior, que ainda espera controle de videogame e escala, coisas que a sala não usa. Os consertos começam já?"*
- **Resposta, verbatim:** *"Começam já (Recomendado)"*.
- **O que fica decidido:** os consertos da `W9-R` começam já, sem esperar o fechamento do grupo anterior (controle de videogame e escala). Isto muda a precondição que a decisão de 23/12/2026 punha a essa leva. A ordem da D-WP1-0693 não muda: a `W9-R` continua antes da tela cheia e da sala.
- **Pendente, não feito nesta entrada:** a coluna de pré-requisito das linhas da `W9-R` no `TODO.md` não foi editada; fica para o main conferir.
- **Onde fica:** esta entrada e a entrada `SALA-JOGAVEL` do INBOX do `TODO.md`.

### D-WP1-0701 - Os desenhos dos emojis coloridos vêm do jogo, que entrega a fonte (SALA-JOGAVEL, EMOJI-COLOR)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027. Hora não informada na ordem do main.
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido):** *"De onde vêm os desenhos dos emojis coloridos? Pelo parecer (não é consultoria jurídica), nenhuma das duas primeiras opções tem impedimento; e todo jogo que usa o framework já sai sob a licença AGPL."*
- **Resposta, verbatim:** *"O jogo entrega a fonte (Recomendado)"*.
- **Texto da opção escolhida, verbatim (pergunta do main, 01/01/2027):** *"O framework não traz desenho. Lê, por exemplo, a fonte Noto Color Emoji, que permite uso comercial com um aviso num arquivo."*
- **O que fica decidido:** o framework não traz os desenhos dos emojis coloridos; ele lê a fonte que o jogo entrega (por exemplo, a Noto Color Emoji, com o aviso de uso comercial num arquivo). O parecer citado na pergunta não é consultoria jurídica.
- **Onde fica:** esta entrada, a entrada `SALA-JOGAVEL` do INBOX e a linha `EMOJI-COLOR` do `TODO.md`.

### D-WP1-0702 - Quem atualiza a tabela de emojis quando o padrão crescer: "Os dois" (SALA-JOGAVEL, EMOJI-COLOR)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027. Hora não informada na ordem do main.
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido):** *"Quem atualiza a tabela de emojis quando o padrão crescer?"*
- **Resposta, verbatim:** *"Os dois (Recomendado)"*.
- **Texto da opção escolhida, verbatim (pergunta do main, 01/01/2027):** *"O framework traz uma de fábrica e o jogo pode entregar uma mais nova por arquivo, sem mudar código."*
- **O que fica decidido:** o framework traz uma tabela de emojis de fábrica, e o jogo pode entregar uma mais nova por arquivo, sem mudar código. Por isso a tabela atualiza-se pelos dois caminhos.
- **Onde fica:** esta entrada, a entrada `SALA-JOGAVEL` do INBOX e a linha `EMOJI-COLOR` do `TODO.md`.

### D-WP1-0703 - A música da sala começa em WAV e passa a MP3 logo depois (SALA-JOGAVEL)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027. Hora não informada na ordem do main.
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido):** *"A música da sala: começa em WAV, com MP3 logo depois? As duas músicas que o jogo tem são MP3. Pelo parecer, nada legal impede o MP3."*
- **Resposta, verbatim:** *"WAV primeiro, MP3 em seguida (Recomendado)"*.
- **O que fica decidido:** a música da sala entra primeiro em WAV e logo em seguida em MP3. As linhas que já existem, `AUD-DECODE` (WAV) e `AUD-DECODE-MP3`, ficam onde estão; a tabela não é reordenada.
- **Onde fica:** esta entrada e a entrada `SALA-JOGAVEL` do INBOX do `TODO.md`.

### D-WP1-0704 - Na diagonal contra parede reta, o passo desliza ao longo dela, e o jogo pode mandar parar (MAP-STEP-RESOLVE)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, ~14:50 (hora informada pelo coordenador).
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido):** *"Quando o personagem anda na diagonal contra uma parede reta, ele desliza ao longo dela ou para? O GusWorld pede que o framework já devolva o passo deslizando. Godot e a biblioteca bump.lua deslizam por padrão, e dão como desligar ou trocar a reação. A regra da quina não muda: a diagonal só passa com as duas vizinhas livres."*
- **Resposta, verbatim:** *"Desliza, e o jogo pode mandar parar (Recomendado)"*.
- **Descrição da opção (relato do coordenador):** *"O passo já vem deslizando; quem quiser outro comportamento escolhe a opção de parar."*
- **O que fica decidido:** o passo que `MAP-STEP-RESOLVE` devolve desliza ao longo da parede reta na diagonal, e o jogo pode pedir que o passo pare. A regra da quina não muda: a diagonal só passa com as duas vizinhas livres.
- **Pendente, não feito nesta entrada:** status e ordem da linha `MAP-STEP-RESOLVE` não mudam; o teste de deslize entra quando a linha for implementada.
- **Onde fica:** esta entrada e a célula de descrição de `MAP-STEP-RESOLVE` no `TODO.md`.

> Respostas do líder de 01/01/2027, entre ~15:45 e ~16:00 (hora informada pelo coordenador), por `AskUserQuestion`, registradas em D-WP1-0705 a D-WP1-0714. O registro não muda a lista fechada de cabeçalhos (`SO_HEADER_ALLOWLIST`), e não aplica a lista de edições do `TODO.md` da pesquisa da sala (§12 de `.trabalho/pesquisa-3012/ordem-sala.md` (pesquisa local, não versionada), que fica para o agente aplicar depois).

### D-WP1-0705 - Diagnósticos: cada erro tem código e nome fixos (identificação pública)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre ~15:45 e ~16:00.
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido):** *"Nos diagnósticos, cada erro do framework terá uma identificação fixa que nunca é reaproveitada. Depois de publicada, não dá para trocar sem quebrar quem usa. Que forma ela tem?"*
- **Resposta, verbatim:** *"Código e nome (Recomendado)"*.
- **O que fica decidido:** a identificação de cada erro do framework tem código e nome, fixos e nunca reaproveitados.
- **Onde fica:** esta entrada.

### D-WP1-0706 - Diagnósticos: compilar o framework não exige programa extra (geração da tabela de erros)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre ~15:45 e ~16:00.
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido):** *"A lista de erros fica escrita uma vez e o resto (tabela no programa e páginas de ajuda) é gerado a partir dela. Quem compila o framework precisa de mais algum programa instalado?"*
- **Resposta, verbatim:** *"Não precisa (Recomendado)"*.
- **O que fica decidido:** a lista de erros é escrita uma vez; a tabela do programa e as páginas de ajuda são geradas a partir dela, e quem compila o framework não precisa de programa extra instalado.
- **Onde fica:** esta entrada.

### D-WP1-0707 - Diagnósticos: o jogo compara o erro com constante do framework

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre ~15:45 e ~16:00.
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido):** *"Como o programa do jogo reconhece um erro específico para reagir a ele?"*
- **Resposta, verbatim:** *"Constante no framework (Recomendado)"*.
- **O que fica decidido:** o programa do jogo reconhece um erro específico comparando com uma constante que o framework define.
- **Onde fica:** esta entrada.

### D-WP1-0708 - Diagnósticos: o código do erro nunca se perde ao viajar dentro do erro

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre ~15:45 e ~16:00.
- **Pergunta (contexto registrado pela sessão coordenadora, sem autor estabelecido):** *"Como o código do erro viaja dentro do erro que o framework devolve? O tamanho do erro não muda em nenhuma das duas, e jogo já compilado continua funcionando."*
- **Resposta, verbatim:** *"Nunca se perde (Recomendado)"*.
- **O que fica decidido:** o código do erro viaja dentro do erro devolvido pelo framework sem se perder; o tamanho do erro não muda, e jogo já compilado continua funcionando.
- **Onde fica:** esta entrada.

### D-WP1-0709 - Sala: a prova da entrada no CachyOS sai por montagem do gerenciador de janelas a partir da foto de pacotes congelada (P1)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre ~15:45 e ~16:00.
- **Pergunta (pesquisa da sala, `.trabalho/pesquisa-3012/ordem-sala.md` (pesquisa local, não versionada) §13, P1):** a prova da porta de entrada no CachyOS, que a D8 reabriu; o diretor técnico mediu um caminho que não troca nenhuma versão travada da onda.
- **Resposta, verbatim:** *"Provar por esse caminho (Recomendado)"*.
- **O que fica decidido:** a prova no CachyOS segue o caminho medido: montar o gerenciador de janelas a partir da foto dos pacotes já congelada. Responde à D8. A regra de ferramentas fixas não ganha exceção.
- **Onde fica:** esta entrada.

### D-WP1-0710 - Sala: as três peças do editor entram na onda da sala (P2)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre ~15:45 e ~16:00.
- **Pergunta (pesquisa da sala, §13, P2):** o editor de mapa precisa de escrever texto e saber se falhou, sortear bytes para o identificador do mapa e gravar arquivo sem deixá-lo pela metade. Cada uma estava em onda posterior.
- **Resposta, verbatim:** *"Entram na sala (Recomendado)"*.
- **O que fica decidido:** `TEXTO-SAIDA-AVISA-FALHA`, `CORE-RANDOM-SYSTEM-BYTES` e `FILE-SAVE` entram na onda da sala. Isto desfaz as escolhas de onda de 25/12, 23/12 e 24/12 para essas três peças. A aplicação na tabela (§12 da pesquisa) fica para depois.
- **Onde fica:** esta entrada.

### D-WP1-0711 - Sala: item a mais na lista fechada de partes do sistema para sortear bytes no Linux (P3)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre ~15:45 e ~16:00.
- **Pergunta (pesquisa da sala, §13, P3):** sortear bytes no Linux do jeito que o mercado usa precisa de um item a mais na lista fechada de partes do sistema, como foi com o sinal de saída fechada, em 25/12. Permite?
- **Resposta, verbatim:** *"Permitir o item (Recomendado)"*.
- **O que fica decidido:** a lista fechada de partes do sistema ganha o item de sorteio de bytes do Linux. A nota correspondente entra na GL-07 de `GODS_LAWS.md`, sem escolher o cabeçalho: o candidato registrado na pesquisa (§2b, opção ii) é `sys/random.h`, e a fatia nomeia o cabeçalho pela pesquisa da GL-43. A `SO_HEADER_ALLOWLIST` não muda com este registro.
- **Onde fica:** esta entrada e `GODS_LAWS.md`, GL-07.

### D-WP1-0712 - Sala: o exemplo final não espera o emoji colorido (P4)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre ~15:45 e ~16:00.
- **Pergunta (pesquisa da sala, §13, P4):** o exemplo final da sala espera os emojis coloridos?
- **Resposta, verbatim:** *"Não espera (Recomendado)"*.
- **O que fica decidido:** o exemplo da sala sai sem esperar o emoji colorido; o emoji vem depois, com aviso próprio.
- **Onde fica:** esta entrada.

### D-WP1-0713 - Sala: a onda de manutenção de ferramentas vem antes da sala (P5, resposta não recomendada)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre ~15:45 e ~16:00.
- **Pergunta (pesquisa da sala, §13, P5):** a regra de 23/12 põe uma onda de manutenção de ferramentas depois de cada três de produto, e há uma marcada logo depois dos consertos atuais. A sala passa na frente?
- **Resposta, verbatim:** *"Manutenção primeiro"*. Esta não é a opção recomendada, que era *"A sala vem antes dela"* (§13, P5, a). É a opção b, *"A manutenção vem antes."*
- **O que fica decidido:** a onda de manutenção de ferramentas que vem depois da `W9-R` sai antes da onda da sala, como na regra de 23/12. Isto é a escolha do líder, e o registro guarda que ela foi contra a recomendação.
- **Onde fica:** esta entrada.

### D-WP1-0714 - Sala: a parte pública de mapa abre o mapa inteiro de uma vez (P6)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, entre ~15:45 e ~16:00.
- **Pergunta (pesquisa da sala, §13, P6):** para o jogo abrir a sala, falta a parte pública que abre um arquivo de mapa, amarrada em 24/12 à leitura por pedaços. Separar?
- **Resposta, verbatim:** *"Mapa inteiro agora (Recomendado)"*.
- **O que fica decidido:** a sala abre o mapa inteiro de uma vez. A leitura por pedaços entra depois, como funções a mais, sem mexer nas que já existem. A revisão de API deve cuidar dessa segunda etapa.
- **Onde fica:** esta entrada.

### D-WP1-0715 - Lei: confirmação do texto da nota de sorteio de bytes no Linux na GL-07 (identificador de mapa)

- **Quem decidiu:** o líder, por `AskUserQuestion`, em 01/01/2027, hora não informada na ordem.
- **Pergunta (GL-07, nota de 01/01 sobre o item do sorteio de bytes):** o cabeçalho exato não entra na nota; a pesquisa da fatia escolhe e nomeia (candidato `sys/random.h`); a lista do verificador só muda na fatia que usar o item. Contra mostrado: deixa o nome final para ser escolhido sem voltar ao líder. Confirma?
- **Resposta, verbatim:** *"Confirmo o texto (Recomendado)"*.
- **O que fica decidido:** o texto da nota fica como está em `GODS_LAWS.md`, GL-07. O nome final do cabeçalho cabe à fatia, como a nota diz; o líder aceitou esse contra ao confirmar.
- **Onde fica:** esta entrada e `GODS_LAWS.md`, GL-07, logo após a nota de 01/01 sobre o item do sorteio de bytes (D-WP1-0711).

### D-WP1-0716 - Marcas de versão: autorização permanente do líder para criar e enviar vA.B.C.D, exceto o primeiro número (GL-26)

- **Quem decidiu:** o líder, em 01/01/2027, por volta das 22:2x. A ordem veio no chat, e as duas respostas vieram por `AskUserQuestion`. Hora exata não informada na ordem.
- **Ordem, verbatim:** *"Autorizo numerar as tags dentro das regras, exceto o primeiro número"*.
- **Pergunta sobre o alcance (resumida; o argumento contrário foi apresentado antes: marca publicada é presa por quem usa o framework e não se desfaz sem quebrar essa pessoa):** até onde vai a autorização, com o primeiro número continuando só do líder.
- **Resposta, verbatim:** *"Escolher e também marcar"*.
- **Pergunta sobre o texto (resumida):** confirma o texto que entra na regra das versões da GL-26.
- **Resposta, verbatim:** *"Confirmo o texto (Recomendado)"*.
- **O que fica decidido:** o agente principal pode escolher o número, criar e enviar a marca `vA.B.C.D` sem pedir a cada vez, quando houver no tronco novidade (sobe B), correção (sobe C) ou revisão de empacotamento sem mudança de código (sobe D), com o CI do commit exato verde (GL-50). O primeiro número (A) continua só do líder. Publicar página de lançamento continua exigindo aval. Cada marca é avisada ao líder no mesmo turno e ao Gus Dragon (GL-37). A autorização excetua a frase "Tag e release continuam exigindo aval explícito do líder" e a GL-11 só quanto à marca de versão.
- **Onde fica:** esta entrada, e o bloco `L26-VERSION` da GL-26 em `GODS_LAWS.md` e em `docs/manuals/ESCOPO.md` (as duas cópias, idênticas).
