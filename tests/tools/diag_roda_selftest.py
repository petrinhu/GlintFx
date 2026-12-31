#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# diag_roda_selftest.py - self-test of tools/ci/diag_roda_run.py and tools/ci/diag_roda_apura.py,
# the two scripts of the Windows mouse measurement. No process of the test is started: the runner
# receives a fake launcher, so this runs on every system.
#
# Usage: diag_roda_selftest.py --selftest

import json
import os
import re
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "ci"))

import diag_roda_apura as apura  # noqa: E402
import diag_roda_run as run  # noqa: E402

SCRIPT_NAME = "diag_roda_selftest.py"
ROUNDS = 4


class ControlFailed(SystemExit):
    """A failed check stops with a non-zero exit, as every check of a self-test must."""


def check(message, condition):
    if not condition:
        raise ControlFailed(f"{SCRIPT_NAME}: {message}")


# --- fixtures ----------------------------------------------------------------


def complete_results(rounds=ROUNDS):
    lines = ["DIAG control pass=1"]
    for arm in apura.ARMS:
        for iteration in range(1, rounds * (2 if arm in ("A", "F") else 1) + 1):
            for case in apura.expected_cases(arm):
                lines.append(f"DIAG result arm={arm} iter={iteration} case={case} pass=1 step=-")
            if arm in apura.DIAG_ARMS:
                total = len(apura.expected_cases(arm))
                lines.append(
                    f"DIAG heartbeat arm={arm} iter={iteration} alive={total} total={total}"
                )
    return lines


def problems_of(lines, rounds=ROUNDS):
    return apura.read_results(lines, rounds).problems


def fake_outcome(cases, failed=None, cause=None, code=None):
    """What a process of the test prints: a verdict per case on stdout, causes on stderr."""
    failed = failed or []
    stdout = "".join(
        f"[{'FAIL' if case in failed else 'PASS'}] {case}\n" for case in cases
    )
    stderr = "win32_mouse_sendinput_test: DwmFlush before the wheel: hresult=0x00000000\n"
    for case in failed:
        if cause:
            stderr += f"DIAG fail fixture={cases.index(case) + 1}\n{cause}\n"
    return run.Outcome(
        code if code is not None else (1 if failed else 0), stdout, stderr, False
    )


# --- the judge ---------------------------------------------------------------


def complete_input_passes():
    check(problems_of(complete_results()), problems_of(complete_results()) == [])


def zero_lines_fail():
    check("an empty results file passed", problems_of([]))
    check("a blank results file passed", problems_of(["", "   "]))


def short_arm_fails():
    lines = [line for line in complete_results() if not line.startswith("DIAG result arm=F iter=4")]
    check(problems_of(lines), any("arm F" in problem for problem in problems_of(lines)))


def the_two_compared_arms_need_twice_the_processes():
    check("A and F count double", [apura.processes_of(a, 10) for a in apura.ARMS] == [20, 10, 10, 10, 10, 20])
    for arm in ("A", "F"):
        # The count of the other arms is not enough for these two.
        lines = [
            line
            for line in complete_results()
            if not any(f"arm={arm} iter={i} " in line for i in range(ROUNDS + 1, 2 * ROUNDS + 1))
        ]
        found = problems_of(lines)
        check(found, any(f"arm {arm}: {ROUNDS} of {2 * ROUNDS}" in problem for problem in found))
    beyond = "DIAG result arm=B iter=5 case=a_click_without_focus_is_listed pass=1 step=-"
    check("an arm with too many processes passed", problems_of(complete_results() + [beyond]))


def absent_arm_fails():
    lines = [line for line in complete_results() if "arm=E " not in line]
    check(problems_of(lines), any("arm E" in problem for problem in problems_of(lines)))


def missing_or_failed_control_fails():
    without = [line for line in complete_results() if not line.startswith("DIAG control")]
    check("no control passed", any("control" in problem for problem in problems_of(without)))
    failed = ["DIAG control pass=0"] + without
    check("failed control passed", any("control" in problem for problem in problems_of(failed)))


def malformed_duplicate_and_unknown_lines_fail():
    base = complete_results()
    check("malformed line passed", problems_of(base + ["DIAG result arm=A iter=1"]))
    check("duplicated record passed", problems_of(base + [base[1]]))
    check("unknown line passed", problems_of(base + ["noise"]))
    stranger = "DIAG result arm=A iter=1 case=another_case pass=1 step=-"
    check("unknown case passed", problems_of(base + [stranger]))


def not_run_fails_and_test_failure_does_not():
    lines = complete_results()
    red = lines[1].replace("pass=1 step=-", "pass=0 step=away_move")
    check("a test failure made the run invalid", problems_of([lines[0], red] + lines[2:]) == [])
    absent = lines[1].replace("pass=1 step=-", "pass=0 step=not_run")
    check("a process that did not run passed", problems_of([lines[0], absent] + lines[2:]))


def dead_instrument_fails():
    lines = [line for line in complete_results() if not line.startswith("DIAG heartbeat arm=D ")]
    check(problems_of(lines), any("heartbeat" in problem for problem in problems_of(lines)))


