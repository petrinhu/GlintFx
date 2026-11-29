#!/usr/bin/env sh
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# check_isolation.sh - proves, BEFORE any interaction with the
# compositor, that a running glintfx test container cannot reach the
# leader's real session (GODS_LAWS.md GL-09 rule 5, TEST-WLCONT). Runs
# on the HOST: it drives `docker inspect`/`docker exec`, which do not
# exist inside the container image itself (Containerfile never copies
# this script in).
#
# Adversarial review of the first version of this script (TEST-WLCONT)
# found three holes, all fixed here:
#
#   FURO 1: `--device=/dev/uinput` never touches `.Mounts` - it is a
#     wholly separate HostConfig field (`.HostConfig.Devices`). The
#     first version only inspected `.Mounts`, so a passed-through
#     device sailed straight through and got printed as "isolamento
#     provado".
#   FURO 2, the serious one: `--pid=host` shares the host's PID
#     namespace with the container. `docker exec <container> pgrep -x
#     kwin_wayland` is normally scoped to the container's own
#     processes for free, simply by virtue of exec'ing INTO the
#     container's namespaces - but that scoping silently stops
#     existing exactly when the PID namespace is shared. Under the
#     reviewer's `--pid=host` test this returned five PIDs, the first
#     one being the LEADER'S OWN LIVE COMPOSITOR (`--socket
#     wayland-0`), and the script went on to run `lsof` against it and
#     report success. No amount of reading the code would have caught
#     this; only running it with `--pid=host` did.
#   FURO 3: the mount-pattern blacklist used "/run/user/" (with a
#     trailing slash), which does not match a mount whose path is
#     exactly "/run/user" (no trailing component).
#
# ISO-BASELINE (25-26/08/2026, GODS_LAWS.md GL-40): the fix above
# replaced a substring blacklist with an allow-list of NINE NAMED
# fields (.Mounts, .HostConfig.Devices, Privileged, PidMode, IpcMode,
# NetworkMode, UsernsMode, CapAdd, CapDrop). That allow-list itself
# turned out to be the sixth of the six portoes GL-40 was written
# about: it only ever asked about the fields someone remembered to
# name. Live proof of the gap, found while building this fatia:
# `docker create --cap-drop=ALL --cap-add=SYS_NICE --security-opt
# systempaths=unconfined <image>` touches NONE of the nine fields
# above - Privileged stays false, PidMode/IpcMode/NetworkMode/
# UsernsMode/CapAdd/CapDrop are untouched - yet it empties BOTH
# `.HostConfig.MaskedPaths` and `.HostConfig.ReadonlyPaths`, handing
# the container /proc/kcore (readable kernel memory), /proc/keys,
# /proc/scsi and the rest of Docker's default hidden paths. The nine-
# field version of this script printed "isolamento provado" for that
# container. Per the leader's decision (25/08/2026, AskUserQuestion,
# against keeping the named list and against a mixed approach), the
# fix this time is not "add a tenth named field": it is comparing
# `.HostConfig` AS A WHOLE against a live-measured baseline
# (tests/container/hostconfig_baseline.txt), so a field nobody thought
# to name shows up on its own the next time Docker adds one. See
# normalize_host_config() and assert_full_hostconfig_matches_baseline()
# below for what that costs and how the two genuinely host-dependent
# fields (ConsoleSize, and MaskedPaths' one-entry-per-CPU-core tail)
# are normalized without weakening the check - full reasoning is in
# hostconfig_baseline.txt's own header, since that is the file that
# has to be re-measured, not this script, when Docker's version moves.
#
# ORDER-DRIFT (27/08/2026, GODS_LAWS.md GL-40/ISO-BASELINE): the real
# `wayland-container` CI job (runs-on ubuntu-latest) reproved the
# positive control the very first time it ran on a host other than the
# leader's Fedora 44 machine - not because any field's CONTENT
# differed from hostconfig_baseline.txt, but because MaskedPaths' four
# non-cpu entries ("/proc/sched_debug", "/proc/scsi", "/sys/firmware",
# "/sys/devices/virtual/powercap") came back in a different ORDER: same
# four strings, same count, shuffled. `docker inspect --format
# '{{json .HostConfig}}'` never promises a stable element order for
# any of its list-valued fields, and a per-field named exception
# ("MaskedPaths order does not matter") would be exactly the
# enumeration-blindness the whole-block compare above replaced -
# CapAdd, CapDrop, Dns, DnsOptions, DnsSearch, ExtraHosts, VolumesFrom,
# Links, GroupAdd, SecurityOpt, DeviceCgroupRules and ReadonlyPaths are
# the other flat string-array fields visible in this project's own
# baseline, every one exactly as order-unguaranteed as MaskedPaths. The
# fix is therefore generic, not a named-field list: sort_json_arrays()
# below canonicalizes the elements of every flat `[...]` span (one
# with no nested `[`, `]`, `{` or `}`) into sorted order before the
# compare, so no array-of-scalars field can reopen this bug under a
# different name. It deliberately never touches an array that holds
# JSON objects (Devices' `[{"PathOnHost":...}]` shape from FURO 1's own
# poisoned-device control, or Ulimits/Blkio*'s object shape), so a
# smuggled device or mount still breaks the match on content, exactly
# as before - only a field's own element ORDER stops being significant,
# never whether an element is present, absent, or new. See
# normalize_host_config() and sort_json_arrays() in hostconfig_json.sh.
#
# NULL-DRIFT (27/08/2026, GODS_LAWS.md GL-40/ISO-BASELINE): the ORDER-
# DRIFT fix above was step one of a step, not the end of the story -
# the same `wayland-container` job reproved the positive control a
# second time, on a different runner, with `"Dns":null` in the live
# capture against `"Dns":[]` in the committed baseline - same meaning
# (no DNS override was ever set), different Go encoding/json spelling
# of a slice's zero value, the same underlying "docker inspect makes no
# promise about this spelling" cause as ORDER-DRIFT, one layer earlier
# (it does not promise element ORDER for a populated array, and it does
# not promise `null` over `[]` - or vice versa - for an empty one). This
# time the enumeration was done BEFORE writing the fix, per GL-40's own
# instruction to enumerate a small space whole rather than search
# inside it: null-vs-empty-array is one of six ways two Docker/runner
# builds can spell an identical HostConfig value differently, and each
# of the other five was judged separately (observed and covered,
# observed and covered by a pre-existing check, or not observed and
# deliberately left uncovered rather than guessed at) - see
# normalize_host_config()'s own trailing comment block for the full
# six-item table and the reasoning behind each verdict.
#
# ISO-NULL-QUOTE (28/08/2026, GODS_LAWS.md GL-09/GL-40): the NULL-DRIFT
# fix above (":null" before "," or "}" rewritten to "[]") was written
# and reviewed as a plain sed pass over the raw JSON TEXT, with no
# notion of being inside or outside a quoted string - exactly the kind
# of blind substring match GODS_LAWS.md GL-40's own closing warning
# exists to rule out. Adversarial review found the hole live, with a
# reproduction that needs no Docker at all:
# `{"Binds":["a:null,b"]}` - here "null" is CONTENT of a bind-mount
# string, not the JSON literal value, yet the substring ":null,"
# appears inside "a:null,b" regardless, and the old sed rewrote it into
# "a[],b", corrupting a real field's real content before it was ever
# compared to the baseline. A field whose actual live value differs
# from the baseline could be pushed toward looking identical by this
# same blind rewrite, which is precisely the thing this whole check
# exists to prevent ("null e [] sao o mesmo nada; mas [] e
# [\"/dev/uinput\"] nunca podem virar a mesma coisa", GL-40). The fix,
# collapse_null_outside_strings() in hostconfig_json.sh, replaces the blind sed with a
# character-by-character scan that tracks whether the cursor is inside
# a JSON string (honoring backslash escapes, so a string containing an
# escaped quote does not flip the tracker early) and only ever rewrites
# a bare `null` token that sits immediately after a `:` OUTSIDE any
# string, exactly the position a real JSON value occupies. `null`
# appearing anywhere inside string content - a bind-mount path, an
# env var, a label - is left untouched, byte for byte, no matter what
# it is followed by.
#
# VARIANTES POR PLACA (QA-COMPOSED-PATH G1b, D-W8-266): an optional third argument picks the baseline file of the
# whole-block HostConfig compare. The list is CLOSED: ci (the default, no third argument), ci_udmabuf,
# gpu_integrated, gpu_integrated_photo and gpu_geforce. A name outside it is refused by name, before docker is
# touched. The FORBIDDEN_PATH_PATTERNS list does not change per variant. gpu_geforce is the GeForce photo
# container (QA-COMPOSED-PHOTOS G4a); its baseline is hostconfig_baseline_gpu_geforce.txt.
#
# CI_UDMABUF (KWIN-68-SEM-PLACA, the leader's decision of 07/11/2026): since KWin 6.8 the compositor of this
# container only paints with a render device, and the one it gets is /dev/udmabuf (tests/container/Containerfile).
# The grant is written as a permanent refusal plus one named exception, never as a looser default: "ci" stays the
# variant of a call with no third argument and still refuses EVERY device, this one included; only a caller that
# NAMES ci_udmabuf is compared against hostconfig_baseline_ci_udmabuf.txt, which holds exactly this device with
# exactly "rw". Another device in its place, one more device beside it, the same device with mknod ("rwm"),
# another host device under its name and no device at all are five different HostConfig texts, and each one fails
# the whole-block compare (the controls are in check_isolation_selftest.sh).
#
# Usage: check_isolation.sh <container-name> <socket-name> [variante]
# Usage: check_isolation.sh --selftest   (D-W8-274: the controls of hostconfig_json.sh, no container, no docker)
#
# Each function below does one thing (GODS_LAWS.md GL-17).

