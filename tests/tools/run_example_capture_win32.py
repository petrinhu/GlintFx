#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# run_example_capture_win32.py - DEMO-1 D5b (D-W8-75, and D-W8-125 to D-W8-128 of
# /var/tmp/cto-w8/plano-d5b.md), opened to every example by R2D-SHAPES S6 (D-W8-1081): the DRIVER of the
# Windows capture of one example, named on the command line and looked up in the closed table EXAMPLES
# below. Test tooling, not product code. Standard library only (GL-07). Python, not sh: the Windows CI has
# no sh.
#
# It runs tests/tools/win32_window_capture.cpp's tool, which launches the example, waits for the
# example's ready line, reads the window by PrintWindow and by BitBlt of the screen and leaves one
# capture pair per mechanism. Then it judges on the host:
#   1. the tool's exit code AND its last `veredito:` line must agree (win32_capture_protocol.py). Exit 0
#      with a rejection line, or with no line, is INCOERENTE; exit 10 to 15 is the verdict it names, or
#      INCOERENTE when the line says another; 1, 2, 124 and 127 are failures; any other code is
#      CODIGO_DESCONHECIDO. Only exit 0 with an agreeing line goes on to the captures;
#   2. exactly ONE pair per mechanism under <out>/<example>/capture/;
#   3. per mechanism: the size read from the pair's .meta (by raw_to_png.py's own parser) must be 640x480
#      (D-W8-72); raw_to_png.py turns the pair into a PNG under <out>/<example>/png/ (the artifact a
#      human looks at); ONLY with the right size, image_probe.py probes that PNG with the example's static
#      probe file and must report exactly the count the table fixes, none failed (first_window 12,
#      D-W8-72; shapes, textures and sprite_shadows: the count of EXAMPLES below, D-W8-1083, R2D-TEXTURE T7
#      and R2D-SPRITE-SHADE H5);
#   4. the alpha: the screen capture is XRGB8888 and carries none; raw_to_png.py gives it 255, so the
#      probes' FF passes without measuring anything. The driver prints
#      `MEASURED <example>.capture_alpha_compared=0` on EVERY run, so the absence is counted.
# The window title and the ready line are facts the EXAMPLE owns (examples/<example>/<example>.cpp); the
# selftest reads them in each example's source.
#
# USAGE: run_example_capture_win32.py <win32_window_capture.exe> <example> <example.exe> <out_dir>
#        run_example_capture_win32.py --selftest
# An example missing from the table is bad usage (exit 2). Exit 0 only when the capture passed.
#
# WHAT THIS DOES NOT PROVE (declared, L-43): the alpha of the screen capture (absent, counted); that the
# two captures show the same frame (the green square moves between them, so they are never compared);
# DPI scaling other than 96; the composition on a real GPU (the runner draws with Mesa llvmpipe).

import contextlib
import io
import re
import shutil
import subprocess
import sys
import tempfile
from dataclasses import dataclass, field
from pathlib import Path

from raw_to_png import CaptureError, parse_meta
from win32_capture_protocol import (
    MECHANISMS,
    PLAIN_FAILURE_CODES,
    VERDICT_LINE,
    VERDICT_NAME_BY_CODE,
    check_capture_pairs,
    line_agrees_with_code,
    verdict_line_prefix,
    verdict_name,
)
from win32_capture_process import KILL_GRACE_SECONDS, PROCESS_TIMEOUT_SECONDS, run_process

SCRIPT_NAME = "run_example_capture_win32.py"
TOOLS_DIR = Path(__file__).resolve().parent
REPO_ROOT = TOOLS_DIR.parent.parent
FIXTURES_DIR = REPO_ROOT / "tests" / "fixtures"
# THE BUDGETS: this driver owns them and hands them to the tool, so no default of the tool hides here.
PRESENT_BUDGET_MS = 30000
EXIT_BUDGET_MS = 10000
# Every scene is pre-registered at 640x480 (D-W8-72, D-W8-1083).
CAPTURE_SIZE = (640, 480)
OPTIONS_SOURCE = TOOLS_DIR / "window_capture_options.cpp"
PROBE_SUMMARY = re.compile(r"^image_probe\.py: probes=(\d+) failed=(\d+)$", re.MULTILINE)


@dataclass(frozen=True)
class example_facts:
    """Facts an example owns (D-W8-72, D-W8-73, D-W8-1083): its window title, the line it prints when its
    first frame is presented, its static probe file and the number of probes that file holds."""
    window_title: str
    ready_line: str
    probes_file: Path
    probe_count: int
    # APP-EXAMPLES L4b: the row's live Escape (--tap-escape), the exact line its run must print once, and whether its
    # frame is judged. Defaults: the static rows, judged by image, no line and no tap.
    tap_escape: bool = False
    expect_line: str = ""
    judge_image: bool = True


