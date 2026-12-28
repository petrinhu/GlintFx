#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# tools/preci.sh - local mirror of the CI (GODS_LAWS.md GL-23; TESTES.md
# T15.2). Decision of the leader (GL-23): NOT wired to a git hook, so
# pushing a documentation-only change is never slowed down by it.
#
# Usage:
#   tools/preci.sh                   guard (no new untracked *.cpp/*.hpp),
#                                     then full pipeline: format, PowerShell
#                                     syntax (GATE-PS-SYNTAX, tools/*.ps1
#                                     via the pwsh Parser class in a
#                                     container - see stage_ps_syntax),
#                                     configure (-DGLINTFX_WERROR=ON),
#                                     build, clang-tidy, cppcheck, NOLINT
#                                     justification, gitleaks, ctest,
#                                     sanitizer stage, debug stage, win32-
#                                     link stage (WIN-CROSS-STAGE - stage
#                                     9, see stage_win32_link's own
#                                     comment for the docker/image
#                                     requirement and its declared-
#                                     exception shape).
#   tools/preci.sh --fast            same, minus the sanitizer stage, the
#                                     debug stage, the win32-link stage, the
#                                     container-link stage and stage 11 (the
#                                     test suite of the Clang builds; stage
#                                     3b, the Clang build itself, stays in
#                                     --fast) -
#                                     for a documentation-only push. Still
#                                     runs GATE-PS-SYNTAX: it is cheap (no
#                                     C++ build involved) and a
#                                     documentation-only push is exactly
#                                     the shape of push most likely to
#                                     touch a *.ps1.
#   tools/preci.sh --lint-only       guard, then format + configure +
#                                     build + clang-tidy + cppcheck +
#                                     NOLINT justification only (what
#                                     the CI `lint` job runs).
#   tools/preci.sh --lista-lint-windows   guard, configure, and the list of files that only
#                                     the Windows lint compiles, written to
#                                     PRECI_LISTA_FORA_DO_BANCO (CI: read by windows-lint).
#   tools/preci.sh --sanitizer-only  guard, then the sanitizer stage
#                                     only (what the CI `sanitizer` job
#                                     runs).
#   tools/preci.sh --clang-only      guard, then the mirror of the CI
#                                     `clang` job (PRECI-CLANG-BUILD): the
#                                     WHOLE tree built with clang++ and
#                                     -DGLINTFX_WERROR=ON, shared and
#                                     static (stage 3b, also in the full
#                                     pipeline and in --fast), then the
#                                     full test suite of both builds
#                                     (stage 11, also in the full
#                                     pipeline). See stage_clang_build.
#   tools/preci.sh --debug-only      guard, then the debug stage only
#                                     (what the CI `debug` job runs):
#                                     counts every real `assert()` in
#                                     the tracked product source tree
#                                     (reproves on zero, GODS_LAWS.md
#                                     GL-40 - GATE-DEBUG), configures a
#                                     SEPARATE build directory with
#                                     -DCMAKE_BUILD_TYPE=Debug (CMake's
#                                     own default Debug flags do NOT
#                                     define NDEBUG, unlike this
#                                     project's normal
#                                     -DCMAKE_BUILD_TYPE=Release - see
#                                     stage_debug's own comment), builds
#                                     and runs the FULL ctest suite
#                                     against it. Before this stage
#                                     existed, no gate in this project
#                                     ever compiled a build where
#                                     NDEBUG is undefined, so no
#                                     product assert() had ever been
#                                     exercised as compiled code -
#                                     GODS_LAWS.md TODO.md item
#                                     GATE-DEBUG, decision D4 of
#                                     DECISOES_AUTONOMAS.md (a real
#                                     debug stage, not an alternate
#                                     mechanism that re-enacts the
#                                     preconditions another way).
#   tools/preci.sh --win32-link-only links every win32_* target of
#                                     tests/CMakeLists.txt against a real
#                                     glintfx.dll with the actual cl.exe/
#                                     link.exe from Microsoft (glintfx-
#                                     msvc:latest container,
#                                     tools/msvc-container/README.md -
#                                     GATE-WIN32-LINK, CORE-LOG-CI fatia 4,
#                                     tests/tools/check_win32_test_link.py).
#                                     Standalone diagnostic mode: needs
#                                     docker + an image this script never
#                                     builds/pulls on its own (GODS_LAWS.md
#                                     GL-14) - a missing docker/image here
#                                     is a declared, printed "NAO
#                                     APLICAVEL", never a failure (WIN-
#                                     CROSS-STAGE S2: this "diagnostic"
#                                     contract is DIFFERENT from the
#                                     "strict" one the same stage uses as
#                                     stage 9 of the full pipeline above -
#                                     there, a missing docker/image
#                                     REPROVES by default; the lone
#                                     exception is GLINTFX_PRECI_WIN32=skip
#                                     in the environment, which downgrades
#                                     it to a declared, printed skip -
#                                     GODS_LAWS.md L-02, see stage_win32_
#                                     link's own comment).
#   tools/preci.sh --changed [--since <rev>]   EFIC-PRECI (E2): roda o que a
#                                     mudanca toca. Sem --since, a arvore (indexado,
#                                     nao indexado e nao rastreado); com --since, a
#                                     base <rev>..HEAD somada a arvore. O modo vem do
#                                     seletor (tools/ci/seletor.py): completo = o --fast
#                                     inteiro; subconjunto = so' os estagios e os testes
#                                     do seletor; texto-sem-leitor = so' a guarda e o
#                                     gitleaks. Zero caminhos reprova. Todo estagio
#                                     pulado imprime PULADO com o motivo.
#   tools/preci.sh --lint-only --since <rev>   o lint so' na lista do seletor (usado pelo
#                                     trabalho lint do CI, EFIC-CI).
#   Fora do GitHub Actions (B1), todo modo, menos --selftest, exige teto de memoria no
#   cgroup (memory.max numerico; rode por ~/.claude/bin/pesado -- tools/preci.sh ...), e
#   todo ctest que executa teste roda sem WAYLAND_DISPLAY, WAYLAND_SOCKET e DISPLAY,
#   com XDG_RUNTIME_DIR proprio (700, vazio, apagado no fim).
#   tools/preci.sh --selftest        proves the format/clang-tidy/cppcheck
#                                     stages against tests/preci_fixtures/
#                                     instead of the real tree: positive
#                                     control (clean fixture passes),
#                                     negative control (dirty fixture is
#                                     reproved), empty-scan control
#                                     (an empty directory is refused, not
#                                     silently approved), a control for
#                                     the ROOT_DIR resolution itself
#                                     (a simulated `cd` failure proves the
#                                     old combined `readonly ROOT_DIR=$(...)`
#                                     form masks the error while the
#                                     current split form exits 1 with a
#                                     diagnostic), and a control for the
#                                     untracked-source guard itself
#                                     (positive: clean repo passes;
#                                     negative: a loose *.cpp is refused;
#                                     ignored: a .gitignore'd *.cpp under
#                                     build/ never blocks; git-failure: a
#                                     non-repo directory aborts loud,
#                                     never "found nothing, so pass" -
#                                     GODS_LAWS.md GL-40). --selftest never
#                                     runs the guard against the REAL
#                                     tree - see stage_untracked_guard's
#                                     own comment for why. Registered as
#                                     ctest case `preci_selftest` when the
#                                     three tools are present (see
#                                     tests/CMakeLists.txt).
#
# GODS_LAWS.md GL-25: running this script without --lint-only/--selftest
# triggers a heavy build and (outside --fast) a sanitizer build - both
# are a watchcode window. Arm before, disarm after.

set -euo pipefail

# This machine's /tmp is tmpfs (RAM-backed); a heavy C++ link can run it
# out of space. Disk-backed /var/tmp is the default unless the caller
# already set TMPDIR.
export TMPDIR="${TMPDIR:-/var/tmp}"

# fail()/log() moved above the ROOT_DIR resolution (they used to sit
# below it, forcing an inline `exit 1` there instead of `|| fail ...` -
# see the achado this comment replaces). Neither depends on ROOT_DIR.
log() {
    printf '== %s ==\n' "$1"
}

fail() {
    echo "preci.sh: $1" >&2
    exit 1
}

# GODS_LAWS.md INBOX achado (shellcheck SC2155): declare-and-assign
# separately, not a suppression. "readonly ROOT_DIR=$(cmd)" combined
# masks cmd's exit code behind the `readonly` builtin's own exit code,
# which is 0 even when cmd failed (measured live: `cd` to a
# non-existent directory left the old combined line silently swallowing
# the failure under `set -e`, ROOT_DIR ending up empty, and the script
# only failing later and uglier, at `cmake -S ""`). Assignment and its
# exit status are checked separately from `readonly`, and this fails
# loud and clear on the spot.
#
# Factored into its own function (achado IMPORTANTE de revisao
# adversarial, 25/08/2026) so that --selftest's simulated cd-failure
# control (run_selftest_rootdir_cd_failure_control) can import THIS
# exact function body into an isolated subshell via `declare -f`,
# instead of keeping a hand-copied duplicate that could silently drift
# from the real resolution logic below.
resolve_root_dir() {
    cd "$(dirname "$1")/.." && pwd
}

ROOT_DIR="$(resolve_root_dir "$0")" || {
    echo "preci.sh: nao foi possivel resolver ROOT_DIR (cd para o diretorio do script falhou)" >&2
    exit 1
}
readonly ROOT_DIR
readonly BUILD_DIR="${ROOT_DIR}/build-preci"
readonly SANITIZE_BUILD_DIR="${ROOT_DIR}/build-preci-sanitize"
readonly DEBUG_BUILD_DIR="${ROOT_DIR}/build-preci-debug"
readonly CLANG_BUILD_DIR="${ROOT_DIR}/build-preci-clang"
readonly CLANG_STATIC_BUILD_DIR="${ROOT_DIR}/build-preci-clang-static"
readonly FIXTURES_DIR="${ROOT_DIR}/tests/preci_fixtures"
# Lista versionada de exclusoes do lint (tests/lint_exclusions.txt). Variavel comum,
# nao readonly: o --selftest aponta-a para um arquivo de fixture.
LINT_EXCLUSOES="${ROOT_DIR}/tests/lint_exclusions.txt"

# GODS_LAWS.md INBOX achado (rodada 2 da revisao do FUND-4, 24/08/2026):
# `ctest -L PATTERN` matches PATTERN as a *substring* of the label, not
# the whole label - a test labeled e.g. `nonunit` satisfies an
# unanchored `-L unit` (measured live: Total Tests: 1, should be 0).
# Not exploitable today (the only labels in this tree are unit, consume
# and selftest, none collide), but stage_sanitizer's own filter is
# exactly what the GODS_LAWS.md GL-40 empty-scan floor exists to protect:
# if a future label ever contained "unit" as a substring, this
# unanchored filter would keep silently matching after the real `unit`
# label had vanished. Anchored once, here, and reused by both the real
# pipeline stage (stage_sanitizer below) and its selftest regression
# control (run_selftest_ctest_count_substring_control) so the two can
# never drift apart.
readonly CTEST_UNIT_LABEL_FILTER='^unit$'

# GATE-PS-SYNTAX (TODO.md W2, GODS_LAWS.md L-36/GL-40). Pinned image
# name, single source of truth for both the availability check and the
# container launch in stage_ps_syntax below - never re-typed. Already
# cached on this machine before this fatia (docker images), so this
# stage never runs `docker pull`: pulling would be a silent network
# call the very first time the image is missing, and this project's
# whole point with this stage is "nada de rede, nada a instalar" (see
# TODO.md's own item text).
readonly GLINTFX_PS_IMAGE='mcr.microsoft.com/powershell:latest'

# PRECI-TETO (20/11/2026, GODS_LAWS.md L-11 global, item 2b): the ceiling
# of every pwsh container stage_ps_syntax starts. dockerd starts the
# container outside the caller's systemd scope, so the scope's TasksMax
# never reaches it: the container needs a ceiling of its own. Fixed here,
# never read from the environment: a ceiling the caller can unset is not
# a ceiling. 128 processes (the peak measured on 20/11/2026 was 12) and
# 2 GiB, in bytes, the unit docker inspect reads back. --memory-swap is
# the same number, asking for no swap on top (L-11 global, item 4).
readonly GLINTFX_PS_PIDS_LIMIT=128
readonly GLINTFX_PS_MEMORY_BYTES=2147483648
readonly GLINTFX_PS_CEILING_FORMAT='{{.HostConfig.PidsLimit}} {{.HostConfig.Memory}} {{.HostConfig.MemorySwap}}'

# --- enumeration (GODS_LAWS.md GL-23/GL-24 spirit: a gate has to prove it
# looked at something). Each *_stage function below prints how many
# files it scanned; require_nonempty is the shared floor that refuses
# to call a stage "passed" when it scanned zero files ("varredura
# vazia") - a portal that scans nothing and prints green is the defect
# this project is explicitly building this gate to never ship again.

# Populates the global array FILES. Declared here (not `local` inside
# every stage) because bash cannot return an array from a function.
FILES=()

# GATE-DEPZERO-NOFORK (01/09/2026), applies to every `git ls-files`
# call in this file. Two defects, one fix: (1) git quotes a tracked
# path with a byte >= 0x80 by DEFAULT (core.quotepath=true), and quotes
# tab/newline/double-quote/backslash UNCONDITIONALLY regardless of that
# setting (git-config(1)) - the OLD `-c core.quotepath=false` form (see
# GATE-QUOTEPATH, kept as a citation below for history) only ever fixed
# the first case; a hostile name (real newline, quote, backslash) still
# landed in FILES as the escaped, still-quoted string, which is not a
# real path on disk and never reaches clang-format/clang-tidy/cppcheck
# usably. (2) three of the four enumerations below fed a bash process
# substitution (`< <(cmd)`) straight into the `while read` loop, and a
# REAL failure of `cmd` (not a git repository, git missing) was
# SWALLOWED - the loop simply saw an empty stream and FILES ended up
# empty, indistinguishable from a legitimately empty scan (the exact
# defect enumerate_untracked_cpp_hpp's OWN `|| fail` below already
# guarded against, achado colateral of this same GATE-DEPZERO-NOFORK
# review, GODS_LAWS.md L-17 sibling hardening in the same commit).
#
# Both defects share ONE fix: `git ls-files -z`/`--null`. Per
# git-ls-files(1), `-z` does not merely toggle core.quotepath - it
# disables path quoting ENTIRELY, printing every byte of the path raw,
# NUL-terminated, with NO escaping of any kind. The listing is written
# to a scratch FILE, never captured in a variable (`$(...)` silently
# drops embedded NUL bytes even under `set -o pipefail` - GODS_LAWS.md
# L-45 territory, the exact trap plan section 8 armadilha 6 documents),
# then read back with `while IFS= read -r -d '' f` - a bash builtin,
# so this costs exactly the SAME one `git` process per enumeration as
# before, never one process per file (GODS_LAWS.md L-11 bloco 6).
enumerate_git_listing() {
    dir="$1"; shift
    fail_msg="$1"; shift
    FILES=()
    listing_z="$(mktemp "${TMPDIR:-/tmp}/glintfx-preci-listing-XXXXXX")" || fail "mktemp falhou preparando enumeracao"
    if ! git -C "$dir" ls-files -z "$@" > "$listing_z"; then
        rm -f "$listing_z"
        fail "$fail_msg"
    fi
    while IFS= read -r -d '' f; do
        [ -n "$f" ] && FILES+=("$f")
    done < "$listing_z"
    rm -f "$listing_z"
}

enumerate_tracked_cpp_hpp() {
    enumerate_git_listing "$ROOT_DIR" \
        "enumerate_tracked_cpp_hpp: 'git ls-files' falhou em '$ROOT_DIR' - varredura recusada, nunca presumida vazia (GODS_LAWS.md GL-40)" \
        -- '*.cpp' '*.hpp' ':!:tests/preci_fixtures/*'
}

enumerate_tracked_cpp() {
    enumerate_git_listing "$ROOT_DIR" \
        "enumerate_tracked_cpp: 'git ls-files' falhou em '$ROOT_DIR' - varredura recusada, nunca presumida vazia (GODS_LAWS.md GL-40)" \
        -- '*.cpp' ':!:tests/preci_fixtures/*'
}

# GATE-PS-SYNTAX: no exclusion of tests/preci_fixtures/* (unlike the two
# above) - the fixtures tree only ever held *.cpp/*.hpp, this stage
# scans every tracked *.ps1 in the repository, tools/ci/ included.
enumerate_tracked_ps1() {
    enumerate_git_listing "$ROOT_DIR" \
        "enumerate_tracked_ps1: 'git ls-files' falhou em '$ROOT_DIR' - varredura recusada, nunca presumida vazia (GODS_LAWS.md GL-40)" \
        -- '*.ps1'
}

# Plain directory walk (not git enumeration): used only by --selftest,
# which points this at tests/preci_fixtures/clean, .../dirty and a
# throwaway empty directory, none of which the real pipeline ever scans
# this way (enumerate_tracked_* above explicitly excludes the fixtures
# tree so the deliberately-broken dirty fixture never fails a real push).
# NUL-delimited for the same byte-safety reason as enumerate_git_listing
# above (a filename with an embedded newline would otherwise split
# across two entries of the old `find | sort` pipe) - `2>/dev/null` and
# the absence of `|| fail` are DELIBERATE, unchanged from before: the
# selftest controls point this at directories that legitimately do not
# exist yet, and an empty result there must flow to require_nonempty's
# own floor, never abort here.
enumerate_dir_cpp_hpp() {
    dir="$1"
    FILES=()
    listing_z="$(mktemp "${TMPDIR:-/tmp}/glintfx-preci-listing-XXXXXX")" || fail "mktemp falhou preparando enumeracao"
    find "$dir" -type f \( -name '*.cpp' -o -name '*.hpp' \) -print0 2>/dev/null | sort -z > "$listing_z"
    while IFS= read -r -d '' f; do
        [ -n "$f" ] && FILES+=("$f")
    done < "$listing_z"
    rm -f "$listing_z"
}

# Lists NEW *.cpp/*.hpp files not yet known to git (git ls-files
# --others), scoped to the same two extensions the real-pipeline lint
# stages enumerate (enumerate_tracked_cpp_hpp/enumerate_tracked_cpp
# above). GODS_LAWS.md GL-40's own measured defect, first row of its
# table: those stages walk ONLY what `git ls-files` already knows, so
# a brand-new .cpp/.hpp dropped in the tree and never `git add`ed is
# invisible to clang-format/clang-tidy/cppcheck/NOLINT-justification -
# the gate prints green having never looked at it (discovered live by
# WL-PROTO's implementer: same command, different result before and
# after `git add`).
#
# `--exclude-standard` makes this respect .gitignore exactly like
# `git status` does, so build output, scratch/, tmp/ and anything else
# the tree already excludes on purpose never blocks a push (see
# run_selftest_untracked_guard_ignored_control below) - a guard that
# refuses to run over a leftover build/ directory gets disabled within
# a week, which protects nobody.
#
# $1 is the directory to scan, an explicit parameter rather than the
# global ROOT_DIR: stage_untracked_guard (the real-pipeline caller)
# passes "$ROOT_DIR", but --selftest's controls below point this at a
# disposable throwaway repo instead - the REAL tree can legitimately
# have another agent's WIP untracked *.cpp mid-onda right now (not
# hypothetical: it does, as of this slice), and gating --selftest on
# that would make --selftest's result depend on who else is working,
# which is itself a variant of the GL-40 defect (a portal whose
# verdict depends on something it never declares).
#
# A real failure of the underlying git command (not a git repository,
# git missing, permission denied) is NEVER treated as "found nothing,
# so pass" - that collapse is exactly what GL-40 exists to forbid. It
# fails loud immediately, in every caller, real pipeline or selftest
# control alike (see run_selftest_untracked_guard_git_failure_control).
#
# Deliberately SELF-CONTAINED, never calling enumerate_git_listing
# above: run_selftest_untracked_guard_git_failure_control imports this
# exact function body whole into an isolated `bash -c` subshell via
# `declare -f` (so the control never touches the real ROOT_DIR), and a
# call from inside there to a second, un-imported function would fail
# "command not found" - see that control's own comment below.
enumerate_untracked_cpp_hpp() {
    dir="$1"
    FILES=()
    listing_z="$(mktemp "${TMPDIR:-/tmp}/glintfx-preci-listing-XXXXXX")" || fail "mktemp falhou preparando enumeracao"
    if ! git -C "$dir" ls-files -z --others --exclude-standard -- '*.cpp' '*.hpp' ':!:tests/preci_fixtures/*' > "$listing_z"; then
        rm -f "$listing_z"
        fail "untracked-guard: 'git ls-files --others' falhou em '$dir' (nao e um repositorio git, ou git indisponivel) - varredura recusada, nunca presumida vazia (GODS_LAWS.md GL-40)"
    fi
    # GODS_LAWS.md L-45 lesson kept defensively, even though the file-
    # based `-z`/`read -d ''` form (unlike the here-string form this
    # replaces) already exits its `while` with status 0 when the
    # listing is genuinely empty (the read fails on the very FIRST
    # check, before the loop body ever runs, and `set -e` never sees a
    # failing while-CONDITION as a reason to abort): `return 0`
    # decouples this function's own exit status from the loop's
    # regardless, so a future change to this function's last statement
    # can never silently resurrect the old defect (measured live before
    # the original fix: --selftest died silently, no diagnostic, the
    # instant a scan legitimately came back clean).
    while IFS= read -r -d '' f; do
        [ -n "$f" ] && FILES+=("$f")
    done < "$listing_z"
    rm -f "$listing_z"
    return 0
}

# Prints the file count and returns non-zero on empty - does NOT exit
# the process: --selftest's empty-directory control needs to observe
# this failure and keep running, so exiting here would be wrong for
# that caller. Real pipeline stages turn this into a hard stop
# themselves with `require_nonempty ... || fail ...`.
require_nonempty() {
    stage_name="$1"
    if [ "${#FILES[@]}" -eq 0 ]; then
        echo "$stage_name: varredura vazia (0 arquivos)" >&2
        return 1
    fi
    echo "$stage_name: ${#FILES[@]} arquivo(s) varrido(s)"
}

# Sibling floor to require_nonempty above, for the two stages whose
# unit of work is a TEST, not a file (stage_ctest, stage_sanitizer).
# `ctest` itself exits 0 and prints "No tests were found!!!" when a
# build has zero registered tests, or zero tests matching a `-L`
# filter - require_nonempty (file-count based) never covered this,
# and that gap is what reproved this fatia's first revision (adversarial
# review, FUND-4). `ctest -N` reports the count WITHOUT running
# anything, so counting is itself cheap.
count_ctest_tests() {
    build_dir="$1"
    shift
    ctest --test-dir "$build_dir" -N "$@" 2>/dev/null         | awk -F': ' '/^Total Tests:/ { print $2; found=1 } END { if (!found) print 0 }'
}

# Same contract as require_nonempty, but for a test count instead of a
# file count: prints and returns non-zero on empty, never exits by
# itself (selftest's negative controls below need to observe the
# failure and keep running).
require_nonempty_tests() {
    stage_name="$1"
    count="$2"
    if [ "$count" -eq 0 ]; then
        echo "$stage_name: varredura vazia (0 testes)" >&2
        return 1
    fi
    echo "$stage_name: $count teste(s) varrido(s)"
}

# Sibling floor to require_nonempty/require_nonempty_tests, but
# INVERTED: for this one gate an EMPTY scan is the GOOD outcome
# (nothing untracked to block on) and a NON-empty scan is the failure.
# Prints the count and the offending paths, and returns non-zero on
# failure - never exits by itself (--selftest's negative control needs
# to observe the failure and keep running, same contract as its two
# siblings above).
require_no_untracked_source() {
    if [ "${#FILES[@]}" -gt 0 ]; then
        echo "untracked-guard: ${#FILES[@]} arquivo(s) *.cpp/*.hpp novo(s), fora do controle de versao:" >&2
        printf '  %s\n' "${FILES[@]}" >&2
        return 1
    fi
    echo "untracked-guard: 0 arquivo(s) *.cpp/*.hpp novo(s) fora do controle de versao"
}

# --- real-pipeline stages (operate on the tracked tree) ---

# GODS_LAWS.md GL-40 / TODO.md PRECI-UNTRACKED: runs before every real
# stage below (wired in main()), never inside --selftest (which never
# touches $ROOT_DIR - see enumerate_untracked_cpp_hpp's own comment).
stage_untracked_guard() {
    enumerate_untracked_cpp_hpp "$ROOT_DIR"
    require_no_untracked_source \
        || fail "estagio untracked-guard recusado (arquivo *.cpp/*.hpp novo fora do 'git ls-files' acima - rode 'git add' antes de preci.sh; GODS_LAWS.md GL-40, TODO.md PRECI-UNTRACKED)"
}

stage_format() {
    enumerate_tracked_cpp_hpp
    require_nonempty "format" || fail "estagio format recusado (varredura vazia)"
    clang-format --dry-run -Werror "${FILES[@]}"
}

# PRECI-TETO: status 0 only when $1, the line docker inspect printed with
# GLINTFX_PS_CEILING_FORMAT, starts with the processes and the memory of
# the ceiling above. The third field, the swap, is printed and never
# compared: on a host without the swap controller docker drops it and
# reads back -1, while processes and memory still hold (L-11 global,
# item 2b, asks for those two).
ps_ceiling_is_set() {
    [ "${1% *}" = "$GLINTFX_PS_PIDS_LIMIT $GLINTFX_PS_MEMORY_BYTES" ]
}

# PRECI-TETO: creates one pwsh container with the ceiling and reads the
# ceiling back from the container object itself (GODS_LAWS.md L-36: the
# object, never the options we believe we passed). Prints the container
# id on stdout. A container without the ceiling is removed before it ever
# starts, and the status is 1. "$@" is what follows the ceiling options:
# mounts, image and command. The `--pids-limit` stays on the same line as
# the create: the launch count of --selftest reads that one line.
ps_container_create() {
    local cid ceiling
    cid="$(docker create --pull never --pids-limit "$GLINTFX_PS_PIDS_LIMIT" --memory "$GLINTFX_PS_MEMORY_BYTES" --memory-swap "$GLINTFX_PS_MEMORY_BYTES" "$@")" \
        || { echo "GATE-PS-SYNTAX: a criacao do conteiner pwsh falhou" >&2; return 1; }
    ceiling="$(docker inspect --format "$GLINTFX_PS_CEILING_FORMAT" "$cid")" || ceiling=""
    echo "GATE-PS-SYNTAX: teto do conteiner ${cid:0:12} (PidsLimit Memory MemorySwap): ${ceiling:-ilegivel}" >&2
    if ! ps_ceiling_is_set "$ceiling"; then
        docker rm -f "$cid" > /dev/null 2>&1 || true
        echo "GATE-PS-SYNTAX: conteiner sem o teto, removido sem subir (esperado $GLINTFX_PS_PIDS_LIMIT $GLINTFX_PS_MEMORY_BYTES e o swap)" >&2
        return 1
    fi
    echo "$cid"
}

# PRECI-TETO: the replacement of `docker run --rm` for the pwsh
# containers: create with the ceiling, start attached, remove. Returns the
# container's own exit status (docker start --attach hands it back).
run_ps_container() {
    local cid status=0
    cid="$(ps_container_create "$@")" || return 1
    docker start --attach "$cid" || status=$?
    docker rm -f "$cid" > /dev/null 2>&1 || echo "GATE-PS-SYNTAX: aviso: a remocao do conteiner ${cid:0:12} falhou" >&2
    return "$status"
}

# GATE-PS-SYNTAX (03/09/2026, TODO.md W2). Nasce de dois erros de
# sintaxe seguidos que so o runner Windows do GitHub Actions pegou
# (medido): nao ha PowerShell nativo nesta maquina, entao os oito
# scripts tools/*.ps1/tools/ci/*.ps1 sao escritos por leitura, nunca
# executados antes do envio. O validador e o PROPRIO parser da
# linguagem (System.Management.Automation.Language.Parser), embutido
# no binario pwsh - nao o modulo PSScriptAnalyzer (que exigiria
# PSGallery, ou seja rede): a imagem oficial mcr.microsoft.com/
# powershell:latest ja estava em cache local nesta maquina antes desta
# fatia (nada a instalar, nada de rede), e o parser embutido detecta
# erro de sintaxe real (medido: "Missing closing '}'..." contra um
# fixture quebrado de proposito) sem precisar de nenhum modulo externo.
#
# Piso de varredura nao-vazia (GODS_LAWS.md GL-40): "git ls-files
# *.ps1" vazio reprova o estagio - um validador que nao encontra nada
# e imprime verde e exatamente o defeito que este projeto persegue.
#
# Loop arquivo-a-arquivo DENTRO do container, nunca um parse em lote
# que possa quebrar no meio (GODS_LAWS.md L-36): o script pwsh
# embutido abaixo envolve CADA ParseFile em try/catch proprio, conta
# encontrados/analisados/falharam, e so declara verde quando
# analisados == encontrados - um arquivo ilegivel ou uma excecao no
# meio da lista nunca esconde os arquivos que viriam depois dela.
#
# Docker ausente ou imagem fora do cache REPROVA o estagio, nao apenas
# avisa - decisao deliberada, nao o default do resto do arquivo.
# preci_selftest (tests/CMakeLists.txt) degrada em aviso quando falta
# clang-format/clang-tidy/cppcheck porque ele so re-verifica um portao
# que OUTRO lugar (o job `lint` do CI) tambem cobre; aqui nao ha
# segunda rede de protecao nenhuma antes do runner Windows real - um
# aviso perdido no meio da saida longa do preci.sh e, na pratica, o
# mesmo silencio que deixou passar os dois erros anteriores. Docker e a
# imagem em cache ja estao comprovados presentes nesta maquina (medido
# ao vivo antes desta fatia); obte-los uma vez e custo de setup, nao
# imposto recorrente. Nunca `docker pull` aqui (ver comentario de
# GLINTFX_PS_IMAGE acima) - so `docker image inspect` contra o cache.
#
# Ponto de montagem com o sufixo de relabel do SELinux (":z"): sem ele,
# o acesso do container ao bind mount e negado nesta maquina (SELinux
# enforcing, medido ao vivo por outro agente antes desta fatia).
stage_ps_syntax() {
    enumerate_tracked_ps1
    require_nonempty "sintaxe PowerShell" \
        || fail "estagio sintaxe PowerShell recusado (varredura vazia de *.ps1 rastreado - GATE-PS-SYNTAX, GODS_LAWS.md GL-40)"
    ps_syntax_sobre_files
}

# Estagio 1b sobre FILES ja escolhido (o --changed passa so' os .ps1 tocados).
ps_syntax_sobre_files() {
    command -v docker >/dev/null 2>&1 \
        || fail "estagio sintaxe PowerShell recusado (docker ausente - GATE-PS-SYNTAX nao degrada para aviso, ver comentario acima do estagio)"

    docker image inspect "$GLINTFX_PS_IMAGE" >/dev/null 2>&1 \
        || fail "estagio sintaxe PowerShell recusado (imagem '$GLINTFX_PS_IMAGE' fora do cache local - rode 'docker pull $GLINTFX_PS_IMAGE' manualmente uma vez; GATE-PS-SYNTAX nunca puxa sozinho)"

    scratch_dir="$(mktemp -d "${TMPDIR:-/tmp}/glintfx-ps-syntax-XXXXXX")" \
        || fail "mktemp -d falhou preparando o estagio de sintaxe PowerShell"

    cat > "$scratch_dir/check.ps1" <<'GLINTFX_PS_SYNTAX_EOF'
$ErrorActionPreference = 'Stop'
$root = '/glintfx-src'
$encontrados = $args.Count
$analisados = 0
$falharam = 0
foreach ($rel in $args) {
    $path = Join-Path $root $rel
    $tokens = $null
    $errors = $null
    try {
        $null = [System.Management.Automation.Language.Parser]::ParseFile($path, [ref]$tokens, [ref]$errors)
        $analisados++
        if ($errors.Count -gt 0) {
            $falharam++
            Write-Host "FALHOU: $rel"
            foreach ($e in $errors) {
                Write-Host "  linha $($e.Extent.StartLineNumber): $($e.Message)"
            }
        } else {
            Write-Host "ok: $rel"
        }
    } catch {
        $falharam++
        Write-Host "FALHOU (excecao ao ler/parsear $rel): $($_.Exception.Message)"
    }
}
Write-Host "GATE-PS-SYNTAX: encontrados=$encontrados analisados=$analisados falharam=$falharam"
if ($analisados -ne $encontrados) {
    Write-Host "GATE-PS-SYNTAX: cobertura perdida (analisados != encontrados) - GODS_LAWS.md L-36"
    exit 1
}
if ($falharam -gt 0) {
    exit 1
}
exit 0
GLINTFX_PS_SYNTAX_EOF

    if ! run_ps_container \
        -v "${ROOT_DIR}:/glintfx-src:ro,z" \
        -v "${scratch_dir}:/glintfx-scratch:ro,z" \
        "$GLINTFX_PS_IMAGE" \
        pwsh -NoProfile -NonInteractive -File /glintfx-scratch/check.ps1 "${FILES[@]}"
    then
        rm -rf "$scratch_dir"
        fail "estagio sintaxe PowerShell recusado (ver saida acima; GATE-PS-SYNTAX)"
    fi
    rm -rf "$scratch_dir"

    # CI-SPLIT-PER-OS D-A14 (item 2): o autoteste de prep.ps1 (piso do
    # Windows: guarda de versao do CMake vazia/antiga, sonda do cl.exe
    # com /Fo e /Fe dentro do temp) roda no MESMO container pwsh e no
    # MESMO estagio - so' parseia-lo nao provaria que o piso reprova.
    run_ps_container -v "${ROOT_DIR}:/glintfx-src:ro,z" "$GLINTFX_PS_IMAGE" \
        pwsh -NoProfile -NonInteractive -File /glintfx-src/tools/ci/windows/prep.ps1 -Autoteste \
        || fail "estagio sintaxe PowerShell recusado (prep.ps1 -Autoteste reprovou; ver saida acima; GATE-PS-SYNTAX)"
}

# -DGLINTFX_BUILD_TESTS=ON forced explicitly (defense in depth, not a
# replacement for the count floor in stage_ctest below): the option's
# own default is ${PROJECT_IS_TOP_LEVEL} (cmake/GlintfxOptions.cmake),
# which stays ON for every fresh configure of this script's OWN build
# directories - but a build directory left over from a manual
# `-DGLINTFX_BUILD_TESTS=OFF` reconfigure would otherwise silently keep
# that cached value on the next `cmake -S -B` here, and stage_ctest
# would then find zero tests. Forcing it removes that path entirely for
# THIS script's own build dirs; a developer who genuinely wants a
# tests-off build uses plain `cmake` directly, not preci.sh, whose
# entire purpose is running the test suite.
stage_configure() {
    cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -G Ninja "${CCACHE_CMAKE_ARGS[@]}" \
        -DCMAKE_BUILD_TYPE=Release -DGLINTFX_WERROR=ON -DGLINTFX_BUILD_TESTS=ON
}

stage_build() {
    cmake --build "$BUILD_DIR"
}

# The CI lint does not compile the tree: the `linux` job builds the same sources with the same GCC and -Werror, in every
# run. clang-tidy needs only the generated sources (Ninja also builds what their generators need), asked to Ninja, so a
# new generator joins by itself.
stage_build_lint() {
    if [ -z "$LINT_PARTE" ]; then
        stage_build
        return
    fi
    mapfile -t _bl_gerados < <(ninja -C "$BUILD_DIR" -t targets rule CUSTOM_COMMAND | grep -E '\.(h|hpp|c|cpp)$' | grep -v '^/')
    [ "${#_bl_gerados[@]}" -gt 0 ] || fail "fontes geradas: nenhuma no build.ninja (GODS_LAWS.md GL-40)"
    echo "fontes geradas: ${_bl_gerados[*]}"
    cmake --build "$BUILD_DIR" --target "${_bl_gerados[@]}"
}

# PRECI-CLANG-BUILD (stage 3b): the local mirror of the CI `clang` job
# (.github/workflows/ci.yml, "Clang (Fedora - segundo compilador, ...)").
# The CI builds the whole tree twice with clang++ and -DGLINTFX_WERROR=ON,
# shared and static, and runs the full test suite of each. Until this stage
# existed the local mirror compiled only with GCC, and a Clang-only warning
# reached the trunk with the mirror green at least three times between
# 30/09 and 30/10/2026 (-Wunused-const-variable; a warning in
# vertex_stream_test; -Wunneeded-internal-declaration in
# image_resolution_test, CI run 41147749287). Stage 3b is the BUILD half
# and runs in the full pipeline, in --fast and in --clang-only; the test
# half is stage 11 (stage_clang_ctest), in the full pipeline and in
# --clang-only only.
#
# What this mirror does NOT cover, on purpose:
#  - the differential oracle of the layers gate, which the CI shared leg
#    turns on: it runs only on the CI server, never on this machine
#    (GODS_LAWS.md GL-45 of the project); the guard O-13 of
#    tests/tools/check_layers_oracle.py fails if this script so much as
#    names the CMake option, so it is never named here;
#  - the CI preparation steps (floor.sh, prova_checkout.sh, rerun_guard);
#  - the environment: the CI job runs in fedora:latest as root, this stage
#    runs the host clang++ as the current user, through ccache when it is
#    on (the same clang 22.1.8 on 30/10/2026; a newer image can bring a
#    newer clang, with new warnings, before the host gets it);
#  - the test suite under Clang in --fast (stage 11).
# What it does MORE than the CI: `-k 0` (Ninja stops at the first failed
# edge by default, so one error could hide a second one in another
# translation unit) and one summary line per mode that counts the errors
# and names the files.
#
# No clang++ on PATH REFUSES by default; GLINTFX_PRECI_CLANG=skip turns
# that one case into a declared, printed skip (GODS_LAWS.md L-02, the same
# shape as GLINTFX_PRECI_WIN32=skip of stage 9).
clang_compiler_present() {
    command -v clang++ > /dev/null 2>&1
}

