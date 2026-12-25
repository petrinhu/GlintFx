#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
"""check_ci_step_shape.py - refuses a GitHub Actions workflow whose steps are malformed in a way that GitHub
accepts without a word and that puts keys in the wrong step.

Two defects are refused (both reached a branch in APP-EXAMPLES, commit e743b2bc):
  1. a key repeated inside one step: an upload step written as a comment followed by `if:`/`uses:`/`with:` and no
     `- name:` line falls into the PREVIOUS step, where its `if:` is a second one;
  2. a step with none of `name`, `uses` or `run`.

Stdlib only (no PyYAML: the CI python does not install it). The scan follows the layout this repository uses: a
`steps:` key, its items as `- ` lines two spaces deeper, and the keys of an item two spaces deeper than its dash.
Deeper lines (block scalars, `with:` maps) are not keys of the step and are skipped.

A third defect is refused: a step that writes a row to results.tsv (its executed-test count) without writing the
same number of lines to parity_inventory.txt (its declared-test count), or the other way round. The aggregate gate
(Resultado agregado do container, P-0) compares the two totals only, so a step that writes one side fails the whole
job with a count, not with the step's name (CI #130: loading_screen_done wrote a row, no declared line, 47 != 46).
Comment lines never count.

USAGE: check_ci_step_shape.py <workflow.yml>   (exit 0 clean; 1 defect; 2 bad usage)
       check_ci_step_shape.py --selftest      (controls: clean passes, each defect fails)
"""
import contextlib
import io
import os
import re
import sys
import tempfile

STEP_KEYS = ("name", "uses", "run")
KEY_RE = re.compile(r"^( *)(?:- )?([A-Za-z_][A-Za-z0-9_-]*):(?:\s|$)")
STEPS_RE = re.compile(r"^( *)steps:\s*$")


def step_defects(text):
    """The defects of a workflow text, as messages; empty when clean."""
    defects = []
    steps_indent = None   # indent of the `steps:` key whose items are being read
    item_indent = None    # indent of the `- ` lines of those items
    job_line = 0
    step = None           # {"keys": set, "line": int} of the step being read
    def close(step_info):
        if step_info is not None and not any(k in step_info["keys"] for k in STEP_KEYS):
            defects.append(f"linha {step_info['line']}: passo sem name, uses nem run")
    for number, raw in enumerate(text.split("\n"), 1):
        line = raw.rstrip()
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        indent = len(line) - len(line.lstrip(" "))
        if steps_indent is not None and indent <= steps_indent and not line.lstrip().startswith("- "):
            close(step)
            step, steps_indent, item_indent = None, None, None
        match = STEPS_RE.match(line)
        if match:
            close(step)
            step = None
            steps_indent = len(match.group(1))
            item_indent = None
            continue
        if steps_indent is None:
            continue
        if item_indent is None and line.lstrip().startswith("- "):
            item_indent = indent
        if indent == item_indent and line.lstrip().startswith("- "):
            close(step)
            step = {"keys": set(), "line": number}
            rest = line.lstrip()[2:]
            key = KEY_RE.match(" " * (indent + 2) + rest)
            if key:
                step["keys"].add(key.group(2))
            continue
        if step is not None and item_indent is not None and indent == item_indent + 2:
            key = KEY_RE.match(line)
            if key:
                name = key.group(2)
                if name in step["keys"]:
                    defects.append(f"linha {number}: chave '{name}' repetida no mesmo passo "
                                   f"(passo da linha {step['line']})")
                step["keys"].add(name)
    close(step)
    return defects


RESULT_WRITE_RE = re.compile(r">>\s*results\.tsv")
INVENTORY_WRITE_RE = re.compile(r">>\s*parity_inventory\.txt")


def pairing_defects(text):
    """The steps whose results.tsv writes and parity_inventory.txt writes differ, as messages."""
    defects = []
    steps = []           # [start line, results writes, inventory writes, name]
    item_indent = None
    for number, raw in enumerate(text.split("\n"), 1):
        line = raw.rstrip()
        stripped = line.lstrip()
        if not stripped or stripped.startswith("#"):
            continue
        indent = len(line) - len(stripped)
        if item_indent is None and stripped.startswith("- "):
            item_indent = indent
        if indent == item_indent and stripped.startswith("- "):
            steps.append([number, 0, 0, stripped[2:].strip()])
            continue
        if not steps:
            continue
        if RESULT_WRITE_RE.search(line):
            steps[-1][1] += 1
        if INVENTORY_WRITE_RE.search(line):
            steps[-1][2] += 1
    for start, results, inventory, name in steps:
        if results != inventory:
            defects.append(f"passo da linha {start} ({name[:70]}): {results} escrita(s) em results.tsv e "
                           f"{inventory} em parity_inventory.txt - tem de ser igual")
    return defects


