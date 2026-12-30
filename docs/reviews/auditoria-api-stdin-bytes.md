# Auditoria de API: `gltfx_read_stdin_bytes` (STDIN-BYTES)

- **Superfície:** `include/glintfx/platform/io/stdin_bytes.hpp`, experimental, no commit `eefedddb950caf319232bfea9ed7ffcca5116c4b`.
- **Régua:** `docs/api-conventions.md`. **Data:** 28/12/2026. Leitura do código, sem execução.
- **Resultado:** a forma da API atende às regras. A diferença entre sistemas na entrada em modo sem espera, apontada na rodada 1 sobre `dd5f6aa5`, foi fechada: os dois aguardam (D-WP1-0641). A prova no Windows é do CI, ainda não vista.

## O que entra na superfície

| Nome | Papel |
|---|---|
| `glintfx::io::gltfx_read_stdin_bytes(max_bytes = 0)` | função pública, `inline`, `noexcept`, `[[nodiscard]]` |
| `glintfx::io::k_default_max_stdin_bytes` | teto padrão, 512 MiB |
| `glintfx::io::detail::read_stdin_pieces` | único símbolo exportado |
| `glintfx::io::detail::{stdin_append_fn, append_to_bytes, collect_stdin_bytes}` | apoio no cabeçalho |

## Regra por regra

| Regra | Situação |
|---|---|
| R1, retorno único | atende: `gltfx_rslt<std::vector<std::byte>>` |
| R2, `[[nodiscard]]` | atende, no tipo e na função |
| R3, `noexcept` honesto | atende: a alocação fica em `try`; as duas linhas da família A (só Debug da Microsoft) foram autorizadas pelo líder em 28/12/2026, D-WP1-0638 |
| R4, campo ausente | atende: sem campo novo |
| R5, mesma ponta aloca e libera | atende pela forma (b): o vetor é montado no cabeçalho; nenhuma função exportada devolve contentor. Teste de alocador: `case_vector_is_allocated_on_the_consumer_side`, em `stdin_bytes_child_test` (acrescentado depois do commit auditado; a prova do lado é o Windows shared, no CI) |
| R6, colisão de nomes | nenhum nome novo é `stdin`; o cabeçalho entrou no `header_hygiene_test`, com expressão de uso (`stdin_bytes_header_survives_hostile_system_headers`). O portão mecânico roda no CI |
| R7, identificadores | atende: `stdin_size`, `stdin_terminal` |
| R8, retorno de chamada | atende: ponteiro `noexcept` mais contexto |
| R9, R10, R11, R12 | não se aplicam |
| GL-19, fronteira | atende: nenhum cabeçalho do sistema chega ao consumidor |

## Pontos de atenção para quando sair de experimental

- `read_stdin_pieces` está em `detail`, mas é exportado e chamado por código compilado no lado do consumidor: a assinatura dele é contrato binário de fato.
- `max_bytes == 0` significa "o padrão"; não há como pedir teto zero.
- A leitura ignora o que `std::cin` ou `stdio` já guardaram; o cabeçalho diz.
- O cabeçalho promete a espera em modo sem espera no Linux e, no Windows, só para cano sem espera, não para outros tipos de alça. A promessa é provada por `nonblocking_pipe_with_a_slow_writer_is_read_to_the_end`, nas duas versões de `stdin_read_to_end_test`; o cabeçalho não cita o teste.
