<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->
<!-- Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md -->
# ADR: registro de diagnósticos e o identificador dentro do erro

**Tipo:** decisão de arquitetura (fatia `DIAG-D1`, exigida pela linha D1 da §8 do plano de diagnósticos antes de qualquer código). Cobre o registro de diagnósticos (§4.1 do plano) e a forma como o identificador viaja dentro de `gltfx_err` (§4.2, opção b).

**Estado:** aceito nos quatro pontos do líder. Em 01/01/2027, por `AskUserQuestion`, o líder escolheu a opção recomendada em cada um (hora da resposta não registrada; verbatim repassado pelo coordenador da sessão, veja a seção "Pontos decididos pelo líder"). O detalhe técnico que os pontos não cobrem (os invariantes I1 a I9, o formato do cabeçalho dos `.md`, a divisão dos cabeçalhos) continua sendo escolha do CTO e do `software-architect`, a ratificar na entrada de decisões da D0 (GL-49, passo 5).

**Data:** 01/01/2027, 14:41 (-03, lida do `date`).

**Decisores:** Caetano (CTO), autor do plano; `software-architect`, autor deste registro; o líder ratifica.

**Quem lê:** o `backend-engineer` de D1 e D2, o `technical-writer` de D0, D3 e D11, e quem revisar essas fatias. Leitor interno, por isso em pt-br (GL-21, emenda de 25/08/2026).

**Fontes:** o plano `.trabalho/pesquisa-3012/plano-diagnosticos.md` (fora do repositório, de 01/01/2027, 10:32), o código em `origin/main` = `0985c2b1`, e as leis GL-07, GL-17, GL-19, GL-21, GL-22, GL-26 e GL-27 do `GODS_LAWS.md`.

**Marcas deste documento (GL-27):** **FATO** é medido no código da base acima, com arquivo e linha ou com o comando que mede. **INFERÊNCIA** é conclusão do autor, não medida. **ORDEM** é verbatim do líder, como o plano a registra.

## Contexto

### As ordens que pedem o registro

- ORDEM, 01/01/2027: *"Quero tudo isso. Não adianta ser ótimo se quem usa não sabe o que acontece"*. O item 1 de "tudo isso" é um identificador estável por ponto de recusa, com explicação e conserto.
- ORDEM, 01/01/2027, por `AskUserQuestion`: *"Todas as opcoes. Pode alterar a decisao de 25/08, eu nao tinha entendido ela."* Quer dizer: frase em inglês com causa e conserto no log e no relatório de queda, explicação na wiki por identificador, e frase em inglês em todo erro devolvido ao programa, com os nomes e valores fixos ao lado.
- ORDEM, 01/01/2027: *"Causa e conserto em inglês (Recomendado)"*.
- ORDEM, 01/01/2027: *"Trilha paralela, já (Recomendado)"*. Os diagnósticos são a trilha paralela da GL-32.

### O que existe hoje (FATO, base `0985c2b1`)

