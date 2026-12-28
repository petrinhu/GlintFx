#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
"""Control for SELFTEST-TMP-LEAK: the Python selftests leave no scratch folder.

Each listed script runs its own `--selftest` in a subprocess whose TMPDIR is
a fresh, empty folder. The child is wrapped so that every `tempfile.mkdtemp`
call is recorded (the folders the selftest CREATED). After the run this
control counts what is still left in that TMPDIR (the leftovers).

It reproves when:
  - a script created nothing (a control that observed zero folders proves
    nothing, GODS_LAWS.md GL-40);
  - any script leaves a folder behind;
  - any selftest exits with a non-zero rc;
  - fewer than all listed scripts were exercised.

Mutant check (manual): remove the `finally` cleanup in one listed script and
this control must reprove with leftovers > 0.
"""

import os
import shutil
import subprocess
import sys
import tempfile

SCRIPT_NAME = "check_selftest_tmp_leak.py"
HERE = os.path.dirname(os.path.abspath(__file__))

# The Python selftests that create scratch folders with tempfile.mkdtemp.
SCRIPTS = (
    "ci_systems.py",
    "check_ci_system_uniformity.py",
    "check_ignored_fixtures.py",
    "check_loop_callback_truths.py",
    "check_container_fixture_includes.py",
    "check_header_doc_refs.py",
    "check_single_test_registry.py",
)

# Runs the script's --selftest under a recording mkdtemp, as __main__, with
# its own folder on sys.path (sibling imports). Records paths to argv[2].
WRAPPER = r"""
import os, runpy, sys, tempfile
script, log = sys.argv[1], sys.argv[2]
orig = tempfile.mkdtemp
created = []
def recording_mkdtemp(*args, **kwargs):
    path = orig(*args, **kwargs)
    created.append(path)
    return path
tempfile.mkdtemp = recording_mkdtemp
sys.path.insert(0, os.path.dirname(script))
sys.argv = [script, "--selftest"]
rc = 0
try:
    runpy.run_path(script, run_name="__main__")
except SystemExit as exc:
    rc = exc.code if isinstance(exc.code, int) else (0 if exc.code is None else 1)
with open(log, "w", encoding="utf-8") as handle:
    handle.write(f"{rc}\n")
    handle.write("\n".join(created) + "\n")
sys.exit(rc)
"""


def run_one(script_name, root):
    script = os.path.join(HERE, script_name)
    tmpdir = tempfile.mkdtemp(prefix=f"{script_name}-", dir=root)
    log = os.path.join(root, f"{script_name}.log")
    env = dict(os.environ, TMPDIR=tmpdir)
    proc = subprocess.run(
        [sys.executable, "-I", "-c", WRAPPER, script, log],
        env=env, capture_output=True, text=True, timeout=600,
    )
    with open(log, encoding="utf-8") as handle:
        lines = handle.read().splitlines()
    child_rc = int(lines[0])
    created = [p for p in lines[1:] if p]
    leftovers = sorted(os.listdir(tmpdir))
    return proc.returncode, child_rc, created, leftovers, proc


def main():
    root = tempfile.mkdtemp(prefix="glintfx-selftest-tmp-leak-", dir=os.environ.get("TMPDIR"))
    problems = []
    exercised = 0
    try:
        for name in SCRIPTS:
            rc, child_rc, created, leftovers, proc = run_one(name, root)
            exercised += 1
            print(f"{name}: criadas={len(created)} sobras={len(leftovers)} rc={rc}")
            if child_rc != 0 or rc != 0:
                problems.append(f"{name}: selftest rc={rc} (esperado 0)\n{proc.stdout}{proc.stderr}")
            if not created:
                problems.append(f"{name}: nenhuma pasta criada (controle sem efeito, GL-40)")
            if leftovers:
                problems.append(f"{name}: sobras em TMPDIR: {leftovers}")
    finally:
        shutil.rmtree(root, ignore_errors=True)
    if exercised != len(SCRIPTS):
        problems.append(f"exercitados {exercised} de {len(SCRIPTS)} scripts")
    if problems:
        for item in problems:
            print(f"{SCRIPT_NAME}: FALHOU: {item}", file=sys.stderr)
        sys.exit(1)
    print(f"{SCRIPT_NAME}: OK, {exercised} selftests sem pasta temporaria sobrando")


if __name__ == "__main__":
    main()
