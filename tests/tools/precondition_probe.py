#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# precondition_probe.py - the shared mechanics of the precondition gates
# (check_rslt_precondition.py, check_loop_mark_precondition.py and
# check_rng_precondition.py): compile one fixture with and without NDEBUG
# against the already-built library, run it, and read how it stopped.
# Extracted on the third use (RNG-DIST) so that a Windows fix lands in one
# file instead of three. A library module, not a gate: it registers no test.
#
# WHY THE FIXTURE IS COMPILED TWICE: the preconditions under test live in
# header-only inline code, so NDEBUG is a property of the fixture's own
# translation unit, never of how libglintfx was built.
#
# STD-FLAG-WIN (GODS_LAWS.md GL-04): the C++23 flag is CMake's own
# CMAKE_CXX23_STANDARD_COMPILE_OPTION, never a literal; MSVC does not accept
# "/std:c++23".
#
# CRT-LINK-WIN (GODS_LAWS.md GL-04): both fixture compiles use the SAME C
# runtime choice glintfx_library was linked against
# ($<TARGET_PROPERTY:glintfx_library,MSVC_RUNTIME_LIBRARY>); the NDEBUG
# toggle never flips it, otherwise the static build fails at link (LNK2038).
#
# THE WINDOWS INTERACTIVE-DIALOG RISK: an assert()-triggered abort() can raise
# a modal dialog that hangs an unattended runner. Three mitigations:
# apply_windows_crash_dialog_suppression() (SetErrorMode, inherited by the
# child), the force-included tests/harness/win_crt_dialog_suppress.hpp
# (from inside the fixture's process, proved by its marker), and
# FIXTURE_TIMEOUT_SECONDS.
#
# Each function below does one thing (GODS_LAWS.md GL-17).

import ctypes
import os
import pathlib
import subprocess
import sys

ROOT_DIR = pathlib.Path(__file__).resolve().parent.parent.parent

# The name of the gate that imported this module, used as its message prefix.
SCRIPT_NAME = pathlib.Path(sys.argv[0]).name

# Force-included on the MSVC compile only; the marker text is duplicated from
# that header (see the comment there).
CRT_DIALOG_SUPPRESSION_HEADER = (
    ROOT_DIR / "tests" / "harness" / "win_crt_dialog_suppress.hpp"
)
CRT_DIALOG_SUPPRESSION_MARKER = "glintfx_test: CRT dialog suppression applied"

# Generous enough to run one small binary; tight enough that a hung dialog
# fails the gate in minutes.
FIXTURE_TIMEOUT_SECONDS = 60

# CMake's four MSVC_RUNTIME_LIBRARY strings and the cl.exe flag of each.
MSVC_RUNTIME_LIBRARY_TO_FLAG = {
    "MultiThreaded": "/MT",
    "MultiThreadedDebug": "/MTd",
    "MultiThreadedDLL": "/MD",
    "MultiThreadedDebugDLL": "/MDd",
}


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


def is_msvc(compiler_id):
    return compiler_id == "MSVC"


def resolve_msvc_runtime_flag(msvc_runtime_library):
    flag = MSVC_RUNTIME_LIBRARY_TO_FLAG.get(msvc_runtime_library)
    if flag is None:
        fail(
            f"unrecognized MSVC_RUNTIME_LIBRARY value: '{msvc_runtime_library}' - expected one of "
            f"{sorted(MSVC_RUNTIME_LIBRARY_TO_FLAG)}"
        )
    return flag


def require_args(argv, fixture_src):
    """The eight positional arguments every precondition gate takes."""
    if len(argv) != 9:
        fail(
            f"usage: {SCRIPT_NAME} <include-dir> <generated-include-dir> "
            "<runtime-dir> <linker-dir> <cxx-compiler> <compiler-id> <cxx-standard-flag> "
            "<msvc-runtime-library>"
        )
    (
        include_dir,
        generated_include_dir,
        runtime_dir,
        linker_dir,
        cxx,
        compiler_id,
        cxx_standard_flag,
        msvc_runtime_library,
    ) = argv[1:]
    for label, path in (
        ("include dir", include_dir),
        ("generated include dir", generated_include_dir),
        ("runtime dir", runtime_dir),
        ("linker dir", linker_dir),
    ):
        if not pathlib.Path(path).is_dir():
            fail(f"{label} not found: {path}")
    if not fixture_src.is_file():
        fail(f"fixture source not found: {fixture_src}")
    if not cxx_standard_flag:
        fail("cxx-standard-flag is empty - CMAKE_CXX23_STANDARD_COMPILE_OPTION did not resolve")
    if is_msvc(compiler_id) and not msvc_runtime_library:
        fail(
            "msvc-runtime-library is empty on MSVC - "
            "$<TARGET_PROPERTY:glintfx_library,MSVC_RUNTIME_LIBRARY> did not resolve"
        )
    return (
        include_dir,
        generated_include_dir,
        runtime_dir,
        linker_dir,
        cxx,
        compiler_id,
        cxx_standard_flag,
        msvc_runtime_library,
    )


