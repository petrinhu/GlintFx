#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_drm_driver_table.py - GL-GPU-KIND (docs/plano-w6b-fatias-5b-
# revisao.md sec. 3/4.3, D-W6b-30/38): proves the driver-name table
# include/glintfx/platform/gl/gpu.hpp's own header comment documents
# (a marked line, "GLINTFX-DRM-DRIVER-TABLE: name1 name2 ...") is the
# SAME set of names src/platform/wayland/drm_gpu_kind.cpp actually
# branches on - a name added to one and forgotten in the other is
# exactly the class of bug drm_gpu_kind_test's own fixture cells cannot
# catch (they only prove the CLASSIFIER's rules given a driver name;
# they never look at what the header PROMISES a reader that name list
# is).
#
# WRITTEN IN PYTHON FROM THE START, NOT SH (GATE-TREE-PARITY, GODS_
# LAWS.md GL-04, decisao do lider: "O comportamento deve ser igual em
# qualquer OS"): this repository's OWN history already paid for the sh-
# then-port lesson once (check_no_x11.py's own header names it) - both
# input files this gate reads are plain, cross-platform text, so there
# is no reason to write a POSIX-sh-only gate here and repeat that
# fixed mistake a second time.
#
# GODS_LAWS.md GL-40 (piso de varredura nao-vazia): a comparison that
# finds 0 names on both sides "matches" by accident, never by proof -
# this gate refuses that silently-vacuous pass explicitly.
#
# Usage:
#   check_drm_driver_table.py <glintfx-source-dir>
#   check_drm_driver_table.py --selftest
#
# --selftest runs five controls (match, count-mismatch, name-mismatch,
# empty-header, empty-classifier) against throwaway fixtures under
# tempfile.mkdtemp, then the harness's own known-bad inputs and the verdict
# tables of compare_driver_names, run_real and main, and the entry point
# (ten controls in all, named in EXPECTED_CONTROL_NAMES) -
# never against this repository's own current
# gpu.hpp/drm_gpu_kind.cpp (GODS_LAWS.md L-36: a portao proves itself
# red on a KNOWN-BAD input, not by hoping the real tree happens to be
# wrong today).
#
# Each function below does one thing (GODS_LAWS.md GL-17).

import re
import sys
from pathlib import Path

SCRIPT_NAME = "check_drm_driver_table.py"

HEADER_TABLE_RE = re.compile(r"GLINTFX-DRM-DRIVER-TABLE:\s*(.*)")
CLASSIFIER_NAME_RE = re.compile(r'facts\.driver == "([a-z0-9_-]+)"')


def fail(message: str) -> None:
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


def header_driver_names(header_text: str) -> set[str]:
    """Names on the ONE marked line - never the whole comment block, so
    prose elsewhere in gpu.hpp can name `nvidia-drm`/`nouveau` freely
    without this gate mistaking prose for the table itself."""
    names: set[str] = set()
    for line in header_text.splitlines():
        match = HEADER_TABLE_RE.search(line)
        if match:
            names.update(match.group(1).split())
    return names


def classifier_driver_names(classifier_text: str) -> set[str]:
    """Every driver name drm_gpu_kind.cpp's own if-chain compares
    `facts.driver` against - a plain regex over the literal comparison
    form, never a C++ parser (the same "shallow but honest" shape
    check_dep_zero.py already uses for CMake calls it cannot fully
    parse)."""
    return set(CLASSIFIER_NAME_RE.findall(classifier_text))


def compare_driver_names(label: str, header_text: str, classifier_text: str) -> None:
    header_names = header_driver_names(header_text)
    classifier_names = classifier_driver_names(classifier_text)

    print(
        f"{SCRIPT_NAME}: {label}: header={len(header_names)} "
        f"classificador={len(classifier_names)}"
    )

    if len(header_names) == 0:
        fail(f"{label}: GLINTFX-DRM-DRIVER-TABLE line missing or empty - non-empty scan required (GL-40)")
    if len(classifier_names) == 0:
        fail(f'{label}: no facts.driver == "..." comparisons found - non-empty scan required (GL-40)')

    only_in_header = sorted(header_names - classifier_names)
    only_in_classifier = sorted(classifier_names - header_names)

    if only_in_header or only_in_classifier:
        parts = []
        if only_in_header:
            parts.append(f"in the table but NOT branched on: {' '.join(only_in_header)}")
        if only_in_classifier:
            parts.append(f"branched on but NOT in the table: {' '.join(only_in_classifier)}")
        fail(f"{label}: driver name(s) mismatch - " + "; ".join(parts))

    print(f"ok ({label}): the same {len(header_names)} driver(s) named on both sides.")


