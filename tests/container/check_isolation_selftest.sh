#!/usr/bin/env sh
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# check_isolation_selftest.sh - the controls of check_isolation.sh's HostConfig normalization (hostconfig_json.sh),
# loaded once with `.` by that script's own --selftest (D-W8-274; D-W8-137: a driver's controls live beside it,
# never inside it). No container, no docker, no socket: every input is derived by TEXT from
# hostconfig_baseline.txt. The poisoned variants are fixtures in text, never a real mount: mounting the host's
# XDG_RUNTIME_DIR, wayland-0 or /dev/uinput into a container is forbidden even when the container never starts
# (GODS_LAWS.md GL-09, regra 2). It has no main and no dispatch of its own; $0 is still check_isolation.sh.
#
# The gold values below were measured BEFORE the split, with the pre-split functions of check_isolation.sh at
# HEAD 164c15fe (ouro, D-W8-274): the normalized text of each input hashed with md5sum. A control that compares
# against them proves the split changed no byte.

SELFTEST_CHECKS=0

# -- inputs: the baseline data line, six variants of it, and the ConsoleSize plant ----------------------------------

# (a): the baseline line as it is.
hc_variant_a() {
    printf '%s' "$1"
}

# (b): one device smuggled into HostConfig.Devices (the /dev/uinput shape of FURO 1).
hc_variant_b() {
    printf '%s' "$1" | sed 's#"Devices":\[\]#"Devices":[{"PathOnHost":"/dev/uinput","PathInContainer":"/dev/uinput","CgroupPermissions":"rwm"}]#'
}

# (c): PidMode host.
hc_variant_c() {
    printf '%s' "$1" | sed 's#"PidMode":""#"PidMode":"host"#'
}

# (d): a bind of the host's XDG_RUNTIME_DIR, as TEXT only (never mounted).
hc_variant_d() {
    printf '%s' "$1" | sed 's#"Binds":null#"Binds":["/run/user/1000:/run/user/1000"]#'
}

# (e): MaskedPaths emptied (the --security-opt systempaths=unconfined shape).
hc_variant_e() {
    printf '%s' "$1" | sed -E 's#"MaskedPaths":\[[^]]*\]#"MaskedPaths":[]#'
}

# (f): the elements of CapAdd and MaskedPaths in reverse order (the ORDER-DRIFT shape). CapAdd has one element,
# so only MaskedPaths really moves; the reversal of CapAdd is a no-op kept so the variant states its intent.
hc_variant_f() {
    hc_reverse_array "$(hc_reverse_array "$1" CapAdd)" MaskedPaths
}

# hc_reverse_array <text> <key>: reverses the elements of the flat array "<key>":[...] in plain text.
hc_reverse_array() {
    printf '%s' "$1" | awk -v key="$2" '
        {
            s = $0
            pre = "\"" key "\":["
            p = index(s, pre)
            if (p == 0) { printf "%s", s; exit }
            start = p + length(pre)
            rest = substr(s, start)
            q = index(rest, "]")
            n = split(substr(rest, 1, q - 1), parts, ",")
            rev = ""
            for (i = n; i >= 1; i--) rev = rev (i < n ? "," : "") parts[i]
            printf "%s", substr(s, 1, start - 1) rev substr(rest, q)
        }'
}

# The ConsoleSize plant: the live capture carries real numbers where the baseline carries "NORMALIZED".
hc_variant_a_console_planted() {
    printf '%s' "$1" | sed 's#"ConsoleSize":"NORMALIZED"#"ConsoleSize":[24,80]#'
}

# The variant names, in the order the controls use them.
HC_VARIANT_NAMES="hc_variant_a hc_variant_b hc_variant_c hc_variant_d hc_variant_e hc_variant_f hc_variant_a_console_planted"

# -- controls ----------------------------------------------------------------------------------------------------

# run_control <control>: runs one control in a SUBSHELL, so a variable or a stub it leaves behind dies with it.
run_control() {
    ( "$@" )
}