def apply_windows_crash_dialog_suppression():
    """Best-effort, external mitigation for the interactive crash dialogs of a
    Debug assert() or an unhandled access violation. No-op outside Windows."""
    if sys.platform != "win32":
        return
    SEM_FAILCRITICALERRORS = 0x0001
    SEM_NOGPFAULTERRORBOX = 0x0002
    SEM_NOOPENFILEERRORBOX = 0x8000
    ctypes.windll.kernel32.SetErrorMode(
        SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX
    )


def binary_path(scratch_path, name, compiler_id):
    return scratch_path / (f"{name}.exe" if is_msvc(compiler_id) else name)


def compile_fixture(
    fixture_src,
    includedir,
    generated_includedir,
    linkerdir,
    cxx,
    compiler_id,
    cxx_standard_flag,
    msvc_runtime_flag,
    ndebug,
    output_bin,
):
    # ndebug is the ONE variable under test; everything else, the C runtime
    # choice included, is the same between the two compiles.
    if is_msvc(compiler_id):
        command = [
            cxx,
            "/nologo",
            cxx_standard_flag,
            msvc_runtime_flag,
            "/Od",
            "/W4",
            "/WX",
            "/EHsc",
            f"/FI{CRT_DIALOG_SUPPRESSION_HEADER}",
        ]
        if ndebug:
            command.append("/DNDEBUG")
        command += [
            f"/I{includedir}",
            f"/I{generated_includedir}",
            str(fixture_src),
            f"/Fe{output_bin}",
            "/link",
            f"/LIBPATH:{linkerdir}",
            "glintfx.lib",
        ]
    else:
        command = [cxx, cxx_standard_flag, "-O0", "-g", "-Wall", "-Wextra", "-Werror"]
        if ndebug:
            command.append("-DNDEBUG")
        command += [
            "-I",
            includedir,
            "-I",
            generated_includedir,
            str(fixture_src),
            "-L",
            linkerdir,
            "-Wl,-rpath," + linkerdir,
            "-lglintfx",
            "-o",
            str(output_bin),
        ]
    return subprocess.run(command, capture_output=True, text=True)


def normalize_posix_signal_exit_status(returncode):
    """subprocess reports a signal death as -signal; the gates compare the
    shell convention (128 + signal)."""
    if returncode is not None and returncode < 0:
        return 128 - returncode
    return returncode


def normalize_windows_unsigned_exit_status(returncode):
    """A Windows exit code is a DWORD: fold the unsigned reading of an NT
    status (3221225477) down to the signed one (-1073741819), so exactly one
    representation is compared."""
    if returncode is not None and returncode > 0x7FFFFFFF:
        return returncode - 0x100000000
    return returncode


def run_capture(binary, case_arg, runtimedir, compiler_id):
    """(status, output) of one fixture case; status is None on timeout."""
    env = os.environ.copy()
    if is_msvc(compiler_id):
        env["PATH"] = f"{runtimedir}{os.pathsep}{env.get('PATH', '')}"
    else:
        env["LD_LIBRARY_PATH"] = f"{runtimedir}{os.pathsep}{env.get('LD_LIBRARY_PATH', '')}"

    try:
        result = subprocess.run(
            [str(binary), case_arg],
            capture_output=True,
            text=True,
            env=env,
            timeout=FIXTURE_TIMEOUT_SECONDS,
        )
        # One normalization per platform, never both on the same value.
        if is_msvc(compiler_id):
            status = normalize_windows_unsigned_exit_status(result.returncode)
        else:
            status = normalize_posix_signal_exit_status(result.returncode)
        return status, result.stdout + result.stderr
    except subprocess.TimeoutExpired as exc:
        stdout = exc.stdout.decode("utf-8", "replace") if isinstance(exc.stdout, bytes) else (exc.stdout or "")
        stderr = exc.stderr.decode("utf-8", "replace") if isinstance(exc.stderr, bytes) else (exc.stderr or "")
        note = (
            f"\n[{SCRIPT_NAME}: TIMED OUT after {FIXTURE_TIMEOUT_SECONDS}s running '{case_arg}' - "
            "most likely an interactive crash dialog that the suppression did not fully stop]"
        )
        return None, stdout + stderr + note


def assert_crt_dialog_suppression_applied(output, case_label, compiler_id):
    """A fact independent of 'the process stopped with the message': the MSVC
    dialog suppression header really ran (GODS_LAWS.md GL-40)."""
    if not is_msvc(compiler_id):
        return
    if CRT_DIALOG_SUPPRESSION_MARKER not in output:
        fail(
            f"{case_label}: win_crt_dialog_suppress.hpp's own marker "
            f"('{CRT_DIALOG_SUPPRESSION_MARKER}') is missing from the captured output - the /FI "
            "force-include did not take effect, or its dynamic initialization did not run before "
            "main(), so the CRT dialog suppression this run needed may not actually have applied."
        )
