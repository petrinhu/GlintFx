#!/usr/bin/env sh
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# check_display_passkey_static_selftest.sh - self-test of
# check_display_passkey_static.sh. It runs the REAL script against fake
# compiler, nm and pkg-config doubles (shell scripts, not tools). Each case
# demands an exit code AND a message, so every guard of the script is proven
# to bite on its own message:
#   a  archive defines the passkey, probe references it, link succeeds -> rc 0, prints "RESULTADO ESTATICO: LIGOU"
#   b  link fails on the passkey only                                  -> rc 0, prints "RESULTADO ESTATICO: NAO LIGOU"
#   c  link fails on the passkey AND another symbol                    -> rc != 0, "a symbol other than the passkey"
#   d  link fails on another symbol only                               -> rc != 0, "a symbol other than the passkey"
#   e  link fails with no undefined reference (bad link line)          -> rc != 0, "NO 'undefined reference'"
#   f  probe does not compile                                          -> rc != 0, "does not COMPILE"
#   g  compile reports success but writes NO object                    -> rc != 0, "produced no object"
#   h  nm lists ZERO defined symbols (empty sweep)                     -> rc != 0, "varreu 0"
#   i  nm itself fails on the archive                                  -> rc != 0, "could not list the defined symbols"
#   j  static archive missing                                          -> rc != 0, "static archive not found"
#   k  pkg-config gives no transitive libraries                        -> rc != 0, "gave no transitive libraries"
#   l  probe object does not reference the passkey                     -> rc != 0, "does not reference display_internal_access::get"
#   m  archive does not define the passkey                             -> rc != 0, "does not define display_internal_access::get"
#
# usage: check_display_passkey_static_selftest.sh [--selftest | script_under_test]
# Default script under test: check_display_passkey_static.sh next to this file.
#
# Scratch: a NEW directory per run under $TMPDIR, created by mktemp -d and
# removed on exit by a trap that only touches that directory. TMPDIR must be
# set (the ctest registration sets it to the build tree); the self-test
# refuses to run without it and never falls back to /tmp.
set -u

here=$(cd "$(dirname "$0")" && pwd)
if [ "${1:-}" = "--selftest" ]; then
    shift
fi
script="${1:-$here/check_display_passkey_static.sh}"
probe="$here/display_passkey_negative_probe.cpp"

fail() {
    echo "check_display_passkey_static_selftest.sh: FAIL: $*" >&2
    exit 1
}

[ -n "${TMPDIR:-}" ] || fail "TMPDIR is not set: the scratch directory must come from the environment; refusing to fall back to /tmp"
[ -d "$TMPDIR" ] || fail "TMPDIR is not a directory: $TMPDIR"
[ -f "$script" ] || fail "script under test not found: $script"
[ -f "$probe" ] || fail "probe source not found: $probe"
work=$(mktemp -d "$TMPDIR/glintfx-passkey-static-selftest-XXXXXX") \
    || fail "mktemp -d could not create a scratch directory under $TMPDIR"
[ -n "$work" ] && [ -d "$work" ] || fail "scratch directory is empty or missing: '$work'"
trap 'rm -rf "$work"' EXIT

# make_fake_cxx <path> <mode>: compiles (-c) or links according to <mode>.
make_fake_cxx() {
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
        if [ "$mode" = noobj ]; then
            exit 0
        fi
        : > "$out"
        exit 0
        ;;
esac
PK="undefined reference to \`glintfx::display_internal_access::get(glintfx::gltfx_display&)'"
OT="undefined reference to \`glintfx::other_symbol()'"
case "$mode" in
    link_ok)
        : > "$out"
        exit 0
        ;;
    link_passkey_only)
        echo "fake: $PK" >&2
        exit 1
        ;;
    link_passkey_plus_other)
        echo "fake: $PK" >&2
        echo "fake: $OT" >&2
        exit 1
        ;;
    link_other_only)
        echo "fake: $OT" >&2
        exit 1
        ;;
    link_no_undefined)
        echo "fake: /usr/bin/ld: cannot find -lEGL" >&2
        exit 1
        ;;
esac
echo "fake: unknown mode $mode" >&2
exit 2
FAKE
    } > "$1"
    chmod +x "$1"
}

# make_fake_nm <path> <defmode> <undefmode>: defmode answers "nm -C --defined-only
# <archive>", undefmode answers "nm -C -u <object>".
make_fake_nm() {
    {
        printf '#!/bin/sh\n'
        printf 'defmode=%s\n' "$2"
        printf 'undefmode=%s\n' "$3"
        cat <<'FAKE'
case " $* " in
    *" -u "*)
        case "$undefmode" in
            undef_passkey)
                echo "U glintfx::display_internal_access::get(glintfx::gltfx_display&)"
                ;;
            undef_none)
                ;;
        esac
        exit 0
        ;;
