#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_pkgconfig_validate.py - CI gate for the PKG-VALIDATE install(CODE)
# step (cmake/GlintfxPkgConfigValidate.cmake,
# cmake/GlintfxPkgConfigValidateInstalled.cmake.in): proves it actually
# runs on `cmake --install`, actually reaches real broken layouts with a
# self-sufficient diagnostic, and actually skips via BOTH halves of its
# escape hatch - across REAL, genuine cmake configure/build/install
# cycles, never a text simulation of one.
#
# PORT of the former tests/tools/check_pkgconfig_validate.sh (POSIX sh),
# retired in the same fatia that wrote this file. Ordem do lider,
# 04/09/2026, transmitida por outro agente e verbatim: "O .pc volta a
# ser instalado no Windows, e decidimos juntos o que fazer com o
# validador que reprova instalação boa." (o CTO havia, em modo autonomo,
# restrito o .sh a `if(UNIX)` em 27/08/2026 - essa decisao foi
# REVERTIDA no mesmo dia pelo lider). A resposta do lider ao pendente do
# validador: ENSINAR o verificador a reconhecer o nome do artefato em
# cada sistema, e roda-lo nas cinco plataformas - nao um segundo
# validador so para o Windows, nem uma ausencia declarada la. Este
# arquivo e essa resposta: registrado SEM guarda de sistema (see
# tests/CMakeLists.txt), a mesma forma GATE-TREE-PARITY ja provou
# funcionar para check_layers.py/check_vendor_purity.py/
# check_blank_install_dir_rejected.py.
#
# HOW MANY scenarios: never written here as a number. This header
# said "the eight scenarios", then "TWENTY", and each number went
# stale with the next addition. The closed list enumerated below,
# numbered exactly as real_main()'s own record() calls number them,
# is every run_*_scenario() function real_main() calls - counted
# against SCENARIO_COUNT, not assumed (GODS_LAWS.md GL-40; see
# real_main()'s own scenario-floor summary, printed even when every
# scenario passes outright).
#
#   1. run_default_layout_scenario - default layout, real end-to-end
#      install (GREEN).
#   2. run_destdir_scenario - DESTDIR, Fedora format (GREEN); proves the
#      validator's own staged-path resolution, not glintfx.pc's content.
#   3. run_configure_time_hatch_scenario - configure-time escape hatch
#      (-DGLINTFX_SKIP_PKGCONFIG_VALIDATION=ON): the install(CODE) step
#      is never even REGISTERED.
#   4. run_install_time_hatch_scenario - install-time escape hatch
#      (GLINTFX_SKIP_PKGCONFIG_VALIDATION=1 in the environment), against
#      a build NOT configured with the hatch above - the second,
#      independent half.
#   5. run_broken_library_scenario - broken install, library artifact
#      removed (RED, real error output): the exact "partially-removed
#      install" PACKAGING.md names.
#   6. run_missing_pc_file_scenario - missing glintfx.pc itself (RED),
#      the OTHER half of "partially-removed install".
#   7. run_empty_flags_floor_scenario - empty Cflags/Libs floor
#      (GODS_LAWS.md GL-40, RED): correct variable=includedir/libdir,
#      blank Cflags:/Libs: lines.
#   8. run_pkgconfig_absent_scenario - pkg-config absent from PATH
#      (WARNING, not FATAL - declared downgrade), sandboxed via
#      CMAKE_FIND_ROOT_PATH_MODE_PROGRAM=ONLY against an empty root -
#      confirmed live on this machine (see this file's own selftest-less
#      verification below) to genuinely restrict find_program() in
#      script mode, not merely assumed.
#   9. run_windows_forced_broken_library_scenario - the SAME broken
#      install as scenario 5, re-validated with -DWIN32=1 forcing the
#      Windows branch (RED, PKG-WIN-SCOPE regression proof): must still
#      FATAL, never claim the artifact is "genuinely on disk".
#  10. run_windows_forced_healthy_conversation_scenario - Windows-forced,
#      healthy content: on a REAL Windows host, PKG-WIN-INTEROP's
#      find_program() fix makes the conversation genuinely succeed
#      (PASSED); on any other host, forcing WIN32=1 still corrupts
#      PKG_CONFIG_PATH (WARNING, not FATAL - the one legitimate
#      downgrade) - MEASURED per host, never a single hardcoded
#      expectation (PKG-WIN-INTEROP, 08/09/2026).
#  11. run_headers_missing_scenario - installed header tree missing, on
#      both a real Unix run AND a Windows-forced run (RED on both).
#  12. run_relative_libdir_cwd_attack_scenario - relative libdir,
#      attacker-controlled CWD, still REFUSES (RED, PKG-WIN-SCOPE round
#      5 regression proof).
#  13. run_real_pkgconfig_syntax_variants_scenario - real pkg-config's
#      own variable syntax (whitespace around "=", trailing comment)
#      accepted (GREEN), cross-checked against a real pkg-config/pkgconf
#      binary when one is on PATH.
#  14. run_duplicate_variable_rejected_scenario - a glintfx.pc defining a
#      variable TWICE, the second time indented, is REJECTED (RED,
#      PKG-NATIVE, CMAKE45-PC) by glintfx's OWN check, before CMake's
#      native parser reads the file - never by CMake 4.1-4.4's STRICT
#      refusal standing in for it (CMAKE45-PC-FIX1).
#  15. run_relative_prefix_ordinary_dispatch_scenario - relative
#      --prefix, ordinary dispatch (GREEN, PKG-WIN-SCOPE round 6
#      regression proof): no doubled prefix/libdir/pkgconfig segment.
#  16. run_destdir_relative_ordinary_dispatch_scenario - DESTDIR
#      relative, ordinary dispatch (GREEN): the DESTDIR-shaped sibling
#      of scenario 15.
#  17. run_absolute_libdir_scenario - absolute CMAKE_INSTALL_LIBDIR
#      still passes (GREEN, ESCOPO.md paragraph 8's own EXTRA case).
#  18. run_looks_rooted_selftest_scenario - PKG-WIN-SCOPE round 7
#      regression proof (GREEN): glintfx_pkgconfig_looks_rooted()
#      (cmake/GlintfxPkgConfigValidateInstalled.cmake.in) correctly
#      classifies a driveless POSIX-rooted value (e.g. "/usr" - the
#      exact shape that, concatenated with a DESTDIR carrying its OWN
#      drive letter on a real Windows install, used to produce
#      "C:/.../buildrootD:/usr/lib/pkgconfig"), a Windows drive-letter
#      value in either slash direction, and a UNC path as
#      already-rooted (never re-anchored, never drive-letter-borrowed),
#      while a genuinely relative token still requires anchoring - as
#      PURE, platform-INDEPENDENT string logic (never native
#      `if(IS_ABSOLUTE ...)`/`cmake_path(IS_ABSOLUTE ...)`, whose
#      drive-letter recognition is compiled into the cmake BINARY only
#      `#if defined(_WIN32)` and therefore cannot diverge - or be
#      exercised - differently on this Linux machine no matter what a
#      script sets `-DWIN32=1` to), so this exact classification is
#      proven, RED then GREEN, on Linux too (GODS_LAWS.md project GL-04).
#  19. run_windows_forced_broken_conversation_scenario - PKG-WIN-
#      VALIDATE-FATAL (decisao do lider, 09/09/2026): a pkg-config
#      binary that IS found AND genuinely LAUNCHED (a real, numeric exit
#      code) and REJECTS a genuinely healthy glintfx.pc now FAILS CLOSED
#      (FATAL_ERROR, RED) on Windows too - forced via -DWIN32=1 against
#      a synthetic, launchable, always-exits-1 pkg-config script placed
#      first on PATH; reproduces identically on every platform (pure
#      argv/exit-code plumbing), so no real Windows host is needed.
#  20. run_windows_unlaunchable_conversation_scenario - the OTHER honest
#      outcome a FOUND binary can produce: never even being LAUNCHED at
#      all (RESULT_VARIABLE holds a descriptive error STRING, not a
#      numeric exit code - PKG-WIN-INTEROP's own ERROR_BAD_EXE_FORMAT
#      class). Stays a DECLARED SKIP (WARNING, GREEN, exit 0), never
#      FATAL, never silent. MEASURED not reproducible on a non-Windows
#      host (the nearest analogous "unlaunchable" shape on Linux still
#      returns a NUMERIC 126, never a string) - this scenario runs for
#      real only on a REAL Windows host (os.name == "nt") and returns a
#      "skipped: <reason>" string, counted (never silently omitted), on
#      every other host - see real_main()'s own scenario-floor summary.
#  21. run_duplicate_field_rejected_scenario - a glintfx.pc declaring
#      the Libs: field TWICE is REJECTED (RED, CMAKE45-PC) by glintfx's
#      OWN check, before CMake's native parser reads the file.
#  22. run_line_spelling_variants_scenario - blanks and tabs before a
#      name, an indented field, a Libs: line continued with a trailing
#      backslash, and CRLF endings, all accepted (GREEN,
#      CMAKE45-PC-FIX1) by the native content check alone.
#  23. run_escaped_hash_kept_literal_scenario - an escaped "\#" in
#      libdir= stays a literal "#" (GREEN, CMAKE45-PC-FIX1), the way
#      FDO pkg-config, pkgconf and CMake 4.1-4.4 read it, next to a
#      literal "%23" that stays itself.
#  24. run_unrecognized_line_rejected_scenario - a line that is not a
#      declaration ("my-dir=...") is REJECTED by glintfx's own check
#      (RED, CMAKE45-PC-FIX1).
#  25. run_lone_dollar_rejected_scenario - a lone "$" in a field
#      value is REJECTED by glintfx's own check (RED, CMAKE45-PC-FIX1,
#      the refusal PACKAGING.md documents).
#  26. run_undeclared_reference_rejected_scenario - a variable's
#      "${name}" naming a variable no earlier line declares is
#      REJECTED by glintfx's own check (RED, CMAKE45-PC-FIX1).
#  27. run_sysroot_environment_ignored_scenario - PKG_CONFIG_SYSROOT_DIR
#      in the environment does not change the content check (GREEN).
#  28. run_special_characters_in_pcfiledir_scenario - an install
#      directory named with "#", a blank, "$", "%" and "'" (GREEN).
#  29. run_trailing_backslash_rejected_scenario - a value ending in a
#      lone backslash is REJECTED by glintfx's own check (RED).
#  30. run_field_repeated_in_another_case_rejected_scenario - "Libs:"
#      repeated as "LIBS:" is REJECTED by glintfx's own check (RED).
#  31. run_shell_quoting_rejected_scenario - a quote or a backslash in a
#      variable, Libs: or Cflags: is REJECTED by glintfx's own check (RED).
#
# ONE more assertion on the default-layout install of scenario 1, not a
# scenario of its own (it needs no install of its own):
# assert_no_host_tool_leak() - no GL-CODEGEN-HOST-TOOL cache variable in
# any installed .cmake or .pc file (H-5; the check and its --selftest are
# in check_gl_codegen_host_leak.py).
#
# What this script does NOT test, declared (GODS_LAWS.md GL-27):
# component-scoped installs (`cmake --install --component X`) and
# cross-compiled TARGET binaries - see
# GlintfxPkgConfigValidateInstalled.cmake.in's own file header for why
# those are declared, not silently assumed, safe. This port keeps the
# retired .sh's own "-DWIN32=1" forcing for scenarios 9/10/11 rather
# than requiring a real Windows machine - the difference from the
# retired .sh is that THIS file, unguarded, ALSO runs for real on actual
# Windows CI now (tests/CMakeLists.txt no longer wraps it in
# `if(UNIX)`), where every scenario that installs a real library
# artifact produces and deletes a genuine "glintfx.lib", not a
# hand-planted Unix name - see LIBRARY_ARTIFACT_PATTERNS below.
#
# LIBRARY_ARTIFACT_PATTERNS (ENSINANDO O VERIFICADOR, 04/09/2026): the
# retired .sh only ever ran on Unix (if(UNIX) in tests/CMakeLists.txt),
# so its own artifact-removal step only ever searched for
# "libglintfx.so*"/"libglintfx.a" - it had no branch for "glintfx.lib"
# at all, and would have silently found nothing to delete on a real
# Windows install (README.md documents the real names: "glintfx.dll"
# plus its "glintfx.lib" import library for the shared build, and
# "glintfx.lib" for the static build). This port's own closed list of
# three - DUPLICATED, not imported, from
# cmake/GlintfxPkgConfigValidateInstalled.cmake.in's own
# glintfx_pkgconfig_library_glob_patterns() (that function is read, not
# assumed: it globs all three patterns UNCONDITIONALLY, never gated on
# WIN32 - confirmed by reading it, 04/09/2026) - is what actually closes
# that gap: every scenario that deletes a real library artifact
# (5/9/11/12) now searches for, and COUNTS, all three, and fails loudly
# if none is found (a real improvement over the retired .sh, which
# silently proceeded to re-run the validator even if its own `find`
# matched nothing - the RED assertion two lines later happened to catch
# that by accident, never naming the real defect). If that three-entry
# list ever changes, update BOTH this constant and the .cmake.in
# function - each file's header cross-references the other.
#
# LIGHTWEIGHT --selftest: unlike check_layers.py/check_vendor_purity.py/
# check_blank_install_dir_rejected.py, this file has no synthetic-fixture
# mode that replaces the real thing - the real thing here IS a synthetic
# fixture already (hand-assembled .pc files, deliberately broken real
# installs), and real_main()'s own 17 scenarios already are the
# GODS_LAWS.md L-40 red/green proof. --selftest here covers only the
# PURE, cmake-free logic this port adds on top of the retired .sh: the
# universal wrap-normalization (see ASSERT-WRAP below) and the closed
# LIBRARY_ARTIFACT_PATTERNS list, neither of which needs a real compiler
# or a real cmake configure to exercise.
#
# ASSERT-WRAP, APPLIED UNIVERSALLY (fixing a gap the retired .sh left
# open): that file's own header already named this defect class
# (CMake's message() reflow splitting a multi-word phrase a `case`
# pattern searches for) and fixed it for SOME comparisons
# (run_broken_library_scenario, run_missing_pc_file_scenario, and the
# Windows-forced siblings) via its own normalize_wrapped_message() - but
# left others unfixed "by prudence, out of scope", including its own
# run_configure_time_hatch_scenario (the retired .sh's line 482, a bare
# `case "$output" in *"post-install pkg-config validation disabled at
# configure time"*)`, never normalized). Rather than hunt line-by-line
# for which comparisons are exposed and which are not, EVERY comparison
# in this port runs through normalize_wrapped_message() first,
# unconditionally - normalizing a phrase that was never going to wrap
# is a no-op, so this is strictly safer than the selective fix it
# replaces, and closes the exact gap the retired .sh's own line 482 left
# open.
#
# Usage:
#   check_pkgconfig_validate.py <glintfx-source-dir> <cxx-compiler>
#   check_pkgconfig_validate.py --selftest
#
# Each function below does one thing (GODS_LAWS.md GL-17).

import fnmatch
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import check_gl_codegen_host_leak

SCRIPT_NAME = "check_pkgconfig_validate.py"

# PKG-WIN-VALIDATE-FATAL: the closed count of run_*_scenario() functions
# real_main() calls - GODS_LAWS.md GL-40's own floor for THIS file (see
# real_main()'s own scenario-floor summary at the end): a mismatch
# between this constant and how many actually ran is a broken floor,
# never a detail to shrug off.
SCENARIO_COUNT = 31

# See this file's own header, "LIBRARY_ARTIFACT_PATTERNS" - DUPLICATED,
# not imported, from cmake/GlintfxPkgConfigValidateInstalled.cmake.in's
# own glintfx_pkgconfig_library_glob_patterns(). fnmatch-style globs.
LIBRARY_ARTIFACT_PATTERNS = (
    "libglintfx.so*",
    "libglintfx.a",
    "glintfx.lib",
)


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


# --- ASSERT-WRAP: normalize before every comparison ------------------


def normalize_wrapped_message(text):
    """Collapses every run of whitespace - embedded newlines included -
    back to one space, so a substring search never misses just because
    CMake's own message() reflow happened to land between two words of
    the phrase being searched for. CMake's reflow never breaks INSIDE an
    unbroken run of non-whitespace (a path or identifier with no spaces
    stays intact on one physical line, however long) - only BETWEEN
    words - so this is a safe reconstruction, never a lossy one. See
    this file's own header, "ASSERT-WRAP, APPLIED UNIVERSALLY".
    """
    return re.sub(r"\s+", " ", text)


# --- ASSERT-SEP: normalize path separators before every path comparison --


def to_posix_path(path):
    """PKG-WIN-SCOPE round 8 (VERMELHO, 05/09/2026, run 33946160472,
    jobs 'Windows (primario)' Debug/estatico/compartilhado):
    run_destdir_scenario's own "DESTDIR install succeeded
    (outcome=degraded) did not name the expected resolved path" -
    followed, right below it in the SAME failure output, by the
    validator's own message naming the identical file, character for
    character except for the separator ('C:/Users/.../buildroot/usr/
    lib/pkgconfig/glintfx.pc'). CMake's own internal path
    representation always uses forward slashes, on every platform it
    runs on - this file's own scenario 18 comment (PKG-WIN-SCOPE round
    7) already cites this same convention - while a path THIS script
    builds with os.path.join()/os.walk() is backslash-separated on
    Windows (`os.sep == "\\\\"` there). must_contain_in_order() is a
    plain substring search, never separator-aware, so it never matched
    two spellings of the same file.

    Deliberately UNCONDITIONAL (`path.replace("\\\\", "/")`, never
    gated on `os.sep` the way check_env_sweep.py's own _as_posix() or
    this file's own find_libdir_relative_to_prefix() are) - the same
    portability lesson scenario 18's own glintfx_pkgconfig_looks_rooted()
    already drew for a different comparison: a check gated on the
    CALLING platform's own os.sep can only ever be exercised on that
    platform, so a Linux-only CI run could never prove this fix RED
    then GREEN (GODS_LAWS.md project GL-04, "provado em cada sistema").
    An unconditional replace is safe everywhere this script runs it:
    every path it builds itself uses '/' already on POSIX (os.path.join
    never introduces '\\\\' there), so the replace is a genuine no-op on
    Linux/macOS and the real fix on Windows - proven by
    selftest_windows_path_separator_control below with a hand-built
    Windows-style string, never a real os.path.join() call, so it bites
    on THIS (Linux) machine too, not only on a real Windows one.

    Used ONLY at the comparison boundary (assert_real_install_
    validated()'s own `pc_file` argument) - every real filesystem call
    elsewhere in this file (os.path.isfile, os.remove, open,
    rewrite_libdir_line) keeps using the path's native separator, which
    is what the OS actually requires.
    """
    return path.replace("\\", "/")


def must_contain(output, phrase, on_fail):
    if phrase not in normalize_wrapped_message(output):
        fail(f"{on_fail} Got:\n{output}")


def must_contain_in_order(output, *phrases, on_fail):
    """Mirrors the retired .sh's own `case "$text" in *"A"*"B"*"C"*)`
    shape: each phrase must appear, in order, none overlapping the
    previous one's match - not merely "all present somewhere".
    """
    normalized = normalize_wrapped_message(output)
    pos = 0
    for phrase in phrases:
        idx = normalized.find(phrase, pos)
        if idx == -1:
            fail(f"{on_fail} Got:\n{output}")
        pos = idx + len(phrase)


def must_not_contain(output, phrase, on_fail):
    if phrase in normalize_wrapped_message(output):
        fail(f"{on_fail} Got:\n{output}")


