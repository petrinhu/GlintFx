#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
"""check_app_main_error_report.py - APP-MAIN 2 error report, end-to-end driver (plan "caixa de erro A").

Runs the children of tests/app_main_error_report_child.cpp and checks what they do. Every expected
value is decided HERE, from Python literals, and never read from the implementation.

Cases on every system (2):
  entry_stderr_line   the entry program is refused at the callbacks step: exit 1, and the stderr
                      bytes are exactly one line (stderr piped).
  probe_text_pipe     write_error_text puts the UTF-8 bytes of a fixed line on stderr (piped), exact.

Cases on Windows only (7 more, 9 in all; the driver allocates its own console first):
  facts_none, facts_alone, facts_shared, facts_file, facts_nul
                      read_error_report_facts() under five launch shapes (ctypes CreateProcessW).
  text_console        write_error_text on a console with output code page 437: the line is read back
                      from the screen buffer as UTF-16 and must match.
  window_console      the WIN32 entry child, with no standard handles, attaches to the driver's
                      console (DC-2): exit 1, and the line is in the screen buffer.

desktop_visible is printed, not asserted: it is the measurement of DC-4 for the first CI run.
Every Windows child runs inside a Job Object with KILL_ON_JOB_CLOSE, so it never outlives the driver.
Outside Windows the seven Windows-only cases are listed as SKIP with the reason, never silently.
The per-case wait is short on purpose: the sum of the nine stays below half of the ctest TIMEOUT, so
a failure is read case by case and never as a ctest timeout.

Usage:
  check_app_main_error_report.py --entry EXE --probe EXE [--window EXE] --report-dir DIR [--timeout S]

Exit 0 when every case of this system passes, 1 when any fails, 2 on bad usage. It deletes only the
stderr file that the facts_file case itself created (closed, then removed, in a finally); no other
file is removed. A report name carries this run's pid, and a report that already exists is a failure.
It starts one child at a time.
"""

import argparse
import os
import subprocess
import sys

EXPECTED_ENTRY_STDERR = b"glintfx: callbacks failed: invalid_argument (on_frame)\n"
EXPECTED_TEXT_LINE = "glintfx: teste: a\u00e7\u00e3o \u00e9 \u00fc \u20ac\n"
EXPECTED_TEXT_BYTES = EXPECTED_TEXT_LINE.encode("utf-8")
DEFAULT_TIMEOUT_SECONDS = 6
LINUX_CASE_COUNT = 2
WINDOWS_CASE_COUNT = 9
WINDOWS_ONLY_CASES = ("facts_none", "facts_alone", "facts_shared", "facts_file", "facts_nul",
                      "text_console", "window_console")
# Expected (console, stderr) per launch shape. None means the console is not asserted for that shape.
EXPECTED_FACTS = {
    "facts_none": ("none", "none"),
    "facts_alone": ("alone", "console"),
    "facts_shared": ("shared", "console"),
    "facts_file": (None, "redirected"),
    "facts_nul": (None, "redirected"),
}
WINDOWS_CONSOLE_COLUMNS = 80


def report_path(report_dir, name):
    return os.path.join(report_dir, "app_error_report_%s_%d.txt" % (name, os.getpid()))


def parse_facts(text):
    values = {}
    for line in text.splitlines():
        key, sep, value = line.partition(":")
        if sep:
            values[key] = value
    return values


def run_piped(exe, args, report_dir, timeout):
    """Run a child with stderr piped; return (exit code, stderr bytes)."""
    completed = subprocess.run(
        [os.path.abspath(exe)] + args,
        cwd=os.path.abspath(report_dir),
        stdin=subprocess.DEVNULL,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.PIPE,
        timeout=timeout,
        check=False,
    )
    return completed.returncode, completed.stderr


def case_entry_stderr_line(entry, probe, report_dir, timeout):
    code, err = run_piped(entry, [], report_dir, timeout)
    problems = []
    if code != 1:
        problems.append("exit code %d, expected 1" % code)
    if err != EXPECTED_ENTRY_STDERR:
        problems.append("stderr %r, expected %r" % (err, EXPECTED_ENTRY_STDERR))
    return problems


def case_probe_text_pipe(entry, probe, report_dir, timeout):
    code, err = run_piped(probe, ["text"], report_dir, timeout)
    problems = []
    if code != 0:
        problems.append("exit code %d, expected 0" % code)
    if err != EXPECTED_TEXT_BYTES:
        problems.append("stderr %r, expected %r" % (err, EXPECTED_TEXT_BYTES))
    return problems


