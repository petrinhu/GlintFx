#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# check_container_fixture_includes.py - closes the blind spot the
# 06/09/2026 fix to prepare_arch_ports_fixture.sh's own copy_source_tree()
# opens by construction: staging the WHOLE src/, include/ and
# tests/parity/ trees (instead of a hand-named list of directories)
# means a future header can move, get renamed, or move to a directory
# this script never learns about - and a bare `docker build` only finds
# out three fixtures and eleven minutes in, when one particular `g++`
# invocation dies with "No such file or directory" (the exact failure
# GODS_LAWS.md L-36's own header comment on this fatia's sibling gate,
# check_container_fixture_inventory.py, already names as the shape to
# never let happen silently).
#
# WHAT THIS SCRIPT DOES: reads tests/container/Containerfile's own
# `g++`/`gcc` invocations, treats every `/build/**.cpp` token they name
# as a translation unit (TU), and walks the REAL `#include` closure of
# each one against what prepare_arch_ports_fixture.sh's own
# copy_source_tree() actually staged - never against what that script
# only INTENDS to stage (GODS_LAWS.md L-36: a producer never grades its
# own homework, so this file reads none of that script's own internals,
# only the two ground truths any checkout already has: the Containerfile
# text, and the staged directory tree on disk).
#
# THE THREE OUTCOMES FOR A NAME THAT DOES NOT RESOLVE IN THE FIXTURE:
#   - it is a header `wayland-scanner client-header` generates INSIDE
#     the image at build time (xdg-shell-client-protocol.h) - never a
#     real file in this checkout at all, so it is counted, not chased;
#   - it is a genuine PROJECT header that exists in the real tree but
#     under a root this run of the fixture script did not stage - the
#     one class of defect this gate exists to catch, reported by name,
#     includer, and the real path where it actually lives;
#   - it is a system/third-party header (`<wayland-client.h>`, `<EGL/
#     egl.h>`, `<vector>`) that this checkout never owns at all.
#
# STAGES (19/12/2026): a Containerfile with several `FROM ... AS` stages is read
# stage by stage (see parse_stages()): each g++ is checked against the files of the
# stage whose RUN compiles it, never against the union of every stage's COPY lines.
#
# Usage:
#   check_container_fixture_includes.py --compare <Containerfile> <context-dir> <staged-dir> <repo-root>
#   check_container_fixture_includes.py --selftest
#
# Wired into tests/CMakeLists.txt as container_fixture_includes_selftest
# ONLY (real mode has no ctest case: it depends on the staged directory
# tree, which only tests/container/prepare_arch_ports_fixture.sh's own
# `sh` script produces - the same reason container_fixture_inventory_test
# right above it in that file DOES register in real mode and this one
# does not is that THAT gate only ever reads two plain-text files
# already present in any checkout, and this one needs a staged tree that
# is not). The real mode runs at the END of prepare_arch_ports_fixture.sh
# itself, which .github/workflows/ci.yml's own `wayland-container` job
# already invokes before `docker build` - GODS_LAWS.md GL-40's own
# fail-fast principle, applied here so a staging gap reproves before the
# far more expensive docker build ever starts.
#
# Each function below does one thing (GODS_LAWS.md GL-17).

import os
import posixpath
import re
import sys
import tempfile

from selftest_scratch import remove_scratch

SCRIPT_NAME = "check_container_fixture_includes.py"


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


def read_file(path):
    try:
        with open(path, "r", encoding="utf-8") as handle:
            return handle.read()
    except OSError as exc:
        fail(f"arquivo nao encontrado: {path} ({exc})")


def read_lines_lenient(path):
    with open(path, "r", encoding="utf-8", errors="replace") as handle:
        return handle.readlines()


# --- parsing the Containerfile's own RUN invocations --------------------


_TU_RE = re.compile(r"^/build/\S+\.cpp$")
_GENERATED_HEADER_RE = re.compile(r"^/build/\S+\.h$")


# Dockerfile `RUN` statements span multiple physical lines joined by a
# trailing `\` - this reconstructs each RUN statement as ONE logical
# string (leading "RUN" kept off; see scan_instructions() below),
# never attempting to interpret anything outside RUN blocks (COPY/FROM
# lines carry no g++ invocation and are not this function's concern).
def scan_instructions(containerfile_text):
    lines = containerfile_text.splitlines()
    instructions = []
    i = 0
    n = len(lines)
    while i < n:
        lead = lines[i].lstrip()
        if lead.startswith("RUN "):
            parts = []
            while True:
                stripped = lines[i].rstrip()
                i += 1
                if stripped.endswith("\\") and i < n:
                    parts.append(stripped[:-1].strip())
                else:
                    parts.append(stripped.strip())
                    break
            joined = " ".join(parts)
            instructions.append(("RUN", joined[len("RUN "):] if joined.startswith("RUN ") else joined))
            continue
        if lead.startswith("FROM ") or lead.startswith("COPY "):
            instructions.append((lead.split()[0], lead.strip()))
        i += 1
    return instructions


def extract_run_blocks(containerfile_text):
    return [text for keyword, text in scan_instructions(containerfile_text) if keyword == "RUN"]


# A RUN block chains sub-commands with literal ` && ` (this Containerfile
# never puts `&&` inside a `$(...)` substitution) - split on it, never on
# `&&` alone, so a stray `&&` glued to another token cannot mis-split.
def split_subcommands(run_block_text):
    return [chunk.strip() for chunk in re.split(r"\s&&\s", run_block_text) if chunk.strip()]


# R2D-BATCH B5 (errata sec. 25): a g++ invocation that gets the library from its INSTALLED glintfx.pc
# (`$(pkg-config ... glintfx)`) has no `-I` of its own: the install puts the public headers of include/glintfx/
# where the .pc says, and they are EXACTLY the staged include/ (install(DIRECTORY include/glintfx)). So the TUs
# of such an invocation resolve their `<glintfx/...>` includes against the staged include/, and are COUNTED
# (GODS_LAWS.md GL-40: the set of fixtures linked against the real install is printed, never silent).
_PKG_CONFIG_GLINTFX_RE = re.compile(r"pkg-config[^)]*\bglintfx\b")


def lib_linked_tu_tokens(containerfile_text):
    found = []
    for run_block in extract_run_blocks(containerfile_text):
        for subcmd in split_subcommands(run_block):
            tokens = subcmd.split()
            if tokens and tokens[0] in ("g++", "gcc") and _PKG_CONFIG_GLINTFX_RE.search(subcmd):
                found.extend(tok for tok in tokens if _TU_RE.match(tok) and tok not in found)
    return found


