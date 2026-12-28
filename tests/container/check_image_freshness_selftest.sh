#!/usr/bin/env sh
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# check_image_freshness_selftest.sh - the controls of check_image_freshness.sh's text judges and readers, loaded once with
# `.` by that script's own --selftest (D-W8-137: a driver's controls live beside it, never inside it). No docker, no
# network, no image: every input is text written here. It has no main and no dispatch of its own; $0 is still
# check_image_freshness.sh.
#
# The three controls GODS_LAWS.md GL-40 asks of every gate are all here, for each judge: a good input passes, a bad
# one is refused, and an EMPTY one is refused too (an empty side is a broken measurement, never "nothing to compare").

FRESHNESS_SELFTEST_CHECKS=0

# -- inputs ------------------------------------------------------------------------------------------------------------

FRESH_STAMP="dbd860388c4de0dddced252866c8c11db0710b0ed8a0a5f003f0e9e62d223d2b"
FRESH_RELEASE="45"
FRESH_KWIN="kwin-6.8.2-3.fc45.x86_64"
FRESH_BASE="fedora:latest@sha256:a7d72ba2745b100a3351087472e5ee7b2450af7cf331e7673007e3817612839c"

# An index of two architectures that agree on the release, in the shape `docker buildx imagetools inspect --raw` gives.
index_of_release() {
    printf '%s' "{\"manifests\":[{\"annotations\":{\"org.opencontainers.image.version\":\"$1\"},\"platform\":{\"architecture\":\"amd64\"}},{\"annotations\":{\"org.opencontainers.image.version\": \"$2\"},\"platform\":{\"architecture\":\"arm64\"}}]}"
}

# -- helpers -----------------------------------------------------------------------------------------------------------

# run_control <control>: runs one control in a SUBSHELL, so a variable it leaves behind and a fail() it reaches die
# with it.
run_control() {
    ( "$@" )
}

freshness_selftest_check() {
    FRESHNESS_SELFTEST_CHECKS=$((FRESHNESS_SELFTEST_CHECKS + 1))
    if ! run_control "$@"; then
        echo "selftest: controle $FRESHNESS_SELFTEST_CHECKS FALHOU: $*" >&2
        exit 1
    fi
}

# refused <judge> <arguments...>: the judge, silenced, has to return 1.
refused() {
    if ( "$@" ) >/dev/null 2>&1; then echo "o juiz aceitou o que devia reprovar: $*" >&2; return 1; fi
}

# accepted <judge> <arguments...>: the judge, silenced, has to return 0.
accepted() {
    ( "$@" ) >/dev/null 2>&1 || { echo "o juiz reprovou o que devia passar: $*" >&2; return 1; }
}

# -- controls: the stamp of the dnf layer ------------------------------------------------------------------------------

selftest_stamp_of_this_build_passes() {
    accepted judge_stamp "$FRESH_STAMP" "$FRESH_STAMP"
}

# The dnf layer of another lock: the stamp in the image is not the sha256 of the lock this wave passed.
selftest_stamp_of_another_lock_is_refused() {
    refused judge_stamp "e81a1a8926b8d77c9371e09314d19c2c08d5aaf47b3333683af6567a56f4b0d3" "$FRESH_STAMP"
}

# The caller passed no stamp: nothing was proved, even when the image carries none either.
selftest_empty_wanted_stamp_is_refused() {
    refused judge_stamp "" ""
}

# The image was built with no stamp at all (the default of the build argument).
selftest_image_without_stamp_is_refused() {
    refused judge_stamp "" "$FRESH_STAMP"
}

# -- controls: the base ------------------------------------------------------------------------------------------------

selftest_base_of_the_registry_passes() {
    accepted judge_base "$FRESH_RELEASE" "$FRESH_RELEASE" "$FRESH_BASE"
}

# The local tag of the base was behind the registry's: the shape measured on 11/11/2026.
selftest_base_behind_the_registry_is_refused() {
    refused judge_base "44" "$FRESH_RELEASE" "$FRESH_BASE"
}

selftest_empty_registry_release_is_refused() {
    refused judge_base "" "" "$FRESH_BASE"
}

# -- controls: the kwin package ----------------------------------------------------------------------------------------

