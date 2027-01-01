# Provas que faltavam: estado do objeto movido e caminho relativo nos portões

Medido em 30/12/2026, sobre `ecbdc89d` (`origin/main`), por agente que não é o autor dos casos (PR 354) nem do conserto (PR 345). Este documento registra fatos. Ele não dá veredito: a decisão é do main.

Proofs that were missing: moved-from state and relative paths in the gates. Measured on 2026-12-30 on `ecbdc89d` by an agent that wrote neither the cases nor the fix. Facts only, no verdict.

Os dois itens da tabela: `MOVED-STATE-AUDIT` (faltava o vermelho dos cinco casos, e o do laço repetido por outro que não o autor) e `PORTAO-LINK-CAMINHO-RELATIVO` (faltava o resultado da varredura dos outros portões).

## 1. Os cinco casos vistos vermelhos

### Como foi medido

- A sabotagem ficou numa cópia de trabalho própria, nunca commitada. Nenhum arquivo de teste mudou.
- As fixtures `window_parity_test`, `loop_parity_test` e `draw2d_parity_test` foram compiladas pela receita do `tests/container/Containerfile`, num contêiner com teto e sem rede, em quatro variantes: limpa e sabotada, sem e com ASan (as flags do CI).
- Elas rodaram pelo `tests/container/exec_fixture.sh` dentro do contêiner do compositor, sem montagem do host. O `check_isolation.sh` passou antes das primeiras execuções.
- Os mutantes das fachadas têm portão por variável de ambiente. Sem a variável, as doze execuções (limpa e sabotada, dois modos, três fixtures) saíram `rc=0`.
- `err_context_test` não abre janela e rodou no hospedeiro, pela fila `pesado`.

### O mutante que cada caso precisa

Deixar a origem cheia em **toda** construção por movimento (o mutante ingênuo) derruba o binário dentro do próprio `open()`, antes de o caso rodar: `gltfx_rslt` move o objeto recém-aberto. Esse vermelho não mede o caso. O mutante que mede deixa a origem cheia só na **última** construção por movimento daquele tipo, que é a que o caso faz (`n` contado na execução verde).

| Caso | Mutante | Sem ASan | Com ASan: onde caiu |
|---|---|---|---|
| janela | a 7ª construção por movimento não esvazia a origem | `rc=139`, sem linha de falha | `heap-use-after-free` em `is_open()`, chamado por `window_moved_from_destructor_is_safe`, `window_parity_test.cpp:82` |
| display | a 7ª não esvazia a origem | `rc=134`, imprime `MOVED-DISPLAY is_open() is false after the husk died` | `heap-use-after-free` em `is_open()`, `display_moved_from_destructor_is_safe`, `window_parity_test.cpp:119` |
| laço | a 17ª não esvazia a origem | `rc=134`, **depois** de `MOVED-LOOP-IS-OPEN` e `MOVED-LOOP-STEP` saírem OK | `heap-use-after-free` em `step()`, `loop_moved_from_destructor_is_safe`, `loop_parity_test.cpp:300` |
| renderer | a antepenúltima (16ª) não esvazia a origem | `rc=139`, sem linha de falha | `heap-use-after-free`, `cell_renderer_moved_from`, `draw2d_parity_test.cpp:1254` |
| renderer, segundo mutante | atribuir por movimento para uma casca não faz nada | `rc=139` | chamada de membro em ponteiro nulo em `begin_frame()`, `cell_renderer_moved_from`, `draw2d_parity_test.cpp:1246` |
| erro, mutante A | o construtor de movimento vira cópia | `rc=1`, `[FAIL] moved_from_error_gives_up_its_context_to_the_destination`, `err_context_test.cpp:470: failed: source.path().empty()`, 8 casos e 1 falha | não rodado com ASan |
| erro, mutante B | o ponteiro da origem não é anulado | `rc=1`, a mesma linha e o mesmo caso, 8 casos e 1 falha | não rodado com ASan |

O `err_context_test` voltou a `rc=0` depois de desfeita a sabotagem, com o mesmo binário (mesmo sha256) da execução verde anterior.

### O mutante ingênuo, nos binários completos

Todos vermelhos (`rc=134` ou `139`), todos dentro do `open()` e antes do caso: janela a partir de `window_parity_test.cpp:179`, display de `:158`, laço de `loop_parity_test.cpp:481`, renderer de `draw2d_parity_test.cpp:941`.

### O vermelho do laço, repetido

O autor relatou o vermelho por sonda isolada, com `other.m_impl` não anulado. A sonda foi refeita aqui: um `main` que inclui o próprio `loop_parity_test.cpp` e chama só `loop_moved_from_destructor_is_safe()`.

| Execução da sonda | Sem ASan | Com ASan |
|---|---|---|
| limpa | `rc=0`, 2 asserções, 0 falhas | `rc=0` |
| sabotada, sem a variável | `rc=0` | `rc=0` |
| o mutante do autor (toda construção) | `rc=139` | `heap-use-after-free` em `~gltfx_loop()`, dentro de `gltfx_loop::open()` (`loop_parity_test.cpp:284`), antes das duas asserções |
| só a última construção (a 5ª) | `rc=139`, depois de as duas asserções saírem OK | `heap-use-after-free` em `step()` (`loop_parity_test.cpp:300`), dentro do caso |

Fatos que saem daqui:

