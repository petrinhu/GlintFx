# Saber se a textura na placa de vídeo ainda vale: pesquisa de queixas e as três decisões

Escrito em 05/12/2026, começando às 16:54 (hora de Brasília, lida do relógio da máquina). Autor: arquiteto de software, a pedido do main. Só pesquisa e análise: nenhum código, nenhuma tabela e nenhum documento do projeto foram tocados.

Cada afirmação vem marcada. **Fato** é o que está escrito na biblioteca hoje ou numa página que eu abri e li. **Inferência** é conclusão minha. Os links, os nomes internos e os números das decisões estão nos anexos, no fim.

---

## 1. Resumo para decidir

1. **O caso exato da proposta não tem queixa.** Procurei quem pedisse para saber qual pedaço de uma textura ficou incerto depois que a placa recusou uma atualização, e não achei ninguém. Achei três queixas que só tocam o assunto, e nenhuma pede isso. Pela regra da própria ordem, contagem abaixo de 10 faz esta pesquisa parar e voltar ao main. Quem decide no mérito, em modo autônomo, é o CTO, e as três decisões sobem ao líder depois.
2. **O que a comunidade pede, e muito, é outra coisa:** saber se o contexto gráfico **inteiro** se perdeu. Isso acontece por suspensão com placa NVIDIA, reinício da placa ou atualização de driver. Contei 13 queixas inteiras e 5 em parte. A consulta proposta não enxerga esse caso, e a biblioteca diz por escrito que hoje não o detecta. Esse assunto já tem a sua própria frente na tabela.
3. **Recomendação para a decisão 1:** não congelar agora uma pergunta por textura. Pela minha análise (inferência, seção 5), ela responderia "tudo certo" em quatro das seis situações em que a placa deixa de bater com o que a biblioteca escreveu. O melhor é decidir a pergunta junto com a frente da perda de contexto.
4. **Recomendação para a decisão 2:** confirmar a hipótese. Para trazer a placa de volta, o programa chama a atualização de novo, sem função nova e sem nada automático. Os pedidos de "recuperar" que achei reabrem a decisão pela letra da ordem, mas todos acontecem depois de perder o contexto inteiro. Na nossa biblioteca, hoje, não sobra textura viva para onde reenviar, então esse pedido vai para a frente da perda de contexto.
5. **Recomendação para a decisão 3:** a proposta de origem era uma função que diz **quanta** memória a biblioteca guarda, e a hipótese a leu como "devolve o **conteúdo** guardado". Recomendo a leitura de origem, um número. Devolver o conteúdo exporia uma forma interna que nenhum formato público descreve, e mandar esse conteúdo de volta mudaria as cores dos pixels semitransparentes.

---

## 2. O que a biblioteca já faz hoje

- **Fato:** quando a placa recusa uma atualização de textura, o programa recebe o erro na hora, com o motivo. A cópia que a biblioteca guarda volta exatamente ao que era antes da chamada.
- **Fato:** o retângulo enviado fica incerto na placa até outra atualização que o cubra dar certo. Se a recusa foi por falta de memória da placa, o texto público diz que o estado inteiro da placa fica indefinido e que o caminho é refazer a textura.
- **Fato:** o texto público diz que a biblioteca não promete sobreviver à perda do contexto gráfico e que não consegue detectá-la sem uma extensão de robustez que hoje não usa.
- **Fato:** só as texturas atualizáveis **e** com níveis reduzidos guardam uma cópia na memória do computador. As outras não guardam nada.
- **Fato:** essa cópia não são os bytes que o programa mandou. A biblioteca guarda a cor já multiplicada pelo alfa em luz linear e depois codificada em sRGB.
- **Fato:** a fórmula de quanta memória essa cópia ocupa já está publicada no texto da opção "atualizável": entre uma e duas vezes largura × altura × 4 bytes.

---

## 3. O que a comunidade reclama

Tentei abrir 26 páginas de queixa e consegui ler 25. Delas, **21 contam** (13 inteiras e 8 em parte) e **5 não contam**: três fora do assunto, uma página que hoje está vazia e uma que recusou o acesso. A documentação oficial de cada biblioteca fica à parte e **não** entra na contagem. A lista completa, com link, data, o pedido e se o cenário existe nos nossos sistemas, está no Anexo A.

### 3.1 Contagem por assunto

| Assunto | Inteiras | Em parte | O que pedem |
|---|---|---|---|
| **Perda do contexto inteiro** (suspensão, reinício da placa, volta ao aplicativo no celular, troca de tela cheia) | 13 | 5 | consultar: 3 + 2 · ser avisado: 2 + 1 · recuperar: 8 + 2 |
| **Escrita recusada** (o caso exato da proposta) | **0** | 3 | consultar: 0 + 1 · nenhum dos três: 0 + 2 |
| **Se a biblioteca ainda tem os pixels** (sobrepõe-se à primeira linha) | 5 | 2 | todos no cenário de contexto perdido |

**Fato:** nenhuma queixa pede para saber qual retângulo ficou incerto depois de uma escrita recusada. As três que tocam o assunto (anexo, itens 19 a 21) pedem outra coisa.

- Uma pede um jeito de detectar a falha, e é sobre a **criação** da textura, quando o erro só aparece depois, na hora de desenhar.
- Duas não pedem nenhum dos três. Numa delas, um remendo que ignorou o erro da escrita deixou um retângulo sem desenhar, e o mantenedor orientou tratar o erro na hora, que é o que a nossa biblioteca já devolve.

**Fato:** até quem sofre a recusa por falta de memória com frequência pergunta a causa, e não o estado da textura depois. Essa queixa (no Anexo A, entre as que não contam) não entra na contagem justamente por isso.

