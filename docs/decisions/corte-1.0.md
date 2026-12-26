<!-- Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md -->
> **Versão versionada (24/12/2026, 25/12 00:10).** Cópia do arquivo local de corte da 1.0 (`revisao-2312/corte-1.0.md`, que não muda). Única diferença: um caminho local com nome de usuário foi trocado por marcador neutro (regra de dados sensíveis do repositório público). Conferido também: sem e-mail, sem segredo, sem nome civil e sem dado de criança.

# Corte da 1.0: o que pode ficar para depois

- **Data:** 23/12/2026. A hora não foi lida, porque este agente não tem o comando `date`.
- **Autor:** Capitolino (CPO).
- **Pedido:** ordem do líder de 23/12, repassada pelo orquestrador: *"Eu marco item a item"*.
- **Nada foi editado** além deste arquivo.
- **Leis aplicadas:**
  - GL-02: julgar pelo consumidor que ainda não conhecemos.
  - GL-27: fato separado de inferência, e todo "depois" tem citação.
  - GL-32: mover com o motivo escrito, nunca pular. Onde "depois" muda um lugar que o líder deu, está marcado.
  - GL-44: o que o mercado faz e o que a comunidade reclama, com fonte, nunca pelo mais fácil.
  - GL-04: o par Linux e Windows anda junto.
  - GL-26 e `ESCOPO.md` §3: o que sobe o B e o que sobe o A.
  - GL-28: propriedade que a folha aceita e ninguém pinta é defeito.
  - GL-33: mudança no mapa avisa o mapeditor.
  - L-63: o item da wiki.

## Resumo das decisões (segunda passada)

**Ordem do líder de 23/12, verbatim:** *"C- level decide"*. O corte deixou de ser recomendação e passou a ser decisão do C-level, pela ordem dele já em vigor: *"C-level decide dúvidas: SEMPRE busca na web, outros frameworks e comunidades e decide pelo mais completo e que dê melhor cobertura aos pedidos da comunidade"* (GL-44).
- O motivo, a fonte, a porta de mão única e o custo de desfazer de cada decisão estão na seção "Decisões", logo abaixo.
- A lista final do que vai para PÓS-1.0 vem depois dela.
- Onde os grupos mais abaixo dizem "recomendação" e a seção "Decisões" diz outra coisa, vale a Decisão.

- **Fonte desta passada:** o `TODO.md` da cópia `.trabalho/w9/decisoes-2312`, com 1098 linhas de tabela, mais novo que o da primeira passada.
- **Universo: 348 linhas** abertas de produto até a W18.
  - Saíram 3, que fecharam: DOC-NINEPATCH-TWIN, API-PNG-WIKI-FUZZER e API-PNG-COLOUR.
  - Entraram 51 novas, da lista do CTO, e cada uma foi classificada abaixo.
  - 80 ficam antes por natureza, pelo motivo de cada bloco no fim do arquivo:
    - estão em curso na W9;
    - foram decididas hoje por você;
    - são o sorteio;
    - são pré-requisito de linha em curso;
    - são portões da 1.0;
    - são ferramenta de teste;
    - ou já estão em PÓS-1.0.

    As outras 268 estão nos 12 grupos.
- **Decidido:**
  - 67 linhas vão para PÓS-1.0, cerca de 19%;
  - 279 ficam antes: 201 nos grupos e 78 no bloco;
  - 2 já estavam em PÓS-1.0.
- **Como se chegou a esse número:**
  - a primeira passada recomendava 132 para depois;
  - a releitura pelo mais completo trouxe 18 de volta, e a wiki para iniciantes foi decidida PÓS-1.0 pela L-63, o que deu 115;
  - **o líder decidiu em 23/12, verbatim: *"Manter antes da 1.0"*.** A interface fica antes: as 31 linhas do grupo 1 e as três GFSS-* do grupo 4. A GL-32 não muda;
  - com a folha na 1.0, voltaram para antes mais 14 linhas que dependiam dela: o motor de animação, a borda, o degradê, a transparência de grupo, a palavra `image-rendering` da folha, as molduras que as bordas da folha usam, e dois exemplos (D-07 e D-17).
- **Mudou desde a primeira passada:**
  - a GL-CTX-SHARED-EGLDISPLAY, a FILE-UTF8 e a EXE-PATH foram para a onda curta de consertos (W9-R);
  - a GL17-COLOUR-SPLIT foi para a W-PNG-2 e aparece como pendente de desenho;
  - a CMAKE45-UPSTREAM foi para PÓS-1.0.

**1. Interface: folha de estilo e layout (31 linhas).**
- **O que é:** menu, HUD e tela de opções montados por uma folha de estilo (cor, borda, fonte, estado do botão) e por um motor que calcula onde cada caixa fica.
- **O que quem usa o framework perde se for para depois:** na 1.0, ele desenha e posiciona cada caixa à mão, como se faz no SDL3, no SFML e no raylib. Não perde nada já prometido, porque a folha ainda não tem porta pública.
- **Decisão do líder, 23/12, verbatim:** *"Manter antes da 1.0"*. As 31 linhas ficam antes, e a GL-32 não muda (D-02).
  - O `gfui/node_view.hpp` fica como está, sem a marca de experimental (D-03).
  - A GFSS-FOLHA-CUSTO-E-TETOS fica inteira antes. O teto do leitor de símbolos, que já é público, vem primeiro, por segurança (D-04).

**2. Animação (18 linhas).**
- **O que é:** transições, quadros-chave, linha do tempo, troca de quadro do sprite e efeitos com nome (pulo, tremor, brilho, botão apertado).
- **O que perde se for para depois:** quem usa o framework anima à mão a cada quadro, com as curvas de suavização que já existem.
- **Decisão:** antes 9, PÓS-1.0 9 (D-07).
  - Fica antes o motor inteiro:
    - transição;
    - quadros-chave;
    - linha do tempo;
    - troca de quadro do sprite (andar em ciclo, ordem sua de 09/09);
    - aviso de fim;
    - velocidade de toda animação;
    - semente de sorteio;
    - movimento em curva.

    Fica antes também o exemplo do botão apertado.
  - Vão para PÓS-1.0 os efeitos com nome (pulo, agachar, tremor, imagem residual, brilho, onda e os presets).

**3. Desenho: efeitos de tela, filtros e extras (24 linhas).**
- **O que é:** filtros prontos (cor, desfoque, mosaico, paleta, TV antiga, brilho que vaza, máscara, contorno), extras de qualidade e os alicerces para o programador fazer os próprios efeitos.
- **O que perde se for para depois:** os efeitos prontos. A capacidade de fazê-los ele não perde.
- **Decisão:** PÓS-1.0 15, antes 9 (D-10 e D-17).
  - Ficam antes:
    - desenhar numa imagem;
    - a tela de pixel ampliada;
    - o shader próprio e o GL cru;
    - a textura em mosaico;
    - a mistura aditiva;
    - o contexto que não desenha, para teste e servidor sem placa de vídeo.
  - Com a folha na 1.0, ficam também a transparência de um painel inteiro e a palavra `image-rendering` da folha.
  - O raylib também traz o shader e deixa os efeitos como exemplo.

**4. Luz, sombra, profundidade e molduras (22 linhas).**
- **O que é:** luz 2D, sombras novas, o personagem recortado atrás do muro, paralaxe e decoração de painel.
- **O que perde se for para depois:** a luz dinâmica e os painéis decorados prontos. A sombra projetada, o nove-fatias e os cantos de forma já existem.
- **Decisão:** PÓS-1.0 12, antes 10 (D-17).
  - **A ordem por posição** (quem está embaixo desenha por cima), que entrega o seu exemplo do personagem atrás do prédio.
  - **Com a folha na 1.0:**
    - as três GFSS-* (borda com relevo, borda com padrão e contorno), pela sua ordem;
    - a borda e o fundo de elemento e o degradê;
    - a moldura com relevo, o chanfro e a linha tracejada, que as bordas da folha usam;
    - a galeria de exemplo.
  - **Vão para PÓS-1.0:** a luz, as sombras novas, o recorte atrás do muro, a paralaxe e a casca animada.

**5. Texto (18 linhas).**
- **O que é:** ler a fonte, desenhar a letra, medir a frase, quebrar a linha, reticências, fonte de pixel e contorno de letra.
- **O que perderia se fosse para depois:** placar, diálogo e menu.
- **Decisão:** antes 17, PÓS-1.0 1, a sombra de letra.
  - A prova da fronteira durante a animação fica antes, porque a transição ficou antes.
  - A medida da frase anda junto do layout, como a sua decisão 22 de 26/08 previa, e cresce sem quebrar (D-05).
  - A fronteira entre os dois métodos de letra usa a maior das duas escalas (D-06).

**6. Entrada (18 linhas).**
- **O que é:** teclado com acento e tecla morta, texto digitado, tecla pelo símbolo, cursor e trava do ponteiro. E quatro ajudas de jogabilidade: ações, direções opostas, aperto guardado e Caps Lock como Shift.
- **O que perderia se fosse para depois:** no Linux, o jogo não digitaria nome nem acento; sem a trava do ponteiro, não há mira em primeira pessoa.
- **Decisão:** antes 17, PÓS-1.0 1, o aperto guardado (D-08). Ficam antes, por acessibilidade, as ações declaradas por ligações (a base do remapeamento), as direções opostas e o Caps Lock como Shift.

**7. Robustez, contrato e pacote (32 linhas).**
- **O que é:** consertos e provas do que já é público (queda da conexão, placa que reinicia, quadro preso, tecla presa, conta que estoura, erro sem nome), mais o que precisa ficar certo antes de congelar (o texto das recusas e as dependências do modo estático).
- **O que perderia se fosse para depois:** o jogo cai, congela ou recebe erro sem nome, e consertar depois da 1.0 sobe o A.
- **Decisão:** antes 31, PÓS-1.0 1 (D-11).
  - Vai para PÓS-1.0 só a tecla perdida no KWin, que é defeito do KDE e que você decidiu só acompanhar (11/12).
  - O nome do driver de vídeo e a medição do CMake mínimo para embutir ficam antes.

**8. Janela (19 linhas).**
- **O que é:** tamanho, tela cheia, maximizar, escala de tela alta, barra própria no GNOME e não congelar no Windows ao arrastar a janela.
- **O que perderia se fosse para depois:** jogo sem tela cheia, borrado em tela de alta densidade, sem barra no GNOME e parado no Windows enquanto o jogador arrasta.
- **Decisão:** antes, todas as 19 (D-09). A lista de monitores, o ritmo de quadros alinhado à tela, o aviso de região opaca e abrir como o atalho do Windows pede também ficam.

**9. Mapa, colisão e caminho (15 linhas).**
- **O que é:** formato de mapa com leitor e gravador, colisão, rota e visão.
- **O que perderia se fosse para depois:** o programador escreveria tudo isso, e os editores de terceiros não teriam formato estável.
- **Decisão:** antes, todas as 15. O formato é contrato de dado: arquivo salvo não se recompila.

**10. Áudio (4 linhas).**
- **O que é:** mistura, saída de som no Linux e no Windows, e leitura de arquivo de som.
- **O que perderia se fosse para depois:** o jogo fica mudo.
- **Decisão:** antes, as 4. A leitura de som entra com WAV, Ogg Vorbis, FLAC e MP3, o conjunto que SFML e raylib trazem no núcleo (D-14).

**11. Arquivos e dados (13 linhas).**
- **O que é:**
  - PNG avançado: animado, 16 bits, paleta, perfil de cor, leitura aos poucos, textos e velocidade;
  - descompressão pública;
  - envelope selado, a cripto feita em casa para o save.
- **O que perde se for para depois:** o PNG comum continua abrindo. Perde o PNG animado, o mapa de altura de 16 bits, a troca de paleta e o cofre de save pronto.
- **Decisão:** PÓS-1.0 7, antes 6 (D-12 e D-13).
  - Ficam antes o PNG entrelaçado, a marca de experimental, as saídas de 16 bits e com paleta, os dois modos tolerantes e o texto público deles.
  - Vão para PÓS-1.0 o PNG animado, a descompressão pública, a conversão de cor, a leitura aos poucos, os textos do PNG, a velocidade e o envelope selado.

**12. Documentação, exemplos e arrumação interna (54 linhas).**
- **O que é:** 33 frases públicas erradas ou que faltam, a wiki para iniciantes, e 20 itens de arrumação interna que o jogo não vê.
- **O que perderia se fosse para depois:** uma frase pública errada vira promessa congelada.
- **Decisão:** antes os 33 textos; PÓS-1.0 as 20 arrumações (D-16) e a wiki para iniciantes, como manda a L-63 (D-15).

---

## Decisões

- **Data:** 23/12/2026. A hora não foi lida: este agente não tem o comando `date`.
- **Quem decide:** Capitolino (CPO), pela ordem do líder *"C- level decide"*. As decisões que dependem de corte técnico pedem ao CTO só a execução, nunca a decisão.
- **Lei:** conferi o `GODS_LAWS.md` e o `ESCOPO.md` da cópia `decisoes-2312`.
  - **A única decisão que tocava texto de lei era a D-02**, sobre o trecho da GL-32 "Quem ocupa o slot único: RCSS".
    - Levada ao líder, ele decidiu em 23/12, verbatim: *"Manter antes da 1.0"*.
    - A D-02 foi revertida, a GL-32 não muda, e nenhuma outra decisão exige mudar lei.
  - **Decisões que mudam registros fora da lei**, cobertas pela ordem *"C- level decide"* e anotadas pelo main (GL-34):
    - D-06 e D-14, escolhas que esperavam o líder;
    - D-11, quanto ao piso 4.1 do CMake, que não está no `GODS_LAWS.md` nem no `ESCOPO.md`.
  - **Com a interface na 1.0**, a D-03 e a D-05 deixaram de mudar o *"aceito tudo"* e a decisão 22.
  - **A D-15 cumpre a L-63 global como ela está.**
- **Regra de execução, para o main (GL-32):** cada linha que vai para PÓS-1.0 muda de onda com o motivo escrito nela (mover, nunca pular). Nenhuma entra em onda fechada.

### D-01. A regra do corte

- **Decisão:**
  - **Fica na 1.0:**
    - tudo o que todo jogo 2D usa;
    - tudo o que congela contrato público;
    - as portas para o programador fazer o resto: shader próprio, desenhar numa imagem, GL cru e contexto sem placa de vídeo;
    - a acessibilidade básica.
  - **Fica também a interface** (folha de estilo, layout e clique em elemento), por ordem do líder de 23/12 (*"Manter antes da 1.0"*), com o que a folha precisa para pintar e animar o elemento: borda, fundo, degradê, transparência, transição e quadros-chave.
  - **Vão para a 1.x** as camadas que já têm caminho feito à mão na 1.0, ou que são efeito por cima do elemento: efeitos de tela e filtros, luz e sombras novas, efeitos de animação com nome, PNG avançado, cripto e arrumação interna. Na 1.0, a folha recusa com erro claro a propriedade de cada efeito adiado (GL-28).
- **Motivo, pelo critério do mais completo e da melhor cobertura:**
  - A linha entre o que fica e o que vai é estrutura e pintura básica do elemento contra efeito por cima dele.
  - O RmlUi, que é a referência da folha (GL-43), também tem sombra de caixa, filtros e máscara [F30]. Esses vão para a 1.x como acréscimo, e a 1.0 os recusa com erro, nunca os aceita sem pintar.
  - Não é o caminho mais fácil: 18 linhas voltaram para antes pelo critério do mais completo (D-07 a D-12), e mais 14 com a interface (D-07 e D-17).
- **Fonte:**
  - os três frameworks de código saem assim, com núcleo e portas, e os extras ficam separados [F1, F2, F3];
  - o Godot, que é motor, traz as camadas prontas [F4];
  - a dor de interface relatada pela comunidade [F8].
- **Porta de mão única:** não, por si só.
- **Custo de desfazer:** antes da 1.0, qualquer linha volta só mudando a onda. Depois, entrar numa 1.x sobe só o B (`ESCOPO.md` §3).

### D-02. Interface: revertida pelo líder, fica antes (34 linhas)

- **Decisão do líder, 23/12, por `AskUserQuestion`, verbatim:** *"Manter antes da 1.0"*.
  - A folha de estilo, o layout e o clique em elemento ficam antes: as 31 linhas do grupo 1 e as três GFSS-* do grupo 4 (GFSS-BORDER-RELIEF, GFSS-BORDER-PATTERN e GFSS-OUTLINE).
  - A GL-32 não muda, e a decisão 12 do `ESCOPO.md` vale como estava.
- **O que a proposta revertida dizia:**
  - mandava as 34 para uma 1.x, por serem a maior superfície pública ainda sem uso;
  - a pergunta ao líder levou o argumento contra: sem elas, quem usar a 1.0 faz menus e telas por conta própria, ou com outro extra.
- **Fonte:** a resposta do líder.
- **Porta de mão única:** a GFSS-API, a LAYOUT-API e a LAYOUT-MEASURE-CONTRACT congelam na 1.0. As revisões de API dedicadas dessas linhas são o portão.
- **Custo de desfazer:** é do líder.
- **Consequências revistas nesta seção:**
  - D-03, D-04, D-05, D-06 e D-07;
  - na D-17, as linhas cujo motivo de ir depois era "anda com a interface";
  - o ABI-DIFF passa a comparar também a folha e o layout (revisão 8, C5).

### D-03. `gfui/node_view.hpp` fica como está (revista)

- **Decisão:** o cabeçalho fica sem a marca de experimental, como você ratificou (*"aceito tudo"*). Foi a opção 2 do CTO, *"Manter congelado"*.
- **Motivo:**
  - a razão da marca era que a 1.0 congelaria um contrato que nenhum consumidor consegue usar. Com a interface na 1.0, a GFSS-API e a LAYOUT-API saem antes da marca, e o consumidor passa a usá-lo;
  - o custo que o CTO apontou nessa opção, um fato a mais descoberto pelo layout subir o A, deixa de valer: o layout é construído antes da 1.0, com `SOVERSION` 0, e qualquer fato que faltar entra antes do congelamento.
- **Fonte:** "Respostas do CTO", pergunta 3, e a D-02.
- **Porta de mão única:** sim. O contrato do `node_view` congela na 1.0, junto com a GFSS-API.
- **Custo de desfazer:** antes da 1.0, mudar o contrato é permitido (`SOVERSION` 0). Depois, sobe o A.
- **Execução:** nenhuma linha nova.

### D-04. Os tetos da folha ficam antes, e o do leitor de símbolos vem primeiro (revista)

- **Decisão:**
  - A GFSS-FOLHA-CUSTO-E-TETOS fica inteira antes, com a folha, e não precisa mais ser dividida.
  - O plano dela começa pelo `gltfx_gfss_tokenize`, que já é público: teto declarado de tamanho de texto e de número de símbolos, com erro claro, e custo provado linear.
- **Motivo:**
  - hoje a chamada pública reserva memória do tamanho do texto, sem teto, e um texto hostil vira uma alocação do tamanho dele (fato do CTO);
  - a sua decisão de hoje sobre a folha pede tetos com erro claro;
  - é a mesma família do teto de 256 MiB por imagem.
- **Fonte:** "Respostas do CTO", pergunta 3, e a decisão do líder de 23/12 registrada na linha GFSS-FOLHA-CUSTO-E-TETOS.
- **Porta de mão única:** o cabeçalho é experimental hoje. Com a GFSS-API na 1.0, a forma congela junto dela, e o valor padrão do teto vira promessa documentada.
- **Custo de desfazer:** baixo.
- **Execução:** nenhuma linha nova. A ordem das fatias, com o tokenizador primeiro, vai no plano do CTO para a linha. Ela entra na exceção do piso de teste, por ser segurança.

### D-05. A medida de texto e o adaptador do layout ficam antes (revista)

