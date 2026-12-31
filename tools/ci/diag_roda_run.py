#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# diag_roda_run.py - runs the Windows mouse measurement (.github/workflows/diag-roda-windows.yml):
# the control case once, then the six arms (diag_roda_apura.py says what each is and how many
# processes it takes), one process at a time, in rounds that hold every arm in the proportion of its
# total (two of A, two of F, one of each other), so that a change of the runner over time, or a run
# cut short, weighs on all of them alike. The order inside a round rotates. No process is ever repeated:
# each one is a sample. The results file is read by diag_roda_apura.py, which judges it.
#
# Usage: diag_roda_run.py --ctest-json <file> --out <folder> --rounds N --budget-minutes M
#        --prelude <test name> [--prelude ...]

import argparse
import collections
import json
import os
import re
import subprocess
import sys
import time
from pathlib import Path

from diag_roda_apura import DIAG_ARMS, expected_cases

SCRIPT_NAME = "diag_roda_run.py"
MOUSE_TEST = "win32_mouse_sendinput_test"
CONTROL_CASE = "diag_control_the_hook_sees_the_injected_move"
PROCESS_TIMEOUT_SECONDS = 120
CAPTURES_PER_ARM = 10
# One round: A and F twice (processes_of in diag_roda_apura.py), never back to back.
ROUND = ("A", "B", "C", "F", "A", "D", "E", "F")

# The cause a failure report of the test prints after its "DIAG fail fixture=N" line, to a step name.
CAUSES = (
    ("the move to the away point did not reach", "away_move"),
    ("GetCursorPos did not return the position", "cursor_readback"),
    ("the window under the pointer is not the one", "window_under"),
    ("the focus did not arrive", "focus"),
    ("the system did not deliver input", "delivery"),
    ("the press did not reach", "press"),
    ("the release did not reach", "release"),
    ("the wheel step did not reach", "wheel"),
    ("the queue sample did not show", "queue_sample"),
    ("the queue showed a mouse move and the pump never took it", "queue_pump"),
)

Outcome = collections.namedtuple("Outcome", "code stdout stderr timed_out")
Record = collections.namedtuple("Record", "case passed step")
Program = collections.namedtuple("Program", "name command cwd env")
Plan = collections.namedtuple("Plan", "gate base diag preludes")


class PlanError(Exception):
    pass


# --- reading what a process printed ---------------------------------------------


def _causes_by_fixture(stderr):
    """First cause of each fixture that reported one."""
    found = {}
    lines = stderr.splitlines()
    for marker, cause in zip(lines, lines[1:]):
        match = re.match(r"^DIAG fail fixture=(\d+)$", marker.strip())
        if match:
            step = next((name for wanted, name in CAUSES if wanted in cause), "other")
            found.setdefault(int(match.group(1)), step)
    return found


def _showed_it_ran(outcome):
    return outcome.timed_out or any(
        line.startswith(("win32_mouse_sendinput_test", "DIAG ", "[PASS]", "[FAIL]"))
        for line in (outcome.stdout + "\n" + outcome.stderr).splitlines()
    )


def case_records(cases, outcome):
    """One record per case the process had to run, in the order it runs them (the N-th case is
    the N-th fixture). A case with no verdict died with the process, or never started."""
    verdicts = dict(
        (name, state == "PASS")
        for state, name in re.findall(r"^\[(PASS|FAIL)\] (\w+)\s*$", outcome.stdout, re.MULTILINE)
    )
    causes = _causes_by_fixture(outcome.stderr)
    if outcome.timed_out:
        silent = "timeout"
    else:
        silent = "died" if _showed_it_ran(outcome) else "not_run"
    records = []
    for index, case in enumerate(cases, start=1):
        if verdicts.get(case):
            records.append(Record(case, True, "-"))
        else:
            step = causes.get(index, "check" if case in verdicts else silent)
            records.append(Record(case, False, step))
    return records


# --- the plan: which executables, from ctest's own listing ------------------------