**Fato:** o piso da ordem é 10. O assunto da proposta tem 0 inteiras e 3 em parte. O assunto "a biblioteca ainda tem os pixels" tem 5 e 2. Os dois ficam abaixo do piso.

### 3.2 O que os sistemas da biblioteca têm a ver com isso

Das 21 queixas contadas, a maioria vem de celular e de navegador, onde perder o contexto é rotina. Três delas são exatamente dos nossos sistemas e da nossa interface gráfica:

- duas de Linux com placa NVIDIA, em que a suspensão apaga a memória de vídeo e a tela volta com fontes e ícones estragados;
- uma de Windows, em que a hibernação apagou o conteúdo das texturas.

Uma quarta também é de Windows, no SFML, mas num cenário (recriar a janela sem perder as texturas) que na nossa biblioteca não existe do mesmo jeito, porque a textura não sobrevive ao desenhador.

**Fato:** a documentação da própria NVIDIA diz que, no Linux, a suspensão, a troca de terminal e a troca de modo de vídeo podem apagar a memória de vídeo. O programa só fica sabendo por uma pergunta ao contexto inteiro, e nunca por textura.

**Fato:** numa das queixas do Linux (Anexo A, item 5), um desenvolvedor do sistema registrou que esse aviso da NVIDIA não estava ligado no caminho de Wayland.

**Fato:** na outra (item 13, Firefox), um engenheiro da NVIDIA ligou esse aviso no driver EGL dela, e o aviso passou a chegar ao programa. O teste foi com EGL sobre X11. Não conferi se hoje o mesmo vale com EGL sobre Wayland, que é o caminho da nossa biblioteca.

---

## 4. Como as outras bibliotecas resolvem

São documentações oficiais, fora da contagem. Os links estão no Anexo B.

| Biblioteca | Como o programa fica sabendo | Por textura? | Quem guarda a cópia para refazer |
|---|---|---|---|
| **SDL3** | um aviso para o programa inteiro, com três graus: só o desenho em textura se perdeu; todas as texturas precisam ser refeitas; perdeu e não tem volta | não | depende do motor gráfico por baixo: com Direct3D 9, as texturas comuns voltam pela cópia do próprio Direct3D (Anexo A, item 12); nos outros casos, o programa refaz. A atualização de textura só diz se deu certo, e nada sobre o conteúdo depois de uma falha |
| **XNA 4.0** (Microsoft) | uma pergunta **por textura de desenho**, "o conteúdo se perdeu?", mais um aviso | **sim** | o programa, para as texturas de desenho |
| **MonoGame** (sucessor do XNA) | manteve a mesma pergunta só por compatibilidade: ela **sempre responde "não"**, e o aviso **nunca dispara**. A documentação manda refazer as texturas de desenho quando a placa reinicia | só no nome | o gerenciador de conteúdo recarrega o que carregou; o que o programa criou em tempo de execução volta preto (Anexo A, item 7) |
| **libGDX** | textura "gerenciada" volta sozinha depois da perda do contexto; o programa pode perguntar se a textura é gerenciada | sim, mas a pergunta é "esta volta sozinha?", e não "esta está certa?" | a biblioteca, para o que veio de arquivo; o resto, o programa |
| **Direct3D 9** | o programa escolhe, ao criar, se a textura fica num lugar com cópia na memória do computador, que a placa restaura sozinha, ou num lugar sem cópia, que precisa ser refeito | escolha na criação | a biblioteca, para quem escolheu a cópia |
| **Phaser** (2D, navegador) | recupera sozinho quase tudo; textura desenhada em tempo de execução volta **em branco**, e o programa redesenha ao ouvir o aviso de volta | não | a biblioteca, menos o que foi desenhado |
| **Babylon.js** (3D, navegador) | por padrão guarda cópia para refazer; tem uma opção para **não** guardar e economizar memória, e com ela nada volta (resposta da equipe numa queixa) | não | a biblioteca, salvo quando o programa desliga |
| **Tela 2D do navegador** (proposta do WHATWG) | aviso de perda e de volta, mais uma pergunta "está perdido?", para o contexto inteiro; depois de voltar, a tela está em branco e o programa redesenha | não | ninguém |
| **WebGL** | pergunta "o contexto se perdeu?", para o contexto inteiro | não | o programa |
| **WebGPU** | uma promessa que se cumpre quando o dispositivo se perde; o exemplo oficial cria tudo de novo | não | o programa |
| **Vulkan** | o dispositivo inteiro se perde e não volta; os objetos continuam existindo, mas o conteúdo vira lixo; não há pergunta por imagem ou por memória | não | o programa |
| **NVIDIA no Linux** (extensão de OpenGL) | pergunta ao contexto inteiro, que responde "a memória de vídeo foi apagada"; o programa refaz o que vivia só na placa | não | o programa |
| **bgfx** | a referência menciona que a perda do dispositivo chega ao programa como erro fatal; a seção em si não foi lida (a página veio cortada); nenhuma pergunta por textura na parte lida | não, na parte lida | não conferido |

**Procurei e não achei** (a lista das buscas está no Anexo C):

- queixa sobre textura perdida no **raylib**, no **Godot**, no **bgfx** e no **sokol**;
- página de defeito do **LÖVE** sobre isso. A página da documentação do LÖVE que avisa que as telas de desenho se apagam ao trocar o modo de vídeo recusou a leitura automática, e só a vi pelo resumo da busca. Por isso não conta.

