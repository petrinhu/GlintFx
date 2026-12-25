#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_nodiscard_rslt.py - CE-4 of CORE-ERROR (TODO.md): proves the
# [[nodiscard]] on glintfx::gltfx_rslt<T> is not decoration. The class
# template being tagged is a claim - "a caller cannot silently drop a
# fallible call's result" - and a claim about a COMPILER DIAGNOSTIC is
# only proven by making the compiler actually emit one, on EVERY
# compiler this project ships a public API for, not just the one that
# happens to be running the session that writes the test.
#
# RSLT-PARITY-WIN (TODO.md, GODS_LAWS.md GL-04, ordem do lider
# 03/09/2026): this file REPLACES check_nodiscard_rslt.sh, which was
# POSIX sh and registered only under if(UNIX) - "Windows... does not
# have `sh` by default" (this project's own declared downgrade,
# tests/CMakeLists.txt, embed_test's comment). R1 of docs/api-
# conventions.md documents gltfx_rslt<T>'s single-return-type contract
# as something every public fallible function carries; a gate that
# never runs the compiler this contract's OWN consumers on Windows
# actually use is not proof for that platform, it is an assumption.
# Same precedent this project already set for the identical problem
# (check_dep_zero_trace.py's own header, decision of the leader,
# 28/08/2026, verbatim: "Trocar o mecanismo: perguntar ao CMake") -
# here the mechanism traded away is not CMake-text-vs-trace, it is
# POSIX-sh-vs-a-language-that-runs-everywhere. Python was already the
# authorized tool for exactly this class of job (GODS_LAWS.md GL-07's
# own "ferramenta de build" clarification of 28/08/2026), and
# GLINTFX_PYTHON3_EXECUTABLE (tests/CMakeLists.txt, resolved via
# find_program(NAMES python3 python REQUIRED) for dep_zero_trace) is
# reused here rather than re-resolved a second time.
#
# TWO COMPILERS, TWO DIAGNOSTICS, ONE CONTRACT: GCC/Clang warn
# "unused"/"discard" (checked with the same case-insensitive substring
# match the old .sh used); MSVC's own diagnostic for this exact
# situation is C4834 ("discarding return value of function with
# 'nodiscard' attribute" - learn.microsoft.com/cpp/error-messages/
# compiler-warnings/c4834, level 1 warning since Visual Studio 2017
# version 15.7, escalated to a build failure the same way -Werror
# does on the other four platforms: this project's own /WX,
# cmake/GlintfxCompileOptions.cmake). compiler_id (CMAKE_CXX_
# COMPILER_ID, passed in by tests/CMakeLists.txt) selects which
# command line and which diagnostic substring apply - never guessed
# from the compiler executable's name.
#
# Compilation only (no link): gltfx_err's trivial constructor is
# inline (err.hpp), so building a code-only gltfx_err needs no symbol
# from libglintfx at all; the copy constructor and destructor ARE
# out-of-line (GLINTFX_API, err.cpp), but a compile-only step stops
# before the link step ever resolves them, so no library artifact is
# needed here, on either compiler.
#
# STD-FLAG-WIN (estreia real no Windows, run 33832169390, GODS_LAWS.md
# L-44/L-49): this file used to hardcode the literal "/std:c++23" on
# the MSVC branch below. That literal is not a flag any MSVC version
# has ever accepted - the estreia's own log proved it live: `cl :
# Command line warning D9002 : ignoring unknown option '/std:c++23'`,
# cl.exe silently fell back to its pre-C++17 default, and the fixture
# then failed with cascading C2039 ("'string_view'/'variant' is not a
# member of 'std'") - the C2238 first reported was downstream of THAT,
# not of GLINTFX_API or the generated export header (both were found
# and worked correctly; the SAME job's real "Build" step, using the
# SAME cl.exe, already compiles this exact public header successfully
# through CMake's own CXX_STANDARD 23 property). The cxx-standard-flag
# argument below is CMAKE_CXX23_STANDARD_COMPILE_OPTION, resolved by
# CMake itself for whatever compiler/version tests/CMakeLists.txt is
# actually configuring against (on this MSVC toolset that resolves to
# "-std:c++latest", never a literal "/std:c++23" this file or CMake
# would otherwise have to guess) - the exact flag that already proved
# it builds the real target, reused here instead of invented a second
# time per-compiler.
#
# CRT-LINK-WIN, CHECKED AND RULED OUT (coordinator report 04/09/2026,
# GODS_LAWS.md GL-04): rslt_precondition_test's static-mode Windows
# fixture failed at LINK with LNK2038 (RuntimeLibrary mismatch between
# glintfx.lib and a fixture compiled without an explicit /MD or /MT -
# see check_rslt_precondition.py's own CRT-LINK-WIN header comment for
# the full fix). THIS file's compile_fixture() below never reaches a
# link step at all - the MSVC branch passes "/c" and stops at the
# object file (this file's own header above: "the fixture that DROPS
# the result must FAIL to compile, the one that USES it must succeed"
# is a compile-time check by construction, glintfx.lib is never named
# on either command line). No CRT can mismatch across a link that never
# happens - this gate passes the static-mode job BY DESIGN, not by the
# same luck that let it dodge STD-FLAG-WIN's own literal-flag mistake
# before this file was corrected; it never needed a msvc-runtime-
# library argument and still does not.
#
# NODISCARD-R2-PRACTICE (TODO.md; decision of the leader, 22/10/2026,
# on rule R2 of docs/api-conventions.md): R2 now has two halves, and
# this gate proves both. On the gltfx_rslt<T> envelope the attribute
# lives on the type: the discard and consume fixtures, unchanged. On a
# public function that returns a query value, the attribute lives on the
# function itself, the placement the C++ standard library adopted in
# C++20 (P0600R1). The query-dropped fixture drops the results of
# gltfx_err::code() and gltfx_err::rejected_value(), whose return types
# (an enum and a std::string_view) carry no attribute of their own, and
# has to be refused with the diagnostic named. The query control fixture
# drops a value of the same type from a function declared without the
# attribute, and has to compile clean. Together they show that the
# refusal comes from the attribute written on each function, and from
# nothing else. Before compiling anything, the gate checks that every
# fixture file was written, and it prints the total
# (EXPECTED_FIXTURE_COUNT, GODS_LAWS.md GL-40).
#
# Usage: check_nodiscard_rslt.py <include-dir> <generated-include-dir> <cxx-compiler> <compiler-id> <cxx-standard-flag>
#
# Each function below does one thing (GODS_LAWS.md GL-17).