# ----- Windows only: ctypes launch, Job Object, console readback. Proved by the Windows CI only. -----

GENERIC_READ = 0x80000000
GENERIC_WRITE = 0x40000000
SHARE_READ_WRITE = 0x00000003
CREATE_ALWAYS = 2
OPEN_EXISTING = 3
DETACHED_PROCESS = 0x00000008
CREATE_NEW_CONSOLE = 0x00000010
STARTF_USESTDHANDLES = 0x00000100
JOB_OBJECT_EXTENDED_LIMIT_INFORMATION_CLASS = 9
JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE = 0x00002000
SEM_FAILCRITICALERRORS = 0x0001
SEM_NOGPFAULTERRORBOX = 0x0002
WAIT_OBJECT_0 = 0
OEM_CODE_PAGE = 437


def win_api():
    """Declare the Win32 calls and structures the driver needs. Windows only; imports stay here."""
    import ctypes
    from ctypes import wintypes

    class STARTUPINFOW(ctypes.Structure):
        _fields_ = [
            ("cb", wintypes.DWORD), ("lpReserved", wintypes.LPWSTR), ("lpDesktop", wintypes.LPWSTR),
            ("lpTitle", wintypes.LPWSTR), ("dwX", wintypes.DWORD), ("dwY", wintypes.DWORD),
            ("dwXSize", wintypes.DWORD), ("dwYSize", wintypes.DWORD),
            ("dwXCountChars", wintypes.DWORD), ("dwYCountChars", wintypes.DWORD),
            ("dwFillAttribute", wintypes.DWORD), ("dwFlags", wintypes.DWORD),
            ("wShowWindow", wintypes.WORD), ("cbReserved2", wintypes.WORD),
            ("lpReserved2", ctypes.c_void_p), ("hStdInput", wintypes.HANDLE),
            ("hStdOutput", wintypes.HANDLE), ("hStdError", wintypes.HANDLE),
        ]

    class PROCESS_INFORMATION(ctypes.Structure):
        _fields_ = [("hProcess", wintypes.HANDLE), ("hThread", wintypes.HANDLE),
                    ("dwProcessId", wintypes.DWORD), ("dwThreadId", wintypes.DWORD)]

    class SECURITY_ATTRIBUTES(ctypes.Structure):
        _fields_ = [("nLength", wintypes.DWORD), ("lpSecurityDescriptor", ctypes.c_void_p),
                    ("bInheritHandle", wintypes.BOOL)]

    class COORD(ctypes.Structure):
        _fields_ = [("X", ctypes.c_short), ("Y", ctypes.c_short)]

    class SMALL_RECT(ctypes.Structure):
        _fields_ = [("Left", ctypes.c_short), ("Top", ctypes.c_short),
                    ("Right", ctypes.c_short), ("Bottom", ctypes.c_short)]

    class CONSOLE_SCREEN_BUFFER_INFO(ctypes.Structure):
        _fields_ = [("dwSize", COORD), ("dwCursorPosition", COORD), ("wAttributes", wintypes.WORD),
                    ("srWindow", SMALL_RECT), ("dwMaximumWindowSize", COORD)]

    class JOB_BASIC_LIMIT(ctypes.Structure):
        _fields_ = [("PerProcessUserTimeLimit", ctypes.c_int64),
                    ("PerJobUserTimeLimit", ctypes.c_int64), ("LimitFlags", wintypes.DWORD),
                    ("MinimumWorkingSetSize", ctypes.c_size_t),
                    ("MaximumWorkingSetSize", ctypes.c_size_t), ("ActiveProcessLimit", wintypes.DWORD),
                    ("Affinity", ctypes.c_size_t), ("PriorityClass", wintypes.DWORD),
                    ("SchedulingClass", wintypes.DWORD)]

    class IO_COUNTERS(ctypes.Structure):
        _fields_ = [(name, ctypes.c_uint64) for name in (
            "ReadOperationCount", "WriteOperationCount", "OtherOperationCount",
            "ReadTransferCount", "WriteTransferCount", "OtherTransferCount")]

    class JOB_EXTENDED_LIMIT(ctypes.Structure):
        _fields_ = [("BasicLimitInformation", JOB_BASIC_LIMIT), ("IoInfo", IO_COUNTERS),
                    ("ProcessMemoryLimit", ctypes.c_size_t), ("JobMemoryLimit", ctypes.c_size_t),
                    ("PeakProcessMemoryUsed", ctypes.c_size_t), ("PeakJobMemoryUsed", ctypes.c_size_t)]

    k32 = ctypes.WinDLL("kernel32", use_last_error=True)
    k32.CreateFileW.restype = wintypes.HANDLE
    k32.CreateFileW.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD, ctypes.c_void_p,
                                wintypes.DWORD, wintypes.DWORD, wintypes.HANDLE]
    k32.CreateJobObjectW.restype = wintypes.HANDLE
    k32.CreateJobObjectW.argtypes = [ctypes.c_void_p, wintypes.LPCWSTR]
    k32.CreateProcessW.argtypes = [wintypes.LPCWSTR, wintypes.LPWSTR, ctypes.c_void_p,
                                   ctypes.c_void_p, wintypes.BOOL, wintypes.DWORD, ctypes.c_void_p,
                                   wintypes.LPCWSTR, ctypes.c_void_p, ctypes.c_void_p]
    k32.ReadConsoleOutputCharacterW.argtypes = [wintypes.HANDLE, ctypes.c_wchar_p, wintypes.DWORD,
                                                COORD, ctypes.POINTER(wintypes.DWORD)]
    k32.FillConsoleOutputCharacterW.argtypes = [wintypes.HANDLE, wintypes.WCHAR, wintypes.DWORD,
                                                COORD, ctypes.POINTER(wintypes.DWORD)]
    k32.GetConsoleScreenBufferInfo.argtypes = [wintypes.HANDLE, ctypes.POINTER(CONSOLE_SCREEN_BUFFER_INFO)]
    k32.SetConsoleCursorPosition.argtypes = [wintypes.HANDLE, COORD]
    k32.SetInformationJobObject.argtypes = [wintypes.HANDLE, ctypes.c_int, ctypes.c_void_p,
                                            wintypes.DWORD]
    k32.AssignProcessToJobObject.argtypes = [wintypes.HANDLE, wintypes.HANDLE]
    k32.WaitForSingleObject.argtypes = [wintypes.HANDLE, wintypes.DWORD]
    k32.TerminateProcess.argtypes = [wintypes.HANDLE, wintypes.UINT]
    k32.GetExitCodeProcess.argtypes = [wintypes.HANDLE, ctypes.POINTER(wintypes.DWORD)]
    k32.CloseHandle.argtypes = [wintypes.HANDLE]
    return ctypes, wintypes, k32, {
        "STARTUPINFOW": STARTUPINFOW, "PROCESS_INFORMATION": PROCESS_INFORMATION,
        "SECURITY_ATTRIBUTES": SECURITY_ATTRIBUTES, "COORD": COORD,
        "CSBI": CONSOLE_SCREEN_BUFFER_INFO, "JOB_EXTENDED_LIMIT": JOB_EXTENDED_LIMIT,
    }


