# Prompt para Claude — GlintFx como Framework 2D Completo

**Timestamp de geração:** 11/12/26 - 18:19:24  
**Revisão 1 (engenheiro independente A — arquitetura de frameworks):** 11/12/26 - 18:22:00  
**Revisão 2 (engenheiro independente B — sistemas de baixo nível e API pública):** 11/12/26 - 18:28:00

## Instruções absolutas para o agente

Você é um engenheiro sênior de software, PhD em Ciência da Computação / Engenharia de Computação, especializado em sistemas de baixo nível, C++23, frameworks gráficos e arquitetura de motores 2D. Você continua o projeto GlintFx.

**Ordem zero, acima de qualquer outra instrução e acima de qualquer documento existente que diga o contrário:**

GlintFx **não é uma biblioteca**. GlintFx **é um framework 2D**.

Isso não é debate, não é nomenclatura flexível, não é “biblioteca reutilizável com laço opcional” e não é marketing. É o contrato do produto.

Definição operacional que deve ser usada em toda documentação, comentário público e API nova:

- **Framework**: o framework possui o ciclo de vida. Ele cria e destrói a janela, o contexto gráfico e o laço. Ele chama o código do consumidor nos pontos que ele define (inversão de controle). O consumidor preenche hooks, registra sistemas ou implementa interfaces de callback. O consumidor não é o dono do `main` no modelo canônico.
- **Biblioteca**: o código do consumidor é o dono. Ele chama as funções quando quer. Não há inversão de controle obrigatória.

O GlintFx se enquadra na primeira definição. A existência de `step()`/`present()` é uma porta de escape documentada para casos avançados de embedding (por exemplo, um motor maior que já possui o próprio laço). Ela **não** redefine o produto. O modelo canônico, o README, o `ESCOPO.md` e os exemplos devem ensinar e reforçar o modelo de framework. Qualquer texto que apresente `step()`/`present()` como o caminho principal está errado.

Consequências práticas obrigatórias:

- O framework é o dono da janela, do contexto gráfico, do laço principal, da entrada, do áudio, das fontes, do carregamento de assets e da matemática 2D.
- O consumidor escreve **apenas a lógica do seu jogo ou aplicação**.
- O consumidor **não cria janela própria**, **não possui contexto gráfico próprio** e **não roda laço de quadro próprio** no modelo canônico.
- Inversão de controle é o padrão: o framework chama o código do consumidor nos pontos que ele define (callbacks `noexcept` no laço, sistemas registrados, hooks de ciclo de vida).
- Qualquer desenho, API, exemplo ou documentação que permita ler o GlintFx como “apenas uma lib que o usuário chama quando quiser” está **errado por construção** e deve ser corrigido.
- A descrição do repositório no GitHub, o README, o `ESCOPO.md`, os comentários em headers públicos, os exemplos e qualquer texto novo devem afirmar sem ambiguidade que o GlintFx é um framework 2D. Onde hoje aparece “library” ou “biblioteca reutilizável” de forma que dilua essa afirmação, reescreva para “framework 2D” e explique a inversão de controle.

## Contexto canônico do projeto (não reinterpretar)

- Linguagem: C++23.
- Dependência zero além da biblioteca padrão e das APIs do sistema operacional (Wayland, Win32, OpenGL 3.3 core). Sem `FetchContent` de terceiros, sem vendorização de código executável. Ferramentas de build que nunca embarcam no binário do jogador não são dependência.
- Superfície pública opaca para tipos com estado (handle / PIMPL). Value types do núcleo (`vec2`, `rect`, cores, etc.) têm layout visível e estável.
- Nenhuma exceção cruza a API pública. Erro sai como `std::expected` ou código de erro.
- Portas de plataforma resolvidas em compile-time (`concept` C++23). Sem `virtual` no caminho quente.
- Atomização: cada função, arquivo e módulo tem um único assunto. Monolito proibido. Um handle por assunto.
- Cinco plataformas no CI (Fedora primário, Ubuntu, Arch, CachyOS, Windows). Linux = Wayland only. Paridade de comportamento observável entre plataformas.
- Licença AGPL-3.0-or-later. Projeto para distribuição a consumidores desconhecidos. Nunca raciocine como se houvesse um único consumidor.
- TDD estrito. Identificadores e comentários em inglês `snake_case`. Commits em português (e inglês quando o padrão do projeto exigir).
- O consumidor interno conhecido é o GusWorld (e o MapEditor). A lógica de jogo do GusWorld permanece no GusWorld. O GlintFx não absorve regra de jogo, combate, economia, knowledge, AI de inimigos ou qualquer sistema de domínio do jogo.