- `gltfx_err` tem exatamente dois membros, `m_code` e `m_context` (`include/glintfx/core/err.hpp:301-302`). O tamanho é travado por `static_assert(sizeof(gltfx_err) == 2 * sizeof(void *))` (`err.hpp:315`).
- `err_context` é opaco no cabeçalho (`err.hpp:194`) e definido só em `src/core/err.cpp:56-80`. Tem seis campos de dado, dois deles `std::string` (`path` e `rejected_value`), mais o contador `std::atomic<std::uint32_t> refs{1}`.
- O construtor de cópia e o destrutor são exportados e definidos fora da linha (`err.hpp:221` e `:262`; `err.cpp:90-95` e `:103-107`). São os únicos pontos que tocam `refs`, junto com `ensure_context()` (`err.cpp:120-160`), que é privado e fora da linha.
- Os membros `inline` do cabeçalho (o construtor por código, `:204`; o de movimento, `:226-228`; as duas atribuições, `:241-258`; `code()`, `:265`) só copiam, trocam ou zeram o **valor** do ponteiro. Nenhum deles lê `*m_context`: o tipo é incompleto ali.
- `ensure_context()` já destaca por clonagem um contexto compartilhado (`refs > 1`) antes de escrever (`err.cpp:133-159`). Se o clone falha, devolve `false`, e o `with_*()` devolve o erro sem mudança, ainda com o ponteiro antigo (`err.cpp:148-150`).
- `gltfx_err_code` é `std::uint32_t` (`include/glintfx/core/err_code.hpp:91`), com nome por tabela em `src/core/err_code.cpp:29-40` e queda para `"unknown"` quando o valor não é conhecido (`err_code.cpp:53`). É o precedente de R4 que o registro segue.
- Pontos de recusa em `src/` e `include/`: **195** construções `gltfx_err(gltfx_err_code` em **58** arquivos (`git grep -c 'gltfx_err(gltfx_err_code' -- src include`).
- `gltfx_log_event_data` é privado (`src/core/log/event_data.hpp:25-34`), e `gltfx_log_event` é um ponteiro opaco para ele (`include/glintfx/core/log/event.hpp:47-68`). Crescer o evento é aditivo.
- `gltfx_gfss_diagnostic` é um agregado visível com `line`, `column`, `expected` e `detail` (`include/glintfx/gfss/token.hpp:214-220`).
- A biblioteca é construída com `CXX_VISIBILITY_PRESET hidden` e `VISIBILITY_INLINES_HIDDEN ON` (`cmake/GlintfxLibrary.cmake:41-42`), e o `SOVERSION` segue o `A` (`:39`).
- Todos os alvos suportados são de 64 bits (`docs/manuals/ESCOPO.md:366`).

### Onde o plano e o código divergem (FATO, corrige o plano)

O plano é a fonte desta fatia, mas quatro afirmações dele não conferem com o código. Quem implementar segue a medida, não o plano.

1. **O gerador do `gl.xml` não é Python.** É uma ferramenta C++ construída e executada no build (`tools/gl_registry_codegen/`, com `loader_codegen.cpp`, `registry_parser.cpp` e o resto), com quatro caminhos para a compilação cruzada (`cmake/GlintfxGlCodegenHostTool.cmake`). O Python só é procurado em `tests/CMakeLists.txt`; `git grep -n -i python -- CMakeLists.txt cmake src` não acha nenhuma linha, nem de comentário, e o `PACKAGING.md` não o cita. Logo, gerar a tabela com Python **no build da biblioteca** seria um requisito novo para todo empacotador que constrói o framework do código-fonte. O plano o trata como precedente já existente, e não é. Vira o ponto 2 da lista do líder.
2. **Os literais de valor recusado são mais do que o plano diz.** São **139** chamadas a `with_rejected_value(` fora de comentário e de declaração (o plano acerta esse número). Dessas, **108** passam um literal, com **68** valores distintos. O plano diz "65 dos 139 são literais" na §4.2 e "65 literais distintos" na §2. Medido com `git grep -n 'with_rejected_value(' -- src include`, tirando as 6 linhas de comentário e as 2 de declaração e definição, e depois `grep -c 'with_rejected_value("'` e `grep -oE 'with_rejected_value\("[^"]*"' | sort -u`. INFERÊNCIA: a §4.2 do plano tomou o número de valores distintos pelo número de chamadas; a diferença entre 65 e 68 valores distintos pode vir de outra expressão de busca, e não foi investigada. O número maior reforça a opção (b): mais pontos deixam de alocar para o valor recusado.
3. **As faixas do identificador não espelham as de `gltfx_err_code`.** O código só reserva 0 (sentinela), 1..999 (genérico), 1000..1999 (asset), 2000..2999 (mapa), 3000..3999 (estilo) e "4000+ para o próximo domínio" (`err_code.hpp:39-52`). Os nove códigos em uso são todos genéricos, de 1 a 9 (`err_code.hpp:101-127`). Não existem 4xxx a 8xxx. Além disso, os dois eixos medem coisas diferentes: `gltfx_err_code` diz o **tipo** da falha, e o identificador diz **o domínio e a causa**. O mesmo `parse_failure` já sai do leitor de PNG (`src/image/`) e do leitor de eventos de entrada (`src/platform/input/evdev_stream.cpp`), medido com `git grep -l 'parse_failure' -- src`. Então um identificador da faixa 1xxx e outro da 6xxx vão carregar o mesmo código 5. **Os dois são espaços de numeração independentes**, e o registro guarda o par.
4. **O argumento dos 32 bits não decide nada aqui.** É verdade que em 32 bits o `gltfx_err` não tem folga. Mas nenhum alvo suportado é de 32 bits (ESCOPO:366), e em 64 bits o objeto tem 4 bytes de preenchimento entre `m_code` (4 bytes) e `m_context` (8 bytes). Por isso "guardar o identificador no preenchimento" é uma opção real, a (c) abaixo, e é recusada por outros motivos, não por falta de espaço.

