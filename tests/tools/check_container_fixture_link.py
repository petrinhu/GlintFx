#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# check_container_fixture_link.py - closes the blind spot the sibling
# gate (check_container_fixture_includes.py) cannot: it proves every
# #include in tests/container/Containerfile's own TUs RESOLVES to a real
# file, but never proves those TUs actually LINK. Compile-time closure
# and link-time closure are DIFFERENT graphs - display_adapter.cpp
# #includes nothing new when it starts calling a function from a sibling
# .cpp file, so the includes gate stays green while the g++ invocation
# that never lists that sibling .cpp dies at `ld` time with "undefined
# reference". That is the exact, real, measured shape of the defect
# TODO.md's INBOX names on 07/09/2026 ("Lista de fontes mantida a mao e
# a familia que mais mordeu nesta onda: TRES vezes, em tres arquivos"),
# and its FOURTH occurrence, on 08/09/2026 (server run 34192811273):
# flush_retry_policy.cpp (src/platform/wayland/) was born, display_
# adapter.cpp started calling flush_wait_lets_read_decide() from it, and
# every one of this Containerfile's own g++ invocations that already
# linked display_adapter.cpp kept its OLD file list - the includes gate
# had nothing to say about it (no header moved, nothing failed to
# resolve), and only a full `docker build`, eleven minutes in, ever
# found out.
#
# WHAT THIS SCRIPT DOES, AND WHY IT IS GROUND TRUTH, NOT A GUESS: it
# does not try to model "which symbol does file X call that file Y
# defines" - that is exactly the kind of hand-maintained inventory this
# whole family of defect is about (GODS_LAWS.md L-17: a portao that
# itself keeps a curated list just moves the disease one file over). It
# reads the SAME COPY/RUN instructions of the Containerfile's build stages that
# `docker build --target arch-ports-builder` reads (the collector and every stage it
# reaches through FROM / COPY --from, dependencies first), and actually
# RUNS them - the real g++/ld, against the real staged tree
# (tests/container/_arch_ports_src/, produced by this same script's own
# sibling, prepare_arch_ports_fixture.sh) - in a throwaway local
# directory, never inside Docker. A `RUN dnf -y install ...` line is
# recognized and SKIPPED (this project's own build/CI machines already
# carry the wayland-client/wayland-egl/egl/wayland-protocols dev
# packages a native `cmake --build` already depends on - GODS_LAWS.md
# GL-14 forbids installing packages without the leader's authorization,
# and none is needed here); every `wayland-scanner`/`g++`/`gcc` line
# runs for real, with `/build` rewritten to the throwaway directory.
# Any reason a target fails to link - a missing atom, a genuine ODR
# violation, a typo in a flag - surfaces as the REAL toolchain error,
# never a heuristic approximation of one.
#
# GODS_LAWS.md L-11 (no fork-per-item-scanned): this is NOT a sweep
# that forks a process per file varrido - it is the build itself,
# fewer than twenty subprocess calls total, the same count `docker
# build` would spend on this exact stage. GODS_LAWS.md GL-40 (piso de
# varredura nao-vazia): the g++/gcc invocation count is printed
# unconditionally, and zero reproves - a Containerfile that stops
# naming any compile step is a broken portao, not a clean one.
#
# Usage:
#   check_container_fixture_link.py --exec <Containerfile> <context-dir> <staged-dir> <repo-root>
#   check_container_fixture_link.py --selftest [<cmake-cxx-compiler> <cmake-cxx-compiler-id>]
#
# CONSERTO 08/09/2026 (server run 34215308251, GODS_LAWS.md L-17/L-36/
# L-49): --exec above still runs the real Containerfile's own LITERAL
# g++/gcc text unchanged (that is the whole point - see WHAT THIS
# SCRIPT DOES below), but --selftest's SYNTHETIC fixture used to shell
# out to a hardcoded literal "g++" too, which is a fact of the AUTHOR's
# own machine, not of every host that runs this gate: it reproved on 8
# of the matrix's 22 CI legs, for two DIFFERENT reasons measured
# straight from the failing jobs' own logs - Ubuntu installs the
# versioned "g++-14" on purpose (no bare "g++" exists there) and
# rewrite_build_prefix() below was corrupting the Windows temp path
# through sh -c's own backslash-escaping. --selftest now accepts the
# optional CMAKE_CXX_COMPILER/CMAKE_CXX_COMPILER_ID pair (see
# discover_selftest_compiler()'s own comment for the full reasoning,
# including why MSVC is rejected outright) and rewrite_build_prefix()
# normalizes the path before handing it to a shell.
#
# Wired into tests/container/prepare_arch_ports_fixture.sh's own
# main(), right after verify_fixture_includes() - same reason that
# script's own header comment already gives for running the includes
# gate there: .github/workflows/ci.yml's `wayland-container` job runs
# that script BEFORE `docker build`, so a link gap reproves before the
# far more expensive image build ever starts (GODS_LAWS.md GL-40).
#
# Each function below does one thing (GODS_LAWS.md GL-17).

import contextlib
import io
import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
import time

SCRIPT_NAME = "check_container_fixture_link.py"
STDERR_TAIL_LINES = 20

# Shared between --exec (real_main) and --selftest (selftest_main): this
# gate DECLINES to run for real when the HOST is missing something it
# needs (a GNU-compatible compiler for --selftest's own synthetic
# fixture, or the wayland dev packages --exec needs to run the real
# Containerfile's own g++/wayland-scanner outside the container) -
# CTest's own SKIP_RETURN_CODE convention renders this distinctly from
# both PASS and FAIL, and prepare_arch_ports_fixture.sh's own
# verify_fixture_link() (the shell caller of --exec) checks for this
# exact value too, so both callers agree on what "skip" means.
GATE_SKIP_RETURN_CODE = 77


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


def read_file(path):
    try:
        with open(path, "r", encoding="utf-8") as handle:
            return handle.read()
    except OSError as exc:
        fail(f"arquivo nao encontrado: {path} ({exc})")


# --- parsing every build stage the collector reaches -----------------------


# The collector: the stage tests/ci.yml's wayland-container job builds with `target:`. Only the stages this one
# reaches through its own `FROM <stage>` and `COPY --from=<stage>` are built - the same set `docker build
# --target` would build. Stages no path from it reaches are never run: if one of them holds a g++/gcc line,
# this gate reproves (a fixture nobody collects is never linked by the real build either).
TARGET_STAGE = "arch-ports-builder"
# True on Windows, where MinGW g++ writes `-o <x>` as `<x>.exe`. The selftest flips it to simulate that on Linux.
_EXE_SUFFIX_ARTIFACTS = os.name == "nt"

_FROM_RE = re.compile(r"^FROM\s+(\S+)(?:\s+AS\s+(\S+))?\s*$", re.IGNORECASE)


# Splits the Containerfile into stages, in file order: a stage starts at a `FROM` line and holds every physical line
# after it up to the next `FROM`. A `FROM` without `AS` is unnamed (the runtime stage: it only COPYs binaries in and
# is never built here). A `FROM` line this parser cannot read is a fail(), never a line silently ignored.
def parse_stages(containerfile_text):
    stages = []
    for line in containerfile_text.splitlines():
        stripped = line.strip()
        if stripped.startswith("FROM "):
            match = _FROM_RE.match(stripped)
            if match is None:
                fail(f"linha FROM que este portao nao le: {stripped}")
            stages.append({"name": match.group(2), "base": match.group(1), "lines": []})
        elif stages:
            stages[-1]["lines"].append(line)
    return stages


# COPY lines in this file are always single physical lines (never a `\` continuation) - confirmed against the real
# file before writing this function (GODS_LAWS.md L-44: measured, not assumed).
# A single-source COPY with any destination is recognised: one whose destination is outside /build is then
# REPROVED by apply_copy(), not ignored (FEDORA-LOCK, the CTO decision of 15/12/2026). Multi-source COPY
# lines (the lock's own COPY --from=lock) do not match this pattern and are not applied here.
_COPY_RE = re.compile(r"^COPY\s+(\S+)\s+(\S+)\s*$")

# `COPY --from=<stage> <src> <dst>`: one source, one destination, both under /build (checked by apply_copy_from_stage).
# Anything else starting with `COPY --from=` is kept as COPY_FROM_MULTI: a stage name there is reproved by
# plan_stage_walk(), an external name (the lock's `--from=lock`) is ignored exactly as before this walk existed.
_COPY_FROM_RE = re.compile(r"^COPY\s+--from=(\S+)\s+(\S+)\s+(\S+)\s*$")


# RUN blocks join `\`-continued physical lines into ONE logical string, same shape as
# check_container_fixture_includes.py's own extract_run_blocks() (duplicated here rather than imported: these two
# scripts are independent portoes on purpose, GODS_LAWS.md L-36 - one's own parsing bug must never silently disable
# the other).
def extract_instructions(stage_lines):
    instructions = []
    i = 0
    n = len(stage_lines)
    while i < n:
        line = stage_lines[i]
        stripped = line.strip()
        if stripped.startswith("RUN "):
            parts = []
            while True:
                current = stage_lines[i].rstrip()
                if current.endswith("\\"):
                    parts.append(current[:-1].strip())
                    i += 1
                    # Docker drops comment-only and empty lines inside a `\` continuation, so they do not end
                    # the RUN (CONTAINER-BUILD-PER-FIXTURE-LAYERS, round 2): a `&&` after them is still this RUN.
                    while i < n and (stage_lines[i].strip() == "" or stage_lines[i].strip().startswith("#")):
                        i += 1
                    if i >= n:
                        break
                else:
                    parts.append(current.strip())
                    i += 1
                    break
            joined = " ".join(parts)
            if joined.startswith("RUN "):
                joined = joined[len("RUN "):]
            instructions.append(("RUN", joined))
            continue
        match = _COPY_RE.match(stripped)
        if match:
            instructions.append(("COPY", (match.group(1), match.group(2))))
        else:
            from_match = _COPY_FROM_RE.match(stripped)
            if from_match:
                instructions.append(("COPY_FROM", from_match.groups()))
            elif stripped.startswith("COPY --from="):
                instructions.append(("COPY_FROM_MULTI", (stripped.split()[1][len("--from="):], stripped)))
        i += 1
    return instructions


# The stages a stage needs built first: its FROM base when that base is a named stage (it inherits that stage's whole
# filesystem), and every COPY --from=<named stage>. An external base (fedora:44, the lock) is no dependency.
def stage_dependencies(stage, named, errors):
    deps = []
    if stage["base"] in named and stage["base"] != stage["name"]:
        deps.append(stage["base"])
    for kind, payload in extract_instructions(stage["lines"]):
        if kind == "COPY_FROM" and payload[0] in named and payload[0] not in deps:
            deps.append(payload[0])
        elif kind == "COPY_FROM_MULTI" and payload[0] in named:
            errors.append(
                f"{payload[1]}: COPY --from de estagio com forma nao suportada (use uma origem e um destino, "
                "ambos sob /build) - GODS_LAWS.md GL-40, nao e ignorado em silencio"
            )
            if payload[0] not in deps:
                deps.append(payload[0])
    return deps


# Returns (order, out_of_target, errors): `order` is the stages the collector reaches, dependencies first (each stage
# after every stage it needs); `out_of_target` the named stages it does not reach. A cycle is an error, never a loop.
def plan_stage_walk(stages):
    named = {}
    errors = []
    for stage in stages:
        if stage["name"] is None:
            continue
        if stage["name"] in named:
            errors.append(f"estagio {stage['name']} declarado mais de uma vez no Containerfile")
        named[stage["name"]] = stage
    if not named:
        return [], [], ["nenhum estagio de build (FROM ... AS <nome>) no Containerfile - GL-40, coleta quebrada"]
    target = TARGET_STAGE if TARGET_STAGE in named else next(iter(named))
    order = []
    state = {}

    def visit(name):
        if state.get(name) == "done":
            return
        if state.get(name) == "visiting":
            errors.append(f"ciclo entre estagios de build passando por {name}")
            return
        state[name] = "visiting"
        for dep in stage_dependencies(named[name], named, errors):
            visit(dep)
        state[name] = "done"
        order.append(name)

    visit(target)
    out_of_target = [name for name in named if name not in state]
    return order, out_of_target, errors


def split_subcommands(run_block_text):
    return [chunk.strip() for chunk in re.split(r"\s&&\s", run_block_text) if chunk.strip()]


# --- materializing COPY instructions into a throwaway build dir ----------


# `COPY _arch_ports_src /build/_arch_ports_src` mirrors the WHOLE staged
# tree; every other `COPY <file> /build/<file>` mirrors ONE fixture
# source straight from the build context (tests/container/). A symlink
# is enough for the staged tree (this script never writes into it) and
# cheaper than copying a tree prepare_arch_ports_fixture.sh may have
# staged with hundreds of files.
#
# `COPY <dir>/ /build/<dir>/` (WL-ACK-SMOKE-BLUNT A3, wire_relay/ -
# GODS_LAWS.md L-17 "gemeo": a directory copy, not a hand-maintained
# per-file list that a file added under it later would silently miss,
# same reasoning prepare_arch_ports_fixture.sh's own copy_source_tree()
# already argues for) is copied for real, recursively - it is a small,
# ordinary directory straight from the build context, not the pre-
# staged _arch_ports_src tree above, so a symlink would be copying
# something this throwaway build_dir does not own. dirs_exist_ok=True:
# the os.makedirs() call above already created dst_path itself when
# dst_token ends in '/' (os.path.dirname() of a trailing-slash path
# returns the path minus the slash, not its parent) - shutil.copytree()
# would otherwise refuse a destination that already exists.
def apply_copy(src_token, dst_token, context_dir, staged_dir, build_dir):
    if not dst_token.startswith("/build/"):
        fail(f"instrucao COPY com alvo fora de /build: {dst_token}")
    rel_dst = dst_token[len("/build/"):]
    dst_path = os.path.join(build_dir, rel_dst)
    os.makedirs(os.path.dirname(dst_path) or build_dir, exist_ok=True)
    if src_token == "_arch_ports_src":
        os.symlink(staged_dir, dst_path)
        return
    if src_token == "_arch_ports_lib":
        # R2D-BATCH B5: the tree the image builds the library from (prepare_arch_ports_fixture.sh's
        # stage_lib_tree()), a sibling of the staged source tree in the build context. Never written to here.
        lib_path = os.path.join(context_dir, "_arch_ports_lib")
        if not os.path.isdir(lib_path):
            fail(f"COPY cita _arch_ports_lib, que nao existe em {context_dir} - rode prepare_arch_ports_fixture.sh antes")
        os.symlink(lib_path, dst_path)
        return
    src_path = os.path.join(context_dir, src_token)
    if os.path.isdir(src_path):
        shutil.copytree(src_path, dst_path, dirs_exist_ok=True)
        return
    if not os.path.isfile(src_path):
        fail(f"COPY cita {src_token}, que nao existe em {context_dir}")
    shutil.copyfile(src_path, dst_path)


# `COPY --from=<stage> /build/<src> /build/<dst>`: the stage-to-stage copy. Every stage has its own throwaway directory
# (Docker's own model: a stage is a filesystem), so the source is read from that stage's directory and the destination
# lands in this stage's. Returns None when copied, or the reason it could not be (the caller records it as a failure).
# Artifact rule shared by COPY --from and test -x. An artifact cited as `-o /build/x` lands as `x` on Linux, but
# MinGW g++ writes `x.exe`. With _EXE_SUFFIX_ARTIFACTS (Windows) the cited path counts when either `x` or `x.exe`
# exists; off Windows the rule is exactly os.path.exists, so Linux behaviour does not change.
def resolve_artifact(path):
    if os.path.exists(path):
        return path
    if _EXE_SUFFIX_ARTIFACTS and os.path.exists(path + ".exe"):
        return path + ".exe"
    return None


def apply_copy_from_stage(stage_name, src_token, dst_token, source_dir, build_dir):
    if not (src_token.startswith("/build/") and dst_token.startswith("/build/")):
        return f"COPY --from={stage_name} fora de /build: {src_token} -> {dst_token}"
    src_path = resolve_artifact(os.path.join(source_dir, src_token[len("/build/"):]))
    dst_path = os.path.join(build_dir, dst_token[len("/build/"):])
    if src_path is None:
        return f"cita {src_token}, que nao existe no estagio {stage_name}"
    os.makedirs(os.path.dirname(dst_path) or build_dir, exist_ok=True)
    if os.path.isdir(src_path):
        shutil.copytree(src_path, dst_path, symlinks=True, dirs_exist_ok=True)
    else:
        shutil.copy2(src_path, dst_path)
    return None