**Inferência confirmada pela pesquisa:** nenhuma biblioteca oferece uma pergunta por textura que devolva o retângulo em dúvida. A única pergunta por textura sobre perda, a do XNA, virou no sucessor uma resposta fixa que sempre diz "não".

---

## 5. Decisão 1: onde o programa pergunta se a textura na placa ainda vale, e o que a resposta diz

**A hipótese do CTO:** cada textura passa a responder uma de três coisas, e lembra sozinha as recusas desde a última atualização que deu certo:

- "bate com a placa";
- "este retângulo está incerto";
- "refaça a textura".

**O que a pesquisa mostra, pelo efeito em quem usa a biblioteca:**

- **Fato:** ninguém pediu essa pergunta para o caso que ela cobre. Quem passa por uma escrita recusada já recebe o erro na hora, com o motivo, e já sabe qual retângulo mandou.
- **Fato:** a pergunta da hipótese não vê o caso que a comunidade de fato pede, a perda do contexto inteiro. A própria ordem do CTO registra que o valor "bate com a placa" não promete que a placa está sã.
- **Inferência** (do texto público e da regra do OpenGL, que deixa tudo indefinido depois de uma falta de memória da placa): a pergunta, do jeito proposto, acerta em duas de seis situações e diz "tudo certo" nas outras quatro.

| Situação | O que a hipótese responde | Está certo? |
|---|---|---|
| A placa recusa uma atualização desta textura, sem ser por memória | "este retângulo está incerto" | sim |
| A placa fica sem memória numa atualização desta textura | "refaça a textura" | sim |
| A placa fica sem memória numa atualização de **outra** textura do mesmo desenhador | "bate com a placa" | **não**: o texto público da biblioteca diz que o estado inteiro da placa ficou indefinido |
| A placa fica sem memória ao **criar** outra textura | "bate com a placa", e a textura que não nasceu não tem a quem perguntar | **não**, pelo mesmo motivo |
| O driver aceita a escrita e só descobre a falta de memória depois, na hora de desenhar (Anexo A, item 20) | "bate com a placa" | **não** |
| O contexto se perde: suspensão com NVIDIA, reinício da placa, atualização de driver | "bate com a placa" | **não**: a biblioteca não detecta, e diz isso |

- **Fato (precedente):** o MonoGame herdou do XNA exatamente uma pergunta por textura, e hoje ela sempre responde "não" e o aviso nunca dispara. Ela continua na interface só para não quebrar quem a usa. **Inferência:** uma pergunta pública que não consegue dizer a verdade não se tira depois, e é por isso que esta decisão é de mão única.
- **Fato:** todas as bibliotecas pesquisadas, menos o XNA e o libGDX, avisam no nível do contexto inteiro. O libGDX pergunta por textura outra coisa: se ela volta sozinha.

### Opções (a recomendada primeiro)

**(A) Decidir a pergunta junto com a frente da perda de contexto. Recomendada.**

- **Efeito para quem usa a biblioteca:** recebe uma resposta só, no nível do desenhador, que cobre a falta de memória da placa e a perda do contexto, que são as duas causas que valem para todas as texturas de uma vez.
- Uma pergunta por textura, se ainda fizer falta, nasce depois com a forma certa. Um caso provável é quando a biblioteca tiver desenho em textura: aí, como no SDL e na NVIDIA, só parte das texturas se perde.
- **Ganha:** nenhuma promessa pública que contradiga o próprio texto da biblioteca, e uma revisão de interface em vez de três separadas na mesma família de erro. A frente da perda de contexto já está marcada para ser decidida junto com o código de erro de conexão perdida.
- **Perde:** espera a outra frente, que é grande. O caso raro da escrita recusada continua só com o erro devolvido na hora, que é o canal certo, como mostra o item 19 do Anexo A.

**(B) Fazer agora por textura, com quatro correções.**

1. A resposta diz o que o programa deve fazer, e não o estado da placa: "nada a reenviar que a biblioteca saiba", "reenvie este retângulo" ou "refaça a textura".
2. A falta de memória da placa marca **todas** as texturas do mesmo desenhador.
3. Uma resposta que o programa não conhece, vinda de uma versão futura, vale como "refaça".
4. O texto diz que a perda do contexto e a falha tardia do driver não aparecem.

- **Ganha:** entrega agora e deixa o lugar pronto para a perda do contexto entrar depois sem quebrar quem usa.
- **Perde:** congela agora uma forma pública desenhada antes da decisão sobre a perda do contexto, e a correção 2 dá mais trabalho e pede mais teste. Depois de uma suspensão que apagou a placa, ainda responde "nada a reenviar", até a outra frente existir.

**(C) Fazer agora como na hipótese.** Igual a (B) sem as correções: as outras texturas dizem "bate com a placa" depois da falta de memória, e o nome do valor bom sugere que a placa está sã. Não recomendo.

**Corte e a fonte dele.** A opção (A) corta a pergunta por textura desta fatia. A fonte do corte está nesta pesquisa:

- a contagem da seção 3.1;
- a tabela das seis situações;
- o precedente do MonoGame;
- o texto público citado no Anexo C.

---

## 6. Decisão 2: como trazer a placa de volta depois de uma recusa

**A hipótese do CTO:** o programa chama a atualização de novo sobre o retângulo, sem função nova de reenvio. A ordem pede para reabrir a hipótese se aparecerem queixas pedindo reenvio automático.

**O que a pesquisa mostra:**

