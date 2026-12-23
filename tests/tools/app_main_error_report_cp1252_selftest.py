#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""app_main_error_report_cp1252_selftest.py - the driver's report must print under a cp1252 console.

check_app_main_error_report.py printed its FAIL lines with the codec of the console. On a Windows
console in cp1252 a character outside that code page (the box drawing U+251C, from a read-back row)
raised UnicodeEncodeError and hid the verdict (CI job 321). This selftest reproduces the defect on any
system without compiling anything: the entry and probe paths name files that do not exist, and the
path carries U+2192, which cp1252 cannot encode. The driver then prints a FAIL line with that path,
under PYTHONIOENCODING=cp1252, and the run must end with its own verdict, not a traceback.

The expected values are Python literals decided here. The driver is run as a child, never imported.
On Windows the driver also runs its console cases, which need a real window, so this selftest prints
SKIP there and says why; the Linux path shares the same print code.

Exit 0 when every check passes, 1 when any fails. It writes no file.
"""

import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DRIVER = os.path.join(HERE, "check_app_main_error_report.py")
ODD_NAME = "missing_\u2192_entry"
ENCODING = "cp1252"


def main():
    if os.name == "nt":
        sys.stdout.write("SKIP app_main_error_report_cp1252: Windows runs the console cases, which need "
                         "a window; the Linux run covers the print path\n")
        return 0
    env = dict(os.environ)
    env["PYTHONIOENCODING"] = ENCODING
    command = [
        sys.executable, DRIVER,
        "--entry", os.path.join(HERE, ODD_NAME),
        "--probe", os.path.join(HERE, "missing_probe"),
        "--report-dir", HERE,
    ]
    completed = subprocess.run(command, env=env, stdin=subprocess.DEVNULL,
                               stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=60, check=False)
    out = completed.stdout
    err = completed.stderr
    problems = []
    if completed.returncode != 1:
        problems.append("exit code %d, expected 1 (both cases fail)" % completed.returncode)
    if b"UnicodeEncodeError" in err or b"Traceback" in err:
        problems.append("the driver crashed while printing: %r" % err[-300:])
    if b"FAIL " not in out:
        problems.append("no FAIL line on stdout, so the verdict was hidden")
    if b"cases: 0 passed of 2 expected" not in out:
        problems.append("no closing verdict line 'cases: 0 passed of 2 expected'")
    if problems:
        for problem in problems:
            sys.stdout.write("FAIL app_main_error_report_cp1252: %s\n" % problem)
        return 1
    sys.stdout.write("PASS app_main_error_report_cp1252: verdict printed under %s\n" % ENCODING)
    return 0


if __name__ == "__main__":
    sys.exit(main())