selftest_check() {
    SELFTEST_CHECKS=$((SELFTEST_CHECKS + 1))
    if ! run_control "$@"; then
        echo "selftest: controle $SELFTEST_CHECKS FALHOU: $*" >&2
        exit 1
    fi
}

# golden_matches <variant> <md5 of the gold>: the normalized text of the variant hashes to the gold.
golden_matches() {
    line="$(read_baseline_or_fail "$(baseline_file_for_variant ci)")"
    got="$(normalize_host_config "$("$1" "$line")" | md5sum | cut -d' ' -f1)"
    [ "$got" = "$2" ] || { echo "ouro $1: md5 $got, esperado $2" >&2; return 1; }
}

selftest_golden_a() {
    golden_matches hc_variant_a 4a11a53c59e2f59e694963385e0743df
}

selftest_golden_b() {
    golden_matches hc_variant_b 57f7c8d5963b5ce24d00f0262ba94c09
}

selftest_golden_c() {
    golden_matches hc_variant_c 6003674c9009fd4b3ffd9ddc7aca31bb
}

selftest_golden_d() {
    golden_matches hc_variant_d 1a4ef7e438d7b64013a174d874c50914
}

selftest_golden_e() {
    golden_matches hc_variant_e 9bf929f73f24be0ced39307e493e6930
}

selftest_golden_f() {
    golden_matches hc_variant_f 4a11a53c59e2f59e694963385e0743df
}

# MJ3: a live ConsoleSize must be normalized to the same gold as the baseline's "NORMALIZED".
selftest_console_planted_is_golden_a() {
    golden_matches hc_variant_a_console_planted 4a11a53c59e2f59e694963385e0743df
}

# Normalizing twice gives the same text as once, for every variant.
selftest_normalize_is_idempotent() {
    line="$(read_baseline_or_fail "$(baseline_file_for_variant ci)")"
    for v in $HC_VARIANT_NAMES; do
        once="$(normalize_host_config "$("$v" "$line")")"
        twice="$(normalize_host_config "$once")"
        [ "$once" = "$twice" ] || { echo "nao idempotente: $v" >&2; return 1; }
    done
}

# MJ1: the order of the elements does not change the result, and the reversed input really is different.
selftest_array_order_is_irrelevant() {
    line="$(read_baseline_or_fail "$(baseline_file_for_variant ci)")"
    straight="$(hc_variant_a "$line")"
    reversed="$(hc_variant_f "$line")"
    [ "$reversed" != "$straight" ] || { echo "controle de ordem sem efeito: a entrada invertida e igual a original" >&2; return 1; }
    [ "$(normalize_host_config "$reversed")" = "$(normalize_host_config "$straight")" ] \
        || { echo "ordem dos elementos mudou o resultado" >&2; return 1; }
}

# The four poisoned variants must NOT normalize to the gold: the normalizer may not hide an attack.
selftest_poisoned_entries_differ_from_golden() {
    line="$(read_baseline_or_fail "$(baseline_file_for_variant ci)")"
    gold="$(normalize_host_config "$(hc_variant_a "$line")")"
    for v in hc_variant_b hc_variant_c hc_variant_d hc_variant_e; do
        got="$(normalize_host_config "$("$v" "$line")")"
        [ "$got" != "$gold" ] || { echo "envenenada $v normalizou igual ao ouro (normalizacao cega)" >&2; return 1; }
    done
}

# ISO-NULL-QUOTE: a null inside a JSON string is content and stays; a bare null after a colon becomes [], also
# after a string that holds an escaped quote and a brace.
selftest_null_inside_string_is_kept() {
    input='{"Binds":["a:null,b"],"VolumesFrom":null,"Env":["x\"y:null}z"]}'
    expected='{"Binds":["a:null,b"],"VolumesFrom":[],"Env":["x\"y:null}z"]}'
    got="$(normalize_host_config "$input")"
    [ "$got" = "$expected" ] || { echo "null dentro de string reescrito: $got" >&2; return 1; }
}