# Configures and builds <src> into <build> with clang++, -Werror and
# `-k 0`. Prints the build output without Ninja's progress lines and ONE
# summary line, always, even when it passes (GODS_LAWS.md GL-40):
#   clang[<mode>]: unidades=<entries of the compile database>
#   rc_configure=<n> rc_build=<n> erros=<n> passos=<last [k/n] printed>
#   arquivos_com_erro=[<files>]
# The counts come from clang_build_count. Returns 0 only with
# rc_configure=0, rc_build=0, erros=0 and unidades>0 (zero translation
# units is a broken scan, never a clean build). Never calls fail: the
# selftest observes the red without leaving.
clang_build_tree() {
    _cl_src="$1"; _cl_build="$2"; _cl_mode="$3"
    case "$_cl_mode" in
        compartilhado) _cl_flags=() ;;
        estatico) _cl_flags=(-DBUILD_SHARED_LIBS=OFF) ;;
        *) echo "clang[$_cl_mode]: modo desconhecido (esperado compartilhado|estatico)"; return 1 ;;
    esac
    mkdir -p "$_cl_build" || { echo "clang[$_cl_mode]: mkdir '$_cl_build' falhou"; return 1; }
    _cl_cfg_log="$_cl_build/preci-clang-configure.log"
    _cl_log="$_cl_build/preci-clang-build.log"
    : > "$_cl_log"
    _cl_rc_cfg=0
    cmake -S "$_cl_src" -B "$_cl_build" -G Ninja "${CCACHE_CMAKE_ARGS[@]}" \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++ "${_cl_flags[@]}" \
        -DGLINTFX_WERROR=ON -DGLINTFX_BUILD_TESTS=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
        > "$_cl_cfg_log" 2>&1 || _cl_rc_cfg=$?
    _cl_rc_build=nao-rodou
    if [ "$_cl_rc_cfg" = 0 ]; then
        _cl_rc_build=0
        cmake --build "$_cl_build" -- -k 0 > "$_cl_log" 2>&1 || _cl_rc_build=$?
        grep -v -E '^\[[0-9]+/[0-9]+\] ' "$_cl_log" || true
    else
        cat "$_cl_cfg_log"
    fi
    clang_build_count "$_cl_src" "$_cl_build"
    echo "clang[$_cl_mode]: unidades=$_cl_units rc_configure=$_cl_rc_cfg rc_build=$_cl_rc_build erros=$_cl_errors passos=${_cl_steps:-0/0} arquivos_com_erro=[${_cl_files% }]"
    [ "$_cl_rc_cfg" = 0 ] && [ "$_cl_rc_build" = 0 ] && [ "$_cl_errors" = 0 ] && [ "$_cl_units" -gt 0 ]
}

# Counts what the Clang build of <src> in <build> left behind, into four
# variables: _cl_units (entries of the compile database), _cl_errors
# (lines with "error:" in the build log), _cl_steps and _cl_files (the
# files named by an error, relative to <src>). _cl_steps is the LAST
# "[k/n]" Ninja printed in that call, not a count of finished edges: a
# build that succeeds can end at [n-1/n] (measured on 31/10/2026), and a
# build directory that already exists prints only the edges it reran.
clang_build_count() {
    _cc_src="$1"; _cc_log="$2/preci-clang-build.log"
    _cl_units=0
    if [ -f "$2/compile_commands.json" ]; then
        _cl_units="$(grep -c '"file":' "$2/compile_commands.json" || true)"
    fi
    _cl_errors="$(grep -c 'error:' "$_cc_log" || true)"
    _cl_steps="$(grep -o -E '^\[[0-9]+/[0-9]+\]' "$_cc_log" | tail -n 1 | tr -d '[]' || true)"
    _cl_files="$(grep -o -E '^[^ :]+\.(cpp|hpp|cc|h):[0-9]+:[0-9]+: (fatal )?error' "$_cc_log" \
        | sed -E -e "s#^${_cc_src}/##" -e 's#^(\.\./)+##' -e 's#:[0-9]+:[0-9]+: (fatal )?error$##' \
        | LC_ALL=C sort -u | tr '\n' ' ' || true)"
}

# Absent clang++: refuses, or the declared skip. Prints which, every time.
clang_presence_or_skip() {
    if clang_compiler_present; then
        return 0
    fi
    if [ "${GLINTFX_PRECI_CLANG:-}" = "skip" ]; then
        echo "estagio $1: PULADO POR DECLARACAO (GLINTFX_PRECI_CLANG=skip, clang++ ausente) - a prova do segundo compilador fica so no servidor"
        return 1
    fi
    fail "estagio $1 recusado: clang++ ausente do PATH - instalar o clang e' pedido ao lider (GL-14 do projeto), ou defina GLINTFX_PRECI_CLANG=skip para um pulo DECLARADO (PRECI-CLANG-BUILD, GODS_LAWS.md L-02)"
}

stage_clang_build() {
    clang_presence_or_skip 3b || return 0
    _cs_version="$(clang++ --version 2>&1 | head -n 1 || true)"
    echo "clang: $_cs_version"
    _cs_bad=""
    clang_build_tree "$ROOT_DIR" "$CLANG_BUILD_DIR" compartilhado || _cs_bad="$_cs_bad compartilhado"
    clang_build_tree "$ROOT_DIR" "$CLANG_STATIC_BUILD_DIR" estatico || _cs_bad="$_cs_bad estatico"
    [ -z "$_cs_bad" ] || fail "estagio 3b recusado (modo(s):${_cs_bad}): o segundo compilador do CI reprova esta arvore - ver os erros e as linhas clang[...] acima (PRECI-CLANG-BUILD)"
    echo "estagio 3b: os dois modos compilam com clang++ -Werror"
}

# Stage 11: the full test suite of both Clang builds. Needs stage 3b first.
stage_clang_ctest() {
    clang_presence_or_skip 11 || return 0
    _ck_bad=""
    for _ck_mode in compartilhado estatico; do
        if [ "$_ck_mode" = compartilhado ]; then _ck_dir="$CLANG_BUILD_DIR"; else _ck_dir="$CLANG_STATIC_BUILD_DIR"; fi
        _ck_count="$(count_ctest_tests "$_ck_dir")"
        require_nonempty_tests "ctest sob Clang ($_ck_mode)" "$_ck_count" \
            || fail "estagio 11 recusado (varredura vazia de testes no build Clang $_ck_mode - o estagio 3b rodou?)"
        ctest_executa --test-dir "$_ck_dir" --output-on-failure || _ck_bad="$_ck_bad $_ck_mode"
    done
    [ -z "$_ck_bad" ] || fail "estagio 11 recusado (modo(s):${_ck_bad}): a suite reprova sob Clang - ver acima (PRECI-CLANG-BUILD)"
}

# PORTAO-DE-ESTILO-CONTA-O-QUE-NAO-ANALISA (TODO.md INBOX, medido em
# 18/09/2026, passo 5 do plano da fatia F6 de NOEXCEPT-ALLOC-B8,
# /var/tmp/glintfx-f6-plano/plano-f6-portao.md): antes deste conserto,
# este estagio passava TODOS os 277 (hoje) arquivos rastreados por
# `enumerate_tracked_cpp` (inclusive os 69 que run-clang-tidy nunca
# analisa aqui - src/platform/win32/, tests/container/, testes soltos,
# tools/bench, tools/msvc-container, empacotamento/paridade) para
# run-clang-tidy DE UMA VEZ SO, e imprimia "clang-tidy: 277 arquivo(s)
# varrido(s))" como se cobertura real fosse essa - run-clang-tidy
# SILENCIOSAMENTE PULA cada arquivo fora do banco de compilacao deste
# container Linux (devolve vazio com sucesso), a mesma "varredura que
# processa em lote e pode crashar/pular no meio ESCONDE cobertura
# perdida" que GODS_LAWS.md L-36 do lider ja nomeia. Conserto: cruza a
# enumeracao com `compile_commands.json` do PROPRIO configure deste
# script (nao do CI - cada ambiente tem o banco que tem), analisa SO o
# que esta no banco, e o numero impresso e o numero REAL.
stage_tidy() {
    enumerate_tracked_cpp
    require_nonempty "clang-tidy" || fail "estagio clang-tidy recusado (varredura vazia)"
    tidy_sobre_files
}

# Estagio 4 sobre FILES ja escolhido (o --changed passa so' a lista do seletor).
# Decide, para FILES contra o banco de compilacao $1, o que o estagio
# clang-tidy faz. Funcao PURA: nunca chama fail, nunca roda clang-tidy,
# e por isso o --selftest a chama contra tests/preci_fixtures/tidy_banco/
# sem tocar no BUILD_DIR. Preenche IN_BANK, OUT_BANK e DB_ENTRIES.
# Codigos de retorno:
#   0  rodar: pelo menos um arquivo de FILES esta no banco
#   3  entregar: o banco tem entradas, FILES nao esta vazio e NENHUM
#      arquivo de FILES esta nele - esses arquivos so o lint do Windows
#      compila (o piso de varredura passa a ser conferido por ele)
#   4  recusar: o banco tem zero entradas (configure quebrado ou ilegivel)
#   5  recusar: nenhum arquivo para classificar (varredura vazia)
tidy_gate_decide() {
    gate_db="$1"; shift
    IN_BANK=()
    OUT_BANK=()
    EXACT_IN=()
    EXACT_LINES=""
    DB_ENTRIES="$(python3 -c '
import json
import sys

with open(sys.argv[1], encoding="utf-8") as handle:
    print(len(json.load(handle)))
' "$gate_db")" || return 4
    if [ "$DB_ENTRIES" -eq 0 ]; then
        return 4
    fi
    if [ "$#" -eq 0 ]; then
        return 5
    fi

    # Name-based match: decides whether to run, what goes to the Windows
    # lint and which arguments run-clang-tidy receives. Unchanged on purpose.
    bank_list="$(mktemp "${TMPDIR}/glintfx-tidy-bank.XXXXXX")"
    python3 -c '
import json
import sys

with open(sys.argv[1], encoding="utf-8") as handle:
    entries = json.load(handle)
for entry in entries:
    print(entry.get("file", ""))
' "$gate_db" >"$bank_list"

    for f in "$@"; do
        base="$(basename "$f")"
        if grep -qF "/${base}" "$bank_list" || grep -qxF "$base" "$bank_list"; then
            IN_BANK+=("$f")
        else
            OUT_BANK+=("$f")
        fi
    done
    rm -f "$bank_list"

    # Exact-path match: only for the count and the report (no_banco and the
    # reasons for each file outside the bank). Never changes what runs.
    EXACT_LINES="$(tidy_cruza_exato "$gate_db" "$ROOT_DIR" "$@")" || return 6
    while IFS=$'\t' read -r kind _rest; do
        if [ "$kind" = "IN" ]; then
            EXACT_IN+=("${_rest}")
        fi
    done <<< "$EXACT_LINES"

    if [ "${#IN_BANK[@]}" -gt 0 ]; then
        return 0
    fi
    return 3
}

# Carrega LINT_EXCLUSOES e valida cada linha contra os .cpp rastreados.
# Formato "caminho|motivo" (arquivo) ou "pasta/|motivo" (prefixo). Linha sem
# motivo ou que nao casa com nenhum .cpp rastreado reprova: linha morta e
# exclusao sem efeito, o mesmo defeito da excecao morta da paridade (GL-40).
lint_exclusoes_carrega() {
    [ -f "$LINT_EXCLUSOES" ] || fail "lista de exclusoes do lint ausente: $LINT_EXCLUSOES"
    tracked_cpp="$(git -C "$ROOT_DIR" ls-files -- '*.cpp')" \
        || fail "lint_exclusoes_carrega: 'git ls-files' falhou em '$ROOT_DIR' - exclusoes recusadas, nunca presumidas validas (GODS_LAWS.md GL-40)"
    nome_lista="$(basename "$LINT_EXCLUSOES")"
    EXCL_RULES=()
    line_no=0
    while IFS= read -r linha || [ -n "$linha" ]; do
        line_no=$((line_no + 1))
        case "$linha" in
            ''|'#'*) continue ;;
        esac
        regra="${linha%%|*}"
        motivo="${linha#*|}"
        if [ "$regra" = "$linha" ] || [ -z "$motivo" ]; then
            fail "$nome_lista:$line_no: formato 'caminho|motivo' (ou 'pasta/|motivo'); motivo obrigatorio"
        fi
        casou=0
        while IFS= read -r t; do
            case "$regra" in
                */) case "$t" in "$regra"*) casou=1 ;; esac ;;
                *) if [ "$t" = "$regra" ]; then casou=1; fi ;;
            esac
            if [ "$casou" -eq 1 ]; then break; fi
        done <<<"$tracked_cpp"
        if [ "$casou" -ne 1 ]; then
            fail "$nome_lista:$line_no: '$regra' nao casa com nenhum .cpp rastreado - linha morta recusada (GODS_LAWS.md GL-40)"
        fi
        EXCL_RULES+=("$regra")
    done < "$LINT_EXCLUSOES"
}

# Retorna 0 se o caminho $1 casa com alguma regra carregada por lint_exclusoes_carrega.
lint_exclusoes_casa() {
    excl_f="$1"
    for excl_regra in "${EXCL_RULES[@]}"; do
        case "$excl_regra" in
            */) case "$excl_f" in "$excl_regra"*) return 0 ;; esac ;;
            *) if [ "$excl_f" = "$excl_regra" ]; then return 0; fi ;;
        esac
    done
    return 1
}

# Classifies every file of $@ against the compile database $1 by exact
# real path. Prints "IN<TAB>file" or "OUT<TAB>reason<TAB>file". Python
# does the path work; bash only reads the lines back.
tidy_cruza_exato() {
    python3 -c '
import json
import os
import sys

db, root = sys.argv[1], sys.argv[2]
bank = set()
bank_names = set()
with open(db, encoding="utf-8") as handle:
    for entry in json.load(handle):
        path = entry.get("file", "")
        if not os.path.isabs(path):
            path = os.path.join(entry.get("directory", ""), path)
        bank.add(os.path.realpath(path))
        bank_names.add(os.path.basename(path))


def reason(name):
    if name.startswith("src/platform/win32/") or name.startswith("tests/win32_"):
        return "so Windows: o banco Linux nao compila este arquivo"
    if name.startswith("tests/container/"):
        return "fixture de container: roda dentro do Docker (GL-09), nao no banco deste host"
    if name.startswith(("tests/compile_fail/", "tests/precondition_fixtures/")):
        return "fixture de falha de compilacao: nao e alvo de executavel"
    if name.startswith(("tests/tools/", "tests/examples_pass/", "tests/embed", "tests/raw_link/", "tests/package/", "tests/parity/", "tests/fuzz/")):
        return "fixture ou harness de gate: nao e alvo deste configure"
    if name.startswith("tools/"):
        return "ferramenta fora dos alvos CMake deste configure"
    return "sem alvo CMake neste configure"


for name in sys.argv[3:]:
    path = name if os.path.isabs(name) else os.path.join(root, name)
    if os.path.realpath(path) in bank:
        print("IN\t" + name)
        continue
    why = reason(name)
    if os.path.basename(name) in bank_names:
        why += " (nome-base igual ao de arquivo do banco)"
    print("OUT\t" + why + "\t" + name)
' "$1" "$2" "${@:3}"
}

# Reads the file count from the header that run-clang-tidy prints before it
# analyses anything ("Running clang-tidy in N threads for X files out of Y").
# Prints X, or nothing when the header is absent.
tidy_conta_analisados() {
    sed -E -n '/^Running clang-tidy in [0-9]+ threads for [0-9]+ files out of [0-9]+ in compilation database/ { s/^Running clang-tidy in [0-9]+ threads for ([0-9]+) files .*/\1/p; q }' "$1"
}

# Prints the files outside the exact bank grouped by reason. The file list
# is shown only for the group with no catalogued reason.
tidy_imprime_fora_do_banco() {
    printf '%s\n' "$1" | grep '^OUT' | LC_ALL=C sort -t "$(printf '\t')" -k2,2 -k3,3 \
        | awk -F'\t' '
            function fecha() {
                printf "clang-tidy: fora do banco - %s: %d arquivo(s)\n", atual, n
                if (atual ~ /sem alvo CMake/) printf "%s\n", substr(lista, 2)
            }
            $2 != atual { if (atual != "") fecha(); atual = $2; n = 0; lista = "" }
            { n++; lista = lista "\n    " $3 }
            END { if (atual != "") fecha() }
        ' || true
}

# Publica a lista de arquivos entregues ao lint do Windows no caminho de
# PRECI_LISTA_FORA_DO_BANCO (CI: artefato lido pelo job windows-lint). Sem
# argumentos grava arquivo VAZIO, para o artefato existir sempre e o
# Windows distinguir "nada entregue" de "Linux nao rodou".
publica_lista_fora_do_banco() {
    [ -n "${PRECI_LISTA_FORA_DO_BANCO:-}" ] || return 0
    if [ "$#" -gt 0 ]; then
        printf '%s\n' "$@" >"$PRECI_LISTA_FORA_DO_BANCO"
    else
        : >"$PRECI_LISTA_FORA_DO_BANCO"
    fi
}

tidy_sobre_files() {
    tidy_sobre_files_em "$BUILD_DIR"
}

# Mesmo estagio com o diretorio de build como argumento. BUILD_DIR e' readonly
# neste script, por isso o --selftest chama esta forma contra um diretorio
# temporario com um compile_commands.json de fixture.
tidy_sobre_files_em() {
    tidy_classifica_em "$1"
    [ "$gate_rc" -eq 0 ] || return 0
    rodar=("${IN_BANK[@]}")
    esperados="${#EXACT_IN[@]}"
    # A slice may select only files whose name alone is in the bank (src/platform/win32/window_adapter.cpp): nothing to
    # split, and it goes on as the whole lint does, with 0 analysed. In a complete run an empty list is a defect.
    if [ -n "$LINT_PARTE" ] && { [ "${#EXACT_IN[@]}" -gt 0 ] || [ -z "${TIDY_DA_FATIA:-}" ]; }; then
        tidy_prova_divisao "${EXACT_IN[@]}"
        mapfile -t rodar < <(tidy_da_parte "$LINT_PARTE" "${EXACT_IN[@]}")
        esperados="${#rodar[@]}"
        echo "clang-tidy: parte $LINT_PARTE de 2: $esperados de ${#EXACT_IN[@]} arquivo(s) do banco"
        if [ "$esperados" -eq 0 ]; then
            echo "4: clang-tidy PULADO (lista de 1 arquivo, toda na parte 1)"
            return 0
        fi
    fi
    tidy_log="$build_dir_em/preci-tidy-run.log"
    rc_tidy=0
    run_tidy_batch "$build_dir_em" "$PRECI_JOBS" "${rodar[@]}" >"$tidy_log" 2>&1 || rc_tidy=$?
    cat "$tidy_log"

    # analisados vem do proprio run-clang-tidy (cabecalho), nunca de uma
    # segunda contagem nossa. Sem cabecalho, o numero nao e presumido.
    analisados="$(tidy_conta_analisados "$tidy_log")"
    [ -n "$analisados" ] || fail "estagio clang-tidy recusado: run-clang-tidy nao imprimiu a contagem 'Running clang-tidy in ... for N files' - analisados desconhecido, nao presumido (GODS_LAWS.md GL-40)"
    echo "clang-tidy: encontrados=${#FILES[@]} no_banco=${#EXACT_IN[@]} analisados=$analisados fora_do_banco=$(( ${#FILES[@]} - ${#EXACT_IN[@]} ))"
    [ "$analisados" = "$esperados" ] || fail "estagio clang-tidy recusado: analisados=$analisados != no_banco=$esperados (o run-clang-tidy analisou conjunto diferente do banco de compilacao - GODS_LAWS.md L-36)"
    return "$rc_tidy"
}

# The CI lint runs in two parallel jobs, and PRECI_LINT_PARTE (1/2 or 2/2) says which one this is. Part 1 runs every
# stage and the odd files of clang-tidy; part 2 only the even files. The local run is always whole, so it refuses a part.
LINT_PARTE=""
lint_parte_ler() {
    case "${PRECI_LINT_PARTE:-}" in
        "") LINT_PARTE=""; return 0 ;;
        1/2|2/2) LINT_PARTE="${PRECI_LINT_PARTE%/2}" ;;
        *) fail "PRECI_LINT_PARTE invalida: '$PRECI_LINT_PARTE' (use 1/2 ou 2/2)" ;;
    esac
    [ -n "${GITHUB_ACTIONS:-}" ] || fail "PRECI_LINT_PARTE so' vale no CI: o lint local roda inteiro"
}

# Runs the stage in $1 in the whole lint and in part 1.
na_parte_1() {
    if [ "$LINT_PARTE" = 2 ]; then
        echo "PULADO (parte 2 do lint do CI: $1 roda na parte 1)"
        return 0
    fi
    "$1"
}

tidy_da_parte() {
    _tp_parte="$1"; shift
    _tp_i=0
    for _tp_f in "$@"; do
        _tp_i=$((_tp_i + 1))
        [ $(( (_tp_i - 1) % 2 + 1 )) -ne "$_tp_parte" ] || printf '%s\n' "$_tp_f"
    done
}

# Both parts together are the whole list, no file twice, and no part is empty when there are two files or more.
tidy_prova_divisao() {
    [ "$#" -gt 0 ] || fail "divisao do clang-tidy recusada: 0 arquivo(s) no banco (GODS_LAWS.md GL-40)"
    _td_1="$(tidy_da_parte 1 "$@")"
    _td_2="$(tidy_da_parte 2 "$@")"
    [ -n "$_td_1" ] || fail "divisao do clang-tidy recusada: parte 1 de 2 vazia"
    [ -n "$_td_2" ] || [ "$#" -eq 1 ] || fail "divisao do clang-tidy recusada: parte 2 de 2 vazia"
    [ "$(printf '%s\n' "$_td_1" ${_td_2:+"$_td_2"} | LC_ALL=C sort)" = "$(printf '%s\n' "$@" | LC_ALL=C sort)" ] \
        || fail "divisao do clang-tidy recusada: a uniao das partes nao e' a lista de $# arquivo(s)"
}

# Classifies FILES against the compile database of $1, prints the report and publishes the list handed to the Windows
# lint. Leaves gate_rc (0 run, 3 all handed over), IN_BANK and EXACT_IN; refuses everything else.
tidy_classifica_em() {
    build_dir_em="$1"
    compile_db="$build_dir_em/compile_commands.json"
    [ -f "$compile_db" ] || fail "estagio clang-tidy recusado: $compile_db ausente (configure nao rodou ainda)"

    gate_rc=0
    tidy_gate_decide "$compile_db" "${FILES[@]}" || gate_rc=$?
    case "$gate_rc" in
        4) fail "estagio clang-tidy recusado: banco de compilacao sem entradas ou ilegivel ($compile_db) - configure quebrado (GODS_LAWS.md GL-40)" ;;
        5) fail "estagio clang-tidy recusado: 0 arquivo(s) para classificar (GODS_LAWS.md GL-40, piso de varredura nao-vazia)" ;;
        6) fail "estagio clang-tidy recusado: cruzamento exato com o banco de compilacao falhou ($compile_db) (GODS_LAWS.md GL-40)" ;;
    esac

    tidy_imprime_fora_do_banco "$EXACT_LINES"

    # Entrega ao lint Windows (LINT-WIN-UNIVERSO): TODO arquivo fora do banco
    # Linux, em qualquer modo, menos os de src/, que o Windows ja analisa pelo
    # proprio universo (contar duas vezes seria ruido). O Windows reprova se
    # algum arquivo entregue nao estiver no banco dele, com o nome do arquivo.
    lint_exclusoes_carrega
    entregues=()
    excluidos=()
    for f in "${OUT_BANK[@]}"; do
        case "$f" in
            src/*) continue ;;
        esac
        if lint_exclusoes_casa "$f"; then
            excluidos+=("$f")
        else
            entregues+=("$f")
        fi
    done
    echo "clang-tidy: ${#excluidos[@]} arquivo(s) excluido(s) do lint pela lista versionada ($LINT_EXCLUSOES), nao entregue(s) ao Windows"

    if [ "$gate_rc" -eq 3 ]; then
        # Todos os arquivos estao fora do banco Linux: passa declarando a entrega. O Windows reprova se algum
        # arquivo entregue nao estiver no banco dele, com o nome do arquivo (ci.yml, windows-lint).
        [ "${#EXACT_IN[@]}" -eq 0 ] || fail "estagio clang-tidy recusado: casamentos divergem (0 no banco por nome-base, ${#EXACT_IN[@]} no banco exato) (GODS_LAWS.md L-36)"
        publica_lista_fora_do_banco "${entregues[@]}"
        lista_virgulas="$(printf '%s, ' "${entregues[@]}")"
        echo "clang-tidy: encontrados=${#FILES[@]} no_banco=0 analisados=0 fora_do_banco=${#FILES[@]}"
        echo "clang-tidy: ${#entregues[@]} arquivo(s) fora do banco Linux, entregues ao lint do Windows: ${lista_virgulas%, }"
        return 0
    fi

    # Pelo menos um arquivo no banco: roda o que esta no banco e entrega os de fora.
    publica_lista_fora_do_banco "${entregues[@]}"
}

# The two batch calls of stages 4 and 5, with the degree as an explicit
# argument (PRECI-LINT-JOBS): the selftest calls them against stub tools
# and reads the -j that arrives.
run_tidy_batch() {
    _tb_build="$1"; _tb_jobs="$2"; shift 2
    require_jobs "$_tb_jobs" "run_tidy_batch"
    run-clang-tidy -p "$_tb_build" -quiet -j "$_tb_jobs" "$@"
}

# cppcheck -j: the same findings as the serial run, measured on
# 31/10/2026 over the whole tracked tree and over the dirty fixture (this
# stage never enables unusedFunction, the one check that needs to see
# every file in one process; see the --enable note below).
run_cppcheck_batch() {
    _cb_build="$1"; _cb_jobs="$2"; shift 2
    require_jobs "$_cb_jobs" "run_cppcheck_batch"
    cppcheck -j "$_cb_jobs" --enable=warning,performance,portability --inline-suppr \
        --error-exitcode=1 --suppress=missingIncludeSystem --std=c++20 \
        -I "$ROOT_DIR/include" -I "$_cb_build/generated/include" -I "$ROOT_DIR/src" \
        "$@"
}

# --enable is deliberately warning,performance,portability, NOT `all`:
# --enable=all also turns on `style` (opinion-grade findings like
# "consider std::find_if instead of this loop" - not a bug) and
# `unusedFunction` (which false-positives on any function only used
# from a translation unit outside whatever file list gets passed in a
# single invocation, e.g. tests/embed_name_collision/dummy.cpp's
# dummy_symbol - it IS used, from a sibling TU cppcheck never sees
# here). CONTRACT.md's own gate philosophy is "0 security/bugprone
# errors", not zero style opinions; measured both ways building this
# slice before choosing this flag.
#
# -I "$ROOT_DIR/src" (LINT-CONTAINER-SMOKES, TODO.md): without it,
# cppcheck could never resolve a bare "platform/wayland/..." #include -
# the exact form every tests/container/*.cpp fixture uses to reach the
# adapters it fixture-tests (tests/container/CMakeLists.txt's own OBJECT
# library needs the identical -I for the SAME reason, on the CMake
# side) - so those fixtures were being scanned half-blind. Measured live
# before/after adding it (whole tracked *.cpp/*.hpp tree, 485 files):
# BEFORE, 0 findings; AFTER, 4 - all four pre-existing, all OUTSIDE
# tests/container/ (src/platform/loop/loop_ports.hpp:71/:73
# uninitMemberVarNoCtor, src/platform/loop/loop_facade.cpp:209
# passedByValue, tests/gfss_specificity_test.cpp:81
# uninitMemberVarNoCtor) - cppcheck could only reach them once -I src let
# it follow the same #include chain deeper. GODS_LAWS.md L-63/L-32: a
# finding OUTSIDE this fatia's own tests/container/ is not fixed here
# (that would be unrelated src/ code changed by a lint-scope fatia) -
# it is logged in TODO.md's INBOX instead, one line each, undecided. ⚠
# CONSEQUENCE, undeclared nowhere else: this makes stage_cppcheck (and
# therefore a plain `tools/preci.sh`/CI run) newly RED today, on
# pre-existing code this fatia's own scope does not cover - not
# suppressed, not silently downgraded, because either of those would
# defeat the exact "cppcheck could not see this before" gap -I src
# exists to close.
stage_cppcheck() {
    enumerate_tracked_cpp_hpp
    require_nonempty "cppcheck" || fail "estagio cppcheck recusado (varredura vazia)"
    run_cppcheck_batch "$BUILD_DIR" "$PRECI_JOBS" "${FILES[@]}"
}

# .clang-tidy's own header comment states the policy: every
# NOLINT/NOLINTNEXTLINE carries a `reason:` justification on the same
# line. A suppression with no recorded reason is not auditable later,
# which is exactly the failure mode a NOLINT is supposed to be an
# EXCEPTION to, not a habit.
#
# CONTAINER-LEAK-COUNTER, measured: `grep -n 'NOLINT'` alone flags any
# line that merely MENTIONS the word, not only a real directive -
# tests/container/alloc_counter_hook.cpp:250 is a comment PARAGRAPH
# explaining why each cast has its own NOLINTNEXTLINE right above it
# (so clang-format re-wrapping never separates marker from line), and
# clang-format's own re-wrap happened to land the word "NOLINTNEXTLINE"
# at the start of that one physical line - prose, not a directive.
#
# What actually distinguishes them is NOT the line's own shape (both
# "// NOLINTNEXTLINE(check) reason: ..." and the line 250 prose start
# their comment with the same word) - it is ADJACENCY, which is also
# exactly what clang-tidy itself keys on. Probed empirically against
# the real clang-tidy binary: a NOLINTNEXTLINE comment suppresses the
# diagnostic on the SINGLE physical line right after it, full stop; if
# that next line is itself another `//` comment (as with line 250,
# whose neighbour is line 251, more prose), the directive is INERT -
# clang-tidy never treats it as live, confirmed by reproducing the
# exact wrapped-paragraph shape in front of a real int-to-ptr cast and
# watching the diagnostic still fire, unsuppressed. Repo-wide (git
# grep -n 'NOLINT' -- '*.cpp' '*.hpp' '*.h' at commit time, 62
# occurrences, L-17 gemeo): line 250 is the ONLY one whose next
# physical line is a `//` comment - every real directive is adjacent
# to real code (or, for NOLINT/NOLINTBEGIN/NOLINTEND, is not a
# NEXTLINE form at all, so adjacency does not apply the same way).
#
# So, probed against the real clang-tidy binary on 18/12/2026 (a scratch
# file, modernize-use-nullptr): a directive is live only where clang-tidy
# acts on it, and each form is judged by that rule.
# - NOLINTBEGIN / NOLINTEND: always candidates, wherever they sit. A
#   NOLINTBEGIN on a comment-only line opens a range that suppresses the
#   code after it (measured), so it is a live directive, not prose.
# - NOLINTNEXTLINE: a candidate only when the next physical line is NOT
#   itself a bare `//` comment (nor blank) - that is what it applies to
#   (measured: a NEXTLINE followed by a comment suppresses nothing).
# - bare NOLINT: suppresses only its OWN physical line (measured), so it
#   is a candidate only when that line carries code. On a comment-only
#   line it is inert prose - the case this gate used to over-report.
# A comment-only NOLINT is inert for clang-tidy as well, so it protects
# nothing. NOLINT-INERTE: an inert line whose comment (from the first `//`)
# STARTS with NOLINT or NOLINTNEXTLINE followed by `(` or ` reason:` was
# written as a directive, and the gate refuses it. Prose that only mentions
# the word, or opens with it and goes on in words, is still discarded.
# A candidate still MUST carry `reason:` on its own line, parens or not
# - dropping the check list never exempts it.
stage_nolint_justification() {
    enumerate_tracked_cpp_hpp
    require_nonempty "NOLINT-justification" || fail "estagio NOLINT recusado (varredura vazia)"
    nolint_sobre_files
}

# Estagio 5b sobre FILES ja escolhido (o --changed passa so' a lista do seletor).
nolint_sobre_files() {
    offenders=""
    dead=""
    # `^([^/]|/[^/])*` keeps the match on the first `//` of the line.
    local dead_re='^([^/]|/[^/])*//+[[:space:]]*NOLINT(NEXTLINE)?(\(| reason:)'
    directive_count=0
    inert_count=0
    for f in "${FILES[@]}"; do
        while IFS= read -r match; do
            lineno="${match%%:*}"
            content="${match#*:}"
            is_candidate=1
            own_trimmed="${content#"${content%%[![:space:]]*}"}"
            # Each form is live only where clang-tidy acts on it (probed, 18/12/2026):
            # range markers always; NEXTLINE only over code; bare NOLINT only on its own code line.
            case "$content" in
                *NOLINTBEGIN* | *NOLINTEND*) ;;
                *NOLINTNEXTLINE*)
                    nextline=$(sed -n "$((lineno + 1))p" "$ROOT_DIR/$f")
                    trimmed="${nextline#"${nextline%%[![:space:]]*}"}"
                    case "$trimmed" in
                        "" | //*) is_candidate=0 ;;
                    esac
                    ;;
                *)
                    case "$own_trimmed" in
                        "" | //*) is_candidate=0 ;;
                    esac
                    ;;
            esac
            if [ "$is_candidate" -eq 1 ]; then
                directive_count=$((directive_count + 1))
                case "$content" in
                    *reason:*) ;;
                    *) offenders="${offenders}${f}:${lineno}:${content}"$'\n' ;;
                esac
            else
                inert_count=$((inert_count + 1))
                if [[ "$content" =~ $dead_re ]]; then
                    dead="${dead}${f}:${lineno}:${content}"$'\n'
                fi
            fi
        done < <(grep -n 'NOLINT' "$ROOT_DIR/$f" 2>/dev/null || true)
    done
    echo "NOLINT-justification: ${directive_count} diretiva(s) real(is) varrida(s), ${inert_count} mencao(oes) inerte(s)/prosa descartada(s) (nao adjacente a codigo)"
    # Both lists are printed before refusing, so one run shows everything.
    printf '%s' "$offenders" >&2
    if [ -n "$dead" ]; then
        printf '%s' "$dead" | sed 's/^/NOLINT inerte: /' >&2
        [ -n "$offenders" ] || fail "diretiva NOLINT inerte: nao alcanca codigo (ponha diretiva e justificativa na linha que alcanca o codigo)"
    fi
    if [ -n "$offenders" ]; then
        fail "NOLINT sem justificativa 'reason:' na mesma linha (ver .clang-tidy)"
    fi
    echo "NOLINT-justification: ok"
}

# NOEXCEPT-ALLOC-B8 fatia F6 (GODS_LAWS.md GL-22: "nenhuma excecao
# cruza a API publica"; docs/api-conventions.md R3): espelho local do
# ctest case noexcept_alloc_test (tests/CMakeLists.txt) - roda como
# estagio de LINT porque nao depende de build nenhum (o portao le
# texto-fonte, nao binario), entao mora em --lint-only (que nunca
# chega a stage_ctest) e no pipeline completo, ambos ANTES do build
# gastar tempo num defeito que o texto sozinho ja denuncia.
stage_noexcept_alloc() {
    python3 "$ROOT_DIR/tests/tools/check_noexcept_alloc.py" "$ROOT_DIR"
}

# GODS_LAWS.md GL-23 portao 4. The scan covers the full history of HEAD
# (a secret added in one commit and removed in the next is still found)
# and no other branch: without --log-opts gitleaks reads every local
# branch, and a finding in another session's branch stopped this one
# (decision of the leader, 27/12/2026). --remerge-diff also shows what was
# written inside a merge commit itself, except in a merge of 3 or more
# parents (the history has none).
# .gitleaksignore carries the two known documentation false positives
# (CONTRACT.md 7.1's deliberately-fake example key). gitleaks has no
# option for its own parallelism: it gets the degree through the
# GOMAXPROCS that apply_preci_jobs exports.
stage_gitleaks() {
    gitleaks detect --no-banner --source "$ROOT_DIR" --log-opts="--remerge-diff HEAD"
}

# GATE-CONT-LINK (CONT-WARMUP C-7, revisao-cont-warmup-c6.md CRITICO-3,
# GODS_LAWS.md GL-09/L-17/L-36/GL-40): a QUINTA vez que "lista de fontes
# mantida a mao em tests/container/Containerfile" mordeu - desta vez o
# atomo novo is_incoming_poll_connection_fatal() (C-6) nunca entrou nas
# 22 fixtures que precisavam dele, e nem `preci.sh --fast` nem
# `--sanitizer-only` (as duas rodadas que a C-6 de fato rodou antes do
# commit) tocam nenhuma fixture de container - so' um `docker build`
# real, ou o script que reproduz os mesmos g++/ld fora do Docker, revela
# o problema (check_container_fixture_link.py's own header comment tem
# o relato completo). Este estagio roda EXATAMENTE o mesmo tests/
# container/prepare_arch_ports_fixture.sh que .github/workflows/ci.yml's
# own job `wayland-container` chama ANTES do `docker build` - nenhuma
# logica duplicada (GODS_LAWS.md L-17 "gemeo"): estagia a arvore real,
# confere os #include (check_container_fixture_includes.py) e LIGA de
# verdade as 23 invocacoes g++/gcc do estagio arch-ports-builder
# (check_container_fixture_link.py --exec) contra ela. Quando o host
# nao tem os pacotes wayland de desenvolvimento, o proprio script
# declara e CONTA o pulo (rc=77 tratado como sucesso por verify_
# fixture_link() - nunca um pulo silencioso) e devolve 0 mesmo assim;
# esta funcao so' precisa reprovar quando o script de fato reprova.
#
# CUSTO MEDIDO 23/09/2026, maquina de desenvolvedor: ~3m30s de parede
# (23 invocacoes g++/gcc reais, nenhuma cacheada) - mais que DOBRA o
# tempo tipico de `preci.sh --fast` (~3min) se entrasse no estagio 6
# (ctest completo, que roda incondicionalmente em --fast). NAO fica
# barato o bastante para --fast: segue o MESMO padrao que sanitizer/
# debug/win32-link ja usam (estagios 7/8/9) - so' entra na RODADA
# COMPLETA (`preci.sh` sem flag), pulado sob `--fast`, com seu proprio
# modo standalone (--container-link-only) para quem precisa rodar so'
# este estagio.
stage_container_link() {
    sh "${ROOT_DIR}/tests/container/prepare_arch_ports_fixture.sh" "$ROOT_DIR" ||
        fail "estagio container-link recusado: prepare_arch_ports_fixture.sh reprovou (ver acima) - GATE-CONT-LINK, GODS_LAWS.md L-17/L-36/GL-40"
}

