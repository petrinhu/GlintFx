#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# tests/tools/check_cachyos_retentativas.sh - W9-C CI-ROBUSTEZ (GODS_LAWS.md
# GL-20, GL-40 of the project).
#
# Proves the retry helper com_retentativas of tools/ci/env/cachyos.sh:
#   A. fails twice, passes on the 3rd attempt -> rc 0, exactly 3 calls;
#   B. fails on all 3 attempts -> rc of the LAST attempt (13), exactly 3 calls,
#      so nothing is swallowed;
#   C. passes on the 1st attempt -> rc 0, exactly 1 call.
# The helper is extracted from the REAL script between its BEGIN/END markers,
# so the test exercises the code that ships, not a copy of it. An empty
# extraction fails the test (GL-40: empty sweep is a failure).

set -u

raiz="$(cd "$(dirname "$0")/../.." && pwd)"
script="$raiz/tools/ci/env/cachyos.sh"
dir="$(mktemp -d "${TMPDIR:-/tmp}/cachyos-retentativas.XXXXXX")" || exit 1
trap 'rm -rf "$dir"' EXIT

sed -n '/^# BEGIN com_retentativas/,/^# END com_retentativas/p' "$script" > "$dir/retentativas.sh"
if [ "$(wc -l < "$dir/retentativas.sh")" -lt 5 ]; then
    echo "check_cachyos_retentativas: FALHOU: com_retentativas ausente em $script (GL-40: varredura vazia)" >&2
    exit 1
fi
# Zero backoff in the test; the real script uses 5 s base (5 s, then 10 s).
CACHYOS_ESPERA_BASE=0
export CACHYOS_ESPERA_BASE
. "$dir/retentativas.sh"

contador="$dir/contador"

# Fake network command: attempt N returns the N-th rc listed in RC_SEQ.
falso() {
    n=$(( $(cat "$contador") + 1 ))
    echo "$n" > "$contador"
    rc="$(echo "$RC_SEQ" | cut -d' ' -f"$n")"
    [ -n "$rc" ] || rc=0
    return "$rc"
}

falhas=0
caso() {
    # $1 = nome do caso, $2 = RC_SEQ, $3 = rc esperado, $4 = chamadas esperadas
    RC_SEQ="$2"
    echo 0 > "$contador"
    com_retentativas falso >/dev/null 2>&1
    rc=$?
    chamadas="$(cat "$contador")"
    if [ "$rc" -eq "$3" ] && [ "$chamadas" -eq "$4" ]; then
        echo "check_cachyos_retentativas: ok $1 (rc=$rc, chamadas=$chamadas)"
    else
        echo "check_cachyos_retentativas: FALHOU $1: rc=$rc (esperado $3), chamadas=$chamadas (esperado $4)" >&2
        falhas=$((falhas + 1))
    fi
}

caso "A-falha-duas-passa-na-terceira" "1 1 0" 0 3
caso "B-falha-tres-rc-da-ultima" "11 12 13" 13 3
caso "C-passa-na-primeira" "0" 0 1

[ "$falhas" -eq 0 ] || exit 1
echo "check_cachyos_retentativas: TUDO VERDE (3 casos)"
exit 0