import os
import pathlib
import re
import subprocess
import sys
import tempfile


def fail(message):
    print(f"check_nodiscard_rslt.py: {message}", file=sys.stderr)
    sys.exit(1)


def is_msvc(compiler_id):
    return compiler_id == "MSVC"


def require_args(argv):
    if len(argv) != 6:
        fail(
            "usage: check_nodiscard_rslt.py <include-dir> <generated-include-dir> "
            "<cxx-compiler> <compiler-id> <cxx-standard-flag>"
        )
    include_dir, generated_include_dir, cxx, compiler_id, cxx_standard_flag = argv[1:]
    if not pathlib.Path(include_dir).is_dir():
        fail(f"include dir not found: {include_dir}")
    if not pathlib.Path(generated_include_dir).is_dir():
        fail(f"generated include dir not found: {generated_include_dir}")
    if not cxx_standard_flag:
        fail("cxx-standard-flag is empty - CMAKE_CXX23_STANDARD_COMPILE_OPTION did not resolve")
    return include_dir, generated_include_dir, cxx, compiler_id, cxx_standard_flag


# The two example fallible functions, shared verbatim by both fixtures
# below - only main() differs (discards vs. consumes the results). Not
# part of glintfx's public API: illustrative only, for this gate.
def example_functions_source():
    return """#include <glintfx/core/err.hpp>

#include <string_view>

glintfx::gltfx_rslt<int> parse_positive_int(std::string_view text) noexcept {
    if (text.empty()) {
        return glintfx::gltfx_rslt<int>::err(glintfx::gltfx_err(glintfx::gltfx_err_code::invalid_argument));
    }
    int value = 0;
    for (const char c : text) {
        if (c < '0' || c > '9') {
            return glintfx::gltfx_rslt<int>::err(glintfx::gltfx_err(glintfx::gltfx_err_code::parse_failure));
        }
        value = (value * 10) + (c - '0');
    }
    return glintfx::gltfx_rslt<int>::ok(value);
}

glintfx::gltfx_rslt<void> validate_non_empty(std::string_view text) noexcept {
    if (text.empty()) {
        return glintfx::gltfx_rslt<void>::err(glintfx::gltfx_err(glintfx::gltfx_err_code::invalid_argument));
    }
    return glintfx::gltfx_rslt<void>::ok();
}
"""


def write_discard_fixture(path):
    path.write_text(
        example_functions_source()
        + """
int main() {
    parse_positive_int("42");
    validate_non_empty("not empty");
    return 0;
}
""",
        encoding="utf-8",
    )


def write_consume_fixture(path):
    path.write_text(
        example_functions_source()
        + """
int main() {
    const auto parsed = parse_positive_int("42");
    const auto validated = validate_non_empty("not empty");
    return (parsed.has_value() ? 0 : 1) + (validated.has_value() ? 0 : 1);
}
""",
        encoding="utf-8",
    )