def assert_refused_by_glintfx_before_native_parser(output, diagnostic, on_fail):
    """CMAKE45-PC-FIX1 (first adversarial review of CMAKE45-PC, finding 1):
    a refusal glintfx owns must come from glintfx's OWN FATAL_ERROR,
    raised before CMake's native parser ever reads the file - never from
    CMake 4.1-4.4's own STRICT refusal standing in for it. The surviving
    mutant that review measured on CMake 4.3.0 (glintfx's FATAL_ERROR
    turned into message(STATUS)) printed glintfx's phrase as a "-- "
    status line, then the canonicalization stage's own summary, then
    CMake's "Resolution failed", and the old check still passed. Each
    check below fails that output on its own: the phrase must sit right
    after a "(message):" header that follows a "CMake Error at", the
    stage must not have printed its summary, and CMake's parser must not
    have reported a failure of its own.
    """
    must_contain_in_order(output, "CMake Error at", "(message): glintfx: " + diagnostic, on_fail=on_fail)
    for later_stage_mark in ("canonicalized for CMake's native parser", "Resolution failed", "Parsing failed"):
        must_not_contain(output, later_stage_mark, on_fail=on_fail)


def write_pc_fixture(scratch, label, real_libdir, pc_text, newline=None):
    """Lays out the hand-written glintfx.pc fixture shape every content-
    check scenario shares - <prefix>/<libdir>/pkgconfig/glintfx.pc, a
    <prefix>/include/glintfx/ tree and a placeholder library artifact in
    <prefix>/<libdir> - and returns <prefix>. newline="" writes pc_text's
    own line endings untouched on every host (a CRLF fixture stays CRLF).
    """
    fixture_prefix = os.path.join(scratch, f"prefix-{label}-fixture")
    libdir_path = os.path.join(fixture_prefix, *real_libdir.split("/"))
    pkgconfig_dir = os.path.join(libdir_path, "pkgconfig")
    os.makedirs(pkgconfig_dir, exist_ok=True)
    os.makedirs(os.path.join(fixture_prefix, "include", "glintfx"), exist_ok=True)
    write_placeholder_library_artifact(libdir_path)
    with open(os.path.join(pkgconfig_dir, "glintfx.pc"), "w", encoding="utf-8", newline=newline) as handle:
        handle.write(pc_text)
    return fixture_prefix


def basic_pc_text(real_libdir, what, libdir_suffix="", extra_variables="", extra_fields="", libs="-L${libdir} -lglintfx"):
    """The shape the VALIDADOR-PC-45 scenarios share; each changes one piece."""
    return (
        "prefix=${pcfiledir}/../..\n"
        "exec_prefix=${prefix}\n"
        "includedir=${prefix}/include\n"
        "libdir=${exec_prefix}/" + real_libdir + libdir_suffix + "\n"
        + extra_variables
        + "\n"
        "Name: glintfx\n"
        f"Description: check_pkgconfig_validate.py {what} fixture\n"
        "Version: 0.1.0.0\n"
        "Cflags: -I${includedir}\n"
        f"Libs: {libs}\n"
        + extra_fields
    )


def expect_refused_by_glintfx(build_dir, fixture_prefix, diagnostic, what):
    """Re-runs the generated validator against fixture_prefix, which must
    FAIL, refused by glintfx's own diagnostic before CMake's parser runs.
    """
    output = run_expect_failure(
        ["cmake", f"-DCMAKE_INSTALL_PREFIX={fixture_prefix}", "-P", find_generated_validator_script(build_dir)],
        f"re-running the validator against a fixture with {what} unexpectedly SUCCEEDED - "
        "glintfx must refuse it itself, before CMake's native parser reads the file "
        "(CMAKE45-PC-FIX1).",
    )
    assert_refused_by_glintfx_before_native_parser(
        output,
        diagnostic,
        on_fail=(
            f"the fixture with {what} was not refused by glintfx's OWN FATAL_ERROR, naming "
            f"'{diagnostic}', before CMake's native parser ran (CMAKE45-PC-FIX1: a refusal "
            "by CMake 4.1-4.4's own STRICT mode does not count as glintfx's)."
        ),
    )


def run_validator_content_check_only(build_dir, scratch, fixture_prefix, on_fail, env=None):
    """Re-runs the generated validator against fixture_prefix with
    find_program() sandboxed to an empty root (scenario 8's own
    mechanism), so ONLY the native content check - CMake's parser plus
    glintfx's canonicalization - decides the verdict, never a real
    pkg-config binary's own syntax tolerance, which varies by host
    (Strawberry Perl's pkg-config.bat on windows-latest included).
    """
    empty_root = os.path.join(scratch, "empty-find-root")
    os.makedirs(empty_root, exist_ok=True)
    return run_expect_success(
        [
            "cmake",
            f"-DCMAKE_INSTALL_PREFIX={fixture_prefix}",
            f"-DCMAKE_FIND_ROOT_PATH={empty_root}",
            "-DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=ONLY",
            "-P", find_generated_validator_script(build_dir),
        ],
        on_fail,
        env=env,
    )


# --- process / cmake plumbing -----------------------------------------


def run(cmd, cwd=None, env=None):
    """Runs cmd, returns (returncode, combined stdout+stderr) - stderr
    interleaved into stdout in real time (subprocess.STDOUT), the same
    ordering `2>&1` gives the retired .sh.
    """
    proc = subprocess.run(
        cmd, cwd=cwd, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True
    )
    return proc.returncode, proc.stdout


def run_expect_success(cmd, on_fail, cwd=None, env=None):
    rc, output = run(cmd, cwd=cwd, env=env)
    if rc != 0:
        fail(f"{on_fail}\n{output}")
    return output


def run_expect_failure(cmd, on_fail, cwd=None, env=None):
    rc, output = run(cmd, cwd=cwd, env=env)
    if rc == 0:
        fail(f"{on_fail}\n{output}")
    return output


def make_scratch_workdir():
    # A hand written Unix path does not exist on every platform (Windows
    # has no /tmp). dir=os.environ.get("TMPDIR") without a hardcoded
    # fallback lets tempfile.mkdtemp fall through to gettempdir(), which
    # already checks TMPDIR/TEMP/TMP and then the platform default.
    return tempfile.mkdtemp(prefix="glintfx-pkgvalidate-", dir=os.environ.get("TMPDIR"))


# C_COMPILER_FLAG (PKG-NATIVE, see the retired .sh's own header): only
# appends -DCMAKE_C_COMPILER when CC is actually set in the environment,
# so a machine where implicit C detection already works is untouched.
def extra_c_compiler_flags():
    cc = os.environ.get("CC")
    return [f"-DCMAKE_C_COMPILER={cc}"] if cc else []


def reconfigure_glintfx(glintfx_src, build_dir, cxx, prefix_value, skip_validation):
    cmd = [
        "cmake", "-S", glintfx_src, "-B", build_dir, "-G", "Ninja",
        "-DCMAKE_BUILD_TYPE=Release",
        f"-DCMAKE_CXX_COMPILER={cxx}",
    ]
    cmd += extra_c_compiler_flags()
    cmd += [
        "-DGLINTFX_BUILD_TESTS=OFF",
        "-DGLINTFX_BUILD_EXAMPLES=OFF",
        f"-DCMAKE_INSTALL_PREFIX={prefix_value}",
        f"-DGLINTFX_SKIP_PKGCONFIG_VALIDATION={skip_validation}",
    ]
    return run_expect_success(
        cmd, f"reconfigure of glintfx (prefix={prefix_value}, skip_validation={skip_validation}) FAILED:"
    )


def build_glintfx(build_dir):
    return run_expect_success(["cmake", "--build", build_dir], "build of glintfx FAILED:")


# --- install-tree inspection (mirrors "validate the output, do not
# predict the input" - the retired .sh's own discipline) -------------


def find_pc_file_under(root):
    for dirpath, _dirnames, filenames in os.walk(root):
        if "glintfx.pc" in filenames:
            return os.path.join(dirpath, "glintfx.pc")
    fail(f"no glintfx.pc found anywhere under {root} after install")


def find_libdir_relative_to_prefix(prefix):
    prefix_abs = os.path.abspath(prefix)
    for dirpath, _dirnames, _filenames in os.walk(prefix_abs):
        if os.path.basename(dirpath) == "pkgconfig":
            libdir_abs = os.path.dirname(dirpath)
            if libdir_abs == prefix_abs or libdir_abs.startswith(prefix_abs + os.sep):
                rel = os.path.relpath(libdir_abs, prefix_abs)
                return rel.replace(os.sep, "/")
            fail(f"pkgconfig/ directory {dirpath} is not under prefix {prefix} - cannot derive a relative libdir")
    fail(f"no pkgconfig/ directory found anywhere under {prefix} - cannot derive the real libdir subdirectory")


def find_generated_validator_script(build_dir):
    script = os.path.join(build_dir, "GlintfxPkgConfigValidateInstalled.cmake")
    if not os.path.isfile(script):
        fail(
            f"GlintfxPkgConfigValidateInstalled.cmake not found at {script} - "
            "glintfx_register_pkgconfig_validation() did not generate it (was "
            "GLINTFX_SKIP_PKGCONFIG_VALIDATION=ON at configure time for this build?)"
        )
    return script


def find_headers_dir(prefix, maxdepth=3):
    prefix_path = Path(prefix).resolve()
    for path in sorted(prefix_path.rglob("glintfx")):
        if not path.is_dir():
            continue
        rel_parts = path.relative_to(prefix_path).parts
        if len(rel_parts) > maxdepth:
            continue
        if "include" in path.parts:
            return path
    return None


def find_library_artifacts(prefix, maxdepth=3):
    """Every file under <prefix>, up to maxdepth levels deep (prefix
    itself is depth 0, mirroring the retired .sh's own `find -maxdepth
    3`), whose name matches any of LIBRARY_ARTIFACT_PATTERNS.
    """
    prefix_abs = os.path.abspath(prefix)
    matches = []
    for dirpath, dirnames, filenames in os.walk(prefix_abs):
        rel = os.path.relpath(dirpath, prefix_abs)
        depth_of_dir = 0 if rel == "." else rel.count(os.sep) + 1
        if depth_of_dir >= maxdepth:
            dirnames[:] = []
        if depth_of_dir + 1 > maxdepth:
            continue
        for name in filenames:
            if any(fnmatch.fnmatch(name, pattern) for pattern in LIBRARY_ARTIFACT_PATTERNS):
                matches.append(os.path.join(dirpath, name))
    return matches


def remove_library_artifacts(prefix):
    """Deletes every real library artifact found (see
    find_library_artifacts) and returns the list removed - CALLERS must
    check this is non-empty before trusting the precondition it sets up
    (GODS_LAWS.md GL-40: a scan that finds nothing and proceeds anyway is
    the exact defect class this house exists to rule out; the retired
    .sh did not check this itself and relied on the scenario's own RED
    assertion to catch it by accident).
    """
    artifacts = find_library_artifacts(prefix)
    for path in artifacts:
        os.remove(path)
    return artifacts


def placeholder_library_artifact_name():
    """The platform-appropriate name, from the SAME closed
    LIBRARY_ARTIFACT_PATTERNS list, for a hand-assembled pkgconfig
    fixture's fake library file. The validator's own glob check never
    filters by platform (see this file's own header), so any of the
    three names would satisfy it - this picks the one a REAL build on
    THIS platform would actually produce, so a fixture inspected on
    Windows looks like a real Windows artifact, not a borrowed Unix
    name.
    """
    return "glintfx.lib" if sys.platform.startswith("win") else "libglintfx.so"


def write_placeholder_library_artifact(libdir_path):
    os.makedirs(libdir_path, exist_ok=True)
    path = os.path.join(libdir_path, placeholder_library_artifact_name())
    open(path, "wb").close()
    return path


def rewrite_libdir_line(pc_file, new_value):
    """sed -i equivalent (`s#^libdir=.*#libdir=<new_value>#`) done in
    pure Python - portable by construction, unlike the retired .sh's own
    `sed -i.bak`, which that file's own comment already flagged as
    depending on a GNU-vs-BSD sed difference "this project has not
    fully enumerated".
    """
    with open(pc_file, "r", encoding="utf-8") as handle:
        lines = handle.readlines()
    for index, line in enumerate(lines):
        if line.startswith("libdir="):
            lines[index] = f"libdir={new_value}\n"
            break
    else:
        fail(f"{pc_file}: no 'libdir=' line found to rewrite")
    with open(pc_file, "w", encoding="utf-8") as handle:
        handle.writelines(lines)


# --- scenario 1 --------------------------------------------------------


def pkgconfig_binary_on_path():
    """Mirrors cmake/GlintfxPkgConfigValidateInstalled.cmake.in's own
    `find_program(GLINTFX_PKGCONFIG_VALIDATE_EXE NAMES pkg-config
    pkgconf NO_CACHE)` - same two names, same order - so this scenario
    expects the SAME branch a real `cmake --install` on THIS machine
    actually takes, instead of demanding the SUCCESS message
    unconditionally. VERMELHO 2 (04/09/2026, jobs 'Windows - Debug/
    estatico/compartilhado', run 33910349281): the Windows runners
    have neither tool on PATH, `find_program()` legitimately takes the
    scenario-8 WARNING branch (already proven correct there), and
    scenario 1 was failing only because it never considered that
    branch - the install itself, and glintfx.pc's content, were both
    correct.
    """
    for candidate in ("pkg-config", "pkgconf"):
        if shutil.which(candidate):
            return candidate
    return None


# --- shared: the pkg-config CONVERSATION has THREE honest outcomes,
# not two (scenarios 1, 2, 13, 14, 16, 17) --------------------------------
#
# VERMELHO 3 (05/09/2026, run 33913549588, jobs "Windows (primario)"
# Debug/estatico/compartilhado): run_default_layout_scenario's own
# pkgconfig_binary_on_path() probe (VERMELHO 2, above) correctly widened
# the branch from ONE outcome to TWO - tool absent, or tool present and
# 'pkg-config --exists glintfx' succeeds - but
# cmake/GlintfxPkgConfigValidateInstalled.cmake.in itself already names a
# THIRD, WIN32-only outcome (its own header, "Talking to the pkg-config
# BINARY itself"; proven correct, forced, by
# run_windows_forced_healthy_conversation_scenario, scenario 10):
# the tool IS on PATH, but the '--exists' conversation itself fails
# (cause as understood AT THE TIME of this VERMELHO 3, 05/09/2026:
# Strawberry Perl's Pure-Perl 'pkg-config.bat' mis-splitting a bare
# PKG_CONFIG_PATH value on ':' and shredding the drive letter -
# CORRECTED by PKG-WIN-INTEROP, 08/09/2026, measured live on a real
# Windows 11 VM: the actual cause was find_program() itself never
# reaching "pkg-config.bat" at all - its own suffix search resolved a
# BARE, unlaunchable Perl script sharing the same base name FIRST, so
# execute_process() failed to even START a child process (Win32
# ERROR_BAD_EXE_FORMAT, in the PARENT, with nothing to write the empty
# ERROR_VARIABLE this warning used to report) - not a mis-split by a
# genuinely running .bat wrapper; see that fatia's own find_program()
# fix for the corrected mechanism) - a GODS_LAWS.md GL-27 DECLARED DOWNGRADE
# (WARNING, exit 0), never a FATAL_ERROR, because this file's own content
# check (CMake's native pkg-config parser) already confirmed glintfx.pc,
# the headers and the library artifact are genuinely on disk BEFORE this
# conversation is even attempted. run_default_layout_scenario knew only
# the first two outcomes, and reproved a genuinely correct Windows
# install the moment the third one fired for real on the server.
#
# GODS_LAWS.md L-17 ("isolado ou padrao?"): run_destdir_scenario,
# run_real_pkgconfig_syntax_variants_scenario,
# run_relative_prefix_ordinary_dispatch_scenario,
# run_absolute_libdir_scenario and
# run_destdir_relative_ordinary_dispatch_scenario all demanded the SAME
# unconditional "post-install pkg-config validation passed" - the exact
# same two-outcome assumption, never caught only because
# run_default_layout_scenario's own sys.exit(1) always aborted this
# whole file (real_main() runs every scenario in one sequential process,
# fail() is sys.exit(1)) before any of the other five ever got the
# chance to run for real against a machine where the third outcome
# fires. All six now share this one function instead of each repeating
# (and each separately forgetting) the same three-way check
# (GODS_LAWS.md GL-17, DRY "regra de tres": six call sites, not one).
def assert_windows_degraded_conversation_is_honest(output, on_fail_prefix):
    """The third outcome is a DECLARED DOWNGRADE (GODS_LAWS.md GL-27),
    never a silent "ok": it is honest only when it ALSO names its own
    content check as the thing that actually confirmed the install -
    exactly what run_windows_forced_healthy_conversation_scenario
    (scenario 10) already proves correct with the branch forced, on the
    non-Windows half of that scenario (PKG-WIN-INTEROP, 08/09/2026: on a
    REAL Windows host that same scenario now expects PASSED instead -
    see its own docstring).
    Accepting the warning phrase ALONE - which is what
    run_default_layout_scenario alone used to do, before this fix -
    would let this gate pass against an install whose content was never
    actually confirmed, for ANY reason the '--exists' conversation
    happens to fail (GODS_LAWS.md GL-40: a check that passes on the mere
    absence of the wrong words is not a check).
    """
    must_contain_in_order(
        output,
        "post-install pkg-config content check",
        "CONVERSATION could not be verified on this Windows machine",
        "native content check already ran before this point",
        "already confirmed glintfx.pc, the headers and the library artifact are "
        "genuinely on disk with real content",
        on_fail=(
            f"{on_fail_prefix} took the Windows binary-conversation-failed WARNING "
            "branch, but did not honestly present, IN ORDER, its own content-check STATUS "
            "line, the conversation-unverifiable warning, and the warning's own honest "
            "attribution of the confirmation to that content check having already run - "
            "accepting the warning phrase alone would let this pass against an install "
            "whose content was never actually confirmed."
        ),
    )


def assert_real_install_validated(output, on_fail_prefix, pc_file=None):
    """The THREE outcomes a REAL, unforced install's own pkg-config
    validation can honestly report, counted, not assumed (GODS_LAWS.md
    GL-40 - see this section's own header for the real CI run that found
    two of the six call sites below only handling the first two):

      1. "absent"   - pkg-config/pkgconf missing from PATH.
      2. "passed"   - present, and 'pkg-config --exists glintfx' succeeds.
      3. "degraded" - present, but WIN32 only (GODS_LAWS.md GL-27 declared
         downgrade) the conversation itself fails while content was
         already confirmed.

    Every outcome's own message names the resolved pc file path in its
    OWN wording (checked separately below, anchored to that wording, NOT
    to "the path appears anywhere in the output" - a `-- Installing:
    ...` line from CMake's own ordinary install progress, printed before
    this validator ever runs, would otherwise let a wrong path inside
    the validator's OWN message go uncaught).

    Returns which outcome fired, so the CALLER prints its own
    branch-specific "ok:" line - never accept all three in silence, which
    would turn this into a check that cannot fail.
    """
    tool = pkgconfig_binary_on_path()
    normalized = normalize_wrapped_message(output)

    if tool is None:
        must_contain(
            output,
            "pkg-config (and pkgconf) not found on PATH",
            on_fail=(
                f"{on_fail_prefix}, but with neither pkg-config nor pkgconf on PATH it "
                "never printed the validator's own tool-absent WARNING - the same "
                "degrade-to-warning branch run_pkgconfig_absent_scenario (scenario 8) "
                "proves is correct."
            ),
        )
        outcome, anchor = "absent", "was written to"
    elif "CONVERSATION could not be verified on this Windows machine" in normalized:
        assert_windows_degraded_conversation_is_honest(output, on_fail_prefix)
        outcome, anchor = "degraded", "failed against the file just installed at"
    else:
        must_contain(
            output,
            "post-install pkg-config validation passed",
            on_fail=(
                f"{on_fail_prefix}, but never printed the validator's own success "
                f"message, even though '{tool}' is on PATH (find_program() should have "
                "taken the SUCCESS branch, or - on Windows only - the declared-downgrade "
                "conversation-unverifiable WARNING branch)."
            ),
        )
        outcome, anchor = "passed", "glintfx.pc at"

    if pc_file is not None:
        # ASSERT-SEP (see to_posix_path()'s own header): pc_file is built
        # by THIS script, with os.path.join()/os.walk() - backslash-
        # separated on Windows - while every message the validator itself
        # prints names the same location with CMake's own forward-slash
        # convention. Comparing the raw, unconverted value is exactly
        # PKG-WIN-SCOPE round 8's own false reprovation of a genuinely
        # correct Windows install.
        pc_file_posix = to_posix_path(pc_file)
        must_contain_in_order(
            output,
            anchor,
            pc_file_posix,
            on_fail=(
                f"{on_fail_prefix} (outcome={outcome}) did not name the expected "
                f"resolved path ({pc_file_posix}) right after its own '{anchor}' phrase - "
                "a path appearing elsewhere in the install log (for instance CMake's own "
                "'-- Installing: ...' line) would not prove the VALIDATOR's own message "
                "computed it correctly."
            ),
        )

    return outcome