selftest_installed_kwin_passes() {
    accepted judge_kwin "$FRESH_KWIN"
}

selftest_kwin_not_installed_is_refused() {
    refused judge_kwin "package kwin is not installed"
}

selftest_empty_kwin_answer_is_refused() {
    refused judge_kwin ""
}

# -- controls: the verdict ---------------------------------------------------------------------------------------------

# The count line says how many judges diverged, and it is printed also when none did (GODS_LAWS.md GL-40).
selftest_verdict_prints_the_count_and_passes_on_zero() {
    out="$( (verdict_line 3 0) 2>&1 )" || { echo "veredito reprovou com zero divergentes" >&2; return 1; }
    [ "$out" = "check_image_freshness.sh: 3 conferencia(s), 0 divergente(s)" ] \
        || { echo "linha de contagem diferente: $out" >&2; return 1; }
}

selftest_verdict_fails_on_one_diverged() {
    out="$( (verdict_line 3 1) 2>&1 )" && { echo "veredito passou com um divergente" >&2; return 1; }
    [ "$out" = "check_image_freshness.sh: 3 conferencia(s), 1 divergente(s)" ] \
        || { echo "linha de contagem diferente: $out" >&2; return 1; }
}

# -- controls: the registry index --------------------------------------------------------------------------------------

selftest_index_gives_the_one_release() {
    [ "$(registry_release_from_index "$(index_of_release 45 45)")" = "45" ] \
        || { echo "o indice de uma versao so nao deu essa versao" >&2; return 1; }
}

selftest_index_with_two_releases_is_refused() {
    if ( registry_release_from_index "$(index_of_release 45 44)" ) >/dev/null 2>&1; then
        echo "indice com duas versoes aceito" >&2; return 1
    fi
}

selftest_index_without_the_annotation_is_refused() {
    if ( registry_release_from_index '{"manifests":[{"platform":{"architecture":"amd64"}}]}' ) >/dev/null 2>&1; then
        echo "indice sem a anotacao aceito (varredura vazia)" >&2; return 1
    fi
}

# -- controls: the base reference of the Containerfile -----------------------------------------------------------------

selftest_base_reference_is_the_last_from() {
    text="$(printf '%s\n' "# FROM comentado:nao" "FROM fedora:1 AS builder" "RUN true" "FROM fedora:latest" "COPY a b")"
    [ "$(base_reference_from_containerfile "$text")" = "fedora:latest" ] \
        || { echo "a referencia da base nao e a do ultimo FROM" >&2; return 1; }
}

selftest_containerfile_without_from_is_refused() {
    if ( base_reference_from_containerfile "RUN true" ) >/dev/null 2>&1; then
        echo "Containerfile sem FROM aceito (varredura vazia)" >&2; return 1
    fi
}

# -- controls: the ceiling of the container that runs the image (PRECI-TETO, CONTAINER-LIMITE-REGRA) ---------------------

# Every `docker run` line of the script itself, outside comments, carries the ceiling of processes and memory that the
# test containers of the repository share (the values of tools/preci.sh and tests/tools/check_host_alerts.py). The
# script's own text is what is measured, never a copy of it. A line without the ceiling is named by file and number.
# ceiling_report: reads the text of a shell script on stdin and prints one line per launch of a container, `docker run`
# or `docker container run`, as "<first line> OK|FALTA <code>". A launch continued by a backslash at the end of a line is
# ONE launch, numbered by its first line. The code is the line without its comment: a '#' starts a comment only at the
# start of a word and outside quotes, so a ceiling written after the '#' of a comment does not count.
ceiling_report() {
    awk '
    function code_of(s,   i, c, q, out) {
        q = ""; out = ""
        for (i = 1; i <= length(s); i++) {
            c = substr(s, i, 1)
            if (q != "") { out = out c; if (c == q) q = ""; continue }
            if (c == "\"" || c == "\047") { q = c; out = out c; continue }
            if (c == "#" && (i == 1 || substr(s, i - 1, 1) ~ /[ \t]/)) break
            out = out c
        }
        return out
    }
    function report(first, text,   code, verdict) {
        code = code_of(text)
        if (code !~ /(^|[^A-Za-z0-9_-])docker[ \t]+(container[ \t]+)?run([ \t]|$)/) return
        verdict = "OK"
        if (code !~ /--pids-limit 128([ \t]|$)/ || code !~ /--memory 2147483648([ \t]|$)/ \
            || code !~ /--memory-swap 2147483648([ \t]|$)/) verdict = "FALTA"
        print first, verdict, code
    }
    BEGIN { buf = ""; cont = 0; start = 0 }
    {
        line = $0
        if (!cont) { start = NR; buf = "" }
        if (line ~ /\\[ \t]*$/) { sub(/\\[ \t]*$/, "", line); buf = buf line " "; cont = 1; next }
        buf = buf line; cont = 0
        report(start, buf)
    }
    END { if (cont) report(start, buf) }
    '
}