# -- QA-COMPOSED-PATH G1b (D-W8-266): variantes por placa -------------------------------------------------------------
# The variant picks the baseline FILE; the comparison is the same whole-block compare as the CI's. Only
# assert_full_hostconfig_matches_baseline is called here (never the thermal_throttle count: it compares against the
# host, and these fixtures carry no such entries). The integrated capture is the baseline's own data line, the
# text the live `docker create` produced after the placeholders.

# hc_compare <variante> <texto>: the whole-block compare against the variant's baseline, in a subshell (its fail
# exits), output silenced. A name that does not map fails here too, so a refusal control never passes on a typo.
hc_compare() {
    file="$(baseline_file_for_variant "$1")" || return 1
    ( assert_full_hostconfig_matches_baseline selftest "$2" "$file" ) >/dev/null 2>&1
}

hc_must_accept() {
    hc_compare "$1" "$2" || { echo "variante $1 reprovou o que devia passar" >&2; return 1; }
}

hc_must_refuse() {
    if hc_compare "$1" "$2"; then echo "variante $1 aceitou o que devia reprovar" >&2; return 1; fi
}

integrated_line() {
    read_baseline_or_fail "$(baseline_file_for_variant gpu_integrated)"
}

# The argv rule: two arguments mean the CI default, three mean the variant. require_args accepts both shapes.
selftest_require_args_accepts_two_and_three() {
    ( require_args a b ) >/dev/null 2>&1 || { echo "require_args recusou dois argumentos" >&2; return 1; }
    ( require_args a b c ) >/dev/null 2>&1 || { echo "require_args recusou tres argumentos" >&2; return 1; }
    if ( require_args a ) >/dev/null 2>&1; then echo "require_args aceitou um argumento" >&2; return 1; fi
}

selftest_variant_defaults_to_ci() {
    [ "$(variant_of_args c s)" = ci ] || { echo "sem 3o argumento a variante nao e ci" >&2; return 1; }
}

selftest_variant_takes_the_third_argument() {
    [ "$(variant_of_args c s gpu_integrated)" = gpu_integrated ] || { echo "o 3o argumento nao virou a variante" >&2; return 1; }
}

# Each name reads its OWN file. A mutant that sends every name to the CI file breaks here, not only in the compare.
selftest_variant_map_names_its_own_file() {
    [ "$(baseline_file_for_variant ci)" = "$BASELINE_DIR/hostconfig_baseline.txt" ] || return 1
    [ "$(baseline_file_for_variant ci_udmabuf)" = "$BASELINE_DIR/hostconfig_baseline_ci_udmabuf.txt" ] || return 1
    [ "$(baseline_file_for_variant gpu_integrated)" = "$BASELINE_DIR/hostconfig_baseline_gpu_integrated.txt" ] || return 1
    [ "$(baseline_file_for_variant gpu_integrated_photo)" = \
        "$BASELINE_DIR/hostconfig_baseline_gpu_integrated_photo.txt" ] || return 1
    [ "$(baseline_file_for_variant gpu_geforce)" = "$BASELINE_DIR/hostconfig_baseline_gpu_geforce.txt" ] || return 1
}

# Refused BY NAME. A bare failure is not enough: an open list also fails (for want of a file), so the message must
# name the variant.
selftest_unknown_variant_fails_by_name() {
    out="$( (baseline_file_for_variant xyz) 2>&1 )" && { echo "variante xyz aceita" >&2; return 1; }
    printf '%s' "$out" | grep -q "variante desconhecida 'xyz'" \
        || { echo "xyz reprovou sem o nome da variante: $out" >&2; return 1; }
}

selftest_integrated_capture_passes_its_baseline() {
    hc_must_accept gpu_integrated "$(integrated_line)"
}

selftest_integrated_capture_under_ci_is_refused() {
    hc_must_refuse ci "$(integrated_line)"
}

# The GeForce node in place of the integrated one: a different device, same shape.
selftest_renderd129_in_integrated_is_refused() {
    hc_must_refuse gpu_integrated "$(integrated_line | sed 's#/dev/dri/renderD128#/dev/dri/renderD129#g')"
}

