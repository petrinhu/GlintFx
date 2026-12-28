# Auditoria de API: ANIM-EASING (curvas de aceleração, núcleo puro)

> Fase A da ordem `.trabalho/w9b/ordem-anim-easing.md` (decisões do líder de 05/12/2026, ~14:20, por AskUserQuestion: P-EASE-1 = "1+2", P-EASE-2 = valor guardável com construtoras nomeadas e `gltfx_easing_progress`, P-EASE-3 = seguir o CSS fora de [0, 1] com entrada não finita dando NaN, P-EASE-4 = bandeira de "before" fora da v1, P-EASE-5 = bloco único em `tests/CMakeLists.txt`).
> Autor: implementação (`backend-engineer`), por falta de agente `software-architect` despachável nesta sessão. Revisão de API pendente do líder (A2 da ordem).

## 0. Proveniência (GL-27)

- **FATO (verbatim do líder, 05/12/2026):** P-EASE-1 "1+2": entram as duas opções, o conjunto CSS nível 1 mais o quique de chegada, e a família completa no estilo Penner (seno, quadrática, cúbica, quártica, quíntica, exponencial, circular, volta, elástica e quique, cada uma com entrada, saída e as duas).
- **FATO (ordem, GL-04):** o comportamento tem de ser igual em todo sistema. Curvas Penner usam `sin`, `pow` e `exp`; o último bit varia entre bibliotecas matemáticas. O texto público não promete igualdade de bits para essas curvas.
- **FATO, lido na fonte normativa em 05/12/2026:** https://raw.githubusercontent.com/w3c/csswg-drafts/main/css-easing-1/Overview.bs (algoritmo do `steps`, §2.3.1) e https://www.w3.org/TR/css-easing-1/#step-timing-function-algo (mesmo texto, lido por outra via). Os três resumos concordam.
- **FATO, medido em casa (aritmética de `double`, Python 3 `-I`):** `sine_in(1) = 0.9999999999999999`, `expo_out(1) = 0.9990234375`, `expo_in(0) = 0.0009765625`, `elastic_in(0) = -0.00048828125`, `elastic_out(1) = 1.00048828125`. As fórmulas de Penner, sem guarda, **não** dão 0 e 1 nas pontas.
- **FATO, medido em casa:** `cmake/GlintfxCompileOptions.cmake` aplica `-ffp-contract=off` a todo alvo da biblioteca (GCC e Clang). A contração FMA não é a fonte da variação; a fonte é a biblioteca matemática (`sin`, `pow`, `exp`).
- **FATO, referência independente:** os valores da seção 6 saem de `.trabalho/w9b/easing/scratch/ref_easing.py` (mpmath, 50 dígitos, sem código da biblioteca). Não são copiados de saída do programa.
- **INFERÊNCIA do autor, a conferir:** o resolvedor de Bézier por bissecção usa só `+ - * /`, que o IEEE arredonda corretamente. Com contração desligada, o resultado tende a ser igual bit a bit entre sistemas. Não foi medido em MSVC. Por isso o texto público não promete isso, e os testes comparam com tolerância contra a referência de 50 dígitos.

## 1. Pontos em aberto para o líder (não bloqueiam a fase B)

1. **Degrau fora de [0, 1] (`steps`, regra 6 do algoritmo).** O texto normativo diz `If input progress value ≤ 1 and current step > |jumps|, let current step be |jumps|`. Consequência literal: para entrada > 1 o degrau **não** é limitado, e `steps(4, jump_end)` dá `1.5` em `t = 1.5`. Implemento o texto literal (P-EASE-3 manda seguir o CSS). Se o líder preferir que a saída fique em [0, 1] além do fim, é uma mudança de uma condição, com teste próprio.
2. **Penner fora de [0, 1] (ver seção 3.4, D-WP1-0271).** As curvas Penner ficam presas na ponta: entrada finita abaixo de 0 dá `0`, acima de 1 dá `1`. A decisão é do CTO no lugar do líder ("Dúvidas com clevel"), em ratificação. Antes, a fórmula era prolongada, e isso quebrava a totalidade (NaN e estouro).

## 2. Superfície pública final (`include/glintfx/core/easing.hpp`)