esac
case "$defmode" in
    nm_three)
        echo "0000000000000000 T glintfx::display_internal_access::get(glintfx::gltfx_display&)"
        echo "0000000000000010 T glintfx::other_defined()"
        echo "0000000000000020 W std::string_fake()"
        exit 0
        ;;
    nm_no_passkey)
        echo "0000000000000010 T glintfx::other_defined()"
        echo "0000000000000020 W std::string_fake()"
        exit 0
        ;;
    nm_empty)
        exit 0
        ;;
    nm_fail)
        echo "fake: nm: cannot read archive" >&2
        exit 1
        ;;
esac
exit 2
FAKE
    } > "$1"
    chmod +x "$1"
}

# make_fake_pkgconfig <path> <mode>: prints the --static --libs line (or nothing).
make_fake_pkgconfig() {
    {
        printf '#!/bin/sh\n'
        printf 'mode=%s\n' "$2"
        cat <<'FAKE'
case "$mode" in
    pc_ok) echo "-L/fake/lib64 -lglintfx -lwayland-client -lm -lEGL -lwayland-egl" ;;
    pc_empty) : ;;
esac
exit 0
FAKE
    } > "$1"
    chmod +x "$1"
}

cases=0
ok=0

# run_case <letter> <cxx_mode> <nm_defmode> <nm_undefmode> <pc_mode> <archive: yes|no> <zero|nonzero> <message needle> <description>
run_case() {
    dir="$work/caso_$1"
    mkdir -p "$dir" || fail "could not create $dir"
    make_fake_cxx "$dir/fakecxx.sh" "$2"
    make_fake_nm "$dir/fakenm.sh" "$3" "$4"
    make_fake_pkgconfig "$dir/fakepc.sh" "$5"
    if [ "$6" = yes ]; then
        : > "$dir/libfake.a"
    fi
    PKG_CONFIG="$dir/fakepc.sh" sh "$script" "$dir/fakecxx.sh" "$dir/fakenm.sh" "$dir/include" \
        "$dir/generated" "$dir/libfake.a" "$dir" "$probe" "$dir/scratch" >"$dir/out.log" 2>&1
    rc=$?
    cases=$((cases + 1))
    rc_ok=0
    if { [ "$7" = zero ] && [ "$rc" -eq 0 ]; } || { [ "$7" = nonzero ] && [ "$rc" -ne 0 ]; }; then
        rc_ok=1
    fi
    msg_ok=0
    if grep -F -- "$8" "$dir/out.log" >/dev/null 2>&1; then
        msg_ok=1
    fi
    if [ "$rc_ok" -eq 1 ] && [ "$msg_ok" -eq 1 ]; then
        ok=$((ok + 1))
        echo "selftest: caso ($1) ok: $9 (rc $rc, mensagem '$8')"
    else
        echo "selftest: caso ($1) FALHOU: $9 (rc $rc, esperado $7, mensagem '$8' presente=$msg_ok); saida do caso:" >&2
        sed 's/^/selftest:   | /' "$dir/out.log" >&2
    fi
}

run_case a link_ok nm_three undef_passkey pc_ok yes zero "RESULTADO ESTATICO: LIGOU" "archive defines the passkey, probe references it, link succeeds"
run_case b link_passkey_only nm_three undef_passkey pc_ok yes zero "RESULTADO ESTATICO: NAO LIGOU" "link fails on the passkey only"
run_case c link_passkey_plus_other nm_three undef_passkey pc_ok yes nonzero "a symbol other than the passkey" "passkey plus another symbol"
run_case d link_other_only nm_three undef_passkey pc_ok yes nonzero "a symbol other than the passkey" "another symbol only"
run_case e link_no_undefined nm_three undef_passkey pc_ok yes nonzero "NO 'undefined reference'" "link fails with no undefined reference"
run_case f compile_fail nm_three undef_passkey pc_ok yes nonzero "does not COMPILE" "probe does not compile"
run_case g noobj nm_three undef_passkey pc_ok yes nonzero "produced no object" "compile success without object"
run_case h link_passkey_only nm_empty undef_passkey pc_ok yes nonzero "varreu 0" "empty sweep: zero defined symbols"
run_case i link_passkey_only nm_fail undef_passkey pc_ok yes nonzero "could not list the defined symbols" "nm fails on the archive"
run_case j link_passkey_only nm_three undef_passkey pc_ok no nonzero "static archive not found" "archive missing"
run_case k link_passkey_only nm_three undef_passkey pc_empty yes nonzero "gave no transitive libraries" "no transitive libraries"
run_case l link_ok nm_three undef_none pc_ok yes nonzero "does not reference display_internal_access::get" "probe object does not reference the passkey"
run_case m link_passkey_only nm_no_passkey undef_passkey pc_ok yes nonzero "does not define display_internal_access::get" "archive does not define the passkey"

echo "selftest: $cases casos, $ok ok"

[ "$cases" -eq 13 ] || fail "$cases casos executados, esperado 13"
[ "$ok" -eq "$cases" ] || fail "$((cases - ok)) de $cases casos falharam (ver as linhas FALHOU acima)"
exit 0