set -eu

# fail() defined before the readonly constants below (not its usual
# spot further down with the other small helpers): BASELINE_DIR's
# resolution needs it to fail loud instead of "command not found" if
# `dirname` ever errored, same ordering reason as tools/preci.sh's own
# comment on moving fail()/log() above ROOT_DIR's resolution.
fail() {
    echo "check_isolation.sh: $1" >&2
    exit 1
}

# Measured live 26/08/2026 against Docker Server 29.7.2 (`docker
# version --format '{{.Server.Version}}'`), the same run that produced
# tests/container/hostconfig_baseline.txt - not guessed. Re-measure
# both together; a Docker version bump that changes the shape of
# `.HostConfig` will move this count too, and the point of this
# constant is exactly to say so with a dedicated message instead of
# leaving that discovery to the raw diff alone (GODS_LAWS.md GL-40:
# "a contagem aparece na saida, mesmo quando passa").
readonly BASELINE_DOCKER_VERSION="29.7.2"
readonly EXPECTED_HOSTCONFIG_KEY_COUNT=63

# Declare-and-assign kept separate from `readonly` on purpose
# (shellcheck SC2155, same fix already applied in tools/preci.sh's
# ROOT_DIR resolution): combining them would mask a `dirname` failure
# behind `readonly`'s own always-0 exit status.
BASELINE_DIR="$(dirname "$0")" || fail "nao foi possivel resolver o diretorio deste script (dirname \"\$0\" falhou)"
# The HostConfig normalization lives in its own file (D-W8-274, G1a); its controls live in check_isolation_selftest.sh.
# shellcheck source=hostconfig_json.sh
. "$BASELINE_DIR/hostconfig_json.sh"
# No readonly BASELINE_FILE here on purpose (G1b): the file depends on the variant of the run, chosen by
# baseline_file_for_variant(), so one process can read more than one baseline (the selftest does).

