# ESCOPO.md — o que o GlintFx É

> **Registro do produto, não da conduta.** `GODS_LAWS.md` continua sendo a autoridade sobre COMO o agente trabalha (agente especialista, TDD, `AskUserQuestion`, portões de qualidade). Este arquivo é a autoridade sobre O QUE o GlintFx É: nome, formato, plataforma, API pública, versão, licenciamento. **Nasceu em 26/08/2026, ordem do líder, verbatim:** *"As god laws são leis minhas para você executar ao fazer o projeto, não decisões sobre o projeto."*
>
> **Proveniência de cada seção:** cada decisão preserva data e citação de origem (número da lei em `GODS_LAWS.md`, ou linha do `TODO.md`, ou arquivo de planejamento) — GL-27 (fato separado de inferência) vale aqui como em qualquer outro documento. Onde este arquivo diz "migrado", a lei de origem em `GODS_LAWS.md` ficou reduzida a um ponteiro.
>
> **Blocos marcados `<!-- DUP-BLOCK:ID:START/END -->` são DUPLICADOS por inteiro** — o texto entre as âncoras é idêntico, byte a byte, ao que está em `GODS_LAWS.md`. Dois motivos de duplicação, distintos e marcados como tal em cada bloco: (a) **decisão do líder** (GL-05 Wayland, GL-07 dependência zero — ele escolheu duplicar em vez de apontar, sabendo que duas cópias divergem se só uma for editada); (b) **dúvida de classificação do orquestrador, NÃO decisão do líder** (GL-06, GL-19, GL-22, GL-26, e a `LEI ZERO`) — a regra aplicada nestes cinco casos foi *"onde houver dúvida genuína, DUPLICA"*, para o líder poder desfazer depois sem que nada se perca enquanto isso. `tests/tools/check_dup_laws.py` prova que as duas cópias de cada bloco continuam iguais; se um dia divergirem, o portão reprova.
>
> **Caminhos `/var/tmp/...` neste arquivo** apontam para arquivos de trabalho que não existem mais nesta máquina. Quando o arquivo era a fonte do texto, o texto foi copiado para cá (ver a origem da Decisão de nomes, com a cópia verbatim). Nos demais casos a decisão está aqui, e a análise que a sustentava, não.

---

## §1 — Identidade e distribuição

### O que é o GlintFx

**Origem:** `GODS_LAWS.md` GL-02, 21/08/2026, via `AskUserQuestion`.

O GlintFx é um **framework 2D, não uma biblioteca**: no modelo principal, ele é dono da janela, do contexto gráfico e do laço, e chama o código do consumidor.

**EMENDA de 11/12/2026, decisão do líder por `AskUserQuestion`, verbatim:** *"Trocar, com duas ressalvas (Recomendado)"* (D-WP1-0472). Até essa data o texto dizia "biblioteca/framework reutilizável". As duas ressalvas:

1. **Não é um jogo pronto.** Regra de jogo fica com o consumidor (GL-02).
2. **Quem tem o próprio laço tem a porta avançada:** abrir cada peça e chamar `step()` e `present()`.

"Biblioteca" continua sendo o nome técnico do arquivo compilado (`.so`, `.a`, `.dll`, `.lib`), e é nesse sentido, ou como nome do produto em texto antigo, que as outras leis usam a palavra. Nenhuma outra regra muda. O entregável é a **API pública, os headers e o pacote CMake**. Domínio: framework 2D completo (janela, loop, render2d, input, gamepad, áudio, fonte, asset, math2d); o consumidor escreve só a lógica dele.

### C++23 + CMake

**Origem:** `GODS_LAWS.md` GL-03 (migrada inteira), 21/08/2026, via `AskUserQuestion`.

**C++23 + CMake.** Sem exceção de linguagem sem ordem do líder.

### Cinco plataformas, Fedora 44 primário, CachyOS próprio

**Origem:** `GODS_LAWS.md` GL-04, 21/08/2026, verbatim: *"Fedora, Ubuntu, CachyOs (proprio, nao um arch renomeado), Arch, Windows"* e, no mesmo dia, *"nosso OS principal é o fedora, na versao que eu uso"*.

Cinco alvos originais, **uma entrada distinta na matriz de CI para cada um** (ampliados em 24/09/2026, ver o fim desta subseção). **Fedora 44 é o alvo primário**, por ser o sistema do líder: ⚠️ **O pino foi SOLTO em 27/08/2026, por ordem do líder** (verbatim: *"solte para latest estável"*, e depois *"ponha todos como latest e instale a ferramenta nos que precisarem"*): **todas as imagens da matriz passam a ser `latest`**. **A razão de o pino existir continua valendo** — o alvo primário tem de falhar quando a máquina dele falharia —, e ela **continua satisfeita**: foi medido em 27/08/2026 que `fedora:latest` **é a mesma versão da máquina dele**, com a mesma ferramenta de build na mesma versão. **O que muda é quem acompanha:** antes alguém tinha de subir o número à mão quando ele atualizasse; agora o alvo primário acompanha sozinho. ⚠️ **O risco que isso assume, declarado:** o dia em que o Fedora lançar uma versão nova, o CI passa a testá-la **antes** de a máquina dele subir — e o alvo primário deixa de espelhar a máquina dele naquele intervalo. **Se isso morder, o conserto é voltar a pinar**, e a decisão é dele. **CachyOS não é Arch renomeado** e não é coberto pelo job de Arch: toolchain, flags de otimização, kernel e empacotamento diferem.

⚠️ **Quando cada sistema roda no CI, decisão do líder de 27/12/2026** (verbatim: *"Fedora, CachyOS e Windows (Recomendado)"*)**:** no pedido de fatia rodam Fedora e CachyOS completos, e o Windows só compila. Windows completo, Ubuntu e Arch rodam no envio ao `main` e no pedido que fecha a parte. Os cinco alvos não mudam. Texto em `GODS_LAWS.md`, GL-04.

⚠️ **Teste de janela em contêiner, decisão do líder de 07/11/2026** (verbatim: *"udmabuf no CI (Recommended)"*)**:** a imagem desse teste segue `fedora:latest` e o KWin do repositório do dia, como a matriz, e o contêiner recebe `/dev/udmabuf` e nenhum outro dispositivo. Texto em `GODS_LAWS.md`, GL-04; risco aceito e controles em `docs/adr-udmabuf-no-conteiner-de-teste.md`.

⚠️ **Ampliação de 24/09/2026, ordem do líder:** *"varra também os mesmos SO que ela varre, junto com os que ja varremos"* ("ela" = o projeto astrometrica). Depois de o main argumentar contra (compilador abaixo do piso de C++23 em Rocky 9, Debian 12 e bases Ubuntu 22.04; Wayland/KWin antigos; custo por fatia com ~14 sistemas), o líder escolheu por `AskUserQuestion`: ***"Confirmar: suporte pleno nos ~14"***. Os alvos passam a ser os cinco acima **mais** as distros varridas pelo projeto astrometrica, todas com suporte pleno (texto inteiro e regras na GL-04 de `GODS_LAWS.md`; item `PLATFORMS-ASTRO-PARITY`). **Fedora continua sendo o alvo primário.**

⚠️ **Adiamento de 24/12/2026, por volta das 11:58, ordem do líder, por `AskUserQuestion`, verbatim:** *"Depois da 1.0 (Recomendado)"*. A ampliação acima fica para depois da 1.0, e **a 1.0 sai com os sistemas de hoje**, os cinco que têm trabalho próprio no CI em 24/12/2026 e os mesmos de 21/08/2026: Fedora (alvo primário), Ubuntu, Arch, CachyOS e Windows. Cada distro da ampliação entra depois da 1.0, com o trabalho próprio verde que a ampliação já exige (texto inteiro e regras na GL-04 de `GODS_LAWS.md`; item `PLATFORMS-ASTRO-PARITY`).

### Wayland puro, sem X11 (decisão do líder de duplicar)

**Origem:** `GODS_LAWS.md` GL-05, 21/08/2026. Duplicada por DECISÃO EXPLÍCITA do líder (não dúvida do orquestrador) — a opção apresentada a ele dizia que duas cópias divergem se só uma for editada, e ele escolheu duplicar mesmo assim.

<!-- DUP-BLOCK:L05-WAYLAND:START -->

**Data:** 21/08/2026, verbatim: *"no linux, usaremos apenas camada wayland, sem x11"*.

Sem backend X11, sem fallback por XWayland, sem Xlib, XCB, XTest ou framebuffer X11 no repositório, nem em produção nem em teste. Usuário em sessão X11 **não é público alvo**, por desenho.

**Aplicação:** exemplo de internet que usa X11 não serve aqui, nem "só para o teste". Se a única forma conhecida de fazer algo é X11, isso é assunto para o líder, não contorno.

<!-- DUP-BLOCK:L05-WAYLAND:END -->

### Dependência zero (decisão do líder de duplicar)

**Origem:** `GODS_LAWS.md` GL-07, 21/08/2026. Duplicada por DECISÃO EXPLÍCITA do líder, mesmo caso de GL-05 acima.

<!-- DUP-BLOCK:L07-DEPZERO:START -->

**Data:** 21/08/2026, via `AskUserQuestion`.

**Zero dependência além da biblioteca padrão de C++23 e das APIs do sistema operacional.** Sem gerenciador de pacote de terceiros, sem `FetchContent` de biblioteca externa, sem vendorizar.

Fronteira registrada: `libwayland-client` conta como API do sistema (mesma categoria de Win32); `libxkbcommon` **não** conta (ver GL-06). Mudança nessa fronteira é do líder.

**Aplicação:** decode de imagem, rasterização de fonte, loader de GL, mixagem de áudio e decode de gamepad são escritos em casa. Ao topar com uma lacuna, **pare e pergunte**; não improvise dependência "só por enquanto".


**EXCEÇÃO Nº 1, aberta pelo líder em 26/08/2026 — o registro do OpenGL (`gl.xml`, Khronos Group).** Verbatim dele, escolhendo entre três saídas apresentadas: *"opcao A"*.

**O que entra, e o escopo é ESTREITO de propósito:** **um arquivo de DADO, lido em tempo de build por script nosso, nunca linkado ao binário.** Dele saem as ~341 declarações de função do OpenGL 3.3 core (número medido, não estimado). **Não é biblioteca, não é código de terceiro executando dentro do nosso, e a exceção não se estende a mais nada.**

**Por que precisou de exceção, e o precedente do Wayland NÃO se aplica:** o `xdg-shell.xml` **vem instalado com o sistema**, então nós o lemos de onde ele já está e **não redistribuímos nada**. O registro do OpenGL **não existe em pacote de nenhuma das cinco plataformas** — medido em 26/08/2026. Redistribuir é o que cria obrigação, e é exatamente essa a diferença entre os dois casos.

**As três saídas que o líder pesou:** (a) vendorizar o arquivo e gerar por máquina; (b) transcrever as 341 assinaturas à mão, sem exceção à lei, ao custo de erro humano que **só aparece como travamento em tempo de execução**; (c) ler o cabeçalho já instalado no Linux, que **não existe no Windows** e deixaria dois mecanismos para manter. Escolheu (a): a única que serve as cinco plataformas **e** gera mecanicamente.

**Parecer do CLO, verificado na fonte em 26/08/2026 — sem impedimento:** `SPDX-License-Identifier: Apache-2.0`, confirmado no cabeçalho do arquivo oficial. Compatível com AGPL-3.0 por **mecanismo duplo**, qualquer um bastando: a FSF declara a Apache-2.0 compatível com a GPLv3, e as obrigações dela cabem inteiras na §7 da AGPLv3; além disso, arquivo de dado de entrada de build configura **agregação** (§5), que não dispara copyleft. **O repositório do Khronos não tem `NOTICE`**, então a obrigação §4d não existe aqui — registrado para ninguém inventar um nem travar a fatia procurando o que não há.

**As quatro obrigações, que são pré-condição da implementação:** (1) o texto integral da Apache-2.0 entra junto do arquivo — **o `LICENSE` da raiz NÃO é tocado, continua AGPL-3.0 puro**; (2) o cabeçalho de copyright do arquivo fica **intacto**, nunca "limpo"; (3) o arquivo entra **verbatim, byte a byte**, e não se modifica — o que elimina por construção a obrigação de marcar modificação; (4) morada em `third_party/khronos/`, com proveniência escrita: URL, commit de origem, data e `sha256`.

⚠️ **A pergunta que mais preocupava, e a resposta:** a saída gerada **não contamina nada**. Não muda a licença da biblioteca, não põe obrigação no consumidor, não exige licenciamento duplo. **O fato que mais ajuda aqui é do próprio Khronos:** o cabeçalho que **eles** geram a partir do mesmo `gl.xml` sai rotulado **MIT** — licença diferente e mais permissiva que a do insumo. Quem detém o copyright do registro não trata a saída como algemada a ele. Ainda assim, pela postura conservadora e ao custo de três linhas, cada arquivo gerado leva no topo: que é gerado em build, a atribuição ao Khronos com o identificador da licença, e que o **gerador** é nosso.

**Onde a análise do CLO para, dito por ele:** orientação técnica, não parecer vinculante. Advogado seria necessário para **afirmar juridicamente que a saída gerada está livre de obrigação** — a questão de derivação de API não é assentada —, para licenciamento comercial duplo da biblioteca, ou para disputa de marca. **A recomendação contorna a questão em aberto; não a resolve.**

**ESCLARECIMENTO DE FRONTEIRA, 28/08/2026 — ferramenta de build NÃO é dependência, e `python3` entra nessa categoria.** Decisão do líder via `AskUserQuestion`, ao autorizar o portão que faz esta lei valer sozinha: *"Sim, Python como ferramenta de construção"*.

**A fronteira que isto fixa:** o que **entra no artefato entregue** é dependência e está proibido; o que **só ajuda a construir ou a verificar, e nunca é linkado**, não é — mesma categoria em que `pkg-config`, `wayland-scanner`, CMake, Ninja e `ctest` já viviam sem ninguém questionar. `python3` é ferramenta de construção e verificação, instalada explicitamente no preparo de cada ambiente (o próprio CI já a instala; a frase antiga, "instalado de fábrica nos cinco alvos", foi corrigida pelo líder em 24/09/2026 depois de o CTO medir que não valia), e não toca o binário.

**Por que a pergunta chegou a ele em vez de o agente decidir:** seria o **primeiro arquivo Python do projeto** (medido: zero arquivos `.py` rastreados, zero menção a Python no fluxo de CI e nos 23 portões), então é precedente de casa, não só aplicação de regra existente.

**O que a alternativa custava, medido e não estimado:** ler o registro do CMake com a própria linguagem de script dele **perdia 94% dos eventos em silêncio**, por semântica de lista — a forma exata do defeito que a GL-40 existe para proibir. A escolha foi por medição, não por gosto.

⚠️ **Isto NÃO abre a porta para biblioteca de terceiro em Python.** A autorização é para a linguagem como ferramenta, com biblioteca padrão apenas. Trazer pacote de terceiro em Python é dependência como qualquer outra, e continua sendo decisão do líder.

<!-- DUP-BLOCK:L07-DEPZERO:END -->

### Público, AGPL-3.0 ou posterior, com a permissão da Steam

**Origem:** `GODS_LAWS.md` GL-08, 21/08/2026, via `AskUserQuestion`.

Repositório **público no GitHub, licença AGPL-3.0**.

**Alinhado em 23/12/2026, decisão do líder por `AskUserQuestion`, verbatim *"Confirmar 'ou posterior'"*:** a licença é a AGPL-3.0 **ou posterior** (`AGPL-3.0-or-later`), que é o que todo arquivo, o README e o portão de licença já dizem e o que saiu em toda versão marcada. Quem recebe o framework pode optar por uma versão futura da licença. A frase acima, "licença AGPL-3.0", é o verbatim de 21/08/2026 e se lê assim. Não é aconselhamento jurídico.

**Confirmação do líder, 24/12/2026, ~20:19, por AskUserQuestion, verbatim *"No framework todo"***: a permissão adicional §7 do AGPL (para ligar ao kit Steamworks) vale para o framework inteiro. A ordem anterior, de ~20:19, que a limitava ao programa da Steam, fica substituída. O líder foi avisado de que a permissão muda a lei de publicação (GL-08), desfaz o "Basta o que já dá" de 23/12 e não se recolhe depois de publicada. 

**Decisão única da licença, 25/12/2026, hora do `date` (00:09), verbatim do líder: "A decisão é só uma! Framework inteiro, agpl 3.0 ou superior com permissão do steam"**: o framework inteiro é AGPL-3.0 ou posterior (`AGPL-3.0-or-later`), com a permissão adicional da Steam, que vale para o framework todo. Esta é a regra única em vigor, e prevalece sobre as frases antigas sobre licença, inclusive as de limite por versão, que são fato sobre versões já publicadas e não uma segunda decisão. 
**Versões já publicadas (fato, não decisão):** a permissão da Steam não está nas versões já publicadas que não trazem o arquivo com o texto da permissão. Por isso, as versões com o arquivo a recebem, e as marcas até v0.15.0.0 não a recebem. Registro em `docs/decisions/decisoes-autonomas-2026-12.md`, e em `LICENCA-TEXTO-PUBLICO`.

### LEI ZERO — projeto para distribuição

**Origem:** `GODS_LAWS.md`, blocos-âncora fora da numeração das 40 leis, 21/08/2026. Duplicada por dúvida de classificação (candidatura levantada em 26/08/2026, não decisão explícita do líder — ver `/var/tmp/glintfx-plan/separacao-leis-escopo.md` §6).

<!-- DUP-BLOCK:LEI-ZERO:START -->

> **LEI ZERO, ACIMA DE TODAS: PROJETO PARA DISTRIBUIÇÃO.** O GlintFx é framework 2D público, não biblioteca, sob AGPL-3.0 ou posterior (`AGPL-3.0-or-later`), com permissão adicional §7 para o kit Steamworks no framework inteiro (`STEAMWORKS-EXCEPTION.md`), consumido por gente que não conhecemos, em cinco plataformas. **Nunca raciocine como se houvesse um consumidor único.** Ordem do líder em 21/08/2026, verbatim: *"onde está escrito que o consumidor é único? o projeto é para distribuir"*. Qualquer análise, corte de escopo, priorização ou decisão de API que se apoie na premissa de consumidor único está **errada por construção** e deve ser refeita.
> **Alinhamento de 24/12/2026, ~20:15 a 20:19, ordens do líder via coordenação, por `AskUserQuestion`, verbatim *"Alinhar (Recomendado)"*:** o texto de regra passa a dizer AGPL-3.0 ou posterior (`AGPL-3.0-or-later`). O `LICENSE` da raiz não é tocado e continua só com o texto da AGPL; a permissão da Steam, que vale para o framework inteiro (GL-08), fica à parte, no `STEAMWORKS-EXCEPTION.md`; e os verbatim antigos ficam como estão. 

<!-- DUP-BLOCK:LEI-ZERO:END -->

---

## §2 — Erro e API pública

### Nenhuma exceção cruza a API pública

**Origem:** `GODS_LAWS.md` GL-22 (duplicada por dúvida de classificação, não decisão do líder).

<!-- DUP-BLOCK:L22-NOEXCEPT:START -->

**Data:** 21/08/2026, decisão do líder.

**Nenhuma exceção cruza a API pública.** Internamente exceção é permitida; na fronteira pública o erro sai como `std::expected` ou código de erro.

**Por quê, e o motivo é de ABI, não de gosto:** a biblioteca é compartilhada por padrão (GL-19). Exceção atravessando `.so` exige RTTI compatível entre a lib e o consumidor, e quebra quando os dois foram compilados por compiladores ou bibliotecas padrão diferentes.

Continua valendo do `CONTRACT.md` §6.4: erro nunca é engolido em silêncio, sempre propagado ao chamador, e exceção não serve de fluxo de controle.

<!-- DUP-BLOCK:L22-NOEXCEPT:END -->

### Camadas, porta em compile-time, superfície pública opaca

**Origem:** `GODS_LAWS.md` GL-19 (duplicada por dúvida de classificação, não decisão do líder — a promessa de opacidade da API é fato de produto, mas a arquitetura em camadas é conduta; não separei os dois com confiança, então duplicou inteira).

<!-- DUP-BLOCK:L19-OPAQUE:START -->

**Data:** 21/08/2026, decisão do líder após comparação de alternativas.

A arquitetura do GlintFx tem **três compromissos**, e nenhum deles é negociável por agente.

**1. Camadas são a espinha.** Núcleo puro (math2d, geometria, tempo, tipos) não conhece o sistema operacional. **Uma única camada toca o SO**: nela vivem Wayland, GL, áudio, gamepad e arquivo. Cada camada depende só das de baixo, nunca o contrário, e **um gate de CI reprova a violação** em vez de confiar na disciplina de quem escreve.

**2. Porta é `concept` de C++23, resolvida em compile-time.** A fronteira de plataforma é modelada como porta com adaptador por sistema, mas **sem despacho virtual no caminho quente**: o adaptador é escolhido na compilação. Teste substitui o adaptador por um falso, que é o benefício real que se queria da inversão de dependência. Nada de `virtual` por frame ou por draw.

**3. A superfície pública é opaca.** A biblioteca é compartilhada por padrão, então **toda classe pública com layout visível ou método virtual vira contrato de ABI**. A API pública expõe handle opaco ou PIMPL. Reescrever o interior não pode quebrar consumidor.

**Alcance da opacidade, confirmado pelo líder em 21/08/2026:** vale para **handle e subsistema com estado**. **Não** vale para *value type* do núcleo (`version`, `vec2`, `rect` e afins), onde o **layout estável é o próprio contrato**: esconder value type custaria alocação e indireção em caminho quente, e a lei já põe "tipos" dentro do núcleo puro. Value type do núcleo é visível, e mudá-lo é mudança de ABI assumida, sinalizada pela versão.

**Sobre hexagonal, para encerrar a dúvida:** o vocabulário de portas e adaptadores está adotado; a obrigação de interface virtual em runtime **não** está. Hexagonal clássico existe para proteger regra de negócio, que um framework 2D não tem, e cobra despacho virtual justamente onde este projeto não pode pagar.

**Aplicação:** assunto novo nasce em módulo estreito próprio, com fronteira declarada (ver GL-17), e nunca é acrescentado a um tipo existente porque "cabia lá". Ao propor `virtual` em tipo público, pare e justifique contra este item; na dúvida, pergunte ao líder.

### A atomização (GL-17) continua valendo, e esta arquitetura tem três armadilhas contra ela

Cada uma destas é **achado de revisão**, não questão de gosto:

1. **Handle opaco que vira dono de tudo.** O risco do PIMPL é a fachada que acumula: um `Context` com oitenta métodos é monolito com outro nome. **Um handle por assunto** (janela, render, input, áudio), cada método sendo **um átomo** que encaminha para **um** átomo do interior. Fachada que encaminha não é licença para fachada que decide.
2. **Porta gorda.** Um `concept` que exige vinte operações é interface inchada, com o mesmo defeito que o hexagonal clássico teria. **Concepts pequenos, compostos**: quem só precisa desenhar não deve satisfazer o requisito de áudio.
3. **`#ifdef` dentro de função.** Adaptador escolhido em compile-time significa **um arquivo por plataforma, selecionado pelo CMake**, não bloco de pré-processador dentro do corpo da função. `#ifdef` picotando uma função é monolito montado pelo pré-processador, e some da leitura de quem revisa.

Dito de forma direta: a arquitetura **reforça** a GL-17 (camada e módulo estreito são atomização em escala maior), desde que estas três armadilhas sejam tratadas como violação.

<!-- DUP-BLOCK:L19-OPAQUE:END -->

### `gltfx_err` / `gltfx_rslt` — as decisões do CORE-ERROR

**Origem:** `TODO.md`, linha `CORE-ERROR` (W2), 25/08/2026, `AskUserQuestion`. **Movida daquela linha em 26/08/2026** — a linha do `TODO.md` é reescrita a cada fatia (vinte linhas mudaram só em 26/08) e não é lar seguro para decisão permanente; este é o lar canônico.

**Nomes públicos, verbatim do líder:** `glintfx::gltfx_err` e `glintfx::gltfx_rslt` — prefixo curto dentro do espaço de nome, escolhidos por ele depois do CTO levantar que prefixar dentro do namespace produziria o nome repetido.

**As quatro decisões do líder:**

1. **Falta de memória é traduzida em código e devolvida — a lib NUNCA aborta o processo do consumidor**, porque motor interno de estúdio pode abortar mas biblioteca pública de consumidor desconhecido não tem o direito de matar processo alheio, que pode ser um editor com trabalho não salvo.
2. **Lista de códigos append-only** — publicado nunca muda de valor nem some, código novo é compatível e sobe `B`, renumerar sobe `A`.
3. e 4. **Os nomes públicos** `glintfx::gltfx_err` e `glintfx::gltfx_rslt` (citados acima).

**Dois consertos pós-revisão, decisão do líder:**

- **Guarda de precondição em depuração:** ler o valor errado passa a **parar citando o que o consumidor fez**, em vez de falha de memória confusa no código dele; em produção, custo zero.
- **Troca do armazenamento de `gltfx_rslt<void>`** para espelhar o molde primário (`std::variant`, não `std::optional`), decisão do líder recomendada pelo CTO — motivada por um achado real: lida indevidamente em produção, a forma antiga **não travava**, devolvia um erro fabricado a partir de memória não inicializada, e se copiado/destruído o ponteiro fantasma podia corromper a memória.

### Formatação de erro: vocabulário de token, nunca frase; sem catálogo de mensagem

**Origem:** `docs/api-conventions.md`, regra R7 (não movida do arquivo-fonte; o gabarito de revisão de API continua lá; esta seção é a cópia canônica da decisão, não o único lugar onde ela existe).

`gltfx_err_fields()` devolve pares `(name, value)` — `name` sempre um identificador estável, nunca uma frase. Campo ausente é **omitido** do resultado, nunca presente com valor vazio ou zero. `glintfx` **nunca** embarca um catálogo de mensagens em nenhuma língua, em nenhuma fatia futura — o consumidor lê os tokens e monta a mensagem no idioma dele. **Decisão do líder, permanente**, motivada pela base de consumidores aberta e desconhecida (LEI ZERO): a lib escolher a frase seria escolher o idioma do consumidor, o que só acerta por acidente.

---

### As 6 decisões de 26/08/2026 sobre o tipo de cor (`CORE-COLOR`) — porta de mão única

Por `AskUserQuestion` (GL-10), com as opções escritas pelo CTO em `/var/tmp/glintfx-plan/core-color-opcoes.md` e os fatos verificados por ele na documentação pública dos padrões (seções citadas, não de memória).

| # | Decisão | Régua da GL-26 |
|---|---|---|
| 40 | **Quatro números decimais de 32 bits, 16 bytes.** Não inteiros pequenos de 4 bytes. | congela `A` (binário) |
| 41 | **A transparência fica DENTRO do tipo.** | congela `A` (binário) |
| 42 | **Os números representam LUZ FÍSICA** (escala linear), não o valor codificado que a tela recebe. | ⚠️ **a mais perigosa** |
| 43 | **Nome público: `gltfx_rgba`.** | congela `A` (recompilação) |
| 44 | **Alfa cru, não pré-multiplicado**, como o padrão faz. | muda folha já escrita |
| 45 | **Só as conversões mínimas congelam:** ida e volta com o formato de 8 bits da tela, mais o auxiliar de multiplicação pela transparência. | fronteira mínima |

**O argumento que decidiu, e é o mais importante de registrar:** com quatro números pequenos, **o branco é teto absoluto** — somar duas luzes brancas dá branco, e a conta para no limite. Mas o **brilho intenso** (decisão 26) e a **soma de luz** (decisão 27), que o líder comprou nesta mesma sessão, precisam de valores **acima do branco**: é assim que uma luz forte estoura e vaza para fora do objeto. E o **`oklch()`** (decisões 7 e 8) descreve cores que a tela não mostra, trazidas ao alcance só na hora de pintar; com inteiros pequenos elas seriam **amputadas no nascimento**, antes de qualquer conta.

**Ou seja: a opção barata era cara exatamente onde o líder já tinha investido.** Custo de errar estrutural, não linear.

⚠️ **Por que a decisão 42 é a mais perigosa das seis:** trocar a escala depois **quebra a cor na tela de todo consumidor SEM quebrar compilação nenhuma**. Nada acusa, nada falha, e o desenho fica errado. Por isso o significado dos números vai **escrito no cabeçalho** e provado por teste de ida e volta com valores fixados, não deixado como convenção implícita.

**Fatos verificados na fonte pelo CTO em 26/08/2026** (GL-27, com a seção citada): o padrão de cor guarda alfa **cru** e pré-multiplica só durante a interpolação, desfazendo ao final; somar luz de forma fisicamente correta exige espaço **linear em intensidade**; e o `oklch()` tem chroma teoricamente ilimitado, expressando cores **fora do alcance da tela**.

**Descartada com razão registrada:** números decimais de 16 bits. O fornecimento deles no padrão da linguagem é **condicional**, e o projeto não controla isso nas cinco plataformas da GL-04.

### Duas decisões do líder de 27/08/2026 sobre o que o consumidor recebe

**Origem:** decisão dele por `AskUserQuestion`, depois de as duas opções lhe serem explicadas pelo efeito e não pela implementação (GL-41).

#### 1. A leitura de cor entra na API pública COM o diagnóstico rico

**Verbatim da opção que ele escolheu:** *"do jeito rico"*.

Quando a leitura de uma cor falha, o consumidor recebe **em que linha e em que coluna** do arquivo está o problema, e **o que se esperava encontrar ali** — não apenas "deu errado". É isso que permite a quem integra a biblioteca mostrar ao usuário final dele uma mensagem útil em vez de um erro mudo.