Há uma quinta correção, de alcance: o plano diz que a forma (b) "mexe só no interior opaco de `err.cpp`". **O layout e o ABI ficam intactos, mas o cabeçalho público muda.** As 195 construções estão espalhadas em 58 arquivos de `src/`, fora de `err.cpp`, e precisam de um jeito de criar um erro que nasce apontando para o sítio estático. Como `m_context` é privado (`err.hpp:302`), isso exige um construtor privado e uma declaração `friend` em `err.hpp` (invariante I7 abaixo). Não muda tamanho, não exporta símbolo novo e não é API documentada, mas é texto novo no cabeçalho público.

## Decisão (os quatro pontos decididos pelo líder em 01/01/2027; o detalhe técnico a ratificar)

### Parte 1: o registro de diagnósticos

1. **Identificador público:** `GF` seguido de quatro dígitos (`GF3012`), com um nome-token em `snake_case` ao lado (`gfss_color_bad_hex`). O valor numérico do enumerador é o próprio número (`GF3012` vale 3012), e `0` é `unknown`. **Decidido pelo líder, ponto 1 (1a).**
2. **Faixas por domínio, no espaço próprio do registro** (correção 3): 0xxx núcleo e genérico, com 09xx reservado para defeito interno do framework (ESCOPO 27/08, decisão 2); 1xxx asset e imagem; 2xxx mapa; 3xxx estilo (gfss); 4xxx interface e `gfml`; 5xxx janela, GL e plataforma; 6xxx entrada e teclado; 7xxx aplicação; 8xxx áudio. Faixa nova só se acrescenta ao fim. O registro guarda, para cada identificador, o `gltfx_err_code` que o acompanha, e esse par é fixo.
3. **Um identificador por causa, não por ponto do código.** Pontos com a mesma causa e o mesmo conserto dividem o identificador.
4. **Fonte única:** um arquivo por identificador, `docs/diagnostics/GFnnnn.md`. O cabeçalho do arquivo fica entre duas linhas `---`, uma chave por linha, no formato `chave: valor`, lido por código da casa com a biblioteca padrão do Python. **Não é YAML:** um leitor de YAML seria pacote de terceiro, e a GL-07 (esclarecimento de 28/08/2026) só libera a biblioteca padrão. Chaves: `id`, `name`, `code` (o nome do `gltfx_err_code`), `severity`, `message` (frase curta, inglês, minúscula, sem ponto final), `help` (o conserto), `since` (versão `A.B.C.D`), `status` (`active` ou `retired`) e `excerpt` (`allowed` ou `never`, a marca da §4.4 do plano; o padrão é `allowed`). O corpo é markdown com a explicação longa.
5. **Gerado da fonte, nunca escrito à mão:** a tabela C++ da biblioteca, o enumerador público (ponto 3 do líder, E1), as páginas da wiki e o índice `docs/diagnostics/README.md`. **Decidido pelo líder, ponto 2 (G2):** script Python da casa, saída versionada, e um teste que gera de novo e reprova qualquer diferença. O build da biblioteca não passa a exigir Python.
6. **API pública** (GL-17, um assunto por cabeçalho; tudo `noexcept`, devolvendo vista para dado estático da biblioteca, sem alocar e sem cruzar CRT, o que cumpre a R5 por construção):
   - `include/glintfx/core/diag/id.hpp`: `enum class gltfx_diag_id : std::uint32_t`, com `unknown = 0` e um enumerador por identificador ativo ou aposentado (ponto 3 do líder, E1). Gerado e versionado.
   - `include/glintfx/core/diag/lookup.hpp`: `gltfx_diag_name(id)`, `gltfx_diag_number(id)` (`"GF3012"`), `gltfx_diag_message(id)`, `gltfx_diag_help(id)` e `gltfx_diag_url(id)`. Um assunto só, "consultar o registro por identificador"; cada função é um átomo. Escrito à mão.
   - Peças internas, sem cabeçalho público: `src/core/diag/table.cpp` (gerado, só dado) e `src/core/diag/lookup.cpp` (a busca, no molde de `err_code.cpp`).
   - Identificador desconhecido, vindo de um framework mais novo ou de um inteiro qualquer: `"unknown"` no nome e vistas vazias no resto (R4).
   - Tudo no `core/`, sem tocar o sistema (GL-19).