- O vermelho do laço se repete. Com o mutante do autor, ele acontece na montagem, não na morte da casca.
- Sem ASan, `MOVED-LOOP-IS-OPEN` e `MOVED-LOOP-STEP` continuam OK mesmo com o laço sabotado: quem reprova nesse modo é a queda do processo, depois. O CI roda os dois modos.

## 2. Varredura dos outros portões pelo caminho relativo

### Como foi medido

Todo teste registrado no `ctest` cujo comando executa um `.py`, um `.sh` ou `cmake -P` rodou duas vezes do mesmo diretório (a raiz do repositório): com os caminhos absolutos, como o `ctest` os registra, e com os mesmos caminhos, inclusive o do script, relativos. Comparados o código de saída e a saída.

- Registrados: 671. Binários sem script: 407. Desligados na varredura: 2 (`layers_oracle_test` e `layers_oracle_selftest`, GL-45). Com script, todos com pelo menos um caminho: 262.
- Iguais: 245. Só a saída difere: 12, todos por ruído (nome temporário sorteado, tempo, ordem das linhas de compilação, prefixo `./`, id de contêiner). O código de saída foi igual nos 12.
- O código de saída muda: 5.
- A configuração estática acrescenta um portão com caminhos, `check_display_passkey_static.sh`: `rc=0` absoluto, com cada um dos seis caminhos relativo sozinho e com todos.

### Cinco portões reprovam à toa com caminho relativo

Cada um foi repetido em série, com um argumento relativo por vez. Nos cinco, tudo absoluto dá `rc=0`. Nenhum passa sem olhar: todos saem `rc=1`. Nada foi consertado.

| Portão (teste) | Argumento que quebra | O que aparece |
|---|---|---|
| `tests/tools/check_draw2d_include_direction.py` (`draw2d_include_direction_test`) | `--source`, `--build` ou `--probe`, cada um sozinho | `fonte de draw2d sem objeto no compile_commands`; `objeto sem entrada no log de dependencias`; `sonda ausente do compile_commands` |
| `tests/tools/check_dep_zero_trace.py` (`dep_zero_trace`) | a raiz do fonte (`.`) | `[R6a]` e `[R9]`: fonte "fora da raiz" para arquivos de dentro dela |
| `tests/tools/check_embed.sh` (`embed_test`) | o diretório do fonte do GlintFx | `Maximum recursion depth of 1000 exceeded` na configuração do consumidor |
| `tests/tools/check_examples_pass.py` (`examples_pass_test`) | `--source` | 16 plantas falham, `modelo: executaveis=0` |
| `tests/tools/check_examples_consume.py` (`examples_consume_installed_test`) | `--work` | `find_package` não acha o `glintfx` instalado |

### Portões fora do `ctest`, conferidos à mão

Mesma resposta nas duas formas: `inventario_paridade.py` (674 linhas idênticas), `check_version_matches_tag.py`, `check_container_fixture_inventory.py`, `check_container_fixture_includes.py`, `check-sem-segredo.sh`, `check_wl_api_1_22.sh`, `collect_measured.py` (290 linhas idênticas), `check_test_parity.py --compare` (`rc=1` nas duas, mesma entrada de teste), `check_wave_manifest.py` (`rc=1` nas duas, mesma entrada de teste), `check_gl_codegen_host_cross.sh` (`rc=0` nas duas).

### Não medido

- Os `.ps1` de `tools/ci/` (precisam de Windows).
- `layers_oracle_test` e `layers_oracle_selftest` (GL-45: não se compilam nesta máquina).
- O modo real com artefato do CI de `ctest_aggregate.py`, `check_measured_parity.py`, `ci_systems.py`, `extract_oracle_report.py`, `check_configure_ack_trace.py`; e `tools/auditoria_manifesto.py`, `tools/auditoria_texto_congelado.py`.
- A varredura compara a árvore sã. Não mede se um portão, com caminho relativo, ainda reprova um defeito plantado.

## Limites desta medição

- As imagens não foram reconstruídas: compilador em `glintfx-wltest:builder-plain` (GCC 16.2.1) e compositor em `glintfx-wltest:ci-plain`, cujo carimbo é o sha256 do lock Fedora atual.
- O passo de ligação do `prepare_arch_ports_fixture.sh` rodou cerca de 6 minutos fora da fila `pesado` e foi interrompido; a cópia das fontes já estava completa e a conferência de includes já tinha passado. As fixtures foram compiladas e ligadas depois, todas com sucesso.
- Numa segunda subida dos contêineres (só para a sonda do laço), o `check_isolation.sh` reprovou antes de o relé subir (`wire_relay nao encontrado`), e a sonda rodou mesmo assim, num contêiner sem montagem e sem rede. A prova foi repetida logo depois, com o relé no ar, e passou.

## English summary

- All five moved-from cases were seen red. The naive mutant (never empty the source) crashes inside `open()` before any case runs, so each case was measured with a mutant that fails to empty the source only on the move the case performs; ASan places each failure inside its own case function. `err` fails by name under two header mutants.
- The loop red was repeated with an isolated probe. With the author's mutant it happens during setup, not at the husk's destruction. Without ASan the two loop assertions still print OK under the targeted mutant; the run is red only because the process crashes afterwards.
- Sweep: 262 script-based tests run with absolute and relative paths. Five gates fail falsely with a relative path (table above); none passes blindly. Nothing was fixed. PowerShell gates and the GL-45 pair were not measured.