# --- the stage model (19/12/2026) ---------------------------------------
#
# A Containerfile with several `FROM ... AS <name>` stages is read stage
# by stage. Each stage owns the files its own COPY lines put in /build,
# inherits everything its FROM parent had (when the FROM names an earlier
# stage), and takes a file from an earlier stage through COPY --from=<name>.
# A g++ invocation belongs to the stage whose RUN contains it, and its
# #include closure is checked against THAT stage's files only.
#
# Before this model, every COPY of every stage was one flat set (the
# TEST-WLCONT fix of 19/09/2026 only gated the flat set; it did not split
# it by stage). A header copied into a sibling stage then passed for the
# stage that actually compiles it: a false green (GODS_LAWS.md GL-40).
_FROM_STAGE_RE = re.compile(r"^FROM\s+(\S+)(?:\s+AS\s+(\S+))?\s*$", re.IGNORECASE)


def _new_stage(label):
    return {"label": label, "names": set(), "paths": set(), "generated": set()}


def _inherit(stage, parent):
    stage["names"] |= parent["names"]
    stage["paths"] |= parent["paths"]
    stage["generated"] |= parent["generated"]


# `names` are basenames of the files that land flat in /build (the set
# resolve_in_fixture() consults for a quoted name under the build context);
# `paths` are the destinations of every COPY (a directory copy covers
# everything under it), so a TU is only "present" in a stage that copies it.
# The staged tree itself (/build/_arch_ports_src) never adds a name: its
# files are checked by physical presence under staged_dir, and only when a
# COPY of that directory reaches the stage (see _covers()).
def _apply_copy(stage, text, honor_copy_from):
    tokens = text.split()[1:]
    if tokens and tokens[0].startswith("--from="):
        if not honor_copy_from:
            return
        tokens = tokens[1:]
    if len(tokens) < 2:
        return
    srcs, dest = tokens[:-1], tokens[-1]
    if dest != "/build" and not dest.startswith("/build/"):
        return
    dest_dir = dest.rstrip("/")
    stage["paths"].add(dest_dir)
    if dest_dir == "/build/_arch_ports_src":
        return
    if dest_dir == "/build" or dest.endswith("/") or len(srcs) > 1:
        stage["names"].update(posixpath.basename(src.rstrip("/")) for src in srcs)
    else:
        stage["names"].add(posixpath.basename(dest_dir))


def _apply_run(stage, text, tu_order, tu_roots, tu_stage):
    for subcmd in split_subcommands(text):
        tokens = subcmd.split()
        if not tokens:
            continue
        if tokens[0] in ("g++", "gcc"):
            roots = [tokens[i + 1] for i, tok in enumerate(tokens) if tok == "-I" and i + 1 < len(tokens)]
            for tok in tokens:
                if _TU_RE.match(tok) and tok not in tu_roots:
                    tu_order.append(tok)
                    tu_roots[tok] = roots
                    tu_stage[tok] = stage["label"]
        elif tokens[0] == "wayland-scanner" and len(tokens) > 1 and tokens[1] == "client-header":
            for tok in tokens:
                if _GENERATED_HEADER_RE.match(tok):
                    stage["generated"].add(posixpath.basename(tok))


# Returns (stages, tu_order, tu_roots, tu_stage):
#   stages: one dict per FROM, in Containerfile order (label, names, paths,
#     generated); an unnamed stage is labelled estagio-N;
#   tu_order: /build/**.cpp tokens, first seen, never repeated;
#   tu_roots: {tu: [raw -I tokens of the g++ that names it]};
#   tu_stage: {tu: label of the stage whose RUN compiles it}.
# inherit_parent and honor_copy_from exist for --selftest's mutants only:
# the real gate always runs with both True.
def parse_stages(containerfile_text, inherit_parent=True, honor_copy_from=True):
    stages = []
    by_alias = {}
    tu_order = []
    tu_roots = {}
    tu_stage = {}
    for keyword, text in scan_instructions(containerfile_text):
        if keyword == "FROM":
            match = _FROM_STAGE_RE.match(text)
            if match is None:
                fail(f"linha FROM que este portao nao le: {text}")
            image, alias = match.group(1), match.group(2)
            stage = _new_stage(alias or f"estagio-{len(stages) + 1}")
            parent = by_alias.get(image)
            if parent is not None and inherit_parent:
                _inherit(stage, parent)
            if alias:
                by_alias[alias] = stage
            stages.append(stage)
        elif not stages:
            fail(f"instrucao antes do primeiro FROM do Containerfile: {text}")
        elif keyword == "COPY":
            _apply_copy(stages[-1], text, honor_copy_from)
        else:
            _apply_run(stages[-1], text, tu_order, tu_roots, tu_stage)
    return stages, tu_order, tu_roots, tu_stage


# --- mapping a Containerfile `/build/...` token to a real path ----------


_STAGED_PREFIX = "/build/_arch_ports_src/"


# `/build/_arch_ports_src/<rel>` was COPYed from the staged tree
# (tests/container/_arch_ports_src/<rel> on the real filesystem);
# every other `/build/<x>` was COPYed straight from the build CONTEXT
# (tests/container/<x>) - see the Containerfile's own COPY lines. A
# token outside both shapes is not a path this gate can map (never
# reached in practice: every token that survives the TU/`-I` regexes
# above already starts with `/build`).
def map_build_path(token, context_dir, staged_dir):
    if token == "/build/_arch_ports_src":
        return staged_dir
    if token.startswith(_STAGED_PREFIX):
        return os.path.join(staged_dir, token[len(_STAGED_PREFIX):])
    if token == "/build":
        return context_dir
    if token.startswith("/build/"):
        return os.path.join(context_dir, token[len("/build/"):])
    return None


# --- resolving one #include name against the fixture ---------------------


_INCLUDE_RE = re.compile(r'^\s*#\s*include\s*([<"])([^>"]+)[>"]')


# A root that resolves to `context_dir` itself (the includer's own
# directory when the includer is a flat-copied file, or a literal `-I
# /build` token) is NOT a staged copy - it IS the real repository
# directory (see the stage model's _apply_copy()) - so a name
# found there only counts when a COPY line in the Containerfile actually
# names it. A root under `staged_dir` needs no such check: copy_source_
# tree() already mirrors that whole subtree, so physical presence there
# already proves the file was staged.
def _is_flat_context_root(root, context_dir):
    return os.path.normpath(root) == os.path.normpath(context_dir)


