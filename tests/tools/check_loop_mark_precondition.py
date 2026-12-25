#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_loop_mark_precondition.py - proves BOTH halves of camada 4's
# own debug-only liveness guard (LOOP-CONTEXT-MARK, S1d, docs/plano-
# loop-callbacks.md sec. 3.4 item 4, GODS_LAWS.md L-36/GL-40): calling
# a bound method (through loop_bind.hpp's own thunks) on an
# object that inherits from gltfx_loop_context_mark, after that
# object's own destructor already ran, is a documented precondition
# violation. In a build where NDEBUG is undefined (Debug) it stops
# DETERMINISTICALLY with a message naming the violation; in a build
# where NDEBUG is defined (Release, this project's default) the guard
# costs nothing and this fixture never even exercises the dead-object
# call (that would be real, unguarded undefined behavior).
#
# THIS FILE IS THE MOLDE OF tests/tools/check_rslt_precondition.py,
# NOT A COPY: it reuses every mechanism that file's own header comment
# already justifies at length (WHY THIS COMPILES THE FIXTURE TWICE,
# the Windows crash-dialog risk and its two mitigations, the POSIX
# signal-exit-status convention) without re-deriving them here - read
# that file's own header for the full reasoning behind each piece
# below. The differences, named so nobody re-derives them by
# comparison: (1) TWO cases, "frame" and "render", selected by argv[1]
# exactly like that file's own "primary"/"void" pair - see below,
# LOOP-CONTEXT-MARK-BOTH-THUNKS, for why a single case used to be
# enough here and stopped being enough; (2) Release never calls the
# guarded path at all (calling it would be real UB, not a controlled
# demonstration of a guard that no longer exists) - it only prints two
# structural facts and exits 0, so there is nothing to "expect absent"
# beyond the same debug-only message check_rslt_precondition.py's own
# release cases already look for; (3) the expected Debug fault is
# SIGABRT (128+6=134 on the four POSIX targets - a real
# assert()-triggered abort(), not a null-pointer SIGSEGV), reusing
# normalize_posix_signal_exit_status()'s own reasoning; the MSVC
# abort() shape is measured, not assumed, exactly like check_rslt_
# precondition.py's own Windows leg was until its first real run
# corrected it (R1's own history is the precedent for treating this as
# declared-until-measured, not guessed).
#
# LOOP-CONTEXT-MARK-BOTH-THUNKS (reprovação da revisão adversarial da
# fatia S1d, GODS_LAWS.md L-36): loop_bind.hpp's own camada 4 hook
# lives in BOTH thunks (gltfx_loop_frame_thunk AND gltfx_loop_render_
# thunk), each with its OWN independent assert() - loop_bind.hpp's own
# top comment already promised "in BOTH thunks below, and nowhere
# else". The single-case version of this script (and of loop_mark_
# fixture.cpp) only ever drove the frame thunk: sabotaging ONLY the
# render thunk's assert() left this gate GREEN, because the fixture
# never called on_render() over the dead object at all - the process
# still aborted, via the still-intact frame assert, before the render
# one was ever reached. The fixture now takes the SAME case argument
# this script passes it (argv[1], "frame" or "render"); this script
# runs BOTH cases, in BOTH Debug and Release, so a mutation to EITHER
# thunk's assert() is now caught independently of the other.
#
# WHY THIS COMPILES THE FIXTURE TWICE INSTEAD OF RECONFIGURING A
# SEPARATE CMAKE BUILD TREE: the guard lives ENTIRELY in loop_bind.hpp
# and loop_context_mark.hpp, both header-only (loop_context_mark.hpp's
# own top comment, "WHERE THE CHECK LIVES") - NDEBUG is a property of
# how the FIXTURE's own translation unit is compiled, never of how
# libglintfx itself was built. The already-built library (whatever
# mode it was configured in) is linked against UNCHANGED in both
# compiles below; only the fixture's own two compiles differ, by
# exactly the one flag under test.
#
# Usage:
#   check_loop_mark_precondition.py <include-dir> <generated-include-dir> <runtime-dir> <linker-dir> <cxx-compiler> <compiler-id> <cxx-standard-flag> <msvc-runtime-library>
#
# Each function below does one thing (GODS_LAWS.md GL-17).

import pathlib
import sys
import tempfile

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from precondition_probe import (  # noqa: E402 (same directory; works under python -I)
    FIXTURE_TIMEOUT_SECONDS,
    apply_windows_crash_dialog_suppression,
    assert_crt_dialog_suppression_applied,
    binary_path,
    compile_fixture,
    fail,
    is_msvc,
    require_args,
    resolve_msvc_runtime_flag,
    run_capture,
)

ROOT_DIR = pathlib.Path(__file__).resolve().parent.parent.parent
FIXTURE_SRC = ROOT_DIR / "tests" / "tools" / "fixtures" / "loop_mark_fixture.cpp"