# PRECI-LINT-JOBS (GODS_LAWS.md L-11 global, section 5: at most 13 threads
# and 3 cores always free on this machine; plus the leader's quota of 8
# cores while the machine is shared with another project, which reaches
# this script through the caller's CMAKE_BUILD_PARALLEL_LEVEL): ONE degree
# for every parallel tool this script starts (run-clang-tidy, cppcheck,
# every `cmake --build`, the nested ones included, and gitleaks), picked
# once in main() by apply_preci_jobs. The containers the test suite starts
# are outside it: their processes belong to the docker daemon, not to this
# script. Measured on 30/10/2026 before it existed: run-clang-tidy
# started 16 workers whatever the caller exported (its default is Python's
# cpu_count, which ignores the environment and the CPU affinity), cppcheck
# ran on one core, and a `cmake --build` with the variable unset took
# Ninja's own default (nproc + 2). The rule: CMAKE_BUILD_PARALLEL_LEVEL when
# the caller set it (a positive integer, capped at nproc; the CI jobs set it
# to the nproc of their runner); otherwise nproc - 3, at least 1 and at most
# 13. Anything else is REFUSED, never replaced by a default in silence (the
# same closed refusals as pick_ctest_jobs below). Pure function, for the
# selftest: prints the degree, or "RECUSA: <reason>" with status 1.
pick_preci_jobs() {
    requested="$1"; nproc_now="$2"
    case "$nproc_now" in
        ''|*[!0-9]*|0) echo "RECUSA: nproc ilegivel ('$nproc_now')"; return 1 ;;
    esac
    case "$requested" in
        '')
            cap=$((nproc_now - 3))
            [ "$cap" -gt 13 ] && cap=13
            [ "$cap" -lt 1 ] && cap=1
            echo "$cap"
            return 0
            ;;
        *[!0-9]*|0*)
            echo "RECUSA: CMAKE_BUILD_PARALLEL_LEVEL='$requested' nao e' um inteiro positivo sem zero a esquerda"
            return 1
            ;;
    esac
    # Past 18 digits the number may not fit the 64-bit integer of `[ -gt ]`,
    # which then errors out (status 2), and the else branch below would hand
    # the raw request on (measured on 31/10/2026 with 20 digits). A request
    # that long is above any nproc, so it is capped like the others.
    if [ "${#requested}" -gt 18 ] || [ "$requested" -gt "$nproc_now" ]; then
        echo "$nproc_now"
    else
        echo "$requested"
    fi
}

# Picks the degree and EXPORTS it as CMAKE_BUILD_PARALLEL_LEVEL: that is
# what makes every `cmake --build` of this script, and every nested build
# the test suite starts, take it. And as GOMAXPROCS, for gitleaks: it runs
# a fixed 40 goroutines (semgroup.NewGroup(ctx, 40), detect/detect.go of
# v8.30.0) with no option to change it, on as many threads as GOMAXPROCS,
# whose default is every core (measured on 31/10/2026: 16 running threads
# without it, 8 with GOMAXPROCS=8). A GOMAXPROCS the caller set is
# replaced as well: there is one degree. Printed on every run, in every mode.
apply_preci_jobs() {
    _pj_requested="${CMAKE_BUILD_PARALLEL_LEVEL:-}"
    _pj_nproc="$(nproc 2> /dev/null || true)"
    PRECI_JOBS="$(pick_preci_jobs "$_pj_requested" "$_pj_nproc")" \
        || fail "grau de paralelismo recusado: $PRECI_JOBS (PRECI-LINT-JOBS)"
    export CMAKE_BUILD_PARALLEL_LEVEL="$PRECI_JOBS"
    export GOMAXPROCS="$PRECI_JOBS"
    echo "paralelismo do preci: $PRECI_JOBS (CMAKE_BUILD_PARALLEL_LEVEL pedido=${_pj_requested:-<vazio>}, nproc=$_pj_nproc; vale para todo cmake --build, inclusive os aninhados, e' o -j do run-clang-tidy e do cppcheck e o GOMAXPROCS do gitleaks)"
}

# The degree is checked again where it is used: a caller that forgets it,
# or passes garbage, fails loud instead of falling back to the tool's own
# default (every core of the machine, for run-clang-tidy).
require_jobs() {
    case "$1" in
        ''|*[!0-9]*|0*) fail "$2: grau de paralelismo invalido ('$1') - recusado, nunca o padrao da ferramenta (PRECI-LINT-JOBS)" ;;
    esac
}

# A5 etapa 2 (docs/plano-ci-split-per-os.md 4.8): grau do ctest LOCAL. Padrao
# SERIAL (1): nao ha medida local que mande outra coisa, e o P1 (paralelo x
# serial, conjunto de aprovados identico) e' medido nos runners do CI. Quem
# pede paralelo exporta GLINTFX_CTEST_JOBS=N, e o pedido e' LIMITADO pela
# L-11 global (secao 5): no maximo 13 threads, 3 nucleos sempre livres
# (N <= nproc - 3), e RECUSADO (nunca "roda assim mesmo") se houver container
# no ar (`docker ps` nao vazio) ou se MemAvailable < 10 GiB (o piso de RAM
# livre). Num runner do CI (sexto argumento "runner") o pedido vale inteiro:
# a L-11 e' da maquina do lider. Funcao pura: recebe os fatos ja medidos, para o selftest.
# Saida: o grau, ou "RECUSA: <motivo>" com codigo 1.
pick_ctest_jobs() {
    requested="$1"; nproc_now="$2"; docker_state="$3"; mem_avail_kb="$4"; other_builds="$5"
    case "$requested" in
        ''|1) echo 1; return 0 ;;
        *[!0-9]*|0) echo "RECUSA: GLINTFX_CTEST_JOBS='$requested' nao e' um inteiro positivo"; return 1 ;;
    esac
    if [ "${6:-}" = runner ]; then echo "$requested"; return 0; fi
    # Toda recusa e' FECHADA: fato ausente, vazio ou nao numerico RECUSA, nunca
    # libera (I2, CTO 29/09: `docker ps | wc -l` com o docker falhando dava 0 e
    # MemAvailable vazio fazia o `[ -lt ]` dar erro e liberar o paralelo).
    case "$docker_state" in
        absent|0) ;;
        erro) echo "RECUSA: docker presente mas 'docker ps' falhou - nao se sabe se ha container no ar (plano 4.8, item 5)"; return 1 ;;
        *[!0-9]*|'') echo "RECUSA: estado do docker ilegivel ('$docker_state')"; return 1 ;;
        *) echo "RECUSA: ha $docker_state container(s) no ar (docker ps nao vazio) - rodada paralela exige a maquina isolada (plano 4.8, item 5)"; return 1 ;;
    esac
    case "$mem_avail_kb" in
        ''|*[!0-9]*) echo "RECUSA: MemAvailable ilegivel ('$mem_avail_kb') - sem o fato nao se libera o paralelo"; return 1 ;;
    esac
    if [ "$mem_avail_kb" -lt 10485760 ]; then
        echo "RECUSA: MemAvailable=$((mem_avail_kb / 1024)) MiB, abaixo do piso de 10 GiB livres da L-11"
        return 1
    fi
    case "$other_builds" in
        0) ;;
        erro|'') echo "RECUSA: nao foi possivel varrer os processos - nao se sabe se ha outro build do projeto no ar (plano 4.8, item 5)"; return 1 ;;
        *[!0-9]*) echo "RECUSA: contagem de builds no ar ilegivel ('$other_builds')"; return 1 ;;
        *) echo "RECUSA: ha $other_builds processo(s) cmake/ctest/ninja da maquina no ar (fora da arvore do preci) - nenhum outro build pode rodar junto (plano 4.8, item 5)"; return 1 ;;
    esac
    case "$nproc_now" in ''|*[!0-9]*) echo "RECUSA: nproc ilegivel ('$nproc_now')"; return 1 ;; esac
    cap=$((nproc_now - 3))
    [ "$cap" -gt 13 ] && cap=13
    [ "$cap" -lt 1 ] && cap=1
    # The 18-digit guard of pick_preci_jobs: past it `[ -gt ]` errors out.
    if [ "${#requested}" -gt 18 ] || [ "$requested" -gt "$cap" ]; then
        echo "$cap"
    else
        echo "$requested"
    fi
}

# Conta processos cmake/ctest/ninja/ninja-build da MAQUINA (qualquer caminho:
# relativo, /usr/bin/ninja-build, copia em /var/tmp), a partir de UMA listagem
# `ps -eo pid=,ppid=,args=` ja capturada (funcao pura, para o selftest), EXCETO a
# arvore de processos do proprio preci ($2 e seus descendentes, pela cadeia de
# ppid). So' builtins do bash sobre o texto: nenhum processo por item, nada de
# pgrep (acha a si mesmo), `read -r` em vez de `set --` (que expande glob).
# Listagem vazia = "erro" (um ps que nao lista nem o init nao serve de evidencia).
count_project_builds() {
    listing="$1"; self_pid="$2"
    [ -n "$listing" ] || { echo erro; return 0; }
    declare -A ppid_of cmd_of
    while IFS= read -r line; do
        read -r pid ppid cmd _ <<<"$line"
        [ -n "$pid" ] || continue
        ppid_of[$pid]="$ppid"
        cmd_of[$pid]="$cmd"
    done <<EOF_PS
$listing
EOF_PS
    n=0
    for pid in "${!cmd_of[@]}"; do
        case "${cmd_of[$pid]##*/}" in
            cmake|ctest|ninja|ninja-build) ;;
            *) continue ;;
        esac
        cur="$pid"; propria=0; passos=0
        while [ -n "$cur" ] && [ "$cur" != 0 ] && [ "$passos" -lt 64 ]; do
            if [ "$cur" = "$self_pid" ]; then propria=1; break; fi
            cur="${ppid_of[$cur]:-}"; passos=$((passos + 1))
        done
        [ "$propria" = 1 ] || n=$((n + 1))
    done
    echo "$n"
}

# Fatos MEDIDOS agora para pick_ctest_jobs (so' quando o paralelo foi pedido).
# docker: "absent" (nao instalado: 0 legitimo), "erro" (instalado e falhando) ou N.
docker_state_now() {
    command -v docker >/dev/null 2>&1 || { echo absent; return 0; }
    if out="$(docker ps -q 2>/dev/null)"; then
        if [ -z "$out" ]; then echo 0; else printf '%s\n' "$out" | grep -c .; fi
    else
        echo erro
    fi
}

# The same aggregate the CI prints (tests/tools/ctest_aggregate.py, same
# ruler: declared/executed/passed/failed/skipped, heavy tests, slack P2),
# read from the JUnit this run just wrote, then the comparison of every
# test's duration with the last GREEN run of the same mode. Runs AFTER the
# MEASURED-COLLECTOR block above on purpose: `ctest -N` rewrites
# LastTest.log. The scope line of both is printed even at zero.
# Cache state of the ctest stage, for the comparison with the last green
# run (cto-review, 30/09/2026: the same 9 nested-build tests take 44.7 s
# with a hot cache and 147.4 s with it off or cold, 3.3x, above the 3x
# limit). The state is "desligado", "ligado-quente" (hit rate of THIS
# stage's compiles >= 80%, or zero compiles) or "ligado-frio". Only
# desligado/desligado and quente/quente runs are compared.
ccache_counts() {
    if [ "$CCACHE_STATE" != "ligado" ]; then
        echo "0 0"
        return 0
    fi
    ccache --print-stats | awk -F'\t' \
        '$1=="direct_cache_hit"||$1=="preprocessed_cache_hit"{h+=$2} $1=="cache_miss"{m+=$2} END{print h+0, m+0}'
}

ccache_run_state() {
    set -- $1 $(ccache_counts)
    _cc_hits=$(( $3 - $1 )); _cc_misses=$(( $4 - $2 ))
    _cc_calls=$(( _cc_hits + _cc_misses ))
    if [ "$CCACHE_STATE" != "ligado" ]; then
        echo "estado=desligado acerto=na chamadas=0"
    elif [ "$_cc_calls" -eq 0 ]; then
        echo "estado=ligado-quente acerto=na chamadas=0"
    elif [ $(( _cc_hits * 100 / _cc_calls )) -ge 80 ]; then
        echo "estado=ligado-quente acerto=$(( _cc_hits * 100 / _cc_calls )) chamadas=$_cc_calls"
    else
        echo "estado=ligado-frio acerto=$(( _cc_hits * 100 / _cc_calls )) chamadas=$_cc_calls"
    fi
}

# Default folder for per-stage timing and the green-run baseline: the .trabalho of the MAIN
# checkout, so a preci run in a separate worktree writes to the same place as one run in the
# main root. --git-common-dir is the main .git folder; its parent is the main root.
preci_tempos_default() {
    _pt_common="$(git -C "$ROOT_DIR" rev-parse --path-format=absolute --git-common-dir)" \
        || fail "nao foi possivel localizar a raiz principal do repositorio (tempos por estagio)"
    echo "$(dirname "$_pt_common")/.trabalho/preci-tempos"
}

preci_tempos_dir() {
    echo "${GLINTFX_PRECI_TEMPOS_DIR:-$(preci_tempos_default)}"
}

stage_ctest_report() {
    jobs_used="$1"; junit_path="$2"
    ctest --test-dir "$BUILD_DIR" -N > "$BUILD_DIR/parity_inventory.txt" \
        || fail "estagio ctest: 'ctest -N' falhou (inventario)"
    ctest --test-dir "$BUILD_DIR" --show-only=json-v1 > "$BUILD_DIR/ctest-show.json" \
        || fail "estagio ctest: 'ctest --show-only=json-v1' falhou"
    if ! GLINTFX_PARALELISMO="$jobs_used" python3 "$ROOT_DIR/tests/tools/ctest_aggregate.py" \
        --builddir "$BUILD_DIR" --inventory "$BUILD_DIR/parity_inventory.txt" \
        --tests-json "$BUILD_DIR/ctest-show.json"; then
        fail "estagio ctest: o agregado (mesma regua do CI) reprovou - ver acima"
    fi
    base_junit="$(preci_tempos_dir)/${STAGE_TIMES_MODO:-desconhecido}-ultima-verde.xml"
    base_state="estado=desconhecido"
    if [ -f "${base_junit%.xml}.cache" ]; then
        base_state="$(cat "${base_junit%.xml}.cache")"
    fi
    # D-WP1-0180 (decisao do lider, .trabalho/wpng1/decisoes-lider-0904b.md): install_includedir_test
    # sai SO da comparacao de tempo; o teste continua rodando e reprova se falhar. Motivo: a build
    # aninhada dele mede o compilador e a carga da maquina, nao o teste. Lista nominal, um nome por
    # --isento; nada de padrao.
    if ! python3 "$ROOT_DIR/tests/tools/preci_compare_times.py" --base "$base_junit" --now "$junit_path" \
        --base-state "$base_state" --now-state "$CTEST_CACHE_STATE" \
        --isento install_includedir_test; then
        fail "estagio ctest: teste muito mais lento que na ultima rodada verde - ver acima"
    fi
}

# Only a run that closed GREEN becomes the base of the next comparison.
record_green_baseline() {
    [ -f "$BUILD_DIR/ctest-results-junit.xml" ] || fail "base de tempos: JUnit desta rodada ausente"
    case "$CTEST_CACHE_STATE" in
        "estado=desligado "*|"estado=ligado-quente "*) ;;
        *)
            echo "base de tempos: MANTIDA a anterior (esta rodada esta em estado nao comparavel: $CTEST_CACHE_STATE)"
            return 0
            ;;
    esac
    cp "$BUILD_DIR/ctest-results-junit.xml" "$(preci_tempos_dir)/${STAGE_TIMES_MODO}-ultima-verde.xml" \
        || fail "base de tempos: nao foi possivel gravar a base da rodada verde"
    printf '%s\n' "$CTEST_CACHE_STATE" > "$(preci_tempos_dir)/${STAGE_TIMES_MODO}-ultima-verde.cache" \
        || fail "base de tempos: nao foi possivel gravar o estado do cache da base"
    echo "base de tempos: rodada verde gravada em $(preci_tempos_dir)/${STAGE_TIMES_MODO}-ultima-verde.xml ($CTEST_CACHE_STATE)"
}

stage_ctest() {
    count="$(count_ctest_tests "$BUILD_DIR")"
    require_nonempty_tests "ctest" "$count" || fail "estagio ctest recusado (varredura vazia de testes)"
    junit="$BUILD_DIR/ctest-results-junit.xml"
    ccache_before="$(ccache_counts)"
    ctest_executa --test-dir "$BUILD_DIR" --output-on-failure --output-junit "$junit"

    # MEASURED-COLLECTOR, espelho local (achado do time-lead,
    # 06/09/2026, item 5 "o espelho local"): a mesma extracao que o CI
    # faz por perna, aqui contra o LastTest.log que o `ctest` acima
    # acabou de escrever - lido AGORA, antes de qualquer outro `ctest`
    # neste MESMO diretorio de build o reescrever (a mesma ordem
    # PNC-FASES-SNAPSHOT ja documenta la, so que aqui nao precisa de
    # snapshot: esta e' a UNICA leitura do arquivo nesta chamada).
    # `|| true` no `python3` e o teste do codigo de saida por VARIAVEL
    # logo abaixo (GODS_LAWS.md L-45) - uma varredura MEASURED vazia
    # aqui vira um aviso impresso, nunca falha silenciosa nem reprova o
    # espelho local inteiro (o portao de verdade e' o coletor no CI).
    measured_log="$BUILD_DIR/Testing/Temporary/LastTest.log"
    if [ -f "$measured_log" ]; then
        measured_out="$BUILD_DIR/measured_local.txt"
        # `if !` (nunca comando solto seguido de `$?`): sob `set -e`,
        # um comando solto que falha aborta o script ANTES da linha
        # que leria `$?` - esta e' a forma que este arquivo ja usa em
        # todo outro lugar para ler codigo de saida de comando que pode
        # legitimamente falhar (GODS_LAWS.md L-45).
        if ! python3 "$ROOT_DIR/tests/tools/collect_measured.py" --collect --out "$measured_out" \
            "$measured_log"; then
            log "collect_measured.py (espelho local): 0 linha(s) MEASURED - aviso, nao reprova o espelho local (o portao de verdade e' o coletor no CI)"
        else
            log "collect_measured.py (espelho local): $(wc -l <"$measured_out") linha(s) MEASURED - ver $measured_out"
        fi
    fi

    CTEST_CACHE_STATE="$(ccache_run_state "$ccache_before")"
    echo "cache do estagio ctest: $CTEST_CACHE_STATE"
    stage_ctest_report "$CTEST_JOBS" "$junit"
}

# --- GATE-ASAN-HALT bite controls (GODS_LAWS.md L-27/L-36/GL-40) ---
#
# The real ctest suite stage_sanitizer runs below never contains a case
# that deliberately corrupts memory or triggers undefined behavior on
# purpose, so GATE-ASAN-HALT (cmake/GlintfxCompileOptions.cmake, the
# -fno-sanitize-recover=all flag) had a compile-time proof it exists but
# no runtime proof it ever BITES - exactly the shape of defect L-36
# forbids ("portao que nunca foi visto vermelho nao conta"). This block
# closes that: a real memory error must reprove, real undefined
# behavior must reprove, and a clean program must pass - the third is
# not decoration, it is what tells "reprova sempre" (a broken build,
# say) apart from "reprova o certo" (measured live, 04/09/2026: the
# same undefined-behavior fixture recompiled WITHOUT
# -fno-sanitize-recover=all prints the diagnostic and still exits 0 -
# that is the exact defect GATE-ASAN-HALT exists to close, and it is
# what makes this control worth having instead of trusting the flag).
#
# Lives HERE, inside stage_sanitizer, not in --selftest: --selftest
# proves this SCRIPT's own bash logic against tests/preci_fixtures/,
# never touching a real sanitized build. This control has to prove a
# COMPILER BEHAVIOR (does GATE-ASAN-HALT's flag actually turn a finding
# into a hard exit), which only exists where GLINTFX_SANITIZE is
# actually configured - stage_sanitizer, called both locally
# (--sanitizer-only) and by the CI job `sanitizer`, is the one place
# that is already true every time.
#
# Fixtures are disposable and written by this stage into a mktemp -d
# workdir, NEVER a tracked file (GODS_LAWS.md L-27: sabotage lives
# outside the tree, never in-place on the real tree). The throwaway
# CMake project below does not re-type GATE-ASAN-HALT's flags: it
# include()s the SAME cmake/GlintfxCompileOptions.cmake production
# uses and calls its SAME glintfx_apply_compile_options() function, so
# this control can never silently drift from what glintfx actually
# compiles with the day that file changes.
#
# Closed, three-case list (GODS_LAWS.md L-17 "enumere o espaco inteiro
# quando ele e pequeno e fechado" - three is both): every case is
# either EXERCISED (built, run, its exit code and output checked) or,
# for the one half this project's own compiler cannot produce (MSVC
# has no UBSan - cmake/GlintfxCompileOptions.cmake's own FATAL_ERROR
# guard says so), DECLARED not applicable with the reason, same
# discipline tests/err_context_test.cpp already uses for its own
# platform-closed cases. This script only ever runs on GNU/Clang in
# practice (no Windows job calls tools/preci.sh - .github/workflows/
# ci.yml's windows-sanitizer job configures GLINTFX_SANITIZE directly),
# but the compiler is still detected, never assumed, so the guard is
# real rather than decorative if that ever changes.
readonly SANITIZER_BITE_CASES=(mem_bug ub_bug clean_case)

# Populated by run_sanitizer_bite_controls: "<case>:<verdict>" strings,
# one per entry of SANITIZER_BITE_CASES, appended as each case is
# decided - never counted by re-deriving a number, always by reading
# these arrays' own length (GODS_LAWS.md "DOC-ESTADO" lesson: a count
# written by hand apodrece, an array length does not).
SANITIZER_BITE_EXERCISED=()
SANITIZER_BITE_DECLARED=()

# Cheap, separate configure (no sanitizer flags at all) whose only job
# is to read CMAKE_CXX_COMPILER_ID back from CMake's own detection -
# never guessed from `$CXX --version` text, which is exactly the kind
# of hand-parsed heuristic GODS_LAWS.md L-44 warns against. Needed
# BEFORE the real bite project is written: passing GLINTFX_SANITIZE=
# address,undefined to a target under MSVC trips glintfx_apply_
# sanitizer_flags' own FATAL_ERROR immediately (it refuses ANY value
# other than bare "address" on that compiler), so the sanitize value
# and the case list both have to be chosen ahead of that configure,
# never discovered by letting it fail.
sanitizer_bite_probe_compiler_id() {
    workdir="$1"
    probe_dir="$workdir/probe"
    mkdir -p "$probe_dir"
    cat > "$probe_dir/CMakeLists.txt" <<'EOF'
cmake_minimum_required(VERSION 4.1)
project(glintfx_sanitizer_bite_probe CXX)
message(STATUS "GLINTFX_BITE_COMPILER_ID=${CMAKE_CXX_COMPILER_ID}")
EOF
    probe_log="$workdir/probe_configure.log"
    cmake -S "$probe_dir" -B "$probe_dir/build" -G Ninja > "$probe_log" 2>&1 \
        || fail "sanitizer-bite: probe de CMAKE_CXX_COMPILER_ID falhou ao configurar - ver $probe_log"
    id="$(grep -o 'GLINTFX_BITE_COMPILER_ID=.*' "$probe_log" | head -n1 | cut -d= -f2)"
    [ -n "$id" ] || fail "sanitizer-bite: probe nao imprimiu CMAKE_CXX_COMPILER_ID - ver $probe_log"
    echo "$id"
}

# Writes the throwaway bite project: always mem_bug (real heap-buffer-
# overflow) and clean_case (the positive control - never named plain
# "clean": CMake reserves that exact target name for its own built-in
# "clean" target and refuses it as invalid, measured live authoring
# this control), plus ub_bug (real signed-integer-overflow UB) only
# when $1 is "1" - the caller decides that from the probed compiler
# ID, never from a guess. $2 is the GLINTFX_SANITIZE value to configure
# with ("address,undefined" on GNU/Clang, "address" alone on MSVC,
# matching exactly what cmake/GlintfxCompileOptions.cmake accepts per
# compiler).
sanitizer_bite_write_project() {
    include_ub="$1"
    bite_dir="$2"
    mkdir -p "$bite_dir"
    {
        echo 'cmake_minimum_required(VERSION 4.1)'
        echo 'project(glintfx_sanitizer_bite CXX)'
        echo "include(\"${ROOT_DIR}/cmake/GlintfxCompileOptions.cmake\")"
        echo 'add_executable(mem_bug mem_bug.cpp)'
        echo 'add_executable(clean_case clean_case.cpp)'
        echo 'glintfx_apply_compile_options(mem_bug)'
        echo 'glintfx_apply_compile_options(clean_case)'
        if [ "$include_ub" = "1" ]; then
            echo 'add_executable(ub_bug ub_bug.cpp)'
            echo 'glintfx_apply_compile_options(ub_bug)'
        fi
    } > "$bite_dir/CMakeLists.txt"

    # Heap-buffer-overflow: a real, deliberate memory error (reads
    # index 10 of a 5-int heap array) - ASan must abort the process.
    cat > "$bite_dir/mem_bug.cpp" <<'EOF'
#include <cstdio>

int main() {
    int* arr = new int[5];
    arr[0] = 1;
    std::printf("valor fora dos limites: %d\n", arr[10]);
    delete[] arr;
    return 0;
}
EOF

    # Signed-integer-overflow: real, deliberate undefined behavior.
    # Only written/built when include_ub=1 (GNU/Clang).
    if [ "$include_ub" = "1" ]; then
        cat > "$bite_dir/ub_bug.cpp" <<'EOF'
#include <cstdio>
#include <limits>

int main() {
    int x = std::numeric_limits<int>::max();
    int y = x + 1;
    std::printf("y = %d\n", y);
    return 0;
}
EOF
    fi

    # Positive control: a clean program under the SAME flags - proves
    # the two cases above reprove BECAUSE of the bug, not because the
    # sanitized build reproves everything indiscriminately.
    cat > "$bite_dir/clean_case.cpp" <<'EOF'
#include <cstdio>

int main() {
    int arr[5] = {1, 2, 3, 4, 5};
    int sum = 0;
    for (int i = 0; i < 5; ++i) {
        sum += arr[i];
    }
    std::printf("sum = %d\n", sum);
    return 0;
}
EOF
}

# Runs one already-built bite executable, prints its real output (never
# just a summary - the team asked to see it, and a summary can hide the
# wrong failure reason), and returns its exit code via `return` (bash
# has no other channel for a second value, and the caller only ever
# needs the code, having already just printed the output itself).
sanitizer_bite_run() {
    bite_dir="$1"
    name="$2"
    echo "---- sanitizer-bite: $name ----"
    rc=0
    "$bite_dir/build/$name" || rc=$?
    echo "---- sanitizer-bite: $name exit=$rc ----"
    return "$rc"
}

run_sanitizer_bite_controls() {
    # Reset every call (same discipline as FILES=() at the top of
    # enumerate_git_listing): stage_sanitizer only ever runs once per
    # script invocation today, but a function whose state only works
    # because of that external fact is a latent bug, not a safe one.
    SANITIZER_BITE_EXERCISED=()
    SANITIZER_BITE_DECLARED=()
    start_ts=$(date +%s)
    workdir="$(mktemp -d "${TMPDIR:-/tmp}/glintfx-sanitizer-bite-XXXXXX")" \
        || fail "sanitizer-bite: mktemp falhou preparando o workdir descartavel"

    compiler_id="$(sanitizer_bite_probe_compiler_id "$workdir")"
    log "sanitizer-bite: compilador detectado = $compiler_id"

    if [ "$compiler_id" = "MSVC" ]; then
        sanitize_value="address"
        include_ub="0"
        SANITIZER_BITE_DECLARED+=("ub_bug:NAO_APLICAVEL(MSVC nao tem UBSan - cmake/GlintfxCompileOptions.cmake FATAL_ERROR proprio recusa qualquer GLINTFX_SANITIZE!=address nesse compilador)")
    else
        sanitize_value="address,undefined"
        include_ub="1"
    fi

    bite_dir="$workdir/bite"
    sanitizer_bite_write_project "$include_ub" "$bite_dir"

    bite_configure_log="$workdir/bite_configure.log"
    bite_build_log="$workdir/bite_build.log"
    cmake -S "$bite_dir" -B "$bite_dir/build" -G Ninja \
        -DCMAKE_BUILD_TYPE=Release -DGLINTFX_SANITIZE="$sanitize_value" \
        > "$bite_configure_log" 2>&1 \
        || fail "sanitizer-bite: configure do projeto descartavel falhou - ver $bite_configure_log"
    cmake --build "$bite_dir/build" > "$bite_build_log" 2>&1 \
        || fail "sanitizer-bite: build do projeto descartavel falhou - ver $bite_build_log"

    # GODS_LAWS.md L-45 territory: under `set -e`, a bare
    # `var="$(cmd)"; rc=$?` assignment-only command IS itself subject to
    # -e (measured live authoring this control: it aborted the script
    # the instant the wrapped binary returned non-zero, before `rc=$?`
    # ever ran) - `if var="$(cmd)"; then rc=0; else rc=$?; fi` is the
    # form that actually survives, because the assignment sits inside
    # the `if` condition, one of the constructs -e explicitly exempts.
    if mem_out="$(sanitizer_bite_run "$bite_dir" mem_bug 2>&1)"; then mem_rc=0; else mem_rc=$?; fi
    echo "$mem_out"
    # Two DIFFERENT real signatures are both correct here, measured live
    # authoring this control: under GLINTFX_SANITIZE=address,undefined
    # (both sanitizers active together, GLINTFX_WERROR unset so -O3/
    # Release optimization stands), GCC's own object-size checker (part
    # of the "undefined" group) can catch this exact heap-buffer-
    # overflow BEFORE ASan's redzone poisoning does, reporting "runtime
    # error: ... insufficient space for an object" instead of "ERROR:
    # AddressSanitizer: heap-buffer-overflow" - which checker wins is an
    # implementation detail of this compiler version, not something this
    # control should pin to one exact string. Either is accepted as
    # proof of a real, caught memory-bounds violation.
    if [ "$mem_rc" -eq 0 ] || ! printf '%s' "$mem_out" | grep -qE 'AddressSanitizer|insufficient space for an object'; then
        fail "sanitizer-bite: FALHOU o caso mem_bug (erro de memoria real precisa reprovar sob ASan/UBSan - exit=$mem_rc, saida sem assinatura conhecida de erro de memoria)"
    fi
    SANITIZER_BITE_EXERCISED+=("mem_bug:REPROVOU(exit=$mem_rc)")

    if [ "$include_ub" = "1" ]; then
        if ub_out="$(sanitizer_bite_run "$bite_dir" ub_bug 2>&1)"; then ub_rc=0; else ub_rc=$?; fi
        echo "$ub_out"
        if [ "$ub_rc" -eq 0 ] || ! printf '%s' "$ub_out" | grep -q 'runtime error'; then
            fail "sanitizer-bite: FALHOU o caso ub_bug (UB real precisa reprovar sob UBSan/-fno-sanitize-recover=all - exit=$ub_rc, saida sem 'runtime error')"
        fi
        SANITIZER_BITE_EXERCISED+=("ub_bug:REPROVOU(exit=$ub_rc)")
    fi

    if clean_out="$(sanitizer_bite_run "$bite_dir" clean_case 2>&1)"; then clean_rc=0; else clean_rc=$?; fi
    echo "$clean_out"
    if [ "$clean_rc" -ne 0 ] || ! printf '%s' "$clean_out" | grep -q 'sum = 15'; then
        fail "sanitizer-bite: FALHOU o caso clean_case (programa limpo sob os MESMOS flags precisa passar - exit=$clean_rc, saida sem 'sum = 15')"
    fi
    SANITIZER_BITE_EXERCISED+=("clean_case:PASSOU(exit=$clean_rc)")

    rm -rf "$workdir"

    total=$((${#SANITIZER_BITE_EXERCISED[@]} + ${#SANITIZER_BITE_DECLARED[@]}))
    if [ "$total" -ne "${#SANITIZER_BITE_CASES[@]}" ]; then
        fail "sanitizer-bite: varredura incompleta (${#SANITIZER_BITE_CASES[@]} casos na lista fechada, $total exercitados+declarados - GODS_LAWS.md GL-40)"
    fi
    if [ "${#SANITIZER_BITE_EXERCISED[@]}" -eq 0 ]; then
        fail "sanitizer-bite: varredura vazia (nenhum caso exercitado - GODS_LAWS.md GL-40)"
    fi

    end_ts=$(date +%s)
    echo "sanitizer-bite: ${#SANITIZER_BITE_EXERCISED[@]} exercitado(s) [${SANITIZER_BITE_EXERCISED[*]}], ${#SANITIZER_BITE_DECLARED[@]} declarado(s) [${SANITIZER_BITE_DECLARED[*]:-nenhum}], custou $((end_ts - start_ts))s"
}

# Sanitizer stage runs `ctest -L "$CTEST_UNIT_LABEL_FILTER"` (anchored
# `^unit$`) only, never the full suite: the shell-script consumption
# gates (tests/CMakeLists.txt, LABELS consume) link a plain,
# non-sanitized consumer against the sanitized library on purpose, which
# fails by construction under ASan (its runtime has to come first in the
# process) - see the comment on GLINTFX_SANITIZE in
# cmake/GlintfxOptions.cmake. Own build directory, own configure: this
# is a heavier, slower build than the normal one (GODS_LAWS.md GL-23
# portao 2), so it never shares a build tree with stage_configure above.
#
# run_sanitizer_bite_controls runs AFTER the real ctest run below, not
# before: the real suite is the stage's primary job, and the bite
# controls exist to prove the MECHANISM underneath it actually bites -
# proving the mechanism before the real suite ran would still leave
# open whether the real build's own configure matches production.
stage_sanitizer() {
    cmake -S "$ROOT_DIR" -B "$SANITIZE_BUILD_DIR" -G Ninja "${CCACHE_CMAKE_ARGS[@]}" \
        -DCMAKE_BUILD_TYPE=Release -DGLINTFX_WERROR=ON -DGLINTFX_BUILD_TESTS=ON \
        -DGLINTFX_SANITIZE=address,undefined
    cmake --build "$SANITIZE_BUILD_DIR"
    count="$(count_ctest_tests "$SANITIZE_BUILD_DIR" -L "$CTEST_UNIT_LABEL_FILTER")"
    require_nonempty_tests "ctest -L ${CTEST_UNIT_LABEL_FILTER} (sanitizer)" "$count" \
        || fail "estagio sanitizer recusado (varredura vazia de testes rotulados unit - o rotulo sumiu ou o build nao tem teste nenhum)"
    ctest_executa --test-dir "$SANITIZE_BUILD_DIR" -L "$CTEST_UNIT_LABEL_FILTER" --output-on-failure
    run_sanitizer_bite_controls
}

# --- GATE-DEBUG (GODS_LAWS.md TODO.md item, DECISOES_AUTONOMAS.md D4,
# GL-40): -DCMAKE_BUILD_TYPE=Release (every OTHER stage above) defines
# NDEBUG, which compiles every assert() in the product source tree to
# nothing - zero cost, but also zero exercise. Before this stage
# existed, no gate in this project ever built a tree where NDEBUG is
# undefined, so if any product assert()'s condition were inverted,
# nothing here would notice. CMake's own built-in Debug flags
# (CMAKE_CXX_FLAGS_DEBUG, unset by this project - see
# cmake/GlintfxCompileOptions.cmake, which never touches
# CMAKE_CXX_FLAGS_DEBUG/_RELEASE) do NOT add -DNDEBUG; only Release,
# RelWithDebInfo and MinSizeRel do. -DCMAKE_BUILD_TYPE=Debug is
# therefore sufficient on its own, with no extra flag, to turn every
# assert() in the tree back into a real check - this is the standard
# CMake convention every C++ toolchain this project targets already
# implements, not a project invention (same shape of fact as the
# comment on include/glintfx/core/err.hpp's own debug-only precondition
# guard, which this stage now finally exercises for the FIRST time
# against the library's own compiled translation units, not just the
# header-only fixture check_rslt_precondition.sh already proved).

# count_real_asserts_in_file: counts assert() CALL lines in a single
# file - not every line containing the eight-byte substring "assert(".
# Two things that string appears in and must NOT count: a comment line
# that only DISCUSSES the mechanism (this project has several, e.g.
# src/gfss/token_progress_guard.hpp's own header, include/glintfx/core/
# err.hpp:84/99) and a static_assert(...) (compile-time, not the
# runtime NDEBUG-gated macro this gate is about). A comment line is
# recognized by grep -vE '^[[:space:]]*//' (only a comment that starts
# the line, after leading whitespace, is excluded - the same
# NOLINT-justification convention this file already uses elsewhere
# treats "starts the line" as the honest definition of "this line is a
# comment", not "the line contains // anywhere"). static_assert is
# excluded by the boundary class '(^|[^_[:alnum:]])' immediately before
# "assert(": the character right before "assert(" in "static_assert("
# is '_', which the class explicitly forbids, so the pattern never
# matches static_assert's occurrence in the first place. Deliberately
# `wc -l` on the filtered line count, NEVER `grep -c` (GODS_LAWS.md
# GATE-DEBUG's own service order: "grep -c zero sai com status 1" -
# `wc -l` exits 0 whether it counted 0 or N lines, `grep -c` exits 1 on
# 0, which under `set -e`/pipefail would abort this script the instant
# a file legitimately had zero matches - the common case, most files in
# this tree have no assert() at all). The whole capture is still
# `|| true`-guarded on top of that, because the FIRST grep in the pipe
# (the one that finds "assert(" at all) still exits 1 on zero matches,
# and pipefail propagates that through the pipeline even though the
# trailing `wc -l` itself succeeds.
count_real_asserts_in_file() {
    file="$1"
    # shellcheck disable=SC2126 # grep|wc -l is intentional, not an
    # oversight: `grep -c` exits 1 on a zero count (see comment above),
    # `wc -l` always exits 0 - the whole point of this shape is to
    # never trip `set -e`/pipefail on the ordinary case of a file with
    # no assert() at all.
    count="$(grep -E '(^|[^_[:alnum:]])assert\(' "$file" 2>/dev/null \
        | grep -vE '^[[:space:]]*//' 2>/dev/null \
        | wc -l)" || true
    echo "${count:-0}"
}

# Product scope only (GODS_LAWS.md GL-40's own "enumeracao fechada":
# src/**/*.cpp and include/**/*.hpp are the two trees where product
# code lives - CONTRACT.md/GL-19): tests/ is excluded (harness and test
# code are not the product under precondition), and third_party/ is
# excluded (the Khronos gl.xml-generated header, GL-07 EXCECAO No 1, is
# machine-generated data, never hand-written product code with a
# precondition of ours to guard). Same '*.cpp' '*.hpp' glob style
# enumerate_tracked_cpp_hpp already uses above - git's pathspec glob
# matches across directories with a bare '*.cpp', no '**' needed.
enumerate_product_source_files() {
    enumerate_git_listing "$ROOT_DIR" \
        "enumerate_product_source_files: 'git ls-files' falhou em '$ROOT_DIR' - varredura recusada, nunca presumida vazia (GODS_LAWS.md GL-40)" \
        -- '*.cpp' '*.hpp' ':!:tests/*' ':!:third_party/*'
}

# Sums count_real_asserts_in_file across every product source file.
# This IS the "varredura" GODS_LAWS.md GL-40 requires this gate to
# prove it performed - not the ctest test count below (a build with
# zero registered tests and a build with zero assert()s are two
# DIFFERENT empty-scan defects; GL-40's own six measured cases are all
# distinct shapes of the same defect, never covered by a single floor).
count_product_asserts() {
    enumerate_product_source_files
    total=0
    for f in "${FILES[@]}"; do
        n="$(count_real_asserts_in_file "$ROOT_DIR/$f")"
        total=$((total + n))
    done
    echo "$total"
}

# Sibling floor to require_nonempty/require_nonempty_tests, same
# contract: prints and returns non-zero on empty, never exits by
# itself (--selftest's negative control needs to observe the failure
# and keep running).
require_nonempty_asserts() {
    stage_name="$1"
    count="$2"
    if [ "$count" -eq 0 ]; then
        echo "$stage_name: varredura vazia (0 assert() de produto encontrado)" >&2
        return 1
    fi
    echo "$stage_name: $count assert() de produto encontrado(s)"
}

# Own build directory, own configure (same reasoning as stage_sanitizer
# above): a Debug build is slower than the normal Release one
# (optimizations off), so it never shares a build tree with
# stage_configure. Runs the FULL suite (unlike stage_sanitizer's
# declared `-L unit` downgrade) - GATE-DEBUG's own decision (D4): there
# is no ASan-shaped reason to narrow it here, a plain Debug build has
# no runtime-interposition-must-come-first constraint, so the
# consumption gates (LABELS consume) run here exactly like every other
# non-sanitized build in this project.
#
# GLINTFX_DEBUG_MUDANCAS (GL-18, 27/12/2026): classification JSON of tools/ci/seletor.py. Set by the CI on a slice run,
# where Debug runs only the tests linked to the change. Unset (locally and on main): the full suite.
stage_debug() {
    count="$(count_product_asserts)"
    require_nonempty_asserts "debug" "$count" \
        || fail "estagio debug recusado (varredura vazia de assert() de produto - GODS_LAWS.md GL-40, GATE-DEBUG)"

    if [ -n "${GLINTFX_DEBUG_MUDANCAS:-}" ]; then
        mkdir -p "$DEBUG_BUILD_DIR/.cmake/api/v1/query"
        touch "$DEBUG_BUILD_DIR/.cmake/api/v1/query/codemodel-v2"
    fi
    cmake -S "$ROOT_DIR" -B "$DEBUG_BUILD_DIR" -G Ninja "${CCACHE_CMAKE_ARGS[@]}" \
        -DCMAKE_BUILD_TYPE=Debug -DGLINTFX_WERROR=ON -DGLINTFX_BUILD_TESTS=ON
    cmake --build "$DEBUG_BUILD_DIR"

    test_count="$(count_ctest_tests "$DEBUG_BUILD_DIR")"
    require_nonempty_tests "ctest (debug)" "$test_count" \
        || fail "estagio debug recusado (varredura vazia de testes)"
    if [ -n "${GLINTFX_DEBUG_MUDANCAS:-}" ]; then
        debug_ctest_da_selecao
        return
    fi
    # GLINTFX_ROTULOS_FORA: labels the CI leaves out of a subset run (tools/ci/seletor.py). Unset locally: the full suite.
    ctest_executa --test-dir "$DEBUG_BUILD_DIR" ${GLINTFX_ROTULOS_FORA:+-LE "^($GLINTFX_ROTULOS_FORA)$"} --output-on-failure
}

# The selected tests only. When the selector answers with an empty list (the change only has tests of another system), the
# whole suite runs. The declared skip is only for a selection whose tests all carry a label left out of this leg
# (conferir_lista.py, verdict `pular`).
debug_ctest_da_selecao() {
    _ds_dir="$(mktemp -d "${TMPDIR}/preci-debug-selecao.XXXXXX")" || fail "debug: mktemp -d falhou sob TMPDIR"
    _ds_fora=(-LE "^(${GLINTFX_ROTULOS_FORA:-nenhum})$")
    ctest --test-dir "$DEBUG_BUILD_DIR" --show-only=json-v1 > "$_ds_dir/inventario.json"
    python3 "$ROOT_DIR/tools/ci/seletor.py" resolver --mudancas "$GLINTFX_DEBUG_MUDANCAS" --build "$DEBUG_BUILD_DIR" \
        --saida-testes "$_ds_dir/lista.txt" --saida-lint "$_ds_dir/lint.txt" --ctest-json "$_ds_dir/inventario.json" \
        --raiz "$ROOT_DIR" || fail "estagio debug recusado (o seletor nao deu a lista de testes)"
    [ -f "$_ds_dir/lista.txt" ] || fail "estagio debug recusado (o seletor nao gravou a lista de testes)"
    if [ ! -s "$_ds_dir/lista.txt" ]; then
        echo "debug: nenhum teste desta perna na selecao: roda a suite inteira"
        ctest_executa --test-dir "$DEBUG_BUILD_DIR" "${_ds_fora[@]}" --no-tests=error --output-on-failure
        return
    fi
    ctest --test-dir "$DEBUG_BUILD_DIR" --show-only=json-v1 "${_ds_fora[@]}" > "$_ds_dir/universo.json"
    ctest --test-dir "$DEBUG_BUILD_DIR" --show-only=json-v1 --tests-from-file "$_ds_dir/lista.txt" "${_ds_fora[@]}" > "$_ds_dir/selecao.json"
    python3 "$ROOT_DIR/tools/ci/conferir_lista.py" --lista "$_ds_dir/lista.txt" --inventario "$_ds_dir/inventario.json" \
        --universo "$_ds_dir/universo.json" --selecao "$_ds_dir/selecao.json" --saida-veredito "$_ds_dir/veredito.txt" \
        || fail "estagio debug recusado (a lista selecionada nao confere com o registro)"
    if [ "$(cat "$_ds_dir/veredito.txt")" = "pular" ]; then
        echo "debug: PULADO, declarado: todo teste selecionado tem rotulo fora desta perna (${GLINTFX_ROTULOS_FORA:-nenhum})"
        return 0
    fi
    ctest_executa --test-dir "$DEBUG_BUILD_DIR" --tests-from-file "$_ds_dir/lista.txt" "${_ds_fora[@]}" --no-tests=error --output-on-failure
}

# GATE-WIN32-LINK (CORE-LOG-CI fatia 4, tests/tools/check_win32_test_
# link.py's own header comment tem a razao de existir completa: TRES
# encarnacoes do mesmo defeito - um alvo win32_* de tests/CMakeLists.txt
# faltando um .cpp em tempo de LINK - em tres dias, 07-09/09/2026). E o
# unico estagio deste script que precisa de docker + a imagem MSVC
# (glintfx-msvc:latest, tools/msvc-container/README.md), nunca
# construida/baixada por este script (GODS_LAWS.md GL-14). WIN-CROSS-
# STAGE (plano em /var/tmp/glintfx-plan/win-cross-stage.md, sub-fatia
# S1): entra tambem na RODADA COMPLETA (`preci.sh` sem flag), como
# estagio 9, depois de stage_debug - so continua sendo o UNICO estagio
# de `--win32-link-only` isolado (modo de diagnostico). NAO e' add_
# test: a prova real e' o job `windows` do CI; isto e' o espelho local,
# antes do push (L-24/L-36).
#
# Sobrescrevivel por ambiente (nao mais `readonly`) so para permitir a
# sonda de S2 apontar para uma imagem inexistente sem editar o script -
# GODS_LAWS.md L-45 nao se aplica aqui (isto nao e leitura de codigo de
# saida), e o valor default e o mesmo de sempre quando a variavel nao
# esta setada.
GLINTFX_WIN32_LINK_IMAGE="${GLINTFX_WIN32_LINK_IMAGE:-glintfx-msvc:latest}"

# WIN-CROSS-STAGE S2 (D-2): a ausencia de docker/imagem (rc 77 do
# checador python) tem DOIS contratos, escolhidos pelo chamador via
# `$1`, nunca por default implicito (GODS_LAWS.md L-02: toda liberacao
# e negativa permanente + excecao condicional explicita, nunca uma
# permissao solta) -
#   "diagnostic" (--win32-link-only, sonda manual): comportamento
#     inalterado desde a fatia anterior - rc 77 NUNCA reprova, so
#     declara "NAO APLICAVEL". Ninguem e obrigado a ter o container so
#     para rodar a sonda na mao (GODS_LAWS.md GL-14).
#   "strict" (estagio 9 da rodada completa, o portao que de fato
#     protege o push): rc 77 REPROVA por padrao - "calar" era
#     exatamente o defeito que o desenho de 06/09 nomeou. A UNICA
#     excecao e `GLINTFX_PRECI_WIN32=skip` no ambiente, que rebaixa
#     para um pulo DECLARADO e IMPRESSO (nunca silencioso) - alvo
#     estreito (so este estagio, so esta variavel, so este valor).
# WIN-CROSS-STAGE S4 (D-3b): `--win32-link-only --strict` passa
# `--strict` adiante para o checador python (mede a familia de
# conversao numerica desligada por padrao, SEM reprovar - ver o
# cabecalho de measure_strict_family() em check_win32_test_link.py).
# So' o modo diagnostico aceita: o estagio 9 (strict/rodada completa)
# nunca mede esta familia - decisao de transformar em reprovacao e' do
# lider, GODS_LAWS.md L-02.
stage_win32_link() {
    mode="${1:?stage_win32_link precisa de modo explicito: strict|diagnostic}"
    strict_flag="${2:-}"
    case "$mode" in
        strict|diagnostic) ;;
        *) fail "stage_win32_link: modo desconhecido '$mode' (esperado strict|diagnostic)" ;;
    esac
    case "$strict_flag" in
        ""|--strict) ;;
        *) fail "stage_win32_link: flag extra desconhecida '$strict_flag' (esperado vazio ou --strict)" ;;
    esac
    if [ -n "$strict_flag" ] && [ "$mode" != "diagnostic" ]; then
        fail "stage_win32_link: --strict so' e' aceito em modo diagnostic (--win32-link-only), nao em strict/estagio 9"
    fi

    # GODS_LAWS.md L-45: codigo de saida lido de VARIAVEL, nunca de
    # comando solto sob `set -e` (um `python3 ... ; código=$?` aborta
    # antes da segunda linha se o primeiro comando falhar). rc=77 e' o
    # GATE_SKIP_RETURN_CODE do proprio script - "declarado NAO
    # APLICAVEL", nao e' PASS nem FAIL (a mensagem que o script imprime
    # em stdout ja explica o motivo, ecoada aqui, nunca escondida).
    rc=0
    python3 "$ROOT_DIR/tests/tools/check_win32_test_link.py" --exec "$ROOT_DIR" \
        --image "$GLINTFX_WIN32_LINK_IMAGE" $strict_flag || rc=$?

    if [ "$rc" -eq 77 ]; then
        if [ "$mode" = "diagnostic" ]; then
            log "estagio win32-link: NAO APLICAVEL neste host (ver mensagem acima) - nao reprova o espelho local"
            return 0
        fi
        if [ "${GLINTFX_PRECI_WIN32:-}" = "skip" ]; then
            echo "estagio 9: PULADO POR DECLARACAO (GLINTFX_PRECI_WIN32=skip) - a prova do lado Windows fica so no servidor"
            return 0
        fi
        fail "estagio win32-link recusado: docker/imagem ausentes na rodada completa (ver mensagem acima) - defina GLINTFX_PRECI_WIN32=skip para um pulo DECLARADO, ou construa a imagem (tools/msvc-container/README.md); GATE-WIN32-LINK, GODS_LAWS.md L-02"
    fi
    [ "$rc" -eq 0 ] || fail "estagio win32-link recusado (ver saida acima; GATE-WIN32-LINK)"
}