7. **O que é contrato e o que não é** (GL-26):
   - número e nome-token: contrato, só se acrescentam, nunca se reusam nem mudam de sentido. Aposentar é `status: retired` com a nota "no longer emitted", e o arquivo nunca é apagado (o `tidy` do rustc);
   - o par identificador e `gltfx_err_code`: contrato;
   - a frase, o conserto e a URL: **não são contrato** e melhoram na componente `C`. O cabeçalho diz "compare o identificador, nunca o texto".

### Parte 2: como o identificador viaja no erro (a opção b do plano)

**Cada ponto de recusa da biblioteca declara um sítio estático e imortal, e o erro nasce apontando para ele.** O sítio carrega o identificador e, quando é literal, o valor recusado. Nascer, copiar, mover e destruir esse erro não aloca nada, e o identificador não se perde nem sob falta de memória.

A forma (b) só é segura com estes invariantes. Cada um vira critério escrito antes da fatia D2 (GL-12):

- **I1. O sítio não é o `err_context` de hoje.** Ele tem `std::string` (`err.cpp:57` e `:61`), e isso impede o sítio de ter destrutor trivial: haveria um destrutor estático na saída do programa, e um erro guardado por outro objeto estático leria memória já destruída. Além disso, um `std::string` não vazio avaliado em compilação não é garantido em `constinit` nas três bibliotecas padrão (libstdc++, libc++ e a da Microsoft). Esta segunda parte é INFERÊNCIA, não medida. **Forma proposta:** o `err_context` passa a ser uma cabeça sem dono de memória, com `kind` (heap ou estático, fixado na construção e nunca alterado), `refs`, o `gltfx_diag_id` e o valor recusado literal como `std::string_view`. A parte com `std::string` vai para um tipo interno derivado, usado só no heap. A cabeça tem só membros de tipo literal com destrutor trivial, então o sítio pode ser `constinit`. A D2 prova isso compilando o sítio em GCC, Clang e MSVC, em Debug e em Release. O cabeçalho público não muda, porque continua declarando só `struct err_context;` e guardando um ponteiro para ela.
- **I2. A cópia e a destruição testam `kind` antes de tocar `refs`.** O construtor de cópia (`err.cpp:90-95`) e o destrutor (`err.cpp:103-107`) ignoram o contador quando o sítio é estático. **Um valor-sentinela alto em `refs` não basta:** vários `fetch_sub` simultâneos podem chegar a 1 e apagar memória estática. O destrutor apaga pelo tipo derivado do heap, nunca pela cabeça.
- **I2b. Todo acessor que lê campo do heap testa `kind` antes.** `path()`, `line()`, `column()`, `byte_offset()`, `os_error_code()` (`err.cpp:170-192`) e a parte de heap de `rejected_value()` passam a morar no tipo derivado. Sobre um sítio estático, eles devolvem vazio ou zero, como hoje fazem com contexto nulo, e nunca convertem a cabeça estática para o tipo derivado.
- **I3. Nada escreve no sítio estático.** Em `ensure_context()` (`err.cpp:120-160`), o sítio estático nunca entra no caminho "único dono, escreve direto" (`:125-132`): ele sempre clona. O clone é um contexto de heap que copia o `gltfx_diag_id` e a vista do literal (memória estática da própria biblioteca, então não aloca para isso). O sítio deve ser `const`, para que um defeito que escreva nele caia na memória só de leitura em vez de corromper em silêncio. A D2 escolhe entre `const` com conversão de ponteiro e `constinit` sem `const`, e registra o porquê.
- **I4. Clone que falha mantém o identificador.** É o comportamento que `err.cpp:148-150` já tem: o erro continua apontando para o sítio estático, com o identificador e o literal, e só perde o campo novo que o `with_*()` tentava gravar.
- **I5. O valor recusado em tempo de execução continua como hoje.** `with_rejected_value(v)` com texto vindo de fora clona e copia para o `std::string` do heap (R11: a memória emprestada não é guardada). O acessor `rejected_value()` devolve o texto do heap quando existe e, senão, o literal do sítio. Guardar a vista do literal não fere a R11: a memória é da biblioteca, não do chamador.
- **I6. Binários de consumidor já compilados continuam seguros** (FATO, pela seção Contexto): toda operação sobre `refs` é exportada e fora da linha, e o código `inline` só move o valor do ponteiro. Um jogo compilado com o cabeçalho de hoje e ligado à biblioteca nova copia e destrói o erro pelo código novo da biblioteca.
- **I7. O erro que nasce de um sítio tem entrada privada.** Um construtor privado de `gltfx_err`, mais uma declaração `friend` de um tipo interno (`core::err_site_access`), usado só por código da biblioteca. Esse tipo não aparece na API documentada e, no modo compartilhado, não é exportado (visibilidade oculta, `GlintfxLibrary.cmake:41-42`). Não é uma barreira: um consumidor pode definir um tipo com o mesmo nome e chamar o construtor, e no modo estático a visibilidade não separa nada. Quem faz isso usa peça interna sem promessa. O `gltfx_err_code` do erro sai do registro pelo identificador do sítio, nunca de um segundo argumento escrito à mão, para que o par identificador e código não divirja.
- **I8. O erro criado pelo consumidor** com `gltfx_err(code)` tem `diagnostic() == gltfx_diag_id::unknown`. Dar ao consumidor um jeito de pôr identificador próprio fica fora desta decisão e pode entrar depois como acréscimo (`B`).
- **I9. Acessor público:** `gltfx_err::diagnostic() const noexcept`, exportado, devolve o identificador da cabeça, ou `unknown` quando não há contexto. É a única porta de mão única desta parte.

