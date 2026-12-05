# Auditoria de API: GFX-POWER-SAVER (linha `power_saver`, id 9)

**Status:** texto candidato do P0. Esta auditoria NÃO é aprovação. A revisão de API dedicada (agente `software-architect`) e a revisão N1 do ramo (`tech-lead`) não foram executadas nesta fatia; ficam com o main. Nenhuma frase abaixo deve ser lida como "aprovada".

**Autor:** implementador da fatia, sob a ordem do CTO (modo autônomo, 05/12/2026). **Revisão externa:** pendente.

## 1. Decisões (número como na ordem `.trabalho/w9b/ordem-gfx-power-saver.md`)

| Decisão | Conteúdo | Situação |
|---|---|---|
| D-WP1-0255 | Executar a linha agora, sobre a D-W7D-06 ainda não ratificada | aguarda ratificação do líder |
| D-WP1-0256 | Forma pública: `power_saver` = 9, `choice`, `read_only`, valores `unknown=0`, `off=1`, `on=2` | aguarda ratificação do líder (PMU) |
| D-WP1-0257 | Regra do preset: bateria primeiro, economia pedida depois, GPU por último; motivo novo 6 | aguarda ratificação do líder (PMU) |
| D-WP1-0258 | Que texto do kernel conta como pedido (Linux) e que valor do Windows conta (Windows) | rotina |
| D-WP1-0259 | Átomos novos só de cabeçalho; uma linha em `measured_exceptions.txt`, só se o CI mostrar a diferença | rotina |

### 1.1 D-WP1-0256: nomes conferidos contra a R6

| Nome público | Macro de sistema (Windows/glibc) | Nome da biblioteca padrão | Resultado |
|---|---|---|---|
| `gltfx_gfx_option::power_saver` | nenhuma | nenhum | livre |
| `k_gltfx_power_saver_unknown` / `_off` / `_on` | nenhuma | nenhum | livres |
| `k_gltfx_auto_choice_reason_power_saver_requested` | nenhuma | nenhum | livre |
| `gltfx_power_saver` (valor interno, não público) | nenhuma | nenhum | livre |

Verificação: `power_saver` não é macro em `<windows.h>` nem em `sys/sysmacros.h`, `sys/types.h` (glibc). A conferência mecânica é `tests/tools/check_public_name_collision.sh`, que roda no CI.

## 2. Texto candidato do cabeçalho público (`include/glintfx/platform/gl/gfx_option.hpp`)

Enumerador (depois de `suggested_preset = 8`):

```cpp
    // GFX-POWER-SAVER (docs/auditoria-api-gfx-power-saver.md): `choice`,
    // `read_only`. Whether the operating system reports that the user asked
    // for energy saving. Only what the system reports: a request made some
    // other way is not seen here (see the limit below the constants).
    power_saver = 9,
```

Constantes (depois de `k_gltfx_power_source_battery`):

```cpp
// `power_saver` (id 9, `read_only`): unknown = 0 when the system does not
// report it (Linux with no platform profile, Windows with a failed call);
// off = 1 and on = 2 when it does. On Linux, the `low-power` profile reads
// `on`; `cool`, `quiet`, `balanced`, `balanced-performance` and `performance`
// read `off`; `custom` and any other text read `unknown`. On Windows, the
// battery saver flag of GetSystemPowerStatus: 1 reads `on`, 0 reads `off`.
// LIMIT: a request made only through the CPU energy preference of
// power-profiles-daemon is not seen by this row. This row promises nothing
// about how the system reads the request.
inline constexpr std::int64_t k_gltfx_power_saver_unknown = 0;
inline constexpr std::int64_t k_gltfx_power_saver_off = 1;
inline constexpr std::int64_t k_gltfx_power_saver_on = 2;
```

Motivo (depois de `k_gltfx_auto_choice_reason_unknown_gpu = 5`):

```cpp
// Id 6's vocabulary gains `power_saver_requested = 6`: the suggestion is
// power_saving because the system reports that energy saving was requested
// and the machine is on mains. On battery the reason stays on_battery.
inline constexpr std::int64_t k_gltfx_auto_choice_reason_power_saver_requested = 6;
```

## 3. A regra do preset (D-WP1-0257)

Ordem: (1) bateria, qualquer GPU, qualquer economia: `power_saving` / `on_battery`; (2) economia pedida (`on`), qualquer GPU: `power_saving` / `power_saver_requested`; (3) senão, a regra antiga por GPU.