# The closed table of the examples this driver captures (D-W8-1081). The name is the directory the
# captures go to (D-W8-90) and the owner of the MEASURED line.
EXAMPLES = {
    "first_window": example_facts("GlintFx example: first window", "first_window: first frame presented",
                                  FIXTURES_DIR / "first_window_probes.txt", 12),
    "shapes": example_facts("GlintFx example: shapes", "shapes: first frame presented",
                            FIXTURES_DIR / "shapes_probes.txt", 80),
    "textures": example_facts("GlintFx example: textures", "textures: first frame presented",
                              FIXTURES_DIR / "textures_probes.txt", 89),
    "sprite_shadows": example_facts("GlintFx example: sprite shadows", "sprite_shadows: first frame presented",
                                    FIXTURES_DIR / "sprite_shadows_probes.txt", 17),
    "walk": example_facts("GlintFx example: walk", "walk: first frame presented",
                          FIXTURES_DIR / "walk_probes.txt", 2),
    # APP-EXAMPLES L3 on Windows: the finished scene, read after the harness's scene-ready line. The bar at the
    # fourth frame (L2) is Linux-only: the Windows capture lands at an instant it does not choose (plan section 7).
    "loading_screen": example_facts("GlintFx example: loading_screen", "loading_screen: scene ready",
                                    FIXTURES_DIR / "loading_screen_done_probes.txt", 15),
    "manual_loop": example_facts("GlintFx example: manual loop", "manual_loop: first frame presented",
                                 FIXTURES_DIR / "manual_loop_probes.txt", 11),
    # APP-EXAMPLES L4b on Windows: the same binary with no frame argument, Escape sent after its scene-ready line
    # (the executor's --tap-escape), and no image judged. Proven live by the CI run; the local selftest proves the
    # judge over the tool's output, not the tap.
    "loading_screen_escape": example_facts("GlintFx example: loading_screen", "loading_screen: scene ready",
                                           None, 0, tap_escape=True,
                                           expect_line="loading_screen: callbacks on_start=1 on_stop=1 "
                                                       "parts_loaded=8 quit_by=escape",
                                           judge_image=False),
}
MOTIVO_BY_STATUS = {"ran": "PRONTA", "failed": "FALHA_DE_EXEMPLO_OU_FERRAMENTA", "incoherent": "INCOERENTE",
                    "unknown": "CODIGO_DESCONHECIDO"}


@dataclass
class run_config:
    name: str
    tool: str
    example: str
    out_dir: Path
    window_title: str
    ready_line: str
    probes_file: Path
    probe_count: int
    capture_size: tuple = CAPTURE_SIZE
    tap_escape: bool = False
    expect_line: str = ""
    judge_image: bool = True


def config_for(name, tool, example, out_dir):
    """The run of the example `name` of the table; None when the table has no such example."""
    facts = EXAMPLES.get(name)
    if facts is None:
        return None
    return run_config(name=name, tool=tool, example=example, out_dir=Path(out_dir),
                      window_title=facts.window_title, ready_line=facts.ready_line,
                      probes_file=facts.probes_file, probe_count=facts.probe_count, tap_escape=facts.tap_escape,
                      expect_line=facts.expect_line, judge_image=facts.judge_image)


@dataclass
class example_result:
    status: str
    code: int
    motivo: str
    checks: dict = field(default_factory=dict)  # name -> exit code; filled only when status is "ran"

    def passed(self):
        return bool(self.checks) and all(rc == 0 for rc in self.checks.values())


def helper(script, *args):
    return [sys.executable, str(TOOLS_DIR / script), *args]


def report(output):
    sys.stdout.write(output if output.endswith("\n") or not output else output + "\n")


def example_dir(config):
    return config.out_dir / config.name


def alpha_not_compared_line(config):
    return f"MEASURED {config.name}.capture_alpha_compared=0"


def clean_example_output(config):
    """A reused out directory would hand the judge the PREVIOUS run's captures: <example>/ is removed
    before the tool runs, and nothing else under out_dir is touched (GODS_LAWS.md L-53)."""
    shutil.rmtree(example_dir(config), ignore_errors=True)


def tool_command(config):
    """The tool's own options (title, output, the two budgets, the ready line), then `--` and the example
    ALONE: no --frames, the example runs until the tool's WM_CLOSE (D-W8-73, D-W8-75)."""
    budgets = ["--present-budget-ms", str(PRESENT_BUDGET_MS), "--exit-budget-ms", str(EXIT_BUDGET_MS)]
    flags = ["--tap-escape"] if config.tap_escape else []
    return [config.tool, "--title", config.window_title, "--out", example_dir(config) / "capture", *budgets,
            "--ready-line", config.ready_line, *flags, "--", config.example]


def success_line_agrees(output):
    """Exit 0 agrees with the tool's output when its LAST `veredito:` line exists and names no verdict of
    the table: a ready window leaves its readiness line, and a rejection line under exit 0 is incoherent."""
    lines = VERDICT_LINE.findall(output)
    return bool(lines) and not any(lines[-1].startswith(verdict_line_prefix(name))
                                   for name in VERDICT_NAME_BY_CODE.values())


