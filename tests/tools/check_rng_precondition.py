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
# literals of the headers of core/rng/, never copied here.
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
RNG_DIR = pathlib.Path("glintfx") / "core" / "rng"
# function -> the header that holds its guards, one definition per generator
HEADERS = {
    "gltfx_rng_u32_below": RNG_DIR / "below.hpp",
    "gltfx_rng_u64_below": RNG_DIR / "below.hpp",
    "gltfx_rng_bernoulli": RNG_DIR / "bernoulli.hpp",
    "gltfx_rng_i32_between": RNG_DIR / "between.hpp",
    "gltfx_rng_i64_between": RNG_DIR / "between.hpp",
}
OVERLOADS = 2

U32 = ("gltfx_rng_u32_below", "gltfx_rng_u32_below: the bound")
U64 = ("gltfx_rng_u64_below", "gltfx_rng_u64_below: the bound")
CHANCE = ("gltfx_rng_bernoulli", "gltfx_rng_bernoulli: the probability")
I32 = ("gltfx_rng_i32_between", "gltfx_rng_i32_between: the interval")
I64 = ("gltfx_rng_i64_between", "gltfx_rng_i64_between: the interval")

# case of the fixture -> (the function, how the message of the assert() it must hit begins)
CASES = {
    "u32_below_zero": U32,
    "u32_below_zero_xoshiro": U32,
    "u64_below_zero": U64,
    "u64_below_zero_pcg": U64,
    "bernoulli_nan": CHANCE,
    "bernoulli_above_one": CHANCE,
    "bernoulli_below_zero": CHANCE,
    "bernoulli_nan_xoshiro": CHANCE,
    "bernoulli_above_one_xoshiro": CHANCE,
    "bernoulli_below_zero_xoshiro": CHANCE,
    "i32_between_reversed_pcg": I32,
    "i32_between_reversed_xoshiro": I32,
    "i64_between_reversed_pcg": I64,
    "i64_between_reversed_xoshiro": I64,
    "i32_between_empty_exclude_high_pcg": I32,
    "i32_between_empty_exclude_low_pcg": I32,
    "i32_between_empty_exclude_both_pcg": I32,
    "i64_between_empty_exclude_both_xoshiro": I64,
    "i32_between_bad_bounds_pcg": ("gltfx_rng_i32_between", "gltfx_rng_i32_between: bounds"),
}
LIVE_CASE = "live"

# 128 + SIGABRT(6): an assert()-triggered abort() on the POSIX targets.
POSIX_SIGABRT_EXIT_STATUS = 134

ASSERT_LITERAL_RE = re.compile(r'"((?:[^"\\\n]|\\.)*)"')


def assert_literals(body):
    """The message literal of every assert() of one function body, in order."""
    found = []
    start = body.find("assert(")
    while start >= 0:
        literal = ASSERT_LITERAL_RE.search(body, start)
        if literal is None:
            break
        found.append(literal.group(1))
        start = body.find("assert(", literal.end())
    return found


def extract_assert_phrases(text, function):
    """One list of assert() messages per inline definition of `function`."""
    found = []
    for definition in re.finditer(r"\binline\s+\S+\s+" + function + r"\(", text):
        body_end = text.find("\n}", definition.end())
        body = text[definition.end():body_end] if body_end >= 0 else ""
        found.append(assert_literals(body))
    return found


def phrases_of(function, definitions):
    """The messages the overloads share, or None when an overload is missing, has no assert(),
    differs from the other or does not open a message with the function name."""
    if len(definitions) != OVERLOADS or not definitions[0]:
        return None
    if any(other != definitions[0] for other in definitions):
        return None
    if not all(phrase.startswith(function + ":") for phrase in definitions[0]):
        return None
    return definitions[0]


def header_phrases(include_dir, function):
    header = include_dir / HEADERS[function]
    if not header.is_file():
        fail(f"header not found: {header}")
    text = header.read_text(encoding="utf-8")
    return phrases_of(function, extract_assert_phrases(text, function))


def assert_phrases(include_dir):
    """case -> the full message it must print. A missing message fails the gate, never a
    fallback (GL-40)."""
    found = {}
    for case, (function, start) in CASES.items():
        phrases = header_phrases(include_dir, function) or []
        matching = [phrase for phrase in phrases if phrase.startswith(start)]
        if not matching:
            fail(f"no assert() message naming its function in {HEADERS[function]} for: {start}")
        found[case] = matching[0]
    return found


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
    phrases = assert_phrases(pathlib.Path(includedir))
    apply_windows_crash_dialog_suppression()
    flag = resolve_msvc_runtime_flag(msvc_runtime_library) if is_msvc(compiler_id) else None
    with tempfile.TemporaryDirectory(prefix="glintfx-rng-precond-") as scratch:
        debug = build_fixture(pathlib.Path(scratch), "rng_debug", False, args, flag)
        release = build_fixture(pathlib.Path(scratch), "rng_release", True, args, flag)
        for case in CASES:
            assert_debug_case_stops(debug, case, phrases[case], runtimedir, compiler_id)
            assert_case_exits_clean(release, case, phrases, runtimedir, compiler_id)
        for binary in (debug, release):
            assert_case_exits_clean(binary, LIVE_CASE, phrases, runtimedir, compiler_id)
    print(f"ok: {len(CASES)} violations stop with their message in Debug and return the named "
          f"value in Release, and the live control exits clean in both ({compiler_id}).")


def selftest_positive_control():
    include = ROOT_DIR / "include"
    found = {function: header_phrases(include, function) for function in HEADERS}
    return len(found) == 5 and all(found.values()), str(found)


def selftest_negative_control():
    """The u64 assert of ONE overload removed from a copy of the header: nothing is reported."""
    function = "gltfx_rng_u64_below"
    text = (ROOT_DIR / "include" / HEADERS[function]).read_text(encoding="utf-8")
    mutated = re.sub(r'assert\([^;]*"gltfx_rng_u64_below:[^;]*;', "", text, count=1)
    found = phrases_of(function, extract_assert_phrases(mutated, function))
    return mutated != text and found is None, str(found)


def selftest_empty_sweep_control(scratch):
    """The real mode, in a child process, over headers with no assert at all: it must exit
    non-zero and say which messages are missing."""
    for header in HEADERS.values():
        path = scratch / header
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text("", encoding="utf-8")
    folder = str(scratch)
    command = [sys.executable, str(pathlib.Path(__file__).resolve()), folder, folder, folder,
               folder, "no-compiler", "GNU", "-std=c++23", ""]
    child = subprocess.run(command, capture_output=True, text=True, check=False, timeout=60)
    ok = child.returncode != 0 and "no assert() message" in child.stderr
    return ok, f"status {child.returncode}: {child.stderr.strip()}"


def run_selftest():
    with tempfile.TemporaryDirectory(prefix="glintfx-rng-precond-selftest-") as scratch:
        controls = (
            ("positive: the real headers yield the messages of the five functions",
             selftest_positive_control()),
            ("negative: an assert removed from one overload yields nothing",
             selftest_negative_control()),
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