Enumeração fechada de 36 células (4 GPU x 3 fontes x 3 estados de economia):
- 12 células de bateria: iguais às de hoje (`power_saving` / `on_battery`).
- 24 células com economia `off` ou `unknown` nas fontes `unknown` e `mains`: iguais, byte a byte, às 12 de hoje, duas vezes.
- 4 células de bateria com economia `on`: iguais (`on_battery`).
- 8 células novas: fonte `unknown` ou `mains`, economia `on`: `power_saving` / `power_saver_requested`.

Conferência: 24 + 4 + 8 = 36.

## 4. Que texto conta como pedido (D-WP1-0258)

- Linux, arquivo `/sys/firmware/acpi/platform_profile`: uma quebra de linha final é aceita; qualquer outro espaço ou byte faz o nome ser desconhecido. Leitura de no máximo 64 bytes; como nenhum nome tem 64 caracteres, texto longo nunca casa com um nome e lê `unknown`.
- Windows, `SYSTEM_POWER_STATUS::SystemStatusFlag`: `0` lê `off`, `1` lê `on`, outro valor ou chamada que falha lê `unknown`.

**Fatos e inferências (GL-27):**
- FATO (fonte primária): os sete nomes padronizados e o `custom` estão na documentação do kernel (`sysfs-platform_profile`); `SystemStatusFlag` 0/1 está em `learn.microsoft.com`, página `SYSTEM_POWER_STATUS`.
- INFERÊNCIA NÃO CONFERIDA: que `quiet` e `cool` não pedem economia. A tentativa de conferir o driver do `power-profiles-daemon` no GitLab foi bloqueada (página de controle de acesso), e o SDL3 não informa pedido de economia (conferido na wiki). Se o revisor achar na fonte que `quiet` é o perfil de economia quando falta `low-power`, a regra passa `quiet` a `on` e esta seção muda.
- LACUNA DECLARADA: em máquina sem driver de perfil de plataforma (a maioria dos desktops e as VMs), o arquivo não existe e a leitura é `unknown`, mesmo que o `power-profiles-daemon` tenha mudado a preferência de energia da CPU.

## 5. Átomos e camadas (D-WP1-0259)

- `src/platform/port/power_saver.hpp` (valor interno `gltfx_power_saver`, `unknown=0`, `off=1`, `on=2`) e `src/platform/port/power_saver_port.hpp` (conceito `power_saver_adapter_port`).
- Linux, só cabeçalho: `src/platform/wayland/power_profile_rule.hpp` (texto para valor), `power_saver_adapter.hpp` (leitor com caminho como argumento), `selected_power_saver_adapter.hpp`.
- Windows, só cabeçalho: `src/platform/win32/power_saver_status_rule.hpp`, `power_saver_adapter.hpp` (inclui `<windows.h>` com `WIN32_LEAN_AND_MEAN` e `NOMINMAX`, como os outros adaptadores Win32 de cabeçalho), `selected_power_saver_adapter.hpp`.
- `tests/container/Containerfile` sem mudança: os átomos Linux são só de cabeçalho.

## 6. Frases públicas e o teste que as prova

| Frase do cabeçalho | Teste |
|---|---|
| `power_saver` (id 9) é `choice` e `read_only` | `gfx_option_registry_test` (linha 9) |
| ler a linha não escreve nada | caso do P5 em `gl_context_parity_test` |
| `unknown` quando o sistema não informa | `power_profile_rule_test`, `power_saver_adapter_test` (arquivo ausente), `gl_context_parity_test` no contêiner |
| no Linux só `low-power` lê `on`; os seis nomes lêem `off`; `custom` lê `unknown` | `power_profile_rule_test` (enumeração fechada) |
| no Windows, 1 lê `on` e 0 lê `off` | `power_saver_status_rule_test` |
| economia pedida na rede elétrica sugere `power_saving` / `power_saver_requested`; na bateria, `on_battery` | `auto_preset_rule_test` (36 células) |
| sem economia pedida, a sugestão é a mesma de antes | `auto_preset_rule_test` (24 células) |
| LIMITE: o pedido feito só pela preferência de CPU não é visto | frase de limite, sem promessa |

Frase "relida a cada leitura" NÃO entra no cabeçalho público: não há teste que a prove.

## 7. Nomes do P0 e `auto_choice_reason`

A linha `auto_choice_reason` (id 6) tem `max_value` 5 no registro. Com o motivo 6, o máximo passa a 6. Esta mudança fica no P4, no mesmo arquivo `gfx_option_registry.hpp` que já é autorizado, e é relatada.