# Quoted names resolve first against the includer's OWN directory, then
# against every `-I` root in order (matching how quoted resolution
# already behaves in this codebase - e.g. window_facade.cpp's own
# `#include "platform/window/window_impl.hpp"` resolves via the `-I src`
# root, not relative to its own directory). Angle-bracket names skip the
# includer's own directory and only ever search the `-I` roots. Every
# root checked against `context_dir` itself is gated by `flat_copies`
# (TEST-WLCONT fix, see _apply_copy()'s own header comment) -
# every other root (staged_dir or a subdirectory of it) is trusted on
# physical presence alone, unchanged from before that fix.
def resolve_in_fixture(name, is_quoted, includer_dir, mapped_roots, context_dir, flat_copies):
    if is_quoted:
        if not _is_flat_context_root(includer_dir, context_dir) or name in flat_copies:
            candidate = os.path.join(includer_dir, name)
            if os.path.isfile(candidate):
                return os.path.normpath(candidate)
    for root in mapped_roots:
        if _is_flat_context_root(root, context_dir) and name not in flat_copies:
            continue
        candidate = os.path.join(root, name)
        if os.path.isfile(candidate):
            return os.path.normpath(candidate)
    return None


# Maps a file already resolved somewhere in the fixture back to "the
# directory this file really lives in, in the actual repository" - used
# only to look up a NOT-yet-resolved sibling include relative to that
# real location (the fourth fallback in search_repo_fallback() below). A
# file under staged_dir mirrors repo_root/<same relative path>; a file
# under context_dir (tests/container/) already IS a real repository
# path, unchanged.
def real_dir_of_includer(includer_path, staged_dir, repo_root):
    includer_dir = os.path.dirname(includer_path)
    staged_prefix = staged_dir.rstrip(os.sep) + os.sep
    if includer_path.startswith(staged_prefix):
        rel = os.path.relpath(includer_dir, staged_dir)
        return os.path.normpath(os.path.join(repo_root, rel))
    return includer_dir


# The fallback this gate exists to run: a name that resolved NOWHERE in
# the fixture, checked against the three fixed top-level roots this
# project's own real tree is built from, plus the includer's own real
# (repository) directory - never a full recursive search, the same
# "closed, cheap, named" shape GODS_LAWS.md GL-40 already asks of every
# other gate's own vocabulary in this project.
def search_repo_fallback(name, includer_path, staged_dir, repo_root):
    candidates = [
        os.path.join(repo_root, "include", name),
        os.path.join(repo_root, "src", name),
        os.path.join(repo_root, "tests", "container", name),
        os.path.join(real_dir_of_includer(includer_path, staged_dir, repo_root), name),
    ]
    for candidate in candidates:
        if os.path.isfile(candidate):
            return os.path.normpath(candidate)
    return None


# "src", "include" or "tests" - whichever top-level root of repo_root a
# resolved real path falls under, for the FALTANDO message's own "raiz
# nao estagiada" field.
def root_label_for(real_path, repo_root):
    rel = os.path.relpath(real_path, repo_root)
    return rel.split(os.sep)[0]


def relpath_for_display(path, repo_root):
    try:
        return os.path.relpath(path, repo_root)
    except ValueError:
        return path


# --- walking one TU's full #include closure ------------------------------


# Mutates the four shared accumulators (never returns a copy) so the
# SAME header, reached from two different TUs, is only ever walked and
# counted once - a header's own #include closure does not depend on
# which TU pulled it in, so re-walking it a second time would only ever
# rediscover the same names (GODS_LAWS.md L-11: no repeated work per
# item scanned, not just no repeated process).
def walk_tu(tu_path, mapped_roots, generated_basenames, staged_dir, repo_root,
            context_dir, flat_copies, stage_label,
            resolved_headers, generated_hits, externals, missing, walked_pairs):
    stack = [tu_path]
    walked = set()
    while stack:
        current = stack.pop()
        if current in walked:
            continue
        walked.add(current)
        includer_dir = os.path.dirname(current)
        for lineno, line in enumerate(read_lines_lenient(current), start=1):
            match = _INCLUDE_RE.match(line)
            if not match:
                continue
            quote_char, name = match.group(1), match.group(2)
            is_quoted = quote_char == '"'

            resolved = resolve_in_fixture(name, is_quoted, includer_dir, mapped_roots, context_dir, flat_copies)
            if resolved is not None:
                resolved_headers.add(resolved)
                # a header is walked once PER STAGE: the same file reached
                # from a stage that lacks one of its includes must be
                # checked again, never trusted from the other stage's walk
                if (stage_label, resolved) not in walked_pairs:
                    walked_pairs.add((stage_label, resolved))
                    stack.append(resolved)
                continue

            if os.path.basename(name) in generated_basenames:
                generated_hits.add(name)
                continue

            real_hit = search_repo_fallback(name, current, staged_dir, repo_root)
            if real_hit is not None:
                missing.append({
                    "name": name,
                    "includer": relpath_for_display(current, repo_root),
                    "line": lineno,
                    "real_path": relpath_for_display(real_hit, repo_root),
                    "root_label": root_label_for(real_hit, repo_root),
                    "estagio": stage_label,
                })
                continue

            externals.add(name)


# --- the comparison itself, factored out for --selftest ------------------


def _union_scope(stages):
    scope = _new_stage("uniao")
    for stage in stages:
        scope["names"] |= stage["names"]
        scope["paths"] |= stage["paths"]
        scope["generated"] |= stage["generated"]
    return scope


# A COPY destination covers itself and everything under it, the way a
# directory COPY does in the image. Only ever asked about image paths.
def _covers(paths, image_path):
    return any(image_path == prefix or image_path.startswith(prefix + "/") for prefix in paths)