def win_open_inheritable(ctypes, k32, t, path, access, share, disposition):
    """Open a file or device as an inheritable handle, for the child's standard handles."""
    sa = t["SECURITY_ATTRIBUTES"](ctypes.sizeof(t["SECURITY_ATTRIBUTES"]), None, True)
    handle = k32.CreateFileW(path, access, share, ctypes.byref(sa), disposition, 0, None)
    if not handle or handle == ctypes.c_void_p(-1).value:
        raise OSError("CreateFileW %s failed with %d" % (path, ctypes.get_last_error()))
    return handle


def win_spawn(ctypes, wintypes, k32, t, exe, args, flags, std_error, report_dir, timeout):
    """Start one child in a kill-on-close Job, wait for it, return its exit code.

    std_error None: no STARTF_USESTDHANDLES, the child inherits what the process has.
    std_error 0: STARTF_USESTDHANDLES with a null stderr (the 'none' shape).
    std_error a handle: that handle is the child's stderr.
    """
    si = t["STARTUPINFOW"]()
    si.cb = ctypes.sizeof(si)
    if std_error is not None:
        si.dwFlags = STARTF_USESTDHANDLES
        si.hStdError = std_error
    pi = t["PROCESS_INFORMATION"]()
    command = ctypes.create_unicode_buffer(" ".join(['"%s"' % os.path.abspath(exe)] + args))
    job = k32.CreateJobObjectW(None, None)
    info = t["JOB_EXTENDED_LIMIT"]()
    info.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
    k32.SetInformationJobObject(job, JOB_OBJECT_EXTENDED_LIMIT_INFORMATION_CLASS,
                                ctypes.byref(info), ctypes.sizeof(info))
    # No inheritance when the child gets no handle from here: a new console then gives it its own.
    inherit = std_error is not None
    ok = k32.CreateProcessW(None, command, None, None, inherit, flags, None,
                            os.path.abspath(report_dir), ctypes.byref(si), ctypes.byref(pi))
    if not ok:
        k32.CloseHandle(job)
        raise OSError("CreateProcessW %s failed with %d" % (exe, ctypes.get_last_error()))
    finished = False
    code = wintypes.DWORD(0)
    try:
        if not k32.AssignProcessToJobObject(job, pi.hProcess):
            raise OSError("AssignProcessToJobObject failed with %d" % ctypes.get_last_error())
        finished = k32.WaitForSingleObject(pi.hProcess, int(timeout * 1000)) == WAIT_OBJECT_0
        if not finished:
            raise subprocess.TimeoutExpired(exe, timeout)
        k32.GetExitCodeProcess(pi.hProcess, ctypes.byref(code))
    finally:
        if not finished:
            k32.TerminateProcess(pi.hProcess, 1)
        k32.CloseHandle(pi.hProcess)
        k32.CloseHandle(pi.hThread)
        k32.CloseHandle(job)
    return code.value