**O custo, aceito de olhos abertos:** o consumidor passa a lidar com **duas formas** de receber erro na mesma biblioteca — a rica, na leitura de folha de estilo, e a geral, no resto. A alternativa era um mecanismo só, e ela foi **recusada**, porque caberia a informação de posição num molde que não foi feito para carregá-la, e a posição é justamente o que torna o erro acionável.

**Isto congela na entrada.** Mudar depois quebra quem já escreveu código em cima.

#### 2. Defeito interno NOSSO sai por CANAL SEPARADO

**Verbatim da opção que ele escolheu:** *"canal separado"*.

Quando a biblioteca detecta um bug **dela mesma** no meio de uma leitura — não um erro no arquivo do consumidor —, o aviso **não** sai pelo mesmo canal dos erros de sintaxe. Ele tem caminho próprio.

**O problema que isto resolve, e que motivou a pergunta:** o consumidor foi ensinado, pela filosofia de recuperação que o formato documenta, a ler o canal de sintaxe como *"o arquivo do usuário tem um erro, siga em frente"*. Um defeito nosso saindo por ali faria ele **culpar um arquivo que está correto**, e reportar ao usuário final um erro de sintaxe que não existe.

**O custo, declarado:** é um caminho a mais que o consumidor precisa lembrar de consultar. O líder pesou isso contra o risco de culpa trocada e escolheu a clareza.

⚠️ **Isto REVISA a decisão `D-W3-6`**, tomada em modo autônomo pelo C-level, que tinha escolhido usar o mesmo canal com um identificador que nomeia a biblioteca como culpada. A implementação atual segue aquele desenho e **precisa ser migrada**; o que não se reverte é o comportamento que ela substituiu, que devolvia texto plausível e falso em silêncio.


### Mais duas decisões do líder de 27/08/2026

#### 3. O relógio público é EXATO, com atalho de conveniência ao lado

**Verbatim da opção que ele escolheu:** *"Exato, com atalho"*.

A biblioteca informa o tempo decorrido como **contagem inteira de uma unidade minúscula**, que **nunca acumula erro**, mais uma **conversão pronta para segundos** para quem prefere conforto. A alternativa — segundos com casas decimais direto — foi **recusada**: é mais simples de usar e **acumula desvio ao longo de horas de execução**, que é exatamente o regime de um jogo.

**A razão de produto:** precisão para quem precisa dela, conveniência para quem não precisa, **sem obrigar ninguém a escolher entre as duas**.

#### 4. O carregamento de arquivo NÃO guarda nada para reaproveitar

**Verbatim da opção que ele escolheu:** *"Ratifico, sem guardar"*.

A parte pública de carregamento faz três coisas: lê o arquivo, resolve o caminho, e reporta erro pela via da GL-22. **Não guarda o que já leu.**

**A razão de produto, e é o argumento que decidiu:** escolher **como** guardar seria **impor a nossa política a todo consumidor**, e cada um tem a sua — quem carrega uma vez no início não quer pagar por memória retida, quem recarrega em laço quer. Guardar vira **item próprio** no dia em que existir carga medida que justifique, nunca por especulação.


#### 5. As cinco naturezas de valor e as treze unidades ficam FINAIS

**Verbatim dele:** *"aceito todas"*, depois de pedir para **ver a lista antes** e de ela lhe ser apresentada item a item.

**As cinco naturezas, e elas NUNCA se convertem umas nas outras na leitura:** palavra-chave (incluindo as três universais de herdar, voltar ao valor de fábrica e desfazer); **número puro**, sem unidade, que não é medida de comprimento; **número inteiro**, distinto do número com casas; **comprimento**, que é número com unidade; e **porcentagem**, que **continua sendo porcentagem** e não vira comprimento na leitura.

⚠️ **A separação entre as três primeiras existe porque misturá-las esconde erro:** um lugar que espera contagem receberia um número com casas decimais **calado**.

**As treze unidades:** de tela (`px`, `dp`); relativas à letra (`em`, `rem`, `ex`); relativas à janela (`vw`, `vh`); e físicas (`in`, `cm`, `mm`, `pt`, `pc`), estas presas a uma **razão fixa** de 96 pontos de tela por polegada.

**O que ele decidiu com o fato na mão:** foi-lhe dito, antes da escolha, que **as unidades físicas não medem centímetro de verdade** — ninguém conhece o tamanho real da tela — e que recusá-las deixaria o formato menor e mais honesto ao custo de **rejeitar folhas escritas para o padrão**. **Ele escolheu aceitá-las**, sabendo disso.

#### 6. Os oito fatos que o consumidor responde sobre a árvore dele ficam FINAIS

**Verbatim dele:** *"aceito tudo"*, também depois de pedir para **ver a lista antes**.

**A biblioteca exige do consumidor, e só isto:** o nome do elemento; o identificador único, se houver; a lista de classes; consultar um atributo pelo nome; os cinco estados (mouse em cima, sendo clicado, com foco, com foco por teclado, marcado); quem é o pai; quem é o irmão anterior e o seguinte; quantos filhos tem e qual é o primeiro.

**A biblioteca NÃO exige, porque calcula sozinha:** a posição do elemento entre os irmãos, as contagens, e a posição contando só irmãos do mesmo tipo — tudo isso sai andando pela árvore com o que os três últimos itens já dão.

**O princípio que governa o corte, e é o que torna a lista defensável:** ⚠️ **pede-se ao consumidor apenas o que ninguém além dele pode responder.** Tudo que é derivável fica do nosso lado. É esse princípio, e não a contagem de itens, que deve ser aplicado se algum dia se cogitar mexer nela.

**A ausência deliberada:** a âncora de *"a partir daqui"* numa busca **não entra** no contrato do nó — ela pertence à consulta, não ao elemento.

⚠️ **Este é o único dos contratos que o CONSUMIDOR implementa.** Acrescentar exigência depois quebra todo consumidor que já a implementou, e por isso a lista foi mostrada inteira antes de ser fechada.


#### 7. A exigência mínima da ferramenta de build SOBE, e o leitor caseiro morre

**Verbatim dele:** *"opcao 2 e instala no ubuntu a versao necessaria e deixa a ressalva na documentacao"*. **Decisão de 27/08/2026**, tomada com o custo na mão e depois de uma busca na web feita sob a GL-42 recém-criada.

**O que muda:** a leitura do descritor de empacotamento passa a usar o **mecanismo nativo da própria ferramenta de build**, que já existe pronto e testado por quem a mantém. **O leitor escrito em casa deixa de existir.**

**Por que, e o número que decidiu:** aquele leitor caseiro **falhou CINCO vezes em dois dias**, sempre da mesma família — um pedaço de caminho entrando de alguma fonte sem ser completado. A cada rodada um revisor achava outra ocorrência. **Não é falta de cuidado de quem escreveu: é superfície que não deveria ser nossa.**

**O custo, declarado ANTES da escolha e aceito:** o mecanismo nativo exige versão da ferramenta **mais nova que a nossa exigência de hoje**, e **a versão que o Ubuntu 24.04 entrega de fábrica é exatamente a nossa mínima atual**. Subir **corta o Ubuntu 24.04 de fábrica**, e ele é um dos cinco alvos da GL-04.

**A saída que ele escolheu, e é a parte que evita o abandono do alvo:** ⚠️ **o nosso CI instala a versão necessária no Ubuntu**, e **a ressalva fica ESCRITA na documentação do empacotador** — quem estiver naquele sistema precisa de uma versão mais nova que a de fábrica, e o documento diz isso e diz como obter. **O alvo continua suportado; o que muda é que ele passa a ter um pré-requisito nomeado.**

⚠️ **A regra que fica para casos futuros da mesma forma:** cortar alvo em silêncio é proibido. **Alvo com pré-requisito é aceitável quando o pré-requisito está escrito onde o empacotador lê**, e quando o nosso próprio CI prova que a receita funciona.

#### 8. Caminho RELATIVO vira o caso principal exercitado pelos testes

**Verbatim da opção que ele escolheu:** *"Vire o padrão dos testes"*.

**O fato que decidiu, vindo da documentação oficial:** ela **recomenda caminho relativo em toda parte** e avisa que caminho completo **não funciona** com a opção de instalar num lugar escolhido. ⚠️ **Nós tratávamos relativo como caso de borda — ele é o caso recomendado.** Foi exatamente essa inversão que deixou cinco defeitos passarem: a suíte inteira exercitava o caso raro e nunca o comum.

**A partir de agora:** o caso principal dos testes é o **relativo**; o completo vira o caso extra, testado, mas não o padrão.


#### 9. O custo REAL da decisão 7, medido depois, e a ratificação com ele na mão

**Verbatim dele:** *"Mantenha, com a ressalva ampliada"*. **27/08/2026.**

⚠️ **A decisão 7 foi tomada com informação incompleta, e a falha é minha.** Eu apresentei o custo como *"corta o Ubuntu 24.04 de fábrica"*. **Ao medir, o custo real é muito maior:** a parte do mecanismo nativo de que precisamos só ficou completa numa versão **bem mais nova** do que eu supus.

**O que cada alvo entrega de fábrica, medido:**

| Alvo | Versão de fábrica | Atende a exigência nova? |
|---|---|---|
| **Fedora 44** (primário, o do líder) | 4.3 | **sim — o único** |
| Ubuntu 24.04 | 3.28 | não |
| Debian 12 | 3.25 | não |
| **A máquina de teste do Windows** | 3.31 | **não** |

⚠️ **Ou seja: a exigência só é atendida de fábrica pelo sistema do próprio líder.** Todos os outros, **Windows incluído**, precisam de instalação à mão — e isso significa que hoje **praticamente nenhum consumidor compila o GlintFx com a ferramenta que o sistema dele já tem**.

**Eu levei isso de volta a ele em vez de seguir**, porque decisão tomada com número errado não é decisão tomada. **Ele ratificou com o número certo na mão**, escolhendo manter e **ampliar a ressalva**.

**O que a ratificação obriga:** o documento do empacotador deixa de falar em *"o Ubuntu precisa de um passo extra"* e passa a dizer que **todos os sistemas, menos o Fedora, precisam instalar a ferramenta à mão** — **com a receita de cada um**. A regra da decisão 7 continua valendo e fica ainda mais exigente: **cortar alvo em silêncio é proibido**, e agora são quatro alvos com pré-requisito nomeado em vez de um.

**A prova de que a receita funciona, e não é só texto:** o pipeline inteiro foi rodado dentro de um Ubuntu real — instalar dependências, baixar a ferramenta oficial, configurar, compilar, e a suíte completa — **com todos os testes verdes**. A receita do Windows **não pôde ser provada aqui** (não há máquina Windows), e isso está declarado como tal, não vendido como verificado.

### O gerador de sorteio do núcleo (`core/rng.hpp`) — as decisões do RNG

**Origem:** especificação do líder de 25/09/2026, verbatim em `docs/decisions/decisoes-rng-especificacao-do-lider.md`, e as decisões dele do mesmo dia, 15:55, por `AskUserQuestion`, em `docs/plans/plano-rng.md` §2. Esta seção registra só o que o cabeçalho `include/glintfx/core/rng.hpp` e os de `include/glintfx/core/rng/` mostram hoje.

**O que o módulo é:** geradores pseudoaleatórios para regra de jogo, inteiros em cabeçalho, sem nada a ligar: quem inclui não liga o GlintFx. Não é gerador criptográfico, e não há gerador global nem singleton; cada sistema do jogo tem a própria instância.

**As peças públicas:**

- `gltfx_pcg32` (PCG-XSH-RR 64/32) é o padrão para jogo, RPG, UI, saque e combate. O layout (estado de 64 bits e incremento de 64 bits) e as assinaturas de semear e sortear são o contrato. O layout é travado por `static_assert` de tamanho e alinhamento; as assinaturas não têm trava de compilação. `gltfx_pcg32_seeded(semente, sequência)` é a única forma de semear com a sequência de aquecimento (decisão P1); a struct é um agregado e também pode ser preenchida campo a campo, como faz a restauração de um estado salvo.
- `gltfx_xoshiro256ss` serve para volume: 256 bits de estado e um salto de 2^128 passos (`gltfx_xoshiro256ss_jump`).
- `gltfx_splitmix64` só semeia; `gltfx_seed_derive(pai, id)` dá a semente de cada filho.
- Distribuições próprias, e não as da biblioteca padrão: inteiro abaixo de um limite pelo método de Lemire, sem reduzir a saída do gerador por módulo (decisão P2); float e double unitários pelos bits altos de uma saída; e sorteio de Bernoulli.
- Estado salvo: `to_bytes`/`from_bytes` de cada família, palavra de 64 bits com o byte menos significativo primeiro, em qualquer máquina. O formato e a sequência ficam estáveis enquanto o primeiro número da versão não muda.
- Pré-condição (limite zero, probabilidade NaN ou fora de [0, 1]) é guarda `inline` no cabeçalho, com `assert()` no build de depuração do consumidor (decisão P6).
- 26/12/2026, ordem do líder: o cabeçalho do sorteio fica completo. Toda distribuição existe nos dois geradores, e entram o inteiro entre dois valores, o embaralhar e o índice por pesos (`RNG-DIST-COMPLETE`).

**Determinismo só nos alvos suportados (decisão P3, verbatim: *"Só nos alvos suportados (Recomendado)"*).** O cabeçalho promete a mesma sequência para a mesma semente só nos alvos suportados da GL-04, todos de 64 bits, e declara que os geradores e os sorteios inteiros usam apenas inteiros de largura fixa (`std::uint32_t` e `std::uint64_t`), sem tipo de 128 bits nem ramo por compilador. Não promete alvo de 32 bits.

**Duas formas e congelamento, decididos pelo líder em 25/12/2026, 07:11, por `AskUserQuestion`** (hora da resposta no transcript da sessão). À pergunta sobre o sorteio vir também compilado no framework, depois de a versão 0.15 e a resposta ao GusWorld prometerem que quem só inclui o cabeçalho não liga nada, ele escolheu, verbatim, *"As duas formas (Recomendado)"*: a forma só de cabeçalho continua, e a compilada vem ao lado, com o custo de manter e provar as duas em cada sistema (`RNG-COMPILED-FN`). Na mesma resposta, sobre as funções e o formato do estado dos três geradores, publicados na 0.15 antes de a revisão fechar, verbatim *"Congelar (Recomendado)"*: o que saiu vira contrato, com os nomes de hoje, e o texto do que não muda passa a citar os três geradores (`RNG-API-REVIEW`).


## §3 — Versionamento e ABI

### Versão `vA.B.C.D`, `SOVERSION`, e o terceiro contrato (DADO)

**Origem:** `GODS_LAWS.md` GL-26 (duplicada por dúvida de classificação, não decisão do líder — a tabela A/B/C/D é contrato de produto, mas o "quando taggear" é protocolo de release já espelhado em GL-11/GL-18; não separei os dois com confiança).

<!-- DUP-BLOCK:L26-VERSION:START -->

**Data:** 21/08/2026, decisão do líder.

**A versão do GlintFx tem quatro componentes, e a tag é `vA.B.C.D`.** Isto é escolha do líder e **substitui** o SemVer de três números.

| Componente | Sobe quando |
|---|---|
| **A** | quebra de API: código de consumidor que compilava deixa de compilar; e, depois da 1.0, também quebra só de binário: o jogo já compilado deixa de funcionar com o framework novo, mesmo que o código dele continue compilando (decisão do líder de 23/12/2026, verbatim *"O primeiro, depois da 1.0"*; texto confirmado no mesmo dia, verbatim *"Confirmo as três (Recomendado)"*) |
| **B** | recurso novo, compatível para trás |
| **C** | correção, sem recurso novo e sem quebra |
| **D** | build ou revisão de empacotamento, **sem mudança de código** |

**`SOVERSION` acompanha o `A`.** É o único número que o consumidor precisa ler para saber que o binário dele quebrou. No CMake, `project(... VERSION A.B.C.D)` usa os quatro (o quarto é o `TWEAK`), e a versão atual `0.1.0` passa a ser **`0.1.0.0`**.

**Antes da 1.0: `SOVERSION 0` e nada de estabilidade prometida.** O zero em `libglintfx.so.0` é a convenção Unix que avisa "a ABI pode quebrar a qualquer momento", e é o que permite romper à vontade até a 1.0 **sem enganar ninguém**. Depois da 1.0, a regra da tabela passa a valer integralmente.

**Aplicação:** `write_basic_package_version_file` precisa de política coerente com esta tabela. Antes da 1.0, `SameMinorVersion` é o correto, porque `B` é onde a quebra mora enquanto `A` é zero. **Ao chegar na 1.0, isso muda para `SameMajorVersion`** e a mudança não pode ser esquecida.

### O terceiro contrato: DADO

Acrescentado em 21/08/2026, depois que o CTO achou um furo real nesta lei ao desenhar o formato de arquivo de mapa (GL-30).

Esta lei nasceu cobrindo **dois** contratos: **API** (código que compilava deixa de compilar) e **ABI** (binário incompatível). O **formato de arquivo é um terceiro**, e é o mais grave dos três: um `.so` incompatível manda o consumidor **recompilar**, mas **um arquivo salvo não se recompila**. Ele é dado do usuário final de quem consome a biblioteca, e ninguém o conserta com um rebuild.

**Política decidida pelo líder:**

- **Quebrar formato sobe o `A`**, do mesmo jeito que quebra de API, **e o leitor novo continua lendo os formatos antigos**. Ou seja: a lib nunca abandona um arquivo que ela mesma gravou.
- **Acréscimo compatível sobe o `B`**, com o número menor do formato incrementado.
- **Antes da 1.0**, o formato declara **versão zero, sem promessa**, espelhando honestamente o que o `SOVERSION 0` já faz com o binário.

**Aplicação:** todo formato de arquivo que a lib publicar segue esta política, não só o de mapa. Revisão de porta de mão única sobre formato de arquivo usa **lente de dado persistido**, que é diferente da lente de ABI: a pergunta não é "quem recompila", é **"quem perde o arquivo"**.

Tag e release continuam exigindo **aval explícito do líder no contexto** (GL-11): esta lei fixa o formato, não autoriza taggear.

**EMENDA de 01/01/2027, ordem do líder, por volta das 22:2x: autorização permanente para a marca de versão.** Esta emenda **excetua a frase acima e a GL-11 só quanto à marca de versão**: o agente principal pode criar e enviar a marca `vA.B.C.D` nos casos abaixo sem pedir aval a cada vez. Publicar página de lançamento continua exigindo aval, e o resto desta lei segue como está. Falas do líder, verbatim:

- Ordem de 01/01/2027: *"Autorizo numerar as tags dentro das regras, exceto o primeiro número"*.
- Resposta por `AskUserQuestion` sobre o alcance, depois de o agente ter registrado o argumento contrário (marca publicada é presa por quem usa o framework e não se desfaz sem quebrar essa pessoa): *"Escolher e também marcar"*.
- Resposta por `AskUserQuestion` sobre o texto abaixo: *"Confirmo o texto (Recomendado)"*.

**Texto confirmado pelo líder** (LEI DAS LEIS): Autorização permanente de 01/01/2027, do líder: o agente principal pode escolher o número, criar e enviar a marca de versão vA.B.C.D, sem pedir a cada vez, quando houver no tronco novidade (sobe B), correção (sobe C) ou revisão de empacotamento sem mudança de código (sobe D), com o CI do commit exato verde (GL-50). O primeiro número (A) continua só do líder. Publicar página de lançamento continua exigindo aval. Cada marca é avisada ao líder no mesmo turno e ao Gus Dragon (GL-37).

<!-- DUP-BLOCK:L26-VERSION:END -->

### O quarto campo do `struct version`: `tweak_version`

**Origem:** `TODO.md`, linha `VER-4C` (W1), 22/08/2026, decisão do líder. **Movida em 26/08/2026.**

O value type `glintfx::version` ganha o **quarto campo** (`tweak_version`), para struct e string dizerem a mesma coisa — reabriu a porta de mão única do `HDR-HYGIENE` uma única vez, com revisão de API dedicada, na janela barata (pré-1.0, `SOVERSION` 0, sem consumidor externo). O campo entra **no fim**, sem reordenar os três existentes.

### O portão que amarra a etiqueta à versão declarada (`VERSION-TAG-SYNC`)

**Origem:** `TODO.md` 5.33 (WM1). **Decisão do líder confirmada por `AskUserQuestion`, `19/09/26 - 13:11:36`: "IGUALDADE NOS QUATRO NUMEROS".** Não é decisão nova — é a leitura direta da tabela A/B/C/D acima, aplicada ao formato de etiqueta `vA.B.C.D` que já é regra desde 21/08/2026.

**O defeito que motivou o portão, medido, não hipotético:** em 10/09/2026 `CMakeLists.txt` ainda declarava `0.3.0.0` com **sete etiquetas já publicadas em cima** (`v0.3.1.0` até `v0.3.7.0`) — o pacote CMake e o `.pc` que o consumidor lê anunciavam um número que não era o que ele tinha em mãos. Nenhum portão via a etiqueta; `version_test` só prova `header == macros == string em runtime`, nunca a etiqueta git.

**A regra, escrita por extenso** (implementada em `tests/tools/check_version_matches_tag.py`, `version_matches_tag_test`/`_selftest`):

- **`HEAD` carrega uma etiqueta `vA.B.C.D`:** a versão declarada tem de ser **igual, nos quatro componentes**. É a cláusula que pega o dano real.
- **`HEAD` sem etiqueta:** a declarada tem de ser **maior ou igual** à etiqueta `v*` alcançável mais alta (comparação numérica por componente, nunca de string — `0.10.0.0 > 0.9.0.0`). Igual é o estado normal entre duas etiquetas; maior é o estado legítimo "à frente, ainda não etiquetado".
- **Zero etiquetas `v[0-9]*` alcançáveis** (com histórico presente): reprova pelo piso de varredura não-vazia (`GODS_LAWS.md` GL-40) — este repositório carrega etiqueta desde `v0.2.0.0`, ver zero é sinal de checkout raso ou varredura quebrada, não de regra inaplicável.
- **Sem `.git`** (tarball de consumidor): **pulo declarado, nunca fatal** — a verificação não faz sentido fora de um clone.

**A consequência que o líder aceitou de olhos abertos, e que fica registrada aqui para não se perder:** o quarto componente (`D`, "build ou revisão de empacotamento, sem mudança de código", tabela acima) **também** entra na igualdade exigida. Isso significa que **mesmo uma revisão de empacotamento pura** (sem nenhuma linha de código tocada) precisa subir o `D` em `project(glintfx VERSION A.B.C.D ...)` **antes** de a etiqueta correspondente ser criada — do contrário o portão reprova pela mesma regra que pega o dano real, só que no quarto campo em vez do primeiro três. Provado por mutação em cópia fora da árvore, `19/09/2026`: `0.4.0.1` declarado contra a etiqueta real `v0.4.0.0` reprova, isolado dos outros três componentes.

**Onde roda:** `ctest` (portanto `tools/preci.sh` e as cinco plataformas do CI, sem guarda de sistema — lê git e texto, comportamento igual em todo lugar, `GODS_LAWS.md` do projeto GL-04) e um job dedicado `version-tag` em `.github/workflows/ci.yml`, disparado só por `push: tags: v[0-9]*` — os demais jobs da matriz ganharam `if: github.ref_type != 'tag'` para não reencenar a suíte inteira a cada etiqueta publicada (nunca acontecia antes, o gatilho só tinha `branches`).

**O que o portão NÃO cobre, por escrito:** uma declaração à frente da última etiqueta por tempo indefinido, sem que ninguém nunca etiqueie. Não é a classe de dano medida (a lib anuncia um número que ainda não foi publicado, não um número velho) e decidir "quanto tempo à frente é demais" é protocolo de release (`GODS_LAWS.md` do projeto GL-11: etiqueta exige aval explícito do líder no contexto), não algo que um portão julga.


### Publicar marca NÃO reexecuta a bateria completa

**Decisão do líder, 19/09/2026, por `AskUserQuestion`** (opção *"Manter como está"*), tomada depois de eu apresentar as três alternativas com o custo de cada uma.

**A regra:** o disparo por `push: tags: v*` roda **apenas** o job `version-tag` e o `final`, que confere se ele rodou. Os outros jobs não rodam na etiqueta.

**A razão:** o commit que a marca aponta **já passou pela bateria completa quando entrou em `main`** — o conteúdo é byte a byte o mesmo, então reexecutar não produz informação nova e custa mais de meia hora de máquina por marca.

**O risco ASSUMIDO, escrito para não virar surpresa:** se alguém marcar um commit que **nunca** passou pela bateria — um commit antigo, ou um que foi marcado antes de o envio ao servidor completar — ninguém percebe, porque a marca não dispara validação nenhuma além da coerência de versão. **Quem publicar marca é responsável por conferir que o commit apontado tem execução verde própria** (`gh run list --commit <sha>`).

**A alternativa que ficou de fora, e por quê:** reexecutar só os cinco alvos (compilação e testes), pulando análise estática, sanitizadores e varredura de segredo. Pegaria deriva de ambiente — real: em 27/08/2026 a imagem do alvo primário passou a ser `:latest` justamente para acompanhar a máquina do líder, e ela se move. Foi recusada por acrescentar mais uma condição para manter no fluxo, sem defeito medido que a justificasse.

---

## §4 — `gfui` / `gfss` / `gfml`

**Origem:** `GODS_LAWS.md` GL-28 (grande parte migrada; a lei manteve só a conduta — proibição de consultar `PORTING-RCSS.md`, critério de revisão, e a nota de licença dos padrões). Texto completo abaixo, verbatim, incluindo todas as decisões numeradas de escopo (as 5 de 21/08, as 22 e as 8 e as 5 de fecho e as 3 da fronteira de glifos, de 26/08).


**Data:** 21/08/2026, confirmado pelo líder. **Verbatim relatado:** *"usaremos rcss, é o que quis dizer com rcss, mas sem ligar rml"*.

**O GlintFx adota o RCSS como formato de folha de estilo, e o implementa em casa.** O **RmlUi está fora**: a lei de dependência zero (GL-07) não abre exceção para ele, e adotar o formato não é adotar a biblioteca.

**De onde a especificação sai, e de onde NÃO sai.** A lista do que o parser precisa suportar vem do **formato RCSS** e das decisões de escopo do líder por `AskUserQuestion` (GL-10), julgadas pelo **consumidor externo desconhecido** (LEI ZERO e GL-02). **Nunca** dos mockups, do ui-kit ou das telas de um consumidor específico.


**Ratificação de 22/08/2026, pedida pelo próprio líder.** A sessão do `gusworld` relatou que ele queria decidir sobre esse `PORTING-RCSS.md` conosco, e a decisão dele, tomada por `AskUserQuestion`, foi **não abrir, sem exceção**. O argumento que a sustenta, e que vale como método para qualquer documento futuro do gênero: a lista de recursos que um consumidor precisou é, por construção, um **subconjunto** do que a documentação pública do formato já define, logo o documento **não pode ensinar nada que a fonte já não tenha**. O único acréscimo real dele seria **ordem de importância derivada de um consumidor**, que é exatamente o que a LEI ZERO proíbe. O risco não é copiar código: é a lista **parar a pergunta certa**, trocando "o que o formato define?" por "o que está na lista?". Precedente empírico registrado no mesmo dia: o escopo de RCSS foi fechado **sem** o documento, indo à documentação do formato, e nesse caminho o CTO **corrigiu três erros próprios** que a memória carregava.

### EMENDA de 26/08/2026 — o layout entra, a marcação espera, e os dois formatos ganham nome próprio

**Decisão do líder por `AskUserQuestion`, depois de eu argumentar CONTRA primeiro**, como a LEI DAS LEIS exige. **Verbatim dele:** *"Nosso \"css\" será chamado gfss e nossa marcacao se chamará gfml, com as propriedades de html."*

**O que muda:**

| | |
|---|---|
| **`gfss`** | o nome do nosso formato de folha de estilo. **Substitui o nome RCSS** em toda referência a formato. |
| **`gfml`** | o nome da nossa marcação, **com as propriedades de HTML**. **Ainda NÃO entra** — fica decidida e escrita, sem trilha aberta. |
| **layout** | **ENTRA no escopo.** A biblioteca passa a calcular caixa e posição, não só estilo computado. |

**Atualização de 23/12/2026:** por decisão do líder via `AskUserQuestion`, verbatim *"Antes da 1.0, depois do layout (Recomendado)"*, a `gfml` entra antes da 1.0, depois do layout, o que revoga o "ainda não entra" e o "decidido, não aberto" desta seção (linhas `GFML-*` do `TODO.md`).

**O que motivou, e é reconhecimento de um argumento dele:** um motor de estilo sozinho entrega pouco ao consumidor externo desconhecido. *"Eu digo a cor do seu nó, você escreve o layout"* é proposta difícil de sustentar numa biblioteca 2D — e havia risco real de entregar 21 fatias que ninguém consegue usar sem escrever motor de layout próprio. **Layout resolve a inutilidade; marcação resolveria conveniência de autoria, e custa um parser inteiro a mais.** Por isso a divisão.

**O contra-argumento que apresentei antes, e que fica registrado para não ser redescoberto:** marcação mais estilo mais layout **é um motor de navegador**; a trilha de estilo sozinha já é a maior do projeto com 21 fatias, e marcação mais layout plausivelmente a igualariam, crescendo a tabela em cerca de um quinto. Pior, **a demo ainda não rodou** — janela, contexto gráfico, laço e demonstração seguem pendentes, e a **GL-32** existe exatamente contra este cenário, que o próprio texto dela descreve: chegar com meia biblioteca pronta **e nenhuma janela na tela**. **O líder cortou pelo meio: pegou o que resolve o problema real, adiou o que era conveniência.**

**Risco de contaminação, que continua valendo com força redobrada:** o predecessor usava RmlUi, e **construir layout do zero é onde a tentação de "ver como o antigo fazia" fica mais forte**, porque é o trabalho mais difícil e o mais parecido com o que já existia. **A GL-01 e a proibição concreta desta lei continuam inteiras.** Se em algum momento parecer mais barato consultar aquele material, **é exatamente o movimento proibido.**