# Defense in depth for the ss/lsof TEXT output check further down
# (assert_output_has_no_forbidden_pattern) only - the HostConfig this
# container was created with is now proven by
# assert_full_hostconfig_matches_baseline() below, which is strictly
# stronger than any substring blacklist. FURO 3 fix: "/run/user" with
# no trailing slash, so it still matches a path that is exactly
# "/run/user".
readonly FORBIDDEN_PATH_PATTERNS="/run/user wayland-0 /dev/uinput /tmp/.X11-unix"

require_args() {
    { [ "$#" -eq 2 ] || [ "$#" -eq 3 ]; } || fail "usage: check_isolation.sh <container-name> <socket-name> [variante]"
}

# The third argument is the variant; without it the run is the CI one (G1b, D-W8-266).
variant_of_args() {
    if [ "$#" -ge 3 ]; then printf '%s' "$3"; else printf '%s' ci; fi
}

# The closed list of variants, and the one file each reads. Printed to stdout so the caller takes the path with
# $(...); an unknown name fails here, by name, before any file or docker call. gpu_integrated_photo is
# gpu_integrated plus a ceiling of 256 processes: the container tests/container/composed_photo.sh photographs
# (QA-COMPOSED-PATH G2-fix1, D-W8-F18). ci_udmabuf is ci plus exactly /dev/udmabuf with "rw": the container of
# the wayland-container CI job and of every local round since KWin 6.8 (KWIN-68-SEM-PLACA). gpu_geforce is the
# only GeForce container there is, the photo one: the NVIDIA nodes, the read-only driver libraries and
# label=disable, with the same ceiling of 256 (QA-COMPOSED-PHOTOS G4a; 512 until G3-LIM, 20/11/2026).
baseline_file_for_variant() {
    case "$1" in
        ci) printf '%s' "$BASELINE_DIR/hostconfig_baseline.txt" ;;
        ci_udmabuf) printf '%s' "$BASELINE_DIR/hostconfig_baseline_ci_udmabuf.txt" ;;
        gpu_integrated) printf '%s' "$BASELINE_DIR/hostconfig_baseline_gpu_integrated.txt" ;;
        gpu_integrated_photo) printf '%s' "$BASELINE_DIR/hostconfig_baseline_gpu_integrated_photo.txt" ;;
        gpu_geforce) printf '%s' "$BASELINE_DIR/hostconfig_baseline_gpu_geforce.txt" ;;
        *) fail "variante desconhecida '$1' (lista fechada: ci, ci_udmabuf, gpu_integrated, gpu_integrated_photo, gpu_geforce; QA-COMPOSED-PATH D-W8-266)" ;;
    esac
}