def compile_fixture(src, includedir, generated_includedir, cxx, compiler_id, cxx_standard_flag, obj):
    if is_msvc(compiler_id):
        # /W4 /WX: the same warning level and warnings-as-errors this
        # project's own MSVC target already builds under
        # (cmake/GlintfxCompileOptions.cmake) - C4834 is a level 1
        # warning, so it is already covered by /W4, and /WX is what
        # turns it into the compile FAILURE this gate needs, the same
        # role -Werror plays for GCC/Clang below. /EHsc: this
        # translation unit's real headers use exceptions internally
        # (R3, docs/api-conventions.md); without it MSVC warns C4530.
        # cxx_standard_flag (CMAKE_CXX23_STANDARD_COMPILE_OPTION, see
        # this file's own STD-FLAG-WIN header comment) replaces the
        # literal "/std:c++23" no MSVC version actually accepts.
        command = [
            cxx,
            "/nologo",
            cxx_standard_flag,
            "/W4",
            "/WX",
            "/EHsc",
            f"/I{includedir}",
            f"/I{generated_includedir}",
            "/c",
            str(src),
            f"/Fo{obj}",
        ]
    else:
        command = [
            cxx,
            cxx_standard_flag,
            "-Wall",
            "-Wextra",
            "-Werror",
            "-I",
            includedir,
            "-I",
            generated_includedir,
            "-c",
            str(src),
            "-o",
            str(obj),
        ]
    return subprocess.run(command, capture_output=True, text=True)


def assert_discard_fixture_fails_naming_nodiscard(
    src, includedir, generated_includedir, cxx, compiler_id, cxx_standard_flag
):
    obj = src.with_suffix(".obj" if is_msvc(compiler_id) else ".o")
    result = compile_fixture(src, includedir, generated_includedir, cxx, compiler_id, cxx_standard_flag, obj)
    combined = result.stdout + result.stderr

    if result.returncode == 0:
        fail(
            "discard fixture compiled CLEANLY - [[nodiscard]] on gltfx_rslt<T> "
            f"is not enforced: {combined}"
        )

    if is_msvc(compiler_id):
        needle_found = "c4834" in combined.lower()
        expected_desc = "C4834 (learn.microsoft.com/cpp/error-messages/compiler-warnings/c4834)"
    else:
        needle_found = nodiscard_refusal_proven(combined)
        expected_desc = "a [[nodiscard]] diagnostic (an ignored return value) and no other error"

    if not needle_found:
        fail(
            f"discard fixture failed to compile, but not citing {expected_desc} - "
            f"output: {combined}"
        )

    print("check_nodiscard_rslt.py: discard fixture correctly REFUSED to compile ([[nodiscard]] fired)")


def assert_consume_fixture_compiles_cleanly(
    src, includedir, generated_includedir, cxx, compiler_id, cxx_standard_flag
):
    obj = src.with_suffix(".obj" if is_msvc(compiler_id) else ".o")
    result = compile_fixture(src, includedir, generated_includedir, cxx, compiler_id, cxx_standard_flag, obj)

    if result.returncode != 0:
        fail(f"consume fixture (result actually used) FAILED to compile: {result.stdout}{result.stderr}")

    print("check_nodiscard_rslt.py: consume fixture (result actually used) compiled cleanly")


# NODISCARD-R2-PRACTICE: the per-function half of R2 (docs/api-conventions.md).
# The query-dropped fixture builds a gltfx_err and drops the results of
# code() (inline in err.hpp) and rejected_value() (declared there, defined
# inside the library). Their return types, an enum and a std::string_view,
# carry no [[nodiscard]] of their own, so a refusal here can only come
# from the attribute written on each function.
def write_query_dropped_fixture(path):
    path.write_text(
        """#include <glintfx/core/err.hpp>

int main() {
    const glintfx::gltfx_err failure(glintfx::gltfx_err_code::invalid_argument);
    failure.code();
    failure.rejected_value();
    return 0;
}
""",
        encoding="utf-8",
    )


# NODISCARD-FIXTURA3-TAUTOLOGICA: the query-dropped fixture's verdict. Same
# rule as nodiscard_refusal_proven(), with one difference that matters here:
# each diagnostic line is cut down to the text from its "error:" or "warning:"
# keyword onward BEFORE the word test. The scratch directory is named
# "glintfx-nodiscard-...", so on GCC and Clang the file path in front of
# every message already contains "nodiscard"; without the cut, a fixture that
# failed on another attribute (say [[gnu::warn_unused_result]]) would pass.
def diagnostic_message(line):
    return line[DIAGNOSTIC_LINE.search(line).start() :]


