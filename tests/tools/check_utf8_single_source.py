#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_utf8_single_source.py - AC4 of PUBLIC-UTF8-CHECK (W9), as amended by ADENDO 1 (24/12/2026).
#
# The UTF-8 validation logic has exactly one home: src/core/text/.
#
#   (a) Under include/glintfx/platform/ and src/platform/, none of the validation atoms may be
#       defined, and neither may gltfx_utf8_is_valid nor gltfx_utf8_validate. No exemptions.
#   (b) Anywhere else in include/ and src/, outside src/core/text/, the same names may not be
#       defined either, except the closed allowlist below: exactly two entries, keyed by path and
#       by the exact parameter list. Both are walkers that step across text and do not validate
#       it (the comment of cursor_ops.hpp says so). An allowlist entry that no longer finds its
#       target is itself a violation, so the list cannot rot.
#   (c) src/core/text/ must hold at least one definition (GL-40: a gate that finds nothing is
#       not a pass).
#   (d) --selftest builds five temporary trees under TMPDIR and proves the rules bite: copies in
#       platform/ and in gfss/ are refused, a third utf8_sequence_length in gfss/ is refused, an
#       orphan allowlist entry is refused, and the real tree passes.
#
# The literal 0x10FFFF is not looked at (escape_decode.cpp:83 is a separate, out-of-slice matter).
#
# Usage: check_utf8_single_source.py <repo-root>
#        check_utf8_single_source.py --selftest <scratch-dir> <repo-root>

import pathlib
import re
import sys
import tempfile

HOME = "src/core/text/"
PLATFORM_DIRS = ("include/glintfx/platform/", "src/platform/")
ATOMS = ("is_valid_utf8", "utf8_shape_of_lead", "append_continuations",
         "is_scalar_value", "utf8_sequence_length")
PUBLIC_NAMES = ("gltfx_utf8_is_valid", "gltfx_utf8_validate")
ALL_NAMES = ATOMS + PUBLIC_NAMES

# (path, exact parameter list after whitespace normalisation).
ALLOWLIST = (
    ("src/gfss/escape_decode.cpp", "std::string_view text, std::size_t pos"),
    ("src/gfss/cursor_ops.hpp", "unsigned char lead_byte"),
)

DEFINITION = re.compile(
    r"^\s*(?:\[\[nodiscard\]\]\s*)?(?:inline\s+|static\s+|constexpr\s+|noexcept\s+)*"
    r"[A-Za-z_][\w:<>,\s\*&]*?\b(" + "|".join(ALL_NAMES) + r")\s*\(([^)]*)\)\s*(?:noexcept\s*)?\{"
)


def normalise(params):
    return " ".join(params.split())


def definitions_in(root):
    """Yield (rel_path, line_number, name, normalised_params, line_text) for each definition."""
    for base in ("include", "src"):
        for path in sorted((root / base).rglob("*")):
            if path.suffix not in (".hpp", ".cpp", ".h", ".c") or not path.is_file():
                continue
            rel = path.relative_to(root).as_posix()
            lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
            for number, line in enumerate(lines, 1):
                match = DEFINITION.match(line)
                if match:
                    yield rel, number, match.group(1), normalise(match.group(2)), line.strip()


def evaluate(root):
    """Return (violations, home_count, used_allowlist_entries)."""
    violations, home_count, used = [], 0, set()
    for rel, number, name, params, text in definitions_in(root):
        where = f"{rel}:{number}: {text}"
        if rel.startswith(HOME):
            home_count += 1
            continue
        if rel.startswith(PLATFORM_DIRS):
            violations.append(f"FORA de src/core/text, em plataforma (sem excecao): {where}")
            continue
        if name in ATOMS and (rel, params) in ALLOWLIST:
            used.add((rel, params))
            continue
        violations.append(f"FORA de src/core/text: {where}")
    for entry in ALLOWLIST:
        if entry not in used:
            violations.append(f"isencao orfa, sem alvo na arvore: {entry[0]} ({entry[1]})")
    if home_count == 0:
        violations.append("ZERO definicoes em src/core/text - o portao nao viu o atomo (GL-40)")
    return violations, home_count


def report(root):
    violations, home_count = evaluate(root)
    for line in violations:
        print(f"check_utf8_single_source.py: {line}", file=sys.stderr)
    if violations:
        print(f"check_utf8_single_source.py: REPROVADO ({len(violations)} violacao(oes))", file=sys.stderr)
        return 1
    print(f"check_utf8_single_source.py: OK, {home_count} definicao(oes) em src/core/text, nenhuma fora")
    return 0


def write(root, rel, text):
    target = root / rel
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(text, encoding="utf-8")


def tree_with(scratch, name, real_root, extra):
    """Copy only include/ and src/ of the real tree into a temp dir, then add the extra files."""
    root = scratch / name
    for base in ("include", "src"):
        source = real_root / base
        if source.exists():
            import shutil
            shutil.copytree(source, root / base, dirs_exist_ok=True)
    for rel, text in extra.items():
        write(root, rel, text)
    return root


def selftest(scratch, real_root):
    copy_scalar = "bool is_scalar_value(unsigned code) noexcept {\n    return code <= 0x10FFFF;\n}\n"
    gfss_third = "std::size_t utf8_sequence_length(std::string_view text, std::size_t pos) noexcept {\n    return 1;\n}\n"
    cases = [
        ("platform_copy", {"src/platform/copia.cpp": copy_scalar}, False),
        ("gfss_copy", {"src/gfss/copia.cpp": copy_scalar}, False),
        ("gfss_third_walker", {"src/gfss/terceiro.cpp": "std::size_t utf8_sequence_length(std::string_view a, std::size_t b) noexcept {\n    return 1;\n}\n"}, False),
    ]
    failures = []
    for name, extra, expect_pass in cases:
        root = tree_with(scratch, name, real_root, extra)
        violations, _ = evaluate(root)
        if bool(violations) == expect_pass:
            failures.append(name)
    orphan_root = scratch / "orphan"
    for base in ("include", "src"):
        if (real_root / base).exists():
            import shutil
            shutil.copytree(real_root / base, orphan_root / base, dirs_exist_ok=True)
    (orphan_root / "src/gfss/escape_decode.cpp").unlink(missing_ok=True)
    violations, _ = evaluate(orphan_root)
    if not any("isencao orfa" in v for v in violations):
        failures.append("orphan_entry")
    if evaluate(real_root)[0]:
        failures.append("real_tree")
    if failures:
        print(f"check_utf8_single_source.py: autoteste REPROVADO: {failures}", file=sys.stderr)
        return 1
    print("check_utf8_single_source.py: autoteste OK (5 casos)")
    return 0


def main(argv):
    if argv[1:] == ["--selftest"]:
        # Bare form used by preci's blob stage: the repository root is the one this script lives in.
        root = pathlib.Path(__file__).resolve().parents[2]
        with tempfile.TemporaryDirectory(prefix="glintfx-utf8-single-source-") as scratch:
            return selftest(pathlib.Path(scratch), root)
    if len(argv) == 2:
        return report(pathlib.Path(argv[1]))
    if len(argv) == 4 and argv[1] == "--selftest":
        with tempfile.TemporaryDirectory(dir=argv[2]) as scratch:
            return selftest(pathlib.Path(scratch), pathlib.Path(argv[3]))
    print("usage: check_utf8_single_source.py <repo-root> | --selftest <scratch> <repo-root>", file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