# `docker inspect` failing outright (typo'd container name, daemon
# down) must never be read as "field absent, so it's fine": that is
# exactly the disguised-empty-scan shape the leader ordered a floor
# against.
inspect_field_or_fail() {
    container="$1"
    format="$2"
    label="$3"
    value="$(docker inspect --format "$format" "$container" 2>&1)" \
        || fail "docker inspect ($label) falhou para '$container': $value"
    printf '%s' "$value"
}

# Fetches the whole HostConfig block once, so every metadata check
# below (key count, MaskedPaths cardinality, full-text compare) reads
# the SAME snapshot instead of racing three separate `docker inspect`
# calls against a container nothing else is touching in between.
raw_host_config() {
    container="$1"
    inspect_field_or_fail "$container" '{{json .HostConfig}}' "HostConfig (bloco completo)"
}

# `docker inspect`'s Go template `range` over `.HostConfig` only ever
# yields the keys actually present in the decoded JSON - Docker's own
# `omitempty` struct tags mean a field with its zero value (like an
# unset .Mounts, only ever populated by `--mount`) is simply ABSENT
# from that map, not present-with-a-null-value. That is exactly what
# makes this count a real, independent signal: a `--mount` flag this
# project never uses would not touch any of Binds/Devices/PidMode/etc,
# but it inserts a whole new top-level key, and this count moves.
hostconfig_key_count() {
    container="$1"
    keys="$(inspect_field_or_fail "$container" '{{range $k, $v := .HostConfig}}{{println $k}}{{end}}' "HostConfig (contagem de campos)")"
    # `sed '/^$/d'` is load-bearing, not defensive filler: verified
    # live that `docker inspect --format` appends one more trailing
    # newline of its own on top of whatever the template body already
    # printed, so the naive `wc -l` (no blank-line strip) over-counts
    # by exactly one stray blank line regardless of how many real keys
    # exist - this is what produced 63 real keys but a naive count of
    # 64 while this baseline was being measured.
    printf '%s\n' "$keys" | sed '/^$/d' | wc -l
}

