#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_ci_dnf_retry.py - CI-FEDORA-DNF-RETRY gate (GODS_LAWS.md GL-04,
# GL-20, GL-40).
#
# Measured defect (CI runs 19/12/2026, jobs lint, clang, fedora primary):
#   Librepo error: Checksum error ... Unable to validate zchunk checksums
# on repository "updates", during the Fedora preparation step. The rerun
# guard allows one re-run per run, so each transient cache failure cost a
# whole run.
#
# Contract enforced here:
#   1. --check: every ci.yml step whose `run:` calls dnf, the Fedora lock
#      script or the per-OS env script carries the CI-DNF-RETRY wrapper
#      (bounded retry, cache cleaned between attempts, retry ONLY on the
#      zchunk signature). A step without it is reported by name.
#   2. --check: the count of such steps must be >= MIN_STEPS. Zero (or a
#      short count) rejects, so the gate cannot pass by finding nothing.
#   3. --selftest: runs the real wrapper of one step against stub dnf and
#      sleep binaries. A zchunk error is retried (3 attempts, `dnf clean
#      metadata` between them) and the last output stays visible. A
#      missing-package error is NOT retried.
#   4. --selftest also feeds check_structure three copies of the ci.yml it
#      was given: the real text (must pass), the text with MARKER removed
#      (must fail) and the text with its dnf steps neutralised (must fail
#      on MIN_STEPS). So the --check verdict itself is seen rejecting.
#
# Usage:
#   check_ci_dnf_retry.py --check <ci.yml>
#   check_ci_dnf_retry.py --selftest [<ci.yml>]   (default: repo ci.yml)
#
# Lines and steps are read with PyYAML (safe_load), never executed for the
# --check mode. Only --selftest executes bash, so it is UNIX-only and has
# a parity exception (tests/parity_exceptions.txt).

import os
import re
import subprocess
import sys
import tempfile

MARKER = "CI-DNF-RETRY"
ZCHUNK_SIGNATURE = "Unable to validate zchunk checksums"
MIN_STEPS = 15
TRIGGER = re.compile(
    r"(^|\s)dnf\s|aplicar_fedora_lock\.sh|bash _bootstrap/tools/ci/env/\$\{\{ matrix\.slug \}\}\.sh"
)
# Substrings the wrapper must carry; each one is a separate property.
REQUIRED_PARTS = (
    MARKER,
    ZCHUNK_SIGNATURE,
    "dnf clean metadata",
    '"$t" -ge 3',
)


STEP_START = re.compile(r"^      - (?:name|uses|run|id|if|env|with|shell):?")
JOB_START = re.compile(r"^  ([A-Za-z0-9_-]+):\s*$")
KEY_8 = re.compile(r"^        ([A-Za-z_][A-Za-z0-9_-]*):(.*)$")


def load_steps(ci_path):
    """Return (job, step_name, run_text) for every step that has a run:.

    Line-based reader (no PyYAML: the other ci.yml gates are text-only and
    this gate must run on the same interpreters). A step starts at a line
    `      - ...`; its `run:` block ends at the first non-blank line indented
    at 8 spaces or less.
    """
    with open(ci_path, encoding="utf-8") as handle:
        lines = handle.read().split("\n")
    found = []
    job = None
    in_jobs = False
    step = None
    in_run = False
    run_lines = []

    def close():
        if step is not None and step["run"] is not None:
            found.append((step["job"], step["name"], "\n".join(step["run"]) + "\n"))

    for line in lines:
        if line.startswith("jobs:"):
            in_jobs = True
            continue
        if in_jobs and line and not line.startswith(" "):
            in_jobs = False
        if in_jobs and JOB_START.match(line):
            close()
            step = None
            in_run = False
            job = JOB_START.match(line).group(1)
            continue
        if STEP_START.match(line) and job is not None:
            close()
            in_run = False
            step = {"job": job, "name": None, "run": None}
            m = re.match(r"^      - name:\s*(.*)$", line)
            if m:
                step["name"] = m.group(1).strip()
            continue
        if step is None:
            continue
        if in_run:
            if line.strip() == "" or line.startswith("          ") or line.startswith("         \t"):
                step["run"].append(line[10:] if line.startswith("          ") else line.strip())
                continue
            in_run = False
        m8 = KEY_8.match(line)
        if m8:
            key, rest = m8.group(1), m8.group(2).strip()
            if key == "name":
                step["name"] = rest
            elif key == "run":
                step["run"] = []
                if rest and not rest.startswith(("|", ">")):
                    step["run"].append(rest)
                in_run = True
    close()
    return found


def dnf_steps(steps):
    return [s for s in steps if TRIGGER.search(s[2])]


def check_structure(ci_path):
    steps = dnf_steps(load_steps(ci_path))
    print(f"check_ci_dnf_retry: {len(steps)} passo(s) com dnf/lock Fedora analisado(s)")
    if len(steps) < MIN_STEPS:
        print(f"REPROVADO: menos de {MIN_STEPS} passos encontrados (contagem zero/curta nao e' portao, GL-40)")
        return 1
    failures = 0
    for job, name, run in steps:
        missing = [part for part in REQUIRED_PARTS if part not in run]
        if missing:
            failures += 1
            print(f"REPROVADO: job {job!r} passo {name!r} sem {missing}")
    if failures:
        return 1
    print("check_ci_dnf_retry: OK, todo passo com dnf tem o wrapper CI-DNF-RETRY")
    return 0