# --- executing RUN subcommands against the throwaway build dir -----------


_OUTPUT_RE = re.compile(r"-o\s+(\S+)")
_TEST_X_RE = re.compile(r"^test -x (/build/\S+)$")


# CONSERTO 08/09/2026 (server run 34221347502, GODS_LAWS.md L-17/GL-42/
# L-49): every classifier below used to split a subcommand with plain
# `str.split()` - fine while every token was bare text, but --selftest's
# own fixture builders below now wrap the HOST-discovered compiler
# token in shlex.quote() (see the comment beside its three call sites),
# so a subcommand can legitimately read `'C:\mingw64\bin\g++.EXE'
# -std=c++23 ...` - a single quoted argv[0], not four words. `str.
# split()` does not know shell quoting and would hand os.path.basename()
# the quote character glued to the token, breaking is_compile_line()'s
# own regex match at the trailing `'`. shlex.split() (POSIX mode, the
# default) parses this exactly the way `sh -c` itself will - single
# quotes strip and the backslash-laden path inside them survives whole,
# same behaviour real_main()'s own plain/unquoted Containerfile text
# already got from plain split() (POSIX-mode shlex on unquoted ASCII
# text with no stray backslash is identical to str.split()).
def _tokenize(subcommand):
    return shlex.split(subcommand, posix=True)


def target_label(subcommand):
    match = _OUTPUT_RE.search(subcommand)
    if match:
        return match.group(1)
    tokens = _tokenize(subcommand)
    return tokens[0] if tokens else "<vazio>"


# The lock pair of the builder stage, by its EXACT tokens: it only pins package versions and installs
# nothing in this image, so the script's own RUN is skipped and counted (the CTO decision of 15/12/2026).
FEDORA_LOCK_RUN_TOKENS = ["sh", "/fedora-lock/aplicar_fedora_lock.sh", "/fedora-lock"]


def is_fedora_lock_line(subcommand):
    return _tokenize(subcommand) == FEDORA_LOCK_RUN_TOKENS


def is_dnf_line(subcommand):
    tokens = _tokenize(subcommand)
    return bool(tokens) and tokens[0] == "dnf"


# Recognizes a GNU-flavored C/C++ compiler token by its BASENAME, not by
# an exact literal - real_main()'s Containerfile always says bare "g++"/
# "gcc" (Fedora's gcc-c++ package), but --selftest's synthetic fixture
# (see discover_selftest_compiler() below) may embed a versioned name
# ("g++-14", the literal CMAKE_CXX_COMPILER on the Ubuntu CI leg - dnf/
# apt install it that way on purpose, no bare "g++" symlink exists
# there) or a full path with a ".exe" suffix (MinGW g++ on Windows).
# Fixed 08/09/2026 (server run 34215308251, GODS_LAWS.md L-17/L-36):
# the exact-match version left compile_total at zero for those two
# shapes, which run_link_check()'s own GL-40 floor then read as "varredura
# vazia" - a portao that congeals "the token is spelled exactly g++" as
# an environment fact.
_COMPILE_TOKEN_RE = re.compile(
    r"^(g\+\+|gcc|clang\+\+|clang|c\+\+|cc)(-[0-9]+(\.[0-9]+)*)?(\.exe)?$",
    re.IGNORECASE,
)


def is_compile_line(subcommand):
    tokens = _tokenize(subcommand)
    if not tokens:
        return False
    return bool(_COMPILE_TOKEN_RE.match(os.path.basename(tokens[0])))


def is_cmake_line(subcommand):
    tokens = _tokenize(subcommand)
    return bool(tokens) and os.path.basename(tokens[0]) in ("cmake", "cmake.exe")


# A g++ invocation that gets the library from its INSTALLED glintfx.pc (`$(pkg-config ... glintfx)`), the way a
# consumer does, instead of recompiling sources: counted and printed, so the set of fixtures linked against
# the real install is visible and can never shrink to zero unnoticed (GODS_LAWS.md GL-40).
_PKG_CONFIG_GLINTFX_RE = re.compile(r"pkg-config[^)]*\bglintfx\b")


def is_lib_linked_compile(subcommand):
    return is_compile_line(subcommand) and bool(_PKG_CONFIG_GLINTFX_RE.search(subcommand))


def is_wayland_scanner_line(subcommand):
    tokens = _tokenize(subcommand)
    return bool(tokens) and tokens[0] == "wayland-scanner"


# `/build` is rewritten to the real throwaway directory - the ONLY
# absolute-path family this Containerfile's own build stage ever
# names (measured before writing this function), so a plain substring
# replace is exact, never a partial match on something else.
#
# The build_dir path is normalized to forward slashes before the
# substitution (GODS_LAWS.md L-17/L-49, server run 34215308251,
# Windows shared/static/Debug legs): run_subcommand() below hands the
# rewritten string to `sh -c`, and on Windows tempfile.mkdtemp()
# returns a backslash-separated path (e.g. "C:\Users\...\Temp\...").
# An unquoted backslash inside sh -c's own script text is THAT SHELL's
# escape character - it removes itself and keeps the following letter
# literal - so "C:\Users\RUNNER~1\..." silently became
# "C:UsersRUNNER~1..." (measured verbatim in that run's log) before
# cc1plus.exe ever saw the path, and every file "did not exist" though
# g++ itself ran. Forward slashes are accepted natively by sh, MinGW
# g++/cc1plus and every other tool this function shells out to, on
# every one of the five platforms - replacing the literal backslash
# character (never os.sep: this function's own caller already runs on
# native Windows Python for the Windows CI legs, where os.sep IS "\\"
# and would match every separator anyway, but a literal match is more
# obviously correct here than routing through a platform-dependent
# constant to reach the same string) is a no-op on a build_dir that
# has none and the actual fix on the one that does.
#
# CONSERTO 08/09/2026 (server run 34221347502, GODS_LAWS.md L-17): the
# SAME symptom (a Windows backslash path dying inside sh -c) bit a
# SECOND host-discovered token - the compiler executable shutil.which()
# finds for --selftest's own synthetic fixtures (see the comment beside
# discover_selftest_compiler() and its three call sites below). That
# token is treated DIFFERENTLY on purpose - shlex.quote(), not the
# forward-slash rewrite this function does - and the difference is not
# an inconsistency, it is the shape of what each string IS:
#   - build_dir here is a SUBSTRING inside a larger path literal that
#     is otherwise fixed, unquoted text baked into the Containerfile
#     ("/build/_arch_ports_src/src/consumer.cpp", etc.) - there is no
#     single standalone token to hand to shlex.quote(), only a prefix
#     glued to a compile-time-known suffix, so this function's own
#     approach (normalize the separator, forward slashes are native to
#     every tool in this chain - MinGW g++/cc1plus included, confirmed
#     against MinGW's own bug tracker before landing the original fix)
#     is the one that fits the shape of the data.
#   - the compiler token is the OPPOSITE shape: one whole, standalone
#     argv[0], never concatenated with anything else in the text. It
#     is also the token is_compile_line() below has to recognize BY
#     its own literal spelling (a Windows path IS its real, portable
#     form here - MinGW accepting forward slashes is a toolchain fact,
#     not a shell-safety guarantee, and the research that grounded this
#     fix found no requirement that a compiler PATH be rewritten to
#     satisfy sh, only that it be quoted correctly for sh) - shlex.
#     quote() (Python docs, docs.python.org/3/library/shlex.html:
#     "Return a shell-escaped version of the string s") wraps it in
#     single quotes, which POSIX guarantees preserve every character
#     inside literally (Open Group, 2.2.2 Single-Quotes) - backslash
#     AND a future space in the path (e.g. "C:\Program Files\mingw64\
#     bin\g++.exe", a real, common Windows shape this fixture had not
#     yet hit) both survive intact. The stdlib doc's own warning that
#     shlex.quote() "is not guaranteed to be correct on non-POSIX
#     compliant shells ... such as Windows" does NOT apply here: the
#     interpreter actually consuming this text is `sh` (confirmed a
#     real POSIX shell on GitHub Actions' windows-latest runners - Git
#     for Windows' own sh.exe, not cmd.exe), never a native Windows
#     shell.
#
# A same-shape forward-slash rewrite WAS considered for the compiler
# token too, and rejected: this exact file already tried "normalize to
# the one environment fact currently known to work" TWICE for this
# family of defect (the compile-token regex fix and this very function,
# both cited above) and both times the fix congealed on the CASE that
# had been measured, leaving the next shape of the same defect alive.
# GODS_LAWS.md's own order for this wave is explicit: "Nao busque o
# mais facil, busque o melhor e mais completo." Quoting closes the
# family (any special character a path can carry), not just the one
# character this run's log happened to show.
# CONSERTO (TODO.md, LINK-PREFIX-SUBSTRING, achado colateral em
# 08/09/2026 durante a reconstrucao do defeito de barra invertida
# acima): a forma antiga fazia `subcommand.replace("/build", ...)` na
# string INTEIRA, inclusive DENTRO do token do compilador (o unico
# token shlex.quote()'d desta linha - ver _build_base_fixture()'s
# proprio comentario acima, "quoted_compiler"). Nesta MESMA maquina,
# TMPDIR=/var/tmp/builds contem a substring literal "/build" (os seis
# primeiros caracteres de "/builds" JA SAO "/build") - qualquer
# compilador descoberto sob esse TMPDIR (--selftest's own discover_
# selftest_compiler(), 2a fonte: busca no PATH) tem "/build" embutido
# no proprio caminho, sem NENHUMA relacao com o prefixo "/build" que
# este portao promete reescrever. A troca cega corrompia esse caminho
# no MEIO ("/var/tmp/builds/g++" virava "/var/tmp/<build_dir>s/g++",
# medido literalmente como "/var/tmp/var/tmp/builds/.../s/g++: Arquivo
# ou diretorio inexistente"), matando o compilador - e o pior efeito
# colateral: o controle VERMELHO (que deveria reprovar por "undefined
# reference to atom_value()", o defeito real que este arquivo inteiro
# existe para pegar) reprovava pelo motivo ERRADO (compilador ausente),
# mascarando o sinal real atras de um sinal falso.
#
# TENTATIVA REJEITADA, deixada aqui porque o proprio conserto real so'
# se entende contra ela: "proteger so' o que esta entre aspas simples"
# (a primeira forma deste conserto) parecia certo - o compilador e' o
# UNICO token shlex.quote()'d desta linha - mas shlex.quote() SO' aspa
# quando o texto tem caractere especial (espaco, por exemplo); um
# caminho "seguro" como "/var/tmp/builds/.../g++" (sem espaco) sai de
# shlex.quote() BYTE A BYTE IGUAL, sem aspa nenhuma - medido ao rodar a
# reproducao contra este mesmo caminho, que continuou corrompido depois
# da "primeira forma" do conserto, exigindo a segunda tentativa abaixo.
#
# O conserto real ancora a troca por LIMITE DE TOKEN, nao por aspa: o
# Containerfile's proprio texto SO' cita "/build" como o PRIMEIRO
# caractere de um token inteiro (precedido de espaco/quebra-de-linha/
# inicio da string - nunca colado a outro texto, medido antes de
# escrever esta funcao original - ver o comentario de rewrite_build_
# prefix acima). Um caminho HOST-DESCOBERTO (compilador) que contenha
# "/build" no MEIO de si mesmo (ex.: "/var/tmp/builds/.../g++", onde
# "/build" comeca logo depois de "tmp", nao no inicio do token) falha o
# lookbehind "nao precedido por caractere que nao seja espaco" e fica
# INTOCADO. O lookahead ("/", espaco ou fim) evita casar um token que
# so' COMECA como "/build" mas continua com outra palavra (ex.:
# hipotetico "/buildtools", que nunca ocorre no Containerfile real,
# mas fecha a familia por construcao, nao so o caso medido).
#
# LINK-PREFIX-RESIDUOS B1 (24/09/2026, docs/plano-w7c.md secao 3.B2,
# TODO.md): a ancora "precedido de espaco" acima era CEGA a tres formas
# legitimas de colagem - "--out=/build/x", "'/build/x'" e "-I/build/
# inc" (flag de uma letra sem espaco, sintaxe GCC valida) saiam
# intactas. `docs/plano-w7c.md` sugere a ancora `(?<![\w/.-])`, mas
# ISSO NAO CASA "-I/build/inc" (medido: o "I" de "-I" E' \w, o
# lookbehind bloqueia do mesmo jeito que a forma antiga).
#
# LINK-PREFIX-RESIDUOS B1b (revisao main de 24/09/2026 contra `2741c8c`,
# SEGUNDA tentativa - GODS_LAWS.md L-22 pede web antes da terceira, nao
# precisou): a PRIMEIRA tentativa deste conserto (`(?<!\w\w)`, "duas
# letras coladas bloqueia, uma passa") tambem estava ERRADA, nas DUAS
# direcoes - medido pela revisao em copia fora da arvore contra o blob
# de `537166b`: "src/a/build/x", "cd a/build && make" e "ls x/build"
# (segmento de caminho de UMA letra) viravam falso POSITIVO (reescritos
# quando nao deveriam); "-isystem/build/inc" (opcao GCC de MUITAS
# letras, sintaxe real, gemeo de "-I") ficava falso NEGATIVO (intocado
# quando deveria reescrever). CONTAGEM DE LETRA COLADA NUNCA FOI A
# REGRA CERTA - a regra real e' se o que precede "/build" e' uma OPCAO
# INTEIRA (comeca em limite de token com "-" ou "--", nao importa
# quantas letras o nome da opcao tem) ou uma CONTINUACAO DE CAMINHO
# (comeca em limite de token com QUALQUER OUTRA COISA, nem que seja uma
# unica letra). Essa distincao PRECISA de olhar pra tras um numero
# VARIAVEL de caracteres (o nome da opcao pode ter qualquer tamanho -
# "-I" tem uma letra, "-isystem" tem sete) - o modulo `re` da stdlib
# SO' aceita lookbehind de LARGURA FIXA (`re.error: look-behind
# requires fixed-width pattern`, medido tentando escrever isso como
# regex antes de escrever a funcao abaixo), entao a decisao sai do
# regex e vira funcao Python: _BUILD_PREFIX_CANDIDATE_RE so' acha os
# CANDIDATOS (mesmo lookahead de sempre - protege "/builds"/"/buildtools"
# sozinho, nunca mudou), e _is_build_prefix_boundary() decide, andando
# PARA TRAS a partir de cada candidato, se ele e' prefixo de verdade.
_BUILD_PREFIX_CANDIDATE_RE = re.compile(r"/build(?=/|\s|$)")


def _is_build_prefix_boundary(text, match_start):
    """True quando o "/build" que comeca em `match_start` e' o PREFIXO
    do Containerfile - nunca continuacao de um caminho ja em andamento.
    Aceita: inicio da string, espaco ou aspa direto antes (a forma
    original); separador de valor "=" ou "," (--out=/build, -Wl,-rpath,
    /build); ou uma OPCAO INTEIRA colada, de QUALQUER tamanho de nome
    (anda para tras consumindo letras - "isystem" tem sete, "I" tem
    uma - ate achar "-"/"--", que por sua vez tem de comecar num desses
    MESMOS limites). Qualquer outra coisa colada direto (letra ou
    digito que nao vem de uma opcao, "/", "."), mesmo um UNICO
    caractere, e' continuacao de caminho - bloqueia."""
    if match_start == 0:
        return True
    prev = text[match_start - 1]
    if prev.isspace() or prev in ("'", '"'):
        return True
    if prev in ("=", ","):
        return True
    i = match_start
    while i > 0 and text[i - 1].isalpha():
        i -= 1
    if i == match_start:
        return False
    if i == 0 or text[i - 1] != "-":
        return False
    j = i - 1
    if j > 0 and text[j - 1] == "-":
        j -= 1
    return j == 0 or text[j - 1].isspace() or text[j - 1] in ("'", '"')


def rewrite_build_prefix(subcommand, build_dir):
    build_dir_for_shell = build_dir.replace("\\", "/")
    pieces = []
    last_end = 0
    for match in _BUILD_PREFIX_CANDIDATE_RE.finditer(subcommand):
        if _is_build_prefix_boundary(subcommand, match.start()):
            pieces.append(subcommand[last_end:match.start()])
            pieces.append(build_dir_for_shell)
            last_end = match.end()
    pieces.append(subcommand[last_end:])
    return "".join(pieces)


