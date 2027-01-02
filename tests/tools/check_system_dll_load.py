#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_system_dll_load.py - DXCORE-LOAD-SYSTEM32: every library the framework loads at run time
# comes from the Windows system directory. In src/ and include/, every use of a LoadLibrary* name
# must be a LoadLibraryExW call that carries LOAD_LIBRARY_SEARCH_SYSTEM32 in its own argument list.
#
# Comments and the contents of string and character literals are blanked before the search, so prose
# that names a function is not a call, and a flag named in a comment does not count as passed.
# GetModuleHandle* is left out: it only finds a module that is already loaded and loads nothing.
#
# GODS_LAWS.md GL-40 (piso de varredura nao-vazia): 0 source files read fails, and 0 load calls
# found fails too. --selftest seeds the refused shapes and the accepted ones on real trees.
#
# Usage:
#   check_system_dll_load.py <repo-root-directory>
#   check_system_dll_load.py --selftest

import contextlib
import io
import re
import sys
import tempfile
from pathlib import Path

SCRIPT_NAME = "check_system_dll_load.py"
SCAN_DIRS = ("src", "include")
SOURCE_SUFFIXES = (".cpp", ".hpp", ".h", ".cc", ".cxx", ".inl", ".c")

# One pass over the text, so a `//` inside a string is not a comment and a quote inside a comment
# is not a string. `keep` is a number with its digit separators (1'000'000), which is code.
NOT_CODE = re.compile(
    r"//[^\n]*"
    r"|/\*.*?\*/"
    r'|(?<![A-Za-z0-9_])(?:u8|[uUL])?R"(?P<delimiter>[^()\\\s]{0,16})\(.*?\)(?P=delimiter)"'
    r'|"(?:\\.|[^"\\\n])*"'
    r"|(?P<keep>\b\d[\w']*)"
    r"|'(?:\\.|[^'\\\n])+'",
    re.DOTALL,
)
LOAD_NAME = re.compile(r"\bLoadLibrary\w*")
SYSTEM_ONLY_FLAG = re.compile(r"\bLOAD_LIBRARY_SEARCH_SYSTEM32\b")
ACCEPTED_NAME = "LoadLibraryExW"


def blank_not_code(text):
    return NOT_CODE.sub(
        lambda match: match.group("keep") or "\n" * match.group(0).count("\n") or " ", text
    )


def call_arguments(code, start):
    """The text between the parentheses that open at `start` (blanks skipped), or None."""
    opening = start
    while opening < len(code) and code[opening].isspace():
        opening += 1
    if not code.startswith("(", opening):
        return None
    depth = 0
    for position in range(opening, len(code)):
        depth += {"(": 1, ")": -1}.get(code[position], 0)
        if depth == 0:
            return code[opening + 1 : position]
    return None


def is_system_only(name, arguments):
    return name == ACCEPTED_NAME and bool(arguments and SYSTEM_ONLY_FLAG.search(arguments))


def load_uses(text):
    """(line, name, accepted) for every LoadLibrary* name left in the code."""
    code = blank_not_code(text)
    return [
        (
            code.count("\n", 0, match.start()) + 1,
            match.group(0),
            is_system_only(match.group(0), call_arguments(code, match.end())),
        )
        for match in LOAD_NAME.finditer(code)
    ]


def source_files(root):
    return sorted(
        path
        for directory in SCAN_DIRS
        for path in (root / directory).rglob("*")
        if path.is_file() and path.suffix in SOURCE_SUFFIXES
    )


def scan_tree(root):
    files = source_files(root)
    uses = 0
    offenders = []
    for path in files:
        for line, name, accepted in load_uses(path.read_text(encoding="utf-8")):
            uses += 1
            if not accepted:
                offenders.append((path.relative_to(root).as_posix(), line, name))
    return len(files), uses, offenders


def run_gate(root):
    scanned, uses, offenders = scan_tree(Path(root))
    print(f"varridos={scanned} arquivos de src/ e include/, cargas={uses}, ofensores={len(offenders)}")
    if scanned == 0:
        print(f"FALHOU: varredura vazia (0 arquivos de src/ e include/ sob {root})")
        return 1
    if uses == 0:
        print(f"FALHOU: nenhuma carga de biblioteca achada em {scanned} arquivos; nada foi conferido")
        return 1
    for rel, line, name in offenders:
        print(f"FALHOU: {rel}:{line}: {name} sem LOAD_LIBRARY_SEARCH_SYSTEM32 em LoadLibraryExW")
    return 1 if offenders else 0


