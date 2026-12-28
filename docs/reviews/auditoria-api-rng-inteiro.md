# Auditoria de API: RNG-API-REVIEW (o `core/rng.hpp` inteiro)

> Revisão dedicada (PMU, `docs/api-conventions.md`) de `origin/main` `ebcc54d4`, rodada 1 de no máximo 2 (GL-12), por ordem do líder de 26/12/2026, verbatim "entao revise".
> Alcance: `include/glintfx/core/rng.hpp`, tudo em `include/glintfx/core/rng/`, `src/core/rng/`, os testes `rng_*`, a linha `RNG-API-REVIEW` do `TODO.md` e a parte do sorteio no `docs/manuals/ESCOPO.md`. A diferença do PR #397 foi revista em `auditoria-api-rng-completo.md` e não é repetida aqui.
> Método: leitura do código e dos testes, o log do CI do `main` (execução 52005738640, commit `0ba40e70`, sucesso) e as mensagens do bus. Nada foi compilado nem executado nesta máquina.

## Critério

Bloqueia: defeito de contrato ou de comportamento na superfície pública (compilação, comportamento indefinido, R2, R3, R4, R6, R8, compatibilidade dos dois modos) ou requisito escrito na linha `RNG-API-REVIEW` que não esteja cumprido. Não bloqueia: texto impreciso que não muda o que o consumidor pode fazer com segurança, e reforço de prova que já existe por outro caminho. Nomes e formato em bytes estão congelados pelo líder (25/12/2026) e não são reabertos.

## Veredito: REPROVADO (um bloqueante, sem mudança de código)

A API, o comportamento e o formato gravado passam. Falta uma entrega escrita na linha, que se resolve com uma mensagem.

## 1. Bloqueante

**B1. O aviso de congelamento ao GusWorld não leva a assinatura pública nem o layout do tipo de estado.**
A linha `RNG-API-REVIEW` do `TODO.md` (linha 1081) registra o pedido do consumidor de 11/10/2026: "o aviso de congelamento leva a assinatura pública E o layout binário do tipo de ESTADO do gerador".

- `inbox/gusworld/20261226-2120-glintfx-revisao-do-sorteio-fechada.md` diz que a revisão está fechada e remete à mensagem das 18:41.
- A das 18:41 traz o formato em bytes (tamanhos, ordem e byte menos significativo primeiro). Não traz assinatura nenhuma nem os campos, tipos, tamanho e alinhamento das structs.
- As das 17:41 e 10:20 trazem nomes de funções e formas de chamada, sem os tipos.

A mesma mensagem das 21:20 diz "fechada" antes desta revisão. A proposta #399 já registra a linha como "em andamento".

**Conserto:** uma mensagem pelo bus com o texto da seção 5. Nenhum nome e nenhum byte mudam.

## 2. O que a linha pede

| Requisito | Resultado |
|---|---|
| R2 (`[[nodiscard]]`) | cumprido em toda função que devolve valor |
| R3 (`noexcept`) | cumprido; o caso do embaralhar está dito em `rng/shuffle.hpp:17-18` |
| R4 (nunca comportamento indefinido) | cumprido: limite zero, intervalo vazio, `bounds` desconhecido, NaN e xoshiro todo zero têm resposta definida |
| R6 (colisão de nome) | cumprido; o bloqueante do PR #397 está consertado em `rng/impl/weight_sum.hpp:34-35`, com `rng_minmax_macro_test` |
| R8 (sem `std::function`) | cumprido |
| Prefixo `gltfx_` | cumprido; o resto está em `detail` ou `detail_shuffle` |
| Layout com `static_assert` | tamanho e alinhamento dos três; "trivially copyable" no cabeçalho só do PCG32 (N1) |
| Alegações com citação | `claim_citations_test` passou em 14 trabalhos; nenhuma exceção do sorteio em `tests/claim_exceptions.txt` |
| Valores de referência em todos os sistemas | os testes comparam valores literais e passaram em 16 trabalhos do mesmo run, Linux e Windows |
| Determinismo só nos alvos suportados (P3) | cumprido em `rng.hpp`, parágrafo "SUPPORTED TARGETS" |
| Linha no `CHANGELOG.md` | cumprida (0.15 a 0.18; já saiu de `[Unreleased]`) |
| Entrada no `ESCOPO.md` | cumprida (§2), com as imprecisões de N3 |
| Exceção à R1 em `api-conventions.md` | escrita (linha 42); ver N4 |
| Funções e formato dos três como contrato | `ESCOPO.md:360` e `:366`, e `rng.hpp` em "SAVED STATE" |

## 3. Formas compiladas, exportações e modos

As funções têm um corpo só. No modo sem ligar, ficam em `inline namespace rng_header_only` e não colidem com as compiladas. `rng_exports_test`, `rng_mode_mix_test`, `rng_standalone_test` e os portões de símbolos (Linux e os pares do Windows) passaram, sem nenhum teste do sorteio reprovado no log.

## 4. Não bloqueantes

- **N1.** `gltfx_splitmix64` e `gltfx_xoshiro256ss` não têm `static_assert` de "trivially copyable" no cabeçalho (`rng/splitmix64.hpp:25-28`, `rng/impl/xoshiro_state.hpp:24-27`). `tests/rng_test.cpp:250-258` já confere. A ordem dos campos do PCG32 não tem `offsetof`; o formato em bytes a prende pelos testes.
- **N2.** `rng.hpp`, "SUPPORTED TARGETS", diz que os sorteios inteiros usam só `std::uint32_t` e `std::uint64_t`. O "entre dois valores" usa `int32_t` e `int64_t`, e o por pesos devolve `size_t`. O determinismo não muda.
- **N3.** `ESCOPO.md:352` diz que quem inclui não liga o GlintFx, o que vale só para o modo sem ligar. `:356` cita como contrato só o PCG32. `:359` diz que o `double` usa uma saída, mas no PCG32 usa duas. `:364` repete N2.
- **N4.** `api-conventions.md:42` nomeia só `gltfx_xoshiro256ss_from_bytes`. `gltfx_rng_weighted_index` também devolve `std::optional` e fica coberto apenas pela frase geral.
- **N5.** O bloco "THE DECISION THIS HEADER FREEZES" de `rng.hpp` fala em layout e assinaturas só do PCG32.