- **Decisão:**
  - A FONT-MEASURE fica antes e mantém o pré-requisito que tinha, a LAYOUT-MEASURE-CONTRACT, porque a interface também ficou antes. O corte de pré-requisito que a primeira versão desta decisão pedia não é mais preciso.
  - A forma pública da medida nasce pelo que o texto precisa: avanço, subida, descida e altura de linha.
  - Ela entra na família que cresce: respostas lidas por pergunta, a regra que o líder fixou hoje para o relatório do quadro e para a configuração da janela.
  - O adaptador que liga a LAYOUT-MEASURE-CONTRACT à medida entra na 1.0, junto com a interface. Dado novo depois da marca vem por função nova, que sobe só o B, e nunca por campo novo num tipo já congelado.
- **Motivo:** o texto e o layout da 1.0 ficam completos, sem amarrar o que vier depois a um tipo fixo.
- **Fonte:**
  - o SDL3_ttf mede a frase sem layout nenhum [F20];
  - "Respostas do CTO", pergunta 1;
  - as linhas DRAW2D-TIPOS-CRESCEM e WINDOW-DESC-CRESCE, decisões do líder de 23/12.
- **Porta de mão única:** sim, a forma pública da medida congela na 1.0.
- **Custo de desfazer:** depois da 1.0, mudar a forma sobe o A. A família que cresce reduz esse risco.
- **Decisão do líder:** a decisão 22, de 26/08, que completava a medida junto do layout, vale como estava.

### D-06. A fronteira entre os dois métodos de letra usa a maior escala

- **Decisão:**
  - A razão efetiva da FONT-HYBRID-THRESHOLD usa a maior das duas escalas da parte linear da matriz final do lote, ou seja, o maior esticamento, com nome fixo.
  - Ela é definida sobre a matriz final e nunca sobre os campos do `gltfx_transform` (condição do CTO).
- **Motivo:**
  - com a menor escala ou com a média, uma letra esticada num eixo sairia como desenho ampliado, borrado nesse eixo;
  - com a maior, o campo de distância entra assim que qualquer eixo cresce;
  - o Skia decide o texto por campo de distância pela maior escala da matriz vezes o tamanho da letra.
- **Fonte:** F25 (Skia) e "Respostas do CTO", pergunta 2.
- **Porta de mão única:** sim, o sentido da fronteira congela.
- **Custo de desfazer:** antes da 1.0, é uma linha do plano. Depois, trocar a redução sobe o A.
- **Era escolha do líder:** o CTO escreveu *"É decisão sua, porque congela"*. Foi decidida pela ordem *"C- level decide"*.
- **Com a interface na 1.0:**
  - a R2D-TRANSFORM também fica antes, e a FONT-HYBRID-THRESHOLD mantém o pré-requisito dela; o corte que a primeira versão pedia não é mais preciso;
  - a transformação da folha alimenta a mesma matriz final, como manda a condição do CTO.

### D-07. O motor de animação fica antes; os efeitos com nome vão para PÓS-1.0 (revista)

- **Decisão:**
  - **Ficam antes nove linhas, o motor inteiro e um exemplo:**
    - ANIM-TRANSITION, transição com duração e curva;
    - ANIM-KEYFRAMES, os quadros-chave da folha;
    - ANIM-TIMELINE, a linha do tempo com quadros próprios;
    - ANIM-FRAME-SWAP, a troca de quadro do sprite;
    - ANIM-END-EVENT, o aviso de fim;
    - ANIM-VELOCITY, a velocidade de toda animação;
    - ANIM-SEED, a semente de sorteio;
    - ANIM-PATH, o movimento em curva;
    - EX-BUTTON-PRESS, o exemplo do botão apertado.
  - **Vão para PÓS-1.0 os nove efeitos com nome:** ANIM-CROUCH, ANIM-GLOW, ANIM-PRESETS, ANIM-MOVE-PRESETS, ANIM-JUMP, ANIM-WORLD-TREMOR, ANIM-AFTERIMAGE, ANIM-WAVE e ANIM-TOUCH-SPREAD.
- **Motivo:**
  - animar sprite e interpolar valor é o que a comunidade mais escreve por conta própria quando o framework não traz. A wiki do LÖVE lista o anim8, para sprite, e o flux e o tween.lua, para transição [F26]. INFERÊNCIA: o núcleo do LÖVE não tem módulo de animação, e por isso a comunidade os escreveu;
  - com a folha na 1.0 por ordem do líder, o lado da folha (quadros-chave, velocidade, semente) tem onde morar. O RmlUi, que é a referência da folha (GL-43), anima propriedades por `@keyframes` [F30];
  - a semente entra no contrato da animação, e a transição congela na 1.0. Deixá-la para depois obrigaria a mudar um contrato já congelado, o que sobe o A;
  - a troca de quadro foi ordem do líder de 09/09, e a velocidade de toda animação foi desenhada por ele em 27/08;
  - o botão apertado é o primeiro exemplo que uma interface na 1.0 pede, e foi pedido do líder de 12/10;
  - os efeitos com nome são composições do motor: com o motor na 1.0, o programador monta o pulo, o tremor ou o brilho dele.
- **Fonte:** F26, F18 e F30.
- **Porta de mão única:** sim. Congelam a assinatura da transição (decisão 25), a da troca de quadro, a do aviso de fim, a da semente (decisão 29) e as propriedades da folha que essas linhas trazem.
- **Custo de desfazer:** antes da 1.0, mover de volta. Depois, tirar sobe o A.
- **Execução:** nenhum corte de pré-requisito. Com a ANIM-KEYFRAMES e a ANIM-TIMELINE antes, a ANIM-FRAME-SWAP e a ANIM-END-EVENT ficam com os pré-requisitos que tinham, e os dois cortes que a primeira versão desta decisão pedia ao CTO não são mais precisos.
- **Consequência:** a TEST-FONT-CROSSING, a prova da fronteira das letras durante uma transição, fica antes, porque os dois pré-requisitos dela ficam antes.

### D-08. Ações de entrada e acessibilidade ficam antes

- **Decisão:** INPUT-ACTIONS, INPUT-OPPOSITE-DIRECTIONS e INPUT-CAPS-AS-SHIFT ficam antes. A INPUT-BUFFERED-PRESS vai para PÓS-1.0.
- **Motivo:**
  - poder remapear os controles é item básico das diretrizes de acessibilidade em jogos [F27];
  - a diretriz do Xbox pede remapear a ação do jogo, e não só a tecla [F28];
  - a linha declara a ação por ligações (teclas, eixos e botões de controle). INFERÊNCIA: trocar a ligação é remapear, e por isso as ações são a base do remapeamento;
  - o vetor de movimento precisa dizer o que acontece com esquerda e direita apertadas juntas, porque a entrega é determinística (GL-35);
  - o Caps Lock como Shift é acessibilidade motora;
  - o aperto guardado é ajuda de jogabilidade que o jogo escreve sobre as ações.
- **Fonte:** F27, F28 e F10.
- **Porta de mão única:** a INPUT-ACTIONS é porta de mão única, pela própria linha.
- **Custo de desfazer:** depois da 1.0, tirar sobe o A.

### D-09. A janela fica completa

- **Decisão:** MONITOR-LIST, PRESENT-TIMING, WL-OPAQUE-REGION e WIN-SHOW-STARTUPINFO-OPT-IN ficam antes.
- **Motivo:**
  - escolher o monitor da tela cheia é opção comum de jogo, e o SDL3 lista os monitores [F19];
  - o SDL marca a janela inteira como opaca no Wayland quando ela não é transparente [F21];
  - os protocolos de ritmo de quadro (FIFO e commit-timing) entraram nos compositores [F22], e você pôs o ritmo *"Na onda de janela"* em 04/12;
  - a documentação da Microsoft manda a primeira chamada que mostra a janela usar o pedido do atalho [F29].
- **Porta de mão única:** a MONITOR-LIST, que é parte nova da API pública, e a WL-OPAQUE-REGION, pela própria linha.
- **Custo de desfazer:** antes da 1.0, mover de volta. Depois, tirar sobe o A.

### D-10. O contexto sem placa de vídeo fica antes

- **Decisão:** a R2D-NULL-CONTEXT fica antes.
- **Motivo:**
  - teste automático e servidor de jogo sem tela são uso comum;
  - o SDL tem os modos dummy e offscreen para máquina sem tela, e o raylib ganhou um modo sem janela [F24];
  - a sua decisão de 26/11 foi *"Depois, com revisão de API"*. INFERÊNCIA: o "depois" é depois da W8, porque a linha foi posta na W9-B, e isso continua sendo antes da 1.0.
- **Porta de mão única:** sim, é API pública nova atrás de opção explícita.
- **Custo de desfazer:** antes da 1.0, mover. Depois, tirar sobe o A.

### D-11. Robustez: o que a primeira passada deixava para depois

- **GL-DRIVER-NAME fica antes.**
  - Motivo: dizer ao jogo qual placa e qual driver ele recebeu ajuda todo relato de defeito.
  - Fonte: o SDL3 informa o nome do backend gráfico em uso [F23]; a linha vai além, com o fabricante, a placa e a versão.
  - Porta de mão única: sim, é consulta pública nova.
  - Custo de desfazer: antes da 1.0, mover; depois, tirar sobe o A.
- **CMAKE-PISO-EMBUTIR-MEDIR fica antes.**
  - Motivo: a 1.0 declara o mínimo de CMake que embutir realmente exige; quanto mais baixo, mais gente consegue embutir. Se a medida mostrar um mínimo abaixo do 4.1, a 1.0 declara o medido, e isso muda a ratificação do líder do piso 4.1. Baixar o mínimo depois não quebra ninguém, mas a 1.0 sairia excluindo quem não precisava ficar de fora.
  - Fonte: a própria linha (revisão 1, M8) e o piso 4.1 que o líder ratificou.
  - Porta de mão única: o mínimo declarado na 1.0 é promessa. Baixar depois é compatível; subir depois quebra quem embute.
  - Custo de desfazer: baixo. É uma medição.
- **KWIN-DRAG-KEY-REPORT vai para PÓS-1.0.**
  - Motivo: o conserto é do KDE, a linha só fecha quando o relato fechar, e a decisão do líder de 11/12 é só acompanhar. O aviso na documentação fica.
  - Fonte: a própria linha (relato 523649 do KDE) e a decisão do líder D-WP1-0478.
  - Porta de mão única: não.
  - Custo de desfazer: nenhum. Se o KDE fechar o relato antes da marca, a linha fecha onde estiver.

### D-12. PNG

- **Decisão:**
  - Ficam antes, com a IMG-PNG-ADAM7 e a PNG-EXPERIMENTAL-MARCA: IMG-PNG-OUTPUTS, IMG-PNG-LENIENT-END, IMG-PNG-LENIENT-INDEX e IMG-PNG-DOCS-2.
  - Vão para PÓS-1.0: IMG-APNG, IMG-INFLATE-PUBLIC, IMG-PNG-COLOR-CONVERT, IMG-PNG-PROGRESSIVE, IMG-PNG-TEXT e IMG-PNG-PERF.
- **Motivo das que ficam:**
  - não têm caminho feito à mão, porque o leitor é do framework;
  - o mapa de altura de 16 bits e a troca de paleta precisam da saída nova;
  - arquivo levemente quebrado só abre com o modo tolerante, que o líder decidiu em 04/12;
  - a W-PNG-2 já está depois da W9, por decisão de hoje.
- **Motivo das que vão:**
  - o APNG é formato raro em jogo e anda com a terceira fonte de quadros;
  - a descompressão pública espera que a reescrita do decodificador, decidida hoje, se prove por dentro;
  - o perfil de cor e os textos já têm os dados públicos (`image/png_color.hpp` e `image/png_text.hpp`) para o programador usar;
  - o ganho de velocidade não muda API e sai numa versão de conserto.
- **Fonte:** F16, mais as decisões do líder de 04/12 e de 23/12 registradas nas linhas.
- **Porta de mão única:** a IMG-PNG-OUTPUTS congela valores novos da enumeração.
- **Custo de desfazer:** as de PÓS-1.0 entram depois como acréscimo.

### D-13. O envelope selado vai para PÓS-1.0

- **Motivo:**
  - é cripto feita em casa, sem plano, e a linha vale uma onda inteira (revisão 8, F1);
  - até a documentação do Godot trata a cifra de save como algo que não impede o jogador de editar, porque a chave mora no jogo [F15];
  - o mais completo é fazer com plano, primitivas padrão e vetores de teste oficiais, sem pressa de marca;
  - você confirmou em 11/10 que a cripto é do framework (*"cripto é seu"*), e adiar não a tira do escopo.
- **Porta de mão única:** sim, quando vier.
- **Custo de desfazer:** entrar depois é acréscimo.

### D-14. A leitura de som entra com WAV, Ogg Vorbis, FLAC e MP3

- **Decisão:** a AUD-DECODE entra na 1.0 com WAV, Ogg Vorbis, FLAC e MP3. Opus, QOA e os módulos (XM e MOD) ficam para depois, como formatos novos, cada um em linha nova.
- **Motivo:**
  - os quatro formatos são o conjunto que os dois frameworks de código trazem no núcleo: o SFML lê WAV, Ogg Vorbis, FLAC e MP3 [F13], e o raylib lê os mesmos quatro, mais QOA, XM e MOD [F2]. Cobrir o que os dois cobrem é a melhor cobertura;
  - os que ficam para depois não estão no núcleo dos dois: o Opus não está em nenhum, e QOA, XM e MOD só no raylib;
  - trilha em WAV ocupa perto de dez vezes mais disco (INFERÊNCIA pela taxa de bits);
  - o SDL3 leva os formatos num extra separado [F1], que a dependência zero (GL-07) não deixa somar.
- **Porta de mão única:** sim, a linha congela a API de som.
- **Custo:** decodificadores de Vorbis, FLAC e MP3 feitos em casa (GL-07). A norma e a arte prévia se leem só para aprender (GL-29).
- **Custo de desfazer:** depois da 1.0, tirar um formato sobe o A; acrescentar sobe o B.
- **Era desenho pendente do líder** desde 11/12 (*"Item para desenhar depois"*). Foi decidido pela ordem *"C- level decide"*.

### D-15. A wiki para iniciantes vai para PÓS-1.0

- **Motivo:** a lei global L-63 manda pôr este item na última onda, depois da marca publicada, com a marca como pré-requisito. A decisão cumpre a lei como ela está.
- **Execução:** a WIKI-DOCS-INICIANTE ganha a RELEASE-1.0, a marca publicada, como pré-requisito, como pede a L-63. A DOC-REVIEW-1.0 e a DOC-IDIOMA-EN deixam de ter a wiki como pré-requisito. O main ajusta a tabela.
- **Fonte:** a lei global L-63.
- **Porta de mão única:** não.
- **Custo de desfazer:** nenhum.

### D-16. Arrumação interna e cosméticos vão para PÓS-1.0 (20 linhas)

- **Motivo:** o jogo não vê nenhuma delas, e nenhuma muda promessa da 1.0. A cadência de manutenção de hoje, uma onda a cada três de produto, pode puxá-las antes sem segurar a marca.
- **Fonte:** as próprias linhas, que são sobras de revisão de código e de divisão de arquivo (GL-17), e a cadência de manutenção que o líder aprovou hoje na GL-32 (registro repassado).
- **Porta de mão única:** não. É tudo interno.
- **Custo de desfazer:** nenhum. Puxar uma delas para antes é só mudar a onda.
- **Nota:** a GL17-COLOUR-SPLIT aparece na tabela nova como pendente de desenho. O desenho do corte é do CTO, na onda que a puxar.

### D-17. Efeitos prontos, luz e sombras novas vão para PÓS-1.0 (27 linhas; revista)

- **Decisão, revista com a interface na 1.0:**
  - **Voltaram para antes oito linhas,** cujo motivo de ir depois era "anda com a interface", ou que as linhas da folha mantidas pelo líder exigem como pré-requisito:
    - R2D-BORDER, a borda e o fundo de elemento;
    - R2D-GRADIENT, o degradê da folha;
    - R2D-GROUP-OPACITY, a transparência de um painel inteiro, que é o efeito de transição mais comum de interface;
    - R2D-IMAGE-RENDERING, a palavra `image-rendering` da folha, como queria a sua decisão 19;
    - R2D-RELIEF-FRAME, R2D-BEVEL e R2D-STROKE-DASH, pré-requisitos da GFSS-BORDER-RELIEF e da GFSS-BORDER-PATTERN;
    - EX-RELIEF-GALLERY, o exemplo dessas molduras.
  - **Vão para PÓS-1.0 vinte e sete linhas:**
    - 15 do grupo 3: os filtros, o desfoque, o desfoque do fundo, os efeitos de tela, a máscara, o contorno de sprite, o modo bicúbico, o otimizador de lote e a tolerância por chamada;
    - 12 do grupo 4: a luz, as sombras novas (inclusive a sombra de caixa), o recorte atrás do muro, a paralaxe, a sombra pelo atlas e a casca animada.
- **Motivo:**
  - a linha é estrutura e pintura básica do elemento (fica) contra efeito por cima dele (vai), como diz a D-01;
  - na 1.0, o programador já faz os efeitos com shader próprio, desenho numa imagem, nove-fatias e ordem por posição;
  - o raylib traz o shader e deixa os efeitos como exemplo [F2];
  - o Godot, que é motor, traz a luz pronta [F4];
  - o RmlUi tem sombra de caixa, filtros e máscara [F30]. Na 1.0 a folha recusa essas propriedades com erro claro (GL-28), e aceitá-las depois é acréscimo.
- **Fonte:** F2, F4, F9, F17 e F30. As próprias linhas também registram que nenhum dos projetos lidos tem primitiva pronta de sombra longa, nem de relevo iluminado em moldura.
- **Porta de mão única:** as oito que voltaram congelam na 1.0. As 27 congelam quando vierem, e todas entram como acréscimo.
- **Custo de desfazer:** antes da 1.0, qualquer uma volta só mudando a onda. Depois, entra numa 1.x subindo só o B.

### D-18. O resto continua antes

- **Decisão:** continuam antes, como a primeira passada recomendava ou como o líder ordenou:
  - a interface (D-02, ordem do líder);
  - o texto;
  - teclado e mouse;
  - robustez e contrato;
  - janela;
  - mapa;
  - áudio;
  - os textos públicos;
  - as 80 linhas do bloco "Ficam antes por natureza".
- **Motivo:** é o que todo jogo 2D usa, ou o que congela contrato público e só pode ser consertado antes da marca: depois dela, mudar sobe o A.
- **Fonte:** as fontes dos grupos 5 a 10 e 12 (F1 a F20).
- **Porta de mão única:** a de cada linha, revisada na revisão de API dedicada de cada módulo (API-REVIEW-DRAW2D, API-REVIEW-ENTRADA e API-REVIEW-JANELA-APP).
- **Custo de desfazer:** antes da 1.0, qualquer uma pode ir para PÓS-1.0 só mudando a onda. Depois, tirar sobe o A.

### Fontes novas desta seção