def query_dropped_refusal_proven(output):
    diagnostics = [diagnostic_message(line) for line in output.splitlines() if DIAGNOSTIC_LINE.search(line)]
    if not diagnostics:
        return False
    return all(is_nodiscard_diagnostic(message) for message in diagnostics)


def assert_query_dropped_fixture_fails_naming_nodiscard(
    src, includedir, generated_includedir, cxx, compiler_id, cxx_standard_flag
):
    obj = src.with_suffix(".obj" if is_msvc(compiler_id) else ".o")
    result = compile_fixture(src, includedir, generated_includedir, cxx, compiler_id, cxx_standard_flag, obj)
    combined = result.stdout + result.stderr

    if result.returncode == 0:
        fail(
            "query-dropped fixture compiled CLEANLY - the per-function [[nodiscard]] on "
            f"gltfx_err::code()/rejected_value() is not enforced: {combined}"
        )

    # The same verdict fixture 1 uses (NODISCARD-FIXTURA1-TAUTOLOGICA, see
    # nodiscard_refusal_proven): on GCC and Clang every diagnostic line in
    # the output must be the [[nodiscard]] refusal, and there must be at
    # least one. A bare word is not searched any more: "unused" appears in
    # -Wunused-* warnings and in unrelated messages, so a fixture that failed
    # for another reason could pass as a refusal. On MSVC the needle is the
    # warning number C4834, which no path and no line of source here contains.
    if is_msvc(compiler_id):
        needle_found = "c4834" in combined.lower()
        expected_desc = "C4834 (learn.microsoft.com/cpp/error-messages/compiler-warnings/c4834)"
    else:
        needle_found = query_dropped_refusal_proven(combined)
        expected_desc = "a [[nodiscard]] diagnostic (an ignored return value) and no other error"

    if not needle_found:
        fail(
            f"query-dropped fixture failed to compile, but its output is not {expected_desc} "
            f"(fixture {src.name}) - output: {combined}"
        )

    print(
        "check_nodiscard_rslt.py: query-dropped fixture correctly REFUSED to compile "
        "(the per-function [[nodiscard]] on gltfx_err::code()/rejected_value() fired)"
    )


# The control for the query-dropped fixture: the same object and the same
# kind of statement, but the value dropped comes from a function declared
# right here, returning the same type (gltfx_err_code) WITHOUT the
# attribute. It has to compile clean. If it did not, the refusal above
# could be coming from the return type or from a generic "value
# discarded" warning, and the query-dropped fixture would prove nothing
# about the attribute on the function.
def write_query_control_fixture(path):
    path.write_text(
        """#include <glintfx/core/err.hpp>

glintfx::gltfx_err_code code_without_attribute(const glintfx::gltfx_err &failure) noexcept {
    return failure.code();
}

int main() {
    const glintfx::gltfx_err failure(glintfx::gltfx_err_code::invalid_argument);
    code_without_attribute(failure);
    return 0;
}
""",
        encoding="utf-8",
    )


def assert_query_control_fixture_compiles_cleanly(
    src, includedir, generated_includedir, cxx, compiler_id, cxx_standard_flag
):
    obj = src.with_suffix(".obj" if is_msvc(compiler_id) else ".o")
    result = compile_fixture(src, includedir, generated_includedir, cxx, compiler_id, cxx_standard_flag, obj)

    if result.returncode != 0:
        fail(
            "query control fixture (same return type, no [[nodiscard]]) FAILED to compile - the "
            "query-dropped fixture's refusal cannot be credited to the attribute on the function: "
            f"{result.stdout}{result.stderr}"
        )

    print("check_nodiscard_rslt.py: query control fixture (same return type, no [[nodiscard]]) compiled cleanly")


# The file name of every fixture main() writes, in the order main()
# checks them: the envelope half of R2 first, exactly as it was before
# NODISCARD-R2-PRACTICE, then the per-function half. main() spells each
# path itself; this tuple is what assert_every_fixture_written() looks
# up on disk, so a fixture main() stops writing, or writes under
# another name, shows up as a missing file.
FIXTURE_FILE_NAMES = ("discard.cpp", "consume.cpp", "query_dropped.cpp", "query_control.cpp")


# How many fixture files the gate has to see in the scratch directory
# before it compiles anything. A literal on purpose, never
# len(FIXTURE_FILE_NAMES): a name dropped from the tuple, or a fixture
# main() stops writing, has to show up as a count lower than this one
# (GODS_LAWS.md GL-40). What is counted is files that exist on disk,
# one lookup per name, never the tuple itself, because a must-fail
# fixture that was never written still "fails to compile" (No such
# file), and the discard fixture's check reads that failure as the
# attribute firing, since the file name it cannot open, discard.cpp,
# contains the word it looks for. Each name is looked up on its own,
# and the scratch directory is never listed: this gate reads no
# directory of the repository, and of its own scratch directory it only
# needs the files it wrote.
EXPECTED_FIXTURE_COUNT = 4


