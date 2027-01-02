#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_header_internal_ids.py - HEADER-INTERNAL-IDS: no public header names an internal
# identifier of the project. The consumer reads the installed headers and has no way to follow a
# law code, a decision code or a backlog item.
#
# Universe: `git ls-files` of include/ (.h, .hpp, .inl) and cmake/version_macros.hpp.in, the
# template of a generated installed header. The WHOLE text of each file is read: comments,
# static_assert messages and code alike.
#
# What is refused:
#   - the shapes of FAMILIES: law codes, the law file, decision codes, and the backlog prefixes
#     that name a trail or a slice;
#   - the label of a test cell, in the two forms a header cites one: after the name of a test
#     ("x_test, G6") and after the word cell or cells ("cells C14"). The same letter and digits
#     anywhere else (a byte C0, a warning C4146, a promise P3) are not a label;
#   - any hyphenated item ID of the ID column of the tables of TODO.md.
#
# Declared limits: a decision cited with no hyphen (D8) is not seen, because the same shape names
# sections of the documents the headers cite; an ID with no hyphen is an ordinary word and is not
# read. Citations of docs/ files are the subject of check_header_doc_refs.py, not of this gate.
#
# Modes:
#   --check <root>   scans the tracked tree under <root>; exits 1 on any identifier.
#   --selftest       builds temporary git repositories and checks each fixture's exit code and text.
#
# Floor (GL-40): no header, no line, no item ID read, or the template not tracked, fails.

import os
import re
import subprocess
import sys
import tempfile

from selftest_git_fence import make_fenced_scratch_dir
from selftest_scratch import remove_scratch

SCRIPT_NAME = "check_header_internal_ids.py"
HEADER_SUFFIXES = (".h", ".hpp", ".inl")
TEMPLATE = "cmake/version_macros.hpp.in"
BACKLOG = "TODO.md"

NOT_IN_A_WORD = r"(?<![A-Za-z0-9_])"
FAMILIES = (
    ("codigo de lei", re.compile(NOT_IN_A_WORD + r"(?:GL|GW|GM|L)-[0-9]+")),
    ("arquivo de leis", re.compile(r"GODS_LAWS")),
    ("codigo de decisao", re.compile(NOT_IN_A_WORD + r"D-(?:(?:W[A-Za-z0-9]*|LOG|LF)-|A)[0-9]+")),
    ("prefixo do backlog", re.compile(NOT_IN_A_WORD + r"(?:R2D-[A-Z]|C[EL]-[0-9]|W[0-9]+[a-z]?-[A-Z])[A-Za-z0-9-]*")),
    ("rotulo de celula de teste",
     re.compile(r"(?:_test(?:,\s*|\s+)|\b[Cc]ells?\s+)[A-Z][0-9]+[a-z]?(?![A-Za-z0-9_+])")),
)
HYPHENATED = re.compile(r"(?<![A-Za-z0-9_-])[A-Z][A-Za-z0-9]*(?:-[A-Za-z0-9]+)+")
ITEM_ID = re.compile(r"[A-Z][A-Za-z0-9]*(?:-[A-Za-z0-9]+)+\Z")
# A comment line that ends here may carry a test cell label on the next one.
BEFORE_A_LABEL = re.compile(r"(?:_test,?|\b[Cc]ells?)$")
# A line that ends in a hyphen carries an identifier split in two; this is the start of the next
# line that is dropped before the two halves are glued.
CONTINUATION = re.compile(r"^\s*(?://+|/\*+|\*)?\s*")


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


def tracked(root, *paths):
    listed = subprocess.run(
        ["git", "-C", root, "ls-files", "-z", "--", *paths], capture_output=True, check=False
    )
    if listed.returncode != 0:
        fail(f"'{root}' nao e um repositorio git; o universo do portao e o git")
    return [name.decode("utf-8") for name in listed.stdout.split(b"\0") if name]


def universe(root):
    headers = [path for path in tracked(root, "include") if path.endswith(HEADER_SUFFIXES)]
    if not headers:
        fail("piso (GL-40): zero cabecalhos rastreados em include/")
    if not tracked(root, TEMPLATE):
        fail(f"piso (GL-40): o molde de cabecalho '{TEMPLATE}' nao esta rastreado")
    return headers + [TEMPLATE]