- **Fato:** os pedidos de recuperar são 8 inteiros e 2 em parte, e **todos** acontecem depois que o contexto inteiro se perdeu, quase sempre no celular ou no navegador. Nenhum é sobre uma escrita recusada.
- **Fato:** em alguns deles o objeto da textura continua existindo e só o conteúdo volta em branco, e um pede um método que o programa possa chamar para recarregar (Anexo A, itens 8, 9, 11 e 12).
- **Fato:** pela letra da ordem, pedidos de reenvio automático reabrem esta decisão. Por isso ela é reaberta aqui, e o que segue é o mérito.
- **Fato:** na nossa biblioteca a textura não sobrevive ao desenhador.
- **Inferência (é o que decide):** hoje, depois de perder o contexto, não sobra textura viva para onde reenviar, e o programa refaz o desenhador e as texturas. Uma função de reenvio desta fatia, portanto, não atenderia esses pedidos. Se a frente da perda de contexto decidir manter vivos o desenhador e as texturas e refazer tudo por baixo, como o libGDX faz com as texturas gerenciadas, aí um reenvio passa a fazer sentido. É lá que essa escolha deve ser feita.
- **Fato:** quando a placa recusa, a cópia da biblioteca volta ao que era **antes** da chamada. **Inferência:** reenviar a cópia da biblioteca devolveria a imagem **velha**, e o programa ainda teria de chamar a atualização para ter a nova. Além disso, só as texturas atualizáveis com níveis reduzidos têm essa cópia.
- **Fato:** recuperar sozinho custa guardar uma cópia de cada textura na memória do computador. É o que fazem o libGDX, o MonoGame e o Babylon (este, com opção para desligar e economizar memória), lidos por mim, e o Direct3D 9, segundo a leitura do CTO na ordem.
- **Fato:** mesmo onde a biblioteca recupera sozinha, o que foi desenhado em tempo de execução volta em branco: no Phaser, no Babylon e no MonoGame. No Solar2D, nada volta (Anexo A, itens 7, 10 e 11; Anexo B).
- **Fato:** a decisão de origem já recusou o reenvio automático para a escrita recusada. Ele esconderia a falha da placa, e com falta de memória tenderia a falhar de novo.

### Opções (a recomendada primeiro)

**(A) Confirmar: a volta é chamar a atualização de novo, e nada novo. Recomendada.**

- **Efeito:** nenhuma promessa nova, e o programa já tem o caminho.
- **Para registrar:** o pedido de "recuperar sozinho" existe e é forte, mas é sobre o contexto perdido. Ele deve ir para a frente da perda de contexto, com o custo de memória escrito e com a opção de desligar, como faz o Babylon.

**(B) Uma função que reenvia a cópia da biblioteca.**

- **Efeito:** serve só às texturas que guardam cópia, e devolve a imagem antiga.
- Nenhuma queixa pede isso.

**(C) Recuperação automática.**

- **Efeito:** exige guardar cópia de todas as texturas na memória do computador. Cada cópia ocupa pelo menos o tamanho da imagem, e até quase o dobro quando inclui os níveis reduzidos.
- É uma decisão de política de memória que pertence à frente da perda de contexto.

---

## 7. Decisão 3: a função de "bytes guardados", quanto a biblioteca guarda ou o que ela guarda

**A divergência, com a fonte:**

- **Fato:** a proposta de origem era uma função que devolve **quanta** memória a biblioteca guarda para uma textura atualizável. Ela foi comparada a funções de tamanho de outras duas bibliotecas, e o teste previsto a comparava com a alocação real.
- **Fato:** o texto que foi para a tabela ficou ambíguo ("devolve os bytes guardados").
- **Fato:** a hipótese do CTO o leu como "devolve o **conteúdo** guardado, para o programa ler".
- **Fato:** não achei o texto da pergunta que o líder viu em 22/10. O diário registra só a resposta, "Depois da W8, com revisão de API", dada para as duas linhas juntas.

**O que a árvore mostra sobre o conteúdo:**

- **Fato:** a biblioteca guarda a cor multiplicada pelo alfa em luz linear e depois codificada em sRGB.
- **Fato:** nenhum dos quatro formatos públicos de imagem descreve essa forma. O formato público "sRGB pré-multiplicado" multiplica pelo alfa já na codificação sRGB, e não em luz linear.
- **Inferência** (tirada do texto da conversão, não medida): se o programa recebesse esse conteúdo e o mandasse de volta à biblioteca com o rótulo mais próximo, as cores dos pixels semitransparentes mudariam. Só os pixels totalmente opacos e os totalmente transparentes voltariam iguais.

### Opções (a recomendada primeiro)

**(A) Quanta memória a biblioteca guarda, um número. É a leitura de origem. Recomendada.**

- **Efeito:** o programa sabe quanto da memória do computador cada textura ocupa, sem copiar a fórmula.
- **Ganha:** se uma versão futura mudar o que se guarda, por exemplo se a frente da perda de contexto decidir guardar cópia de todas as texturas, o número continua certo. Uma cópia da fórmula dentro do programa ficaria errada sem aviso.
- **Perde:** vale pouco hoje, porque a fórmula está publicada. O apoio é herdado da decisão de origem, com 9 queixas inteiras e 1 em parte, abaixo do piso.
- Não depende da decisão 1 e pode seguir na sua própria linha.

**(B) O conteúdo guardado, só para leitura. É a hipótese.**

- **Efeito:** o programa poderia refazer uma textura sem guardar a própria cópia, mas só as atualizáveis com níveis reduzidos.
- **Perde:** exigiria um formato público novo para descrever a forma guardada, o que congela como a biblioteca guarda por dentro. A alternativa é devolver um rótulo errado, que muda as cores.
- **Perde:** cria uma regra nova de validade: o conteúdo só vale até a próxima atualização.
- Queixas sobre "a biblioteca ainda tem os pixels": 5 inteiras e 2 em parte, todas no cenário de contexto perdido.