def assert_every_fixture_written(scratch_path):
    # A set: a name repeated in the tuple names one file, not two.
    expected = sorted(set(FIXTURE_FILE_NAMES))
    written = [file_name for file_name in expected if (scratch_path / file_name).is_file()]
    if len(written) != EXPECTED_FIXTURE_COUNT:
        fail(
            f"found {len(written)} fixture files in the scratch directory before compiling, expected "
            f"{EXPECTED_FIXTURE_COUNT} ({', '.join(expected)}); found: {', '.join(written) or 'none'}"
        )

    print(
        f"check_nodiscard_rslt.py: total: {len(written)} fixtures written to disk before compiling "
        f"(expected {EXPECTED_FIXTURE_COUNT}): {', '.join(written)}"
    )


# NODISCARD-FIXTURA1-TAUTOLOGICA: the verdict on the envelope fixture's compiler
# output. A pure function of the text, so the selftest below can feed it the real
# GCC and Clang output captured on the machine that wrote this gate, without a
# compiler run (GODS_LAWS.md GL-45).
#
# Anchored on the diagnostic line, never on the file name: a line counts only
# when it is a GCC or Clang "error:" or "warning:" line, and it proves the
# [[nodiscard]] refusal only when its own message names the attribute AND the
# construction the attribute exists to catch (an ignored return value). Every
# diagnostic line in the output must be that one: a second error (a syntax
# error, an unused variable, an undeclared name) refuses the fixture, because
# the fixture exists to prove one thing and nothing else. Zero diagnostic lines
# refuse too (GODS_LAWS.md GL-40): an empty sweep is not a proof.
DIAGNOSTIC_LINE = re.compile(r"(?:^|: )(?:fatal )?(?:error|warning): ")
IGNORED_RETURN_VALUE = re.compile(r"ignoring return(?:ed)? value")


def is_nodiscard_diagnostic(line):
    lowered = line.lower()
    return "nodiscard" in lowered and IGNORED_RETURN_VALUE.search(lowered) is not None


def nodiscard_refusal_proven(output):
    diagnostics = [line for line in output.splitlines() if DIAGNOSTIC_LINE.search(line)]
    if not diagnostics:
        return False
    return all(is_nodiscard_diagnostic(line) for line in diagnostics)


GCC_DISCARD_OUTPUT = r"""discard.cpp: In function 'int main()':
discard.cpp:27:23: error: ignoring returned value of type 'glintfx::gltfx_rslt<int>', declared with attribute 'nodiscard' [-Werror=unused-result]
   27 |     parse_positive_int("42");
      |     ~~~~~~~~~~~~~~~~~~^~~~~~
discard.cpp:5:26: note: in call to 'glintfx::gltfx_rslt<int> parse_positive_int(std::string_view)', declared here
    5 | glintfx::gltfx_rslt<int> parse_positive_int(std::string_view text) noexcept {
      |                          ^~~~~~~~~~~~~~~~~~
In file included from discard.cpp:1:
include/glintcore/err.hpp:342:43: note: 'glintfx::gltfx_rslt<int>' declared here
  342 | template <typename T> class [[nodiscard]] gltfx_rslt {
      |                                           ^~~~~~~~~~
discard.cpp:28:23: error: ignoring returned value of type 'glintfx::gltfx_rslt<void>', declared with attribute 'nodiscard' [-Werror=unused-result]
   28 |     validate_non_empty("not empty");
      |     ~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~
discard.cpp:19:27: note: in call to 'glintfx::gltfx_rslt<void> validate_non_empty(std::string_view)', declared here
   19 | glintfx::gltfx_rslt<void> validate_non_empty(std::string_view text) noexcept {
      |                           ^~~~~~~~~~~~~~~~~~
include/glintcore/err.hpp:437:33: note: 'glintfx::gltfx_rslt<void>' declared here
  437 | template <> class [[nodiscard]] gltfx_rslt<void> {
      |                                 ^~~~~~~~~~~~~~~~
cc1plus: all warnings being treated as errors
"""

CLANG_DISCARD_OUTPUT = r"""discard.cpp:27:5: error: ignoring return value of type 'gltfx_rslt<int>' declared with 'nodiscard' attribute [-Werror,-Wunused-value]
   27 |     parse_positive_int("42");
      |     ^~~~~~~~~~~~~~~~~~~~~~~~
discard.cpp:28:5: error: ignoring return value of type 'gltfx_rslt<void>' declared with 'nodiscard' attribute [-Werror,-Wunused-value]
   28 |     validate_non_empty("not empty");
      |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
2 errors generated.
"""