# The count line names the Docker version of the baseline file the run is compared against (G3a, residue R-2), never
# the CI constant for a file measured later. No docker call: it reads only the header of the baseline file (GL-17),
# so the selftest calls it on the committed files.
key_count_message() {
    printf 'check_isolation.sh: HostConfig tem %s campo(s) de topo (baseline: %s, medido com Docker %s)' \
        "$1" "$EXPECTED_HOSTCONFIG_KEY_COUNT" "$(baseline_docker_version "$2")"
}

# GODS_LAWS.md GL-40: the count is printed even when this passes -
# "distingue olhou e estava tudo bem de nao olhou" - and a mismatch
# gets a dedicated message pointing at the baseline file, instead of
# only ever showing up buried in the raw diff further down.
assert_hostconfig_key_count_matches_baseline() {
    container="$1"
    count="$(hostconfig_key_count "$container")"
    echo "$(key_count_message "$count" "$2")"
    [ "$count" -gt 0 ] || fail "HostConfig nao retornou NENHUM campo de topo (varredura vazia disfarcada de OK)"
    [ "$count" -eq "$EXPECTED_HOSTCONFIG_KEY_COUNT" ] \
        || fail "HostConfig tem $count campo(s) de topo, o baseline esperava $EXPECTED_HOSTCONFIG_KEY_COUNT - campo novo apareceu (ex.: --mount populando .HostConfig.Mounts, que fica AUSENTE quando nao usado) ou o Docker mudou de versao: reconfira tests/container/hostconfig_baseline.txt (GODS_LAWS.md GL-40/ISO-BASELINE)"
}

# Counts the "/sys/devices/system/cpu/cpuN/thermal_throttle" entries
# inside the raw HostConfig's MaskedPaths - one per CPU core for which
# THAT SYSFS DIRECTORY ACTUALLY EXISTS on the machine running dockerd,
# not something any `docker create`/`run` flag sets directly. This is
# the check that actually catches `--security-opt
# systempaths=unconfined` (or any other flag that empties
# MaskedPaths/ReadonlyPaths): it is the exact hole the nine-named-field
# version of this script had, because none of those nine fields move
# when systempaths is set to unconfined.
masked_paths_cpu_thermal_count() {
    raw="$1"
    printf '%s' "$raw" | grep -oE '/sys/devices/system/cpu/cpu[0-9]+/thermal_throttle' | sed '/^$/d' | wc -l
}

# ENV-DRIFT (27/08/2026, GODS_LAWS.md GL-40/ISO-BASELINE): the first cut
# of this check compared `actual_count` against `nproc` - one masked
# path expected per logical CPU the scheduler reports. That is not what
# Docker promises: moby's own default-masked-paths setup
# (oci/defaults_linux.go) loops over CPU indices but appends the path
# only when `os.Stat` on it succeeds, exactly mirroring the `find`
# below - it does NOT add one per `nproc`-reported core unconditionally.
# Caught live in the real `wayland-container` CI job: a GitHub-hosted
# Ubuntu runner reports `nproc` > 0 while having ZERO
# thermal_throttle directories at all - its vCPUs are virtualized and
# never expose the Intel/AMD thermal-interrupt-status interface this
# path walks, so dockerd masked none of them, correctly. The previous
# version reproved that runner for not matching a number Docker never
# produces there. Measuring the same existence check dockerd itself
# performs - on THIS host, at check time, which is the same host
# dockerd ran on when it built the container being inspected - is the
# only expected value this check can legitimately hold `actual_count`
# against; a bare-metal host with every core exposing the interface
# (this project's own development machine, 16/16) and a virtualized CI
# runner with none (0/0) both compare true, and an attack that empties
# MaskedPaths on EITHER kind of host still shows up as a mismatch.
host_thermal_throttle_dir_count() {
    find /sys/devices/system/cpu -mindepth 1 -maxdepth 2 \
        -type d -name thermal_throttle 2>/dev/null | sed '/^$/d' | wc -l
}