**De onde a especificação sai agora — e isto é INFERÊNCIA minha sobre a decisão dele, não verbatim, sujeita a correção:** ao batizar os formatos de `gfss` e `gfml` e ao dizer *"com as propriedades de html"*, ele os torna **formatos nossos modelados no vocabulário dos padrões web**, e não mais o formato de terceiro que a versão original desta lei adotava. **A fonte da especificação passa a ser a documentação pública dos padrões (CSS e HTML), nunca um consumidor específico** — e a proibição de tirar a lista do que um jogo precisou **continua exatamente como está**, pelo mesmo argumento: a lista de um consumidor é subconjunto do que o padrão já define, e o risco não é copiar código, é **a lista parar a pergunta certa**.

**O que NÃO mudou:** quatro das cinco decisões de escopo (árvore do consumidor apagada de tipo, folha imutável depois de parseada, seletor completo na v1, `@media` fora) **continuam de pé**. A quinta, sobre animação e transição, foi REVOGADA em 26/08/2026 pelo líder, ver a seção "As 8 decisões de 26/08/2026 sobre movimento e luz" abaixo. Layout entrar não as reabre.

### Nome do motor: `gfui` — decidido em 26/08/2026

**Ordem do líder, verbatim:** *"nosso motor se chamará gfui"*.

**O trio de nomes fica assim, e eles são coisas diferentes:**

| nome | o que é |
|---|---|
| **`gfui`** | **o motor** — a máquina que lê o estilo, calcula caixa e posição, e diz onde cada coisa fica |
| **`gfss`** | **o formato de folha de estilo** que ele lê |
| **`gfml`** | **o formato de marcação**, com as propriedades de HTML — **decidido, não aberto** |

**Por que a distinção importa e não é preciosismo:** `gfss` e `gfml` são **formatos de dado** — arquivos que o consumidor escreve, e que a **GL-26 governa como o terceiro contrato de versão**, aquele em que a pergunta é *"quem perde o arquivo"*. **`gfui` é código** — módulo, superfície pública, símbolo exportado, governado pelos contratos de API e de ABI. **Confundir os três é confundir três réguas de compatibilidade diferentes**, e quebrar formato não custa o mesmo que quebrar assinatura.

### Legibilidade humana é REQUISITO, não gosto — 26/08/2026

**Ordem do líder, verbatim:** *"gfss e gfml DEVEM ser tão simpaticos a humanos quanto css e html. quero marcacoes verbosas"*.

**Os dois formatos são escritos e lidos POR PESSOAS, e o desenho se julga por isso.** Não são formato de máquina que por acaso alguém abre; são **linguagem de autoria**. Quem escreve uma folha `gfss` ou um documento `gfml` tem de conseguir **ler em voz alta e entender**, do mesmo jeito que se lê CSS e HTML.

**A régua concreta, para não virar frase bonita sem consequência:**

- **Verbosidade vence brevidade.** Onde houver escolha entre um nome curto e um nome que se explica, **ganha o que se explica**. `background-color` vence `bg`; `border-radius` vence `r`. **Digitar mais é barato; reler sem entender é caro**, e o texto é lido muitas vezes mais do que escrito.
- **Nada de sigla, abreviação inventada ou código numérico** onde uma palavra serve. O leitor não deve precisar de tabela de tradução ao lado.
- **Nada de sintaxe densa** — sem operador críptico, sem posicional obrigatório, sem "o terceiro campo é o alinhamento". **Se precisa contar vírgulas para saber o que uma linha faz, o desenho falhou.**
- **O vocabulário segue o dos padrões web** onde eles já resolveram o problema, porque **milhões de pessoas já sabem essas palavras** — e conhecimento que o consumidor já tem é o recurso mais barato que existe. Inventar sinônimo para o que já tem nome é custo puro.
- **Erro de escrita se diagnostica com linha, coluna e o que se esperava.** Formato amigável que falha com mensagem obscura **não é amigável** — é hostil na hora que mais importa.

**Encurtar precisa provar ganho de legibilidade.** Toda proposta de sintaxe, nome de propriedade ou qualquer encurtamento em `gfss`, `gfml` ou em outra API e formato do GlintFx tem de provar ganho real de legibilidade, e não apenas economia de caracteres. Encurtar por encurtar é regressão, não otimização. O critério do revisor não é "funciona?", e sim "uma pessoa que nunca viu isto entende esta linha lendo uma vez?". Se a resposta depende de consultar a documentação, de lembrar uma convenção interna ou de decifrar uma abreviação, o encurtamento falhou e vale a forma por extenso. Esta é a heurística de clareza que vence a elegância. Regra de 21/08/2026, nascida da revisão do formato RCSS; estava nas leis globais da máquina e foi transferida para este canon por decisão do líder em 20/11/2026.

**Aplicação:** o parser de RCSS é escopo grande e nasce com item próprio no `TODO.md`, quebrado em fatias (GL-17), sob TDD estrito (GL-20), com a superfície pública julgada como porta de mão única (GL-19). Card, deck, bancada e mercado são design de **aplicação**, e regra de aplicação específica nunca entra na lib (GL-02).

### Decisões de escopo da v1 do RCSS, tomadas pelo líder em 21/08/2026

Cinco decisões, por `AskUserQuestion` (GL-10). **Não são mais perguntas.**

1. **Como o motor enxerga a árvore do consumidor: contrato preenchido pelo consumidor**, sem template na superfície pública. Motivo dele: não obriga quem já tem programa pronto a trocar o que tem, e não solda a biblioteca ao código dele. O motor funciona com qualquer árvore.
2. **Folha imutável após o parse.** A única dinâmica é o estado de pseudo-classe do nó, com recomputação sob demanda. Simples, seguro entre threads por construção, e cobre `:hover`, `:focus` e `:checked`.
3. **Seletor: o formato COMPLETO na v1.** Atributo com os sete operadores, `:not()` com lista de seletores complexos, os quatro combinadores, a família estrutural inteira, `:placeholder-shown` e `:scope`.
4. **`@media` fica FORA da v1**, ignorada com diagnóstico.
5. **REVOGADA em 26/08/2026, ver a seção "As 8 decisões de 26/08/2026 sobre movimento e luz" abaixo.** A decisão original excluía animação e transição do escopo da v1, com diagnóstico no lugar delas; a própria condição que ela escreveu ("quando o loop principal e o relógio existirem") foi medida e satisfeita, e o líder reabriu.

**Defaults registrados para veto, que o líder não vetou:** namespace `glintfx::style` com IDs de item `RCSS-*`; as cores modernas `lab()`, `lch()`, `oklab()` e `oklch()` fora da v1; e, quanto a aspas no valor de seletor de atributo, seguir a convenção do CSS (aceitar identificador sem aspas e string com aspas), já que a documentação do formato não especifica.

**Fatos do formato, verificados na documentação pública sob a GL-29 e não de memória:** o formato **não tem `!important`**, **não tem a palavra `inherit`** e **não tem folha de estilo embutida do próprio motor**, o que simplifica cascata e herança; **pseudo-elementos não existem** no formato; a especificidade de `:not()` é a do sub-seletor mais específico, sem contar a si mesma; as cores nomeadas são **19**, não a tabela completa do CSS.

### As 22 decisões de escopo de 26/08/2026 — `gfss`, layout, render e fonte

Todas por `AskUserQuestion` (GL-10), na sessão em que o Caetano (CTO) derivou a lista de propriedades a partir da documentação pública dos padrões. **Não são mais perguntas.** Onde uma diverge do CSS, a divergência está declarada e vai para a documentação do formato — o consumidor não pode descobrir por acidente.

**Fato que governa as onze primeiras, e precisa ser lido antes delas:** com o `gfss` sendo **formato nosso** modelado no vocabulário dos padrões, o que antes era *fato herdado do RCSS* passou a ser **decisão nossa**. Valor inicial, presença ou ausência de recurso: tudo que a versão anterior desta lei registrava como "verificado na doc do formato" precisa de ratificação, e é isso que as decisões abaixo fazem.

#### Formato `gfss` — o que a folha significa

| # | Decisão | Diverge do CSS? |
|---|---|---|
| 1 | **Fluxo da v1: `block` + `flex`.** Grid fica para **discussão posterior** — não é veto, é adiamento. Fluxo inline e `float` ficam fora. | — |
| 2 | **`display` inicial = `block`.** O valor do CSS é `inline`, que depende de fluxo de texto e a v1 não tem. | **sim** |
| 3 | **`box-sizing` inicial = `border-box`.** O tamanho declarado é o total na tela, borda inclusa. Declarar `content-box` continua sempre possível. | **sim** |
| 4 | **Cor de borda inicial = cor própria fixa, independente da cor do texto.** O CSS parte de `currentColor`; aqui a borda nasce preta e só muda por ordem. Verbatim do líder: *"é obrigado a borda ser da cor do texto? devem ser idependentes"*. | **sim** |
| 5 | **Margens verticais vizinhas SOMAM.** Sem fusão (*margin collapsing*). 20px mais 30px dá 50px. **É de mão única:** mudar depois altera o desenho de folha já escrita. Motivo aceito: uma regra só no formato inteiro, igual à do flex, sem margem de filho vazando para o pai. | **sim** |
| 6 | **Os cinco valores iniciais que os padrões deixam em aberto ficam fixados:** cor do texto `black`; tamanho de fonte `16px`; alinhamento `left`; espaço entre itens `0`; espessuras `thin`/`medium`/`thick` = **1/3/5 px**. | — |
| 7 | **Cores: as ~148 nomeadas do padrão**, mais `#rrggbb`, `rgb()`, `hsl()` e **`oklch()`**. **Isto REVOGA** o default registrado da versão anterior desta lei, que punha as cores modernas fora da v1. | — |
| 8 | **`oklch()` em fatia própria**, logo depois da fatia das outras notações — ela exige conversão de espaço de cor perceptual e mapeamento de gamut, que as outras três não têm. | — |
| 9 | **`!important` entra na v1.** Isto **reescreve** `GFSS-CASCADE`, cujo texto dizia "sem `!important`". | — |
| 10 | **`inherit`, `initial` e `unset` entram na v1.** Isto **reescreve** `GFSS-INHERIT`, cujo texto dizia que o formato não tem a palavra-chave. | — |
| 11 | **Pseudo-elementos `::before` e `::after` entram na v1.** É o mais caro dos três: o motor passa a **fabricar caixas** que não existem na árvore do consumidor, o que é trabalho de layout, não de folha. Não confundir com as pseudo-classes de dois-pontos simples, que já estavam dentro nas cinco fatias de seletor. | — |

#### Layout — a trilha nova

| # | Decisão |
|---|---|
| 12 | **A trilha de layout é desenhada AGORA** (13 fatias `LAYOUT-*`), executada **depois da W10**, no **mesmo slot** da GL-32 — layout consome estilo computado, é continuação da mesma trilha, não uma segunda disputando o teto. Precedente: as 14 fatias de mapa esperam desenhadas sem custo. |
| 13 | **Medir texto: interface separada e opcional.** A biblioteca pergunta o tamanho do texto a quem a usa; quem não responde continua funcionando, sem ajuste automático. **Não trava** o congelamento de `GFSS-NODE-VIEW` na W3. |
| 14 | **Ajuste automático de caixa ao conteúdo é REQUISITO, e o motivo é i18n.** Verbatim do líder: *"portugues e ingles e outras linguas tem palavras de tamanhos diferentes. no i18n, se a palavra em outra lingua for maior, 'estoura' e clipa as margens"*. Consequência direta: **`LAYOUT-MEASURE-CONTRACT` sobe para o começo da trilha**, antes de `LAYOUT-SIZE-RESOLVE`, porque resolver largura automática passa a depender dela. |
| 15 | **Texto que não cabe numa caixa que não pode crescer: transborda VISÍVEL, com diagnóstico.** Nunca cortar em silêncio. Erro de tradução que some sem aviso chega ao usuário final; erro que estoura na cara é consertado antes. Quebrar em linhas e reticências dependem do motor de texto e ficam para a trilha de fonte. |

#### Render — o que só existe quando houver o que desenhar

Critério transversal, e é ele que explica o bloco inteiro: **propriedade que a folha aceita e o motor ignora é o defeito que o líder mandou eliminar** ao dizer que biblioteca sozinha era inútil. Cada uma abaixo nasce ao lado do código que a pinta.

⚠️ **CORREÇÃO da mesma sessão, decidida depois destas seis (GL-32):** as seis foram aprovadas para a W7, que vem **antes** da `DEMO-1` da W8 — e isso era exatamente o cenário que a GL-32 existe para impedir, *meia biblioteca pronta e nenhuma janela na tela*. Medido no ato: `DEMO-1` carrega **31,00** de pontuação, a maior da tabela inteira, contra 20,00 do segundo colocado. **O bloco inteiro passa para DEPOIS da `DEMO-1`.** Verbatim da escolha do líder: *"Depois da demo"*. Nada foi cortado — só reordenado. Onde as linhas abaixo dizem W7, leia **pós-demo**.

| # | Decisão |
|---|---|
| 16 | **Gradiente: fatia ÚNICA, junto do render, na W7.** Gramática e pintura na mesma fatia, ao lado do shader interno de `R2D-BATCH`. Nada de linha aceita e ignorada. |
| 17 | **Sombra de caixa e filtros seguem o mesmo destino do gradiente** — mesmo shader, mesmo momento, uma decisão só em vez de três discussões idênticas. |
| 18 | **Moldura de nove pedaços (*nine-patch*, o `border-image` do CSS): fatia PRIORITÁRIA própria**, à frente das outras do bloco. Justificativa: é como praticamente toda caixa de diálogo, painel de inventário e balão de fala de jogo 2D é desenhado, e **não existia em lugar nenhum da tabela** — ausência medida, não lembrada. |
| 19 | **Pixel art não borrada (`image-rendering`) entra CEDO**, na W8 com a textura, sem esperar o bloco da W7. Custa quase nada no render, e sem ela todo sprite ampliado sai borrado — o que inviabiliza o estilo visual de metade dos jogos 2D. |
| 20 | **Transparência: a forma simples fica no eixo A** (funciona sem layout); **a de grupo** — painel inteiro translúcido como um todo, em vez de cada peça por si — **entra no bloco da W7**, porque exige desenhar fora da tela primeiro. A documentação diz qual é qual; ninguém descobre por surpresa. |
| 21 | **`transform` entra na W7 COM o teste de clique acompanhando a transformação.** Ligar entrada e render custa uma fatia a mais e evita o defeito concreto de um botão que gira na tela e continua clicável no lugar antigo. Registrado junto: elemento transformado **continua ocupando o lugar original no layout** — é o comportamento do padrão, e é surpreendente. |

#### Fonte — a trilha que faltava

| # | Decisão |
|---|---|
| 22 | **A trilha de fonte é COMPLETADA agora, no mesmo trabalho do layout.** |

⚠️ **Correção de fato, na mesma sessão, antes de a decisão 22 ser executada.** O CTO relatou que a trilha de fonte *"não tem uma única fatia na tabela hoje"*, e o orquestrador repetiu isso ao líder duas vezes antes de conferir. **É falso, e a medição desmente:** existem três — `FONT-TABLES` (W3, lê a estrutura do arquivo), `FONT-OUTLINE` (W4, extrai o contorno do glifo) e `FONT-RASTER` (W5, rasteriza com suavização). Aplicação direta da regra da casa de que **relatório de agente não é prova**, desta vez contra o próprio orquestrador, que relatou de segunda mão.

**O que a correção NÃO desfaz:** o buraco é real. As três param exatamente onde o layout precisa começar — **não existe fatia que MEÇA texto**, que é de onde o ajuste automático por i18n (decisão 14) depende, nem atlas, nem montagem de linha, nem quebra de linha. Elas entregam uma letra desenhada; o layout precisa saber quanto mede uma frase.

**O que a correção MUDA, e é substantivo:** a decisão sobre **como os glifos são guardados**, que eu apresentei ao líder como aberta, **já estava tomada** — `FONT-RASTER` diz *"rasterização scanline com AA"*, isto é, desenho direto, e **não** o método de guardar distância à borda. Consequência que ninguém escolheu explicitamente: contorno e sombra de texto saem pelo caminho caro, de vários desenhos por palavra, não de graça no shader. Fica registrado para revisão consciente quando a trilha for completada.

**A decisão do líder, com o fato corrigido na mesa:** completar a trilha inteira — medir texto, atlas, montar linha, quebrar linha — junto com o desenho do layout. Verbatim: *"Sim, completar a trilha"*.

#### O que a régua de legibilidade derrubou nesta mesma sessão

Aplicação concreta da seção anterior desta lei, registrada porque é o primeiro caso em que ela mudou uma recomendação técnica já escrita:

- **O shorthand `flex` fica FORA da v1.** `flex: 1` expande para `flex-grow: 1; flex-shrink: 1; flex-basis: 0` — a mudança silenciosa do `basis` é pergunta clássica de entrevista que veterano erra. É exatamente o "precisa de tabela de tradução ao lado" que a régua proíbe. Os três longhands **são** a forma verbosa que se explica, e ficam.
- **O shorthand `inset` fica fora** pelo mesmo motivo: a palavra não se explica; `top`, `right`, `bottom` e `left` se explicam.
- **Os demais shorthands do CSS ficam** (`margin`, `padding`, `border-width`, `border-style`, `border-color`, `border`, `border-radius`, `gap`, `overflow`): a ordem topo-direita-baixo-esquerda é vocabulário que milhões já sabem, e o longhand verboso existe sempre como alternativa. **A fronteira: shorthand posicional INVENTADO POR NÓS está proibido; os dos padrões entram por serem vocabulário público.**
- **O tipo de diagnóstico ganha um campo obrigatório: "o que se esperava"**, além de linha e coluna. Precisa entrar **antes** de o tipo congelar em revisão de API dedicada.



### As 8 decisões de 26/08/2026 sobre movimento e luz — animação REABERTA

Todas por `AskUserQuestion` (GL-10), na mesma sessão, algumas horas depois das 22 anteriores. Nasceram de uma pergunta do líder — *"temos brilho? com fadein, fadeout, pulse, velocidade de fade, tempo de fade, propriedades predefinidas (heartbeat [velocidade], breath [velocidade], outros [sugira]"* — cuja resposta medida foi **não temos nada disso**: zero ocorrências de brilho, glow ou bloom na tabela inteira e nas leis, e a metade animada explicitamente fora da v1.

#### ⚠️ REVOGAÇÃO da decisão 5 de 21/08/2026

A quinta decisão de escopo desta lei dizia: *"Animação, transição e `@keyframes` ficam FORA da v1, ignorados com diagnóstico. Entram como escopo próprio quando o loop principal e o relógio existirem."*

**A condição que ela mesma escreveu está satisfeita, e foi medida:** `CORE-TIME` (W3, pontuação **24,00**, a terceira maior da tabela — relógio monotônico, delta, ritmo de quadro) e `LOOP-RUN` (W6, o loop principal público). **A partir da W6 a fundação existe**, e o líder reabriu.

**Consequência imediata na tabela:** `GFSS-SHEET-PARSE` (W6) descreve animação, transição e `@keyframes` como *"fora da v1, ignoradas com diagnóstico"* — **esse texto está revogado** e a fatia precisa ser reescrita.

| # | Decisão |
|---|---|
| 23 | **Animação REABRE**, com a trilha desenhada agora e **executada depois da `DEMO-1`** — mesma disciplina da GL-32 aplicada ao bloco de render horas antes. A demo continua na frente de tudo. |
| 24 | **Tamanho: o conjunto COMPLETO** — transição de propriedade (ir de um valor a outro com duração e curva), presets nomeados, **e animação escrita à mão pelo autor da folha**, com quadros próprios. É a mais cara das três opções apresentadas: exige um sistema de linha do tempo **além** do de curvas. Registrado como custo aceito de olhos abertos, não como surpresa futura. |
| 25 | **Duração e curva são parâmetros SEPARADOS.** Duração é quanto tempo leva; curva é *como* leva — começa devagar, passa do alvo e volta, chega batendo. **A curva é o que faz um botão parecer mecânico ou vivo com a mesma duração**, e é o parâmetro que quase todo formato esquece de expor. Nenhum dos dois é opcional na superfície pública. |
| 26 | **Brilho: sombra MAIS uma peça própria de brilho intenso.** O halo simples vem de graça da sombra de caixa (sombra sem deslocamento e com cor viva **é** brilho); a peça própria é a que faz a luz vazar para fora do elemento do jeito que fogo e magia parecem em jogo. |
| 27 | **Mistura aditiva entra como CAPACIDADE GERAL**, não como detalhe interno do brilho. **É o que separa luz de tinta:** quando uma luz brilha sobre um fundo, ela **soma** com o que está atrás; sem isso o halo fica leitoso, como vidro fosco por cima, nunca luminoso. Serve a neon, fogo, magia, explosão, faísca e raio — decidir só para o neon seria resolver um caso de uma capacidade que serve a dez. **Não existia em lugar nenhum da tabela** — ausência medida, não lembrada. |
| 28 | **`neon` é PRESET com parâmetros**, não peça separada. A receita tem quatro camadas: **núcleo quase branco** (dessaturado — este é o segredo, e o erro comum), **halo curto e saturado**, **halo largo e fraco**, e **soma com o fundo**. Escrever o texto na cor do neon produz **adesivo colorido**; escrever quase branco com a cor no halo produz **luz**. Empacotar a receita evita que quase todo consumidor erre na primeira tentativa. Combinado com `flicker`, dá o letreiro com defeito sem nada novo. |
| 29 | **Presets com sorteio (`flicker`, `twinkle`, `ember`): semente NO CONTRATO.** Fixada a semente, a animação repete idêntica e o teste consegue verificá-la; sem fixar, varia normalmente. Nasce da tensão com a **GL-35** (entrega determinística): animação com sorteio não é reproduzível em teste a menos que a semente seja parte do contrato público. **Nenhuma outra parte da biblioteca tem esse problema hoje** — este é o primeiro. |
| 30 | **A lista de presets da v1, treze:** `breath` (onda lenta, vivo em espera), `heartbeat` (dois pulsos e pausa, vida baixa), `pulse` (onda simples, atenção sem alarme), `throb` (sobe de golpe, desce devagar — impacto), `blink` (liga/desliga duro), `flicker` (irregular — tocha, néon quebrado), `shimmer` (faixa de luz varrendo — item raro), `twinkle` (picos curtos aleatórios — estrela), `ember` (variação lenta e fraca — brasa), `charge` (cresce ao pico e estoura), `alarm` (pulso duro e rítmico — perigo), `wave` (atraso crescente entre vizinhos — menu que acorda item a item) e `neon`. **Presets são baratos depois que o motor de curvas existir — são uma tabela.** ⚠️ **`wave` é o único que não age sobre UM elemento**, e sim coordena vários com atraso progressivo: mecanismo diferente dos outros doze, e por isso fatia própria. |

### As 5 decisões de fecho de 26/08/2026 — as perguntas que o fatiamento devolveu

Por `AskUserQuestion` (GL-10), depois de o CTO entregar as 37 fatias e devolver cinco perguntas. **Não são mais perguntas.**

| # | Decisão |
|---|---|
| 31 | **A pontuação das 37 fatias novas passa pelo Capitolino (CPO).** O CTO pontuou **por analogia** com a escala do CPO, e quem criou a escala revisa quem a usou. Motivo aceito: a pontuação decide a **ordem de execução** de 37 fatias, e errar nela custa meses gastos na sequência errada. Parcelas em `/var/tmp/glintfx-plan/fatias-2608-caetano.md`. |
| 32 | **A escolha do método de guarda dos glifos é REABERTA**, antes de a trilha de fonte fechar. Ela estava tomada **por consequência** e não por decisão: `FONT-RASTER` especifica *"rasterização scanline com AA"*, o que exclui guardar distância à borda. ⚠️ **É de mão única no sentido mais literal:** só pode ser escolhida **antes de a primeira letra ser gravada**. O que está em jogo: guardar distância à borda entrega contorno, sombra e brilho de texto **de graça no shader** e escala sem borrar em qualquer tamanho; o desenho direto exige desenhar a palavra oito vezes deslocada para obter contorno, com quinas imperfeitas. |
| 33 | **Reticências em texto truncado: fatia futura**, desenhada e esperando a trilha de fonte entregar a montagem de linha. Até lá vale a decisão 15 sem alteração — **transborda visível com diagnóstico**. Não entra dentro da fatia de montagem de linha: truncar é política própria, e fatia que faz duas coisas viola a GL-17. |
| 34 | **Filtros: os baratos numa fatia, o desfoque em outra.** Escurecer, clarear, tirar a cor, saturar, girar matiz, inverter e sépia são **uma conta por pixel** e cabem juntos; **o desfoque precisa de desenho fora da tela e dois passes**, mais memória. Misturar custos tão diferentes na mesma unidade é o que a GL-17 proíbe. Uso ancorado em jogo: desfoque = fundo borrado atrás do menu de pausa; tirar a cor = item indisponível ou jogo pausado; clarear = botão sob o mouse. |
| 35 | **As duas violações de dependência da trilha de mapa são consertadas AGORA, com o dominó.** `MAP-OBJECTS` e `MAP-COLLIDE-GRID` estão na W3 dependendo de `CORE-MATH2D`, que está na W4 — logo são **impuxáveis mesmo com o slot livre**. Confirmado contra o histórico (`git show 7ec2190:TODO.md`): **é defeito pré-existente, não introduzido pelo fatiamento de 26/08**. Conserto: mover as duas para a W5 e empurrar o que vem depois. É trabalho de tabela, não de código, e se faz enquanto a trilha está parada — deixar quebrado é tropeço garantido para quem puxar a trilha um dia. |

### Decisão 36, de 26/08/2026 — o método de guarda dos glifos é HÍBRIDO

Fecha a decisão 32 (reabertura). Por `AskUserQuestion` (GL-10), com as quatro opções na mesa e a comparação escrita do CTO (`/var/tmp/glintfx-plan/glifos-comparacao.md`) como insumo.

**A escolha do líder: HÍBRIDO desde o começo** — letra desenhada nos corpos pequenos, campo de distância nos grandes.

⚠️ **O líder escolheu contra a recomendação do CTO, e contra a forma como a opção lhe foi apresentada.** O CTO recomendou o campo de distância de 3 canais puro, e classificou o híbrido como *"nota lateral (INFERÊNCIA do CTO, não é terceira opção formal)"*, *"refinamento da B, decidível depois"*. **O líder o promoveu a decisão de partida.** Registrado assim, sem suavizar: quem ler depois precisa saber que a escolha foi deliberada e informada, não um mal-entendido sobre o que estava sendo oferecido.

**O que o híbrido resolve, e é o argumento a favor:** cada método tem exatamente um ponto fraco, e eles são opostos. A letra desenhada perde ao ampliar e cobra caro por efeito (contorno = desenhar a palavra oito vezes) e por tamanho novo; o campo de distância perde fidelidade em corpo pequeno — que é onde interface passa a maior parte do tempo. **O híbrido usa cada um onde ele é forte.** Adotado desde o começo, não depois, porque o depois exigiria reabrir uma porta de mão única.

**O que ele cobra, declarado:** **duas implementações** e **duas vias no depósito de letras**. Não é o caminho mais barato; é o que entrega o melhor resultado nas duas pontas.

**Três coisas que a escolha CRIA e que ninguém decidiu ainda** — registradas aqui para não virarem decisão silenciosa, como aconteceu com a própria escolha do método (a decisão 32 existiu porque `FONT-RASTER` tinha fechado a porta sem ninguém escolher):

1. **O corpo-limite** onde um método vira o outro é **parâmetro de contrato**, não detalhe de implementação: ele muda a aparência do texto e o conteúdo do depósito. Precisa ser decidido, documentado e — se ajustável pelo consumidor — congelado na revisão de API.
2. **A travessia do limite durante animação.** Com a decisão 24 (animação completa), um texto pode crescer de pequeno a grande **atravessando o corpo-limite no meio do movimento** e trocando de método no ar. Se as duas vias não casarem visualmente na fronteira, aparece um pulo. **Nenhum dos dois métodos puros tem este problema; é criado pelo híbrido.** Exige teste de fronteira dedicado, e a regra da casa vale aqui: teste na fronteira exata não basta, precisa também de um passo para fora dela.
3. **Qual variante do campo de distância** entra na metade grande — a simples, que arredonda quinas, ou a de 3 canais, que as preserva pagando um gerador bem mais delicado. O CTO recomendou a de 3 canais; o líder não foi perguntado sobre isso separadamente, e a pergunta segue aberta.

**Fatias afetadas** (as três que a decisão 32 já havia travado): `FONT-RASTER` (que passa a especificar os dois caminhos e o critério de escolha), `FONT-ATLAS` (duas vias no depósito) e `R2D-TEXT` (o desenho passa a ter dois caminhos). `FONT-MEASURE`, `FONT-LINE`, `FONT-WRAP`, `FONT-ELLIPSIS`, `FONT-TABLES`, `FONT-OUTLINE` e toda a trilha `LAYOUT-*` **não mudam** — métrica e layout independem de como a letra é guardada.

### As 3 decisões de 26/08/2026 sobre a fronteira dos glifos — busca na web, e a decisão 36 posta à prova

Por `AskUserQuestion` (GL-10), depois de o líder mandar **buscar na web** o valor da fronteira. A busca não devolveu o número esperado; devolveu algo melhor e algo incômodo.

**FATO 1 — não existe número universal publicado.** O guia de referência sobre a técnica declara que *"cada fonte + faixa de distância se comporta diferente em tamanhos diferentes"* e recomenda **comparar com a própria fonte**. **O corpo-limite tem de ser MEDIDO nesta casa, não copiado.** Fonte: `redblobgames.com/articles/sdf-fonts/`.