def win_clear_console(ctypes, wintypes, k32, t, out):
    """Blank the screen buffer and put the cursor at (0, 0), so a readback sees only this child."""
    info = t["CSBI"]()
    k32.GetConsoleScreenBufferInfo(out, ctypes.byref(info))
    written = wintypes.DWORD(0)
    cells = info.dwSize.X * info.dwSize.Y
    k32.FillConsoleOutputCharacterW(out, " ", cells, t["COORD"](0, 0), ctypes.byref(written))
    k32.SetConsoleCursorPosition(out, t["COORD"](0, 0))


def win_read_row(ctypes, wintypes, k32, t, out, columns):
    """Read one row of the screen buffer from (0, 0) as text, trailing blanks removed."""
    buffer = ctypes.create_unicode_buffer(columns + 1)
    read = wintypes.DWORD(0)
    k32.ReadConsoleOutputCharacterW(out, buffer, columns, t["COORD"](0, 0), ctypes.byref(read))
    return buffer.value.rstrip()


def win_facts_case(ctypes, wintypes, k32, t, name, exe, report_dir, timeout, flags, std_error):
    """Run the probe in one launch shape and check the facts it reports."""
    report = report_path(report_dir, name)
    if os.path.exists(report):
        return ["%s: report already exists before the run" % name]
    os.environ["GLINTFX_FACTS_REPORT"] = os.path.basename(report)
    code = win_spawn(ctypes, wintypes, k32, t, exe, ["facts"], flags, std_error, report_dir, timeout)
    if not os.path.exists(report):
        return ["%s: exit %d, no facts report was written" % (name, code)]
    with open(report, "r", encoding="utf-8") as handle:
        found = parse_facts(handle.read())
    sys.stdout.write("INFO %s desktop_visible=%s (measured, not asserted)\n" % (
        name, found.get("desktop_visible")))
    expect_console, expect_stderr = EXPECTED_FACTS[name]
    problems = []
    if code != 0:
        problems.append("%s: exit code %d, expected 0" % (name, code))
    if found.get("stderr") != expect_stderr:
        problems.append("%s: stderr %r, expected %r" % (name, found.get("stderr"), expect_stderr))
    if expect_console is not None and found.get("console") != expect_console:
        problems.append("%s: console %r, expected %r" % (name, found.get("console"), expect_console))
    return problems