GCC_SYNTAX_OUTPUT = r"""syntax.cpp: In function 'int main()':
syntax.cpp:27:15: error: expected primary-expression before ';' token
   27 |     int bad = ;
      |               ^
syntax.cpp:28:23: error: ignoring returned value of type 'glintfx::gltfx_rslt<void>', declared with attribute 'nodiscard' [-Werror=unused-result]
   28 |     validate_non_empty("not empty");
      |     ~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~
syntax.cpp:19:27: note: in call to 'glintfx::gltfx_rslt<void> validate_non_empty(std::string_view)', declared here
   19 | glintfx::gltfx_rslt<void> validate_non_empty(std::string_view text) noexcept {
      |                           ^~~~~~~~~~~~~~~~~~
In file included from syntax.cpp:1:
include/glintcore/err.hpp:437:33: note: 'glintfx::gltfx_rslt<void>' declared here
  437 | template <> class [[nodiscard]] gltfx_rslt<void> {
      |                                 ^~~~~~~~~~~~~~~~
syntax.cpp:27:9: error: unused variable 'bad' [-Werror=unused-variable]
   27 |     int bad = ;
      |         ^~~
cc1plus: all warnings being treated as errors
"""

CLANG_SYNTAX_OUTPUT = r"""syntax.cpp:27:15: error: expected expression
   27 |     int bad = ;
      |               ^
syntax.cpp:28:5: error: ignoring return value of type 'gltfx_rslt<void>' declared with 'nodiscard' attribute [-Werror,-Wunused-value]
   28 |     validate_non_empty("not empty");
      |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
2 errors generated.
"""

GCC_UNUSED_OUTPUT = r"""unused.cpp: In function 'int main()':
unused.cpp:28:23: error: ignoring returned value of type 'glintfx::gltfx_rslt<void>', declared with attribute 'nodiscard' [-Werror=unused-result]
   28 |     validate_non_empty("not empty");
      |     ~~~~~~~~~~~~~~~~~~^~~~~~~~~~~~~
unused.cpp:19:27: note: in call to 'glintfx::gltfx_rslt<void> validate_non_empty(std::string_view)', declared here
   19 | glintfx::gltfx_rslt<void> validate_non_empty(std::string_view text) noexcept {
      |                           ^~~~~~~~~~~~~~~~~~
In file included from unused.cpp:1:
include/glintcore/err.hpp:437:33: note: 'glintfx::gltfx_rslt<void>' declared here
  437 | template <> class [[nodiscard]] gltfx_rslt<void> {
      |                                 ^~~~~~~~~~~~~~~~
unused.cpp:27:9: error: unused variable 'unused_x' [-Werror=unused-variable]
   27 |     int unused_x = 0;
      |         ^~~~~~~~
cc1plus: all warnings being treated as errors
"""

CLANG_UNDEF_OUTPUT = r"""undef.cpp:27:5: error: use of undeclared identifier 'no_such_symbol_xyz'
   27 |     no_such_symbol_xyz();
      |     ^~~~~~~~~~~~~~~~~~
undef.cpp:28:5: error: ignoring return value of type 'gltfx_rslt<void>' declared with 'nodiscard' attribute [-Werror,-Wunused-value]
   28 |     validate_non_empty("not empty");
      |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
2 errors generated.
"""


NODISCARD_ATTRIBUTE_MISUSE = r"""discard.cpp:4:1: warning: 'nodiscard' attribute directive ignored [-Wattributes]
"""

SELFTEST_CASES = (
    ("gcc: only the nodiscard diagnostics", GCC_DISCARD_OUTPUT, True),
    ("clang: only the nodiscard diagnostics", CLANG_DISCARD_OUTPUT, True),
    ("gcc: syntax error plus the nodiscard diagnostics", GCC_SYNTAX_OUTPUT, False),
    ("clang: syntax error plus the nodiscard diagnostics", CLANG_SYNTAX_OUTPUT, False),
    ("gcc: unused variable plus the nodiscard diagnostics", GCC_UNUSED_OUTPUT, False),
    ("clang: undeclared identifier plus the nodiscard diagnostics", CLANG_UNDEF_OUTPUT, False),
    ("gcc: unused-variable warning on the query-dropped fixture, no nodiscard", "query_dropped.cpp:5:9: error: unused variable 'unused_x' [-Werror=unused-variable]\n", False),
    ("one error naming the fixture file, no nodiscard", "discard.cpp:3:10: error: 'x' was not declared in this scope\n", False),
    ("nodiscard named by an attribute misuse, not an ignored value", NODISCARD_ATTRIBUTE_MISUSE, False),
    ("empty output (zero diagnostics swept)", "", False),
)


