# Auditoria de API: RNG-DIST-COMPLETE (o sorteio completo nos dois geradores)

> Revisão dedicada (PMU, `docs/api-conventions.md`) do PR #397, commit `956e07ea90d167b7e8c713228d2f4fb7e8b11c32`, rodada 1 de no máximo 2 (GL-12).
> Critério escrito antes: o plano do CTO para `RNG-DIST-COMPLETE` (§2 a §6 e §8.1, com P5 "Fica vazia", P6 "Mover agora", P7 "Manter e avisar"), GL-17, GL-20, GL-21, GL-22 e a API de `docs/api-conventions.md`.
> Método: leitura do código e dos testes, mais o CI do PR. Nada foi compilado nem executado nesta máquina.

## Veredito: REPROVADO (um bloqueante)

## 1. Bloqueante

**B1. `<windows.h>` antes de `core/rng.hpp` quebra a compilação (R6, GL-04).**
`include/glintfx/core/rng/impl/weight_sum.hpp:35` escreve `std::numeric_limits<float>::max()`. O `<windows.h>` sem `NOMINMAX` define a macro `max(a, b)`, que captura esse `max(`. A R6 cita `min`/`max` pelo nome.

- **Quem quebra:** a forma só cabeçalho (`weighted_index.hpp` inclui o corpo, que inclui a soma), ou seja, `#include <windows.h>` seguido de `#include <glintfx/core/rng.hpp>`. O `tests/header_hygiene_test.cpp` inclui `windows.h` sem `NOMINMAX` antes do próprio `impl/weight_sum.hpp`.
- **Conserto sugerido:** `(std::numeric_limits<float>::max)()`, ou a constante `FLT_MAX` de `<cfloat>`.
- **Prova pedida (GL-20):** o vermelho da perna Windows e, depois, o verde. A forma só cabeçalho precisa de um caso com `windows.h` sem `NOMINMAX`, porque o `rng_standalone_test` não o inclui.

**O CI do commit revisado confirma** (execução 51987337662): as oito pernas Windows falham. Nos logs lidos (estático, Debug, Debug hostil 3-5 e ASan) o erro é `weight_sum.hpp(35)`, com C4003 (macro `max`), C2589 e C2059. A perna compartilhada foi cancelada no passo de compilação. Como a compilação para ali, **o portão de símbolos do Windows (`check-rng-exports-win.ps1`), os testes e os vetores ainda não rodaram no Windows**: as marcas de decoração do MSVC seguem como inferência. As pernas Linux, o lint e o sanitizador passaram.

## 2. Superfície pública conferida

| Item | Resultado |
|---|---|
| Unidades, limites e Bernoulli nos dois geradores, mesmo nome | conforme ao plano §4 |
| `gltfx_rng_bounds` (0 a 3), padrão `include_both` só na guarda | conforme |
| `gltfx_rng_i32_between` e `gltfx_rng_i64_between` | conforme |
| `gltfx_rng_shuffle` sobre intervalo de acesso aleatório | conforme |
| `gltfx_rng_weighted_index` (inteiro e decimal) e `gltfx_rng_empty_list_size` | conforme |
| Cinco internos movidos para `impl/` (P6) | conforme, declarado no `CHANGELOG.md` |

## 3. Regras de `docs/api-conventions.md`

| Regra | Resultado |
|---|---|
| R1 (um tipo de retorno) | `std::optional` sem motivo, a exceção que o líder aceitou para o sorteio utilizável só por cabeçalho |
| R2 (`[[nodiscard]]`) | presente nas funções que devolvem valor |
| R3 (`noexcept`) | presente; ver N1 |
| R4 (nunca comportamento indefinido) | conforme (seção 4) |
| R5 (alocação) | nenhuma função aloca |
| R6 (colisão com macro) | **reprovado**, B1 |
| R11 (memória emprestada) | o `std::span` e a lista só são usados durante a chamada |
| R7 a R10 e R12 | não se aplicam |

## 4. Comportamento indefinido: casos pedidos

- **`low > high`:** com `NDEBUG`, devolve `low` sem gastar saída e sem aplicar a guarda. Sem `NDEBUG`, `assert`.
- **Faixa inteira de `int32` e `int64`:** largura calculada sem sinal; largura zero devolve a palavra crua. `low + 1` e `high - 1` só depois de provado que o intervalo não é vazio.
- **`bounds` fora da tabela:** o enum tem tipo fixo, então qualquer valor é válido; conta como `include_both`.
- **Lista vazia de pesos:** `u32_below(gen, 100)`. **Todos zero:** sem valor, sem gastar saída.
- **Lista enorme:** pesos inteiros recusam mais de 2^32 itens, e a soma máxima cabe em 64 bits.
- **NaN, negativo e infinito:** sem valor. Zero negativo conta como zero. Se `u * total` arredondar para o total, sai o último índice de peso positivo.
- **xoshiro todo zero:** a guarda vem antes de todo laço de rejeição. O PCG zerado não trava, porque o incremento age ímpar.

## 5. Determinismo entre Linux e Windows

As contas inteiras usam largura fixa. Nas decimais, nenhum produto alimenta soma. A largura de cada sorteio sai do valor, nunca de `size_t`. Os testes comparam sequência e estado final com os vetores do oráculo. A prova no Windows é do CI e está pendente (B1).

## 6. Não bloqueantes

- **N1.** `gltfx_rng_shuffle` é `noexcept` e só exige troca que não lança. Um intervalo próprio cujo `begin()`, `size()` ou `+` lance encerra o processo. Nenhuma exceção cruza a API (GL-22), mas o cabeçalho não diz isso.
- **N2.** Pesos decimais: um peso minúsculo somado depois de um enorme some no arredondamento do `double` e nunca sai. A frase "chance w / total" de `weighted_index.hpp` é aproximada para `float`.
- **N3.** `include/glintfx/core/rng/impl/mode.hpp` ainda fala nas guardas de `distributions.hpp`, que agora é só uma lista de inclusões.

## Rodada 2 (última, GL-12): APROVADO. Commit `6592c5a2`.

B1 consertado em `aaccfc6f`: `(std::numeric_limits<float>::max)()` em `weight_sum.hpp`, provado por `rng_minmax_macro_test`; N1 a N3 acertados nos comentários. CI 51998616299: compilação e testes verdes em Linux e Windows, inclusive os vetores do oráculo e `rng_export_symbols_win_test`, o que encerra a pendência de prova no Windows das seções 1 e 5. No momento do veredito restava só o lint do Windows. A versão passa a 0.18.0.0; a etiqueta ainda não existia.