**FATO 2 — a literatura já pensa em RAZÃO DE RESOLUÇÃO, não em pixels absolutos.** O autor da variante de três canais publica a fórmula da faixa mínima como **`2,5 + 1 ÷ escala`**, onde **`escala` = tamanho na tela ÷ tamanho gravado no depósito**. A pergunta do líder (*"podemos ter fronteira por resolução?"*) acertou o eixo que a própria literatura usa. Fonte: `github.com/Chlumsky/msdf-atlas-gen/discussions/69`.

**FATO 3 — o autor da técnica NÃO recomenda o híbrido.** Ele diz que corpo pequeno se conserta **alargando a faixa de distância** dentro da própria técnica, e cita amostragem múltipla quando a redução é grande. Em nenhum momento sugere cair para bitmap. **Isto é contra-argumento direto à decisão 36, tomada vinte minutos antes**, e foi levado ao líder como tal, com a ressalva honesta de que o autor tem interesse na própria técnica e de que alargar a faixa **não é grátis** (a mesma informação por ponto passa a cobrir mais distância, e a precisão perto da borda cai).

| # | Decisão |
|---|---|
| 37 | **O híbrido fica de pé, MAS ganha um passo obrigatório antes: MEDIR.** Comparar as duas saídas lado a lado em corpo pequeno **com a faixa já alargada pela fórmula do FATO 2**. ⚠️ **Se a medição mostrar que a faixa alargada basta, o caminho de bitmap se torna dispensável e a decisão 36 CAI sem ter custado nada** — por isso a medição vem antes de qualquer implementação do segundo caminho. Isto não revoga a 36; põe-na à prova com evidência, que é o oposto de decidir por autoridade (a do autor da técnica ou a minha). |
| 38 | **A fronteira se expressa como RAZÃO DE RESOLUÇÃO EFETIVA**, não como corpo declarado na folha: **tamanho real na tela ÷ tamanho gravado**, contando a escala do monitor **e** a escala de transformação acumulada. Motivo medido: `font-size: 14px` não significa 14 pixels na tela em nenhum dos três casos que o projeto já tem — tela HiDPI (a do líder é fracionária), `transform: scale()` (decisão 21) e animação de escala (decisão 24). **Ganho de brinde:** a travessia do limite durante animação deixa de ser degrau arbitrário e vira **função contínua do tamanho real** — o problema que a própria decisão 36 criou (registrado como consequência 2) fica muito menor. Dependências, conferidas na tabela e já na ordem certa: escala do monitor (`WL-SCALE`, W6), escala de transformação (`R2D-TRANSFORM`, W10), corpo-limite (`FONT-HYBRID-THRESHOLD`, W13). |
| 39 | **A variante do campo de distância é a de TRÊS CANAIS**, a que preserva quinas — fechando a pergunta que a decisão 36 deixou aberta. Argumento do custo de errar, que foi o eixo decisivo: **descer de três canais para o simples é trivial; subir reabre formato de depósito e shader já congelados.** Custo declarado, mantido da recomendação do CTO: a atribuição de arestas a canais é a peça mais delicada de todo o trabalho, e é exatamente onde a GL-29 obriga a refazer diferente em vez de copiar. Fecha `FONT-FIELD-VARIANT` (W6), que sai de `🎨 Pendente design`. |

**Nota de método, que vale além deste caso:** a busca foi ordenada para achar um número e **não achou nenhum**. O que ela achou foi (a) a confirmação de que o eixo da pergunta do líder era o certo e (b) um argumento contra uma decisão dele tomada minutos antes. **Os dois foram relatados**, o segundo com a ressalva do viés da fonte. Resultado negativo de busca é resultado — e busca que só confirma o que já se queria fazer não teria valido a chamada.

---

## §5 — Mapa

**Origem:** `GODS_LAWS.md` GL-30 (grande parte migrada; a lei manteve só a conduta — aviso de escopo sobre pathfinding, nota sobre o editor ser projeto à parte, e a lição de método). Texto completo abaixo, verbatim. As decisões do líder de 23/12/2026 e de 24/12/2026 nasceram nesta seção, depois da migração, e não estão na GL-30. Texto confirmado pelo líder em 24/12/2026, ~17:45, por `AskUserQuestion`, verbatim *"Aprovo (Recomendado)"*, na pergunta que mostrou o texto novo desta seção.


**Data:** 21/08/2026, decisão do líder.

**O GlintFx tem mecanismo de mapa.** Matriz `x,y` simples, objetos posicionados nela, hitbox, parede, porta e ponto de teleporte (escada, buraco e afins).

**O GlintFx é DONO do formato de arquivo de mapa.** A lib publica o formato e o carregador; o editor e o jogo são **consumidores** dele. Consequência que a decisão assume de olhos abertos: **o formato vira API pública e contrato de ABI** (GL-19 e GL-26), qualquer consumidor no mundo passa a depender dele, e mudá-lo depois quebra todos. Por isso o formato nasce com revisão de API dedicada e versionamento explícito.

**Escopo dentro da lib, decidido pelo líder:** matriz e objetos, hitbox e consulta de colisão, **mais busca de caminho e visibilidade**. Porta e teleporte entram como **marcador genérico com destino**.

**A fronteira que separa mecanismo de conteúdo, e ela é a parte que mais se esquece.** Cidade, dungeon, estrada e floresta são **conteúdo de um jogo**, não mecanismo. A lib entrega a **matriz e as consultas**; o que se põe dentro dela é do consumidor. **A lib nunca sabe o que é uma dungeon**, nunca sabe que uma escada é uma escada: ela sabe que existe um marcador com um destino, e quem dá sentido é quem consome (GL-02 e LEI ZERO). Nomear tipo de cenário dentro da lib é o mesmo erro de premissa que a LEI ZERO existe para impedir, entrando por outra porta.



### Decisões de escopo da v1 do formato de mapa, tomadas pelo líder em 21/08/2026

1. **O arquivo é binário, organizado em blocos**, com versão no cabeçalho e a regra de pular bloco desconhecido, que é o que permite evoluir sem quebrar.
2. **Leitor e escritor são os dois públicos.** O escritor nasce de qualquer forma para os testes, e gravar e reler o mesmo mapa é a prova mais forte que o formato tem; publicá-lo evita que cada editor escreva o seu e derivem entre si.
3. **Posição de objeto é contínua**, em unidades de célula. Marcador de porta e de teleporte continua ancorado na célula.
4. **O mapa aceita mudança permanente** em runtime (parede destruída, porta aberta de vez), sem a lib saber o porquê. Travessia condicional por ator é outra coisa, e já está resolvida pela máscara de consulta. **Onde a mudança fica guardada, decidido pelo líder em 24/12/2026:** no save, nunca no arquivo do mapa. Verbatim, ~16:40: *"O jogo nao deve mexer no mapa. Detalhes do mapa que nao sejam do mapa original (rotas, marcacao de inimigo que ja foi derrotado etc) ficam no save"*; e, à pergunta de como fica esta decisão 4 diante disso, ~17:10: *"fica no save e ao carregar o mapa carrega do save as mudanças. no save, você organiza por mapa"*. **Leitura registrada pelo main:** a mudança vale no mapa em memória, onde as consultas a veem; o arquivo do mapa guarda só o mapa como o autor o gravou; o save guarda as mudanças separadas por mapa, e elas voltam ao mapa quando ele é carregado de novo. A lib continua sem saber o que cada mudança significa (GL-30).
5. **Versionamento do formato:** ver a seção "O terceiro contrato: DADO" da GL-26, que esta trilha obrigou a escrever.

### Mapa em regiões, carregado por partes, decidido pelo líder em 24/12/2026

**As ordens dele, verbatim:** sobre o tamanho do mapa, ~16:40, *"opcao 2. O mapa pode ser carregado aos poucos a medida que a party anda para poupar RAM/VRAM e processador?"*; à pergunta se o carregamento por partes entra já, ~17:10, *"Sim, já (Recomendado)"*; e à pergunta de como calcular a rota até um lugar que ainda não está carregado, ~17:10, *"Resumo por região (Recomendado)"*.

**A regra:** o arquivo do mapa nasce dividido em regiões, e o mapa pode ficar na memória só em parte, região por região. Para a rota até um lugar que não está na memória, o mapa guarda um resumo de caminhos por região.

**Desdobramento técnico do CTO (planos do mapa de 24/12/2026):**

- O formato reserva desde já o lugar do resumo de caminhos, e a conta dele vem com a busca de caminho.
- Quando carregar e quando descarregar é de quem consome, que sabe o que lhe interessa. A lib entrega carregar, descarregar e a lista do que entrou e do que saiu (GL-30).
- Uma consulta que toca região não carregada nunca adivinha parede nem chão: ela devolve erro com a lista das regiões que faltam.
- **Porta de mão única:** acrescentar regiões depois de existirem mapas gravados quebraria esses mapas. **Nasce em `MAP-FMT-SPEC` ou não nasce.** O desenho técnico (lado da região, índice, em que região mora cada objeto, tetos) é do CTO e mora no plano da `MAP-FMT-SPEC`.

**Desdobramento do agente:**

- A matriz continua finita e `x,y`, como em 21/08/2026. A região é o jeito de guardar e de carregar a matriz, e não uma grade infinita.
- O resumo de caminhos sai do mapa como o autor o gravou e não guarda estado de uso. A rota calculada durante o uso fica fora do arquivo, como manda a decisão 4 acima.

### Ligação, aviso e acionamento de botão, decididos pelo líder em 24/12/2026

**Origem:** à pergunta "botão na parede abre porta", ~18:01, o líder respondeu verbatim *"Opcao 1. Busque tipos de botao na web e comunidades"* (opção 1, "Ligação e aviso"). Os tipos prontos, ~18:03, foram decididos verbatim *"Todos os nove (Recomendado)"*. Texto aprovado pelo líder em 24/12/2026, ~18:07, por `AskUserQuestion`, verbatim *"Aprovo (Recomendado)"*. Entra antes da 1.0.

**A regra:** o mapa liga um objeto a outro, e o editor mostra essa ligação. O framework confere que o alvo existe e avisa o jogo quando alguém entra ou sai da área. O framework entrega os nove tipos de acionamento: uma vez; liga e desliga; com tempo; placa de pressão; toque ou tecla de interação; travado até ser liberado; vários juntos (todos ou quantidade mínima); filtro de quem aciona; e em ordem certa, em que o framework confere a ordem certa. O estado do acionamento fica no save, separado por mapa, e o arquivo do mapa não muda (decisão 4 acima). **O jogo decide o que acontece:** o framework só diz ligou ou desligou (GL-30).

### Decisões de hitbox e geometria, tomadas pelo líder em 22/08/2026

Vieram de necessidade levantada pelo `mapeditor` com pesquisa de prior art público (Godot, Unity, Box2D, Tiled, LDtk), não de material do predecessor.

1. **Tamanho do volume de colisão: coordenada relativa configurável, e por padrão ele acompanha a escala do objeto.** Quem quiser controle grava dimensão própria.
2. **Mitigação obrigatória do defeito silencioso, decidida junto:** escala **desigual** aplicada a forma **redonda** (círculo, cápsula) quebra a matemática de colisão, e o caso é estreito mas invisível. A lib **avisa alto e segue**: diagnóstico claro dizendo o que vai dar errado, sem recusar o arquivo. Não é preciosismo: a física 2D do Godot **não emite aviso nenhum** nessa situação, enquanto a 3D dele emite, e existe issue aberta lá por causa disso. **Padrão cômodo é permitido; padrão cômodo e mudo, não.**
3. **Rotação existe**, em ponto flutuante e livre (não restrita a múltiplos de 90 graus), e **o volume pode ter rotação própria** além da do objeto, para o caso de a caixa de um ataque apontar para lado diferente do desenho. Prova negativa que sustentou a decisão: o LDtk **não** tem rotação de entidade, tem três issues abertas pedindo, e um usuário precisou criar **quinze variações rotacionadas à mão** da mesma entidade para fazer uma porta giratória.
4. **Polígono côncavo não entra no formato.** Só forma simples; **quem autora o mapa é que reparte** o polígono côncavo em pedaços convexos. A biblioteca fica mais simples e rápida, e o trabalho fica com quem tem interface para fazê-lo. Consequência assumida: **todo** consumidor que grave mapa precisa saber repartir. O setor e o anel não são polígonos, e entram inteiros (decisão 5, logo abaixo).
5. **As formas de colisão são oito, decidido pelo líder em 24/12/2026:** caixa, círculo, oval, cápsula, polígono, linha fina, setor (leque) e anel. Verbatim, ~17:10, à pergunta que listava as oito, trazia o relato do `mapeditor` de que o líder tinha pedido também o setor e o anel, e dizia que a forma livre vira polígono: *"Confirmo as oito (Recomendado)"*. **Como a decisão 4 convive com elas:** o setor, de qualquer abertura, e o anel entram inteiros, cada um com conta própria. Decisão do líder, ~17:35, verbatim *"Abrir exceção (Recomendado)"*, à pergunta sobre o anel e o setor. **Desdobramento técnico do CTO:** a lista é fechada, e uma forma nova, depois de existirem mapas gravados, deixaria o leitor antigo sem abrir esses mapas. **Nasce em `MAP-FMT-SPEC` ou não nasce.**

### Identificador estável de objeto: UUID, nunca reutilizado

**Data:** 22/08/2026, decisão do líder. **Escolha dele, verbatim:** UUID.

Cada objeto do mapa carrega um **UUID** gravado no arquivo. Ele **não** é a posição do objeto na lista serializada, e **nunca é reutilizado** depois que o objeto é apagado.

**Por que UUID e não contador:** o LDtk trocou identificador numérico por um do tipo GUID na versão 1.0, com a razão escrita na documentação deles: funcionar em projeto **compartilhado por git entre vários autores**, onde dois autores criando objeto ao mesmo tempo não podem colidir. Contador só é seguro com um autor por vez.

**Por que nunca reutilizar:** é a regra literal do Tiled, *"mesmo que um objeto seja deletado, nenhum objeto recebe o mesmo id"*. A falha concreta que ela evita: um comando de desfazer antigo, ainda gravado em disco, **ressuscita por acidente** um objeto novo que herdou o identificador de um apagado.

**A evidência que sustentou a decisão, e ela é do tipo que a casa exige:** **três consumidores chegaram à mesma exigência por três derivações independentes** — o jogo, para lembrar entre sessões qual objeto já foi revelado; o editor, para distinguir volume ajustado nesta instância de volume herdado do tipo; e o editor de novo, para histórico de desfazer que sobrevive a fechar e reabrir. Três ocorrências reais é o piso que o `CONTRACT.md` §6 exige para generalizar, e aqui ele foi atingido **sem** ninguém combinar.

### Seis decisões de formato e colisão, tomadas pelo líder em 22/08/2026

Vieram de um dossiê do CTO consolidando **20 questões** de dois canais do bus: a necessidade do lado de **quem lê** o mapa (`gusworld`) e a do lado de **quem escreve** o arquivo (`mapeditor`). As seis foram por `AskUserQuestion` (GL-10), todas na recomendação do CTO. **Não são mais perguntas.** Dossiê: `/var/tmp/glintfx-plan/mapa-decisoes.md`.

1. **O registro de volume de colisão é uma LISTA por objeto**, cada volume com `{forma, offset, rotação, sensor, enabled}`. `sensor` diz se o volume **bloqueia** ou apenas **notifica** sobreposição; `enabled` é alternável em runtime pela lógica do consumidor, e é o que faz uma porta abrir e fechar **sem recarregar o mapa**. Argumento que decidiu, do `mapeditor`, verbatim: *"uma área de interação é, por definição, **maior** que o volume sólido do mesmo objeto... Se o objeto só puder ter um volume, esse caso não se representa, e o consumidor é empurrado a criar dois objetos sobrepostos para simular um."* **Porta de mão única plena:** o layout do registro de objeto é contrato de DADO (GL-26) — um-volume-embutido contra lista-contada não se troca depois sem subir o `A`.

2. **Bit `blocks_path` separado de `blocks_move`, desde a v1.** O caso real que não se representa sem ele: célula **livre para andar** por onde a busca automática de caminho **não deve** mandar ninguém (água rasa, zona de perigo). A máscara de travessia da seção anterior **não** resolve, porque ela só **desbloqueia**, nunca desencoraja. Prazo, argumento do `mapeditor` verbatim: *"a busca de caminho é de vocês, então essa separação **nasce agora ou não nasce**. Depois que a superfície pública existir, separar vira quebra."*

3. **UUID de mapa no cabeçalho, e destino de teleporte é `{map_uuid, posição}`**, não nome de arquivo. Sem isso, **renomear ou mover um arquivo quebra em silêncio todo teleporte que apontava para ele**, sem nada avisar o autor. O UUID é opaco para a lib (16 bytes não interpretados) e ainda assim dá ao editor como validar destino. Isto **corrige um default anterior do próprio CTO** (`map_ref` como string), corrigido por ele mesmo no dossiê. A regra das três ocorrências do `CONTRACT.md` §6 foi atingida por derivação independente: área estável do `gusworld`, segurança contra rename do `mapeditor`, e o nosso próprio endereçamento entre mapas.

4. **Canal de propriedades nomeadas (chave → bytes) em mapa, objeto e marcador — NUNCA em célula.** A lib guarda e devolve sem interpretar. O veto à célula é de custo: um mapa tem dezenas de milhares de células, e bolso de tamanho variável em cada uma explode arquivo e tempo de leitura. Dois consumidores pediram a mesma coisa **sem combinar** (payload opaco por objeto, do jogo; referência de tipo da paleta, do editor). Fato que sustentou o canal **sancionado**, trazido pelo `mapeditor` como fato e não como recomendação: no RPG Maker, o campo de anotação livre do autor **virou canal informal de dado de jogo**, lido por plugins de terceiros, sem validação de schema nenhuma — **quando não existe canal sancionado, um canal apodrecido nasce sozinho**.

5. **Camada única por célula na v1, RATIFICADA, com reserva normativa da evolução multicamada por chunk aditivo escrita na spec.** A decisão anterior do líder fica de pé; o que se acrescenta é o caminho escrito, porque o `mapeditor` precisa saber **agora** para não desenhar uma ferramenta de várias camadas que o formato não aceita. É aditivo puro: como o valor da célula já é opaco, camada extra é passagem sem interpretação. Prova pública que motivou: o RPG Maker MV cortou para uma camada, a comunidade sentiu como perda real, e o MZ voltou atrás.

6. **Preservação de chunk desconhecido ao REGRAVAR é exigência NORMATIVA do formato**, com **bit safe-to-copy** na taxonomia de chunk (técnica do PNG). **Pular na leitura e preservar na escrita são capacidades diferentes**, e só a primeira estava decidida: pular exige saber onde o bloco acaba; preservar exige guardar os bytes originais intactos e reemiti-los. O cenário concreto: um autor com o editor **desatualizado** abre um mapa gravado por versão mais nova e salva — sem preservação, ele **destrói em silêncio** o dado de quem tinha a versão mais nova, sem aviso nenhum, porque do ponto de vista do editor aquele bloco nunca existiu. O bit safe-to-copy distingue o chunk que pode ser copiado às cegas do que ficaria **stale** após edição; sem ele, a escolha é entre perda silenciosa e corrupção silenciosa. **É o maior porta de mão única do dossiê:** o bit mora no ID do chunk, imutável depois do primeiro arquivo gravado no mundo — **nasce em `MAP-FMT-SPEC` ou não nasce.** Julgado pela lente do DADO (GL-26), a pergunta é *"quem perde o arquivo"*, e a resposta da omissão é *"o usuário final de um terceiro, sem aviso"*. **O que conta como edição para este bit, decidido pelo líder em 24/12/2026, ~16:40:** qualquer gravação, verbatim *"qualquer gravacao"*. Gravar de novo um mapa lido, mesmo sem mudar nada, descarta com aviso todo bloco desconhecido que não pode ser copiado, e preserva sempre o que pode. **Desdobramento do agente:** a regra decide só o destino de bloco desconhecido; quando a assinatura deixa de conferir está na subseção do selo e da assinatura, abaixo.


### Ordem dos elementos no arquivo: campo explícito, decidido pelo líder em 24/08/2026

**Os elementos são gravados na ordem de um CAMPO EXPLÍCITO de ordem que cada objeto carrega**, e não na ordem em que aparecem na estrutura de quem gravou.

**O problema que isto resolve, trazido pelo `mapeditor` com o uso concreto que a GL-27 exige.** O critério anterior era "ordem da lista do modelo", e ele quebra no caso mais banal que existe num editor: **apagar um objeto e desfazer**. O mapa fica semanticamente idêntico, mas quase toda pilha de comando reanexa o objeto restaurado ao **fim** da lista, porque devolvê-lo ao índice original é bem mais difícil. O arquivo então sai diferente, o diff acusa todos os objetos seguintes como alterados, **e o portão de ida e volta byte a byte falha sem existir defeito nenhum no formato nem no escritor** — perdendo justamente a prova mais forte que o formato tem.

**Por que o campo explícito, e não a ordenação por UUID que o `mapeditor` propôs.** As duas resolvem o desfazer, e as duas honram o princípio que ele mesmo formulou e que esta casa adota: ***significado implícito em posição é a categoria de contrato que quebra em silêncio***. A diferença é o custo para o consumidor externo desconhecido (LEI ZERO): ordenar por UUID **descarta a ordem de autoria**, e numa biblioteca **2D** ordem de desenho não é caso raro — é o que praticamente todo consumidor precisa. Empurrá-la para as propriedades nomeadas transformaria uma necessidade universal em convenção que cada um resolve do seu jeito, e reabriria por baixo a divergência entre editores que publicar o escritor existe para fechar. Com o campo, **a ordem de serialização serve à revisão de mudança e a ordem de desenho serve ao jogo, sem uma sequestrar a outra**.

**Por que o desfazer não morde o campo:** o número **viaja com o objeto**, em vez de ser a posição dele. Restaurar um valor guardado é trivialmente correto; restaurar um índice não é.

**Consequências assumidas, e as duas são porta de mão única:**

- **`MAP-OBJECTS`** ganha o campo no registro de objeto — o registro é contrato **duplo**, de API e de formato, e o layout congela quando a especificação sair.
- **`MAP-FMT-CONF`** troca o critério canônico: a ordenação normativa passa a ser por esse campo. A promessa de saída canônica continua, com fundamento diferente.

**O que o `mapeditor` ganha, e era o pedido dele:** apagar e desfazer volta a ser byte-nulo, e dois editores com estruturas internas diferentes gravam o mesmo mapa byte a byte igual.

**Nota de método, registrada porque é o padrão que se quer:** ele trouxe a objeção **com o caso de uso**, e **levantou a objeção contra a própria proposta** antes que nós a levantássemos. Foi isso que tornou a contribuição utilizável em vez de discutível.

### Extensão do arquivo de mapa: `.gw.map`, decidido pelo líder em 24/08/2026

**Ordem dele, verbatim:** *"nossos os mapas terão formato proprio em .gw.map"*. Repetida por ele **depois** de eu ter apresentado a objeção abaixo, o que a torna reafirmação e não engano.

**A objeção que eu levantei, registrada porque decisão informada precisa mostrar o que foi pesado:** `gw` lê como **GusWorld**, e o formato de mapa é do **GlintFx** — biblioteca pública consumida por gente que não conhecemos (LEI ZERO). A extensão é a **identidade pública** do formato: quem adotar a biblioteca amanhã grava arquivos com o nome de um jogo alheio, e isso vira nota de rodapé permanente na documentação. É porta de mão única de fato — troca-se em código num minuto, mas não depois que existirem arquivos no disco de terceiros. Alternativa oferecida: um nome ancorado na biblioteca (`.gfx.map`, `.glintfx.map`).

**Ele reafirmou. A decisão é dele, o dado não a impede, e o assunto não se reabre por iniciativa de agente** — só por ordem dele.

**Leitura que fica em aberto e não muda a ordem:** se a intenção for que o **GusWorld** tenha um formato próprio, separado do formato da biblioteca, então `.gw.map` é o nome certo para o dele e o formato do GlintFx segue com nome próprio — seriam dois formatos, não um. Registrado como leitura possível, não como pedido de esclarecimento.

**Esclarecimento do líder em 24/08/2026, que fecha a objeção acima:** *"sim, é só a extensão"*. **Os bytes continuam sendo o formato do GlintFx**, byte a byte. Nenhuma das decisões de formato é devolvida, nenhuma porta de mão única gasta em nome de consumidor é revertida, e o papel de implementador de referência do `mapeditor` segue de pé. `.gw.map` é identidade do ecossistema **no nome do arquivo**, e nada além disso. O `mapeditor` chegou à mesma leitura por conta própria, montando o argumento contra inteiro **antes** de perguntar — e perguntou em vez de agir.

**O que fica em aberto, sem urgência e sem bloquear nada:** se a biblioteca ganhar um **segundo** formato próprio (atlas de sprite, definição de animação, pacote de asset — nenhum em escopo hoje), o sobrenome dele volta a ser pergunta. Registrado para não se redescobrir.

**Aplicação:** a extensão entra na especificação (`MAP-FMT-SPEC`) junto do magic de 8 bytes. Extensão **não** substitui detecção por conteúdo: o arquivo se identifica pelo magic, e a extensão é conveniência do sistema de arquivos.

### Selo aberto de integridade e assinatura no formato, decididos pelo líder em 22/08/2026 e 23/12/2026

**A regra em uma linha: DETECTAR no mapa, PROTEGER no save.**

**O que entra no nosso formato:** um **selo aberto de integridade**, que **qualquer um verifica** e que o editor sabe gerar. Cobre **corrupção, truncamento e edição por ferramenta errada**. **Sem chave e sem nenhum segredo dentro do formato** — a lib não gerencia segredo, e não vai passar a gerenciar. Desde 23/12/2026 entra também a assinatura do mapa publicado (parágrafo da assinatura, abaixo), que também não põe chave nem segredo no formato.

**Selo que não confere: o mapa não abre**, decidido pelo líder em 24/12/2026, ~16:40, verbatim *"REcusar sempre, avisar e mandar reeditar"*. **A regra:** o mapa não abre, e o erro diz onde está o estrago e pede que o mapa seja reeditado. **Desdobramento técnico do CTO (planos do mapa de 24/12/2026):** o "sempre" vale também para bloco opcional, e não existe leitura de recuperação; e o "avisa alto e segue" da decisão 2 de 22/08 continua valendo só para a escala desigual.

**Mapa em regiões: cada região é conferida quando é usada**, decidido pelo líder em 24/12/2026, ~23:43, por `AskUserQuestion`. À pergunta *"Ao abrir um mapa grande (no pior caso cerca de meio gigabyte), o framework confere o arquivo inteiro de uma vez ou cada região quando ela é usada?"*, ele escolheu, verbatim, *"Por região (Recomendado)"*, opção descrita como *"Abre rápido; um trecho estragado só é descoberto quando o grupo chega perto dele."* **Leitura registrada pelo main em 25/12/2026, 00:57:** a abertura confere só o índice e o framing, e cada região é conferida quando é carregada e usada. **Ainda não decidido:** em que momento se confere o selo aberto.

**Mapa cortado, conferência de cada região, ordem do fim do arquivo e o que leva chave**, decididos pelo líder em 25/12/2026, por `AskUserQuestion` (hora da resposta no transcript da sessão). Às 07:19: mapa cortado logo antes do selo, verbatim *"Recusar (Recomendado)"*: todo mapa gravado sai com selo, sem ele o mapa é recusado como estragado, e mapas de desenvolvimento são regravados; conferência de cada região, verbatim *"Sim (Recomendado)"*: cada região leva 64 bytes de conferência no índice, e o selo cobre essa lista, para o mapa abrir rápido e recusar o estragado sem ler o arquivo inteiro; ordem do fim do mapa, verbatim *"Essa ordem (Recomendado)"*: bloco de fim, depois a assinatura de quem publicou e, por último, o selo, que cobre tudo antes dele, sem volta depois da primeira gravação publicada; o selo confere a assinatura, e, se ela estragar, o mapa é recusado. Às 07:21: o "com chave" do mapa, verbatim *"Só a assinatura (Recomendado)"*: o selo continua aberto, sem chave, e confere corte e estrago; quem publica assina com chave própria; nada fica dentro do jogo. Às 07:11: região estragada achada com o mapa aberto e o jogo rodando, verbatim *"Fecha o mapa (Recomendado)"*: o mapa todo passa a ser recusado, e o jogo recebe o erro com o lugar estragado e sai do mapa, por exemplo salvando e voltando ao menu. **Leitura do registro, não dita pelo líder:** o que o selo recusa é a assinatura com bytes estragados; a assinatura inteira que não confere continua abrindo, como no desdobramento do CTO abaixo. **Segue sem decisão do líder:** em que momento se confere o selo; com a conferência de cada região no índice, a D-WP1-0594 o confere sobre o índice na abertura (INFERÊNCIA do registro).

**A assinatura do mapa publicado mora DENTRO do `.gw.map`**, decidido pelo líder em 23/12/2026, verbatim *"Dentro do .gw.map (Recomendado)"*: um arquivo só, sem invólucro por fora. **Quando ela chega**, 24/12/2026, ~17:00, verbatim *"Formato reserva já (Recomendado)"*: o lugar dela nasce com o formato, e as funções de assinar e de conferir vêm depois, com a criptografia; até lá, o mapa sai sem assinatura. **O que fica fora dela**, 24/12/2026, ~12:25, verbatim *"Marca ajustável"* e depois *"Gravada no mapa (Recomendado)"*: quem cria o mapa escolhe a marca que diz o que fica fora da assinatura; a marca fica gravada no mapa e coberta pela assinatura; e quem confere lê a marca no mapa, nunca de parâmetro. **A chave nunca é do framework:** a assinatura é por par de chaves; quem publica assina com a chave privada dele, quem confere usa a pública, e as duas vêm de quem chama, como manda a fronteira de 25/08/2026, mais abaixo.