**(C) As duas.** Soma os custos de (A) e (B).

**(D) Nenhuma por agora.** A linha espera a decisão da perda de contexto, que pode mudar o que a biblioteca guarda.

---

## 8. Se o líder escolher fazer agora a pergunta por textura (decisão 1, opção B)

Estes pontos precisam estar no texto público e na revisão de interface. Os detalhes técnicos estão no Anexo C.

1. **O atlas fica fora desta fatia, mas a pergunta chega até ele.** O atlas entrega a sua textura para leitura, então o programa poderia fazer a pergunta a ela. Dois efeitos:
   - depois de uma escrita recusada, o atlas devolve a célula, e o retângulo informado pode cair numa célula livre;
   - o programa não pode atualizar a textura do atlas diretamente, então "reenvie este retângulo" não é uma ação que ele consiga fazer.

   É preciso uma frase dizendo o que a resposta quer dizer no atlas, ou dizendo que ela não vale ali.
2. **Falta de memória da placa ao criar uma textura:** não existe textura para guardar o aviso. Só a marca no desenhador cobre esse caso.
3. **O nome do valor bom** não pode prometer que a placa está sã. A própria ordem do CTO já levantou isso.
4. **A regra para resposta desconhecida** tem de estar escrita, porque uma versão nova da biblioteca pode trazer uma resposta que o programa compilado antes não conhece.

---

## 9. Limites desta pesquisa

- As páginas foram lidas por um leitor automático que resume, então as citações no corpo são paráfrases.
- Não contei nenhuma página que não abri.
- Ficaram de fora:
  - a página do GTK sobre texturas perdidas, que recusou o acesso;
  - a página do Unity da lista de origem, que hoje mostra só o título;
  - a documentação do Direct3D 9 sobre os lugares de memória, que o CTO leu na ordem e eu não reabri;
  - a do LÖVE e a página de perda de contexto do wiki do WebGL, que recusaram a leitura;
  - um relato do SDL em que a pergunta do OpenGL "esta textura existe?" dizia "sim" depois da perda, que achei só no resumo da busca, sem a página.
- As queixas de origem que não reabri estão marcadas como herdadas no Anexo A.
- A conferência de nomes contra macros do sistema rodou só nos cabeçalhos de Linux desta máquina. A metade Windows não foi conferida.

---

## Anexo A: as queixas, com link

Legenda. **Assunto:** C = perda do contexto inteiro; E = escrita recusada; P = a biblioteca ainda tem os pixels. **Pedido:** consultar, ser avisado, recuperar ou nenhum. **Nossos sistemas:** se o cenário existe no Linux de desktop ou no Windows.

### Contam: inteiras (13)

| # | Data | Onde | Assunto | Pedido | Nossos sistemas | Link |
|---|---|---|---|---|---|---|
| 1 | 27/10/2008 | fórum Khronos, OpenGL | C | consultar: depois da hibernação o conteúdo some; refazer não é o problema, **detectar** é | sim (Windows) | https://community.khronos.org/t/how-to-check-for-context-loss/55868 |
| 2 | 24/11/2013 | JVM-Gaming, libGDX | C, P | consultar: detectar a perda para só refazer a textura quando precisar | não (Android) | https://jvm-gaming.org/t/detect-context-loss-libgdx-on-android/45204 |
| 3 | 17/01/2017 | Vulkan-Docs #429 | C | consultar: uma função que diga o estado do dispositivo sem mandar trabalho; "nunca se sabe se o dado lido é válido" (paráfrase). Já contada em parte na decisão de origem | sim (reinício da placa), outra interface | https://github.com/KhronosGroup/Vulkan-Docs/issues/429 |
| 4 | 28/04/2014 | MonoGame | C | ser avisado: o aviso de placa reiniciada não chegava, e era nele que as texturas criadas em tempo de execução seriam refeitas | não (Android) | https://community.monogame.net/t/android-application-switch-does-not-call-devicereset-event/384 |
| 5 | 03/05/2020 | Ubuntu, mutter | C | ser avisado: a NVIDIA apaga ou estraga as texturas na suspensão; programas GTK4 e Flutter não tratam o aviso e mostram lixo; a saída adotada foi o driver guardar a memória sozinho | **sim** (Linux, NVIDIA) | https://bugs.launchpad.net/ubuntu/+source/mutter/+bug/1876632 |
| 6 | 21/04/2015 | MonoGame | C | recuperar: como recuperar o que estava desenhado numa textura de desenho depois de voltar ao aplicativo; resposta: redesenhar | não (celular) | https://community.monogame.net/t/rendertarget2d-content-lost-on-resume/2315 |
| 7 | 25/05/2014 | MonoGame | C, P | recuperar: a textura criada em tempo de execução volta preta; o que veio do gerenciador de conteúdo volta sozinho | não (Android) | https://community.monogame.net/t/android-black-textures-on-resume/550 |
| 8 | 05/12/2019 | SFML #1625 | C | recuperar sozinho: recriar a janela apagava o conteúdo das texturas de desenho; os mantenedores consertaram | sim (Windows 10); na nossa biblioteca a textura não sobrevive ao desenhador | https://github.com/SFML/SFML/issues/1625 |
| 9 | 20/05/2019 | PixiJS #5700 | C | recuperar sozinho: o mantenedor restaurou as geometrias, mas ainda não as texturas | não (navegador) | https://github.com/pixijs/pixijs/issues/5700 |
| 10 | 02/12/2013 | fórum Solar2D | C, P | recuperar: o desenho só existia na placa; refazer a partir dos objetos custaria memória demais; nenhuma solução | não (Android) | https://forums.solar2d.com/t/snapshot-not-restored-on-applicationresume-for-android-4-3/320424 |
| 11 | 19/01/2025 | fórum Babylon.js | C, P | recuperar por um método que o programa chame: botões de interface 2D desenhados em textura somem | não (navegador no Android); motor 3D, textura 2D | https://forum.babylonjs.com/t/all-the-dynamictextures-dissapear-after-browser-wakes-up-on-android/56042 |
| 12 | 21/11/2014 | fórum SDL | C, P | recuperar sozinho: as texturas de desenho somem ao trocar a tela cheia; as comuns sobrevivem porque o Direct3D 9 guarda cópia | Windows sim, mas com Direct3D 9 | https://discourse.libsdl.org/t/sdl-2d-renderer-losing-render-to-textures-on-windows-when-toggling-fullscreen/21091 |
| 13 | 09/2021 | Mozilla 1731172 | C | recuperar sozinho: fontes e ícones estragados depois da suspensão; o conserto no programa usou o aviso do contexto inteiro e recriou o contexto | **sim** (Linux, NVIDIA, EGL) | https://bugzilla.mozilla.org/show_bug.cgi?id=1731172 |