assert_cpu_masked_path_count_matches_host() {
    raw="$1"
    actual_count="$(masked_paths_cpu_thermal_count "$raw")"
    expected_count="$(host_thermal_throttle_dir_count)"
    echo "check_isolation.sh: MaskedPaths tem $actual_count entrada(s) de cpuN/thermal_throttle (thermal_throttle presente neste host: $expected_count)"
    [ "$actual_count" = "$expected_count" ] \
        || fail "MaskedPaths tem $actual_count entrada(s) de cpuN/thermal_throttle, esperava $expected_count (contagem real de /sys/devices/system/cpu/cpuN/thermal_throttle neste host, GODS_LAWS.md GL-40/ISO-BASELINE - nao 'nproc': maquina virtualizada pode ter nucleos sem essa interface, e dockerd so mascara o que existe): provavel --security-opt systempaths=unconfined (ou equivalente) esvaziando MaskedPaths/ReadonlyPaths sem tocar nenhum dos campos que este portao checava antes do ISO-BASELINE"
}


read_baseline_or_fail() {
    baseline_file="$1"
    [ -f "$baseline_file" ] \
        || fail "baseline ausente: $baseline_file (portao sem baseline nao aprova por omissao, GODS_LAWS.md GL-40)"
    content="$(grep -v '^#' "$baseline_file")"
    [ -n "$content" ] \
        || fail "baseline vazio (so tinha comentario) em $baseline_file - varredura vazia disfarcada de OK"
    printf '%s' "$content"
}

# ISO-BASELINE, the point of this whole fatia: compares the ENTIRE
# HostConfig block (all top-level fields, GODS_LAWS.md GL-40) against a
# live-measured baseline, instead of a hand-picked list of named
# fields. A field nobody thought to check shows up here on its own,
# because it shows up in the raw text either way. Runs before
# assert_only_internal_socket, same as the old
# assert_host_config_matches_baseline did: PidMode is proven private
# here before `pgrep` is ever called inside the container (FURO 2).
#
# ORDER-DRIFT (27/08/2026): `normalize_host_config()` runs on BOTH
# sides here, not just on the live capture - hostconfig_baseline.txt
# is committed as the raw text captured on the leader's machine
# (array elements in whatever order that Docker build happened to
# produce), and running it through sort_json_arrays() too is what
# makes the compare order-independent without hand-editing that file.
# This is safe only because normalize_host_config() is idempotent on
# already-normalized text (see its own comment) - a baseline file that
# somehow already went through this same pipeline once would compare
# identically either way.
# The Docker Server version a baseline names in its own header ("Docker Server X"), so the line below never claims
# another version for a file measured later (G2-fix1, D-W8-F18). The CI baseline's header names none: the constant.
baseline_docker_version() {
    found="$(sed -n 's/.*Docker Server \([0-9][0-9.]*\).*/\1/p' "$1" | head -n 1)"
    printf '%s' "${found:-$BASELINE_DOCKER_VERSION}"
}

assert_full_hostconfig_matches_baseline() {
    container="$1"
    raw="$2"
    baseline_file="$3"
    normalized="$(normalize_host_config "$raw")"
    baseline_raw="$(read_baseline_or_fail "$baseline_file")"
    baseline="$(normalize_host_config "$baseline_raw")"
    if [ "$normalized" = "$baseline" ]; then
        echo "check_isolation.sh: HostConfig completo bate com o baseline medido (Docker $(baseline_docker_version "$baseline_file"), $(basename "$baseline_file"))"
        return 0
    fi
    diff_dir="$(mktemp -d "${TMPDIR:-/tmp}/glintfx-iso-baseline-XXXXXX")"
    trap 'rm -rf "$diff_dir"' EXIT
    # POSIX sh has no <(...) process substitution (bashism, dash on
    # Ubuntu's CI does not have it either): write both sides to real
    # files and diff those (same pattern as
    # tests/tools/check_dup_laws.sh). One field per line (split on
    # comma) so the diff is legible instead of a single 1500-byte line
    # - this IS the "diff cru" this fatia's own text names as the
    # accepted cost of comparing the whole block instead of nine named
    # fields.
    printf '%s\n' "$baseline" | tr ',' '\n' > "$diff_dir/baseline"
    printf '%s\n' "$normalized" | tr ',' '\n' > "$diff_dir/atual"
    echo "check_isolation.sh: HostConfig DIVERGE do baseline medido (um campo por linha, virgula quebrada para leitura):" >&2
    diff -u "$diff_dir/baseline" "$diff_dir/atual" >&2 || true
    fail "HostConfig nao bate com o baseline medido em $baseline_file (GODS_LAWS.md GL-40/ISO-BASELINE)"
}