def run_default_layout_scenario(build_dir, prefix):
    output = run_expect_success(
        ["cmake", "--install", build_dir, "--prefix", prefix],
        "default-layout install unexpectedly FAILED:",
    )
    # Counts which of the THREE outcomes was taken (GODS_LAWS.md GL-40:
    # never accept more than one message in silence, as that would turn
    # this into a check that cannot fail) - see
    # assert_real_install_validated()'s own header for the real CI run
    # (VERMELHO 3) that found this scenario alone knew only TWO of the
    # three outcomes a real, unforced install can honestly report.
    outcome = assert_real_install_validated(
        output, on_fail_prefix="default-layout install succeeded"
    )
    find_pc_file_under(prefix)
    descriptions = {
        "passed": (
            "pkg-config/pkgconf is on PATH, the install(CODE) validator ran and reported "
            "success against a genuinely correct install."
        ),
        "absent": (
            "neither pkg-config nor pkgconf is on PATH, so the install(CODE) validator "
            "correctly degraded to its tool-absent WARNING branch (still exit 0) instead "
            "of claiming a binary confirmation it could not perform."
        ),
        "degraded": (
            "pkg-config is on PATH, but the '--exists' CONVERSATION itself could not be "
            "verified on this (Windows) machine - the install(CODE) validator correctly "
            "degraded to its conversation-unverifiable WARNING branch (still exit 0) "
            "instead of claiming a binary confirmation it could not perform, and its own "
            "content check had already confirmed the install for real."
        ),
    }
    print(f"ok: default-layout scenario - outcome={outcome}: {descriptions[outcome]}")


# GL-CODEGEN-HOST-TOOL H-5: the Qt 6 QT_HOST_PATH defect that
# check_gl_codegen_host_leak.py names in its own header.
def assert_no_host_tool_leak(prefix):
    if not check_gl_codegen_host_leak.check_gl_codegen_host_leak(prefix):
        fail("variavel de ferramenta HOST do GL-CODEGEN-HOST-TOOL vazou para o instalado (ver acima)")


# --- scenario 2 --------------------------------------------------------


def run_destdir_scenario(glintfx_src, cxx, build_dir, scratch):
    reconfigure_glintfx(glintfx_src, build_dir, cxx, "/usr", "OFF")
    build_glintfx(build_dir)

    destdir = os.path.join(scratch, "buildroot")
    env = dict(os.environ, DESTDIR=destdir)
    output = run_expect_success(
        ["cmake", "--install", build_dir], "DESTDIR install unexpectedly FAILED:", env=env
    )

    pc_file = find_pc_file_under(destdir)
    outcome = assert_real_install_validated(
        output, on_fail_prefix="DESTDIR install succeeded", pc_file=pc_file
    )
    print(
        f"ok: DESTDIR scenario (outcome={outcome}) - the validator resolved the STAGED, "
        f"DESTDIR-aware physical location ({pc_file}) and reported it, honestly, in its "
        "own message."
    )


# --- scenario 3 --------------------------------------------------------


def run_configure_time_hatch_scenario(glintfx_src, cxx, build_dir, prefix):
    configure_output = reconfigure_glintfx(glintfx_src, build_dir, cxx, "/usr/local", "ON")
    must_contain(
        configure_output,
        "post-install pkg-config validation disabled at configure time",
        on_fail=(
            "configuring with -DGLINTFX_SKIP_PKGCONFIG_VALIDATION=ON did not print the "
            "expected configure-time disable message."
        ),
    )

    build_glintfx(build_dir)
    install_output = run_expect_success(
        ["cmake", "--install", build_dir, "--prefix", prefix],
        "install with the configure-time hatch set unexpectedly FAILED:",
    )

    must_not_contain(
        install_output,
        "pkg-config validation",
        on_fail=(
            "install with -DGLINTFX_SKIP_PKGCONFIG_VALIDATION=ON at configure time still "
            "printed a pkg-config-validation message during INSTALL - the step should "
            "never have been registered at all."
        ),
    )
    find_pc_file_under(prefix)
    print(
        "ok: configure-time escape hatch - glintfx.pc still installs correctly, and the "
        "validation install(CODE) step is never registered."
    )


# --- scenario 4 --------------------------------------------------------


def run_install_time_hatch_scenario(glintfx_src, cxx, build_dir, prefix):
    reconfigure_glintfx(glintfx_src, build_dir, cxx, "/usr/local", "OFF")
    build_glintfx(build_dir)

    env = dict(os.environ, GLINTFX_SKIP_PKGCONFIG_VALIDATION="1")
    output = run_expect_success(
        ["cmake", "--install", build_dir, "--prefix", prefix],
        "install with GLINTFX_SKIP_PKGCONFIG_VALIDATION=1 in the environment unexpectedly FAILED:",
        env=env,
    )

    must_contain(
        output,
        "post-install pkg-config validation skipped",
        on_fail=(
            "install with GLINTFX_SKIP_PKGCONFIG_VALIDATION=1 did not print the expected "
            "install-time skip message."
        ),
    )
    must_not_contain(
        output,
        "post-install pkg-config validation passed",
        on_fail=(
            "install with the install-time hatch set still printed the validator's SUCCESS "
            "message - it ran the real checks instead of skipping them."
        ),
    )
    find_pc_file_under(prefix)
    print(
        "ok: install-time escape hatch - a build configured WITHOUT the configure-time "
        "hatch still skips validation when GLINTFX_SKIP_PKGCONFIG_VALIDATION=1 is set in "
        "the install environment."
    )


# --- scenario 5 --------------------------------------------------------


def run_broken_library_scenario(glintfx_src, cxx, build_dir, prefix):
    reconfigure_glintfx(glintfx_src, build_dir, cxx, "/usr/local", "OFF")
    build_glintfx(build_dir)
    run_expect_success(
        ["cmake", "--install", build_dir, "--prefix", prefix],
        "broken-library scenario's own precondition install unexpectedly FAILED:",
    )

    validator_script = find_generated_validator_script(build_dir)
    removed = remove_library_artifacts(prefix)
    if not removed:
        fail(
            f"broken-library scenario: no library artifact found under {prefix} matching "
            f"any of {LIBRARY_ARTIFACT_PATTERNS} - cannot set up the precondition"
        )

    output = run_expect_failure(
        ["cmake", f"-DCMAKE_INSTALL_PREFIX={prefix}", "-P", validator_script],
        "re-running the validator against a real install with its library artifact "
        "REMOVED unexpectedly SUCCEEDED - it did not catch the broken install.",
    )

    must_contain_in_order(
        output,
        "libglintfx.so",
        "libglintfx.a",
        "is not there",
        on_fail=(
            "the broken-library RED did not name the missing artifact by its own promise "
            "('libglintfx.so*/libglintfx.a ... is not there')."
        ),
    )
    must_contain(
        output,
        "GLINTFX_SKIP_PKGCONFIG_VALIDATION=1",
        on_fail=(
            "the broken-library RED message did not mention the escape hatch "
            "(GLINTFX_SKIP_PKGCONFIG_VALIDATION=1) - a real packager hitting this needs to "
            "know how to skip it without reading this repository."
        ),
    )
    print(
        "ok: broken-library RED - the validator, re-run directly against a real install "
        f"with its library artifact deleted ({removed}), fails with a self-sufficient "
        "diagnostic naming the missing artifact and the escape hatch."
    )


def floor_fixture_pc_text(fixture_prefix, real_libdir):
    """Text of the scenario-7 glintfx.pc. pkg-config reads it as text, so the
    prefix= value must use forward slashes the way CMake writes them; on
    Windows os.path.join() would leave a backslash there and the validator
    refuses it before the GL-40 floor under test is reached."""
    prefix_text = fixture_prefix.replace("\\", "/")
    return (
        "prefix=" + prefix_text + "\n"
        "libdir=${prefix}/" + real_libdir + "\n"
        "includedir=${prefix}/include\n"
        "\n"
        "Name: glintfx\n"
        "Description: check_pkgconfig_validate.py GL-40 floor fixture - correct variables, blank flag lines\n"
        "Version: 0.1.0.0\n"
        "Libs:\n"
        "Cflags:\n"
    )


# --- scenario 7 --------------------------------------------------------


def run_empty_flags_floor_scenario(build_dir, scratch, real_libdir):
    validator_script = find_generated_validator_script(build_dir)

    fixture_prefix = os.path.join(scratch, "prefix-floor-fixture")
    libdir_path = os.path.join(fixture_prefix, *real_libdir.split("/"))
    pkgconfig_dir = os.path.join(libdir_path, "pkgconfig")
    os.makedirs(pkgconfig_dir, exist_ok=True)
    os.makedirs(os.path.join(fixture_prefix, "include", "glintfx"), exist_ok=True)
    write_placeholder_library_artifact(libdir_path)

    pc_text = floor_fixture_pc_text(fixture_prefix, real_libdir)
    with open(os.path.join(pkgconfig_dir, "glintfx.pc"), "w", encoding="utf-8") as handle:
        handle.write(pc_text)

    output = run_expect_failure(
        ["cmake", f"-DCMAKE_INSTALL_PREFIX={fixture_prefix}", "-P", validator_script],
        "re-running the validator against a fixture with CORRECT variables but BLANK "
        "Cflags:/Libs: lines unexpectedly SUCCEEDED - the GL-40 floor did not fire.",
    )

    must_contain_in_order(
        output,
        "ZERO -I flags",
        "GODS_LAWS.md GL-40",
        on_fail=(
            "the empty-flags RED did not name the GL-40 floor by its own promise "
            "('ZERO -I flags ... GODS_LAWS.md GL-40')."
        ),
    )
    print(
        "ok: empty-Cflags/Libs floor RED - a fixture with correct includedir/libdir but "
        "blank flag lines is REPROVED, not silently accepted (GODS_LAWS.md GL-40)."
    )


# --- scenario 6 --------------------------------------------------------


def run_missing_pc_file_scenario(glintfx_src, cxx, build_dir, prefix):
    reconfigure_glintfx(glintfx_src, build_dir, cxx, "/usr/local", "OFF")
    build_glintfx(build_dir)
    run_expect_success(
        ["cmake", "--install", build_dir, "--prefix", prefix],
        "missing-pc-file scenario's own precondition install unexpectedly FAILED:",
    )

    validator_script = find_generated_validator_script(build_dir)
    pc_file = find_pc_file_under(prefix)
    os.remove(pc_file)

    output = run_expect_failure(
        ["cmake", f"-DCMAKE_INSTALL_PREFIX={prefix}", "-P", validator_script],
        "re-running the validator against a real install with glintfx.pc itself REMOVED "
        "unexpectedly SUCCEEDED.",
    )

    must_contain(
        output,
        "right after installing it, and it is not there",
        on_fail="the missing-pc-file RED did not use its own promised wording.",
    )
    must_contain(
        output,
        "GLINTFX_SKIP_PKGCONFIG_VALIDATION",
        on_fail="the missing-pc-file RED message did not mention the escape hatch.",
    )
    print(
        "ok: missing-glintfx.pc RED - the validator, re-run against a real install with "
        "glintfx.pc itself deleted, fails with a self-sufficient diagnostic."
    )


# --- scenario 8 --------------------------------------------------------


def run_pkgconfig_absent_scenario(build_dir, scratch, intact_prefix):
    validator_script = find_generated_validator_script(build_dir)
    empty_root = os.path.join(scratch, "empty-find-root")
    os.makedirs(empty_root, exist_ok=True)

    output = run_expect_success(
        [
            "cmake",
            f"-DCMAKE_INSTALL_PREFIX={intact_prefix}",
            f"-DCMAKE_FIND_ROOT_PATH={empty_root}",
            "-DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=ONLY",
            "-P", validator_script,
        ],
        "re-running the validator with find_program() sandboxed to an empty root "
        "(simulating a machine with no pkg-config on PATH) unexpectedly FAILED instead "
        "of warning-and-skipping.",
    )

    must_contain(
        output,
        "pkg-config (and pkgconf) not found on PATH",
        on_fail="the pkg-config-absent scenario did not print the expected warning.",
    )
    print(
        "ok: pkg-config-absent scenario - a machine with no pkg-config/pkgconf on PATH "
        "gets a WARNING and a SUCCESSFUL (exit 0) validation step, never a FATAL_ERROR "
        "for a missing tool that is not glintfx's own defect."
    )


# --- scenario 9 --------------------------------------------------------


def run_windows_forced_broken_library_scenario(glintfx_src, cxx, build_dir, prefix):
    reconfigure_glintfx(glintfx_src, build_dir, cxx, "/usr/local", "OFF")
    build_glintfx(build_dir)
    run_expect_success(
        ["cmake", "--install", build_dir, "--prefix", prefix],
        "Windows-forced broken-library scenario's own precondition install unexpectedly FAILED:",
    )

    validator_script = find_generated_validator_script(build_dir)
    removed = remove_library_artifacts(prefix)
    if not removed:
        fail(
            f"Windows-forced broken-library scenario: no library artifact found under "
            f"{prefix} matching any of {LIBRARY_ARTIFACT_PATTERNS} - cannot set up the "
            "precondition"
        )

    output = run_expect_failure(
        ["cmake", f"-DCMAKE_INSTALL_PREFIX={prefix}", "-DWIN32=1", "-P", validator_script],
        "re-running the validator against a real install with its library artifact "
        "REMOVED, with the Windows branch FORCED, unexpectedly SUCCEEDED - the "
        "PKG-WIN-SCOPE regression (a false 'already confirmed genuinely on disk' warning "
        "at exit 0) is back.",
    )

    must_contain_in_order(
        output,
        "libglintfx.so",
        "libglintfx.a",
        "is not there",
        on_fail=(
            "the Windows-forced broken-library RED did not name the missing artifact by "
            "its own promise ('libglintfx.so*/libglintfx.a ... is not there')."
        ),
    )
    must_not_contain(
        output,
        "genuinely on disk",
        on_fail=(
            "the Windows-forced broken-library scenario still printed a claim that the "
            "library artifact is genuinely on disk, after deleting it - this is the exact "
            "false-verification defect PKG-WIN-SCOPE's adversarial review found."
        ),
    )
    print(
        "ok: Windows-forced broken-library RED - forcing the Windows branch no longer "
        "lets a real broken install (library artifact deleted) through with a false "
        "'already confirmed genuinely on disk' warning; it FAILS, closed, naming the "
        "missing artifact, exactly as it already does unforced."
    )


# --- scenario 10 -------------------------------------------------------


def run_windows_forced_healthy_conversation_scenario(build_dir, intact_prefix):
    """PKG-WIN-INTEROP (08/09/2026, measured live on a real Windows 11
    VM AND on the real GHA Windows runners, run 34237420599): -DWIN32=1
    forced against a genuinely intact install used to ALWAYS degrade to
    the WARNING branch, on every host - but that was two independent
    effects accidentally adding up the same way everywhere, not one:

      1. This .cmake.in's own WIN32 branch (further down, "Talking to
         the pkg-config BINARY itself") always converts PKG_CONFIG_PATH
         to a native path list and appends a trailing ';'. On a REAL
         Windows host that IS the native separator, so it stays valid.
         On any OTHER host (this test's own dev/CI machine included) it
         is genuinely destructive: cmake_path()'s own native-format
         conversion is decided by the platform the calling cmake BINARY
         was built for (see this file's "WHY A HAND-WRITTEN
         string(MATCHES ...) TEST" comment, further up), so it stays
         POSIX-styled here, and the unconditional ';' is then read as
         part of the directory NAME (this platform's PKG_CONFIG_PATH
         separator is ':', not ';') - measured, live, on this machine:
         "PKG_CONFIG_PATH=<real dir>;" resolves to one nonexistent
         directory ending in a literal semicolon, and the conversation
         genuinely fails.
      2. find_program()'s own NAMES order - this fatia's actual fix -
         only changes which BINARY answers the conversation, and that
         only matters where a ".bat"-suffixed candidate can exist on
         disk to be found ahead of the bare, unlaunchable script: a
         REAL Windows host.

    Effect 1 already forces a real failure on every non-Windows host
    regardless of effect 2 - confirmed empirically by sabotaging
    find_program()'s NAMES order in a copy of this .cmake.in OUTSIDE the
    tree (GODS_LAWS.md L-27) and observing NO CHANGE in this scenario's
    own outcome here. Effect 2's fix can only ever change the outcome
    where effect 1 does not already mask it - a REAL Windows host, which
    is why this scenario measures the REAL host (os.name == "nt",
    GODS_LAWS.md L-44: not assumed) and asserts two DIFFERENT things,
    instead of reusing assert_real_install_validated()'s generic
    three-way measure alone: that helper accepts "degraded" as
    legitimate everywhere, which would leave this scenario unable to
    ever fail again if find_program()'s own fix regressed on a real
    Windows runner (GODS_LAWS.md GL-40).
    """
    validator_script = find_generated_validator_script(build_dir)
    pc_file = find_pc_file_under(intact_prefix)

    # PKG-WIN-VALIDATE-FATAL (decisao do lider, 09/09/2026) changes what
    # the NON-Windows half of this scenario must expect: effect 1 above
    # (PKG_CONFIG_PATH corrupted by this file's own native-path-list
    # conversion, on a host where ';' is NOT the real separator) makes a
    # REAL, genuinely-present pkg-config binary genuinely LAUNCH and
    # genuinely FAIL (MEASURED live on this machine: a real pkg-config
    # queried against a corrupted PKG_CONFIG_PATH exits with a plain
    # NUMERIC 1, "package not found" - never a launch failure) - exactly
    # the "found, launched, numeric, nonzero" shape
    # glintfx_validate_installed_pkgconfig() now (this fatia) treats as
    # a real, reproducible defect, FATAL_ERROR, on every platform this
    # WIN32 branch runs on. This was ALWAYS true of what effect 1
    # produces; only the CONSEQUENCE changed (WARNING before this fatia,
    # FATAL_ERROR after it) - so the outcome this half of the scenario
    # proves changes too, and the call below can no longer assume
    # success (`run_expect_success`) unconditionally the way it did
    # before this fatia, since the non-Windows branch now genuinely
    # exits nonzero.
    rc, output = run(["cmake", f"-DCMAKE_INSTALL_PREFIX={intact_prefix}", "-DWIN32=1", "-P", validator_script])

    if os.name == "nt":
        if rc != 0:
            fail(
                "re-running the validator against a genuinely intact install, with the "
                f"Windows branch forced, unexpectedly FAILED (rc={rc}) on a REAL Windows "
                f"host - it should have PASSED.\n{output}"
            )
        # A REAL Windows host: -DWIN32=1 is redundant (WIN32 is already
        # TRUE here), effect 1 above does not corrupt anything (its own
        # native-path-list conversion IS this platform's real format),
        # and PKG-WIN-INTEROP's fix means find_program() now hands the
        # conversation a genuinely working "pkg-config.bat"/
        # "pkgconf.bat" - the SAME "passed" outcome the unforced
        # default-layout scenario (1) already proves correct on this
        # exact machine. Accepting "degraded" here too would make this
        # scenario unable to ever fail again on a real regression.
        outcome = assert_real_install_validated(
            output,
            on_fail_prefix="Windows-forced healthy-content install succeeded",
            pc_file=pc_file,
        )
        if outcome != "passed":
            fail(
                "Windows-forced healthy-content scenario ran on a REAL Windows host "
                f"(os.name == 'nt') and reported outcome={outcome!r}, not 'passed' - "
                "PKG-WIN-INTEROP's find_program() fix (preferring pkg-config.bat/"
                "pkgconf.bat over the bare, unlaunchable script) should make a genuinely "
                "intact install's binary conversation succeed for real on this machine; "
                "a 'degraded' or 'absent' outcome here means that fix regressed, or this "
                "machine's own pkg-config is genuinely broken or missing."
            )
        print(
            "ok: Windows-forced healthy-content PASSED (real Windows host) - "
            "PKG-WIN-INTEROP's find_program() fix hands the conversation a genuinely "
            "working pkg-config binary, and it resolves glintfx.pc for real, exactly "
            "like the unforced default-layout scenario already proves on this machine."
        )
        return

    # Any OTHER host: forcing WIN32=1 is a deliberate SIMULATION, and
    # effect 1 above (the trailing ';' this .cmake.in's own WIN32
    # branch always appends) corrupts PKG_CONFIG_PATH on this platform
    # regardless of which binary find_program() picked - a REAL
    # pkg-config binary GENUINELY launches against that corrupted value
    # and GENUINELY fails (numeric, nonzero) - PKG-WIN-VALIDATE-FATAL
    # (see this function's own docstring update, above) means this is
    # now the SAME "found, launched, rejects glintfx.pc" shape
    # run_windows_forced_broken_conversation_scenario (scenario 19)
    # exercises with a synthetic binary - FATAL_ERROR, closed, with the
    # full diagnosis atom, never a silent or downgraded warning.
    if rc == 0:
        fail(
            "re-running the validator against a genuinely intact install, with the "
            "Windows branch forced, unexpectedly SUCCEEDED on this non-Windows host - "
            "PKG-WIN-VALIDATE-FATAL requires the corrupted-PKG_CONFIG_PATH conversation "
            "(a REAL pkg-config binary genuinely launched and genuinely rejecting the "
            f"install) to FAIL CLOSED now, not degrade to a warning.\n{output}"
        )
    must_contain_in_order(
        output,
        "post-install pkg-config content check",
        "pkg-config CONVERSATION diagnosis",
        "binary path:",
        "exit result: 1",
        "'pkg-config --exists glintfx' failed against",
        "genuine defect",
        on_fail=(
            "the Windows-forced healthy-content FATAL (non-Windows host) did not print, "
            "IN ORDER, its own content-check STATUS line, the full diagnosis atom, and "
            "the FATAL_ERROR message itself."
        ),
    )
    print(
        "ok: Windows-forced healthy-content FATAL (non-Windows host, PKG-WIN-VALIDATE-"
        "FATAL) - with genuinely correct content on disk, forcing the WIN32 branch's own "
        "native-path-list conversion still corrupts PKG_CONFIG_PATH on this platform, "
        "making a REAL pkg-config binary genuinely launch and genuinely reject the "
        "install - which this fatia now fails closed, with a full diagnosis, instead of "
        "degrading to a warning."
    )