def run_real(source_dir: Path) -> None:
    header_path = source_dir / "include" / "glintfx" / "platform" / "gl" / "gpu.hpp"
    classifier_path = source_dir / "src" / "platform" / "wayland" / "drm_gpu_kind.cpp"

    if not header_path.is_file():
        fail(f"gpu.hpp not found: {header_path}")
    if not classifier_path.is_file():
        fail(f"drm_gpu_kind.cpp not found: {classifier_path}")

    compare_driver_names(
        "real tree", header_path.read_text(encoding="utf-8"), classifier_path.read_text(encoding="utf-8")
    )


def classifier_source(names: list[str]) -> str:
    return "\n".join(f'if (facts.driver == "{name}") {{}}' for name in names)


def header_source(names: list[str]) -> str:
    return f"// GLINTFX-DRM-DRIVER-TABLE: {' '.join(names)}\n"


def expect_pass(label: str, header_names: list[str], classifier_names: list[str]) -> None:
    try:
        compare_driver_names(label, header_source(header_names), classifier_source(classifier_names))
    except SystemExit:
        print(f"{SCRIPT_NAME} --selftest: FALHOU: {label} should have passed", file=sys.stderr)
        raise
    print(f"selftest: {label} OK")


def expect_fail(label: str, header_names: list[str], classifier_names: list[str]) -> None:
    try:
        compare_driver_names(label, header_source(header_names), classifier_source(classifier_names))
    except SystemExit:
        print(f"selftest: {label} OK (reproved as expected)")
        return
    print(f"{SCRIPT_NAME} --selftest: FALHOU: {label} should have failed", file=sys.stderr)
    sys.exit(1)


# Verdict controls: expect_fail() above accepts ANY SystemExit, so a reprove
# with the wrong message or the wrong code still passes it. The controls
# below pin the exact lines and rc of every path of compare_driver_names()
# and run_real(), the passing ones included, and of the selftest's own
# decision. Each control records its name; the selftest compares the names it
# ran with EXPECTED_CONTROL_NAMES, so a control that is removed, repeated,
# swapped for another or added names the control in its message.
EXPECTED_CONTROL_NAMES = (
    "MATCH control",
    "COUNT-MISMATCH control",
    "NAME-MISMATCH control",
    "EMPTY-HEADER control",
    "EMPTY-CLASSIFIER control",
    "harness verdicts",
    "compare_driver_names verdicts",
    "run_real verdicts",
    "main dispatch verdicts",
    "entry point verdicts",
)
_CONTROLS_RUN: list = []
_SELFTEST_RC = None


def _record(name: str) -> None:
    _CONTROLS_RUN.append(name)


def _run_gate(action):
    import contextlib
    import io

    out, err = io.StringIO(), io.StringIO()
    exit_code = None
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        try:
            action()
        except SystemExit as exc:
            exit_code = exc.code
        except Exception as exc:  # a crash is a verdict too, named in the message
            exit_code = f"exception {type(exc).__name__}"
    return exit_code, out.getvalue(), err.getvalue()


def _capture(action, *args):
    import contextlib
    import io

    out, err = io.StringIO(), io.StringIO()
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        result = action(*args)
    return result, out.getvalue(), err.getvalue()


def _selftest_expect(label: str, action, expected_code, expected_out: str, expected_err: str) -> bool:
    code, out, err = _run_gate(action)
    if code != expected_code or out != expected_out or err != expected_err:
        print(
            f"{SCRIPT_NAME} --selftest: FALHOU: {label} (code={code}, expected {expected_code}, "
            f"out={out!r}, err={err!r})",
            file=sys.stderr,
        )
        return False
    return True


def _is_refusal(accepted, err_text: str, label: str) -> bool:
    return accepted is False and err_text.startswith(f"{SCRIPT_NAME} --selftest: FALHOU: {label} (")


def _cases_pinned(label: str, cases: tuple, expected: int) -> bool:
    if len(cases) != expected:
        print(f"{SCRIPT_NAME} --selftest: FALHOU: {label} has {len(cases)} cases, expected {expected}",
              file=sys.stderr)
        return False
    return True