# ASSERT_MESSAGE is text BOTH thunks' assert() literals share
# (loop_bind.hpp) - necessary but not SUFFICIENT to prove which of the
# two independent asserts fired (LOOP-CONTEXT-MARK-BOTH-THUNKS above).
# THUNK_NAME_BY_CASE is the second, discriminating fact.
#
# CONSERTO (13/09/2026, run 34777846858, job "Windows - compartilhado",
# GODS_LAWS.md GL-04/L-36): this discriminating name used to come from
# the PLATFORM's own assert() diagnostic naming the failing function
# (measured live on Linux - "bool glintfx::detail::gltfx_loop_frame_
# thunk(...)" - g++/libstdc++'s own __assert_fail() message shape).
# That is true on the four POSIX targets but FALSE on MSVC: the
# standard assert() macro there stringizes only the CONDITION
# EXPRESSION as written in the source, never the enclosing function's
# name - this run's own real failure proved it ("Assertion failed:
# gltfx_loop_context_mark_is_live(*object) && \"gltfx_loop: the bound
# object no longer carries...\"", no function name anywhere), so every
# Windows job failed this check for a fact of the platform's assert()
# shape, never a fact of which thunk fired. loop_bind.hpp's own two
# assert() literals now OPEN with their own plain thunk name
# (gltfx_loop_frame_thunk / gltfx_loop_render_thunk) as the first words
# of the string - THUNK_NAME_BY_CASE below is unchanged (same two
# names), but what it is matched against is now bytes this file's own
# literal puts there on purpose, on all five targets alike, never a
# name some libc/CRT happens to print around the call.
ASSERT_MESSAGE = "no longer carries its mark"
THUNK_NAME_BY_CASE = {
    "frame": "gltfx_loop_frame_thunk",
    "render": "gltfx_loop_render_thunk",
    "event": "gltfx_loop_event_thunk",
}
# The control of the `event` case: the same fixture and the same bind, WITHOUT the forbidden
# destruction. It must return normally, so a green `event` run cannot be the fixture aborting
# for some other reason. Debug only; Release already covers the no-message side for every case.
EVENT_LIVE_CONTROL_CASE = "event-live"
FIXTURE_CASES = tuple(THUNK_NAME_BY_CASE)


# 128 + SIGABRT(6) - a real assert()-triggered abort(), the same shell-
# style convention this project's other POSIX gates already read exit
# status by (check_rslt_precondition.py's own POSIX_SIGSEGV_EXIT_
# STATUS=139 comment explains the same convention for SIGSEGV).
POSIX_SIGABRT_EXIT_STATUS = 134


def assert_debug_case_stops_with_message(binary, case_arg, runtimedir, compiler_id):
    expected_thunk_name = THUNK_NAME_BY_CASE[case_arg]
    status, output = run_capture(binary, case_arg, runtimedir, compiler_id)
    print(f"check_loop_mark_precondition.py: debug/{case_arg} exited with status {status}, output:")
    print(output)

    if status is None:
        fail(f"debug/{case_arg} did not stop within {FIXTURE_TIMEOUT_SECONDS}s - see output above")
    if status == 0:
        fail(f"debug/{case_arg} exited 0 - the mark guard did not stop the process at all")
    if not is_msvc(compiler_id) and status != POSIX_SIGABRT_EXIT_STATUS:
        fail(
            f"debug/{case_arg} exited {status}, expected {POSIX_SIGABRT_EXIT_STATUS} (128+SIGABRT) - "
            "the process stopped, but not by the assert()-triggered abort() this guard is "
            "supposed to raise"
        )
    if ASSERT_MESSAGE not in output:
        fail(
            f"debug/{case_arg} stopped (status {status}) but its output did not name the violation "
            f"(expected to contain: {ASSERT_MESSAGE!r})"
        )
    # THE discriminating check (LOOP-CONTEXT-MARK-BOTH-THUNKS above): the
    # generic ASSERT_MESSAGE alone is shared by both thunks and would stay
    # green even if THIS case's own thunk never fired at all, as long as
    # the OTHER one did somewhere else in the same run - the exact shape
    # of the gap the S1d review found. Requiring the case's OWN thunk name
    # in the diagnostic proves it was specifically gltfx_loop_frame_thunk
    # (case "frame") or gltfx_loop_render_thunk (case "render") that
    # stopped the process, never the sibling.
    if expected_thunk_name not in output:
        fail(
            f"debug/{case_arg} stopped (status {status}) with the mark message, but its output "
            f"did not name {expected_thunk_name!r} - the assert that fired was not the one this "
            "case is supposed to exercise (see LOOP-CONTEXT-MARK-BOTH-THUNKS above)"
        )
    assert_crt_dialog_suppression_applied(output, f"debug/{case_arg}", compiler_id)

    print(
        f"check_loop_mark_precondition.py: debug/{case_arg} OK (stopped deterministically via "
        f"{expected_thunk_name}, message present)"
    )