- **[F21] O SDL marca a janela como opaca no Wayland:**
  - [SDL_waylandwindow.c](https://skia.googlesource.com/third_party/sdl/+/0ff8dde46e2653ba6b4cda171a1ef4bfb112f2f2/src/video/wayland/SDL_waylandwindow.c)
  - [o commit da transparência](https://git.axiodl.com/encounter/SDL/commit/146ea9b0e1f70e4e42002e88801f929b1eaee568)
- **[F22] Os protocolos de ritmo de quadro no Wayland:**
  - [Wayland Protocols 1.38](https://www.phoronix.com/news/Wayland-Protocols-1.38)
  - [commit-timing-v1](https://wayland.app/protocols/commit-timing-v1)
- **[F23] O nome do driver gráfico no SDL3:**
  - [SDL_GetGPUDeviceDriver](https://wiki.libsdl.org/SDL3/SDL_GetGPUDeviceDriver)
- **[F24] Rodar sem tela:**
  - [o driver offscreen do SDL](https://skia.googlesource.com/third_party/sdl/+/master/src/video/offscreen/SDL_offscreenvideo.c)
  - [fórum do SDL](https://discourse.libsdl.org/t/possible-to-run-sdl2-headless/25665)
  - [raylib, Wikipedia](https://en.wikipedia.org/wiki/Raylib)
- **[F25] O Skia escolhe o campo de distância pela maior escala:**
  - [SDFTControl.cpp](https://skia.googlesource.com/skia/+/c9c86fef729d/src/text/gpu/SDFTControl.cpp)
- **[F26] Animação feita pela comunidade do LÖVE:**
  - [anim8](https://love2d.org/wiki/anim8)
- **[F27] Remapear controles, nível básico:**
  - [Game Accessibility Guidelines](https://gameaccessibilityguidelines.com/allow-controls-to-be-remapped-reconfigured)
- **[F28] Remapear a ação do jogo:**
  - [Xbox Accessibility Guideline 107](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/107)
- **[F30] O RmlUi, referência da folha:**
  - [README do RmlUi](https://github.com/mikke89/RmlUi): filtros, transformações, sombra de caixa e máscara
  - [decoradores e degradês](https://mikke89.github.io/RmlUiDoc/pages/rcss/decorators.html)
  - [filtros](https://mikke89.github.io/RmlUiDoc/pages/rcss/filters.html)
  - [degradê cônico, com exemplo de `@keyframes`](https://mikke89.github.io/RmlUiDoc/pages/rcss/decorators/conic_gradient.html)
- **[F29] A primeira chamada que mostra a janela:**
  - [ShowWindow](https://learn.microsoft.com/da-dk/windows/win32/api/winuser/nf-winuser-showwindow)

## Lista final: o que vai para PÓS-1.0 (67 linhas)

**Ordem do líder de 23/12, verbatim:** *"Manter antes da 1.0"*. A interface (as 31 do grupo 1 e as três GFSS-* do grupo 4) saiu desta lista. Também saíram as 14 linhas que dependiam dela (D-07 e D-17). Nada aqui é condicional, e o main pode mover todas.

- **Animação, os efeitos com nome (9):**
  - ANIM-CROUCH
  - ANIM-GLOW
  - ANIM-PRESETS
  - ANIM-MOVE-PRESETS
  - ANIM-JUMP
  - ANIM-WORLD-TREMOR
  - ANIM-AFTERIMAGE
  - ANIM-WAVE
  - ANIM-TOUCH-SPREAD
- **Efeitos de tela e filtros (15):**
  - R2D-FILTER-COLOR
  - R2D-FILTER-BLUR
  - R2D-BACKDROP-BLUR
  - R2D-FILTER-PIXELATE
  - R2D-FILTER-PALETTE
  - R2D-POST-CRT
  - R2D-FILTER-DITHER
  - R2D-POST-BLOOM
  - R2D-PIXEL-ROTATE
  - R2D-FILTER-CONVOLVE
  - R2D-MASK
  - R2D-SPRITE-OUTLINE
  - R2D-TEXTURE-FILTER-CUBIC
  - R2D-BATCH-OPTIMIZER
  - PER-CALL-TOLERANCE
- **Luz e sombras novas (12):**
  - R2D-LIGHTMAP
  - R2D-FILTER-LIGHTING
  - R2D-NORMAL-LIGHT
  - R2D-LIGHT-OCCLUDER
  - R2D-RELIEF-LIT
  - R2D-LONG-SHADOW
  - R2D-DROPSHADOW
  - R2D-BOXSHADOW
  - R2D-SHADOW-ATLAS
  - R2D-OCCLUDE-PARTIAL
  - R2D-PARALLAX
  - R2D-OUTLINE-EFFECTS
- **Texto (1):** R2D-TEXT-SHADOW
- **Entrada (1):** INPUT-BUFFERED-PRESS
- **Robustez (1):** KWIN-DRAG-KEY-REPORT
- **Arquivos e dados (7):**
  - IMG-APNG
  - IMG-INFLATE-PUBLIC
  - IMG-PNG-COLOR-CONVERT
  - IMG-PNG-PROGRESSIVE
  - IMG-PNG-TEXT
  - IMG-PNG-PERF
  - CRYPTO-SEALED-ENVELOPE
- **Documentação e arrumação interna (21):**
  - WIKI-DOCS-INICIANTE
  - MOLDURA-D1
  - MOLDURA-D2
  - MOLDURA-P1
  - MOLDURA-P2
  - T2B-GUARD-DEAD
  - H3B1-REV-COSMETICOS
  - SRGB-CURVE-GLSL-TWIN
  - SORT-DRAW-KEYS-SEM-CONSUMIDOR
  - DRAW2D-RANGE-LOOP
  - ELLIPSE-PIXELS-SPLIT
  - FILTER-COSMETICS
  - TEX-CARRIED-ZERO
  - S5C-COMMENT-OUTLINE
  - T5-READS-COUNT-GUARD
  - ATLAS-TEXEL-BYTES-TWICE
  - ATLAS-FIX1-COSMETICS
  - CORE-POD-BUFFER
  - GL17-COLOUR-SPLIT
  - PNG-SCRATCH-CHECAGEM-DUPLA
  - SHADE-OPAQUE-WHITE-CITE

**Já estavam em PÓS-1.0:** RESOLVER-EVENT-TEXT, TEXTURED-VERTEX-PIN e CMAKE45-UPSTREAM (esta é ferramenta e fica fora do universo).

**Linhas novas:** nenhuma antes da 1.0.
- Com a interface na 1.0, a marca experimental do `node_view` (D-03), a divisão da GFSS-FOLHA-CUSTO-E-TETOS (D-04) e os cortes de pré-requisito da animação (D-07) deixaram de ser precisos.
- Depois da 1.0, entram as linhas dos formatos de som novos (D-14).

**Ajustes de pré-requisito na mesma passada:**
- a WIKI-DOCS-INICIANTE ganha a RELEASE-1.0 como pré-requisito, e a DOC-REVIEW-1.0 e a DOC-IDIOMA-EN deixam de depender da wiki (D-15);
- o ABI-DIFF passa a ter também a GFSS-API, a LAYOUT-API, a MAP-API e a RNG-API-REVIEW como pré-requisito (revisão 8, C5), porque a folha e o layout congelam na 1.0.

A FONT-MEASURE e a FONT-HYBRID-THRESHOLD mantêm os pré-requisitos que tinham (D-05 e D-06).

---

## De onde saiu esta lista

- **Fonte.** Usei o `TODO.md` da cópia de trabalho `.trabalho/w9/gp-evdev-ev2-2212`, que já trouxe o `origin/main` (`e958f7ee`). Ele tem 1022 linhas de tabela, o mesmo número que a revisão 8 contou. O `TODO.md` da pasta principal do projeto está numa versão antiga (HEAD solto em `98db83a9`), com 942 linhas, e por isso não o usei.
- **Revisão 8.** O arquivo `8-fila.md` não existe. Usei o `8-fila-plano.md`, do scrum-master.
- **Leitura.** Não li o texto inteiro das 1022 linhas (o arquivo tem 1,4 MB). De todas as linhas li ID, onda, grupo, pré-requisito e status. Li também o começo da descrição das linhas em que eu tinha dúvida e a lista de cabeçalhos públicos em `include/glintfx/`.
- **Segunda passada.** Refiz a conferência sobre o `TODO.md` da cópia `.trabalho/w9/decisoes-2312`, com 1098 linhas de tabela.
  - Conferi a onda e o status de cada ID já classificado.
  - Classifiquei as 51 linhas novas da lista do CTO (`novos-universo.txt`, sem a WIN-VM-LAB-AUTOTESTE-PREci-RAMO, que é da INFRA-CI), lendo o começo da descrição de cada uma.

## O universo: 348 linhas (300 na primeira passada)

- **Segunda passada.** Das 300 da primeira, 3 fecharam na tabela nova e saíram: DOC-NINEPATCH-TWIN, API-PNG-WIKI-FUZZER e API-PNG-COLOUR. Entraram 51 novas. Os itens abaixo, até "Cada linha", descrevem a primeira passada.

- **O que entra.** Linha aberta: pendente, parcial, em andamento, decisão tomada, pendente de desenho, bloqueada ou em verificação. Numa onda de produto até a W18: a lista do item 7 da revisão 8, mais as sobras abertas da W-PNG-1-PNG, a W-JANELA-1 e quatro linhas de produto sem onda de produto (FILE-UTF8, EXE-PATH, R2D-SHADOW-ATLAS, GL17-COLOUR-SPLIT). E de grupo fora de Fundação, Infra, Testes, Processo e CI.
- **Por que 300, e não os 316 da revisão 8.** A revisão 8 contou todas as ondas e declarou uma margem de cerca de 25 linhas que a busca dela não casou. As ondas de manutenção (WM) e a INFRA-CI têm **41** linhas abertas com grupo de produto:
  - WM15: 9
  - WM6: 9
  - WM17: 7
  - WM16: 6
  - WM4: 4
  - INFRA-CI: 2
  - WM13: 2
  - WM3: 1
  - WM11: 1

  Elas ficam fora: são prova e manutenção do que já existe, e andam pela cadência com teto que você escolheu hoje (registro da sessão repassado pelo orquestrador; não conferi em arquivo).
- **Cada linha das 348 aparece uma vez só:** num dos 12 grupos ou no bloco "Ficam antes por natureza (D-18)".

## Como decidi antes ou depois

Nunca decidi pelo tamanho nem pelo esforço (GL-44).

1. **Acréscimo ou quebra.** Depois da 1.0, um recurso novo que não quebra nada sobe só o B da versão. Quebrar o que a 1.0 congelou sobe o A (`ESCOPO.md` §3). O formato de arquivo segue a mesma regra e é o contrato mais grave, porque arquivo salvo não se recompila.
   - Recurso que pode entrar inteiro numa 1.x é candidato a depois.
   - Conserto de um contrato que a 1.0 congela fica antes.
2. **Mercado e comunidade.** O que SDL3, SFML, raylib e Godot põem no núcleo ou deixam como extra, e onde quem usa reclama. As fontes estão no fim.
3. **Dependência.** Nada marcado depois pode ser pré-requisito de algo marcado antes. Onde isso aconteceria, está escrito.
4. **Par de sistemas.** Linux e Windows andam juntos (GL-04).
5. **Folha de estilo.** Adiar um efeito quer dizer que, na 1.0, a folha recusa a propriedade dele com erro, e nunca a aceita sem pintar (regra da GL-28). O `ESCOPO.md` registra que passar a recusar uma folha antes aceita atingiria o consumidor depois da 1.0. INFERÊNCIA: o caminho inverso, aceitar depois o que a 1.0 recusa, não atinge ninguém.
6. **Decisão sua.**
   - Mover para depois uma linha que você pôs numa onda é mudar uma decisão sua (GL-32, emenda de 09/09). Cada caso está marcado como "muda decisão sua de DD/MM".
   - Adiar não tira nada do escopo: a linha vai para a onda PÓS-1.0 com o motivo escrito nela.

## Resumo

Esta tabela já traz a decisão, que substitui a recomendação da primeira passada.

| # | Grupo | Linhas | Decisão |
|---|---|---|---|
| 1 | Interface: folha de estilo e layout | 31 | antes, todas, por ordem do líder: *"Manter antes da 1.0"* (D-02; D-03 e D-04 revistas) |
| 2 | Animação: transições, quadros-chave e efeitos com nome | 18 | antes 9, PÓS-1.0 9 (D-07) |
| 3 | Desenho: efeitos de tela, filtros e extras | 24 | antes 9, PÓS-1.0 15 (D-10, D-17) |
| 4 | Luz, sombra, profundidade e molduras | 22 | antes 10, PÓS-1.0 12 (D-02, D-17) |
| 5 | Texto | 18 | antes 17, PÓS-1.0 1 (D-05, D-06, D-07) |
| 6 | Entrada: teclado com acento, texto digitado, cursor, mira e ajudas de jogabilidade | 18 | antes 17, PÓS-1.0 1 (D-08) |
| 7 | Robustez, contrato e pacote | 32 | antes 31, PÓS-1.0 1 (D-11) |
| 8 | Janela | 19 | antes, todas (D-09) |
| 9 | Mapa, colisão e caminho | 15 | antes |
| 10 | Áudio | 4 | antes, com WAV e Ogg Vorbis (D-14) |
| 11 | Arquivos e dados: PNG avançado, descompressão pública e envelope selado | 13 | antes 6, PÓS-1.0 7 (D-12, D-13) |
| 12 | Documentação, exemplos e arrumação interna | 54 | antes 33, PÓS-1.0 21 (D-15, D-16) |
| bloco | Ficam antes por natureza (D-18) | 80 | 78 ficam antes, 2 já estão em PÓS-1.0 |

**Decidido, sobre as 348:**
- 67 linhas vão para PÓS-1.0, cerca de 19%.
- 279 ficam antes: 201 nos grupos e 78 no bloco.
- 2 já estavam em PÓS-1.0.

**O que a 1.0 fica sendo, pelo efeito no jogo:**
- **Janela completa:** tela cheia, escala, barra própria no GNOME e sem congelar no Windows.
- **Entrada completa:** teclado com acento, texto digitado, mouse com trava e controle.
- **Desenho 2D:**
  - textura, atlas e nove-fatias;
  - formas e cantos;
  - mistura aditiva e ordem por posição;
  - tela de pixel, alvo de desenho e shader próprio.
- **E também:** texto completo, som, PNG, mapa com colisão e rota, sorteio e ponto de entrada do programa.

A 1.x traz as camadas de autoria: interface, animação, efeitos prontos, luz e decoração. Os três frameworks de código (SDL3, SFML, raylib) também saem sem essas camadas no núcleo. O Godot, que é motor, traz. As fontes estão nos grupos.

---

## Os 12 grupos

As seções abaixo são a análise da primeira passada, com as linhas novas da segunda já encaixadas. Onde a coluna "Recomendação" de uma tabela diverge da seção "Decisões" (no topo), vale a Decisão.

### 1. Interface: folha de estilo e layout (31 linhas). Recomendação: depois. Decisão do líder: antes

**Decisão do líder, 23/12, verbatim:** *"Manter antes da 1.0"*. O grupo inteiro fica antes. O texto abaixo é a análise que foi levada a ele.

**O que é.** Menu, HUD, tela de opções e diálogo montados de duas formas:
- uma folha de estilo diz cor, borda, fonte e o estado de cada botão;
- um motor de layout calcula onde cada caixa fica: caixa, fileira flexível, quebra e posição.

O grupo inclui ainda o clique que acerta o elemento certo e a propriedade `transform` (girar e escalar um elemento pela folha).

**O que o jogo perde se ficar para depois.** Na 1.0, o programador desenha e posiciona cada caixa do menu à mão, com as chamadas de desenho e de texto, como hoje se faz no SDL3, no SFML e no raylib. A fachada pública da folha (GFSS-API) ainda não existe. Mas seis cabeçalhos da folha e da interface já são públicos (ver "Cabeçalhos já públicos", logo abaixo).

**Mercado.**
- O SDL3 lista RmlUi e Dear ImGui como extras separados, fora do núcleo [F1].
- O SFML aponta imgui-sfml, SFGUI e TGUI [F8].
- O raylib tirou o raygui do repositório principal na versão 4.2 [F3].

**Comunidade.** A dor é real:
- Um autor que escolheu interface para um jogo em SFML escreveu que os extras feitos para o SFML "não são tão desenvolvidos" quanto os outros. Escreveu também que o paradigma do Dear ImGui serve mais à interface de desenvolvimento que à do jogo [F8].
- O layout tipo flexbox do Clay teve 460 pontos no Hacker News (dez/2024) [F8].

A dor pede que a interface venha. Não pede que venha na 1.0.

**Recomendação: depois, estilo e layout juntos, numa versão 1.x própria, nunca um sem o outro.** A razão de serem juntos é sua, de 26/08: *"motor de estilo sozinho entrega pouco"*.

O motivo de produto não é o tamanho:
- esta é a maior superfície pública que a 1.0 congelaria sem que nenhum consumidor a tenha usado;
- a GFSS-API congela "a superfície pública inteira" da folha;
- a LAYOUT-API congela "a fachada do gfui";
- a LAYOUT-MEASURE-CONTRACT congela um contrato que o consumidor implementa, em que acrescentar exigência depois quebra o A.

Numa 1.x, tudo isso entra como acréscimo (sobe o B).

**Condição antes de marcar: duas perguntas ao CTO, de sim ou não.** Duas linhas de texto que ficam antes dependem deste grupo.
1. A FONT-MEASURE (medir a frase) pode existir sem a LAYOUT-MEASURE-CONTRACT? Hoje depende dela. INFERÊNCIA: medir a largura e a altura de uma frase não precisa do layout; o vínculo existe para a medida responder à pergunta do layout.
2. A FONT-HYBRID-THRESHOLD (fronteira entre letra desenhada e campo de distância) pode usar a transformação do lote, que já é pública (`begin_batch(transform)`, `core/transform.hpp`), em vez da R2D-TRANSFORM, que é a propriedade `transform` da folha? Hoje depende dela.

Se as duas respostas forem sim, o grupo vai inteiro para depois. Se alguma for não, a escolha volta a você:
- **Primeira opção:** a interface inteira fica antes.
- **Segunda opção:** só o mínimo fica antes, sem o layout:
  - se a primeira resposta for não: LAYOUT-MEASURE-CONTRACT e a cadeia dela, GFSS-CASCADE, GFSS-INHERIT, GFSS-RESOLVE e GFSS-API;
  - se a segunda resposta for não: a R2D-TRANSFORM.

  Esse arranjo é o que você chamou de insuficiente em 26/08.

**Resposta do CTO (detalhe em "Respostas do CTO", no fim):** sim às duas, cada uma com uma condição de desenho. O grupo pode ir inteiro para depois. Se você aceitar as condições, a FONT-MEASURE e a FONT-HYBRID-THRESHOLD ficam antes e perdem o pré-requisito do grupo 1.

**Cabeçalhos já públicos, a decidir junto.** *(Corrigido pelo CTO: cinco dos seis já são experimentais; a escolha que sobra é só a do `gfui/node_view.hpp`. Ver "Respostas do CTO", pergunta 3.)* Seis cabeçalhos da folha e da interface já estão instalados:
- `gfss/keyword.hpp`
- `gfss/property.hpp`
- `gfss/token.hpp`
- `gfss/tokenizer.hpp`
- `gfss/value.hpp`
- `gfui/node_view.hpp`

Com a interface depois, a 1.0 precisa dizer o que eles são. Há três saídas:
- ficam congelados como estão;
- são marcados como experimentais (o plano do PNG já prevê essa marca: PNG-EXPERIMENTAL-MARCA, no grupo 11);
- saem da instalação até a 1.x.

O que depende dessa escolha:
- Se `gfss/value.hpp` sair congelado, a GFSS-VALUE-LAYOUT-ASSERT, que é a trava do formato dele, vem antes.
- Os tetos de tamanho da folha que você decidiu hoje (registro repassado) acompanham o tokenizador: se ele sair público na 1.0, os tetos vêm antes.

**Muda decisão sua:**
- decisão 12 (26/08): pôs o layout logo depois da W10, no mesmo lugar da trilha;
- *"rcss primeiro"* (22/08): escolheu esta trilha para a vaga paralela;
- decisão 21 (26/08): `transform` e o clique que o acompanha.

| ID | Onda | WSJF | O que é | Recomendação |
|---|---|---|---|---|
| GFSS-CASCADE | W10 | 7.00 | cascata: qual regra vence | depois |
| GFSS-INHERIT | W10 | 14.00 | herança de propriedade do pai | depois |
| GFSS-RESOLVE | W10 | 6.00 | valor final de cada propriedade | depois |
| GFSS-API | W10 | 13.00 | fachada pública da folha | depois |
| GFSS-DISABLED-STATE | W10 | 11.00 | botão desabilitado | depois |
| GFSS-ESCAPE-EOF-DIAG | W10 | 5.00 | aviso de escape cortado no fim da folha | depois |
| GFSS-OBJECT-FIT | W10 | 4.00 | como a imagem cabe na caixa | depois |
| GFSS-VALUE-LAYOUT-ASSERT | W10 | 3.00 | trava do formato de `gfss/value.hpp` | depois (CTO: o cabeçalho já é experimental) |
| GFSS-ZINDEX | W9-C | 5.00 | ordem de empilhar, na folha | depois |
| GFSS-CLIP | W9-C | 5.00 | recorte de elemento, na folha | depois |
| GFSS-DECL-ESCAPE-DECODE | W9-B | sem nota | ler escape dentro da declaração | depois |
| GFSS-VISIBILITY | W13 | 7.00 | esconder elemento | depois |
| R2D-TRANSFORM | W10 | 4.67 | girar e escalar elemento pela folha | depois (CTO: sim à pergunta 2) |
| LAYOUT-MEASURE-CONTRACT | W11 | 26.00 | o layout pergunta o tamanho do texto | depois (CTO: sim à pergunta 1) |
| LAYOUT-BOX-MODEL | W11 | 7.00 | margem, borda e espaço interno | depois |
| LAYOUT-TREE | W12 | 5.33 | árvore de caixas | depois |
| LAYOUT-SIZE-RESOLVE | W13 | 6.33 | tamanho final de cada caixa | depois |
| LAYOUT-PSEUDO-BOXES | W13 | 3.00 | caixas antes e depois do conteúdo | depois |
| LAYOUT-MIN-MAX | W14 | 8.00 | tamanho mínimo e máximo | depois |
| LAYOUT-FLEX-MAIN | W14 | 6.00 | fileira flexível, eixo principal | depois |
| LAYOUT-BLOCK-FLOW | W14 | 5.33 | caixas uma embaixo da outra | depois |
| LAYOUT-OVERFLOW-DIAG | W15 | 10.00 | aviso de conteúdo que transborda | depois |
| LAYOUT-ASPECT-RATIO | W15 | 6.00 | proporção fixa | depois |
| LAYOUT-FLEX-CROSS | W15 | 3.33 | fileira flexível, eixo cruzado | depois |
| LAYOUT-POSITION | W15 | 3.33 | posição relativa e absoluta | depois |
| LAYOUT-FLEX-WRAP | W15 | 3.00 | fileira que quebra | depois |
| LAYOUT-API | W16 | 11.33 | fachada pública do layout | depois |
| INPUT-HIT-TRANSFORM | W11 | 13.00 | clique que acompanha elemento girado | depois |
| INPUT-HIT-ORDER | W12 | 7.00 | o clique acerta o elemento de cima | depois |
| GFSS-FOLHA-CUSTO-E-TETOS | W10 | sem nota | custo e tetos da folha inteira (nova) | depois, menos o teto do tokenizador público, que fica antes (D-04) |
| GFUI-MATCH-LINEAR | W10 | sem nota | casamento de seletor com custo limitado (nova; interno) | depois |

### 2. Animação: transições, quadros-chave e efeitos com nome (18 linhas). Recomendação: depois

**O que é.** O grupo tem duas partes.
- **O sistema que anima ao longo do tempo:**
  - transição com duração e curva;
  - quadros-chave e linha do tempo;
  - troca de quadro do sprite;
  - aviso de fim;
  - velocidade de toda animação;
  - semente de sorteio;
  - movimento em curva.
- **Os efeitos com nome:**
  - respirar, piscar e brilho;
  - pulo, e agachar antes do pulo;
  - tremor do mundo e imagem residual;
  - onda e toque que se espalha;
  - botão apertado.

**O que o jogo perde se ficar para depois.** Na 1.0, o programador anima à mão, a cada passo do laço: muda a posição, a cor ou o quadro do atlas. Para isso ele usa as curvas de suavização, que já são públicas (`core/easing.hpp`, ANIM-EASING concluída), e a interpolação que está terminando (ANIM-INTERPOLATE, no bloco).

Boa parte deste grupo se escreve na folha: `gltfx-Velocity`, `gltfx-crouch` e os quadros-chave. Sem a folha pública na 1.0, essas propriedades não teriam onde morar.

**Mercado.**
- O SDL3 e o SFML não trazem animação no núcleo.
- O raylib traz só funções de suavização, entre os exemplos (`reasings`) [F18].
- INFERÊNCIA, não conferida nesta busca: o Godot, que é motor, traz animação completa.

**Comunidade.** Não procurei nesta rodada se a comunidade reclama da falta de animação embutida nos frameworks de código.

**Recomendação: depois, junto com a interface (grupo 1).** Nada do que fica antes depende destas 18 linhas; conferi na coluna de pré-requisito.

**Cuidados.**
- **ANIM-FRAME-SWAP é o caso no limite.** Andar em ciclo é a animação que mais jogo usa, e veio de ordem sua de 09/09. Na 1.0, o programador troca o recorte do atlas a cada quadro, à mão. Se quiser uma única animação na 1.0, é esta, e ela leva junto a ANIM-KEYFRAMES, que é pré-requisito dela.
- **As decisões 23 e 24 continuam valendo.** A 23 põe tudo depois da demo e a 24 dá escopo completo (26/08). Adiar não corta escopo, só muda a versão.
- **Nasceram de você:**
  - ANIM-VELOCITY, desenhada por você em 27/08;
  - ANIM-CROUCH, ANIM-JUMP, ANIM-MOVE-PRESETS, ANIM-WORLD-TREMOR, ANIM-AFTERIMAGE e ANIM-TOUCH-SPREAD, nomeadas por você em 27/08;
  - ANIM-PATH, decidida por você em 27/08, depois de uma busca na web;
  - EX-BUTTON-PRESS, pedido seu de 12/10.
- **Vão junto por dependência:**
  - TEST-FONT-CROSSING (grupo 5);
  - R2D-POST-CRT (grupo 3), que usa a ANIM-SEED;
  - IMG-APNG (grupo 11), terceira fonte de quadros da troca de quadro.

| ID | Onda | WSJF | O que é | Recomendação |
|---|---|---|---|---|
| ANIM-TRANSITION | W10 | 7.00 | transição com duração e curva | depois |
| ANIM-KEYFRAMES | W10 | 3.33 | quadros-chave da folha | depois |
| ANIM-TIMELINE | W11 | 2.00 | linha do tempo com quadros próprios | depois |
| ANIM-FRAME-SWAP | W11 | 2.38 | troca de desenho a cada quadro (andar em ciclo) | depois, caso no limite |
| ANIM-END-EVENT | W12 | 4.33 | aviso de que a animação terminou | depois |
| ANIM-VELOCITY | W11 | 14.00 | velocidade de toda animação | depois |
| ANIM-SEED | W11 | 13.00 | semente de sorteio da animação | depois |
| ANIM-PATH | W12 | 11.00 | andar por uma curva | depois |
| ANIM-CROUCH | W11 | 10.00 | antecipação: agachar antes do pulo | depois |
| ANIM-GLOW | W12 | 4.00 | brilho intenso | depois |
| ANIM-PRESETS | W13 | 6.00 | doze efeitos prontos (respirar, piscar e outros) | depois |
| ANIM-MOVE-PRESETS | W14 | 9.00 | cinco efeitos de movimento | depois |
| ANIM-JUMP | W14 | 8.00 | salto: partida e chegada | depois |
| ANIM-WORLD-TREMOR | W14 | 7.00 | tremor do mundo | depois |
| ANIM-AFTERIMAGE | W14 | 7.00 | imagem residual | depois |
| ANIM-WAVE | W14 | 3.00 | onda entre vários elementos | depois |
| ANIM-TOUCH-SPREAD | W15 | 6.00 | onda que parte do toque | depois |
| EX-BUTTON-PRESS | W11 | 7.00 | exemplo de botão apertado | depois |

### 3. Desenho: efeitos de tela, filtros e extras (24 linhas). Recomendação: depois 18, antes 6

**O que é.**
- **Dois recursos de desenho do dia a dia:**
  - textura repetida em mosaico;
  - mistura aditiva, em que a cor soma com o que está atrás (fogo, laser, partícula).
- **A propriedade `image-rendering` da folha:** pixel nítido ou imagem suavizada, escolhido pela folha.
- **Filtros prontos sobre a imagem:**
  - os sete filtros de cor de uma conta por pixel;
  - desfoque, e desfoque do que está atrás;
  - mosaico, paleta reduzida e pontilhado;
  - tela de TV antiga e brilho que vaza;
  - girar sem borrar o pixel e realce de borda;
  - máscara por imagem e contorno pela silhueta;
  - transparência de um grupo inteiro.
- **Um quarto modo de ampliar textura:** bicúbico.
- **Três extras sem efeito visível novo:**
  - juntar chamadas de desenho, para ganhar velocidade;
  - qualidade de curva por chamada;
  - um contexto que não desenha, para testar sem placa de vídeo.

**O que o jogo perde.** Perde os efeitos prontos, mas não a capacidade de fazê-los. O pixel nítido também não se perde: ele já existe no descritor de textura (R2D-TEXTURE-FILTER-PIXELART, concluída). Os dois recursos do dia a dia ficam antes, e também os quatro alicerces:
- desenhar numa imagem (R2D-RENDER-TARGET);
- a tela de baixa resolução ampliada por número inteiro (R2D-PIXEL-CANVAS);
- o shader do próprio programador (R2D-SHADER);
- o GL cru ao lado do framework (EX-RAW-GL-INTEROP).

**Mercado.**
- **raylib:** traz shader no núcleo, inclusive de pós-processamento [F2]. Os efeitos dele, que as próprias linhas citam como arte prévia (pixelizer, bloom, sobel, mask, outline), são exemplos, não chamadas prontas.
- **SDL3:**
  - só passou a aceitar shader próprio no desenhador 2D na versão 3.4 [F9];
  - lista um extra separado para desenho 2D com shader próprio [F1];
  - traz no núcleo a tela lógica com escala inteira e a textura em mosaico [F17].
- **Mistura aditiva:** INFERÊNCIA, não conferida nesta busca: está no núcleo do SDL3, do SFML e do raylib.

Ou seja: o mercado entrega a porta (shader e alvo de desenho) e deixa o efeito como exemplo.

**Comunidade.** As linhas citam dois pedidos abertos no SDL, que não reconferi:
- girar pixel art (#12222);
- paleta (#14144).

**Recomendação: depois os 18, antes os 4 alicerces e os 2 recursos do dia a dia.** Com os efeitos prontos adiados, o shader próprio é a única saída do programador. Adiar os dois deixaria a 1.0 sem nenhum efeito possível.

**Cuidados.**
- **R2D-IMAGE-RENDERING, depois.** A sua decisão 19 pedia pixel art não borrada cedo, com a textura, e isso já está entregue: a R2D-TEXTURE-FILTER-PIXELART, concluída, pôs o pixel nítido no descritor de textura, e a própria linha diz que esse é o `image-rendering: pixelated` do padrão. INFERÊNCIA pela leitura das duas linhas: o que resta na R2D-IMAGE-RENDERING é a propriedade da folha, que anda com o grupo 1. **Confirmado pelo CTO:** a própria linha diz que ela "passa a ligar a PALAVRA DE FOLHA `image-rendering` a ele, sem criar o modo" (ajuste D-W8-11).
- **R2D-BLEND-ADDITIVE, antes.** É a sua decisão 27: mistura aditiva como capacidade geral. INFERÊNCIA: se a linha trouxer também uma propriedade da folha (a GL-28 põe gramática e pintura juntas), essa metade anda com o grupo 1.
- A R2D-SHADER foi posta de propósito na última leva técnica antes da 1.0, por ser o contrato mais arriscado com consumidor desconhecido (desvio 4 do preâmbulo). Mantê-la antes respeita isso.
- PER-CALL-TOLERANCE: em 22/10 você decidiu reabrir só *"com contagem de queixas antes"*. É depois da 1.0 que existe queixa para contar.
- R2D-NULL-CONTEXT: em 26/11 você decidiu *"Depois, com revisão de API"*. Ela serve ao teste automático de quem usa o framework.
- A R2D-PIXEL-CANVAS nasceu da sua pergunta *"Existe janela de efeito pixelado?"* (12/10).
- R2D-RENDER-TARGET, R2D-PIXEL-CANVAS, R2D-TEXTURE-FILTER-CUBIC, R2D-SPRITE-OUTLINE e R2D-MASK vieram do catálogo de 12/10, pedido por você.

| ID | Onda | WSJF | O que é | Recomendação |
|---|---|---|---|---|
| R2D-TEXTURE-TILED | W9-B | 2.33 | textura repetida em mosaico | **antes** |
| R2D-BLEND-ADDITIVE | W10 | 4.33 | mistura aditiva | **antes** |
| R2D-RENDER-TARGET | W9-F | 3.63 | desenhar numa imagem | **antes** |
| R2D-PIXEL-CANVAS | W9-F | 10.33 | tela de baixa resolução ampliada | **antes** |
| R2D-SHADER | W16 | 3.00 | shader do próprio programador | **antes** |
| EX-RAW-GL-INTEROP | W9-K | 2.33 | exemplo de GL cru junto do framework | **antes** |
| R2D-FILTER-COLOR | W10 | 3.00 | sete filtros de cor | depois |
| R2D-FILTER-BLUR | W12 | 3.00 | desfoque | depois |
| R2D-BACKDROP-BLUR | W13 | 5.00 | desfoque do que está atrás | depois |
| R2D-FILTER-PIXELATE | W12-B | 8.00 | mosaico de pixel | depois |
| R2D-FILTER-PALETTE | W12-B | 3.67 | paleta reduzida | depois |
| R2D-POST-CRT | W12-B | 3.67 | tela de TV antiga | depois |
| R2D-FILTER-DITHER | W12-B | 2.67 | pontilhado | depois |
| R2D-POST-BLOOM | W12-B | 2.67 | brilho que vaza | depois |
| R2D-PIXEL-ROTATE | W12-B | 1.67 | girar sem borrar o pixel | depois |
| R2D-FILTER-CONVOLVE | W12-C | 1.67 | realce de borda e afins | depois |
| R2D-MASK | W12-B | 2.67 | máscara por imagem | depois |
| R2D-SPRITE-OUTLINE | W12-B | 4.00 | contorno pela silhueta do sprite | depois |
| R2D-GROUP-OPACITY | W10 | 3.33 | painel translúcido como um todo | depois |
| R2D-TEXTURE-FILTER-CUBIC | W9-F | 5.00 | ampliar foto mais nítido (bicúbico) | depois |
| R2D-IMAGE-RENDERING | W9-B | 14.00 | a propriedade `image-rendering` da folha | antes (D-17 revista: a folha ficou na 1.0) |
| R2D-BATCH-OPTIMIZER | W9-B | 1.80 | juntar chamadas para ganhar velocidade | depois |
| PER-CALL-TOLERANCE | W9-B | 2.00 | qualidade de curva por chamada | depois |
| R2D-NULL-CONTEXT | W9-B | sem nota | contexto que não desenha, para teste sem placa | depois |

### 4. Luz, sombra, profundidade e molduras (22 linhas). Recomendação: depois 21, antes 1

**O que é.**
- **Ordem por posição:** quem está mais embaixo na tela é desenhado por cima (R2D-YSORT).
- **Iluminação 2D:** mapa de luz, luz de relevo, luz com mapa de normais, objeto que bloqueia a luz e relevo que reage à luz.
- **Sombras novas:** longa, pela silhueta, de caixa e pelo recibo do atlas.
- **O personagem recortado atrás do muro.**
- **O fundo em paralaxe.**
- **A decoração de painel:**
  - moldura com efeito 3D, linha tracejada e chanfro;
  - galeria de exemplo;
  - borda e fundo de elemento;
  - borda com relevo e com padrão, contorno e degradê, todos na folha;
  - casca animada.

**O que o jogo perde.** Perde a cena com luz dinâmica pronta e os painéis decorados prontos. Já existem na 1.0:
- sombra projetada e tinta de luz em cabeçalhos públicos (`core/projected_shadow.hpp`, `core/light_tint.hpp`, `core/light_2d.hpp`);
- nove-fatias (R2D-NINEPATCH concluída) e cantos de forma (R2D-CORNER-SHAPE, no bloco), que cobrem a moldura comum.

A paralaxe o programador faz deslocando cada fundo numa fração da câmera.

**Mercado.**
- O Godot traz luz 2D, oclusor e mapa de normais [F4].
- Não achei luz 2D no núcleo do SDL3, do SFML ou do raylib (INFERÊNCIA pela lista de recursos do raylib [F2] e pela lista de extras do SDL3 [F1]).
- As próprias linhas registram que nenhum dos projetos lidos tem primitiva pronta de sombra longa (R2D-LONG-SHADOW), e que relevo iluminado só aparece em sprite, no Godot e no Unity (R2D-RELIEF-LIT).
- O SDL3 tem nove-fatias no núcleo [F17], e o GlintFx já tem também.

**Comunidade.** Não procurei nesta rodada dor de luz 2D em SFML e raylib. A R2D-FILTER-LIGHTING cita um pedido no Godot (#6174, relevo de texto).

**Recomendação: depois as 21, antes a R2D-YSORT.**
- As 21 são acréscimo, e nada que fica antes depende delas.
- A R2D-YSORT recalcula a cada quadro quem desenha por cima. A própria linha a chama de o mecanismo mais característico de jogo 2D, a partir de uma pergunta sua.
- O seu exemplo do personagem passando atrás do prédio sai da ordem por posição com sprite opaco: o muro cobre as pernas com os próprios pixels, sem custo novo (preâmbulo do `TODO.md`, achado (b) do lote de profundidade).
- INFERÊNCIA: o exemplo já funciona hoje, à mão, com a chave de ordem do lote (R2D-BATCH, concluída), passando a altura como chave. A R2D-YSORT torna isso automático.
- INFERÊNCIA: a linha fala da camada da GFSS-ZINDEX (grupo 1); no desenho direto, a camada vem de `draw2d/draw_layer.hpp`, que já é público. **Confirmado pelo CTO:** o cabeçalho ordena por (camada, ordem de envio), e o único pré-requisito da R2D-YSORT é a R2D-BATCH, concluída. A menção à GFSS-ZINDEX no texto da linha é a parte que envelheceu.
- A R2D-OCCLUDE-PARTIAL e a INPUT-HIT-ORDER dependem da R2D-YSORT.

**Cuidados.**
- R2D-OCCLUDE-PARTIAL: você decidiu em 27/08 que a oclusão por máscara ENTRA, e adiar não a tira. Ela depende da GFSS-CLIP (grupo 1).
- R2D-PARALLAX: pedido seu de 12/10 (*"a depender da posição da câmera"*). É a nota mais alta do grupo (11.00). A linha cita o nó de paralaxe do Godot.
- R2D-BORDER pinta a borda e o fundo de um elemento da interface, por isso anda com o grupo 1: se a interface ficar antes, ela fica antes. O mesmo vale para GFSS-BORDER-RELIEF, GFSS-BORDER-PATTERN, GFSS-OUTLINE e R2D-GRADIENT, que são propriedades da folha.
- A R2D-OUTLINE-EFFECTS usa o modelo de casca que você decidiu em 27/08 (propriedades do anel, animáveis). Adiar não desfaz o modelo.
- Os itens do catálogo de 12/10 foram pedidos por você.

| ID | Onda | WSJF | O que é | Recomendação |
|---|---|---|---|---|
| R2D-YSORT | W9-C | 10.00 | ordem por posição: quem está embaixo desenha por cima | **antes** |
| R2D-LIGHTMAP | W10 | 1.13 | mapa de luz | depois |
| R2D-FILTER-LIGHTING | W12-C | 6.00 | luz de relevo e foco de luz | depois |
| R2D-NORMAL-LIGHT | W12-C | 2.63 | luz com mapa de normais | depois |
| R2D-LIGHT-OCCLUDER | W12-C | 1.13 | objeto que bloqueia a luz | depois |
| R2D-RELIEF-LIT | W12-C | 6.00 | relevo que reage à luz | depois |
| R2D-LONG-SHADOW | W12-C | 4.00 | sombra longa | depois |
| R2D-DROPSHADOW | W13 | 3.33 | sombra pela silhueta | depois |
| R2D-BOXSHADOW | W11 | 3.33 | sombra de caixa | depois |
| R2D-SHADOW-ATLAS | sem onda | 1.50 | sombra pelo recibo do atlas | depois |
| R2D-OCCLUDE-PARTIAL | W10 | 9.00 | personagem recortado atrás do muro | depois |
| R2D-PARALLAX | W12-C | 11.00 | fundo que anda mais devagar que a câmera | depois |
| R2D-RELIEF-FRAME | W9-E | 7.00 | moldura com efeito 3D | depois |
| R2D-STROKE-DASH | W9-E | 6.00 | linha tracejada | depois |
| R2D-BEVEL | W9-E | 4.33 | chanfro e entalhe | depois |
| EX-RELIEF-GALLERY | W9-E | 3.33 | exemplo de molduras | depois |
| R2D-BORDER | W9-C | 9.00 | borda e fundo de elemento da interface | antes (D-17 revista: a interface ficou na 1.0) |
| GFSS-BORDER-RELIEF | W10 | 4.33 | borda com relevo, na folha | depois |
| GFSS-BORDER-PATTERN | W10 | 3.67 | borda com padrão, na folha | depois |
| GFSS-OUTLINE | W10 | 6.00 | contorno, na folha | depois |
| R2D-OUTLINE-EFFECTS | W13 | 2.50 | casca animada | depois |
| R2D-GRADIENT | W10 | 3.33 | degradê, na folha | depois |

### 5. Texto (18 linhas). Recomendação: antes 16, depois 2

**O que é.**
- Ler a fonte.
- Desenhar a letra pelo método híbrido: letra desenhada nos corpos pequenos, campo de distância nos grandes.
- Medir a frase, montar a linha, quebrar a linha e pôr reticências.
- Fonte de pixel, em BMFont e em grade.
- Contorno de letra.
- O cache de letras que cresce.

**O que o jogo perderia se ficasse para depois.** Placar, diálogo, menu e nome do jogador. Texto é núcleo.

**Mercado.**
- O SFML traz texto no núcleo, com contorno de letra [F14].
- O raylib traz TTF, OTF, FNT, BDF e fonte de sprite no núcleo [F2].
- O SDL3 deixa o texto num extra separado (SDL_ttf) [F1]. Com dependência zero (GL-07), quem usa o GlintFx não tem esse extra para somar.

**Comunidade.** A FONT-BITMAP cita queixas de fonte de pixel no Godot (#91010) e no LÖVE (#2318).

**Recomendação: antes, menos duas linhas.**
- R2D-TEXT-SHADOW (sombra de letra): depende da sombra de caixa (grupo 4), e o programador pode desenhar a frase duas vezes, deslocada.
- TEST-FONT-CROSSING: prova a travessia da fronteira durante uma animação e depende da ANIM-TRANSITION (grupo 2).

**Cuidados.**
- A FONT-MEASURE e a FONT-HYBRID-THRESHOLD dependem hoje do grupo 1. O CTO respondeu que as duas andam sem ele, cada uma com uma condição de desenho ("Respostas do CTO", perguntas 1 e 2). Se você aceitar, os pré-requisitos mudam:
  - a FONT-MEASURE perde a LAYOUT-MEASURE-CONTRACT;
  - a FONT-HYBRID-THRESHOLD perde a R2D-TRANSFORM.
- FONT-HYBRID-THRESHOLD: a decisão 36 (26/08) pede o método híbrido desde o começo. É porta de mão única: depois da primeira letra gravada, não se troca.
- ATLAS-GROW e ATLAS-USAGE-QUERY: você decidiu em 26/11 *"Com o cache de letras"*. Adiá-las muda essa decisão.

| ID | Onda | WSJF | O que é | Recomendação |
|---|---|---|---|---|
| FONT-TABLES | W11b | 3.33 | ler as tabelas da fonte | antes |
| FONT-OUTLINE | W11b | 3.33 | ler o desenho da letra | antes |
| FONT-RASTER | W11b | 2.25 | transformar a letra em pixels | antes |
| FONT-FIELD-VARIANT | W11b | 3.67 | campo de distância de três canais | antes |
| FONT-HYBRID-PROBE | W11b | 7.00 | prova da faixa em corpo pequeno | antes |
| R2D-TEXT | W11b | 8.67 | desenhar texto | antes |
| FONT-MEASURE | W12 | 5.00 | medir a frase | antes, sem a LAYOUT-MEASURE-CONTRACT (CTO) |
| FONT-ATLAS | W12 | 4.00 | cache de letras | antes |
| FONT-LINE | W13 | 4.33 | linha de texto | antes |
| FONT-WRAP | W14 | 4.33 | quebra de linha | antes |
| FONT-HYBRID-THRESHOLD | W13 | 15.00 | fronteira entre os dois métodos | antes, sem a R2D-TRANSFORM (CTO, com condição) |
| FONT-BITMAP | W12 | 4.33 | fonte de pixel (BMFont e grade) | antes |
| FONT-ELLIPSIS | W14 | 6.00 | reticências no texto que não cabe | antes |
| R2D-TEXT-OUTLINE | W12 | 3.00 | contorno de letra | antes |
| ATLAS-GROW | W12 | sem nota | o cache de letras cresce | antes |
| ATLAS-USAGE-QUERY | W12 | sem nota | quanto do cache está ocupado | antes |
| R2D-TEXT-SHADOW | W12 | 3.00 | sombra de letra | depois |
| TEST-FONT-CROSSING | W14 | 11.00 | prova da fronteira durante animação | depois |

### 6. Entrada: teclado com acento, texto digitado, cursor, mira e ajudas de jogabilidade (18 linhas). Recomendação: antes 14, depois 4

**O que é.**
- O leitor próprio do mapa de teclado no Linux (GL-06) e o tradutor do Windows.
- A tecla morta e a composição: acento agudo, til, circunflexo, e o "ç" do teclado internacional.
- O texto digitado.
- A tecla pelo símbolo, para atalho, além da tecla pela posição, para mover.
- No mouse: a forma do cursor, o tema do sistema e a trava do ponteiro.

**O que o jogo perderia se ficasse para depois.**
- No Linux, o jogo receberia só a posição da tecla, sem o caractere: não digitaria nome, chat nem acento. No Windows o sistema traduz, e uma diferença assim entre sistemas é proibida (GL-04).
- Sem a trava do ponteiro, a mira em primeira pessoa e a câmera arrastada com o mouse não funcionam.

**Mercado.**
- O SDL3 tem modo relativo do mouse, que esconde e prende o cursor, e cursores do sistema [F12].
- INFERÊNCIA, não conferida nesta busca: SFML e raylib também entregam texto digitado e cursor.

**Comunidade.** Tecla morta quebrada no Wayland é queixa repetida [F11]:
- Blender (#113724);
- kitty, sobre o GLFW sem composição (#171);
- o conserto de composição do GLFW para Wayland;
- KDE (#366606).

**Recomendação: antes as 14 de teclado, texto e mouse; depois as 4 ajudas de jogabilidade (descritas logo abaixo).** Os pares andam juntos: KEYMAP-COMPOSE com WIN-KEYTRANS-COMPOSE, e os KEYMAP-* com WIN-KEYTRANS.

**Cuidados.**
- A decisão do cursor (as duas opções, e quem escolhe é o consumidor) e a da fonte de dados da composição estão fechadas desde 23/08 (GL-36).
- A KEYMAP-COMPOSE tem nota baixa (2.67). Sem ela, o acento por tecla morta não sai.

| ID | Onda | WSJF | O que é | Recomendação |
|---|---|---|---|---|
| KEYMAP-LEX | W11c | 3.33 | ler o arquivo do mapa de teclado | antes |
| KEYMAP-PARSE-CORE | W11c | 3.33 | entender o mapa | antes |
| KEYMAP-RESOLVE | W11c | 3.33 | a tecla vira símbolo | antes |
| KEYMAP-PARSE-COMPAT | W11c | 2.33 | parte de compatibilidade do mapa | antes |
| KEYMAP-UTF8 | W11c | 13.00 | o símbolo vira caractere | antes |
| KEYMAP-MODSTATE | W11c | 3.67 | Shift, Ctrl, AltGr e Caps Lock | antes |
| KEYMAP-COMPOSE | W12 | 2.67 | tecla morta e composição | antes |
| WIN-KEYTRANS | W11c | 13.00 | o par no Windows | antes |
| WIN-KEYTRANS-COMPOSE | W12 | 7.00 | composição no Windows | antes |
| INPUT-TEXT | W11c | 5.00 | texto digitado | antes |
| INPUT-KEY-LOGICAL | W11c | 3.67 | a tecla pelo símbolo, não pela posição | antes |
| POINTER-LOCK | W11c | 2.13 | travar e capturar o ponteiro | antes |
| POINTER-CURSOR-CHOICE | W11c | 4.67 | forma do cursor: do sistema, imagem própria ou escondido | antes |
| POINTER-CURSOR-THEME | W11c | 3.00 | tema e tamanho do cursor do sistema | antes |

#### As quatro ajudas de jogabilidade (recomendo depois)

**O que são.**
- Ações declaradas por ligações: teclas, eixos e botões viram um vetor de movimento, com zona morta e diagonal normalizada.
- O que fazer quando esquerda e direita são apertadas juntas.
- O aperto guardado por alguns quadros.
- O Caps Lock como Shift, para acessibilidade motora.

**O que o jogo perde.** O programador escreve essa camada sobre os eventos crus, como se faz no SDL, no SFML e no raylib.

**Mercado e comunidade.**
- O Godot traz ações; a própria linha cita o `Input.get_vector` dele.
- Não achei nesta busca pedido disso nos rastreadores do SDL e do raylib.
- Quem tem ações logo pede para remapear e salvar o remapeamento: proposta #423 do Godot e fórum do Defold [F10].

**Recomendação: depois.** É acréscimo, e nada que fica antes depende destas quatro.

**Cuidado.** A INPUT-CAPS-AS-SHIFT é acessibilidade. Acessibilidade adiada sai cara quando obriga a refazer a arquitetura. Aqui é uma opção de mapeamento em cima da tecla pelo símbolo, que fica antes, sem refazer nada (INFERÊNCIA).

| ID | Onda | WSJF | O que é | Recomendação |
|---|---|---|---|---|
| INPUT-ACTIONS | W11c | 4.67 | ações com ligações e vetor de movimento | depois |
| INPUT-OPPOSITE-DIRECTIONS | W11c | 3.50 | esquerda e direita apertadas juntas | depois |
| INPUT-BUFFERED-PRESS | W11c | 4.00 | aperto guardado por alguns quadros | depois |
| INPUT-CAPS-AS-SHIFT | W11c | 4.00 | Caps Lock como Shift (acessibilidade) | depois |

### 7. Robustez, contrato e pacote: queda, tela preta, tecla presa, erro sem nome e o que fica certo antes de congelar (32 linhas). Recomendação: antes 29, depois 3

**Segunda passada.**
- A GL-CTX-SHARED-EGLDISPLAY foi para a W9-R e está no bloco "Decididas hoje por você".
- Entraram três linhas novas, no fim da tabela: API-CONTRATO-INVENTARIOS, PKG-STATIC-REQUIRES e CMAKE-PISO-EMBUTIR-MEDIR.
- A decisão final está na D-11.

**O que é.** Consertos e provas do que já existe e é público:
- a conexão com a tela que cai, e o erro que precisa de nome e código próprio;
- a placa de vídeo que reinicia;
- duas janelas que dividem a mesma tela;
- o quadro preso esperando o compositor;
- a ordem dentro de um passo do laço;
- o segundo clique no X;
- a janela visível tratada como escondida;
- cor e transformação inválidas (NaN);
- conta que estoura em lote grande e coordenada extrema;
- falta de memória;
- caminho de arquivo no Windows;
- tecla presa;
- a borda suave errada longe da origem.

**O que o jogo sente se ficar para depois.**
- O jogo cai, fica com tela preta ou congela.
- Uma tecla fica presa.
- O desenho sai errado num mundo grande.
- O erro chega sem nome, e quem usa o framework não sabe o que tratar.

Depois da 1.0, mudar um erro ou um comportamento público sobe o A (`ESCOPO.md` §3). É por isso que o grupo fica antes, menos dois itens que não mudam nada do que já é público.

**Mercado e comunidade.**
- A GL-CONTEXT-LOST cita o evento de dispositivo perdido do SDL3 como arte prévia.
- Não procurei nesta rodada queixas sobre cada um destes defeitos.

**Recomendação: antes as 28, depois as 2.**
- **GL-DRIVER-NAME, depois:** é uma consulta nova, sem nada que hoje dependa dela. INFERÊNCIA: com o GL cru (EX-RAW-GL-INTEROP, grupo 3, antes), o programador consegue ler esses nomes ele mesmo.
- **KWIN-DRAG-KEY-REPORT, depois:**
  - É defeito do KWin, o compositor do KDE, e a sua decisão de 11/12 é *"Só acompanhar o relato"*.
  - A linha só fica pronta quando o KDE fechar o relato. Deixá-la antes faria a 1.0 esperar pelo KDE.
  - O aviso na documentação, que a linha registra, já explica o defeito ao consumidor.

**Cuidados.**
- A CONNLOST-ERROR-CODE-PRE1 leva "antes da 1.0" no próprio nome.
- A PUBLIC-VALUE-LAYOUT-ASSERT trava o formato dos tipos públicos antes de congelá-los.
- A WIN-PRESENT-HIDDEN-EXTERNAL fica antes por outra razão: ela declara no texto público uma diferença entre sistemas, e a GL-04 exige a declaração.
- A PNG-SIZE-T-32BIT fica antes por segurança do leitor de imagem. Uma conta sem guarda em 32 bits atinge quem compilar o framework para um sistema de 32 bits. É a mesma família do teto de 256 MiB por imagem que você escolheu hoje (registro repassado).
- A WL-LE-SOZINHA tem dificuldade alta e espera desenho do CTO. Se quiser cortar mais aqui, é a candidata.
- São perguntas abertas suas:
  - SHADOW-REFUSAL-ORDER
  - LOOP-STEP-ORDER-OBSERVABLE
  - SEAT-CHANGE-NOTION
  - SONDA-OCULTA-PUNE-JANELA-VISIVEL
- A FALLBACK-KEEP-ENDS-NEAR vem da sua decisão de 20/11 (*"Corrigir depois da W8"*).

| ID | Onda | WSJF | O que o jogo sente | Recomendação |
|---|---|---|---|---|
| CONNLOST-ERROR-CODE-PRE1 | W9-H | 16.00 | a conexão com a tela cai e o erro precisa de código próprio | antes |
| CONNFAIL-DISPLAY-OBJECT-UNNAMED | W9-H | 8.00 | erro de protocolo da tela sai sem o nome | antes |
| GL-CONTEXT-LOST | W9-H | 2.88 | a placa reinicia e o jogo fica com tela preta | antes |
| PRESENT-REFUSAL-TOKEN-DIVERGE | W9-H | 6.00 | a recusa de troca de quadro tem nome diferente em cada sistema | antes |
| WL-CONEXAO-CAI-TESTE | W9-H | 2.33 | prova da conexão que cai, contra o compositor real | antes |
| WL-LE-SOZINHA | W9-H | 1.38 | o framework segue lendo o Wayland com o jogo parado | antes |
| WL-SEND-ERROR-NAME-LOST | W9-H | 3.50 | falha de envio perde o nome do objeto recusado | antes |
| LOOP-STEP-ORDER-OBSERVABLE | W9-G | 6.00 | a ordem dentro de um passo do laço (pergunta sua) | antes |
| WIN-CLOSE-REQUEST-SECOND | W9-G | 5.33 | depois de "não sair", o próximo clique no X não fecha | antes |
| WIN-PRESENT-HIDDEN-EXTERNAL | W9-G | 1.67 | diferença entre sistemas a declarar | antes |
| SONDA-OCULTA-PUNE-JANELA-VISIVEL | W9-G | 5.33 | janela visível tratada como escondida cai para cerca de 10 quadros por segundo | antes |
| SRGB-NAN-CONTRACT | W9-K | 12.00 | cor inválida (NaN) com contrato definido | antes |
| BATCH-INDEX-BASE-OVERFLOW | W9-K | 9.00 | conta que estoura em lote grande | antes |
| BATCH-TRANSFORM-NAN | W9-K | 7.00 | transformação inválida recusada com nome | antes |
| CLIPPER-RANGE | W9-K | 6.00 | recorte com coordenada extrema, sem prova | antes |
| SHADOW-REFUSAL-ORDER | W9-K | 5.00 | ordem das recusas da sombra (pergunta sua) | antes |
| PUBLIC-VALUE-LAYOUT-ASSERT | W9-K | sem nota | trava do formato dos tipos públicos | antes |
| FALLBACK-KEEP-ENDS-NEAR | W-PNG-2 | sem nota | comportamento público da elipse | antes |
| PNG-SIZE-T-32BIT | W-PNG-1-PNG | sem nota | conta sem guarda em 32 bits no leitor de PNG | antes |
| WL-SWAP-RELEASE-STARVATION | W9-B | sem nota | compositor que não devolve o quadro trava o jogo | antes |
| WL-ACK-RESIZE-SWRAST | W9-B | sem nota | ordem errada ao redimensionar sem placa de vídeo | antes |
| OOM-SEM-TESTE | W9-C | sem nota | falta de memória sem prova | antes |
| REFUSALS-WITHOUT-LIVE-PROOF | W9-C | sem nota | recusas com nome sem prova ao vivo | antes |
| PATH-ENCODING-WINDOWS-TWIN | W9-C | sem nota | conferência do caminho em UTF-8 no Windows | antes |
| WIN-INPUT-DEVICE-LOST | W11c | 3.33 | tecla presa ao desligar o teclado (Windows) | antes |
| SEAT-CHANGE-NOTION | W11c | 6.00 | o que conta como "mudou" na entrada, igual nos dois sistemas | antes |
| EDGE-FRINGE-FAR-WINDING | W11c | 4.00 | borda suave errada longe da origem (mundo grande) | antes |
| GL-DRIVER-NAME | W9-H | 5.00 | nome do driver e da placa para o consumidor | depois |
| KWIN-DRAG-KEY-REPORT | W11c | 5.00 | tecla perdida ao arrastar a janela no KWin (defeito do KDE) | depois |
| API-CONTRATO-INVENTARIOS | W16 | sem nota | inventário dos textos de recusa e números explícitos nas listas públicas (nova) | antes |
| PKG-STATIC-REQUIRES | W16 | sem nota | o modo estático leva as dependências do jeito certo no pacote (nova) | antes |
| CMAKE-PISO-EMBUTIR-MEDIR | W16 | sem nota | medir o CMake mínimo para embutir (nova) | depois (a D-11 decidiu antes) |

### 8. Janela (19 linhas). Recomendação: antes 15, depois 4

**O que é.**
- **O programa manda na janela:**
  - tamanho e limites;
  - maximizar e minimizar;
  - tela cheia;
  - restaurar o tamanho certo;
  - primeiro quadro depois de redimensionar.
- **Barra de título:** a janela pede a barra ao sistema e desenha a própria onde o sistema não dá (o GNOME).
- **Escala de tela alta:** no Linux e no Windows.
- **O jogo não congela no Windows** enquanto o jogador arrasta a janela.
- **O identificador nativo da janela.**
- **Quatro extras.**

**O que o jogo perderia se ficasse para depois.**
- Jogo sem tela cheia.
- Jogo borrado, ou minúsculo, em tela de alta densidade.
- Sem barra para mover e fechar a janela no GNOME.
- Parado no Windows enquanto o jogador arrasta a janela.

**Mercado e comunidade.**
- **Barra no GNOME:**
  - O Mutter, compositor do GNOME, não dá barra a programa Wayland [F6].
  - O SDL3 e o GLFW resolvem com o libdecor [F6], que a GL-07 nos proíbe.
  - O Blender estudou desenhar a própria barra, e o Factorio relatou janela sem barra [F6].
- **Congelar ao arrastar no Windows** é problema conhecido [F7]:
  - o SDL3 tem uma página só sobre isso;
  - o SDL3 mudou o laço para continuar desenhando;
  - o SFML tem um guia.
- **Monitores:** o SDL3 lista os monitores [F19].

**Recomendação: antes, menos os quatro extras, que vão depois.**
- **MONITOR-LIST:** na 1.0, a tela cheia vai para o monitor onde a janela está. Foi a sua escolha de 11/12, quando a deixou fora da W9-L.
- **PRESENT-TIMING:** ritmo de quadros alinhado à tela, que é um ganho de suavidade. Muda decisão sua de 04/12 (*"Na onda de janela"*).
- **WL-OPAQUE-REGION:** aviso de desempenho ao compositor. É uma pergunta aberta sua.
- **WIN-SHOW-STARTUPINFO-OPT-IN:** opção de abrir a janela como o atalho do Windows pede. É decisão do CTO, ainda por ratificar.

**Cuidados.**
- **WL-OWN-TITLEBAR** tem nota baixa (1.25) e dificuldade alta, e mesmo assim recomendo que fique antes: sem ela, no GNOME a janela fica sem barra. Ela depende de FONT-LINE e FONT-ELLIPSIS, que herdam a condição do grupo 1.
- **WIN-DRAG-FREEZE:** a linha registra que no Linux o jogo não para (inferência dela, pelo protocolo) e que no Windows para. É diferença de comportamento entre sistemas.
- **A W9-L** foi criada por você em 11/12, antes do mapa (D-WP1-0453 a 0455). A WL-DECORATION é decisão sua de 11/12 (*"Pedir ao sistema"*).
- **MULTIMONITOR-BANCADA** (troca de onda, fora desta lista) depende da MONITOR-LIST e vai junto com ela.

| ID | Onda | WSJF | O que é | Recomendação |
|---|---|---|---|---|
| WINCTL-API | W9-L | 21.00 | o programa manda na janela | antes |
| MAXIMIZE-RESTORE-SIZE | W9-L | sem nota | tamanho certo ao maximizar e restaurar | antes |
| WL-DECORATION | W9-L | 5.33 | pedir a barra ao sistema (Linux) | antes |
| WINCTL-SIZE | W9-L | 5.33 | mudar o tamanho | antes |
| PRESENT-EMPTY-FRAME-RESIZE | W9-L | 7.00 | quadro vazio ao redimensionar | antes |
| WINCTL-MAX-MIN | W9-L | 5.00 | maximizar e minimizar | antes |
| FIRST-FRAME-AFTER-RESIZE | W9-L | sem nota | primeiro quadro depois de redimensionar | antes |
| WINCTL-LIMITS | W9-L | 1.75 | tamanho mínimo e máximo | antes |
| WINCTL-FULLSCREEN | W9-L | 3.25 | tela cheia | antes |
| WINCTL-EXAMPLE | W9-L | 7.00 | exemplo de controle da janela | antes |
| WL-SCALE | W9 | 3.33 | escala de tela alta (Linux) | antes |
| WIN-SCALE | W9 | 3.67 | escala de tela alta (Windows) | antes |
| WL-OWN-TITLEBAR | W14 | 1.25 | barra própria onde o sistema não dá (GNOME) | antes |
| WIN-DRAG-FREEZE | W11c | sem nota | não parar ao arrastar a janela (Windows) | antes |
| PLATFORM-NATIVE-HANDLE | W9-G | 4.00 | identificador nativo da janela | antes |
| MONITOR-LIST | W11c | 1.25 | lista de monitores e escolha da tela cheia | depois |
| PRESENT-TIMING | W-JANELA-1 | 1.00 | ritmo de quadros alinhado à tela | depois |
| WL-OPAQUE-REGION | W9-G | 3.00 | avisar o compositor de que a janela é opaca | depois |
| WIN-SHOW-STARTUPINFO-OPT-IN | W9-G | 4.00 | abrir como o atalho do Windows pede | depois |

### 9. Mapa, colisão e caminho (15 linhas). Recomendação: antes

**O que é.**
- **O formato de mapa:** especificação, regras para editores, leitor e gravador.
- **O conteúdo:** grade, objetos e propriedades com nome.
- **A colisão:**
  - contra a grade e contra objetos;
  - varredura de movimento, para não atravessar parede em alta velocidade;
  - resolução do passo.
- **Rota e visão:** rota (A*), linha de visão e campo de visão.

**O que o jogo perderia se ficasse para depois.** O programador teria de escrever tudo isso, e editores de terceiros não teriam um formato estável para mirar.

**Mercado e comunidade.**
- O Godot traz rota em grade no motor [F5].
- O SDL3, o SFML e o raylib não trazem mapa nem colisão de mapa (INFERÊNCIA: não aparece na lista de recursos do raylib [F2]).
- Mesmo no Godot, ligar mapa, colisão e rota dói. No fórum, a rota em grade é descrita como separada de todo o resto, e a camada nova de mapa obrigou a refazer a ligação com a navegação [F5].

**Recomendação: antes.**
- O formato é o terceiro contrato, o de dado, e o mais grave: arquivo salvo não se recompila, e a 1.0 promete ler para sempre o que gravou (`ESCOPO.md` §3).
- Este grupo é também o diferencial frente aos três frameworks de código.
- A recomendação não vem de nenhum consumidor conhecido; o projeto proíbe esse raciocínio.

**Cuidados.**
- A W11a vem logo depois da entrada por decisão sua de 10/12 (D-WP1-0408).
- Se você marcar algo deste grupo para depois, o main avisa o mapeditor (GL-33).
- Se quiser cortar mais aqui, só MAP-FOV e MAP-PATH-ASTAR sairiam sem mexer no formato. Mas a MAP-API tem as duas como pré-requisito, e a fachada teria de nascer sem elas.

| ID | Onda | WSJF | O que é | Recomendação |
|---|---|---|---|---|
| MAP-MODEL | W11a | 10.33 | modelo do mapa em grade | antes |
| MAP-LOS | W11a | 11.00 | linha de visão | antes |
| MAP-OBJECTS | W11a | 8.67 | objetos no mapa | antes |
| MAP-COLLIDE-GRID | W11a | 7.00 | colisão contra a grade | antes |
| MAP-FMT-CONF | W11a | 26.00 | regras do formato para editores | antes |
| MAP-COLLIDE-OBJ | W11a | 15.00 | colisão contra objetos | antes |
| MAP-FMT-SPEC | W11a | 12.00 | especificação do arquivo | antes |
| MAP-PROPS | W11a | 8.67 | propriedades com nome | antes |
| MAP-PATH-ASTAR | W11a | 6.33 | rota (A*) | antes |
| MAP-STEP-RESOLVE | W11a | 5.00 | resolução do passo de movimento | antes |
| MAP-FOV | W11a | 4.33 | campo de visão | antes |
| MAP-FMT-READ | W11a | 9.67 | ler o arquivo | antes |
| MAP-FMT-WRITE | W11a | 8.67 | gravar o arquivo | antes |
| MAP-SWEEP | W11a | 7.00 | varredura, para não atravessar parede | antes |
| MAP-API | W11a | 13.00 | fachada pública do mapa | antes |

### 10. Áudio (4 linhas). Recomendação: antes

**O que é.** Mistura de sons, saída de som no Linux e no Windows, e leitura de arquivo de som.

**O que o jogo perderia se ficasse para depois.** O jogo ficaria mudo.

**Mercado.**
- O SFML tem módulo de áudio com WAV, Ogg Vorbis e FLAC, e MP3 só para leitura [F13].
- O raylib lê WAV, QOA, OGG, MP3, FLAC, XM e MOD no núcleo [F2].
- O SDL3 deixa a leitura de formatos de som num extra separado (SDL_mixer) [F1].

**Recomendação: antes, as quatro.** AUD-BACKEND e WIN-AUDIO andam juntas (GL-04).

**Cuidado.** A AUD-DECODE espera desenho seu desde 11/12 (*"Item para desenhar depois"*). Para essa decisão, sem decidi-la:
- WAV é o mínimo, porque sem ele o jogo não toca nenhum arquivo.
- Um formato comprimido, como o Ogg Vorbis que SFML e raylib trazem, é a escolha que divide. Se ficar para depois, a música da 1.0 vai em WAV, perto de dez vezes maior em disco (INFERÊNCIA pela taxa de bits).

| ID | Onda | WSJF | O que é | Recomendação |
|---|---|---|---|---|
| AUD-MIX | W11d | 8.67 | mistura de sons | antes |
| AUD-BACKEND | W11d | 5.33 | saída de som no Linux | antes |
| WIN-AUDIO | W11d | 4.33 | saída de som no Windows | antes |
| AUD-DECODE | W11d | 3.00 | ler arquivo de som (espera desenho seu) | antes |

### 11. Arquivos e dados: PNG avançado, descompressão pública e envelope selado (13 linhas). Recomendação: depois 11, antes 2

**Segunda passada.** A EXE-PATH foi para a W9-R e está no bloco "Decididas hoje por você". A decisão final do grupo está na D-12 e na D-13.

**O que é.**
- **PNG avançado:**
  - PNG animado (APNG);
  - saídas novas de 16 bits, cinza e índice com paleta, para mapa de altura e troca de paleta;
  - dois modos tolerantes, desligados por padrão: PNG sem a marca de fim e índice fora da paleta;
  - conversão do perfil de cor para sRGB;
  - leitura aos poucos e leitura de arquivo cortado;
  - os textos guardados no PNG;
  - leitura mais rápida.
- **Descompressão pública:** zlib, deflate e gzip.
- **Envelope selado:** criptografia feita em casa, para o consumidor selar save e mapa.
- **Ficam antes:** o PNG entrelaçado e a marca de experimental da leitura com posse.

**O que o jogo perde.** O PNG comum que o artista exporta continua abrindo. Perde:
- animação em PNG;
- mapa de altura de 16 bits;
- troca de paleta;
- o cofre de save pronto.

**Mercado.**
- O stb_image, leitor de imagem de um arquivo só, lê PNG entrelaçado e não lê APNG: o histórico de versões dele fala de PNG entrelaçado e, de animação, só de GIF [F16]. INFERÊNCIA: é o leitor que raylib e SFML embutem.
- O SDL3 deixa o PNG num extra separado (SDL_image) [F1].
- O Godot cifra save, mas a documentação do Redot, derivado dele, avisa que a chave mora dentro do jogo e não impede o jogador de editar o arquivo [F15].

**Recomendação: depois as 11, antes as 2.**
- **IMG-PNG-ADAM7:** a norma manda ler PNG entrelaçado (PNG 3 §13.10), e o leitor comum do mercado lê. Hoje a 1.0 recusaria esse arquivo com um erro claro.
- **PNG-EXPERIMENTAL-MARCA:** diz o que a 1.0 promete sobre a leitura com posse. Mudar essa promessa depois da 1.0 é quebra.

**Cuidados.**
- **A marcação de oito linhas é a decisão que você reservou para si.** As oito linhas de 09/12 são PNG-EXPERIMENTAL-MARCA, API-PNG-WIKI-HOME e as seis IMG-* da W-PNG-1-PNG. Elas dizem "decisão de escopo do líder antes de começar" (*"Na onda do PNG, um por um"*), e esta marcação é essa decisão.
- **IMG-PNG-ADAM7:** há decisão sua de 28/11 (*"Recusar agora, ler na W-PNG-2"*) e a de hoje, que põe a W-PNG-2 depois da W9 (registro repassado). Deixá-la antes mantém as duas.
- **IMG-PNG-LENIENT-END e IMG-PNG-LENIENT-INDEX:** você decidiu em 04/12 que existem, desligadas por padrão. Adiar não desfaz.
- **IMG-APNG** é a terceira fonte de quadros da ANIM-FRAME-SWAP (decisão sua registrada no `ESCOPO.md`) e anda com ela.
- **CRYPTO-SEALED-ENVELOPE:** você confirmou em 11/10 que a cripto é do framework (*"cripto é seu"*), e adiar não a tira do escopo. A linha vale uma onda inteira e ainda não tem plano (revisão 8, F1).
- **IMG-PNG-TEXT e IMG-PNG-COLOR-CONVERT:** já existem os cabeçalhos públicos `image/png_text.hpp` e `image/png_color.hpp`, e estas linhas completam o que eles fazem (INFERÊNCIA pelo nome).
- **IMG-PNG-DOCS-2:** a parte do texto sobre PNG entrelaçado anda com a IMG-PNG-ADAM7.
- **IMG-PNG-PNGSUITE** (teste, fora da lista) depende da IMG-PNG-OUTPUTS.
- **O teto de 256 MiB por imagem** que você escolheu hoje (registro repassado) vale para o leitor que fica.

| ID | Onda | WSJF | O que é | Recomendação |
|---|---|---|---|---|
| IMG-PNG-ADAM7 | W-PNG-2 | sem nota | PNG entrelaçado | **antes** |
| PNG-EXPERIMENTAL-MARCA | W-PNG-1-PNG | sem nota | marca de experimental na leitura com posse | **antes** |
| IMG-PNG-OUTPUTS | W-PNG-2 | sem nota | saídas de 16 bits, cinza e paleta | depois |
| IMG-PNG-LENIENT-END | W-PNG-2 | 2.50 | aceitar PNG sem a marca de fim | depois |
| IMG-PNG-LENIENT-INDEX | W-PNG-2 | 1.67 | aceitar índice fora da paleta | depois |
| IMG-PNG-DOCS-2 | W-PNG-2 | sem nota | texto público da W-PNG-2 | depois, menos a parte do entrelaçado |
| IMG-APNG | W-PNG-1-PNG | sem nota | PNG animado | depois |
| IMG-INFLATE-PUBLIC | W-PNG-1-PNG | sem nota | descompressão pública (zlib, deflate, gzip) | depois |
| IMG-PNG-COLOR-CONVERT | W-PNG-1-PNG | sem nota | converter o perfil de cor para sRGB | depois |
| IMG-PNG-PROGRESSIVE | W-PNG-1-PNG | sem nota | ler aos poucos e ler arquivo cortado | depois |
| IMG-PNG-TEXT | W-PNG-1-PNG | sem nota | ler os textos guardados no PNG | depois |
| IMG-PNG-PERF | W-PNG-1-PNG | sem nota | leitura mais rápida | depois |
| CRYPTO-SEALED-ENVELOPE | W9-J | 2.88 | envelope selado para save e mapa | depois |

### 12. Documentação, exemplos e arrumação interna (54 linhas). Recomendação: antes 33, depois 20, e 1 decisão sua (decidida PÓS-1.0 pela D-15)

**A. Textos públicos e exemplos (33 linhas). Recomendação: antes.** Estas linhas corrigem frase errada, ou que falta, em cabeçalho público, README, wiki e exemplo. Depois da 1.0, uma frase pública errada vira promessa congelada, e a DOC-REVIEW-1.0 teria de achar cada uma de novo.

As 33 linhas:
- **W9:** WL-FRASE-UNICA-EXEC.
- **W9-B:**
  - EXAMPLE-OPEN-SEQUENCE-DOC
  - TEXTURES-SCENE-ARG-NARROW
  - CONCEPTS-README-STATUS
  - DIV-13
  - PREDICAO-6AA04F99-NAO-MEDIDA
- **W9-C:**
  - FRAME-2D-REPORT-DOC-CONFLICT
  - DOC-FRAME-REPORT-NINE-PATCH
  - TEXTURE-DESC-SRGB-PHRASE
  - DRAW-ATLAS-NINE-PATCH-WIKI
  - WIKI-NINE-PATCH-ITEM-STALE
  - WIKI-OLD-LINES
  - HOME-STATUS-CONFLICT
  - README-EVERY-SHAPE-FILL-POLYGON
  - DOC-TEXTURES-FOUR-CALLS-PHRASE
  - DOC-SHAPES-EXAMPLE-SHADOW-TEXTURE
  - INSTALL-SEM-DOCS
  - DRAW2D-MATRIX-STALE-PROMISE
- **W9-K:**
  - DOCS-FEDORA45-N4
  - EXAMPLES-LEGIBILITY-RESIDUALS
  - ATLAS-EXAMPLE-RECEIPT
  - DRAW2D-EMPTY-FRAME-NOTE
  - FILL-QUAD-DOC-PIXEL-RANGE
  - TEXEL-ORIGIN-RECT-DOC
  - TEXTURE-EDGE-SAMPLING-DOC
  - PREMULTIPLIED-OVER-ALPHA-DOC
  - ANGLE-SENSE-DOC
  - DISCARD-TILED-COST
- **W17:**
  - MSVC-ASAN-PADDING-RETURN
  - PUBLIC-HEADER-CITES-DOCS
  - DOC-IDIOMA-EN
  - WIKI-TEXTURE-PAGE
- **W-PNG-1-PNG:** API-PNG-WIKI-HOME.

Cuidados:
- A DOC-IDIOMA-EN é ordem sua de 16/09: avaliar comentários e documentos no fim da tabela.
- A PREDICAO-6AA04F99-NAO-MEDIDA é decisão sua de 09/12: fechar e marcar como predição.
- A PUBLIC-HEADER-CITES-DOCS e a SHADOW-REFUSAL-ORDER (esta no grupo 7) são perguntas abertas suas sobre texto e contrato públicos.
- A INSTALL-SEM-DOCS registra que a instalação não leva a documentação.

**B. WIKI-DOCS-INICIANTE (1 linha). Decisão sua, sem recomendação minha.**
- Fato: a lei global L-63 manda pôr este item na última onda, depois da marca publicada, com a marca como pré-requisito.
- Aqui ele está na W17, antes da 1.0, e depende de GFSS-API e LAYOUT-API (grupo 1).
- A DOC-IDIOMA-EN e a DOC-REVIEW-1.0 dependem dele. Marcá-lo depois obriga a trocar esses dois pré-requisitos.

**C. Arrumação interna e sobras cosméticas (20 linhas). Recomendação: depois.** São arquivo que cresceu demais, cópia de constante ou de curva, comentário errado, guarda que nunca falha e laço repetido. O jogo não vê nenhuma delas, e nenhuma muda o que a 1.0 promete.

As 20 linhas:
- **W9-B:**
  - MOLDURA-D1
  - MOLDURA-D2
  - MOLDURA-P1
  - MOLDURA-P2
  - T2B-GUARD-DEAD
  - H3B1-REV-COSMETICOS
- **W9-K:**
  - SRGB-CURVE-GLSL-TWIN
  - SORT-DRAW-KEYS-SEM-CONSUMIDOR
  - DRAW2D-RANGE-LOOP
  - ELLIPSE-PIXELS-SPLIT
  - FILTER-COSMETICS
  - TEX-CARRIED-ZERO
  - S5C-COMMENT-OUTLINE
  - T5-READS-COUNT-GUARD
  - ATLAS-TEXEL-BYTES-TWICE
  - ATLAS-FIX1-COSMETICS
  - CORE-POD-BUFFER
- **Sem onda:** GL17-COLOUR-SPLIT.
- **W-PNG-1-PNG:** PNG-SCRATCH-CHECAGEM-DUPLA.
- **W9-C, nova da segunda passada:** SHADE-OPAQUE-WHITE-CITE. É uma frase de cabeçalho que não cita o teste que a prova; vem de um cosmético de revisão.

Na tabela nova, a GL17-COLOUR-SPLIT está na W-PNG-2 e pendente de desenho.

---

## Ficam antes por natureza (D-18) (80 linhas)

Estas 80 linhas ficam antes por natureza, pelo motivo de cada bloco, e 2 já estão em PÓS-1.0.

- **W9 em curso: em andamento, em verificação, ou dentro da sua exceção de 11/12 (22 linhas).** Parar no meio custa mais que terminar, e hoje você decidiu zerar a fila de verificação (registro repassado).
  - WL-DISPLAY-BACKEND-SEAT
  - INPUT-EVENTS
  - HEADER-DOC-PATHS
  - APP-API
  - APP-RUN
  - APP-MAIN
  - APP-EXAMPLES
  - GP-EVDEV
  - GP-MAP
  - WIN-GAMEPAD
  - GP-EVDEV-EV3-ABERTURA
  - ANIM-INTERPOLATE
  - FILE-UTF8, que agora está na W9-R e em verificação
  - CI-HEADER-DOC-REFS-CHECK
  - COMMUNITY-FILES
  - DOCS-TREE
  - **Novas da segunda passada, todas na W9:**
    - EASING-KIND-COUNT: a lista pública de curvas ganha números fixos e a contagem vira função;
    - WIN-MSG-ROUTE-MARK: endurecer a rota de mensagens das janelas auxiliares no Windows;
    - APP-FAILURE-ESCAPE: o relato de falha escreve por extenso os bytes que não se imprimem;
    - APP-WIKI-VERDADE: a wiki do módulo de aplicação diz o que o código faz;
    - GP-EVDEV-HOSTIL: conferir o leitor do controle contra os seis critérios de entrada hostil;
    - WIN32-ARGS-VAZIOS: no Windows, o ponto de entrada pronto entrega a lista de argumentos vazia.
  - **Fecharam na tabela nova e saíram do universo:** DOC-NINEPATCH-TWIN, API-PNG-WIKI-FUZZER e API-PNG-COLOUR.
- **Decididas hoje por você (36 linhas).** São três conjuntos:
  - a onda curta de consertos que você aprovou depois da W9 (GL-32, emenda de 23/12, e *"Consertos primeiro"*);
  - a troca de onda que vem antes dela;
  - as linhas em que uma decisão sua de 23/12 fixa o contrato da 1.0.

  **A exceção:** a GFSS-FOLHA-CUSTO-E-TETOS também traz decisão sua de 23/12, mas a própria linha prende os tetos à entrada pública da folha ("entra antes de o motor de estilo ganhar porta pública"). Por isso ela anda com a folha, no grupo 1, e a folha fica antes por ordem sua (D-02). O teto do tokenizador, que já é público, é a primeira fatia dela (D-04).
  - **Onda W9-R, consertos (27):**
    - API-NOMES-R13
    - ASSET-FILE-TETO
    - CONTRIB-DCO
    - DOC-INSTALAR-E-USAR
    - DXCORE-LOAD-SYSTEM32
    - EMBED-BUILD-SHARED
    - EXE-PATH
    - GL-CTX-SHARED-EGLDISPLAY
    - GL26-ABI-LINHA
    - GPU-QUERY-OOM-NOME
    - HANDLE-DEPENDENTES
    - HUFFMAN-PROVENIENCIA
    - IDADE-MENOR-TEXTO
    - INSTALL-LICENSE-COMPONENTES
    - LICENCA-TEXTO-PUBLICO
    - MOUSE-BUTTON-COUNT
    - PARIDADE-MENORES
    - PKG-CXX23-E-PISOS
    - PKG-WINDOWS-MODOS
    - POLYGON-TETOS-DURANTE
    - README-GUS-MAPA
    - REV11-MENORES
    - REV2-MENORES
    - STDLIB-ABI-GUARDA
    - TEXTO-PUBLICO-VERDADE
    - WIKI-FALTANTES-V014
    - WIN-DPI-CIENTE
    - a FILE-UTF8, que também está nesta onda, segue no bloco de cima, por estar em verificação
  - **Troca de onda W9R (2):**
    - LIBRARY-FRAMEWORK-CABECALHOS
    - MSVC-FAMILIA-ESTRITA
  - **Com decisão sua de 23/12, em outras ondas (7):**
    - APP-SETUP-ABI (W9)
    - WINDOW-DESC-CRESCE (W9-L)
    - CORE-TRIG-PROPRIA (W10)
    - DRAW2D-TIPOS-CRESCEM (W10)
    - PNG-LIMITE-PADRAO (W10)
    - NOEXCEPTIONS-CONSUMIDOR (W16)
    - STDLIB-FRONTEIRA-PROPRIA (W16)
- **Sorteio, onda W9-D (5 linhas).** Você adiantou o sorteio hoje (revisão 8, B2).
  - RNG-PCG32
  - RNG-XOSHIRO
  - CORE-DETERMINISTIC-TRIG
  - RNG-DIST
  - RNG-API-REVIEW

  A CORE-DETERMINISTIC-TRIG era pergunta aberta sua, e você a respondeu hoje com a CORE-TRIG-PROPRIA (seno, cosseno e as outras contas feitas pelo próprio framework, com os mesmos bits em todo computador). A linha ficou superada: o main funde a CORE-DETERMINISTIC-TRIG na CORE-TRIG-PROPRIA, ou a cancela citando a nova.
- **Pré-requisito de linha em andamento (4 linhas).** O desvio 17 do preâmbulo as deixa acima das outras porque linhas em andamento ou em verificação dependem delas. Adiar alguma quebraria a ordem dos pré-requisitos.
  - R2D-STROKE-PATH: contorno de caminho, com linha aberta e fechada.
  - R2D-EDGE-SMOOTHING: borda suave nas formas.
  - R2D-PIXEL-SNAP: encaixe na grade de pixel.
  - R2D-CORNER-SHAPE: retângulo com canto redondo, chanfrado ou entalhado.
- **Portões e revisões da 1.0 (8 linhas).**
  - ABI-DIFF
  - DOC-REVIEW-1.0
  - AUDIT-ATOMIC-1.0
  - **Novas da segunda passada:**
    - API-REVIEW-DRAW2D, API-REVIEW-ENTRADA e API-REVIEW-JANELA-APP: revisões de API dedicadas antes do congelamento;
    - W18-ONDA-DE-CONSERTO: o lugar dos consertos que a auditoria final gerar;
    - RELEASE-1.0: a própria publicação.
- **Ferramenta de teste com rótulo de produto (3 linhas).** Andam pela cadência com teto.
  - WL-RELAY-FAULTS
  - WIN32-LINK-DOCKER-TETO
  - COMPOSED-PHOTO-PIDS-MEMORY
- **Já em PÓS-1.0 (2 linhas).**
  - RESOLVER-EVENT-TEXT
  - TEXTURED-VERTEX-PIN

**Fora do universo, para não sumir:**
- As 41 linhas de grupo de produto nas ondas WM e INFRA-CI (contagem no início).
- WIN-LAB-INSTALAR, WIN-LAB-LOST e CI-WIN-VSGEN, do grupo Fundação: hoje você escolheu recriar a prova em Windows real antes da 1.0 (registro repassado).
- CMAKE45-UPSTREAM: ferramenta, bloqueada por gatilho externo. A revisão 8 (A10) já propõe PÓS-1.0 para ela.

## Pré-requisitos que mudam com as decisões

**Com a ordem do líder de 23/12 (*"Manter antes da 1.0"*), valem estas correções aos itens abaixo:**
- **Item 1:** nenhum corte. A FONT-MEASURE e a FONT-HYBRID-THRESHOLD mantêm os pré-requisitos, porque a LAYOUT-MEASURE-CONTRACT e a R2D-TRANSFORM ficam antes.
- **Item 3:** o ABI-DIFF compara também a folha e o layout.
- **Item 4:** o `gfui/node_view.hpp` fica como está (D-03 revista).
- **Item 6:** a W9-C mantém a R2D-BORDER, a GFSS-ZINDEX e a GFSS-CLIP.
- **Cortes da animação:** os dois cortes da D-07 não são mais precisos.

**Segunda passada, com as decisões:**
- **Itens 2 e 4 abaixo:** a wiki foi decidida PÓS-1.0 (D-15). O `gfui/node_view.hpp`, na versão anterior da D-03, ia ser marcado como experimental.
- **Item 5:**
  - a IMG-PNG-DOCS-2 fica inteira antes, junto com as linhas de PNG que ficaram (D-12);
  - a IMG-PNG-PNGSUITE e a MULTIMONITOR-BANCADA deixam de esbarrar em algo de PÓS-1.0, porque a IMG-PNG-OUTPUTS e a MONITOR-LIST ficaram antes.
- **Mais dois cortes, pela D-07:**
  - a parte da 1.0 da ANIM-FRAME-SWAP sai da ANIM-KEYFRAMES;
  - a parte da 1.0 da ANIM-END-EVENT sai da ANIM-TIMELINE.
- **Item 6:**
  - a API-PNG-COLOUR fechou;
  - a SHADE-OPAQUE-WHITE-CITE, nova na W9-C, também sai dela, para PÓS-1.0;
  - fica na W9-C uma só linha em verificação, a CI-HEADER-DOC-REFS-CHECK.

1. **Texto.** A FONT-MEASURE depende da LAYOUT-MEASURE-CONTRACT, e a FONT-HYBRID-THRESHOLD depende da R2D-TRANSFORM (grupo 1, condição). Por herança, FONT-LINE, FONT-WRAP, FONT-ELLIPSIS e WL-OWN-TITLEBAR também dependem dessa condição. **O CTO respondeu sim às duas:** com o grupo 1 depois, sai a LAYOUT-MEASURE-CONTRACT dos pré-requisitos da FONT-MEASURE e sai a R2D-TRANSFORM dos da FONT-HYBRID-THRESHOLD. A cadeia herdada fica livre.
2. **Wiki.** A WIKI-DOCS-INICIANTE depende da GFSS-API e da LAYOUT-API: com o grupo 1 depois, ela não pode ficar antes. A DOC-IDIOMA-EN e a DOC-REVIEW-1.0 dependem dela.
3. **ABI-DIFF.** A revisão 8 (C5) pede somar a GFSS-API, a LAYOUT-API, a MAP-API e a RNG-API-REVIEW aos pré-requisitos dela. Com a interface depois, a base de comparação da 1.0 fica sem folha e sem layout. A primeira 1.x com interface passa pelo ABI-DIFF contra a 1.0.
4. **Cabeçalhos públicos.** Os seis cabeçalhos públicos da folha e da interface precisam da decisão do grupo 1: congelar, marcar como experimentais ou tirar da instalação. **Correção do CTO:** os cinco de `gfss/` já são experimentais, no próprio cabeçalho e no README. Só o `gfui/node_view.hpp` precisa da sua decisão (pergunta 3 das "Respostas do CTO").
5. **Outras dependências.**
   - A IMG-PNG-DOCS-2 se divide.
   - A IMG-PNG-PNGSUITE (teste) depende da IMG-PNG-OUTPUTS.
   - A MULTIMONITOR-BANCADA depende da MONITOR-LIST.
6. **A W9-C perde as linhas de interface.** Se o grupo 1 e as linhas de depois do grupo 4 saírem, deixam a W9-C a R2D-BORDER, a GFSS-ZINDEX e a GFSS-CLIP. Ficam nela, com grupo de produto:
   - a R2D-YSORT;
   - três de robustez (grupo 7): OOM-SEM-TESTE, REFUSALS-WITHOUT-LIVE-PROOF e PATH-ENCODING-WINDOWS-TWIN;
   - doze de texto público (grupo 12-A);
   - duas em verificação: API-PNG-COLOUR e CI-HEADER-DOC-REFS-CHECK;
   - duas de ferramenta de teste: WIN32-LINK-DOCKER-TETO e COMPOSED-PHOTO-PIDS-MEMORY.

   Ficam também as cerca de 65 linhas de portão que a revisão 8 contou (B4).

## Próximo passo sugerido ao main

**Com as decisões de 23/12, o próximo passo é este:**
1. **Mover para a onda PÓS-1.0 as 67 linhas da "Lista final"**, cada uma com o motivo e o número da decisão escritos nela. Nenhuma vai para onda fechada.
   - A interface fica antes, pela ordem do líder de 23/12 (*"Manter antes da 1.0"*).
   - A GL-32 não muda.
2. **Ajustar os pré-requisitos** listados no fim da "Lista final": a wiki e o ABI-DIFF.
   - A AUD-DECODE deixa de estar pendente de desenho, porque a D-14 decidiu os formatos.
   - A GL17-COLOUR-SPLIT continua pendente de desenho.
3. **Pedir ao CTO dois planos:**
   - o dos decodificadores de som da D-14 (Vorbis, FLAC e MP3);
   - o da GFSS-FOLHA-CUSTO-E-TETOS, com o teto do tokenizador público como primeira fatia (D-04).

   No prompt, colar o caminho absoluto de `docs/` e do `GODS_LAWS.md`, porque o subagente não herda o contexto.
4. **Anotar as decisões ao vivo, fora do repositório**, como manda a GL-34 no modo em que o C-level decide.
5. **Avisar o Gus Dragon** (GL-37), porque o corte é mudança grande de plano. O mapa fica todo antes, então o mapeditor não precisa de aviso de mudança (GL-33).

O texto a seguir é o passo da primeira passada, que fica como histórico.

1. **Antes de levar o grupo 1 a você,** pedir ao CTO três respostas:
   - FONT-MEASURE sem a LAYOUT-MEASURE-CONTRACT, sim ou não;
   - FONT-HYBRID-THRESHOLD com a transformação do lote, sim ou não;
   - o destino dos seis cabeçalhos públicos.

   E duas confirmações menores, que não mudam a recomendação: o que sobra da R2D-IMAGE-RENDERING sem a folha (grupo 3), e de onde vem a camada da R2D-YSORT no desenho direto (grupo 4).

   No prompt do CTO, colar o caminho absoluto de `docs/` e do `GODS_LAWS.md`, porque o subagente não herda o contexto.

   **Feito em 23/12.** As respostas estão em "Respostas do CTO", no fim. O que sobra para você é a escolha do `gfui/node_view.hpp` e a confirmação das condições das perguntas 1 e 2.
2. **Cada linha que você marcar** vai para a onda PÓS-1.0, com o motivo escrito nela (GL-32, emenda de 09/09), nunca para uma onda fechada (emenda de 12/10). Os pré-requisitos da seção acima se ajustam na mesma passada.
3. **Avisos.** Mudança aprovada por você avisa o Gus Dragon (GL-37). Se tocar o mapa, avisa também o mapeditor (GL-33).

## Fontes

**Do projeto:**
- `TODO.md` (cópia de trabalho com o `origin/main` `e958f7ee`).
- `GODS_LAWS.md` (GL-02, GL-32, GL-44).
- `docs/manuals/ESCOPO.md` §3.
- `.trabalho/revisao-2312/8-fila-plano.md`.
- A lista de `include/glintfx/`.

**De fora (busca de 23/12/2026; nenhum dado do projeto foi enviado):**
- **[F1] Extras do SDL3, fora do núcleo:**
  - [SDL3 Libraries](https://wiki.libsdl.org/SDL3/Libraries)
- **[F2] Recursos do raylib:**
  - [raylib README](https://github.com/raysan5/raylib)
- **[F3] raygui fora do repositório principal na 4.2:**
  - [Raylib, Wikipedia](https://en.wikipedia.org/wiki/Raylib)
- **[F4] Luz 2D no Godot:**
  - [Godot 2D lights and shadows](https://docs.godotengine.org/en/stable/tutorials/2d/2d_lights_and_shadows.html)
- **[F5] Rota em grade no Godot e a dor de ligar mapa e navegação:**
  - [AStarGrid2D](https://docs.godotengine.org/pt_BR/stable/classes/class_astargrid2d.html)
  - [fórum: TileMapLayers e AStarGrid2D](https://forum.godotengine.org/t/new-tilemaplayers-in-4-3-and-astargrid2d/61974)
- **[F6] Barra de janela no GNOME:**
  - [GNOME Discourse](https://discourse.gnome.org/t/pure-wayland-client-side-decoration/27459)
  - [SDL3 README-wayland](https://wiki.libsdl.org/SDL3/README-wayland/raw)
  - [GLFW e libdecor](https://discourse.glfw.org/t/glfw-not-using-gtk-through-libdecor/2921)
  - [Blender T98612](https://developer.blender.org/T98612)
  - [Blender #113795](https://projects.blender.org/blender/blender/issues/113795)
  - [Factorio](https://forums.factorio.com/105512)
- **[F7] Jogo congelado ao arrastar a janela no Windows:**
  - [SDL3 AppFreezeDuringDrag](https://wiki.libsdl.org/SDL3/AppFreezeDuringDrag)
  - [SDL: desenhar durante o laço de mover](https://discourse.libsdl.org/t/sdl-allow-the-application-to-draw-while-windows-is-in-a-modal-move-resize-loop/47255)
  - [SFML: Render while Resizing](https://github.com/SFML/SFML/wiki/SD:-Render-while-Resizing)
- **[F8] Interface:**
  - [SFML Community FAQ](https://github.com/SFML/SFML/wiki/Community-FAQ)
  - [pvigier, escolha de interface para um jogo SFML](https://pvigier.github.io/2019/08/25/vagabond-choosing-gui-library.html)
  - [Clay](https://github.com/nicbarker/clay)
  - [Clay no Hacker News](https://news.ycombinator.com/item?id=42463123)
- **[F9] Shader próprio no desenhador do SDL3, desde a 3.4:**
  - [SDL_CreateGPURenderState](https://wiki.libsdl.org/SDL3/SDL_CreateGPURenderState)
- **[F10] Ações e remapeamento:**
  - [Godot proposta #423](https://github.com/godotengine/godot-proposals/issues/423)
  - [Defold](https://forum.defold.com/t/runtime-binding-of-inputs-to-actions-closed/65320)
- **[F11] Tecla morta no Wayland:**
  - [Blender #113724](https://projects.blender.org/blender/blender/issues/113724)
  - [kitty #171](https://github.com/kovidgoyal/kitty/issues/171)
  - [GLFW: composição no Wayland](https://flutter.googlesource.com/third_party/glfw/+/046d281abc4e088c4eb685bdf8756c59a51c1b4d%5E%21)
  - [KDE 366606](https://bugs.kde.org/show_bug.cgi?id=366606)
- **[F12] Mouse no SDL3:**
  - [SDL_SetWindowRelativeMouseMode](https://wiki.libsdl.org/SDL3/SDL_SetWindowRelativeMouseMode)
  - [SDL_CreateSystemCursor](https://wiki.libsdl.org/SDL_CreateSystemCursor)
- **[F13] Formatos de áudio do SFML 3:**
  - [SFML 3, sons](https://www.sfml-dev.org/fr/tutorials/3.0/audio/sounds/)
- **[F14] Contorno de texto no SFML:**
  - [sf::Text](https://www.sfml-dev.org/documentation/3.1.0/classsf_1_1Text.html)
- **[F15] Save cifrado e o limite dele:**
  - [Redot: Encrypting save games](https://redot-docs-site.pages.dev/docs/tutorials/io/encrypting_save_games)
  - [fórum Godot](https://forum.godotengine.org/t/scrambling-a-text-file-save-load-how/71041)
- **[F16] stb_image e a norma do PNG:**
  - [stb_image.h](https://chromium.googlesource.com/external/github.com/emscripten-core/emscripten/+/HEAD/third_party/stb_image.h)
  - [PNG, terceira edição](https://www.w3.org/TR/png-3/)
- **[F17] Desenho no núcleo do SDL3:**
  - [SDL_RenderTextureTiled](https://wiki.libsdl.org/SDL3/SDL_RenderTextureTiled)
  - [SDL_RenderTexture9Grid](https://wiki.libsdl.org/SDL3/SDL_RenderTexture9Grid)
  - [SDL_SetRenderLogicalPresentation](https://wiki.libsdl.org/SDL3/SDL_SetRenderLogicalPresentation)
- **[F18] Suavização do raylib nos exemplos:**
  - [reasings.h](https://hackage.haskell.org/package/h-raylib-5.5.3.1/src/raylib/examples/shapes/reasings.h)
- **[F19] Lista de monitores no SDL3 (SDL_GetDisplays):**
  - [índice das páginas de manual do SDL3](https://manpages.debian.org/experimental/libsdl3-doc/index.html)

---

## Respostas do CTO

- **Data:** 23/12/2026, 15:45 (lida do `date`).
- **Autor:** Caetano (CTO).
- **Leis aplicadas:**
  - GL-02: o consumidor desconhecido;
  - GL-10: as escolhas de desenho voltam a você;
  - GL-19: a fronteira pública;
  - GL-27: fato separado de inferência;
  - GL-32: o que muda decisão sua está marcado;
  - GL-44: o mercado, com fonte.
- **Fonte:**
  - o código e o `TODO.md` da cópia `.trabalho/w9/decisoes-2312` (commit `5ada96b8`), mais novo que o usado acima;
  - a busca de 23/12 [F20], que não levou nenhum dado do projeto.

### Pergunta 1. A FONT-MEASURE anda sem a LAYOUT-MEASURE-CONTRACT? **Sim.**

**FATO:**
- A linha da FONT-MEASURE mede só com as tabelas da fonte (`hhea`, `hmtx` e `kern`), sem desenhar nada.
- A própria linha diz que ela é "a NOSSA implementação do contrato de medida". O vínculo com a LAYOUT-MEASURE-CONTRACT é "implementa a interface", e não "precisa do dado dela".
- A LAYOUT-MEASURE-CONTRACT depende da GFSS-API. Manter o vínculo puxaria a folha inteira para a 1.0.
- O SDL3_ttf entrega a medida da frase sozinha, sem layout nenhum: `TTF_GetStringSize`, e a medida de quanto cabe numa largura, `TTF_MeasureString` [F20].

**INFERÊNCIA**, não conferida nesta busca: o raylib (`MeasureTextEx`) e o SFML (os limites do `sf::Text`) fazem o mesmo.

**Condição de desenho:**
- A forma pública da medida nasce pelo que o texto precisa: largura de avanço, subida, descida e altura de linha. Ela nunca nasce pelo que o layout vai perguntar.
- Na 1.x, a LAYOUT-MEASURE-CONTRACT ganha um adaptador sobre a FONT-MEASURE, e esse adaptador anda com o grupo 1.
- INFERÊNCIA: isso amarra o contrato da 1.x. Ele terá de aceitar a medida que a 1.0 congelou. Se pedir um dado novo, pede por função nova, que sobe só o B, e nunca por campo novo num tipo já congelado.

**Muda decisão sua de 26/08:** a decisão 22 (*"Sim, completar a trilha"*) completava a FONT-MEASURE junto do layout. A medida passa a vir antes, e o layout depois.

### Pergunta 2. A FONT-HYBRID-THRESHOLD anda com a transformação do lote, sem a R2D-TRANSFORM? **Sim, com uma condição que é porta de mão única.**

**FATO:**
- **O lote já aplica escala.** `begin_batch(gltfx_transform)` já é público (`draw2d/renderer_2d.hpp`), e o `gltfx_transform` (`core/transform.hpp`) tem escala de dois eixos, podendo ser diferente em x e y, mais giro e deslocamento. O mesmo cabeçalho diz que a transformação do lote vale para toda peça até o próximo `begin_batch()`.
- **O desenho de texto ainda não existe:** o README lista "drawing text" como não implementado.
- **A escala do monitor também mora nessa matriz.** O `renderer_2d.hpp` diz que a posição é pixel físico e que, para desenhar em unidade lógica numa tela com escala, o consumidor abre um lote cuja transformação escala pelo fator da janela.

**INFERÊNCIA:**
- O texto da 1.0 será desenhado dentro desse lote, como toda peça. Então a fronteira da 1.0 já terá de lidar com a escala, com ou sem a folha.
- O que a R2D-TRANSFORM traria de novo é a propriedade da folha, a inclinação, a matriz crua e o ponto de pivô: formas a mais de chegar à mesma matriz.

**Condição:**
- A razão efetiva (tamanho na tela ÷ tamanho gravado) é definida sobre a parte linear da matriz final do lote (`gltfx_mat3`), com uma única redução de nome fixo. Nunca é definida sobre os campos do `gltfx_transform`.
- Quando a R2D-TRANSFORM chegar com inclinação e matriz crua, ela alimenta a mesma conta, sem mudar o sentido da fronteira.
- Se a 1.0 definisse a razão pelos campos de escala, a 1.x mudaria o que a fronteira congelada quer dizer, e isso sobe o A.
- A escolha da redução tem três candidatas:
  - a menor escala entre os dois eixos;
  - a média geométrica;
  - a maior escala.

  Ela entra na revisão de API dedicada da própria linha. É decisão sua, porque congela.

**INFERÊNCIA**, a conferir no plano da linha: a escala do monitor (WL-SCALE) entra uma vez só. Se o consumidor já a pôs na transformação do lote, somar o fator da janela por cima conta a escala duas vezes. A WL-SCALE continua pré-requisito, para o fator estar certo, e não para ser somado.

**A prova encolhe e declara o que saiu.**
- A linha pede a matriz "escala de monitor × transformação × animação".
- Com a animação depois (grupo 2), o eixo de animação vira uma sequência de escalas do lote, quadro a quadro.
- A travessia durante uma animação de verdade é a TEST-FONT-CROSSING, que já vai depois.

### Pergunta 3. O que fazer com os seis cabeçalhos públicos? **Cinco já estão resolvidos. Só um é decisão sua.**

**FATO:**
- **Os cinco de `gfss/` já são experimentais.** São `keyword`, `property`, `token`, `tokenizer` e `value`.
  - Cada um traz no topo o bloco "EXPERIMENTAL": pode mudar ou sair em qualquer versão, sem subir o A.
  - O README, na seção "Status", diz o mesmo.
  - A exceção declarada no README: o número de uma propriedade já publicada mantém o sentido.
- **O `gfui/node_view.hpp` não tem a marca.**
  - O próprio cabeçalho e o `docs/node-view-and-matching.md` o chamam de contrato público congelado, mostrado a você antes de congelar (*"aceito tudo"*).
- **Nenhum cabeçalho instalado recebe um `gltfx_node_view`.** A única função exportada dele é `gltfx_node_state_name`. Na 1.0, o consumidor pode preencher a tabela, mas não tem a quem entregá-la: quem a usa é o motor de casamento, que é interno (`src/gfui/`).
- **A instalação leva a pasta `include/glintfx` inteira** (`cmake/GlintfxInstall.cmake`). Tirar da instalação exige regra nova de exclusão, e mexe também no `header_hygiene_test` e no `check_facade_export_boundary.py`.

**INFERÊNCIA:** congelar na 1.0 um contrato que nenhum consumidor consegue exercer é o risco que o CPO aponta no grupo 1. Se o layout da 1.x precisar de um nono fato do nó, a quebra já é a 2.0.

**Opções (GL-10), a recomendada primeiro:**
1. **Marcar o `gfui/node_view.hpp` como experimental até a GFSS-API e a LAYOUT-API saírem.**
   - Usa o mesmo bloco dos cinco de `gfss/`, uma linha no README e o ajuste das linhas 5 e 24 do `docs/node-view-and-matching.md`.
   - Antes da 1.0, com `SOVERSION` 0, isso é permitido.
   - Custo: o consumidor de hoje perde a promessa de estabilidade, de um contrato que ele ainda não consegue usar.
   - Muda decisão sua: o congelamento ratificado com *"aceito tudo"*.
2. **Manter congelado.**
   - Custo: um fato a mais descoberto pelo layout sobe o A.
3. **Tirar da instalação até a 1.x.**
   - Custo: a regra de exclusão e os dois testes acima.
   - O README e o documento do node-view prometem hoje esse cabeçalho como público, e tirá-lo contradiz o texto já publicado mais do que marcá-lo.

**Consequências que valem em qualquer opção:**
- **GFSS-VALUE-LAYOUT-ASSERT: depois.** O `gfss/value.hpp` já é experimental, e a trava do formato serve ao congelamento, que só vem com a GFSS-API. Corrigido na tabela do grupo 1.
- **ABI-DIFF.**
  - Com o grupo 1 depois, saem a GFSS-API e a LAYOUT-API dos pré-requisitos dela.
  - INFERÊNCIA: o portão da 1.0 precisa de uma lista de cabeçalhos experimentais fora da comparação. Sem ela, a primeira mudança permitida num cabeçalho experimental reprova o portão, ou a base da 1.0 passa a prometer o que o README diz que não promete.
- **Os tetos da folha (GFSS-FOLHA-CUSTO-E-TETOS) andam com o grupo 1.**
  - FATO: a linha diz "entra antes de o motor de estilo ganhar porta pública". Os tetos de "tamanho e de regras" valem para a leitura da folha inteira, que é interna e só fica pública com a GFSS-API.
  - FATO: o que já é público é o tokenizador, em duas formas (`gfss/tokenizer.hpp`):
    - `gltfx_gfss_next_token`, que lê um símbolo por chamada e deixa o laço com quem chama;
    - `gltfx_gfss_tokenize`, que é pública, embutida no cabeçalho e não é `noexcept`. Ela percorre o texto inteiro e guarda todos os símbolos num `std::vector`. A memória cresce com o texto, sem teto.
  - INFERÊNCIA: um texto hostil passado à `gltfx_gfss_tokenize` vira uma alocação do tamanho dele, dentro de uma chamada pública.
  - Não medi se o custo do tokenizador cresce em linha reta com o tamanho do texto.
  - Recomendo separar esse pedaço da linha e deixá-lo antes: custo provado linear e teto, ou recusa com erro, na forma que junta tudo. É segurança, por isso entra na exceção do piso de teste.
- **GFUI-MATCH-LINEAR: depois, com o grupo 1.** É o casamento de seletor, que é interno e não tem porta pública.

### Correção de universo, para o CPO

- **FATO:** o `TODO.md` da cópia `decisoes-2312` tem 76 IDs que não existem na cópia usada acima.
  - Lista completa, em pasta temporária que pode ser limpa (ela se refaz comparando a coluna ID das duas tabelas): `<caminho local da sessão de trabalho, removido na versão do repositório>`.
  - Exemplos: GFSS-FOLHA-CUSTO-E-TETOS, GFUI-MATCH-LINEAR, CORE-TRIG-PROPRIA, DRAW2D-TIPOS-CRESCEM, PNG-LIMITE-PADRAO, WINDOW-DESC-CRESCE, RELEASE-1.0.
- **FATO:** os 300 não incluem esses 76 IDs.
- **Pelo filtro do próprio CPO, 51 deles entram no universo.** O filtro tira os grupos Fundação, Infra, Testes, Processo e CI, as ondas WM e INFRA-CI e o que já está concluído. Lista em `novos-universo.txt`, na mesma pasta temporária. É filtro aproximado, feito pela coluna de grupo, onda e status.
- **Só as duas de interface foram classificadas aqui.** As outras 49 precisam de uma passada do CPO antes da sua marcação.
- **A mesma passada deve comparar status e onda dos IDs que existem nas duas tabelas.** Uma linha dos 300 pode ter mudado de onda ou fechado na tabela nova.

### O que muda nos grupos

- **Grupo 1:** vai inteiro para depois, sem condição pendente. Falta só a sua escolha sobre o `gfui/node_view.hpp`.
- **Grupo 5:**
  - a FONT-MEASURE e a FONT-HYBRID-THRESHOLD ficam antes, sem o pré-requisito do grupo 1;
  - a cadeia FONT-LINE, FONT-WRAP, FONT-ELLIPSIS e WL-OWN-TITLEBAR fica livre.
- **As contagens do Resumo não mudam.** Nenhuma linha trocou de lado.
- **Confirmações menores**, já escritas nos grupos 3 e 4:
  - R2D-IMAGE-RENDERING: o que sobra é a palavra da folha.
  - R2D-YSORT: a camada vem de `draw2d/draw_layer.hpp`.

**[F20] Medida de texto no SDL3_ttf:**
- [TTF_GetStringSize](https://wiki.libsdl.org/SDL3_ttf/TTF_GetStringSize)
- [TTF_MeasureString](https://wiki.libsdl.org/SDL3_ttf/TTF_MeasureString)

---

## Terceira passada: D-19 em diante (23/12/2026)

- **Autor:** Capitolino (CPO). A hora não foi lida.
- **Quem decide:** o C-level, pela ordem do líder de 23/12, *"C- level decide"*, com o critério da GL-44.
- **Vale sobre o texto acima** onde houver diferença: D-01, D-07, D-12, D-17, o Resumo, a "Lista final" e o "Próximo passo".
- **Nada foi editado** além deste arquivo.

### D-19. Os efeitos que a folha nomeia voltam para antes da 1.0

- **O problema (FATO):**
  - A regra E1 do `docs/gfss-property-registry-v1.md` reprova a marca 1.0 se sobrar propriedade "reserved" (aceita na folha e sem ninguém que a pinte).
  - A D-17 mandou para PÓS-1.0 quem lê `text-shadow`, `filter`, `backdrop-filter` e `box-shadow`.
  - A D-07 mandou para PÓS-1.0 quem dá sentido aos valores `gltfx-<preset>` de `animation-name`.
  - A D-01 dizia "recusa com erro", e o documento do registro diz "aceita e avisa" até a 1.0, e zero sobra na 1.0.
- **Decisão:** os efeitos voltam, os seis de desenho e os nove de animação. A frase da D-01 sobre recusar com erro as propriedades de efeito fica revogada.
- **Motivo (GL-44, GL-02):**
  - É o caminho mais completo. Sombra de caixa, sombra de texto e filtros são o que quem escreve folha de estilo espera encontrar.
  - O RmlUi, referência da folha, tem `box-shadow`, `filter`, `backdrop-filter` e sombra de texto (esta por `font-effect: shadow`). Conferido hoje: [filtros](https://mikke89.github.io/RmlUiDoc/pages/rcss/filters.html) e [efeitos de fonte](https://mikke89.github.io/RmlUiDoc/pages/rcss/font_effects.html).
  - Pedido da comunidade: a linha R2D-BOXSHADOW registra o Flutter #18636 (130 votos). É registro do `TODO.md`, não reconferido hoje.
  - Os nove efeitos de animação foram nomeados ou decididos pelo líder (decisões 28 a 30 e pedidos de 27/08, pelas próprias linhas).
  - INFERÊNCIA: a D-17 pesou o que o SDL3 e o raylib fazem, mas eles não têm folha de estilo. Com a folha na 1.0 por ordem do líder, a régua passa a ser a de quem tem folha.
- **Condição para o plano do CTO (INFERÊNCIA):** `backdrop-filter` aceita a mesma lista de funções de `filter`. A R2D-BACKDROP-BLUR, como está escrita, só desfoca. Ela passa a aplicar a lista inteira e ganha a R2D-FILTER-COLOR como pré-requisito.
- **A conferir, fora deste corte (INFERÊNCIA):** `mix-blend-mode` aceita `multiply` e `screen`, e a linha que o lê se chama mistura aditiva (R2D-BLEND-ADDITIVE). O CTO confirma que ela pinta os quatro valores.
- **Porta de mão única:** sim, a gramática e a pintura desses efeitos congelam na 1.0.
- **Custo de desfazer:** antes da 1.0, mudar a onda, mas a propriedade sem leitor volta a barrar a marca. Depois, tirar sobe o A.

### D-20. O registro de propriedades não muda

- **Decisão:** a E1 fica como está: a 1.0 não sai com propriedade "reserved".
- **É lei? Não (FATO):** a E1 está só em `docs/gfss-property-registry-v1.md`, marcada `[CTO]`. Uma busca no `GODS_LAWS.md` por "reserved" e "property registry" não achou essa regra. Mudá-la caberia ao C-level, sem o líder.
- **Motivo:** afrouxar a regra entregaria uma folha que aceita a declaração e não pinta nada. A própria E1 chama isso de promessa vazia.
- **Limite da regra (FATO):** ela conta propriedades, não valores. Os `gltfx-<preset>` são valores de `animation-name` e passariam pelo portão sem efeito. A D-19 os traz de volta, e o plano da ANIM-PRESETS deve provar que nenhum valor aceito fica sem efeito.
- **Porta de mão única:** não.
- **Custo de desfazer:** nenhum, é um documento.

### D-21. A imagem animada volta: a ANIM-FRAME-SWAP fica com três fontes

- **Fato:** em 09/09 o líder decidiu três fontes de quadro (folha com vários desenhos, sequência de arquivos e imagem animada), registradas no `ESCOPO.md`. A D-12 deixava a 1.0 com duas.
- **Decisão:** a IMG-APNG volta para antes da 1.0 e vira pré-requisito da ANIM-FRAME-SWAP.
- **Motivo:**
  - é o mais completo e cumpre a decisão do líder inteira;
  - o extra de imagem do SDL3 carrega APNG ([IMG_LoadAPNGAnimation_IO](https://www.mankier.com/3/IMG_LoadAPNGAnimation_IO));
  - o leitor de imagem é do framework (GL-07), e quem usa não tem outro para somar.
- **Comunidade:** não achei hoje pedido específico de APNG no raylib nem no SFML.
- **Onda:** a IMG-APNG fica na W-PNG-1-PNG, que ainda está aberta (a linha CI-VERDE-W-PNG-1-PNG está pendente). A ANIM-FRAME-SWAP fica na W11.
- **Porta de mão única:** sim, a fonte animada entra na forma pública da troca de quadro.
- **Custo de desfazer:** antes da 1.0, mudar a onda. Depois, tirar sobe o A.

### D-22. Lista exata do que muda de lugar (16 linhas)

Todas saem de PÓS-1.0 e voltam para antes da 1.0, cada uma na onda que já tinha. Se o main já moveu alguma, devolve.

| ID | Onda |
|---|---|
| R2D-FILTER-COLOR | W10 |
| R2D-BOXSHADOW | W11 |
| R2D-FILTER-BLUR | W12 |
| R2D-TEXT-SHADOW | W12 |
| R2D-BACKDROP-BLUR | W13 |
| R2D-DROPSHADOW | W13 |
| ANIM-CROUCH | W11 |
| ANIM-GLOW | W12 |
| ANIM-PRESETS | W13 |
| ANIM-MOVE-PRESETS | W14 |
| ANIM-JUMP | W14 |
| ANIM-WORLD-TREMOR | W14 |
| ANIM-AFTERIMAGE | W14 |
| ANIM-WAVE | W14 |
| ANIM-TOUCH-SPREAD | W15 |
| IMG-APNG | W-PNG-1-PNG |

- **Pré-requisitos (FATO, lidos nas linhas):** nenhuma das 15 de efeito depende de linha que continua em PÓS-1.0.
- **Ajustes de pré-requisito:**
  - ANIM-FRAME-SWAP ganha IMG-APNG;
  - R2D-BACKDROP-BLUR ganha R2D-FILTER-COLOR;
  - os dois cortes de pré-requisito da animação citados em "Segunda passada, com as decisões" não se aplicam.
- **Contagem nova, sobre as 348:**
  - PÓS-1.0: 51 (eram 67);
  - antes da 1.0: 295 (eram 279);
  - já estavam em PÓS-1.0: 2.
- **As 51 que seguem em PÓS-1.0:**
  - filtros e extras (12): R2D-FILTER-PIXELATE, R2D-FILTER-PALETTE, R2D-POST-CRT, R2D-FILTER-DITHER, R2D-POST-BLOOM, R2D-PIXEL-ROTATE, R2D-FILTER-CONVOLVE, R2D-MASK, R2D-SPRITE-OUTLINE, R2D-TEXTURE-FILTER-CUBIC, R2D-BATCH-OPTIMIZER, PER-CALL-TOLERANCE;
  - luz e sombra (10): R2D-LIGHTMAP, R2D-FILTER-LIGHTING, R2D-NORMAL-LIGHT, R2D-LIGHT-OCCLUDER, R2D-RELIEF-LIT, R2D-LONG-SHADOW, R2D-SHADOW-ATLAS, R2D-OCCLUDE-PARTIAL, R2D-PARALLAX, R2D-OUTLINE-EFFECTS;
  - entrada e robustez (2): INPUT-BUFFERED-PRESS, KWIN-DRAG-KEY-REPORT;
  - arquivos e dados (6): IMG-INFLATE-PUBLIC, IMG-PNG-COLOR-CONVERT, IMG-PNG-PROGRESSIVE, IMG-PNG-TEXT, IMG-PNG-PERF, CRYPTO-SEALED-ENVELOPE;
  - documentação e arrumação (21): as mesmas da "Lista final".
- **Avisos:** o do Gus Dragon (GL-37) continua valendo, já com esta lista.
