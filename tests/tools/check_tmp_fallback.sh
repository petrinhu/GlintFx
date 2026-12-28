#!/usr/bin/env sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
# check_tmp_fallback.sh - proves the consumption gates never fall back to
# /tmp when TMPDIR is unset (GODS_LAWS.md GL-09, emenda de 22/10/2026:
# "nunca usar /tmp").
#
# check_embed.sh and check_no_target_collision.sh create their scratch
# folder with mktemp under ${TMPDIR:-/tmp}. Each one runs here with TMPDIR
# unset, and a mktemp stub on PATH records the template it was asked for
# and fails, so the gate stops before any nested build (no cmake runs).
# The recorded template must sit under the .trabalho/ of the MAIN checkout
# (the folder preci.sh uses) and must not be /tmp or /var/tmp. An explicit
# TMPDIR must still win over that default.
#
# Usage: check_tmp_fallback.sh <glintfx-source-dir>
#
# Each function below does one thing (GODS_LAWS.md GL-17).

set -eu

fail() {
    echo "check_tmp_fallback.sh: $1" >&2
    exit 1
}

require_args() {
    [ "$#" -eq 1 ] || fail "usage: check_tmp_fallback.sh <glintfx-source-dir>"
    [ -d "$1" ] || fail "glintfx source dir not found: $1"
}

# Home of the scratch folders: .trabalho/ of the MAIN checkout, so a run in
# a worktree lands where a run in the main root lands.
expected_home() {
    common="$(git -C "$1" rev-parse --path-format=absolute --git-common-dir)" \
        || fail "source dir is not a git checkout: $1"
    echo "$(dirname "$common")/.trabalho"
}

make_work() {
    mkdir -p "$1/tmp"
    mktemp -d "$1/tmp/tmp-fallback-XXXXXX"
}

make_stubs() {
    mkdir -p "$1"
    cat > "$1/mktemp" <<'EOF'
#!/bin/sh
# Stub: records the template mktemp was asked for, then fails so the gate
# stops before creating anything.
for last; do :; done
printf '%s\n' "$last" >> "$TMPFALLBACK_LOG"
exit 1
EOF
    cat > "$1/cmake" <<'EOF'
#!/bin/sh
# Stub: no nested build may run under this control.
exit 1
EOF
    chmod +x "$1/mktemp" "$1/cmake"
}

# run_gate <script> <fixture-rel> <explicit-tmpdir-or-empty> <log>
run_gate() {
    gate_script="$src/tests/tools/$1"
    gate_fixture="$src/$2"
    : > "$4"
    if [ -n "$3" ]; then
        env TMPFALLBACK_LOG="$4" PATH="$stubs:$PATH" TMPDIR="$3" \
            sh "$gate_script" "$src" "$gate_fixture" /bin/false >/dev/null 2>&1 || true
    else
        env -u TMPDIR TMPFALLBACK_LOG="$4" PATH="$stubs:$PATH" \
            sh "$gate_script" "$src" "$gate_fixture" /bin/false >/dev/null 2>&1 || true
    fi
}

# check_template <label> <expected-prefix> <log>
check_template() {
    [ -s "$3" ] || fail "$1: o gate nao pediu pasta temporaria (mktemp nao foi chamado)"
    template="$(head -n 1 "$3")"
    case "$template" in
        "$2"/glintfx-*) ;;
        *) fail "$1: mktemp pediu '$template', esperado sob '$2/' (GL-09: nunca /tmp)" ;;
    esac
}

main() {
    require_args "$@"
    src="$1"
    home="$(expected_home "$src")"
    work="$(make_work "$home")"
    trap 'rm -rf "$work"' EXIT
    stubs="$work/bin"
    make_stubs "$stubs"
    explicit="$work/explicit"
    mkdir -p "$explicit"

    for pair in "check_embed.sh tests/embed" \
                "check_no_target_collision.sh tests/embed_name_collision"; do
        script="${pair%% *}"
        fixture="${pair#* }"
        log="$work/$script.log"

        run_gate "$script" "$fixture" "" "$log"
        check_template "$script (TMPDIR ausente)" "$home/tmp" "$log"

        run_gate "$script" "$fixture" "$explicit" "$log"
        check_template "$script (TMPDIR explicito)" "$explicit" "$log"
    done

    echo "check_tmp_fallback.sh: ok (2 gates, TMPDIR ausente e explicito)"
}

main "$@"