# --- scenario 11 -------------------------------------------------------


def run_headers_missing_scenario(glintfx_src, cxx, build_dir, prefix):
    reconfigure_glintfx(glintfx_src, build_dir, cxx, "/usr/local", "OFF")
    build_glintfx(build_dir)
    run_expect_success(
        ["cmake", "--install", build_dir, "--prefix", prefix],
        "headers-missing scenario's own precondition install unexpectedly FAILED:",
    )

    validator_script = find_generated_validator_script(build_dir)
    headers_dir = find_headers_dir(prefix)
    if headers_dir is None:
        fail(
            f"no installed 'include/.../glintfx' header directory found anywhere under "
            f"{prefix} - cannot set up the headers-missing scenario"
        )
    shutil.rmtree(headers_dir)

    for forced_win32 in ((), ("-DWIN32=1",)):
        cmd = ["cmake", f"-DCMAKE_INSTALL_PREFIX={prefix}", *forced_win32, "-P", validator_script]
        output = run_expect_failure(
            cmd,
            "re-running the validator against a real install with its ENTIRE header "
            f"directory REMOVED (forced_win32={forced_win32!r}) unexpectedly SUCCEEDED.",
        )
        must_contain_in_order(
            output,
            "has no 'glintfx/' subdirectory",
            "installed public headers are not there",
            on_fail=(
                f"the headers-missing RED (forced_win32={forced_win32!r}) did not name the "
                "missing headers by its own promise."
            ),
        )
    print(
        "ok: headers-missing RED, on both a real Unix run and a Windows-forced run - the "
        "includedir branch of the native content check fires for a genuinely empty header "
        "directory, unconditionally on every platform."
    )


# --- scenario 12 -------------------------------------------------------


def run_relative_libdir_cwd_attack_scenario(glintfx_src, cxx, build_dir, prefix, scratch):
    reconfigure_glintfx(glintfx_src, build_dir, cxx, "/usr/local", "OFF")
    build_glintfx(build_dir)
    run_expect_success(
        ["cmake", "--install", build_dir, "--prefix", prefix],
        "relative-libdir CWD-attack scenario's own precondition install unexpectedly FAILED:",
    )

    validator_script = find_generated_validator_script(build_dir)

    removed = remove_library_artifacts(prefix)
    if not removed:
        fail(
            f"relative-libdir CWD-attack scenario: no library artifact found under "
            f"{prefix} matching any of {LIBRARY_ARTIFACT_PATTERNS} - cannot set up the "
            "precondition"
        )

    pc_file = find_pc_file_under(prefix)
    decoy_subdir_name = "decoy-relative-libdir"
    rewrite_libdir_line(pc_file, decoy_subdir_name)

    attacker_dir = os.path.join(scratch, "attacker-cwd")
    decoy_dir = os.path.join(attacker_dir, decoy_subdir_name)
    write_placeholder_library_artifact(decoy_dir)

    output = run_expect_failure(
        ["cmake", f"-DCMAKE_INSTALL_PREFIX={prefix}", "-P", validator_script],
        "re-running the validator, from inside an attacker-controlled CWD containing a "
        "decoy library, against a real install with its OWN library artifact REMOVED and "
        "glintfx.pc's libdir rewritten to a bare relative value, unexpectedly SUCCEEDED - "
        "the PKG-WIN-SCOPE round 5 regression (a relative path resolving against the "
        "CALLER's CWD instead of glintfx.pc's own directory) is back.",
        cwd=attacker_dir,
    )

    must_contain_in_order(
        output,
        f"pkgconfig/{decoy_subdir_name}",
        "does not exist on disk",
        on_fail=(
            "the relative-libdir CWD-attack RED did not name a path anchored under "
            f"glintfx.pc's own directory ('.../pkgconfig/{decoy_subdir_name}')."
        ),
    )
    must_not_contain(
        output,
        attacker_dir,
        on_fail=(
            f"the relative-libdir CWD-attack RED message named the ATTACKER directory "
            f"({attacker_dir}) - the relative value is still resolving against the "
            "caller's CWD instead of glintfx.pc's own directory, the exact regression "
            "this scenario exists to catch."
        ),
    )
    print(
        "ok: relative-libdir CWD-attack RED - a real install with its library artifact "
        "removed and glintfx.pc's libdir rewritten to a bare relative value REFUSES even "
        "when invoked from an attacker-controlled working directory holding a decoy "
        "library under the same relative name; the resolved path is anchored under "
        "glintfx.pc's own directory, never the caller's CWD."
    )


# --- scenario 13 -------------------------------------------------------
#
# VERMELHO 4 (05/09/2026, run 33947167061, job "Windows (primario) -
# estatico"): this scenario's OWN cross-check against a real pkg-config/
# pkgconf binary raised an unhandled FileNotFoundError ([WinError 2])
# instead of running or declaring absence - hiding every scenario after
# it (14 through 18 never ran on Windows because of it, real_main()
# runs them all in one sequential process and an uncaught exception
# aborts the file). shutil.which() FOUND the tool (this file's own
# header already names it, VERMELHO 3 above: GitHub Actions'
# windows-latest runner ships ONLY Strawberry Perl's Pure-Perl
# "pkg-config.bat"), but the old code threw shutil.which()'s own
# resolved path away and handed subprocess.run() the bare CANDIDATE
# NAME instead ("pkgconf"/"pkg-config" - no directory, no extension).
#
# THE ROOT CAUSE, researched (GODS_LAWS.md L-22) rather than guessed:
# Win32's CreateProcess() - what subprocess.run(shell=False) calls on
# Windows - auto-appends ONLY ".exe" to an extension-less command name
# before its own PATH search (Microsoft Learn, CreateProcessW,
# lpCommandLine: "If the file name does not contain an extension, .exe
# is appended"; the search sequence it then walks is documented right
# after that sentence). It never tries ".bat"/".cmd"/any other PATHEXT
# entry. shutil.which(), by contrast, walks the FULL PATHEXT list (its
# own stdlib docs) - exactly why it found "pkg-config.bat" while a bare
# "pkg-config" handed to subprocess made CreateProcess look for a
# nonexistent "pkg-config.exe" and fail with "the system cannot find
# the file specified". The Python docs name this precise fix themselves
# (subprocess, "Popen Constructor"): "For maximum reliability, use a
# fully qualified path for the executable. To search for an unqualified
# name on PATH, use shutil.which()."
#
# A resolved ".bat"/".cmd" path is not enough by itself, though:
# CreateProcess cannot load a batch file directly - it is not a PE
# image - Microsoft's own CreateProcess docs say so under
# lpApplicationName ("To run a batch file, you must start the command
# interpreter; set lpApplicationName to cmd.exe..."), confirmed by the
# well-documented "OSError: [WinError 193] %1 is not a valid Win32
# application" a bare subprocess.run() call on a .bat produces. It
# still needs dispatching through "cmd /c", passed as its OWN argv
# entries (never one shell=True string) so subprocess's own
# per-argument quoting keeps protecting a prefix path that contains a
# space - resolve_real_pkgconfig_tool() and dispatch_argv_for_tool()
# below are that fix, kept as two small, independently-testable
# functions (GODS_LAWS.md GL-17).
def resolve_real_pkgconfig_tool(candidates=("pkgconf", "pkg-config"), which_path=None):
    """Finds a real pkg-config-compatible tool on PATH, returning
    (display_name, resolved_full_path) for the first candidate
    shutil.which() actually finds, or (None, None) if neither is
    present. Callers must hand `resolved_full_path` - never
    `display_name` - to subprocess: see this block's own VERMELHO 4
    header for why the bare name is not reliably invocable.
    `which_path` overrides the PATH shutil.which() searches - used only
    by this file's own selftest below, never by real_main().
    """
    for candidate in candidates:
        resolved = shutil.which(candidate, path=which_path)
        if resolved:
            return candidate, resolved
    return None, None


_FORCE_WINDOWS_BATCH_DISPATCH_ENV = "GLINTFX_PKGVALIDATE_FORCE_WINDOWS_BATCH_DISPATCH"


def running_as_windows_for_pkgconfig_dispatch(force_windows_batch_dispatch=False):
    """True when a resolved real-tool path needs Windows' batch-dispatch
    treatment: real Windows (os.name == "nt"), or the
    GLINTFX_PKGVALIDATE_FORCE_WINDOWS_BATCH_DISPATCH=1 escape hatch this
    fatia adds so the exact same declare-and-derive code path Windows CI
    exercises can be proven, and shown, GREEN on Linux too (GODS_LAWS.md
    GL-40: a mechanism that only ever ran on the one platform that never
    triggers it is not a proven mechanism) - the same convention
    check_spdx.py's own GLINTFX_SPDX_SELFTEST_FORCE_WINDOWS_HOSTILE_SKIP,
    check_public_name_collision.py's own
    GLINTFX_PNC_FORCE_GCC_FRONTEND_UNAVAILABLE, and check_dep_zero.py's
    own GLINTFX_DEPZERO_SELFTEST_FORCE_WINDOWS_NEEDED_SKIP already
    established. This variable never reaches real_main()'s actual
    scenarios - it only selects a branch inside this file's own
    selftest fixture, exactly like its three precedents.
    """
    if force_windows_batch_dispatch:
        return True
    return os.name == "nt"


def _force_windows_batch_dispatch():
    return os.environ.get(_FORCE_WINDOWS_BATCH_DISPATCH_ENV) == "1"


def dispatch_argv_for_tool(resolved_path, args, force_windows_batch_dispatch=False):
    """Builds the actual argv to run `resolved_path` (already the FULL
    path resolve_real_pkgconfig_tool() found) with `args`. On Windows -
    real or forced via `force_windows_batch_dispatch`/the env-var escape
    hatch above - a ".bat"/".cmd" resolved path is dispatched through
    "cmd /c"; every other case (a real ".exe", any other extension, or
    not Windows-shaped at all) runs the resolved path unchanged. "cmd",
    "/c", the path and each argument stay DISCRETE argv entries - never
    joined into one string - so this is NOT shell=True and none of its
    argument-quoting hazards apply.
    """
    if (
        running_as_windows_for_pkgconfig_dispatch(force_windows_batch_dispatch)
        and resolved_path.lower().endswith((".bat", ".cmd"))
    ):
        return ["cmd", "/c", resolved_path, *args]
    return [resolved_path, *args]


def run_real_pkgconfig_syntax_variants_scenario(build_dir, scratch, real_libdir):
    validator_script = find_generated_validator_script(build_dir)

    fixture_prefix = os.path.join(scratch, "prefix-syntax-variants-fixture")
    libdir_path = os.path.join(fixture_prefix, *real_libdir.split("/"))
    pkgconfig_dir = os.path.join(libdir_path, "pkgconfig")
    os.makedirs(pkgconfig_dir, exist_ok=True)
    os.makedirs(os.path.join(fixture_prefix, "include", "glintfx"), exist_ok=True)
    write_placeholder_library_artifact(libdir_path)

    pc_text = (
        "prefix=${pcfiledir}/../..\n"
        "exec_prefix = ${prefix}   # whitespace around \"=\" AND a trailing comment, both on this one line\n"
        "includedir=${prefix}/include\n"
        "libdir=${exec_prefix}/" + real_libdir + "\n"
        "\n"
        "Name: glintfx\n"
        "Description: check_pkgconfig_validate.py syntax-variants fixture - whitespace around \"=\" and a trailing comment\n"
        "Version: 0.1.0.0\n"
        "Cflags: -I${includedir}\n"
        "Libs: -L${libdir} -lglintfx\n"
    )
    with open(os.path.join(pkgconfig_dir, "glintfx.pc"), "w", encoding="utf-8") as handle:
        handle.write(pc_text)

    output = run_expect_success(
        ["cmake", f"-DCMAKE_INSTALL_PREFIX={fixture_prefix}", "-P", validator_script],
        "re-running the validator against a fixture using real pkg-config's own "
        "whitespace/comment syntax unexpectedly FAILED - this is the exact 'rejects a "
        "genuinely good install' defect class PKG-WIN-SCOPE's round 5 review found.",
    )
    outcome = assert_real_install_validated(
        output,
        on_fail_prefix="the syntax-variants fixture installed cleanly",
    )

    real_tool_name, real_tool_path = resolve_real_pkgconfig_tool()

    if real_tool_path is not None:
        env = dict(os.environ, PKG_CONFIG_PATH=pkgconfig_dir)
        real_cmd = dispatch_argv_for_tool(
            real_tool_path, ["--print-errors", "--cflags", "--libs", "glintfx"]
        )
        try:
            real_output = run_expect_success(
                real_cmd,
                f"a REAL {real_tool_name} on this machine's PATH rejected the same syntax-variants "
                "fixture this validator just accepted - the fixture is not actually "
                "'genuinely good' by an independent implementation.",
                env=env,
            )
        except OSError as exc:
            # VERMELHO 4 (this file's own header above): shutil.which()
            # finding a tool does not guarantee it is actually
            # invocable through this dispatch on this machine - an
            # OSError here (FileNotFoundError included) is a
            # legitimate, DECLARED absence (GODS_LAWS.md GL-27), never
            # an unhandled crash that would hide every later scenario
            # behind it the way it did in run 33947167061.
            print(
                f"ok: real pkg-config syntax variants (outcome={outcome}; whitespace around "
                f"'=', trailing comment) - accepted by this validator; a real {real_tool_name} "
                f"was found on PATH by shutil.which() at {real_tool_path}, but is not "
                f"actually invocable here ({exc}) - declared, not exercised, GODS_LAWS.md "
                "GL-27 (this validator's own outcome above is unaffected; only the "
                "independent cross-check is skipped)."
            )
        else:
            must_contain(
                real_output,
                "-lglintfx",
                on_fail=f"a real {real_tool_name} run against the syntax-variants fixture did not emit the expected -lglintfx.",
            )
            print(
                f"ok: real pkg-config syntax variants (outcome={outcome}; whitespace around "
                f"'=', trailing comment) - accepted by BOTH this validator and a real "
                f"{real_tool_name} on this machine's PATH, cross-checked against the same fixture."
            )
    else:
        print(
            f"ok: real pkg-config syntax variants (outcome={outcome}; whitespace around "
            "'=', trailing comment) - accepted by this validator; no real "
            "pkg-config/pkgconf on PATH to additionally cross-check against (declared, "
            "GODS_LAWS.md GL-27)."
        )


# --- scenario 15 -------------------------------------------------------


def run_relative_prefix_ordinary_dispatch_scenario(build_dir, dispatch_dir, real_libdir):
    os.makedirs(dispatch_dir, exist_ok=True)
    output = run_expect_success(
        ["cmake", "--install", build_dir, "--prefix", "./stage"],
        "an ORDINARY relative --prefix install ('cmake --install <build> --prefix "
        f"./stage', dispatched from {dispatch_dir}, nothing adversarial) unexpectedly "
        "FAILED - this is the PKG-WIN-SCOPE round 6 regression (CMAKE_INSTALL_PREFIX "
        "read raw, never forced absolute before being appended to, doubling the shared "
        "prefix/libdir/pkgconfig segment into every resolved path).",
        cwd=dispatch_dir,
    )

    expected_pc_file = os.path.join(dispatch_dir, "stage", *real_libdir.split("/"), "pkgconfig", "glintfx.pc")
    outcome = assert_real_install_validated(
        output,
        on_fail_prefix="the relative-prefix ordinary-dispatch install succeeded",
        pc_file=expected_pc_file,
    )
    if not os.path.isfile(expected_pc_file):
        fail(
            f"expected glintfx.pc at {expected_pc_file} after a relative --prefix install, "
            "and it is not there on disk, despite the validator reporting a healthy outcome."
        )
    print(
        f"ok: relative --prefix, ordinary dispatch (outcome={outcome}) - a plain 'cmake "
        "--install <build> --prefix ./stage' install passes, naming the "
        "correctly-resolved, single-occurrence staged glintfx.pc path, with no doubled "
        "prefix/libdir/pkgconfig segment anywhere."
    )


# --- scenario 14 -------------------------------------------------------


def run_duplicate_variable_rejected_scenario(build_dir, scratch, real_libdir):
    # The second definition carries blanks BEFORE its name - the spelling
    # CMake 4.5.0 still let through, silently, after CMAKE45-PC (first
    # adversarial review, finding 4, its fixture h5). A duplicate is a
    # duplicate of the NAME, whatever the spelling of the line.
    fixture_prefix = write_pc_fixture(
        scratch,
        "duplicate-variable",
        real_libdir,
        "prefix=${pcfiledir}/../..\n"
        "exec_prefix=${prefix}\n"
        "includedir=${prefix}/include\n"
        "libdir=${exec_prefix}/" + real_libdir + "-does-not-exist-yet\n"
        "  libdir=${exec_prefix}/" + real_libdir + "\n"
        "\n"
        "Name: glintfx\n"
        "Description: check_pkgconfig_validate.py duplicate-variable-rejected fixture\n"
        "Version: 0.1.0.0\n"
        "Cflags: -I${includedir}\n"
        "Libs: -L${libdir} -lglintfx\n",
    )
    expect_refused_by_glintfx(
        build_dir,
        fixture_prefix,
        "glintfx.pc declares the variable 'libdir' more than once",
        "'libdir' defined twice, the second time indented",
    )
    print(
        "ok: duplicate-variable RED - a glintfx.pc defining 'libdir' twice, the second "
        "time indented, is REFUSED by glintfx's own check before CMake's native parser "
        "runs - a deliberate narrowing from real pkgconf's last-definition-wins behavior."
    )


