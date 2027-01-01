#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_diag_registry.py - gate of the diagnostic registry (DIAG-D1,
# docs/decisions/adr-registro-de-diagnosticos.md).
#
#   (a) every file of docs/diagnostics/ is well formed (tools/diag_registry.py validates it);
#   (b) the generated files are what the registry renders today: a hand edit fails;
#   (c) the registry only grows: tests/diag_frozen_ids.txt and the registry hold the same
#       identifiers, with the same name and the same error code;
#   (d) zero identifiers, on either side, is a failure (GL-40).
#
# Usage:
#   check_diag_registry.py <repo-root>
#   check_diag_registry.py --selftest
#
# --selftest copies the registry, its outputs and the frozen list into temporary trees, damages
# one thing in each and requires the gate to fail FOR THAT REASON; the untouched copy must pass.

import re
import shutil
import sys
import tempfile
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))

import diag_registry  # noqa: E402  (the path above has to come first)

SCRIPT_NAME = "check_diag_registry.py"
FROZEN = "tests/diag_frozen_ids.txt"
_FROZEN_LINE = re.compile(r"^(GF\d{4}) ([a-z][a-z0-9_]*) ([a-z][a-z0-9_]*)$")


def read_frozen(root):
    """({number: (name, code)}, errors) of the frozen list."""
    path = root / FROZEN
    if not path.is_file():
        return {}, [f"{FROZEN}: missing"]
    frozen, errors = {}, []
    for line in path.read_text(encoding="utf-8").splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        match = _FROZEN_LINE.match(line)
        if not match:
            errors.append(f"{FROZEN}: malformed line: {line!r}")
        elif match.group(1) in frozen or match.group(2) in {name for name, _ in frozen.values()}:
            errors.append(f"{FROZEN}: repeated number or name: {line!r}")
        else:
            frozen[match.group(1)] = (match.group(2), match.group(3))
    return frozen, errors


def append_only_errors(frozen, entries):
    registry = {entry["id"]: (entry["name"], entry["code"]) for entry in entries}
    errors = []
    for number, pair in sorted(frozen.items()):
        if number not in registry:
            errors.append(f"{number}: published identifier has no file in the registry")
        elif registry[number] != pair:
            errors.append(f"{number}: published as {pair}, the registry now says {registry[number]}")
    for number in sorted(set(registry) - set(frozen)):
        errors.append(f"{number}: not in the frozen list; append it to {FROZEN}")
    return errors


def evaluate(root):
    """(errors, identifiers in the registry, identifiers in the frozen list)."""
    entries, errors = diag_registry.load_registry(root)
    frozen, frozen_errors = read_frozen(root)
    errors = errors + frozen_errors
    if not entries:
        errors.append("ZERO identifiers read from the registry")
    if not frozen:
        errors.append("ZERO identifiers read from the frozen list")
    errors += append_only_errors(frozen, entries)
    if entries:
        errors += diag_registry.stale_outputs(root, entries)
    return errors, len(entries), len(frozen)


def report(root):
    errors, registered, frozen = evaluate(root)
    print(f"{SCRIPT_NAME}: checked {registered} identifier(s) of the registry "
          f"and {frozen} of the frozen list")
    for error in errors:
        print(f"{SCRIPT_NAME}: {error}", file=sys.stderr)
    return 1 if errors else 0


# --- selftest ------------------------------------------------------------

_COPIED = ("docs/diagnostics", "include/glintfx/core/diag/id.hpp", "src/core/diag/table.cpp",
           FROZEN)


def copy_tree(real_root, target):
    for relative in _COPIED:
        source, destination = real_root / relative, target / relative
        destination.parent.mkdir(parents=True, exist_ok=True)
        if source.is_dir():
            shutil.copytree(source, destination)
        elif source.is_file():
            shutil.copyfile(source, destination)


def edit(root, relative, old, new):
    path = root / relative
    text = path.read_text(encoding="utf-8") if path.is_file() else ""
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text.replace(old, new) if old else text + new, encoding="utf-8")


def second_file(root, new_id, new_name):
    """docs/diagnostics/<new_file>.md, a copy of GF3012 with the given id and name lines."""
    source = (root / "docs/diagnostics/GF3012.md").read_text(encoding="utf-8")
    text = source.replace("id: GF3012", f"id: {new_id}")
    text = text.replace("name: gfss_color_bad_hex", f"name: {new_name}")
    (root / "docs/diagnostics/GF3013.md").write_text(text, encoding="utf-8")


def empty_registry(root):
    for name in ("GF1003.md", "GF3012.md"):
        (root / "docs/diagnostics" / name).unlink()


# (case, damage, words the failure has to carry)
_CASES = (
    ("deleted_file", lambda r: (r / "docs/diagnostics/GF1003.md").unlink(),
     "has no file in the registry"),
    ("repeated_number", lambda r: second_file(r, "GF3012", "another_name"), "repeated number"),
    ("repeated_name", lambda r: second_file(r, "GF3013", "gfss_color_bad_hex"), "repeated name"),
    ("unknown_key", lambda r: edit(r, "docs/diagnostics/GF3012.md", "status:", "colour: x\nstatus:"),
     "unknown key"),
    ("missing_key", lambda r: edit(r, "docs/diagnostics/GF3012.md", "severity: error\n", ""),
     "missing key"),
    ("renamed", lambda r: edit(r, "docs/diagnostics/GF3012.md", "gfss_color_bad_hex", "gfss_other"),
     "published as"),
    ("not_frozen", lambda r: second_file(r, "GF3013", "gfss_new_cause"), "not in the frozen list"),
    ("hand_edit_table", lambda r: edit(r, "src/core/diag/table.cpp", None, "// by hand\n"),
     "table.cpp: out of date"),
    ("hand_edit_header", lambda r: edit(r, "include/glintfx/core/diag/id.hpp", None, "// hand\n"),
     "id.hpp: out of date"),
    ("hand_edit_index", lambda r: edit(r, "docs/diagnostics/README.md", None, "by hand\n"),
     "README.md: out of date"),
    ("retired_without_note", lambda r: edit(r, "docs/diagnostics/GF3012.md", "status: active",
                                            "status: retired"), "no longer emitted"),
    ("empty_registry", empty_registry, "ZERO identifiers read from the registry"),
)


def selftest(real_root):
    failures = []
    with tempfile.TemporaryDirectory(prefix="glintfx-diag-registry-") as scratch:
        control = Path(scratch) / "control"
        copy_tree(real_root, control)
        control_errors = evaluate(control)[0]
        if control_errors:
            failures.append(f"control: the untouched copy failed: {control_errors}")
        for name, damage, words in _CASES:
            root = Path(scratch) / name
            copy_tree(real_root, root)
            damage(root)
            errors = evaluate(root)[0]
            if not any(words in error for error in errors):
                failures.append(f"{name}: expected a failure saying {words!r}, got {errors}")
    for failure in failures:
        print(f"{SCRIPT_NAME}: selftest: {failure}", file=sys.stderr)
    print(f"{SCRIPT_NAME}: selftest ran {len(_CASES) + 1} case(s), {len(failures)} failed")
    return 1 if failures else 0


def main(argv):
    if argv[1:] == ["--selftest"]:
        return selftest(Path(__file__).resolve().parents[2])
    if len(argv) == 2:
        return report(Path(argv[1]))
    print(f"usage: {SCRIPT_NAME} <repo-root> | --selftest", file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