def _program(test):
    properties = {p["name"]: p["value"] for p in test.get("properties", [])}
    env = dict(entry.split("=", 1) for entry in properties.get("ENVIRONMENT", []))
    return Program(test["name"], test["command"], properties.get("WORKING_DIRECTORY"), env)


def _variant(gate, suffix):
    executable = Path(gate.command[0])
    other = executable.with_name(f"{executable.stem}_{suffix}{executable.suffix}")
    return Program(f"{gate.name}_{suffix}", [str(other)], gate.cwd, gate.env)


def read_plan(path, prelude_names):
    """The preludes come out in the order ctest lists them, and each must precede the mouse test:
    a name that is absent or comes after it refuses the run."""
    with open(path, encoding="utf-8") as handle:
        tests = json.load(handle).get("tests", [])
    names = [test["name"] for test in tests]
    if MOUSE_TEST not in names:
        raise PlanError(f"{MOUSE_TEST} is not in the ctest listing")
    mouse = names.index(MOUSE_TEST)
    if not prelude_names:
        raise PlanError("no prelude test named: arm E would equal arm A")
    wrong = [n for n in prelude_names if n not in names or names.index(n) > mouse]
    if wrong:
        raise PlanError(f"not listed before {MOUSE_TEST}: {wrong}")
    preludes = [_program(t) for t in tests[:mouse] if t["name"] in prelude_names]
    gate = _program(tests[mouse])
    return Plan(gate, _variant(gate, "base"), _variant(gate, "diag"), preludes)


# --- running --------------------------------------------------------------------


def launch(command, cwd, env, timeout):
    try:
        done = subprocess.run(
            command, cwd=cwd, env=env, timeout=timeout, capture_output=True, check=False
        )
    except subprocess.TimeoutExpired as late:
        return Outcome(None, _text(late.stdout), _text(late.stderr), True)
    except OSError as error:
        return Outcome(None, "", f"{SCRIPT_NAME}: cannot start {command[0]}: {error}\n", False)
    return Outcome(done.returncode, _text(done.stdout), _text(done.stderr), False)


def _text(data):
    return (data or b"").decode("utf-8", errors="replace")


def _environment(program, extra):
    env = dict(os.environ)
    env.update(program.env)
    env.update(extra)
    return env


def arm_order(number):
    """The arm of each process of round `number`."""
    shift = (number - 1) % len(ROUND)
    return list(ROUND[shift:] + ROUND[:shift])