def _run_cases(label: str, cases: tuple, expected_count: int) -> bool:
    if not _cases_pinned(label, cases, expected_count):
        return False
    results = [_selftest_expect(case_label, action, *expected) for case_label, action, *expected in cases]
    if not all(results):
        return False
    print(f"selftest: {label} verdicts OK ({len(cases)} cases)")
    return True


def selftest_verdict(names_run: list, verdicts: list) -> int:
    missing = [name for name in EXPECTED_CONTROL_NAMES if name not in names_run]
    unexpected = [name for name in names_run if name not in EXPECTED_CONTROL_NAMES]
    repeated = [name for name in EXPECTED_CONTROL_NAMES if names_run.count(name) > 1]
    if missing or unexpected or repeated:
        parts = []
        if missing:
            parts.append(f"missing: {', '.join(missing)}")
        if unexpected:
            parts.append(f"unexpected: {', '.join(unexpected)}")
        if repeated:
            parts.append(f"repeated: {', '.join(repeated)}")
        print(f"{SCRIPT_NAME} --selftest: FALHOU (selftest controls {'; '.join(parts)})", file=sys.stderr)
        return 1
    if not all(verdicts):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (see above)", file=sys.stderr)
        return 1
    print(f"{SCRIPT_NAME} --selftest: all {len(names_run)} controls OK")
    return 0


def selftest_harness_verdicts() -> bool:
    _record("harness verdicts")

    # Known-bad inputs for the verdict helpers themselves: each must answer
    # False and name the field that differs, and the good cases must pass.
    # A failing check prints its own label, so the ctest FALHOU names it.
    def refused(label, action, expected_code, expected_out, expected_err):
        accepted, _out, err = _capture(_selftest_expect, label, action, expected_code, expected_out, expected_err)
        return _is_refusal(accepted, err, label)

    def refused_count(label, cases, expected, message):
        accepted, _out, err = _capture(_cases_pinned, label, cases, expected)
        return (accepted, err) == (False, message)

    def boom():
        fail("boom")

    good = (("probe case", boom, 1, "", "check_drm_driver_table.py: boom\n"),)
    bad = (("probe case", boom, 2, "", "check_drm_driver_table.py: boom\n"),)
    ok_run, ok_out, ok_err = _capture(_run_cases, "probe", good, 1)
    count_run, _count_out, count_err = _capture(_run_cases, "probe", good, 2)
    case_run, case_out, case_err = _capture(_run_cases, "probe", bad, 1)
    names_ok = _capture(selftest_verdict, list(EXPECTED_CONTROL_NAMES), [True] * 5)
    names_missing = _capture(selftest_verdict, [n for n in EXPECTED_CONTROL_NAMES if n != "run_real verdicts"], [True] * 5)
    names_extra = _capture(selftest_verdict, list(EXPECTED_CONTROL_NAMES) + ["extra control"], [True] * 5)
    names_repeated = _capture(selftest_verdict, list(EXPECTED_CONTROL_NAMES) + ["MATCH control"], [True] * 5)
    names_swapped = _capture(
        selftest_verdict,
        [n for n in EXPECTED_CONTROL_NAMES if n != "run_real verdicts"] + ["compare_driver_names verdicts"],
        [True] * 5)
    fail_rc, fail_out, fail_err = _capture(
        selftest_verdict, list(EXPECTED_CONTROL_NAMES), [True, False, True, True, True])
    checks = {
        "known-bad: wrong code": refused("known-bad: wrong code", boom, 2, "", "check_drm_driver_table.py: boom\n"),
        "known-bad: wrong out": refused("known-bad: wrong out", boom, 1, "x", "check_drm_driver_table.py: boom\n"),
        "known-bad: wrong err": refused("known-bad: wrong err", boom, 1, "", "x"),
        "known-good: exact match": _selftest_expect(
            "known-good: exact match", boom, 1, "", "check_drm_driver_table.py: boom\n") is True,
        "known-bad: count below": refused_count(
            "known-bad: count below", (1, 2), 3,
            "check_drm_driver_table.py --selftest: FALHOU: known-bad: count below has 2 cases, expected 3\n"),
        "known-bad: count above": refused_count(
            "known-bad: count above", (1, 2, 3), 2,
            "check_drm_driver_table.py --selftest: FALHOU: known-bad: count above has 3 cases, expected 2\n"),
        "known-good: count": _cases_pinned("known-good: count", (1, 2, 3), 3) is True,
        "refusal needs a False verdict": _is_refusal(True, f"{SCRIPT_NAME} --selftest: FALHOU: p (", "p") is False,
        "refusal needs an empty message": _is_refusal(False, "", "p") is False,
        "refusal with both": _is_refusal(False, f"{SCRIPT_NAME} --selftest: FALHOU: p (", "p") is True,
        "probe run ok line": (ok_run, ok_out, ok_err) == (True, "selftest: probe verdicts OK (1 cases)\n", ""),
        "probe count line": (count_run, count_err)
        == (False, "check_drm_driver_table.py --selftest: FALHOU: probe has 1 cases, expected 2\n"),
        "probe case refused": (case_run, case_out, _is_refusal(False, case_err, "probe case")) == (False, "", True),
        "names all present": names_ok == (0, "check_drm_driver_table.py --selftest: all 10 controls OK\n", ""),
        "names missing": names_missing[0] == 1 and names_missing[1] == ""
        and names_missing[2] == "check_drm_driver_table.py --selftest: FALHOU (selftest controls missing: run_real verdicts)\n",
        "names unexpected": names_extra[0] == 1 and names_extra[1] == ""
        and names_extra[2] == "check_drm_driver_table.py --selftest: FALHOU (selftest controls unexpected: extra control)\n",
        "names repeated": names_repeated[0] == 1 and names_repeated[1] == ""
        and names_repeated[2] == "check_drm_driver_table.py --selftest: FALHOU (selftest controls repeated: MATCH control)\n",
        "names swapped": names_swapped[0] == 1 and names_swapped[1] == ""
        and names_swapped[2] == "check_drm_driver_table.py --selftest: FALHOU (selftest controls missing: "
        "run_real verdicts; repeated: compare_driver_names verdicts)\n",
        "verdict false gives rc 1": (fail_rc, fail_out, fail_err)
        == (1, "", "check_drm_driver_table.py --selftest: FALHOU (see above)\n"),
    }
    failed = [label for label, ok in checks.items() if ok is not True]
    if failed:
        print(f"{SCRIPT_NAME} --selftest: FALHOU (harness check: {'; '.join(failed)})", file=sys.stderr)
        return False
    return True


