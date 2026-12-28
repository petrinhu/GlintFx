#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_c_heap_confined.py - S5C-OPEN-NOTHING-MADE, revisao R2 (A4): the test that proves a refusal
# of open() keeps no memory counts the operator new of its binary and the C heap that the library
# grows its arrays on (core/heap_c.hpp). That count is only a proof if nothing in src/ reaches the C
# heap by another door. This gate reproves it on the source: the malloc family
# (malloc, calloc, realloc, aligned_alloc, free, and the other allocators that hand out C heap
# memory: strdup, strndup, posix_memalign, valloc, pvalloc, memalign, _aligned_malloc, _aligned_free,
# _strdup, with or without the std:: or :: prefix) may be called only in src/core/heap_c.cpp, the one
# seam file.
#
# A comment is not a call: `//` comments and `/* */` blocks are blanked before the match, so the
# prose of a header that names a function does not trip the gate.
#
# GODS_LAWS.md GL-40 (piso de varredura nao-vazia): a scan that reads 0 source files "passes" by
# accident, never by proof, so this gate refuses an empty scan. --selftest proves the gate bites: an
# in-memory fixture with a malloc is caught, the allowed file is not, and an empty scan fails.
#
# Usage:
#   check_c_heap_confined.py <raiz-do-repo>
#   check_c_heap_confined.py --selftest

import contextlib
import io
import re
import sys
import tempfile
from pathlib import Path

ALLOWED = "src/core/heap_c.cpp"
SOURCE_SUFFIXES = (".cpp", ".hpp", ".h", ".cc", ".cxx", ".inl", ".c")
CALL = re.compile(
    r"(?<![\w.>])(?:std::|::)?"
    r"(malloc|calloc|realloc|aligned_alloc|free|strdup|strndup|posix_memalign|valloc|pvalloc"
    r"|memalign|_aligned_malloc|_aligned_free|_strdup)\s*\("
)
LINE_COMMENT = re.compile(r"//[^\n]*")
BLOCK_COMMENT = re.compile(r"/\*.*?\*/", re.DOTALL)


def blank_comments(text):
    text = BLOCK_COMMENT.sub(lambda m: "\n" * m.group(0).count("\n"), text)
    return LINE_COMMENT.sub("", text)


def offending_lines(text):
    found = []
    for number, line in enumerate(blank_comments(text).splitlines(), start=1):
        if CALL.search(line):
            found.append((number, line.strip()))
    return found


def scan_tree(root):
    src = root / "src"
    scanned = 0
    offenders = []
    if src.is_dir():
        for path in sorted(src.rglob("*")):
            if not path.is_file() or path.suffix not in SOURCE_SUFFIXES:
                continue
            scanned += 1
            rel = path.relative_to(root).as_posix()
            if rel == ALLOWED:
                continue
            for number, line in offending_lines(path.read_text(encoding="utf-8")):
                offenders.append((rel, number, line))
    return scanned, offenders


def run_gate(root):
    scanned, offenders = scan_tree(Path(root))
    print(f"varridos={scanned} arquivos de src/ (permitido: {ALLOWED}), ofensores={len(offenders)}")
    if scanned == 0:
        print("FALHOU: varredura vazia (0 arquivos de src/); um portao que nao le nada nao prova nada")
        return 1
    for rel, number, line in offenders:
        print(f"FALHOU: {rel}:{number}: chamada da familia malloc fora da costura: {line}")
    if offenders:
        return 1
    print("check_c_heap_confined: 0 chamada(s) fora da costura")
    return 0