def classify_tool_run(code, output):
    """"ran" (exit 0, agreeing line); "refused" (exit 10 to 15 whose line names the same verdict);
    "incoherent" (a code whose line disagrees); "failed" (1, 2, 124, 127); "unknown" (anything else)."""
    if code == 0:
        return "ran" if success_line_agrees(output) else "incoherent"
    if code in VERDICT_NAME_BY_CODE:
        return "refused" if line_agrees_with_code(code, output) else "incoherent"
    return "failed" if code in PLAIN_FAILURE_CODES else "unknown"


def motivo_of(status, code):
    return verdict_name(code) if status == "refused" else MOTIVO_BY_STATUS[status]


def read_capture_size(capture_dir):
    """(width, height) of the one pair in capture_dir, from its .meta by raw_to_png.py's own parser; None
    when it cannot be read. The pair count was checked before."""
    try:
        raw = next(Path(capture_dir).glob("*.raw"))
        meta = parse_meta(raw.with_suffix(".meta").read_text())
    except (CaptureError, OSError, StopIteration, ValueError):
        return None
    return meta["width"], meta["height"]


def probe_verdict(code, output, expected):
    """0 only when image_probe.py exited 0 AND reported exactly `expected` probes, none failed: the count is
    the one the table fixes, so a shorter or a longer probe file is a failure, never a pass."""
    summary = PROBE_SUMMARY.search(output)
    if code != 0 or summary is None:
        return code or 1
    probes, failed = int(summary.group(1)), int(summary.group(2))
    return 0 if probes == expected and failed == 0 else 1


def probe_capture(config, mechanism, run):
    """image_probe.py over the PNG of the mechanism's one pair, judged by probe_verdict."""
    capture_dir = example_dir(config) / "capture" / mechanism
    png = example_dir(config) / "png" / mechanism / f"{next(capture_dir.glob('*.raw')).stem}.png"
    code, output = run(helper("image_probe.py", png, config.probes_file))
    report(output)
    return probe_verdict(code, output, config.probe_count)


def judge_mechanism(config, mechanism, run, checks):
    """The size from the .meta, the PNG for a human, and the probes ONLY when the size is right and the PNG
    exists (D-W8-72: a capture of the wrong size is refused before any probe)."""
    capture_dir = example_dir(config) / "capture" / mechanism
    size = read_capture_size(capture_dir)
    shown = "ilegivel" if size is None else f"{size[0]}x{size[1]}"
    print(f"{SCRIPT_NAME}: {mechanism} tamanho={shown} esperado={config.capture_size[0]}x{config.capture_size[1]}")
    checks[f"size_{mechanism}"] = 0 if size == config.capture_size else 1
    code, output = run(helper("raw_to_png.py", capture_dir, example_dir(config) / "png" / mechanism))
    report(output)
    checks[f"png_{mechanism}"] = code
    if checks[f"size_{mechanism}"] != 0 or code != 0:
        return
    checks[f"probes_{mechanism}"] = probe_capture(config, mechanism, run)


def judge_captures(config, run, checks):
    """Exactly one pair per mechanism, then each mechanism judged on its own (an escape row, judge_image False, has
    no frame to judge: its pairs are counted and that is all)."""
    checks["pairs"] = check_capture_pairs(example_dir(config) / "capture", SCRIPT_NAME)
    if checks["pairs"] != 0 or not config.judge_image:
        return
    for mechanism in MECHANISMS:
        judge_mechanism(config, mechanism, run, checks)


def run_example(config, run=run_process):
    """The whole run: clean, the tool, the classification, the captures (only when the tool vouched for
    them), then the verdict line and the MEASURED line, both printed on EVERY run."""
    clean_example_output(config)
    code, output = run(tool_command(config))
    report(output)
    status = classify_tool_run(code, output)
    result = example_result(status, code, motivo_of(status, code))
    if status == "ran":
        judge_captures(config, run, result.checks)
        if config.expect_line:
            # exactly once: a missing line (an example that quit without the Escape) and a repeated one both fail
            result.checks["expect_line"] = 0 if output.splitlines().count(config.expect_line) == 1 else 1
    print(f"{SCRIPT_NAME}: verdict exemplo={config.name} motivo={result.motivo} codigo={code} status={status} "
          f"checks={result.checks} {'OK' if result.passed() else 'REPROVADO'}")
    print(alpha_not_compared_line(config))
    return result.passed()


def parse_args(args):
    if len(args) != 4 or not all(args):
        return None
    return config_for(args[1], args[0], args[2], args[3])


def real_main(args):
    config = parse_args(args)
    if config is None:
        print(f"usage: {SCRIPT_NAME} <win32_window_capture.exe> <example> <example.exe> <out_dir>  |  --selftest"
              f"  (examples: {', '.join(EXAMPLES)})", file=sys.stderr)
        return 2
    config.out_dir.mkdir(parents=True, exist_ok=True)
    return 0 if run_example(config) else 1


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        # The controls live beside the driver (CAPTURE-DRIVER-SPLIT, D-W8-178), loaded only here.
        from run_example_capture_win32_selftest import selftest_main
        selftest_main()
    else:
        sys.exit(real_main(args))


if __name__ == "__main__":
    main()