def selftest_compare_verdicts() -> bool:
    _record("compare_driver_names verdicts")

    def compare(header_names, classifier_names):
        return lambda: compare_driver_names("L", header_source(header_names), classifier_source(classifier_names))

    cases = (
        # Real driver names carry digits, "-" and "_" (i915, nvidia-drm, virtio_gpu).
        ("names with digit, dash and underscore match",
         compare(["virtio_gpu", "i915", "nvidia-drm"], ["nvidia-drm", "i915", "virtio_gpu"]), None,
         "check_drm_driver_table.py: L: header=3 classificador=3\n"
         "ok (L): the same 3 driver(s) named on both sides.\n", ""),
        ("one name matches", compare(["amdgpu"], ["amdgpu"]), None,
         "check_drm_driver_table.py: L: header=1 classificador=1\n"
         "ok (L): the same 1 driver(s) named on both sides.\n", ""),
        ("empty header", compare([], ["amdgpu"]), 1,
         "check_drm_driver_table.py: L: header=0 classificador=1\n",
         "check_drm_driver_table.py: L: GLINTFX-DRM-DRIVER-TABLE line missing or empty - non-empty scan required (GL-40)\n"),
        ("empty classifier", compare(["amdgpu"], []), 1,
         "check_drm_driver_table.py: L: header=1 classificador=0\n",
         'check_drm_driver_table.py: L: no facts.driver == "..." comparisons found - non-empty scan required (GL-40)\n'),
        # Eight names given in reverse order: set iteration order differs between processes, so a
        # listing that drops sorted() must fail these two cases, not pass by chance.
        ("only in the table",
         compare(["amdgpu", "xe", "vc4", "tegra", "radeon", "panfrost", "nouveau", "msm", "i915"], ["amdgpu"]), 1,
         "check_drm_driver_table.py: L: header=9 classificador=1\n",
         "check_drm_driver_table.py: L: driver name(s) mismatch - in the table but NOT branched on: "
         "i915 msm nouveau panfrost radeon tegra vc4 xe\n"),
        ("only branched on",
         compare(["amdgpu"], ["amdgpu", "xe", "vc4", "tegra", "radeon", "panfrost", "nouveau", "msm", "i915"]), 1,
         "check_drm_driver_table.py: L: header=1 classificador=9\n",
         "check_drm_driver_table.py: L: driver name(s) mismatch - branched on but NOT in the table: "
         "i915 msm nouveau panfrost radeon tegra vc4 xe\n"),
        ("both sides differ", compare(["amdgpu", "xe"], ["amdgpu", "i915"]), 1,
         "check_drm_driver_table.py: L: header=2 classificador=2\n",
         "check_drm_driver_table.py: L: driver name(s) mismatch - in the table but NOT branched on: xe; "
         "branched on but NOT in the table: i915\n"),
    )
    return _run_cases("compare_driver_names", cases, 7)