def windows_cases(probe, window, report_dir, timeout):
    """Return (name, callable) for the seven Windows-only cases, run in this order."""
    ctypes, wintypes, k32, t = win_api()
    k32.FreeConsole()
    k32.AllocConsole()
    conout = win_open_inheritable(ctypes, k32, t, "CONOUT$",
                                  GENERIC_READ | GENERIC_WRITE, SHARE_READ_WRITE, OPEN_EXISTING)
    cases = []

    def facts(name, flags, std_error_of):
        def run():
            return win_facts_case(ctypes, wintypes, k32, t, name, probe, report_dir, timeout,
                                  flags, std_error_of())
        return run

    cases.append(("facts_none", facts("facts_none", DETACHED_PROCESS, lambda: 0)))
    cases.append(("facts_alone", facts("facts_alone", CREATE_NEW_CONSOLE, lambda: None)))
    cases.append(("facts_shared", facts("facts_shared", 0, lambda: conout)))

    def redirected(name, device, disposition):
        def run():
            if device == "NUL":
                handle = win_open_inheritable(ctypes, k32, t, "NUL", GENERIC_WRITE,
                                              SHARE_READ_WRITE, disposition)
                return win_facts_case(ctypes, wintypes, k32, t, name, probe, report_dir, timeout,
                                      0, handle)
            # The file is created by this case, so this case removes it: the handle is closed
            # first, because Windows refuses to delete a file that still has an open handle.
            path = os.path.join(report_dir, "%s_%d.err" % (name, os.getpid()))
            handle = win_open_inheritable(ctypes, k32, t, path, GENERIC_WRITE, SHARE_READ_WRITE,
                                          disposition)
            try:
                return win_facts_case(ctypes, wintypes, k32, t, name, probe, report_dir, timeout,
                                      0, handle)
            finally:
                k32.CloseHandle(handle)
                os.remove(path)
        return run

    cases.append(("facts_file", redirected("facts_file", "file", CREATE_ALWAYS)))
    cases.append(("facts_nul", redirected("facts_nul", "NUL", OPEN_EXISTING)))

    def text_console():
        out = conout
        win_clear_console(ctypes, wintypes, k32, t, out)
        k32.SetConsoleOutputCP(OEM_CODE_PAGE)
        code = win_spawn(ctypes, wintypes, k32, t, probe, ["text"], 0, out, report_dir, timeout)
        found = win_read_row(ctypes, wintypes, k32, t, out, WINDOWS_CONSOLE_COLUMNS)
        problems = []
        if code != 0:
            problems.append("text_console: exit code %d, expected 0" % code)
        if found != EXPECTED_TEXT_LINE.rstrip("\n"):
            problems.append("text_console: screen row %r, expected %r" % (
                found, EXPECTED_TEXT_LINE.rstrip("\n")))
        return problems

    def window_console():
        out = conout
        win_clear_console(ctypes, wintypes, k32, t, out)
        code = win_spawn(ctypes, wintypes, k32, t, window, [], 0, 0, report_dir, timeout)
        found = win_read_row(ctypes, wintypes, k32, t, out, WINDOWS_CONSOLE_COLUMNS + 80)
        problems = []
        if code != 1:
            problems.append("window_console: exit code %d, expected 1" % code)
        if found != EXPECTED_ENTRY_STDERR.decode("ascii").rstrip("\n"):
            problems.append("window_console: screen row %r, expected the callbacks line" % found)
        return problems

    cases.append(("text_console", text_console))
    cases.append(("window_console", window_console))
    return cases


def run_cases(cases):
    """Run (name, callable) pairs; return (passed names, problems)."""
    passed = []
    problems = []
    for name, run in cases:
        try:
            found = run()
        except (OSError, subprocess.TimeoutExpired) as error:
            found = ["%s: driver: %s" % (name, error)]
        if found:
            problems.extend(found)
        else:
            passed.append(name)
    return passed, problems


def main(argv):
    # A verdict must print whatever the console codec: a character outside it (a read-back row, a
    # path) is shown escaped, never a UnicodeEncodeError that hides the FAIL lines (CI job 321).
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(errors="backslashreplace")
    if hasattr(sys.stderr, "reconfigure"):
        sys.stderr.reconfigure(errors="backslashreplace")
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[1])
    parser.add_argument("--entry", required=True)
    parser.add_argument("--probe", required=True)
    parser.add_argument("--window")
    parser.add_argument("--report-dir", required=True)
    parser.add_argument("--timeout", type=int, default=DEFAULT_TIMEOUT_SECONDS)
    args = parser.parse_args(argv)
    if os.name == "nt" and not args.window:
        sys.stderr.write("check_app_main_error_report: --window is required on Windows\n")
        return 2
    cases = [
        ("entry_stderr_line", lambda: case_entry_stderr_line(args.entry, args.probe, args.report_dir, args.timeout)),
        ("probe_text_pipe", lambda: case_probe_text_pipe(args.entry, args.probe, args.report_dir, args.timeout)),
    ]
    expected = LINUX_CASE_COUNT
    if os.name == "nt":
        import ctypes
        # Inherited by every child: a crash reports and exits instead of opening a system dialog.
        ctypes.WinDLL("kernel32").SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX)
        cases += windows_cases(args.probe, args.window, args.report_dir, args.timeout)
        expected = WINDOWS_CASE_COUNT
    else:
        for name in WINDOWS_ONLY_CASES:
            sys.stdout.write("SKIP %s: Windows only (needs a Win32 console and handles)\n" % name)
    passed, problems = run_cases(cases)
    for name in passed:
        sys.stdout.write("PASS %s\n" % name)
    for problem in problems:
        sys.stdout.write("FAIL %s\n" % problem)
    sys.stdout.write("cases: %d passed of %d expected on this system\n" % (len(passed), expected))
    return 1 if problems or len(passed) < expected else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