def run_subcommand(subcommand, build_dir):
    rewritten = rewrite_build_prefix(subcommand, build_dir)
    # LC_ALL=C: the controls below read the linker's own words ("undefined reference"), and a
    # translated ld says them in the machine's language (binutils 2.47, pt_BR, measured 06/11/2026).
    # The same fence check_dep_zero.py and check_layers_oracle.py already have.
    env = dict(os.environ)
    env["LC_ALL"] = "C"
    result = subprocess.run(
        ["sh", "-c", rewritten],
        cwd=build_dir,
        capture_output=True,
        text=True,
        env=env,
    )
    return result.returncode, result.stdout, result.stderr


def stderr_tail(stderr_text, n=STDERR_TAIL_LINES):
    lines = stderr_text.splitlines()
    if len(lines) <= n:
        return "\n".join(lines)
    return "\n".join(["...(truncado)..."] + lines[-n:])


# --- the run itself, factored out for --selftest -------------------------


# Runs one stage's instructions inside that stage's own directory. `counts` and `failures` are shared across the stages
# of one walk, so the summary counts every fixture of every stage the collector reaches.
def run_stage_instructions(instructions, stage_dir, context_dir, staged_dir, stage_dirs, counts, failures):
    for kind, payload in instructions:
        if kind == "COPY":
            src_token, dst_token = payload
            apply_copy(src_token, dst_token, context_dir, staged_dir, stage_dir)
            counts["copy"] += 1
            continue
        if kind == "COPY_FROM":
            from_name, src_token, dst_token = payload
            counts["copy_from"] += 1
            if from_name not in stage_dirs:
                problem = f"estagio {from_name} ainda nao foi executado quando este COPY --from o cita"
            else:
                problem = apply_copy_from_stage(from_name, src_token, dst_token, stage_dirs[from_name], stage_dir)
            if problem:
                failures.append({
                    "target": f"COPY --from={from_name}",
                    "command": f"COPY --from={from_name} {src_token} {dst_token}",
                    "stderr": problem,
                })
            continue
        if kind == "COPY_FROM_MULTI":
            # Only an external name lands here (plan_stage_walk() already reproved a stage name): the lock, ignored as before.
            continue
        # kind == "RUN"
        for subcommand in split_subcommands(payload):
            if is_dnf_line(subcommand):
                counts["dnf_skipped"] += 1
                continue
            if is_fedora_lock_line(subcommand):
                counts["lock_skipped"] += 1
                continue
            if is_wayland_scanner_line(subcommand):
                returncode, _stdout, stderr = run_subcommand(subcommand, stage_dir)
                counts["scanner_run"] += 1
                if returncode != 0:
                    failures.append({
                        "target": "wayland-scanner",
                        "command": subcommand,
                        "stderr": stderr_tail(stderr),
                    })
                continue
            if is_cmake_line(subcommand):
                counts["cmake_run"] += 1
                returncode, _stdout, stderr = run_subcommand(subcommand, stage_dir)
                if returncode != 0:
                    failures.append({
                        "target": "cmake",
                        "command": subcommand,
                        "stderr": stderr_tail(stderr),
                    })
                continue
            if is_compile_line(subcommand):
                counts["compile_total"] += 1
                lib_fixture = is_lib_linked_compile(subcommand)
                counts["lib_linked"] += 1 if lib_fixture else 0
                returncode, _stdout, stderr = run_subcommand(subcommand, stage_dir)
                if returncode == 0:
                    counts["compile_ok"] += 1
                    counts["lib_linked_ok"] += 1 if lib_fixture else 0
                else:
                    failures.append({
                        "target": target_label(subcommand),
                        "command": subcommand,
                        "stderr": stderr_tail(stderr),
                    })
                continue
            test_x = _TEST_X_RE.match(subcommand.strip())
            if test_x and _EXE_SUFFIX_ARTIFACTS:
                # Same artifact rule as COPY --from (see resolve_artifact above).
                if resolve_artifact(os.path.join(stage_dir, test_x.group(1)[len("/build/"):])) is None:
                    failures.append({
                        "target": f"test -x {test_x.group(1)}",
                        "command": subcommand,
                        "stderr": f"artefato {test_x.group(1)} nao existe em {stage_dir} (nem com .exe)",
                    })
                continue
            # Anything else in a RUN block this stage might grow (there is none today) is neither silently run nor
            # silently ignored - it is executed too, so a future subcommand kind is proven, not assumed harmless.
            returncode, _stdout, stderr = run_subcommand(subcommand, stage_dir)
            if returncode != 0:
                failures.append({
                    "target": target_label(subcommand),
                    "command": subcommand,
                    "stderr": stderr_tail(stderr),
                })


# Returns (summary_dict, errors) - summary is printed UNCONDITIONALLY (GODS_LAWS.md GL-40: the count appears even when
# the gate passes). Walks the build stages the collector reaches, dependencies first; each stage runs in its own
# directory under build_dir, inheriting its FROM stage's filesystem when that FROM is a named stage.
# CONTAINER-BUILD-PER-FIXTURE-LAYERS (slice 2): one compile output per RUN. The target stage gets one layer per
# fixture, so touching one fixture rebuilds only its own layer and the ones after it. A RUN that builds two or more
# outputs with `&&` (`-o /build/<x>` twice) is one cache unit that rebuilds all of them, and that is the shape this
# rule reproves: the layers collapsed back into one. The link itself (the g++ runs) is checked by run_link_check.
_OUTPUT_FLAG_RE = re.compile(r"-o\s+/build/\S+")


_BUILD_PATH_RE = re.compile(r"/build/[^\s\"'`$()]+")
_SOURCE_SUFFIXES = (".cpp", ".cc", ".c", ".hpp", ".h", ".xml", ".o", ".cmake")
_QUOTED_INCLUDE_RE = re.compile(r'^\s*#\s*include\s+"([^"/]+)"', re.MULTILINE)
_REDIRECT_RE = re.compile(r"(?:>|-o)\s*(/build/[^\s\"'`$()]+)")
_BUILD_DIR_RE = re.compile(r"-B\s+(/build/[^\s\"'`$()]+)")
_INSTALL_PREFIX_RE = re.compile(r"(?:CMAKE_INSTALL_PREFIX=|--prefix[= ])(/build/[^\s\"'`$()]+)")


# What one RUN writes, as this rule reads it: -o targets, `> /build/...` redirections, every /build path of a
# wayland-scanner line (it writes its output there), the build directory of `cmake -B` and the install prefix of
# `cmake` (`CMAKE_INSTALL_PREFIX=`, `--prefix`). A path under one of those directories counts as produced.
def _produced_by_run(text):
    produced = set(_REDIRECT_RE.findall(text))
    produced.update(match.split()[-1] for match in _OUTPUT_FLAG_RE.findall(text))
    if "wayland-scanner" in text:
        produced.update(_BUILD_PATH_RE.findall(text))
    return produced, set(_BUILD_DIR_RE.findall(text)) | set(_INSTALL_PREFIX_RE.findall(text))


def _is_produced(path, produced, dirs):
    return path in produced or any(path.startswith(d.rstrip("/") + "/") for d in dirs)


# CONTAINER-BUILD-PER-FIXTURE-LAYERS (rounds 2 and 3): every source a fixture target compiles from /build/ must reach the
# stage by a COPY (or COPY --from) ABOVE the RUN that uses it, or be produced by an earlier RUN (see _produced_by_run).
# The same holds for a quoted `#include "x"` of a .cpp that the stage copies from the context, when x is a file of the
# context: its flat /build/x needs a COPY above the RUN that compiles that .cpp. Scope: direct includes of the copied
# .cpp only (transitive includes are not read); production order inside one RUN is not checked; includes with a slash
# (resolved through -I paths) are not read.
def copy_order_errors(containerfile_text, context_dir=None):
    stages = parse_stages(containerfile_text)
    target = [stage for stage in stages if stage["name"] == TARGET_STAGE]
    if len(target) != 1:
        return []
    errors = []
    copies = []
    produced = set()
    produced_dirs = set()
    sources = {}
    file_cache = {}
    for kind, payload in extract_instructions(target[0]["lines"]):
        if kind == "COPY":
            src, dest = payload
            copies.append(dest)
            if context_dir and src.endswith(".cpp") and dest.endswith(".cpp"):
                path = os.path.join(context_dir, src)
                if os.path.isfile(path):
                    sources[dest] = path
            continue
        if kind == "COPY_FROM":
            copies.append(payload[2])
            continue
        if kind != "RUN":
            continue
        text = payload
        run_produced, run_dirs = _produced_by_run(text)
        all_produced = produced | run_produced
        all_dirs = produced_dirs | run_dirs

        def available(path):
            return any(path == d or path.startswith(d.rstrip("/") + "/") for d in copies) or _is_produced(
                path, all_produced, all_dirs
            )

        outputs = [match.split()[-1] for match in _OUTPUT_FLAG_RE.findall(text)]
        names = [os.path.basename(out) for out in outputs if "." not in os.path.basename(out)]
        cited = list(dict.fromkeys(_BUILD_PATH_RE.findall(text)))
        for name in names:
            for token in cited:
                if token.endswith(_SOURCE_SUFFIXES) and not available(token):
                    errors.append(
                        f"alvo {name}: fonte {token} sem COPY anterior no estagio {TARGET_STAGE} "
                        "(nem RUN anterior que o gere)"
                    )
            for token in cited:
                if token not in sources:
                    continue
                if token not in file_cache:
                    with open(sources[token], encoding="utf-8", errors="replace") as handle:
                        file_cache[token] = handle.read()
                for header in _QUOTED_INCLUDE_RE.findall(file_cache[token]):
                    if not os.path.isfile(os.path.join(context_dir, header)):
                        continue
                    if not available("/build/" + header):
                        errors.append(
                            f"alvo {name}: cabecalho {header} incluido por {token} sem COPY anterior no estagio "
                            f"{TARGET_STAGE} (nem RUN anterior que o gere)"
                        )
        produced |= run_produced
        produced_dirs |= run_dirs
    return errors


def layer_shape_errors(containerfile_text, context_dir=None):
    stages = parse_stages(containerfile_text)
    target = [stage for stage in stages if stage["name"] == TARGET_STAGE]
    if len(target) != 1:
        return [f"estagio {TARGET_STAGE} ausente ou repetido: a regra de camadas nao tem onde olhar"]
    errors = []
    compile_runs = 0
    for kind, payload in extract_instructions(target[0]["lines"]):
        if kind != "RUN":
            continue
        outputs = _OUTPUT_FLAG_RE.findall(payload)
        if outputs:
            compile_runs += 1
        if len(outputs) > 1:
            names = ", ".join(item.split()[-1] for item in outputs)
            errors.append(
                f"RUN com {len(outputs)} saidas de compilacao ({names}) no estagio {TARGET_STAGE}: uma camada "
                "por fixture foi colapsada numa so RUN (CONTAINER-BUILD-PER-FIXTURE-LAYERS, GL-40)"
            )
    if compile_runs == 0:
        errors.append(
            f"varredura vazia: nenhuma RUN de compilacao com saida -o /build/ no estagio {TARGET_STAGE} "
            "(GL-40: zero reprova)"
        )
    errors.extend(copy_order_errors(containerfile_text, context_dir))
    return errors


def run_link_check(containerfile_text, context_dir, staged_dir, build_dir):
    stages = parse_stages(containerfile_text)
    order, out_of_target, errors = plan_stage_walk(stages)
    named = {stage["name"]: stage for stage in stages if stage["name"] is not None}

    counts = {
        "copy": 0, "copy_from": 0, "dnf_skipped": 0, "lock_skipped": 0, "scanner_run": 0, "cmake_run": 0,
        "lib_linked": 0, "lib_linked_ok": 0, "compile_total": 0, "compile_ok": 0,
    }
    failures = []
    stage_dirs = {}
    failed_stages = set()

    for name in order:
        stage = named[name]
        broken = [dep for dep in stage_dependencies(stage, named, []) if dep in failed_stages]
        if broken:
            failed_stages.add(name)
            errors.append(f"estagio {name} nao executado: depende de {', '.join(broken)}, que falhou")
            continue
        stage_dir = os.path.join(build_dir, "stage-" + name)
        if stage["base"] in stage_dirs:
            shutil.copytree(stage_dirs[stage["base"]], stage_dir, symlinks=True)
        else:
            os.makedirs(stage_dir)
        before = len(failures)
        run_stage_instructions(
            extract_instructions(stage["lines"]), stage_dir, context_dir, staged_dir, stage_dirs, counts, failures
        )
        stage_dirs[name] = stage_dir
        if len(failures) > before:
            failed_stages.add(name)

    for name in out_of_target:
        compiles = sum(
            1
            for kind, payload in extract_instructions(named[name]["lines"])
            if kind == "RUN"
            for subcommand in split_subcommands(payload)
            if is_compile_line(subcommand)
        )
        if compiles:
            errors.append(
                f"estagio {name} tem {compiles} invocacao(oes) g++/gcc e nao e alcancado a partir de {TARGET_STAGE}: "
                "nunca seria ligado pelo docker build do alvo (GODS_LAWS.md GL-40)"
            )

    summary = {
        "copy": counts["copy"],
        "copy_from": counts["copy_from"],
        "dnf_skipped": counts["dnf_skipped"],
        "lock_skipped": counts["lock_skipped"],
        "scanner_run": counts["scanner_run"],
        "cmake_run": counts["cmake_run"],
        "lib_linked": counts["lib_linked"],
        "lib_linked_ok": counts["lib_linked_ok"],
        "compile_total": counts["compile_total"],
        "compile_ok": counts["compile_ok"],
        "failures": failures,
        "stages": order,
        "stages_failed": sorted(failed_stages),
        "out_of_target": out_of_target,
    }

    errors.extend(layer_shape_errors(containerfile_text, context_dir))
    if counts["compile_total"] == 0:
        errors.append(
            "varredura vazia: nenhuma invocacao g++/gcc encontrada no estagio arch-ports-builder de "
            "tests/container/Containerfile - GODS_LAWS.md GL-40, isto e sinal de coleta quebrada"
        )
    for failure in failures:
        errors.append(
            f"{failure['target']}: nao compilou/ligou -> {failure['command']}\n{failure['stderr']}"
        )

    return summary, errors


def print_summary(summary):
    print(
        f"{SCRIPT_NAME}: COPY aplicado(s): {summary['copy']} | "
        f"RUN dnf pulado(s): {summary['dnf_skipped']} | "
        f"RUN do lock pulado(s): {summary['lock_skipped']} | "
        f"wayland-scanner executado(s): {summary['scanner_run']} | "
        f"cmake executado(s): {summary['cmake_run']} | "
        f"ligado(s) na lib instalada (pkg-config glintfx): {summary['lib_linked_ok']}/{summary['lib_linked']} | "
        f"g++/gcc encontrado(s): {summary['compile_total']} | "
        f"ligaram: {summary['compile_ok']} | "
        f"falharam: {len(summary['failures'])}"
    )
    print(
        f"{SCRIPT_NAME}: estagios de build percorridos a partir de {TARGET_STAGE}: "
        f"{len(summary['stages'])} ({' -> '.join(summary['stages'])}) | "
        f"COPY --from entre estagios: {summary['copy_from']} | "
        f"estagios com falha: {len(summary['stages_failed'])} | "
        f"fora do alvo (nao executados): {len(summary['out_of_target'])}"
    )


# --- real mode -------------------------------------------------------