# ceiling_missing_in_text <text>: the report lines of the launches of <text> that lack the ceiling; empty when all have it.
ceiling_missing_in_text() {
    printf '%s\n' "$1" | ceiling_report | grep '^[0-9]* FALTA ' || true
}

# The script itself: every launch carries the ceiling, and a script with no launch at all is a broken scan.
selftest_launch_has_the_ceiling() {
    script="$HERE/check_image_freshness.sh"
    report="$(ceiling_report < "$script")"
    [ -n "$report" ] || { echo "nenhuma linha docker run em $script (varredura vazia)" >&2; return 1; }
    missing="$(printf '%s\n' "$report" | grep '^[0-9]* FALTA ' || true)"
    [ -z "$missing" ] || { printf '%s\n' "$missing" | sed "s|^|$script:|" >&2; \
        echo "docker run sem o teto (--pids-limit 128 --memory 2147483648 --memory-swap 2147483648)" >&2; return 1; }
}

# A ceiling written after the comment of the launch line is no ceiling: the line is refused, named by its number.
selftest_ceiling_in_a_trailing_comment_is_refused() {
    text='docker run --rm --pull never img "$x" || fail "falhou" # --pids-limit 128 --memory 2147483648 --memory-swap 2147483648'
    missing="$(ceiling_missing_in_text "$text")"
    case "$missing" in "1 FALTA "*) ;; *) echo "teto so no comentario do fim aceito: '$missing'" >&2; return 1 ;; esac
}

# A launch continued on the next line with the whole ceiling is accepted: the ceiling is read from the joined launch.
selftest_ceiling_on_a_continued_launch_is_accepted() {
    text="$(printf '%s\n' 'docker run --rm --pull never \' '    --pids-limit 128 --memory 2147483648 --memory-swap 2147483648 img')"
    report="$(printf '%s\n' "$text" | ceiling_report)"
    case "$report" in "1 OK "*) ;; *) echo "continuacao legitima reprovada: '$report'" >&2; return 1 ;; esac
}

# A continued launch without the ceiling is refused, numbered by the FIRST line of the launch.
selftest_continuation_without_the_ceiling_is_refused() {
    text="$(printf '%s\n' 'x=1' 'docker run --rm \' '    --entrypoint cat img')"
    missing="$(ceiling_missing_in_text "$text")"
    case "$missing" in "2 FALTA "*) ;; *) echo "continuacao sem teto aceita ou numerada errado: '$missing'" >&2; return 1 ;; esac
}

# `docker container run` is a launch too: without the ceiling it is refused.
selftest_container_run_without_the_ceiling_is_refused() {
    missing="$(ceiling_missing_in_text 'docker container run --rm img')"
    case "$missing" in "1 FALTA "*) ;; *) echo "docker container run sem teto aceito: '$missing'" >&2; return 1 ;; esac
}

# A '#' inside quotes is code: the ceiling after it still counts, and the launch is accepted.
selftest_hash_inside_quotes_is_code_not_comment() {
    text='docker run --pids-limit 128 --memory 2147483648 --memory-swap 2147483648 --entrypoint "#" img'
    report="$(printf '%s\n' "$text" | ceiling_report)"
    case "$report" in "1 OK "*) ;; *) echo "'#' entre aspas tratado como comentario: '$report'" >&2; return 1 ;; esac
}

# -- controls: the stderr of the container command (a warning of the host never changes the value judged) -----------

