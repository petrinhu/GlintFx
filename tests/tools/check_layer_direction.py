#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_layer_direction.py - CI gate for the DIRECTION between layers (GODS_LAWS.md GL-19,
# TODO.md LAYER-DIRECTION-GATE, docs/plans/plano-layers-l4.md section 7 and its adendo).
# check_layers.py proves that the pure layers never reach the operating system. This gate
# proves that the layers depend only on the layers below them, by four rules:
#
#   R-A   the platform layer (src/platform, include/glintfx/platform) never includes draw2d.
#         Matched by NAME, without regard to case: the Windows file system resolves `Draw2D`
#         and `draw2d` to the same directory, so a case-exact match would let it through.
#   R-B   draw2d includes no operating-system header. Angle-bracket names must be C++ standard
#         library names from the closed list of check_layers.py; quoted names must resolve to a
#         project header under src/ or include/ (src/render/ included: gl_functions.hpp and
#         gl_abi.hpp live there, GL-31). Anything else is refused: a closed list, not a list of
#         forbidden names.
#   R-C1  core never includes gfss or gfui.
#   R-C2  gfss never includes gfui.
#
# HOW IT REUSES THE ENGINE. The lexer, the phases, the macro table, the entry walk and the
# file-state checks are check_layers.py's, imported here and not copied (GL-17). This file
# supplies only the policy: the directories each rule owns, and the judge that says whether one
# include is allowed. The engine's token, pragma, directive and lexical rules are pure-layer rules
# (platform legitimately uses pragmas and OS keywords), so they are off here (token_rules=False).
# The include rule stays on, and an include the scanner cannot read (a macro it cannot resolve)
# is refused under every rule, as "computed".
#
# WHAT IT DOES NOT SEE. image/ and compression/ are not in any rule. Under R-B, draw2d may include
# a project header of any layer, glintfx/platform among them (measured on the tree as it is today:
# draw2d includes glintfx/platform/gl/context.hpp; that is a layer finding outside R-A..R-C2, so it
# is reported and not judged here). A branch of #if this build did not take. Symbolic links are
# refused by the engine's walk (its own selftest covers them), not re-tested here. Standard library
# only (GL-07). Identifiers and comments in English (GL-21).
#
# USAGE: check_layer_direction.py <source-root-directory>
#        check_layer_direction.py --selftest

import collections
import contextlib
import io
import os
import re
import shutil
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check_layers as engine  # noqa: E402  (the shared engine, GL-17: imported, never copied)

SCRIPT_NAME = "check_layer_direction.py"

Rule = collections.namedtuple("Rule", "label description dirs judge")

_ENTRY_REASONS = (
    ("link_paths", "symbolic link inside a rule directory (not followed)"),
    ("unknown_type_files", "file of unknown type inside a rule directory"),
    ("other_entry_paths", "entry that is neither a regular file nor a directory (not opened)"),
)


def _allow_any(literal, is_quoted, root, including_dir):
    """Judge that lets every include through. Used by no rule: the mutants of the selftest put it
    in place of a real judge, and the selftest must go red for each of them."""
    return True


def _deny_names(forbidden):
    """Judge for a rule that forbids directory names. Every path component of the include, and the
    stem of its file name, is compared with casefold, so `<glintfx/Draw2D/x.hpp>`, `"DRAW2D.hpp"`
    and `"..\\draw2d\\x.hpp"` are refused exactly like `draw2d`. Separators are both `/` and `\\`."""
    folded = frozenset(name.casefold() for name in forbidden)

    def judge(literal, is_quoted, root, including_dir):
        for component in re.split(r"[/\\]", literal):
            if component.casefold() in folded or component.split(".", 1)[0].casefold() in folded:
                return False
        return True

    return judge


# Quoted headers that the BUILD generates and that no source tree holds (the CMake function writes
# GLINTFX_GL_FUNCTIONS_HEADER into the build directory, src/render/CMakeLists.txt:60). Listed by
# name, as check_layers.py lists its generated headers: they are project headers, not system ones.
_GENERATED_QUOTED_HEADERS = frozenset({"gl_functions.hpp"})


