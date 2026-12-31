#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# diag_roda_apura.py - judges the results file of the Windows mouse measurement
# (.github/workflows/diag-roda-windows.yml, written by diag_roda_run.py) and writes its table.
#
# The exit code says whether the MEASUREMENT is complete, never whether the test passed: a test
# failure inside an arm is data. It fails on zero lines, a control that did not pass, an arm without
# exactly its number of processes, a process that did not run, a malformed, unknown or duplicated line, and a
# diagnostic arm with no heartbeat at all.
#
# The arms (one process at a time). N is --rounds: arms A and F, the two that judge the change, run
# 2N processes each, and the other four N each.
#   A  the test without the frame wait of place_pointer (the code before the change)
#   B  A with the instrumentation
#   C  B, only the case wheel_away_from_the_user_is_positive
#   D  B, the pointer moved by absolute SendInput
#   E  A, after the window and input tests that run before it in ctest
#   F  the test with the frame wait (the change being measured)
#
# Criterion of the change, written before any run: it is proved only if the run is complete and F
# has significantly fewer failed processes than A (one-sided Fisher exact test, p <= ALPHA; with F
# at zero that takes at least five failures in A, out of its 2N processes). Otherwise it is not
# proved, and with fewer than five failures in A the flake was not reproduced: no conclusion about
# the change.
#
# Usage: diag_roda_apura.py <results file> --rounds N [--summary <markdown file>]

import argparse
import collections
import math
import re
import sys

SCRIPT_NAME = "diag_roda_apura.py"
ARMS = ("A", "B", "C", "D", "E", "F")
DIAG_ARMS = ("B", "C", "D")
# The two arms that judge the change run twice the processes: at the failure rate measured in the
# gate, N alone would leave the reference short of failures too often.
DOUBLED_ARMS = ("A", "F")
ALPHA = 0.05
CASES = (
    "a_click_without_focus_is_listed",
    "the_wheel_with_focus_and_the_mouse_over_the_window_is_listed",
    "wheel_away_from_the_user_is_positive",
    "the_queue_sample_sees_a_real_mouse_move",
)
WHEEL_AWAY = CASES[2]
ARM_LABELS = {
    "A": "without the change",
    "B": "A, instrumented",
    "C": "B, one case alone",
    "D": "B, moved by SendInput",
    "E": "A, after the earlier window tests",
    "F": "with the change",
}
# (question, arm under test, reference arm, case or None for the whole process)
COMPARISONS = (
    ("the change (F against A)", "F", "A", None),
    ("H4, SendInput against SetCursorPos (D against B)", "D", "B", None),
    ("H2, the case alone against third in line (C against B)", "C", "B", WHEEL_AWAY),
    ("effect of the instrument (B against A)", "B", "A", None),
    ("effect of the earlier tests (E against A)", "E", "A", None),
)

_RESULT_RE = re.compile(
    r"^DIAG result arm=(\w) iter=(\d+) case=(\w+) pass=([01]) step=(-|\w+)$"
)
_BEAT_RE = re.compile(r"^DIAG heartbeat arm=(\w) iter=(\d+) alive=(\d+) total=(\d+)$")
_PRELUDE_RE = re.compile(r"^DIAG prelude arm=E iter=(\d+) test=(\w+) pass=([01])$")
_CONTROL_RE = re.compile(r"^DIAG control pass=([01])$")
_NOTE_RE = re.compile(r"^DIAG note arm=\w iter=\d+ ")


def processes_of(arm, rounds):
    return 2 * rounds if arm in DOUBLED_ARMS else rounds


def expected_cases(arm):
    return (WHEEL_AWAY,) if arm == "C" else CASES


class Results:
    def __init__(self):
        self.records = {}  # (arm, iteration, case) -> (passed, step)
        self.beats = collections.Counter()  # (arm, "alive" or "total") -> count
        self.preludes = collections.Counter()  # (test, passed) -> count
        self.control = []
        self.problems = []

    def iterations(self, arm):
        return {iteration for (a, iteration, _case) in self.records if a == arm}

    def failed_processes(self, arm, case=None):
        return len(
            {
                iteration
                for (a, iteration, name), (passed, _step) in self.records.items()
                if a == arm and not passed and case in (None, name)
            }
        )

    def failures_by_step(self, arm):
        return collections.Counter(
            f"{case}/{step}"
            for (a, _iteration, case), (passed, step) in self.records.items()
            if a == arm and not passed
        )


def _read_result(results, match):
    arm, iteration, case, passed, step = match.groups()
    if arm not in ARMS or case not in expected_cases(arm):
        results.problems.append(f"unknown arm or case: {match.group(0)}")
        return
    key = (arm, int(iteration), case)
    if key in results.records:
        results.problems.append(f"duplicated record: {match.group(0)}")
    results.records[key] = (passed == "1", step)


def _read_line(results, line):
    if match := _RESULT_RE.match(line):
        _read_result(results, match)
    elif match := _BEAT_RE.match(line):
        results.beats[(match.group(1), "alive")] += int(match.group(3))
        results.beats[(match.group(1), "total")] += int(match.group(4))
    elif match := _PRELUDE_RE.match(line):
        results.preludes[(match.group(2), match.group(3) == "1")] += 1
    elif match := _CONTROL_RE.match(line):
        results.control.append(match.group(1) == "1")
    elif not _NOTE_RE.match(line):
        results.problems.append(f"line not understood: {line}")


