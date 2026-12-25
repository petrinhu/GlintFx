#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# prova_contido_zumbi.sh - proves CONTIDO-ZUMBI-RESTOS (WM10). (1) The TERM grace of contido_matar, in herdado-pgid
# mode, ends as soon as the group has only ZOMBIES: a container whose PID 1 does not reap keeps them forever, and the
# bare existence probe of the kernel still answers for them, so a wait on that probe burns the whole grace. (2) The
# checks of prova_contido.sh use contido_alive (the one helper of contido_dentro.sh), never the bare probe.
#
# The container is reproduced without a container: a PID namespace whose PID 1 is a python that never reaps, so the
# orphans of the command become zombies of PID 1 exactly as in the job container. Needs unshare with user and PID
# namespaces; without them the proof does NOT run and is reported as a failure (GL-40), never skipped in silence.
#
# Usage: tests/tools/contencao/prova_contido_zumbi.sh [--contido-dentro <path>]
# Identifiers are English (project GL-21); the printed messages are Portuguese.

aqui="$(cd -- "${BASH_SOURCE[0]%/*}" && pwd)"
dentro="$aqui/../../../tools/contido_dentro.sh"
if [ "${1:-}" = "--contido-dentro" ]; then
    dentro="${2:?--contido-dentro pede um caminho}"
    shift 2
fi
[ -r "$dentro" ] || { echo "prova_contido_zumbi: '$dentro' nao e' legivel" >&2; exit 2; }
dentro="$(cd -- "${dentro%/*}" && pwd)/${dentro##*/}"

# ns_checks <contido_dentro.sh>: runs INSIDE the PID namespace (PID 1 never reaps). One line per check; returns the
# number of failures, and 1 when no check ran.
ns_checks() {
    local dentro="$1" scratch checks=0 failures=0 t0 t1 elapsed zumbis line state pid alive_rc kill0_rc
    report() {
        checks=$((checks + 1))
        if [ "$2" -eq 0 ]; then
            echo "$1 OK"
        else
            failures=$((failures + 1))
            echo "$1 FALHOU - $3"
        fi
    }
    # the helper of contido_dentro.sh itself, extracted (never a copy)
    eval "$(sed -n '/^contido_alive() {/,/^}/p' "$dentro")"
    scratch="$(mktemp -d "${TMPDIR:-/var/tmp}/glintfx-zumbi.XXXXXX")" || return 1

    # Z1: the leader exits at once and a grandchild that dies on TERM becomes a zombie of PID 1. The group then has
    # ONLY zombies: the TERM grace must end at once, not after G=5 s.
    mkdir -p "$scratch/z1"
    t0="${EPOCHREALTIME//[.,]/}"
    bash "$dentro" herdado-pgid - 64 10 5 "$scratch/z1" -- bash -c '(exec sleep 30) >/dev/null 2>&1 & exit 0' >/dev/null 2>"$scratch/z1/err"
    t1="${EPOCHREALTIME//[.,]/}"
    elapsed=$((t1 - t0))
    report ZUMBI-grupo-so-zumbi "$([ "$elapsed" -lt 3000000 ] && echo 0 || echo 1)" "a espera durou ${elapsed} us com G=5 s: o grupo so tinha zumbi e a graca foi toda gasta"
    report ZUMBI-linha-sem-sobreviventes "$(grep -q 'sobreviventes_apos_kill=0$' "$scratch/z1/err" && echo 0 || echo 1)" "a linha nao diz sobreviventes_apos_kill=0: $(cat "$scratch/z1/err")"
    # positive control (GL-40): a zombie really existed at the end, so the case above tested what it says
    zumbis=0
    for line in /proc/[0-9]*; do
        read -r state 2>/dev/null <"$line/stat" || continue
        state="${state##*) }"
        case "$state" in Z*) zumbis=$((zumbis + 1)) ;; esac
    done
    report ZUMBI-controle-zumbi-existiu "$([ "$zumbis" -ge 1 ] && echo 0 || echo 1)" "nenhum zumbi no PID 1 que nao colhe: o cenario nao se reproduziu"

    # Z2: the D10b shape of prova_contido.sh. The grandchild ignores TERM, so the KILL ends it, and it is a zombie of
    # PID 1 afterwards. contido_alive must say DEAD; the bare kernel probe says alive (the control of the defect).
    mkdir -p "$scratch/z2"
    bash "$dentro" herdado-pgid - 64 5 2 "$scratch/z2" -- bash -c '(trap "" TERM; exec sleep 30) >/dev/null 2>&1 & echo $! >"$0"; exit 0' "$scratch/z2/pid" >/dev/null 2>&1
    pid="$(cat "$scratch/z2/pid" 2>/dev/null)"
    contido_alive "$pid"; alive_rc=$?
    kill -0 "$pid" 2>/dev/null; kill0_rc=$?
    report ZUMBI-contido-alive-diz-morto "$([ "$alive_rc" -eq 1 ] && [ -s "$scratch/z2/pid" ] && echo 0 || echo 1)" "contido_alive disse vivo para o neto morto (rc=$alive_rc, pid=[$pid])"
    report ZUMBI-controle-sonda-ve-zumbi "$([ "$kill0_rc" -eq 0 ] && echo 0 || echo 1)" "a sonda nua nao viu o zumbi (rc=$kill0_rc): o controle do defeito nao se reproduziu"

    [ "$checks" -gt 0 ] || { echo "prova_contido_zumbi: FALHOU - zero provas rodadas" >&2; return 1; }
    case "$scratch" in "${TMPDIR:-/var/tmp}"/glintfx-zumbi.??????) rm -rf -- "$scratch" ;; esac
    return "$failures"
}

if [ "${1:-}" = "--dentro-do-ns" ]; then
    ns_checks "$2"
    exit $?
fi

# outside: the proof runs only inside the PID namespace. Where the host forbids user and PID namespaces (a CI
# container under the default seccomp, or AppArmor on Ubuntu 24.04), the absence is DECLARED with its count and
# the exit is 77, which ctest reports as Skipped (SKIP_RETURN_CODE): never a silent green, never a fake failure.
if ! command -v unshare >/dev/null 2>&1 || ! command -v python3 >/dev/null 2>&1 || ! unshare -Urp --fork true >/dev/null 2>&1; then
    echo "prova_contido_zumbi: AUSENTE - 0 de 6 provas rodaram: sem unshare com namespaces de usuario e de PID (ou sem python3) nesta maquina; o zumbi nao se reproduz aqui" >&2
    exit 77
fi
out="$(unshare -Urp --fork --mount-proc python3 -I -c 'import subprocess, sys; sys.exit(subprocess.call(["bash", sys.argv[1], "--dentro-do-ns", sys.argv[2]]))' "$0" "$dentro" 2>&1)"
rc=$?
printf '%s\n' "$out"
if [ "$rc" -ne 0 ] || ! printf '%s\n' "$out" | grep -q '^ZUMBI-'; then
    echo "prova_contido_zumbi: FALHOU - a prova dentro do namespace falhou (rc=$rc)" >&2
    exit 1
fi
# (2): the three checks of prova_contido.sh that were the bare kernel probe are gone
if grep -q 'kill -0' "$aqui/prova_contido.sh"; then
    echo "ZUMBI-gemeos-sem-sonda-nua FALHOU - prova_contido.sh ainda usa a sonda nua do kernel" >&2
    exit 1
fi
echo "ZUMBI-gemeos-sem-sonda-nua OK"
echo "prova_contido_zumbi: OK"