def _closed_allow_system(literal, is_quoted, root, including_dir):
    """Judge for R-B: a closed list of what draw2d may include. True means allowed."""
    components = engine._split_header_path(literal)
    if components is None:
        return False
    if not is_quoted and "/" not in literal:
        return literal in engine._STDLIB_ALLOWED_NAMES
    if not is_quoted and components[0] == "glintfx":
        if literal in engine._GENERATED_HEADERS:
            return True
        return engine._resolve_case_exact(os.path.join(root, "include"), components) is not None
    if is_quoted and literal in _GENERATED_QUOTED_HEADERS:
        return True
    if is_quoted:
        search_roots = (
            including_dir,
            os.path.join(root, "src"),
            os.path.join(root, "include"),
            os.path.join(root, "src", "render"),
        )
        return any(engine._resolve_case_exact(base, components) is not None for base in search_roots)
    return False


RULES = (
    Rule(
        "R-A",
        "platform never includes draw2d (name matched without regard to case)",
        (("src", "platform"), ("include", "glintfx", "platform")),
        _deny_names(("draw2d",)),
    ),
    Rule(
        "R-B",
        "draw2d includes no operating-system header (closed list of allowed includes)",
        (("src", "draw2d"), ("include", "glintfx", "draw2d")),
        _closed_allow_system,
    ),
    Rule(
        "R-C1",
        "core never includes gfss or gfui",
        (("src", "core"), ("include", "glintfx", "core")),
        _deny_names(("gfss", "gfui")),
    ),
    Rule(
        "R-C2",
        "gfss never includes gfui",
        (("src", "gfss"), ("include", "glintfx", "gfss")),
        _deny_names(("gfui",)),
    ),
)


def evaluate(root, rules):
    """Scan every directory of every rule. Returns (problems, counts): problems is a list of
    (rule_label, path, lineno, text); counts maps (rule_label, directory) to the number of source
    files scanned there. Each directory is a floor of its own (GL-40): an empty or absent one is
    a problem, never a silent pass."""
    problems = []
    counts = {}
    for rule in rules:
        for parts in rule.dirs:
            path = os.path.join(root, *parts)
            rel = "/".join(parts)
            kind = engine._classify_entry(path)
            counts[(rule.label, rel)] = 0
            if kind == "missing":
                problems.append((rule.label, rel, 0, f"empty scan: {rel} does not exist - GL-40"))
                continue
            if kind == "link":
                problems.append((rule.label, rel, 0, "symbolic link as rule directory (not followed) - GL-02"))
                continue
            if kind != "dir":
                problems.append((rule.label, rel, 0, "rule directory is not a directory - GL-02"))
                continue
            walked = engine.walk_layer_directory(path)
            for bucket, reason in _ENTRY_REASONS:
                for entry in walked[bucket]:
                    problems.append((rule.label, entry, 0, reason))
            if not walked["source_files"]:
                problems.append((rule.label, rel, 0, f"empty scan: 0 source files in {rel} - GL-40"))
            for source in walked["source_files"]:
                counts[(rule.label, rel)] += 1
                for kind_name, _path, lineno, detail in engine.violations_in_file(
                    source, root, judge=rule.judge, token_rules=False
                ):
                    problems.append((rule.label, source, lineno, _describe(rule, kind_name, detail)))
    return problems, counts


def _describe(rule, kind_name, detail):
    """One line per problem, always naming the rule that fired (GL-40: the reason, not just the
    refusal)."""
    if kind_name == "computed":
        return f"[{rule.label}] include not verifiable (computed; a macro the scanner cannot resolve) - GL-02"
    if kind_name == "encoding":
        return f"[{rule.label}] source file not decodable: {detail}"
    return f"[{rule.label}] {rule.description}"