**Limite que já existe e não muda:** um erro que sobrevive ao descarregamento da biblioteca (`dlclose` ou `FreeLibrary`) passa a apontar para dado descarregado. Hoje o destrutor exportado já exige a biblioteca carregada, então o limite é o mesmo (INFERÊNCIA sobre o uso, FATO sobre o destrutor, `err.hpp:262`).

## Opções consideradas

### Onde o identificador mora (Parte 2)

1. **(a) `with_diagnostic(id)` gravado no `err_context`.** Prós: a forma mais simples, e o mesmo molde dos outros `with_*()`. Contras: sob falta de memória o anexo se degrada (`err.hpp:124-141`), e o identificador some justo quando mais importa. Cada ponto continua alocando.
2. **(b) Sítio estático imortal. ESCOLHIDA pelo líder (ponto 4, 4a).** Prós: zero alocação para nascer, copiar e destruir; o identificador e o literal sobrevivem à falta de memória; nas 108 das 139 chamadas com valor recusado literal (correção 2), o valor recusado deixa de alocar, e o ponto inteiro só aloca zero quando não encadeia outro `with_*()`, que ainda clona; layout e tamanho de `gltfx_err` intactos; tudo o que muda fica atrás da fronteira opaca, menos o acessor e a entrada privada. Contras: um ramo a mais na cópia e no destrutor exportados; a divisão de `err_context` em cabeça e parte de heap; uma declaração estática por ponto de recusa nas fatias de D3; texto novo no cabeçalho público (I7).
3. **(c) Identificador no preenchimento de 4 bytes de `gltfx_err` em 64 bits.** Prós: zero alocação sempre, inclusive em erro sem contexto; acessor `inline`; o consumidor poderia marcar os próprios erros. Contras:
   - consome para sempre os únicos bytes livres do envelope de tamanho travado;
   - rompe o contrato escrito "exactly two members" (`err.hpp:142-152`);
   - o movimento e a atribuição `inline` já compilados em jogos copiam só os dois membros nomeados (`err.hpp:226-258`), e perderiam o identificador em silêncio até a recompilação;
   - fecha o 32 bits de vez, porque o `static_assert` de `err.hpp:315` passaria a falhar ali;
   - não salva o literal do valor recusado, que continua alocando.

   Antes da 1.0 o custo de ABI é permitido (`SOVERSION 0`), mas o custo de desenho fica. Se o líder preferir, é o item 4 da lista dele.