def read_lines(root, rel):
    with open(os.path.join(root, rel), encoding="utf-8", errors="replace") as handle:
        return handle.read().splitlines()


def item_ids(root):
    """The hyphenated IDs of the ID column (the second) of every table row of TODO.md."""
    if not os.path.isfile(os.path.join(root, BACKLOG)):
        fail(f"piso (GL-40): '{BACKLOG}' ausente; sem ele nenhum ID de item e conferido")
    ids = set()
    for line in read_lines(root, BACKLOG):
        cells = line.split("|")
        if line.startswith("|") and len(cells) > 3 and ITEM_ID.match(cells[2].strip()):
            ids.add(cells[2].strip())
    if not ids:
        fail(f"piso (GL-40): zero IDs de item lidos de '{BACKLOG}'")
    return ids


def logical_lines(lines):
    """(line number, text): every line, plus the glue of the two ends of a line break that cuts an
    identifier in two (after a '-') or parts a test cell label from what announces it."""
    for number, line in enumerate(lines, 1):
        yield number, line
        head = line.rstrip()
        split_word = head.endswith("-")
        if number < len(lines) and (split_word or BEFORE_A_LABEL.search(head)):
            tail = CONTINUATION.sub("", lines[number], count=1)
            # Only the two words at the break are kept, so nothing else is counted twice.
            joint = "" if split_word else " "
            yield number, head.split()[-1] + joint + (tail.split() or [""])[0]


def found_in(text, ids):
    """(kind, identifier) for every internal identifier in one logical line."""
    for kind, pattern in FAMILIES:
        for match in pattern.finditer(text):
            yield kind, match.group(0)
    for match in HYPHENATED.finditer(text):
        parts = match.group(0).split("-")
        for size in range(len(parts), 1, -1):
            name = "-".join(parts[:size])
            if name in ids:
                yield "ID de item do backlog", name
                break


def check_tree(root):
    headers = universe(root)
    ids = item_ids(root)
    swept = 0
    findings = {}
    for rel in headers:
        lines = read_lines(root, rel)
        swept += len(lines)
        for number, text in logical_lines(lines):
            for kind, name in found_in(text, ids):
                findings.setdefault((rel, number, name), kind)
    if swept == 0:
        fail("piso (GL-40): zero linhas varridas")
    for (rel, number, name), kind in sorted(findings.items()):
        print(f"{rel}:{number}: {kind}: {name}", file=sys.stderr)
    summary = f"{len(headers)} cabecalhos, {swept} linhas, {len(ids)} IDs de item"
    if findings:
        fail(f"REPROVADO: {len(findings)} identificador(es) interno(s) em cabecalho publico ({summary})")
    print(f"{SCRIPT_NAME}: OK, nenhum identificador interno ({summary})")
    return 0


# --- selftest ---------------------------------------------------------------------------------

CLEAN_HEADER = (
    "// SPDX-License-Identifier: AGPL-3.0-or-later\n"
    "// Additional permission: see STEAMWORKS-EXCEPTION.md\n"
    "// UTF-8 up to U+10FFFF, CRC-32, D-pad, GL_TRIANGLES, rules R4 and P3, x = n-1, Z = P-1.\n"
    "// A trivially-\n"
    "// copyable type, GL-style.\n"
    "// bytes C0, C1 and F4 90, warning C4146, paper P0811, a cell of the atlas, x_test (P3).\n"
    "#pragma once\n"
)
FIXTURE_BASE = {
    "TODO.md": "| WSJF | ID | Onda |\n|---|---|---|\n| 1 | CORE-THING | W9 |\n",
    TEMPLATE: "#pragma once\n",
    "include/glintfx/a.hpp": CLEAN_HEADER,
    "src/a.cpp": "// GL-19 outside include/ is not the subject of this gate.\n",
}
HEADER = "include/glintfx/a.hpp"


def red(line, name):
    return ({HEADER: CLEAN_HEADER + line + "\n"}, (), 1, name)