def check_tree(root, rules=RULES):
    """The real gate on a tree: prints the floors (scanned files per rule and directory) on every run, green
    or not, then every problem. Returns True only when there is no problem."""
    problems, counts = evaluate(root, rules)
    for (label, rel), scanned in counts.items():
        print(f"{SCRIPT_NAME}: {label} {rel}: {scanned} source files scanned")
    if problems:
        print(f"{SCRIPT_NAME}: layer direction violations (GODS_LAWS.md GL-19):", file=sys.stderr)
        for label, path, lineno, text in problems:
            print(f"{path}:{lineno}: {text}", file=sys.stderr)
        return False
    total = sum(counts.values())
    print(f"{SCRIPT_NAME}: violations: 0 in {total} files scanned under {len(rules)} rules")
    return True


def check(label, condition):
    """Canary (D-W8-360 to D-W8-362): with a false condition, the process stops with a non-zero
    SystemExit and names the label. main() goes through it, so the stop is a real effect."""
    if not condition:
        print(f"{SCRIPT_NAME}: {label}: red", file=sys.stderr)
        sys.exit(1)


# --- selftest: controls written as text, no compiler runs (GL-45) ----

_BASE_TREE = {
    "include/glintfx/core/vec2.hpp": "#pragma once\n",
    "include/glintfx/draw2d/texture_2d.hpp": "#pragma once\n#include <glintfx/core/vec2.hpp>\n",
    "include/glintfx/platform/window/w.hpp": "#pragma once\n",
    "include/glintfx/gfss/anb.hpp": "#pragma once\n",
    "include/glintfx/gfui/gfui.hpp": "#pragma once\n",
    "src/core/clean.cpp": "#include <cstdint>\n#include <glintfx/core/vec2.hpp>\n",
    "src/gfss/clean.cpp": "#include <cstdint>\n#include <glintfx/core/vec2.hpp>\n",
    "src/gfui/clean.cpp": "#include <cstdint>\n#include <glintfx/gfss/anb.hpp>\n",
    "src/draw2d/pod.hpp": "#pragma once\n",
    "src/draw2d/clean.cpp": (
        "#include <cstdint>\n#include <glintfx/core/vec2.hpp>\n"
        '#include "gl_functions.hpp"\n#include "pod.hpp"\n#include "draw2d/pod.hpp"\n'
    ),
    "src/platform/clean.cpp": (
        "#include <wayland-client.h>\n#include <glintfx/core/vec2.hpp>\n"
        "#include <glintfx/platform/window/w.hpp>\n"
    ),
}


def _write_tree(root, files, omit=(), empty_dirs=()):
    for rel, content in files.items():
        if any(rel.startswith(prefix) for prefix in omit):
            continue
        target = os.path.join(root, *rel.split("/"))
        os.makedirs(os.path.dirname(target), exist_ok=True)
        data = content if isinstance(content, bytes) else content.encode("utf-8")
        with open(target, "wb") as handle:
            handle.write(data)
    for rel in empty_dirs:
        os.makedirs(os.path.join(root, *rel.split("/")), exist_ok=True)


def _rule_by_label(label):
    return tuple(rule for rule in RULES if rule.label == label)