**Desdobramento técnico do CTO (planos do mapa de 24/12/2026):** a marca é o começo do nome de uma propriedade, e as propriedades de mapa, objeto e marcador cujo nome começa por ela ficam fora da assinatura. A chave que confere é pública, e saber dela não permite assinar. O selo responde se os bytes estão inteiros, e a assinatura responde se aquele é o mapa publicado; por isso o mapa cuja assinatura não confere continua abrindo, e quem consome decide o que fazer. A assinatura deixa de conferir quando muda o que ela cobre, e não porque o mapa foi gravado de novo. O algoritmo é escolha técnica do CTO, padrão e testado contra vetores oficiais, como manda a emenda de 25/08/2026.

**Assinatura do mapa, decidida pelo líder em 23/12/2026 (texto do main, preservado):** a assinatura fica **dentro do `.gw.map`** (verbatim: *"Dentro do .gw.map (Recomendado)"*), e entra **antes da 1.0**. Nenhum segredo fica dentro do formato — a lib não gerencia segredo, e não vai passar a gerenciar.

**O que NÃO é responsabilidade nossa:** a proteção contra trapaça mora no **save do jogador**, que é arquivo do consumidor, não nosso.

**A frase que fechou a decisão, vinda do `mapeditor`:** *"editar mapa num jogo que distribui editor é **uso legítimo**; trapaça é editar o save"*. O corolário técnico, registrado como fato e não como opinião: **em projeto com o fonte publicado, DETECTAR alteração é alcançável e IMPEDIR não é.** O `mapeditor` proibiu por lei, do lado dele, desenhar qualquer mecanismo que prometa impedir edição, e declarou que **nunca** nos mandará pedido de assinatura com chave embarcada.

**Consequência de escopo:** qualquer proposta futura de DRM, chave embarcada ou ofuscação no formato de mapa **é achado de revisão**, não feature — e a razão está escrita aqui para não precisar ser redescoberta. A assinatura do mapa publicado, com as chaves vindas de quem chama, é feature (acima); assinatura com segredo dentro da biblioteca continua achado (fronteira de 25/08/2026, abaixo).

**Consequência de escopo:** qualquer proposta de DRM, chave embarcada ou ofuscação no formato de mapa **é achado de revisão**, não feature — e a razão está escrita aqui para não precisar ser redescoberta. A assinatura decidida em 23/12/2026 (ver acima) não entra nessa regra.

**Porta de mão única:** o selo mora na taxonomia de bloco, ao lado do bit safe-to-copy da decisão 6, e o bloco da assinatura nasce junto com ele. **Nasce em `MAP-FMT-SPEC` ou não nasce.** A escolha do algoritmo concreto é do CTO, dentro da lei de dependência zero (GL-07) e implementada em casa.

### EMENDA de 25/08/2026 — a fronteira nomeada substitui a proibição absoluta

**Decisão do líder por `AskUserQuestion`, depois de contra-argumento do CTO apresentado antes, como a LEI DAS LEIS exige.** Esta emenda **não apaga** o que está acima — ela corrige uma premissa falsa e troca uma proibição por uma fronteira. **Leia as duas partes juntas.**

**O fato novo, verbatim do líder:** *"QUero criptografado pois não quero ninguem editando saves e mapas canonicos. O mapeditor, é ferramenta interna, para me ajudar a fazer os mapas pois um modelo llm já provou (você) que os mapas ficam todos errados, como por exemplo um poste no meio da rua"*.

**O que isso derruba:** a frase que fechou a decisão acima dizia *"editar mapa num jogo que **distribui editor** é uso legítimo"*. **O jogo não distribui o editor** — ele é ferramenta interna. A premissa era falsa, e com ela cai a conclusão de que edição de mapa é uso legítimo.

**O que isso NÃO derruba, e é importante não confundir:**

- **O selo aberto continua no formato**, e continua certo. Ele serve o **consumidor externo desconhecido** que quer mapa em claro com detecção de corrupção, e esse consumidor não deixou de existir.
- **O corolário técnico continua fato:** *em projeto com o fonte publicado, DETECTAR alteração é alcançável e IMPEDIR não é.* Isso é propriedade do fonte publicado, não da premissa do editor — vale com editor interno ou distribuído.

**A fronteira que substitui a proibição absoluta:**

| | |
|---|---|
| ✅ **Mecanismo, sim** | a biblioteca pode fornecer **envelope selado** e **primitivas criptográficas padrão** implementadas em casa |
| ⛔ **Segredo, não** | a chave **sempre** vem de quem chama. A lib **não** guarda, não gera política, não deriva de identidade, não embarca chave |
| ⛔ **Impedimento, nunca prometido** | nenhuma documentação nossa dirá "impede". O que se entrega é **detecção garantida** e **encarecimento verificável** |

**Por que fronteira e não simplesmente apagar a linha** — o argumento é do CTO e o líder o acatou: a cláusula original existia para impedir que a lib prometesse o que não pode cumprir e para mantê-la fora do negócio de segredo. **Apagá-la sem substituta abriria precedente** para alguém, adiante, propor DRM de verdade citando esta emenda. A fronteira nomeada conserva a proteção e libera só o que foi decidido.

**O que continua sendo achado de revisão, e não feature:** DRM, ofuscação de binário, chave embarcada, assinatura com segredo dentro da biblioteca, algoritmo criptográfico **inventado** por nós, e qualquer "embaralhamento" vendido como cifra. **Ou padrão de verdade, testado contra vetores oficiais, ou nada.**

**Onde a cifra mora, e isto preserva tudo que já foi congelado:** o envelope fica **POR FORA** do formato de mapa. Um mapa cifrado é o envelope embrulhando os bytes do mapa. Magic, taxonomia de bloco, bit safe-to-copy e selo aberto ficam exatamente como estão, e nenhuma porta de mão única reabre. **A assinatura não é o envelope:** desde 23/12/2026 ela mora dentro do `.gw.map`, num bloco do próprio formato (subseção do selo e da assinatura, acima).

**A divisão de responsabilidade, que envelheceu e agora está corrigida:** o texto acima diz que *"a proteção contra trapaça mora no save do jogador, que é arquivo do consumidor, não nosso"*. **Não vale mais**, porque a lei do jogo consumidor obriga a criptografia a vir de nós, e o líder quer o mapa canônico protegido também. **A divisão correta é: mecanismo é da biblioteca; chave e política são do consumidor.**

**O que o líder decidiu sabendo, e fica escrito para ninguém redescobrir:** ele confirmou que **o jogo SERÁ distribuído publicamente**. Como a AGPL obriga quem nos linka a publicar o próprio fonte, **o caminho por onde a chave chega fica visível**. Contra edição casual — inclusive de uma criança que usa editor de texto e git — a cifra resolve **inteiro**. Contra quem tem depurador, **não resolve**, e quando **um** publica a ferramenta de trapaça, **todo curioso a herda**. Ele decidiu com os três níveis na mesa. **Isto tranca a porta de vidro, e a porta de vidro é a que estava sendo arrombada.**

### O requisito que veio de um consumidor humano, e o que ele virou

Em 21/08/2026 o **Gus Dragon** pediu, nomeando o GlintFx: *"GlintFx e Mapeditor façam blocos especiais pra isso"*. O mecanismo genérico que sustenta o pedido, e que **não** nomeia nada do jogo:

- **A célula carrega dois campos separados**, um com a semântica de arte ou terreno e outro com a **marcação opaca do autor do mapa**. São separados porque a marcação é independente da arte.
- **Toda consulta aceita uma máscara de travessia.** Célula bloqueante cuja marca casa com a máscara conta como transponível **só naquela consulta**, por ator, sem estado. A lib nunca sabe o que a marca significa.
- **"Parede rachada" e "porta do chefe" nunca aparecem na lib.** São bits que o consumidor nomeia. Propor bit nomeado dentro da biblioteca é violação desta lei e achado de revisão.

**Lição de método registrada:** necessidade descrita em palavras por um consumidor é insumo **legítimo**; copiar o que a lib antiga fazia continua **proibido** (GL-01 e GL-28). A diferença é a forma, não a origem.

---

## §6 — Render e gráfico

**Origem:** `GODS_LAWS.md` GL-31, 21/08/2026, decisão do líder.

**A API gráfica do GlintFx é OpenGL 3.3 core.**

**Por quê, na razão que decidiu:** roda **nativo nas duas plataformas** (por EGL no Linux, por WGL no Windows), sem camada de tradução, o que preserva a lei de dependência zero (GL-07). E o piso de placa de vídeo é amplo, o que importa quando a base de consumidores é **aberta e desconhecida** (LEI ZERO).

**O que foi recusado, e por quê:** OpenGL 4.x traz recursos que um render 2D de quadrados não exige e corta máquina mais velha de consumidor que não conhecemos. OpenGL ES 3.x **não existe no Windows** sem camada de tradução de terceiro, e isso colide de frente com a GL-07.

---

### Teclado e mouse — ordem do líder, 06/09/2026

**Decisão do líder, 25/12/2026, 00:41 (hora do date), por AskUserQuestion, verbatim "Fica sem a função (Recomendado)"** (vale desde 23/12): a contagem de botões do mouse fica sem a função. O pedido de 06/09 foi retirado; o texto abaixo, de 06/09, fica como histórico. 

**Verbatim dele:**

> *"teclado deve ser o informado pelo SO, não precisa novo detector. Mouse deve ser capaz de entender o máximo possível de botoes que o SO registrar nativamente, sem app acessório de mouse com botoes extras"*

**Teclado — RESOLVIDO por ele em 06/09/2026, por pergunta direta, depois de o CTO nomear a ambiguidade em vez de presumir.** Havia duas leituras, e uma delas **revogaria a lei de 21/08** (parser próprio) trazendo de volta a dependência que ela tirou. **Resposta dele: o parser CONTINUA.** A trilha `KEYMAP-*` é o **leitor** do que o sistema informa — **parser não é detector**. ⚠️ **E "não precisa novo detector" vira PROIBIÇÃO EXPLÍCITA de adivinhar:** identificar teclado físico, deduzir layout por hardware ou região, embutir mapa próprio quando o sistema já deu um, e enumerar teclados. **Nada disso estava planejado** — o escopo não muda, só ganha as proibições escritas.

**Mouse:** a biblioteca entende **o maior número possível de botões que o sistema registrar nativamente**.

⚠️ **A fronteira, ESCLARECIDA por ele em 06/09/2026, e o esclarecimento muda o desenho.** Verbatim: *"se o app do mouse fizer o SO expor mais botoes sem que glintfx precise enxergar esse app, tudo bem. Mas nossa lib não pode ligar diretamente ao app do fabricante do mouse. Isso não faz sentido."* **Ou seja: a linha não é onde os botões nascem, é COM QUEM a biblioteca fala.** Se o programa do fabricante ensina o sistema a expor dez botões, a biblioteca lê os dez pelo caminho normal do sistema e está tudo certo — ela nem sabe que aquele programa existe. **O proibido é a biblioteca conversar com o programa do fabricante**: nada de biblioteca específica de marca, protocolo proprietário ou detecção de software de terceiro. **A biblioteca fala com o sistema, e só.**

⚠️ **Consequência a honrar no contrato:** o número de botões **varia por sistema e por dispositivo**, então a resposta honesta para "quantos botões tem" é medida, nunca fixa — e o consumidor precisa conseguir perguntar o que existe, em vez de assumir cinco.

---

### Opções gráficas — ordens do líder, 06/09/2026 (as quatro, verbatim)

> *"o framework deve perceber placa grafica compartilhada e dedicada"*

> *"glintfx deve dar ao consumidor opcao de reduzir performance grafica para poupar placa grafica, ou subir performance, de maneira manual, oferecer opcao de auto-choice e detectar multiplas placas para entregar ao consumidor quando ele solicitar. Não sei se expliquei direito"*

> *"quero v-sync como opcao"*

> *"quero o maior numero possivel de opcoes graficas"*

**O que está pedido, decomposto (leitura do orquestrador, a confirmar com ele):**

1. **Escolha manual de nível de desempenho** pelo consumidor: baixar para poupar a placa, ou subir.
2. **Modo automático** ("auto-choice") como alternativa ao manual.
3. **Detecção de múltiplas placas**, entregue ao consumidor **quando ele solicitar** (sob demanda, não imposta).
4. **Sincronia vertical como opção.**
5. **O maior número possível de opções gráficas.**

⚠️ **A tensão que o orquestrador levantou ao líder, e que precisa de resposta antes de congelar:** "o maior número possível de opções" e "a menor promessa possível" (a regra que esta casa vem aplicando, e que salvou a decisão de dimensão zero) **puxam em direções opostas**. Cada opção que entra na superfície pública é contrato para sempre; retirar é quebra.

✅ **DECIDIDO pelo CTO em 06/09/2026 (D-W6b-16 a 21):** o número de opções cresce **sem congelar N campos fixos**. A superfície congela **a forma de pedir uma opção e de perguntar se ela existe neste sistema**; as opções entram por lista que **só cresce**, como o registro de propriedades de estilo desta casa já faz. ⚠️ **E a parte que resolve a dor de verdade:** pedir opção que **não existe neste sistema** é **recusado pelo nome**, nunca degradado em silêncio — veio de dor relatada, em biblioteca onde pedir sincronia adaptativa **falha e manda tentar outro valor** sem dizer o que houve. **Toda opção declara QUANDO vale** (só na abertura, ao vivo, ou só leitura), para o menu do consumidor rotular "exige reiniciar" **sem manter tabela própria**.

⚠️ **Fatos de ambiente que qualquer desenho tem de honrar, medidos em 06/09/2026:** o executor do servidor **não tem placa** (roda por software, `llvmpipe`, medido na sonda), e **nenhum executor nosso tem máquina com duas placas**. O contrato precisa de resposta honesta para **"não há placa dedicada"**, **"não dá para saber"**, e **"esta opção não existe neste sistema"**.

---

### Placa gráfica compartilhada e dedicada — ordem do líder, 06/09/2026

**Verbatim dele:**

> *"o framework deve perceber placa grafica compartilhada e dedicada"*

**Estado:** requisito **aceito e pendente de desenho**. Foi dado enquanto a porta de mão única do contexto gráfico (`gltfx_gl_context`, fatia 2 da W6b) ainda **não estava congelada** — a janela exata em que ele cabe sem quebrar superfície publicada.

✅ **DECIDIDO pelo CTO em 06/09/2026 (D-W6b-13/14/15), e reconfirmado por pesquisa de mercado e de dores:** a versão 1 **informa**, não escolhe. O consumidor pergunta o tipo de placa em uso e o nome do renderizador; **`desconhecido` é resposta legítima** ("o sistema não disse"), nunca chute. ⚠️ **Escolher ficou de fora com razão medida, e a pesquisa a endureceu:** no Windows a escolha depende de símbolo exportado **pelo executável do consumidor** — dentro de uma biblioteca compartilhada **não funciona**, e há relato de quem ficou sem saída por isso — e desde 2020 o próprio sistema sobrepõe; no Linux, o mecanismo que o mercado usa **falha justamente sob Wayland**, e o modo de falha dele é **cair em software sem avisar**. **A porta fica reservada** no descritor de abertura, aceitando só "sem preferência" e **recusando o resto pelo nome**, até existir a fatia que a honre.

⚠️ **Fatos de ambiente que qualquer desenho tem de honrar, medidos em 06/09/2026:** o executor do servidor **não tem placa nenhuma** e roda por software (`llvmpipe`, medido na sonda). Nenhum executor nosso tem máquina com duas placas. Portanto o contrato precisa de resposta honesta para **"não há placa dedicada"** e para **"não dá para saber"**, e a prova da parte que depende de hardware duplo é do tipo que esta casa já usa: **medir e imprimir, sem asseverar**, declarando o que só a máquina de um usuário mede.

---

## §7 — Entrada e periféricos

### Parser XKB próprio

**Origem:** `GODS_LAWS.md` GL-06 (duplicada por dúvida de classificação, não decisão do líder — a lista de escopo mínimo do parser é fato de produto, mas também é dimensionamento de trabalho; não separei os dois com confiança).

<!-- DUP-BLOCK:L06-XKB:START -->

**Data:** 21/08/2026, verbatim: *"usaremos nosso parser de keymap proprietario"*.

O compositor entrega o keymap em texto XKB por file descriptor. **Nós escrevemos o parser.** `libxkbcommon` está fora, mesmo instalado na máquina.

**Aplicação:** escopo mínimo do parser, para não subestimar a fatia: keycode para keysym, níveis e grupos de modificador, latch e lock, sequência de compose e tecla morta, keysym para UTF-8.

<!-- DUP-BLOCK:L06-XKB:END -->

### Entrada determinística: promessa pública

**Origem:** `GODS_LAWS.md` GL-35, 23/08/2026, decisão do líder. **Origem do pedido:** cobrança do Gus Dragon na discussion 7 do bus, item (1), endereçada nominalmente ao GlintFx e ao GusWorld.

**A entrega de evento de entrada é uma PROMESSA PÚBLICA do contrato: determinística, sem duplicação e sem reordenação.** Nasce com teste que a prova, antes de existir a implementação (GL-20).

**O caso concreto que a originou, e ele não é teórico:** o jogador aperta confirmar duas vezes rápido numa tela de carregamento que dura vários quadros, e entra em dois saves ao mesmo tempo. O Gus Dragon descreveu o bug e escreveu que **a lib e o consumidor são os dois responsáveis** — e estava certo. A divisão, mudada pelo líder em 25/12/2026, é esta:

- **Do framework, nos menus prontos dele:** a primeira escolha vale e a tela para de aceitar outras até terminar. Vale para toque, mouse, teclado e controle, sem o jogo fazer nada.
- **Do framework, no save:** um save carregado pelo framework sempre substitui o anterior inteiro, sem misturar e sem o jogo fazer nada. A pergunta de 14:19 tratou só da regra da primeira escolha, e esta garantia vale como a resposta de 13:05 a deu.
- **Do consumidor:** as regras próprias de tela de carregamento continuam com o jogo, fora dos menus prontos do framework. Pedir que a lib cuide delas exigiria que ela entendesse a tela de carregamento de cada jogo, conceito de jogo que a **GL-02** recusa.
- **Nossa, e é o que esta lei fixa:** se o mesmo evento chegar duas vezes, ou se a ordem variar entre quadros, **o guarda do consumidor deixa de ser suficiente** — ele estaria filtrando um comando duplicado que nunca deveria ter existido.

**Emenda de 25/12/2026, decisões do líder por `AskUserQuestion`.** Às 13:05 (hora da resposta no transcript da sessão), à pergunta do Gus Dragon sobre tocar em dois saves ao mesmo tempo, a proposta foi, verbatim: *"Proponho que o framework garanta: num menu, a primeira escolha vale e a tela para de aceitar outras até terminar; e um save carregado sempre substitui o anterior inteiro, nunca mistura. Adotamos?"* Resposta, verbatim: *"Sim, sempre (Recomendado)"*, com a descrição *"Vale para toque, mouse, teclado e controle, sem o jogo fazer nada."* Às 14:19, a pergunta de lei, verbatim: *"A regra “no menu, a primeira escolha vale” contraria um texto seu do plano, que diz que esse cuidado é do jogo, não do framework. Você confirma a troca?"* Resposta, verbatim: *"Confirmo a troca (Recomendado)"*, com a descrição *"O framework cuida nos menus prontos dele; regras próprias de tela de carregamento continuam com o jogo. O texto antigo é atualizado."* O texto antigo, que deixava esse guarda inteiro com o jogo, saiu daqui pela L-67 global; o registro está em `docs/decisions/decisoes-autonomas-2026-12.md`, nas entradas de 25/12/2026, 13:05 e 14:19. Linha `MENU-FIRST-CHOICE` do `TODO.md`.

**Por que virou promessa escrita e não "qualidade de implementação":** promessa dá ao consumidor em que se apoiar ao desenhar a lógica dele, e dá a nós um teste guardando. E é **barato agora**, porque não existe uma linha de código de entrada escrita — depois, endurecer vira quebra e afrouxar vira perda silenciosa.

### Cursor, áudio, gamepad, compose — as quatro decisões de 23/08/2026

**Origem:** `GODS_LAWS.md` GL-36 (migrada inteira), 23/08/2026, quatro decisões de escopo do líder por `AskUserQuestion`. **Não são mais perguntas** — os itens correspondentes saem de `🎨 Pendente design`. Em 06/12/2026, o líder trocou a decisão 2 e complementou a 3, e em 25/12/2026 mudou de novo a 2; a data e o texto dele estão em cada uma.

1. **Cursor do ponteiro (`WL-POINTER`): as DUAS opções, e quem escolhe é o consumidor.** Ou a lib lê o **tema de cursor do sistema**, e o ponteiro fica igual ao resto do desktop do usuário (inclusive o tema grande de quem depende dele por acessibilidade), ou o **consumidor fornece a própria imagem**. Nenhuma das duas é imposta. A leitura do tema depende de como classificamos a biblioteca de cursor do Wayland sob a **GL-07** — se ela não contar como API do SO, lemos o formato de arquivo em casa.

   **Complementos de 11/12/2026, duas decisões do líder por `AskUserQuestion`.** A decisão acima continua valendo inteira. **Às 20:53 (D-WP1-0489), verbatim:** *"Ler o tema do sistema (Recomendado)"*. Num compositor sem o protocolo cursor-shape-v1, pelo qual o programa pede a forma do ponteiro e o compositor a desenha, a lib lê o tema de cursor do sistema, o que inclui o tamanho de acessibilidade, e a seta própria da lib só aparece sem tema e sem imagem do consumidor. **Às 21:08 (D-WP1-0490), verbatim:** *"Leitor nosso (Recomendado)"*. A leitura do formato Xcursor e a busca de tema são feitas em casa, sem a libwayland-cursor, e a **GL-07** não muda, o que responde à condição da decisão acima: o formato é lido em casa. A fatia é a `POINTER-CURSOR-THEME` do `TODO.md`.

2. **Áudio no Linux (`AUD-BACKEND`): o PipeWire como caminho principal, com um segundo caminho e com som direto na placa.** No Linux, o caminho principal do som é o PipeWire, e o PipeWire fala com o ALSA. Um segundo caminho, escrito em casa e sem biblioteca externa (**GL-07**), fala com o PipeWire pela porta dele que imita o PulseAudio, e faz tocar o jogo compilado todo estático e o empacotado em Flatpak; falar por essa porta conta como falar com o PipeWire. Onde não há PipeWire nenhum, ou falta essa porta, o som vai direto até a placa. Num jogo comum, se o caminho principal falhar ao abrir, o framework tenta o segundo, e o jogo fica sabendo qual caminho usou. Só no som direto na placa, o som não passa sozinho para o fone plugado: fica onde está, e o jogo é avisado.

   **Origem: três decisões do líder de 25/12/2026, às 13:09 (hora da resposta no transcript da sessão), por `AskUserQuestion`, que mudaram a ordem de 06/12/2026.** As perguntas saíram de um parecer do CTO que respondia à resposta do líder de 12:48, verbatim *"Não quero sem som no linux"*.
   - **Segundo caminho.** Pergunta, verbatim: *"Para o jogo compilado todo estático (e o empacotado em Flatpak) ter som, criamos o segundo caminho, pela porta do PipeWire que imita o PulseAudio? Ele continua falando com o PipeWire, sem biblioteca externa."* Resposta, verbatim: *"Criar (Recomendado)"*, com a descrição *"Vale como “só PipeWire”. Estático e Flatpak passam a tocar."*
   - **Lei do som, marcada [LEI], com o argumento contra antes das opções (LEI DAS LEIS).** Pergunta, verbatim: *"[LEI] E onde não há PipeWire nenhum, ou falta aquela porta: mantém a sua ordem de falar só com o PipeWire? Contra desfazer: nenhuma distribuição da lista fica sem ele, o som direto na placa vale para um programa por vez e custa mais."* Resposta, verbatim: *"Abrir até a placa"*, com a descrição *"Sempre há som, mesmo sem serviço nenhum. Mais completo e mais caro."* A opção recomendada era *"Manter a ordem (Recomendado)"*.
   - **Se o caminho principal falhar.** Pergunta, verbatim: *"Num jogo comum, se o caminho principal do som falhar ao abrir, ele tenta o segundo? Antes você disse “sem caminho reserva”."* Resposta, verbatim: *"Tentar o segundo (Recomendado)"*, com a descrição *"Muda a sua resposta anterior; o jogo fica sabendo qual caminho usou."*

   A ordem de 06/12/2026, que punha o som só no PipeWire, saiu daqui pela L-67 global, que manda apagar o que o líder revoga, como já tinha saído o texto de 23/08/2026. O registro das duas quebras está em `docs/decisions/decisoes-autonomas-2026-12.md`: a de 06/12/2026 na entrada D-WP1-0311, e a de 25/12/2026 na entrada de 13:09.

   **Complemento de 25/12/2026, 14:51 (hora da resposta no transcript da sessão), por `AskUserQuestion`.** Pergunta, verbatim: *"O último recurso do som (direto na placa, sem serviço de som) não consegue passar sozinho para o fone quando ele é plugado. Antes você pediu “troca e avisa”. Aceita a exceção nesse caso?"* Resposta, verbatim: *"Aceitar e avisar (Recomendado)"*, com a descrição *"Só nesse último recurso o som fica onde está, e o jogo é avisado."* É exceção, só nesse caminho, à resposta de 07:16 de que o som passa para a saída nova e o jogo recebe um aviso (linha `AUD-BACKEND`, critério D17).

   **Leitura do CTO, inferência e não palavra do líder:** "Abrir até a placa" é a opção L3 do parecer, que soma o PulseAudio de verdade ao som direto na placa pelo kernel, como último recurso, só quando nenhum servidor de som responde. O som direto na placa toca um programa por vez, não aparece no controle de volume do sistema e não segue o fone trocado, e a paridade de efeito (**GL-04**) só se mantém declarando essas diferenças ao consumidor. Antes da primeira linha desse caminho, uma sonda prova que o servidor do CI carrega a placa de som falsa; se não carregar, esse caminho volta ao líder. Parecer: `.trabalho/pesquisa-2412/decisao-som-sem-excecao-2512.md`, local.

3. **Gamepad (`GP-MAP`): só o cru e a dedução própria. NENHUM banco de dados.** A lib entrega eixos e botões numerados mais o identificador do aparelho, e por cima disso deduz um layout genérico do que o próprio dispositivo declara. **Banco de mapeamento não entra**, nem de terceiro nem nosso.

   **Complemento de 06/12/2026, decisão do líder por `AskUserQuestion` às 09:05, verbatim:** *"Direto, com foco, compositor depois (Recomendado)"*. A decisão acima continua valendo inteira. O complemento diz de onde a biblioteca lê o controle no Linux:
   - O controle é lido direto do kernel **só enquanto a janela do jogo tem foco**. Sem foco, os eventos do controle são descartados e o estado volta a neutro. Para quem joga, o efeito é que, com o jogo em segundo plano, o controle não mexe em nada dentro dele, e um botão que estava apertado quando o foco saiu não fica preso.
   - Quando existir um protocolo de controle do compositor, e ele for suportado pelos compositores dos sistemas da GL-04, ele vira o caminho principal, e a leitura direta fica de reserva.
   - O contexto: o líder perguntou se o controle devia passar pelo compositor. Pela pesquisa do main, não existe protocolo Wayland de controle aceito nem suportado; existe só a proposta `game-controller-v1`, no merge request 244 do `wayland-protocols`, ainda aberta. O sistema dá ao usuário sentado na máquina acesso ao controle pelo `uaccess` do systemd, o mesmo caminho do SDL e do Steam, e nega o acesso direto ao teclado.
   - A prova do descarte sem foco é critério de pronto do `GP-EVDEV`, num teste de seam com foco simulado: o teste de ponta a ponta exigiria injetar evento pelo kernel, o que a GL-09 proíbe.

   **Exceção de 10/12/2026, 13:24, decisão do líder por `AskUserQuestion` (D-WP1-0434), fechada à decisão 3:** o reconhecimento do controle pelo modelo vale só para os dois modelos de Joy-Con e nada mais; qualquer outro modelo volta ao líder. Verbatim: *"Só para os Joy-Cons (Recomendado)"*. Os Joy-Cons juntos ou separados pelo jeito de segurar, verbatim: *"O jogador, pelo jeito de segurar"*. A primeira resposta, *"Juntos ou separados, dependendo de como"*, chegou incompleta e foi esclarecida pela segunda. A mesma exceção está na GL-36 do `GODS_LAWS.md`, na emenda de 10/12/2026.

4. **Compose e tecla morta (`KEYMAP-COMPOSE`): ler o arquivo de dados do sistema.** A tabela padrão vive em pasta cujo nome carrega "X11" por história, e o líder decidiu que **ler um arquivo de texto não é usar X11** — a **GL-05** proíbe o protocolo, a biblioteca e o backend, não um arquivo de dados.

---

## §8 — Nomes de efeitos e propriedades (`gltfx-`)

**Origem:** `/var/tmp/glintfx-plan/nomes-decididos-lider-no_mdash.md`, 26/08/2026. **Copiado sem editar, sem resumir e sem corrigir pontuação** — as descrições do mundo são texto do líder, verbatim. **Ordem documental do líder, respeitada abaixo:** *"essas descricoes poeticas devem entrar na documentacao antes da descricao do efeito, de maneira a cotextualizar o nome"* — a descrição do mundo vem primeiro, a técnica depois, dentro de cada entrada.

> ORDEM DOCUMENTAL DO LÍDER, verbatim: *"essas descricoes poeticas devem entrar na
> documentacao antes da descricao do efeito, de maneira a cotextualizar o nome."*
> Ou seja: na doc pública, a descrição do mundo vem PRIMEIRO, a descrição técnica depois.