# --- scenario 21 -------------------------------------------------------


def run_duplicate_field_rejected_scenario(build_dir, scratch, real_libdir):
    fixture_prefix = write_pc_fixture(
        scratch,
        "duplicate-field",
        real_libdir,
        "prefix=${pcfiledir}/../..\n"
        "exec_prefix=${prefix}\n"
        "includedir=${prefix}/include\n"
        "libdir=${exec_prefix}/" + real_libdir + "\n"
        "\n"
        "Name: glintfx\n"
        "Description: check_pkgconfig_validate.py duplicate-field-rejected fixture\n"
        "Version: 0.1.0.0\n"
        "Cflags: -I${includedir}\n"
        # A lone CR, not a LF, ends the first Libs: line: pkgconf ends a
        # line there, and CMake's file(READ) keeps it (it strips only the
        # CR of a CRLF pair), so only glintfx's own line-ending
        # normalization lets its repetition check see two lines.
        "Libs: -L${libdir} -lglintfx\r"
        "Libs: -L${libdir} -lglintfx\n",
        newline="",
    )
    expect_refused_by_glintfx(
        build_dir,
        fixture_prefix,
        "glintfx.pc declares the field 'Libs' more than once",
        "the 'Libs' field declared twice",
    )
    print(
        "ok: duplicate-field RED - a glintfx.pc declaring 'Libs' twice is REFUSED by "
        "glintfx's own check before CMake's native parser runs."
    )


# --- scenario 22 -------------------------------------------------------


def run_line_spelling_variants_scenario(build_dir, scratch, real_libdir):
    # CMAKE45-PC-FIX1 (first adversarial review, finding 4 and its twins):
    # spellings real pkg-config and CMake 4.1-4.4 accept and CMake 4.5.0
    # read differently - blanks and tabs BEFORE a name, an indented field,
    # a Libs: line continued with a trailing backslash onto an indented
    # physical line, a comment that itself ends in a backslash (it stops
    # at its own line, as in both CMake readers; pkgconf would let it
    # swallow the next line), and CRLF endings throughout. Only the native
    # content check decides, and the -I/-L count is checked, so a dropped
    # line cannot pass as an empty one.
    fixture_prefix = write_pc_fixture(
        scratch,
        "line-spelling-variants",
        real_libdir,
        "prefix=${pcfiledir}/../..\r\n"
        "exec_prefix=${prefix}   # this comment ends in a backslash \\\r\n"
        "  includedir = ${prefix}/include   # indented, blanks around \"=\", a comment\r\n"
        "\tlibdir\t=\t${exec_prefix}/" + real_libdir + "\r\n"
        "\r\n"
        "Name: glintfx\r\n"
        "Description: check_pkgconfig_validate.py line-spelling-variants fixture\r\n"
        "Version: 0.1.0.0\r\n"
        "  Cflags: -I${includedir}\r\n"
        "Libs: -L${libdir} \\\r\n"
        "    -lglintfx\r\n",
        newline="",
    )
    output = run_validator_content_check_only(
        build_dir,
        scratch,
        fixture_prefix,
        "re-running the validator against a fixture with indented declarations, a "
        "continued Libs: line and CRLF endings - forms real pkg-config and CMake 4.1-4.4 "
        "accept - unexpectedly FAILED (CMAKE45-PC-FIX1).",
    )
    must_contain(
        output,
        "1 -I flag(s) and 1 -L flag(s) all resolve to real, populated directories",
        on_fail="the line-spelling-variants fixture did not resolve exactly one -I and one -L flag.",
    )
    print(
        "ok: line-spelling variants - indented declarations, an indented field, a Libs: "
        "line continued with a backslash and CRLF endings resolve to the real header tree "
        "and library, by the native content check alone."
    )


# --- scenario 23 -------------------------------------------------------


def run_escaped_hash_kept_literal_scenario(build_dir, scratch, real_libdir):
    # CMAKE45-PC-FIX1 (first adversarial review, finding 2): an escaped
    # "\#" is a literal "#" for FDO pkg-config, pkgconf and CMake 4.1-4.4,
    # while CMake 4.5.0's reader ends the value there. The library lives
    # ONLY in a directory whose name really holds a "#" and a literal
    # "%23": cut at the "#", the -L flag would name "<prefix>/escaped",
    # which does not exist, and a "%23" taken for an encoded "#" would
    # name another directory that does not exist either.
    fixture_prefix = write_pc_fixture(
        scratch,
        "escaped-hash",
        real_libdir,
        "prefix=${pcfiledir}/../..\n"
        "exec_prefix=${prefix}\n"
        "includedir=${prefix}/include\n"
        "libdir=${exec_prefix}/escaped\\#hash%23-lib\n"
        "\n"
        "Name: glintfx\n"
        "Description: check_pkgconfig_validate.py escaped-hash fixture\n"
        "Version: 0.1.0.0\n"
        "Cflags: -I${includedir}\n"
        "Libs: -L${libdir} -lglintfx\n",
    )
    write_placeholder_library_artifact(os.path.join(fixture_prefix, "escaped#hash%23-lib"))
    output = run_validator_content_check_only(
        build_dir,
        scratch,
        fixture_prefix,
        "re-running the validator against a fixture whose libdir= holds an escaped "
        "'\\#' (a literal '#' for real pkg-config and CMake 4.1-4.4) and a literal "
        "'%23' unexpectedly FAILED (CMAKE45-PC-FIX1).",
    )
    must_contain(
        output,
        "1 -I flag(s) and 1 -L flag(s) all resolve to real, populated directories",
        on_fail="the escaped-hash fixture did not resolve exactly one -I and one -L flag.",
    )
    print(
        "ok: escaped hash - a libdir= holding an escaped '\\#' and a literal '%23' "
        "resolves to the directory whose name really holds both, by the native content "
        "check alone."
    )


# --- scenario 24 -------------------------------------------------------


def run_unrecognized_line_rejected_scenario(build_dir, scratch, real_libdir):
    # CMAKE45-PC-FIX1 (first adversarial review, finding 3): "my-dir" is
    # no variable name for FDO pkg-config, pkgconf or llpkgc (the name
    # stops at the "-"); CMake 4.1-4.4 refuse the file as unparseable,
    # CMake 4.5.0 drops the line silently, real pkgconf ignores it.
    fixture_prefix = write_pc_fixture(
        scratch,
        "unrecognized-line",
        real_libdir,
        "prefix=${pcfiledir}/../..\n"
        "exec_prefix=${prefix}\n"
        "includedir=${prefix}/include\n"
        "libdir=${exec_prefix}/" + real_libdir + "\n"
        "my-dir=/opt/elsewhere\n"
        "\n"
        "Name: glintfx\n"
        "Description: check_pkgconfig_validate.py unrecognized-line-rejected fixture\n"
        "Version: 0.1.0.0\n"
        "Cflags: -I${includedir}\n"
        "Libs: -L${libdir} -lglintfx\n",
    )
    expect_refused_by_glintfx(
        build_dir,
        fixture_prefix,
        "glintfx.pc has a line that is not a declaration, a comment or a blank line",
        "a line that is not a declaration ('my-dir=...')",
    )
    print(
        "ok: unrecognized-line RED - a glintfx.pc line that is not a declaration, a "
        "comment or a blank line is REFUSED by glintfx's own check before CMake's native "
        "parser runs."
    )


# --- scenario 25 -------------------------------------------------------


def run_lone_dollar_rejected_scenario(build_dir, scratch, real_libdir):
    # CMAKE45-PC-FIX1: PACKAGING.md documents that a lone "$" fails the
    # install; CMake 4.1-4.4 refuse it, CMake 4.5.0 keeps it as text.
    fixture_prefix = write_pc_fixture(
        scratch,
        "lone-dollar",
        real_libdir,
        "prefix=${pcfiledir}/../..\n"
        "exec_prefix=${prefix}\n"
        "includedir=${prefix}/include\n"
        "libdir=${exec_prefix}/" + real_libdir + "\n"
        "\n"
        "Name: glintfx\n"
        "Description: costs $5\n"
        "Version: 0.1.0.0\n"
        "Cflags: -I${includedir}\n"
        "Libs: -L${libdir} -lglintfx\n",
    )
    expect_refused_by_glintfx(
        build_dir,
        fixture_prefix,
        "glintfx.pc gives the declaration 'Description' a lone $ that starts no ${...} reference",
        "a lone $ in its Description: field",
    )
    print(
        "ok: lone-dollar RED - a '$' that starts no ${...} reference is REFUSED by "
        "glintfx's own check before CMake's native parser runs."
    )


# --- scenario 26 -------------------------------------------------------


def run_undeclared_reference_rejected_scenario(build_dir, scratch, real_libdir):
    # CMAKE45-PC-FIX1: a variable's "${name}" must name a variable an
    # EARLIER line declares - here libdir= uses exec_prefix, declared one
    # line too late, the shape a packager's reordering produces. CMake
    # 4.1-4.4 refuse the file; CMake 4.5.0 substitutes an empty text.
    fixture_prefix = write_pc_fixture(
        scratch,
        "undeclared-reference",
        real_libdir,
        "prefix=${pcfiledir}/../..\n"
        "includedir=${prefix}/include\n"
        "libdir=${exec_prefix}/" + real_libdir + "\n"
        "exec_prefix=${prefix}\n"
        "\n"
        "Name: glintfx\n"
        "Description: check_pkgconfig_validate.py undeclared-reference-rejected fixture\n"
        "Version: 0.1.0.0\n"
        "Cflags: -I${includedir}\n"
        "Libs: -L${libdir} -lglintfx\n",
    )
    expect_refused_by_glintfx(
        build_dir,
        fixture_prefix,
        "glintfx.pc gives the variable 'libdir' a reference to 'exec_prefix', which no earlier line declares",
        "a variable used one line before it is declared",
    )
    print(
        "ok: undeclared-reference RED - a variable's reference to a variable no earlier "
        "line declares is REFUSED by glintfx's own check before CMake's native parser runs."
    )


def run_sysroot_environment_ignored_scenario(build_dir, scratch, real_libdir):
    # PKG_CONFIG_SYSROOT_DIR makes CMake prepend a root to every -I/-L.
    # This check looks at the files just installed, so it must not read it.
    # "${pc_sysrootdir}" itself stays a name CMake predefines.
    fixture_prefix = write_pc_fixture(
        scratch, "sysroot-environment", real_libdir,
        basic_pc_text(real_libdir, "sysroot-environment", extra_variables="sysroot_note=${pc_sysrootdir}\n"),
    )
    output = run_validator_content_check_only(
        build_dir, scratch, fixture_prefix,
        "a healthy fixture was refused because PKG_CONFIG_SYSROOT_DIR is set in the environment.",
        env=dict(os.environ, PKG_CONFIG_SYSROOT_DIR="/glintfx-no-such-sysroot"),
    )
    must_contain(
        output, "1 -I flag(s) and 1 -L flag(s) all resolve to real, populated directories",
        on_fail="the sysroot-environment fixture did not resolve exactly one -I and one -L flag.",
    )
    print("ok: sysroot environment - PKG_CONFIG_SYSROOT_DIR does not change the content check.")


def run_special_characters_in_pcfiledir_scenario(build_dir, scratch, real_libdir):
    # The directory that replaces "${pcfiledir}" is data, never .pc syntax.
    fixture_prefix = write_pc_fixture(
        scratch, "pcfiledir a#b c$d%23e'f", real_libdir,
        basic_pc_text(real_libdir, "special-characters-in-pcfiledir"),
    )
    output = run_validator_content_check_only(
        build_dir, scratch, fixture_prefix,
        "a healthy install under a directory named with '#', a blank, '$', '%' and a quote was refused.",
    )
    must_contain(
        output, "1 -I flag(s) and 1 -L flag(s) all resolve to real, populated directories",
        on_fail="the special-characters fixture did not resolve exactly one -I and one -L flag.",
    )
    print("ok: special characters in pcfiledir - the install directory is read as data.")


def run_trailing_backslash_rejected_scenario(build_dir, scratch, real_libdir):
    # Real pkgconf drops the whole Libs: field over this; the check used to pass.
    fixture_prefix = write_pc_fixture(
        scratch, "trailing-backslash", real_libdir,
        basic_pc_text(real_libdir, "trailing-backslash", libdir_suffix="\\ # a backslash before the comment"),
    )
    expect_refused_by_glintfx(
        build_dir, fixture_prefix,
        "glintfx.pc ends the value of 'libdir' in a lone backslash",
        "a value that ends in a backslash before its comment",
    )
    print("ok: trailing-backslash RED - a value ending in a lone backslash is REFUSED by glintfx's own check.")


def run_field_repeated_in_another_case_rejected_scenario(build_dir, scratch, real_libdir):
    # Real pkgconf compares field names without case, so it joins these two.
    fixture_prefix = write_pc_fixture(
        scratch, "field-other-case", real_libdir,
        basic_pc_text(real_libdir, "field-other-case", extra_fields="LIBS: -L/glintfx-no-such-directory\n"),
    )
    expect_refused_by_glintfx(
        build_dir, fixture_prefix,
        "glintfx.pc declares the field 'LIBS' more than once",
        "the 'Libs' field repeated as 'LIBS'",
    )
    print("ok: field-other-case RED - 'Libs' repeated as 'LIBS' is REFUSED by glintfx's own check.")


def run_shell_quoting_rejected_scenario(build_dir, scratch, real_libdir):
    # CMake 4.5 and pkgconf split these fields like a shell, CMake 4.1-4.4 by
    # blanks only: the same file would pass on one machine and fail on another.
    cases = (
        ("quoted-libs", {"libs": '-L"${libdir}" -lglintfx'}, "Libs"),
        ("escaped-blank", {"libs": "-L${libdir} -L/opt/a\\ b -lglintfx"}, "Libs"),
        ("quoted-variable", {"extra_variables": "extra='/opt/x'\n"}, "extra"),
    )
    for label, changes, name in cases:
        fixture_prefix = write_pc_fixture(scratch, label, real_libdir, basic_pc_text(real_libdir, label, **changes))
        expect_refused_by_glintfx(
            build_dir, fixture_prefix,
            f"glintfx.pc uses a quote or a backslash in '{name}'",
            f"shell quoting ({label})",
        )
    print(f"ok: shell-quoting RED - {len(cases)} spellings are REFUSED by glintfx's own check.")


# --- scenario 17 -------------------------------------------------------


def run_absolute_libdir_scenario(glintfx_src, cxx, build_dir, scratch):
    absolute_libdir = os.path.join(scratch, "absolute-libdir-target", "lib64")
    absolute_includedir = os.path.join(scratch, "absolute-libdir-target", "include")

    cmd = [
        "cmake", "-S", glintfx_src, "-B", build_dir, "-G", "Ninja",
        "-DCMAKE_BUILD_TYPE=Release",
        f"-DCMAKE_CXX_COMPILER={cxx}",
    ]
    cmd += extra_c_compiler_flags()
    cmd += [
        "-DGLINTFX_BUILD_TESTS=OFF",
        "-DGLINTFX_BUILD_EXAMPLES=OFF",
        "-DCMAKE_INSTALL_PREFIX=/usr/local",
        f"-DCMAKE_INSTALL_LIBDIR={absolute_libdir}",
        f"-DCMAKE_INSTALL_INCLUDEDIR={absolute_includedir}",
        "-DGLINTFX_SKIP_PKGCONFIG_VALIDATION=OFF",
    ]
    run_expect_success(cmd, "absolute-libdir configure unexpectedly FAILED:")
    build_glintfx(build_dir)

    # --prefix to a staging dir, not the cached /usr/local, and not DESTDIR. The license
    # files (CMAKE_INSTALL_DOCDIR, share/doc/glintfx) are a RELATIVE destination, so they
    # resolve against the install prefix; without an override they land in /usr/local.
    # DESTDIR was tried and rejected: the install-time validator checks the absolute -I
    # and -L paths of glintfx.pc against the real disk, so a DESTDIR-only install fails
    # its own validation ("-I ... does not exist on disk"). --prefix does not move the
    # absolute LIBDIR/INCLUDEDIR (GNUInstallDirs semantics), so the files still land at
    # the absolute paths given, which is what this scenario asserts.
    stage_prefix = os.path.join(scratch, "absolute-dirs-stage")
    output = run_expect_success(
        ["cmake", "--install", build_dir, "--prefix", stage_prefix],
        "an absolute CMAKE_INSTALL_LIBDIR/CMAKE_INSTALL_INCLUDEDIR install unexpectedly FAILED.",
    )
    outcome = assert_real_install_validated(
        output, on_fail_prefix="the absolute-libdir install succeeded"
    )

    expected_pc = os.path.join(absolute_libdir, "pkgconfig", "glintfx.pc")
    if not os.path.isfile(expected_pc):
        fail(f"expected glintfx.pc at {expected_pc} after an absolute-libdir install, and it is not there.")
    print(
        f"ok: absolute CMAKE_INSTALL_LIBDIR scenario (outcome={outcome}) - a glintfx.pc "
        "whose 'prefix=' line never references ${pcfiledir} at all still installs and "
        "validates correctly through CMake's native pkg-config parser."
    )


# --- scenario 16 -------------------------------------------------------


def run_destdir_relative_ordinary_dispatch_scenario(build_dir, dispatch_dir, real_libdir):
    os.makedirs(dispatch_dir, exist_ok=True)
    env = dict(os.environ, DESTDIR="relstage")
    output = run_expect_success(
        ["cmake", "--install", build_dir, "--prefix", "/usr/local"],
        f"an ORDINARY relative DESTDIR install ('DESTDIR=relstage cmake --install <build> "
        f"--prefix /usr/local', dispatched from {dispatch_dir}, nothing adversarial) "
        "unexpectedly FAILED - the DESTDIR branch may be reading $ENV{DESTDIR} raw again, "
        "without forcing it absolute first.",
        cwd=dispatch_dir,
        env=env,
    )

    expected_pc_file = os.path.join(
        dispatch_dir, "relstage", "usr", "local", *real_libdir.split("/"), "pkgconfig", "glintfx.pc"
    )
    outcome = assert_real_install_validated(
        output,
        on_fail_prefix="the relative-DESTDIR ordinary-dispatch install succeeded",
        pc_file=expected_pc_file,
    )
    if not os.path.isfile(expected_pc_file):
        fail(
            f"expected glintfx.pc at {expected_pc_file} after a relative-DESTDIR install, "
            "and it is not there on disk, despite the validator reporting a healthy outcome."
        )
    print(
        f"ok: DESTDIR relative, ordinary dispatch (outcome={outcome}) - a plain "
        "'DESTDIR=relstage cmake --install <build> --prefix /usr/local' install passes, "
        "naming the correctly-resolved, single-occurrence staged glintfx.pc path, with no "
        "doubled DESTDIR segment anywhere."
    )


# --- scenario 18 -------------------------------------------------------