# --- selftest stages (operate on tests/preci_fixtures/<dir> or an
# ad hoc empty directory; never touch $BUILD_DIR) ---

selftest_stage_format() {
    enumerate_dir_cpp_hpp "$1"
    require_nonempty "format[$1]" || return 1
    clang-format --dry-run -Werror "${FILES[@]}"
}

# Standalone `-- -std=c++23`, no -p/build directory: the fixtures are
# self-contained (stdlib only, see their own header comments) precisely
# so the selftest never depends on the project's own build tree.
selftest_stage_tidy() {
    enumerate_dir_cpp_hpp "$1"
    require_nonempty "clang-tidy[$1]" || return 1
    status=0
    for f in "${FILES[@]}"; do
        clang-tidy "$f" -- -std=c++23 || status=1
    done
    return "$status"
}

selftest_stage_cppcheck() {
    enumerate_dir_cpp_hpp "$1"
    require_nonempty "cppcheck[$1]" || return 1
    cppcheck --enable=warning,performance,portability --inline-suppr \
        --error-exitcode=1 --suppress=missingIncludeSystem --std=c++20 \
        "${FILES[@]}"
}

run_selftest_positive_control() {
    log "selftest: controle positivo (fixture limpa)"
    selftest_stage_format "$FIXTURES_DIR/clean" \
        || fail "controle positivo FALHOU no estagio format (fixture limpa deveria passar)"
    selftest_stage_tidy "$FIXTURES_DIR/clean" \
        || fail "controle positivo FALHOU no estagio clang-tidy (fixture limpa deveria passar)"
    selftest_stage_cppcheck "$FIXTURES_DIR/clean" \
        || fail "controle positivo FALHOU no estagio cppcheck (fixture limpa deveria passar)"
    echo "selftest: controle positivo OK"
}

run_selftest_negative_control() {
    log "selftest: controle negativo (fixture suja)"
    if selftest_stage_format "$FIXTURES_DIR/dirty" >/dev/null 2>&1; then
        fail "controle negativo FALHOU: clang-format aprovou a fixture suja"
    fi
    if selftest_stage_tidy "$FIXTURES_DIR/dirty" >/dev/null 2>&1; then
        fail "controle negativo FALHOU: clang-tidy aprovou a fixture suja"
    fi
    if selftest_stage_cppcheck "$FIXTURES_DIR/dirty" >/dev/null 2>&1; then
        fail "controle negativo FALHOU: cppcheck aprovou a fixture suja"
    fi
    echo "selftest: controle negativo OK (fixture suja reprovada nos 3 estagios)"
}

# Controle da lista versionada de exclusoes (tests/lint_exclusions.txt):
# linha morta reprova; arquivo excluido nao e entregue; arquivo fora da lista
# e entregue. Usa diretorio e lista temporarios, nunca o real.
run_selftest_lint_exclusions_control() {
    log "selftest: lista versionada de exclusoes do lint"
    excl_dir="$(mktemp -d "${TMPDIR}/glintfx-preci-excl.XXXXXX")"
    excl_lista="$excl_dir/lista-fora-do-banco.txt"
    excl_fora="tests/preci_fixtures/fora_do_banco/example.cpp"
    excl_unit="tests/preci_fixtures/tidy_banco/unit.cpp"
    cp "$FIXTURES_DIR/tidy_banco/banco_sem_unit.json" "$excl_dir/compile_commands.json"

    # 1. linha morta reprova
    printf '%s\n' 'tests/nao_existe_no_repo.cpp|controle de linha morta' > "$excl_dir/morta.txt"
    excl_rc=0
    ( LINT_EXCLUSOES="$excl_dir/morta.txt"; lint_exclusoes_carrega ) >/dev/null 2>&1 || excl_rc=$?
    if [ "$excl_rc" -eq 0 ]; then
        rm -rf "$excl_dir"; fail "controle exclusoes FALHOU: linha morta foi aceita"
    fi

    # 2. arquivo excluido nao e entregue, e a contagem sai
    printf '%s\n' "$excl_fora|controle: arquivo excluido" > "$excl_dir/excluido.txt"
    excl_rc=0
    excl_out="$(
        LINT_EXCLUSOES="$excl_dir/excluido.txt"
        PRECI_LISTA_FORA_DO_BANCO="$excl_lista"
        FILES=("$excl_fora")
        tidy_sobre_files_em "$excl_dir" 2>&1
    )" || excl_rc=$?
    if [ "$excl_rc" -ne 0 ]; then
        rm -rf "$excl_dir"; fail "controle exclusoes FALHOU: excluido deveria passar (rc $excl_rc): $excl_out"
    fi
    case "$excl_out" in
        *"1 arquivo(s) excluido(s) do lint"*) ;;
        *) rm -rf "$excl_dir"; fail "controle exclusoes FALHOU: a contagem de excluidos nao saiu: $excl_out" ;;
    esac
    if [ -s "$excl_lista" ]; then
        rm -rf "$excl_dir"; fail "controle exclusoes FALHOU: arquivo excluido foi entregue"
    fi

    # 3. arquivo fora da lista e entregue
    printf '%s\n' "$excl_unit|controle: outro arquivo" > "$excl_dir/outro.txt"
    excl_rc=0
    excl_out="$(
        LINT_EXCLUSOES="$excl_dir/outro.txt"
        PRECI_LISTA_FORA_DO_BANCO="$excl_lista"
        FILES=("$excl_fora")
        tidy_sobre_files_em "$excl_dir" 2>&1
    )" || excl_rc=$?
    if [ "$excl_rc" -ne 0 ]; then
        rm -rf "$excl_dir"; fail "controle exclusoes FALHOU: fora da lista deveria passar (rc $excl_rc): $excl_out"
    fi
    if ! grep -qxF "$excl_fora" "$excl_lista"; then
        rm -rf "$excl_dir"; fail "controle exclusoes FALHOU: arquivo fora da lista nao foi entregue"
    fi

    rm -rf "$excl_dir"
    echo "selftest: lista versionada de exclusoes OK (linha morta reprova; excluido nao e entregue; fora da lista e entregue)"
}

# Controle do estagio clang-tidy diante do banco de compilacao (conserto
# do lint so-Windows): "todos fora do banco" passa, declara e publica a
# lista SEM rodar clang-tidy; banco com zero entradas e nenhum arquivo
# continuam reprovando; "um dentro, um fora" roda como antes.
tidy_banco_fixture() {
    sed "s#__FIXTURES__#$FIXTURES_DIR#g" "$1" > "$2"
}

# The CI lint runs in two jobs (PRECI_LINT_PARTE): the real stage, with a fake clang-tidy, over a bank of three files.
run_selftest_lint_partes_control() {
    log "selftest: lint do CI em duas partes (a uniao e' a lista inteira; arquivo perdido, parte vazia e parte invalida reprovam)"
    _lp_dir="$(mktemp -d "${TMPDIR}/glintfx-preci-lint-partes.XXXXXX")" || fail "controle lint em partes: mktemp falhou"
    printf '[{"directory":"/","file":"%s/a.cpp"},{"directory":"/","file":"%s/b.cpp"},{"directory":"/","file":"%s/c.cpp"}]' \
        "$_lp_dir" "$_lp_dir" "$_lp_dir" > "$_lp_dir/compile_commands.json"
    _lp_rodar() { # rodada, parte, files: the names that reach clang-tidy
        (
            unset PRECI_LISTA_FORA_DO_BANCO
            GITHUB_ACTIONS=true; _lp_rodada="$1"; PRECI_LINT_PARTE="$2"; shift 2
            FILES=(); for _lp_f in "$@"; do FILES+=("$_lp_dir/$_lp_f"); done
            enumerate_tracked_cpp() { :; }
            tidy_sobre_files() { tidy_sobre_files_em "$_lp_dir"; }
            run_tidy_batch() { # as run-clang-tidy: only files of the bank, and the whole bank when no file is given
                shift 2; [ "$#" -gt 0 ] || set -- "$_lp_dir/a.cpp" "$_lp_dir/b.cpp" "$_lp_dir/c.cpp"
                _lp_no_banco=(); for _lp_f in "$@"; do ! grep -qF "\"$_lp_f\"" "$_lp_dir/compile_commands.json" || _lp_no_banco+=("$_lp_f"); done
                echo "Running clang-tidy in 1 threads for ${#_lp_no_banco[@]} files out of 3 in compilation database ..."
                for _lp_f in "${_lp_no_banco[@]}"; do echo "RODOU $(basename "$_lp_f" .cpp)"; done
            }
            lint_parte_ler
            "${_lp_sabota:-true}"
            if [ "$_lp_rodada" = completa ]; then stage_tidy; return; fi
            CHG_DIR="$_lp_dir"
            printf '%s\n' "${FILES[@]}" | sed '/^$/d' > "$CHG_DIR/lint.txt"
            changed_tidy
        ) 2>&1
    }
    _lp_perde() { tidy_da_parte() { [ "$1" = 2 ] || echo "$3"; [ "$1" = 1 ] || echo "$4"; }; }
    _lp_junta() { tidy_da_parte() { [ "$1" = 2 ] || { shift 2; printf '%s\n' "$@"; }; }; }
    _lp_ran=0
    # w/a.cpp has only the name of a file of the bank, as src/platform/win32/window_adapter.cpp does.
    while IFS='|' read -r _lp_rodada _lp_parte _lp_arqs _lp_sabota _lp_rc_esperado _lp_espera _lp_diz; do
        _lp_rc=0
        # shellcheck disable=SC2086 # the file names are the words of the field
        _lp_out="$(_lp_rodar "$_lp_rodada" "$_lp_parte" $_lp_arqs)" || _lp_rc=$?
        _lp_rodou="$(printf '%s\n' "$_lp_out" | sed -n 's/^RODOU //p' | tr '\n' ' ')"
        if [ "$_lp_rc" -ne "$_lp_rc_esperado" ] || [ "$_lp_rodou" != "$_lp_espera" ] || [[ "$_lp_out" != *"$_lp_diz"* ]]; then
            printf '%s\n' "$_lp_out" >&2
            fail "controle lint em partes FALHOU: $_lp_rodada, parte '$_lp_parte' com '$_lp_arqs' ($_lp_sabota): rc=$_lp_rc, rodou '$_lp_rodou', esperado $_lp_rc_esperado '$_lp_espera' '$_lp_diz'"
        fi
        _lp_ran=$((_lp_ran + 1))
    done <<'CASOS_EOF'
completa||a.cpp b.cpp c.cpp||0|a b c |analisados=3
completa|1/2|a.cpp b.cpp c.cpp||0|a c |parte 1 de 2: 2 de 3
completa|2/2|a.cpp b.cpp c.cpp||0|b |parte 2 de 2: 1 de 3
completa|1/2|a.cpp b.cpp c.cpp|_lp_perde|1||a uniao das partes nao e' a lista
completa|1/2|a.cpp b.cpp c.cpp|_lp_junta|1||parte 2 de 2 vazia
completa|1/2|w/a.cpp||1||0 arquivo(s) no banco
completa|2/2|w/a.cpp||1||0 arquivo(s) no banco
completa|3/2|a.cpp||1||PRECI_LINT_PARTE invalida
fatia||w/a.cpp||0||no_banco=0 analisados=0 fora_do_banco=1
fatia|1/2|w/a.cpp||0||no_banco=0 analisados=0 fora_do_banco=1
fatia|2/2|w/a.cpp||0||no_banco=0 analisados=0 fora_do_banco=1
fatia|1/2|w/a.cpp b.cpp||0|b |parte 1 de 2: 1 de 1
fatia|1/2|a.cpp||0|a |parte 1 de 2: 1 de 1
fatia|2/2|a.cpp||0||PULADO (lista de 1 arquivo, toda na parte 1)
fatia|1/2|||0||PULADO (seletor: nenhuma unidade
fatia|2/2|||0||PULADO (seletor: nenhuma unidade
fatia|1/2|a.hpp||0||entregues ao lint do Windows
fatia|2/2|a.hpp||0||entregues ao lint do Windows
CASOS_EOF
    [ "$_lp_ran" -eq 18 ] || fail "controle lint em partes FALHOU: $_lp_ran de 18 casos rodaram"
    if (unset GITHUB_ACTIONS; PRECI_LINT_PARTE=1/2; lint_parte_ler) > /dev/null 2>&1; then
        fail "controle lint em partes FALHOU: a maquina local aceitou meio lint"
    fi
    rm -rf "$_lp_dir"
    echo "selftest: lint em partes OK ($_lp_ran casos e a recusa fora do CI)"
}

run_selftest_tidy_gate_control() {
    log "selftest: controle do estagio clang-tidy diante do banco de compilacao"
    gate_dir="$(mktemp -d "${TMPDIR}/glintfx-preci-tidy-gate.XXXXXX")"
    gate_fora="$FIXTURES_DIR/fora_do_banco/example.cpp"
    gate_unit="$FIXTURES_DIR/tidy_banco/unit.cpp"
    gate_lista="$gate_dir/lista-fora-do-banco.txt"

    # 1. todos fora do banco: passa, declara o nome, publica a lista e NAO roda clang-tidy
    tidy_banco_fixture "$FIXTURES_DIR/tidy_banco/banco_sem_unit.json" "$gate_dir/compile_commands.json"
    gate_rc=0
    gate_out="$(
        PRECI_LISTA_FORA_DO_BANCO="$gate_lista"
        FILES=("$gate_fora")
        run_tidy_batch() { echo "Running clang-tidy in 1 threads for 1 files out of 1 in compilation database ..."; echo "SENTINELA: clang-tidy rodou"; }
        tidy_sobre_files_em "$gate_dir" 2>&1
    )" || gate_rc=$?
    if [ "$gate_rc" -ne 0 ]; then
        rm -rf "$gate_dir"
        fail "controle clang-tidy FALHOU: todos fora do banco deveria passar (rc $gate_rc): $gate_out"
    fi
    case "$gate_out" in
        *"1 arquivo(s) fora do banco Linux, entregues ao lint do Windows:"*"fora_do_banco/example.cpp"*) ;;
        *) rm -rf "$gate_dir"; fail "controle clang-tidy FALHOU: a declaracao de entrega nao saiu: $gate_out" ;;
    esac
    case "$gate_out" in
        *"SENTINELA"*) rm -rf "$gate_dir"; fail "controle clang-tidy FALHOU: clang-tidy rodou com todos fora do banco" ;;
    esac
    if ! grep -qxF "$gate_fora" "$gate_lista"; then
        rm -rf "$gate_dir"; fail "controle clang-tidy FALHOU: a lista publicada nao contem o arquivo entregue"
    fi

    # 2. banco com zero entradas: reprova, mesmo com arquivos
    cp "$FIXTURES_DIR/tidy_banco/banco_vazio.json" "$gate_dir/compile_commands.json"
    gate_rc=0
    gate_out="$(
        FILES=("$gate_fora")
        run_tidy_batch() { echo "Running clang-tidy in 1 threads for 1 files out of 1 in compilation database ..."; echo "SENTINELA: clang-tidy rodou"; }
        tidy_sobre_files_em "$gate_dir" 2>&1
    )" || gate_rc=$?
    if [ "$gate_rc" -eq 0 ]; then
        rm -rf "$gate_dir"; fail "controle clang-tidy FALHOU: banco vazio foi aprovado"
    fi
    case "$gate_out" in
        *"SENTINELA"*) rm -rf "$gate_dir"; fail "controle clang-tidy FALHOU: clang-tidy rodou com banco vazio" ;;
    esac

    # 3. zero arquivos para classificar, com banco cheio: reprova
    tidy_banco_fixture "$FIXTURES_DIR/tidy_banco/banco_com_unit.json" "$gate_dir/compile_commands.json"
    gate_rc=0
    gate_out="$(
        FILES=()
        run_tidy_batch() { echo "Running clang-tidy in 1 threads for 1 files out of 1 in compilation database ..."; echo "SENTINELA: clang-tidy rodou"; }
        tidy_sobre_files_em "$gate_dir" 2>&1
    )" || gate_rc=$?
    if [ "$gate_rc" -eq 0 ]; then
        rm -rf "$gate_dir"; fail "controle clang-tidy FALHOU: varredura vazia foi aprovada"
    fi

    # 4. um dentro, um fora: roda o do banco e entrega o de fora (menos src/)
    gate_rc=0
    gate_out="$(
        PRECI_LISTA_FORA_DO_BANCO="$gate_lista"
        FILES=("$gate_unit" "$gate_fora" "src/fora_src.cpp")
        run_tidy_batch() { echo "Running clang-tidy in 1 threads for 1 files out of 1 in compilation database ..."; echo "SENTINELA: clang-tidy rodou"; }
        tidy_sobre_files_em "$gate_dir" 2>&1
    )" || gate_rc=$?
    if [ "$gate_rc" -ne 0 ]; then
        rm -rf "$gate_dir"; fail "controle clang-tidy FALHOU: misto deveria rodar (rc $gate_rc): $gate_out"
    fi
    case "$gate_out" in
        *"SENTINELA"*) ;;
        *) rm -rf "$gate_dir"; fail "controle clang-tidy FALHOU: misto nao chamou o lote de clang-tidy" ;;
    esac
    if ! grep -qxF "$gate_fora" "$gate_lista"; then
        rm -rf "$gate_dir"; fail "controle clang-tidy FALHOU: misto nao entregou o arquivo fora do banco"
    fi
    if grep -qxF "$gate_unit" "$gate_lista"; then
        rm -rf "$gate_dir"; fail "controle clang-tidy FALHOU: misto entregou arquivo que estava no banco"
    fi
    if grep -q '^src/' "$gate_lista"; then
        rm -rf "$gate_dir"; fail "controle clang-tidy FALHOU: misto entregou arquivo de src/ (o Windows ja o analisa)"
    fi

    # 5. analisados diferente do no banco: run-clang-tidy declara 0 arquivos
    #    para 1 entrada exata no banco - reprova antes de dar o estagio por verde
    tidy_banco_fixture "$FIXTURES_DIR/tidy_banco/banco_com_unit.json" "$gate_dir/compile_commands.json"
    gate_rc=0
    gate_out="$(
        FILES=("$gate_unit")
        run_tidy_batch() { echo "Running clang-tidy in 1 threads for 0 files out of 1 in compilation database ..."; }
        tidy_sobre_files_em "$gate_dir" 2>&1
    )" || gate_rc=$?
    if [ "$gate_rc" -eq 0 ]; then
        rm -rf "$gate_dir"; fail "controle clang-tidy FALHOU: analisados 0 != no banco 1 foi aprovado"
    fi
    case "$gate_out" in
        *"analisados=0 != no_banco=1"*) ;;
        *) rm -rf "$gate_dir"; fail "controle clang-tidy FALHOU: mensagem de analisados != no banco ausente: $gate_out" ;;
    esac

    # 6. cabecalho de contagem ausente: analisados desconhecido reprova, nunca presumido
    gate_rc=0
    gate_out="$(
        FILES=("$gate_unit")
        run_tidy_batch() { echo "SENTINELA: clang-tidy rodou"; }
        tidy_sobre_files_em "$gate_dir" 2>&1
    )" || gate_rc=$?
    if [ "$gate_rc" -eq 0 ]; then
        rm -rf "$gate_dir"; fail "controle clang-tidy FALHOU: cabecalho de contagem ausente foi aprovado"
    fi
    case "$gate_out" in
        *"nao imprimiu a contagem"*) ;;
        *) rm -rf "$gate_dir"; fail "controle clang-tidy FALHOU: mensagem de cabecalho ausente nao saiu: $gate_out" ;;
    esac

    rm -rf "$gate_dir"
    echo "selftest: controle do estagio clang-tidy OK (fora do banco declara e passa; banco vazio e varredura vazia reprovam; misto roda)"
}

run_selftest_empty_scan_control() {
    log "selftest: controle de varredura vazia"
    empty_dir="$(mktemp -d "${TMPDIR}/glintfx-preci-empty.XXXXXX")"
    if selftest_stage_format "$empty_dir" >/dev/null 2>&1; then
        rm -rf "$empty_dir"
        fail "controle de varredura vazia FALHOU: o estagio passou com 0 arquivos"
    fi
    rm -rf "$empty_dir"
    echo "selftest: controle de varredura vazia OK (0 arquivos foi recusado, nao aprovado)"
}

# --- selftest control for the ROOT_DIR resolution mechanism itself
# (achado IMPORTANTE de revisao adversarial, 25/08/2026): o conserto
# PRECI-ROOTDIR-SC2155 (linhas 45-60 deste arquivo) foi reproduzido ao
# vivo pelo revisor - reverter o bloco no arquivo rastreado e rodar
# `preci.sh --selftest` e `ctest -R preci_selftest` continuavam os dois
# verdes, porque nada na suite simulava a falha do `cd`. Este controle
# fecha essa lacuna.
#
# ROOT_DIR resolve nas primeiras linhas do script, ANTES da maioria das
# funcoes existir - por isso as duas formas sao exercitadas cada uma
# num subprocesso bash isolado, contra um $0 cujo
# `cd "$(dirname "$0")/.."` falha de proposito (ENOENT: o diretorio-pai
# nem existe). Nenhuma das duas toca o ROOT_DIR real desta execucao.
#
# A forma NOVA nao e uma copia literal: `declare -f resolve_root_dir`
# exporta para o subshell a MESMA funcao de producao (ver topo deste
# arquivo), entao uma regressao na funcao real e pega por este
# controle sem precisar manter duas copias em sincronia.

# Caminho cujo dirname()/.. nao existe, garantindo que o `cd` falhe por
# ENOENT e nao por permissao. $$ evita colisao entre execucoes
# concorrentes.
rootdir_cd_failure_target() {
    printf '%s' "/glintfx-rootdir-selftest-nao-existe-$$/sub/script.sh"
}

# A forma ANTIGA, tal como existia neste arquivo antes do conserto
# PRECI-ROOTDIR-SC2155: `readonly ROOT_DIR=$(...)` combinado mascara o
# exit code do `cd` atras do exit code do proprio builtin `readonly`
# (sempre 0 quando a atribuicao e valida, mesmo com o lado direito
# vazio). Mantida como literal de proposito: e a forma DESCARTADA, que
# este arquivo nao possui mais em lugar nenhum para reusar por funcao.
selftest_rootdir_old_form() {
    fake0="$1"
    bash -c '
        set -eu
        readonly ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
        printf "ROOT_DIR=[%s]\n" "$ROOT_DIR"
    ' "$fake0"
}

# A forma NOVA: reusa a funcao resolve_root_dir() REAL deste arquivo
# via `declare -f`, e reproduz em volta dela apenas a atribuicao e o
# `|| { ...; exit 1; }` que tambem existem, literalmente, no bloco do
# topo (linhas logo apos a definicao de resolve_root_dir).
selftest_rootdir_new_form() {
    fake0="$1"
    bash -c "
        $(declare -f resolve_root_dir)
        set -eu
        ROOT_DIR=\"\$(resolve_root_dir \"\$0\")\" || {
            echo 'preci.sh: nao foi possivel resolver ROOT_DIR (cd para o diretorio do script falhou)' >&2
            exit 1
        }
        readonly ROOT_DIR
        printf 'ROOT_DIR=[%s]\n' \"\$ROOT_DIR\"
    " "$fake0"
}

run_selftest_rootdir_cd_failure_control() {
    log "selftest: mascaramento de falha do cd na resolucao de ROOT_DIR"
    fake0="$(rootdir_cd_failure_target)"

    old_rc=0
    old_out="$(selftest_rootdir_old_form "$fake0" 2>&1)" || old_rc=$?
    [ "$old_rc" -eq 0 ] \
        || fail "controle do ROOT_DIR FALHOU: a forma ANTIGA deveria sair 0 mascarando a falha do cd (documentando o defeito ja conhecido), saiu $old_rc: $old_out"
    printf '%s\n' "$old_out" | grep -qF 'ROOT_DIR=[]' \
        || fail "controle do ROOT_DIR FALHOU: a forma ANTIGA deveria imprimir ROOT_DIR vazio, saida foi: $old_out"

    new_rc=0
    new_out="$(selftest_rootdir_new_form "$fake0" 2>&1)" || new_rc=$?
    [ "$new_rc" -eq 1 ] \
        || fail "controle do ROOT_DIR FALHOU: a forma NOVA (atual neste arquivo) deveria sair 1 quando o cd falha, saiu $new_rc: $new_out"
    printf '%s\n' "$new_out" | grep -qF 'nao foi possivel resolver ROOT_DIR' \
        || fail "controle do ROOT_DIR FALHOU: a forma NOVA saiu $new_rc mas sem o diagnostico esperado, saida foi: $new_out"

    echo "selftest: controle de mascaramento do cd (ROOT_DIR) OK (forma antiga sai 0 e mascara com ROOT_DIR vazio; forma atual sai 1 com diagnostico)"
}

# --- selftest controls for the two ctest-based stages (stage_ctest,
# stage_sanitizer): GODS_LAWS.md GL-20, the finding that reproved this
# fatia's first revision (adversarial review, FUND-4). `ctest` exits 0
# and prints "No tests were found!!!" on a build with zero registered
# tests, or zero tests matching a `-L` filter - the file-count floor
# above never covered this, because the unit of work here is a TEST,
# not a file. These controls run against a throwaway CMake project
# (language NONE, tests that just run `${CMAKE_COMMAND} -E true`), not
# the real $BUILD_DIR, so --selftest stays cheap: no compiler is
# invoked, only `cmake -S -B` (configure only) and `ctest -N` (counts
# without running anything).

selftest_ctest_project_dir() {
    mktemp -d "${TMPDIR}/glintfx-preci-ctest-selftest.XXXXXX"
}

# $2 (mode): with-unit-label registers one test carrying LABELS unit
# (mirrors glintfx_add_test in cmake/GlintfxTest.cmake); no-tests
# registers none (mirrors GLINTFX_BUILD_TESTS=OFF, or an empty suite);
# wrong-label registers one test WITHOUT the `unit` label (mirrors the
# exact defect the review found: `set_tests_properties(... LABELS
# unit)` disappearing from GlintfxTest.cmake in a future refactor -
# stage_sanitizer's `ctest -L "$CTEST_UNIT_LABEL_FILTER"` then matches
# zero tests even though the build has one); substring-label registers
# one test labeled `nonunit` (mirrors the OTHER defect the INBOX achado
# found, rodada 2 do FUND-4: an unanchored `-L unit` matches `nonunit`
# by substring - see run_selftest_ctest_count_substring_control below).
selftest_write_ctest_project() {
    dir="$1"
    mode="$2"
    {
        echo 'cmake_minimum_required(VERSION 3.28)'
        echo 'project(preci_selftest_ctest_probe NONE)'
        echo 'include(CTest)'
        case "$mode" in
            with-unit-label)
                echo 'add_test(NAME dummy COMMAND ${CMAKE_COMMAND} -E true)'
                echo 'set_tests_properties(dummy PROPERTIES LABELS unit)'
                ;;
            wrong-label)
                echo 'add_test(NAME dummy COMMAND ${CMAKE_COMMAND} -E true)'
                echo 'set_tests_properties(dummy PROPERTIES LABELS consume)'
                ;;
            substring-label)
                echo 'add_test(NAME dummy COMMAND ${CMAKE_COMMAND} -E true)'
                echo 'set_tests_properties(dummy PROPERTIES LABELS nonunit)'
                ;;
            no-tests) ;;
        esac
    } > "$dir/CMakeLists.txt"
    cmake -S "$dir" -B "$dir/build" -G Ninja >/dev/null 2>&1
}

run_selftest_ctest_count_positive_control() {
    dir="$(selftest_ctest_project_dir)"
    selftest_write_ctest_project "$dir" with-unit-label
    n_all="$(count_ctest_tests "$dir/build")"
    n_unit="$(count_ctest_tests "$dir/build" -L unit)"
    rm -rf "$dir"
    [ "$n_all" -eq 1 ] || fail "selftest: esperava 1 teste sem filtro, count_ctest_tests devolveu '$n_all'"
    [ "$n_unit" -eq 1 ] || fail "selftest: esperava 1 teste com -L unit, count_ctest_tests devolveu '$n_unit'"
    require_nonempty_tests "ctest[positivo]" "$n_all"         || fail "selftest: controle positivo (ctest) FALHOU - piso recusou 1 teste real"
    require_nonempty_tests "ctest[positivo -L unit]" "$n_unit"         || fail "selftest: controle positivo (ctest -L unit) FALHOU - piso recusou 1 teste rotulado unit"
    echo "selftest: controle positivo (ctest, com e sem -L unit) OK"
}