def _check_arm(results, arm, rounds):
    processes = processes_of(arm, rounds)
    wanted = set(range(1, processes + 1))
    seen = results.iterations(arm)
    if seen != wanted:
        results.problems.append(
            f"arm {arm}: {len(seen & wanted)} of {processes} processes, "
            f"{len(seen - wanted)} out of range"
        )
    short = [
        iteration
        for iteration in sorted(seen)
        if any((arm, iteration, case) not in results.records for case in expected_cases(arm))
    ]
    if short:
        results.problems.append(f"arm {arm}: {len(short)} process(es) with cases missing")
    absent = sum(
        1 for (a, _i, _c), (_p, step) in results.records.items() if a == arm and step == "not_run"
    )
    if absent:
        results.problems.append(f"arm {arm}: {absent} record(s) of a process that did not run")
    if arm in DIAG_ARMS and results.beats[(arm, "total")] == 0:
        results.problems.append(f"arm {arm}: no heartbeat line, the instrument did not run")


def read_results(lines, rounds):
    results = Results()
    if rounds < 1:
        results.problems.append("rounds must be at least 1")
    for line in (raw.strip() for raw in lines):
        if line:
            _read_line(results, line)
    if not results.records:
        results.problems.append("zero result lines: nothing was measured")
    if results.control != [True]:
        results.problems.append(f"the control case did not pass once: {results.control}")
    for arm in ARMS:
        _check_arm(results, arm, rounds)
    return results


def _probability(x, n_test, n_ref, failures):
    return (
        math.comb(n_test, x)
        * math.comb(n_ref, failures - x)
        / math.comb(n_test + n_ref, failures)
    )


def fisher_at_most(f_test, n_test, f_ref, n_ref):
    """Probability of f_test failures or fewer in the arm under test if both arms fail alike."""
    failures = f_test + f_ref
    low = max(0, failures - n_ref)
    return sum(_probability(x, n_test, n_ref, failures) for x in range(low, f_test + 1))


def verdict(f_test, n_test, f_ref, n_ref):
    if fisher_at_most(f_test, n_test, f_ref, n_ref) <= ALPHA:
        return "fewer"
    # "more" in the arm under test is "fewer" in the reference.
    if fisher_at_most(f_ref, n_ref, f_test, n_test) <= ALPHA:
        return "more"
    return "not shown"


def _arm_row(results, arm):
    processes = len(results.iterations(arm))
    failed = results.failed_processes(arm)
    bound = f"{3 / processes:.4f}" if processes and not failed else "-"
    steps = results.failures_by_step(arm)
    detail = ", ".join(f"{key}={count}" for key, count in sorted(steps.items())) or "-"
    alive, total = results.beats[(arm, "alive")], results.beats[(arm, "total")]
    beats = f"{total - alive}/{total}" if total else "-"
    return f"| {arm} | {ARM_LABELS[arm]} | {processes} | {failed} | {bound} | {beats} | {detail} |"


def _comparison_row(results, question, test, ref, case):
    n_test, n_ref = len(results.iterations(test)), len(results.iterations(ref))
    if not n_test or not n_ref:
        return f"| {question} | - | - | - | no data |"
    f_test = results.failed_processes(test, case)
    f_ref = results.failed_processes(ref, case)
    p = fisher_at_most(f_test, n_test, f_ref, n_ref)
    return (
        f"| {question} | {f_test}/{n_test} | {f_ref}/{n_ref} | {p:.4f} | "
        f"{verdict(f_test, n_test, f_ref, n_ref)} |"
    )


def report(results, rounds):
    lines = [
        f"### Diagnostico: falha da roda e do ponteiro no Windows ({2 * rounds} processos nos "
        f"bracos A e F, {rounds} nos demais)",
        "",
        "| arm | what | processes | failed | 95% upper bound if zero | dead heartbeats | "
        "failures by case/step |",
        "|---|---|---|---|---|---|---|",
    ]
    lines += [_arm_row(results, arm) for arm in ARMS]
    lines += [
        "",
        "| comparison | under test | reference | p (one-sided) | under test has |",
        "|---|---|---|---|---|",
    ]
    lines += [_comparison_row(results, *comparison) for comparison in COMPARISONS]
    if results.preludes:
        lines += ["", "Earlier tests run in arm E: " + ", ".join(
            f"{test} {'passed' if passed else 'FAILED'}={count}"
            for (test, passed), count in sorted(results.preludes.items())
        )]
    if results.problems:
        lines += ["", "**Measurement incomplete or invalid:**", ""]
        lines += [f"- {problem}" for problem in results.problems[:40]]
    else:
        lines += ["", "Measurement complete."]
    return "\n".join(lines) + "\n"


def main(argv):
    parser = argparse.ArgumentParser(prog=SCRIPT_NAME)
    parser.add_argument("results")
    parser.add_argument("--rounds", type=int, required=True)
    parser.add_argument("--summary")
    args = parser.parse_args(argv)
    try:
        with open(args.results, encoding="utf-8") as handle:
            lines = handle.read().splitlines()
    except OSError as error:
        print(f"{SCRIPT_NAME}: FAILED: {error}", file=sys.stderr)
        return 1
    results = read_results(lines, args.rounds)
    text = report(results, args.rounds)
    print(text)
    if args.summary:
        with open(args.summary, "a", encoding="utf-8") as handle:
            handle.write(text)
    print(
        f"{SCRIPT_NAME}: {len(results.records)} result record(s), "
        f"{len(results.problems)} problem(s)"
    )
    return 1 if results.problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