STUB_DNF = """#!/bin/bash
echo "$*" >> "$STUB_DIR/dnf-calls.log"
if [ "$1" = "clean" ]; then exit 0; fi
n=$(cat "$STUB_DIR/n" 2>/dev/null || echo 0)
n=$((n + 1))
echo "$n" > "$STUB_DIR/n"
case "$STUB_MODE" in
  zchunk-then-ok)
    if [ "$n" -le 2 ]; then
      echo "  Librepo error: Checksum error /var/cache/libdnf5/updates/repodata/x-primary.xml.zck: $ZCHUNK" >&2
      exit 1
    fi
    echo "Complete!"; exit 0 ;;
  zchunk-always)
    echo "  Librepo error: Checksum error /var/cache/libdnf5/updates/repodata/x-primary.xml.zck: $ZCHUNK" >&2
    exit 1 ;;
  nopkg)
    echo "No match for argument: pacote-inexistente" >&2
    exit 1 ;;
esac
exit 99
"""

STUB_SLEEP = """#!/bin/bash
echo "$*" >> "$STUB_DIR/sleep-calls.log"
exit 0
"""


def count_lines(path, predicate):
    if not os.path.exists(path):
        return 0
    with open(path, encoding="utf-8") as handle:
        return sum(1 for line in handle if predicate(line))


def run_scenario(run_text, mode):
    """Run the wrapper once with stub binaries; return (rc, output, counts)."""
    with tempfile.TemporaryDirectory() as root:
        stub = os.path.join(root, "bin")
        runner_temp = os.path.join(root, "runner")
        os.makedirs(stub)
        os.makedirs(runner_temp)
        for name, body in (("dnf", STUB_DNF), ("sleep", STUB_SLEEP)):
            path = os.path.join(stub, name)
            with open(path, "w", encoding="utf-8") as handle:
                handle.write(body)
            os.chmod(path, 0o755)
        script = os.path.join(root, "step.sh")
        with open(script, "w", encoding="utf-8") as handle:
            handle.write(run_text)
        env = dict(os.environ)
        env.update({
            "PATH": stub + os.pathsep + env.get("PATH", ""),
            "RUNNER_TEMP": runner_temp,
            "STUB_DIR": stub,
            "STUB_MODE": mode,
            "ZCHUNK": ZCHUNK_SIGNATURE,
        })
        proc = subprocess.run(
            ["bash", "-e", script], cwd=root, env=env,
            capture_output=True, text=True, timeout=120, check=False,
        )
        installs = count_lines(os.path.join(stub, "dnf-calls.log"),
                               lambda line: not line.startswith("clean"))
        cleans = count_lines(os.path.join(stub, "dnf-calls.log"),
                             lambda line: line.startswith("clean"))
        sleeps = count_lines(os.path.join(stub, "sleep-calls.log"), lambda line: True)
        return proc.returncode, proc.stdout + proc.stderr, (installs, cleans, sleeps)


def check_behaviour(ci_path):
    steps = [s for s in dnf_steps(load_steps(ci_path))
             if s[0] == "lint" and s[1].startswith("Instalar toolchain")]
    if not steps:
        print("REPROVADO: passo 'Instalar toolchain' do job lint nao encontrado (contagem zero, GL-40)")
        return 1
    run_text = steps[0][2]
    failures = 0
    analysed = 0

    rc, out, (installs, cleans, sleeps) = run_scenario(run_text, "zchunk-then-ok")
    analysed += 1
    if not (rc == 0 and installs == 3 and cleans == 2 and sleeps == 2):
        failures += 1
        print(f"REPROVADO zchunk-then-ok: rc={rc} instalacoes={installs} limpezas={cleans} esperas={sleeps} (esperado 0/3/2/2)")

    rc, out, (installs, cleans, sleeps) = run_scenario(run_text, "zchunk-always")
    analysed += 1
    if not (rc != 0 and installs == 3 and cleans == 2 and ZCHUNK_SIGNATURE in out):
        failures += 1
        print(f"REPROVADO zchunk-always: rc={rc} instalacoes={installs} limpezas={cleans} saida_visivel={ZCHUNK_SIGNATURE in out}")

    rc, out, (installs, cleans, sleeps) = run_scenario(run_text, "nopkg")
    analysed += 1
    if not (rc != 0 and installs == 1 and cleans == 0 and sleeps == 0):
        failures += 1
        print(f"REPROVADO nopkg: rc={rc} instalacoes={installs} limpezas={cleans} (esperado !=0/1/0)")

    print(f"check_ci_dnf_retry selftest: {analysed} cenario(s) analisado(s), {failures} reprovado(s)")
    if analysed == 0:
        return 1
    return 1 if failures else 0


