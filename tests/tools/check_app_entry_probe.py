#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
"""check_app_entry_probe.py - APP-API, criterion 11 (plano.md section 2).

Runs the console and the window build of tests/app_entry_probe.cpp and checks
four things for each one:

  1. the exit code is the expected one (static value plus the minor version);
  2. the static destructor ran: the marker file exists and says "done";
  3. the PE subsystem field of the executable is 2 (windows) for the window
     build and 3 (console) for the console build;
  4. the program finished inside the time limit. A window build has no console,
     so its output is never read (stdout and stderr go to DEVNULL).

Usage:
  check_app_entry_probe.py --console EXE --window EXE --marker-dir DIR
                           --expect-code N [--timeout SECONDS]

Exit 0 when all checks pass, 1 when any fails, 2 on bad usage. It never
deletes a file: every run uses a marker name built from its own pid, and a
marker that already exists is reported as a failure, not overwritten.
"""

import argparse
import os
import struct
import subprocess
import sys

SUBSYSTEM_WINDOWS_GUI = 2
SUBSYSTEM_WINDOWS_CUI = 3
MARKER_TEXT = b"done"
PE_OPTIONAL_SUBSYSTEM_OFFSET = 68
PE_SIGNATURE_OFFSET = 0x3C
PE_OPTIONAL_HEADER_OFFSET_FROM_PE = 4 + 20
PE_MAGIC_PE32 = 0x10B
PE_MAGIC_PE32_PLUS = 0x20B


def read_pe_subsystem(path):
    """Return the Subsystem field of the PE header, or raise ValueError."""
    with open(path, "rb") as handle:
        head = handle.read(8192)
    if len(head) < PE_SIGNATURE_OFFSET + 4 or head[:2] != b"MZ":
        raise ValueError("not a PE file (no MZ header)")
    (pe_offset,) = struct.unpack_from("<I", head, PE_SIGNATURE_OFFSET)
    if head[pe_offset:pe_offset + 4] != b"PE\0\0":
        raise ValueError("not a PE file (no PE signature)")
    optional = pe_offset + PE_OPTIONAL_HEADER_OFFSET_FROM_PE
    (magic,) = struct.unpack_from("<H", head, optional)
    if magic not in (PE_MAGIC_PE32, PE_MAGIC_PE32_PLUS):
        raise ValueError("unknown optional header magic 0x%x" % magic)
    (subsystem,) = struct.unpack_from("<H", head, optional + PE_OPTIONAL_SUBSYSTEM_OFFSET)
    return subsystem


def check_subsystem(label, exe, expected):
    """Return a list of problems for the subsystem field of one executable."""
    try:
        found = read_pe_subsystem(exe)
    except (OSError, ValueError, struct.error) as error:
        return ["%s: cannot read the PE subsystem of %s: %s" % (label, exe, error)]
    if found != expected:
        return ["%s: subsystem is %d, expected %d" % (label, found, expected)]
    return []


def run_probe(label, exe, marker_dir, expect_code, timeout):
    """Run one build and return (problems, returncode_or_None)."""
    marker = os.path.join(marker_dir, "app_entry_%s_%d.mark" % (label, os.getpid()))
    if os.path.exists(marker):
        return (["%s: marker %s already exists before the run" % (label, marker)], None)
    try:
        completed = subprocess.run(
            [exe, marker],
            stdin=subprocess.DEVNULL,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
            timeout=timeout,
            check=False,
        )
    except subprocess.TimeoutExpired:
        return (["%s: did not finish within %d s" % (label, timeout)], None)
    except OSError as error:
        return (["%s: cannot start %s: %s" % (label, exe, error)], None)

    problems = []
    if completed.returncode != expect_code:
        problems.append(
            "%s: exit code %d, expected %d" % (label, completed.returncode, expect_code)
        )
    try:
        with open(marker, "rb") as handle:
            text = handle.read()
    except OSError:
        problems.append("%s: static destructor did not run (no marker file)" % label)
    else:
        if text != MARKER_TEXT:
            problems.append("%s: marker content %r, expected %r" % (label, text, MARKER_TEXT))
    return (problems, completed.returncode)


def parse_args(argv):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--console", required=True)
    parser.add_argument("--window", required=True)
    parser.add_argument("--marker-dir", required=True)
    parser.add_argument("--expect-code", type=int, required=True)
    parser.add_argument("--timeout", type=int, default=30)
    return parser.parse_args(argv)


def main(argv):
    args = parse_args(argv)
    problems = []
    problems += check_subsystem("console", args.console, SUBSYSTEM_WINDOWS_CUI)
    problems += check_subsystem("window", args.window, SUBSYSTEM_WINDOWS_GUI)
    console_problems, console_rc = run_probe(
        "console", args.console, args.marker_dir, args.expect_code, args.timeout
    )
    window_problems, window_rc = run_probe(
        "window", args.window, args.marker_dir, args.expect_code, args.timeout
    )
    problems += console_problems + window_problems
    if problems:
        for line in problems:
            print("app_entry_probe: " + line)
        print("app_entry_probe: REPROVADO (%d problema(s))" % len(problems))
        return 1
    print(
        "app_entry_probe: OK console(subsystem=%d, rc=%s) window(subsystem=%d, rc=%s)"
        % (SUBSYSTEM_WINDOWS_CUI, console_rc, SUBSYSTEM_WINDOWS_GUI, window_rc)
    )
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