# Fixture 3's own cases: a full scratch path, which carries the word
# "nodiscard" in front of every GCC and Clang message, followed by a message
# that names another attribute (refused) or the real attribute (accepted).
QUERY_DROPPED_SELFTEST_CASES = (
    ("query-dropped: scratch path carries the word, attribute is not nodiscard",
     "/x/glintfx-nodiscard-abc/query_dropped.cpp:6:5: error: ignoring return value of 'int f()', declared with attribute 'warn_unused_result' [-Werror=unused-result]\n",
     False),
    ("query-dropped: real nodiscard refusal under a scratch path",
     "/x/glintfx-nodiscard-abc/query_dropped.cpp:6:5: error: ignoring returned value of type 'glintfx::gltfx_err_code', declared with attribute 'nodiscard' [-Werror=unused-result]\n",
     True),
)


def run_selftest():
    _selftest_entry_guard_control()
    query_failures = [
        label for label, output, expected in QUERY_DROPPED_SELFTEST_CASES
        if query_dropped_refusal_proven(output) != expected
    ]
    if query_failures:
        fail("query-dropped selftest verdict differs from the expected one for: " + "; ".join(query_failures))
    if not SELFTEST_CASES:
        fail("selftest swept zero compiler outputs")
    failures = [
        label for label, output, expected in SELFTEST_CASES if nodiscard_refusal_proven(output) != expected
    ]
    if failures:
        fail("selftest verdict differs from the expected one for: " + "; ".join(failures))
    accepted = sum(1 for _, _, expected in SELFTEST_CASES if expected)
    print(
        f"check_nodiscard_rslt.py: selftest swept {len(SELFTEST_CASES)} compiler outputs "
        f"({accepted} accepted, {len(SELFTEST_CASES) - accepted} refused), all verdicts as expected"
    )


# PUBLIC-UTF8-CHECK (W9, AC6): each public UTF-8 query carries [[nodiscard]]. Dropping its result
# must be refused by the compiler, with the same diagnostic the gltfx_rslt<T> fixtures use.
UTF8_DISCARD_FIXTURES = (
    ("utf8_discard_is_valid.cpp", 'glintfx::gltfx_utf8_is_valid(std::string_view{"x"});'),
    ("utf8_discard_validate.cpp", 'glintfx::gltfx_utf8_validate(std::string_view{"x"});'),
)


def utf8_discard_source(call):
    return (
        "#include <string_view>\n"
        "#include <glintfx/core/text/utf8.hpp>\n"
        "int main() {\n"
        f"    {call}\n"
        "    return 0;\n"
        "}\n"
    )


def assert_utf8_discard_fixtures_refused(
    scratch_path, includedir, generated_includedir, cxx, compiler_id, cxx_standard_flag
):
    for file_name, call in UTF8_DISCARD_FIXTURES:
        src = scratch_path / file_name
        src.write_text(utf8_discard_source(call), encoding="utf-8")
        assert_discard_fixture_fails_naming_nodiscard(
            src, includedir, generated_includedir, cxx, compiler_id, cxx_standard_flag
        )


def main():
    if sys.argv[1:] == ["--selftest"]:
        run_selftest()
        return
    includedir, generated_includedir, cxx, compiler_id, cxx_standard_flag = require_args(sys.argv)

    with tempfile.TemporaryDirectory(prefix="glintfx-nodiscard-") as scratch:
        scratch_path = pathlib.Path(scratch)
        discard_src = scratch_path / "discard.cpp"
        consume_src = scratch_path / "consume.cpp"
        write_discard_fixture(discard_src)
        write_consume_fixture(consume_src)
        query_dropped_src = scratch_path / "query_dropped.cpp"
        query_control_src = scratch_path / "query_control.cpp"
        write_query_dropped_fixture(query_dropped_src)
        write_query_control_fixture(query_control_src)
        assert_every_fixture_written(scratch_path)

        assert_discard_fixture_fails_naming_nodiscard(
            discard_src, includedir, generated_includedir, cxx, compiler_id, cxx_standard_flag
        )
        assert_consume_fixture_compiles_cleanly(
            consume_src, includedir, generated_includedir, cxx, compiler_id, cxx_standard_flag
        )
        assert_query_dropped_fixture_fails_naming_nodiscard(
            query_dropped_src, includedir, generated_includedir, cxx, compiler_id, cxx_standard_flag
        )
        assert_query_control_fixture_compiles_cleanly(
            query_control_src, includedir, generated_includedir, cxx, compiler_id, cxx_standard_flag
        )
        assert_utf8_discard_fixtures_refused(
            scratch_path, includedir, generated_includedir, cxx, compiler_id, cxx_standard_flag
        )

    print(
        "ok: gltfx_rslt<T>'s [[nodiscard]] is a real compiler diagnostic, proven against both "
        f"gltfx_rslt<int> and gltfx_rslt<void>, not decoration, on this platform's compiler ({compiler_id})."
    )
    print(
        "ok: the [[nodiscard]] written on each of gltfx_err's queries is a real compiler diagnostic too, "
        f"and the same return type without it is not refused, on this platform's compiler ({compiler_id})."
    )