# A docker that warns on stderr (the --memory-swap of a host without the swap controller) and answers the value on
# stdout: the value judged is the stdout alone.
selftest_docker_warning_does_not_change_the_value() {
    docker() { echo "WARNING: memory swap limit discarded" >&2; echo "45"; }
    value="$(image_output_or_fail img "leitura" cat /etc/os-release)" \
        || { echo "um aviso do docker derrubou a leitura" >&2; return 1; }
    [ "$value" = "45" ] || { echo "o aviso do docker entrou no valor julgado: '$value'" >&2; return 1; }
}

# A docker that fails: the call is refused, and the stderr of docker is in the message.
selftest_docker_failure_shows_its_stderr() {
    docker() { echo "Error: no such image" >&2; return 1; }
    msg="$(image_output_or_fail img "leitura" cat /etc/os-release 2>&1)" \
        && { echo "falha do docker aceita" >&2; return 1; }
    case "$msg" in *"Error: no such image"*) ;; *) echo "o stderr do docker sumiu: '$msg'" >&2; return 1 ;; esac
}

# -- controls: the ceiling of the container that reads the image -------------------------------------------------------

# The run that reads the image has the house ceiling of processes and memory (L-11 global, itens 4 e 5; the values of
# tests/tools/check_host_alerts.py): a container without it can take the host's process table. docker is replaced by
# a stub that prints its arguments, so the control reads what the real run would be started with, and starts nothing.
selftest_docker_run_has_the_house_ceiling() {
    # shellcheck disable=SC2329  # invoked by image_output_or_fail, which runs docker by name
    docker() { printf '%s ' "$@"; }
    out="$(image_output_or_fail "glintfx-probe:1" "leitura de teste" cat /etc/probe)" \
        || { echo "a leitura de teste falhou com o docker substituto" >&2; return 1; }
    case " $out " in *" --pids-limit 128 "*) ;; *)
        echo "docker run sem --pids-limit 128: $out" >&2; return 1 ;; esac
    case " $out " in *" --memory 2147483648 "*) ;; *)
        echo "docker run sem --memory 2147483648: $out" >&2; return 1 ;; esac
    case " $out " in *" --memory-swap 2147483648 "*) ;; *)
        echo "docker run sem --memory-swap 2147483648: $out" >&2; return 1 ;; esac
}

selftest_main() {
    freshness_selftest_check selftest_stamp_of_this_build_passes
    freshness_selftest_check selftest_stamp_of_another_lock_is_refused
    freshness_selftest_check selftest_empty_wanted_stamp_is_refused
    freshness_selftest_check selftest_image_without_stamp_is_refused
    freshness_selftest_check selftest_base_of_the_registry_passes
    freshness_selftest_check selftest_base_behind_the_registry_is_refused
    freshness_selftest_check selftest_empty_registry_release_is_refused
    freshness_selftest_check selftest_installed_kwin_passes
    freshness_selftest_check selftest_kwin_not_installed_is_refused
    freshness_selftest_check selftest_empty_kwin_answer_is_refused
    freshness_selftest_check selftest_verdict_prints_the_count_and_passes_on_zero
    freshness_selftest_check selftest_verdict_fails_on_one_diverged
    freshness_selftest_check selftest_index_gives_the_one_release
    freshness_selftest_check selftest_index_with_two_releases_is_refused
    freshness_selftest_check selftest_index_without_the_annotation_is_refused
    freshness_selftest_check selftest_base_reference_is_the_last_from
    freshness_selftest_check selftest_containerfile_without_from_is_refused
    freshness_selftest_check selftest_launch_has_the_ceiling
    freshness_selftest_check selftest_ceiling_in_a_trailing_comment_is_refused
    freshness_selftest_check selftest_ceiling_on_a_continued_launch_is_accepted
    freshness_selftest_check selftest_continuation_without_the_ceiling_is_refused
    freshness_selftest_check selftest_container_run_without_the_ceiling_is_refused
    freshness_selftest_check selftest_hash_inside_quotes_is_code_not_comment
    freshness_selftest_check selftest_docker_warning_does_not_change_the_value
    freshness_selftest_check selftest_docker_failure_shows_its_stderr
    freshness_selftest_check selftest_docker_run_has_the_house_ceiling
    echo "selftest: $FRESHNESS_SELFTEST_CHECKS controles OK"
}