# PKG-WIN-SCOPE round 7 (05/09/2026, CI run 33944572704, job "Windows
# (primario)", 3 identical jobs): CMAKE_INSTALL_LIBDIR/pkgconfig for the
# staged (DESTDIR-aware) directory used to concatenate DESTDIR with
# CMAKE_INSTALL_PREFIX after routing the prefix through
# cmake_path(ABSOLUTE_PATH ... BASE_DIRECTORY ...) unconditionally - a
# command whose Windows-only notion of "absolute" requires a root-name
# (drive letter), stricter than CMake's own classic, every-platform
# notion (a leading path separator alone is enough - see this scenario's
# own header, and glintfx_pkgconfig_force_absolute()'s, for the CMake
# documentation citation). A prefix like "/usr" - has a root-directory,
# no root-name - was silently completed by BORROWING base_directory's
# own drive letter, turning "/usr" into "D:/usr"; concatenated as a
# plain string prefix onto a DESTDIR carrying its OWN, different drive
# letter ("C:/Users/.../buildroot"), the result was the impossible
# "C:/Users/.../buildrootD:/usr/lib/pkgconfig" the validator's own
# FATAL_ERROR reported against a genuinely GOOD install.
#
# glintfx_pkgconfig_looks_rooted() (defined in
# cmake/GlintfxPkgConfigValidateInstalled.cmake.in, right above
# glintfx_pkgconfig_force_absolute()) is the fix: a PORTABLE,
# string-only reimplementation of "does this value already look like a
# full path" (leading separator, or drive-letter-plus-separator, or a
# UNC prefix) that classifies "/usr" as already-rooted on EVERY
# platform, never delegating to a native command whose drive-letter
# recognition only exists in a cmake binary actually COMPILED for
# Windows (`#if defined(_WIN32)`, a compile-time switch - MEASURED live
# on this machine: both `if(IS_ABSOLUTE "D:/foo")` and
# `cmake_path(IS_ABSOLUTE "D:/foo")` answer FALSE here, so neither
# native command could ever diverge, or be exercised diverging, on a
# cmake built for Linux, no matter what a script sets `-DWIN32=1` to).
#
# This scenario invokes glintfx_pkgconfig_selftest_looks_rooted()
# (defined in the SAME .cmake.in file, right after
# glintfx_validate_installed_pkgconfig() - never read by a real
# `cmake --install`) via its own dedicated environment variable, the
# same test-only-forced-branch shape this project already uses
# elsewhere (tests/tools/check_dep_zero.py's
# GLINTFX_DEPZERO_SELFTEST_FORCE_WINDOWS_NEEDED_SKIP,
# tests/tools/check_public_name_collision.py's GCC-frontend-forcing
# equivalent) - proving the exact classification this fix rests on,
# with pure string logic that runs identically regardless of which
# platform the calling cmake binary was built for, so it is proven,
# RED then GREEN, on THIS (Linux) machine, not only on a real Windows
# one (GODS_LAWS.md project GL-04: "provado em cada [sistema]"). RED/
# GREEN for this exact fixture was proven by hand, mutating the
# function's own regex to require a drive letter unconditionally
# (reproducing the OLD, stricter classification) and confirming the
# selftest fails closed against "/usr" before restoring it - the
# manual mutation-testing step GODS_LAWS.md L-36 requires before a new
# gate counts, recorded here because the mutation itself cannot live in
# the CI-run copy of this file without permanently breaking the fix.
def run_looks_rooted_selftest_scenario(build_dir, intact_prefix):
    validator_script = find_generated_validator_script(build_dir)

    env = dict(os.environ, GLINTFX_PKGVALIDATE_SELFTEST_LOOKS_ROOTED="1")
    output = run_expect_success(
        ["cmake", f"-DCMAKE_INSTALL_PREFIX={intact_prefix}", "-P", validator_script],
        "the looks_rooted selftest (GLINTFX_PKGVALIDATE_SELFTEST_LOOKS_ROOTED=1) "
        "unexpectedly FAILED - glintfx_pkgconfig_looks_rooted() misclassified at least one "
        "of its own fixed test cases (a driveless POSIX-rooted value, a Windows "
        "drive-letter value in either slash direction, a UNC path, or a genuinely relative "
        "token) - see the CMake FATAL_ERROR above for which one and why.",
        env=env,
    )
    must_contain(
        output,
        "looks_rooted selftest OK",
        on_fail=(
            "the looks_rooted selftest ran without a CMake-level FATAL_ERROR but never "
            "printed its own success message - glintfx_pkgconfig_selftest_looks_rooted() "
            "may have silently skipped cases instead of checking all of them "
            "(GODS_LAWS.md GL-40)."
        ),
    )
    must_contain(
        output,
        "9/9 inputs classified correctly",
        on_fail=(
            "the looks_rooted selftest's own success message did not report checking all "
            "9 of its declared cases - GODS_LAWS.md GL-40: a selftest that silently checks "
            "fewer cases than it declares is not a selftest."
        ),
    )
    # This scenario must NEVER run the real validation path (it forces
    # the selftest branch instead) - a stray "post-install pkg-config"
    # message here would mean the environment-variable gate at the
    # bottom of the .cmake.in file is not actually exclusive.
    must_not_contain(
        output,
        "post-install pkg-config",
        on_fail=(
            "the looks_rooted selftest ALSO ran the real post-install validation - "
            "GLINTFX_PKGVALIDATE_SELFTEST_LOOKS_ROOTED=1 should exclusively select the "
            "selftest branch at the bottom of GlintfxPkgConfigValidateInstalled.cmake.in, "
            "never both."
        ),
    )
    print(
        "ok: looks_rooted selftest (PKG-WIN-SCOPE round 7) - "
        "glintfx_pkgconfig_looks_rooted() classifies a driveless POSIX-rooted value, a "
        "Windows drive-letter value in either slash direction, a UNC path, and a "
        "genuinely relative token all correctly, as portable string logic proven on this "
        "machine regardless of which platform the calling cmake binary was built for."
    )


# --- scenario 19 --------------------------------------------------------


def run_windows_forced_broken_conversation_scenario(build_dir, intact_prefix, scratch):
    """PKG-WIN-VALIDATE-FATAL (decisao do lider, 09/09/2026, fecha o
    "aviso, decisao pendente" do commit 9304585): a pkg-config binary
    that IS found by find_program() AND genuinely LAUNCHED (a real,
    numeric exit code) and REJECTS a genuinely healthy glintfx.pc must
    now FAIL CLOSED (FATAL_ERROR) on Windows too - not silently degrade
    to a warning the way it did before this fatia.

    Forced via -DWIN32=1 - this scenario needs no real Windows host,
    UNLIKE scenario 20 (below): the defect it proves (a launched
    process that exits 1) is pure argv/exit-code plumbing, identical on
    every platform, never the platform-specific PROCESS-LAUNCH quirk
    scenario 20 exists for. The fake pkg-config script placed first on
    PATH always exits 0 for '--version' (so the diagnosis atom's own
    independent probe proves the binary CAN genuinely be launched - the
    exact fact that distinguishes this scenario from scenario 20) and
    always exits 1 for anything else, simulating a real, LAUNCHABLE, but
    INCOMPATIBLE-with-this-request pkg-config.

    -DWIN32=1 only forces the VALIDATOR's own branch, never the HOST
    this Python process is actually running on - the fake tool still
    has to be found and genuinely launched by THIS host's real process
    launcher (GODS_LAWS.md L-17, o gemeo de _probe_tool_fixture(),
    abaixo, achado real de 05/09/2026, run 33949568634, e o mesmo
    achado desta fatia, 19/09/2026, run 35453845941): on the forced
    Windows branch, find_program() searches NAMES "pkg-config.bat
    pkgconf.bat pkg-config pkgconf", in that order (see
    cmake/GlintfxPkgConfigValidateInstalled.cmake.in). A bare,
    extensionless "pkg-config" file holding POSIX shell text is neither
    matched by that NAMES list as a ".bat" NOR launchable at all on a
    real Windows host - the fake tool is silently skipped, a REAL
    pkg-config on the runner's PATH answers instead, and the scenario
    passes for the wrong reason (the exact defect PKG-WIN-VALIDATE-
    FATAL exists to catch, now hiding behind its own test). The fixture
    therefore writes the SAME behavior in the syntax and with the
    extension the host it is actually running on requires: a real
    ".bat" script on a real Windows host, the POSIX shell script (as
    before) everywhere else.
    """
    validator_script = find_generated_validator_script(build_dir)

    fake_bin_dir = os.path.join(scratch, "broken-pkgconfig-bin")
    os.makedirs(fake_bin_dir, exist_ok=True)
    if os.name == "nt":
        fake_path = os.path.join(fake_bin_dir, "pkg-config.bat")
        with open(fake_path, "w", encoding="utf-8", newline="") as handle:
            handle.write(
                "@echo off\r\n"
                "if \"%~1\"==\"--version\" (\r\n"
                "    echo 0.29.2 ^(glintfx scenario-19 FAKE pkg-config, forced-broken^)\r\n"
                "    exit /b 0\r\n"
                ")\r\n"
                "echo Package glintfx was not found in the pkg-config search path "
                "(FAKE, glintfx scenario 19) 1>&2\r\n"
                "exit /b 1\r\n"
            )
    else:
        fake_path = os.path.join(fake_bin_dir, "pkg-config")
        with open(fake_path, "w", encoding="utf-8") as handle:
            handle.write(
                "#!/bin/sh\n"
                "if [ \"$1\" = \"--version\" ]; then\n"
                "    echo '0.29.2 (glintfx scenario-19 FAKE pkg-config, forced-broken)'\n"
                "    exit 0\n"
                "fi\n"
                "echo 'Package glintfx was not found in the pkg-config search path "
                "(FAKE, glintfx scenario 19)' >&2\n"
                "exit 1\n"
            )
        os.chmod(fake_path, 0o755)

    env = dict(os.environ)
    env["PATH"] = fake_bin_dir + os.pathsep + env.get("PATH", "")

    output = run_expect_failure(
        ["cmake", f"-DCMAKE_INSTALL_PREFIX={intact_prefix}", "-DWIN32=1", "-P", validator_script],
        "re-running the validator, with the Windows branch FORCED and a FAKE, "
        "launchable-but-always-failing pkg-config binary placed first on PATH, against "
        "a genuinely healthy install, unexpectedly SUCCEEDED - PKG-WIN-VALIDATE-FATAL "
        "(decisao do lider, 09/09/2026) requires this to FAIL CLOSED, not degrade to a "
        "warning, when a real, launchable pkg-config binary genuinely rejects "
        "glintfx.pc.",
        env=env,
    )
    must_contain_in_order(
        output,
        "post-install pkg-config content check",
        "pkg-config CONVERSATION diagnosis",
        "binary path:",
        "binary --version:",
        "PKG_CONFIG_PATH:",
        "command run:",
        "exit result: 1",
        "stdout+stderr:",
        "glintfx.pc path:",
        "escape hatches",
        "'pkg-config --exists glintfx' failed against",
        "genuine defect",
        on_fail=(
            "the forced-broken-conversation FATAL did not print, IN ORDER, its own "
            "content-check STATUS line, the full diagnosis atom (binary path, "
            "--version, PKG_CONFIG_PATH, command run, exit result, stdout+stderr, .pc "
            "path, escape hatches), and the FATAL_ERROR message itself naming a "
            "genuine defect."
        ),
    )
    must_not_contain(
        output,
        "CONVERSATION SKIPPED",
        on_fail=(
            "the forced-broken-conversation scenario took the declared-skip WARNING "
            "branch instead of FATAL - the fake pkg-config script IS launchable (its "
            "own --version call succeeds, printed by the diagnosis atom above), so "
            "this must be a real, numeric exit-1 failure, never a launch failure."
        ),
    )
    must_not_contain(
        output,
        "could not be verified on this Windows machine",
        on_fail=(
            "the forced-broken-conversation scenario still printed the OLD, pre-PKG-"
            "WIN-VALIDATE-FATAL warning wording - a WARNING-only outcome for a "
            "genuinely launched, genuinely rejecting pkg-config binary is exactly what "
            "this fatia removes."
        ),
    )
    print(
        "ok: Windows forced broken-conversation FATAL (PKG-WIN-VALIDATE-FATAL) - a "
        "pkg-config binary that is found, genuinely LAUNCHED (proven by its own "
        "--version probe in the diagnosis atom), and REJECTS a healthy glintfx.pc now "
        "fails the install closed, with a full self-sufficient diagnosis, on Windows "
        "exactly like every other platform."
    )


# --- scenario 20 --------------------------------------------------------


# The exact, CLOSED set of filenames find_program()'s own WIN32-only
# NAMES list (cmake/GlintfxPkgConfigValidateInstalled.cmake.in:744-747,
# "NAMES pkg-config.bat pkgconf.bat pkg-config pkgconf") can ever
# resolve to on a real Windows host - enumerated in FULL (GODS_LAWS.md
# GL-40, item 5: a small, closed space is enumerated whole, never
# pattern-matched or guessed at) instead of searched for. The two names
# that already carry an extension ("pkg-config.bat", "pkgconf.bat") are
# tried LITERALLY, with no further suffix; the two that do not
# ("pkg-config", "pkgconf") each go through Windows' own documented
# suffix order (".com", ".exe", then no suffix - find_program.html).
_WINDOWS_REAL_PKGCONFIG_FILENAMES = (
    "pkg-config.bat",
    "pkgconf.bat",
    "pkg-config.com",
    "pkg-config.exe",
    "pkg-config",
    "pkgconf.com",
    "pkgconf.exe",
    "pkgconf",
)


def prune_real_pkgconfig_from_path(env):
    """Fixes what commit 9a6c3a6's own fixture rename could not: renaming
    the scenario 20 fixture to "pkg-config.exe" changed WHICH suffix
    pass of find_program()'s THIRD name ("pkg-config") would match it,
    but the real Windows CI run (35676752492) that re-tried it failed
    with byte-for-byte IDENTICAL output to before the rename -
    DECISOES_AUTONOMAS.md, 21/09/2026 23:06, names the reason: WITHOUT
    NAMES_PER_DIR, find_program() exhausts the WHOLE PATH for the
    FIRST name in NAMES ("pkg-config.bat") before ever trying the
    second, third or fourth name (CMake's own find_program.html: "the
    command considers one name at a time and searches every directory
    for it" before moving on) - PROVEN by direct execution against this
    project's own real find_program(), not simulated (see this fatia's
    own commit for the probe and its printed output: a name earlier in
    NAMES wins even when it lives in a LATER PATH directory than a
    name later in NAMES). The windows-latest runner's Strawberry Perl
    already ships a real, launchable "pkg-config.bat" somewhere on
    PATH (this file's own VERMELHO 3/4 headers, above, already
    establish this as measured fact, not assumption) - so the search
    always resolves there FIRST, and this scenario's own fixture
    (living at name #3's suffix pass) is never even reached, no matter
    what it is named or where fake_bin_dir sits on PATH.

    The fix is therefore not the fixture's name (already tried, and
    could not have worked for the reason above): it is removing every
    PATH directory that holds a REAL binary matching one of the four
    WIN32 NAMES (with their suffix expansion, enumerated in full by
    _WINDOWS_REAL_PKGCONFIG_FILENAMES above) from the PATH handed to
    THIS ONE subprocess call, so names #1 and #2 find nothing anywhere
    on the pruned PATH and the search actually reaches name #3, where
    the fixture - kept at "pkg-config.exe", see its own comment below
    for why that still matters even with pruning - wins.

    cmake.exe's own directory is always kept, explicitly: Python's
    subprocess.run(), called with a bare "cmake" and a replacement env,
    resolves the executable from THAT env's PATH, not the parent
    process's - pruning it away would make this subprocess call defeat
    itself before ever reaching the validator at all.

    Returns (pruned_env, dropped_directories) - the second value is
    printed by the caller, never discarded, so a run where nothing was
    found to prune is a DECLARED fact ("0 directories pruned"), never a
    silent no-op (GODS_LAWS.md GL-40).
    """
    original_path = env.get("PATH", "")
    cmake_path = shutil.which("cmake", path=original_path)
    cmake_dir = os.path.dirname(cmake_path) if cmake_path else None

    kept, dropped = [], []
    for directory in original_path.split(os.pathsep):
        if not directory:
            continue
        holds_real_tool = any(
            os.path.isfile(os.path.join(directory, filename))
            for filename in _WINDOWS_REAL_PKGCONFIG_FILENAMES
        )
        if holds_real_tool and directory != cmake_dir:
            dropped.append(directory)
        else:
            kept.append(directory)

    if cmake_dir and cmake_dir not in kept:
        # Defensive-only: cmake_dir cannot plausibly hold one of the
        # eight enumerated filenames (it would have survived the loop
        # above already), but this guarantees "cmake" is still
        # resolvable from the pruned PATH even if it somehow did.
        kept.insert(0, cmake_dir)

    pruned_env = dict(env)
    pruned_env["PATH"] = os.pathsep.join(kept)
    return pruned_env, dropped