```cpp
namespace glintfx {

enum class gltfx_easing_kind : std::uint8_t {
    linear,                                    // CSS nível 1: y = x
    css_ease, css_ease_in, css_ease_out, css_ease_in_out,      // CSS nível 1: cubic-bezier pré-definidos
    cubic_bezier,                              // CSS nível 1: cubic-bezier(x1, y1, x2, y2)
    steps,                                     // CSS nível 1: steps(n, posição)
    sine_in, sine_out, sine_in_out,            // Penner
    quad_in, quad_out, quad_in_out,
    cubic_in, cubic_out, cubic_in_out,
    quart_in, quart_out, quart_in_out,
    quint_in, quint_out, quint_in_out,
    expo_in, expo_out, expo_in_out,
    circ_in, circ_out, circ_in_out,
    back_in, back_out, back_in_out,            // "volta"
    elastic_in, elastic_out, elastic_in_out,
    bounce_in, bounce_out, bounce_in_out,      // "quique"; bounce_out é o "chega batendo"
    // Sem sentinela `count`: cada curva tem número explícito e fixo. O número de curvas é
    // gltfx_easing_kind_count(), função exportada que vem do binário em uso.
};

enum class gltfx_easing_jump : std::uint8_t { jump_start, jump_end, jump_none, jump_both };

class gltfx_easing {
public:
    gltfx_easing() noexcept = default;         // linear
    [[nodiscard]] gltfx_easing_kind kind() const noexcept;
    [[nodiscard]] gltfx_easing_jump jump() const noexcept;   // só para steps; jump_end nos demais
    [[nodiscard]] std::uint32_t steps() const noexcept;      // só para steps; 0 nos demais
    friend bool operator==(const gltfx_easing &, const gltfx_easing &) noexcept = default;
private:
    friend struct easing_access;               // interno (src/core/easing_access.hpp)
    gltfx_easing_kind kind_ = gltfx_easing_kind::linear;
    gltfx_easing_jump jump_ = gltfx_easing_jump::jump_end;
    std::uint32_t steps_ = 0;
    std::array<double, 4> points_{};           // x1, y1, x2, y2 (só cubic_bezier e os quatro CSS)
};
static_assert(sizeof(gltfx_easing) == 40 && alignof(gltfx_easing) == 8);

// Construtoras nomeadas, sem falha: 35 funções (linear, css_ease, css_ease_in, css_ease_out, css_ease_in_out e as 30 de Penner),
// cada uma no padrão gltfx_easing_<nome>(), por exemplo gltfx_easing_quad_in(), gltfx_easing_bounce_out().
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_linear() noexcept;
// ... (uma por kind fixo, mesmo padrão)

// Com validação: devolvem gltfx_rslt<gltfx_easing> (R1), recusam por nome (invalid_argument, rejected_value()).
[[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_easing>
gltfx_easing_cubic_bezier(double x1, double y1, double x2, double y2) noexcept;
[[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_easing>
gltfx_easing_steps(std::uint32_t steps, gltfx_easing_jump jump) noexcept;

// Total: nunca falha, nunca lança. Entrada não finita dá NaN.
[[nodiscard]] GLINTFX_API double gltfx_easing_progress(const gltfx_easing &easing, double input) noexcept;

} // namespace glintfx
```

**Notas de decisão:**
- **Campos privados e acesso por `friend`:** GL-19 permite layout visível em tipo de valor, mas o invariante vive no construtor (CONTRACT §4 e §12.8). Campos públicos deixariam um consumidor montar `cubic_bezier` com `x1 = 3`. O `friend` é a única porta de escrita, e fica em `src/core/easing_access.hpp`, interno.
- **`operator==` padrão:** um valor guardável (P-EASE-2) precisa de igualdade. Não há ponto de ponteiro nem alocação.
- **`static_assert` de layout:** 40 bytes, alinhamento 8 (`kind_` 1, `jump_` 1, folga 2, `steps_` 4, `points_` 32). Mudar isso é mudança de ABI, sinalizada pela versão (GL-19). **Layout CONGELADO na distribuição** (tamanho e alinhamento): o cabeçalho público o declara, e os dois `static_assert` do cabeçalho o provam em compilação. A contagem pública `gltfx_easing_kind_count()` é função exportada, não constante: o valor vem do binário em uso, e a biblioteca acrescenta uma curva ao fim. Uma curva desconhecida (número que não está abaixo da contagem, vinda de versão mais nova) dá NaN em todo build e nunca aborta o processo do consumidor (R4 de `docs/api-conventions.md`), provado por `easing_test.cpp::unknown_kind_gives_nan_at_every_input_in_every_build`. `easing_test.cpp` confere a contagem contra a lista de todas as curvas e contra todo valor do tipo.
- **Sem `GLINTFX_API` nos métodos inline** do tipo de valor (como `gltfx_vec2_world`). As funções que têm `.cpp` levam `GLINTFX_API`.
- **Aliases CSS `start` e `end`:** não entram na v1. São `jump_start` e `jump_end` no CSS; o mapeamento de palavra fica para a folha `gfss` (outra fatia, fora desta).
- **Sem posição padrão de `steps`:** a construtora exige a posição (`jump`). No CSS, `jump-end` é o padrão quando nada é dito; a folha `gfss` cuidará desse padrão na fatia dela, não esta API. Por isso a sabotagem 9 da ordem não se aplica.