4. **(d) Identificador nos bits altos de `m_code`.** Recusada: `code()` é contrato e é lido `inline` (`err.hpp:265`), e todo `switch` de consumidor sobre o código quebraria.

### Como o gerador entra no build (Parte 1, item 5)

1. **(G2) Script Python da casa, saída versionada no repositório, com teste de deriva no `ctest`. ESCOLHIDA pelo líder (ponto 2, 2a).** O build da biblioteca não ganha requisito nenhum; o teste roda onde o Python já é exigido (`tests/CMakeLists.txt`); a saída gerada aparece no diff e na revisão. Contra: arquivo gerado no repositório, mas escrito por uma mão só, a do gerador, e o teste reprova qualquer edição à mão.
2. **(G1) Script Python executado no build da biblioteca.** Nunca há deriva. Contra: o Python vira requisito de quem constrói o framework do código-fonte, e isso é precedente (correção 1): muda o `PACKAGING.md` e a fronteira de 28/08/2026 da GL-07, que tratou o Python como ferramenta instalada no preparo de cada ambiente nosso.
3. **(G3) Ferramenta C++ construída no build, como a do `gl.xml`.** Nenhuma linguagem nova no build. Contra: herda os quatro caminhos de compilação cruzada de `GlintfxGlCodegenHostTool.cmake` para gerar uma tabela de texto.
4. **(G4) Script do próprio CMake, na configuração.** Recusada: a medida de 28/08/2026 (GL-07) mostrou que ler dado estruturado com a semântica de lista do CMake perdeu 94% dos eventos em silêncio.

### Como o programa do consumidor compara o identificador (Parte 1, item 6)

1. **(E1) Um enumerador por identificador no `id.hpp`, gerado e versionado (par natural da G2). ESCOLHIDA pelo líder (ponto 3, 3a).** Erro de grafia vira erro de compilação, e o portão de colisão de nomes públicos (R6) varre os enumeradores junto com o resto de `include/`. Contra: o cabeçalho cresce a cada lote de D3. Cresce como dado gerado, não como função, então não é monolito pela régua da GL-17; ainda assim, cada lote o toca.
2. **(E2) Sem enumeradores: o consumidor compara pelo nome-token ou pelo número, em texto.** O cabeçalho não muda nunca. Contra: grafia errada passa calada.
3. **(E3) Enumeradores gerados na pasta de build e instalados.** Nunca há deriva. Contra: o cabeçalho público sai da árvore `include/`, e os portões que leem `include/` teriam de aprender a pasta de build.

## Pontos decididos pelo líder

Os quatro pontos foram levados ao líder por `AskUserQuestion` em 01/01/2027, com a recomendada primeiro. **As respostas, verbatim, como o coordenador da sessão as repassou** (a hora não foi registrada):

| Ponto | Resposta verbatim | Opção | O que fica valendo |
|---|---|---|---|
| 1. Forma do identificador | *"Código e nome (Recomendado)"* | (1a) | `GF` mais quatro dígitos, faixas por domínio, nome-token ao lado; número e nome nunca se reusam |
| 2. Como o gerador entra no build | *"Não precisa (Recomendado)"* | (2a), a G2 | script Python da casa, saída gerada salva no repositório, teste que reprova a saída desatualizada; quem compila o framework não precisa de programa novo |
| 3. Como o jogo compara | *"Constante no framework (Recomendado)"* | (3a), a E1 | um enumerador por identificador em `include/glintfx/core/diag/id.hpp`, gerado e versionado |
| 4. Como o identificador viaja no erro | *"Nunca se perde (Recomendado)"* | (4a), a opção (b) | sítio estático imortal, com os invariantes I1 a I9 e o I2b |

