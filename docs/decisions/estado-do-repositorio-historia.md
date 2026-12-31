# Estado do repositório: a história das regras do `CLAUDE.md`

**Para que serve.** Guarda a origem das duas regras que a seção "Estado atual do repositório" do [`CLAUDE.md`](../../CLAUDE.md) impõe, e os fatos datados que saíram de lá quando o arquivo foi reduzido a ponteiro. As regras continuam no `CLAUDE.md`; aqui fica o porquê. Guarda também o que saiu das seções "Comandos" e "Pendências" nos mesmos cortes.

**Quem lê.** Agentes e mantenedores deste projeto, antes de editar aquela seção ou de confiar num job novo do CI.

**Como ler.** Todo fato daqui tem data e vale para aquela data. Para saber o estado de hoje, rode o comando que a seção do `CLAUDE.md` indica; não copie número deste arquivo.

## A seção não carrega contador

A versão da seção escrita em 22/08/2026 gravava números, como a quantidade de commits e de casos de teste. Em 25/08/2026, uma verificação reprovou o item `DOC-ESTADO` por isso: a seção dizia cinquenta e seis commits e nove casos de teste, quando o real já era cento e dois commits e quinze casos. O próprio item criado para consertar documentação obsoleta ficou obsoleto em poucos dias. O histórico completo do item está na linha `DOC-ESTADO` do [`TODO.md`](../../TODO.md).

A regra que saiu disso está no `CLAUDE.md`: todo número que muda por fatia entra como o comando que o mede, nunca como o valor medido, porque comando não apodrece e número escrito sim. Fato estrutural (o que existe e por quê, não quanto) fica em prosa e datado.

A regra ganhou portão em 06/09/2026 (commit `c8af25c0`). O `tests/tools/check_claude_md_state_numbers.py`, registrado no `tests/CMakeLists.txt` como `claude_md_state_numbers_test`, reprova a seção quando sobra nela um dígito fora das isenções. As isenções estão no cabeçalho do próprio script: trecho entre crases, citação de lei, data completa, número de versão, hash de commit e referência de seção de outro documento.

## Portão que nunca rodou no ambiente real não é portão

Os quatro jobs acrescentados pela onda W1 (`lint`, `sanitizer`, `gitleaks` e `wayland-container`) estrearam no GitHub Actions real em 25/08/2026, e um deles quebrou na estreia. O `sanitizer` morreu no link com `cannot find libasan.so`: no Fedora, `libasan` e `libubsan` são pacotes **separados** do `gcc-c++`, e o job nunca os instalava. **Passava localmente porque a máquina do líder os tem.** Foi consertado e ficou verde.

A regra que ficou vale para todo job novo e está no `CLAUDE.md`, com os dois comandos que comparam a lista de jobs do `.github/workflows/ci.yml` com a da última execução empurrada. O motivo dela é este caso: o verde de um portão que ainda não rodou no servidor é o de rodada local, e a rodada local compartilha a máquina com quem escreveu o portão.

O `.github/workflows/ci.yml` e o `tests/container/Containerfile` citam este caso como o bullet "Os quatro jobs acrescentados pela onda W1" do `CLAUDE.md`. Desde o corte, a narrativa mora aqui, e o bullet do `CLAUDE.md` traz a regra e um link para cá.

## Fatos datados que saíram da seção

- **Camadas e backends em 25/08/2026.** A seção listava duas camadas em `src/` (`core/` e `platform/`) e dizia que o único backend era o `platform/wayland/`, que só ligava ao alvo da biblioteca o binding gerado do `xdg-shell` (item `WL-PROTO`). Código de conexão e de evento ainda não existia: a seção o dava como fatia futura, `WL-DISPLAY`. Para ver o que existe hoje: `ls src/` e `ls src/platform/`.
- **A seção "Comandos" em 25/08/2026.** Os comandos dela foram reexecutados nesse dia e funcionaram: configuração, compilação e `ctest`, nos modos shared e estático, com `exit 0` nos três.


## Fatos estruturais que saíram do `CLAUDE.md` em dezembro de 2026