## 3. Comportamento

### 3.1 Ponte de entrada
- `input` não finita (NaN, ±inf) dá NaN, para todas as curvas. Mesma regra de `gltfx_lerp` (`include/glintfx/core/interpolate.hpp`).
- `input` fora de [0, 1] segue o CSS nível 1 (P-EASE-3) para Bézier e degrau: a Bézier extrapola pela tangente da ponta; o degrau segue a regra 6 literal (ponto 1 da seção 1). As curvas Penner ficam presas nas pontas: entrada finita abaixo de 0 dá `0` e acima de 1 dá `1` (ver 3.4). Decisão D-WP1-0271, ratificada pelo líder em 05/12/2026.

### 3.2 Bézier (`cubic_bezier` e os quatro pré-definidos)
- Resolve `x(s) = input` por **bissecção de 60 iterações** (sem derivada: a inclinação de `x(s)` pode ser quase zero nas pontas, e Newton divide por ela). Justificativa e alternativa de Newton com recuo ficam na seção 7.
- `y(s)` é o valor da curva. Pontas: `gltfx_easing_progress(e, 0) == 0` e `(e, 1) == 1` por `==`.
- Fora de [0, 1] (CSS nível 1, §2.2.1, lido na fonte): para `x < 0`, tangente por P1 e P0 se `x1 > 0`; senão por P2 e P0 se `x2 > 0`; senão 0. Para `x > 1`, tangente por P2 e P3 se `x2 < 1`; senão por P1 e P3 se `x1 < 1`; senão 1.

### 3.3 Degrau (`steps`)
Algoritmo do CSS, §2.3.1, **sem o *before flag***. A omissão é decisão do líder (P-EASE-4, "bandeira de antes fica fora da v1", 05/12/2026) e está declarada no cabeçalho de `gltfx_easing_steps` (`include/glintfx/core/easing.hpp`), com a prova `easing_test.cpp::steps_jump_at_its_positions_and_holds_between_them`. A função de progresso não recebe o relógio, por isso não há bandeira para ler.
1. `s = floor(input * n)`.
2. `jump_start` e `jump_both`: `s += 1`.
3. `input >= 0 and s < 0`: `s = 0`.
4. `J` = `n` (jump_start, jump_end), `n - 1` (jump_none), `n + 1` (jump_both).
5. `input <= 1 and s > J`: `s = J` (texto literal; ponto 1 da seção 1).
6. Saída `s / J`.

Recusas: `n == 0` (campo `steps`); `jump_none` com `n < 2` (campo `steps`); `jump` fora do enumerado (campo `jump`).