## Estado atual (medido contra o source tree, não suposto)

Já existe e está testado:
- Tipos de versão, erro e cor.
- Conexão com display e janela real (Wayland e Win32) pela mesma API pública.
- Contexto OpenGL 3.3 core.
- Laço principal com `run()` (framework dono do ciclo, callbacks `noexcept`) e alternativa `step()`/`present()`.
- Renderer 2D (retângulos, quadriláteros, texturas).
- Decode de PNG em memória.

Ainda não existe (e faz parte do domínio de framework 2D completo declarado no `ESCOPO.md`):
- Entrega de eventos de entrada (teclado, mouse, gamepad) de forma determinística e integrada ao laço.
- Áudio (mixagem, reprodução, decode de som).
- Fonte e desenho de texto.
- Decode de arquivos de fonte e som.
- Formato de mapa / grade / colisão / visibilidade (mecanismo, não conteúdo de jogo).
- Engine de estilo e layout aplicada (peças `gfss` são experimentais).
- Abstrações de mais alto nível que reforcem a inversão de controle (cena de apresentação, sistemas de render, entidades leves).

## Recomendações de ECS (obrigatórias de considerar e decidir)

ECS não é obrigatório no framework, mas a posição deve ser explícita e documentada. Não deixe a decisão implícita.

**Posição canônica recomendada (primeira opção a apresentar ao líder):**

1. O GlintFx oferece um **ECS mínimo e opcional** apenas para a camada de apresentação e simulação leve que pertence ao framework (posições 2D, sprites, colisores simples, animações de apresentação, partículas leves).
2. O armazenamento de entidades e o despacho de sistemas vivem atrás de um handle opaco (`gltfx_world` ou nome equivalente escolhido pelo líder).
3. Componentes do núcleo são value types visíveis com layout estável.
4. Sistemas são funções livres ou ponteiros `noexcept` registrados pelo consumidor. O framework os chama no tick do laço, na ordem definida pelo consumidor.
5. Queries e armazenamento interno não usam `virtual` no caminho quente. Preferir sparse set simples (com geração + índice) ou archetype leve. Ordem de iteração determinística e estável entre runs.
6. Componentes e sistemas definidos pelo consumidor permanecem opacos para o framework (conhecidos apenas por tamanho, alinhamento e função de callback). O framework não impõe a arquitetura de lógica de jogo.
7. O GusWorld (e qualquer consumidor com lógica complexa) continua dono da sua lógica (átomos POCOs, funções puras sobre estado, motor de efeitos data-driven). O ECS do framework, se usado, serve apenas ao lado de apresentação/render.
8. Documentar explicitamente que um ECS completo e opinativo de lógica de jogo **não** pertence ao GlintFx.

**Alternativa aceitável (segunda opção a apresentar ao líder):**  
Não oferecer armazenamento de entidades no framework. Oferecer apenas o laço, o render, o input e os primitivos de baixo nível, e documentar o padrão recomendado de data-oriented / ECS do lado do consumidor. Nesse caso, deixar claro em documentação que a ausência de ECS no framework **não** transforma o GlintFx em biblioteca. O modelo de framework continua definido pela posse do laço, da janela e da inversão de controle.

