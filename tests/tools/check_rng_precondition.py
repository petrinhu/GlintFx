#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_rng_precondition.py - proves both halves of the debug-only
# preconditions of the distributions of core/rng.hpp (RNG-DIST,
# GODS_LAWS.md GL-40): in a build without NDEBUG a zero bound, or a
# Bernoulli probability outside [0, 1] or NaN, stops at the header's
# assert() with a message that opens with the function name; with NDEBUG
# the same call returns the value the header names, with no message and
# exit 0. The mechanics of compiling and running live in
# precondition_probe.py. The expected phrases are read from the assert()
# literals of rng.hpp, never copied here.
#
# Usage:
#   check_rng_precondition.py <include-dir> <generated-include-dir> <runtime-dir> <linker-dir> <cxx-compiler> <compiler-id> <cxx-standard-flag> <msvc-runtime-library>
#   check_rng_precondition.py --selftest
#
# Each function below does one thing (GODS_LAWS.md GL-17).

import pathlib
import re
import subprocess
import sys
import tempfile

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from precondition_probe import (  # noqa: E402 (same directory; works under python -I)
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
FIXTURE_SRC = ROOT_DIR / "tests" / "precondition_fixtures" / "rng_precondition_fixture.cpp"
HEADER_REL = pathlib.Path("glintfx") / "core" / "rng" / "distributions.hpp"

# case of the fixture -> the public function whose assert() it must hit
CASES = {
    "u32_below_zero": "gltfx_rng_u32_below",
    "u64_below_zero": "gltfx_rng_u64_below",
    "bernoulli_nan": "gltfx_rng_bernoulli",
    "bernoulli_above_one": "gltfx_rng_bernoulli",
    "bernoulli_below_zero": "gltfx_rng_bernoulli",
}
LIVE_CASE = "live"

# 128 + SIGABRT(6): an assert()-triggered abort() on the POSIX targets.
POSIX_SIGABRT_EXIT_STATUS = 134

ASSERT_LITERAL_RE = re.compile(r'"((?:[^"\\\n]|\\.)*)"')


def extract_assert_phrase(text, function):
    """First string literal of the assert() inside the inline definition of `function`, or None
    when the definition, the assert or the literal is missing, or when the literal does not open
    with the function name."""
    definition = re.search(r"\binline\s+\S+\s+" + function + r"\(", text)
    if definition is None:
        return None
    body_end = text.find("\n}", definition.end())
    body = text[definition.end():body_end] if body_end >= 0 else ""
    assert_start = body.find("assert(")
    if assert_start < 0:
        return None
    literal = ASSERT_LITERAL_RE.search(body, assert_start)
    if literal is None or not literal.group(1).startswith(function + ":"):
        return None
    return literal.group(1)


def assert_phrases(header_path):
    """function -> phrase. A missing phrase fails the gate, never a fallback (GL-40)."""
    if not header_path.is_file():
        fail(f"rng.hpp not found: {header_path}")
    text = header_path.read_text(encoding="utf-8")
    phrases = {function: extract_assert_phrase(text, function) for function in set(CASES.values())}
    missing = sorted(function for function, phrase in phrases.items() if phrase is None)
    if missing or not phrases:
        fail(f"no assert() message naming its function in {header_path} for: {', '.join(missing)}")
    return phrases


def run_case(binary, case, runtimedir, compiler_id):
    status, output = run_capture(binary, case, runtimedir, compiler_id)
    print(f"check_rng_precondition.py: {binary.stem}/{case} exited with status {status}, output:")
    print(output)
    if status is None:
        fail(f"{binary.stem}/{case} did not stop in time - see output above")
    assert_crt_dialog_suppression_applied(output, f"{binary.stem}/{case}", compiler_id)
    return status, output


def assert_debug_case_stops(binary, case, phrase, runtimedir, compiler_id):
    status, output = run_case(binary, case, runtimedir, compiler_id)
    if status == 0:
        fail(f"debug/{case} exited 0 - the violation did not stop the process")
    if not is_msvc(compiler_id) and status != POSIX_SIGABRT_EXIT_STATUS:
        fail(f"debug/{case} exited {status}, expected {POSIX_SIGABRT_EXIT_STATUS} (128+SIGABRT)")
    if phrase not in output:
        fail(f"debug/{case} stopped but did not name the violation (expected: {phrase})")


def assert_case_exits_clean(binary, case, phrases, runtimedir, compiler_id):
    status, output = run_case(binary, case, runtimedir, compiler_id)
    if status != 0:
        fail(f"{binary.stem}/{case} exited {status}, expected 0")
    if "UNEXPECTED" in output or any(phrase in output for phrase in phrases.values()):
        fail(f"{binary.stem}/{case} printed an assert message or an UNEXPECTED value")


def build_fixture(scratch, name, ndebug, args, msvc_runtime_flag):
    includedir, generated_includedir, _, linkerdir, cxx, compiler_id, standard_flag, _ = args
    binary = binary_path(scratch, name, compiler_id)
    result = compile_fixture(
        FIXTURE_SRC,
        includedir,
        generated_includedir,
        linkerdir,
        cxx,
        compiler_id,
        standard_flag,
        msvc_runtime_flag,
        ndebug,
        binary,
    )
    if result.returncode != 0:
        fail(f"{name} fixture failed to compile: {result.stdout}{result.stderr}")
    return binary


def run_gate(args):
    includedir, _, runtimedir, _, _, compiler_id, _, msvc_runtime_library = args
    phrases = assert_phrases(pathlib.Path(includedir) / HEADER_REL)
    apply_windows_crash_dialog_suppression()
    flag = resolve_msvc_runtime_flag(msvc_runtime_library) if is_msvc(compiler_id) else None
    with tempfile.TemporaryDirectory(prefix="glintfx-rng-precond-") as scratch:
        debug = build_fixture(pathlib.Path(scratch), "rng_debug", False, args, flag)
        release = build_fixture(pathlib.Path(scratch), "rng_release", True, args, flag)
        for case, function in CASES.items():
            assert_debug_case_stops(debug, case, phrases[function], runtimedir, compiler_id)
            assert_case_exits_clean(release, case, phrases, runtimedir, compiler_id)
        for binary in (debug, release):
            assert_case_exits_clean(binary, LIVE_CASE, phrases, runtimedir, compiler_id)
    print(f"ok: {len(CASES)} violations stop with their message in Debug and return the named "
          f"value in Release, and the live control exits clean in both ({compiler_id}).")


def selftest_positive_control():
    text = (ROOT_DIR / "include" / HEADER_REL).read_text(encoding="utf-8")
    found = {function: extract_assert_phrase(text, function) for function in set(CASES.values())}
    return len(found) == 3 and all(found.values()), str(found)


def selftest_negative_control():
    """The u64 assert removed from a copy of the header: the extractor must report nothing."""
    text = (ROOT_DIR / "include" / HEADER_REL).read_text(encoding="utf-8")
    mutated = re.sub(r'assert\([^;]*"gltfx_rng_u64_below:[^;]*;', "", text)
    found = extract_assert_phrase(mutated, "gltfx_rng_u64_below")
    return mutated != text and found is None, str(found)


def selftest_empty_sweep_control(scratch):
    """The real mode, in a child process, over a header with no assert at all: it must exit
    non-zero and say which messages are missing."""
    header = scratch / HEADER_REL
    header.parent.mkdir(parents=True)
    header.write_text("", encoding="utf-8")
    folder = str(scratch)
    command = [sys.executable, str(pathlib.Path(__file__).resolve()), folder, folder, folder,
               folder, "no-compiler", "GNU", "-std=c++23", ""]
    child = subprocess.run(command, capture_output=True, text=True, check=False, timeout=60)
    ok = child.returncode != 0 and "no assert() message" in child.stderr
    return ok, f"status {child.returncode}: {child.stderr.strip()}"


def run_selftest():
    with tempfile.TemporaryDirectory(prefix="glintfx-rng-precond-selftest-") as scratch:
        controls = (
            ("positive: the real header yields the three messages", selftest_positive_control()),
            ("negative: a removed assert yields nothing", selftest_negative_control()),
            ("empty sweep: a header with no assert fails the real mode",
             selftest_empty_sweep_control(pathlib.Path(scratch))),
        )
    failed = 0
    for name, (ok, detail) in controls:
        print(f"selftest {'OK    ' if ok else 'FAILED'} {name} [{detail}]")
        failed += 0 if ok else 1
    print(f"check_rng_precondition.py: selftest - {len(controls)} controls ran, "
          f"{len(controls) - failed} ok")
    if failed:
        sys.exit(1)


def main():
    if sys.argv[1:] == ["--selftest"]:
        run_selftest()
        return
    run_gate(require_args(sys.argv, FIXTURE_SRC))


if __name__ == "__main__":
    main()