def run_windows_unlaunchable_conversation_scenario(build_dir, intact_prefix, scratch):
    """PKG-WIN-VALIDATE-FATAL sub-fatia (a)/(c): the OTHER honest
    outcome a binary genuinely FOUND by find_program() can produce -
    never even being LAUNCHED at all (RESULT_VARIABLE holds a
    descriptive error STRING, never a numeric exit code) - must stay a
    DECLARED SKIP (WARNING, exit 0), never FATAL, never silent. This is
    what distinguishes this scenario from scenario 19, above: there, a
    real conversation happened and failed; here, there was never a
    conversation to have at all.

    This is PKG-WIN-INTEROP's own ERROR_BAD_EXE_FORMAT class - a
    garbage, non-PE "pkg-config.exe" that find_program() genuinely
    FINDS but Windows genuinely refuses to LAUNCH. MEASURED to
    reproduce ONLY on a REAL Windows host: a probe on THIS file's own
    development machine (see the header this function's own docstring
    keeps for the exact reproduction) found the nearest analogous
    "unlaunchable file" shape on Linux (a garbage, non-PE,
    executable-bit file) still returns a NUMERIC result (126, the same
    convention a POSIX shell itself uses for "found but not
    executable"), never the non-numeric STRING PKG-WIN-INTEROP's own
    defect produces - so this scenario cannot be forced on a
    non-Windows host the way scenarios 9/10/11 force their own WIN32
    branches: forcing -DWIN32=1 here would only prove
    glintfx_validate_installed_pkgconfig()'s OWN `MATCHES "^-?[0-9]+$"`
    string check (not in question - see
    run_looks_rooted_selftest_scenario, scenario 18, for the precedent
    of testing pure string logic separately), never the actual
    OPERATING SYSTEM behavior this scenario exists to prove.

    THE FIXTURE SHAPE, and why it is ".exe", never bare (regression
    measured on run 35670443221, Windows job, 21/09/2026): a fixture
    named plain "pkg-config" (no extension) is ONLY ever matched
    during find_program()'s THIRD and LAST suffix pass ("no suffix"),
    and - per CMake's own documented default order (find_program()'s
    own reference: "without NAMES_PER_DIR, the command considers one
    name at a time and searches EVERY DIRECTORY for it" before moving
    on) - that pass runs ACROSS THE WHOLE PATH only after the ".com"
    and ".exe" passes have ALREADY scanned every directory on PATH and
    come up empty. A genuine pkg-config.exe/pkgconf.exe installed
    ANYWHERE else on this CI runner's PATH (this project's own build
    dependencies put one there) wins the ".exe" pass before the bare
    fixture's "no suffix" pass is ever reached, no matter how early
    fake_bin_dir sits on PATH - which is exactly what run 35670443221
    measured: the scenario silently fell through to that real binary
    and printed the SUCCESS path's text instead of ever exercising an
    unlaunchable one. Naming the fixture "pkg-config.exe" instead
    moves it into the ".exe" pass itself, where fake_bin_dir being
    FIRST on PATH does what it was always meant to do: within a given
    suffix pass, directories are scanned in PATH order, so this
    fixture is found before any real installed pkg-config.exe further
    down PATH ever gets a chance - proving Windows Explorer's exact,
    well-documented "not a valid Win32 application"
    (ERROR_BAD_EXE_FORMAT) failure instead of a shell/CreateProcess
    NAME resolution near-miss (see the header's find_program()
    documentation, unchanged from before, for why ".bat" is never
    tried at all here for the plain "pkg-config"/"pkgconf" names).

    NECESSARY, BUT NOT SUFFICIENT (real Windows run 35676752492,
    21/09/2026, DECISOES_AUTONOMAS.md 23:06): the ".exe" rename above
    only fixes the ordering WITHIN name #3's own suffix passes; it does
    nothing about names #1 ("pkg-config.bat") and #2 ("pkgconf.bat")
    being tried, and possibly resolved, FIRST - across the WHOLE PATH -
    before name #3 is ever considered at all (find_program() without
    NAMES_PER_DIR searches one name at a time, exhausting PATH for it,
    per CMake's own find_program.html; PROVEN against this project's
    real find_program() in this fatia's own commit, not simulated). The
    windows-latest runner's Strawberry Perl ships a real, launchable
    "pkg-config.bat" (this file's own VERMELHO 3/4 headers, above), so
    name #1 always wins there first, and the ".exe" fixture at name #3
    was never even reached - the rename produced byte-for-byte
    IDENTICAL output to before it, which is what a defect in an
    UNREACHED code path looks like. prune_real_pkgconfig_from_path(),
    above, is the fix for THIS half: it removes every PATH directory
    holding a real binary matching any of the four WIN32 NAMES (with
    their suffix expansion) from the PATH handed to this subprocess,
    so names #1 and #2 find nothing anywhere and the search actually
    reaches name #3, where the ".exe" fixture then wins for the reason
    already proven above. Neither half alone was enough; both are kept.

    Returns "passed" (a REAL Windows host proved the declared-skip
    branch for real) or a "skipped: <reason>" string (any other host -
    counted, never silent, in real_main()'s own scenario-floor summary,
    GODS_LAWS.md GL-40).
    """
    if os.name != "nt":
        return (
            "skipped: needs a REAL Windows host to reproduce a genuine "
            "execute_process() launch failure (non-numeric RESULT_VARIABLE) - MEASURED "
            "on this (non-Windows) machine that the nearest analogous 'unlaunchable "
            "file' shape (a garbage, non-PE, executable-bit file) still returns a "
            "NUMERIC result (126, a shell-style 'found but not executable' code), never "
            "the non-numeric string PKG-WIN-INTEROP's own ERROR_BAD_EXE_FORMAT class "
            "produces on real Windows - declared, not forced (GODS_LAWS.md GL-27)."
        )

    validator_script = find_generated_validator_script(build_dir)

    fake_bin_dir = os.path.join(scratch, "unlaunchable-pkgconfig-bin")
    os.makedirs(fake_bin_dir, exist_ok=True)
    # ".exe", never bare - see the WHY above: a bare "pkg-config" only
    # enters find_program()'s LAST suffix pass, which a real
    # pkg-config.exe/pkgconf.exe anywhere else on this runner's PATH
    # already wins during the earlier ".exe" pass. Naming it
    # "pkg-config.exe" puts fake_bin_dir's PATH-first position to work
    # in the pass that actually matters.
    unlaunchable_exe_path = os.path.join(fake_bin_dir, "pkg-config.exe")
    with open(unlaunchable_exe_path, "wb") as handle:
        handle.write(b"this is not a valid Win32 executable - glintfx scenario 20 fixture\r\n")

    # prune_real_pkgconfig_from_path() first: without it, name #1
    # ("pkg-config.bat") resolves to Strawberry Perl's real wrapper
    # elsewhere on PATH before the search ever reaches name #3, where
    # this fixture lives - see this function's own docstring, "NECESSARY,
    # BUT NOT SUFFICIENT", and prune_real_pkgconfig_from_path()'s own
    # docstring for the full causal chain.
    env, pruned_dirs = prune_real_pkgconfig_from_path(dict(os.environ))
    print(
        f"scenario 20: pruned {len(pruned_dirs)} real pkg-config/pkgconf PATH "
        f"director{'y' if len(pruned_dirs) == 1 else 'ies'} before the fixture: "
        f"{pruned_dirs!r}"
    )
    env["PATH"] = fake_bin_dir + os.pathsep + env["PATH"]

    output = run_expect_success(
        ["cmake", f"-DCMAKE_INSTALL_PREFIX={intact_prefix}", "-DWIN32=1", "-P", validator_script],
        "re-running the validator with a garbage, non-PE 'pkg-config.exe' FIRST on PATH "
        "unexpectedly FAILED - a genuinely UNLAUNCHABLE binary must degrade to a "
        "declared skip, never abort a genuinely good install.",
        env=env,
    )
    must_contain_in_order(
        output,
        "pkg-config CONVERSATION diagnosis",
        "binary path:",
        "CONVERSATION SKIPPED",
        "could not even be",
        "not a numeric exit code",
        on_fail=(
            "the unlaunchable-binary scenario did not print, IN ORDER, its own "
            "diagnosis atom followed by the declared-skip warning naming the launch "
            "failure explicitly."
        ),
    )
    must_not_contain(
        output,
        "CMake Error",
        on_fail=(
            "the unlaunchable-binary scenario printed a CMake Error (FATAL_ERROR) - it "
            "must degrade to a warning, never fail closed, on a binary that could not "
            "even be launched."
        ),
    )
    print(
        "ok: Windows unlaunchable-binary declared SKIP (real Windows host) - a "
        "pkg-config binary found by find_program() but genuinely unable to be "
        "LAUNCHED (non-numeric RESULT_VARIABLE) degrades to a WARNING with a full "
        "diagnosis, never FATAL, never silent."
    )
    return "passed"


# --- real mode -----------------------------------------------------------