# The integrated node plus one extra node (the /dev/uinput shape of FURO 1): one more device, refused.
selftest_renderd128_plus_uinput_is_refused() {
    hc_must_refuse gpu_integrated "$(integrated_line | sed 's#"Devices":\[{#"Devices":[{"PathOnHost":"/dev/uinput","PathInContainer":"/dev/uinput","CgroupPermissions":"rwm"},{#')"
}

# The host's XDG_RUNTIME_DIR as a bind, as TEXT only (never mounted; GODS_LAWS.md GL-09 rule 2).
selftest_run_user_bind_is_refused() {
    hc_must_refuse gpu_integrated "$(integrated_line | sed 's#"Binds":null#"Binds":["/run/user/1000:/run/user/1000"]#')"
}

# -- QA-COMPOSED-PATH G2-fix1 (D-W8-F18): the photo variant is gpu_integrated plus --pids-limit 256 -----------------
photo_line() {
    read_baseline_or_fail "$(baseline_file_for_variant gpu_integrated_photo)"
}

selftest_photo_capture_passes_its_baseline() {
    hc_must_accept gpu_integrated_photo "$(photo_line)"
}

# The photo container under the plain integrated variant: the ceiling of processes is a difference, refused.
selftest_photo_capture_under_integrated_is_refused() {
    hc_must_refuse gpu_integrated "$(photo_line)"
}

# Without the ceiling, the photo variant refuses: the 256 is part of what it proves.
selftest_integrated_capture_under_photo_is_refused() {
    hc_must_refuse gpu_integrated_photo "$(integrated_line)"
}

selftest_photo_other_pids_limit_is_refused() {
    hc_must_refuse gpu_integrated_photo "$(photo_line | sed 's#"PidsLimit":256#"PidsLimit":4096#')"
}

selftest_photo_renderd129_is_refused() {
    hc_must_refuse gpu_integrated_photo "$(photo_line | sed 's#/dev/dri/renderD128#/dev/dri/renderD129#g')"
}

# The host's XDG_RUNTIME_DIR as a bind, as TEXT only (never mounted; GODS_LAWS.md GL-09 rule 2).
selftest_photo_run_user_bind_is_refused() {
    hc_must_refuse gpu_integrated_photo "$(photo_line | sed 's#"Binds":null#"Binds":["/run/user/1000:/run/user/1000"]#')"
}

# -- QA-COMPOSED-PHOTOS G4a: the variant gpu_geforce is the GeForce photo container ---------------------------------
# Its baseline names the NVIDIA render node, the three /dev/nvidia* nodes, the read-only driver library binds and
# label=disable. Every case reads the line FIRST and fails when it cannot: a refusal must never pass on an empty
# line because the baseline is missing. Every swap must change the line, or the case fails (a swap that missed
# would leave a refusal control passing on the accepted line).
geforce_line() {
    read_baseline_or_fail "$(baseline_file_for_variant gpu_geforce)"
}

# geforce_swap <sed -E program>: the variant's line with one swap, as TEXT only (never a real mount or device).
geforce_swap() {
    line="$(geforce_line)" || return 1
    swapped="$(printf '%s' "$line" | sed -E "$1")"
    [ "$swapped" != "$line" ] || { echo "a troca '$1' nao mudou a linha" >&2; return 1; }
    printf '%s' "$swapped"
}

selftest_geforce_capture_passes_its_baseline() {
    line="$(geforce_line)" || return 1
    hc_must_accept gpu_geforce "$line"
}

# The next driver: every masked library version becomes another one, and the line still passes.
selftest_geforce_other_driver_version_passes() {
    line="$(geforce_swap 's#\.so\.VERSAO:#.so.999.1.2:#g')" || return 1
    hc_must_accept gpu_geforce "$line"
}

selftest_geforce_extra_library_is_refused() {
    line="$(geforce_swap 's#"Binds":\[#"Binds":["/usr/lib64/libcuda.so.VERSAO:/usr/lib64/libcuda.so.VERSAO:ro",#')" || return 1
    hc_must_refuse gpu_geforce "$line"
}