def real_main(args):
    if len(args) != 4:
        fail(
            "usage: check_container_fixture_link.py --exec "
            "<Containerfile> <context-dir> <staged-dir> <repo-root>"
        )
    containerfile_path, context_dir, staged_dir, _repo_root = args
    containerfile_text = read_file(containerfile_path)

    if not os.path.isdir(staged_dir):
        fail(
            f"staged-dir nao existe: {staged_dir} - rode prepare_arch_ports_fixture.sh antes "
            "(este portao le a fixture ja estagiada, nunca a estagia sozinho)"
        )

    # CONSERTO 08/09/2026 (server run 34215308251, job "Container Wayland
    # isolado", GODS_LAWS.md L-17/L-36): this used to fail() (exit 1,
    # REPROVADO) when the host lacked these packages - the exact same
    # "congela um fato do ambiente do autor" shape as --selftest's own
    # hardcoded "g++" above, just one probe layer deeper (an ASSUMED
    # DEV PACKAGE instead of an assumed COMPILER NAME). Measured live:
    # the ONE CI job that ever calls --exec (wayland-container, ubuntu-
    # latest) never provisions libwayland-dev/wayland-protocols on the
    # HOST - it only needs them INSIDE the Docker image `docker build`
    # produces right after this script runs, so the host missing them
    # is a real, standing fact of that job's own design, not a bug to
    # paper over here. Per GODS_LAWS.md GL-14 this gate still NEVER
    # installs anything on its own - the fix is not to provision the
    # packages, it is for the gate to decline gracefully: a declared,
    # counted skip (never a silent pass, never a hard failure) that
    # leaves the REAL ground truth to `docker build`'s own g++ running
    # INSIDE the container right after this step, same as before this
    # gate existed. Where the host DOES have these packages (this
    # project's own dev machines, per CLAUDE.md's own "Ferramental de
    # protocolo instalado e conferido em 21/08/2026"), this loop finds
    # nothing missing and the real link check below still runs for
    # real, exactly as before this fix (unchanged on every host that
    # already carries these packages).
    missing_packages = []
    pkg_config_missing = False
    for pkg in ("wayland-client", "wayland-protocols"):
        # A host without the pkg-config executable on PATH (the Windows CI runners) makes subprocess.run
        # raise FileNotFoundError ([WinError 2]) before any answer exists. That is the same fact as a
        # missing package: a declared skip, never an uncaught traceback that turns the control red.
        try:
            probe = subprocess.run(["pkg-config", "--exists", pkg])
        except OSError:
            pkg_config_missing = True
            missing_packages.append(pkg)
            continue
        if probe.returncode != 0:
            missing_packages.append(pkg)
    if missing_packages:
        host_note = (
            " (o executavel pkg-config nao foi encontrado/executado no PATH deste host)"
            if pkg_config_missing else ""
        )
        print(
            f"{SCRIPT_NAME}: PULADO - pkg-config nao encontra {missing_packages} neste host{host_note}. Este "
            "portao roda os mesmos g++/wayland-scanner do Containerfile FORA do container, contra "
            "os pacotes de desenvolvimento que o HOST precisaria ter para isso (GODS_LAWS.md GL-14: "
            "instala-los exige autorizacao do lider, e este portao nunca instala por conta propria) "
            "- o `docker build` que roda logo depois continua sendo a prova real do link, DENTRO do "
            "container, que ja tem esses pacotes; isto e so o atalho barato que fica indisponivel "
            "neste host especifico.",
            file=sys.stderr,
        )
        sys.exit(GATE_SKIP_RETURN_CODE)

    # R2D-BATCH B5: a Containerfile that builds the library with cmake needs cmake and ninja on the HOST too to
    # run that stage here. Missing: a DECLARED, counted skip (same shape and same reason as the packages above),
    # never a silent pass - the `docker build` right after is still the real proof, inside the image.
    if "cmake -S" in containerfile_text or "\ncmake " in containerfile_text:
        missing_tools = [tool for tool in ("cmake", "ninja") if shutil.which(tool) is None]
        if missing_tools:
            print(
                f"{SCRIPT_NAME}: PULADO - {missing_tools} nao encontrado(s) no PATH deste host. Este portao "
                "executa o `cmake` do estagio da biblioteca do Containerfile FORA do container (GODS_LAWS.md "
                "GL-14: instalar exige autorizacao do lider e este portao nunca instala) - o `docker build` "
                "que roda logo depois continua sendo a prova real do link, DENTRO do container.",
                file=sys.stderr,
            )
            sys.exit(GATE_SKIP_RETURN_CODE)

    build_dir = tempfile.mkdtemp(prefix="glintfx-fixture-link-", dir=os.environ.get("TMPDIR"))
    try:
        summary, errors = run_link_check(containerfile_text, context_dir, staged_dir, build_dir)
    finally:
        shutil.rmtree(build_dir, ignore_errors=True)

    print_summary(summary)

    if errors:
        print(f"{SCRIPT_NAME}: REPROVADO ({len(errors)} problema(s)):", file=sys.stderr)
        for error in errors:
            print(f"  - {error}", file=sys.stderr)
        sys.exit(1)

    print(f"{SCRIPT_NAME}: OK - todo alvo g++/gcc do estagio arch-ports-builder compilou e ligou")


# --- fixtures and controls for --selftest -----------------------------


def _write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        handle.write(text)


def _make_scratch():
    return tempfile.mkdtemp(prefix="glintfx-fixture-link-selftest-", dir=os.environ.get("TMPDIR"))


# GNU-compatible C++ compiler for the SYNTHETIC fixtures below, never
# for real_main() (that one always runs the real Containerfile's own
# literal "g++"/"gcc" text, unchanged - see its own docstring for why
# that must stay literal). Two sources, in this order:
#
#  1. CMAKE_CXX_COMPILER, but ONLY when its CMAKE_CXX_COMPILER_ID is
#     GNU/Clang/AppleClang - a compiler this project's build just used
#     successfully to compile the whole tree, so -std=c++23/-Wall/
#     -Wextra/-Werror/-I/-o are PROVEN accepted, not assumed. Rejected
#     when the ID is MSVC (Windows CI's CMAKE_CXX_COMPILER is cl.exe -
#     measured in run 34215308251: "The CXX compiler identification is
#     MSVC"), because MSVC's flag syntax (/std:, /W4, /I, /Fe:) is not
#     a dialect of the GNU one these fixtures speak; feeding it g++-
#     style flags would fail with a flag-parsing error, not the real
#     ld "undefined reference" this gate exists to prove.
#  2. A short PATH search (g++, clang++, c++) - covers hosts where the
#     PRODUCT itself builds with something MSVC-shaped but a GNU-
#     compatible compiler still exists for other reasons. Windows CI's
#     own runners are exactly this case: MinGW g++ is on PATH there
#     (run 34215308251's Windows legs got as far as invoking cc1plus.exe
#     - it only died on the backslash bug rewrite_build_prefix() now
#     fixes above), even though the product build uses MSVC.
#
# Neither source is EVER used for anything except this selftest's own
# throwaway fixtures.
_GNU_COMPATIBLE_COMPILER_IDS = ("GNU", "Clang", "AppleClang")
_SELFTEST_COMPILER_CANDIDATES = ("g++", "clang++", "c++")


def discover_selftest_compiler(cli_compiler, cli_compiler_id):
    if cli_compiler and cli_compiler_id in _GNU_COMPATIBLE_COMPILER_IDS:
        return cli_compiler, f"CMAKE_CXX_COMPILER ({cli_compiler_id})"
    for candidate in _SELFTEST_COMPILER_CANDIDATES:
        found = shutil.which(candidate)
        if found:
            return found, f"achado no PATH ({candidate})"
    return None, None


# Two-file "production layer" (an atom.cpp/.hpp pair, mirroring
# flush_retry_policy.cpp/.hpp) plus one fixture .cpp that calls into it
# (mirroring display_adapter.cpp calling flush_wait_lets_read_decide()) -
# the SAME shape as the real defect, kept hermetic (no wayland headers,
# so this selftest never needs the host's dev packages).
def _build_base_fixture(scratch, label, include_atom_in_link, compiler, include_sanitize_token=False):
    root = os.path.join(scratch, label)
    context_dir = os.path.join(root, "tests", "container")
    staged_dir = os.path.join(context_dir, "_arch_ports_src")

    _write(
        os.path.join(staged_dir, "src", "atom.hpp"),
        "#pragma once\nint atom_value();\n",
    )
    _write(
        os.path.join(staged_dir, "src", "atom.cpp"),
        '#include "atom.hpp"\nint atom_value() { return 42; }\n',
    )
    _write(
        os.path.join(staged_dir, "src", "consumer.hpp"),
        "#pragma once\nint consumer_value();\n",
    )
    _write(
        os.path.join(staged_dir, "src", "consumer.cpp"),
        '#include "consumer.hpp"\n#include "atom.hpp"\nint consumer_value() { return atom_value() + 1; }\n',
    )
    _write(
        os.path.join(context_dir, "main_smoke.cpp"),
        '#include "consumer.hpp"\n#include <cstdio>\nint main() { std::printf("%d\\n", consumer_value()); return 0; }\n',
    )

    consumer_line = "        /build/_arch_ports_src/src/consumer.cpp \\\n"
    atom_line = "        /build/_arch_ports_src/src/atom.cpp \\\n" if include_atom_in_link else ""

    # shlex.quote(): compiler is a whole, standalone argv[0] discovered
    # from the HOST (shutil.which() on Windows returns a native
    # backslash path, e.g. "C:\mingw64\bin\g++.EXE") and about to be
    # embedded, unparsed, into text that run_subcommand() hands to
    # `sh -c`. See rewrite_build_prefix()'s own comment above for the
    # full reasoning (why this token gets shlex.quote() instead of the
    # forward-slash rewrite build_dir gets) and _tokenize()'s own
    # comment for why every classifier below already expects a quoted
    # token here.
    quoted_compiler = shlex.quote(compiler)

    # SANITIZER-CONTAINER-GAP (/var/tmp/glintfx-plan/cauda-w6b.md sec.
    # 4.2): the real Containerfile now embeds $GLINTFX_FIXTURE_SANITIZE
    # literally in every g++ line, right after -O2. This selftest fixture
    # mirrors that exact placement when include_sanitize_token is set -
    # the token is NEVER exported into this process's environment, so
    # `sh -c` expands it to empty, proving the same claim the real
    # Containerfile's own header comment makes (an unset build ARG
    # collapses to the byte-for-byte flags this image already had).
    sanitize_token = " $GLINTFX_FIXTURE_SANITIZE" if include_sanitize_token else ""

    containerfile = (
        "FROM fedora:44 AS arch-ports-builder\n"
        "RUN dnf -y install gcc-c++ \\\n"
        "    && dnf clean all\n"
        "COPY _arch_ports_src /build/_arch_ports_src\n"
        "COPY main_smoke.cpp /build/main_smoke.cpp\n"
        f"RUN {quoted_compiler} -std=c++23 -O2{sanitize_token} -Wall -Wextra -Werror \\\n"
        "        -I /build/_arch_ports_src/src \\\n"
        "        -o /build/main_smoke \\\n"
        + consumer_line
        + atom_line
        + "        /build/main_smoke.cpp\n"
        "\n"
        "FROM fedora:44\n"
        "RUN echo runtime-stage-never-compiles-anything\n"
    )

    return root, context_dir, staged_dir, containerfile


def _run_selftest_case(scratch, label, include_atom_in_link, compiler, include_sanitize_token=False):
    root, context_dir, staged_dir, containerfile = _build_base_fixture(
        scratch, label, include_atom_in_link, compiler, include_sanitize_token=include_sanitize_token
    )
    build_dir = tempfile.mkdtemp(prefix=f"glintfx-fixture-link-selftest-build-{label}-", dir=scratch)
    try:
        return run_link_check(containerfile, context_dir, staged_dir, build_dir)
    finally:
        shutil.rmtree(build_dir, ignore_errors=True)


def selftest_positive_control(scratch, compiler):
    summary, errors = _run_selftest_case(scratch, "positive", include_atom_in_link=True, compiler=compiler)
    if errors:
        print(f"selftest: controle POSITIVO FALHOU (esperava zero erros, veio {errors})", file=sys.stderr)
        return False
    if summary["compile_total"] != 1 or summary["compile_ok"] != 1:
        print(f"selftest: controle POSITIVO FALHOU (contagens inesperadas: {summary})", file=sys.stderr)
        return False
    print(f"selftest: controle POSITIVO OK (atom.cpp presente no link, liga limpo: {summary})")
    return True


# SANITIZER-CONTAINER-GAP (TODO.md, /var/tmp/glintfx-plan/cauda-w6b.md
# sec. 4.2): prova que o portao continua ligando depois que o token
# $GLINTFX_FIXTURE_SANITIZE entrou em toda linha g++ real do
# Containerfile - este mesmo script (--exec) roda o texto literal do
# estagio via `sh -c` SEM exportar essa variavel (run_subcommand() so
# acrescenta LC_ALL ao ambiente herdado), entao o token tem que expandir para vazio sem quebrar
# a linha. Sem este controle, um erro de sintaxe no ponto de insercao
# do token (por exemplo um `$GLINTFX_FIXTURE_SANITIZE` colado sem
# espaco, ou dentro de aspas que o engolissem) passaria despercebido
# aqui e so apareceria no `docker build` real, o mesmo furo que este
# arquivo inteiro existe para fechar (ver o docstring do modulo).
def selftest_sanitize_token_expands_empty(scratch, compiler):
    summary, errors = _run_selftest_case(
        scratch, "sanitize-token", include_atom_in_link=True, compiler=compiler, include_sanitize_token=True
    )
    if errors:
        print(f"selftest: controle SANITIZE-TOKEN FALHOU (esperava zero erros, veio {errors})", file=sys.stderr)
        return False
    if summary["compile_total"] != 1 or summary["compile_ok"] != 1:
        print(f"selftest: controle SANITIZE-TOKEN FALHOU (contagens inesperadas: {summary})", file=sys.stderr)
        return False
    print(
        "selftest: controle SANITIZE-TOKEN OK (linha g++ com $GLINTFX_FIXTURE_SANITIZE embutido "
        f"liga limpo com o token nao-exportado expandindo para vazio: {summary})"
    )
    return True


# FEDORA-LOCK (CTO decision of 15/12/2026, scratchpad/decisao-cto-2b-fundo-e-lock.md, item 2): the
# Containerfile's builder stage carries the pair `COPY --from=lock ... /fedora-lock/` and `RUN sh
# /fedora-lock/aplicar_fedora_lock.sh /fedora-lock`. The lock only pins package versions and installs
# nothing here, so the RUN is skipped by its EXACT text and counted, like `RUN dnf`. Any other RUN of
# that script still runs, and any COPY outside /build still reproves.
#
# VERMELHO (before the fix): the exact pair is run and fails, so the case reproves.
def _with_extra_builder_lines(base_containerfile, extra_lines):
    marker = "COPY main_smoke.cpp /build/main_smoke.cpp\n"
    assert base_containerfile.count(marker) == 1
    return base_containerfile.replace(marker, marker + "".join(line + "\n" for line in extra_lines))


def _run_selftest_custom(scratch, label, extra_lines, compiler):
    root, context_dir, staged_dir, containerfile = _build_base_fixture(
        scratch, label, include_atom_in_link=True, compiler=compiler
    )
    build_dir = tempfile.mkdtemp(prefix=f"glintfx-fixture-link-selftest-build-{label}-", dir=scratch)
    try:
        return run_link_check(_with_extra_builder_lines(containerfile, extra_lines), context_dir, staged_dir, build_dir)
    finally:
        shutil.rmtree(build_dir, ignore_errors=True)


def selftest_fedora_lock_pair_is_skipped_and_counted(scratch, compiler):
    summary, errors = _run_selftest_custom(
        scratch, "fedora-lock-pair", ["RUN sh /fedora-lock/aplicar_fedora_lock.sh /fedora-lock"], compiler
    )
    if errors:
        print(f"selftest: FEDORA-LOCK FALHOU (o par do lock devia ser pulado, veio {errors})", file=sys.stderr)
        return False
    if summary["lock_skipped"] != 1 or summary["compile_ok"] != 1:
        print(f"selftest: FEDORA-LOCK FALHOU (contagens erradas): {summary}", file=sys.stderr)
        return False
    print(f"selftest: FEDORA-LOCK OK (o RUN exato do lock e' pulado e contado): {summary}")
    return True


# VERMELHO (before the fix): a COPY with a destination outside /build is not recognised, so it is ignored
# and nothing reproves. After the fix, apply_copy() calls fail(), which exits.
def selftest_copy_outside_build_reproves(scratch, compiler):
    try:
        _run_selftest_custom(scratch, "copy-outside-build", ["COPY main_smoke.cpp /outro/main_smoke.cpp"], compiler)
    except SystemExit:
        print("selftest: COPY-FORA-DE-BUILD OK (COPY para /outro/ reprova)")
        return True
    print("selftest: COPY-FORA-DE-BUILD FALHOU (COPY para /outro/ devia reprovar e nao reprovou)", file=sys.stderr)
    return False


# Guard by construction: another RUN of the lock script is not the exact pair, so it still runs; here it
# fails because the script does not exist in the throwaway build dir.
def selftest_other_fedora_lock_run_still_runs(scratch, compiler):
    summary, errors = _run_selftest_custom(
        scratch, "fedora-lock-other", ["RUN sh /fedora-lock/outro.sh /fedora-lock"], compiler
    )
    if not errors or summary["lock_skipped"] != 0:
        print(f"selftest: FEDORA-LOCK-OUTRO FALHOU (outro RUN do lock devia rodar e reprovar): {summary} {errors}", file=sys.stderr)
        return False
    print("selftest: FEDORA-LOCK-OUTRO OK (outro RUN de /fedora-lock/ continua sendo executado e reprova)")
    return True