compositor_pid_in_container() {
    container="$1"
    # `-x` matches the exact process name (comm), not `-f` (full
    # command line): verified live that `pgrep -f kwin_wayland` also
    # matches the `dbus-run-session -- kwin_wayland ...` wrapper
    # process (run_compositor.sh backgrounds it, WL-DISPLAY fatia C's
    # own fix - PID 1 is a separate supervisor now, not this wrapper,
    # see run_compositor.sh's own header comment), whose command line
    # merely MENTIONS kwin_wayland as an argument. Trusting "the first
    # PID this container's own pgrep reports" is only safe because
    # assert_full_hostconfig_matches_baseline already proved PidMode is
    # not "host" - main() calls it first and exits before reaching here
    # otherwise (FURO 2).
    docker exec "$container" pgrep -x kwin_wayland | head -n 1
}

# WL-ACK-SMOKE-BLUNT A3b (docs/plano-w7c-adendo-revalidacao.md SS3.A):
# a cadeia agora tem DOIS processos dentro do container, nao um so' -
# o rele (run_compositor.sh's own start_relay(), binario "wire_relay"
# no Containerfile) escuta no nome EXTERNO que os fixtures usam, e o
# KWin passa a escutar so' no nome INTERNO
# ("$socket_name-upstream", run_compositor.sh's own
# internal_socket_name() - duplicado aqui de proposito, os dois
# scripts rodam em processos/maquinas de execucao diferentes, GODS_
# LAWS.md L-17 "gemeo": qualquer mudanca no sufixo tem de mexer nos
# dois). "Isolamento provado" so' pode dizer isso de verdade quando os
# DOIS PIDs, e os DOIS soquetes, forem encontrados dentro do
# container - um relatorio que so' visse o KWin estaria provando
# metade da cadeia (cliente, rele, KWin) e chamando de inteira.
relay_pid_in_container() {
    container="$1"
    # Mesmo raciocinio de `-x` que compositor_pid_in_container() ja
    # documenta acima: nome exato do processo, nunca `-f`.
    docker exec "$container" pgrep -x wire_relay | head -n 1
}

# Empty ss/lsof output must fail loudly, never be read as "nothing
# forbidden was found, so it passed" - it could just as easily mean
# the command itself did not run.
command_output_or_fail() {
    label="$1"
    shift
    output="$("$@" 2>&1)" || fail "$label falhou: $output"
    [ -n "$output" ] || fail "$label nao retornou nada (varredura vazia disfarcada de OK)"
    printf '%s' "$output"
}

# WL-ACK-SMOKE-BLUNT A3b: o nome INTERNO do KWin ("$socket_name-
# upstream") CONTEM o nome externo como prefixo - um grep sem ancora
# bate nos dois, e mascararia um container onde so' o KWin subiu e o
# rele nunca chegou a escutar no nome externo (o furo que esta fatia
# existe para fechar). O whitespace logo apos o nome, sempre presente
# no formato de coluna do `ss` antes do campo de porta, e' a ancora: a
# linha do socket interno tem "-upstream" logo em seguida, nunca
# espaco, entao ela nunca casa aqui.
assert_internal_socket_present() {
    ss_output="$1"
    socket_name="$2"
    printf '%s\n' "$ss_output" | grep -qE "${socket_name}[[:space:]]" \
        || fail "socket EXTERNO esperado (do rele) nao apareceu em ss -xap: $socket_name"
}

# O par do check acima, do OUTRO lado da cadeia: sem isto, um rele que
# nunca conseguiu falar com um KWin de verdade (upstream morto ou
# nunca subiu) ainda passaria, porque nada aqui teria checado a
# METADE de cima da cadeia - so' a metade que fala com o cliente.
assert_internal_upstream_socket_present() {
    ss_output="$1"
    external_socket_name="$2"
    upstream_socket_name="${external_socket_name}-upstream"
    printf '%s\n' "$ss_output" | grep -qE "${upstream_socket_name}[[:space:]]" \
        || fail "socket INTERNO esperado (do KWin, run_compositor.sh internal_socket_name()) nao apareceu em ss -xap: $upstream_socket_name"
}