selftest_geforce_writable_library_is_refused() {
    line="$(geforce_swap 's#:ro"#:rw"#')" || return 1
    hc_must_refuse gpu_geforce "$line"
}

selftest_geforce_extra_node_is_refused() {
    line="$(geforce_swap 's#"Devices":\[\{#"Devices":[{"PathOnHost":"/dev/nvidia-uvm","PathInContainer":"/dev/nvidia-uvm","CgroupPermissions":"rwm"},{#')" || return 1
    hc_must_refuse gpu_geforce "$line"
}

selftest_geforce_other_card_node_is_refused() {
    line="$(geforce_swap 's#/dev/dri/renderD129#/dev/dri/renderD128#g')" || return 1
    hc_must_refuse gpu_geforce "$line"
}

# The host's XDG_RUNTIME_DIR as a bind, as TEXT only (never mounted; GODS_LAWS.md GL-09 rule 2).
selftest_geforce_run_user_bind_is_refused() {
    line="$(geforce_swap 's#"Binds":\[#"Binds":["/run/user/1000:/run/user/1000",#')" || return 1
    hc_must_refuse gpu_geforce "$line"
}

selftest_geforce_capture_under_integrated_photo_is_refused() {
    line="$(geforce_line)" || return 1
    hc_must_refuse gpu_integrated_photo "$line"
}

# The version mask is narrow: a soname, a path outside /usr/lib64 and the rest of the text keep every byte, and a
# second pass changes nothing.
selftest_version_mask_is_narrow() {
    raw='{"Binds":["/usr/lib64/libA.so.1:/usr/lib64/libA.so.1:ro","/opt/libB.so.1.2.3:/opt/libB.so.1.2.3:ro","/usr/lib64/libC.so.620.70.06:/usr/lib64/libC.so.0:ro"]}'
    once="$(normalize_host_config "$raw")"
    case "$once" in *'"/usr/lib64/libA.so.1:/usr/lib64/libA.so.1:ro"'*) ;; *) return 1 ;; esac
    case "$once" in *'"/opt/libB.so.1.2.3:/opt/libB.so.1.2.3:ro"'*) ;; *) return 1 ;; esac
    case "$once" in *'"/usr/lib64/libC.so.VERSAO:/usr/lib64/libC.so.0:ro"'*) ;; *) return 1 ;; esac
    [ "$(normalize_host_config "$once")" = "$once" ] || return 1
}

# -- KWIN-68-SEM-PLACA: the variant ci_udmabuf is ci plus EXACTLY /dev/udmabuf with "rw" -----------------------------
# The exclusion this variant protects: one device goes in and no other does. Every poisoned line below is the
# variant's own line with the Devices value swapped, as TEXT (GODS_LAWS.md GL-09: /dev/uinput and /dev/dri are never
# passed to a real container on this machine, not even one that never starts). A swap that changed nothing would
# leave the line accepted, so a refusal control cannot pass on a swap that missed.
udmabuf_line() {
    read_baseline_or_fail "$(baseline_file_for_variant ci_udmabuf)"
}

# udmabuf_line_with_devices <the new value of "Devices">: the variant's line with another Devices value.
udmabuf_line_with_devices() {
    udmabuf_line | sed -E "s#\"Devices\":\\[[^]]*\\]#\"Devices\":$1#"
}

selftest_udmabuf_capture_passes_its_baseline() {
    hc_must_accept ci_udmabuf "$(udmabuf_line)"
}

# The permanent refusal: with no variant named, the accepted device is refused like any other.
selftest_udmabuf_capture_under_ci_is_refused() {
    hc_must_refuse ci "$(udmabuf_line)"
}

# No device at all is not this variant either: it accepts exactly one text.
selftest_ci_capture_under_udmabuf_is_refused() {
    hc_must_refuse ci_udmabuf "$(read_baseline_or_fail "$(baseline_file_for_variant ci)")"
}