# VERMELHO (a razao deste portao existir): a mesma forma exata do
# defeito real - main_smoke.cpp/consumer.cpp chamam para dentro de
# atom.cpp atraves de um header que RESOLVE normalmente (a includes-
# gate nao veria nada de errado aqui), mas a invocacao g++ nunca lista
# atom.cpp - "undefined reference to atom_value()" no ld real.
def selftest_missing_atom_reproves(scratch, compiler):
    summary, errors = _run_selftest_case(scratch, "missing-atom", include_atom_in_link=False, compiler=compiler)
    if not errors:
        print("selftest: VERMELHO FALHOU (atom.cpp ausente do link deveria ter reprovado)", file=sys.stderr)
        return False
    if summary["compile_ok"] != 0 or len(summary["failures"]) != 1:
        print(f"selftest: VERMELHO FALHOU (contagens erradas): {summary}", file=sys.stderr)
        return False
    failure_text = "\n".join(errors)
    if "atom_value" not in failure_text or "undefined reference" not in failure_text:
        print(f"selftest: VERMELHO FALHOU (nao cita o simbolo/erro real do ld): {errors}", file=sys.stderr)
        return False
    print(f"selftest: VERMELHO OK (atom.cpp ausente do link pego pelo ld real, simbolo citado): {errors}")
    return True


# LINK-PREFIX-SUBSTRING (TODO.md): controle PURO sobre rewrite_build_
# prefix() em si, sem depender de compilador nenhum nem de um TMPDIR
# especifico de host - ao contrario dos controles acima (que so'
# expuseram o defeito real quando o compilador descoberto do PATH
# calhava de morar sob um TMPDIR que contem "/build" no meio, como
# TMPDIR=/var/tmp/builds desta maquina), este roda em toda plataforma,
# sempre, com um caminho HOST-DESCOBERTO fabricado deliberadamente para
# conter "/build" no MEIO (nunca no inicio de um token) - a forma
# exata que corrompia o compilador antes do conserto (medido ao vivo:
# "/var/tmp/builds/glintfx-repro-compiler-dir/g++" virava "/var/tmp/
# var/tmp/builds/.../s/glintfx-repro-compiler-dir/g++", "Arquivo ou
# diretorio inexistente").
def selftest_rewrite_build_prefix_ignores_unrelated_build_substring():
    unrelated_compiler_path = "/opt/tmp/builds/host-discovered-compiler/g++"
    subcommand = (
        f"{unrelated_compiler_path} -std=c++23 -O2 -Wall -Wextra -Werror "
        "-I /build/_arch_ports_src/src -o /build/main_smoke "
        "/build/_arch_ports_src/src/consumer.cpp /build/main_smoke.cpp"
    )
    build_dir = "/tmp/real-build-dir"
    rewritten = rewrite_build_prefix(subcommand, build_dir)

    checks = [
        (
            unrelated_compiler_path in rewritten,
            "caminho HOST-DESCOBERTO (contem '/build' no MEIO, nunca no inicio de um "
            "token) foi corrompido pela troca",
        ),
        (
            f"{build_dir}/_arch_ports_src/src " in rewritten,
            "placeholder '-I /build/_arch_ports_src/src' (autorado pelo Containerfile) "
            "nao foi reescrito",
        ),
        (
            f"{build_dir}/main_smoke " in rewritten,
            "placeholder '-o /build/main_smoke' (autorado pelo Containerfile) nao foi "
            "reescrito",
        ),
        (
            f"{build_dir}/_arch_ports_src/src/consumer.cpp" in rewritten,
            "placeholder do caminho de consumer.cpp (autorado pelo Containerfile) nao "
            "foi reescrito",
        ),
    ]
    ok = True
    for passed, why in checks:
        if not passed:
            print(f"selftest: REWRITE-PREFIX FALHOU ({why}): {rewritten!r}", file=sys.stderr)
            ok = False
    if ok:
        print(
            "selftest: REWRITE-PREFIX OK (caminho host-descoberto com '/build' no meio "
            f"sobrevive intocado; os quatro placeholders do Containerfile foram "
            f"reescritos): {rewritten!r}"
        )
    return ok


# LINK-PREFIX-RESIDUOS B1 (docs/plano-w7c.md secao 3.B2, D6; TODO.md):
# a ancora antiga (`(?<!\S)`, "precedido de espaco ou inicio") exigia
# ESPACO antes de "/build" - tres formas legitimas de placeholder que
# o Containerfile poderia crescer para usar (medido: hoje 100% das 747
# ocorrencias em tests/container/Containerfile sao precedidas de
# espaco, mas nada IMPEDE as tres formas abaixo de aparecer numa fatia
# futura) saiam INTACTAS: "--out=/build/x" (colado a "="), "'/build/x'"
# (colado a aspa), "-I/build/inc" (colado a uma flag de UMA letra sem
# espaco, sintaxe GCC valida). Se um caminho `/build` LITERAL e
# inexistente no hospedeiro colasse assim, o teste vermelho reprovaria
# pelo motivo ERRADO ("Arquivo ou diretorio inexistente" em vez de
# "undefined reference") - o MESMO mascaramento que LINK-PREFIX-
# SUBSTRING corrigiu, residual nestas tres formas (F1 do adendo de
# revalidacao). Ver o comentario junto de _BUILD_PREFIX_CANDIDATE_RE e
# _is_build_prefix_boundary() acima para a correcao medida ao texto do
# plano E a correcao da PRIMEIRA tentativa deste proprio conserto
# (B1b, revisao main de 24/09/2026): a regra real e' "opcao inteira
# colada (qualquer tamanho de nome) reescreve; continuacao de caminho
# (nem que seja UMA letra) nao reescreve".
def selftest_rewrite_build_prefix_recognizes_glued_forms():
    build_dir = "/tmp/real-build-dir"
    # (subcommand, forma esperada) - forma None significa "continua
    # intocado" (negativo). Os quatro ultimos negativos e os dois
    # ultimos positivos sao a estreia de B1b: medidos VERMELHOS contra
    # o codigo de B1 (`537166b`) antes deste commit.
    cases = [
        ("--out=/build/x", f"--out={build_dir}/x"),
        ("'/build/x'", f"'{build_dir}/x'"),
        ("-I/build/inc", f"-I{build_dir}/inc"),
        ("-isystem/build/inc", f"-isystem{build_dir}/inc"),
        ("-Wl,-rpath,/build/lib", f"-Wl,-rpath,{build_dir}/lib"),
        ("the configure/build step that follows", None),
        ("verify the staging/build/exec chain works", None),
        ("src/a/build/x", None),
        ("cd a/build && make", None),
        ("ls x/build", None),
        ("x-y/build", None),
        ("dir_1/build", None),
        # Tres casos que a mutacao (L-27, copia fora da arvore) achou
        # sem controle: sobreviviam trocando um `if` de dentro de
        # _is_build_prefix_boundary() por `if False` sem nenhum destes
        # doze casos acima notar.
        ("--sysroot/build", f"--sysroot{build_dir}"),  # opcao LONGA colada, sem separador
        ("-/build", None),  # dash solto, sem nome de opcao - nao e' flag
        ("value/build", None),  # palavra colada desde o INICIO da string, sem espaco/dash antes
        ("value/build x", None),  # idem, com sufixo - mata o mutante que usa indice negativo por engano
    ]
    ok = True
    for subcommand, expected in cases:
        rewritten = rewrite_build_prefix(subcommand, build_dir)
        wanted = subcommand if expected is None else expected
        if rewritten != wanted:
            print(
                f"selftest: GLUED-FORMS FALHOU ({subcommand!r} -> {rewritten!r}, esperava "
                f"{wanted!r})",
                file=sys.stderr,
            )
            ok = False
    if ok:
        print(
            f"selftest: GLUED-FORMS OK ({len(cases)} caso(s): opcao colada de nome curto e "
            f"longo reescreve; prosa e segmento de caminho de uma letra continuam intocados)"
        )
    return ok


def selftest_empty_containerfile_reproves(scratch):
    root = os.path.join(scratch, "empty")
    context_dir = os.path.join(root, "tests", "container")
    staged_dir = os.path.join(context_dir, "_arch_ports_src")
    os.makedirs(staged_dir, exist_ok=True)
    containerfile = (
        "FROM fedora:44 AS arch-ports-builder\n"
        "RUN dnf -y install gcc-c++\n"
        "\n"
        "FROM fedora:44\n"
        "RUN echo runtime-stage-never-compiles-anything\n"
    )
    build_dir = tempfile.mkdtemp(prefix="glintfx-fixture-link-selftest-build-empty-", dir=scratch)
    try:
        summary, errors = run_link_check(containerfile, context_dir, staged_dir, build_dir)
    finally:
        shutil.rmtree(build_dir, ignore_errors=True)
    if not errors:
        print("selftest: EMPTY FALHOU (estagio sem g++/gcc deveria ter reprovado)", file=sys.stderr)
        return False
    if summary["compile_total"] != 0 or not any("varredura vazia" in e for e in errors):
        print(f"selftest: EMPTY FALHOU (contagens/mensagem erradas): {summary} {errors}", file=sys.stderr)
        return False
    if summary["dnf_skipped"] != 1:
        print(f"selftest: EMPTY FALHOU (dnf deveria ter sido pulado, nao executado): {summary}", file=sys.stderr)
        return False
    print(f"selftest: EMPTY OK (estagio sem nenhuma compilacao pego, dnf pulado sem tentar rodar): {errors}")
    return True


# Controle POSITIVO adicional: um segundo alvo, no MESMO Containerfile,
# que falta o atomo - prova que o portao acumula TODAS as falhas, nao
# so a primeira (o defeito real mordeu 16 alvos ao mesmo tempo; um
# portao que parasse no primeiro nunca provaria o tamanho real do dano).
def _write_multi_fixture_sources(context_dir, staged_dir):
    """Escreve os fontes do cenario MULTI (atom/consumer staged, dois
    .cpp de contexto) - metade de _build_multi_fixture (teto de linhas
    GL-17)."""
    _write(os.path.join(staged_dir, "src", "atom.hpp"), "#pragma once\nint atom_value();\n")
    _write(os.path.join(staged_dir, "src", "atom.cpp"), '#include "atom.hpp"\nint atom_value() { return 42; }\n')
    _write(os.path.join(staged_dir, "src", "consumer.hpp"), "#pragma once\nint consumer_value();\n")
    _write(
        os.path.join(staged_dir, "src", "consumer.cpp"),
        '#include "consumer.hpp"\n#include "atom.hpp"\nint consumer_value() { return atom_value() + 1; }\n',
    )
    _write(
        os.path.join(context_dir, "first_smoke.cpp"),
        '#include "consumer.hpp"\nint main() { return consumer_value(); }\n',
    )
    _write(
        os.path.join(context_dir, "second_smoke.cpp"),
        '#include "consumer.hpp"\nint main() { return consumer_value() - 1; }\n',
    )


def _multi_fixture_containerfile_text(compiler):
    """O texto do Containerfile do cenario MULTI - metade de
    _build_multi_fixture (teto de linhas GL-17)."""
    # shlex.quote(): same reasoning as _build_base_fixture()'s own
    # comment beside its quoted_compiler - this token is host-discovered
    # and about to be embedded, unparsed, into text handed to `sh -c`.
    quoted_compiler = shlex.quote(compiler)
    return (
        "FROM fedora:44 AS arch-ports-builder\n"
        "COPY _arch_ports_src /build/_arch_ports_src\n"
        "COPY first_smoke.cpp /build/first_smoke.cpp\n"
        "COPY second_smoke.cpp /build/second_smoke.cpp\n"
        f"RUN {quoted_compiler} -std=c++23 -Wall -Wextra -Werror -I /build/_arch_ports_src/src \\\n"
        "        -o /build/first_smoke \\\n"
        "        /build/_arch_ports_src/src/consumer.cpp \\\n"
        "        /build/first_smoke.cpp \\\n"
        f"    && {quoted_compiler} -std=c++23 -Wall -Wextra -Werror -I /build/_arch_ports_src/src \\\n"
        "        -o /build/second_smoke \\\n"
        "        /build/_arch_ports_src/src/consumer.cpp \\\n"
        "        /build/second_smoke.cpp\n"
        "\n"
        "FROM fedora:44\n"
        "RUN echo runtime-stage-never-compiles-anything\n"
    )


def _build_multi_fixture(scratch, compiler):
    """Fabrica o Containerfile/contexto do cenario MULTI (dois alvos que
    faltam atom.cpp no link) - fatorado (GL-17) de selftest_accumulates_
    multiple_failures para ser reusado, sem duplicar, pela estreia de B2
    (compilador inexistente) em selftest_multi_reproves_when_compiler_
    missing() abaixo."""
    root = os.path.join(scratch, "multi")
    context_dir = os.path.join(root, "tests", "container")
    staged_dir = os.path.join(context_dir, "_arch_ports_src")
    _write_multi_fixture_sources(context_dir, staged_dir)
    containerfile = _multi_fixture_containerfile_text(compiler)
    return containerfile, context_dir, staged_dir


def _run_multi_case(scratch, compiler):
    containerfile, context_dir, staged_dir = _build_multi_fixture(scratch, compiler)
    build_dir = tempfile.mkdtemp(prefix="glintfx-fixture-link-selftest-build-multi-", dir=scratch)
    try:
        return run_link_check(containerfile, context_dir, staged_dir, build_dir)
    finally:
        shutil.rmtree(build_dir, ignore_errors=True)


def selftest_accumulates_multiple_failures(scratch, compiler):
    summary, _errors = _run_multi_case(scratch, compiler)
    if summary["compile_total"] != 2 or len(summary["failures"]) != 2:
        print(f"selftest: MULTI FALHOU (esperava 2 alvos e 2 falhas, veio {summary})", file=sys.stderr)
        return False
    if not any("first_smoke" in f["target"] for f in summary["failures"]):
        print(f"selftest: MULTI FALHOU (first_smoke nao citado nas falhas): {summary['failures']}", file=sys.stderr)
        return False
    if not any("second_smoke" in f["target"] for f in summary["failures"]):
        print(f"selftest: MULTI FALHOU (second_smoke nao citado nas falhas): {summary['failures']}", file=sys.stderr)
        return False
    # LINK-PREFIX-RESIDUOS B2 (TODO.md, docs/plano-w7c.md secao 3.B2):
    # ate aqui, MULTI so' conferia CONTAGEM e NOME do alvo - nunca o
    # MOTIVO da falha. A propria reproducao de LINK-PREFIX-SUBSTRING
    # mediu isto ao vivo: com o compilador descoberto sob um TMPDIR
    # colidente, os DOIS alvos falhavam por "compilador nao encontrado"
    # em vez de "undefined reference to atom_value()", e este controle
    # dizia OK do mesmo jeito - o mascaramento que este arquivo inteiro
    # existe para pegar, um nivel acima. Cada falha, individualmente
    # (nao o texto combinado - um alvo certo nao pode esconder o outro
    # errado), tem de citar "undefined reference".
    for failure in summary["failures"]:
        if "undefined reference" not in failure["stderr"]:
            print(
                f"selftest: MULTI FALHOU (falha de {failure['target']!r} nao cita 'undefined "
                f"reference' - motivo mascarado): {failure['stderr']!r}",
                file=sys.stderr,
            )
            return False
    print(f"selftest: MULTI OK (os DOIS alvos que faltam o atomo foram pegos, nenhum escondeu o outro, "
          f"os DOIS citam 'undefined reference')")
    return True


def selftest_multi_reproves_when_compiler_missing(scratch):
    """B2, controle de estreia (docs/plano-w7c.md secao 3.B2, TODO.md
    LINK-PREFIX-RESIDUOS): MESMO cenario MULTI (via _run_multi_case,
    reusado), com um compilador cujo CAMINHO nunca existe - basename
    'g++' reconhecido por is_compile_line(), mas o binario nao existe
    ('sh: .../g++: Arquivo ou diretorio inexistente', NUNCA 'undefined
    reference'). Medido ao vivo contra o codigo de ANTES desta fatia
    (copia fora da arvore, blob de e5fe067): selftest_accumulates_
    multiple_failures() dizia OK mesmo assim - so' conferia contagem e
    nome do alvo, nunca o motivo. Depois do conserto (checagem de
    'undefined reference' POR falha), a MESMA chamada tem de reprovar."""
    ok = selftest_accumulates_multiple_failures(scratch, "/definitely/does/not/exist/g++")
    if ok:
        print(
            "selftest: MULTI-ESTREIA FALHOU (compilador inexistente ainda passou como OK - o "
            "mascaramento voltou)",
            file=sys.stderr,
        )
        return False
    print("selftest: MULTI-ESTREIA OK (compilador inexistente reprova, motivo mascarado detectado)")
    return True