### Convenção de nome, FECHADA pelo líder em 26/08/2026

| O quê | Forma | Exemplo |
|---|---|---|
| **Nossa propriedade** | `gltfx-` mais Iniciais_Maiusculas com sublinhado | `gltfx-Light_Shine` |
| **Nosso efeito** (valor de animação) | `gltfx-` mais minúsculas com sublinhado | `gltfx-living_pulse` |
| **Qualquer palavra do padrão web** | nome e forma DO PADRÃO, sem marca nenhuma | `background-color`, `oklch()`, `mix-blend-mode` |

**A maiúscula distingue propriedade de efeito** (verbatim do líder: *"gltfx-[Iniciais_Maiusculas] para diferenciar dos efeitos"*), ou seja: o que se escreve à ESQUERDA dos dois pontos leva maiúscula; o que se escreve à DIREITA fica minúsculo.

**Marca só no que o padrão não tem.** O líder considerou prefixar também as palavras recentes do padrão (`oklch`, `mix-blend-mode`, `image-rendering`) e **recusou**, mantendo a decisão anterior. Verbatim: *"Nenhuma, volto à decisão anterior"* e *"deixa o padrao"*. Motivo que pesou: trecho de CSS copiado da web continua funcionando numa folha `.gfss`.

**Prefixo é `gltfx-`**, o mesmo dos tipos públicos `gltfx_err` e `gltfx_rslt`, e NÃO `glintfx-`.

### Propriedades nossas (2)

#### gltfx-Light_Shine
O Brilho. Quando o programa é gravado no naipe, ele não cria luz do nada. Rouba. O mini-computador da carta abre um canal fino para o fluxo de mana-fibra que corre pelas muralhas do reino e captura apenas a porção mais limpa, a que ainda não foi contaminada por sombra ou por código sujo. Essa luz pura é então forçada a se condensar na superfície da carta, como orvalho digital que se recusa a se espalhar. O resultado é o brilho. Não o fogo. Não o clarão de explosão. O brilho controlado: a runa acende, as bordas do naipe ganham um contorno que parece molhado de prata viva, e qualquer objeto ou criatura que a carta toque herda o mesmo resplendor por alguns ciclos de execução. É o programa que os bardos usam quando querem que algo seja visto sem ser destruído, quando a magia precisa iluminar sem queimar. Na mesa, a carta não estala. Ela apenas começa a suar luz. Um suor frio, constante, que não consome a própria fonte. Enquanto o programa roda, o brilho permanece. Quando o ciclo termina, a luz some de uma vez, como se alguém tivesse fechado a tampa de um lanterna-runa. É o primeiro programa que quase todo aprendiz grava. Porque é simples. Porque é bonito. Porque ensina a carta a respirar luz sem pedir permissão ao sol.

#### gltfx-Chaos_Seed
A Semente do Caos Primevo. Não é um número. É o grão roubado do instante anterior à primeira instrução. Quando o programa é depositado na carta, ele enterra esse grão no registrador mais fundo. Dali brotam sequências que mudam se você piscar. Dados de combate, gotas de chuva digital, o lado em que a moeda-runa cai, tudo nasce dessa semente. Os bardos mais velhos dizem que ela cheira a ozônio e a folha queimada. Quando a carta ativa, um único ponto de luz irregular aparece no verso, como uma estrela que se recusa a ficar no mesmo lugar.

### FORA da folha (decidido)

- **Corpo-limite dos glifos**: NÃO entra na folha. É ajuste do motor, definido na inicialização da biblioteca.

### Presets de LUZ (12)

- **gltfx-living_pulse** — O Pulso Vivo. O foco não é só a luz, é o fato de que ela carrega vida. O brilho sobe e desce como batimento cardíaco distante, quase inaudível. Não é o brilho de magia ativa. É o brilho de presença. Quando a carta é ativada sobre algo que espera, o objeto ou a criatura passa a ter um leve pulsar de luz que diz: "ainda estou aqui". Útil para indicar estado de idle vivo, sem parecer que o programa está prestes a explodir.
- **gltfx-low_throb** — O Latejar Fraco. Aqui o foco é a fraqueza. Os dois pulsos rápidos são curtos, quase sem força. A luz mal sobe e já cai. Depois vem a pausa longa, pesada, como se o coração precisasse juntar coragem para bater de novo. Ideal para indicar vida baixa sem gritar. A carta não grita. Ela lateja. E quem entende o ritmo sabe que o tempo está acabando.
- **gltfx-gentle_call** — O Chamado Suave. O nome carrega a intenção. O brilho não é só visual: é convite. A onda é contínua, constante, um pouco mais viva que a respiração de espera. A carta parece dizer "venha ver" sem nunca levantar a voz. Ideal para tutoriais, pistas, objetos que o jogador deve notar sem que o mundo grite. A luz não pisca. Ela respira mais depressa, só isso.
- **gltfx-pain_fade** — O Desaparecer da Dor. O nome mais lento. O programa grava o golpe como uma subida brusca e depois entrega toda a atenção à descida. A luz sobe rápido e demora a voltar ao zero, como se a dor ainda estivesse se arrastando para fora do corpo. O silêncio depois do fade é quase tão forte quanto o clarão inicial. AJUSTE DECIDIDO: descida mais longa (o clarão fica contido, para não confundir com o alert_cut).
- **gltfx-alert_cut** — O Corte de Alerta. O foco está no corte. A luz não sobe: ela aparece. Não desce: ela some. Como se alguém tivesse cortado o fluxo de mana-fibra com uma faca. O ritmo é seco, absoluto. Qualquer coisa que a carta toque passa a piscar como aviso final. Não é convite. Não é lembrete. É o último sinal antes da ação.
- **gltfx-torch_tremor** — O Tremor da Tocha. Lembra o fogo de verdade: a chama que dança sem nunca repetir o mesmo movimento. A luz sobe e desce de forma imprevisível, com pequenas falhas e recuperações súbitas. Qualquer fonte de luz que a carta toque passa a tremer como tocha real. Os bardos dizem que este é o programa que os guardas das masmorras antigas usavam para fazer as tochas parecerem vivas, e um pouco perigosas. USA A SEMENTE.
- **gltfx-sweep_glow** — A Varredura de Brilho. O programa mais limpo. Uma faixa de luz nasce numa borda da superfície e caminha até a borda oposta, constante, sem pressa. Quando chega ao fim, pode recomeçar ou desaparecer. Ideal para itens raros, equipamentos novos, pontos de interesse que merecem ser vistos. A carta parece ser limpa por uma mão invisível de luz.
- **gltfx-dust_spark** — A Faísca da Poeira. O foco está na poeira mágica. Os picos de luz são pequenos, rápidos e imprevisíveis, como se partículas invisíveis estivessem sendo atingidas por um feixe de mana. A luz aparece, some, reaparece noutro lugar. A superfície ganha a aparência de poeira mágica flutuando e cintilando. Os bardos dizem que é o que os alquimistas antigos usavam para fazer seus pós brilharem sem precisar de fogo. USA A SEMENTE.
- **gltfx-residual_heat** — O Calor que Resta. O nome mais preciso. A luz varia tão devagar e tão pouco que parece quase estática. Mas quem presta atenção percebe a oscilação fraca: o último calor que ainda não se foi. Qualquer superfície ganha o aspecto de algo que queimou e ainda não esfriou por completo. Ideal para brasas, ou o rastro de magia de fogo que ainda não dissipou. USA A SEMENTE.
- **gltfx-power_rise** — A Subida de Poder. A luz não sobe de golpe. Ela sobe. Ciclo após ciclo, mais intensa, mais presente, até o pico. Quando estoura, a liberação é clara: o poder acumulado sai de uma vez. Quando a carta toca um personagem ou arma que está carregando um ataque, o brilho conta a história inteira: o esforço, a espera, e o momento em que tudo é liberado.
- **gltfx-ripple_step** — O Passo da Ondulação. O nome mais visual. A luz salta de elemento em elemento como uma ondulação que se afasta do ponto inicial, e cada novo passo demora um pouco mais. O atraso crescente cria a sensação de que a onda está se dissipando enquanto avança. A superfície parece respirar em sequência, de dentro para fora, cada vez mais lenta. Ideal para propagação suave ou revelação gradual. AGE SOBRE CONJUNTO, NÃO SOBRE UM ELEMENTO.
- **gltfx-volt_shine** — O Brilho de Volt. O foco está na voltagem. A luz é alta, cortante e artificial. Não aquece. Ilumina de forma agressiva, como se a superfície estivesse sob alta tensão. Qualquer objeto ganha o aspecto de algo ligado à rede: vivo de eletricidade, não de fogo. Os bardos das cidades baixas dizem que este é o programa que os grafiteiros de runas usam para fazer suas marcas brilharem de noite sem precisar de tocha. (É o que era chamado de neon; receita de 4 camadas embutida.)

### Presets de MOVIMENTO (10)

- **gltfx-deny_jitter** — O Jitter da Negação. O nome mais nervoso. O tremor é rápido, irregular nas bordas, e termina com o retorno forçado à posição original. Parece que o elemento tentou escapar e foi puxado de volta. Qualquer tentativa inválida ou golpe recebido faz a superfície (ou o corpo) tremer de lado a lado antes de se recompor. Os bardos dizem que é o programa que os portões antigos usavam quando alguém tentava passar sem a chave certa: tremiam e recusavam.
- **gltfx-touch_spread** — A Expansão do Toque. O foco está no espalhamento. A onda circular parte do ponto tocado e cresce de forma contínua, levando consigo um leve brilho ou distorção. O movimento é claro: nasceu aqui, está indo para lá. Quando a carta toca um botão ou uma área interativa, a onda confirma o contato e se espalha até se dissipar. Útil para feedback de toque limpo e legível.
- **gltfx-leap_stretch** — O Esticar do Salto. O nome mais voltado para a partida. No momento em que o objeto deixa o solo, ele se alonga verticalmente, como se a força do impulso puxasse o corpo para cima. No pouso ele se achata, mas o momento mais marcado é o esticar. O salto ganha tensão visual: o corpo se estica na subida e se comprime na queda. Os bardos da animação antiga dizem que é o programa que faz o movimento parecer vivo em vez de mecânico.
- **gltfx-pop_scale** — O Pop de Escala. O programa mais limpo. O elemento aumenta de tamanho de forma brusca e imediatamente começa a voltar ao tamanho original. O movimento é curto, legível e satisfatório. Qualquer botão, ícone ou número que a receba "estoura" para fora e se recompõe. Ideal para feedback de clique, item coletado ou valor que sobe. A carta não explica. Ela só cresce e volta.
- **gltfx-drop_bounce** — O Quique da Queda. O foco está na chegada. O elemento parece ter sido solto e quica várias vezes, perdendo altura a cada impacto, até se estabilizar. O movimento carrega peso. Quando a carta toca um item que acaba de ser recebido ou um aviso que entra na tela, ele aterrissa com quiques sucessivos e cada vez menores. Útil para dar sensação física de "chegou".
- **gltfx-world_tremor** — O Tremor do Mundo. O nome mais amplo. O programa trata a tela como o próprio mundo visível. Tudo treme junto: personagens, cenários, interface. A sacudida é global. Qualquer explosão ou impacto pesado faz o jogador sentir que o chão sob os pés (e sob os olhos) cedeu por um instante. Os bardos das câmeras antigas dizem que é o programa que separa o golpe local do desastre verdadeiro. MECANISMO DIFERENTE DO deny_jitter: sacode tudo, não um elemento.
- **gltfx-reveal_in** — A Revelação. O programa mais limpo. O elemento começa invisível ou em escala zero e progride até ficar completamente visível e no tamanho final. O movimento é contínuo e legível. O painel se abre ou o item aparece como se estivesse sendo revelado pela primeira vez. Ideal para aberturas de interface, itens descobertos ou qualquer coisa que precise nascer na tela de forma clara.
- **gltfx-reveal_out** — A Revelação Invertida. O oposto direto de gltfx-reveal_in. O elemento começa inteiro e progride até desaparecer por completo: opacidade, escala ou ambos. O movimento é contínuo e legível. O painel se fecha ou o item some como se estivesse sendo recolhido de volta ao vazio. Ideal para fechamentos de interface, itens consumidos ou avisos que terminam.
- **gltfx-afterimage** — A Imagem Residual. O nome carrega o eco. As cópias não são apenas rastros: são imagens residuais, fantasmas do instante anterior. Mais fracas, mais transparentes, elas ficam para trás e se apagam em sequência. Quando a carta toca um personagem veloz ou um golpe, o movimento deixa um rastro de "ainda estava ali". Útil para reforçar a sensação de velocidade extrema ou de impacto que corta o ar.
- **gltfx-hover_idle** — A Espera em Suspensão. O foco está no estado de idle. O elemento paira no lugar com um movimento vertical suave, como se estivesse suspenso por uma força invisível. A oscilação é pequena e constante. Quando a carta toca um item colecionável ou um objeto que espera interação, ele ganha esse sobe-e-desce paciente. Útil para indicar "estou aqui, pode me pegar" sem gritar.

### Recusado

- **Alarme cadenciado** (pulso rápido e duro em ritmo fixo): NÃO ENTRA. O gltfx-alert_cut cobre.

---

## §9 — Empacotamento e artefatos

### Extensão de artefato: `.so`/`.dll` para binário, própria para dado

**Origem:** `GODS_LAWS.md` GL-38 (migrada inteira), 24/08/2026, decisão do líder: *"mantenha .so e .dll"*, depois de perguntar se a extensão da biblioteca dinâmica podia ser trocada.

**O artefato binário do GlintFx usa as extensões que o sistema operacional espera: `.so` no Linux e `.dll` no Windows. Não se inventa extensão para binário.**

**A linha que esta lei traça, e ela vale para tudo:**

- **Arquivo de DADO é nosso.** Extensão própria é legítima e barata — é o caso do `.gw.map`.
- **Artefato BINÁRIO pertence à cadeia de ferramentas do sistema.** Trocar a extensão dele é brigar com o mundo inteiro sem ganhar nada.

**O que foi MEDIDO nesta máquina antes de decidir, e não deduzido:** uma biblioteca compilada como `libtst.gwso` **funciona**, mas `gcc -ltst` responde *"não foi possível localizar -ltst"*. Só linka com `-l:libtst.gwso`, que é **sintaxe exclusiva do GNU** e quebra em qualquer outra cadeia. O cache de bibliotecas desta máquina tem **3.531 entradas**, todas na convenção `.so`.

**No Windows** — registrado como **não medido**, por não haver a plataforma aqui: o carregador aceita qualquer extensão se o nome exato for dado, mas ele **acrescenta `.dll` sozinho** quando o nome vem sem extensão, e toda ferramenta de inspeção, instalador e depurador assume `.dll`.

### Embutimento no Windows: a lib garante o runtime encontrável

**Origem:** `TODO.md`, linha `EMBED-DLL` (W2), 25/08/2026, `AskUserQuestion`. **Movida em 26/08/2026.**

**A biblioteca põe o artefato de runtime onde o consumidor que a EMBUTE consegue encontrá-lo, no Windows** — mecanismo nosso, **ligado por padrão** quando embutida. Decisão do líder entre resolver pelo consumidor, só documentar a receita, oferecer opção, ou consertar só o teste. Ele foi na forma mais forte: **o consumidor desconhecido nunca deve ver este problema.**

**O fato que motivou:** quem faz `add_subdirectory` e constrói compartilhado no Windows **constrói, linka, e o programa não sobe** — o carregador do Windows só procura ao lado do executável, e no Windows não existe o equivalente ao caminho que o CMake embute sozinho no Linux.

#### EMENDA de 28/08/2026 à decisão 5: dezesseis unidades, e DUAS categorias novas

**Origem:** a fatia `GFSS-VALUE` foi implementar a decisão 5 e o agente reportou, sem que ninguém tivesse pedido, que **o texto dizia "treze" e a lista somava doze**. O líder pediu para **ver a lista** antes de decidir, conferiu item a item, e ampliou.

**O erro de contagem:** eram **doze** mesmo, e o "treze" era resquício de quando a porcentagem ainda contava como unidade, antes de ela virar categoria própria em 26/08. **O número está corrigido; a lista de doze que ele aprovou nunca esteve errada.**

**Quatro unidades ACRESCENTADAS por decisão dele em 28/08/2026, total agora DEZESSEIS:**

| Unidade | O que é | Por que entrou |
|---|---|---|
| `vmin`, `vmax` | o menor e o maior lado da janela | Mantêm a interface proporcional quando a janela muda de forma. Sem elas, todo consumidor refaz a conta à mão e erra em tela vertical. |
| `ch` | largura do algarismo zero da fonte | Largura medida em caracteres; casa com a estética de terminal do consumidor conhecido. |
| `lh` | a altura de uma linha de texto | Espaçamento em múltiplos de linha em vez de pixels soltos. |

**Recusadas, com razão declarada, para ele não gastar decisão de novo:** `cap`, `ic` e `Q` são de nicho tipográfico ou de impressão; a família de unidades de janela "pequena, grande e dinâmica" existe **só por causa da barra do navegador de celular**, que não temos.

**⚠️ E DUAS CATEGORIAS NOVAS, decididas por ele em 28/08/2026. Verbatim: _"entram agora"_.**

O achado que as trouxe: a decisão 5 fechava **cinco** categorias, mas o líder tem **vinte e dois efeitos nomeados**, dos quais **dez são de movimento**. Movimento exige **ângulo** (girar) e **tempo** (duração, atraso), e **nenhum dos dois é comprimento**. Eram categorias inteiras faltando, no mesmo nível de "número" e "porcentagem".

⚠️ **Por que não podia esperar:** categoria é **porta de mão única**. Acrescentar categoria depois **quebra folha já escrita** por quem consome. As unidades concretas de cada uma estão em desenho pelo CTO, sob a GL-43 (busca antes de decidir).

**Sobre porcentagem virar unidade, cogitado e NÃO adotado:** reverteria a decisão dele de 26/08 de que porcentagem é categoria própria que **nunca vira comprimento na leitura**. A razão original continua de pé: **porcentagem de quê?** depende da propriedade, e guardar como comprimento obrigaria a resolver cedo demais, com a informação errada.

**Em desenho, por pedido dele nesta mesma conversa:** porcentagem como **operador que aninha com função** (poder escrever "metade da largura da janela" sem saber o número), e uma **função de composição de laço** (repetições mais intervalo). ⚠️ **As formas que ele escreveu são ILUSTRAÇÃO, não especificação** — ele mesmo marcou assim: *"essa 'sintaxe' foi exemplo, não sei o padrão"*.

**Impacto declarado:** `GFSS-VALUE` (`d47dff7`) foi entregue com **cinco** categorias e **doze** unidades. **Precisa ser emendada antes de fechar.**

**GFSS-VALUE-2, execução (28/08/2026) — refação sob ciclo TDD correto, mais o escopo ampliado nas seis decisões acima.** A revisão adversarial de `d47dff7` aprovou o código, mas barrou a fatia por questão de LEI: o autor admitiu que desenho e teste nasceram juntos, prova de mordida veio depois por mutação, e a GL-20 é taxativa ("sem exceção"). O líder mandou refazer com o ciclo correto — vermelho real, por execução, antes de cada verde — e ampliar o escopo no mesmo movimento. Entregue como três etapas, cada uma com o vermelho mostrado antes do verde:

1. **Naturezas** — `angle` e `time` entram no enum `gltfx_gfss_value_kind` (7 no total). Vermelho: falha de compilação real (`'angle' is not a member of ...`). Verde: `gfss_value_test` 100%.
2. **Unidades** — quatro unidades de ângulo (`deg rad grad turn`), seis de tempo (`ms s min h ns frames`, as cinco grafias do padrão mais `frames`), e as dezesseis de comprimento (as doze antigas mais `ch lh vmin vmax`).

   ⚠️ **CORREÇÃO (28/08/2026, mesma sessão, mais tarde no dia):** a frase original deste item — *"cada família teve vermelho por execução real (falha de asserção, não só falha de compilação) antes do verde correspondente"* — **é falsa para a sub-parte ângulo/tempo**. O registro citado como prova (`/var/tmp/glintfx-plan/red2-units.log`, carimbo 08:54:02) mostra erro de **compilação** (`'gltfx_gfss_angle_unit' does not name a type`) — e o commit `e579ad6`, de 08:53:40, **vinte e dois segundos ANTES**, já continha esse mesmo tipo, com todos os membros, no header. O vermelho registrado contradiz o que já estava commitado; não sustenta a alegação de "vermelho por execução real" para ângulo/tempo. A alegação sobre a sub-parte **comprimento** (12→16) foi medida à parte, mesma sessão, ver bloco "CORREÇÃO 2" logo abaixo do quarto par vermelho-verde: ao contrário de ângulo/tempo, o ciclo dela SUSTENTA (cronologicamente sólido, sem contradição com o que já estava commitado) — mas a frase geral erra a caracterização dela também, por outro motivo.

   **Refeito honestamente nesta mesma data**, em worktree isolado (`/var/tmp/glintfx-red2-redo`, a partir de `e579ad6`, nunca tocando a árvore compartilhada), em quatro pares vermelho-verde reais, cada um com timestamp antes/depois provando a ordem:
   - **Ângulo, comportamento de parsing** — teste que só referencia os tipos (não `name()`), red genuíno por asserção (`deg.ok` falso, `/var/tmp/glintfx-plan/redo-A1-angle-parse-RED.log`, 09:58:27) antes da tabela de busca entrar em `value_parse.cpp` (`redo-A2-angle-parse-GREEN.log`, 09:59:10).
   - **Tempo, comportamento de parsing** — mesma forma, red genuíno (`ms.ok` falso, `redo-B1-time-parse-RED.log`, 09:59:37) antes da tabela de tempo (`redo-B2-time-parse-GREEN.log`, 10:01:25).
   - **Round-trip `name()`** — vermelho aqui é honestamente de **LINK** (`undefined reference to gltfx_gfss_angle_unit_name`/`..._time_unit_name`, `redo-C1-red-build.log`, 10:01:55), não de asserção — declarado como tal, não maquiado; verde após `value_kind.cpp` implementar as duas funções (`redo-C2-name-GREEN.log`, 10:02:31).
   - Cobertura fechada (GL-40, todas as 4 + todas as 6 unidades), teste dedicado de `frames` sem conversão de 60 Hz, teste de colisão `min`/`min()`, e o guardrail de isolamento entre as três naturezas foram acrescentados por cima do mecanismo já verde, sem vermelho fabricado (o guardrail de isolamento, em particular, é consequência de desenho, não comportamento novo — mesma honestidade que o item 3 abaixo já registrava para esse caso). Suíte completa da árvore isolada: 58/58 (`redo-D2-final-ctest-shared.log`, encerrado 10:0x).
   
   Todos os logs citados ficam em `/var/tmp/glintfx-plan/` (scratch, não versionado) como evidência; o código de produção real (`60b23f5`) **não foi alterado** por esta correção — ele já estava certo, aprovado por duas revisões e por mutação. O que estava errado era só o registro de como o ciclo TDD daquela sub-parte foi (não foi) provado.

   ⚠️ **CORREÇÃO 2 (28/08/2026, mesma sessão, ainda mais tarde no dia) — a sub-parte comprimento (12→16), fechando a lacuna que a CORREÇÃO acima deixou explicitamente aberta.** Medida pelo mesmo método: o que o commit `e579ad6` já continha, quando o registro foi escrito, e se as duas coisas são compatíveis.

   **Resultado: o ciclo SUSTENTA.** Ao contrário de ângulo/tempo, `git show e579ad6:include/glintfx/gfss/value.hpp` confirma que o enum `gltfx_gfss_length_unit` tinha, naquele commit, só os 12 membros ORIGINAIS (`px dp em rem ex vw vh in cm mm pt pc`) — `ch`, `lh`, `vmin`, `vmax` **não existiam**. `git show e579ad6:tests/gfss_value_test.cpp` confirma que o arquivo de teste, no mesmo commit, **também não referenciava** nenhum dos quatro. O registro `/var/tmp/glintfx-plan/red4-lengthunits.log` (carimbo 08:57:42, **depois** de `e579ad6` às 08:53:40 e **antes** de `60b23f5` às 09:06:39) mostra erro de compilação genuíno — `'ch' is not a member of 'glintfx::style::gltfx_gfss_length_unit'` — que só é possível se o teste foi editado para referenciar os quatro novos membros **antes** de o enum ganhá-los, exatamente a ordem que a GL-20 exige. `green4-lengthunits.log` (08:58:53) mostra o mesmo teste passando depois de `value.hpp`/`value_parse.cpp`/`value_kind.cpp` ganharem os quatro membros e a fiação correspondente. `full-build-after-angle-time.log` (08:57:11, um checkpoint de build completo logo antes do red) e a sequência `full-build-units.log`/`full-ctest-units.log`/`static-build-units.log`/`static-ctest-units.log` (08:59 a 09:06, todos antes do commit) mostram o trabalho de comprimento acontecendo numa janela contígua, sem lacuna nem log fora de ordem. **Nenhuma contradição encontrada; nenhuma refação necessária** — diferente de ângulo/tempo, aqui não há worktree isolado nem par vermelho-verde novo para registrar, porque o par antigo já é honesto.

   **Mas a frase geral erra a caracterização mesmo assim, só que por outro motivo.** "Falha de asserção, não só falha de compilação" **não descreve** o que `red4-lengthunits.log` de fato mostra: é uma falha de **compilação** (`'ch' is not a member of...`), não uma asserção em tempo de execução (`result.ok` falso). Não é fabricação nem viola a ordem cronológica — é a MESMA classe de vermelho que a etapa 1 (linha acima, "Naturezas") já usa sem disputa, e a mesma classe que a CORREÇÃO acima documentou como honesta para o round-trip `name()` de ângulo/tempo. A lei GL-20 pede "execute e veja falhar", e um `ninja` que para no `cc1plus` com erro de compilação **é** uma execução que falhou — a linha exigida por GL-20 está do lado de dentro, não do lado de fora. A frase geral só erra ao alegar UNIFORMEMENTE, para as três famílias, um tipo de vermelho ("falha de asserção, não só falha de compilação") que nenhuma das três efetivamente teve nesta forma: naturezas foi compilação (documentado, sem disputa), comprimento foi compilação (agora confirmado), e só ângulo/tempo teria sido assertivo — se o registro citado para eles não fosse, ele próprio, impossível pela ordem do commit (ver CORREÇÃO acima).

   **Conclusão desta segunda correção:** endosso a sub-parte comprimento como ciclo TDD genuíno e cronologicamente sólido; corrijo apenas a frase-guarda-chuva do item 2, que generalizava "falha de asserção" para as três famílias quando duas delas (comprimento e, na descrição correta, naturezas) sempre foram de compilação. Nenhum código de produção foi tocado por esta segunda correção — o achado é só sobre o registro.
3. **O resto** — a decisão do achado 6 (ver abaixo), a semântica de `frames` provada por teste dedicado, o guardrail de três vias (comprimento/ângulo/tempo nunca se confundem), o renome do diagnóstico `known_length_unit` → `known_dimension_unit`, e o experimento de enumeração fechada da GL-40.

**A decisão do achado 6, feita explicitamente, não por descuido:** comprimento, ângulo e duração são **dimensões fisicamente incompatíveis**, e a fatia NÃO os mistura atrás de um enum ou struct compartilhado. `gltfx_gfss_angle` e `gltfx_gfss_time` nasceram como tipos e enums **próprios** (`gltfx_gfss_angle_unit`, `gltfx_gfss_time_unit`), nunca uma extensão de `gltfx_gfss_length_unit`. A razão está escrita no cabeçalho de `include/glintfx/gfss/value.hpp`: um consumidor que pudesse escrever um comprimento com o valor de enum que na verdade significa "graus" receberia um valor que o TIPO afirma ser comprimento mas é ângulo — exatamente o defeito de mistura silenciosa que a decisão 5 original já nomeava para número/inteiro/comprimento, estendido aqui à mesma razão.

**A semântica de `frames` (decisão 3), implementada no limite exato que essa fatia cobre:** o campo `gltfx_gfss_value::duration` preserva a magnitude **exatamente como escrita** — `"3frames"` decodifica para magnitude `3.0`, unidade `frames`, nunca `50.0` (o valor convertido a 60 Hz). A conversão da referência fixa de 60 Hz para nanossegundos, e a duplicação de frame por monitor real, é trabalho do `GFSS-RESOLVE` futuro — esta fatia só registra `frames` como um lexema válido da natureza tempo, sem fazer nenhuma aritmética de 60 Hz.

**O diagnóstico único renomeado:** `known_length_unit` virou `known_dimension_unit` — o parser de dimensão agora tenta três famílias fechadas em sequência (comprimento, ângulo, tempo) antes de falhar, e nomear a falha como "esperava comprimento" seria alegar mais do que o parser realmente determinou (GL-27). Pré-1.0, sem consumidor externo, sem custo de migração.

#### As seis decisões de 28/08/2026 sobre ângulo, tempo e cadência

Nascidas de o líder ter pedido para **ver a lista** de unidades e ter percebido que faltavam categorias inteiras. Desenho do CTO sob a GL-43, com 31 fontes, em `/var/tmp/glintfx-plan/valor-angulo-tempo.md`.

**1. Tempo se escreve com a grafia do padrão: `h`, `min`, `s`, `ms`, `ns`.** ⚠️ **Isto CONTRARIA o verbatim inicial dele** (*"sec, mili-sec"*), e ele mudou depois de ver o custo: usar grafia própria faria a biblioteca **rejeitar toda folha escrita no padrão**, o oposto da razão pela qual ele mesmo aceitou as unidades físicas. **Milissegundo é o padrão quando a unidade é omitida**, e esse padrão mora **no esquema da propriedade**, nunca na leitura: número cru continua sendo número, e a decisão 5 de 26/08 sai intacta.