run_selftest_ctest_count_negative_control() {
    dir="$(selftest_ctest_project_dir)"
    selftest_write_ctest_project "$dir" no-tests
    n="$(count_ctest_tests "$dir/build")"
    rm -rf "$dir"
    [ "$n" -eq 0 ] || fail "selftest: esperava 0 testes em projeto sem nenhum add_test, count_ctest_tests devolveu '$n'"
    if require_nonempty_tests "ctest[negativo: zero testes]" "$n" 2>/dev/null; then
        fail "selftest: controle negativo (ctest) FALHOU - piso aprovou 0 testes"
    fi
    echo "selftest: controle negativo (ctest, projeto sem nenhum teste registrado) OK"
}

run_selftest_ctest_count_wrong_label_control() {
    dir="$(selftest_ctest_project_dir)"
    selftest_write_ctest_project "$dir" wrong-label
    n_all="$(count_ctest_tests "$dir/build")"
    n_unit="$(count_ctest_tests "$dir/build" -L unit)"
    rm -rf "$dir"
    [ "$n_all" -eq 1 ] || fail "selftest: esperava 1 teste sem filtro (rotulo errado), count_ctest_tests devolveu '$n_all'"
    [ "$n_unit" -eq 0 ] || fail "selftest: esperava 0 testes com -L unit (rotulo errado), count_ctest_tests devolveu '$n_unit'"
    if require_nonempty_tests "ctest[-L unit, rotulo ausente]" "$n_unit" 2>/dev/null; then
        fail "selftest: controle de rotulo ausente FALHOU - piso aprovou -L unit com 0 testes casando"
    fi
    echo "selftest: controle de rotulo ausente (ctest -L unit, 1 teste existe mas nenhum rotulado unit) OK"
}

# GODS_LAWS.md INBOX achado (rodada 2 da revisao do FUND-4, 24/08/2026):
# proves the substring-match danger CTEST_UNIT_LABEL_FILTER exists to
# close. A project whose only test carries LABELS nonunit - contains
# the word "unit" but is not the label `unit` - is the exact shape the
# achado measured live (unanchored `-L unit` returned Total Tests: 1
# for it, should have been 0). n_unanchored below documents that the
# danger is real; n_anchored uses the SAME constant stage_sanitizer
# uses, so a future edit that widens CTEST_UNIT_LABEL_FILTER back to a
# bare `unit` fails this control instead of shipping silently.
run_selftest_ctest_count_substring_control() {
    dir="$(selftest_ctest_project_dir)"
    selftest_write_ctest_project "$dir" substring-label
    n_unanchored="$(count_ctest_tests "$dir/build" -L unit)"
    n_anchored="$(count_ctest_tests "$dir/build" -L "$CTEST_UNIT_LABEL_FILTER")"
    rm -rf "$dir"
    [ "$n_unanchored" -eq 1 ] \
        || fail "selftest: esperava que '-L unit' (sem ancora) casasse por substring o rotulo 'nonunit' (o bug que o achado mediu ao vivo), count_ctest_tests devolveu '$n_unanchored'"
    [ "$n_anchored" -eq 0 ] \
        || fail "selftest: controle de substring FALHOU - '-L ${CTEST_UNIT_LABEL_FILTER}' casou o rotulo 'nonunit', deveria ser 0 (a ancora nao esta protegendo), count_ctest_tests devolveu '$n_anchored'"
    if require_nonempty_tests "ctest[-L ${CTEST_UNIT_LABEL_FILTER}, rotulo nonunit]" "$n_anchored" 2>/dev/null; then
        fail "selftest: controle de substring FALHOU - o piso aprovou 0 testes casando com o filtro ancorado"
    fi
    echo "selftest: controle de substring de rotulo (nonunit vs -L unit / -L ${CTEST_UNIT_LABEL_FILTER}) OK"
}

run_selftest_ctest_count_controls() {
    log "selftest: piso de contagem de testes (stage_ctest / stage_sanitizer)"
    run_selftest_ctest_count_positive_control
    run_selftest_ctest_count_negative_control
    run_selftest_ctest_count_wrong_label_control
    run_selftest_ctest_count_substring_control
}

# --- selftest controls for stage_untracked_guard (GODS_LAWS.md GL-40 /
# TODO.md PRECI-UNTRACKED). Every control below builds its OWN
# throwaway git repo and points enumerate_untracked_cpp_hpp at it via
# its directory parameter - never at $ROOT_DIR. Gating --selftest on
# the real tree would make its result depend on whatever another agent
# currently has in flight there (real, not hypothetical - see the
# comment on enumerate_untracked_cpp_hpp), which is itself the shape
# of defect GL-40 exists to forbid: a verdict resting on something
# undeclared.

selftest_untracked_guard_repo_dir() {
    mktemp -d "${TMPDIR}/glintfx-preci-untracked-repo.XXXXXX"
}

# One committed .cpp, nothing else - the baseline every control below
# starts from.
selftest_write_untracked_guard_repo() {
    dir="$1"
    git -C "$dir" init -q
    git -C "$dir" config user.email "preci-selftest@glintfx.invalid"
    git -C "$dir" config user.name "preci selftest"
    printf 'int tracked_probe() { return 0; }\n' > "$dir/tracked.cpp"
    git -C "$dir" add tracked.cpp
    git -C "$dir" commit -q -m "selftest: tracked.cpp"
}

run_selftest_untracked_guard_positive_control() {
    log "selftest: guarda de untracked - controle positivo (nada novo)"
    dir="$(selftest_untracked_guard_repo_dir)"
    selftest_write_untracked_guard_repo "$dir"
    enumerate_untracked_cpp_hpp "$dir"
    require_no_untracked_source \
        || fail "controle positivo (guarda-untracked) FALHOU: repositorio so com tracked.cpp committed deveria passar, o guarda reprovou"
    [ "${#FILES[@]}" -eq 0 ] \
        || fail "controle positivo (guarda-untracked) FALHOU: esperava 0 arquivos, FILES tinha ${#FILES[@]}"
    rm -rf "$dir"
    echo "selftest: guarda de untracked - controle positivo OK"
}

run_selftest_untracked_guard_negative_control() {
    log "selftest: guarda de untracked - controle negativo (arquivo novo solto)"
    dir="$(selftest_untracked_guard_repo_dir)"
    selftest_write_untracked_guard_repo "$dir"
    printf 'int solto() { return 1; }\n' > "$dir/solto.cpp"
    enumerate_untracked_cpp_hpp "$dir"
    if require_no_untracked_source 2>/dev/null; then
        rm -rf "$dir"
        fail "controle negativo (guarda-untracked) FALHOU: solto.cpp esta untracked e o guarda aprovou mesmo assim"
    fi
    [ "${#FILES[@]}" -eq 1 ] && [ "${FILES[0]}" = "solto.cpp" ] \
        || fail "controle negativo (guarda-untracked) FALHOU: esperava FILES=[solto.cpp], teve: ${FILES[*]-vazio}"
    rm -rf "$dir"
    echo "selftest: guarda de untracked - controle negativo OK (solto.cpp reprovado)"
}

# The "não deve bloquear demais" half of the fatia: a *.cpp covered by
# .gitignore (the shape of every build/ directory in this tree) must
# NEVER block, or the guard gets disabled within a week.
run_selftest_untracked_guard_ignored_control() {
    log "selftest: guarda de untracked - controle de arquivo ignorado (nao deve bloquear)"
    dir="$(selftest_untracked_guard_repo_dir)"
    selftest_write_untracked_guard_repo "$dir"
    printf 'build/\n' > "$dir/.gitignore"
    mkdir -p "$dir/build"
    printf 'int gerado() { return 2; }\n' > "$dir/build/gerado.cpp"
    enumerate_untracked_cpp_hpp "$dir"
    require_no_untracked_source \
        || fail "controle de arquivo ignorado (guarda-untracked) FALHOU: build/gerado.cpp esta coberto por .gitignore e nao deveria bloquear, o guarda reprovou"
    [ "${#FILES[@]}" -eq 0 ] \
        || fail "controle de arquivo ignorado (guarda-untracked) FALHOU: esperava 0 (respeitar .gitignore), FILES tinha ${#FILES[@]}: ${FILES[*]}"
    rm -rf "$dir"
    echo "selftest: guarda de untracked - controle de arquivo ignorado OK (.gitignore respeitado, nao bloqueou)"
}

# The floor's own "empty scan" control (GODS_LAWS.md GL-40 §4: "os tres
# controles da casa sao obrigatorios... e varredura vazia"), adapted to
# this floor's inverted semantics: here an empty FILES is normally the
# GOOD outcome, so the defect this floor could reproduce is a REAL git
# failure silently collapsing into "found nothing, so pass" instead of
# aborting loud. Runs enumerate_untracked_cpp_hpp in an isolated
# subshell (own process, like run_selftest_rootdir_cd_failure_control
# above) against a directory that is not a git repository at all.
# Prints the GIT_CEILING_DIRECTORIES value that fences git inside the
# directory $1: the PARENT of $1 first (a ceiling equal to the starting
# directory does not stop git; git(1), ENVIRONMENT), then the ceiling the
# caller already set, kept after ours. The same rule as
# tests/tools/selftest_git_fence.py, the fence of the five Python gates.
git_ceiling_fencing() {
    printf '%s' "${1%/*}${GIT_CEILING_DIRECTORIES:+:$GIT_CEILING_DIRECTORIES}"
}

run_selftest_untracked_guard_git_failure_control() {
    log "selftest: guarda de untracked - varredura vazia por falha real do comando (nao presumida)"
    nogit_dir="$(mktemp -d "${TMPDIR}/glintfx-preci-untracked-nogit.XXXXXX")"
    rc=0
    # The same fence the five Python gates put over their scratch folder
    # (SUITE-TMPDIR-PATHS, tests/tools/selftest_git_fence.py): git must
    # not walk up out of nogit_dir into a repository around TMPDIR (a
    # TMPDIR inside a checkout); see git_ceiling_fencing. Only this
    # subshell sees it; run_selftest already dropped GIT_DIR and siblings.
    out="$(GIT_CEILING_DIRECTORIES="$(git_ceiling_fencing "$nogit_dir")" bash -c "
        $(declare -f fail)
        $(declare -f enumerate_untracked_cpp_hpp)
        FILES=()
        enumerate_untracked_cpp_hpp '$nogit_dir'
        echo 'NAO_DEVERIA_CHEGAR_AQUI: FILES=(\${FILES[*]-vazio})'
    " 2>&1)" || rc=$?
    rm -rf "$nogit_dir"
    [ "$rc" -ne 0 ] \
        || fail "controle de falha real de git (guarda-untracked) FALHOU: diretorio sem repositorio deveria abortar a varredura, mas o subshell saiu 0: $out"
    printf '%s\n' "$out" | grep -qF 'varredura recusada' \
        || fail "controle de falha real de git (guarda-untracked) FALHOU: saiu $rc mas sem o diagnostico esperado, saida foi: $out"
    echo "selftest: guarda de untracked - varredura vazia por falha real do comando OK (falha do git nunca vira aprovacao silenciosa)"
}

# GATE-QUOTEPATH (01/09/2026): git's own default (core.quotepath=true)
# prints any path with a byte >= 0x80 as a C-style octal-escaped,
# double-quoted string. Pathspec matching itself (git ls-files -- '*.cpp')
# still finds an accented-named file - the extension is plain ASCII - but
# the LISTED name is the garbled quoted form, not the real path on disk,
# so it never actually reaches clang-format/clang-tidy/cppcheck as a
# usable filename. Fixed by GATE-DEPZERO-NOFORK's `git ls-files -z`
# (disables quoting entirely, not merely the core.quotepath=false this
# gate used to set - see enumerate_untracked_cpp_hpp above), which also
# covers the case core.quotepath=false alone never did: a hostile name
# (real newline/quote/backslash, quoted UNCONDITIONALLY per
# git-config(1)). This control asserts FILES holds the REAL path.
run_selftest_untracked_guard_accented_name_control() {
    log "selftest: guarda de untracked - controle de nome acentuado (GATE-QUOTEPATH)"
    dir="$(selftest_untracked_guard_repo_dir)"
    selftest_write_untracked_guard_repo "$dir"
    printf 'int acentuado() { return 3; }\n' > "$dir/Waylând.cpp"
    enumerate_untracked_cpp_hpp "$dir"
    if require_no_untracked_source 2>/dev/null; then
        rm -rf "$dir"
        fail "controle de nome acentuado (guarda-untracked) FALHOU: Waylând.cpp esta untracked e o guarda aprovou mesmo assim"
    fi
    [ "${#FILES[@]}" -eq 1 ] && [ "${FILES[0]}" = "Waylând.cpp" ] \
        || fail "controle de nome acentuado (guarda-untracked) FALHOU: esperava FILES=[Waylând.cpp] (caminho real, nao escapado por core.quotepath), teve: ${FILES[*]-vazio}"
    rm -rf "$dir"
    echo "selftest: guarda de untracked - controle de nome acentuado OK (Waylând.cpp reportado pelo caminho real, GATE-QUOTEPATH)"
}

# C7 (plano DEPZERO-NOFORK secao 3): espelho do controle de acentuado
# acima, mas com uma quebra de linha REAL no nome - a forma que
# core.quotepath=false sozinho NUNCA cobriu (git-config(1): quotado
# INCONDICIONALMENTE). Um array bash carrega qualquer byte, entao
# FILES[0] tem de conter o caminho real, com a quebra de linha embutida
# - nao a forma escapada "arquivo\ncom\nquebra.cpp" que o `git ls-files`
# sem `-z` teria impresso.
run_selftest_untracked_guard_newline_name_control() {
    log "selftest: guarda de untracked - controle de nome com quebra de linha (GATE-DEPZERO-NOFORK)"
    dir="$(selftest_untracked_guard_repo_dir)"
    selftest_write_untracked_guard_repo "$dir"
    nl="$(printf '\n.')"; nl="${nl%.}"
    hostile_name="hostil${nl}quebra.cpp"
    printf 'int hostil() { return 4; }\n' > "$dir/$hostile_name"
    enumerate_untracked_cpp_hpp "$dir"
    if require_no_untracked_source 2>/dev/null; then
        rm -rf "$dir"
        fail "controle de nome com quebra de linha (guarda-untracked) FALHOU: arquivo hostil esta untracked e o guarda aprovou mesmo assim"
    fi
    [ "${#FILES[@]}" -eq 1 ] && [ "${FILES[0]}" = "$hostile_name" ] \
        || fail "controle de nome com quebra de linha (guarda-untracked) FALHOU: esperava FILES=[$hostile_name] (caminho real, decodificado), teve: ${FILES[*]-vazio}"
    rm -rf "$dir"
    echo "selftest: guarda de untracked - controle de nome com quebra de linha OK (arquivo hostil reportado pelo caminho real, GATE-DEPZERO-NOFORK)"
}

# The composition rule of git_ceiling_fencing, on fixed paths (no git
# runs here): without a caller ceiling, only the parent; with one, the
# parent first and the caller's kept after it. The not-a-repository
# control above cannot see the difference (git runs only inside
# nogit_dir, where the parent is already the strictest ceiling), so the
# rule is proved here, on the function's own output.
run_selftest_git_ceiling_fencing_control() {
    log "selftest: guarda de untracked - cerca do git preserva a de quem chama"
    got="$(unset GIT_CEILING_DIRECTORIES; git_ceiling_fencing /fixture/tmp/nogit)"
    [ "$got" = "/fixture/tmp" ] \
        || fail "controle da cerca do git FALHOU: sem cerca de quem chama esperava '/fixture/tmp', teve '$got'"
    got="$(GIT_CEILING_DIRECTORIES=/caller/a:/caller/b git_ceiling_fencing /fixture/tmp/nogit)"
    [ "$got" = "/fixture/tmp:/caller/a:/caller/b" ] \
        || fail "controle da cerca do git FALHOU: com cerca de quem chama esperava '/fixture/tmp:/caller/a:/caller/b', teve '$got'"
    echo "selftest: guarda de untracked - cerca do git preserva a de quem chama OK (pai primeiro, a de quem chama depois)"
}

run_selftest_untracked_guard_controls() {
    log "selftest: guarda de arquivo novo nao rastreado (stage_untracked_guard)"
    run_selftest_untracked_guard_positive_control
    run_selftest_untracked_guard_negative_control
    run_selftest_untracked_guard_ignored_control
    run_selftest_untracked_guard_git_failure_control
    run_selftest_git_ceiling_fencing_control
    run_selftest_untracked_guard_accented_name_control
    run_selftest_untracked_guard_newline_name_control
}

# --- selftest controls for stage_debug's assert-count floor
# (GODS_LAWS.md GL-40, GATE-DEBUG): count_real_asserts_in_file and
# require_nonempty_asserts are tested directly against throwaway
# fixture files, never against the real tree (same reasoning as every
# other selftest control in this script - enumerate_untracked_cpp_hpp's
# own comment explains why the real tree is off-limits to --selftest).
# The real tree's own count is proven live every time stage_debug /
# --debug-only actually runs - that IS the varredura this floor exists
# to protect, and --selftest is not where it gets re-proven.

selftest_assert_fixture_file() {
    mktemp "${TMPDIR}/glintfx-preci-assert-fixture.XXXXXX.cpp"
}

run_selftest_assert_count_positive_control() {
    log "selftest: contagem de assert() de produto - controle positivo (assert real)"
    f="$(selftest_assert_fixture_file)"
    printf '#include <cassert>\nvoid f(int x) {\n    assert(x > 0 && "x deve ser positivo");\n}\n' > "$f"
    n="$(count_real_asserts_in_file "$f")"
    rm -f "$f"
    [ "$n" -eq 1 ] || fail "controle positivo (contagem de assert) FALHOU: esperava 1 assert() real, contou '$n'"
    require_nonempty_asserts "assert-count[positivo]" "$n" \
        || fail "controle positivo (contagem de assert) FALHOU: o piso recusou 1 assert() real"
    echo "selftest: contagem de assert() de produto - controle positivo OK"
}

# Two things that must NOT count, in the same fixture: a comment line
# that only discusses the mechanism (starts the line, after leading
# whitespace, with //), and a static_assert (compile-time, boundary-
# excluded because the char right before "assert(" is '_').
run_selftest_assert_count_negative_control() {
    log "selftest: contagem de assert() de produto - controle negativo (so comentario e static_assert)"
    f="$(selftest_assert_fixture_file)"
    printf '// assert() eh usado em builds de depuracao\nstatic_assert(sizeof(int) >= 2, "int precisa de ao menos 16 bits");\n' > "$f"
    n="$(count_real_asserts_in_file "$f")"
    rm -f "$f"
    [ "$n" -eq 0 ] || fail "controle negativo (contagem de assert) FALHOU: esperava 0 (comentario e static_assert nao contam), contou '$n'"
    if require_nonempty_asserts "assert-count[negativo]" "$n" 2>/dev/null; then
        fail "controle negativo (contagem de assert) FALHOU: o piso aprovou 0 assert() de produto"
    fi
    echo "selftest: contagem de assert() de produto - controle negativo OK (0 reprovado, nao aprovado)"
}

run_selftest_assert_count_controls() {
    log "selftest: piso de contagem de assert() de produto (stage_debug)"
    run_selftest_assert_count_positive_control
    run_selftest_assert_count_negative_control
}

# NOLINT-PISO-FIXTURE-EXCLUSAO: enumerate_tracked_cpp_hpp is the real
# enumeration of the cpp/hpp stages and carries ':!:tests/preci_fixtures/*'.
# The fixture controls above call nolint_sobre_files with an explicit file,
# so nothing else proves that exclusion: dropping it passed --selftest, and
# the real gate then scanned the bad fixtures on the server. The function
# hardcodes ROOT_DIR (readonly), so this control stages a copy of this
# script inside a throwaway git repo and calls the function there (the same
# trick as nolint_selftest_floor_expect).
run_selftest_enumerate_fixture_exclusion_control() {
    local repo staged out rc
    log "selftest: varredura real exclui tests/preci_fixtures/ (enumerate_tracked_cpp_hpp)"
    repo="$(mktemp -d "${TMPDIR}/glintfx-preci-enum-fixture.XXXXXX")" \
        || fail "controle enumerate: mktemp falhou"
    git init -q "$repo" || fail "controle enumerate: git init falhou"
    mkdir -p "$repo/tools" "$repo/src" "$repo/tests/preci_fixtures/nolint"
    printf 'int limpo() { return 0; }\n' > "$repo/src/limpo.cpp"
    printf 'int ruim() { return 0; } // NOLINT(misc-unused-parameters)\n' \
        > "$repo/tests/preci_fixtures/nolint/ruim.cpp"
    git -C "$repo" add -- src tests || fail "controle enumerate: git add falhou"
    staged="$repo/tools/preci-corpo.sh"
    sed '$d' "$ROOT_DIR/tools/preci.sh" > "$staged"
    printf '%s\n' 'enumerate_tracked_cpp_hpp' 'printf "%s\n" "${FILES[@]}"' >> "$staged"
    rc=0
    out="$(bash "$staged" 2>&1)" || rc=$?
    if [ "$rc" -ne 0 ]; then
        printf '%s\n' "$out" >&2
        fail "controle enumerate FALHOU: a varredura real recusou o repositorio de prova (rc=$rc)"
    fi
    if ! printf '%s\n' "$out" | grep -qxF 'src/limpo.cpp'; then
        printf '%s\n' "$out" >&2
        fail "controle enumerate FALHOU: src/limpo.cpp (arquivo limpo) nao esta na lista"
    fi
    if printf '%s\n' "$out" | grep -q '^tests/preci_fixtures/'; then
        printf '%s\n' "$out" >&2
        fail "controle enumerate FALHOU: a varredura real enumerou arquivo sob tests/preci_fixtures/ (exclusao ':!:tests/preci_fixtures/*' perdida)"
    fi
    rm -rf "$repo"
    echo "selftest: varredura real exclui tests/preci_fixtures/ OK"
}

# NOLINT-PROSA-ESCAPA-SO-COM-NOLINTNEXTLINE-LITERAL (TODO.md): the
# justification gate must read prose as prose and a real directive as a
# directive, in BOTH forms of prose: the literal word NOLINTNEXTLINE and a
# bare NOLINT. Each control runs nolint_sobre_files over one fixture under
# tests/preci_fixtures/nolint/ (ROOT_DIR is the real tree, so the path is
# relative to it) and checks the exit code and the two counts the stage
# prints. Those fixtures are excluded from every enumeration by
# ':!:tests/preci_fixtures/*', so the real gate never scans them.
# `set -e` is on: the capture uses `|| rc=$?` so a refusing gate is read,
# not allowed to abort the control before it is compared.
nolint_selftest_expect() {
    # $1 label, $2 fixture (relative to ROOT_DIR), $3 expected rc,
    # $4 expected real directives, $5 expected inert mentions.
    local out rc summary d i
    rc=0
    out="$( (FILES=("$2"); nolint_sobre_files) 2>&1 )" || rc=$?
    summary="$(printf '%s\n' "$out" | grep -m1 '^NOLINT-justification: [0-9]' || true)"
    d="$(printf '%s\n' "$summary" | sed -nE 's/^NOLINT-justification: ([0-9]+) diretiva.*, ([0-9]+) mencao.*/\1/p')"
    i="$(printf '%s\n' "$summary" | sed -nE 's/^NOLINT-justification: ([0-9]+) diretiva.*, ([0-9]+) mencao.*/\2/p')"
    if [ "$rc" -ne "$3" ] || [ "$d" != "$4" ] || [ "$i" != "$5" ]; then
        printf '%s\n' "$out" >&2
        fail "controle NOLINT '$1' FALHOU: esperava rc=$3 diretivas=$4 mencoes=$5, veio rc=$rc diretivas='$d' mencoes='$i'"
    fi
    echo "selftest: NOLINT '$1' OK (rc=$rc, diretivas=$d, mencoes inertes=$i)"
}

# NOLINT piso (estagio 5b): a varredura vazia TEM que ser recusada pelo
# piso (require_nonempty dentro de stage_nolint_justification), nao aprovada
# como "0 diretiva(s)". O piso mora no corpo do estagio e ROOT_DIR e readonly,
# entao o estagio real roda num subprocesso cujo $0 fica num repo git vazio
# (mesmo truque de resolve_root_dir). Confere a mensagem EXATA do piso: rc 1
# por outra causa nao conta como prova do piso.
nolint_selftest_floor_expect() {
    local empty_repo staged out rc
    empty_repo="$(mktemp -d "${TMPDIR}/glintfx-preci-nolint-piso.XXXXXX")"
    git init -q "$empty_repo" || fail "controle NOLINT piso: git init falhou"
    mkdir "$empty_repo/tools"
    staged="$empty_repo/tools/preci-corpo.sh"
    sed '$d' "$ROOT_DIR/tools/preci.sh" > "$staged"
    echo 'stage_nolint_justification' >> "$staged"
    rc=0
    out="$(bash "$staged" 2>&1)" || rc=$?
    rm -rf "$empty_repo"
    if [ "$rc" -eq 0 ]; then
        fail "controle NOLINT 'varredura vazia' FALHOU: o estagio passou com 0 arquivos (piso desligado?)"
    fi
    case "$out" in
        *'NOLINT-justification: varredura vazia (0 arquivos)'*) ;;
        *)
            printf '%s\n' "$out" >&2
            fail "controle NOLINT 'varredura vazia' FALHOU: o estagio recusou, mas nao pelo piso (esperava 'NOLINT-justification: varredura vazia (0 arquivos)')"
            ;;
    esac
    echo "selftest: NOLINT 'varredura vazia reprova pelo piso' OK (rc=$rc, piso recusou 0 arquivos)"
}

run_selftest_nolint_controls() {
    log "selftest: justificativa de NOLINT (estagio 5b) - prosa nas duas formas e diretivas reais"
    nolint_selftest_expect "prosa com NOLINTNEXTLINE por extenso" tests/preci_fixtures/nolint/prosa_nolintnextline.cpp 0 0 1
    nolint_selftest_expect "prosa com NOLINT solto" tests/preci_fixtures/nolint/prosa_nolint_solto.cpp 0 0 1
    nolint_selftest_expect "diretiva real sem razao reprova" tests/preci_fixtures/nolint/diretiva_sem_razao.cpp 1 1 0
    nolint_selftest_expect "diretiva de faixa sem razao reprova" tests/preci_fixtures/nolint/diretiva_faixa_sem_razao.cpp 1 2 0
    nolint_selftest_expect "diretivas reais com razao passam" tests/preci_fixtures/nolint/diretiva_com_razao.cpp 0 2 0
    nolint_selftest_expect "diretiva inerte: NEXTLINE sobre comentario reprova" tests/preci_fixtures/nolint/inerte_nextline_sobre_comentario.cpp 1 0 1
    nolint_selftest_expect "diretiva inerte: NEXTLINE sobre linha vazia reprova" tests/preci_fixtures/nolint/inerte_nextline_sobre_linha_vazia.cpp 1 0 1
    nolint_selftest_expect "diretiva inerte: NOLINT em linha de comentario reprova" tests/preci_fixtures/nolint/inerte_nolint_em_comentario.cpp 1 0 1
    nolint_selftest_expect "prosa que comeca o comentario passa" tests/preci_fixtures/nolint/prosa_no_inicio_do_comentario.cpp 0 0 3
    nolint_selftest_floor_expect
}

# PRECI-REQUIRE-NONEMPTY-PISO: the real stages (stage_format, stage_tidy,
# stage_cppcheck, stage_ps_syntax) call require_nonempty on a scan that
# comes from enumerate_*, and no other control reaches that call site:
# the selftest helpers above call selftest_stage_* with their own copies.
# Like nolint_selftest_floor_expect, this stages a copy of this script
# (minus its last line, `main "$@"`) inside a throwaway git repo with no
# tracked .cpp/.hpp/.ps1, and runs the REAL stage there. Stub tools on PATH
# record a call to the external tool with a marker file: the tool must never
# run when the floor works. Passes only if the stage refuses (rc != 0), the
# refusal is the stage's own literal message, and the marker is absent.
stage_floor_real_expect() {
    _pfr_fn="$1"; _pfr_tool="$2"; _pfr_expected="$3"
    _pfr_repo="$(mktemp -d "${TMPDIR}/glintfx-preci-piso-${_pfr_fn}.XXXXXX")" \
        || fail "controle piso real ($_pfr_fn): mktemp falhou"
    git init -q "$_pfr_repo" || fail "controle piso real ($_pfr_fn): git init falhou"
    mkdir "$_pfr_repo/tools" "$_pfr_repo/stubs" "$_pfr_repo/build-preci" \
        || fail "controle piso real ($_pfr_fn): mkdir falhou"
    # Pre-condicoes que tidy e cppcheck exigem ANTES da ferramenta, para que
    # um mutante sem o piso chegue ate ela: um banco de compilacao com uma
    # entrada (tidy_sobre_files_em) e PRECI_JOBS (main nao roda no staged).
    # Nao alteram o piso: a varredura continua vazia (nada rastreado).
    printf '[{"directory": "%s", "file": "src/prova.cpp", "command": "c++ -std=c++23 -c src/prova.cpp"}]\n' \
        "$_pfr_repo" > "$_pfr_repo/build-preci/compile_commands.json"
    printf '#!/bin/sh\n: > "%s"\nexit 0\n' "$_pfr_repo/ferramenta-chamada" > "$_pfr_repo/stubs/$_pfr_tool"
    chmod +x "$_pfr_repo/stubs/$_pfr_tool"
    _pfr_staged="$_pfr_repo/tools/preci-corpo.sh"
    sed '$d' "$ROOT_DIR/tools/preci.sh" > "$_pfr_staged"
    printf '%s\n' "$_pfr_fn" >> "$_pfr_staged"
    _pfr_rc=0
    _pfr_out="$(PRECI_JOBS=1 PATH="$_pfr_repo/stubs:$PATH" bash "$_pfr_staged" 2>&1)" || _pfr_rc=$?
    if [ -e "$_pfr_repo/ferramenta-chamada" ]; then
        printf '%s\n' "$_pfr_out" >&2
        fail "controle piso real ($_pfr_fn) FALHOU: '$_pfr_tool' foi chamada com varredura vazia (o piso nao recusou antes da ferramenta)"
    fi
    if [ "$_pfr_rc" -eq 0 ]; then
        printf '%s\n' "$_pfr_out" >&2
        fail "controle piso real ($_pfr_fn) FALHOU: o estagio passou com 0 arquivos (piso desligado?)"
    fi
    case "$_pfr_out" in
        *"$_pfr_expected"*) ;;
        *)
            printf '%s\n' "$_pfr_out" >&2
            fail "controle piso real ($_pfr_fn) FALHOU: o estagio recusou, mas nao pela frase literal do piso (esperava '$_pfr_expected')"
            ;;
    esac
    rm -rf "$_pfr_repo"
    _pfr_ran=$((_pfr_ran + 1))
    echo "selftest: piso de varredura vazia no estagio real $_pfr_fn OK (rc=$_pfr_rc, '$_pfr_tool' nao chamada)"
}