# CONTAINER-LEAK-COUNTER S2 (/var/tmp/glintfx-plan/leak-counter.md sec.
# 5): the real Containerfile now compiles TWO extra context-local .cpp
# files straight into all 18 fixtures (alloc_counter_classify.cpp,
# alloc_counter_hook.cpp) - a SHAPE this portao never exercised before:
# a g++ line naming MULTIPLE plain COPY'd .cpp files (not staged under
# _arch_ports_src) that reach a SIBLING header (alloc_counter_classify.
# hpp) purely through the C++ preprocessor's own quote-include rule
# ("first search the including file's own directory" - C++ standard,
# [cpp.include]) - WITH NO `-I /build` FLAG ANYWHERE on those 18 lines
# (see the Containerfile's own comment beside the three new COPY lines).
# _build_base_fixture()'s existing main_smoke.cpp never tested this: it
# reaches consumer.hpp through `-I /build/_arch_ports_src/src`, an
# explicit search path, never same-directory quote resolution alone.
def _build_gancho_style_fixture(scratch, label, include_header_copy, compiler):
    root = os.path.join(scratch, label)
    context_dir = os.path.join(root, "tests", "container")
    staged_dir = os.path.join(context_dir, "_arch_ports_src")

    # helper.hpp/helper_impl.cpp mirror alloc_counter_classify.hpp/.cpp
    # (S1); gancho_like.cpp mirrors alloc_counter_hook.cpp (S2) - a
    # SECOND, SEPARATE context-local .cpp that also quote-includes the
    # same sibling header, with no header of its own.
    _write(os.path.join(context_dir, "helper.hpp"), "#pragma once\nint helper_value();\n")
    _write(
        os.path.join(context_dir, "helper_impl.cpp"),
        '#include "helper.hpp"\nint helper_value() { return 7; }\n',
    )
    _write(
        os.path.join(context_dir, "gancho_like.cpp"),
        '#include "helper.hpp"\n#include <cstdio>\n'
        'int main() { std::printf("%d\\n", helper_value()); return 0; }\n',
    )

    header_copy_line = "COPY helper.hpp /build/helper.hpp\n" if include_header_copy else ""
    quoted_compiler = shlex.quote(compiler)

    containerfile = (
        "FROM fedora:44 AS arch-ports-builder\n"
        "RUN dnf -y install gcc-c++ \\\n"
        "    && dnf clean all\n"
        + header_copy_line
        + "COPY helper_impl.cpp /build/helper_impl.cpp\n"
        "COPY gancho_like.cpp /build/gancho_like.cpp\n"
        # NO "-I /build" anywhere below, on purpose - see this function's
        # own comment above: quote-include alone must resolve helper.hpp,
        # exactly like the real Containerfile's 18 lines do today.
        f"RUN {quoted_compiler} -std=c++23 -O2 -Wall -Wextra -Werror \\\n"
        "        -o /build/gancho_like_smoke \\\n"
        "        /build/helper_impl.cpp \\\n"
        "        /build/gancho_like.cpp\n"
        "\n"
        "FROM fedora:44\n"
        "RUN echo runtime-stage-never-compiles-anything\n"
    )

    return context_dir, staged_dir, containerfile


def selftest_gancho_sibling_header_resolves(scratch, compiler):
    context_dir, staged_dir, containerfile = _build_gancho_style_fixture(
        scratch, "gancho-header-ok", include_header_copy=True, compiler=compiler
    )
    build_dir = tempfile.mkdtemp(prefix="glintfx-fixture-link-selftest-build-gancho-ok-", dir=scratch)
    try:
        summary, errors = run_link_check(containerfile, context_dir, staged_dir, build_dir)
    finally:
        shutil.rmtree(build_dir, ignore_errors=True)
    if errors:
        print(f"selftest: GANCHO-HEADER FALHOU (esperava zero erros, veio {errors})", file=sys.stderr)
        return False
    if summary["compile_total"] != 1 or summary["compile_ok"] != 1:
        print(f"selftest: GANCHO-HEADER FALHOU (contagens inesperadas: {summary})", file=sys.stderr)
        return False
    print(
        "selftest: GANCHO-HEADER OK (dois .cpp COPY'd separados resolvem um header irmao so por "
        f"quote-include, sem nenhum -I: {summary})"
    )
    return True


# VERMELHO da mesma fixture: omitir a COPY do header (a mesma classe de
# esquecimento que deixaria alloc_counter_hook.cpp sem alloc_counter_
# classify.hpp no /build real) tem que reprovar pelo erro real do
# compilador, nunca passar em silencio.
def selftest_gancho_sibling_header_missing_copy_reproves(scratch, compiler):
    context_dir, staged_dir, containerfile = _build_gancho_style_fixture(
        scratch, "gancho-header-missing", include_header_copy=False, compiler=compiler
    )
    build_dir = tempfile.mkdtemp(prefix="glintfx-fixture-link-selftest-build-gancho-missing-", dir=scratch)
    try:
        summary, errors = run_link_check(containerfile, context_dir, staged_dir, build_dir)
    finally:
        shutil.rmtree(build_dir, ignore_errors=True)
    if not errors:
        print(
            "selftest: GANCHO-HEADER-VERMELHO FALHOU (header.hpp ausente da COPY deveria ter reprovado)",
            file=sys.stderr,
        )
        return False
    if summary["compile_ok"] != 0 or len(summary["failures"]) != 1:
        print(f"selftest: GANCHO-HEADER-VERMELHO FALHOU (contagens erradas): {summary}", file=sys.stderr)
        return False
    failure_text = "\n".join(errors)
    if "helper.hpp" not in failure_text:
        print(f"selftest: GANCHO-HEADER-VERMELHO FALHOU (nao cita o header ausente): {errors}", file=sys.stderr)
        return False
    print(f"selftest: GANCHO-HEADER-VERMELHO OK (header irmao ausente pego pelo cc1plus real): {errors}")
    return True


# R2D-BATCH B5: which g++ invocations count as LINKED AGAINST THE INSTALLED LIBRARY (`$(pkg-config ... glintfx)`).
# Pure text, no compiler: the positive shape, and two shapes that must NOT count (a pkg-config for another
# package, and a plain source-list g++).
def selftest_lib_linked_classification():
    yes = (
        "g++ -std=c++23 -o /build/x /build/x.cpp "
        "$(pkg-config --with-path=/build/lib-prefix/lib64/pkgconfig --static --cflags --libs glintfx)"
    )
    other_package = "g++ -std=c++23 -o /build/x /build/x.cpp $(pkg-config --cflags --libs wayland-client)"
    source_list = "g++ -std=c++23 -o /build/x /build/x.cpp /build/_arch_ports_src/src/core/err.cpp"
    ok = is_lib_linked_compile(yes) and not is_lib_linked_compile(other_package) and not is_lib_linked_compile(source_list)
    print(f"selftest: LIB-LIGADA {'OK' if ok else 'FALHOU'} (pkg-config glintfx conta; outro pacote e lista de fontes nao contam)")
    return ok


# R2D-BATCH B5: a `cmake` subcommand of the stage is EXECUTED (never skipped) and a failure of it reproves,
# naming cmake. Needs cmake on the host: without it the control is skipped, declared and counted.
def selftest_cmake_failure_reproves(scratch):
    if shutil.which("cmake") is None:
        return None
    root = os.path.join(scratch, "cmake-fail")
    context_dir = os.path.join(root, "tests", "container")
    staged_dir = os.path.join(context_dir, "_arch_ports_src")
    os.makedirs(staged_dir, exist_ok=True)
    containerfile = (
        "FROM fedora:44 AS arch-ports-builder\n"
        "RUN cmake -S /build/nao_existe -B /build/lib-build\n"
        "\n"
        "FROM fedora:44\n"
    )
    build_dir = tempfile.mkdtemp(prefix="glintfx-fixture-link-selftest-build-cmake-", dir=scratch)
    try:
        summary, _errors = run_link_check(containerfile, context_dir, staged_dir, build_dir)
    finally:
        shutil.rmtree(build_dir, ignore_errors=True)
    named = [f for f in summary["failures"] if f["target"] == "cmake"]
    ok = summary["cmake_run"] == 1 and len(named) == 1
    print(f"selftest: CMAKE-EXECUTADO {'OK' if ok else 'FALHOU'} (o cmake do estagio e executado e a falha reprova citando cmake): {summary['cmake_run']} executado(s), {len(named)} falha(s) nomeada(s)")
    return ok


def _selftest_report_and_exit(named_results):
    ran = [ok for _name, ok in named_results if ok is not None]
    skipped = [name for name, ok in named_results if ok is None]
    print(
        f"{SCRIPT_NAME} --selftest: controles executados: {len(ran)}/{len(named_results)} | "
        f"pulados (sem compilador): {len(skipped)} ({', '.join(skipped) if skipped else 'nenhum'})"
    )

    if not named_results or not all(ran):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    if not ran:
        # Nenhum controle rodou: so' entao o autoteste inteiro se declara pulado.
        sys.exit(GATE_SKIP_RETURN_CODE)
    # Mistura: passa, e os pulados ficam nomeados (SELFTEST-PULO-ENGOLE-VERDE).
    pulados_txt = f"; pulados declarados (nao rodaram, nomeados acima): {', '.join(skipped)}" if skipped else ""
    print(f"{SCRIPT_NAME} --selftest: os {len(ran)} controles OK{pulados_txt}")


# SELFTEST-PULO-ENGOLE-VERDE (GL-40): the report rule is itself a control.
# It runs the real _selftest_report_and_exit on three synthetic tables and
# checks the exit code of each shape: a mix of passed and skipped must NOT
# exit (the skipped ones are named), all skipped must exit with
# GATE_SKIP_RETURN_CODE, and a failure must exit 1. Output is captured so the
# synthetic report does not leak into the real summary.
def _report_exit_of(table):
    captured = io.StringIO()
    try:
        with contextlib.redirect_stdout(captured), contextlib.redirect_stderr(captured):
            _selftest_report_and_exit(table)
    except SystemExit as exit_request:
        return exit_request.code, captured.getvalue()
    return None, captured.getvalue()


def selftest_report_rule():
    mixed_code, mixed_text = _report_exit_of([("passa", True), ("pulado", None)])
    all_skipped_code, _ = _report_exit_of([("pulado-a", None), ("pulado-b", None)])
    failed_code, _ = _report_exit_of([("passa", True), ("reprova", False)])
    ok = True
    if mixed_code is not None or "pulados (sem compilador): 1 (pulado)" not in mixed_text:
        print(f"{SCRIPT_NAME} --selftest: FALHOU - relatorio: mistura de passou e pulado saiu com {mixed_code!r} (esperava passar e nomear o pulado)", file=sys.stderr)
        ok = False
    if all_skipped_code != GATE_SKIP_RETURN_CODE:
        print(f"{SCRIPT_NAME} --selftest: FALHOU - relatorio: todos pulados saiu com {all_skipped_code!r} (esperava {GATE_SKIP_RETURN_CODE})", file=sys.stderr)
        ok = False
    if failed_code != 1:
        print(f"{SCRIPT_NAME} --selftest: FALHOU - relatorio: reprovacao saiu com {failed_code!r} (esperava 1)", file=sys.stderr)
        ok = False
    return ok


# --- multi-stage DAG controls (GL-40: the walk must link every fixture of every stage it reaches) ---

_DAG_ATOM_HPP = "#pragma once\nint atom_layer_value();\n"
_DAG_ATOM_CPP = '#include "atom_layer.hpp"\nint atom_layer_value() { return 41; }\n'
_DAG_FIXTURE_CPP = '#include "atom_layer.hpp"\nint main() { return atom_layer_value() == 41 ? 0 : 1; }\n'
_DAG_MAIN_CPP = "int main() { return 0; }\n"


# A synthetic DAG shaped like the real builder: a base stage holding the atom, two fixture stages (alpha and beta, each
# with its own g++ line), and the collector, which COPY --from both fixture binaries and links its own smoke main. Each
# flag changes ONE edge of the walk, so each control proves one edge: the FROM inheritance, the atom on beta's link
# line, the COPY --from into the collector.
def _build_dag_fixture(scratch, label, compiler, alpha_from_base=True, beta_links_atom=True,
                       beta_from_base=True, collector_collects_beta=True):
    root = os.path.join(scratch, label)
    context_dir = os.path.join(root, "tests", "container")
    staged_dir = os.path.join(context_dir, "_arch_ports_src")
    _write(os.path.join(context_dir, "atom_layer.hpp"), _DAG_ATOM_HPP)
    _write(os.path.join(context_dir, "atom_layer.cpp"), _DAG_ATOM_CPP)
    _write(os.path.join(context_dir, "fixture_alpha.cpp"), _DAG_FIXTURE_CPP)
    _write(os.path.join(context_dir, "fixture_beta.cpp"), _DAG_FIXTURE_CPP)
    _write(os.path.join(context_dir, "main_smoke.cpp"), _DAG_MAIN_CPP)
    quoted = shlex.quote(compiler)
    beta_atom = " /build/atom_layer.cpp" if beta_links_atom else ""
    lines = [
        "FROM fedora:44 AS f-base",
        "COPY atom_layer.hpp /build/atom_layer.hpp",
        "COPY atom_layer.cpp /build/atom_layer.cpp",
        f"FROM {'f-base' if alpha_from_base else 'fedora:44'} AS f-alpha",
        "COPY fixture_alpha.cpp /build/fixture_alpha.cpp",
        f"RUN {quoted} -std=c++23 -O2 -I /build -o /build/fx_alpha /build/fixture_alpha.cpp /build/atom_layer.cpp",
        f"FROM {'f-base' if beta_from_base else 'fedora:44'} AS f-beta",
        "COPY fixture_beta.cpp /build/fixture_beta.cpp",
        f"RUN {quoted} -std=c++23 -O2 -I /build -o /build/fx_beta /build/fixture_beta.cpp{beta_atom}",
        "FROM fedora:44 AS arch-ports-builder",
        "COPY main_smoke.cpp /build/main_smoke.cpp",
        "COPY --from=f-alpha /build/fx_alpha /build/fx_alpha",
    ]
    if collector_collects_beta:
        lines.append("COPY --from=f-beta /build/fx_beta /build/fx_beta")
    lines += [
        f"RUN {quoted} -std=c++23 -O2 -o /build/main_smoke /build/main_smoke.cpp"
        " && test -x /build/fx_alpha && test -x /build/fx_beta",
        "FROM fedora:44",
        "RUN echo runtime-stage-never-compiles-anything",
    ]
    return context_dir, staged_dir, "\n".join(lines) + "\n"


def _run_dag_case(scratch, label, compiler, **flags):
    context_dir, staged_dir, containerfile = _build_dag_fixture(scratch, label, compiler, **flags)
    build_dir = tempfile.mkdtemp(prefix=f"glintfx-fixture-link-selftest-dag-{label}-", dir=scratch)
    try:
        return run_link_check(containerfile, context_dir, staged_dir, build_dir)
    finally:
        shutil.rmtree(build_dir, ignore_errors=True)


# Pure text, no compiler: the plan's own shapes - a cycle is reproved, an external COPY --from=lock is ignored as before,
# a stage-name COPY --from with more than one source is reproved, and a Containerfile with no named stage is reproved.
def selftest_dag_plan_shapes():
    cycle = "FROM x AS a\nCOPY --from=b /build/p /build/p\nFROM x AS b\nCOPY --from=a /build/q /build/q\n"
    _o1, _x1, errors_cycle = plan_stage_walk(parse_stages(cycle))
    lock = "FROM x AS arch-ports-builder\nCOPY --from=lock a b c /fedora-lock/\nFROM x\nRUN echo r\n"
    order_lock, _x2, errors_lock = plan_stage_walk(parse_stages(lock))
    multi = ("FROM x AS s\nRUN echo s\nFROM x AS arch-ports-builder\n"
             "COPY --from=s /build/a /build/b /build/c\n")
    _o3, _x3, errors_multi = plan_stage_walk(parse_stages(multi))
    unnamed = "FROM x\nRUN echo r\n"
    _o4, _x4, errors_unnamed = plan_stage_walk(parse_stages(unnamed))
    ok = (
        any("ciclo" in e for e in errors_cycle)
        and order_lock == ["arch-ports-builder"] and not errors_lock
        and any("forma nao suportada" in e for e in errors_multi)
        and any("nenhum estagio" in e for e in errors_unnamed)
    )
    if not ok:
        print(
            f"selftest: DAG-PLANO FALHOU (cycle={errors_cycle} lock={order_lock}/{errors_lock} "
            f"multi={errors_multi} unnamed={errors_unnamed})",
            file=sys.stderr,
        )
        return False
    print("selftest: DAG-PLANO OK (ciclo, COPY --from=lock externo, COPY --from de estagio multi-origem e sem estagio)")
    return True