### 3.4 Penner: pontas e fora de [0, 1]
- Fórmulas (seção 6) com constantes de Penner: `s = 1.70158` (volta), `p = 0.3`, `a = 1` e `s_e = p/4` (elástica).
- **Fora de [0, 1] (D-WP1-0271): as curvas Penner ficam presas na ponta.** Entrada finita abaixo de 0 dá exatamente `0`, e acima de 1 dá exatamente `1`. Prova: `easing_test.cpp::penner_curves_hold_their_ends_outside_the_unit_interval` (as trinta curvas, comparação com `==`). Motivo: as fórmulas Penner não são definidas fora de [0, 1]. Sem a guarda, `circ_in(1,5)` dá NaN, `expo_in(1e6)` estoura e `quad_in(-0,5)` dá `0,25`. O CSS não define essas curvas, por isso a regra "Seguir o CSS" da P-EASE-3 não as cobre (D-WP1-0271, em ratificação pelo líder). A guarda fica em `penner_progress` (`src/core/easing_penner_dispatch.cpp`), e não em `easing.cpp` nem na Bézier.
- `out` e `in` são pares de fórmulas. `in_out(t) = in(2t)/2` para `t < 0,5`, e `out(2t - 1)/2 + 1/2` para o restante. A composição vale para as dez famílias (conferido à mão para quadrática e elástica).
- **Pontas (para toda curva que não é degrau):** `input == 0` dá `0` e `input == 1` dá `1` em `easing.cpp`, com `==`, antes da curva (`easing_test.cpp::every_curve_is_exact_at_both_ends_except_steps`). Sem esse atalho, `expo_out(1)` dá `0,999` e `sine_in(1)` dá `0,9999999999999999` (seção 0).
- **Vizinhos das pontas (I-6):** a prova de que a curva chega à ponta não passa pelo atalho. Nos dois vizinhos mais próximos, `nextafter(0, 1)` e `nextafter(1, 0)`, toda curva que não é degrau está a menos de `1e-7` da ponta, exceto oito pontas de seis curvas (`expo` e `elastic`, nas três variantes), cujo valor é um **salto declarado** a uma potência de dois: `expo_in` em 0 dá `2^-10`; `expo_out` em 1 dá `1 - 2^-10`; `expo_in_out` em 0 e 1 dá `2^-11` e `1 - 2^-11`; `elastic_in` em 0 dá `-2^-11`; `elastic_out` em 1 dá `1 + 2^-11`; `elastic_in_out` em 0 e 1 dá `-2^-12` e `1 + 2^-12`. Esses valores batem com a referência escrita à mão, a `1e-9`. Prova: `easing_test.cpp::every_curve_meets_its_ends_continuously_or_by_a_declared_jump`. A tolerância de `1e-7` existe porque `circ_in` tem tangente vertical em 1 e fica `1 - 2^-26` (cerca de `1,5e-8`) longe da ponta ali.
- `linear` devolve `input`, identidade exata.

### 3.5 Recusas por nome (`gltfx_rslt`)
- `cubic_bezier`: `x1` ou `x2` fora de [0, 1] ou não finito (campo `x1`/`x2`). `y1` ou `y2` não finito (campo `y1`/`y2`). `y` fora de [0, 1] **não** é recusado (CSS: y livre).
- `steps`: ver 3.3.
- Nenhuma exceção cruza a fronteira (GL-22). `gltfx_easing_progress` é `noexcept` e total.

## 4. Critério de R1 a R6 (`docs/api-conventions.md`)

- **R1:** as duas construtoras com validação devolvem `gltfx_rslt<gltfx_easing>`. Ver `tests/rslt_test.cpp`.
- **R2:** `[[nodiscard]]` na função, e na classe `gltfx_rslt` já existente. O texto desta fatia não muda a R2 em vigor no `main`.
- **R3:** todas as funções públicas são `noexcept`. Não há alocação em nenhuma delas (valor de tamanho fixo; `std::array`).
- **R5:** `gltfx_easing` é tipo de valor sem ciclo de vida: nada a alocar ou liberar do outro lado da fronteira.
- **R6:** nomes com prefixo `gltfx_`. Enumeradores sem colisão com macros conhecidas de Windows e glibc (`min`, `max`, `interface`, `small`, `near`, `far`, `IN`, `OUT`, `ERROR`, `major`, `minor`, `errno` etc.). `linear`, `ease`, `steps`, `back`, `elastic`, `bounce`, `expo`, `circ`, `sine`, `quad`, `cubic`, `quart`, `quint` estão fora dessa lista. O gate `check_public_name_collision.py` confirma na fase B.

## 5. Arquivos (lista da ordem, com a divisão declarada, GL-17)

| Arquivo | Assunto |
|---|---|
| `include/glintfx/core/easing.hpp` | superfície pública (tipos, construtoras, progresso) |
| `src/core/easing.cpp` | entrada de `gltfx_easing_progress`: NaN, guarda de ponta, despacho |
| `src/core/easing_named.cpp` | as 35 construtoras nomeadas sem validação |
| `src/core/easing_construct.cpp` | `gltfx_easing_cubic_bezier` e `gltfx_easing_steps`: valida, depois monta |
| `src/core/easing_access.hpp` | `friend` interno que monta e lê o valor (só cabeçalho) |
| `src/core/easing_validation.{hpp,cpp}` | recusas por nome, uma por campo |
| `src/core/easing_dispatch.cpp` | escolha da curva por grupo: linear, CSS, degrau, e o resto para Penner |
| `src/core/easing_bezier.{hpp,cpp}` | resolvedor x→s por bissecção e valor de y em [0, 1] |
| `src/core/easing_bezier_extension.cpp` | extensão por tangente fora de [0, 1] |
| `src/core/easing_steps.{hpp,cpp}` | degrau do CSS |
| `src/core/easing_penner.hpp` | atomos internos das famílias Penner e `combine_in_out` (cabeçalho só) |
| `src/core/easing_penner_poly.cpp` | quadrática, cúbica, quártica, quíntica e volta |
| `src/core/easing_penner_trig.cpp` | seno, exponencial, circular e elástica |
| `src/core/easing_penner_bounce.cpp` | quique |
| `src/core/easing_penner_dispatch.cpp` | tabela das dez famílias `{entrada, saída}` e a guarda de Penner fora de [0, 1] |
| `tests/easing_test.cpp` | testes (TDD, fase B) |
| `src/core/CMakeLists.txt` | um bloco `target_sources` novo |
| `tests/header_hygiene_test.cpp` | uma linha de include |
| `tests/CMakeLists.txt` | um bloco logo depois de `glintfx_add_test(math2d_test)` (P-EASE-5) |