def resolve_glintfx_source(glintfx_src, scratch):
    """E2c (TMPDIR-NA-ARVORE): se o rascunho cai DENTRO da fonte, a fonte vai para uma copia
    dentro do rascunho, e a configuracao segue por ela. Fora disso, a fonte fica como esta."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import source_snapshot

    try:
        path, copied = source_snapshot.resolve_source(glintfx_src, scratch)
    except source_snapshot.SnapshotError as error:
        fail(f"fonte para o rascunho nao resolvida: {error}")
    if copied:
        print(f"fonte: copiada para {path} ({copied} arquivos; o rascunho esta dentro da arvore-fonte)", file=sys.stderr)
    else:
        print(f"fonte: original {path}", file=sys.stderr)
    return path


def real_main(args):
    if len(args) != 2:
        fail("usage: check_pkgconfig_validate.py <glintfx-source-dir> <cxx-compiler>")
    glintfx_src, cxx = args
    if not os.path.isdir(glintfx_src):
        fail(f"glintfx source dir not found: {glintfx_src}")
    if not cxx:
        fail("cxx-compiler argument is empty")

    # GODS_LAWS.md GL-40 floor: every scenario call is TALLIED, not just
    # trusted to have run because it appears in the source - "passed"
    # for an ordinary call (an exception inside it is fail()'s own
    # sys.exit(1), which aborts this whole function before the tally
    # would ever be wrong), or the "skipped: <reason>" string a scenario
    # itself returns when it declines to exercise something this host
    # cannot reproduce (scenario 20 only, today).
    scenario_results = []

    def record(number, name, outcome="passed"):
        scenario_results.append((number, name, outcome))

    scratch = make_scratch_workdir()
    try:
        glintfx_src = resolve_glintfx_source(glintfx_src, scratch)
        # PERF-PKGVALIDATE (see the retired .sh's own header for the
        # measured before/after): ONE configure and ONE build for the
        # whole file, reused (reconfigured in place, cheap) by every
        # scenario below except run_absolute_libdir_scenario, the one
        # deliberate exception (a CACHE variable no other scenario ever
        # sets).
        build_dir = os.path.join(scratch, "build-shared")
        reconfigure_glintfx(glintfx_src, build_dir, cxx, "/usr/local", "OFF")
        build_glintfx(build_dir)

        prefix_default = os.path.join(scratch, "prefix-default")
        run_default_layout_scenario(build_dir, prefix_default)
        record(1, "default-layout")
        assert_no_host_tool_leak(prefix_default)
        real_libdir = find_libdir_relative_to_prefix(prefix_default)

        run_destdir_scenario(glintfx_src, cxx, build_dir, scratch)
        record(2, "destdir")
        run_configure_time_hatch_scenario(glintfx_src, cxx, build_dir, os.path.join(scratch, "prefix-hatch-configure"))
        record(3, "configure-time-hatch")
        run_install_time_hatch_scenario(glintfx_src, cxx, build_dir, os.path.join(scratch, "prefix-hatch-install"))
        record(4, "install-time-hatch")
        run_broken_library_scenario(glintfx_src, cxx, build_dir, os.path.join(scratch, "prefix-broken-library"))
        record(5, "broken-library")
        run_missing_pc_file_scenario(glintfx_src, cxx, build_dir, os.path.join(scratch, "prefix-missing-pc"))
        record(6, "missing-pc-file")
        run_empty_flags_floor_scenario(build_dir, scratch, real_libdir)
        record(7, "empty-flags-floor")
        run_pkgconfig_absent_scenario(build_dir, scratch, prefix_default)
        record(8, "pkgconfig-absent")
        run_windows_forced_broken_library_scenario(
            glintfx_src, cxx, build_dir, os.path.join(scratch, "prefix-windows-forced-broken-library")
        )
        record(9, "windows-forced-broken-library")
        run_windows_forced_healthy_conversation_scenario(build_dir, prefix_default)
        record(10, "windows-forced-healthy-conversation")
        run_headers_missing_scenario(glintfx_src, cxx, build_dir, os.path.join(scratch, "prefix-headers-missing"))
        record(11, "headers-missing")
        run_relative_libdir_cwd_attack_scenario(
            glintfx_src, cxx, build_dir, os.path.join(scratch, "prefix-relative-cwd-attack"), scratch
        )
        record(12, "relative-libdir-cwd-attack")
        run_real_pkgconfig_syntax_variants_scenario(build_dir, scratch, real_libdir)
        record(13, "real-pkgconfig-syntax-variants")
        run_duplicate_variable_rejected_scenario(build_dir, scratch, real_libdir)
        record(14, "duplicate-variable-rejected")
        run_relative_prefix_ordinary_dispatch_scenario(
            build_dir, os.path.join(scratch, "dispatch-relative-prefix"), real_libdir
        )
        record(15, "relative-prefix-ordinary-dispatch")
        run_destdir_relative_ordinary_dispatch_scenario(
            build_dir, os.path.join(scratch, "dispatch-relative-destdir"), real_libdir
        )
        record(16, "destdir-relative-ordinary-dispatch")
        run_absolute_libdir_scenario(glintfx_src, cxx, os.path.join(scratch, "build-absolute-libdir"), scratch)
        record(17, "absolute-libdir")
        run_looks_rooted_selftest_scenario(build_dir, prefix_default)
        record(18, "looks-rooted-selftest")
        run_windows_forced_broken_conversation_scenario(build_dir, prefix_default, scratch)
        record(19, "windows-forced-broken-conversation")
        outcome_20 = run_windows_unlaunchable_conversation_scenario(build_dir, prefix_default, scratch)
        record(20, "windows-unlaunchable-conversation", outcome_20)
        run_duplicate_field_rejected_scenario(build_dir, scratch, real_libdir)
        record(21, "duplicate-field-rejected")
        run_line_spelling_variants_scenario(build_dir, scratch, real_libdir)
        record(22, "line-spelling-variants")
        run_escaped_hash_kept_literal_scenario(build_dir, scratch, real_libdir)
        record(23, "escaped-hash-kept-literal")
        run_unrecognized_line_rejected_scenario(build_dir, scratch, real_libdir)
        record(24, "unrecognized-line-rejected")
        run_lone_dollar_rejected_scenario(build_dir, scratch, real_libdir)
        record(25, "lone-dollar-rejected")
        run_undeclared_reference_rejected_scenario(build_dir, scratch, real_libdir)
        record(26, "undeclared-reference-rejected")
        run_sysroot_environment_ignored_scenario(build_dir, scratch, real_libdir)
        record(27, "sysroot-environment-ignored")
        run_special_characters_in_pcfiledir_scenario(build_dir, scratch, real_libdir)
        record(28, "special-characters-in-pcfiledir")
        run_trailing_backslash_rejected_scenario(build_dir, scratch, real_libdir)
        record(29, "trailing-backslash-rejected")
        run_field_repeated_in_another_case_rejected_scenario(build_dir, scratch, real_libdir)
        record(30, "field-repeated-in-another-case-rejected")
        run_shell_quoting_rejected_scenario(build_dir, scratch, real_libdir)
        record(31, "shell-quoting-rejected")
    finally:
        shutil.rmtree(scratch, ignore_errors=True)

    ran = len(scenario_results)
    passed = [item for item in scenario_results if item[2] == "passed"]
    skipped = [item for item in scenario_results if item[2] != "passed"]
    if ran != SCENARIO_COUNT:
        fail(
            f"real_main() ran {ran} scenario(s), but SCENARIO_COUNT declares "
            f"{SCENARIO_COUNT} - GODS_LAWS.md GL-40: a mismatched count is a broken "
            "floor, never a detail to shrug off."
        )
    print(
        f"ok: scenario floor - {ran}/{SCENARIO_COUNT} scenario(s) ran, {len(passed)} "
        f"passed outright, {len(skipped)} declared SKIP (never silent)"
        + (
            ": " + "; ".join(f"#{number} {name} ({outcome})" for number, name, outcome in skipped)
            if skipped
            else " (none)."
        )
    )

    print(
        "ok: the PKG-VALIDATE install(CODE) step runs on real installs (default relative "
        "layout, DESTDIR - both absolute and relative -, an absolute "
        "CMAKE_INSTALL_LIBDIR, and an ordinary relative --prefix), honors both halves of "
        "its escape hatch, fails closed with a self-sufficient diagnostic on a real "
        "broken library artifact, a real missing glintfx.pc, a real missing header tree, "
        "a hand-assembled empty-Cflags/Libs (GL-40) fixture, and a relative libdir "
        "resolved from an attacker-controlled working directory - on the real Unix path "
        "AND with the Windows branch forced alike - while degrading to a WARNING (not a "
        "FATAL_ERROR) only when pkg-config itself is absent, or when a binary find_program() "
        "found could not even be LAUNCHED (PKG-WIN-VALIDATE-FATAL, 09/09/2026); a "
        "pkg-config binary that IS found AND genuinely launched, and still REJECTS a "
        "healthy glintfx.pc, now FAILS CLOSED (FATAL_ERROR) on Windows too, with a full "
        "self-sufficient diagnosis (binary path, --version, PKG_CONFIG_PATH, exact "
        "command, exit result, stdout+stderr, .pc path and first lines, both escape "
        "hatches) - never silently downgraded to a warning just because the host "
        "happens to be Windows; accepts real pkg-config's own whitespace/comment "
        "syntax, cross-checked against a real pkg-config binary when one is on PATH, "
        "while a variable or a field declared TWICE (in any spelling of the line), a line "
        "that is not a declaration, a lone '$' and a variable's reference to a variable "
        "no earlier line declares are refused, closed, by glintfx's own "
        "check before CMake's native parser runs, and indented declarations, continued "
        "lines, CRLF endings and an escaped '\\#' are read the way CMake 4.1-4.4 read them "
        "(CMAKE45-PC, CMAKE45-PC-FIX1); no longer doubles a shared "
        "prefix/libdir/pkgconfig or DESTDIR path segment when --prefix or DESTDIR is "
        "given as a plain relative path; and no longer borrows a wrong drive letter "
        "(PKG-WIN-SCOPE round 7) when a staged, DESTDIR-aware directory is concatenated "
        "with a driveless-but-rooted prefix - proven with portable, "
        "platform-independent string logic (every scenario above, unguarded by "
        "platform)."
    )


# --- --selftest: pure logic, no cmake/compiler needed ---------------------


def selftest_normalize_wrap_immunity_control():
    """Mirrors check_blank_install_dir_rejected.py's own control of the
    same name: proves normalize_wrapped_message() survives a RANGE of
    reflow widths, not just one incidental value.
    """
    import textwrap

    phrase_a = "post-install pkg-config validation disabled at configure time"
    message = f"glintfx: {phrase_a} (GLINTFX_SKIP_PKGCONFIG_VALIDATION=ON)."
    widths = range(15, 45)

    without_normalization_failures = []
    with_normalization_failures = []
    for width in widths:
        wrapped = textwrap.fill(message, width=width, break_long_words=False, break_on_hyphens=False)
        if phrase_a not in wrapped:
            without_normalization_failures.append(width)
        if phrase_a not in normalize_wrapped_message(wrapped):
            with_normalization_failures.append(width)

    if with_normalization_failures:
        print(
            "selftest: controle de IMUNIDADE AO WRAP FALHOU - normalize_wrapped_message() "
            f"ainda perdeu a frase em {len(with_normalization_failures)} de {len(widths)} "
            f"largura(s): {with_normalization_failures}",
            file=sys.stderr,
        )
        return False
    if not without_normalization_failures:
        print(
            "selftest: controle de IMUNIDADE AO WRAP FALHOU (vazio: nenhuma das "
            f"{len(widths)} larguras quebrou a frase SEM normalizar - o controle nao esta "
            "testando nada, ajuste a faixa de larguras)",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: controle de IMUNIDADE AO WRAP OK - sem normalizar, "
        f"{len(without_normalization_failures)} de {len(widths)} largura(s) teriam "
        "perdido a frase; normalizando, nenhuma perde"
    )
    return True


def selftest_must_contain_in_order_control():
    ok = True
    try:
        must_contain_in_order("libglintfx.so and libglintfx.a: is not there", "libglintfx.so", "libglintfx.a", "is not there", on_fail="POSITIVO deveria ter passado")
    except SystemExit:
        print("selftest: controle POSITIVO (must_contain_in_order) FALHOU", file=sys.stderr)
        ok = False
    else:
        print("selftest: controle POSITIVO (must_contain_in_order) OK")

    # Out-of-order phrases must NOT satisfy an ordered match, even though
    # both are present somewhere in the text (this is exactly what
    # distinguishes must_contain_in_order from "all phrases present
    # anywhere", and what the retired .sh's own `case *"A"*"B"*` shell
    # glob pattern actually enforces).
    try:
        must_contain_in_order("is not there, libglintfx.a, libglintfx.so", "libglintfx.so", "libglintfx.a", on_fail="NEGATIVO: deveria ter reprovado ordem errada")
    except SystemExit:
        print("selftest: controle NEGATIVO (ordem errada) OK - reprovou frases fora de ordem")
    else:
        print("selftest: controle NEGATIVO (ordem errada) FALHOU - aceitou frases fora de ordem", file=sys.stderr)
        ok = False
    return ok


def selftest_windows_path_separator_control():
    """PKG-WIN-SCOPE round 8 (see to_posix_path()'s own header for the
    real CI run this reproduces): proves, RED then GREEN, on THIS
    (Linux) machine - never a real Windows box, never a real cmake run
    - that a hand-built Windows-style path (literal '\\\\', never an
    os.path.join() call, so this bites identically on every platform
    this script runs on, GODS_LAWS.md project GL-04) fails to match
    CMake's own forward-slash message before to_posix_path(), and
    matches after it.
    """
    cmake_style_output = (
        "glintfx: post-install pkg-config validation passed - glintfx.pc at "
        "C:/Users/RUNNER~1/AppData/Local/Temp/glintfx-pkgvalidate-qk0ms6em/"
        "buildroot/usr/lib/pkgconfig/glintfx.pc\n"
    )
    windows_style_pc_file = (
        "C:\\Users\\RUNNER~1\\AppData\\Local\\Temp\\glintfx-pkgvalidate-qk0ms6em\\"
        "buildroot\\usr\\lib\\pkgconfig\\glintfx.pc"
    )

    try:
        must_contain_in_order(
            cmake_style_output,
            "glintfx.pc at",
            windows_style_pc_file,
            on_fail="RED deveria ter reprovado (isto e esperado neste controle)",
        )
    except SystemExit:
        pass
    else:
        print(
            "selftest: controle de SEPARADOR DE CAMINHO FALHOU (RED nao reprovou - o "
            "defeito de separador (PKG-WIN-SCOPE round 8) nao foi reproduzido, o "
            "controle nao esta testando nada)",
            file=sys.stderr,
        )
        return False

    try:
        must_contain_in_order(
            cmake_style_output,
            "glintfx.pc at",
            to_posix_path(windows_style_pc_file),
            on_fail="GREEN deveria ter passado apos to_posix_path()",
        )
    except SystemExit:
        print(
            "selftest: controle de SEPARADOR DE CAMINHO FALHOU (GREEN reprovou apos "
            "to_posix_path() - a normalizacao nao resolveu o defeito)",
            file=sys.stderr,
        )
        return False

    print(
        "selftest: controle de SEPARADOR DE CAMINHO OK (RED: caminho estilo Windows sem "
        "normalizar nao bate contra a mensagem em barra normal do CMake, mesmo nomeando "
        "o mesmo arquivo; GREEN: to_posix_path() resolve, provado nesta maquina Linux)"
    )
    return True


def selftest_library_artifact_patterns_control():
    """GL-40's closed-enumeration floor for LIBRARY_ARTIFACT_PATTERNS:
    exactly the three names cmake/GlintfxPkgConfigValidateInstalled.cmake.in's
    own glintfx_pkgconfig_library_glob_patterns() globs, no more, no
    fewer, no duplicate.
    """
    expected = ("libglintfx.so*", "libglintfx.a", "glintfx.lib")
    if len(LIBRARY_ARTIFACT_PATTERNS) != 3:
        print(
            f"selftest: controle da LISTA FECHADA DE ARTEFATOS FALHOU (esperava 3, achou "
            f"{len(LIBRARY_ARTIFACT_PATTERNS)})",
            file=sys.stderr,
        )
        return False
    if len(set(LIBRARY_ARTIFACT_PATTERNS)) != len(LIBRARY_ARTIFACT_PATTERNS):
        print("selftest: controle da LISTA FECHADA DE ARTEFATOS FALHOU (ha padrao duplicado)", file=sys.stderr)
        return False
    if set(LIBRARY_ARTIFACT_PATTERNS) != set(expected):
        print(
            f"selftest: controle da LISTA FECHADA DE ARTEFATOS FALHOU ({LIBRARY_ARTIFACT_PATTERNS!r} != {expected!r})",
            file=sys.stderr,
        )
        return False
    print("selftest: controle da LISTA FECHADA DE ARTEFATOS OK (3 de 3: libglintfx.so*, libglintfx.a, glintfx.lib)")
    return True


def selftest_find_and_remove_library_artifacts_control():
    """Exercises find_library_artifacts()/remove_library_artifacts()
    against a synthetic fixture - pure filesystem, no cmake - proving
    each of the three closed patterns is actually matched, and that an
    empty tree yields an empty (never a crashing) result.
    """
    scratch = tempfile.mkdtemp(prefix="glintfx-pkgvalidate-selftest-", dir=os.environ.get("TMPDIR"))
    ok = True
    try:
        populated = os.path.join(scratch, "populated", "lib64")
        os.makedirs(populated, exist_ok=True)
        expected_names = ("libglintfx.so.0.1.0.0", "libglintfx.a", "glintfx.lib", "unrelated.txt")
        for name in expected_names:
            open(os.path.join(populated, name), "wb").close()

        found = find_library_artifacts(os.path.join(scratch, "populated"))
        found_names = sorted(os.path.basename(p) for p in found)
        if found_names != ["glintfx.lib", "libglintfx.a", "libglintfx.so.0.1.0.0"]:
            print(
                f"selftest: controle de BUSCA DE ARTEFATOS FALHOU (achou {found_names}, "
                "esperava os tres nomes fechados, sem 'unrelated.txt')",
                file=sys.stderr,
            )
            ok = False
        else:
            print("selftest: controle de BUSCA DE ARTEFATOS OK (os tres padroes fechados encontrados, arquivo alheio ignorado)")

        removed = remove_library_artifacts(os.path.join(scratch, "populated"))
        if len(removed) != 3 or find_library_artifacts(os.path.join(scratch, "populated")):
            print("selftest: controle de REMOCAO DE ARTEFATOS FALHOU", file=sys.stderr)
            ok = False
        else:
            print("selftest: controle de REMOCAO DE ARTEFATOS OK (os tres removidos, nada sobrou)")

        empty_root = os.path.join(scratch, "empty")
        os.makedirs(empty_root, exist_ok=True)
        if find_library_artifacts(empty_root) != []:
            print("selftest: controle de VARREDURA VAZIA (artefatos) FALHOU", file=sys.stderr)
            ok = False
        else:
            print("selftest: controle de VARREDURA VAZIA (artefatos) OK (lista vazia, sem excecao)")
    finally:
        shutil.rmtree(scratch, ignore_errors=True)
    return ok


def selftest_rewrite_libdir_line_control():
    scratch = tempfile.mkdtemp(prefix="glintfx-pkgvalidate-selftest-", dir=os.environ.get("TMPDIR"))
    ok = True
    try:
        pc_file = os.path.join(scratch, "glintfx.pc")
        with open(pc_file, "w", encoding="utf-8") as handle:
            handle.write("prefix=/usr\nlibdir=${prefix}/lib64\nName: glintfx\n")
        rewrite_libdir_line(pc_file, "decoy-relative-libdir")
        with open(pc_file, "r", encoding="utf-8") as handle:
            text = handle.read()
        if "libdir=decoy-relative-libdir\n" not in text or "prefix=/usr\n" not in text:
            print(f"selftest: controle de REESCRITA DE libdir FALHOU. Conteudo:\n{text}", file=sys.stderr)
            ok = False
        else:
            print("selftest: controle de REESCRITA DE libdir OK (so a linha libdir= mudou)")
    finally:
        shutil.rmtree(scratch, ignore_errors=True)
    return ok


def _probe_tool_fixture(scratch):
    """Builds the fixture selftest_resolve_real_pkgconfig_tool_full_path_
    control() below needs, with a NAME and CONTENT native to the
    platform this control actually runs on (GODS_LAWS.md L-17, o
    gemeo do achado de 05/09/2026): shutil.which() on REAL Windows
    only matches a bare filename that already carries one of PATHEXT's
    own executable extensions (".bat" here) - a name with NO extension
    is INVISIBLE to it there, even though POSIX shutil.which() matches
    any executable-bit file regardless of name. A prior version of
    this fixture used the SAME extensionless POSIX-shell-script shape
    on every platform, and that is exactly what made
    resolve_real_pkgconfig_tool() come back (None, None) on the
    Windows runner (achado real, run 33949568634): the probe was
    invisible to shutil.which() for a reason that has nothing to do
    with what this control means to prove. Content follows the name:
    a POSIX shell script on POSIX, a real ".bat" on Windows.
    """
    if os.name == "nt":
        name = "glintfx-selftest-probe-tool.bat"
        # GODS_LAWS.md GL-04 / fato do ambiente DECLARADO (GATE-ENV-SWEEP,
        # categoria LINE_ENDING): o CRLF aqui e deliberado e nao e uma
        # comparacao contra o fim de linha da maquina - e o formato que o
        # interpretador de lote do Windows EXIGE no arquivo que ele mesmo
        # vai executar. Escrito literal, nunca herdado do checkout: e por
        # isso que este fixture nasce igual em qualquer maquina que rode o
        # ramo do Windows, e nao muda de forma conforme a configuracao de
        # fim de linha de quem clonou.
        content = "@echo off\r\necho PROBE-OK\r\n"
    else:
        name = "glintfx-selftest-probe-tool"
        content = "#!/bin/sh\necho PROBE-OK\n"
    path = os.path.join(scratch, name)
    with open(path, "w", encoding="utf-8", newline="") as handle:
        handle.write(content)
    os.chmod(path, 0o755)
    return name, path


def selftest_resolve_real_pkgconfig_tool_full_path_control():
    """VERMELHO 4's root cause, reproduced GENERICALLY - not Windows-
    specific, bites on this Linux machine directly, no force-env-var
    needed: resolve_real_pkgconfig_tool() must hand back the FULL path
    shutil.which() found, never the bare candidate name. Proven by
    building a fixture tool reachable ONLY through a PATH directory
    that is NOT part of the ambient environment - the same class of bug
    Windows' CreateProcess()-only-appends-".exe" produced for real
    (found by a WIDER search than the one subprocess.run() itself
    performs at exec time), reproduced here through a wider-search-vs-
    narrower-search mismatch that exists on every platform: a bare name
    invoked with a PATH that does not list its directory. The GREEN
    check below runs the resolved path through dispatch_argv_for_tool()
    - the SAME pairing real_main() uses - rather than invoking it bare,
    since on Windows the fixture itself is a ".bat" and a bare invoke
    would reproduce VERMELHO 4's OWN bug inside the control meant to
    guard against it.
    """
    scratch = tempfile.mkdtemp(prefix="glintfx-pkgvalidate-selftest-", dir=os.environ.get("TMPDIR"))
    ok = True
    try:
        tool_name, tool_path = _probe_tool_fixture(scratch)

        display_name, resolved = resolve_real_pkgconfig_tool(candidates=(tool_name,), which_path=scratch)
        if display_name != tool_name or resolved != tool_path:
            print(
                f"selftest: controle de RESOLUCAO DE FERRAMENTA REAL FALHOU (esperava "
                f"({tool_name!r}, {tool_path!r}), achou ({display_name!r}, {resolved!r}))",
                file=sys.stderr,
            )
            ok = False
        else:
            print(
                "selftest: controle de RESOLUCAO DE FERRAMENTA REAL OK (devolveu o caminho "
                "COMPLETO, nao so o nome do candidato)"
            )

        env_without_scratch = dict(os.environ)

        # RED without the fix: the BARE NAME, in an environment whose
        # PATH does not list `scratch`, must be inencontravel - exactly
        # the search-mismatch class VERMELHO 4 hit for real.
        bare_name_failed = False
        try:
            subprocess.run([tool_name], env=env_without_scratch, capture_output=True)
        except OSError:
            bare_name_failed = True
        if not bare_name_failed:
            print(
                "selftest: controle de RESOLUCAO DE FERRAMENTA REAL (RED) FALHOU - o nome "
                "isolado deveria ter sido inencontravel sem `scratch` no PATH; o controle "
                "nao esta testando nada",
                file=sys.stderr,
            )
            ok = False
        else:
            print(
                "selftest: controle de RESOLUCAO DE FERRAMENTA REAL (RED) OK - o nome "
                "isolado, sem `scratch` no PATH, e de fato inencontravel"
            )

        # GREEN with the fix: the FULL resolved path runs regardless of
        # PATH - no search needed at exec time. Dispatched through
        # dispatch_argv_for_tool(), never invoked bare: on Windows
        # `resolved` ends in ".bat", and running a ".bat" without the
        # "cmd /c" wrapper is precisely the defect VERMELHO 4's OWN
        # header documents (WinError 193).
        proc = subprocess.run(
            dispatch_argv_for_tool(resolved, []), env=env_without_scratch, capture_output=True, text=True
        )
        if proc.returncode != 0 or "PROBE-OK" not in proc.stdout:
            print(
                f"selftest: controle de RESOLUCAO DE FERRAMENTA REAL (GREEN) FALHOU "
                f"(rc={proc.returncode}, stdout={proc.stdout!r})",
                file=sys.stderr,
            )
            ok = False
        else:
            print(
                "selftest: controle de RESOLUCAO DE FERRAMENTA REAL (GREEN) OK - o caminho "
                "completo roda mesmo sem `scratch` no PATH, provando por que "
                "resolve_real_pkgconfig_tool() nunca deve devolver so o nome do candidato"
            )
    finally:
        shutil.rmtree(scratch, ignore_errors=True)
    return ok


def selftest_windows_batch_dispatch_control():
    """VERMELHO 4's OUTRA metade - despacho de ".bat"/".cmd" via "cmd
    /c" - provada como logica PURA de argv (nao precisa de cmd.exe de
    verdade nesta maquina): forca o ramo Windows por nome, EXATAMENTE
    como running_as_windows_for_pkgconfig_dispatch()'s own docstring
    documenta e como check_dep_zero.py/check_public_name_collision.py/
    check_spdx.py ja estabelecem, e roda os TRES lados aqui - ".bat"
    forcado Windows, ".exe" forcado Windows e ".bat" no ramo NATIVO
    (nao forcado) desta maquina Linux - numa unica chamada, RED
    impossivel de esconder atras de um humano esquecer de setar a
    variavel de ambiente.
    """
    ok = True

    batch_path = os.path.join("C:\\", "Strawberry", "perl", "bin", "pkg-config.bat")
    exe_path = os.path.join("C:\\", "msys64", "usr", "bin", "pkgconf.exe")
    args = ["--print-errors", "--cflags", "--libs", "glintfx"]

    forced_batch = dispatch_argv_for_tool(batch_path, args, force_windows_batch_dispatch=True)
    if forced_batch != ["cmd", "/c", batch_path, *args]:
        print(f"selftest: controle de DESPACHO .bat FORCADO FALHOU (achou {forced_batch!r})", file=sys.stderr)
        ok = False
    else:
        print("selftest: controle de DESPACHO .bat FORCADO OK (.bat forcado Windows vira 'cmd /c <path> <args>')")

    forced_exe = dispatch_argv_for_tool(exe_path, args, force_windows_batch_dispatch=True)
    if forced_exe != [exe_path, *args]:
        print(f"selftest: controle de DESPACHO .exe FORCADO FALHOU (achou {forced_exe!r})", file=sys.stderr)
        ok = False
    else:
        print("selftest: controle de DESPACHO .exe FORCADO OK (.exe forcado Windows nao ganha 'cmd /c')")

    native_batch = dispatch_argv_for_tool(batch_path, args, force_windows_batch_dispatch=False)
    if os.name == "nt":
        print(
            "selftest: controle de DESPACHO .bat NATIVO nao aplicavel nesta maquina "
            "(os.name == 'nt' de verdade, o ramo nativo JA E o ramo Windows) - declarado, "
            "GODS_LAWS.md GL-27"
        )
    elif native_batch != [batch_path, *args]:
        print(
            f"selftest: controle de DESPACHO .bat NATIVO (Linux) FALHOU (achou {native_batch!r})",
            file=sys.stderr,
        )
        ok = False
    else:
        print(
            "selftest: controle de DESPACHO .bat NATIVO (Linux) OK - sem forcar e sem estar "
            "de fato no Windows, nenhum 'cmd /c' e adicionado"
        )

    # A variavel de ambiente GLINTFX_PKGVALIDATE_FORCE_WINDOWS_BATCH_DISPATCH=1
    # produz o MESMO resultado do parametro forcado acima, provando que o
    # escape hatch documentado de fato liga ao mesmo mecanismo (nao um
    # segundo caminho de codigo nao testado).
    os.environ[_FORCE_WINDOWS_BATCH_DISPATCH_ENV] = "1"
    try:
        via_env = dispatch_argv_for_tool(batch_path, args, force_windows_batch_dispatch=_force_windows_batch_dispatch())
    finally:
        del os.environ[_FORCE_WINDOWS_BATCH_DISPATCH_ENV]
    if via_env != ["cmd", "/c", batch_path, *args]:
        print(f"selftest: controle de DESPACHO .bat VIA ENV FALHOU (achou {via_env!r})", file=sys.stderr)
        ok = False
    else:
        print(
            f"selftest: controle de DESPACHO .bat VIA ENV OK ({_FORCE_WINDOWS_BATCH_DISPATCH_ENV}=1 "
            "produz o mesmo despacho que o parametro forcado direto)"
        )

    return ok


def selftest_refused_before_native_parser_control():
    """CMAKE45-PC-FIX1: proves assert_refused_by_glintfx_before_native_parser()
    accepts glintfx's genuine FATAL_ERROR and rejects each one of the
    four shapes it exists to reject, each NEGATIVE breaking exactly one
    of its checks, plus the survivor shape the first adversarial review
    measured on CMake 4.3.0 (its first two lines verbatim, paths
    shortened). Pure text, no cmake needed, so it bites on every host.
    """
    diagnostic = "glintfx.pc declares the variable 'libdir' more than once"
    genuine = (
        "CMake Error at /x/GlintfxPkgConfigValidateInstalled.cmake:470 (message):\n"
        "  glintfx: glintfx.pc declares the variable 'libdir' more than once (pc\n"
        "  file: '/x/glintfx.pc').\n"
    )
    status_only = genuine.replace("CMake Error at /x/GlintfxPkgConfigValidateInstalled.cmake:470 (message):\n  ", "-- ")
    negatives = {
        "frase so como linha de STATUS": status_only,
        "resumo do estagio impresso": genuine + "-- glintfx: glintfx.pc canonicalized for CMake's native parser - 5 declaration(s), none repeated.\n",
        "Resolution failed do CMake": genuine + "  Resolution failed for file '/x/scratch/glintfx.pc'\n",
        "Parsing failed do CMake": genuine + "  Parsing failed for file '/x/scratch/glintfx.pc'\n",
        "sobrevivente medido no CMake 4.3.0": (
            "-- glintfx: glintfx.pc declares the variable 'libdir' more than once (pc file: '/x/glintfx.pc').\n"
            "-- glintfx: glintfx.pc canonicalized for CMake's native parser - 5 variable line(s) and 5 field line(s), no declaration repeated.\n"
            "CMake Warning at /x/probe.cmake:11 (cmake_pkg_config):\n"
            "  Resolution failed for file '/x/p0_var_dup.canon.pc'\n"
        ),
    }
    ok = True
    try:
        assert_refused_by_glintfx_before_native_parser(genuine, diagnostic, on_fail="POSITIVO deveria ter passado")
    except SystemExit:
        print("selftest: controle POSITIVO (recusa do proprio glintfx) FALHOU", file=sys.stderr)
        ok = False
    else:
        print("selftest: controle POSITIVO (recusa do proprio glintfx) OK")
    for label, text in negatives.items():
        try:
            assert_refused_by_glintfx_before_native_parser(text, diagnostic, on_fail=f"NEGATIVO ({label})")
        except SystemExit:
            print(f"selftest: controle NEGATIVO ({label}) OK - reprovou")
        else:
            print(f"selftest: controle NEGATIVO ({label}) FALHOU - aceitou", file=sys.stderr)
            ok = False
    return ok


def selftest_floor_fixture_pc_text_has_no_backslash_control():
    """Scenario 7 regression (Windows, CI pkgconfig_validate_test): a Windows
    prefix written raw into prefix= made the validator refuse the fixture
    before the GL-40 floor was reached. Built with ntpath so it bites on every
    platform this script runs on (GODS_LAWS.md project GL-04)."""
    import ntpath

    win_prefix = ntpath.join(
        "C:\\", "Users", "RUNNER~1", "AppData", "Local", "Temp",
        "glintfx-pkgvalidate-x", "prefix-floor-fixture",
    )
    text = floor_fixture_pc_text(win_prefix, "lib64")
    if "\\" in text:
        print(
            "selftest: controle de BARRA INVERTIDA NO .pc (cenario 7) FALHOU - o texto "
            f"escrito tem barra invertida: {text.splitlines()[0]!r}",
            file=sys.stderr,
        )
        return False
    if not text.startswith("prefix=C:/Users/RUNNER~1/AppData/Local/Temp/"):
        print(
            "selftest: controle de BARRA INVERTIDA NO .pc (cenario 7) FALHOU - prefix= nao "
            f"saiu com barras normais: {text.splitlines()[0]!r}",
            file=sys.stderr,
        )
        return False
    print("selftest: controle de BARRA INVERTIDA NO .pc (cenario 7) OK - prefix= sai com barras normais")
    return True


def selftest_main():
    _selftest_entry_guard_control()
    controls = [
        selftest_normalize_wrap_immunity_control(),
        selftest_must_contain_in_order_control(),
        selftest_windows_path_separator_control(),
        selftest_library_artifact_patterns_control(),
        selftest_find_and_remove_library_artifacts_control(),
        selftest_rewrite_libdir_line_control(),
        selftest_resolve_real_pkgconfig_tool_full_path_control(),
        selftest_windows_batch_dispatch_control(),
        selftest_refused_before_native_parser_control(),
        selftest_floor_fixture_pc_text_has_no_backslash_control(),
    ]
    if not all(controls):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    print(f"{SCRIPT_NAME} --selftest: os {len(controls)} controles OK")


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        if len(args) != 1:
            fail("usage: check_pkgconfig_validate.py --selftest")
        selftest_main()
    else:
        real_main(args)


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
        print("check_pkgconfig_validate.py: FALHOU: --selftest não rodou o selftest (o main não o despachou, "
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
    entries = [node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == "selftest_main"]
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

    script = "check_pkgconfig_validate.py"
    cases = (
        ("não rodou", [script, "--selftest"], False, 1,
         "check_pkgconfig_validate.py: FALHOU: --selftest não rodou o selftest (o main não o despachou, "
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