# Controles dos estagios que contam TESTES com `ctest -N` antes do piso
# (stage_clang_ctest, stage_ctest, stage_sanitizer, stage_debug). Como o
# piso vem antes de qualquer execucao, basta um `ctest` dublê que imprime a
# forma real de zero testes ("Total Tests: 0") e sai 0; nenhum teste roda.
# Os estagios que chamam `cmake` ANTES do piso (sanitizer, debug) recebem um
# `cmake` dublê que sai 0. clang_ctest precisa de um `clang++` no PATH
# (clang_presence_or_skip). stage_debug conta assert() de produto ANTES do
# seu piso de testes: a repo recebe um src/prova.cpp rastreado com assert(1),
# senao o piso de asserts recusa primeiro e o piso de testes nunca roda.
# Passa so se o estagio recusa (rc != 0) com a frase literal do proprio
# `fail` do estagio. Sem a chamada do piso, o estagio segue para o ctest
# real/isolado e sai com outra mensagem.
stage_floor_real_stubs_expect() {
    _pfr_fn="$1"; _pfr_expected="$2"; _pfr_seed="$3"
    shift 3
    _pfr_repo="$(mktemp -d "${TMPDIR}/glintfx-preci-piso-${_pfr_fn}.XXXXXX")" \
        || fail "controle piso real ($_pfr_fn): mktemp falhou"
    git init -q "$_pfr_repo" || fail "controle piso real ($_pfr_fn): git init falhou"
    mkdir "$_pfr_repo/tools" "$_pfr_repo/stubs" \
        || fail "controle piso real ($_pfr_fn): mkdir falhou"
    if [ "$_pfr_seed" = "com-assert" ]; then
        mkdir "$_pfr_repo/src" || fail "controle piso real ($_pfr_fn): mkdir src falhou"
        printf 'void prova() { assert(1); }\n' > "$_pfr_repo/src/prova.cpp"
        git -C "$_pfr_repo" add src/prova.cpp || fail "controle piso real ($_pfr_fn): git add falhou"
    fi
    cat > "$_pfr_repo/stubs/ctest" <<'STUB_EOF'
#!/bin/sh
echo 'Total Tests: 0'
exit 0
STUB_EOF
    for _pfr_t in "$@"; do
        printf '#!/bin/sh\nexit 0\n' > "$_pfr_repo/stubs/$_pfr_t"
    done
    chmod +x "$_pfr_repo"/stubs/*
    _pfr_staged="$_pfr_repo/tools/preci-corpo.sh"
    sed '$d' "$ROOT_DIR/tools/preci.sh" > "$_pfr_staged"
    printf '%s\n' "$_pfr_fn" >> "$_pfr_staged"
    _pfr_rc=0
    _pfr_out="$(PRECI_JOBS=1 PATH="$_pfr_repo/stubs:$PATH" bash "$_pfr_staged" 2>&1)" || _pfr_rc=$?
    if [ "$_pfr_rc" -eq 0 ]; then
        printf '%s\n' "$_pfr_out" >&2
        fail "controle piso real ($_pfr_fn) FALHOU: o estagio passou com zero testes (piso desligado?)"
    fi
    case "$_pfr_out" in
        *"$_pfr_expected"*) ;;
        *)
            printf '%s\n' "$_pfr_out" >&2
            fail "controle piso real ($_pfr_fn) FALHOU: o estagio recusou, mas nao pela frase literal do piso (esperava '$_pfr_expected')"
            ;;
    esac
    rm -rf "$_pfr_repo"
    _pfr_ran=$((_pfr_ran + 1))
    echo "selftest: piso de varredura vazia no estagio real $_pfr_fn OK (rc=$_pfr_rc, ctest com zero testes)"
}

# Limite honesto: o piso do clang-tidy (stage_tidy, recusa de tidy_gate_decide
# com 0 arquivos) NAO tem controle de selftest. Mutante conhecido: piso
# removido + ramificacao 5 reescrita com a frase do piso passa neste
# selftest (pendencia PRECI-REQUIRE-NONEMPTY-PISO). O piso em si continua
# no estagio; so o controle ficou de fora (decisao do lider de 19/12).
run_selftest_stage_floor_real_controls() {
    log "selftest: piso de varredura vazia nos estagios reais (format, cppcheck, sintaxe PowerShell, ctest, sanitizer, debug, ctest sob Clang)"
    _pfr_ran=0
    stage_floor_real_expect stage_format clang-format "estagio format recusado (varredura vazia)"
    stage_floor_real_expect stage_cppcheck cppcheck "estagio cppcheck recusado (varredura vazia)"
    stage_floor_real_expect stage_ps_syntax docker "estagio sintaxe PowerShell recusado (varredura vazia de *.ps1 rastreado - GATE-PS-SYNTAX, GODS_LAWS.md GL-40)"
    stage_floor_real_stubs_expect stage_ctest "estagio ctest recusado (varredura vazia de testes)" vazio
    stage_floor_real_stubs_expect stage_sanitizer "estagio sanitizer recusado (varredura vazia de testes rotulados unit" vazio cmake
    stage_floor_real_stubs_expect stage_debug "estagio debug recusado (varredura vazia de testes)" com-assert cmake
    stage_floor_real_stubs_expect stage_clang_ctest "estagio 11 recusado (varredura vazia de testes no build Clang compartilhado" vazio clang++
    [ "$_pfr_ran" -eq 7 ] || fail "selftest: controles do piso real rodaram $_pfr_ran de 7 (um controle foi removido ou quebrou)"
    echo "selftest: 7 de 7 controles do piso real rodaram"
}

# Debug on the selection (debug_ctest_da_selecao): the real function in a throwaway tree, with a fake selector that writes
# the list, a fake ctest whose registry is `comum_test` and `aninhado_test` (label montagem_propria), and the real
# conferir_lista.py. One case per outcome: run, declared skip, empty list (whole suite), selector error, no list file, name
# missing from the registry.
run_selftest_debug_selection_controls() {
    log "selftest: debug na selecao (roda, pula declarado, lista vazia roda tudo; reprova erro do seletor, falta da lista e nome fora do registro)"
    _dsc_repo="$(mktemp -d "${TMPDIR}/glintfx-preci-debug-selecao.XXXXXX")" || fail "controle debug na selecao: mktemp falhou"
    git init -q "$_dsc_repo" || fail "controle debug na selecao: git init falhou"
    mkdir -p "$_dsc_repo/tools/ci" "$_dsc_repo/stubs"
    cp "$ROOT_DIR/tools/ci/conferir_lista.py" "$_dsc_repo/tools/ci/"
    cat > "$_dsc_repo/tools/ci/seletor.py" <<'STUB_EOF'
import os
import sys
if os.environ["LISTA_FIXTURE"] in ("ERRO", "SEM_ARQUIVO"):
    sys.exit(os.environ["LISTA_FIXTURE"] == "ERRO")
with open(sys.argv[sys.argv.index("--saida-testes") + 1], "w", encoding="utf-8") as handle:
    handle.write(os.environ["LISTA_FIXTURE"])
STUB_EOF
    cat > "$_dsc_repo/stubs/ctest" <<'STUB_EOF'
#!/usr/bin/env python3
import json
import sys
nomes = ["comum_test", "aninhado_test"]
if "-LE" in sys.argv:
    nomes.remove("aninhado_test")
if "--tests-from-file" in sys.argv:
    with open(sys.argv[sys.argv.index("--tests-from-file") + 1], encoding="utf-8") as handle:
        lista = handle.read().split()
    nomes = [nome for nome in nomes if nome in lista]
if "--show-only=json-v1" in sys.argv:
    print(json.dumps({"tests": [{"name": nome} for nome in nomes]}))
else:
    print(("RODOU " if "--tests-from-file" in sys.argv else "RODOU TUDO ") + " ".join(nomes))
STUB_EOF
    chmod +x "$_dsc_repo/stubs/ctest"
    sed '$d' "$ROOT_DIR/tools/preci.sh" > "$_dsc_repo/tools/preci-corpo.sh"
    printf 'ctest_executa() { ctest "$@"; }\ndebug_ctest_da_selecao\n' >> "$_dsc_repo/tools/preci-corpo.sh"
    _dsc_ran=0
    while IFS='|' read -r _dsc_lista _dsc_rc_esperado _dsc_frase; do
        _dsc_rc=0
        _dsc_out="$(LISTA_FIXTURE="${_dsc_lista// /$'\n'}" GLINTFX_DEBUG_MUDANCAS=x GLINTFX_ROTULOS_FORA=montagem_propria PRECI_JOBS=1 \
            PATH="$_dsc_repo/stubs:$PATH" bash "$_dsc_repo/tools/preci-corpo.sh" 2>&1)" || _dsc_rc=$?
        if [ "$_dsc_rc" -ne "$_dsc_rc_esperado" ] || [[ "$_dsc_out" != *"$_dsc_frase"* ]]; then
            printf '%s\n' "$_dsc_out" >&2
            fail "controle debug na selecao FALHOU: lista '$_dsc_lista' deu rc=$_dsc_rc, esperado $_dsc_rc_esperado com '$_dsc_frase'"
        fi
        _dsc_ran=$((_dsc_ran + 1))
    done <<'CASOS_EOF'
comum_test aninhado_test|0|RODOU comum_test
aninhado_test|0|debug: PULADO, declarado
|0|RODOU TUDO comum_test
ERRO|1|estagio debug recusado (o seletor nao deu a lista de testes)
SEM_ARQUIVO|1|estagio debug recusado (o seletor nao gravou a lista de testes)
comum_test sumido_test|1|estagio debug recusado (a lista selecionada nao confere com o registro)
CASOS_EOF
    rm -rf "$_dsc_repo"
    [ "$_dsc_ran" -eq 6 ] || fail "controle debug na selecao FALHOU: rodaram $_dsc_ran de 6 casos"
    echo "selftest: debug na selecao OK (6 de 6 casos)"
}

# --- selftest controls for stage_win32_link's strict/diagnostic
# contract (WIN-CROSS-STAGE S2, GODS_LAWS.md L-02). Aponta para uma
# imagem docker deliberadamente inexistente (nunca para a real
# glintfx-msvc:latest): os dois caminhos que o checador python usa para
# chegar em rc=77 (docker ausente OU imagem fora do cache) sao
# equivalentes do ponto de vista deste controle - o que esta sendo
# testado e a DECISAO de stage_win32_link em cima do rc=77, nunca o
# checador python em si (esse ja tem prova propria, F5 do plano). Por
# isso o controle roda em QUALQUER host, com ou sem docker instalado, e
# e barato (a sonda "docker image inspect <inexistente>" falha em
# milissegundos, nunca chega perto de compilar nada).
#
# stage_win32_link chama `fail` (que da' `exit 1` de verdade) no
# caminho negativo - por isso cada controle roda a chamada dentro de um
# SUBSHELL `( ... )`: o `exit 1` dentro do subshell encerra so o
# subshell, nunca o processo --selftest inteiro (mesmo motivo de todo
# outro controle deste arquivo que testa um caminho de `fail`).
_GLINTFX_WIN32_LINK_SELFTEST_IMAGE='glintfx-msvc:inexistente-selftest'

run_selftest_win32_link_positive_control() {
    log "selftest: win32-link strict + GLINTFX_PRECI_WIN32=skip (controle positivo)"
    out="$(mktemp "${TMPDIR}/glintfx-preci-win32-pos.XXXXXX")"
    if ! (
        GLINTFX_WIN32_LINK_IMAGE="$_GLINTFX_WIN32_LINK_SELFTEST_IMAGE"
        GLINTFX_PRECI_WIN32="skip"
        export GLINTFX_WIN32_LINK_IMAGE GLINTFX_PRECI_WIN32
        stage_win32_link strict
    ) >"$out" 2>&1; then
        cat "$out" >&2
        rm -f "$out"
        fail "controle positivo (win32-link) FALHOU: GLINTFX_PRECI_WIN32=skip deveria pular DECLARADO (rc 0), reprovou"
    fi
    grep -q 'PULADO POR DECLARACAO (GLINTFX_PRECI_WIN32=skip)' "$out" \
        || {
            cat "$out" >&2
            rm -f "$out"
            fail "controle positivo (win32-link) FALHOU: linha de pulo declarado nao apareceu na saida"
        }
    rm -f "$out"
    echo "selftest: win32-link controle positivo OK (pulo declarado sob GLINTFX_PRECI_WIN32=skip)"
}

run_selftest_win32_link_negative_control() {
    log "selftest: win32-link strict sem excecao (controle negativo)"
    out="$(mktemp "${TMPDIR}/glintfx-preci-win32-neg.XXXXXX")"
    if (
        GLINTFX_WIN32_LINK_IMAGE="$_GLINTFX_WIN32_LINK_SELFTEST_IMAGE"
        unset GLINTFX_PRECI_WIN32
        export GLINTFX_WIN32_LINK_IMAGE
        stage_win32_link strict
    ) >"$out" 2>&1; then
        cat "$out" >&2
        rm -f "$out"
        fail "controle negativo (win32-link) FALHOU: docker/imagem ausentes foi APROVADO em modo strict sem GLINTFX_PRECI_WIN32=skip (era exatamente o 'calar' que S2 fecha)"
    fi
    grep -q 'estagio win32-link recusado' "$out" \
        || {
            cat "$out" >&2
            rm -f "$out"
            fail "controle negativo (win32-link) FALHOU: mensagem de recusa nao apareceu na saida"
        }
    rm -f "$out"
    echo "selftest: win32-link controle negativo OK (docker/imagem ausentes reprovado em modo strict, GATE-WIN32-LINK)"
}

run_selftest_win32_link_controls() {
    log "selftest: contrato strict/diagnostic de stage_win32_link (GLINTFX_PRECI_WIN32, GODS_LAWS.md L-02)"
    run_selftest_win32_link_positive_control
    run_selftest_win32_link_negative_control
}

# NOEXCEPT-ALLOC-B8 fatia F6: stage_noexcept_alloc so chama o script
# python (nenhuma logica propria em shell), entao o unico controle que
# faz sentido aqui e provar que o AUTOTESTE do proprio script (os dez
# controles de check_noexcept_alloc.py, incluindo as cinco fixtures
# sujas acusadas e as seis limpas absolvidas) roda de dentro de
# --selftest e sai 0 - a prova funda (calibracao, catraca, colisao de
# nome) mora no --selftest do script python, nunca duplicada aqui.
run_selftest_noexcept_alloc_controls() {
    log "selftest: check_noexcept_alloc.py --selftest (calibracao, fixtures, catraca de familia A)"
    if ! python3 "$ROOT_DIR/tests/tools/check_noexcept_alloc.py" --selftest; then
        fail "selftest: check_noexcept_alloc.py --selftest reprovou (ver saida acima)"
    fi
    echo "selftest: noexcept-alloc OK"
}

# CI-SPLIT-PER-OS D-A14 (item 2): tools/ci/floor.sh e' o piso de
# ferramentas de 6 jobs Linux do CI. O --autoteste dele roda o proprio
# script contra compilador, cmake e pkg-config FALSOS (nunca contra a
# maquina) e prova que cada piso reprova quando deve, inclusive o
# conserto B2 (cmake sem versao). Sem esta chamada o autoteste seria
# orfao (nada mecanico o executaria) - e o --selftest e' o que o job
# `lint` do CI roda.
run_selftest_floor_controls() {
    log "selftest: tools/ci/floor.sh --autoteste (piso de ferramentas contra compilador/cmake falsos)"
    if ! bash "$ROOT_DIR/tools/ci/floor.sh" --autoteste; then
        fail "selftest: floor.sh --autoteste reprovou (ver saida acima)"
    fi
    echo "selftest: piso de ferramentas OK"
}

# A5 etapa 2: pick_ctest_jobs (funcao pura) - cada limite da L-11 recusa ou
# recorta, e serial e' o padrao.
run_selftest_ctest_jobs_controls() {
    log "selftest: pick_ctest_jobs (grau do ctest local limitado pela L-11, recusas fechadas)"
    esperar() {
        nome="$1"; esperado="$2"; shift 2
        obtido="$(pick_ctest_jobs "$@")" || true
        case "$obtido" in
            "$esperado"*) echo "selftest: ctest_jobs $nome OK" ;;
            *) fail "selftest ctest_jobs $nome: esperado '$esperado', obtido '$obtido'" ;;
        esac
    }
    # ordem: pedido nproc docker mem_kb outros_builds
    esperar "padrao serial" 1 "" 16 0 20000000 0
    esperar "pedido 1" 1 1 16 0 20000000 0
    esperar "pedido 8 em 16 nucleos" 8 8 16 0 20000000 0
    esperar "docker ausente e' 0 legitimo" 8 8 16 absent 20000000 0
    esperar "teto de 13 threads" 13 20 32 0 20000000 0
    esperar "3 nucleos livres (8 nucleos -> 5)" 5 8 8 0 20000000 0
    esperar "RECUSA com container no ar" "RECUSA" 8 16 1 20000000 0
    esperar "RECUSA com docker presente e falhando" "RECUSA" 8 16 erro 20000000 0
    esperar "RECUSA com estado do docker vazio" "RECUSA" 8 16 "" 20000000 0
    esperar "RECUSA abaixo de 10 GiB livres" "RECUSA" 8 16 0 9000000 0
    esperar "RECUSA com MemAvailable vazio" "RECUSA" 8 16 0 "" 0
    esperar "RECUSA com MemAvailable nao numerico" "RECUSA" 8 16 0 abc 0
    esperar "RECUSA com outro build do projeto no ar" "RECUSA" 8 16 0 20000000 2
    esperar "RECUSA com a varredura de processos falhando" "RECUSA" 8 16 0 20000000 erro
    esperar "RECUSA com contagem de builds vazia" "RECUSA" 8 16 0 20000000 ""
    esperar "RECUSA pedido nao numerico" "RECUSA" abc 16 0 20000000 0
    esperar "pedido de 2^63, o primeiro que nao cabe no [ -gt ], vira o teto" 13 9223372036854775808 16 0 20000000 0
    esperar "runner do CI: o pedido vale inteiro" 4 4 4 "" "" "" runner
    esperar "runner do CI sem pedido e' serial" 1 "" 4 "" "" "" runner
    esperar "runner do CI recusa pedido nao numerico" "RECUSA" abc 4 "" "" "" runner
    # The degree reaches every ctest that runs tests, through ctest_executa.
    for caso in "4|--parallel 4 --test-dir x" "|--parallel 1 --test-dir x"; do
        obtido="$(executa_isolado() { echo "$*"; }; GITHUB_ACTIONS=true GLINTFX_CTEST_JOBS="${caso%%|*}"; ctest_executa --test-dir x)" || true
        case "$obtido" in
            *"paralelismo: "*"ctest ${caso#*|}"*) echo "selftest: ctest_executa com GLINTFX_CTEST_JOBS='${caso%%|*}' OK" ;;
            *) fail "selftest ctest_executa: esperado '${caso#*|}', obtido '$obtido'" ;;
        esac
    done
    echo "selftest: pick_ctest_jobs OK"
}

# J2 (CTO 29/09): count_project_builds, the scan of the builds of the
# machine that pick_ctest_jobs refuses to run alongside.
run_selftest_count_project_builds_controls() {
    log "selftest: count_project_builds (builds da maquina fora da arvore do preci)"
    # ordem das colunas: pid ppid args. J2 (CTO 29/09): conta QUALQUER cmake/ctest/
    # ninja/ninja-build da maquina, seja qual for o caminho, exceto a ARVORE do proprio preci.
    ps_fixture="    1     0 /sbin/init
  900     1 bash tools/preci.sh --fast
  901   900 /usr/bin/cmake --build build-preci
  902   901 /usr/bin/ninja-build -C build-preci
  903   902 /usr/bin/ctest --test-dir build-preci
  600     1 cmake --build build
  601     1 /usr/bin/ninja-build -C /home/x/proj/build
  602     1 ninja -C /var/tmp/copia/proj/build
  603     1 /usr/bin/ctest --test-dir /var/tmp/copia/proj/build-preci
  700     1 bash -c cmake_wrapper
  701     1 /usr/bin/python3 tools/x.py cmake"
    [ "$(count_project_builds "$ps_fixture" 900)" = 4 ] || fail "selftest count_project_builds: esperado 4 (cmake relativo, ninja-build, ninja de copia fora da arvore e ctest de copia; a arvore do proprio preci e bash/python que so' citam 'cmake' nao contam)"
    [ "$(count_project_builds "$ps_fixture" 999)" = 7 ] || fail "selftest count_project_builds: com outro pid como 'proprio', a arvore 900 deveria contar (esperado 7)"
    [ "$(count_project_builds "    1     0 /sbin/init" 900)" = 0 ] || fail "selftest count_project_builds: listagem sem build deve ser 0"
    [ "$(count_project_builds "" 900)" = erro ] || fail "selftest count_project_builds: listagem vazia deve ser 'erro' (fechado)"
    echo "selftest: count_project_builds OK"
}

# A selftest control that made a scratch directory removes it before it
# fails (fail leaves the script).
selftest_cleanup_fail() {
    rm -rf "$1"
    shift
    fail "$@"
}

# PRECI-LINT-JOBS: the rule of pick_preci_jobs, the degree that really
# reaches run-clang-tidy, cppcheck, `cmake --build` and gitleaks (stub
# tools that only write down their arguments and environment; the real
# ones are never called here), the refusals that never call a tool, and
# the exports of apply_preci_jobs read back from a child process.
run_selftest_preci_jobs_controls() {
    log "selftest: pick_preci_jobs e o grau que chega ao run-clang-tidy, ao cppcheck, ao cmake --build e ao gitleaks (PRECI-LINT-JOBS, L-11)"
    run_selftest_preci_jobs_rule_controls
    stub="$(mktemp -d "${TMPDIR}/glintfx-preci-jobs-stub.XXXXXX")" \
        || fail "selftest preci_jobs: mktemp falhou"
    preci_jobs_write_stubs "$stub"
    run_selftest_preci_jobs_reach_controls "$stub"
    run_selftest_preci_jobs_refusal_controls "$stub"
    run_selftest_preci_jobs_export_controls "$stub"
    rm -rf "$stub"
    echo "selftest: preci_jobs OK (15 regras, 5 chamadas com o grau certo, 7 recusas sem chamar a ferramenta, 3 exportacoes lidas por um processo filho)"
}

# The rule of pick_preci_jobs, one row per case (a pure function).
run_selftest_preci_jobs_rule_controls() {
    esperar_grau() {
        nome="$1"; esperado="$2"; shift 2
        obtido="$(pick_preci_jobs "$@")" || true
        if [ "$esperado" = RECUSA ]; then
            case "$obtido" in "RECUSA:"*) echo "selftest: preci_jobs $nome OK" ; return 0 ;; esac
        elif [ "$obtido" = "$esperado" ]; then
            echo "selftest: preci_jobs $nome OK"
            return 0
        fi
        fail "selftest preci_jobs $nome: esperado '$esperado', obtido '$obtido'"
    }
    # order: CMAKE_BUILD_PARALLEL_LEVEL nproc
    esperar_grau "pedido 8 em 16 nucleos (a cota do lider)" 8 8 16
    esperar_grau "sem pedido, 16 nucleos: 13 (3 livres)" 13 "" 16
    esperar_grau "sem pedido, 32 nucleos: 13 (teto da L-11)" 13 "" 32
    esperar_grau "sem pedido, 12 nucleos: 9 (3 livres)" 9 "" 12
    esperar_grau "sem pedido, 4 nucleos: 1 (3 livres)" 1 "" 4
    esperar_grau "sem pedido, 2 nucleos: piso 1" 1 "" 2
    esperar_grau "pedido 4 em 4 nucleos (um executor do CI)" 4 4 4
    esperar_grau "pedido acima do nproc vira o nproc" 16 32 16
    esperar_grau "RECUSA pedido nao numerico" RECUSA abc 16
    esperar_grau "RECUSA pedido zero" RECUSA 0 16
    esperar_grau "RECUSA zero a esquerda" RECUSA 08 16
    esperar_grau "RECUSA pedido negativo" RECUSA -2 16
    esperar_grau "RECUSA nproc vazio" RECUSA 8 ""
    esperar_grau "RECUSA nproc nao numerico" RECUSA 8 abc
    esperar_grau "pedido de 2^63, o primeiro que nao cabe no [ -gt ], vira o nproc" 16 9223372036854775808 16
}

# Stub tools in <dir>: run-clang-tidy, cppcheck, cmake and gitleaks only
# write down their arguments and the degree they got, into <dir>/calls.txt;
# nproc says 16.
preci_jobs_write_stubs() {
    for ferramenta in run-clang-tidy cppcheck cmake; do
        printf '#!/bin/sh\necho "%s cbpl=${CMAKE_BUILD_PARALLEL_LEVEL:-} $*" >> "%s/calls.txt"\n' \
            "$ferramenta" "$1" > "$1/$ferramenta"
    done
    printf '#!/bin/sh\necho "gitleaks gmp=${GOMAXPROCS:-} $*" >> "%s/calls.txt"\n' "$1" > "$1/gitleaks"
    printf '#!/bin/sh\necho 16\n' > "$1/nproc"
    chmod +x "$1/run-clang-tidy" "$1/cppcheck" "$1/cmake" "$1/gitleaks" "$1/nproc" \
        || selftest_cleanup_fail "$1" "selftest preci_jobs: chmod das ferramentas falsas falhou"
}

# The degree that reaches each tool, read in the stub calls of <stub>.
run_selftest_preci_jobs_reach_controls() {
    # Unset CMAKE_BUILD_PARALLEL_LEVEL and GOMAXPROCS on a 16-core stub: the
    # exports are what give `cmake --build` 13 instead of Ninja's nproc + 2,
    # and gitleaks 13 threads instead of every core.
    (
        PATH="$1:$PATH"
        unset CMAKE_BUILD_PARALLEL_LEVEL GOMAXPROCS
        apply_preci_jobs > /dev/null
        run_tidy_batch /selftest-build "$PRECI_JOBS" a.cpp b.cpp
        run_cppcheck_batch /selftest-build "$PRECI_JOBS" a.cpp
        stage_build
        stage_gitleaks
    ) > /dev/null 2>&1 || selftest_cleanup_fail "$1" "selftest preci_jobs: a rodada com as ferramentas falsas falhou"
    # The caller's 6 wins (the leader's quota reaches this script this way).
    (
        PATH="$1:$PATH"
        CMAKE_BUILD_PARALLEL_LEVEL=6
        export CMAKE_BUILD_PARALLEL_LEVEL
        apply_preci_jobs > /dev/null
        run_tidy_batch /selftest-build "$PRECI_JOBS" c.cpp
    ) > /dev/null 2>&1 || selftest_cleanup_fail "$1" "selftest preci_jobs: a rodada com o pedido 6 falhou"
    chamadas="$(cat "$1/calls.txt" 2> /dev/null || true)"
    for esperado_linha in \
        "run-clang-tidy cbpl=13 -p /selftest-build -quiet -j 13 a.cpp b.cpp" \
        "cppcheck cbpl=13 -j 13 --enable=warning,performance,portability" \
        "cmake cbpl=13 --build $BUILD_DIR" \
        "gitleaks gmp=13 detect --no-banner --source $ROOT_DIR --log-opts=--remerge-diff HEAD" \
        "run-clang-tidy cbpl=6 -p /selftest-build -quiet -j 6 c.cpp"; do
        case "$chamadas" in
            *"$esperado_linha"*) echo "selftest: preci_jobs chegou: '$esperado_linha' OK" ;;
            *) selftest_cleanup_fail "$1" "selftest preci_jobs: esperado '$esperado_linha' entre as chamadas; obtido '$chamadas'" ;;
        esac
    done
    n_chamadas="$(grep -c . "$1/calls.txt" || true)"
    [ "$n_chamadas" = 5 ] || selftest_cleanup_fail "$1" "selftest preci_jobs: esperado 5 chamadas registradas, obtido $n_chamadas"
}

# A missing or invalid degree never falls back to the tool's default:
# refused, and the tool is never called (the 5 calls of
# run_selftest_preci_jobs_reach_controls stay 5).
run_selftest_preci_jobs_refusal_controls() {
    for grau_ruim in "" abc 0; do
        if ( PATH="$1:$PATH"; run_tidy_batch /selftest-build "$grau_ruim" d.cpp ) > /dev/null 2>&1; then
            selftest_cleanup_fail "$1" "selftest preci_jobs: run_tidy_batch aceitou o grau '$grau_ruim'"
        fi
        if ( PATH="$1:$PATH"; run_cppcheck_batch /selftest-build "$grau_ruim" d.cpp ) > /dev/null 2>&1; then
            selftest_cleanup_fail "$1" "selftest preci_jobs: run_cppcheck_batch aceitou o grau '$grau_ruim'"
        fi
    done
    if ( PATH="$1:$PATH"; CMAKE_BUILD_PARALLEL_LEVEL=abc; export CMAKE_BUILD_PARALLEL_LEVEL; apply_preci_jobs ) > /dev/null 2>&1; then
        selftest_cleanup_fail "$1" "selftest preci_jobs: apply_preci_jobs aceitou CMAKE_BUILD_PARALLEL_LEVEL=abc"
    fi
    n_depois="$(grep -c . "$1/calls.txt" || true)"
    [ "$n_depois" = 5 ] || selftest_cleanup_fail "$1" "selftest preci_jobs: um grau recusado chegou a chamar a ferramenta ($n_depois chamadas, esperado 5)"
}

# What apply_preci_jobs EXPORTS, read by a child process: the nproc it
# reads (a 4-core runner with no request gets 1, not this machine's 13),
# the nproc cap on a request above it, and the caller's GOMAXPROCS (99 in
# every case) replaced by the one degree. The stub nproc of <stub> is
# rewritten per case.
run_selftest_preci_jobs_export_controls() {
    stub_dir="$1"
    esperar_exportado() {
        nome="$1"; esperado="$2"; nucleos="$3"; pedido="$4"
        printf '#!/bin/sh\necho %s\n' "$nucleos" > "$stub_dir/nproc"
        obtido="$( PATH="$stub_dir:$PATH"; unset CMAKE_BUILD_PARALLEL_LEVEL; export GOMAXPROCS=99
            [ "$pedido" = - ] || export CMAKE_BUILD_PARALLEL_LEVEL="$pedido"
            apply_preci_jobs > /dev/null && sh -c 'echo "cbpl=${CMAKE_BUILD_PARALLEL_LEVEL:-} gmp=${GOMAXPROCS:-}"' )" || true
        [ "$obtido" = "$esperado" ] && { echo "selftest: preci_jobs exporta, $nome OK"; return 0; }
        selftest_cleanup_fail "$stub_dir" "selftest preci_jobs exporta, $nome: esperado '$esperado', obtido '$obtido'"
    }
    esperar_exportado "sem pedido, 4 nucleos (um executor do CI)" "cbpl=1 gmp=1" 4 -
    esperar_exportado "pedido 32 em 16 nucleos" "cbpl=16 gmp=16" 16 32
    esperar_exportado "sem pedido, 16 nucleos" "cbpl=13 gmp=13" 16 -
}

# PRECI-CLANG-BUILD: clang_build_tree on three throwaway CMake projects
# that honour GLINTFX_WERROR the way cmake/GlintfxCompileOptions.cmake does:
# a clean one passes (both modes), one with the exact shape of the
# R2b defect in TWO files (an internal function used only inside decltype;
# Clang says -Wunneeded-internal-declaration, GCC says nothing) is REPROVED
# with both errors counted and both files named, and one with zero
# translation units is REPROVED (GL-40).
run_selftest_clang_stage_controls() {
    log "selftest: estagio 3b (build com Clang): limpo passa, a forma do defeito do Clang de 30/10 reprova, projeto sem unidade reprova (PRECI-CLANG-BUILD, GL-40)"
    # The selftest is the ctest case preci_selftest wherever clang-format,
    # clang-tidy and cppcheck exist (tests/CMakeLists.txt), and clang-tidy
    # does not bring clang++ along (Fedora's clang-tools-extra pulls only
    # clang-libs, measured in the CI lint log of 30/10/2026): refusing here
    # would be the spurious ctest failure that registration rule exists to
    # avoid. So this control declares itself not applicable, printed; the
    # real stage 3b still REFUSES without clang++. The CI lint job installs
    # clang, so the control runs there.
    if ! clang_compiler_present; then
        echo "selftest: estagio clang NAO APLICAVEL neste host (clang++ ausente do PATH) - declarado; o estagio 3b de verdade recusa sem ele, ou pula por GLINTFX_PRECI_CLANG=skip, declarado"
        return 0
    fi
    proj="$(mktemp -d "${TMPDIR}/glintfx-preci-clang.XXXXXX")" || fail "selftest clang: mktemp falhou"
    clang_fixture_write_projects "$proj"
    run_selftest_clang_clean_control "$proj"
    run_selftest_clang_dirty_control "$proj"
    run_selftest_clang_empty_control "$proj"
    run_selftest_clang_unknown_mode_control "$proj"
    run_selftest_clang_absence_controls "$proj"
    rm -rf "$proj"
    echo "selftest: estagio clang OK (2 limpos, 1 sujo com 2 erros, 1 vazio, 1 modo desconhecido, ausencia recusada e pulo declarado)"
}

# The three throwaway CMake projects in <dir>: limpo (one clean file), sujo
# (the shape of the defect in TWO files) and vazio (no translation unit).
clang_fixture_write_projects() {
    proj="$1"
    for caso in limpo sujo vazio; do
        mkdir -p "$proj/$caso" || selftest_cleanup_fail "$proj" "selftest clang: mkdir falhou"
        {
            echo 'cmake_minimum_required(VERSION 4.1)'
            echo 'project(preci_clang_fixture LANGUAGES CXX)'
            echo 'set(CMAKE_CXX_STANDARD 23)'
            echo 'set(CMAKE_CXX_STANDARD_REQUIRED ON)'
            echo 'add_compile_options(-Wall -Wextra -Wpedantic)'
            echo 'if(GLINTFX_WERROR)'
            echo '  add_compile_options(-Werror)'
            echo 'endif()'
            case "$caso" in
                vazio) echo 'add_custom_target(nothing_to_compile)' ;;
                sujo) echo 'add_library(fixture STATIC fixture.cpp fixture2.cpp)' ;;
                *) echo 'add_library(fixture STATIC fixture.cpp)' ;;
            esac
        } > "$proj/$caso/CMakeLists.txt"
    done
    {
        echo 'int glintfx_preci_clang_fixture() { return 0; }'
    } > "$proj/limpo/fixture.cpp"
    {
        echo '#include <type_traits>'
        echo 'namespace {'
        echo 'int only_in_decltype(int value) { return value; }'
        echo '}'
        echo 'static_assert(std::is_same_v<decltype(only_in_decltype(1)), int>);'
        echo 'int glintfx_preci_clang_fixture() { return 0; }'
    } > "$proj/sujo/fixture.cpp"
    sed 's/glintfx_preci_clang_fixture/glintfx_preci_clang_fixture2/' "$proj/sujo/fixture.cpp" > "$proj/sujo/fixture2.cpp" \
        || selftest_cleanup_fail "$proj" "selftest clang: sed falhou"
}

# The clean project of <dir> passes in both modes, with its summary line.
run_selftest_clang_clean_control() {
    saida="$(clang_build_tree "$1/limpo" "$1/limpo/b-compartilhado" compartilhado 2>&1)" \
        || selftest_cleanup_fail "$1" "selftest clang: o projeto limpo foi reprovado (compartilhado): $saida"
    case "$saida" in
        *"clang[compartilhado]: unidades=1 rc_configure=0 rc_build=0 erros=0 "*) echo "selftest: clang limpo (compartilhado) OK" ;;
        *) selftest_cleanup_fail "$1" "selftest clang: linha de resumo do limpo inesperada: $saida" ;;
    esac
    saida="$(clang_build_tree "$1/limpo" "$1/limpo/b-estatico" estatico 2>&1)" \
        || selftest_cleanup_fail "$1" "selftest clang: o projeto limpo foi reprovado (estatico): $saida"
    echo "selftest: clang limpo (estatico) OK"
}

# The dirty project of <dir> is reproved by the right warning, with both
# errors counted and both files named. Built ONE edge at a time: only
# `-k 0` reaches the second error (Ninja's default stops at the first
# failed edge).
run_selftest_clang_dirty_control() {
    if saida="$(CMAKE_BUILD_PARALLEL_LEVEL=1 clang_build_tree "$1/sujo" "$1/sujo/b" compartilhado 2>&1)"; then
        selftest_cleanup_fail "$1" "selftest clang: a forma do defeito de 30/10 PASSOU (o estagio nao morde): $saida"
    fi
    case "$saida" in
        *"Wunneeded-internal-declaration"*"clang[compartilhado]: unidades=2 rc_configure=0 rc_build="[1-9]*" erros=2 "*"arquivos_com_erro=[fixture.cpp fixture2.cpp]"*) echo "selftest: clang sujo reprovado pelo aviso certo, os dois arquivos nomeados (-k 0, um passo por vez) OK" ;;
        *) selftest_cleanup_fail "$1" "selftest clang: o sujo reprovou, mas nao pelo aviso esperado, sem os dois erros (-k 0) ou sem nomear os arquivos: $saida" ;;
    esac
}

# The project of <dir> with no translation unit is reproved (GL-40).
run_selftest_clang_empty_control() {
    if saida="$(clang_build_tree "$1/vazio" "$1/vazio/b" compartilhado 2>&1)"; then
        selftest_cleanup_fail "$1" "selftest clang: o projeto SEM unidade de traducao passou (varredura vazia aprovada): $saida"
    fi
    case "$saida" in
        *"clang[compartilhado]: unidades=0 "*) echo "selftest: clang sem unidade reprovado (piso de varredura) OK" ;;
        *) selftest_cleanup_fail "$1" "selftest clang: o vazio reprovou sem dizer unidades=0: $saida" ;;
    esac
}

# A mode other than compartilhado or estatico is refused.
run_selftest_clang_unknown_mode_control() {
    if clang_build_tree "$1/limpo" "$1/limpo/b-x" outro > /dev/null 2>&1; then
        selftest_cleanup_fail "$1" "selftest clang: modo desconhecido aceito"
    fi
}

# The real stage without clang++ on PATH (GODS_LAWS.md L-02): refuses by
# default, and skips only when the caller declares it. <dir> is the
# scratch directory removed on failure.
run_selftest_clang_absence_controls() {
    saida="$( PATH=/nonexistent; unset GLINTFX_PRECI_CLANG; clang_presence_or_skip 3b 2>&1 )" || true
    case "$saida" in
        *"PULADO"*) selftest_cleanup_fail "$1" "selftest clang: sem clang++ e sem declaracao, o estagio pulou (a ausencia passou calada): $saida" ;;
        *"estagio 3b recusado: clang++ ausente do PATH"*) ;;
        *) selftest_cleanup_fail "$1" "selftest clang: sem clang++ e sem declaracao, o estagio nao recusou: $saida" ;;
    esac
    saida="$( PATH=/nonexistent; GLINTFX_PRECI_CLANG=skip; clang_presence_or_skip 3b 2>&1 )" \
        && selftest_cleanup_fail "$1" "selftest clang: com o pulo declarado, o estagio seguiu como se o clang++ existisse: $saida"
    case "$saida" in
        *"PULADO POR DECLARACAO (GLINTFX_PRECI_CLANG=skip, clang++ ausente)"*) echo "selftest: clang ausente recusa, e o pulo so com declaracao, impresso OK" ;;
        *) selftest_cleanup_fail "$1" "selftest clang: o pulo declarado nao saiu impresso: $saida" ;;
    esac
}

run_selftest_ccache_controls() {
    log "selftest: setup_ccache (ligado, desligado pela chave, ausente; o estado e' sempre impresso)"
    # Each case runs in a subshell: setup_ccache exports, and the real
    # environment of this run must stay untouched. The launcher is preset
    # in the off cases, so "unset" is proven, not assumed.
    # The CI `lint` job runs this --selftest in a container with no ccache:
    # the "on" case uses a stub executable, never the real one.
    stub_dir="$(mktemp -d "${TMPDIR}/glintfx-preci-ccache-stub.XXXXXX")" \
        || fail "selftest ccache: mktemp falhou"
    printf '#!/bin/sh\nexit 0\n' > "$stub_dir/ccache"
    chmod +x "$stub_dir/ccache"
    # `fail` exits at once: the stub is removed BEFORE it, on every failure path.
    esperar() {
        nome="$1"; esperado_estado="$2"; esperado_lancador="$3"; chave="$4"; caminho="$5"
        obtido="$(
            unset CCACHE_DIR CCACHE_MAXSIZE
            GLINTFX_PRECI_CCACHE="$chave" \
                CMAKE_CXX_COMPILER_LAUNCHER=preset CMAKE_C_COMPILER_LAUNCHER=preset
            PATH="$caminho"
            setup_ccache /selftest-root
            echo "lancadores=[${CMAKE_C_COMPILER_LAUNCHER:-}|${CMAKE_CXX_COMPILER_LAUNCHER:-}]"
        )"
        case "$obtido" in
            *"$esperado_estado"*"lancadores=[$esperado_lancador]"*) echo "selftest: ccache $nome OK" ;;
            *) rm -rf "$stub_dir"; fail "selftest ccache $nome: esperado '$esperado_estado' com lancadores [$esperado_lancador], obtido '$obtido'" ;;
        esac
    }
    esperar "ligado" "ccache: ligado (dir=/var/tmp/ccache-glintfx, limite=3G, basedir=/selftest-root:" "ccache|ccache" 1 "$stub_dir:$PATH"
    rm -rf "$stub_dir"
    esperar "desligado pela chave" "ccache: desligado (GLINTFX_PRECI_CCACHE=0)" "|" 0 "$PATH"
    esperar "desligado por ausencia" "ccache: desligado (ccache nao encontrado" "|" 1 "/nonexistent"
}

run_selftest_ccache_mask_controls() {
    log "selftest: diretorio de mascara do ccache no PATH (ex.: /usr/lib64/ccache do Fedora) sai do PATH, com a chave ligada ou desligada"
    # Fake host: a stub ccache plus a mask dir whose c++/cc/g++/gcc are links
    # to it. Never depends on a real ccache or a real mask dir (the CI has none).
    mask_root="$(mktemp -d "${TMPDIR}/glintfx-preci-ccache-mask.XXXXXX")" \
        || fail "selftest ccache mascara: mktemp falhou"
    falhar() { rm -rf "$mask_root"; fail "$@"; }
    mkdir "$mask_root/bin" "$mask_root/mask" "$mask_root/maskclang" || falhar "selftest ccache mascara: mkdir falhou"
    printf '#!/bin/sh\nexit 0\n' > "$mask_root/bin/ccache"
    chmod +x "$mask_root/bin/ccache"
    for nome in c++ cc g++ gcc; do
        ln -s "$mask_root/bin/ccache" "$mask_root/mask/$nome" || falhar "selftest ccache mascara: ln falhou"
    done
    # A second mask dir with ONLY clang++/clang (PRECI-CLANG-BUILD): stage 3b
    # compiles with clang++, so this one has to leave PATH as well.
    for nome in clang++ clang; do
        ln -s "$mask_root/bin/ccache" "$mask_root/maskclang/$nome" || falhar "selftest ccache mascara: ln falhou"
    done
    observar() {
        (
            unset CCACHE_DISABLE
            GLINTFX_PRECI_CCACHE="$1"
            PATH="$mask_root/mask:$mask_root/maskclang:$mask_root/bin:$PATH"
            estado="$(setup_ccache /selftest-root)" || true
            # setup_ccache exports: re-run it in this shell for the environment.
            setup_ccache /selftest-root > /dev/null
            case ":$PATH:" in
                *":$mask_root/mask:"*) echo "mascara=no-PATH" ;;
                *) echo "mascara=fora-do-PATH" ;;
            esac
            case ":$PATH:" in
                *":$mask_root/maskclang:"*) echo "mascara_clang=no-PATH" ;;
                *) echo "mascara_clang=fora-do-PATH" ;;
            esac
            echo "disable=${CCACHE_DISABLE:-}"
            echo "$estado" | grep '^ccache: mascaras retiradas' || echo "mascaras retiradas: linha ausente"
        )
    }
    obtido="$(observar 0)"
    case "$obtido" in
        *"mascara=fora-do-PATH"*"mascara_clang=fora-do-PATH"*"disable=1"*"mascaras retiradas do PATH: 2"*) echo "selftest: ccache mascara com a chave desligada OK" ;;
        *) falhar "selftest ccache mascara (chave 0): esperado as duas mascaras fora do PATH, CCACHE_DISABLE=1 e '2' retiradas; obtido '$obtido'" ;;
    esac
    obtido="$(observar 1)"
    case "$obtido" in
        *"mascara=fora-do-PATH"*"mascara_clang=fora-do-PATH"*"disable="*"mascaras retiradas do PATH: 2"*) echo "selftest: ccache mascara com a chave ligada OK" ;;
        *) falhar "selftest ccache mascara (chave 1): esperado as duas mascaras fora do PATH e '2' retiradas; obtido '$obtido'" ;;
    esac
    rm -rf "$mask_root"
}

run_selftest_ccache_preconfigured_controls() {
    log "selftest: arvore de build JA configurada segue a chave do ccache (o ambiente so vale no primeiro configure)"
    if ! command -v ccache > /dev/null 2>&1; then
        echo "selftest: ccache preconfigurado NAO APLICAVEL neste host (ccache ausente; 0 de 2 controles executados, declarado - nao reprova)"
        return 0
    fi
    dir="$(mktemp -d "${TMPDIR}/glintfx-preci-ccache-pre.XXXXXX")" \
        || fail "selftest ccache preconfigurado: mktemp falhou"
    falhar() { rm -rf "$dir"; fail "$@"; }
    printf 'cmake_minimum_required(VERSION 3.20)\nproject(x CXX)\nadd_library(x STATIC x.cpp)\n' > "$dir/CMakeLists.txt"
    printf 'int x_fn() { return 0; }\n' > "$dir/x.cpp"
    lido() { sed -n 's/^CMAKE_CXX_COMPILER_LAUNCHER:[A-Z]*=//p' "$dir/build/CMakeCache.txt"; }
    # The state is proven by ccache's OWN counters, not by the message:
    # zero compiler calls through it when off, more than zero when on.
    chamadas() {
        CCACHE_DIR="$dir/cc" ccache --print-stats | awk -F'\t' \
            '$1=="direct_cache_hit"||$1=="preprocessed_cache_hit"||$1=="cache_miss"{n+=$2} END{print n+0}'
    }
    compilar() {
        CCACHE_DIR="$dir/cc" ccache -z > /dev/null
        CCACHE_DIR="$dir/cc" cmake --build "$dir/build" --clean-first > /dev/null 2>&1 || falhar "selftest ccache preconfigurado: build da arvore falhou"
    }
    # State 1: tree first configured WITH the launcher, then the switch turns it off.
    (GLINTFX_PRECI_CCACHE=1 setup_ccache /selftest-root > /dev/null
     cmake -S "$dir" -B "$dir/build" -G Ninja "${CCACHE_CMAKE_ARGS[@]}" > /dev/null 2>&1) \
        || falhar "selftest ccache preconfigurado: primeiro configure falhou"
    [ "$(lido)" = "ccache" ] || falhar "selftest ccache preconfigurado: arvore nao nasceu com o lancador (lido '$(lido)')"
    (GLINTFX_PRECI_CCACHE=0 setup_ccache /selftest-root > /dev/null
     cmake -S "$dir" -B "$dir/build" -G Ninja "${CCACHE_CMAKE_ARGS[@]}" > /dev/null 2>&1) \
        || falhar "selftest ccache preconfigurado: reconfigure desligado falhou"
    [ -z "$(lido)" ] || falhar "selftest ccache preconfigurado: arvore com lancador NAO desligou (lido '$(lido)')"
    compilar
    [ "$(chamadas)" = "0" ] || falhar "selftest ccache preconfigurado: desligado, mas o ccache contou $(chamadas) chamada(s)"
    echo "selftest: ccache preconfigurado com lancador e depois desligado OK"
    # State 2: tree first configured WITHOUT it, then the switch turns it on.
    (GLINTFX_PRECI_CCACHE=1 setup_ccache /selftest-root > /dev/null
     cmake -S "$dir" -B "$dir/build" -G Ninja "${CCACHE_CMAKE_ARGS[@]}" > /dev/null 2>&1) \
        || falhar "selftest ccache preconfigurado: reconfigure ligado falhou"
    [ "$(lido)" = "ccache" ] || falhar "selftest ccache preconfigurado: arvore sem lancador NAO ligou (lido '$(lido)')"
    compilar
    [ "$(chamadas)" -gt 0 ] || falhar "selftest ccache preconfigurado: ligado, mas o ccache contou ZERO chamadas"
    echo "selftest: ccache preconfigurado sem lancador e depois ligado OK"
    rm -rf "$dir"
}

run_selftest_stage_times_controls() {
    log "selftest: tempo por estagio (uma linha por estagio, o arquivo concorda, contagem que nao fecha reprova)"
    dir="$(mktemp -d "${TMPDIR}/glintfx-preci-tempos.XXXXXX")" \
        || fail "selftest tempos: mktemp falhou"
    falhar() { rm -rf "$dir"; fail "$@"; }
    estagio_lento() { sleep 1; }
    estagio_rapido() { :; }
    estagio_curto() { sleep 0.3; }
    saida="$(
        GLINTFX_PRECI_TEMPOS_DIR="$dir"
        STAGE_TIMES_MODO=selftest
        stage_times_init selftest
        timed_stage "a: lento" estagio_lento
        timed_stage "b: rapido" estagio_rapido
        timed_stage "c: rapido" estagio_rapido
        report_stage_times
    )" || falhar "selftest tempos: pipeline de mentira reprovou: $saida"
    linhas="$(printf '%s\n' "$saida" | grep -c '^estagio .* levou [0-9.]* s$' || true)"
    [ "$linhas" = "3" ] || falhar "selftest tempos: esperadas 3 linhas 'levou', obtidas '$linhas'"
    printf '%s\n' "$saida" | grep -q '^estagio a: lento levou 1\.[0-9] s$' \
        || falhar "selftest tempos: o estagio de 1 s nao foi medido como 1.x s: $saida"
    printf '%s\n' "$saida" | grep -q '3 estagio(s) cronometrado(s) de 3 executado(s), 3 no arquivo' \
        || falhar "selftest tempos: linha de contagem ausente ou errada: $saida"
    echo "selftest: tempos por estagio - 3 estagios, 3 linhas, arquivo concorda OK"
    # Sub-second precision: a 0.3 s stage must not come out as 0.0 under a
    # comma-decimal locale (pt_BR; a host without that locale measures in its
    # own, where the comma never appears).
    curto="$(
        LC_NUMERIC=pt_BR.UTF-8
        GLINTFX_PRECI_TEMPOS_DIR="$dir"
        STAGE_TIMES_MODO=selftest
        stage_times_init selftest
        timed_stage "d: curto" estagio_curto
    )"
    printf '%s\n' "$curto" | grep -q '^estagio d: curto levou 0\.[1-9] s$' \
        || falhar "selftest tempos: um estagio de 0.3 s nao foi medido com casa decimal (locale de virgula?): $curto"
    echo "selftest: tempos por estagio - precisao de sub-segundo sob locale de virgula OK"
    # Negative: the file loses an entry behind the counters' back. The
    # count has to stop closing, never pass.
    if (
        GLINTFX_PRECI_TEMPOS_DIR="$dir"
        STAGE_TIMES_MODO=selftest
        stage_times_init selftest
        timed_stage "a: rapido" estagio_rapido
        timed_stage "b: rapido" estagio_rapido
        printf '{"modo":"selftest","estagios":[]}\n' > "$STAGE_TIMES_FILE"
        report_stage_times
    ) > /dev/null 2>&1; then
        falhar "selftest tempos: arquivo sem estagios passou (a contagem nao foi conferida contra o arquivo)"
    fi
    echo "selftest: tempos por estagio - contagem que nao fecha reprova OK"
    rm -rf "$dir"
    python3 "$ROOT_DIR/tests/tools/preci_compare_times.py" --selftest \
        || falhar "selftest tempos: preci_compare_times.py --selftest reprovou"
}

run_selftest_cache_state_controls() {
    log "selftest: estado do cache do estagio ctest (base comparavel) e cobertura do cronometro nos modos parciais"
    esperar() {
        nome="$1"; esperado="$2"; estado="$3"; antes="$4"; depois="$5"
        obtido="$(
            CCACHE_STATE="$estado"
            ccache_counts() { echo "$depois"; }
            ccache_run_state "$antes"
        )"
        [ "$obtido" = "$esperado" ] || fail "selftest estado do cache $nome: esperado '$esperado', obtido '$obtido'"
        echo "selftest: estado do cache $nome OK"
    }
    esperar "desligado" "estado=desligado acerto=na chamadas=0" desligado "0 0" "0 0"
    esperar "ligado, 97 de 100 (quente)" "estado=ligado-quente acerto=97 chamadas=100" ligado "10 5" "107 8"
    esperar "ligado, 12 de 100 (frio)" "estado=ligado-frio acerto=12 chamadas=100" ligado "0 0" "12 88"
    esperar "ligado, sem compilar nada (quente, declarado)" "estado=ligado-quente acerto=na chamadas=0" ligado "50 9" "50 9"
    # Every mode function (run_full_pipeline, run_*_only, main) calls its stages THROUGH timed_stage: a bare
    # `stage_x` call there would run with no timing line, no JSON and no count.
    nus="$(awk '
        /^(run_full_pipeline|run_[a-z_0-9]*_only|main)\(\) \{/ { dentro = 1; next }
        /^}/ { dentro = 0 }
        dentro && /^ +stage_[a-z_0-9]+( |$)/ && $1 !~ /^stage_times_/ { print FILENAME ":" FNR ": " $0 }
    ' "$ROOT_DIR/tools/preci.sh")"
    [ -z "$nus" ] || fail "selftest cronometro: estagio chamado sem timed_stage: $nus"
    cobertos="$(grep -c '^ *timed_stage ' "$ROOT_DIR/tools/preci.sh" || true)"
    [ "$cobertos" -ge 20 ] || fail "selftest cronometro: so $cobertos chamadas de timed_stage no script (piso 20; varredura quebrada)"
    echo "selftest: cronometro cobre todos os modos ($cobertos chamadas de timed_stage, nenhuma chamada de estagio sem ele)"
}

# PRECI-TETO (GODS_LAWS.md L-11 global, item 2b; L-36 global): every pwsh
# container of stage_ps_syntax is created with its own ceiling, the
# ceiling is read back from the container object before it starts, and a
# container without it is removed without ever starting. A stub `docker`
# on PATH writes down every call and answers `inspect` with the line each
# case wants; the real docker is never called here. The numbers are the
# ones DECIDED for this ceiling (128 processes, 2 GiB, and the swap asked
# equal to the memory), written here by hand and never read from the
# constants under test.
ps_container_write_stub() {
    cat > "$1/docker" <<'GLINTFX_PS_STUB_EOF'
#!/usr/bin/env bash
printf '%s\n' "$*" >> "$PS_STUB_LOG"
case "$1" in
    create) echo 0123456789abcdef0123456789abcdef ;;
    inspect) [ -n "$PS_STUB_CEILING" ] || exit 1; echo "$PS_STUB_CEILING" ;;
    start) exit "$PS_STUB_START_RC" ;;
esac
exit 0
GLINTFX_PS_STUB_EOF
    chmod +x "$1/docker"
}

# One case against the stub: prints "rc=<status>", then every call the
# stub wrote down, one per line.
ps_container_case() {
    : > "$1/calls.log"
    case_rc=0
    (
        PATH="$1:$PATH"
        PS_STUB_LOG="$1/calls.log"
        PS_STUB_CEILING="$2"
        PS_STUB_START_RC="$3"
        export PATH PS_STUB_LOG PS_STUB_CEILING PS_STUB_START_RC
        run_ps_container -v /a:/b:ro,z glintfx-ps-stub-image pwsh -File /b/x.ps1
    ) > "$1/out.log" 2>&1 || case_rc=$?
    echo "rc=$case_rc"
    cat "$1/calls.log"
}

# Status 0 when the case output ($1) has the line $2, whole.
ps_case_has() {
    grep -q -x -F -- "$2" <<<"$1"
}

# Status 0 when the case output ($1) never started a container.
ps_case_never_started() {
    ! grep -q '^start' <<<"$1"
}

run_selftest_ps_container_controls() {
    log "selftest: o teto dos conteineres pwsh do GATE-PS-SYNTAX (PRECI-TETO, L-11 global item 2b)"
    stub="$(mktemp -d "${TMPDIR}/glintfx-ps-stub.XXXXXX")" || fail "selftest ps_container: mktemp falhou"
    ps_container_write_stub "$stub"
    cid=0123456789abcdef0123456789abcdef
    made="create --pull never --pids-limit 128 --memory 2147483648 --memory-swap 2147483648 -v /a:/b:ro,z glintfx-ps-stub-image pwsh -File /b/x.ps1"
    ruins=0
    out="$(ps_container_case "$stub" "128 2147483648 2147483648" 0)"
    { ps_case_has "$out" rc=0 && ps_case_has "$out" "$made" && ps_case_has "$out" "start --attach $cid" \
        && ps_case_has "$out" "rm -f $cid"; } \
        || { ruins=$((ruins + 1)); echo "selftest: ps_container FALHOU: A, teto lido igual ao decidido (esperado rc=0, o create com o teto, start e rm): $out"; }
    # A host without the swap controller: docker drops --memory-swap and
    # reads back -1. Processes and memory still hold, so the container
    # runs, and the line printed says what the object carries.
    out="$(ps_container_case "$stub" "128 2147483648 -1" 0)"
    { ps_case_has "$out" rc=0 && ps_case_has "$out" "$made" && ps_case_has "$out" "start --attach $cid" \
        && ps_case_has "$out" "rm -f $cid"; } \
        || { ruins=$((ruins + 1)); echo "selftest: ps_container FALHOU: G, swap descartado pelo hospedeiro (esperado rc=0, start e rm): $out"; }
    for lido in "<nil> 0 0" "128 0 0" ""; do
        out="$(ps_container_case "$stub" "$lido" 0)"
        { ! ps_case_has "$out" rc=0 && ps_case_never_started "$out" && ps_case_has "$out" "rm -f $cid"; } \
            || { ruins=$((ruins + 1)); echo "selftest: ps_container FALHOU: teto lido '$lido' (esperado rc diferente de 0, nenhum start, e o rm): $out"; }
    done
    out="$(ps_container_case "$stub" "128 2147483648 2147483648" 7)"
    { ps_case_has "$out" rc=7 && ps_case_has "$out" "rm -f $cid"; } \
        || { ruins=$((ruins + 1)); echo "selftest: ps_container FALHOU: E, o conteiner saiu 7 (esperado rc=7 e o rm): $out"; }
    rm -rf "$stub"
    echo "selftest: ps_container casos=6 falhas=$ruins"
    [ "$ruins" = 0 ] || fail "selftest ps_container: $ruins caso(s) reprovado(s) (PRECI-TETO)"
}

# PRECI-TETO-FIX1 (GODS_LAWS.md L-36 global; GL-40 of the project): the
# container launch lines of the file $1, outside comments: `docker run`,
# `docker create`, `docker container run` and `docker container create`.
# The regex stays on one line, and the selftest fixture spells the word
# through a variable, so no line of this script counts itself.
ps_launch_lines() {
    grep -E '^[^#]*docker[[:space:]]+(container[[:space:]]+)?(run|create)([[:space:]]|$)' "$1" || true
}

# PRECI-TETO-FIX1: prints "<launches> <launches with --pids-limit>" for
# the file $1.
ps_launch_counts() {
    local lines n m
    lines="$(ps_launch_lines "$1")"
    n="$(grep -c . <<<"$lines" || true)"
    m="$(grep -c -F -- '--pids-limit' <<<"$lines" || true)"
    echo "$n $m"
}

# PRECI-TETO-FIX1: the launch count, first on a fixture (H: every spelling
# of a launch is seen, a comment and a look-alike word are not) and then on
# this script itself (F: exactly one launch, the ceilinged create of
# ps_container_create). A launch written anywhere else would carry no
# ceiling.
run_selftest_ps_launch_count_controls() {
    log "selftest: contagem de lancamentos de conteiner no proprio preci.sh (PRECI-TETO, L-36 global)"
    fixture="$(mktemp "${TMPDIR}/glintfx-ps-launch.XXXXXX")" || fail "selftest ps_launch: mktemp falhou"
    d=docker
    printf '%s\n' "$d run --rm img" "    $d container create img" "# $d run img" \
        "out=\"\$($d container run --pids-limit 1 img)\"" "echo $d-runner" > "$fixture"
    ruins=0
    got="$(ps_launch_counts "$fixture")"
    [ "$got" = "3 1" ] \
        || { ruins=$((ruins + 1)); echo "selftest: ps_launch FALHOU: H, fixture com as quatro grafias e um comentario (esperado 3 1, lido $got): $(ps_launch_lines "$fixture")"; }
    got="$(ps_launch_counts "$ROOT_DIR/tools/preci.sh")"
    [ "$got" = "1 1" ] \
        || { ruins=$((ruins + 1)); echo "selftest: ps_launch FALHOU: F, lancamentos no script (esperado 1 1, lido $got): $(ps_launch_lines "$ROOT_DIR/tools/preci.sh")"; }
    rm -f "$fixture"
    echo "selftest: ps_launch casos=2 falhas=$ruins"
    [ "$ruins" = 0 ] || fail "selftest ps_launch: $ruins caso(s) reprovado(s) (PRECI-TETO)"
}

# --- EFIC-PRECI (E2): controles do modo --changed, do isolamento e do teto ---
#
# Cada controle prova um comportamento sem rodar o pipeline: o isolamento
# e' provado com as tres variaveis de janela PRESENTES no processo pai (um
# ambiente ja' limpo passaria verde por acidente, por isso o controle as
# exporta antes), a guarda de teto com dois cgroups de fixture (um sem
# teto, um com teto numerico), a lista do ctest com um ctest-falso que so'
# grava os argumentos, o zero com dois lados vazios, e o texto sem leitor
# com a linha que diz que pulou.
run_selftest_isolamento_control() {
    (
        unset GITHUB_ACTIONS
        WAYLAND_DISPLAY=sentinela-wayland
        WAYLAND_SOCKET=sentinela-socket
        DISPLAY=sentinela-x
        DBUS_SESSION_BUS_ADDRESS=sentinela-dbus
        export WAYLAND_DISPLAY WAYLAND_SOCKET DISPLAY DBUS_SESSION_BUS_ADDRESS
        isolamento_criar > /dev/null || fail "selftest: isolamento: preparo do diretorio XDG falhou"
        saida="$(executa_isolado env)" || fail "selftest: isolamento: executa_isolado falhou"
        if printf '%s\n' "$saida" | grep -Eq '^(WAYLAND_DISPLAY|WAYLAND_SOCKET|DISPLAY|DBUS_SESSION_BUS_ADDRESS)='; then
            rm -rf "$ISO_XDG_DIR"
            fail "selftest: isolamento: variavel de janela VAZOU para o ctest isolado"
        fi
        if ! printf '%s\n' "$saida" | grep -qxF "XDG_RUNTIME_DIR=$ISO_XDG_DIR"; then
            rm -rf "$ISO_XDG_DIR"
            fail "selftest: isolamento: XDG_RUNTIME_DIR do ctest nao aponta para o diretorio proprio"
        fi
        perm="$(stat -c %a "$ISO_XDG_DIR")"
        if [ "$perm" != "700" ]; then
            rm -rf "$ISO_XDG_DIR"
            fail "selftest: isolamento: diretorio XDG com permissao $perm (esperado 700)"
        fi
        if [ -n "$(ls -A "$ISO_XDG_DIR")" ]; then
            rm -rf "$ISO_XDG_DIR"
            fail "selftest: isolamento: diretorio XDG nao esta vazio"
        fi
        rm -rf "$ISO_XDG_DIR"
    ) || fail "selftest: controle de isolamento do ctest FALHOU"
    echo "selftest: controle de isolamento do ctest OK (WAYLAND_DISPLAY, WAYLAND_SOCKET, DISPLAY e DBUS_SESSION_BUS_ADDRESS retirados; XDG_RUNTIME_DIR 700 e vazio)"
}

run_selftest_teto_control() {
    # Os cgroups de fixture sao gerados em TMPDIR (nunca no repositorio: um memory.max com
    # cabecalho SPDX deixaria de ser um numero que o cat le). Sysfs de mentira em $dir/sys/fs/cgroup.
    (
        dir="$(mktemp -d "${TMPDIR}/glintfx-teto-selftest.XXXXXX")" || fail "selftest: teto: mktemp falhou"
        raiz="$dir/sys/fs/cgroup"
        mkdir -p "$raiz/sem-teto" "$raiz/com-teto" || { rm -rf "$dir"; fail "selftest: teto: mkdir falhou"; }
        printf 'max\n' > "$raiz/sem-teto/memory.max"
        printf 'max\n' > "$raiz/sem-teto/pids.max"
        printf '8589934592\n' > "$raiz/com-teto/memory.max"
        printf '512\n' > "$raiz/com-teto/pids.max"
        unset GLINTFX_CGROUP_EXCLUSIVO
        rc=0
        teto_checar "$raiz/sem-teto" > /dev/null || rc=$?
        if [ "$rc" != "2" ]; then rm -rf "$dir"; fail "selftest: controle de teto: cgroup com memory.max=max devia sair com 2 (saiu $rc)"; fi
        rc=0
        teto_checar "$raiz/com-teto" > /dev/null || rc=$?
        if [ "$rc" != "0" ]; then rm -rf "$dir"; fail "selftest: controle de teto: cgroup com teto numerico devia passar (saiu $rc)"; fi
        # A guarda: sem teto recusa com 2 e NAO exporta; com teto aceita, exporta o caminho aceito.
        rc=0
        # O estado no EXIT da subshell: a recusa nao pode ter exportado a variavel.
        ( trap 'echo "EXPORTADO=${GLINTFX_CGROUP_EXCLUSIVO:-}" > "$dir/sem.out"' EXIT; guarda_teto_de "/sem-teto" "$raiz" > /dev/null 2>&1 ) || rc=$?
        if [ "$rc" != "2" ]; then rm -rf "$dir"; fail "selftest: controle de teto: a guarda devia recusar o cgroup sem teto com 2 (saiu $rc)"; fi
        if ! grep -qxF "EXPORTADO=" "$dir/sem.out"; then rm -rf "$dir"; fail "selftest: controle de teto: a recusa exportou GLINTFX_CGROUP_EXCLUSIVO antes de sair"; fi
        ( guarda_teto_de "/com-teto" "$raiz" > "$dir/com.out" 2>&1; echo "EXPORTADO=${GLINTFX_CGROUP_EXCLUSIVO:-}" >> "$dir/com.out" ) \
            || { rm -rf "$dir"; fail "selftest: controle de teto: a guarda recusou o cgroup com teto numerico"; }
        if ! grep -qxF "EXPORTADO=/com-teto" "$dir/com.out"; then
            rm -rf "$dir"; fail "selftest: controle de teto: a guarda devia exportar GLINTFX_CGROUP_EXCLUSIVO=/com-teto so no cgroup aceito"
        fi
        if [ -n "${GLINTFX_CGROUP_EXCLUSIVO:-}" ]; then rm -rf "$dir"; fail "selftest: controle de teto: a exportacao vazou para o pai"; fi
        rm -rf "$dir"
    ) || fail "selftest: controle de teto FALHOU"
    echo "selftest: controle de teto OK (sem teto recusa com 2 e nao exporta; com teto numerico aceita e exporta o caminho aceito)"
}

run_selftest_subconjunto_ctest_control() {
    (
        dir="$(mktemp -d "${TMPDIR}/glintfx-efic-selftest.XXXXXX")" || fail "selftest: subconjunto: mktemp falhou"
        printf 'doc_test\n' > "$dir/lista.txt"
        # ctest-falso: so' grava os argumentos. Redefinido so' nesta subshell.
        ctest_executa() { printf '%s\n' "$@" > "$dir/args.txt"; }
        executa_ctest_lista "$dir/build" "$dir/lista.txt" > /dev/null || { rm -rf "$dir"; fail "selftest: subconjunto: executa_ctest_lista saiu com erro"; }
        if ! grep -qxF -- '--tests-from-file' "$dir/args.txt" || ! grep -qxF -- "$dir/lista.txt" "$dir/args.txt"; then
            rm -rf "$dir"
            fail "selftest: subconjunto: o ctest NAO recebeu a lista do resolver (--tests-from-file)"
        fi
        rm -rf "$dir"
    ) || fail "selftest: controle de subconjunto (ctest com a lista) FALHOU"
    echo "selftest: controle de subconjunto OK (o ctest recebe --tests-from-file com a lista do resolver)"
}

run_selftest_zero_caminhos_control() {
    (
        dir="$(mktemp -d "${TMPDIR}/glintfx-efic-selftest.XXXXXX")" || fail "selftest: zero: mktemp falhou"
        printf '%s\n' '{"modo":"completo","motivo":"zero caminhos tocados","caminhos":[],"por_caminho":[]}' > "$dir/arvore.json"
        printf '%s\n' '{"modo":"completo","motivo":"zero caminhos tocados","caminhos":[],"por_caminho":[]}' > "$dir/base.json"
        resumo="$(mesclar_classificacoes "$dir/uniao.json" "$dir/base.json" "$dir/arvore.json")" \
            || { rm -rf "$dir"; fail "selftest: zero: a mesclagem saiu com erro"; }
        case "$resumo" in
            *"zero=1"*) ;;
            *) rm -rf "$dir"; fail "selftest: zero: dois lados vazios deviam dar zero=1 (saida: $resumo)" ;;
        esac
        printf '%s\n' '{"modo":"completo","motivo":"base ausente: v9 nao existe neste repositorio","caminhos":[],"por_caminho":[]}' > "$dir/base.json"
        resumo="$(mesclar_classificacoes "$dir/uniao.json" "$dir/base.json" "$dir/arvore.json")" \
            || { rm -rf "$dir"; fail "selftest: zero: a mesclagem (base ausente) saiu com erro"; }
        case "$resumo" in
            *"modo=completo zero=0"*) ;;
            *) rm -rf "$dir"; fail "selftest: zero: base ausente deve dar completo com zero=0, nunca zero (saida: $resumo)" ;;
        esac
        rm -rf "$dir"
    ) || fail "selftest: controle de zero caminhos FALHOU"
    echo "selftest: controle de zero caminhos OK (zero reprova; base ausente segue completo, nunca zero)"
}

run_selftest_texto_sem_leitor_control() {
    saida="$(changed_pula_texto 3)" || fail "selftest: texto sem leitor: a funcao saiu com erro"
    case "$saida" in
        *"seletor: texto sem leitor, testes pulados (3 caminhos)"*) ;;
        *) fail "selftest: texto sem leitor: a linha que diz que pulou nao saiu (saida: $saida)" ;;
    esac
    case "$saida" in
        *"PULADO (seletor: texto sem leitor)"*) ;;
        *) fail "selftest: texto sem leitor: estagio pulado sem a linha PULADO (saida: $saida)" ;;
    esac
    echo "selftest: controle de texto sem leitor OK (pula, diz que pulou, e imprime PULADO por estagio)"
}

run_selftest_lint_sem_gitleaks_control() {
    # EFIC-PRECI (sonda S1 da E5): o --lint-only nao chama o gitleaks. Um gitleaks falso que grava a
    # chamada e sai 127 (o que a imagem do lint faz) prova que o seletor de lint nao o chama. O mesmo
    # falso com CHG_LINT=nao prova que o --changed local continua chamando o 5c (controle negativo).
    (
        dir="$(mktemp -d "${TMPDIR}/glintfx-lint-gitleaks-selftest.XXXXXX")" || fail "selftest: lint sem gitleaks: mktemp falhou"
        printf '#!/bin/sh\necho chamada >> "%s/calls.txt"\nexit 127\n' "$dir" > "$dir/gitleaks" \
            || { rm -rf "$dir"; fail "selftest: lint sem gitleaks: nao gravei o gitleaks falso"; }
        chmod +x "$dir/gitleaks" || { rm -rf "$dir"; fail "selftest: lint sem gitleaks: chmod do gitleaks falso falhou"; }
        PATH="$dir:$PATH"
        CHG_LINT="sim"
        saida="$(changed_gitleaks 2>&1)" || { rm -rf "$dir"; fail "selftest: lint sem gitleaks: a funcao saiu com erro (saida: $saida)"; }
        if [ -e "$dir/calls.txt" ]; then
            rm -rf "$dir"
            fail "selftest: lint sem gitleaks: o --lint-only CHAMOU o gitleaks (o 5c tinha de pular)"
        fi
        case "$saida" in
            *"5c: gitleaks PULADO (seletor: gitleaks tem trabalho proprio no CI)"*) ;;
            *) rm -rf "$dir"; fail "selftest: lint sem gitleaks: a linha PULADO nao saiu (saida: $saida)" ;;
        esac
        CHG_LINT="nao"
        if changed_gitleaks > /dev/null 2>&1; then
            rm -rf "$dir"
            fail "selftest: --changed: o gitleaks falso saiu 127 e a funcao devia falhar"
        fi
        [ -e "$dir/calls.txt" ] || { rm -rf "$dir"; fail "selftest: --changed: o 5c nao chamou o gitleaks (o pulo vazou para o --changed)"; }
        rm -rf "$dir"
    ) || fail "selftest: controle lint sem gitleaks FALHOU"
    echo "selftest: controle lint sem gitleaks OK (--lint-only pula o 5c e diz que pulou; --changed continua chamando o gitleaks)"
}

run_selftest_zero_recusa_control() {
    # E2-fix1 (B1 da revisao N3 da E2): a RECUSA do zero, e nao so' a mesclagem. Uma fixture git com
    # o preci e o seletor COMMITADOS (senao a propria copia conta como mudanca), sem mudanca nenhuma.
    # O script e' carregado da fixture, para que a raiz seja ela (ROOT_DIR e' somente leitura aqui);
    # run_mudancas tem de sair 1 e dizer "nada tocado". So' a classificacao roda: a recusa vem antes
    # de qualquer estagio. A sabotagem que troca a recusa por "exit 0" tem de deixar este controle vermelho.
    (
        dir="$(mktemp -d "${TMPDIR}/glintfx-zero-selftest.XXXXXX")" || fail "selftest: zero recusa: mktemp falhou"
        git init -q "$dir" || fail "selftest: zero recusa: git init falhou"
        git -C "$dir" config user.email "selftest@preci.invalid"
        git -C "$dir" config user.name "preci selftest"
        mkdir -p "$dir/tools/ci"
        cp "$ROOT_DIR/tools/preci.sh" "$dir/tools/preci.sh"
        cp "$ROOT_DIR/tools/ci/seletor.py" "$dir/tools/ci/seletor.py"
        grep -E "^(tools/ci/seletor\.py|tools/preci\.sh) " "$ROOT_DIR/tools/ci/varreduras-de-arvore.txt" > "$dir/tools/ci/varreduras-de-arvore.txt"
        git -C "$dir" add -A && git -C "$dir" commit -q -m base || fail "selftest: zero recusa: commit da fixture falhou"
        saida="$(bash -c 'source <(sed "\$d" "$0"); PRECI_OWNER="$BASHPID"; trap preci_limpa EXIT; run_mudancas HEAD nao' "$dir/tools/preci.sh" 2>&1)" && rc=0 || rc=$?
        rm -rf "$dir"
        if [ "$rc" != "1" ]; then fail "selftest: zero recusa: sem mudanca devia sair 1 (saiu $rc): $saida"; fi
        case "$saida" in
            *"nada tocado contra HEAD; use --since <rev>"*) ;;
            *) fail "selftest: zero recusa: a recusa nao disse 'nada tocado' (saida: $saida)" ;;
        esac
    ) || fail "selftest: controle de zero recusa FALHOU"
    echo "selftest: controle de zero recusa OK (sem mudanca, run_mudancas sai 1 com 'nada tocado')"
}

run_selftest_efic_preci_controls() {
    run_selftest_isolamento_control
    run_selftest_teto_control
    run_selftest_subconjunto_ctest_control
    run_selftest_zero_caminhos_control
    run_selftest_texto_sem_leitor_control
    run_selftest_lint_sem_gitleaks_control
    run_selftest_zero_recusa_control
}

run_selftest() {
    # Variables that pin a repository whatever directory git runs in, and
    # that GIT_CEILING_DIRECTORIES does not reach (git(1), ENVIRONMENT).
    # Inherited from a caller (a git hook, say), they would send the git
    # calls of the fixtures below into the caller's repository instead of
    # the fixture's own (SUITE-TMPDIR-PATHS). This process is --selftest
    # only, so dropping them here touches nothing else.
    unset GIT_DIR GIT_WORK_TREE GIT_COMMON_DIR GIT_INDEX_FILE GIT_OBJECT_DIRECTORY \
        GIT_ALTERNATE_OBJECT_DIRECTORIES
    run_selftest_positive_control
    run_selftest_negative_control
    run_selftest_empty_scan_control
    run_selftest_tidy_gate_control
    run_selftest_lint_exclusions_control
    run_selftest_lint_partes_control
    run_selftest_rootdir_cd_failure_control
    run_selftest_ctest_count_controls
    run_selftest_untracked_guard_controls
    run_selftest_assert_count_controls
    run_selftest_nolint_controls
    run_selftest_stage_floor_real_controls
    run_selftest_debug_selection_controls
    run_selftest_enumerate_fixture_exclusion_control
    run_selftest_win32_link_controls
    run_selftest_noexcept_alloc_controls
    run_selftest_floor_controls
    run_selftest_ctest_jobs_controls
    run_selftest_count_project_builds_controls
    run_selftest_preci_jobs_controls
    run_selftest_clang_stage_controls
    run_selftest_ccache_controls
    run_selftest_ccache_mask_controls
    run_selftest_ccache_preconfigured_controls
    run_selftest_stage_times_controls
    run_selftest_cache_state_controls
    run_selftest_ps_container_controls
    run_selftest_ps_launch_count_controls
    run_selftest_efic_preci_controls
    echo "preci.sh --selftest: TODOS OS CONTROLES PASSARAM"
}

# --- pipelines ---

run_lint_only() {
    timed_stage "1: clang-format" na_parte_1 stage_format
    timed_stage "2: configure (-Werror)" stage_configure
    timed_stage "3: build" stage_build_lint
    timed_stage "4: clang-tidy" stage_tidy
    timed_stage "5: cppcheck" na_parte_1 stage_cppcheck
    timed_stage "5b: justificativa de NOLINT" na_parte_1 stage_nolint_justification
    timed_stage "5d: noexcept-alloc (NOEXCEPT-ALLOC-B8)" na_parte_1 stage_noexcept_alloc
    report_stage_times
    echo "preci.sh --lint-only: VERDE"
}

stage_lista_lint_windows() {
    [ -n "${PRECI_LISTA_FORA_DO_BANCO:-}" ] || fail "lista do lint Windows recusada: PRECI_LISTA_FORA_DO_BANCO vazio"
    enumerate_tracked_cpp
    tidy_classifica_em "$BUILD_DIR"
    [ -f "$PRECI_LISTA_FORA_DO_BANCO" ] || fail "lista do lint Windows nao foi gravada"
    echo "lista do lint Windows: $(wc -l < "$PRECI_LISTA_FORA_DO_BANCO") arquivo(s) em $PRECI_LISTA_FORA_DO_BANCO"
}

run_lista_lint_windows_only() {
    timed_stage "2: configure (-Werror)" stage_configure
    timed_stage "4: lista entregue ao lint Windows" stage_lista_lint_windows
    report_stage_times
    echo "preci.sh --lista-lint-windows: VERDE"
}

run_sanitizer_only() {
    timed_stage "7: sanitizer (ASan/UBSan)" stage_sanitizer
    report_stage_times
    echo "preci.sh --sanitizer-only: VERDE"
}

run_clang_only() {
    timed_stage "3b: build com Clang (segundo compilador do CI, -Werror, -k 0, os dois modos)" stage_clang_build
    timed_stage "11: ctest sob Clang (os dois modos, como o job clang do CI)" stage_clang_ctest
    report_stage_times
    echo "preci.sh --clang-only: VERDE"
}

run_debug_only() {
    timed_stage "8: debug (NDEBUG indefinido, assert() de produto ligado)" stage_debug
    report_stage_times
    echo "preci.sh --debug-only: VERDE"
}

# GATE-PS-SYNTAX-SERVER-GAP (TODO.md INBOX, achado do inventario de
# exercicio da W2, 19/09/2026): stage_ps_syntax so' era alcancado por
# run_full_pipeline, que so' e' despachado nos modos vazio e --fast - e
# o CI nunca chama nenhum dos dois (chama --selftest/--lint-only/
# --sanitizer-only/--debug-only), entao o portao nunca mordia no
# servidor, so' se um humano rodasse o script inteiro a mao. Modo novo,
# minimo, que isola so' este estagio - nao dobrado dentro de
# run_lint_only (que roda no job `lint`, container `fedora:latest`: o
# job usa `container:` no nivel do job, e nada garante `docker` de
# verdade dentro dele sem docker-in-docker; stage_ps_syntax PRECISA de
# `docker run` real, ver seu proprio comentario) - o modo novo e' o job
# de CI proprio que roda direto no runner (sem `container:`), onde o
# Docker do host ja esta disponivel sem nenhuma camada extra (mesmo
# padrao do job `wayland-container`).
# A5 etapa 3 (decisao do CTO, 29/09/2026): --blob. O preci local roda sobre a WORKING
# TREE (onde existem arquivos ignorados pelo .gitignore, nao adicionados ou gerados) e o
# CI roda sobre o BLOB commitado - foi assim que as fixtures do P1 (build-shared/,
# engolido por `build-*/`) passaram no preci e reprovariam toda perna do CI. Este estagio
# extrai o INDICE (git checkout-index, nao HEAD: o preci roda antes do commit) para um
# diretorio temporario e roda ali os `--selftest` Python registrados com LABELS selftest
# em tests/CMakeLists.txt (universo lido pelo proprio helper, nunca de lista a mao; fora
# so' o que traz `# glintfx-blob: fora - <motivo>`), CRUZADO com `ctest -L '^selftest$'
# --show-only=json-v1` (o ctest real, depois do configure: diferenca em qualquer sentido
# reprova nomeando o teste). Imprime "N registrados, R rodados, F fora, falharam K" e o tempo. Um arquivo novo precisa de `git add` para o blob enxerga-lo -
# exatamente o que o commit faria.
preci_blob_saida_dir() {
    # Saida INTEIRA de cada selftest do --blob que falha: <raiz principal>/.trabalho/blob-saida/<data>-<pid>.
    # Mesmo criterio de preci_tempos_default; so' o python grava, e so' em falha (sucesso nao escreve nada).
    _pbs_common="$(git -C "$ROOT_DIR" rev-parse --path-format=absolute --git-common-dir)" \
        || fail "nao foi possivel localizar a raiz principal do repositorio (saida do blob)"
    echo "$(dirname "$_pbs_common")/.trabalho/blob-saida/$(date '+%Y%m%d-%H%M%S')-$$"
}

stage_blob() {
    # R-2 (D-A27): o json do ctest vem do configure da WORKING TREE e o parse le o INDICE;
    # qualquer CMakeLists.txt (o configure le todos) fora do indice faria os dois divergirem por esquecimento de git add.
    git -C "$ROOT_DIR" diff --quiet -- '*CMakeLists.txt' \
        || fail "estagio --blob recusado: algum CMakeLists.txt tem mudanca fora do indice - rode git add antes do preci"
    blob_dir="$(mktemp -d "${TMPDIR:-/tmp}/glintfx-blob-XXXXXX")" \
        || fail "mktemp -d falhou preparando o estagio --blob"
    git -C "$ROOT_DIR" checkout-index -a -f --prefix="$blob_dir/" \
        || { rm -rf "$blob_dir"; fail "estagio --blob recusado (git checkout-index falhou)"; }
    # A-1: fonte INDEPENDENTE do universo - o ctest real (depois do configure), nunca o parse.
    blob_json="$blob_dir.selftest-show.json"
    if ! ctest --test-dir "$BUILD_DIR" -L '^selftest$' --show-only=json-v1 > "$blob_json"; then
        rm -rf "$blob_dir" "$blob_json"
        fail "estagio --blob recusado (ctest -L selftest --show-only=json-v1 falhou; o configure rodou antes?)"
    fi
    blob_inicio=$SECONDS
    blob_saida="$(preci_blob_saida_dir)" \
        || { rm -rf "$blob_dir" "$blob_json"; fail "estagio --blob recusado (pasta de saida nao resolvida)"; }
    if ! python3 "$ROOT_DIR/tests/tools/blob_selftests.py" --root "$blob_dir" --ctest-json "$blob_json" --saida-dir "$blob_saida"; then
        rm -rf "$blob_dir" "$blob_json"
        fail "estagio --blob recusado (selftest reprovou sobre o INDICE; ver acima)"
    fi
    echo "preci.sh: estagio --blob levou $((SECONDS - blob_inicio)) s"
    rm -rf "$blob_dir" "$blob_json"
}

run_blob_only() {
    timed_stage "blob-1: configure (o ctest real e' a fonte independente do universo)" stage_configure
    timed_stage "blob-2: --selftest Python sobre o INDICE" stage_blob
    report_stage_times
    echo "preci.sh --blob-only: VERDE"
}

run_ps_syntax_only() {
    timed_stage "1b: sintaxe PowerShell (GATE-PS-SYNTAX)" stage_ps_syntax
    report_stage_times
    echo "preci.sh --ps-syntax-only: VERDE"
}

run_win32_link_only() {
    strict_flag="${1:-}"
    timed_stage "win32-link (alvos win32_* ligados contra o cl.exe/link.exe real, GATE-WIN32-LINK)" stage_win32_link diagnostic "$strict_flag"
    report_stage_times
    echo "preci.sh --win32-link-only: VERDE"
}

run_container_link_only() {
    timed_stage "container-link (check_container_fixture_link.py --exec real, GATE-CONT-LINK)" stage_container_link
    report_stage_times
    echo "preci.sh --container-link-only: VERDE"
}

# Per-stage timing (infra trail C3, 30/09/2026). Every stage of the full
# pipeline runs through timed_stage: it prints "estagio <nome> levou <N>
# s" ALWAYS, and rewrites a JSON for the run after EACH stage (so a run
# that dies in stage k still leaves the k-1 measured stages on disk).
# report_stage_times closes the run with the count of timed stages and
# re-counts them from the JSON file itself: the printed number is only
# believed when the file agrees (GODS_LAWS.md GL-40).
STAGE_TIMES_NAMES=()
STAGE_TIMES_SECS=()
STAGE_TIMES_EXPECTED=0
STAGE_TIMES_FILE=""

stage_times_init() {
    _ts_modo="$1"
    _ts_dir="${GLINTFX_PRECI_TEMPOS_DIR:-$(preci_tempos_default)}"
    mkdir -p "$_ts_dir" || fail "nao foi possivel criar $_ts_dir (tempos por estagio)"
    STAGE_TIMES_NAMES=()
    STAGE_TIMES_SECS=()
    STAGE_TIMES_EXPECTED=0
    STAGE_TIMES_FILE="$_ts_dir/$(date +%Y-%m-%d_%H%M%S)-${_ts_modo}.json"
}

write_stage_times_json() {
    {
        printf '{"modo":"%s","estagios":[' "$1"
        _ts_i=0
        while [ "$_ts_i" -lt "${#STAGE_TIMES_NAMES[@]}" ]; do
            [ "$_ts_i" -gt 0 ] && printf ','
            printf '{"nome":"%s","segundos":%s}' "${STAGE_TIMES_NAMES[$_ts_i]}" "${STAGE_TIMES_SECS[$_ts_i]}"
            _ts_i=$((_ts_i + 1))
        done
        printf ']}\n'
    } > "$STAGE_TIMES_FILE" || fail "nao foi possivel gravar $STAGE_TIMES_FILE"
}

timed_stage() {
    _ts_nome="$1"; shift
    log "estagio $_ts_nome"
    STAGE_TIMES_EXPECTED=$((STAGE_TIMES_EXPECTED + 1))
    # EPOCHREALTIME uses the locale decimal separator (a comma in pt_BR): awk
    # would read "1759250000,123" as 1759250000 and every stage would be
    # measured in whole seconds, so the comma is turned into a point first.
    _ts_inicio="${EPOCHREALTIME/,/.}"
    "$@"
    _ts_fim="${EPOCHREALTIME/,/.}"
    _ts_duracao="$(awk -v a="$_ts_inicio" -v b="$_ts_fim" 'BEGIN { printf "%.1f", b - a }')"
    echo "estagio $_ts_nome levou $_ts_duracao s"
    STAGE_TIMES_NAMES+=("$_ts_nome")
    STAGE_TIMES_SECS+=("$_ts_duracao")
    write_stage_times_json "${STAGE_TIMES_MODO:-desconhecido}"
}

report_stage_times() {
    _ts_no_arquivo="$(grep -o '"segundos":' "$STAGE_TIMES_FILE" | wc -l || true)"
    _ts_no_arquivo="${_ts_no_arquivo//[[:space:]]/}"
    echo "tempos por estagio: ${#STAGE_TIMES_NAMES[@]} estagio(s) cronometrado(s) de $STAGE_TIMES_EXPECTED executado(s), $_ts_no_arquivo no arquivo $STAGE_TIMES_FILE"
    if [ "${#STAGE_TIMES_NAMES[@]}" -ne "$STAGE_TIMES_EXPECTED" ] || [ "$_ts_no_arquivo" -ne "$STAGE_TIMES_EXPECTED" ]; then
        fail "tempos por estagio: a contagem nao fecha (executados $STAGE_TIMES_EXPECTED, cronometrados ${#STAGE_TIMES_NAMES[@]}, no arquivo $_ts_no_arquivo)"
    fi
}

run_full_pipeline() {
    fast="$1"
    timed_stage "1: clang-format" stage_format
    timed_stage "1b: sintaxe PowerShell (GATE-PS-SYNTAX)" stage_ps_syntax
    timed_stage "2: configure (-Werror)" stage_configure
    timed_stage "2b: selftests Python sobre o INDICE (--blob), cruzados com o ctest real" stage_blob
    timed_stage "3: build" stage_build
    timed_stage "3b: build com Clang (segundo compilador do CI, -Werror, -k 0, os dois modos)" stage_clang_build
    timed_stage "4: clang-tidy" stage_tidy
    timed_stage "5: cppcheck" stage_cppcheck
    timed_stage "5b: justificativa de NOLINT" stage_nolint_justification
    timed_stage "5c: gitleaks" stage_gitleaks
    timed_stage "5d: noexcept-alloc (NOEXCEPT-ALLOC-B8)" stage_noexcept_alloc
    timed_stage "6: ctest completo" stage_ctest
    if [ "$fast" = "yes" ]; then
        echo "preci.sh --fast: estagio 7 (sanitizer) PULADO"
        echo "preci.sh --fast: estagio 8 (debug) PULADO"
        echo "preci.sh --fast: estagio 9 (win32-link) PULADO"
        echo "preci.sh --fast: estagio 10 (container-link) PULADO - custo medido ~3m30s, ver o cabecalho de stage_container_link()"
        echo "preci.sh --fast: estagio 11 (ctest sob Clang) PULADO - o build com Clang (3b) rodou; a suite sob Clang roda em --clang-only e no servidor"
    else
        timed_stage "7: sanitizer (ASan/UBSan)" stage_sanitizer
        timed_stage "8: debug (NDEBUG indefinido, assert() de produto ligado)" stage_debug
        timed_stage "9: win32-link (cl.exe/link.exe reais em container, GATE-WIN32-LINK)" stage_win32_link strict
        timed_stage "10: container-link (check_container_fixture_link.py --exec real, GATE-CONT-LINK)" stage_container_link
        timed_stage "11: ctest sob Clang (os dois modos, como o job clang do CI)" stage_clang_ctest
    fi
    report_stage_times
    record_green_baseline
    echo "preci.sh: TUDO VERDE"
}

# Argument validated FIRST, guard SECOND: an unknown flag fails on its
# own usage message, not on a guard result the caller never asked for.
# --selftest is the one mode that skips the guard entirely - it never
# touches $ROOT_DIR (see enumerate_untracked_cpp_hpp's own comment on
# why: the real tree can legitimately have another agent's WIP
# untracked *.cpp mid-onda, and --selftest has to stay usable by
# anyone, any time, regardless of who else is mid-fatia).
# ccache (infra trail, 30/09/2026): every compile the pipeline starts, the
# nested-build tests' included, goes through ccache. It is wired ONLY
# through this script's environment - nothing in CMakeLists.txt, and CI
# does not change. CMake reads the *_COMPILER_LAUNCHER variables at the
# first configure of each build tree, nested ones too. The cache lives in
# /var/tmp (off the home and off the synced folder), capped at 3 GiB
# (measured free disk at the time: 23.78 GiB). CCACHE_BASEDIR rewrites
# absolute paths under the source tree AND under TMPDIR to relative
# ones: the nested builds live in a random directory under TMPDIR and
# put it in every -I and generated include (measured 30/09/2026: with
# the source tree alone the hot hit rate was 20.3%, with TMPDIR added
# 100%). CCACHE_NOHASHDIR drops the working directory from the hash. The switch
# is GLINTFX_PRECI_CCACHE=0; the state is printed EVERY run, never silent.
#
# CMake reads the *_COMPILER_LAUNCHER environment variables only at the
# FIRST configure of a build tree, so a tree that already exists would
# keep whatever launcher it first saw (never turning on, never turning
# off). The product configures therefore also pass the launcher as an
# explicit -D, through CCACHE_CMAKE_ARGS: the state of every tree follows
# the switch, with the value (ccache, or empty) stated every time.
CCACHE_CMAKE_ARGS=(-DCMAKE_C_COMPILER_LAUNCHER= -DCMAKE_CXX_COMPILER_LAUNCHER=)

CCACHE_STATE="desligado"

setup_ccache() {
    _cc_root="$1"
    CCACHE_CMAKE_ARGS=(-DCMAKE_C_COMPILER_LAUNCHER= -DCMAKE_CXX_COMPILER_LAUNCHER=)
    CCACHE_STATE="desligado"
    # Hosts that mask the compiler (Fedora: /usr/lib64/ccache on PATH via
    # /etc/profile.d) would make c++/cc BE ccache, so the switch could not
    # turn it off. Stage 3b runs clang++, so a mask dir holding only clang++/
    # clang counts too (PRECI-CLANG-BUILD).
    # Drop every PATH component whose c++/cc/g++/gcc/clang++/clang resolves to
    # the ccache binary; ccache then enters only through the explicit launcher.
    _cc_masks=0
    _cc_bin="$(command -v ccache 2> /dev/null)" || _cc_bin=""
    if [ -n "$_cc_bin" ]; then
        _cc_bin="$(readlink -f "$_cc_bin")"
        _cc_newpath=""
        _cc_oldifs="$IFS"
        IFS=:
        for _cc_dir in $PATH; do
            _cc_is_mask=0
            for _cc_name in c++ cc g++ gcc clang++ clang; do
                if [ -n "$_cc_dir" ] && [ -e "$_cc_dir/$_cc_name" ] \
                    && [ "$(readlink -f "$_cc_dir/$_cc_name")" = "$_cc_bin" ]; then
                    _cc_is_mask=1
                    break
                fi
            done
            if [ "$_cc_is_mask" = 1 ]; then
                _cc_masks=$((_cc_masks + 1))
            else
                _cc_newpath="${_cc_newpath:+$_cc_newpath:}$_cc_dir"
            fi
        done
        IFS="$_cc_oldifs"
        PATH="$_cc_newpath"
        export PATH
    fi
    echo "ccache: mascaras retiradas do PATH: $_cc_masks"
    if [ "${GLINTFX_PRECI_CCACHE:-1}" = "0" ]; then
        unset CMAKE_C_COMPILER_LAUNCHER CMAKE_CXX_COMPILER_LAUNCHER
        export CCACHE_DISABLE=1
        echo "ccache: desligado (GLINTFX_PRECI_CCACHE=0)"
        return 0
    fi
    if ! command -v ccache > /dev/null 2>&1; then
        unset CMAKE_C_COMPILER_LAUNCHER CMAKE_CXX_COMPILER_LAUNCHER
        echo "ccache: desligado (ccache nao encontrado no PATH)"
        return 0
    fi
    export CMAKE_C_COMPILER_LAUNCHER=ccache
    export CMAKE_CXX_COMPILER_LAUNCHER=ccache
    CCACHE_CMAKE_ARGS=(-DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache)
    export CCACHE_DIR="${CCACHE_DIR:-/var/tmp/ccache-glintfx}"
    export CCACHE_MAXSIZE="${CCACHE_MAXSIZE:-3G}"
    export CCACHE_BASEDIR="${_cc_root}:${TMPDIR:-/var/tmp}"
    export CCACHE_NOHASHDIR=true
    CCACHE_STATE="ligado"
    echo "ccache: ligado (dir=$CCACHE_DIR, limite=$CCACHE_MAXSIZE, basedir=$CCACHE_BASEDIR)"
}

# --- EFIC-PRECI (E2, D-W8-1231): isolamento, teto e o modo --changed ---
#
# B1, isolamento da sessao: fora do GitHub Actions, todo ctest que EXECUTA
# teste roda sem WAYLAND_DISPLAY, WAYLAND_SOCKET e DISPLAY, com
# XDG_RUNTIME_DIR apontando para um diretorio proprio (mktemp -d sob TMPDIR,
# 700, vazio). Um teste sem janela nao acha o compositor da sessao viva do
# lider. -N e --show-only nao executam teste e ficam fora deste caminho.
ISO_XDG_DIR=""
PRECI_OWNER=""
CHG_DIR=""
CHG_JSON=""
CHG_LINT="nao"
CHG_MODO=""
CHG_ZERO="0"
CHG_MOTIVO=""
CHG_N="0"
CHG_RESUMO=""
CHG_PRECISA_BUILD="nao"
CHG_TESTES_N="0"

isolamento_criar() {
    ISO_XDG_DIR="$(mktemp -d "${TMPDIR}/preci-xdg.XXXXXX")" || fail "isolamento: mktemp -d falhou sob TMPDIR"
    chmod 700 "$ISO_XDG_DIR" || fail "isolamento: chmod 700 falhou em $ISO_XDG_DIR"
    echo "isolamento: WAYLAND_DISPLAY, WAYLAND_SOCKET, DISPLAY e DBUS_SESSION_BUS_ADDRESS retirados; XDG_RUNTIME_DIR=$ISO_XDG_DIR (700, vazio)"
}

# Limpeza so' pelo caminho que este script criou: so' o processo dono apaga.
preci_limpa() {
    if [ "${PRECI_OWNER:-}" = "$BASHPID" ]; then
        if [ -n "$ISO_XDG_DIR" ]; then rm -rf "$ISO_XDG_DIR"; fi
        if [ -n "$CHG_DIR" ]; then rm -rf "$CHG_DIR"; fi
    fi
    return 0
}

executa_isolado() {
    if [ -n "${GITHUB_ACTIONS:-}" ]; then
        "$@"
        return
    fi
    [ -n "$ISO_XDG_DIR" ] || fail "isolamento: diretorio XDG nao preparado (isolamento_criar nao rodou)"
    env -u WAYLAND_DISPLAY -u WAYLAND_SOCKET -u DISPLAY -u DBUS_SESSION_BUS_ADDRESS XDG_RUNTIME_DIR="$ISO_XDG_DIR" "$@"
}

# Mede os fatos, imprime o grau do ctest e o deixa em CTEST_JOBS.
ctest_jobs_medir() {
    requested="${GLINTFX_CTEST_JOBS:-1}"; _cj_onde="${GITHUB_ACTIONS:+runner}"
    docker_state="nao-medido"; mem_avail_kb="nao-medido"; other_builds="nao-medido"
    if [ "$requested" != "1" ] && [ -z "$_cj_onde" ]; then
        docker_state="$(docker_state_now)"
        mem_avail_kb="$(awk '/^MemAvailable:/ {print $2}' /proc/meminfo 2>/dev/null || true)"
        if listing="$(ps -eo pid=,ppid=,args= 2>/dev/null)"; then
            other_builds="$(count_project_builds "$listing" "$$")"
        else
            other_builds="erro"
        fi
    fi
    CTEST_JOBS="$(pick_ctest_jobs "$requested" "$(nproc)" "$docker_state" "$mem_avail_kb" "$other_builds" "$_cj_onde")" \
        || fail "estagio ctest recusado: $CTEST_JOBS"
    echo "paralelismo: $CTEST_JOBS (GLINTFX_CTEST_JOBS=${GLINTFX_CTEST_JOBS:-<vazio, serial>}, nproc=$(nproc), docker=$docker_state, MemAvailable_kB=$mem_avail_kb, outros cmake/ctest/ninja da maquina no ar=$other_builds)"
}

# Todo ctest que executa teste passa por aqui (stage_ctest, clang, sanitizer, debug e --changed).
ctest_executa() {
    ctest_jobs_medir
    executa_isolado ctest --parallel "$CTEST_JOBS" "$@"
}

executa_ctest_lista() {
    ctest_executa --test-dir "$1" --output-on-failure --tests-from-file "$2"
}

# B1, guarda de teto: fora do GitHub Actions, o espelho so' roda com teto de
# memoria no cgroup. Sem teto (memory.max = max) ou sem leitura, recusa.
teto_checar() {
    _tc_dir="$1"
    _tc_mem="$(cat "$_tc_dir/memory.max" 2> /dev/null)" || _tc_mem="ilegivel"
    _tc_pids="$(cat "$_tc_dir/pids.max" 2> /dev/null)" || _tc_pids="ilegivel"
    echo "teto: cgroup=$_tc_dir memory.max=$_tc_mem pids.max=$_tc_pids"
    case "$_tc_mem" in
        ""|*[!0-9]*) return 2 ;;
    esac
    return 0
}