GOOD_CALL = 'HMODULE m = ::LoadLibraryExW(L"a.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);\n'

# (label, files, expected exit code, expected offender count)
SELFTEST_CASES = (
    ("nome largo", {"src/a.cpp": 'auto m = ::LoadLibraryW(L"a.dll");\n'}, 1, 1),
    ("nome estreito", {"src/a.cpp": 'auto m = ::LoadLibraryA("a.dll");\n'}, 1, 1),
    ("flags zero", {"src/a.cpp": 'auto m = LoadLibraryExW(L"a.dll", nullptr, 0);\n'}, 1, 1),
    (
        "chamada quebrada em linhas",
        {"src/a.cpp": 'auto m = LoadLibraryExW(\n    L"a.dll",\n    nullptr,\n    0);\n'},
        1,
        1,
    ),
    (
        "flag so em comentario",
        {"src/a.cpp": 'auto m = LoadLibraryExW(L"a.dll", nullptr, 0 /* LOAD_LIBRARY_SEARCH_SYSTEM32 */);\n'},
        1,
        1,
    ),
    (
        "flag na chamada vizinha",
        {"src/a.cpp": 'auto m = LoadLibraryW(L"a.dll");\n' + GOOD_CALL},
        1,
        1,
    ),
    ("nome sem chamada", {"src/a.cpp": GOOD_CALL + "auto *f = &::LoadLibraryW;\n"}, 1, 1),
    ("ofensor em include/", {"include/a.hpp": 'inline auto m = LoadLibraryW(L"a.dll");\n'}, 1, 1),
    ("separador de digito antes", {"src/a.cpp": "int n = 1'000;\nauto m = LoadLibraryW(x);\nchar c = 'y';\n"}, 1, 1),
    ("carga certa", {"src/a.cpp": GOOD_CALL}, 0, 0),
    (
        "carga certa em linhas",
        {"src/a.cpp": 'auto m = LoadLibraryExW(\n    path(L"a.dll"),\n    nullptr,\n    LOAD_LIBRARY_SEARCH_SYSTEM32);\n'},
        0,
        0,
    ),
    (
        "nome so em comentario e em texto",
        {"src/a.cpp": '// LoadLibraryW\n/* LoadLibraryA( */\nauto s = "LoadLibraryW(x)";\n' + GOOD_CALL},
        0,
        0,
    ),
    ("sem src/ nem include/ (piso)", {}, 1, 0),
    ("sem carga nenhuma (piso)", {"src/a.cpp": "int n = 0; // LoadLibraryW\n"}, 1, 0),
)


def selftest_case_failure(label, files, expected_rc, expected_offenders):
    with tempfile.TemporaryDirectory() as root:
        for rel, text in files.items():
            path = Path(root) / rel
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text, encoding="utf-8")
        # The verdict the ctest reads is the exit code; the gate's own reproval lines are captured
        # so they never reach the FAIL_REGULAR_EXPRESSION of this selftest.
        with contextlib.redirect_stdout(io.StringIO()):
            rc = run_gate(root)
        _, _, offenders = scan_tree(Path(root))
    if (rc, len(offenders)) == (expected_rc, expected_offenders):
        return None
    return f"{label}: rc {rc} e {len(offenders)} ofensor(es), esperado {expected_rc} e {expected_offenders}"


def selftest():
    failures = [failure for case in SELFTEST_CASES if (failure := selftest_case_failure(*case))]
    for failure in failures:
        print(f"FALHOU: {failure}")
    print(f"fixturas={len(SELFTEST_CASES)}")
    if not SELFTEST_CASES or failures:
        return 1
    print(f"{SCRIPT_NAME} selftest: as formas recusadas sao pegas, as aceitas passam, o vazio reprova")
    return 0


def main(argv):
    if len(argv) == 2 and argv[1] == "--selftest":
        return selftest()
    if len(argv) != 2:
        print(f"uso: {SCRIPT_NAME} <raiz-do-repo> | --selftest", file=sys.stderr)
        return 2
    return run_gate(argv[1])


if __name__ == "__main__":
    sys.exit(main(sys.argv))