# Returns (summary_dict, errors) - summary is printed UNCONDITIONALLY,
# errors decide pass/fail (GODS_LAWS.md GL-40: the count appears even
# when the gate passes, so "passou" and "nunca varreu" are never the
# same output). The keyword flags exist for --selftest's mutants only:
# stage_aware=False gives every stage the union of all stages (the blind
# spot this model closes), and the other two switch off one branch each.
def run_comparison(containerfile_text, context_dir, staged_dir, repo_root,
                   stage_aware=True, inherit_parent=True, honor_copy_from=True):
    stages, tu_order, tu_include_roots, tu_stage = parse_stages(
        containerfile_text, inherit_parent=inherit_parent, honor_copy_from=honor_copy_from)
    lib_linked_tus = lib_linked_tu_tokens(containerfile_text)
    for tu in lib_linked_tus:
        if tu in tu_include_roots:
            tu_include_roots[tu] = list(tu_include_roots[tu]) + ["/build/_arch_ports_src/include"]
    union = _union_scope(stages)
    by_label = {stage["label"]: stage for stage in stages}

    def scope_of(tu):
        if not stage_aware:
            return union, "uniao"
        return by_label[tu_stage[tu]], tu_stage[tu]

    present_count = 0
    per_stage = {}
    resolved_headers = set()
    generated_hits = set()
    externals = set()
    missing = []
    walked_pairs = set()

    for tu in tu_order:
        scope, label = scope_of(tu)
        counts = per_stage.setdefault(tu_stage[tu], [0, 0])
        counts[0] += 1
        mapped_tu = map_build_path(tu, context_dir, staged_dir)
        if mapped_tu is None or not os.path.isfile(mapped_tu) or not _covers(scope["paths"], tu):
            continue
        present_count += 1
        counts[1] += 1
        mapped_roots = []
        for raw_root in tu_include_roots.get(tu, []):
            if raw_root.startswith("/build/_arch_ports_src") and not _covers(scope["paths"], raw_root):
                continue
            mapped_root = map_build_path(raw_root, context_dir, staged_dir)
            if mapped_root is not None:
                mapped_roots.append(mapped_root)
        walk_tu(mapped_tu, mapped_roots, scope["generated"], staged_dir, repo_root,
                context_dir, scope["names"], label,
                resolved_headers, generated_hits, externals, missing, walked_pairs)

    summary = {
        "tu_total": len(tu_order),
        "tu_present": present_count,
        "resolved": len(resolved_headers),
        "external": len(externals),
        "generated": len(generated_hits),
        "lib_linked": len(lib_linked_tus),
        "missing": missing,
        "stage_tus": per_stage,
    }

    errors = []
    if summary["tu_total"] == 0:
        errors.append(
            "varredura vazia: nenhuma TU (/build/*.cpp numa invocacao g++/gcc) encontrada em "
            "tests/container/Containerfile - GODS_LAWS.md GL-40, isto e sinal de coleta quebrada"
        )
    elif summary["tu_present"] != summary["tu_total"]:
        errors.append(
            f"{summary['tu_total'] - summary['tu_present']} de {summary['tu_total']} TU(s) do Containerfile "
            "nao existem na fixture/contexto, ou nao sao COPY para o estagio que as compila "
            "(COPY sem arquivo correspondente)"
        )
    if summary["resolved"] == 0 and summary["tu_present"] > 0:
        errors.append(
            "varredura vazia: nenhum header do projeto foi resolvido na fixture a partir de nenhuma TU "
            "presente - GODS_LAWS.md GL-40, isto e sinal de coleta quebrada"
        )
    for miss in missing:
        errors.append(
            f"{miss['name']}: incluido por {miss['includer']}:{miss['line']} no estagio {miss['estagio']}, "
            f"existe em {miss['real_path']}, raiz nao estagiada: {miss['root_label']}"
        )

    return summary, errors


def print_summary(summary):
    print(
        f"{SCRIPT_NAME}: TU(s) no Containerfile: {summary['tu_total']} | "
        f"presentes na fixture: {summary['tu_present']} | "
        f"headers do projeto resolvidos: {summary['resolved']} | "
        f"externos: {summary['external']} | "
        f"gerados na imagem: {summary['generated']} | "
        f"TU(s) ligada(s) na lib instalada (pkg-config glintfx): {summary['lib_linked']} | "
        f"faltando: {len(summary['missing'])}"
    )
    # one line per stage only when more than one stage compiles something,
    # so the single-stage output of the real Containerfile stays unchanged
    if len(summary["stage_tus"]) > 1:
        for label, (total, present) in summary["stage_tus"].items():
            print(f"{SCRIPT_NAME}:   estagio {label}: TU(s) {total} | presentes e copiadas nele: {present}")


# --- real mode -------------------------------------------------------


def real_main(args):
    if len(args) != 4:
        fail(
            "usage: check_container_fixture_includes.py --compare "
            "<Containerfile> <context-dir> <staged-dir> <repo-root>"
        )
    containerfile_path, context_dir, staged_dir, repo_root = args
    containerfile_text = read_file(containerfile_path)

    summary, errors = run_comparison(containerfile_text, context_dir, staged_dir, repo_root)
    print_summary(summary)

    if errors:
        print(f"{SCRIPT_NAME}: REPROVADO ({len(errors)} problema(s)):", file=sys.stderr)
        for error in errors:
            print(f"  - {error}", file=sys.stderr)
        sys.exit(1)

    print(f"{SCRIPT_NAME}: OK - toda TU presente, includes do projeto resolvidos na fixture")


# --- fixtures and controls for --selftest -----------------------------


def _write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        handle.write(text)


def _make_scratch():
    return tempfile.mkdtemp(prefix="glintfx-fixture-includes-selftest-", dir=os.environ.get("TMPDIR"))


# Builds one minimal, hermetic repo/context/staged triple: a repo_root
# with real src/ and include/ trees, a context_dir (tests/container/,
# holding one smoke .cpp), and a staged_dir this control may sabotage
# before calling run_comparison() - the same "sabotage a COPY, never the
# tracked original" shape GODS_LAWS.md L-27 requires, applied here to a
# throwaway fixture instead of the real tree.
def _build_base_fixture(scratch, label):
    root = os.path.join(scratch, label)
    context_dir = os.path.join(root, "tests", "container")
    staged_dir = os.path.join(context_dir, "_arch_ports_src")

    _write(os.path.join(root, "src", "core", "widget.hpp"), "#pragma once\nint widget();\n")
    _write(os.path.join(context_dir, "main_smoke.cpp"), '#include "core/widget.hpp"\nint main() { return widget(); }\n')

    containerfile = (
        "FROM fedora:44 AS arch-ports-builder\n"
        "RUN dnf -y install gcc-c++ \\\n"
        "    && dnf clean all\n"
        "COPY _arch_ports_src /build/_arch_ports_src\n"
        "COPY main_smoke.cpp /build/main_smoke.cpp\n"
        "RUN g++ -std=c++23 -O2 -Wall -Wextra -Werror \\\n"
        "        -I /build/_arch_ports_src/include -I /build/_arch_ports_src/src \\\n"
        "        -o /build/main_smoke \\\n"
        "        /build/main_smoke.cpp\n"
    )

    for rel in ("src/core/widget.hpp",):
        _write(os.path.join(staged_dir, rel), read_file_direct(os.path.join(root, rel)))

    return root, context_dir, staged_dir, containerfile


