#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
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
# tables of compare_driver_names, run_real and main (nine controls in all,
# SELFTEST_EXPECTED_CONTROLS) -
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
# and run_real(), the passing ones included. Removing one of them trips the
# floor.
SELFTEST_EXPECTED_CONTROLS = 9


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


def _cases_pinned(label: str, cases: tuple, expected: int) -> bool:
    if len(cases) != expected:
        print(f"{SCRIPT_NAME} --selftest: FALHOU: {label} has {len(cases)} cases, expected {expected}",
              file=sys.stderr)
        return False
    return True


def selftest_harness_verdicts() -> bool:
    # Known-bad inputs for the verdict helpers themselves: each must answer
    # False and name the field that differs, and the good case must pass.
    import contextlib
    import io

    def refuses(label, action, expected_code, expected_out, expected_err):
        err = io.StringIO()
        with contextlib.redirect_stderr(err):
            accepted = _selftest_expect(label, action, expected_code, expected_out, expected_err)
        return accepted is False and err.getvalue().startswith(f"{SCRIPT_NAME} --selftest: FALHOU: {label} (")

    def refuses_count(label, cases, expected):
        err = io.StringIO()
        with contextlib.redirect_stderr(err):
            accepted = _cases_pinned(label, cases, expected)
        return accepted is False and err.getvalue() == (
            f"{SCRIPT_NAME} --selftest: FALHOU: {label} has 2 cases, expected 3\n"
        )

    def boom():
        fail("boom")

    checks = [
        refuses("known-bad: wrong code", boom, 2, "", "check_drm_driver_table.py: boom\n"),
        refuses("known-bad: wrong out", boom, 1, "x", "check_drm_driver_table.py: boom\n"),
        refuses("known-bad: wrong err", boom, 1, "", "x"),
        _selftest_expect("known-good: exact match", boom, 1, "", "check_drm_driver_table.py: boom\n") is True,
        refuses_count("known-bad: count", (1, 2), 3),
        _cases_pinned("known-good: count", (1, 2, 3), 3) is True,
    ]
    if not all(checks):
        return False
    print(f"selftest: harness verdicts OK ({len(checks)} cases)")
    return True


def selftest_compare_verdicts() -> bool:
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
    if not _cases_pinned("compare verdict table", cases, 7):
        return False
    results = [_selftest_expect(label, *case) for label, *case in cases]
    if not all(results):
        return False
    print(f"selftest: compare_driver_names verdicts OK ({len(cases)} cases)")
    return True


def selftest_run_real_verdicts() -> bool:
    import os
    import shutil
    import tempfile

    scratch = Path(tempfile.mkdtemp(prefix="glintfx-drm-driver-table-selftest-", dir=os.environ.get("TMPDIR")))
    header_path = scratch / "include" / "glintfx" / "platform" / "gl" / "gpu.hpp"
    classifier_path = scratch / "src" / "platform" / "wayland" / "drm_gpu_kind.cpp"
    try:
        no_header = _selftest_expect(
            "run_real without gpu.hpp", lambda: run_real(scratch), 1, "",
            f"check_drm_driver_table.py: gpu.hpp not found: {header_path}\n",
        )
        header_path.parent.mkdir(parents=True)
        header_path.write_text(header_source(["amdgpu"]), encoding="utf-8")
        no_classifier = _selftest_expect(
            "run_real without drm_gpu_kind.cpp", lambda: run_real(scratch), 1, "",
            f"check_drm_driver_table.py: drm_gpu_kind.cpp not found: {classifier_path}\n",
        )
        classifier_path.parent.mkdir(parents=True)
        classifier_path.write_text(classifier_source(["amdgpu"]), encoding="utf-8")
        both = _selftest_expect(
            "run_real with both files", lambda: run_real(scratch), None,
            "check_drm_driver_table.py: real tree: header=1 classificador=1\n"
            "ok (real tree): the same 1 driver(s) named on both sides.\n", "",
        )
    finally:
        shutil.rmtree(scratch, ignore_errors=True)
    if not (no_header and no_classifier and both):
        return False
    print("selftest: run_real verdicts OK (3 cases)")
    return True


