# Auditoria de API: GFX-POWER-SAVER (linha `power_saver`, id 9)

**Status:** texto aprovado na revisão de API do P0, feita pelo CTO em 05/12/2026 (D-WP1-0289), no lugar do `software-architect` que a ordem original nomeava. A aprovação vale para o texto da §2; a ratificação do líder sobre a forma pública (D-WP1-0256, D-WP1-0257, D-WP1-0286, D-WP1-0287) continua pendente.

**Autor:** implementador da fatia, sob a ordem do CTO (modo autônomo, 05/12/2026). **Revisão externa:** CTO, 05/12/2026, rodada 2 da fatia (ordem `.trabalho/w9b/power/ordem-r2.md` §1.1).

## 1. Decisões (número como na ordem `.trabalho/w9b/ordem-gfx-power-saver.md`)

| Decisão | Conteúdo | Situação |
|---|---|---|
| D-WP1-0255 | Executar a linha agora, sobre a D-W7D-06 ainda não ratificada | aguarda ratificação do líder |
| D-WP1-0256 | Forma pública: `power_saver` = 9, `choice`, `read_only`, valores `unknown=0`, `off=1`, `on=2` | aguarda ratificação do líder (PMU) |
| D-WP1-0257 | Regra do preset: bateria primeiro, economia pedida depois, GPU por último; motivo novo 6 | aguarda ratificação do líder (PMU) |
| D-WP1-0258 | Que texto do kernel conta como pedido (Linux) e que valor do Windows conta (Windows) | rotina |
| D-WP1-0259 | Átomos novos só de cabeçalho; uma linha em `measured_exceptions.txt`, só se o CI mostrar a diferença | rotina |
| D-WP1-0286 | Economia pedida com fonte desconhecida também sugere economia: a regra vale fora da bateria (fonte `mains` ou `unknown`); corrige a frase da D-WP1-0257 | aguarda ratificação do líder (PMU), junto com a D-WP1-0257 |
| D-WP1-0287 | `quiet` lê `on`: executa a condição já escrita na D-WP1-0258, disparada pela fonte do driver (§4) | aguarda ratificação do líder (PMU) |
| D-WP1-0288 | Texto público do motivo 6: vale o bloco B da §2, igual no cabeçalho e nesta auditoria | rotina |
| D-WP1-0289 | O CTO faz a revisão de API do P0; a conferência independente do texto é a revisão N1 do ramo | rotina, nomeada ao líder (desvio da ordem original) |
| D-WP1-0290 | `tests/gfx_option_validation_test.cpp` fica: o caso novo prova o critério "recusado pelo nome" da P4 | rotina, ampliação de escopo registrada |
| D-WP1-0291 | A prova viva da paridade é o CI; o valor `unknown` do Linux não vira asserção (fato do ambiente) | rotina |
| D-WP1-0292 | O critério escrito entra inteiro na rodada 2: nomes de 31 e 32 caracteres, pulo de root contado, os cinco nomes no `header_hygiene_test`, regra 1 do bloco SUGGESTED PRESET | rotina |

### 1.1 D-WP1-0256: nomes conferidos contra a R6

| Nome público | Macro de sistema (Windows/glibc) | Nome da biblioteca padrão | Resultado |
|---|---|---|---|
| `gltfx_gfx_option::power_saver` | nenhuma | nenhum | livre |
| `k_gltfx_power_saver_unknown` / `_off` / `_on` | nenhuma | nenhum | livres |
| `k_gltfx_auto_choice_reason_power_saver_requested` | nenhuma | nenhum | livre |
| `gltfx_power_saver` (valor interno, não público) | nenhuma | nenhum | livre |

Verificação: a metade Linux é o portão `tests/tools/check_public_name_collision.py` (`public_name_collision_test`), rodado na rodada 2 com o log em `.trabalho/w9b/power/logs/r2-r6.log`; a metade Windows é o `header_hygiene_test` sob `windows.h`, que usa os cinco nomes, e só o CI a prova (não rodado nesta máquina, que não tem cabeçalhos do Windows).

## 2. Texto aprovado do cabeçalho público (`include/glintfx/platform/gl/gfx_option.hpp`)

Os blocos A, B e C abaixo são os do cabeçalho, byte a byte; o bloco D é a regra 1 do bloco SUGGESTED PRESET, também byte a byte.