def selftest():
    _selftest_entry_guard_control()
    failures = []
    fixtures = []

    def probe(text):
        fixtures.append(text)
        return offending_lines(text)

    if not probe("kept = std::malloc(65536);\n"):
        failures.append("fixture com std::malloc nao foi pega")
    if not probe("auto *p = realloc(block, bytes);\n"):
        failures.append("fixture com realloc nu nao foi pega")
    if not probe("    ::free(block);\n"):
        failures.append("fixture com ::free nao foi pega")
    if probe("return heap_c::reallocate(block, bytes);\n"):
        failures.append("chamada pela costura foi pega como ofensor")
    if probe("// malloc(65536) is named in prose only\n"):
        failures.append("comentario foi pego como chamada")
    if probe("free_atlas_array(memory, array);\n"):
        failures.append("identificador free_atlas_array foi pego como free")
    if not probe("auto *copy = strdup(source);\n"):
        failures.append("fixture com strdup nu nao foi pega")
    if not probe("auto *copy = strndup(source);\n"):
        failures.append("fixture com strndup nu nao foi pega")
    if not probe("auto *copy = posix_memalign(source);\n"):
        failures.append("fixture com posix_memalign nu nao foi pega")
    if not probe("auto *copy = valloc(source);\n"):
        failures.append("fixture com valloc nu nao foi pega")
    if not probe("auto *copy = pvalloc(source);\n"):
        failures.append("fixture com pvalloc nu nao foi pega")
    if not probe("auto *copy = memalign(source);\n"):
        failures.append("fixture com memalign nu nao foi pega")
    if not probe("auto *copy = _aligned_malloc(source);\n"):
        failures.append("fixture com _aligned_malloc nu nao foi pega")
    if not probe("auto *copy = _aligned_free(source);\n"):
        failures.append("fixture com _aligned_free nu nao foi pega")
    if not probe("auto *copy = _strdup(source);\n"):
        failures.append("fixture com _strdup nu nao foi pega")
    if not probe("auto *block = calloc(count, bytes);\n"):
        failures.append("fixture com calloc nu nao foi pega")
    if not probe("auto *block = aligned_alloc(alignment, bytes);\n"):
        failures.append("fixture com aligned_alloc nu nao foi pega")
    if probe("obj.free(block);\n"):
        failures.append("membro .free foi pego como chamada da libc")
    scanned, _ = scan_tree(Path("/nonexistent-c-heap-selftest-root"))
    if scanned != 0:
        failures.append("raiz inexistente nao deu varredura vazia")
    # run_gate is the verdict the ctest reads by its exit code: probe it on real trees, its output
    # captured so its own reproval lines never reach the FAIL_REGULAR_EXPRESSION of this selftest.
    for label, files, expected in (
        ("raiz sem src/ (piso)", {}, 1),
        ("ofensor em src/a.cpp", {"src/a.cpp": "void *p = malloc(1);\n"}, 1),
        ("malloc so na costura", {"src/core/heap_c.cpp": "void *p = malloc(1);\n"}, 0),
    ):
        fixtures.append(label)
        with tempfile.TemporaryDirectory() as root:
            for rel, text in files.items():
                path = Path(root) / rel
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(text, encoding="utf-8")
            with contextlib.redirect_stdout(io.StringIO()):
                rc = run_gate(root)
        if rc != expected:
            failures.append(f"run_gate em {label} deu rc {rc}, esperado {expected}")
    for failure in failures:
        print(f"FALHOU: {failure}")
    print(f"fixturas={len(fixtures)}")
    if not fixtures:
        print("FALHOU: selftest sem fixtura (zero casos nao prova nada)")
        return 1
    if failures:
        return 1
    print("check_c_heap_confined selftest: a fixture com malloc e pega, a costura e os comentarios nao")
    return 0


def main(argv):
    if len(argv) == 2 and argv[1] == "--selftest":
        return selftest()
    if len(argv) != 2:
        print("uso: check_c_heap_confined.py <raiz-do-repo> | --selftest", file=sys.stderr)
        return 2
    return run_gate(argv[1])


# Set to True by the entry-guard control (_selftest_entry_guard_control) as its
# last action, once every case passes; read by _check_selftest_ran() once main()
# is done. A --selftest that never reached the selftest (a dispatch removed, for
# example) exits 1 instead of 0.
_SELFTEST_RAN = False

_MAIN_BLOCK_EXPECTED = '''\
if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv))
    except SystemExit as exit_request:
        # sys.exit(0) or sys.exit(None) inside main() must not skip the guard.
        if exit_request.code in (None, 0):
            _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
'''


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached the selftest must not exit 0."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print("check_c_heap_confined.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)", file=sys.stderr)
        sys.exit(1)


def _selftest_entry_guard_control():
    """Entry-guard control (GUARDA DA ENTRADA), in process only: no child process.
    Checks that the guard fires where it must and stays silent elsewhere, and that
    the __main__ block of this file is exactly the expected one (read with ast).
    On success it sets the sentinel as its last action; it restores it in finally."""
    import ast
    import contextlib
    import io
    import os

    cases = (
        ("não rodou", ["check_c_heap_confined.py", "--selftest"], False, 1,
         "check_c_heap_confined.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)\n"),
        ("rodou", ["check_c_heap_confined.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["check_c_heap_confined.py"], False, None, ""),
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
        with open(os.path.abspath(__file__), encoding="utf-8") as source:
            tree = ast.parse(source.read())
        main_test = ast.dump(ast.parse('__name__ == "__main__"', mode="eval").body)
        mains = [node for node in tree.body if isinstance(node, ast.If) and ast.dump(node.test) == main_test]
        expected = ast.dump(ast.parse(_MAIN_BLOCK_EXPECTED).body[0])
        if len(mains) != 1:
            failure = f"blocos __main__ no fonte: {len(mains)}, esperado 1"
        elif ast.dump(mains[0]) != expected:
            failure = "bloco __main__ do fonte difere do esperado (a guarda pode não estar chamada)"
    if failure:
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    globals()["_SELFTEST_RAN"] = True
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e bloco __main__ exato)")


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv))
    except SystemExit as exit_request:
        # sys.exit(0) or sys.exit(None) inside main() must not skip the guard.
        if exit_request.code in (None, 0):
            _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