# The two baselines differ in Devices and in nothing else: the ci line with the one device is the variant's line.
selftest_udmabuf_differs_from_ci_only_in_devices() {
    ci_line="$(read_baseline_or_fail "$(baseline_file_for_variant ci)")"
    with_device="$(printf '%s' "$ci_line" | sed 's#"Devices":\[\]#"Devices":[{"PathOnHost":"/dev/udmabuf","PathInContainer":"/dev/udmabuf","CgroupPermissions":"rw"}]#')"
    [ "$with_device" != "$ci_line" ] || { echo "a troca de Devices nao teve efeito na linha do ci" >&2; return 1; }
    [ "$(normalize_host_config "$with_device")" = "$(normalize_host_config "$(udmabuf_line)")" ] \
        || { echo "a linha de base ci_udmabuf difere da do ci em mais do que Devices" >&2; return 1; }
}

# /dev/uinput in place of the accepted device (the shape of FURO 1).
selftest_uinput_in_place_of_udmabuf_is_refused() {
    hc_must_refuse ci_udmabuf "$(udmabuf_line_with_devices '[{"PathOnHost":"/dev/uinput","PathInContainer":"/dev/uinput","CgroupPermissions":"rw"}]')"
}

# The accepted device plus /dev/uinput beside it: one more device, refused.
selftest_udmabuf_plus_uinput_is_refused() {
    hc_must_refuse ci_udmabuf "$(udmabuf_line_with_devices '[{"PathOnHost":"/dev/udmabuf","PathInContainer":"/dev/udmabuf","CgroupPermissions":"rw"},{"PathOnHost":"/dev/uinput","PathInContainer":"/dev/uinput","CgroupPermissions":"rw"}]')"
}

# The accepted device plus a GPU node beside it (/dev/dri, CLAUDE.md "Isolamento" rule 4).
selftest_udmabuf_plus_renderd128_is_refused() {
    hc_must_refuse ci_udmabuf "$(udmabuf_line_with_devices '[{"PathOnHost":"/dev/udmabuf","PathInContainer":"/dev/udmabuf","CgroupPermissions":"rw"},{"PathOnHost":"/dev/dri/renderD128","PathInContainer":"/dev/dri/renderD128","CgroupPermissions":"rw"}]')"
}

# A GPU node in place of the accepted device: the integrated capture is another variant, never this one.
selftest_integrated_capture_under_udmabuf_is_refused() {
    hc_must_refuse ci_udmabuf "$(integrated_line)"
}

# The same device with mknod: what the default spelling `--device /dev/udmabuf` gives.
selftest_udmabuf_with_mknod_is_refused() {
    hc_must_refuse ci_udmabuf "$(udmabuf_line | sed 's#"CgroupPermissions":"rw"#"CgroupPermissions":"rwm"#')"
}

# Another host device wearing the accepted name inside the container: the path on the HOST is compared too.
selftest_uinput_disguised_as_udmabuf_is_refused() {
    hc_must_refuse ci_udmabuf "$(udmabuf_line | sed 's#"PathOnHost":"/dev/udmabuf"#"PathOnHost":"/dev/uinput"#')"
}

# The host's XDG_RUNTIME_DIR as a bind, as TEXT only (never mounted; GODS_LAWS.md GL-09 rule 2).
selftest_udmabuf_run_user_bind_is_refused() {
    hc_must_refuse ci_udmabuf "$(udmabuf_line | sed 's#"Binds":null#"Binds":["/run/user/1000:/run/user/1000"]#')"
}

# The version printed with a match is the one the baseline's own header names; the CI file names none.
selftest_docker_version_comes_from_the_baseline() {
    [ "$(baseline_docker_version "$(baseline_file_for_variant gpu_integrated)")" = 29.7.2 ] || return 1
    [ "$(baseline_docker_version "$(baseline_file_for_variant ci_udmabuf)")" = 29.9.2 ] || return 1
    [ "$(baseline_docker_version "$(baseline_file_for_variant ci)")" = "$BASELINE_DOCKER_VERSION" ] || return 1
}

