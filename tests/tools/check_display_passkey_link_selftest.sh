#!/usr/bin/env sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_display_passkey_link_selftest.sh - DISPLAY-PASSKEY-CONTROL: the
# self-test of check_display_passkey_link.sh. It runs the REAL script
# against a fake compiler/linker (a shell double, not a compiler) and
# demands five outcomes, so the script's own guards are proven to bite:
#   (a) compile ok, link fails on display_internal_access::get   -> script rc 0
#       (the positive control: the expected failure is accepted)
#   (b) compile ok, link fails on ANOTHER undefined symbol        -> script rc != 0
#       (kills the mutant that drops the check on the failure reason)
#   (c) compile ok, link SUCCEEDS                                 -> script rc != 0
#       (kills the mutant where a passkey leak passes)
#   (d) compile FAILS                                             -> script rc != 0
#       (kills the mutant that accepts a broken probe as a negative)
#   (e) compile reports success but writes NO object (-o)         -> script rc != 0
#       (kills the mutant that drops the "produced no object" guard; the
#       fake linker of this case still reports the passkey symbol, so the
#       only thing that can reject the run is that guard)
#
# usage: check_display_passkey_link_selftest.sh [--selftest | script_under_test]
# Default script under test: check_display_passkey_link.sh next to this file.
# --selftest is the form tests/tools/blob_selftests.py runs (`.sh --selftest`);
# it selects the same default, so both forms prove the same five cases.
# Mutants are run by passing a copy of the script as the argument.
#
# Scratch: a NEW directory per run under ${TMPDIR:-/tmp}, created by
# mktemp -d and removed on exit by a trap that only touches that
# directory (same pattern as check_pkgconfig.sh).
set -u

here=$(cd "$(dirname "$0")" && pwd)
if [ "${1:-}" = "--selftest" ]; then
    shift
fi
script="${1:-$here/check_display_passkey_link.sh}"
probe="$here/display_passkey_negative_probe.cpp"

fail() {
    echo "check_display_passkey_link_selftest.sh: FAIL: $*" >&2
    exit 1
}

[ -f "$script" ] || fail "script under test not found: $script"
[ -f "$probe" ] || fail "probe source not found: $probe"
work=$(mktemp -d "${TMPDIR:-/tmp}/glintfx-passkey-selftest-XXXXXX") \
    || fail "mktemp -d could not create a scratch directory"
[ -n "$work" ] && [ -d "$work" ] || fail "scratch directory is empty or missing: '$work'"
trap 'rm -rf "$work"' EXIT

# make_fake <path> <mode>: a fake compiler/linker. With -c it compiles
# (or fails, in compile_fail mode) and writes the -o object. Without -c
# it links according to <mode>.
make_fake() {
    {
        printf '#!/bin/sh\n'
        printf 'mode=%s\n' "$2"
        cat <<'FAKE'
out=""
prev=""
for a in "$@"; do
    if [ "$prev" = "-o" ]; then out="$a"; fi
    prev="$a"
done
case " $* " in
    *" -c "*)
        if [ "$mode" = compile_fail ]; then
            echo "fake: error: probe does not compile" >&2
            exit 1
        fi
        if [ "$mode" = noobj_passkey ]; then
            exit 0
        fi
        : > "$out"
        exit 0
        ;;
esac
case "$mode" in
    link_passkey|compile_fail|noobj_passkey)
        echo "fake: undefined reference to glintfx::display_internal_access::get(glintfx::gltfx_display&)" >&2
        exit 1
        ;;
    link_other)
        echo "fake: undefined reference to glintfx::other_symbol()" >&2
        exit 1
        ;;
    link_ok)
        : > "$out"
        exit 0
        ;;
esac
echo "fake: unknown mode $mode" >&2
exit 2
FAKE
    } > "$1"
    chmod +x "$1"
}

cases=0
ok=0

# run_case <letter> <mode> <zero|nonzero> <description>
run_case() {
    dir="$work/caso_$1"
    mkdir -p "$dir" || fail "could not create $dir"
    make_fake "$dir/fakecxx.sh" "$2"
    : > "$dir/libfake.so"
    sh "$script" "$dir/fakecxx.sh" "$dir/include" "$dir/generated" \
        "$dir/libfake.so" "$probe" "$dir/scratch" >"$dir/out.log" 2>&1
    rc=$?
    cases=$((cases + 1))
    if { [ "$3" = zero ] && [ "$rc" -eq 0 ]; } || { [ "$3" = nonzero ] && [ "$rc" -ne 0 ]; }; then
        ok=$((ok + 1))
        echo "selftest: caso ($1) ok: $4 (rc $rc)"
    else
        echo "selftest: caso ($1) FALHOU: $4 (rc $rc, esperado $3); saida do caso:" >&2
        sed 's/^/selftest:   | /' "$dir/out.log" >&2
    fi
}

run_case a link_passkey zero "compile ok, link fails on display_internal_access::get: accepted"
run_case b link_other nonzero "compile ok, link fails on another symbol: rejected"
run_case c link_ok nonzero "compile ok, link succeeds: rejected"
run_case d compile_fail nonzero "compile fails: rejected"
run_case e noobj_passkey nonzero "compile reports success but produces no object: rejected"
grep "compile reported success but produced no object" "$work/caso_e/out.log" >/dev/null 2>&1 \
    || fail "caso (e): a recusa nao veio da guarda do objeto ausente (mensagem literal faltando)"

echo "selftest: $cases casos, $ok ok"

[ "$cases" -eq 5 ] || fail "$cases casos executados, esperado 5"
[ "$ok" -eq "$cases" ] || fail "$((cases - ok)) de $cases casos falharam (ver as linhas FALHOU acima)"
exit 0