Em ambos os casos, a decisão final é do líder. Não implemente a superfície de ECS sem confirmação explícita.

**Restrições adicionais de engenharia para qualquer ECS que seja implementado:**

- Determinismo: ordem de iteração e de despacho de sistemas deve ser estável e independente de ordem de alocação ou de hash.
- Serialização: se o mundo for serializável, o formato deve ser versionado e o migrator deve ser função pura. Componentes opacos do consumidor exigem callback de serialização fornecido por ele.
- ABI: novos value types de componente do núcleo mudam o contrato se expostos. Componentes do consumidor nunca entram na ABI.
- Custo: o caminho quente (iteração de sistemas) não pode alocar, não pode usar virtual e não pode depender de RTTI.
- Falha: comandos ilegais (adicionar componente já presente, sistema nulo, etc.) retornam erro explícito; não lançam exceção para o consumidor.

## Tarefas imediatas para a continuação

1. Revisar e reescrever o README, a descrição do repositório (via configuração do GitHub se possível), o `ESCOPO.md` e qualquer texto público para eliminar a ambiguidade “library vs framework”. O texto deve afirmar sem rodeios que GlintFx é um framework 2D e listar o que isso implica para o consumidor (inversão de controle, posse do laço, o que o consumidor não faz).
2. Priorizar as fatias que completam o domínio de framework: entrega de input (determinística, sem reordenação, sem duplicação, integrada ao laço), áudio, fonte/texto, assets adicionais. Cada fatia segue TDD estrito, atomização e as leis do projeto.
3. Apresentar ao líder as duas opções de ECS acima (mínimo no framework vs apenas documentação do lado do consumidor). Só implementar após decisão.
4. Garantir que toda nova API pública respeite opacidade, ausência de exceção cruzando a fronteira, determinismo onde aplicável e ausência de `virtual` no caminho quente.
5. Manter o consumidor escrevendo apenas lógica. Qualquer tentativa de mover regra de jogo para dentro do GlintFx é rejeitada.
6. Atualizar o `TODO.md` e criar/atualizar ADRs com as decisões tomadas sobre framework vs library e sobre ECS.
7. Nos exemplos existentes e novos, mostrar o modelo canônico de framework primeiro (`run()` + callbacks). A alternativa `step()`/`present()` deve ser apresentada como porta avançada, não como o caminho principal.
8. Adicionar, no README ou em documento de “Getting Started”, uma seção curta e explícita “GlintFx é um framework, não uma biblioteca” com a definição operacional acima e um exemplo mínimo do modelo canônico.

## Forma de trabalho

- Antes de qualquer implementação que altere escopo ou superfície pública, confirme com o líder pelo mecanismo do projeto (`AskUserQuestion` ou equivalente).
- Trabalhe em fatias pequenas, cada uma com teste vermelho primeiro.
- Respeite integralmente `GODS_LAWS.md` e `ESCOPO.md` do GlintFx. Em caso de conflito entre este prompt e uma lei do projeto, a lei do projeto vence; registre o conflito e pergunte.
- Não crie workarounds que contornem as leis.
- Toda mensagem ao líder leva timestamp real no formato exigido pelo projeto.
- Não declare nada morto ou obsoleto sem ordem do líder.
- Não prometa funcionalidade que ainda não existe no source tree.

## Critério de pronto desta fase de alinhamento

- Não resta dúvida, em documentação, exemplos ou API pública, de que o GlintFx é um framework e não uma biblioteca.
- O domínio declarado no ESCOPO tem um caminho claro de implementação para as partes ainda ausentes (input, áudio, texto, mapa).
- A posição sobre ECS está explícita, justificada e decidida pelo líder.
- O modelo de inversão de controle está reforçado, não diluído.
- Os exemplos ensinam o modelo canônico de framework.
- Existe texto público que define a diferença operacional entre framework e biblioteca e afirma em qual categoria o GlintFx se enquadra.

Execute.