def structure_cases(ci_path):
    """Return (label, ci text, expected rc) derived from the real ci.yml."""
    with open(ci_path, encoding="utf-8") as handle:
        text = handle.read()
    no_marker = text.replace(MARKER, "CI-DNF-OFF")
    no_steps = re.sub(r"(^|\s)dnf(?=\s)", r"\1dnx", text)
    no_steps = no_steps.replace("aplicar_fedora_lock.sh", "aplicar_fedora_lok.sh")
    no_steps = no_steps.replace("bash _bootstrap/tools/ci/env/", "bash _bootstrap/tools/ci/envx/")
    return (("real", text, 0), ("sem-marcador", no_marker, 1), ("poucos-passos", no_steps, 1))


def check_structure_selftest(ci_path):
    """Feed the structure cases to check_structure; return the failure count."""
    cases = structure_cases(ci_path)
    failures = 0
    with tempfile.TemporaryDirectory() as root:
        for label, body, expected in cases:
            path = os.path.join(root, label + ".yml")
            with open(path, "w", encoding="utf-8") as handle:
                handle.write(body)
            rc = check_structure(path)
            if rc != expected:
                failures += 1
                print(f"REPROVADO estrutura {label}: rc={rc} (esperado {expected})")
    print(f"check_ci_dnf_retry selftest estrutura: {len(cases)} cenario(s) analisado(s), {failures} reprovado(s)")
    return failures


def selftest(ci_path):
    global _SELFTEST_RAN
    _selftest_entry_guard_control()
    _SELFTEST_RAN = True
    structure = check_structure_selftest(ci_path)
    behaviour = check_behaviour(ci_path)
    return 1 if (structure or behaviour) else 0


# Default ci.yml for --selftest without a path: the blob runner (blob_selftests.py)
# calls `python <script> --selftest` with no argument, from an extracted copy
# of the index whose layout is the same as the repository.
DEFAULT_CI = os.path.normpath(os.path.join(
    os.path.dirname(os.path.abspath(__file__)), "..", "..", ".github", "workflows", "ci.yml"))


def main(argv):
    usage = "uso: check_ci_dnf_retry.py --check <ci.yml> | --selftest [<ci.yml>]"
    if len(argv) >= 2 and argv[1] == "--selftest" and len(argv) in (2, 3):
        return selftest(argv[2] if len(argv) == 3 else DEFAULT_CI)
    if len(argv) == 3 and argv[1] == "--check":
        return check_structure(argv[2])
    print(usage, file=sys.stderr)
    return 2


# Set to True by the selftest entry (selftest()) right after the entry-guard
# control below passes; read by _check_selftest_ran() once main() is done.
_SELFTEST_RAN = False


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached the selftest (a
    dispatch removed, for example) must not exit 0."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print("check_ci_dnf_retry.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)", file=sys.stderr)
        sys.exit(1)


EXPECTED_MAIN_BLOCK = 'try:\n    sys.exit(main(sys.argv))\nexcept SystemExit as exit_request:\n    if exit_request.code in (None, 0):\n        _check_selftest_ran(sys.argv)\n    raise\n_check_selftest_ran(sys.argv)\n'


def _main_block_wiring_failure():
    """Reads this file's own source with ast and compares the __main__ block,
    statement by statement, with the expected wiring: the guard is a direct
    statement after the main call and another one inside the SystemExit handler.
    Returns None when the wiring matches, otherwise a short description."""
    import ast

    with open(__file__, encoding="utf-8") as handle:
        source = handle.read()
    main_test = ast.dump(ast.parse('__name__ == "__main__"', mode="eval").body)
    blocks = [node for node in ast.parse(source).body
              if isinstance(node, ast.If) and ast.dump(node.test) == main_test]
    if len(blocks) != 1:
        return f"bloco __main__ encontrado {len(blocks)} vez(es), eram 1"
    expected = ast.parse(EXPECTED_MAIN_BLOCK).body
    if [ast.dump(node) for node in blocks[0].body] != [ast.dump(node) for node in expected]:
        return "bloco __main__ difere da fiação esperada (guarda ausente ou em condição)"
    return None


def _selftest_entry_guard_control():
    """In-process control of the guard above: the sentinel is set to False,
    then True, and restored in finally. Exits 1 naming the case on failure."""
    import contextlib
    import io

    cases = (
        ("não rodou", ["check_ci_dnf_retry.py", "--selftest"], False, 1,
         "check_ci_dnf_retry.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)\n"),
        ("rodou", ["check_ci_dnf_retry.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["check_ci_dnf_retry.py"], False, None, ""),
        ("--selftest só no lugar do nome do script", ["--selftest"], False, None, ""),
    )
    saved = globals()["_SELFTEST_RAN"]
    # Only the selftest entry may set it, and only after this control: here it must still be off.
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
        failure = _main_block_wiring_failure()
    if failure:
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos)")


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv))
    except SystemExit as exit_request:
        # sys.exit(0) or sys.exit(None) inside main() must not skip the guard.
        if exit_request.code in (None, 0):
            _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