# name -> (files replaced or added, files removed, expected exit code, text the output must carry)
CASES = {
    "limpo com parecidos legitimos": ({}, (), 0, "OK, nenhum identificador interno"),
    "lei do projeto": red("// see GL-19.", f"{HEADER}:8: codigo de lei: GL-19"),
    "lei global": red("/* L-32 */", "codigo de lei: L-32"),
    "arquivo de leis": red("// GODS_LAWS.md", "arquivo de leis: GODS_LAWS"),
    "decisao da onda": red("// (D-W8-354)", "codigo de decisao: D-W8-354"),
    "decisao do plano": red("// (D-WP1-0211)", "codigo de decisao: D-WP1-0211"),
    "decisao sem numero de onda": red("// D-LOG-2, D-A8", "codigo de decisao: D-A8"),
    "trilha": red("// For R2D-TEXTURE.", "prefixo do backlog: R2D-TEXTURE"),
    "item numerado": red("// since CL-3", "prefixo do backlog: CL-3"),
    "item do TODO": red("// from CORE-THING on", "ID de item do backlog: CORE-THING"),
    "item do TODO com sufixo": red("// CORE-THING-based", "ID de item do backlog: CORE-THING"),
    "dentro de static_assert": red('static_assert(true, "GL-26: x");', "codigo de lei: GL-26"),
    "partido pela quebra de linha": red("// see D-W8-\n// 354.", f"{HEADER}:8: codigo de decisao: D-W8-354"),
    "rotulo depois do nome do teste": red("// (a_facade_test, G6).", "teste: _test, G6"),
    "rotulo de celulas": red("// (cells C14 and C17)", "teste: cells C14"),
    "rotulo partido depois do teste": red("// (a_facade_test,\n// G6).", f"{HEADER}:8: rotulo de celula de teste"),
    "rotulo partido depois de cells": red("// (cells\n// C14)", f"{HEADER}:8: rotulo de celula de teste"),
    "no molde gerado": ({TEMPLATE: "// GL-19\n"}, (), 1, f"{TEMPLATE}:1: codigo de lei: GL-19"),
    "piso sem cabecalho": ({}, (HEADER,), 1, "zero cabecalhos"),
    "piso sem molde": ({}, (TEMPLATE,), 1, "nao esta rastreado"),
    "piso sem TODO": ({}, ("TODO.md",), 1, "ausente"),
    "piso TODO sem ID": ({"TODO.md": "nada\n"}, (), 1, "zero IDs"),
    "piso cabecalho vazio": ({HEADER: "", TEMPLATE: ""}, (), 1, "zero linhas"),
}


def run_child(root):
    completed = subprocess.run(
        [sys.executable, os.path.abspath(__file__), "--check", root],
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        check=False,
    )
    return completed.returncode, completed.stdout + completed.stderr


def make_repo(base, changed, removed):
    root = tempfile.mkdtemp(prefix="caso-", dir=base)
    for name, text in {**FIXTURE_BASE, **changed}.items():
        if name in removed:
            continue
        path = os.path.join(root, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(text)
    subprocess.run(["git", "-C", root, "init", "-q"], check=True)
    subprocess.run(["git", "-C", root, "add", "-A"], check=True)
    return root


def run_cases(base):
    failures = []
    # The folder with no repository goes first: nothing above it is a work tree for git (fence).
    outcomes = [("fora de repositorio git", 1, "nao e um repositorio git", run_child(base))]
    for name, (changed, removed, code, text) in CASES.items():
        outcomes.append((name, code, text, run_child(make_repo(base, changed, removed))))
    for name, code, text, (got, output) in outcomes:
        if got != code or text not in output:
            failures.append(f"{name}: rc={got} (esperado {code}), faltou '{text}'\n{output}")
        else:
            print(f"OK {name}")
    if failures:
        print("\n".join(failures), file=sys.stderr)
        fail(f"FALHOU selftest: {len(failures)} de {len(outcomes)} casos")
    print(f"{SCRIPT_NAME}: selftest OK ({len(outcomes)} casos)")
    return 0


def selftest():
    base = make_fenced_scratch_dir("hii-selftest-", os.environ.get("TMPDIR"))
    try:
        return run_cases(base)
    finally:
        remove_scratch(base)


def main(argv):
    if argv == ["--selftest"]:
        return selftest()
    if len(argv) == 2 and argv[0] == "--check":
        return check_tree(argv[1])
    print(f"uso: {SCRIPT_NAME} --check <raiz> | --selftest", file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