def read_file_direct(path):
    with open(path, "r", encoding="utf-8") as handle:
        return handle.read()


def selftest_positive_control(scratch):
    root, context_dir, staged_dir, containerfile = _build_base_fixture(scratch, "positive")
    summary, errors = run_comparison(containerfile, context_dir, staged_dir, root)
    if errors:
        print(f"selftest: controle POSITIVO FALHOU (esperava zero erros, veio {errors})", file=sys.stderr)
        return False
    if summary["tu_total"] != 1 or summary["tu_present"] != 1 or summary["resolved"] != 1:
        print(f"selftest: controle POSITIVO FALHOU (contagens inesperadas: {summary})", file=sys.stderr)
        return False
    print(f"selftest: controle POSITIVO OK (fixture minima resolve por completo: {summary})")
    return True


# VERMELHO#1 (a razao deste portao existir): um header foi removido da
# fixture ESTAGIADA (sabotagem, GODS_LAWS.md L-27 - nunca do arquivo
# rastreado real) mas continua existindo no "repo" sintetico - a mesma
# forma exata do achado real F3/5.3 do plano.
def selftest_missing_from_stage_reproves(scratch):
    root, context_dir, staged_dir, containerfile = _build_base_fixture(scratch, "missing-from-stage")
    os.remove(os.path.join(staged_dir, "src", "core", "widget.hpp"))

    summary, errors = run_comparison(containerfile, context_dir, staged_dir, root)
    if not errors:
        print("selftest: VERMELHO#1 FALHOU (header removido da fixture deveria ter reprovado)", file=sys.stderr)
        return False
    if not any("widget.hpp" in e and "raiz nao estagiada: src" in e and "incluido por" in e for e in errors):
        print(f"selftest: VERMELHO#1 FALHOU (reprovou, mas sem citar includente/raiz): {errors}", file=sys.stderr)
        return False
    print(f"selftest: VERMELHO#1 OK (header presente no repo mas ausente da fixture, pego e citado): {errors}")
    return True


# VERMELHO#2: uma TU citada no Containerfile mas o COPY correspondente
# nunca aconteceu (arquivo ausente do contexto).
def selftest_missing_tu_reproves(scratch):
    root, context_dir, staged_dir, _containerfile = _build_base_fixture(scratch, "missing-tu")
    containerfile = (
        "FROM fedora:44 AS arch-ports-builder\n"
        "RUN dnf -y install gcc-c++\n"
        "COPY _arch_ports_src /build/_arch_ports_src\n"
        "RUN g++ -std=c++23 -O2 -Wall -Wextra -Werror \\\n"
        "        -I /build/_arch_ports_src/include -I /build/_arch_ports_src/src \\\n"
        "        -o /build/never_copied \\\n"
        "        /build/never_copied.cpp\n"
    )
    summary, errors = run_comparison(containerfile, context_dir, staged_dir, root)
    if not errors:
        print("selftest: VERMELHO#2 FALHOU (TU sem COPY correspondente deveria ter reprovado)", file=sys.stderr)
        return False
    if summary["tu_total"] != 1 or summary["tu_present"] != 0:
        print(f"selftest: VERMELHO#2 FALHOU (contagens erradas: {summary})", file=sys.stderr)
        return False
    print(f"selftest: VERMELHO#2 OK (TU ausente da fixture pega): {errors}")
    return True


# VERMELHO#3: Containerfile sem nenhuma invocacao g++/gcc (piso de
# varredura vazia, GODS_LAWS.md GL-40).
def selftest_empty_containerfile_reproves():
    containerfile = "FROM fedora:44\nRUN dnf -y install gcc-c++\n"
    summary, errors = run_comparison(containerfile, "/nonexistent/context", "/nonexistent/staged", "/nonexistent/repo")
    if not errors:
        print("selftest: VERMELHO#3 FALHOU (Containerfile sem g++/gcc deveria ter reprovado)", file=sys.stderr)
        return False
    if summary["tu_total"] != 0 or not any("varredura vazia" in e for e in errors):
        print(f"selftest: VERMELHO#3 FALHOU (sem 'varredura vazia'/TU=0): {summary} {errors}", file=sys.stderr)
        return False
    print(f"selftest: VERMELHO#3 OK (Containerfile sem TU nenhuma pego): {errors}")
    return True


# VERMELHO#4: TU presente mas o unico #include dela e' de sistema - zero
# header do projeto resolvido (piso de varredura vazia do LADO dos
# headers, distinto do piso de TUs do VERMELHO#3).
def selftest_only_system_include_reproves(scratch):
    root = os.path.join(scratch, "only-system")
    context_dir = os.path.join(root, "tests", "container")
    staged_dir = os.path.join(context_dir, "_arch_ports_src")
    _write(os.path.join(context_dir, "vector_smoke.cpp"), "#include <vector>\nint main() { return 0; }\n")
    os.makedirs(staged_dir, exist_ok=True)

    containerfile = (
        "FROM fedora:44 AS arch-ports-builder\n"
        "COPY _arch_ports_src /build/_arch_ports_src\n"
        "COPY vector_smoke.cpp /build/vector_smoke.cpp\n"
        "RUN g++ -std=c++23 -O2 -Wall -Wextra -Werror \\\n"
        "        -I /build/_arch_ports_src/include -I /build/_arch_ports_src/src \\\n"
        "        -o /build/vector_smoke \\\n"
        "        /build/vector_smoke.cpp\n"
    )
    summary, errors = run_comparison(containerfile, context_dir, staged_dir, root)
    if not errors:
        print("selftest: VERMELHO#4 FALHOU (TU so' com <vector> deveria ter reprovado por zero headers)", file=sys.stderr)
        return False
    if summary["resolved"] != 0 or not any("nenhum header do projeto" in e for e in errors):
        print(f"selftest: VERMELHO#4 FALHOU (contagens/mensagem erradas): {summary} {errors}", file=sys.stderr)
        return False
    print(f"selftest: VERMELHO#4 OK (TU sem nenhum header do projeto pega): {errors}")
    return True