def _selftest_dispatch_trap() -> None:
    raise RuntimeError("main() dispatched to the selftest")


def selftest_main_usage_verdict() -> bool:
    # main() must send a source dir to run_real(), and only --selftest to
    # the selftest; the trap turns a wrong dispatch into a named verdict.
    import os
    import shutil
    import tempfile

    scratch = Path(tempfile.mkdtemp(prefix="glintfx-drm-driver-table-main-", dir=os.environ.get("TMPDIR")))
    header_path = scratch / "include" / "glintfx" / "platform" / "gl" / "gpu.hpp"
    classifier_path = scratch / "src" / "platform" / "wayland" / "drm_gpu_kind.cpp"
    header_path.parent.mkdir(parents=True)
    header_path.write_text(header_source(["amdgpu"]), encoding="utf-8")
    classifier_path.parent.mkdir(parents=True)
    classifier_path.write_text(classifier_source(["amdgpu"]), encoding="utf-8")
    usage = "check_drm_driver_table.py: usage: check_drm_driver_table.py <glintfx-source-dir> | --selftest\n"
    cases = (
        ("main without arguments", [SCRIPT_NAME], 1, "", usage),
        ("main with two arguments", [SCRIPT_NAME, str(scratch), str(scratch)], 1, "", usage),
        ("main with --selftest", [SCRIPT_NAME, "--selftest"], "exception RuntimeError", "", ""),
        ("main with a source dir", [SCRIPT_NAME, str(scratch)], None,
         "check_drm_driver_table.py: real tree: header=1 classificador=1\n"
         "ok (real tree): the same 1 driver(s) named on both sides.\n", ""),
    )
    if not _cases_pinned("main dispatch table", cases, 4):
        return False
    saved_argv, saved_selftest = sys.argv, globals()["selftest"]
    globals()["selftest"] = _selftest_dispatch_trap
    try:
        results = []
        for label, argv, *expected in cases:
            sys.argv = argv
            results.append(_selftest_expect(label, main, *expected))
    finally:
        sys.argv = saved_argv
        globals()["selftest"] = saved_selftest
        shutil.rmtree(scratch, ignore_errors=True)
    ok = len(results) == len(cases) and all(results)
    if ok:
        print(f"selftest: main dispatch verdicts OK ({len(cases)} cases)")
    return ok


def selftest() -> None:
    controls = 0

    expect_pass("MATCH control", ["amdgpu", "i915"], ["amdgpu", "i915"])
    controls += 1

    expect_fail("COUNT-MISMATCH control", ["amdgpu"], ["amdgpu", "i915"])
    controls += 1

    expect_fail("NAME-MISMATCH control", ["amdgpu", "xe"], ["amdgpu", "i915"])
    controls += 1

    expect_fail("EMPTY-HEADER control", [], ["amdgpu"])
    controls += 1

    expect_fail("EMPTY-CLASSIFIER control", ["amdgpu"], [])
    controls += 1

    verdicts = [
        selftest_harness_verdicts(),
        selftest_compare_verdicts(),
        selftest_run_real_verdicts(),
        selftest_main_usage_verdict(),
    ]
    controls += len(verdicts)
    if controls != SELFTEST_EXPECTED_CONTROLS:
        print(
            f"{SCRIPT_NAME} --selftest: FALHOU (selftest floor: {controls} run, "
            f"{SELFTEST_EXPECTED_CONTROLS} expected)",
            file=sys.stderr,
        )
        sys.exit(1)
    if not all(verdicts):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (see above)", file=sys.stderr)
        sys.exit(1)

    print(f"{SCRIPT_NAME} --selftest: all {controls} controls OK")


def main() -> None:
    if len(sys.argv) == 2 and sys.argv[1] == "--selftest":
        selftest()
        return

    if len(sys.argv) != 2:
        fail("usage: check_drm_driver_table.py <glintfx-source-dir> | --selftest")

    run_real(Path(sys.argv[1]))


if __name__ == "__main__":
    main()
