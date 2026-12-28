# Auditoria de API: `gltfx_read_stdin_bytes` (STDIN-BYTES)

- **Superfície:** `include/glintfx/platform/io/stdin_bytes.hpp`, experimental, no commit `dd5f6aa53462ff3c4f36cfd5c296296eae73a473`.
- **Régua:** `docs/api-conventions.md`. **Data:** 28/12/2026. Leitura do código, sem execução.
- **Resultado:** a forma da API atende às regras. Fica aberta a diferença de comportamento entre sistemas na entrada em modo sem espera (B2 de `veredito-stdin.md`).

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
| R5, mesma ponta aloca e libera | atende pela forma (b): o vetor é montado no cabeçalho; nenhuma função exportada devolve contentor. Sem teste de alocador dedicado |
| R6, colisão de nomes | nenhum nome novo é `stdin`; o cabeçalho entrou no `header_hygiene_test`. O portão mecânico roda no CI |
| R7, identificadores | atende: `stdin_size`, `stdin_terminal` |
| R8, retorno de chamada | atende: ponteiro `noexcept` mais contexto |
| R9, R10, R11, R12 | não se aplicam |
| GL-19, fronteira | atende: nenhum cabeçalho do sistema chega ao consumidor |

## Pontos de atenção para quando sair de experimental

- `read_stdin_pieces` está em `detail`, mas é exportado e chamado por código compilado no lado do consumidor: a assinatura dele é contrato binário de fato.
- `max_bytes == 0` significa "o padrão"; não há como pedir teto zero.
- A leitura ignora o que `std::cin` ou `stdio` já guardaram; o cabeçalho diz.
- A contrapartida no Windows da frase "A non-blocking standard input is waited on for on Linux" tem de ficar escrita no cabeçalho, seja o conserto, seja a aceitação do líder (B2).