# Each control: (name, rule label, probe path, probe content, expectation). The expectation is
# "pass", or the substring that the problem on the PROBE must carry (the rule label and the reason).
_CONTROLS = (
    # R-A: platform never includes draw2d, by name, any case, any form.
    ("R-A casing Draw2D", "R-A", "src/platform/probe.cpp", "#include <glintfx/Draw2D/texture_2d.hpp>\n", "[R-A]"),
    ("R-A exact name", "R-A", "src/platform/probe.cpp", "#include <glintfx/draw2d/texture_2d.hpp>\n", "[R-A]"),
    ("R-A parent-relative", "R-A", "src/platform/probe.cpp", '#include "../draw2d/pod.hpp"\n', "[R-A]"),
    ("R-A upper stem", "R-A", "src/platform/probe.cpp", '#include "DRAW2D.hpp"\n', "[R-A]"),
    ("R-A backslash", "R-A", "src/platform/probe.cpp", '#include "..\\draw2d\\pod.hpp"\n', "[R-A]"),
    ("R-A through a macro", "R-A", "src/platform/probe.cpp", '#define DRAW "draw2d/pod.hpp"\n#include DRAW\n', "[R-A]"),
    ("R-A include/ tree", "R-A", "include/glintfx/platform/probe.hpp", "#include <glintfx/draw2d/texture_2d.hpp>\n", "[R-A]"),
    ("R-A UTF-16 with BOM", "R-A", "src/platform/probe.cpp",
     "\ufeff#include <glintfx/draw2d/texture_2d.hpp>\n".encode("utf-16-le"), "[R-A]"),
    ("R-A OS pragma is not judged", "R-A", "src/platform/probe.cpp", "#pragma comment(lib, \"x\")\n", "pass"),
    ("R-A OS header allowed", "R-A", "src/platform/probe.cpp", "#include <windows.h>\n#include <EGL/egl.h>\n", "pass"),
    # R-B: draw2d includes only standard names and project headers.
    ("R-B windows.h", "R-B", "src/draw2d/probe.cpp", "#include <windows.h>\n", "[R-B]"),
    ("R-B GL/gl.h", "R-B", "src/draw2d/probe.cpp", "#include <GL/gl.h>\n", "[R-B]"),
    ("R-B POSIX dirent.h", "R-B", "src/draw2d/probe.cpp", "#include <dirent.h>\n", "[R-B]"),
    ("R-B quoted system name", "R-B", "src/draw2d/probe.cpp", '#include "windows_gl.h"\n', "[R-B]"),
    ("R-B quoted std name", "R-B", "src/draw2d/probe.cpp", '#include "cstdint"\n', "[R-B]"),
    ("R-B system header via macro", "R-B", "src/draw2d/probe.cpp", "#define W <windows.h>\n#include W\n", "[R-B]"),
    ("R-B unresolvable macro", "R-B", "src/draw2d/probe.cpp", "#include MYSTERY\n", "not verifiable"),
    ("R-B include/ tree", "R-B", "include/glintfx/draw2d/probe.hpp", "#include <EGL/egl.h>\n", "[R-B]"),
    ("R-B standard names pass", "R-B", "src/draw2d/probe.cpp", "#include <span>\n#include <cstddef>\n", "pass"),
    ("R-B generated render header passes without a source file", "R-B", "src/draw2d/probe.cpp",
     '#include "gl_functions.hpp"\n', "pass"),
    ("R-B quoted header not in any project tree", "R-B", "src/draw2d/probe.cpp",
     '#include "gl_loader_missing.hpp"\n', "[R-B]"),
    # Declared scope: draw2d -> glintfx/platform is a layer finding, not an R-B refusal.
    ("R-B declared scope draw2d to platform", "R-B", "src/draw2d/probe.cpp",
     "#include <glintfx/platform/window/w.hpp>\n", "pass"),
    # R-C1: core never climbs to gfss or gfui.
    ("R-C1 core to gfss", "R-C1", "src/core/probe.cpp", "#include <glintfx/gfss/anb.hpp>\n", "[R-C1]"),
    ("R-C1 core to gfss relative", "R-C1", "src/core/probe.cpp", '#include "../gfss/anb.hpp"\n', "[R-C1]"),
    ("R-C1 core to GFUI casing", "R-C1", "src/core/probe.cpp", "#include <glintfx/GFUI/anb.hpp>\n", "[R-C1]"),
    ("R-C1 core to gfui relative", "R-C1", "src/core/probe.cpp", '#include "gfui/gfui.hpp"\n', "[R-C1]"),
    ("R-C1 include/ tree", "R-C1", "include/glintfx/core/probe.hpp", "#include <glintfx/gfss/anb.hpp>\n", "[R-C1]"),
    ("R-C1 core to core passes", "R-C1", "src/core/probe.cpp", "#include <glintfx/core/vec2.hpp>\n", "pass"),
    # R-C2: gfss never climbs to gfui.
    ("R-C2 gfss to gfui relative", "R-C2", "src/gfss/probe.cpp", '#include "../gfui/gfui.hpp"\n', "[R-C2]"),
    ("R-C2 gfss to GFUI casing", "R-C2", "src/gfss/probe.cpp", "#include <glintfx/Gfui/anb.hpp>\n", "[R-C2]"),
    ("R-C2 include/ tree", "R-C2", "include/glintfx/gfss/probe.hpp", "#include <glintfx/gfui/gfui.hpp>\n", "[R-C2]"),
    ("R-C2 gfss to core passes", "R-C2", "src/gfss/probe.cpp", "#include <glintfx/core/vec2.hpp>\n", "pass"),
)