### Contam: em parte (8)

| # | Data | Onde | Assunto | Pedido | Por que só em parte | Link |
|---|---|---|---|---|---|---|
| 14 | 09/01/2017 | fórum SDL | C | consultar: com o aviso na mão, em que estado fica a textura velha, e se é preciso liberá-la | não é bem nenhum dos três pedidos; mostra que o aviso sozinho não diz o que vale | https://discourse.libsdl.org/t/dx9-device-lost-sdl-textureaccess-target-lost-cleanu/340 |
| 15 | 15/10/2019 | fórum SDL | C | ser avisado: as texturas de desenho voltam erradas depois de trocar de janela, e o autor diz não achar informação sobre o que fazer | pede orientação, sem pedido explícito | https://discourse.libsdl.org/t/alt-tab-strange-behavior/26733 |
| 16 | 05/04/2021 | fórum SDL | C, P | recuperar: evitar a perda; um participante não tem como refazer o que se perde | pede para evitar, e não para saber | https://discourse.libsdl.org/t/android-resets-opengl-context-after-reopening/31151 |
| 17 | 13/08/2013 | fórum SDL (antigo) | C | consultar: o que significa perder o contexto, se é preciso reenviar as texturas, se as velhas ainda ocupam memória | pergunta de entendimento | https://forums.libsdl.org/viewtopic.php?p=38596 |
| 18 | 28/03/2023 | fórum Babylon.js | C, P | recuperar: a cena não volta; a equipe explica que, com a opção de economizar memória, nada fica guardado para refazer | motor 3D; a causa era uma opção de configuração | https://forum.babylonjs.com/t/context-restored-but-errors/39419 |
| 19 | 26/10/2024 | wgpu #6468 | E | nenhum: um remendo ignorou o erro da escrita, e um retângulo ficou sem desenhar; o mantenedor orientou tratar o erro na hora | herdada da origem, reaberta; o pedido não é consultar | https://github.com/gfx-rs/wgpu/issues/6468 |
| 20 | 28/03/2014 | fórum Khronos | E | consultar: a criação não deu erro, a imagem saiu cinza, e o erro de memória veio depois, na troca de quadro | herdada, reaberta; é sobre a criação, com falha tardia que nenhuma pergunta por textura veria | https://community.khronos.org/t/glteximage2d-doesn-t-report-error/71690 |
| 21 | 12/11/2021 | Godot #54930 | E | nenhum: o objeto dizia um tamanho e guardava outro, com corrupção e queda; pede segurança | herdada, reaberta; tangencial | https://github.com/godotengine/godot/issues/54930 |

### Lidas, não contam (5)

| Onde | Por quê | Link |
|---|---|---|
| fórum Khronos, falta de memória frequente (2014) | a recusa por memória acontece, mas ninguém pergunta o estado da textura depois | https://community.khronos.org/t/frequent-gl-out-of-memory-errors/72452 |
| fórum OpenFL, tela preta ao voltar (2015) | a causa era um defeito na volta do aplicativo, e não o estado da textura | https://community.openfl.org/t/black-screen-on-android-devices-after-reopen-app/1541 |
| raylib #3487 | outro assunto (exemplos com defeito em várias plataformas) | https://github.com/raysan5/raylib/issues/3487 |
| Unity 22921 (da lista de origem) | a página hoje mostra só um título diferente do descrito na origem | https://issuetracker.unity.com/issues/22921 |
| GTK #2750 | o servidor recusou o acesso, e a página não foi lida | https://gitlab.gnome.org/GNOME/gtk/-/issues/2750 |

### Herdadas da decisão de origem e não reabertas

Estas estão em `.trabalho/cto-w8/ordem-t3-fix1.md`, itens 2, 5, 9, 10 e 11 da lista de 13. Elas tratam do contrato da recusa: devolver o erro, não deixar erro para depois e manter a cópia da biblioteca coerente. Esse contrato já está atendido, e nenhuma delas pede consulta por textura.

- fórum Khronos 60690;
- SDL #14664;
- discussão do Unity 249619;
- raylib #1360;
- bgfx #2713.

As três documentações oficiais daquela lista (Unity `Apply`, Unity `GetRawTextureData` e o cabeçalho do Skia) não contam, como lá.

---

## Anexo B: documentação oficial lida (fora da contagem)