# Set to True only by _selftest_entry_guard_control(), once its cases and the __main__ wiring
# pass, as the first statement of the selftest entry. _check_selftest_ran() reads it after main().
_SELFTEST_RAN = False

# The __main__ block as it must stand in this file; the control compares its ast.dump with the real one.
_MAIN_BLOCK_SOURCE = '''\
if __name__ == "__main__":
    try:
        main()
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
'''


def _check_selftest_ran(argv):
    """Runs after main(), also on the SystemExit path: a --selftest that never reached the selftest
    entry (a dispatch removed, for example) must not exit with the status of the refusal."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print("check_nodiscard_rslt.py: FALHOU: --selftest não rodou o selftest (o main não o despachou, "
              "ou o controle GUARDA DA ENTRADA não foi chamado no início do selftest)", file=sys.stderr)
        sys.exit(1)


def _wiring_mismatch():
    """Reads this file with ast. Returns None when the wiring is the expected one, else the reason:
    (1) exactly one top-level `if __name__ == "__main__"` block, equal to _MAIN_BLOCK_SOURCE, so the
    guard is a direct statement on the normal exit and on the SystemExit handler; (2) the selftest
    entry calls the control as its first statement."""
    import ast

    with open(__file__, encoding="utf-8") as own:
        tree = ast.parse(own.read())
    expected = ast.parse(_MAIN_BLOCK_SOURCE).body[0]
    same_test = [node for node in tree.body
                 if isinstance(node, ast.If) and ast.dump(node.test) == ast.dump(expected.test)]
    if len(same_test) != 1:
        return f"o __main__ tem {len(same_test)} blocos, esperado 1"
    if ast.dump(same_test[0]) != ast.dump(expected):
        return "o bloco __main__ não é o esperado: a guarda falta ou não é chamada como instrução direta em todos os ramos"
    entries = [node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == "run_selftest"]
    if len(entries) != 1 or not entries[0].body:
        return "a entrada do selftest está ausente ou vazia"
    control_call = ast.dump(ast.parse("_selftest_entry_guard_control()").body[0])
    if ast.dump(entries[0].body[0]) != control_call:
        return "a entrada do selftest não chama o controle GUARDA DA ENTRADA como primeira instrução"
    return None


def _selftest_entry_guard_control():
    """GUARDA DA ENTRADA, in process (no child process): the guard fires on the argv cases below, and
    the wiring of this file is the expected one. Exits 1 naming the control on any failure."""
    import contextlib
    import io

    script = "check_nodiscard_rslt.py"
    cases = (
        ("não rodou", [script, "--selftest"], False, 1,
         "check_nodiscard_rslt.py: FALHOU: --selftest não rodou o selftest (o main não o despachou, "
         "ou o controle GUARDA DA ENTRADA não foi chamado no início do selftest)\n"),
        ("rodou", [script, "--selftest"], True, None, ""),
        ("sem --selftest", [script], False, None, ""),
        ("--selftest só no lugar do nome do script", ["--selftest"], False, None, ""),
    )
    saved = globals()["_SELFTEST_RAN"]
    failure = None if saved is False else f"sentinela ligada antes do selftest: {saved!r}"
    try:
        for label, argv, ran, expected_code, expected_err in cases:
            if failure:
                break
            globals()["_SELFTEST_RAN"] = ran
            out, err = io.StringIO(), io.StringIO()
            code = None
            with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
                try:
                    _check_selftest_ran(argv)
                except SystemExit as exc:
                    code = exc.code
            if code != expected_code or out.getvalue() or err.getvalue() != expected_err:
                failure = f"{label}: código {code!r}, err={err.getvalue()!r}"
    finally:
        globals()["_SELFTEST_RAN"] = saved
    if failure is None:
        failure = _wiring_mismatch()
    if failure:
        # os._exit, not sys.exit: the SystemExit handler after main() must not replace this status.
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.stderr.flush()
        os._exit(1)
    globals()["_SELFTEST_RAN"] = True
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e a fiação do __main__)")


if __name__ == "__main__":
    try:
        main()
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