**2. Ângulo entra com as quatro do padrão:** grau, radiano, grado e volta. Mesmo precedente: não rejeitar folha padrão. As três menos usadas custam quase nada, são conversão fixa.

**3. `frames` ENTRA como unidade, com a semântica que o LÍDER definiu**, e ela resolve a objeção que tinha sido levantada. Verbatim: *"entra, mas calculado com o monitor. padrao seria 60[Hz] e pedir 3 realmente duraria 50ms, mas se o monitor tiver 144, faria a conversao com duplicacao de frame se necessário, para durar os mesmos 50ms. Seria na pratica uma unidade relativa ao refresh-rate, sem dar ao consumidor o trabalho de calcular."*

Ou seja: **referência fixa de 60 Hz, duração preservada em qualquer monitor**, e o motor faz a conversão. O autor escreve no vocabulário de animador e **não faz conta**. ⚠️ **Consequência declarada a ele:** com isso `frames` é apelido de duração, e **não** significa "um quadro real desta tela"; esse segundo sentido, se for querido, é outra coisa.

**4. O laço ESTENDE a propriedade do padrão, com barra como separador.** Verbatim: *"opcao 1"*.

- `animation-iteration-count: 3` continua sendo **o padrão puro, intocado**.
- `animation-iteration-count: 3 / 4s` são três repetições com quatro segundos de pausa entre elas.

**A barra é o separador do próprio padrão** para valores de significados diferentes numa declaração (tamanho de fonte com altura de linha, posição com tamanho, raio horizontal com vertical). Vírgula não serve: ali já significa lista de animações distintas.

⚠️ **A metade da pausa NÃO EXISTE no padrão** — a proposta equivalente morreu em 2011. É ganho real, não reimplementação.

**O custo foi apresentado e ele respondeu com uma decisão de produto**, verbatim: *"colocamos na documentacao e fazemos maior publicidade mostrando que melhoramos uma funcao sem quebrar o produto original, mantendo compatibilidade"*. A objeção era que estender palavra do padrão não avisa o leitor de que há extensão nossa; a resposta dele transforma isso em argumento de divulgação, que **só se pode fazer porque o valor único continua sendo o padrão puro**.

**5. Porcentagem como operador: NÃO precisa de mecanismo novo.** O exemplo dele, *"metade da largura da janela"*, **já se escreve** com uma das unidades que ele acabou de aprovar. O caso geral é a família de funções de cálculo do padrão. **Recusada** a função de base nomeada, por duplicar o que as unidades já fazem.

**6. Relógio do processador: NÃO é exposto.** Verificado, não suposto: o relógio monotônico do sistema **é** o contador do processador convertido. Expor o cru daria número não-portátil **sem ganho de precisão nenhum**.

---

#### REQUISITO NOVO, e é o produto mais valioso desta rodada: a animação anda na cadência real da tela

**Origem:** o líder explicou o raciocínio por trás da pergunta das frequências. Verbatim: *"vsync conta o que tem em cada máquina é uma propriedade muito necessaria atualmente para animacoes nao desperdicarem processamento. foi sobre isso que raciocinei outras contagens de frequencia"*.

⚠️ **O requisito dele não é uma unidade: é desempenho da biblioteca.** E ele se resolve **no laço principal**, não na folha de estilo. Se o laço avança a animação na cadência em que a tela **realmente apresenta**, o desperdício **some por construção**, e o consumidor ganha escrevendo em milissegundo. Como unidade, protegeria só quem soubesse usá-la; como requisito do laço, **protege todo consumidor**.

**O mecanismo existe e foi confirmado com fonte:** a especificação do Wayland manda o compositor **não sinalizar** o aviso de "pode desenhar" para superfície invisível, e o Firefox usa exatamente isso. Logo: **janela oculta não computa nada**, e **taxa variável é acompanhada por construção**, em vez de combatida por um laço de intervalo fixo.

**Fica escrito para a fatia de laço e apresentação nascer com isto**, não ser remendada depois: passo **medido**, nunca assumido; janela oculta não computa; teste no container da GL-09.

##### ⚠️ `gltfx-Time_Loop` é NOME COMERCIAL, não é palavra de folha de estilo

**Decisão do líder, 28/08/2026, verbatim:** *"o NOME do nosso produto será gltfx-Time_Loop, mas não será usado assim em linha de programação, apenas um nome fantasia comercial para anunciar a funcao, NESTE CASO"*.

**O que isso quer dizer, e o aviso existe porque o erro seria natural:**

| Onde | O que se usa |
|---|---|
| **Em folha de estilo, no código** | `animation-iteration-count: 3 / 4s` — a palavra do padrão, estendida com a barra. **Nada de `gltfx-Time_Loop` aqui.** |
| **Em documentação, anúncio, material de divulgação** | **`gltfx-Time_Loop`**, o nome da função como produto. |

⚠️ **A convenção de nomes do §8 NÃO se aplica a este caso.** Ali, `gltfx-Iniciais_Maiusculas` é a forma de uma **propriedade nossa que se escreve na folha**. Aqui a grafia é a mesma **por escolha de marca**, e o objeto é outro: é o nome pelo qual a função é **anunciada**, não pelo qual é **invocada**.

⚠️ **Ao próximo agente que ler isto:** se você encontrar `gltfx-Time_Loop` num documento e for tentado a criar a propriedade correspondente, **não crie**. Ela não existe por decisão explícita. A funcionalidade já tem forma, e é a extensão da palavra do padrão. **Criar a propriedade produziria duas maneiras de dizer a mesma coisa**, que é o que a régua de legibilidade da GL-28 existe para evitar, e desfaria o argumento de divulgação que sustenta a decisão 4: *"melhoramos sem quebrar"* só vale enquanto a palavra usada for a do padrão.

**O líder delimitou o alcance com a própria voz:** *"NESTE CASO"*. Não é regra geral para nomear tudo; é a decisão de marca desta função.

### As três decisões de abertura da onda seguinte  `[28/08/26 - 15:14:12]`

Levadas ao líder antes de a onda abrir, pela cadência da GL-34. As três eram dele por natureza: uma muda **o que a biblioteca aceita**, e duas são **porta de mão única**.

#### 1. Mistura de caminho absoluto e relativo no empacotamento: **RECUSAR, com erro claro**

**Verbatim:** *"Recusar a mistura, com erro claro"*.

Quem instala pode escolher onde a biblioteca fica. Misturar caminho **absoluto** para a parte compilada com **relativo** para os cabeçalhos gerava um descritor que **aponta os cabeçalhos para um lugar vazio**. Defeito **pré-existente**, achado de raspão em 27/08 e deixado intocado por estar fora do mandato de quem o viu.

**A instalação passa a falhar na hora, dizendo o que está errado.** ⚠️ **Custo aceito, declarado a ele:** um empacotador que hoje faça isso sem perceber **passa a ser barrado**, e terá de escolher um dos dois estilos.

**A razão que decidiu, e é de distribuição:** o erro só aparecia **na máquina de quem consome**, longe de nós. Falhar na instalação é falhar onde alguém pode consertar.

#### 2. Identificador de propriedade do formato de estilo: **APPEND-ONLY, nunca renumerar**

**Verbatim:** *"Sempre no fim, nunca renumerar"*.

Propriedade nova entra **no fim** da lista, e **nenhum identificador já publicado muda de valor**. Folha e código escritos antes continuam válidos **para sempre**.

⚠️ **Custo aceito:** a lista fica na **ordem histórica**, não na ordem lógica; quem a ler vai encontrar itens relacionados longe uns dos outros. A alternativa (reorganizar em virada de versão grande) foi recusada: **quebraria quem guardou o identificador antigo**, e nos obrigaria a avisar e migrar.

#### 3. Contrato público de janela: **desenhar já pensando nos cinco sistemas**

**Verbatim:** *"opcao 1, lembrando que linux é apenas wayland"*.

Antes de escrever, o arquiteto **levanta o que cada um dos cinco alvos exige** e desenha a forma que serve a todos. ⚠️ **Custo aceito:** a fatia demora mais para começar. **Em troca, o adaptador de Windows não descobre tarde que a forma não serve** — e essa é a classe de erro que custa nos cinco de uma vez.

⚠️ **RESSALVA DELE, e ela é reforço de lei, não novidade:** *"linux é apenas wayland"*. **Não existe X11 no levantamento.** Ao enumerar o que "o Linux exige", o que vale é **exclusivamente o protocolo Wayland** — nada de acomodar, prever ou deixar espaço para o sistema de janelas antigo, nem sequer como caso hipotético que "não custa nada". Isto é a **GL-05**, e ele a reafirmou no exato momento em que o risco de a esquecer era maior: um levantamento de "o que cada plataforma exige" é onde a suposição de X11 entraria sem ninguém notar.

---

### As seis decisões da manhã de 02/09  `[02/09/26 - 09:29:21]`

Levadas ao líder por pergunta formal, depois de ele cobrar: *"onde estao as decisoes? ou vai quebrar a lei de novo?"*. Eu tinha listado as decisões em prosa e **oferecido** levá-las, o que não é levá-las. A cobrança está certa e o registro dela fica aqui.

#### 1. Condição de estado que o contrato não sabe responder: **RECUSAR NA LEITURA DA FOLHA**

**Escolha dele:** *"Recusar na leitura da folha"*.

Uma folha de estilo pode escrever a condição que vale **enquanto a caixa de texto ainda mostra o texto de dica**. O leitor de folha a aceita, mas nenhuma das oito perguntas que a biblioteca faz ao programador sabe responder por ela: a regra é aceita, **nunca pega, e ninguém é avisado**.

**Passa a falhar na hora de carregar a folha, com erro visível.** Não mexe no contrato dos oito, que o líder fechou com *"aceito tudo"*.

⚠️ **Custo aceito, declarado a ele:** uma folha hoje aceita passa a ser recusada. Hoje isso não atinge ninguém, porque não há consumidor publicado; depois da 1.0 atingiria.

**A razão que decidiu:** aceitar e nunca casar é falha silenciosa, o mesmo defeito que esta casa consertou na noite anterior no caso das maiúsculas. Falhar onde alguém vê vale mais que funcionar pela metade em silêncio.

#### 2. Pedido do GusWorld (luz e sombra sobre personagem vindas do motor): **ACEITAR, COM A POSIÇÃO NA FILA DECLARADA**

**Escolha dele:** *"Aceitar, com a posição na fila declarada"*.

Vira item do planejamento, com a dependência dita na cara: só anda **depois que o desenho 2D existir**. Eles haviam dito que preferem um não a um trabalho pendurado; o líder escolheu a fila com prazo honesto em vez do não.

#### 3. Maiúsculas em folha de estilo: **CONFIRMADA a regra do CTO**

Nome de elemento e de condição de estado ignoram maiúsculas; nome de classe e identificador são exatos. **O que a linguagem define dobra a caixa, o que o autor escolhe é exato.**

#### 4, 5 e 6. As três que congelam superfície pública: **CONFIRMADAS as três**

- **A biblioteca pede a LISTA de classes** do elemento, em vez de perguntar se ele tem uma classe específica. Mantém aberta a porta de um dia explicar **por que uma regra pegou**, que a outra forma fecharia para sempre.
- **Contar filhos vê o conteúdo, navegar filhos vê só elementos.** É o que faz um parágrafo de texto puro ter conteúdo e zero filhos navegáveis, e as regras de "vazio" e "primeiro filho" se comportarem como o autor espera.
- **A visão de um elemento carrega três ponteiros**, o terceiro dizendo de qual árvore ele veio. Quem guarda a árvore como lista de índices usa a biblioteca sem mudar a própria estrutura. Oito bytes por visão, nada por chamada.

---

### Paridade de comportamento entre sistemas  `[02/09/26 - 10:35:24]`

**Ordem do líder, verbatim:** *"O comportamento deve ser igual em qualquer OS para todas as ondas/fatias entregues"*.

**Alcance, fixado por ele no mesmo dia:** *igual e provado em cada sistema onde a fatia existe*. Não basta a biblioteca se comportar igual: **cada fatia entregue prova isso em cada sistema**. Verificação que some num sistema é comportamento que ninguém confere lá.

**O caso concreto que a ordem já pegou, medido e não suposto:** a falha no meio da leitura de um arquivo é verificada **só no Linux**. Se aquele ramo de erro quebrasse no Windows, ninguém saberia. Virou o item `ASSET-PARITY-WIN`.

**A primeira consequência de escopo, decidida por ele:** *"Só entrego janela quando os dois sistemas tiverem"*. A janela do Wayland e a do Windows deixam de ser duas fatias em ondas diferentes e passam a ser **uma entrega só**, na mesma onda. `WIN-WINDOW` saiu da onda W10 para a W5.

⚠️ **Custo aceito e declarado a ele antes da escolha:** a onda cresce bastante; o lado Windows será escrito **sem compilador de Windows nesta máquina**, provado só pelo servidor; e o trabalho do Wayland que já está pronto **fica guardado** até o par ficar pronto.

**A alternativa que ele descartou:** a função existir nos dois desde já e recusar no Windows com erro claro, o que manteria a entrega do Wayland andando ao custo de um intervalo em que a mesma chamada abre janela num sistema e recusa no outro.

**Onde a lei mora:** refundida na GL-04 do `GODS_LAWS.md` deste projeto, que já era a lei de plataformas, em vez de virar entrada nova. O gatilho dela foi ampliado: dispara agora também ao **fechar qualquer fatia** e ao **escrever ramo condicional por sistema**, não só ao mexer no CI.

### Paridade, dois refinamentos do líder  `[02/09/26 - 11:19:54]`

**1. Onde a onda trabalha: ramo próprio com pedido de incorporação aberto.**

Fato medido antes de perguntar: o servidor **só** roda em envio para a linha principal, pedido de incorporação, ou disparo manual. Empurrar um ramo de trabalho sozinho **não** roda nada. Como o código de Windows será escrito sem compilador de Windows aqui, ele vai quebrar o servidor algumas vezes antes de acertar, e no regime de hoje cada quebra ficaria na linha principal pública.

**Escolha dele:** *"Ramo de trabalho com pedido de incorporação aberto"*. Cada envio ao ramo roda os dezoito trabalhos; a linha principal nunca fica vermelha; a onda entra por incorporação ao fim, que ele já autoriza após o verde. ⚠️ **Custo aceito:** o repositório é público, então trabalho pela metade fica visível.

**2. Paridade vale para peça INTERNA também: a exceção foi oferecida e recusada.**

A peça que descobre teclado e mouse não tem superfície pública nenhuma. **O CTO e eu recomendamos deixá-la fechar sozinha**, com o argumento de que sem cara pública não há comportamento observável que possa divergir. **Ele recusou:** *"Espera o Windows também"*.

A razão está na própria opção que ele escolheu: **regra uniforme, sem julgamento caso a caso, porque julgamento é onde se erra**. Consequência que fica registrada: **não existe teste de "isto é observável pelo consumidor?" capaz de dispensar paridade**, e nenhum agente pode reabrir essa exceção alegando que a peça é interna.

---

## Ordem de produto de 06/09/2026: quem identifica a placa e o sistema operacional

**Verbatim do lider:**

> *"quem identifica as placas de video é o OS..."*

**Contexto em que a ordem foi dada.** O C-level havia proposto que, num desktop
Windows com uma unica placa, o framework devolvesse `unknown` no lugar de
"compartilhada" ou "dedicada" - com a justificativa de que o caminho de
classificacao nunca seria exercitado pelo servidor de teste, que so tem placa por
software. Eu levei a proposta ao lider porque ela contrariava a ordem dele de
06/09 (*"o framework deve perceber placa grafica compartilhada e dedicada"*). Ele
respondeu primeiro *"uma placa só ele entrega o nome da placa, imagino"* e, em
seguida, fechou a questao com a frase acima.

**O que a ordem determina.** A classificacao da placa vem do proprio sistema
operacional, que ja a conhece - nao de heuristica nossa, nao de lista de nomes de
modelo, nao de inferencia por quantidade de memoria. Onde o sistema informa, a
biblioteca repassa; onde o sistema nao informa, isso e declarado, nunca chutado.

**Esta e a mesma lente que o lider ja aplicou a teclado e mouse** em 06/09/2026
(*"teclado deve ser o informado pelo SO, não precisa novo detector"*), e a leitura
que fica e uniforme: a biblioteca pergunta ao sistema, nao constroi detector
proprio para o que o sistema ja sabe responder.

**Consequencia direta:** a decisao numero 5 do plano das fatias 5
(`docs/plans/plano-w6b-fatias-5.md`) esta REABERTA. `unknown` em desktop de uma placa
so se sustenta se ficar provado que o sistema operacional daquele alvo nao
informa a classificacao - e essa prova precisa ser medida no mecanismo real, nao
presumida.

**Complemento dado minutos depois, verbatim:**

> *"nós não precisamos assumir tarefas do OS quanto a hardware. por isso o framework pode ligar no OS, diretamente ou via libs (opengl/wayland)"*

Isto fecha duas coisas que estavam em aberto. **Primeira:** a biblioteca nao
reimplementa o que o sistema operacional ja faz por hardware - descobrir,
enumerar e classificar dispositivo e trabalho DELE, e o nosso trabalho e
perguntar e repassar. **Segunda:** a via de pergunta pode ser a interface direta
do sistema ou as bibliotecas de sistema que ja falamos (OpenGL, Wayland, e as
equivalentes do Windows) - as duas sao legitimas, e nenhuma delas conflita com a
lei de dependencia zero, que sempre tratou API do sistema como permitida.

O que continua proibido, sem mudanca: ligar em aplicativo de fabricante, e
inventar detector proprio para o que o sistema ja responde.

**Terceira ordem do mesmo dia, sobre o unico caso que o sistema nao respondia
diretamente (a placa NVIDIA em Linux com driver proprietario). Verbatim:**

> *"podemos consultar o OS se tem mais de uma placa. Se tiver, perguntamos ao sistema se a OUTRA placa é integrada. Se for, por exclusao, a nvidia será dedicada... Se tiver apenas nvidia, outra maneira é checar se ram e vram são separadas ou compartilhadas..."*

**O que a ordem determina.** Antes de aceitar qualquer regra escrita por nos, duas
vias precisam ser tentadas, nesta ordem, e as duas continuam sendo pergunta ao
sistema:

1. **Por exclusao, quando ha mais de uma placa.** O sistema ja responde a
   classificacao das outras placas; se a outra e a integrada, a que sobra e a
   dedicada. A resposta continua vindo do sistema, so que sobre o vizinho.
2. **Pela separacao de memoria, quando ha uma placa so.** Se a memoria de video e
   separada da memoria do computador, a placa e dedicada; se as duas sao a mesma,
   e compartilhada. Isto e a propria definicao da diferenca, e e medivel.

**Consequencia:** a excecao proposta pelo C-level (tratar toda NVIDIA em Linux
como dedicada por regra nossa) fica SUSPENSA. Ela so volta a mesa se as duas vias
acima forem medidas e nenhuma responder - com a medicao de cada uma anexada,
nunca por presuncao.

---

## Ordem de produto de 06/09/2026 (noite): a escolha automatica e sugestao, nao trava

**Verbatim do lider, respondendo duas perguntas sobre conflito entre a escolha
automatica de desempenho e as opcoes que o consumidor pede a mao:**

> *"a escolha automática é entregue, mas o consumidor por depois customizar o ajuste do modo dele"*

> *"o automatico apenas entrega os melhores valores para o consumidor usar do lado dele. Não trava nada."*

**O que a ordem determina, e o que ela desfaz.** O desenho anterior tratava o
nivel de desempenho como um ESTADO da biblioteca, que precisava ser "demovido
para manual" quando o consumidor tocasse numa opcao, e que podia sobrescrever o
que ele tinha pedido. **Isso cai.** A escolha automatica passa a ser uma
SUGESTAO: ela olha a maquina, entrega o conjunto de valores que serve melhor
ali, e termina o trabalho. Nada fica travado, nada e sobrescrito depois, e o
consumidor ajusta o que quiser, quando quiser, do lado dele.

**Consequencias diretas, todas simplificacoes:**

- **Nao existe mais democao para manual**, porque nao existe estado a demover.
  A pergunta "escrever o mesmo valor demove o nivel?" deixa de existir.
- **Nao existe conflito entre a escolha automatica e opcao pedida a mao.** O que
  o consumidor pede vale; a sugestao ja foi entregue e nao volta para desfazer.
- **A ambiguidade que o revisor achou** (pedir escolha automatica junto com uma
  opcao solta na mesma abertura) **desaparece**: a sugestao preenche, o pedido
  explicito dele fica.

**O que isto exige da API:** o consumidor precisa conseguir PERGUNTAR quais sao
os valores sugeridos, sem que perguntar mude nada. A sugestao e informacao, e
informacao pedida nunca altera o estado de quem a pediu.

## Ordem de produto de 09/09/2026: a animação por troca de desenho, e o formato dela  `[09/09/26 - 16:29:55]`

**Como a pergunta chegou, verbatim do líder:** *"é possivel adicionar animacoes pequenas para (por exemplo) caminhar em direcoes? A animacao ficaria em loop. QUe extensao poderia utilizar?"*

**O fato que a pergunta expôs, medido antes de responder:** as vinte e poucas fatias `ANIM-*` e `R2D-*` que a tabela carrega animam **propriedade** (posição, escala, opacidade, cor, tremor, rastro). Nenhuma delas troca o DESENHO do objeto. Caminhar é trocar o desenho várias vezes por segundo, em ciclo, escolhendo o ciclo pela direção. **Zero fatias cobrem isso** (contado em `TODO.md` e neste arquivo). Era buraco, não esquecimento de leitura.

**E este arquivo já tinha previsto a pergunta.** A seção "Extensão de artefato" registrou, quando o `.gw.map` foi decidido: *"se a biblioteca ganhar um segundo formato próprio (atlas de sprite, definição de animação, pacote de asset - nenhum em escopo hoje), o sobrenome dele volta a ser pergunta. Registrado para não se redescobrir."* Voltou, e não foi preciso redescobrir.

### Decisão 1 - onde a trilha nasce

O líder escolheu **encaixar dentro da trilha de desenho que já existe**, e não abrir onda própria. A razão que pesou na opção: o ciclo de quadros depende do desenho de imagem na tela e do depósito que junta vários desenhos, e nenhum dos dois existe ainda; trilha própria nasceria bloqueada. **Custo aceito e declarado:** engorda um bloco que a régua de porte deste projeto já aponta como grande; o fatiamento tem de dividir, não empilhar.

### Decisão 2 - as três fontes de quadro, verbatim

*"Teremos opcao de usar spritesheet, varios arquivos em sequencia ou videos curtos."*

As duas primeiras entram como pedidas. A terceira **mudou depois da objeção**, e a objeção fica registrada porque ela é o motivo da mudança.

**A objeção que apresentei antes de virar item:** arquivo de vídeo não guarda desenhos, guarda instruções de como reconstruir cada quadro a partir do anterior; ler isso em casa, sob a lei de dependência zero, custa entre dez e cem vezes o leitor de imagem inteiro que a `IMG-PNG`/`IMG-INFLATE` já planejam, e os formatos modernos são cobertos por patentes. O risco concreto não é o custo: é a fatia entregue pela metade, que existe e não funciona - o defeito que esta semana inteira vem caçando.

**O líder decidiu, com a objeção na mesa: imagem animada no lugar de vídeo.** A terceira fonte passa a ser o mesmo formato de imagem que a biblioteca já vai ler, com vários quadros dentro de um arquivo só, em ciclo. Para quem consome, o efeito é o de um vídeo curto: um arquivo, e ele se move. **O que fica explicitamente FORA, e por quê:** arquivo de câmera ou de editor de vídeo; quem tiver um precisa exportá-lo antes.

### Decisão 3 - a extensão própria

**`.gf.anim`**, escolhida pelo líder. Segue a forma do precedente do mapa (`.gw.map`): sobrenome curto identificando a origem, mais a palavra que diz o que é. O arquivo descreve os ciclos - quais desenhos, em que ordem, quanto tempo cada um, qual direção - e é dado, não binário, o que a **GL-38** já autoriza (*"Dado é nosso e pode ter extensão própria"*).

**O que NÃO foi decidido aqui, e não deve ser inventado por agente nenhum:** a gramática de dentro do arquivo, como as três fontes de quadro se declaram nele, e como o ciclo se liga à direção do personagem. Isso é fatiamento, e o fatiamento passa pelo passo 2 da GL-34 com pesquisa antes (GL-43), olhando como o RmlUi, o SDL3 e os motores 2D resolvem o mesmo problema.

## Ordem de produto de 15/09/2026: :where(), especificidade zero, e mais duas decisões da folha de estilo `[15/09/26 - 17:40:46]`

Quatro decisões do líder sobre a trilha `gfss`, tomadas na sessão que planejou a onda W6 (`docs/plans/plano-w6-folha-de-estilo.md`, decisões D-W6-12, D-W6-7, D-W6-6 e D-W6-14). **Todas registradas aqui pelo orquestrador; não são verbatim do líder.**

### Decisão 1 - o nome do seletor de especificidade-zero

**`:where()`**, contra a recomendação do CTO (que propunha `:without-specificity()`) e a do orquestrador. Executado sem discussão. **Origem:** relato do orquestrador (docs/plans/plano-w6-folha-de-estilo.md, D-W6-12), 15/09/2026, sem verbatim do líder capturado nesta sessão.

### Decisão 2 - a lista dentro de `:where()` é ESTRITA

Um seletor inválido dentro de `:where()` recusa a **regra inteira**, com diagnóstico, a mesma disciplina que o `:not()` do formato já usa. **Isto é divergência deliberada do CSS real**, datada 15/09/2026: no padrão, `:where()` é tolerante e descarta em silêncio o seletor inválido; aqui não. O diagnóstico sai em inglês, nomeando o vocabulário do analisador (`known_where_selector`), nunca a gramática do CSS ou uma frase explicativa; a comparação com o padrão é prosa de documentação, não texto de diagnóstico. **Origem:** relato do orquestrador (docs/plans/plano-w6-folha-de-estilo.md, D-W6-7), 15/09/2026, sem verbatim do líder capturado nesta sessão.

### Decisão 3 - `:scope` seguido de `+` ou `~` é aceito, com aviso

`:scope` seguido de um combinador de irmão (`+` ou `~`) é um seletor válido que nunca casa. Fica **aceito**, não é erro: a regra entra na folha, inerte, e um aviso numa lista **separada** (nunca no tipo de diagnóstico, que não carrega gravidade) registra o motivo, com linha e coluna. Não é silêncio nem recusa. **Origem:** relato do orquestrador (docs/plans/plano-w6-folha-de-estilo.md, D-W6-6), 15/09/2026, sem verbatim do líder capturado nesta sessão.

### Decisão 4 - aviso de reset acidental por atalho

Quando um atalho (shorthand) anula, no mesmo bloco, um valor de longhand que o autor já havia escrito antes, o comportamento **não muda** (o atalho continua apagando o que foi omitido); mas o autor da folha passa a receber um **aviso** por longhand anulado, com linha e coluna do atalho. **Origem:** relato do orquestrador (docs/plans/plano-w6-folha-de-estilo.md, D-W6-14), 15/09/2026, sem verbatim do líder capturado nesta sessão.

### Decisão 5 - teto de complexidade de seletor, com o número na mão do consumidor

O `gfss` passa a ter **teto para o comprimento da cadeia de combinadores** de um seletor. Passando do teto, a folha é **recusada com diagnóstico que explica o limite**, nunca aceita em silêncio, nunca truncada. Forma decidida pelo líder: **uma única função pública**, com o teto como **declaração opcional na chamada**; quem não declara nada recebe o **padrão de 256**. Não são três funções por tamanho, e o número não precisa ser um dos três candidatos pesquisados, pode ser qualquer valor.

**Fato técnico que tornou essa forma barata:** o casamento foi reescrito na fatia S-2 desta onda para usar pilha em memória dinâmica em vez da pilha nativa do processo, então o teto **não reserva memória adiantada**, é o ponto de recusa, não uma alocação. Escolher 256 não custa mais memória que escolher 32; a memória acompanha o seletor real que chegou. Três funções de tamanho fixo só fariam sentido se houvesse buffer pré-dimensionado, que não é o caso.

**Por que existe:** o laço que monta a cadeia em `src/gfss/selector_parse.cpp` é um `for (;;)` **sem contador de profundidade** (o `:not()` tem orçamento de 10, a cadeia não tinha nenhum). A pesquisa desta onda achou o mesmo vetor catalogado como falha de segurança em `postcss-selector-parser` (`GHSA-836r-79rf-4m37`), corrigido com limite de profundidade 256, o mesmo número que o líder escolheu como padrão.

**Margem medida:** folhas legítimas ficam em torno de 10 a 15 elos por seletor no percentil 90, em análise de cerca de cem mil sites (Project Wallace, 2026). O padrão de 256 deixa margem de mais de uma ordem de grandeza sobre o uso real conhecido. **A assimetria que orientou a escolha:** subir o teto depois é indolor (passa a aceitar mais), baixar depois quebra consumidor que já dependia do valor antigo, por isso o padrão foi escolhido no lado generoso. **Origem:** relato do orquestrador (dossiê da pesquisa em `/var/tmp/glintfx-plan/teto-complexidade-seletor.md`), 15/09/2026, sem verbatim do líder capturado nesta sessão.

### Decisão 6 - cadência de subida da onda W6

Cada **lote** da onda vai ao servidor **assim que fechar**, sem esperar o fim da onda inteira. Motivo registrado: vermelho aparece cedo e num pedaço pequeno, em vez de tudo misturado no fim, quando descobrir qual fatia quebrou fica caro. **Origem:** relato do orquestrador, 15/09/2026, sem verbatim do líder capturado nesta sessão.

### Decisão 7 - o que vem depois da W6