def selftest_run_real_verdicts() -> bool:
    import os
    import shutil
    import tempfile

    _record("run_real verdicts")
    scratch = Path(tempfile.mkdtemp(prefix="glintfx-drm-driver-table-selftest-", dir=os.environ.get("TMPDIR")))
    header_path = scratch / "include" / "glintfx" / "platform" / "gl" / "gpu.hpp"
    classifier_path = scratch / "src" / "platform" / "wayland" / "drm_gpu_kind.cpp"

    def with_header():
        header_path.parent.mkdir(parents=True, exist_ok=True)
        header_path.write_text(header_source(["amdgpu"]), encoding="utf-8")
        run_real(scratch)

    def with_both():
        classifier_path.parent.mkdir(parents=True, exist_ok=True)
        classifier_path.write_text(classifier_source(["amdgpu"]), encoding="utf-8")
        run_real(scratch)

    cases = (
        ("run_real without gpu.hpp", lambda: run_real(scratch), 1, "",
         f"check_drm_driver_table.py: gpu.hpp not found: {header_path}\n"),
        ("run_real without drm_gpu_kind.cpp", with_header, 1, "",
         f"check_drm_driver_table.py: drm_gpu_kind.cpp not found: {classifier_path}\n"),
        ("run_real with both files", with_both, None,
         "check_drm_driver_table.py: real tree: header=1 classificador=1\n"
         "ok (real tree): the same 1 driver(s) named on both sides.\n", ""),
    )
    try:
        return _run_cases("run_real", cases, 3)
    finally:
        shutil.rmtree(scratch, ignore_errors=True)


def _selftest_dispatch_trap() -> None:
    raise RuntimeError("main() dispatched to the selftest")


def selftest_main_usage_verdict() -> bool:
    # main() must send a source dir to run_real(), and only --selftest to
    # the selftest; the trap turns a wrong dispatch into a named verdict.
    import os
    import shutil
    import tempfile

    _record("main dispatch verdicts")
    scratch = Path(tempfile.mkdtemp(prefix="glintfx-drm-driver-table-main-", dir=os.environ.get("TMPDIR")))
    header_path = scratch / "include" / "glintfx" / "platform" / "gl" / "gpu.hpp"
    classifier_path = scratch / "src" / "platform" / "wayland" / "drm_gpu_kind.cpp"
    header_path.parent.mkdir(parents=True)
    header_path.write_text(header_source(["amdgpu"]), encoding="utf-8")
    classifier_path.parent.mkdir(parents=True)
    classifier_path.write_text(classifier_source(["amdgpu"]), encoding="utf-8")
    usage = "check_drm_driver_table.py: usage: check_drm_driver_table.py <glintfx-source-dir> | --selftest\n"

    def argv_action(argv):
        def run():
            sys.argv = argv
            main()

        return run

    cases = (
        ("main without arguments", argv_action([SCRIPT_NAME]), 1, "", usage),
        ("main with two arguments", argv_action([SCRIPT_NAME, str(scratch), str(scratch)]), 1, "", usage),
        ("main with --selftest", argv_action([SCRIPT_NAME, "--selftest"]), "exception RuntimeError", "", ""),
        ("main with a source dir", argv_action([SCRIPT_NAME, str(scratch)]), None,
         "check_drm_driver_table.py: real tree: header=1 classificador=1\n"
         "ok (real tree): the same 1 driver(s) named on both sides.\n", ""),
    )
    saved_argv, saved_selftest = sys.argv, globals()["selftest"]
    globals()["selftest"] = _selftest_dispatch_trap
    try:
        return _run_cases("main dispatch", cases, 4)
    finally:
        sys.argv = saved_argv
        globals()["selftest"] = saved_selftest
        shutil.rmtree(scratch, ignore_errors=True)