assert_output_has_no_forbidden_pattern() {
    label="$1"
    output="$2"
    for pattern in $FORBIDDEN_PATH_PATTERNS; do
        printf '%s\n' "$output" | grep -q "$pattern" \
            && fail "$label mostra um caminho proibido (padrao '$pattern')"
    done
    return 0
}

assert_process_isolated() {
    container="$1"
    label="$2"
    pid="$3"
    output="$(command_output_or_fail "lsof -p $pid ($label)" docker exec "$container" lsof -p "$pid")"
    assert_output_has_no_forbidden_pattern "lsof -p $pid ($label)" "$output"
}

assert_only_internal_socket() {
    container="$1"
    socket_name="$2"

    kwin_pid="$(compositor_pid_in_container "$container")"
    [ -n "$kwin_pid" ] || fail "kwin_wayland nao encontrado dentro de '$container' (varredura vazia)"

    relay_pid="$(relay_pid_in_container "$container")"
    [ -n "$relay_pid" ] || fail "wire_relay nao encontrado dentro de '$container' (varredura vazia) - GODS_LAWS.md GL-09/WL-ACK-SMOKE-BLUNT A3b: a cadeia inteira (cliente, rele, KWin) tem de estar dentro do container"

    # `-a` is load-bearing here, verified against the real container
    # (not assumed): plain `ss -xp` only lists ESTABLISHED unix
    # sockets, and the wayland listening socket this whole check
    # exists to find is in LISTEN state - without `-a` it never shows
    # up, and the "internal socket present" assertion below would
    # have failed even on a perfectly isolated container.
    ss_output="$(command_output_or_fail "ss -xap" docker exec "$container" ss -xap)"
    assert_internal_socket_present "$ss_output" "$socket_name"
    assert_internal_upstream_socket_present "$ss_output" "$socket_name"
    assert_output_has_no_forbidden_pattern "ss -xap" "$ss_output"

    assert_process_isolated "$container" "kwin_wayland" "$kwin_pid"
    assert_process_isolated "$container" "wire_relay" "$relay_pid"

    echo "check_isolation.sh: ss/lsof ok (kwin pid $kwin_pid, rele pid $relay_pid; sockets interno '${socket_name}-upstream' e externo '$socket_name' confirmados)"
}

main() {
    require_args "$@"
    container="$1"
    socket_name="$2"
    # The variant is resolved BEFORE any docker call: an unknown name is refused by name, and the baseline file of
    # the run is fixed here (G1b, D-W8-266).
    variant="$(variant_of_args "$@")"
    baseline_file="$(baseline_file_for_variant "$variant")"
    echo "check_isolation.sh: variante de placa '$variant' (baseline: $(basename "$baseline_file"))"

    # Metadata checks only (docker inspect, never docker exec) go
    # first and in full, on purpose: every one of them has to pass
    # before this script ever runs a command INSIDE the container.
    # `raw` is fetched once and shared by the three checks below so
    # they all read the same snapshot.
    raw="$(raw_host_config "$container")"
    assert_hostconfig_key_count_matches_baseline "$container" "$baseline_file"
    assert_cpu_masked_path_count_matches_host "$raw"
    assert_full_hostconfig_matches_baseline "$container" "$raw" "$baseline_file"

    assert_only_internal_socket "$container" "$socket_name"

    echo "check_isolation.sh: isolamento provado para '$container' (GODS_LAWS.md GL-09)"
}

# --selftest (D-W8-274): the only argument this script takes besides the two of the real check. The controls live
# beside it (D-W8-137), load with `.`, and never touch docker, a container or a socket.
if [ "$#" -eq 1 ] && [ "$1" = "--selftest" ]; then
    # shellcheck source=check_isolation_selftest.sh
    . "$BASELINE_DIR/check_isolation_selftest.sh"
    selftest_main
else
    main "$@"
fi