A divisão é de um assunto por arquivo. Nenhum arquivo mistura Bézier com Penner, nem validação com cálculo. A escolha das famílias Penner é uma tabela de dez linhas (`easing_penner_dispatch.cpp`), e não um `switch` de trinta casos: uma família nova custa uma linha, e um `static_assert` recusa a compilação se a tabela não cobrir o enum. Nenhuma função de `src/core/easing*` passa de 40 linhas (medição no fim da r2, `logs-r2/i1-lines.txt`).

## 6. Valores de referência (independentes; mpmath 50 dígitos; t = 0,25 / 0,5 / 0,75)

Fórmulas (Penner), usadas só pela referência: sine_in `1 - cos(t·π/2)`; sine_out `sin(t·π/2)`; quad_in `t²`; quad_out `t(2 - t)`; cubic_in `t³`; cubic_out `(t-1)³ + 1`; quart_in `t⁴`; quart_out `1 - (t-1)⁴`; quint_in `t⁵`; quint_out `(t-1)⁵ + 1`; expo_in `2^(10(t-1))`; expo_out `1 - 2^(-10t)`; circ_in `1 - √(1 - t²)`; circ_out `√(1 - (t-1)²)`; back_in `(s+1)t³ - s t²`; back_out `(t-1)²((s+1)(t-1) + s) + 1`, com s = 1,70158; back_in_out, com s = 1,70158 · 1,525 e a metade `t<1/2` `½·back_in(2t)`, a outra `½·back_out(2t-1) + ½`; elastic_in_out, com p = 0,3 · 1,5 = 0,45 e as mesmas metades com `½` (não é `combine_in_out` de in e out de p = 0,3); elastic_in `-2^(10(t-1)) sin((t-1-s_e)·2π/p)`; elastic_out `2^(-10t) sin((t - s_e)·2π/p) + 1`, com p = 0,3 e s_e = p/4; as fórmulas publicadas (back e elastic, in-out incluído) vêm de easings.net, `src/easings/easingsFunctions.ts`, lido pela web em 19/12/2026 (MIT; só leitura, nenhum trecho copiado). Os valores da tabela abaixo são recalculados por script Python independente, em precisão de `double`, a partir dessas fórmulas; bounce_out (piecewise, 7,5625 e 2,75), bounce_in `1 - bounce_out(1 - t)`.