| Biblioteca | O que diz (paráfrase) | Link |
|---|---|---|
| SDL3, tipos de evento (desde 3.2.0) | três avisos: alvos de desenho reiniciados (conteúdo a atualizar); dispositivo reiniciado (todas as texturas a recriar); dispositivo perdido (sem volta) | https://wiki.libsdl.org/SDL3/SDL_EventType |
| SDL3, atualizar textura | devolve sucesso ou falha; nada sobre o conteúdo depois da falha; com textura de fluxo, pode não devolver os pixels se o programa travar a textura depois | https://wiki.libsdl.org/SDL3/SDL_UpdateTexture |
| XNA 4.0, textura de desenho | a propriedade "conteúdo perdido" e o evento "conteúdo perdido" (o texto da propriedade fala em "index buffer", um erro de cópia da própria Microsoft) | https://learn.microsoft.com/en-us/previous-versions/windows/xna/bb198677(v=xnagamestudio.41) |
| MonoGame, textura de desenho | a propriedade está obsoleta e sempre devolve falso; o evento está obsoleto e nunca é chamado; as texturas de desenho têm de ser recriadas quando a placa reinicia | https://docs.monogame.net/api/Microsoft.Xna.Framework.Graphics.RenderTarget2D.html |
| libGDX, comentário da classe de textura (licença Apache-2.0, conferida na fonte antes da leitura) | a perda do contexto invalida as texturas gerenciadas; elas são recarregadas sozinhas; há uma pergunta "é gerenciada?" | https://raw.githubusercontent.com/libgdx/libgdx/master/gdx/src/com/badlogic/gdx/graphics/Texture.java (licença: https://raw.githubusercontent.com/libgdx/libgdx/master/LICENSE) |
| Phaser 3.80, notas de versão | restaura quase tudo; textura dinâmica e de desenho volta em branco; o programa redesenha ao ouvir o aviso de volta | https://unpkg.com/phaser@4.2.1/changelog/v3/3.80/WebGLContextRestore.md |
| WHATWG, perda do contexto da tela 2D (proposta) | aviso de perda e de volta, mais a pergunta "está perdido?"; a tela volta em branco | https://wiki.whatwg.org/wiki/Canvas_Context_Loss_and_Restoration |
| WebGL, `isContextLost()` (MDN) | pergunta para o contexto inteiro; causas: excesso de uso da placa, troca de placa, reinício pelo navegador, atualização de driver | https://developer.mozilla.org/en-US/docs/Web/API/WebGLRenderingContext/isContextLost |
| WebGPU, `GPUDevice.lost` (MDN) | uma promessa por dispositivo, que se cumpre na perda; o exemplo pede um dispositivo novo | https://developer.mozilla.org/en-US/docs/Web/API/GPUDevice/lost |
| Vulkan, seção "Lost Device" | o dispositivo perdido não volta; os objetos continuam válidos como nomes, mas o conteúdo vira lixo; têm de ser destruídos; não há pergunta por recurso | https://docs.vulkan.org/spec/latest/chapters/devsandqueues.html |
| NVIDIA, `NV_robustness_video_memory_purge` (situação: em produção) | no Linux, a suspensão, a troca de terminal e a troca de modo podem apagar a memória de vídeo; o programa sabe pelo estado de reinício do contexto; refaz os buffers e as texturas ligadas a alvos de desenho | https://registry.khronos.org/OpenGL/extensions/NV/NV_robustness_video_memory_purge.txt |
| bgfx, referência da interface | menciona que a perda do dispositivo é informada como fatal ao retorno de chamada do programa; a seção não foi lida (página cortada); nenhuma pergunta por textura na parte lida | https://bkaradzic.github.io/bgfx/bgfx.html |
| Direct3D 9, gerenciamento de recursos | lida pelo CTO na ordem, **não reaberta por mim**: o lugar gerenciado guarda cópia e restaura; o lugar padrão precisa ser recriado | https://learn.microsoft.com/en-us/windows/win32/direct3d9/managing-resources |

---

## Anexo C: referências internas (para os agentes; não é texto para o líder)

**Mapa das decisões:** decisão 1 = D-WP1-0265; decisão 2 = D-WP1-0266; decisão 3 = D-WP1-0267. A frente da perda de contexto = `GL-CONTEXT-LOST` (W9-H, ⏳), decidida junto com `CONNLOST-ERROR-CODE-PRE1`. A linha da tabela desta fatia = `R2D-TEXTURE-CARD-STATE`, e a irmã = `R2D-TEXTURE-KEPT-BYTES`.

**Fatos da árvore** (HEAD `ed0162d1`, ramo `onda-wpng1-png`):

- Contrato de `update_texture()`: `include/glintfx/draw2d/renderer_2d.hpp:457-530`. As recusas da placa estão nas linhas 473-478, o estado depois delas nas linhas 479-489, e a cópia guardada nas linhas 500-506.
- "Não promete sobreviver à perda do contexto": `renderer_2d.hpp:104-106`.
- Handle público: `include/glintfx/draw2d/texture_2d.hpp`, com `is_open()`, `width()` e `height()`. A textura não sobrevive ao desenhador (comentário LIFETIME).
- Campo da cópia guardada: `src/draw2d/texture_2d_impl.hpp`, em `kept` e `updatable`.
- Forma guardada: `src/draw2d/pixel_premultiply.hpp`, linhas 14-17: cor = encode(linear × alpha), alfa cru.
- Formatos públicos: `include/glintfx/core/image_view.hpp:36-54`. O `rgba8_srgb_premultiplied` multiplica na codificação sRGB e não descreve a forma guardada.
- Fórmula da memória: `include/glintfx/draw2d/texture_2d_desc.hpp:63-83`.
- Atlas: `include/glintfx/draw2d/texture_atlas.hpp:94-97` (célula devolvida após escrita recusada, conteúdo indefinido) e `:190` (`texture()` devolve `const gltfx_texture_2d &`). Por isso um método `const` no handle fica alcançável pelo atlas.
- Origem da D-W8-384 e da `KEPT-BYTES` como contagem: `.trabalho/cto-w8/ordem-t3-fix1.md:65` (opção 3, comparada a `calcTextureSize` do bgfx e a `Image.get_data_size()` do Godot, com teste contra a alocação real).
- Origem da `CARD-STATE` (e2 consulta, e3 ressincronizar a partir do bloco guardado): `ordem-t3-fix1.md:38`.
- Texto da INBOX: `git show 498be798 -- TODO.md`.
- Resposta do líder de 22/10: `DECISOES_AUTONOMAS.md:10506`. A pergunta que ele viu não foi achada em `.trabalho/`.