Nenhum achado pede mudança de nome ou de formato.

## 5. Texto do aviso que falta (B1)

Assinaturas, em `namespace glintfx`, todas `noexcept`:

```cpp
struct gltfx_pcg32        { std::uint64_t state; std::uint64_t inc; };  // 16 bytes, alinhamento 8
struct gltfx_splitmix64   { std::uint64_t state; };                     //  8 bytes, alinhamento 8
struct gltfx_xoshiro256ss { std::array<std::uint64_t, 4> words; };      // 32 bytes, alinhamento 8

gltfx_pcg32   gltfx_pcg32_seeded(std::uint64_t seed, std::uint64_t stream);
std::uint32_t gltfx_pcg32_next(gltfx_pcg32 &);
std::uint64_t gltfx_splitmix64_next(gltfx_splitmix64 &);
std::uint64_t gltfx_seed_derive(std::uint64_t parent, std::uint64_t id);
gltfx_xoshiro256ss gltfx_xoshiro256ss_seeded(std::uint64_t seed);
std::uint64_t gltfx_xoshiro256ss_next(gltfx_xoshiro256ss &);
void          gltfx_xoshiro256ss_jump(gltfx_xoshiro256ss &);

std::array<std::uint8_t, 16> gltfx_pcg32_to_bytes(const gltfx_pcg32 &);
gltfx_pcg32      gltfx_pcg32_from_bytes(const std::array<std::uint8_t, 16> &);
std::array<std::uint8_t, 8>  gltfx_splitmix64_to_bytes(const gltfx_splitmix64 &);
gltfx_splitmix64 gltfx_splitmix64_from_bytes(const std::array<std::uint8_t, 8> &);
std::array<std::uint8_t, 32> gltfx_xoshiro256ss_to_bytes(const gltfx_xoshiro256ss &);
std::optional<gltfx_xoshiro256ss> gltfx_xoshiro256ss_from_bytes(const std::array<std::uint8_t, 32> &);
```

No save vão os bytes das funções `to_bytes`, nunca a cópia da memória da struct. O incremento do PCG32 é gravado ímpar.

## 6. O que não foi verificado

- Nada foi compilado nem executado aqui.
- O vermelho de estreia (alegação sem citação reprovando o `claim_citations_test`) não foi refeito para este módulo.
- O log não imprime os valores sorteados dos testes que passam; a igualdade entre sistemas vem das comparações com literais.
- O CI do `ebcc54d4` (só a imagem do Arch sobre o commit lido no log) ainda rodava.
- Qualidade estatística dos geradores, fora do alcance da especificação.

## 7. Rodada 2 (última, GL-12): só o B1

Critério desta rodada: somente a pergunta se o B1 está resolvido. Nada mais foi reaberto.

- **Veredito da rodada 2: B1 RESOLVIDO.** Sem novo bloqueante.
- **Evidência:** o aviso ao GusWorld `inbox/gusworld/20261226-2140-glintfx-correcao-revisao-do-sorteio.md` (commit `d13c9fd` no `main` do `gusworld_ia_autocomm`, empurrado) traz as assinaturas e os layouts da seção 5 deste relatório, mais a ressalva de que o formato em bytes vai pelas funções `to_bytes` e de que o incremento do PCG32 é gravado ímpar.
- **Conferido contra os cabeçalhos de `origin/main`:** `pcg32.hpp`, `splitmix64.hpp`, `impl/xoshiro_state.hpp`, `xoshiro256ss.hpp`, `state_bytes.hpp`, com os campos, os tipos, os argumentos e o `noexcept` batendo com o texto.
- **CI do commit `0ba40e70`:** execução `52005738640`, `success`, cujo `headSha` é o do commit.
- **Não decidido aqui:** o encerramento da linha `RNG-API-REVIEW` do `TODO.md` e o aviso de resultado ao GusWorld continuam com o dono da mensagem, não com esta revisão.

### 7 (English). Round 2 (last, GL-12): B1 only

Criterion for this round: only whether B1 is resolved. Nothing else was reopened.

- **Round 2 verdict: B1 RESOLVED.** No new blocker.
- **Evidence:** the notice to GusWorld `inbox/gusworld/20261226-2140-glintfx-correcao-revisao-do-sorteio.md` (commit `d13c9fd` on the `main` of `gusworld_ia_autocomm`, pushed) carries the signatures and layouts from section 5 of this report, plus the note that the byte format goes through the `to_bytes` functions and that the PCG32 increment is saved odd.
- **Checked against the `origin/main` headers:** `pcg32.hpp`, `splitmix64.hpp`, `impl/xoshiro_state.hpp`, `xoshiro256ss.hpp`, `state_bytes.hpp`, with fields, types, arguments and `noexcept` matching the text.
- **CI of commit `0ba40e70`:** run `52005738640`, `success`, whose `headSha` is that commit.
- **Not decided here:** closing the `RNG-API-REVIEW` line in `TODO.md` and the result notice to GusWorld stay with the owner of that message, not with this review.