# Positive control: every fixture of every reached stage links, and the walk runs the four stages in dependency order.
def selftest_dag_intact_links_every_stage(scratch, compiler):
    summary, errors = _run_dag_case(scratch, "dag-intacto", compiler)
    expected_order = ["f-base", "f-alpha", "f-beta", "arch-ports-builder"]
    if errors or summary["compile_total"] != 3 or summary["compile_ok"] != 3 or summary["copy_from"] != 2 \
            or summary["stages"] != expected_order or summary["out_of_target"]:
        print(f"selftest: DAG-INTACTO FALHOU (erros={errors} resumo={summary})", file=sys.stderr)
        return False
    print(f"selftest: DAG-INTACTO OK (3 g++ ligados em {len(expected_order)} estagios, 2 COPY --from): {expected_order}")
    return True


# Mutant: beta's link line drops the atom. The inherited atom_layer.cpp is on disk in beta's own filesystem, but the
# command never names it - a real undefined-reference at the beta stage. The collector that copies beta is skipped.
def selftest_dag_child_fixture_unlinked_reproves(scratch, compiler):
    summary, errors = _run_dag_case(scratch, "dag-filho-sem-atom", compiler, beta_links_atom=False)
    text = "\n".join(errors)
    if not errors or "/build/fx_beta" not in text or "undefined reference" not in text \
            or f"estagio {TARGET_STAGE} nao executado" not in text or summary["compile_total"] != 2 \
            or summary["compile_ok"] != 1:
        print(f"selftest: DAG-FILHO-SEM-ATOM FALHOU (erros={errors} resumo={summary})", file=sys.stderr)
        return False
    print("selftest: DAG-FILHO-SEM-ATOM OK (fixture de estagio filho sem o atom reprova pelo ld real)")
    return True


# Mutant: the collector stops copying beta. beta is not reached, yet it holds a g++ line - the real build would never link
# it either, so the gate reproves instead of passing with one fixture less.
def selftest_dag_unreached_child_reproves(scratch, compiler):
    summary, errors = _run_dag_case(scratch, "dag-filho-nao-coletado", compiler, collector_collects_beta=False)
    text = "\n".join(errors)
    if not errors or summary["out_of_target"] != ["f-beta"] or "f-beta" not in text \
            or "nunca seria ligado" not in text or summary["compile_total"] != 2:
        print(f"selftest: DAG-FILHO-NAO-COLETADO FALHOU (erros={errors} resumo={summary})", file=sys.stderr)
        return False
    print("selftest: DAG-FILHO-NAO-COLETADO OK (estagio com g++ fora do alvo reprova, nunca some em silencio)")
    return True


# Mutant: alpha is FROM the external image instead of the base stage. The FROM inheritance is then what the atom needs,
# and it is gone - alpha's own compile must fail, and the collector is skipped.
def selftest_dag_base_not_inherited_reproves(scratch, compiler):
    summary, errors = _run_dag_case(scratch, "dag-base-nao-herdada", compiler, alpha_from_base=False)
    text = "\n".join(errors)
    if not errors or "/build/fx_alpha" not in text or f"estagio {TARGET_STAGE} nao executado" not in text:
        print(f"selftest: DAG-BASE-NAO-HERDADA FALHOU (erros={errors} resumo={summary})", file=sys.stderr)
        return False
    print("selftest: DAG-BASE-NAO-HERDADA OK (FROM que nao herda o estagio base reprova o alpha)")
    return True


# Windows (PR #161, job "Windows - Debug", Test #459): DAG-INTACTO failed with "cita /build/fx_alpha, que nao
# existe" and "test -x /build/fx_alpha" while the compile count was 3/3. MinGW g++ writes `-o /build/fx_alpha` as
# `fx_alpha.exe`, and the existence checks looked for the name without `.exe`. This control reproduces that naming
# on Linux with a fake g++ (a script in TMPDIR, basename `g++`) that turns every `-o <x>` into `-o <x>.exe` before
# calling the real compiler. With the rule on, the whole DAG must link; an artifact that no stage ever wrote must
# still be rejected (DAG-EXE-AUSENTE).
def _write_exe_suffix_compiler(scratch, real_compiler):
    fake_dir = os.path.join(scratch, "mingw-like-bin")
    fake = os.path.join(fake_dir, "g++")
    _write(
        fake,
        f"#!{sys.executable}\n"
        "import subprocess, sys\n"
        "args = sys.argv[1:]\n"
        "for i, arg in enumerate(args[:-1]):\n"
        "    if arg == '-o':\n"
        "        args[i + 1] += '.exe'\n"
        f"sys.exit(subprocess.run([{real_compiler!r}] + args).returncode)\n",
    )
    os.chmod(fake, 0o755)
    return fake


def selftest_dag_exe_suffix_links_like_mingw(scratch, compiler):
    global _EXE_SUFFIX_ARTIFACTS
    fake = _write_exe_suffix_compiler(scratch, compiler)
    saved = _EXE_SUFFIX_ARTIFACTS
    _EXE_SUFFIX_ARTIFACTS = True
    try:
        summary, errors = _run_dag_case(scratch, "dag-exe-sufixo", fake)
    finally:
        _EXE_SUFFIX_ARTIFACTS = saved
    expected_order = ["f-base", "f-alpha", "f-beta", "arch-ports-builder"]
    if errors or summary["compile_total"] != 3 or summary["compile_ok"] != 3 or summary["copy_from"] != 2 \
            or summary["stages"] != expected_order or summary["out_of_target"]:
        print(f"selftest: DAG-EXE-SUFIXO FALHOU (erros={errors} resumo={summary})", file=sys.stderr)
        return False
    # The DAG case above copies each artifact under its cited name, so its `test -x` passes from the copy alone.
    # This solo case builds and tests /build/solo in ONE stage with no COPY: only the test -x rule can pass it.
    context_dir = os.path.join(scratch, "dag-exe-solo", "tests", "container")
    staged_dir = os.path.join(context_dir, "_arch_ports_src")
    _write(os.path.join(context_dir, "main_smoke.cpp"), _DAG_MAIN_CPP)
    containerfile = (
        "FROM fedora:44 AS arch-ports-builder\n"
        "COPY main_smoke.cpp /build/main_smoke.cpp\n"
        f"RUN {shlex.quote(fake)} -std=c++23 -O2 -o /build/solo /build/main_smoke.cpp && test -x /build/solo\n"
    )
    build_dir = tempfile.mkdtemp(prefix="glintfx-fixture-link-selftest-dag-exe-solo-", dir=scratch)
    _EXE_SUFFIX_ARTIFACTS = True
    try:
        solo_summary, solo_errors = run_link_check(containerfile, context_dir, staged_dir, build_dir)
    finally:
        _EXE_SUFFIX_ARTIFACTS = saved
        shutil.rmtree(build_dir, ignore_errors=True)
    if solo_errors or solo_summary["compile_ok"] != 1:
        print(f"selftest: DAG-EXE-SUFIXO FALHOU (caso solo, test -x sem copia: erros={solo_errors} resumo={solo_summary})",
              file=sys.stderr)
        return False
    print("selftest: DAG-EXE-SUFIXO OK (g++ que grava <saida>.exe: COPY --from e test -x acham o artefato pelo sufixo)")
    return True


# Mutant-proof control for the same rule: an artifact that no stage ever wrote must still be rejected with the
# .exe rule ON. Accepting "<x>.exe" without checking that it exists turns this control red.
def selftest_exe_suffix_rule_keeps_missing_artifact_red(scratch, compiler):
    global _EXE_SUFFIX_ARTIFACTS
    containerfile = (
        "FROM fedora:44 AS f-alpha\n"
        "RUN echo estagio-sem-artefato\n"
        "FROM fedora:44 AS arch-ports-builder\n"
        "COPY --from=f-alpha /build/fx_ausente /build/fx_ausente\n"
        "FROM fedora:44\n"
        "RUN echo runtime-stage-never-compiles-anything\n"
    )
    root = os.path.join(scratch, "dag-exe-ausente")
    context_dir = os.path.join(root, "tests", "container")
    staged_dir = os.path.join(context_dir, "_arch_ports_src")
    os.makedirs(staged_dir, exist_ok=True)
    build_dir = tempfile.mkdtemp(prefix="glintfx-fixture-link-selftest-dag-exe-ausente-", dir=scratch)
    saved = _EXE_SUFFIX_ARTIFACTS
    _EXE_SUFFIX_ARTIFACTS = True
    try:
        _summary, errors = run_link_check(containerfile, context_dir, staged_dir, build_dir)
    except OSError as exc:
        errors = [f"excecao em vez de reprovacao limpa: {exc}"]
    finally:
        _EXE_SUFFIX_ARTIFACTS = saved
        shutil.rmtree(build_dir, ignore_errors=True)
    text = "\n".join(errors)
    if "fx_ausente" not in text or "nao existe no estagio f-alpha" not in text:
        print(f"selftest: DAG-EXE-AUSENTE FALHOU (artefato inexistente nao reprovou: {errors})", file=sys.stderr)
        return False
    print("selftest: DAG-EXE-AUSENTE OK (artefato que nunca foi gerado continua reprovando com a regra do .exe ligada)")
    return True


# DAG-EXE-TESTX-AUSENTE (PR #161, mutant alive): with the .exe rule ON, a `test -x /build/<x>` whose artifact no
# stage ever wrote (neither `x` nor `x.exe`) must reprove through the test -x branch, with the fixed message text
# "nem com .exe". No stage here has a COPY and no compiler runs, so only that branch can make this case pass or
# fail. The expected text is the message literal, not resolve_artifact()'s answer, so a resolver that answers
# wrong cannot keep its own control green.
def selftest_exe_suffix_testx_missing_artifact_reproves(scratch):
    global _EXE_SUFFIX_ARTIFACTS
    containerfile = (
        "FROM fedora:44 AS arch-ports-builder\n"
        "RUN test -x /build/ausente\n"
    )
    root = os.path.join(scratch, "dag-exe-testx-ausente")
    context_dir = os.path.join(root, "tests", "container")
    staged_dir = os.path.join(context_dir, "_arch_ports_src")
    os.makedirs(staged_dir, exist_ok=True)
    build_dir = tempfile.mkdtemp(prefix="glintfx-fixture-link-selftest-dag-exe-testx-ausente-", dir=scratch)
    saved = _EXE_SUFFIX_ARTIFACTS
    _EXE_SUFFIX_ARTIFACTS = True
    try:
        _summary, errors = run_link_check(containerfile, context_dir, staged_dir, build_dir)
    except OSError as exc:
        errors = [f"excecao em vez de reprovacao limpa: {exc}"]
    finally:
        _EXE_SUFFIX_ARTIFACTS = saved
        shutil.rmtree(build_dir, ignore_errors=True)
    text = "\n".join(errors)
    if "/build/ausente" not in text or "nem com .exe" not in text:
        print(f"selftest: DAG-EXE-TESTX-AUSENTE FALHOU (test -x de artefato inexistente nao reprovou com 'nem com .exe': {errors})", file=sys.stderr)
        return False
    print("selftest: DAG-EXE-TESTX-AUSENTE OK (test -x sem artefato, com a regra do .exe ligada, reprova citando 'nem com .exe')")
    return True


# AGREGADOR-SE-JULGA (GL-40, revisor independente, mutante A2): the process exit must not rest only on the aggregator
# that prints the verdict. selftest_verdict() is a pure rule over the named results, and _finish_selftest() applies it
# BEFORE the aggregator, so a failed control reproves the process even if the aggregator's own branch is broken.
def selftest_verdict(named_results):
    if not named_results:
        return False
    return all(ok for _name, ok in named_results if ok is not None)


def _finish_selftest(named_results):
    if not selftest_verdict(named_results):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (veredito puro: lista vazia ou controle reprovado)", file=sys.stderr)
        sys.exit(1)
    _selftest_report_and_exit(named_results)


def selftest_aggregator_verdict_and_process_rc():
    literal_ok = (
        selftest_verdict([]) is False
        and selftest_verdict([("falho", False)]) is False
        and selftest_verdict([("passa-a", True), ("passa-b", True)]) is True
    )
    probe = (
        "import importlib.util, sys\n"
        "spec = importlib.util.spec_from_file_location('check_container_fixture_link_probe', sys.argv[1])\n"
        "mod = importlib.util.module_from_spec(spec)\n"
        "spec.loader.exec_module(mod)\n"
        "mod._finish_selftest([('forcado-falho', False)])\n"
    )
    proc = subprocess.run(
        [sys.executable, "-c", probe, os.path.abspath(__file__)], capture_output=True, text=True
    )
    rc_ok = proc.returncode == 1 and "FALHOU" in proc.stderr
    ok = literal_ok and rc_ok
    print(
        f"selftest: AGREGADOR-PROCESSO {'OK' if ok else 'FALHOU'} (veredito puro: vazio, falho e todos-ok "
        f"{'batem' if literal_ok else 'NAO batem'}; processo com controle falho injetado saiu com rc={proc.returncode}, "
        f"esperado 1)"
    )
    return ok


# VEREDITO-REAL (GL-40, revisor independente, mutante A1): the verdict of real_main() - the path --exec uses - must
# reprove a Containerfile whose link really misses an object. The fixture is the same missing-atom shape the other
# controls use, but it runs through real_main itself, so `if errors:` in real_main is what decides the exit code.
def selftest_real_verdict_reproves_broken_link(scratch):
    if shutil.which("g++") is None:
        return None
    root, context_dir, staged_dir, containerfile = _build_base_fixture(
        scratch, "veredito-real", include_atom_in_link=False, compiler="g++"
    )
    containerfile_path = os.path.join(context_dir, "Containerfile")
    _write(containerfile_path, containerfile)
    captured = io.StringIO()
    code = 0
    try:
        with contextlib.redirect_stdout(captured), contextlib.redirect_stderr(captured):
            real_main([containerfile_path, context_dir, staged_dir, root])
    except SystemExit as exit_request:
        code = exit_request.code
    if code == GATE_SKIP_RETURN_CODE:
        print("selftest: VEREDITO-REAL PULADO (real_main declarou pulo por pacote ou ferramenta do host ausente, GL-14)")
        return None
    text = captured.getvalue()
    ok = code == 1 and "REPROVADO" in text and "atom_value" in text
    if not ok:
        print(f"selftest: VEREDITO-REAL FALHOU (link quebrado no caminho real saiu com {code!r}, esperava 1 com REPROVADO): {text}", file=sys.stderr)
        return False
    print("selftest: VEREDITO-REAL OK (real_main reprova o link que falta o atomo: rc 1 e REPROVADO)")
    return True


# Controls that need a GNU-compatible compiler: without one, each is declared skipped (named and counted).
# DAG-EXE-TESTX-AUSENTE is not listed: it uses no compiler and always runs.
_SELFTEST_COMPILER_CONTROLS = (
    "positive", "sanitize-token", "missing-atom", "multi", "multi-estreia", "gancho-header",
    "gancho-header-vermelho", "fedora-lock", "copy-fora-de-build", "fedora-lock-outro",
    "dag-intacto", "dag-filho-sem-atom", "dag-filho-nao-coletado", "dag-base-nao-herdada",
    "dag-exe-sufixo", "dag-exe-ausente", "veredito-real",
)


# CONTAINER-BUILD-PER-FIXTURE-LAYERS (slice 2): text-only controls for the layer rule, no compiler needed. The
# positive shape is one output per RUN; the mutant joins two fixtures in one RUN with && (the collapse this rule
# exists to catch) and must reprove.
_LAYER_STAGE_HEAD = "FROM fedora:44 AS arch-ports-builder\n"
_LAYER_OK = _LAYER_STAGE_HEAD + (
    "COPY a.cpp /build/a.cpp\n"
    "RUN g++ -o /build/alpha /build/a.cpp\n"
    "COPY b.cpp /build/b.cpp\n"
    "RUN g++ -o /build/beta /build/b.cpp\n"
    "FROM fedora:44\n"
)
_LAYER_COLLAPSED = _LAYER_STAGE_HEAD + (
    "COPY a.cpp /build/a.cpp\n"
    "COPY b.cpp /build/b.cpp\n"
    "RUN g++ -o /build/alpha /build/a.cpp \\\n"
    "    && g++ -o /build/beta /build/b.cpp\n"
    "FROM fedora:44\n"
)