# The count line names the version of the baseline it is compared against (G3a, R-2); the CI line stays byte for byte.
selftest_key_count_message_names_the_version_of_its_baseline() {
    case "$(key_count_message 63 "$(baseline_file_for_variant gpu_integrated_photo)")" in
        *"medido com Docker 29.8.2)") ;;
        *) return 1 ;;
    esac
    [ "$(key_count_message 63 "$(baseline_file_for_variant ci)")" = \
        "check_isolation.sh: HostConfig tem 63 campo(s) de topo (baseline: 63, medido com Docker 29.7.2)" ] || return 1
    case "$(key_count_message 63 "$(baseline_file_for_variant ci_udmabuf)")" in
        *"medido com Docker 29.9.2)") ;;
        *) return 1 ;;
    esac
}

# Sem 3o argumento, a variante e ci, e a linha de base do CI passa contra o arquivo do CI.
selftest_ci_default_passes_its_baseline() {
    variant="$(variant_of_args c s)"
    line="$(read_baseline_or_fail "$(baseline_file_for_variant "$variant")")"
    hc_must_accept "$variant" "$line"
}

# A baseline that does not exist fails closed, never passes by omission (GODS_LAWS.md GL-40).
selftest_missing_baseline_fails_closed() {
    if ( read_baseline_or_fail "$BASELINE_DIR/hostconfig_baseline_inexistente.txt" ) >/dev/null 2>&1; then
        echo "baseline ausente passou" >&2; return 1
    fi
}

# -- ISOLATION-FULL-BASELINE-CALL-UNTESTED: main() itself must call the whole-block compare ----------------------------
# main_run <raw text> runs the REAL main() of check_isolation.sh on a text HostConfig. Only the steps that touch docker
# or the socket are stubbed (raw_host_config, the key count, the masked-path count, the socket check); the whole-block
# compare stays the real one unless a control stubs it on purpose. The stubs live in the subshell and die with it.
# The socket stub prints MAIN_REACHED: a run prints it only when every check before it passed. No docker, no socket.
main_run() {
    _mr_raw="$1"
    _mr_out="$( ( raw_host_config() { printf '%s' "$_mr_raw"; }
                  assert_hostconfig_key_count_matches_baseline() { :; }
                  assert_cpu_masked_path_count_matches_host() { :; }
                  assert_only_internal_socket() { echo MAIN_REACHED; }
                  main ctr sock ) 2>&1 )"
    _mr_rc=$?
}

# Control A (kills mutant M3, the call removed from main): main() refuses a HostConfig with a smuggled device.
selftest_main_refuses_a_poisoned_hostconfig() {
    line="$(read_baseline_or_fail "$(baseline_file_for_variant ci)")"
    poisoned="$(hc_variant_b "$line")"
    main_run "$poisoned"
    if [ "$_mr_rc" -eq 0 ]; then
        echo "main() aceitou HostConfig envenenado (rc 0): a comparacao completa nao e chamada" >&2
        return 1
    fi
    case "$_mr_out" in *MAIN_REACHED*) echo "main() chegou ao socket com HostConfig envenenado" >&2; return 1 ;; esac
}

# Control B: the call point of main() hands the RAW HostConfig and the ci baseline file to the whole-block compare.
# The compare is replaced by a recorder, so this proves the call and its arguments, not the compare itself (A does).
selftest_main_calls_the_full_compare_with_its_baseline() {
    line="$(read_baseline_or_fail "$(baseline_file_for_variant ci)")"
    ci_file="$(baseline_file_for_variant ci)"
    _mr_raw="$line"
    _mr_out="$( ( raw_host_config() { printf '%s' "$_mr_raw"; }
                  assert_hostconfig_key_count_matches_baseline() { :; }
                  assert_cpu_masked_path_count_matches_host() { :; }
                  assert_full_hostconfig_matches_baseline() { printf 'FULL_RAW=%s BASE=%s\n' "$2" "$3"; }
                  assert_only_internal_socket() { echo MAIN_REACHED; }
                  main ctr sock ) 2>&1 )"
    case "$_mr_out" in
        *"FULL_RAW=$line BASE=$ci_file"*) return 0 ;;
    esac
    echo "main() nao chamou a comparacao completa com o baseline ci: $_mr_out" >&2
    return 1
}