def run_entry() -> int:
    # The process entry point, as a function so a control can drive it in
    # process: main() runs the selftest, which sets _SELFTEST_RC; a --selftest
    # run without a verdict is a failure, never a silent pass.
    main()
    if "--selftest" not in sys.argv[1:]:
        return 0
    if _SELFTEST_RC is None:
        print(f"{SCRIPT_NAME}: FALHOU: --selftest did not run the selftest", file=sys.stderr)
        return 1
    return _SELFTEST_RC


def selftest_entry_point_verdicts() -> bool:
    _record("entry point verdicts")
    saved_argv, saved_selftest, saved_rc = sys.argv, globals()["selftest"], globals()["_SELFTEST_RC"]
    saved_main = globals()["main"]
    sys.argv = [SCRIPT_NAME, "--selftest"]
    try:
        def silent_no_verdict():
            pass

        globals()["selftest"] = silent_no_verdict
        globals()["_SELFTEST_RC"] = None
        no_verdict = _capture(run_entry)

        def sentinel_fail():
            globals()["_SELFTEST_RC"] = 1

        globals()["selftest"] = sentinel_fail
        globals()["_SELFTEST_RC"] = None
        verdict_fail = _capture(run_entry)

        def sentinel_pass():
            globals()["_SELFTEST_RC"] = 0

        globals()["selftest"] = sentinel_pass
        globals()["_SELFTEST_RC"] = None
        verdict_pass = _capture(run_entry)

        globals()["main"] = lambda: None
        sys.argv = [SCRIPT_NAME, "some-dir"]
        globals()["_SELFTEST_RC"] = None
        not_selftest = _capture(run_entry)
        sys.argv = ["--selftest"]
        globals()["_SELFTEST_RC"] = None
        flag_as_script_name = _capture(run_entry)
    finally:
        sys.argv = saved_argv
        globals()["selftest"] = saved_selftest
        globals()["_SELFTEST_RC"] = saved_rc
        globals()["main"] = saved_main
    return (
        (not_selftest[0], not_selftest[1], not_selftest[2]) == (0, "", "")
        and (flag_as_script_name[0], flag_as_script_name[1], flag_as_script_name[2]) == (0, "", "")
        and
        (no_verdict[0], no_verdict[1], no_verdict[2])
        == (1, "", "check_drm_driver_table.py: FALHOU: --selftest did not run the selftest\n")
        and (verdict_fail[0], verdict_fail[1], verdict_fail[2]) == (1, "", "")
        and (verdict_pass[0], verdict_pass[1], verdict_pass[2]) == (0, "", "")
    )


def selftest() -> None:
    global _SELFTEST_RC
    expect_pass_names = ("MATCH control", "COUNT-MISMATCH control", "NAME-MISMATCH control",
                         "EMPTY-HEADER control", "EMPTY-CLASSIFIER control")

    _record(expect_pass_names[0])
    expect_pass("MATCH control", ["amdgpu", "i915"], ["amdgpu", "i915"])

    _record(expect_pass_names[1])
    expect_fail("COUNT-MISMATCH control", ["amdgpu"], ["amdgpu", "i915"])

    _record(expect_pass_names[2])
    expect_fail("NAME-MISMATCH control", ["amdgpu", "xe"], ["amdgpu", "i915"])

    _record(expect_pass_names[3])
    expect_fail("EMPTY-HEADER control", [], ["amdgpu"])

    _record(expect_pass_names[4])
    expect_fail("EMPTY-CLASSIFIER control", ["amdgpu"], [])

    verdicts = [
        selftest_harness_verdicts(),
        selftest_compare_verdicts(),
        selftest_run_real_verdicts(),
        selftest_main_usage_verdict(),
        selftest_entry_point_verdicts(),
    ]
    _SELFTEST_RC = selftest_verdict(_CONTROLS_RUN, verdicts)
    sys.exit(_SELFTEST_RC)


def main() -> None:
    if len(sys.argv) == 2 and sys.argv[1] == "--selftest":
        selftest()
        return

    if len(sys.argv) != 2:
        fail("usage: check_drm_driver_table.py <glintfx-source-dir> | --selftest")

    run_real(Path(sys.argv[1]))


if __name__ == "__main__":
    sys.exit(run_entry())