# HERDA (D-A, decisao do CTO de 26/11/2026): o cgroup aceito vai ao portao de alertas por
# GLINTFX_CGROUP_EXCLUSIVO, que o portao confere em /proc/self/cgroup antes de herdar o escopo.
# Nunca exportado no GitHub Actions nem no --selftest (quem chama aqui e o espelho local).
guarda_teto() {
    if [ -n "${GITHUB_ACTIONS:-}" ]; then
        return 0
    fi
    _gt_rel="$(awk -F: '$1 == "0" { print $3; exit }' /proc/self/cgroup 2> /dev/null)" || _gt_rel=""
    guarda_teto_de "$_gt_rel" "/sys/fs/cgroup"
}

# $1: caminho do cgroup como em /proc/self/cgroup (0::<caminho>); $2: raiz do sysfs de cgroup.
guarda_teto_de() {
    if ! teto_checar "$2$1"; then
        echo "sem teto: rode por ~/.claude/bin/pesado -- tools/preci.sh ..." >&2
        exit 2
    fi
    GLINTFX_CGROUP_EXCLUSIVO="$1"
    export GLINTFX_CGROUP_EXCLUSIVO
    echo "teto: GLINTFX_CGROUP_EXCLUSIVO=$1 (declarado pelo espelho; o portao de alertas confere em /proc/self/cgroup)"
}