# Floors (GL-40): an absent directory and an empty one each reprove, under the rule that owns it.
_FLOOR_CONTROLS = (
    ("floor: R-A platform absent", "R-A", {"omit": ("src/platform/",)}, "empty scan"),
    ("floor: R-A platform with no source", "R-A", {"omit": ("src/platform/",), "empty_dirs": ("src/platform",)}, "0 source files"),
    ("floor: R-B draw2d with only text", "R-B", {"omit": ("src/draw2d/",), "text": ("src/draw2d/notes.txt",)}, "0 source files"),
)


def _run_control(scratch, index, rule_label, probe, content, extra):
    root = os.path.join(scratch, f"case{index:03d}")
    files = dict(_BASE_TREE)
    files[probe] = content
    os.makedirs(root)
    _write_tree(root, files, omit=extra.get("omit", ()), empty_dirs=extra.get("empty_dirs", ()))
    for rel in extra.get("text", ()):
        _write_tree(root, {rel: "not code\n"})
    problems, _counts = evaluate(root, _rule_by_label(rule_label))
    return problems


def _matches_probe(problem, probe):
    return problem[1].replace(os.sep, "/").endswith(probe)


def _judge_control(name, probe, expectation, problems, failures):
    if expectation == "pass":
        if problems:
            failures.append(f"{name}: expected green, got {problems}")
        return
    hits = [p for p in problems if _matches_probe(p, probe) and expectation in p[3]]
    if not hits:
        failures.append(f"{name}: expected a problem containing {expectation!r} on {probe}, got {problems}")


def _verdict_controls(scratch, failures):
    """check_tree is the verdict main() hands to the CI: drive it on a whole tree, its printed lines
    captured so a refusal line never reaches the selftest output. Plus a rule directory that is a
    regular file. Returns the number of controls run."""
    cases = (
        ("verdict: clean tree passes check_tree", {}, True),
        ("verdict: one R-A include fails check_tree",
         {"src/platform/probe.cpp": "#include <glintfx/draw2d/texture_2d.hpp>\n"}, False),
    )
    for index, (name, extra_files, expected) in enumerate(cases):
        root = os.path.join(scratch, f"verdict{index:03d}")
        os.makedirs(root)
        _write_tree(root, {**_BASE_TREE, **extra_files})
        with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
            got = check_tree(root)
        if got is not expected:
            failures.append(f"{name}: check_tree returned {got}, expected {expected}")
    root = os.path.join(scratch, "verdict-file-as-dir")
    os.makedirs(root)
    _write_tree(root, _BASE_TREE, omit=("src/core/",))
    with open(os.path.join(root, "src", "core"), "w", encoding="utf-8") as handle:
        handle.write("not a directory\n")
    problems, _counts = evaluate(root, _rule_by_label("R-C1"))
    if not any(p[1] == "src/core" and "is not a directory" in p[3] for p in problems):
        failures.append(f"floor: R-C1 src/core as a regular file: expected 'is not a directory', got {problems}")
    return len(cases) + 1


def run_selftest():
    """Every control runs on a fresh tree, every expected refusal must name its rule and reason,
    and the floors must go red for an absent or empty directory."""
    _selftest_entry_guard_control()
    scratch = tempfile.mkdtemp(prefix="glintfx-layer-direction-selftest-", dir=os.environ.get("TMPDIR"))
    failures = []
    verdict_count = 0
    try:
        index = 0
        for name, label, probe, content, expectation in _CONTROLS:
            index += 1
            problems = _run_control(scratch, index, label, probe, content, {})
            _judge_control(name, probe, expectation, problems, failures)
        for name, label, extra, expectation in _FLOOR_CONTROLS:
            index += 1
            problems = _run_control(scratch, index, label, "src/core/unused_probe.cpp", "", extra)
            if not any(expectation in p[3] for p in problems):
                failures.append(f"{name}: expected {expectation!r}, got {problems}")
        verdict_count = _verdict_controls(scratch, failures)
    finally:
        shutil.rmtree(scratch, ignore_errors=True)
    if failures:
        for line in failures:
            print(f"{SCRIPT_NAME} --selftest: FAILED {line}", file=sys.stderr)
        print(f"{SCRIPT_NAME} --selftest: FALHOU ({len(failures)} controls red)", file=sys.stderr)
        return False
    print(f"{SCRIPT_NAME} --selftest: {len(_CONTROLS) + len(_FLOOR_CONTROLS) + verdict_count} controls OK")
    return True