def assert_release_case_shows_no_debug_message_and_exits_clean(binary, case_arg, runtimedir, compiler_id):
    status, output = run_capture(binary, case_arg, runtimedir, compiler_id)
    print(f"check_loop_mark_precondition.py: release/{case_arg} exited with status {status}, output:")
    print(output)

    if status is None:
        fail(f"release/{case_arg} did not stop within {FIXTURE_TIMEOUT_SECONDS}s - see output above")
    if status != 0:
        fail(
            f"release/{case_arg} exited {status}, expected 0 - the fixture's own Release branch "
            "never calls through the dead object; a non-zero exit means something else broke"
        )
    if ASSERT_MESSAGE in output:
        fail(
            f"release/{case_arg} printed the DEBUG-ONLY assert message even though compiled with "
            "NDEBUG - the guard is not actually compiled out"
        )
    if "UNEXPECTED" in output:
        fail(f"release/{case_arg} printed an UNEXPECTED marker - see fixture output above")
    assert_crt_dialog_suppression_applied(output, f"release/{case_arg}", compiler_id)

    print(
        f"check_loop_mark_precondition.py: release/{case_arg} OK (no debug-only message, clean "
        "exit - the guard compiled to nothing)"
    )


def assert_debug_live_control_exits_clean(binary, runtimedir, compiler_id):
    status, output = run_capture(binary, EVENT_LIVE_CONTROL_CASE, runtimedir, compiler_id)
    print(
        f"check_loop_mark_precondition.py: debug/{EVENT_LIVE_CONTROL_CASE} exited with status "
        f"{status}, output:"
    )
    print(output)

    if status is None:
        fail(
            f"debug/{EVENT_LIVE_CONTROL_CASE} did not stop within {FIXTURE_TIMEOUT_SECONDS}s - "
            "see output above"
        )
    if status != 0:
        fail(
            f"debug/{EVENT_LIVE_CONTROL_CASE} exited {status}, expected 0 - the live object's "
            "on_event call must return normally; the control proves the abort in the event case "
            "comes from the dead object and not from the call itself"
        )
    if ASSERT_MESSAGE in output:
        fail(
            f"debug/{EVENT_LIVE_CONTROL_CASE} printed the mark message on a LIVE object - the "
            "guard fires without a dead object"
        )
    if "UNEXPECTED" in output:
        fail(f"debug/{EVENT_LIVE_CONTROL_CASE} printed an UNEXPECTED marker - see output above")
    assert_crt_dialog_suppression_applied(output, f"debug/{EVENT_LIVE_CONTROL_CASE}", compiler_id)

    print(
        f"check_loop_mark_precondition.py: debug/{EVENT_LIVE_CONTROL_CASE} OK (live object, the "
        "same call returns normally)"
    )


def main():
    (
        includedir,
        generated_includedir,
        runtimedir,
        linkerdir,
        cxx,
        compiler_id,
        cxx_standard_flag,
        msvc_runtime_library,
    ) = require_args(sys.argv, FIXTURE_SRC)
    apply_windows_crash_dialog_suppression()

    msvc_runtime_flag = resolve_msvc_runtime_flag(msvc_runtime_library) if is_msvc(compiler_id) else None

    with tempfile.TemporaryDirectory(prefix="glintfx-loop-mark-precond-") as scratch:
        scratch_path = pathlib.Path(scratch)
        debug_bin = binary_path(scratch_path, "loop_mark_fixture_debug", compiler_id)
        release_bin = binary_path(scratch_path, "loop_mark_fixture_release", compiler_id)

        print("check_loop_mark_precondition.py: compiling debug fixture (NDEBUG undefined)")
        result = compile_fixture(
            FIXTURE_SRC,
            includedir,
            generated_includedir,
            linkerdir,
            cxx,
            compiler_id,
            cxx_standard_flag,
            msvc_runtime_flag,
            False,
            debug_bin,
        )
        if result.returncode != 0:
            fail(f"debug fixture failed to compile: {result.stdout}{result.stderr}")

        print("check_loop_mark_precondition.py: compiling release fixture (NDEBUG)")
        result = compile_fixture(
            FIXTURE_SRC,
            includedir,
            generated_includedir,
            linkerdir,
            cxx,
            compiler_id,
            cxx_standard_flag,
            msvc_runtime_flag,
            True,
            release_bin,
        )
        if result.returncode != 0:
            fail(f"release fixture failed to compile: {result.stdout}{result.stderr}")

        # BOTH cases, in BOTH modes (LOOP-CONTEXT-MARK-BOTH-THUNKS above):
        # each of the four runs below drives exactly one thunk's own
        # assert(), independently of its sibling - a single compile of
        # each mode is enough because the case is a RUNTIME argv choice,
        # never a recompile axis (loop_mark_fixture.cpp's own top comment).
        for case_arg in FIXTURE_CASES:
            assert_debug_case_stops_with_message(debug_bin, case_arg, runtimedir, compiler_id)
        for case_arg in FIXTURE_CASES:
            assert_release_case_shows_no_debug_message_and_exits_clean(
                release_bin, case_arg, runtimedir, compiler_id
            )
        assert_debug_live_control_exits_clean(debug_bin, runtimedir, compiler_id)

    print(
        "ok: gltfx_loop_context_mark's debug-only liveness guard stops deterministically with "
        "a message in Debug, and costs nothing (no message, clean exit) in Release, for "
        f"the frame, render and event thunks, on this platform's compiler ({compiler_id})."
    )


if __name__ == "__main__":
    main()