Bloco A, enumerador (depois de `suggested_preset = 8`):

```cpp
    // GFX-POWER-SAVER (docs/reviews/auditoria-api-gfx-power-saver.md): `choice`,
    // `read_only`. Whether the operating system reports energy saving as on.
    // On Linux that is the name of the platform profile, which a user or a
    // power daemon sets. On Windows it is the battery saver flag, which the
    // system may turn on by itself when the battery runs low. Only what the
    // system reports: a request made some other way is not seen here (see
    // the limit below the constants).
    power_saver = 9,
```

Bloco B, motivo (depois de `k_gltfx_auto_choice_reason_unknown_gpu = 5`):

```cpp
// GFX-POWER-SAVER (docs/reviews/auditoria-api-gfx-power-saver.md, D-WP1-0257,
// D-WP1-0286): the suggestion is power_saving because option(power_saver)
// reads `on` and the machine is not on battery (option(power_source) reads
// `mains` or `unknown`). On battery the reason stays on_battery.
inline constexpr std::int64_t k_gltfx_auto_choice_reason_power_saver_requested = 6;
```

Bloco C, constantes (depois de `k_gltfx_power_source_battery`):

```cpp
// `power_saver` (id 9, `read_only`): unknown = 0 when the system does not
// report it (Linux with no platform profile, Windows with a failed call);
// off = 1 and on = 2 when it does. On Linux, the `low-power` and `quiet`
// profiles read `on`; `cool`, `balanced`, `balanced-performance` and
// `performance` read `off`; `custom` and any other text read `unknown`. On
// Windows, the battery saver flag of GetSystemPowerStatus: 1 reads `on`, 0
// reads `off`.
// LIMIT: this row reads only what the system reports, not the user's intent.
// On Linux it reads the name of the platform profile, so a request applied
// only through the CPU energy preference, or recorded in the platform
// profile as `balanced`, is not seen as `on`. On Windows, `on` can come from
// the battery saver turning itself on at low charge, with no request from
// the user. This row promises nothing about how the system reads the request.
inline constexpr std::int64_t k_gltfx_power_saver_unknown = 0;
inline constexpr std::int64_t k_gltfx_power_saver_off = 1;
inline constexpr std::int64_t k_gltfx_power_saver_on = 2;
```

Bloco D, regra 1 do bloco SUGGESTED PRESET (substitui as linhas da regra 1; o resto do bloco fica):

```cpp
//   1. READING NEVER WRITES. option(suggested_preset) and
//      option(auto_choice_reason) compute the suggestion at the moment
//      they are called, from three facts the system reports (the kind
//      of GPU this context runs on, option(power_source) and
//      option(power_saver)). Reading any of these rows changes no
//      option and no label.
//      Proved by: gl_context_parity_test (every row read before and
//      after asking twice: identical, on a real context).
```

## 3. A regra do preset (D-WP1-0257, D-WP1-0286)

Ordem: (1) bateria, qualquer GPU, qualquer economia: `power_saving` / `on_battery`; (2) economia pedida (`on`), fonte `mains` ou `unknown`, qualquer GPU: `power_saving` / `power_saver_requested`; (3) senão, a regra antiga por GPU.

Enumeração fechada de 36 células (4 GPU x 3 fontes x 3 estados de economia):
- 12 células de bateria: `power_saving` / `on_battery`, qualquer economia (8 com economia `off` ou `unknown`, iguais às de antes; 4 com economia `on`, mesmo resultado e mesmo motivo).
- 16 células com fonte `unknown` ou `mains` e economia `off` ou `unknown`: iguais, byte a byte, às 8 de antes dessas fontes, duas vezes.
- 8 células novas: fonte `unknown` ou `mains`, economia `on`: `power_saving` / `power_saver_requested`.

Conferência: 12 + 16 + 8 = 36, das quais 24 (8 + 16) iguais às de antes.

## 4. Que texto conta como pedido (D-WP1-0258, D-WP1-0287)

- Linux, arquivo `/sys/firmware/acpi/platform_profile`: uma quebra de linha final é aceita; qualquer outro espaço ou byte faz o nome ser desconhecido. Leitura de no máximo 64 bytes; como nenhum nome tem 64 caracteres, texto longo nunca casa com um nome e lê `unknown`.
- Windows, `SYSTEM_POWER_STATUS::SystemStatusFlag`: `0` lê `off`, `1` lê `on`, outro valor ou chamada que falha lê `unknown`.