As opções como foram apresentadas ficam abaixo, para quem quiser saber o que foi recusado.

1. **A forma do identificador e a regra de nunca reusar** (porta de mão única desde a primeira publicação):
   - (1a) `GF` mais quatro dígitos, faixas por domínio, nome-token ao lado (Recomendada). É o que fazem o rustc (`E0308`) e o Bevy (`B0001`): o número é o que a pessoa busca, e o nome é o que o programa compara. Contra: mil identificadores por domínio, e nenhum número ou nome pode voltar atrás depois de publicado.
   - (1b) Só o nome-token, sem número. Mais simples. Contra: a busca na wiki e na web fica pela grafia exata, e a pessoa não tem um código curto para citar.
   - (1c) Número derivado do `gltfx_err_code` mais um sufixo. Contra: prende o identificador ao tipo da falha e não ao domínio (correção 3); o mesmo `parse_failure` já cobre o PNG e a entrada.
2. **Como o gerador entra no build:**
   - (2a) G2, saída versionada e teste de deriva (Recomendada). O build da biblioteca fica como está.
   - (2b) G1, Python no build da biblioteca. Contra: requisito novo para todo empacotador, o primeiro fora dos testes.
   - (2c) G3, ferramenta C++ como a do `gl.xml`. Contra: o custo da compilação cruzada para uma tabela de texto.
3. **Como o jogo compara o identificador no código dele:**
   - (3a) E1, um enumerador por identificador no cabeçalho público (Recomendada).
   - (3b) E2, só por nome ou número em texto.
4. **Ratificar a Parte 2:**
   - (4a) Sítio estático imortal (Recomendada). O identificador e o literal sobrevivem à falta de memória, e o tamanho do erro não muda.
   - (4b) `with_diagnostic` no contexto. Contra: o identificador some sob falta de memória.
   - (4c) O identificador nos 4 bytes livres do erro. Contra: gasta o último espaço livre do envelope travado, fecha o 32 bits e deixa jogos já compilados perderem o identificador até recompilar.

## Custo de ABI e de contrato (GL-26)

| Peça | Antes da 1.0 (`SOVERSION 0`) | Depois da 1.0 | Porta de mão única? |
|---|---|---|---|
| Número `GFnnnn` e nome-token | acrescentar: `B` | acrescentar: `B`; remover ou reusar: nunca | sim, a forma e a regra de nunca reusar |
| Par identificador e `gltfx_err_code` | `B` ao nascer | fixo | sim |
| Enumerador em `id.hpp` (E1) | acrescentar: `B` | acrescentar: `B` | o valor de cada um, sim |
| `gltfx_diag_*` | `B` | `B` | não |
| `gltfx_err::diagnostic()` | `B`, exportado, tamanho intacto | `B` | sim, depois de publicado |
| Construtor privado e `friend` em `err.hpp` | nenhum símbolo exportado, layout intacto | idem | não |
| Cabeça e parte de heap do `err_context`, sítio estático | interno, opaco (GL-19) | interno | não |
| Campo `id` em `gltfx_gfss_diagnostic` (`token.hpp:214-220`) | livre só até a `GFSS-API` (W10) | campo novo em agregado visível: `A` | sim; entra no lote 2 de D3 ou na `GFSS-API`, o que vier primeiro |
| Frase, conserto e URL | `C` | `C` | não é contrato |
| Formato dos `docs/diagnostics/*.md` | dado interno, não é entregue ao consumidor | idem | não |

Nada aqui sobe o `A` nem muda o `SOVERSION`.

## Consequências

**Positivas:**
- Uma fonte só para identificador, frase, conserto e wiki, sem cópia em duas mãos.
- O identificador atravessa cópia, movimento e falta de memória sem alocar.
- Nas 108 chamadas com valor recusado literal, o valor recusado deixa de alocar; o ponto que também grava caminho ou posição ainda clona uma vez, como hoje.
- Os tokens de hoje (`gltfx_err_fields`, R7) continuam sendo o que se compara. A frase fica ao lado deles, nunca no lugar.