class Measurement:
    def __init__(self, plan, out, launcher):
        self.plan, self.out, self.launcher = plan, Path(out), launcher
        self.captures = self.out / "captures"
        self.failures = self.out / "failures"
        for folder in (self.captures, self.failures):
            folder.mkdir(parents=True, exist_ok=True)
        self.saved = collections.Counter()  # screen captures the processes of each arm saved
        self.results = open(self.out / "results.txt", "w", encoding="utf-8", newline="\n")

    def emit(self, line):
        self.results.write(line + "\n")

    def run_program(self, program, args=(), extra=None):
        command = list(program.command) + list(args)
        env = _environment(program, extra or {})
        return self.launcher(command, program.cwd, env, PROCESS_TIMEOUT_SECONDS)

    def keep(self, name, outcome):
        text = (
            f"exit={outcome.code} timed_out={outcome.timed_out}\n--- stdout\n{outcome.stdout}"
            f"--- stderr\n{outcome.stderr}"
        )
        (self.failures / f"{name}.log").write_text(text, encoding="utf-8")
        return text

    def control(self):
        outcome = self.run_program(
            self.plan.diag, [CONTROL_CASE], {"GLINTFX_WHEEL_CONTROL": "1"}
        )
        print(self.keep("control", outcome), flush=True)
        passed = outcome.code == 0 and case_records([CONTROL_CASE], outcome)[0].passed
        self.emit(f"DIAG control pass={int(passed)}")
        return passed

    def _arm_setup(self, arm, iteration):
        """(program, arguments, extra environment) of one process of an arm."""
        if arm == "F":
            return self.plan.gate, [], {}
        if arm not in DIAG_ARMS:
            return self.plan.base, [], {}
        extra = {"GLINTFX_WHEEL_TAG": f"{arm}-{iteration:05d}"}
        if self.saved[arm] < CAPTURES_PER_ARM:
            extra["GLINTFX_WHEEL_DIAG_DIR"] = str(self.captures.resolve())
        if arm == "D":
            extra["GLINTFX_WHEEL_MOVE"] = "sendinput"
        args = list(expected_cases(arm)) if arm == "C" else []
        return self.plan.diag, args, extra

    def process(self, arm, iteration):
        if arm == "E":
            for prelude in self.plan.preludes:
                passed = self.run_program(prelude).code == 0
                self.emit(
                    f"DIAG prelude arm=E iter={iteration} test={prelude.name} pass={int(passed)}"
                )
        program, args, extra = self._arm_setup(arm, iteration)
        outcome = self.run_program(program, args, extra)
        cases = list(expected_cases(arm))
        records = case_records(cases, outcome)
        for record in records:
            self.emit(
                f"DIAG result arm={arm} iter={iteration} case={record.case} "
                f"pass={int(record.passed)} step={record.step}"
            )
        if arm in DIAG_ARMS:
            self.saved[arm] += outcome.stderr.count("DIAG capture saved=1")
            self._heartbeats(arm, iteration, outcome)
        if not all(record.passed for record in records):
            self.keep(f"{arm}-{iteration:05d}", outcome)

    def _heartbeats(self, arm, iteration, outcome):
        beats = re.findall(r"^DIAG heartbeat case=\d+ alive=([01])", outcome.stderr, re.MULTILINE)
        if beats:
            self.emit(
                f"DIAG heartbeat arm={arm} iter={iteration} alive={beats.count('1')} "
                f"total={len(beats)}"
            )
        for line in outcome.stderr.splitlines():
            if line.startswith(("DIAG desktop_mismatch", "DIAG hook not installed")) or (
                iteration == 1 and line.startswith("DIAG desktop ")
            ):
                self.emit(f"DIAG note arm={arm} iter={iteration} {line}")


def measure(plan, out, rounds, budget_seconds, launcher=launch):
    measurement = Measurement(plan, out, launcher)
    started = time.monotonic()
    try:
        if not measurement.control():
            print(f"{SCRIPT_NAME}: FAILED: the control case did not pass (instrument blind)")
            return 1
        done = collections.Counter()  # processes of each arm so far: the iter of the next one
        for number in range(1, rounds + 1):
            if time.monotonic() - started >= budget_seconds:
                print(f"{SCRIPT_NAME}: budget spent after {number - 1} of {rounds} rounds")
                break
            for arm in arm_order(number):
                done[arm] += 1
                measurement.process(arm, done[arm])
            measurement.results.flush()
            if number % 50 == 0 or number == 1:
                elapsed = time.monotonic() - started
                print(f"{SCRIPT_NAME}: round {number}/{rounds}, {elapsed:.0f} s", flush=True)
    finally:
        measurement.results.close()
    return 0


def main(argv):
    parser = argparse.ArgumentParser(prog=SCRIPT_NAME)
    parser.add_argument("--ctest-json", required=True)
    parser.add_argument("--out", required=True)
    parser.add_argument("--rounds", type=int, required=True)
    parser.add_argument("--budget-minutes", type=float, required=True)
    parser.add_argument("--prelude", action="append", default=[])
    args = parser.parse_args(argv)
    if args.rounds < 1:
        print(f"{SCRIPT_NAME}: FAILED: --rounds must be at least 1", file=sys.stderr)
        return 1
    try:
        plan = read_plan(args.ctest_json, args.prelude)
    except (PlanError, OSError, ValueError, KeyError) as error:
        print(f"{SCRIPT_NAME}: FAILED: {error}", file=sys.stderr)
        return 1
    missing = [
        p.command[0]
        for p in (plan.gate, plan.base, plan.diag, *plan.preludes)
        if not Path(p.command[0]).is_file()
    ]
    if missing:
        print(f"{SCRIPT_NAME}: FAILED: executables not built: {missing}", file=sys.stderr)
        return 1
    return measure(plan, args.out, args.rounds, args.budget_minutes * 60)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