**Fatos e inferências (GL-27):**
- FATO (fonte primária): os sete nomes padronizados e o `custom` estão na documentação do kernel (`sysfs-platform_profile`); `SystemStatusFlag` 0/1 está em `learn.microsoft.com`, página `SYSTEM_POWER_STATUS`.
- FATO (fonte primária, conferida pelo CTO por `curl`): `power-profiles-daemon` 0.30-2, `src/ppd-driver-platform-profile.c` (sha256 `f2616ae7471839922ca8fcb3e283c382082ae662a58c4d1fa8e9cd310c3393eb`, GPL-3.0, lido sem copiar, GL-29): linhas 62-67 gravam `quiet` para o modo de economia quando a plataforma não tem `low-power`; linhas 87-89 leem `low-power` e `quiet` como economia. Por isso `quiet` lê `on` (D-WP1-0287). `cool` continua `off` (linhas 91-94 o leem como `balanced`).
- LACUNA DECLARADA: em máquina sem driver de perfil de plataforma (a maioria dos desktops e as VMs), o arquivo não existe e a leitura é `unknown`, mesmo que o `power-profiles-daemon` tenha mudado a preferência de energia da CPU.
- LACUNA DECLARADA: na plataforma que oferece `balanced` e `performance` mas nem `low-power` nem `quiet`, o daemon grava `balanced` para o pedido de economia (linhas 63-64), e a linha lê `off`.

## 5. Átomos e camadas (D-WP1-0259)

- `src/platform/port/power_saver.hpp` (valor interno `gltfx_power_saver`, `unknown=0`, `off=1`, `on=2`) e `src/platform/port/power_saver_port.hpp` (conceito `power_saver_adapter_port`).
- Linux, só cabeçalho: `src/platform/wayland/power_profile_rule.hpp` (texto para valor), `power_saver_adapter.hpp` (leitor com caminho como argumento), `selected_power_saver_adapter.hpp`.
- Windows, só cabeçalho: `src/platform/win32/power_saver_status_rule.hpp`, `power_saver_adapter.hpp` (inclui `<windows.h>` com `WIN32_LEAN_AND_MEAN` e `NOMINMAX`, como os outros adaptadores Win32 de cabeçalho), `selected_power_saver_adapter.hpp`.
- `tests/container/Containerfile` sem mudança: os átomos Linux são só de cabeçalho.

## 6. Frases públicas e o teste que as prova

| Frase do cabeçalho | Teste |
|---|---|
| `power_saver` (id 9) é `choice` e `read_only` | `gfx_option_registry_test` (linha 9) |
| ler a linha não escreve nada | `gl_context_parity_test`, célula "perguntar nao grava", que lê `power_saver` entre as duas fotos; provada no CI |
| `unknown` quando o sistema não informa | `power_profile_rule_test`, `power_saver_adapter_test` (arquivo ausente) e a linha `MEASURED gl_context_parity_test.power_saver=` no log do CI (sem asserção de valor, fato 6 de §1 da ordem r2) |
| no Linux, `low-power` e `quiet` leem `on`; os quatro outros nomes padronizados leem `off`; `custom` lê `unknown` | `power_profile_rule_test` (enumeração fechada) |
| no Windows, 1 lê `on` e 0 lê `off` | `power_saver_status_rule_test` |
| economia pedida fora da bateria (fonte `mains` ou `unknown`) sugere `power_saving` / `power_saver_requested`; na bateria, `on_battery` | `auto_preset_rule_test` (as 8 células novas) |
| sem economia pedida, a sugestão é a mesma de antes | `auto_preset_rule_test` (24 células) |
| regra 1: a sugestão vem de três fatos, e ler qualquer das linhas não grava nada | `gl_context_parity_test`, célula "perguntar nao grava" |
| LIMITE: o pedido feito só pela preferência de CPU, ou gravado como `balanced`, não é visto | frase de limite, sem promessa |

Frase "relida a cada leitura" NÃO entra no cabeçalho público: não há teste que a prove.

## 7. Nomes do P0 e `auto_choice_reason`

A linha `auto_choice_reason` (id 6) tem `max_value` 5 no registro. Com o motivo 6, o máximo passa a 6. Esta mudança fica no P4, no mesmo arquivo `gfx_option_registry.hpp` que já é autorizado, e é relatada.