Quando a W6 fechar, o alvo seguinte são **os três itens pendentes da onda W6b**, não a trilha de entrada (teclado e ponteiro). Motivo: dois dos três são defeitos em código **já publicado na marca v0.4.0.0** (um teste que não alcança o que declara cobrir, e um ramo de decisão que nunca dispara em uso real), mais o portão de servidor verde daquela onda. Fecha uma onda que ficou aberta para trás, antes de abrir trilha nova. **Origem:** relato do orquestrador, 15/09/2026, sem verbatim do líder capturado nesta sessão.

### Decisão 8 - falta de memória no casamento de seletor nunca mata o processo do consumidor

**Ordem do líder:** quando a memória acabar durante o casamento de um seletor, a biblioteca **devolve erro e o aplicativo do consumidor decide o que fazer**; nunca mata o processo dele. Decisão tomada na madrugada de 16/09/2026, continuando a série da noite anterior (Decisões 1-7 acima). **Origem:** relato do orquestrador, 16/09/2026, sem verbatim do líder capturado nesta sessão.

**O estado medido que motivou a pergunta:** `match_complex()` (`src/gfui/complex_match.hpp`) é declarada `noexcept` **e aloca** (`std::vector<frame>` em memória dinâmica, a pilha explícita que substituiu a recursão na fatia S-2 desta mesma onda). Falha de alocação dentro de função `noexcept` chama `std::terminate()`: o processo de quem usa a biblioteca morre na hora, sem chance de reagir. O mesmo vale para `deferred_simple_match.hpp`, que chama `match_complex()` e herda a alocação.

**O que a decisão custa, e fica registrado:** o veredito do casamento hoje tem **três** valores (`matched`, `rejected`, `deferred`). Passar a carregar "recurso esgotado" muda a **forma pública** do veredito, e **todo ponto que consome esse resultado** passa a ter de tratar o desfecho novo. Essa forma congela na 1.0 (ver `GFSS-API`, W10).

**Fato que pesou na escolha, também registrado:** o teto de 256 elos de cadeia de combinadores (Decisão 5, mais cedo na mesma noite) **ainda não está no código**: é da fatia S-5 (entrou depois: `max_combinators_per_complex_selector`, em `src/gfss/selector_parse.hpp`). Enquanto ele não existir, a alocação segue sem limite pelo tamanho do seletor, então o risco é real, não hipotético.

**Alternativas recusadas:**

- Manter `noexcept` e apenas documentar o término: deixaria o defeito vivo, só nomeado.
- Manter `noexcept`, condicionando a correção à implantação prévia do teto da Decisão 5: adiaria o conserto por uma fatia inteira (S-5) enquanto o risco já está publicado.

## Ordem de produto de 17/09/2026: a promessa de nunca matar o processo do consumidor vale para a biblioteca INTEIRA

**Origem:** relato do orquestrador, não verbatim do líder. As duas decisões abaixo foram tomadas por ele em 17/09/2026, por `AskUserQuestion`, diante dos números de uma varredura só de leitura feita contra `main` em `1d7be83`.

### Decisão 9 - o conserto da família que mata em qualquer sistema vem ANTES da onda W6 continuar

A Decisão 8 (16/09/2026) nasceu olhando para um mecanismo, o casamento de seletor. A varredura de 17/09/2026 mostrou que a mesma família de defeito vive em outros pontos, e que a promessa feita ali só é verdadeira se valer para a biblioteca inteira.

**O que foi medido, e é fato, não estimativa:** a régua foi calibrada antes de contar (acusa `c08d0ed`, o arquivo com o defeito vivo; absolve `603db6f`, o mesmo arquivo consertado), e a prova de cada forma rodou contra o `cl.exe` real da Microsoft, um processo por caso, código de saída lido de variável. Resultado:

- **8 pontos que chamam `std::terminate()` nos CINCO sistemas**, modo normal incluído, porque alocam dentro de função `noexcept` por um caminho que `try`/`catch` cobriria, mas que ninguém cobriu. **Três deles são alcançáveis direto pelo consumidor**: abrir contexto gráfico, consultar placas de vídeo e resolver ponteiro de função gráfica.
- **Cerca de 140 pontos de uma segunda família**, que só mata quando o consumidor compila em modo de depuração no Windows, e onde `try`/`catch` **não** salva (a alocação acontece dentro de um construtor que é `noexcept` por regra da linguagem).

**A decisão:** os 8 primeiros são consertados **em fatia própria, antes de a onda W6 continuar**, começando pelos três que o consumidor alcança sozinho. A segunda família fica **registrada com o número medido**, não consertada agora, e a escolha entre eliminá-la ou declará-la como limitação do modo de depuração da Microsoft continua aberta.

**Um achado de paridade que a varredura trouxe de brinde, e que a GL-04 já proibia:** a mesma falha foi consertada no lado Windows em `babbd77` (nome copiado para buffer de tamanho fixo) e **continua viva no lado Wayland**, no mesmo ponto, com a mesma forma. Verde num sistema nunca autorizou declarar o outro coberto.

### Decisão 10 - o risco aceito em 07/09/2026 fica REVOGADO

`src/platform/gl/gpu_kind_exclusion.cpp` carrega, desde 07/09/2026, um comentário que nomeia este mesmo defeito e o **aceita como risco residual**, com razão escrita: consertá-lo exigiria dar canal de erro a funções que não têm nenhum, e a saída barata (devolver lista vazia ou menor) trocaria um término de processo por um acesso fora dos limites, que é pior.

A razão continua tecnicamente correta. **O que mudou é a ordem:** a Decisão 8, de 16/09/2026, é posterior e não abre exceção. O líder, confrontado com o choque entre as duas, decidiu em 17/09/2026 que **a ordem de 16/09 vence e o risco aceito está revogado**.

**Consequência prática, CORRIGIDA no mesmo dia por medição (17/09/2026):** a frase que estava aqui dizia que o conserto "precisa dar um canal de erro onde hoje não existe" e que isso alcançaria a forma pública. **Estava errada, e foi apagada.** Ela não era medição: era o raciocínio do próprio comentário de 07/09 repetido pelo orquestrador sem conferir. O planejamento da fatia mediu e o orquestrador reconferiu linha a linha: a função copia a lista inteira apenas para substituir valor **elemento a elemento** (cada saída depende só da própria entrada mais uma bandeira global), e o único consumidor indexa o resultado. Logo **a alocação é EVITÁVEL**: dá para devolver o mesmo valor sem alocar nada, sem canal de erro novo e sem congelar forma pública nenhuma. **Decisão do líder em 17/09/2026: corrigir este texto e consertar sem alocar.**

**O que isso revela sobre o risco aceito, e é o que vale guardar:** a razão escrita em 07/09 para ACEITAR o risco era justamente que consertá-lo exigiria um canal de erro. Essa razão não se sustenta. O risco foi aceito com base num raciocínio que ninguém mediu, e o texto dele ficou dois meses no arquivo sendo lido como fato. **Risco aceito por escrito carrega a mesma exigência de prova que um conserto: quem aceita mede o custo de consertar, não o estima.** **O texto do risco aceito é APAGADO do arquivo, nunca arquivado num bloco de histórico** (GODS_LAWS.md global, L-67: o que o líder revoga é apagado). O registro da revogação vive aqui, nesta seção.

**Alternativas recusadas pelo líder:**

- Manter o risco aceito como exceção nomeada da Decisão 8: deixaria a promessa deixando de ser absoluta, e a biblioteca é pública, com base de consumidores aberta e desconhecida.
- Adiar a escolha para a revisão de API da v1: manteria publicado, por mais tempo, um ponto que derruba o processo de quem usa a biblioteca.

### Decisão 11 - a leitura de `:nth-child()` para de alocar, com espaço de tamanho fixo

**Origem:** relato do orquestrador, não verbatim do líder. Decisão dele em 17/09/2026, por `AskUserQuestion`.

Um dos oito pontos da Decisão 9 vive na leitura da fórmula de `:nth-child(2n+1)` e companhia, e é alcançado **em tempo de casamento** - ou seja, dentro do mesmo mecanismo que a Decisão 8 mandou nunca matar. O planejamento trouxe três saídas.

**Escolhida:** a leitura passa a caber num espaço de **tamanho fixo** e nunca pede memória. Não mexe em nada que congele na revisão de API da v1. **O limite desse espaço tem de ser escolhido com razão escrita e provado um passo ALÉM da borda**, nunca só na borda exata (regra da casa, GODS_LAWS.md global L-43).

**Alternativas recusadas:**

- Guardar a fórmula já analisada na árvore de sintaxe, em vez de reanalisar o texto a cada comparação: é o conserto certo de desenho e elimina desperdício real, mas mexe na estrutura que congela na W10, virando porta de mão única fora do escopo desta fatia. **Fica registrado como trabalho futuro, não como ideia descartada.**
- Propagar o desfecho de falta de memória introduzido em `GFUI-VERDICT-RESOURCE-EXHAUSTED`: carregaria o erro por uma cadeia longa para um caso que as outras duas saídas simplesmente eliminam.

### Decisão 12 - a recusa de janela com dimensão zero fica RATIFICADA, e o erro passa a dizer QUAL dimensão

**Origem:** relato do orquestrador, não verbatim do líder. Decisão dele em 17/09/2026, por `AskUserQuestion`, ao ser confrontado com uma pendência de 11 dias.

**A história, e ela importa mais que a decisão:** em 06/09/2026, sob modo autônomo, decidiu-se que pedir janela com largura ou altura zero passa a ser **recusado**, com a recusa acontecendo na camada comum, antes de qualquer sistema ver o pedido. A decisão foi implementada, entrou no tronco (`626f126`, `src/platform/window/window_desc_validation.cpp`, quatro casos de teste), e ficou marcada "confirmar retroativamente" em `DECISOES_AUTONOMAS.md`. **Ninguém a mostrou ao líder.** Ela passou onze dias publicada, mudando o que a biblioteca aceita, sem a palavra de quem decide isso.

**A razão que a sustenta, e que ele aceitou:** recusar é a **menor promessa possível**, e é reversível na direção certa. Aceitar zero um dia é **extensão**; prometer hoje e retirar depois é **quebra**. O que se perde, declarado: no Windows, o consumidor perde a noção de "o sistema escolhe o tamanho" pela API pública; é noção de um sistema só, e a biblioteca promete o mesmo nos cinco.

**A RATIFICAÇÃO, e o refino que ele acrescentou:** a recusa continua. **Mas o erro passa a dizer QUAL das duas dimensões é zero.** Medido em 17/09/2026: hoje o erro nomeia `logical_size` nos três casos (largura zero, altura zero, as duas), sem distinguir. Quem recebe o erro não sabe qual campo consertar, e a regra R7 de `docs/api-conventions.md` (nome é identificador estável, nunca frase) permite perfeitamente três identificadores distintos em vez de um.

**Trabalho que nasce daqui:** fatia própria, pequena, com os casos de teste existentes reforçados para asseverar o identificador correto em cada um dos três cenários. **O caso das duas dimensões zero precisa de identificador próprio, decidido e não improvisado** - ele não é "largura" nem "altura".

**A lição de processo, que vale mais que a fatia:** decisão autônoma marcada "confirmar retroativamente" **não se confirma sozinha**. Ela precisa de um momento em que alguém a leve ao líder, e esse momento não existia. Passou a existir: a varredura por pendências de confirmação entra no fim de onda, junto com os outros portões de fechamento.

### Decisão 13 - os ~140 pontos que só matam na depuração da Microsoft ganham CATRACA, não conserto

**Origem:** relato do orquestrador, não verbatim do líder. Decisão dele em 18/09/2026, por `AskUserQuestion`, sobre a proposta que ele mesmo tinha encomendado (*"Levantar e trazer proposta, sem executar"*, 17/09/2026).

**O fato medido:** além dos 8 pontos que matam o processo do consumidor **em qualquer sistema** (Decisão 9, consertados nas fatias F1 a F5), a varredura de 17/09/2026 encontrou **~140 pontos de uma segunda família**: construtor padrão ou de movimento de contentor dentro de função `noexcept`. Esses construtores são `noexcept` **por regra da linguagem**, e a biblioteca padrão da Microsoft aloca dentro deles quando o modo de depuração de iterador está ligado (`_ITERATOR_DEBUG_LEVEL != 0`, que é o padrão em Debug). A biblioteca padrão do GCC **não** aloca ali, então a família é **invisível no Linux**. Nenhum `try` do chamador salva: o processo morre na fronteira do próprio construtor.

**A decisão:** eles **não são consertados agora**, e o destino final deles continua aberto (eliminar a família, ou declará-la limitação conhecida do modo de depuração da Microsoft). **Mas o número para de crescer:** nasce `tests/noexcept_alloc_family_a_baseline.txt`, uma linha por sítio, com a chave sendo `caminho|função` e **nunca número de linha** (número de linha apodrece a cada edição). O portão da fatia F6 reprova em dois sentidos: **sítio novo que não esteja na lista reprova**, e **linha da lista cujo sítio sumiu também reprova**.

**A razão que ele aceitou, e ela é sobre processo, não sobre C++:** um número registrado em relatório **cresce em silêncio**, porque relatório ninguém relê. Esta casa acabou de medir exatamente isso: uma decisão de produto marcada "confirmar retroativamente" passou **onze dias** publicada sem a palavra dele (Decisão 12). A catraca não conserta nada, não antecipa a escolha dele e não muda a forma de nenhuma função; ela só impede que o problema engorde enquanto ele não decide.

**CORREÇÃO MEDIDA EM 18/09/2026, e o líder decidiu sobre ela: a catraca cobre 60 sítios, não ~140.** Ao construir o portão da fatia F6, o implementador rodou a régua ANTIGA e a NOVA contra o MESMO alvo (`1d7be83`) e provou que a diferença **não é defeito de medição**: os hits brutos de família A são **idênticos nas duas** (80 em ambas), e 60 é o mesmo conjunto **deduplicado por arquivo+função+forma**.

**A causa real é UNIDADE, e ela expunha uma lacuna de cobertura:** o número "~140" do relatório de 17/09 somava a saída da régua automática MAIS uma contagem **feita à mão** de "26 tipos do próprio projeto que carregam `std::vector`/`std::string` POR MEMBRO" (141 ocorrências). **Nenhuma versão da régua jamais rastreou essa segunda parte** - o motor só reconhece construção DIRETA de contentor, nunca um tipo nosso que o carrega por composição. Confirmado ao vivo: `err_context` (`src/core/err.cpp`) tem dois `std::string` por membro e é construído via `new (std::nothrow)`; tem alocação de família A real lá dentro, e o motor não a vê.

**DECISÃO DO LÍDER, 18/09/2026, por `AskUserQuestion`, confrontado com essa lacuna: congelar os 60 e ESCREVER que faltam os ~80.** A trava entra cobrindo o que a máquina sabe medir, e a ausência do resto fica **nomeada no cabeçalho do próprio portão e neste canon**, nunca calada. **O que ele aceitou perder, declarado:** os ~80 podem crescer sem que nenhum portao perceba; só leitura humana pegaria. **O que ele recusou:** parar a fatia para ensinar a régua a enxergar composição de tipos (motor novo, volume de falso positivo não medido, protecao inteira fora do tronco enquanto isso).

**A regra que essa decisão reforça:** portao que cobre parte do universo **declara a parte que não cobre**, no lugar onde quem confia nele vai ler. Verde de cobertura parcial apresentado como verde total é a família de defeito que esta casa chama de "afirma que mede e não mede".

**O custo, declarado e aceito por ele:** as linhas de lista geram atrito de manutenção em toda fatia que mexer nesses arquivos. Quem mexer tem de atualizar a lista no mesmo commit, e o portão reprova quem esquecer.

### Decisão 14 - o mecanismo do Clang que PROVA ausência de alocação entra por piloto, em fatia própria

**Origem:** relato do orquestrador, não verbatim do líder. Decisão dele em 18/09/2026, por `AskUserQuestion`, sobre achado da pesquisa obrigatória que precede o planejamento (L-22 global, GL-43 do projeto).

**O achado da pesquisa:** a análise de efeitos de função do Clang (`[[clang::nonallocating]]` / `[[clang::nonblocking]]`, diagnosticada por `-Wfunction-effects`) **prova, em tempo de compilação, que uma função não aloca**, inclusive por cadeia de chamadas, e assume o pior para função sem definição visível. É categoricamente diferente de tudo mais que a pesquisa encontrou: `-Wterminate` do GCC e `throwInNoexceptFunction` do cppcheck só veem `throw` escrito à mão e **não servem** (medido na documentação das duas ferramentas, não por chute); `bugprone-exception-escape` do clang-tidy só anda por corpos visíveis e por isso **é cego do lado do GCC**, onde o lançador mora fora do cabeçalho.

**A decisão: entra, mas como PILOTO em fatia própria, depois do portão.** Marca-se somente a ilha já provada sem alocação (o átomo de cópia de `src/platform/nul_terminated_name.hpp` e o caminho de casamento da Decisão 8), com uma macro que expande para o atributo **só no Clang** e para nada nos outros compiladores, mais um trabalho de CI dedicado com `-Wfunction-effects`.

**Por que a decisão é dele e não do agente:** o atributo **muda a forma do código-fonte na fronteira pública**, e nenhuma decisão de forma pública sai da mão dele.

**O que se ganha, e é o ponto:** hoje a ausência de alocação é **estimada por uma régua de texto** que declara, por escrito, o que não enxerga (concatenação com `+`, `optional::emplace`, construção de `std::variant`, cópia de struct que carrega contentor). O atributo **prova** em vez de procurar formas conhecidas. **O que fica por medir, declarado:** o volume de reclamação do atributo sobre a árvore real nunca foi medido; é justamente o que o piloto existe para medir, numa ilha pequena, antes de qualquer adoção larga.

### Decisão 15 - a família A vai ser CONSERTADA, e o líder fixou a ordem dos quatro passos

**Origem:** ordem direta do líder em 18/09/2026, primeiro *"eu quero que conserte os 140"* e, ao ser confrontado com o obstáculo de que 80 deles ninguém enxerga, o sequenciamento **verbatim**:

```
1- conserte os 60 que já sabe localizar
2- descubra como localiza os outros 80
3- localize os outros 80
4- conserte os outros 80
```

**O que isto REVOGA, e é preciso dizer com todas as letras:** a Decisão 13 tratava a família A como coisa a **congelar**, não a consertar, e deixava o destino final em aberto. **O destino está decidido: conserto.** A catraca dos 60 continua valendo e não é desfeita - ela segue impedindo que o número cresça enquanto o conserto não chega -, mas deixou de ser o fim da linha e passou a ser a rede de proteção durante o trabalho.

**O obstáculo que motivou o sequenciamento, medido e não suposto:** dos ~140, a régua automática enxerga **60**; os outros ~80 são tipos do próprio projeto que carregam `std::vector`/`std::string` **por composição**, e foram contados **à mão** em 17/09/2026. Nenhuma versão da régua jamais os rastreou. **Não se conserta o que não se enxerga**, e uma lista feita à mão num dia não é base para onda de conserto: não se revalida, não pega o sítio que nasceu depois, e não separa defeito real de falso positivo. O líder aceitou o obstáculo e o transformou em passo próprio (o 2), em vez de mandar consertar às cegas contra a lista velha.

**Consequência para a Decisão 14 (o mecanismo do Clang):** ela foi tomada como **piloto em fatia própria**, e continua sendo. Mas o passo 2 muda o peso dela: o atributo `[[clang::nonallocating]]` é o único mecanismo conhecido que **prova** ausência de alocação por cadeia de chamadas, em vez de procurar formas de texto conhecidas, e por isso é candidato natural a resolver "como localizar os 80". **Se o passo 2 concluir que ele é a via, a fatia-piloto deixa de ser exploração e vira dependência do caminho crítico** - e isso volta ao líder, porque muda a forma do código na fronteira pública.

**O que fica explicitamente por decidir, e é dele:** se o conserto de algum dos 60 exigir o TERCEIRO degrau da escada (deixar de prometer `noexcept`) numa função que **atravessa a fronteira pública**, a decisão é dele, caso a caso. O plano tem de trazer **quantos dos 60 caem nesse caso**, separados dos demais.

**O risco que esta onda carrega, e que vai escrito no plano:** consertar 60 sítios significa mexer em muita superfície interna de uma vez. Cento e quarenta consertos são cento e quarenta chances de errar; o plano tem de dizer onde isso pode quebrar comportamento que hoje funciona, e como cada fatia prova que não quebrou.

### Decisão 16 - a família do erro copiado se conserta ANTES da onda dos 140

**Origem:** ordem do líder em 18/09/2026, por `AskUserQuestion`, escolhendo "Antes dos 140" diante da medição abaixo. A razão que ele escolheu, e que fixa a prioridade: **esta família mata em todos os cinco sistemas, inclusive em Release; a família A só mata no modo de depuração da Microsoft.**

**O defeito, na forma exata:** `gltfx_rslt<T>::err(gltfx_err failure)` recebe o parâmetro **por valor** (`include/glintfx/core/err.hpp:299` e `:391`). Quando o argumento é um erro que já existe - a forma `::err(alguma_coisa.err())` -, montar esse parâmetro invoca o construtor de cópia, e o construtor de cópia **aloca** quando a origem carrega diagnóstico anexado (`src/core/err.cpp:33`, `m_context = new err_context(*other.m_context)`, `new` que lança, com um `std::string` dentro). Dentro de função marcada `noexcept` sem `try` cobrindo, a falta de memória escapa e derruba o processo do consumidor. É o mesmo defeito que `FIX-OOM-B9` já consertou à mão em `src/platform/gl/gpu_enumeration_facade.cpp`, e o conserto de lá é o idioma já aprovado neste projeto.

**O universo medido em 18/09/2026 19:28 pelo orquestrador, contra `7a450aa`:** 174 chamadas `::err(` em `src/`; **27** copiam um erro que já existe; 142 constroem um erro novo no lugar (sem cópia); 2 copiam variável local nomeada e são justamente as duas já consertadas. O acessor `.err()` devolve `const gltfx_err &`, então há **exatamente uma** cópia por sítio - a do parâmetro. Anexar diagnóstico é a norma e não a exceção: **29 arquivos** de `src/` chamam `with_rejected_value`/`with_byte_offset`/`with_os_error_code`.

**Um sítio conferido à mão, de ponta a ponta, para que a decisão não repouse em estimativa:** `src/platform/wayland/seat_adapter.cpp:88` devolve `::err(seat_proxy.err())` dentro de `wayland_seat_adapter::open(...) noexcept` (linha 73), **sem `try` nenhum na função**, e o erro de origem vem de `connection.bind(...)`, que carrega diagnóstico.

**O que isto revela sobre o portão, e é a terceira vez em dois dias:** `tests/tools/check_noexcept_alloc.py` devolve `familia_B_achados=0` contra a árvore inteira, com o sítio acima presente. O portão já declara duas cegueiras no próprio cabeçalho (construção que não é direta de `vector`/`string`; cópia por atribuição). **Esta é a terceira**, e o plano da onda tem de ensiná-lo a ver esta forma, com estreia vermelha obrigatória contra o defeito plantado.

**O que NÃO está medido, declarado e não escondido:** quantos dos 27 são defeito de verdade. A minha classificação heurística disse 14 dentro de função `noexcept`, dos quais 5 já têm `try`, restando **9 candidatos** - mas o instrumento é uma expressão regular que procura a assinatura envolvente subindo no texto, **não é um analisador de C++**, e erra em template, em função aninhada e em ramo por plataforma. Os sítios de `src/platform/loop/loop_engine.hpp` são template e a heurística os classificou como não-`noexcept`; não confio nisso. Medir com instrumento defensável é o primeiro passo da onda, não uma etapa opcional dela.

**Consequência para a Decisão 15:** a ordem dos quatro passos dela continua inteira e não é revogada. Só o **momento** muda: esta onda entra na frente.

### Decisão 17 - o erro passa a carregar o diagnóstico COMPARTILHADO, e isso mata os 129 de uma vez

**Origem:** ordem do líder em 18/09/2026, por `AskUserQuestion`, diante da medição que derrubou a minha. Ele escolheu a opção recomendada pelo planejador: **mudar como `gltfx_err` carrega o contexto** (contagem de referência intrusiva dentro de `err_context`, com cópia-na-escrita), em vez de proteger sítio a sítio ou de pôr `try`/`catch` no cabeçalho público.

**A causa, medida e provada mecanicamente, e ela é uma só:** os anexadores de contexto (`with_path`, `with_position`, `with_byte_offset`, `with_rejected_value`, `with_os_error_code`) devolvem **`gltfx_err &`** - referência de lvalue, não prvalue (`include/glintfx/core/err.hpp:254-258`). Logo a forma idiomática `::err(gltfx_err(codigo).with_rejected_value(valor))` liga um **lvalue** ao parâmetro por valor de `err(gltfx_err failure)`, e isso chama o **construtor de cópia**, sem elisão possível. E como o `with_*()` acabou de criar o contexto, essa cópia aloca em **100%** das execuções, não condicionalmente.

**Prova independente, com controle nos dois sentidos, feita pelo orquestrador em 18/09/2026 19:47** (não é raciocínio, é o compilador respondendo): tipo mímico com construtor de cópia `= delete`, mesmo formato do real (anexador devolvendo referência, `err()` recebendo por valor), sob `g++ -std=c++23 -fsyntax-only`. **Controle A**, prvalue puro `err(mimico(7))`: compila, código 0. **Caso B**, cadeia `err(mimico(7).com_valor("x"))`: reprova com `error: use of deleted function 'mimico::mimico(const mimico&)'`, código 1. A cópia é obrigatória e o compilador a exige.

**O universo real, medido pelo planejador contra instrumento calibrado nos dois sentidos, e que DERRUBA a medição do orquestrador registrada na Decisão 16:** não são 27 sítios de cópia nem 9 defeitos. São **179 sítios** com argumento (`src/` mais `include/`), **137** que copiam, e **129 defeitos reais** em **27 arquivos**. Distribuição: `win32` 46, `wayland` 39, `gl` 18, `loop` 18, `window` 8; zero em `core/` e `gfss/`. **O erro da minha medição, nomeado para não se repetir:** classifiquei as 102 chamadas da forma `::err(gltfx_err(c).with_*(v))` como "constroem novo no lugar, prvalue, sem cópia". A cadeia `.with_*()` converte o prvalue em lvalue, e foi exatamente a metade **pior** do universo que eu dei como segura.

**O que a Decisão 17 congela, e é o preço dela:** (1) a cópia de `gltfx_err` passa a ser `noexcept` e sem alocação, **para sempre**; (2) `gltfx_err` vira tipo de valor com contexto **compartilhado** até alguém escrever nele; (3) a contagem é atômica, então copiar erro entre linhas de execução é seguro e **não pode ser rebaixado depois**.

**O que NÃO congela, medido:** a pegada. `sizeof(void*)=8`, hoje `16`, com a decisão `16`. A variante com `std::shared_ptr` daria `24` e **quebraria** o `static_assert(sizeof(gltfx_err) == 2 * sizeof(void *))` de `err.hpp:279` - por isso está fora, e a contagem intrusiva está dentro.

**As duas alternativas rejeitadas, com a razão:** pôr `try`/`catch` no cabeçalho público conserta tudo num lugar só, mas **proíbe o consumidor de compilar sem exceções** (medido com controle: código 0 com exceções, código 1 e `error: exception handling disabled` sem) - perda permanente de portabilidade decidida em nome de um consumidor que este projeto, por definição, não pode consultar. Repetir a proteção nos 129 sítios são cerca de 780 linhas de ruído em 27 arquivos, perde diagnóstico em silêncio sob falta de memória, e cria 129 proteções para vigiar indefinidamente. **Escada de recuo, se a decisão precisar ser revista:** compartilhado, depois cabeçalho público, depois sítio a sítio.

**Uma família irmã vem de brinde:** `operator=(const gltfx_err &)` (`err.hpp:210`) também não é `noexcept` e também aloca, e o portão `check_noexcept_alloc.py` já confessa no próprio cabeçalho ser cego a cópia por atribuição. A decisão conserta os dois.

**Correção de fato registrada na Decisão 16:** onde ela diz "27 copiam um erro que já existe" e "9 candidatos", leia **137 copiam** e **129 defeitos**. A Decisão 16 continua válida no que ela decide (a ordem: esta família antes da família A); só o número dela estava errado, e o erro era meu.

**Nenhum símbolo exportado muda de nome, e isso está PROVADO nos cinco alvos.** O Itanium não codifica especificação de exceção no *mangling*, o que cobria os quatro alvos de Linux por construção. **O Windows, que era a única lacuna declarada desta decisão, foi fechado em 18/09/2026 pela fatia `ERR-COPY-TWINS`, NESTA MÁQUINA e não no servidor:** `glintfx.dll` construída com `cl.exe`/`link.exe` reais no container `tools/msvc-container/`, em duas árvores - a atual e uma cópia descartável no commit `612e59f`, anterior ao conserto -, e `dumpbin /exports` comparado byte a byte nas duas: **98 símbolos exportados dos dois lados, diferença zero**, incluindo o próprio construtor de cópia (`??0gltfx_err@glintfx@@QEAA@AEBV01@@Z`). **Proveniência, porque importa:** a prova é do agente da fatia F5, no container MSVC; o orquestrador conferiu o relatório e a forma, e a re-execução independente fica para a revisão adversarial da onda.

**Correção de uma afirmação do planejador, conferida contra o disco em 18/09/2026 19:49:** ele escreveu que os 46 sítios de `win32/` "não são exercíveis nesta máquina". **São.** A máquina virtual Windows 11 existe em `/var/tmp/glintfx-win-lab/` (23 GB), e o container do compilador da Microsoft existe em `tools/msvc-container/`. Este é o mesmo esquecimento que o orquestrador cometeu em 17/09 e que o líder corrigiu; a prova do Windows não depende só do servidor.