| curva | 0,25 | 0,5 | 0,75 |
|---|---|---|---|
| sine_in | 0.076120467488713244 | 0.29289321881345248 | 0.61731656763491023 |
| sine_out | 0.38268343236508977 | 0.70710678118654752 | 0.92387953251128676 |
| sine_in_out | 0.14644660940672624 | 0.5 | 0.85355339059327376 |
| quad_in | 0.0625 | 0.25 | 0.5625 |
| quad_out | 0.4375 | 0.75 | 0.9375 |
| quad_in_out | 0.125 | 0.5 | 0.875 |
| cubic_in | 0.015625 | 0.125 | 0.421875 |
| cubic_out | 0.578125 | 0.875 | 0.984375 |
| cubic_in_out | 0.0625 | 0.5 | 0.9375 |
| quart_in | 0.00390625 | 0.0625 | 0.31640625 |
| quart_out | 0.68359375 | 0.9375 | 0.99609375 |
| quart_in_out | 0.03125 | 0.5 | 0.96875 |
| quint_in | 0.0009765625 | 0.03125 | 0.2373046875 |
| quint_out | 0.7626953125 | 0.96875 | 0.9990234375 |
| quint_in_out | 0.015625 | 0.5 | 0.984375 |
| expo_in | 0.0055242717280199025 | 0.03125 | 0.17677669529663688 |
| expo_out | 0.82322330470336312 | 0.96875 | 0.9944757282719801 |
| expo_in_out | 0.015625 | 0.5 | 0.984375 |
| circ_in | 0.031754163448145779 | 0.13397459621556135 | 0.33856217223385235 |
| circ_out | 0.66143782776614765 | 0.86602540378443865 | 0.96824583655185422 |
| circ_in_out | 0.066987298107780677 | 0.5 | 0.93301270189221932 |
| back_in | -0.06413656250000001 | -0.08769750000000004 | 0.18259031249999969 |
| back_out | 0.8174096875000002 | 1.0876975 | 1.0641365625 |
| back_in_out | -0.09968184375 | 0.5 | 1.09968184375 |
| elastic_in | -0.005524271728019903 | -0.015625000000000045 | 0.08838834764831832 |
| elastic_out | 0.9116116523516816 | 1.015625 | 1.00552427172802 |
| elastic_in_out | 0.011969444423734044 | 0.5 | 0.988030555576266 |
| bounce_in | 0.02734375 | 0.234375 | 0.52734375 |
| bounce_out | 0.47265625 | 0.765625 | 0.97265625 |
| bounce_in_out | 0.1171875 | 0.5 | 0.8828125 |
| css_ease | 0.40851059135539587 | 0.80240338758485699 | 0.96045897834897408 |
| css_ease_in | 0.093464650718824863 | 0.31535681257253931 | 0.62186186917489021 |
| css_ease_out | 0.37813813082510981 | 0.68464318742746071 | 0.90653534928117515 |
| css_ease_in_out | 0.12916193104731982 | 0.50000000000000004 | 0.87083806895268021 |

`steps` (n = 4) e `linear` têm referência fechada à parte: `linear(t) = t`; `steps(4, jump_start)` em 0 é 1/4, e em 0,25 é 1/2.

## 7. Tolerância e justificativa

- **Polinomiais e Penner trigonométrica/exponencial/elástica/quique:** tolerância absoluta **1e-12**. Razão: são compostas de `+ - * /`, `sqrt`, `sin`, `cos`, `pow`. As duas últimas variam no último bit entre bibliotecas (glibc, MSVC); 1e-12 é cerca de 10⁴ vezes o erro de último bit de valores de magnitude até 2. A referência tem 50 dígitos, então o erro é do programa, não da referência.
- **Bézier:** tolerância absoluta **1e-9**. Razão: a bissecção tem erro em `s` de cerca de 2⁻⁶⁰, mas `x(s)` é arredondado; perto de inclinação quase nula de `x(s)`, o erro em `s` ganha um fator `1 / x'(s)`. Medido na fase B; a tolerância tem margem de cerca de 10³ sobre o pior caso de `cubic-bezier(0, 0, 0, 1)` e `(1, 0, 1, 1)`.
- **Pontas (0 e 1):** comparação com `==`, sem tolerância (guarda de ponta, seção 3.4).
- **Texto público:** nenhuma frase promete igualdade de bits entre sistemas para Penner. Para Bézier, a frase diz a tolerância provada contra a referência, e cita o teste.

## 8. Sabotagens previstas (ordem, seção 7; cada uma tem de deixar a suíte vermelha)

1. `css_ease` com ponto de controle 0,25 trocado por 0,26: B3.
2. Resolvedor com uma iteração de bissecção: B3, em especial inclinação quase nula.
3. Prender a saída de Bézier em [0, 1]: B4.
4. Prender a entrada em [0, 1]: B5 (escolha 1 da pergunta 3 foi "seguir o CSS", então esta sabotagem não se aplica; registrada como não aplicável).
5. `floor` trocado por `round` no degrau, ou `n - 1` trocado por `n` em `jump_none`: B6.
6. Retirar a recusa de `x1 = 1,5`: B8.
7. Retirar a guarda de não finito: B9.
8. Enumerador a mais no enum sem estar no array: B1.
9. Posição padrão de `steps`: não se aplica (a API não tem padrão; ver seção 2).
10. Coeficiente de um trecho do quique trocado: B7.

## 9. Pergunta de API ao líder (A2)

Esta superfície está pronta para o líder revisar. Pontos que dependem dele: o item 1 da seção 1 (degrau além do fim) e a aceitação da guarda de ponta (3.4). A fase B já começa com o texto acima, e muda só se o líder pedir.