**Negativas, aceitas como custo:**
- `err_context` se divide em cabeça e parte de heap, e a cópia e o destrutor exportados ganham um ramo.
- Cada ponto de recusa ganha uma declaração estática nas fatias de D3.
- `err.hpp` ganha texto novo, embora sem mudança de layout nem de símbolo exportado.
- Há arquivo gerado no repositório (G2), e o teste de deriva passa a ser obrigatório.

**Riscos e pontos de atenção** (numerados como "Risco N" para não colidir com as regras R1 a R12 da `api-conventions.md`):
- **Risco 1.** O `constinit` do sítio falhar num compilador. Mitigação: a cabeça só tem tipo literal de destrutor trivial (I1). A primeira prova vermelha da D2 é compilar o sítio nos três compiladores.
- **Risco 2.** Um caminho esquecido escrever no sítio estático, ou ler campo de heap nele. Mitigação: o sítio `const` (I3), o teste de `kind` em todo acessor (I2b) e um teste que chama cada `with_*()` e cada acessor sobre um erro nascido de sítio e confere que o sítio ficou igual.
- **Risco 3.** Duzentas frases em inglês escritas à mão (D3). Mitigação: o `technical-writer` e a regra de estilo do rustc-dev-guide, como diz o plano.
- **Risco 4.** O nome-token colidir com macro ou com nome da biblioteca padrão. Mitigação: o portão de colisão (R6) varre os enumeradores, e a auditoria de colisão da `api-conventions.md` ganha a família `gltfx_diag_*`.
- **Risco 5.** A `GFSS-API` (W10) congelar `gltfx_gfss_diagnostic` antes de ele ganhar o campo `gltfx_diag_id id`. Depois disso, o campo custa um `A` (plano, §4.2 e §7). Mitigação: o campo entra no lote 2 de D3 ou na própria `GFSS-API`, o que vier primeiro, por critério escrito nas duas.

## Critérios de aceite que este registro fixa

**D1:**
- identificador desconhecido dá `"unknown"` e vistas vazias;
- zero alocação nas cinco consultas;
- teste de só-acrescentar contra uma lista congelada versionada;
- teste que reprova arquivo apagado, número repetido ou nome repetido, imprimindo quantos conferiu (GL-40);
- leitor do cabeçalho `chave: valor` com a biblioteca padrão do Python, e a chave desconhecida reprova;
- o teste de deriva (G2) reprova uma edição à mão na saída gerada, e é visto vermelho antes (GL-20).

**D2:**
- I1 a I9, com o I2b, cada um com teste;
- `err_no_alloc_test` estendido: nascer de um sítio, copiar, mover e destruir alocam zero;
- `with_path` com alocação forçada a falhar mantém o identificador e o literal;
- cópia concorrente do mesmo erro nascido de sítio, sob o sanitizer de threads se a perna existir, ou pelo menos sob ASan;
- o sítio compila como `constinit` em GCC, Clang e MSVC (GL-04).

## Reversibilidade

**Híbrida.**
- O interior (cabeça, parte de heap, sítio estático, `kind`) é porta de duas vias: mora atrás da fronteira opaca (GL-19), e trocar para a (a) depois não muda nada que o consumidor veja.
- São de uma via só: a forma `GFnnnn` com a regra de nunca reusar, o par identificador e código, os enumeradores (E1) e o acessor `gltfx_err::diagnostic()`, assim que publicados.
- A (c), recusada pelo líder no ponto 4, seria de uma via: gastaria o preenchimento do envelope travado.

## O que este registro não cobre

O formato de texto e JSON (§4.3 do plano), o trecho marcado (§4.4), o receptor de log (§4.5), o `gltfx_rslt` em Release (§4.6) e o relatório de queda (§4.7 e §4.8) têm fatias e critérios próprios. A entrada correspondente no registro de decisões do mês é da fatia D0 (GL-11: só no ramo).

## Quando reabrir

- O líder mudar alguma das quatro respostas de 01/01/2027.
- Um alvo de 32 bits entrar na GL-04: a opção (c) deixa de existir, e a (b) continua valendo.
- O `constinit` do sítio falhar num compilador suportado, e a cabeça não puder ficar trivial.
- O consumidor pedir para marcar os próprios erros com identificador (I8).