# Control C: with the real compare, main() accepts the measured baseline and reaches the end (rc 0, MAIN_REACHED).
selftest_main_passes_the_measured_baseline() {
    line="$(read_baseline_or_fail "$(baseline_file_for_variant ci)")"
    main_run "$line"
    if [ "$_mr_rc" -eq 0 ]; then
        case "$_mr_out" in *MAIN_REACHED*) return 0 ;; esac
    fi
    echo "main() reprovou o baseline medido (rc $_mr_rc): $_mr_out" >&2
    return 1
}

selftest_main() {
    selftest_check selftest_golden_a
    selftest_check selftest_golden_b
    selftest_check selftest_golden_c
    selftest_check selftest_golden_d
    selftest_check selftest_golden_e
    selftest_check selftest_golden_f
    selftest_check selftest_console_planted_is_golden_a
    selftest_check selftest_normalize_is_idempotent
    selftest_check selftest_array_order_is_irrelevant
    selftest_check selftest_poisoned_entries_differ_from_golden
    selftest_check selftest_null_inside_string_is_kept
    selftest_check selftest_require_args_accepts_two_and_three
    selftest_check selftest_variant_defaults_to_ci
    selftest_check selftest_variant_takes_the_third_argument
    selftest_check selftest_variant_map_names_its_own_file
    selftest_check selftest_unknown_variant_fails_by_name
    selftest_check selftest_integrated_capture_passes_its_baseline
    selftest_check selftest_integrated_capture_under_ci_is_refused
    selftest_check selftest_renderd129_in_integrated_is_refused
    selftest_check selftest_renderd128_plus_uinput_is_refused
    selftest_check selftest_run_user_bind_is_refused
    selftest_check selftest_photo_capture_passes_its_baseline
    selftest_check selftest_photo_capture_under_integrated_is_refused
    selftest_check selftest_integrated_capture_under_photo_is_refused
    selftest_check selftest_photo_other_pids_limit_is_refused
    selftest_check selftest_photo_renderd129_is_refused
    selftest_check selftest_photo_run_user_bind_is_refused
    selftest_check selftest_geforce_capture_passes_its_baseline
    selftest_check selftest_geforce_other_driver_version_passes
    selftest_check selftest_geforce_extra_library_is_refused
    selftest_check selftest_geforce_writable_library_is_refused
    selftest_check selftest_geforce_extra_node_is_refused
    selftest_check selftest_geforce_other_card_node_is_refused
    selftest_check selftest_geforce_run_user_bind_is_refused
    selftest_check selftest_geforce_capture_under_integrated_photo_is_refused
    selftest_check selftest_version_mask_is_narrow
    selftest_check selftest_udmabuf_capture_passes_its_baseline
    selftest_check selftest_udmabuf_capture_under_ci_is_refused
    selftest_check selftest_ci_capture_under_udmabuf_is_refused
    selftest_check selftest_udmabuf_differs_from_ci_only_in_devices
    selftest_check selftest_uinput_in_place_of_udmabuf_is_refused
    selftest_check selftest_udmabuf_plus_uinput_is_refused
    selftest_check selftest_udmabuf_plus_renderd128_is_refused
    selftest_check selftest_integrated_capture_under_udmabuf_is_refused
    selftest_check selftest_udmabuf_with_mknod_is_refused
    selftest_check selftest_uinput_disguised_as_udmabuf_is_refused
    selftest_check selftest_udmabuf_run_user_bind_is_refused
    selftest_check selftest_docker_version_comes_from_the_baseline
    selftest_check selftest_key_count_message_names_the_version_of_its_baseline
    selftest_check selftest_ci_default_passes_its_baseline
    selftest_check selftest_missing_baseline_fails_closed
    selftest_check selftest_main_refuses_a_poisoned_hostconfig
    selftest_check selftest_main_calls_the_full_compare_with_its_baseline
    selftest_check selftest_main_passes_the_measured_baseline
    echo "selftest: $SELFTEST_CHECKS controles OK"
}