# Une as classificacoes (base --since e arvore) com o proprio seletor: cada
# caminho entra uma vez, e o modo sai da mesma regra do classificar. Uma base
# ausente ou nao ancestral continua completo (desconhecido roda tudo); dois lados
# vazios dao zero. Imprime "modo=... zero=0|1 caminhos=N".
mesclar_classificacoes() {
    _mc_out="$1"; shift
    python3 - "$ROOT_DIR" "$_mc_out" "$@" <<'PY_MESCLA'
import json
import sys

raiz, saida, arquivos = sys.argv[1], sys.argv[2], sys.argv[3:]
sys.path.insert(0, raiz + "/tools/ci")
import seletor  # noqa: E402  (a regra de classe e' a do seletor, nunca copiada)

lados = []
for arquivo in arquivos:
    with open(arquivo, encoding="utf-8") as handle:
        lados.append(json.load(handle))
bases_ruins = []
por_caminho = {}
for lado in lados:
    if lado["modo"] == "completo" and not lado["caminhos"] and not lado["motivo"].startswith("zero caminhos"):
        bases_ruins.append(lado["motivo"])
    for entrada in lado["por_caminho"]:
        por_caminho.setdefault(entrada["caminho"], entrada)
entradas = [por_caminho[c] for c in sorted(por_caminho)]
contagem = {classe: 0 for classe, _n, _c in seletor.CLASSES}
for entrada in entradas:
    contagem[entrada["classe"]] += 1
contagem["total"] = len(entradas)
zero = 0
if bases_ruins:
    modo, motivo = "completo", "; ".join(bases_ruins)
elif not entradas:
    modo, motivo, zero = "completo", "zero caminhos tocados", 1
else:
    completos = [e for e in entradas if e["classe"] in seletor.COMPLETA or e["completo"]]
    if completos:
        modo = "completo"
        partes = []
        for e in completos:
            if e["classe"] in seletor.COMPLETA:
                partes.append(f"{e['caminho']} ({e['classe']})")
            else:
                partes.append(f"{e['caminho']} (C5): " + " | ".join(e["motivos"]))
        motivo = "caminho completo: " + "; ".join(partes)
    elif all(e["classe"] == "C5" and not e["leitores"] for e in entradas):
        modo = "texto-sem-leitor"
        motivo = f"todo caminho e texto sem leitor ({len(entradas)} caminhos)"
    else:
        modo = "subconjunto"
        sem_leitor = sum(1 for e in entradas if e["classe"] == "C5" and not e["leitores"])
        motivo = f"{len(entradas)} caminhos; {sem_leitor} de texto sem leitor (nao selecionam teste)"
uniao = {
    "modo": modo,
    "motivo": motivo,
    "base": "arvore" if len(lados) == 1 else "base+arvore",
    "raiz": raiz,
    "caminhos": [e["caminho"] for e in entradas],
    "por_caminho": entradas,
    "contagem": contagem,
    "zero": zero,
}
with open(saida, "w", encoding="utf-8") as handle:
    json.dump(uniao, handle, ensure_ascii=False, indent=2)
    handle.write("\n")
print(f"modo={modo} zero={zero} caminhos={len(entradas)}")
PY_MESCLA
}

# Classifica o que mudou: com --since, a base (rev..HEAD) somada a arvore; sem, so' a arvore.
classificar_mudancas() {
    _cm_since="$1"
    CHG_DIR="$(mktemp -d "${TMPDIR}/preci-changed.XXXXXX")" || fail "mudancas: mktemp -d falhou sob TMPDIR"
    CHG_JSON="$CHG_DIR/mudancas.json"
    _cm_lados=()
    if [ -n "$_cm_since" ]; then
        python3 "$ROOT_DIR/tools/ci/seletor.py" classificar --raiz "$ROOT_DIR" --base "$_cm_since" --head HEAD \
            --saida "$CHG_DIR/base.json" > /dev/null \
            || fail "classificacao da base $_cm_since recusada (ver a mensagem do seletor acima)"
        _cm_lados+=("$CHG_DIR/base.json")
    fi
    python3 "$ROOT_DIR/tools/ci/seletor.py" classificar --raiz "$ROOT_DIR" --arvore \
        --saida "$CHG_DIR/arvore.json" > /dev/null \
        || fail "classificacao da arvore recusada (ver a mensagem do seletor acima)"
    _cm_lados+=("$CHG_DIR/arvore.json")
    CHG_RESUMO="$(mesclar_classificacoes "$CHG_JSON" "${_cm_lados[@]}")" \
        || fail "uniao das classificacoes recusada"
    echo "seletor (uniao): $CHG_RESUMO"
    CHG_MODO="$(printf '%s\n' "$CHG_RESUMO" | sed -n 's/^modo=\([^ ]*\).*/\1/p')"
    CHG_ZERO="$(printf '%s\n' "$CHG_RESUMO" | sed -n 's/.* zero=\([01]\).*/\1/p')"
    CHG_N="$(printf '%s\n' "$CHG_RESUMO" | sed -n 's/.*caminhos=\([0-9]*\).*/\1/p')"
    CHG_MOTIVO="$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1], encoding="utf-8"))["motivo"])' "$CHG_JSON")" \
        || fail "leitura do motivo da uniao recusada"
}

# Lista de arquivos por filtro (cpp, ps1, cpp_mudou, c2), sempre do JSON da uniao; newline no nome recusa.
lista_mudancas() {
    _lm_filtro="$1"
    python3 - "$CHG_JSON" "$_lm_filtro" "$ROOT_DIR" > "$CHG_DIR/lista-$_lm_filtro.txt" <<'PY_FILTRO' \
        || fail "filtro de mudancas recusado ($_lm_filtro; caminho com quebra de linha ou JSON ilegivel)"
import json
import os
import sys

dados = json.load(open(sys.argv[1], encoding="utf-8"))
filtro, raiz = sys.argv[2], sys.argv[3]
for entrada in dados["por_caminho"]:
    caminho, classe = entrada["caminho"], entrada["classe"]
    if "\n" in caminho:
        sys.exit("caminho com quebra de linha recusado: " + repr(caminho))
    sufixo = os.path.splitext(caminho)[1]
    existe = os.path.isfile(os.path.join(raiz, caminho))
    if filtro == "cpp" and sufixo in (".cpp", ".hpp") and existe:
        print(caminho)
    elif filtro == "ps1" and sufixo == ".ps1" and existe:
        print(caminho)
    elif filtro == "cpp_mudou" and classe in ("C2", "C3") and sufixo in (".cpp", ".hpp", ".h"):
        print(caminho)
    elif filtro == "c2" and classe == "C2":
        print(caminho)
PY_FILTRO
    mapfile -t FILES < "$CHG_DIR/lista-$_lm_filtro.txt"
}

# Estagios do --changed no modo subconjunto. Cada um imprime o que roda e, se pula, PULADO com o motivo.
changed_format() {
    lista_mudancas cpp
    if [ "${#FILES[@]}" -eq 0 ]; then
        echo "1: clang-format PULADO (seletor: nenhum .cpp/.hpp tocado)"
        return 0
    fi
    echo "clang-format: ${#FILES[@]} arquivo(s) tocado(s) varrido(s)"
    clang-format --dry-run -Werror "${FILES[@]}"
}

changed_ps() {
    if [ "$CHG_LINT" = "sim" ]; then
        echo "1b: sintaxe PowerShell PULADO (seletor: modo lint, --lint-only --since)"
        return 0
    fi
    lista_mudancas ps1
    if [ "${#FILES[@]}" -eq 0 ]; then
        echo "1b: sintaxe PowerShell PULADO (seletor: nenhum .ps1 tocado)"
        return 0
    fi
    ps_syntax_sobre_files
}

changed_configure() {
    # A consulta da File API e' criada ANTES do configure: sem ela o resolver nao sabe os alvos.
    mkdir -p "$BUILD_DIR/.cmake/api/v1/query" || fail "configure: nao foi possivel criar a consulta da File API"
    : > "$BUILD_DIR/.cmake/api/v1/query/codemodel-v2" || fail "configure: nao foi possivel gravar a consulta codemodel-v2"
    stage_configure
    python3 "$ROOT_DIR/tools/ci/seletor.py" resolver --mudancas "$CHG_JSON" --build "$BUILD_DIR" \
        --saida-testes "$CHG_DIR/testes.txt" --saida-lint "$CHG_DIR/lint.txt" > "$CHG_DIR/resolver.txt" 2>&1 \
        || { cat "$CHG_DIR/resolver.txt" >&2; fail "seletor (resolver) recusou a selecao (ver a mensagem acima)"; }
    cat "$CHG_DIR/resolver.txt"
    if grep -q 'precisa de build: sim' "$CHG_DIR/resolver.txt"; then
        CHG_PRECISA_BUILD="sim"
    else
        CHG_PRECISA_BUILD="nao"
    fi
    CHG_TESTES_N="$(wc -l < "$CHG_DIR/testes.txt")"
    CHG_TESTES_N="${CHG_TESTES_N//[[:space:]]/}"
}

changed_pula_texto() {
    echo "seletor: texto sem leitor, testes pulados ($1 caminhos)"
    for _cp_nome in "1: clang-format" "1b: PowerShell" "2: configure" "2b: autotestes Python" \
        "3: build" "3b: build com Clang" "4: clang-tidy" "5: cppcheck" "5b: NOLINT" "5d: noexcept-alloc" "6: ctest"; do
        echo "$_cp_nome PULADO (seletor: texto sem leitor)"
    done
}

changed_blob() {
    if [ "$CHG_LINT" = "sim" ]; then
        echo "2b: autotestes Python PULADO (seletor: modo lint, --lint-only --since)"
        return 0
    fi
    ctest --test-dir "$BUILD_DIR" -L '^selftest$' --show-only=json-v1 > "$CHG_DIR/selftest.json" \
        || fail "2b: ctest --show-only (autotestes) falhou"
    python3 - "$CHG_DIR/selftest.json" "$CHG_DIR/testes.txt" > "$CHG_DIR/n-blob.txt" <<'PY_BLOB' \
        || fail "2b: leitura da selecao de autotestes recusada"
import json
import sys

with open(sys.argv[1], encoding="utf-8") as handle:
    dados = json.load(handle)
with open(sys.argv[2], encoding="utf-8") as handle:
    escolhidos = {linha.strip() for linha in handle if linha.strip()}
print(sum(1 for teste in dados.get("tests", []) if teste["name"] in escolhidos))
PY_BLOB
    _cb_n="$(cat "$CHG_DIR/n-blob.txt")"
    if [ "$_cb_n" = "0" ]; then
        echo "2b: autotestes Python PULADO (seletor: nenhum autoteste entre os $CHG_TESTES_N testes selecionados)"
        return 0
    fi
    echo "2b: $_cb_n autoteste(s) Python selecionado(s); o --blob cruza o universo inteiro do indice (desvio declarado)"
    stage_blob
}

changed_build() {
    if [ -n "$LINT_PARTE" ]; then
        stage_build_lint
        return
    fi
    if [ "$CHG_PRECISA_BUILD" != "sim" ]; then
        echo "3: build PULADO (seletor: nenhum alvo compilado selecionado)"
        return 0
    fi
    stage_build
}

changed_clang() {
    if [ "$CHG_LINT" = "sim" ]; then
        echo "3b: build com Clang PULADO (seletor: modo lint, --lint-only --since)"
        return 0
    fi
    lista_mudancas cpp_mudou
    if [ "${#FILES[@]}" -eq 0 ]; then
        echo "3b: build com Clang PULADO (seletor: nenhum C++ tocado)"
        return 0
    fi
    stage_clang_build
}

changed_tidy() {
    mapfile -t FILES < "$CHG_DIR/lint.txt"
    if [ "${#FILES[@]}" -eq 0 ]; then
        echo "4: clang-tidy PULADO (seletor: nenhuma unidade de biblioteca tocada para lint)"
        return 0
    fi
    echo "clang-tidy: lista do seletor, ${#FILES[@]} unidade(s):"
    printf '  unidade: %s\n' "${FILES[@]}"
    TIDY_DA_FATIA=1 tidy_sobre_files
}

changed_cppcheck() {
    mapfile -t FILES < "$CHG_DIR/lint.txt"
    if [ "${#FILES[@]}" -eq 0 ]; then
        echo "5: cppcheck PULADO (seletor: nenhuma unidade de biblioteca tocada para lint)"
        return 0
    fi
    echo "cppcheck: ${#FILES[@]} unidade(s) do seletor:"
    printf '  unidade: %s\n' "${FILES[@]}"
    run_cppcheck_batch "$BUILD_DIR" "$PRECI_JOBS" "${FILES[@]}"
}

changed_nolint() {
    mapfile -t FILES < "$CHG_DIR/lint.txt"
    if [ "${#FILES[@]}" -eq 0 ]; then
        echo "5b: NOLINT PULADO (seletor: nenhuma unidade de biblioteca tocada para lint)"
        return 0
    fi
    nolint_sobre_files
}

changed_noexcept() {
    lista_mudancas c2
    if [ "${#FILES[@]}" -eq 0 ]; then
        echo "5d: noexcept-alloc PULADO (seletor: nenhuma unidade de biblioteca tocada)"
        return 0
    fi
    stage_noexcept_alloc
}

# EFIC-PRECI (sonda S1 da E5, rodada 45982523713): o 5c nao roda no --lint-only. A imagem do
# job lint nao tem o binario gitleaks (sai 127); o gitleaks tem o job proprio `gitleaks` do CI,
# que roda sempre. No --changed local (CHG_LINT=nao) o 5c continua rodando.
changed_gitleaks() {
    if [ "$CHG_LINT" = "sim" ]; then
        echo "5c: gitleaks PULADO (seletor: gitleaks tem trabalho proprio no CI)"
        return 0
    fi
    stage_gitleaks
}

changed_ctest() {
    if [ "$CHG_LINT" = "sim" ]; then
        echo "6: ctest PULADO (seletor: modo lint, --lint-only --since)"
        return 0
    fi
    if [ "$CHG_TESTES_N" = "0" ]; then
        echo "6: ctest PULADO (seletor: nenhum teste selecionado)"
        return 0
    fi
    echo "ctest: $CHG_TESTES_N teste(s) da lista do seletor, com isolamento:"
    sed 's/^/  teste: /' "$CHG_DIR/testes.txt"
    executa_ctest_lista "$BUILD_DIR" "$CHG_DIR/testes.txt"
    echo "base de tempos: NAO gravada (rodada parcial de $CHG_TESTES_N testes)"
}

run_lint_completo() {
    timed_stage "1: clang-format" na_parte_1 stage_format
    timed_stage "2: configure (-Werror)" stage_configure
    timed_stage "3: build" stage_build_lint
    timed_stage "4: clang-tidy" stage_tidy
    timed_stage "5: cppcheck" na_parte_1 stage_cppcheck
    timed_stage "5b: justificativa de NOLINT" na_parte_1 stage_nolint_justification
    timed_stage "5c: gitleaks (sempre)" changed_gitleaks
    timed_stage "5d: noexcept-alloc (NOEXCEPT-ALLOC-B8)" na_parte_1 stage_noexcept_alloc
    report_stage_times
    echo "preci.sh --lint-only --since: VERDE (modo completo)"
}

run_mudancas_subconjunto() {
    timed_stage "1: clang-format (so os .cpp/.hpp tocados)" na_parte_1 changed_format
    timed_stage "1b: sintaxe PowerShell (so os .ps1 tocados)" changed_ps
    timed_stage "2: configure (-Werror) com a File API, e seletor (resolver)" changed_configure
    timed_stage "2b: autotestes Python do indice (so' se algum selecionado)" changed_blob
    timed_stage "3: build (so' se o seletor disser que precisa)" changed_build
    timed_stage "3b: build com Clang (so' se mudou C++)" changed_clang
    timed_stage "4: clang-tidy (lista do seletor)" changed_tidy
    timed_stage "5: cppcheck (lista do seletor)" na_parte_1 changed_cppcheck
    timed_stage "5b: justificativa de NOLINT (lista do seletor)" na_parte_1 changed_nolint
    timed_stage "5c: gitleaks (sempre)" changed_gitleaks
    timed_stage "5d: noexcept-alloc (so' se mudou a biblioteca)" na_parte_1 changed_noexcept
    timed_stage "6: ctest (so' os testes selecionados, --tests-from-file)" changed_ctest
    report_stage_times
    echo "preci.sh --changed: VERDE (modo subconjunto, $CHG_TESTES_N teste(s))"
}

# Ponto de entrada do --changed e do --lint-only --since. Zero caminhos reprova; completo roda o --fast inteiro (ou o lint completo).
run_mudancas() {
    _rm_since="$1"
    CHG_LINT="$2"
    classificar_mudancas "$_rm_since"
    if [ "$CHG_ZERO" = "1" ]; then
        fail "nada tocado contra ${_rm_since:-a arvore}; use --since <rev>"
    fi
    case "$CHG_MODO" in
        completo)
            echo "seletor: completo: $CHG_MOTIVO"
            if [ "$CHG_LINT" = "sim" ]; then
                run_lint_completo
            else
                run_full_pipeline "yes"
            fi
            ;;
        texto-sem-leitor)
            changed_pula_texto "$CHG_N"
            timed_stage "5c: gitleaks (sempre)" changed_gitleaks
            report_stage_times
            echo "preci.sh --changed: VERDE (texto sem leitor, $CHG_N caminhos)"
            ;;
        subconjunto)
            echo "seletor: subconjunto: $CHG_MOTIVO"
            run_mudancas_subconjunto
            ;;
        *)
            fail "seletor: modo desconhecido '$CHG_MODO'"
            ;;
    esac
}

_USAGE="uso: preci.sh [--fast|--lint-only [--since <rev>]|--changed [--since <rev>]|--lista-lint-windows|--sanitizer-only|--clang-only|--debug-only|--ps-syntax-only|--blob-only|--win32-link-only [--strict]|--container-link-only|--selftest]"

main() {
    mode="${1:-}"
    extra="${2:-}"
    since=""
    case "$mode" in
        ""|--fast|--lint-only|--lista-lint-windows|--sanitizer-only|--clang-only|--debug-only|--ps-syntax-only|--blob-only|--win32-link-only|--container-link-only|--changed|--selftest) ;;
        *) fail "$_USAGE" ;;
    esac
    # EFIC-PRECI: --since <rev> so' vale em --changed e em --lint-only, e so' como
    # segundo e terceiro argumentos. Outra combinacao com argumento extra e' uso invalido.
    if [ "$extra" = "--since" ]; then
        case "$mode" in
            --changed|--lint-only) ;;
            *) fail "$_USAGE" ;;
        esac
        [ "$#" -eq 3 ] || fail "$_USAGE"
        since="${3:-}"
        case "$since" in
            ""|-*) fail "$_USAGE" ;;
        esac
    elif [ -n "$extra" ] && { [ "$mode" != "--win32-link-only" ] || [ "$extra" != "--strict" ]; }; then
        fail "$_USAGE"
    fi
    # --strict (WIN-CROSS-STAGE S4) so' e' valido como SEGUNDO argumento
    # de --win32-link-only - qualquer outra combinacao com um segundo
    # argumento e uso invalido, nunca ignorada em silencio.

    # Os caminhos do git (ls-files e a lista do seletor) sao relativos a raiz.
    cd "$ROOT_DIR"
    PRECI_OWNER="$BASHPID"
    if [ "$mode" != "--selftest" ]; then
        # B1: fora do GitHub Actions, teto de memoria no cgroup e ctest isolado.
        guarda_teto
        isolamento_criar
        trap preci_limpa EXIT
    fi

    setup_ccache "$ROOT_DIR"
    apply_preci_jobs

    if [ "$mode" != "--selftest" ]; then
        case "$mode" in
            "") STAGE_TIMES_MODO="completo" ;;
            --lint-only)
                lint_parte_ler
                if [ -n "$since" ]; then STAGE_TIMES_MODO="lint-changed"; else STAGE_TIMES_MODO="lint-only"; fi
                ;;
            *) STAGE_TIMES_MODO="${mode#--}" ;;
        esac
        stage_times_init "$STAGE_TIMES_MODO"
        timed_stage "0: guarda de arquivo novo nao rastreado" stage_untracked_guard
    fi

    case "$mode" in
        "")
            run_full_pipeline "no"
            ;;
        --fast)
            run_full_pipeline "yes"
            ;;
        --changed)
            run_mudancas "$since" "nao"
            ;;
        --lint-only)
            if [ -n "$since" ]; then
                run_mudancas "$since" "sim"
            else
                run_lint_only
            fi
            ;;
        --lista-lint-windows)
            run_lista_lint_windows_only
            ;;
        --sanitizer-only)
            run_sanitizer_only
            ;;
        --clang-only)
            run_clang_only
            ;;
        --debug-only)
            run_debug_only
            ;;
        --ps-syntax-only)
            run_ps_syntax_only
            ;;
        --blob-only)
            run_blob_only
            ;;
        --win32-link-only)
            run_win32_link_only "$extra"
            ;;
        --container-link-only)
            run_container_link_only
            ;;
        --selftest)
            run_selftest
            ;;
    esac
}

main "$@"