def check_file(path):
    with open(path, encoding="utf-8") as handle:
        text = handle.read()
    defects = step_defects(text) + pairing_defects(text)
    if defects:
        print(f"check_ci_step_shape.py: REPROVADO ({len(defects)} defeito(s))")
        for defect in defects:
            print(f"  - {defect}")
        return 1
    print("check_ci_step_shape.py: OK - nenhuma chave repetida e todo passo tem name, uses ou run")
    return 0


CLEAN = """\
jobs:
  j:
    steps:
      - name: a
        run: echo a
      - name: b
        if: ${{ !cancelled() }}
        uses: actions/upload-artifact@x
        with:
          name: n
"""
DUPLICATE_KEY = """\
jobs:
  j:
    steps:
      - name: a
        if: ${{ !cancelled() }}
        uses: actions/upload-artifact@x
        if: ${{ !cancelled() }}
"""
ORPHAN_KEYS = """\
jobs:
  j:
    steps:
      - name: a
        if: ${{ !cancelled() }}
        uses: actions/upload-artifact@x
        with:
          name: n
      # comentario no lugar do name: as chaves caem no passo anterior
        if: ${{ !cancelled() }}
        uses: actions/upload-artifact@x
        with:
          name: m
"""
STEP_WITHOUT_KEY = """\
jobs:
  j:
    steps:
      - name: a
        run: echo a
      - if: ${{ !cancelled() }}
"""


PAIRED = """\
jobs:
  j:
    steps:
      - name: a
        run: |
          echo "fixture_a" >> parity_inventory.txt
          codigo=0
          tests/run.sh fixture_a || codigo=$?
          printf 'fixture_a\\t%s\\n' "$codigo" >> results.tsv
          exit "$codigo"
      # um comentario que cita >> parity_inventory.txt nao conta, nem >> results.tsv
      - name: b
        run: echo b
"""
RESULT_ONLY = """\
jobs:
  j:
    steps:
      - name: a
        run: |
          codigo=0
          tests/run.sh fixture_a || codigo=$?
          printf 'fixture_a\\t%s\\n' "$codigo" >> results.tsv
          exit "$codigo"
"""


def verdict_of(text):
    """The exit code of check_file on a workflow text written to a temporary file (TMPDIR), output silenced."""
    with tempfile.TemporaryDirectory(prefix="step_shape_") as folder:
        path = os.path.join(folder, "workflow.yml")
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(text)
        with contextlib.redirect_stdout(io.StringIO()):
            return check_file(path)


def selftest():
    controls = [
        ("limpo passa", step_defects(CLEAN) == []),
        ("par results+inventario passa", pairing_defects(PAIRED) == []),
        ("results sem inventario reprova", len(pairing_defects(RESULT_ONLY)) == 1),
        ("chave repetida reprova", len(step_defects(DUPLICATE_KEY)) == 1),
        ("chaves orfas sob comentario reprovam", len(step_defects(ORPHAN_KEYS)) >= 1),
        ("passo sem name, uses nem run reprova", len(step_defects(STEP_WITHOUT_KEY)) == 1),
        # The combined verdict and its exit code: the pure functions above do not reach check_file.
        ("veredito: results sem inventario sai 1", verdict_of(RESULT_ONLY) == 1),
        ("veredito: chave repetida sai 1", verdict_of(DUPLICATE_KEY) == 1),
        ("veredito: texto pareado e limpo sai 0", verdict_of(PAIRED) == 0),
    ]
    for label, ok in controls:
        if not ok:
            print(f"check_ci_step_shape.py: selftest FALHOU: {label}", file=sys.stderr)
            return 1
    print(f"check_ci_step_shape.py selftest: {len(controls)} controles OK")
    return 0


def main(argv):
    if len(argv) == 2 and argv[1] == "--selftest":
        return selftest()
    if len(argv) != 2:
        print("uso: check_ci_step_shape.py <workflow.yml> | --selftest", file=sys.stderr)
        return 2
    return check_file(argv[1])


if __name__ == "__main__":
    sys.exit(main(sys.argv))