def fisher_and_verdicts():
    check("0 against 5", abs(apura.fisher_at_most(0, 1000, 5, 1000) - 0.03109) < 0.0005)
    check("0 against 5 must be fewer", apura.verdict(0, 1000, 5, 1000) == "fewer")
    check("0 against 4 proves nothing", apura.verdict(0, 1000, 4, 1000) == "not shown")
    check("0 against 0 proves nothing", apura.verdict(0, 1000, 0, 1000) == "not shown")
    check("9 against 0 must be more", apura.verdict(9, 1000, 0, 1000) == "more")


def report_counts_failures_by_arm_case_and_step():
    lines = complete_results()
    wheel = "wheel_away_from_the_user_is_positive"
    lines = [
        line.replace("pass=1 step=-", "pass=0 step=away_move")
        if line.startswith("DIAG result arm=A ") and f"case={wheel}" in line
        else line
        for line in lines
    ]
    results = apura.read_results(lines, ROUNDS)
    check(results.failed_processes("A"), results.failed_processes("A") == 2 * ROUNDS)
    check(results.failed_processes("F"), results.failed_processes("F") == 0)
    text = apura.report(results, ROUNDS)
    check(text, f"{wheel}/away_move={2 * ROUNDS}" in text)
    check("3/N of an arm of N processes is missing", "0.7500" in text)
    check("3/N of an arm of 2N processes is missing", "0.3750" in text)


# --- the runner ---------------------------------------------------------------


def parse_reads_verdicts_and_causes():
    cases = list(apura.CASES)
    outcome = fake_outcome(
        cases,
        failed=[cases[2]],
        cause="win32_mouse_sendinput_test: the move to the away point did not reach the window",
    )
    records = run.case_records(cases, outcome)
    check(records, [r.passed for r in records] == [True, True, False, True])
    check(records[2], records[2].step == "away_move")
    silent = run.case_records(cases, fake_outcome(cases, failed=[cases[0]]))
    check(silent[0], silent[0].step == "check")


def parse_tells_death_and_timeout_from_not_running():
    cases = list(apura.CASES)
    dead = run.Outcome(3, f"[PASS] {cases[0]}\n", "win32_mouse_sendinput_test: DwmFlush\n", False)
    check("died", [r.step for r in run.case_records(cases, dead)] == ["-", "died", "died", "died"])
    late = run.Outcome(None, "", "DIAG fail fixture=1\nsomething new\n", True)
    steps = [r.step for r in run.case_records(cases, late)]
    check(steps, steps == ["other", "timeout", "timeout", "timeout"])
    none = run.Outcome(3221225781, "", "", False)
    check("not_run", {r.step for r in run.case_records(cases, none)} == {"not_run"})


def write_ctest_json(folder, names):
    tests = [
        {
            "name": name,
            "command": [str(folder / f"{name}.exe")],
            "properties": [{"name": "WORKING_DIRECTORY", "value": str(folder)}],
        }
        for name in names
    ]
    path = folder / "ctest.json"
    path.write_text(json.dumps({"tests": tests}), encoding="utf-8")
    return path


def preludes_follow_the_ctest_order():
    with tempfile.TemporaryDirectory(dir=os.environ.get("TMPDIR")) as scratch:
        folder = Path(scratch)
        path = write_ctest_json(folder, ["first", "other", "second", run.MOUSE_TEST, "late"])
        plan = run.read_plan(path, ["second", "first"])
        check(plan.preludes, [p.name for p in plan.preludes] == ["first", "second"])
        for wrong in ([], ["absent"], ["late"]):
            try:
                run.read_plan(path, wrong)
            except run.PlanError:
                continue
            check(f"preludes {wrong} were accepted", False)


def drive(folder, launcher, rounds=2, budget_seconds=3600):
    path = write_ctest_json(folder, ["first", run.MOUSE_TEST])
    plan = run.read_plan(path, ["first"])
    code = run.measure(plan, folder / "out", rounds, budget_seconds, launcher)
    return code, (folder / "out" / "results.txt").read_text(encoding="utf-8").splitlines()


class FakeLauncher:
    def __init__(self, control_passes=True):
        self.calls = []
        self.control_passes = control_passes

    def __call__(self, command, cwd, env, timeout):
        self.calls.append((Path(command[0]).name, command[1:], env))
        if env.get("GLINTFX_WHEEL_CONTROL") == "1":
            failed = [] if self.control_passes else [run.CONTROL_CASE]
            return fake_outcome([run.CONTROL_CASE], failed=failed)
        if Path(command[0]).name == "first.exe":
            return run.Outcome(0, "[PASS] x\n", "", False)
        cases = [command[1]] if len(command) > 1 else list(apura.CASES)
        outcome = fake_outcome(cases)
        if Path(command[0]).stem.endswith("_diag"):
            beats = "".join(
                f"DIAG heartbeat case={i} alive=1\n" for i in range(1, len(cases) + 1)
            )
            outcome = run.Outcome(0, outcome.stdout, outcome.stderr + beats, False)
        return outcome