# VERMELHO#5 (TEST-WLCONT fix, 19/09/2026 - a forma EXATA do defeito
# real): um header quote-includeado por uma TU copiada FLAT (nao pelo
# staged tree) existe fisicamente no `context_dir` - porque este e' o
# diretorio REAL do repositorio, nunca uma copia isolada - mas nenhuma
# linha `COPY` do Containerfile o nomeia. Antes do conserto de
# resolve_in_fixture()/_apply_copy(), este cenario passava limpo
# (a mesma cegueira que deixou checked_stdio.hpp faltando por 18
# fixtures, achado real do server run 35449851650): a existencia no
# disco bastava, sem checar se um COPY realmente colocou o arquivo
# dentro da imagem.
def selftest_flat_header_without_copy_reproves(scratch):
    root = os.path.join(scratch, "flat-header-no-copy")
    context_dir = os.path.join(root, "tests", "container")
    staged_dir = os.path.join(context_dir, "_arch_ports_src")
    os.makedirs(staged_dir, exist_ok=True)
    # o header vive no MESMO diretorio real do checkout que o Containerfile
    # usa como build context - exatamente como checked_stdio.hpp vive em
    # tests/container/ ao lado do Containerfile real, nao numa copia.
    _write(os.path.join(context_dir, "extra_header.hpp"), "#pragma once\nint extra();\n")
    _write(
        os.path.join(context_dir, "flat_smoke.cpp"),
        '#include "extra_header.hpp"\nint main() { return extra(); }\n',
    )

    containerfile = (
        "FROM fedora:44 AS arch-ports-builder\n"
        "COPY _arch_ports_src /build/_arch_ports_src\n"
        "COPY flat_smoke.cpp /build/flat_smoke.cpp\n"
        # nenhum COPY para extra_header.hpp - esta e' a lacuna real
        "RUN g++ -std=c++23 -O2 -Wall -Wextra -Werror \\\n"
        "        -I /build/_arch_ports_src/include -I /build/_arch_ports_src/src \\\n"
        "        -o /build/flat_smoke \\\n"
        "        /build/flat_smoke.cpp\n"
    )
    summary, errors = run_comparison(containerfile, context_dir, staged_dir, root)
    if not errors:
        print(
            "selftest: VERMELHO#5 FALHOU (header quote-includeado sem COPY correspondente "
            "deveria ter reprovado - esta e' a forma exata do defeito real)",
            file=sys.stderr,
        )
        return False
    if not any(
        "extra_header.hpp" in e and "incluido por" in e and "raiz nao estagiada: tests" in e for e in errors
    ):
        print(f"selftest: VERMELHO#5 FALHOU (reprovou, mas sem citar includente/raiz): {errors}", file=sys.stderr)
        return False
    print(f"selftest: VERMELHO#5 OK (header presente no context_dir real, sem COPY, pego e citado): {errors}")
    return True


# Controle POSITIVO adicional: header GERADO na imagem (wayland-scanner
# client-header) nao e' tratado como faltando nem como externo - conta
# como "gerado" e passa.
def selftest_generated_header_passes(scratch):
    root = os.path.join(scratch, "generated")
    context_dir = os.path.join(root, "tests", "container")
    staged_dir = os.path.join(context_dir, "_arch_ports_src")
    _write(os.path.join(root, "src", "core", "widget.hpp"), "#pragma once\nint widget();\n")
    _write(os.path.join(staged_dir, "src", "core", "widget.hpp"), "#pragma once\nint widget();\n")
    _write(
        os.path.join(context_dir, "proto_smoke.cpp"),
        '#include "core/widget.hpp"\n#include <fake-proto.h>\nint main() { return widget(); }\n',
    )

    containerfile = (
        "FROM fedora:44 AS arch-ports-builder\n"
        "COPY _arch_ports_src /build/_arch_ports_src\n"
        "COPY proto_smoke.cpp /build/proto_smoke.cpp\n"
        "RUN wayland-scanner client-header \"$(pkg-config --variable=pkgdatadir wayland-protocols)/x.xml\" \\\n"
        "        /build/fake-proto.h \\\n"
        "    && g++ -std=c++23 -O2 -Wall -Wextra -Werror \\\n"
        "        -I /build/_arch_ports_src/include -I /build/_arch_ports_src/src -I /build \\\n"
        "        -o /build/proto_smoke \\\n"
        "        /build/_arch_ports_src/src/core/widget.hpp \\\n"
        "        /build/proto_smoke.cpp\n"
    )
    # widget.hpp above is NOT a .cpp so it never counts as a TU (regex is
    # anchored on .cpp) - included here only so this fixture's own
    # Containerfile text is realistic; the real TU is proto_smoke.cpp.
    summary, errors = run_comparison(containerfile, context_dir, staged_dir, root)
    if errors:
        print(f"selftest: controle GERADO FALHOU (esperava zero erros, veio {errors})", file=sys.stderr)
        return False
    if summary["generated"] != 1 or summary["resolved"] != 1:
        print(f"selftest: controle GERADO FALHOU (contagens erradas): {summary}", file=sys.stderr)
        return False
    print(f"selftest: controle GERADO OK (header gerado na imagem contado, nao reprovado): {summary}")
    return True