**Leis aplicadas:**

- **GL-27:** fato separado de inferência, e o corte da opção (A) da decisão 1 tem fonte citada.
- **GL-29:** licenças conferidas antes de ler código ou comentário de código: libGDX Apache-2.0 e LÖVE zlib (conferido, mas nenhum código do LÖVE foi lido). SDL é zlib, já liberado na lei. Nada foi copiado, nada foi clonado. As outras fontes são documentação ou discussão, não código.
- **GL-41:** o corpo explica pelo efeito.
- **GL-43:** a busca incluiu o SDL3. O RmlUi não se aplica: não há textura na placa no domínio dele, e a busca nele não foi feita, o que fica declarado.
- **GL-40:** a varredura de nomes contou zero, e o controle positivo provou que ela morde.
- **GL-10:** as opções vão ao líder com a recomendada primeiro. O main converte em `AskUserQuestion`.

**Buscas que não acharam nada (GL-43):**

- "raylib android textures lost after resume context issue";
- "raylib github issue android app resume black screen textures OpenGL context lost";
- "godot textures black after android resume context lost issue github godotengine";
- "bgfx device lost reset textures recreate issue github bkaradzic";
- "sokol_gfx context lost webgl restore resources issue floooh";
- "love2d Canvas contents lost setMode android resume issue github love2d/love";
- "SDL3 SDL_EVENT_RENDER_DEVICE_LOST github issue device removed cannot recover textures";
- "glTexSubImage2D GL_OUT_OF_MEMORY partial texture update failed which region corrupted how to detect": só manual e a queixa da falta de memória frequente, que não conta.

**Conferência de nomes (R6)**, só Linux, cabeçalhos de `/usr/include` desta máquina (15.117 arquivos). Cada nome candidato teve zero `#define`:

- `card_state`, `card_report`, `matches`, `rectangle_unspecified`, `must_remake`, `nothing_to_resend`, `resend_rectangle`, `make_again`, `kept_bytes`, `no_refused_write`, `state`.

O controle positivo, com a mesma busca, achou `major` 1, `minor` 1 e `errno` 2. A metade Windows (`windows.h`) não foi conferida. Nenhum dos nomes está nas listas da R6 (macros do Windows, glibc e gawk, e nomes da biblioteca padrão).

**Conferência R1 a R11** da variante (B) da decisão 1 e das duas leituras da decisão 3:

- **R1:** a consulta é infalível e devolve um valor, como `width()`. Não há `gltfx_rslt`.
- **R2:** `[[nodiscard]]` por função é aceito em consultas desde a decisão do líder de 22/10, item NODISCARD-R2-PRACTICE.
- **R3:** `noexcept`, sem alocação, lendo um campo. Na variante (B), a correção 2 lê estado do desenhador pela textura e precisa provar que não toca GL nem torna o contexto atual.
- **R4:** valor desconhecido nunca é comportamento indefinido do lado da biblioteca. Do lado do programa, a regra "desconhecido vale como refazer" tem de estar escrita.
- **R5:** nada alocado atravessa a fronteira na consulta nem na contagem. Na leitura (B) da decisão 3, a memória é da biblioteca e emprestada ao programa.
- **R6:** acima.
- **R7 a R10:** não se aplicam (não há vocabulário de erro novo nem retorno de chamada).
- **R11:** não se aplica à consulta. Na leitura (B) da decisão 3, o empréstimo seria no sentido inverso, da biblioteca ao programa, como o da R9, e precisaria de uma regra de validade nova ("até a próxima atualização ou a destruição").
- **GL-19:** a variante (B) congela o leiaute de um tipo público de cinco campos. A leitura (A) da decisão 3 congela só um número.

**Contagem honesta, conferida linha a linha neste documento:**

- 26 páginas de queixa tentadas e 25 lidas (o GTK recusou o acesso): 21 contam (13 inteiras e 8 em parte) e 5 não contam.
- Por pedido, entre as inteiras: consultar 3, ser avisado 2, recuperar 8 (3 + 2 + 8 = 13).
- Por pedido, entre as em parte: consultar 3 (itens 14, 17 e 20), ser avisado 1 (item 15), recuperar 2 (itens 16 e 18), nenhum 2 (itens 19 e 21), somando 8.
- Assunto "escrita recusada": 0 inteiras e 3 em parte, abaixo do piso de 10.
- Assunto "a biblioteca ainda tem os pixels": 5 inteiras (itens 2, 7, 10, 11 e 12) e 2 em parte (itens 16 e 18), abaixo do piso.
- Assunto "perda do contexto": 13 inteiras e 5 em parte, acima do piso, mas é assunto da outra frente.
