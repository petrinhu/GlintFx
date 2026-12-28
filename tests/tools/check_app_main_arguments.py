#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
"""check_app_main_arguments.py - APP-MAIN (arguments), end-to-end driver.

Runs each child variant of tests/app_main_arguments_child.cpp, one at a time, with a time limit, and
checks what the child reports. The child writes "count:<N>" and then "arg:<hex>" per argument into
the file named by GLINTFX_ARGS_REPORT. The expected text is decided HERE, from Python literals, and
never read from the implementation.

The command line is the same on every system:

  Windows: the literal line '"<exe>" a\u00e7\u00e3o \u65e5\u672c "" "a b" a\\"b' goes to CreateProcessW as a string,
           so the system parses it. Python passes a str to CreateProcessW unchanged.
  others:  the list [exe, "a\u00e7\u00e3o", "\u65e5\u672c", "", "a b", 'a"b'] goes to execve as it is.

Usage:
  check_app_main_arguments.py --variant LABEL=EXE [--variant LABEL=EXE ...]
                              --report-dir DIR [--timeout SECONDS]

Exit 0 when every variant passes, 1 when any fails, 2 on bad usage. It never deletes a file: each
report name carries the pid of this run, and a report that already exists is a failure, not
overwritten. It starts at most one child at a time and never lets a child start another process.
"""

import argparse
import os
import subprocess
import sys

EXPECTED_ARGUMENTS = ["a\u00e7\u00e3o", "\u65e5\u672c", "", "a b", 'a"b']
REPORT_ENV = "GLINTFX_ARGS_REPORT"
DEFAULT_TIMEOUT_SECONDS = 20


def expected_report_text():
    """Return the report text the child must write for EXPECTED_ARGUMENTS."""
    lines = ["count:%d" % len(EXPECTED_ARGUMENTS)]
    for argument in EXPECTED_ARGUMENTS:
        lines.append("arg:" + argument.encode("utf-8").hex())
    return "\n".join(lines) + "\n"


def command_for(exe):
    """Return the argument for subprocess.Popen: a command-line string on Windows, a list otherwise."""
    if os.name == "nt":
        return '"%s" a\u00e7\u00e3o \u65e5\u672c "" "a b" a\\"b' % exe
    return [exe] + EXPECTED_ARGUMENTS


def report_path_for(report_dir, label):
    """Return a report file name that carries this run's pid."""
    return os.path.join(report_dir, "app_main_args_%s_%d.txt" % (label, os.getpid()))


def run_child(label, exe, report_dir, timeout):
    """Run one variant and return a list of problems (empty when it passes)."""
    report = report_path_for(report_dir, label)
    if os.path.exists(report):
        return ["%s: report %s already exists before the run" % (label, report)]
    env = dict(os.environ)
    # The child gets only the ASCII file name and runs with cwd = report_dir: a report path with
    # accents would reach the child through std::getenv (ANSI code page on Windows) and be lost.
    env[REPORT_ENV] = os.path.basename(report)
    try:
        completed = subprocess.run(
            command_for(os.path.abspath(exe)),
            env=env,
            cwd=os.path.abspath(report_dir),
            stdin=subprocess.DEVNULL,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
            timeout=timeout,
            check=False,
        )
    except subprocess.TimeoutExpired:
        return ["%s: child did not finish within %d s" % (label, timeout)]
    except OSError as error:
        return ["%s: cannot start %s: %s" % (label, exe, error)]
    problems = []
    if completed.returncode != 0:
        problems.append("%s: exit code %d, expected 0" % (label, completed.returncode))
    if not os.path.exists(report):
        problems.append("%s: no report was written" % label)
        return problems
    with open(report, "rb") as handle:
        found = handle.read().decode("utf-8", errors="replace")
    if found != expected_report_text():
        problems.append(
            "%s: report differs. expected %r, found %r"
            % (label, expected_report_text(), found)
        )
    return problems


def parse_variants(pairs):
    """Turn LABEL=EXE strings into (label, exe) pairs, or raise ValueError."""
    variants = []
    for pair in pairs:
        label, sep, exe = pair.partition("=")
        if not sep or not label or not exe:
            raise ValueError("variant must be LABEL=EXE, got %r" % pair)
        variants.append((label, exe))
    if not variants:
        raise ValueError("no variant given")
    return variants


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[1])
    parser.add_argument("--variant", action="append", default=[], required=True)
    parser.add_argument("--report-dir", required=True)
    parser.add_argument("--timeout", type=int, default=DEFAULT_TIMEOUT_SECONDS)
    args = parser.parse_args(argv)
    try:
        variants = parse_variants(args.variant)
    except ValueError as error:
        sys.stderr.write("check_app_main_arguments: %s\n" % error)
        return 2
    failed = False
    for label, exe in variants:
        problems = run_child(label, exe, args.report_dir, args.timeout)
        if problems:
            failed = True
            for problem in problems:
                sys.stdout.write("FAIL %s\n" % problem)
        else:
            sys.stdout.write("PASS %s: %d arguments as expected\n" % (label, len(EXPECTED_ARGUMENTS)))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