# Controle POSITIVO adicional (R2D-BATCH B5): uma TU ligada na lib INSTALADA (`$(pkg-config ... glintfx)`, sem
# nenhum -I) resolve `<glintfx/...>` contra o include/ estagiado e e CONTADA; a mesma TU com um g++ SEM o
# pkg-config glintfx (e sem -I) reprova (o header existe no repo e nao foi estagiado como raiz).
def selftest_lib_linked_resolves_public_headers(scratch):
    root = os.path.join(scratch, "liblinked")
    context_dir = os.path.join(root, "tests", "container")
    staged_dir = os.path.join(context_dir, "_arch_ports_src")
    _write(os.path.join(root, "include", "glintfx", "core", "thing.hpp"), "#pragma once\nint thing();\n")
    _write(os.path.join(staged_dir, "include", "glintfx", "core", "thing.hpp"), "#pragma once\nint thing();\n")
    _write(
        os.path.join(staged_dir, "tests", "parity", "consumer_parity_test.cpp"),
        "#include <glintfx/core/thing.hpp>\nint main() { return thing(); }\n",
    )
    base = (
        "FROM fedora:44 AS arch-ports-builder\n"
        "COPY _arch_ports_src /build/_arch_ports_src\n"
        "RUN g++ -std=c++23 -O2 -Wall -Wextra -Werror \\\n"
        "        -o /build/consumer_parity_test \\\n"
        "        /build/_arch_ports_src/tests/parity/consumer_parity_test.cpp %s\n"
    )
    with_pc = base % "\\\n        $(pkg-config --with-path=/build/lib-prefix/lib64/pkgconfig --static --cflags --libs glintfx)"
    summary, errors = run_comparison(with_pc, context_dir, staged_dir, root)
    if errors or summary["lib_linked"] != 1 or summary["resolved"] != 1:
        print(f"selftest: controle LIB-LIGADA FALHOU (a TU ligada na lib deveria resolver e contar): {summary} {errors}", file=sys.stderr)
        return False
    _summary, errors = run_comparison(base % "", context_dir, staged_dir, root)
    if not errors:
        print("selftest: controle LIB-LIGADA FALHOU (sem o pkg-config glintfx e sem -I deveria reprovar)", file=sys.stderr)
        return False
    print(f"selftest: controle LIB-LIGADA OK (ligada na lib resolve e conta; sem pkg-config reprova): {summary}")
    return True


# Controle POSITIVO adicional: header de SISTEMA (nunca gerado por este
# projeto, nunca existente em lugar nenhum do repo sintetico) conta como
# externo e passa.
def selftest_system_header_passes(scratch):
    root, context_dir, staged_dir, _containerfile = _build_base_fixture(scratch, "system-header")
    containerfile = (
        "FROM fedora:44 AS arch-ports-builder\n"
        "COPY _arch_ports_src /build/_arch_ports_src\n"
        "COPY main_smoke.cpp /build/main_smoke.cpp\n"
        "RUN g++ -std=c++23 -O2 -Wall -Wextra -Werror \\\n"
        "        -I /build/_arch_ports_src/include -I /build/_arch_ports_src/src \\\n"
        "        -o /build/main_smoke \\\n"
        "        /build/main_smoke.cpp\n"
    )
    _write(
        os.path.join(context_dir, "main_smoke.cpp"),
        '#include "core/widget.hpp"\n#include <some-system-header.h>\nint main() { return widget(); }\n',
    )
    summary, errors = run_comparison(containerfile, context_dir, staged_dir, root)
    if errors:
        print(f"selftest: controle EXTERNO FALHOU (esperava zero erros, veio {errors})", file=sys.stderr)
        return False
    if summary["external"] != 1:
        print(f"selftest: controle EXTERNO FALHOU (esperava 1 externo, veio {summary})", file=sys.stderr)
        return False
    print(f"selftest: controle EXTERNO OK (header de sistema contado como externo, nao reprovado): {summary}")
    return True


# --- multi-stage controls (GL-40: each branch of the stage model has a mutant) ---

_MULTI_RUN = (
    "RUN g++ -std=c++23 -Wall -Wextra -Werror -I /build \\\n"
    "        -o /build/multi_main \\\n"
    "        /build/multi_main.cpp\n"
)

# The header lives in the context directory (the real repository directory,
# as checked_stdio.hpp does) and the TU quote-includes it, so every case
# below turns on which stage actually copied the header into /build.
_MULTI_CASES = {
    "intacto": (
        "FROM fedora:44 AS deps\n"
        "COPY extra_header.hpp /build/extra_header.hpp\n"
        "FROM fedora:44 AS app\n"
        "COPY extra_header.hpp /build/extra_header.hpp\n"
        "COPY multi_main.cpp /build/multi_main.cpp\n" + _MULTI_RUN
    ),
    "filho-sem-header": (
        "FROM fedora:44 AS deps\n"
        "COPY extra_header.hpp /build/extra_header.hpp\n"
        "FROM fedora:44 AS app\n"
        "COPY multi_main.cpp /build/multi_main.cpp\n" + _MULTI_RUN
    ),
    "herdado-de-from": (
        "FROM fedora:44 AS deps\n"
        "COPY extra_header.hpp /build/extra_header.hpp\n"
        "FROM deps AS app\n"
        "COPY multi_main.cpp /build/multi_main.cpp\n" + _MULTI_RUN
    ),
    "trazido-por-copy-from": (
        "FROM fedora:44 AS deps\n"
        "COPY extra_header.hpp /build/extra_header.hpp\n"
        "FROM fedora:44 AS app\n"
        "COPY --from=deps /build/extra_header.hpp /build/extra_header.hpp\n"
        "COPY multi_main.cpp /build/multi_main.cpp\n" + _MULTI_RUN
    ),
    "tu-sem-copy-no-estagio": (
        "FROM fedora:44 AS deps\n"
        "COPY extra_header.hpp /build/extra_header.hpp\n"
        "COPY multi_main.cpp /build/multi_main.cpp\n"
        "FROM fedora:44 AS app\n"
        "COPY extra_header.hpp /build/extra_header.hpp\n" + _MULTI_RUN
    ),
}


def _build_multistage_fixture(scratch, label):
    root = os.path.join(scratch, label)
    context_dir = os.path.join(root, "tests", "container")
    staged_dir = os.path.join(context_dir, "_arch_ports_src")
    _write(os.path.join(context_dir, "extra_header.hpp"), "#pragma once\nint extra();\n")
    _write(
        os.path.join(context_dir, "multi_main.cpp"),
        '#include "extra_header.hpp"\nint main() { return extra(); }\n',
    )
    os.makedirs(staged_dir, exist_ok=True)
    return root, context_dir, staged_dir


