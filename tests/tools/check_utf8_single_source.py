#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# check_utf8_single_source.py - AC4 of PUBLIC-UTF8-CHECK (W9).
#
# The UTF-8 validation logic must have exactly one home: src/core/text/. This gate scans
# include/ and src/ for a definition of any of the validation atoms outside that folder, and
# refuses if it finds one. It also refuses when it counts ZERO definitions inside src/core/text/
# (GODS_LAWS.md GL-40: a gate that finds nothing is not a pass).
#
# It deliberately does not look for the literal 0x10FFFF: that literal also appears in
# src/gfss/escape_decode.cpp, which validates an escape code point and is out of this slice.
#
# Usage: check_utf8_single_source.py <repo-root>

import pathlib
import re
import sys

HOME = pathlib.PurePosixPath("src/core/text")
ATOMS = ("is_valid_utf8", "utf8_shape_of_lead", "append_continuations",
         "is_scalar_value", "utf8_sequence_length")
DEFINITION = re.compile(
    r"^\s*(?:\[\[nodiscard\]\]\s*)?(?:inline\s+|static\s+|constexpr\s+|noexcept\s+)*"
    r"[A-Za-z_][\w:<>,\s\*&]*?\b(" + "|".join(ATOMS) + r")\s*\([^;]*\)\s*(?:noexcept\s*)?\{"
)


def scan(root):
    found_home, found_outside = [], []
    for base in ("include", "src"):
        for path in sorted((root / base).rglob("*")):
            if path.suffix not in (".hpp", ".cpp", ".h", ".c") or not path.is_file():
                continue
            rel = pathlib.PurePosixPath(path.relative_to(root).as_posix())
            text = path.read_text(encoding="utf-8", errors="replace").splitlines()
            for number, line in enumerate(text, 1):
                if DEFINITION.match(line):
                    hit = f"{rel}:{number}: {line.strip()}"
                    (found_home if rel.is_relative_to(HOME) else found_outside).append(hit)
    return found_home, found_outside


def main(argv):
    if len(argv) != 2:
        print("usage: check_utf8_single_source.py <repo-root>", file=sys.stderr)
        return 2
    root = pathlib.Path(argv[1])
    home, outside = scan(root)
    for hit in outside:
        print(f"check_utf8_single_source.py: FORA de src/core/text: {hit}", file=sys.stderr)
    if not home:
        print("check_utf8_single_source.py: ZERO definicoes em src/core/text - o portao nao viu o atomo (GL-40)",
              file=sys.stderr)
    if outside or not home:
        print(f"check_utf8_single_source.py: REPROVADO ({len(outside)} fora, {len(home)} dentro)", file=sys.stderr)
        return 1
    print(f"check_utf8_single_source.py: OK, {len(home)} definicao(oes) em src/core/text, nenhuma fora")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