def selftest_layer_shape_rule():
    ok_errors = layer_shape_errors(_LAYER_OK)
    collapsed_errors = layer_shape_errors(_LAYER_COLLAPSED)
    empty_errors = layer_shape_errors(_LAYER_STAGE_HEAD + "FROM fedora:44\n")
    ok = (not ok_errors) and bool(collapsed_errors) and bool(empty_errors)
    print(
        f"selftest: CAMADAS-FORMA {'OK' if ok else 'FALHOU'} (uma saida por RUN passa; "
        f"RUN com duas saidas reprova: {len(collapsed_errors)} erro(s); estagio sem compilacao reprova)"
    )
    return ok


def _real_containerfile_text():
    here = os.path.dirname(os.path.abspath(__file__))
    with open(os.path.join(here, "..", "container", "Containerfile"), encoding="utf-8") as handle:
        return handle.read()


_LAYER_COMMENT_JOINED = _LAYER_STAGE_HEAD + (
    "COPY a.cpp /build/a.cpp\n"
    "COPY b.cpp /build/b.cpp\n"
    "RUN g++ -o /build/alpha /build/a.cpp \\\n"
    "    # comment inside the continuation\n"
    "\n"
    "    && g++ -o /build/beta /build/b.cpp\n"
    "FROM fedora:44\n"
)
_WINDOW_COPY_LINE = "COPY window_smoke.cpp /build/window_smoke.cpp"
_WINDOW_COPY_ERROR = (
    f"alvo window_smoke: fonte /build/window_smoke.cpp sem COPY anterior no estagio {TARGET_STAGE} "
    "(nem RUN anterior que o gere)"
)


def selftest_layer_comment_continuation():
    errors = layer_shape_errors(_LAYER_COMMENT_JOINED)
    expected = "RUN com 2 saidas de compilacao (/build/alpha, /build/beta)"
    ok = len(errors) == 1 and expected in errors[0]
    print(
        f"selftest: CAMADAS-COMENTARIO {'OK' if ok else 'FALHOU'} (comentario e linha vazia dentro da continuacao "
        f"nao quebram o RUN: duas saidas num RUN reprovam; esperado {expected!r}, veio {errors})"
    )
    return ok


def selftest_copy_removed_reproves():
    text = _real_containerfile_text()
    if text.count(_WINDOW_COPY_LINE + "\n") != 1:
        print("selftest: COPIA-REMOVIDA FALHOU (linha COPY de window_smoke nao achada no Containerfile real)")
        return False
    mutant = text.replace(_WINDOW_COPY_LINE + "\n", "", 1)
    errors = layer_shape_errors(mutant)
    ok = _WINDOW_COPY_ERROR in errors
    print(
        f"selftest: COPIA-REMOVIDA {'OK' if ok else 'FALHOU'} (COPY de window_smoke removido reprova citando o alvo "
        f"e o fonte; veio {errors})"
    )
    return ok


def selftest_copy_moved_below_run_reproves():
    text = _real_containerfile_text()
    lines = text.split("\n")
    if lines.count(_WINDOW_COPY_LINE) != 1:
        print("selftest: COPIA-DEPOIS-DO-RUN FALHOU (linha COPY de window_smoke nao achada no Containerfile real)")
        return False
    lines.remove(_WINDOW_COPY_LINE)
    start = next(i for i, line in enumerate(lines) if "-o /build/window_smoke " in line)
    end = start
    while lines[end].rstrip().endswith("\\"):
        end += 1
    lines.insert(end + 1, _WINDOW_COPY_LINE)
    errors = layer_shape_errors("\n".join(lines))
    ok = _WINDOW_COPY_ERROR in errors
    print(
        f"selftest: COPIA-DEPOIS-DO-RUN {'OK' if ok else 'FALHOU'} (COPY de window_smoke movido para depois do RUN "
        f"que o usa reprova citando o alvo e o fonte; veio {errors})"
    )
    return ok


def _real_context_dir():
    return os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "container"))


_HEADER_COPY_LINE = "COPY checked_stdio.hpp /build/checked_stdio.hpp"
_HEADER_COPY_ERROR = (
    "alvo arch_ports_connect_smoke: cabecalho checked_stdio.hpp incluido por /build/connect_smoke.cpp "
    f"sem COPY anterior no estagio {TARGET_STAGE} (nem RUN anterior que o gere)"
)


def selftest_header_copy_removed_reproves():
    text = _real_containerfile_text()
    if text.count(_HEADER_COPY_LINE + "\n") != 1:
        print("selftest: CABECALHO-REMOVIDO FALHOU (linha COPY de checked_stdio.hpp nao achada no Containerfile real)")
        return False
    errors = layer_shape_errors(text.replace(_HEADER_COPY_LINE + "\n", "", 1), _real_context_dir())
    ok = _HEADER_COPY_ERROR in errors
    print(
        f"selftest: CABECALHO-REMOVIDO {'OK' if ok else 'FALHOU'} (COPY de checked_stdio.hpp removido reprova "
        f"nomeando o cabecalho, o fonte e o alvo; esperado {_HEADER_COPY_ERROR!r}; veio {errors})"
    )
    return ok


def selftest_header_copy_moved_below_run_reproves():
    lines = _real_containerfile_text().split("\n")
    if lines.count(_HEADER_COPY_LINE) != 1:
        print("selftest: CABECALHO-DEPOIS-DO-RUN FALHOU (linha COPY de checked_stdio.hpp nao achada)")
        return False
    lines.remove(_HEADER_COPY_LINE)
    start = next(i for i, line in enumerate(lines) if "-o /build/arch_ports_connect_smoke " in line)
    end = start
    while lines[end].rstrip().endswith("\\"):
        end += 1
    lines.insert(end + 1, _HEADER_COPY_LINE)
    errors = layer_shape_errors("\n".join(lines), _real_context_dir())
    ok = _HEADER_COPY_ERROR in errors
    print(
        f"selftest: CABECALHO-DEPOIS-DO-RUN {'OK' if ok else 'FALHOU'} (COPY de checked_stdio.hpp movido para depois "
        f"do RUN que compila o fonte reprova nomeando o cabecalho; esperado {_HEADER_COPY_ERROR!r}; veio {errors})"
    )
    return ok


_FP_HEAD = "FROM fedora:44 AS arch-ports-builder"


def _fp_stage(*lines):
    return "\n".join([_FP_HEAD, *lines, "FROM fedora:44", ""])


_FP_COMPILE = "RUN g++ -std=c++23 -o /build/alpha /build/a.cpp"


def _fp_case(name, expected, *lines):
    errors = layer_shape_errors(_fp_stage(*lines))
    ok = errors == expected
    print(
        f"selftest: {name} {'OK' if ok else 'FALHOU'} (esperado {expected!r}, veio {errors})"
    )
    return ok


def selftest_producer_redirect_accepted():
    return _fp_case(
        "PRODUTOR-REDIRECIONAMENTO", [],
        "COPY a.cpp /build/a.cpp", "COPY tpl.h /build/tpl.h",
        "RUN sed 's/x/y/' /build/tpl.h > /build/gen_out.hpp",
        "RUN g++ -std=c++23 -include /build/gen_out.hpp -o /build/alpha /build/a.cpp",
    )


def selftest_producer_cmake_install_prefix_accepted():
    return _fp_case(
        "PRODUTOR-PREFIXO-CMAKE", [],
        "COPY a.cpp /build/a.cpp",
        "RUN cmake -S /build/lib -B /build/lib-build -DCMAKE_INSTALL_PREFIX=/build/lib-prefix \\",
        "    && cmake --install /build/lib-build",
        "RUN g++ -std=c++23 -include /build/lib-prefix/include/x.hpp -o /build/alpha /build/a.cpp",
    )


def selftest_producer_wayland_scanner_accepted():
    return _fp_case(
        "PRODUTOR-WAYLAND-SCANNER", [],
        "COPY a.cpp /build/a.cpp", "COPY p.xml /build/p.xml",
        "RUN wayland-scanner client-header /build/p.xml /build/gen-client.h",
        "RUN g++ -std=c++23 -include /build/gen-client.h -o /build/alpha /build/a.cpp",
    )


def selftest_producer_cmake_build_dir_accepted():
    return _fp_case(
        "PRODUTOR-DIRETORIO-DE-BUILD", [],
        "COPY a.cpp /build/a.cpp",
        "RUN cmake -S /build/src -B /build/lib-build -G Ninja",
        "RUN g++ -std=c++23 -include /build/lib-build/gen/config.h -o /build/alpha /build/a.cpp",
    )


def selftest_producer_copy_from_accepted():
    return _fp_case(
        "PRODUTOR-COPY-FROM", [],
        "COPY --from=other /x/h.hpp /build/h.hpp",
        "COPY a.cpp /build/a.cpp",
        "RUN g++ -std=c++23 -include /build/h.hpp -o /build/alpha /build/a.cpp",
    )


_NEGATIVE_ERROR = (
    f"alvo alpha: fonte /build/nobody/makes/this.hpp sem COPY anterior no estagio {TARGET_STAGE} "
    "(nem RUN anterior que o gere)"
)


def selftest_unproduced_path_reproves():
    errors = layer_shape_errors(_fp_stage(
        "COPY a.cpp /build/a.cpp",
        "RUN g++ -std=c++23 -include /build/nobody/makes/this.hpp -o /build/alpha /build/a.cpp",
    ))
    ok = errors == [_NEGATIVE_ERROR]
    print(
        f"selftest: CAMINHO-SEM-PRODUTOR {'OK' if ok else 'FALHOU'} (caminho que ninguem produz reprova nomeando "
        f"alvo e fonte; esperado {_NEGATIVE_ERROR!r}; veio {errors})"
    )
    return ok


def selftest_real_tree_copy_order_clean():
    errors = layer_shape_errors(_real_containerfile_text(), _real_context_dir())
    ok = errors == []
    print(
        f"selftest: CAMADAS-ARVORE-REAL {'OK' if ok else 'FALHOU'} (Containerfile real: regra de forma e de COPY "
        f"sem erro; veio {errors})"
    )
    return ok


def selftest_main(cli_compiler=None, cli_compiler_id=None):
    _SELFTEST_COMPILER_CONTROL_COUNT = len(_SELFTEST_COMPILER_CONTROLS)
    compiler, source = discover_selftest_compiler(cli_compiler, cli_compiler_id)
    if compiler:
        print(f"{SCRIPT_NAME} --selftest: compilador GNU-compativel para os controles sinteticos: {compiler} ({source})")
    else:
        print(
            f"{SCRIPT_NAME} --selftest: nenhum compilador GNU-compativel encontrado (CMAKE_CXX_COMPILER nao e "
            f"GNU/Clang/AppleClang e nenhum candidato {_SELFTEST_COMPILER_CANDIDATES} esta no PATH) - os "
            f"{_SELFTEST_COMPILER_CONTROL_COUNT} controles que compilam ficam PULADOS, contados e declarados, "
            "nunca escondidos (GODS_LAWS.md GL-40)",
            file=sys.stderr,
        )

    scratch = _make_scratch()
    # D-CI3 (errata sec. 26): the wall time of EACH control and the total are printed ALWAYS (GODS_LAWS.md L-49,
    # "instrumentar em vez de adivinhar"): on Windows the cost is the real compiler and linker per control
    # (MinGW g++ and ld), and this is what says where the seconds go.
    named_results = []
    timings = []
    t_start = time.monotonic()

    def run(name, function, *args):
        t0 = time.monotonic()
        result = function(*args)
        timings.append((name, time.monotonic() - t0))
        named_results.append((name, result))

    def skipped(name):
        named_results.append((name, None))

    try:
        run("empty", selftest_empty_containerfile_reproves, scratch)
        run("rewrite-prefix", selftest_rewrite_build_prefix_ignores_unrelated_build_substring)
        run("rewrite-prefix-glued-forms", selftest_rewrite_build_prefix_recognizes_glued_forms)
        run("lib-linked", selftest_lib_linked_classification)
        run("cmake-executado", selftest_cmake_failure_reproves, scratch)
        run("relatorio-regra", selftest_report_rule)
        run("camadas-forma", selftest_layer_shape_rule)
        run("camadas-comentario", selftest_layer_comment_continuation)
        run("copia-removida", selftest_copy_removed_reproves)
        run("copia-depois-do-run", selftest_copy_moved_below_run_reproves)
        run("camadas-arvore-real", selftest_real_tree_copy_order_clean)
        run("cabecalho-copia-removida", selftest_header_copy_removed_reproves)
        run("cabecalho-depois-do-run", selftest_header_copy_moved_below_run_reproves)
        run("produtor-redirecionamento", selftest_producer_redirect_accepted)
        run("produtor-prefixo-cmake", selftest_producer_cmake_install_prefix_accepted)
        run("produtor-wayland-scanner", selftest_producer_wayland_scanner_accepted)
        run("produtor-diretorio-build", selftest_producer_cmake_build_dir_accepted)
        run("produtor-copy-from", selftest_producer_copy_from_accepted)
        run("caminho-sem-produtor", selftest_unproduced_path_reproves)
        run("agregador-processo", selftest_aggregator_verdict_and_process_rc)
        run("dag-plano", selftest_dag_plan_shapes)
        # The body never reads `compiler` (only a fixture tree and the .exe rule), so it always runs,
        # like the text-only controls above.
        run("dag-exe-testx-ausente", selftest_exe_suffix_testx_missing_artifact_reproves, scratch)
        if compiler:
            run("dag-intacto", selftest_dag_intact_links_every_stage, scratch, compiler)
            run("dag-filho-sem-atom", selftest_dag_child_fixture_unlinked_reproves, scratch, compiler)
            run("dag-filho-nao-coletado", selftest_dag_unreached_child_reproves, scratch, compiler)
            run("dag-base-nao-herdada", selftest_dag_base_not_inherited_reproves, scratch, compiler)
            run("dag-exe-sufixo", selftest_dag_exe_suffix_links_like_mingw, scratch, compiler)
            run("dag-exe-ausente", selftest_exe_suffix_rule_keeps_missing_artifact_red, scratch, compiler)
            run("veredito-real", selftest_real_verdict_reproves_broken_link, scratch)
            run("positive", selftest_positive_control, scratch, compiler)
            run("sanitize-token", selftest_sanitize_token_expands_empty, scratch, compiler)
            run("missing-atom", selftest_missing_atom_reproves, scratch, compiler)
            run("multi", selftest_accumulates_multiple_failures, scratch, compiler)
            run("multi-estreia", selftest_multi_reproves_when_compiler_missing, scratch)
            run("gancho-header", selftest_gancho_sibling_header_resolves, scratch, compiler)
            run("gancho-header-vermelho", selftest_gancho_sibling_header_missing_copy_reproves, scratch, compiler)
            run("fedora-lock", selftest_fedora_lock_pair_is_skipped_and_counted, scratch, compiler)
            run("copy-fora-de-build", selftest_copy_outside_build_reproves, scratch, compiler)
            run("fedora-lock-outro", selftest_other_fedora_lock_run_still_runs, scratch, compiler)
        else:
            for name in _SELFTEST_COMPILER_CONTROLS:
                skipped(name)
    finally:
        shutil.rmtree(scratch, ignore_errors=True)

    for name, seconds in timings:
        print(f"{SCRIPT_NAME} --selftest: tempo do controle {name}: {seconds:.2f} s")
    print(
        f"{SCRIPT_NAME} --selftest: tempo total dos controles: {time.monotonic() - t_start:.2f} s "
        f"({len(timings)} medido(s))"
    )

    _finish_selftest(named_results)


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        rest = args[1:]
        cli_compiler = rest[0] if len(rest) >= 1 and rest[0] else None
        cli_compiler_id = rest[1] if len(rest) >= 2 else None
        selftest_main(cli_compiler, cli_compiler_id)
    elif args and args[0] == "--exec":
        real_main(args[1:])
    else:
        fail(
            "usage: check_container_fixture_link.py --exec "
            "<Containerfile> <context-dir> <staged-dir> <repo-root>  |  "
            "--selftest [<cmake-cxx-compiler> <cmake-cxx-compiler-id>]"
        )


if __name__ == "__main__":
    main()