- **Harness de teste próprio** em `tests/harness/` (`check.hpp`/`.cpp`, macro `GLINTFX_CHECK`; `test_registry.hpp`/`.cpp`, macro `GLINTFX_TEST`). Existe porque a **GL-07 proíbe Catch2 e GoogleTest**: são dependência de terceiro, e a lib tem dependência zero.
- **Camadas (GL-19):** quais existem, meça com `ls src/`, e os backends, com `ls src/platform/`. `core/` é o núcleo puro, que não toca o SO, e `platform/` é a única camada que toca o SO, fora a exceção documentada do carregador de GL em `render/` (GL-31). O `src/platform/CMakeLists.txt` documenta que cada backend nasce como `add_subdirectory()` irmão, nunca misturado a outro (conferido em 28/11/2026).
- **`cmake/`:** um arquivo por assunto: opções, flags de compilação, definição do alvo da lib, instalação e empacotamento, harness de teste, geração do binding Wayland via `wayland-scanner`, template do `.pc` para empacotador externo. A quantidade cresce a cada fatia de infraestrutura; meça com `ls cmake/`.
- **`tests/tools/`:** gates de shell registrados como `add_test` condicionais, cobrindo consumo instalado, embutido (embed), exports, layout de instalação, violação de camada, colisão de nome de alvo CMake, nome do artefato de saída, cobertura de higiene de header público e o `.pc` gerado. A quantidade cresce a cada gate novo; meça com `ls tests/tools/`.
- **`tests/container/`:** nasceu na onda W1 (item `TEST-WLCONT`) para cumprir a GL-09. Sobe `kwin_wayland` **dentro** de um container Docker, com `check_isolation.sh` provando, por `docker inspect`, que nenhuma montagem do host (`XDG_RUNTIME_DIR`, socket `wayland-0`, `/dev/uinput`) atravessa a fronteira, sempre antes de qualquer interação com o compositor.
- **Alvo primário (GL-04):** o job da matriz `linux` chamado `Fedora (primario)`. **Desde 20/11/2026, por decisão do líder, a imagem do CI fica fixa durante a onda, e CMake, KWin e Clang novos só entram na troca de onda** (regra e verbatim na GL-04 do `GODS_LAWS.md`). **Não leia daqui qual imagem o CI usa:** meça com `grep -nE '(container|imagem): ' .github/workflows/ci.yml`.
- **Os portões que a onda W1 acrescentou (GL-23):** `-Werror`/`/WX` ligado nos dois modos (shared e estático) dos jobs Linux e Windows via `-DGLINTFX_WERROR=ON`; três jobs de CI dedicados, `lint` (clang-format, clang-tidy, cppcheck), `sanitizer` (ASan/UBSan) e `gitleaks` (scan de segredo, `fetch-depth 0`, histórico inteiro), todos rodando só no alvo primário (Fedora, na imagem fixa da onda; não leia o número da versão daqui, ver o bullet acima); e o script local `tools/preci.sh`, espelho do CI, com os modos `--fast`, `--lint-only`, `--sanitizer-only` e `--selftest` (este último provado contra fixtures em `tests/preci_fixtures/`, não contra a árvore real).
- **Os quatro jobs acrescentados pela onda W1 deixaram uma regra, que vale para todo job novo: portão que nunca rodou no ambiente real não é portão.** O verde que ele exibe é o de rodada local, e rodada local compartilha a máquina com quem o escreveu. **Antes de confiar num job, compare as duas listas:** a local (leia o `.github/workflows/ci.yml`) contra a da última execução empurrada (`gh run view $(gh run list --limit 1 --json databaseId -q '.[0].databaseId') --json jobs -q '.jobs[].name'`). Se a segunda for menor, o que falta ainda não foi exercido. A estreia que ensinou isso está em [`estado-do-repositorio-historia.md`](estado-do-repositorio-historia.md).
- **Quarto componente de versão (item `VER-4C`, GL-26):** `struct version` em `include/glintfx/core/version.hpp` ganhou `tweak_version` como quarto e último campo, casando com a tag `vA.B.C.D`. Reabertura de layout aceita só porque o projeto é pré-1.0 (`SOVERSION` ainda fixo em zero, sem consumidor externo conhecido).

Comandos provados verdes em 21/08/2026 (FUND-3), na forma exata usada pelo job `linux` do CI (`.github/workflows/ci.yml`) para o modo shared (default). Para o modo estático, acrescente `-DBUILD_SHARED_LIBS=OFF` ao configurar.
Sempre com `export TMPDIR=<projeto>/.trabalho/tmp` antes de configurar/linkar nesta máquina (`/tmp` é tmpfs; emenda de 22/10/2026 na GL-09: fora da partição `/`). **Número de casos por modo não é fixo aqui:** meça com `ctest --test-dir build -N` (shared) e `ctest --test-dir build-static -N` (estático); os dois modos diferem só por `visibility_test`, que exige `BUILD_SHARED_LIBS=ON` em Unix (é `nm -D` numa `.a`, não faz sentido no modo estático). Esta linha já gravou "3/2" e depois "9/8" como se fossem constantes, e as duas versões apodreceram em dias: não repita o erro.
- **Espaço em disco se mede com `btrfs filesystem usage /`** (sem `sudo`), lendo `Device unallocated` e o `min` de `Free (estimated)`. O `df` mente em btrfs.

## O que saiu da seção "Pendências" do `CLAUDE.md`

A versão da seção anterior ao corte de 28/11/2026 dizia também como ler a tabela. O `CLAUDE.md` de hoje só aponta para o [`TODO.md`](../../TODO.md). As regras continuam no próprio `TODO.md`, que é a fonte; aqui fica o resumo, para quem chega pelo `CLAUDE.md`. Em divergência, vale o `TODO.md`.

- **A contagem de itens não é fixa.** Meça com o comando do bullet "Total de itens" da seção "Proveniência (GL-27)" do `TODO.md`. O comando que a seção antiga trazia, `grep -cE '^\| [0-9]' TODO.md`, não serve mais: ele só conta as linhas cuja nota `WSJF` começa por dígito logo depois da barra, e deixa de fora as linhas com `(pontuar)` e as com espaço extra antes do número. Medido em 31/12/2026: o comando antigo deu 693, e a tabela tem 1328 itens.
- **A coluna `Onda` marca os passos paralelizáveis**, isto é, os de igual valor que podem andar juntos. A dependência vence a nota `WSJF` quando as duas entram em conflito. Fonte: o parágrafo de abertura do `TODO.md`.
- **Item com porta de mão única traz na descrição o que congela e a exigência de revisão de API dedicada.** A marca é `[PMU]`, e a revisão dedicada vem antes do commit da fatia, além da revisão de código normal. Fonte: a seção "Marcas usadas na coluna Descrição Técnica" do `TODO.md`; as regras da revisão estão em [`api-conventions.md`](../api-conventions.md).