# Each case: (name, containerfile, mode flags, expected verdict green?,
# substring the errors must carry when red, or None). The MUT- rows are the
# proof each branch bites: switching one branch off flips its own control,
# and switching the stage split off turns the sibling-stage defect green
# again (the verdict the flat gate gave before this model).
def selftest_multistage_controls(scratch):
    cases = [
        ("intacto", _MULTI_CASES["intacto"], {}, True, None),
        ("filho-sem-header", _MULTI_CASES["filho-sem-header"], {}, False, "no estagio app"),
        ("header-herdado-de-from", _MULTI_CASES["herdado-de-from"], {}, True, None),
        ("header-trazido-por-copy-from", _MULTI_CASES["trazido-por-copy-from"], {}, True, None),
        ("tu-sem-copy-no-estagio", _MULTI_CASES["tu-sem-copy-no-estagio"], {}, False,
         "para o estagio que as compila"),
        ("MUT-sem-divisao-por-estagio", _MULTI_CASES["filho-sem-header"], {"stage_aware": False}, True, None),
        ("MUT-sem-heranca-de-from", _MULTI_CASES["herdado-de-from"], {"inherit_parent": False}, False,
         "no estagio app"),
        ("MUT-sem-copy-from", _MULTI_CASES["trazido-por-copy-from"], {"honor_copy_from": False}, False,
         "no estagio app"),
    ]
    ok = True
    for index, (name, containerfile, modes, expect_green, expect_text) in enumerate(cases):
        root, context_dir, staged_dir = _build_multistage_fixture(scratch, f"multi-{index}")
        summary, errors = run_comparison(containerfile, context_dir, staged_dir, root, **modes)
        green = not errors
        if summary["tu_total"] == 0:
            print(f"selftest: {name} FALHOU (varredura vazia: nenhuma TU analisada)", file=sys.stderr)
            ok = False
        elif green != expect_green:
            verdict = "verde" if green else "vermelho"
            wanted = "verde" if expect_green else "vermelho"
            print(f"selftest: {name} FALHOU (esperava {wanted}, veio {verdict}): {errors}", file=sys.stderr)
            ok = False
        elif expect_text is not None and not any(expect_text in e for e in errors):
            print(f"selftest: {name} FALHOU (vermelho sem a frase '{expect_text}': {errors})", file=sys.stderr)
            ok = False
        else:
            verdict = "verde" if green else "vermelho"
            print(f"selftest: {name} OK ({verdict} como esperado; {summary['tu_total']} TU analisada(s): {errors})")
    return ok


def _run_selftest_controls(scratch):
    controls = [
        selftest_positive_control(scratch),
        selftest_missing_from_stage_reproves(scratch),
        selftest_missing_tu_reproves(scratch),
        selftest_empty_containerfile_reproves(),
        selftest_only_system_include_reproves(scratch),
        selftest_flat_header_without_copy_reproves(scratch),
        selftest_generated_header_passes(scratch),
        selftest_lib_linked_resolves_public_headers(scratch),
        selftest_system_header_passes(scratch),
        selftest_multistage_controls(scratch),
    ]
    if not all(controls):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    print(f"{SCRIPT_NAME} --selftest: os {len(controls)} controles OK")


def selftest_main():
    _selftest_entry_guard_control()
    scratch = _make_scratch()
    try:
        _run_selftest_controls(scratch)
    finally:
        remove_scratch(scratch)


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    elif args and args[0] == "--compare":
        real_main(args[1:])
    else:
        fail(
            "usage: check_container_fixture_includes.py --compare "
            "<Containerfile> <context-dir> <staged-dir> <repo-root>  |  --selftest"
        )


# Set to True only by _selftest_entry_guard_control() when its controls pass, the first statement of
# selftest_main(). _check_selftest_ran() reads it once main() is done: a --selftest that never reached selftest_main() exits 1.
_SELFTEST_RAN = False

# The __main__ block as it must stand in this file; the control compares its ast.dump with the real one.
_MAIN_BLOCK_SOURCE = '''\
if __name__ == "__main__":
    try:
        main()
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
'''


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached selftest_main() (a dispatch
    removed, or arguments refused) must not exit with the status of the refusal."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print("check_container_fixture_includes.py: FALHOU: --selftest não rodou o selftest "
              "(o main não o despachou ou recusou os argumentos)", file=sys.stderr)
        sys.exit(1)


def _wiring_mismatch():
    """Reads this file with ast. Returns None when the wiring is the expected one, else the reason:
    (1) exactly one top-level `if __name__ == "__main__"` block, equal to _MAIN_BLOCK_SOURCE, so the
    guard is a direct statement on the normal exit and on the SystemExit handler; (2) selftest_main()
    calls the control as its first statement."""
    import ast

    with open(__file__, encoding="utf-8") as own:
        tree = ast.parse(own.read())
    expected = ast.parse(_MAIN_BLOCK_SOURCE).body[0]
    same_test = [node for node in tree.body
                 if isinstance(node, ast.If) and ast.dump(node.test) == ast.dump(expected.test)]
    if len(same_test) != 1:
        return f"o __main__ tem {len(same_test)} blocos, esperado 1"
    if ast.dump(same_test[0]) != ast.dump(expected):
        return "o bloco __main__ não é o esperado: a guarda falta ou não é chamada em todos os ramos"
    entries = [node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == "selftest_main"]
    if len(entries) != 1 or not entries[0].body:
        return "selftest_main() ausente ou vazio"
    control_call = ast.dump(ast.parse("_selftest_entry_guard_control()").body[0])
    if ast.dump(entries[0].body[0]) != control_call:
        return "selftest_main() não chama o controle como primeira instrução"
    return None


def _selftest_entry_guard_control():
    """GUARDA DA ENTRADA, in process (no child process): the guard fires on the argv cases
    below, and the wiring of this file is the expected one. Exits 1 naming the control."""
    import contextlib
    import io

    cases = (
        ("não rodou", ["check_container_fixture_includes.py", "--selftest"], False, 1,
         "check_container_fixture_includes.py: FALHOU: --selftest não rodou o selftest "
         "(o main não o despachou ou recusou os argumentos)\n"),
        ("rodou", ["check_container_fixture_includes.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["check_container_fixture_includes.py"], False, None, ""),
        ("--selftest só no lugar do nome do script", ["--selftest"], False, None, ""),
    )
    saved = globals()["_SELFTEST_RAN"]
    failure = None if saved is False else f"sentinela ligada antes do selftest: {saved!r}"
    try:
        for label, argv, ran, expected_code, expected_err in cases:
            if failure:
                break
            globals()["_SELFTEST_RAN"] = ran
            out, err = io.StringIO(), io.StringIO()
            code = None
            with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
                try:
                    _check_selftest_ran(argv)
                except SystemExit as exc:
                    code = exc.code
            if code != expected_code or out.getvalue() or err.getvalue() != expected_err:
                failure = f"{label}: código {code!r}, err={err.getvalue()!r}"
    finally:
        globals()["_SELFTEST_RAN"] = saved
    if failure is None:
        failure = _wiring_mismatch()
    if failure:
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    globals()["_SELFTEST_RAN"] = True
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e a fiação do __main__)")


if __name__ == "__main__":
    try:
        main()
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