def main(argv):
    if argv == ["--selftest"]:
        return 0 if run_selftest() else 1
    if len(argv) != 1:
        print(f"{SCRIPT_NAME}: usage: {SCRIPT_NAME} <source-root-directory> | --selftest", file=sys.stderr)
        return 2
    if not os.path.isdir(argv[0]):
        print(f"{SCRIPT_NAME}: directory not found: {argv[0]}", file=sys.stderr)
        return 2
    check("layer direction gate on the tree", check_tree(argv[0]))
    return 0


# Set to True only by _selftest_entry_guard_control(), after its controls pass; it is the
# first statement of the selftest entry. _check_selftest_ran() reads it once main() is done:
# a --selftest that never reached the selftest entry exits 1, naming the missing dispatch.
_SELFTEST_RAN = False

# The __main__ block as it must stand in this file; the control compares its ast.dump with the real one.
_MAIN_BLOCK_SOURCE = '''\
if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
'''


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached the selftest entry (a dispatch
    removed, or arguments refused) must not exit with the status of the refusal."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print(f"{SCRIPT_NAME}: FALHOU: --selftest não rodou o selftest "
              "(o main não o despachou ou recusou os argumentos)", file=sys.stderr)
        sys.exit(1)


def _wiring_mismatch():
    """Reads this file with ast. Returns None when the wiring is the expected one, else the reason:
    (1) exactly one top-level `if __name__ == "__main__"` block, equal to _MAIN_BLOCK_SOURCE, so the
    guard is a direct statement on every exit path; (2) the selftest entry calls the control
    as its first statement."""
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
    entries = [node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == "run_selftest"]
    if len(entries) != 1 or not entries[0].body:
        return "a entrada do selftest está ausente ou vazia"
    body = entries[0].body
    if isinstance(body[0], ast.Expr) and isinstance(body[0].value, ast.Constant) and isinstance(body[0].value.value, str):
        body = body[1:]
    control_call = ast.dump(ast.parse("_selftest_entry_guard_control()").body[0])
    if not body or ast.dump(body[0]) != control_call:
        return "a entrada do selftest não chama o controle como primeira instrução"
    return None


def _selftest_entry_guard_control():
    """GUARDA DA ENTRADA, in process (no child process): the guard fires on the argv cases
    below, and the wiring of this file is the expected one. Exits 1 naming the control."""
    import contextlib
    import io

    cases = (
        ("não rodou", [SCRIPT_NAME, "--selftest"], False, 1,
         f"{SCRIPT_NAME}: FALHOU: --selftest não rodou o selftest "
         "(o main não o despachou ou recusou os argumentos)\n"),
        ("rodou", [SCRIPT_NAME, "--selftest"], True, None, ""),
        ("sem --selftest", [SCRIPT_NAME], False, None, ""),
        ("--selftest só no lugar do nome do script", ["--selftest"], False, None, ""),
    )
    saved = globals()["_SELFTEST_RAN"]
    failure = None if saved is False else f"sentinela ligada antes do selftest: {saved!r}"
    expected_labels = ("não rodou", "rodou", "sem --selftest", "--selftest só no lugar do nome do script")
    if failure is None and tuple(case[0] for case in cases) != expected_labels:
        failure = f"lista de casos alterada: {[case[0] for case in cases]!r}"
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
        sys.exit(main(sys.argv[1:]))
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