def runner_and_judge_agree():
    with tempfile.TemporaryDirectory(dir=os.environ.get("TMPDIR")) as scratch:
        launcher = FakeLauncher()
        code, lines = drive(Path(scratch), launcher)
        check(code, code == 0)
        check(problems_of(lines, 2), problems_of(lines, 2) == [])
        names = [name for name, _args, _env in launcher.calls]
        check("the control did not run first", names[0] == f"{run.MOUSE_TEST}_diag.exe")
        check("arm F runs the binary with the change", names.count(f"{run.MOUSE_TEST}.exe") == 4)
        check("arms A and E run the baseline", names.count(f"{run.MOUSE_TEST}_base.exe") == 6)
        check("the prelude runs once per round, in arm E", names.count("first.exe") == 2)
        sendinput = [e for _n, _a, e in launcher.calls if e.get("GLINTFX_WHEEL_MOVE")]
        check("only arm D moves by SendInput", len(sendinput) == 2)


def arms_rotate():
    first, second = run.arm_order(1), run.arm_order(2)
    check(first, {arm: first.count(arm) for arm in apura.ARMS} == {a: apura.processes_of(a, 1) for a in apura.ARMS})
    check(second, second == first[1:] + first[:1])
    check("A and F run back to back", "AA" not in "".join(first + first) and "FF" not in "".join(first + first))


def a_round_holds_every_arm_in_proportion():
    with tempfile.TemporaryDirectory(dir=os.environ.get("TMPDIR")) as scratch:
        _code, lines = drive(Path(scratch), FakeLauncher(), rounds=1)
        order = [line.split()[2:4] for line in lines if line.startswith("DIAG result") and "a_click" in line]
        check(order, [arm for arm, _i in order].count("arm=A") == 2)
        check(order, ["arm=A", "iter=2"] in order and ["arm=F", "iter=2"] in order)
        check(order, ["arm=B", "iter=2"] not in order)


def failed_control_stops_the_run():
    with tempfile.TemporaryDirectory(dir=os.environ.get("TMPDIR")) as scratch:
        launcher = FakeLauncher(control_passes=False)
        code, lines = drive(Path(scratch), launcher)
        check("a failed control did not stop the run", code != 0)
        check("arms ran after a failed control", len(launcher.calls) == 1)
        check("the judge accepted a stopped run", problems_of(lines, 2))


def spent_budget_stops_between_rounds():
    with tempfile.TemporaryDirectory(dir=os.environ.get("TMPDIR")) as scratch:
        _code, lines = drive(Path(scratch), FakeLauncher(), rounds=3, budget_seconds=0)
        check("an incomplete run passed", problems_of(lines, 3))


# --- drift against the test source ---------------------------------------------


def source_text():
    text = (ROOT / "tests" / "win32_mouse_sendinput_test.cpp").read_text(encoding="utf-8")
    return re.sub(r'"\s*\n\s*"', "", text)


def case_names_match_the_source():
    names = re.findall(r"^GLINTFX_TEST\((\w+)\)", source_text(), re.MULTILINE)
    check(f"source has {names}", names == list(apura.CASES))


def every_cause_of_the_map_is_in_the_source():
    text = source_text()
    absent = [wanted for wanted, _step in run.CAUSES if wanted not in text]
    check(f"not in the test source: {absent}", run.CAUSES and not absent)
    check("the marker the runner reads is not in the source", "DIAG fail fixture=%u" in text)


CONTROLS = (
    complete_input_passes,
    zero_lines_fail,
    short_arm_fails,
    the_two_compared_arms_need_twice_the_processes,
    absent_arm_fails,
    missing_or_failed_control_fails,
    malformed_duplicate_and_unknown_lines_fail,
    not_run_fails_and_test_failure_does_not,
    dead_instrument_fails,
    fisher_and_verdicts,
    report_counts_failures_by_arm_case_and_step,
    parse_reads_verdicts_and_causes,
    parse_tells_death_and_timeout_from_not_running,
    preludes_follow_the_ctest_order,
    runner_and_judge_agree,
    arms_rotate,
    a_round_holds_every_arm_in_proportion,
    failed_control_stops_the_run,
    spent_budget_stops_between_rounds,
    case_names_match_the_source,
    every_cause_of_the_map_is_in_the_source,
)


def selftest():
    failures = 0
    for control in CONTROLS:
        try:
            control()
        except (ControlFailed, Exception) as error:  # each control is judged on its own
            failures += 1
            print(f"{SCRIPT_NAME}: FAILED {control.__name__}: {type(error).__name__}: {error}")
    print(f"{SCRIPT_NAME}: {len(CONTROLS)} control(s), {failures} failure(s)")
    return 1 if failures or not CONTROLS else 0


if __name__ == "__main__":
    if sys.argv[1:] != ["--selftest"]:
        sys.exit(f"usage: {SCRIPT_NAME} --selftest")
    sys.exit(selftest())
