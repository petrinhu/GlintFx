#!/usr/bin/env sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# run_example_capture.sh - DEMO-1 D3 (D-W8-74, D-W8-81, D-W8-90 of /var/tmp/cto-w8/plano-demo1-v2.md; D-W8-138 of
# /var/tmp/cto-w8/plano-d3.md), opened to every example by R2D-SHAPES S6 (D-W8-1081): the DRIVER of the Linux capture
# of one example, named on the command line and looked up in the closed table of example_facts below.
#
# Inside the already-running test container it starts a capture relay (capture_relay_session.sh, the run named after
# the example), runs the INSTALLED example `<example> --frames <N>` through it under `timeout` (an example that never
# exits is killed and reported, D-W8-81), copies the capture out with `docker cp`, and judges on the host:
#   1. the example's exit code (0; timeout's 124 is the overrun, the driver's exit 3);
#   2. tests/tools/raw_to_png.py: exactly ONE image, and its size is 640x480 (D-W8-72) BEFORE any probe;
#   3. tests/tools/image_probe.py over that image, once per probe file of the example, each with exactly the number
#      of probes the table fixes and none failed. first_window: the 12 static probes
#      (tests/fixtures/first_window_probes.txt) and the 9 edge probes of the 30th drawn frame
#      (tests/fixtures/first_window_probes_frames30.txt). shapes: the probes of its static scene
#      (tests/fixtures/shapes_probes.txt, D-W8-1083; the count is in the table below). textures: the probes of
#      its static scene (tests/fixtures/textures_probes.txt, R2D-TEXTURE T7; the count is in the table below).
#      sprite_shadows: the probes of its static scene (tests/fixtures/sprite_shadows_probes.txt, R2D-SPRITE-SHADE
#      H5; the count is in the table below). walk: the probes of its scene with no keys (tests/fixtures/walk_probes.txt).
# Output under <out-directory>/<example>/ (D-W8-90). The verdict line is always printed.
#
# USAGE: run_example_capture.sh [--env NAME=VALUE ...] <example> <container> <out-directory>
#        run_example_capture.sh --selftest   (no container: run_example_capture_selftest.sh, loaded below)
# --env is passed to exec_fixture.sh (the asan leg's runtime options). An example missing from the table is bad usage.
# loading_screen_escape (APP-EXAMPLES L4b): the same binary run without --frames, Escape sent live by example_escape_tap
# until it exits; judged by exit 0 and the exact line with quit_by=escape, no image judge.
# EXIT: 0 passed; 3 the example did not exit within its budget; 1 any other failure; 2 bad usage.
#
# WHAT THIS DOES NOT PROVE (declared, L-43): the composition KWin does after the commit (the capture is the buffer the
# client hands over, D-W8-20); the Windows capture (run_example_capture_win32.py); another Mesa than the image's.

set -eu

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
readonly SCRIPT_DIR REPO_ROOT
readonly TOOLS_DIR="$REPO_ROOT/tests/tools"
readonly FIXTURES_DIR="$REPO_ROOT/tests/fixtures"
# shellcheck disable=SC2034 # read by capture_relay_session.sh, loaded on the next lines: the name of this caller.
readonly RELAY_SESSION_CALLER="run_example_capture"

# shellcheck source=capture_relay_session.sh
. "$SCRIPT_DIR/capture_relay_session.sh"
# shellcheck source=run_check.sh
. "$SCRIPT_DIR/run_check.sh"

readonly EXAMPLE_BUDGET_SECONDS=60     # D-W8-81, fixed before any measurement; the same for every example
readonly EXAMPLE_KILL_GRACE_SECONDS=5  # timeout -k: an example that ignores TERM is killed 5 s later
readonly EXIT_OVERRUN=3
# The pause between two Escape taps of the live row (APP-EXAMPLES L4b). The selftest shortens it; the real run keeps 1 s.
: "${ESCAPE_TAP_PERIOD_SECONDS:=1}"
readonly CAPTURE_SIZE="640x480"

# example_facts <example>: the closed table of the examples this driver captures (D-W8-1081). Sets EXAMPLE_NAME (the
# relay socket glintfx-cap-<name>, the binary in the image, the output <out>/<name>), EXAMPLE_FRAMES (the drawn frame
# the capture keeps) and PROBE_SETS, one "<label>:<file>:<count>" word per probe file of tests/fixtures/. Returns 1, and
# sets nothing, for a name that is not in the table.
example_facts() {
    row_expect=""
    # Defaults: the image is judged, the example runs with its frame argument, and no ready line is waited for.
    EXAMPLE_JUDGE_IMAGE=1
    EXAMPLE_LIVE_ESCAPE=0
    EXAMPLE_READY_LINE=""
    case "$1" in
        first_window)
            EXAMPLE_FRAMES=30  # D-W8-79: the 30th drawn frame is the one the edge probes read
            PROBE_SETS="estaticas:first_window_probes.txt:12 frames30:first_window_probes_frames30.txt:9" ;;
        shapes)
            # D-W8-1083: the scene is the same in every frame. The probes read the one image the capture keeps, the
            # 30th drawn frame, as for first_window (D-W8-79): they prove that frame, not each of the 30.
            EXAMPLE_FRAMES=30
            PROBE_SETS="estaticas:shapes_probes.txt:80" ;;
        textures)
            # R2D-TEXTURE T7: a static scene too, read on the 30th drawn frame, as for shapes.
            EXAMPLE_FRAMES=30
            PROBE_SETS="estaticas:textures_probes.txt:89" ;;
        sprite_shadows)
            # R2D-SPRITE-SHADE H5: a static scene too, read on the 30th drawn frame, as for shapes.
            EXAMPLE_FRAMES=30
            PROBE_SETS="estaticas:sprite_shadows_probes.txt:17" ;;
        walk)
            # walk: a static scene while no key is sent; read on the 30th drawn frame, as for sprite_shadows.
            EXAMPLE_FRAMES=30
            PROBE_SETS="estaticas:walk_probes.txt:2" ;;
        loading_screen)
            # APP-EXAMPLES L2: the bar at its fourth drawn frame (K = 8, four parts shown). Read on frame 4, not 30.
            EXAMPLE_FRAMES=4
            PROBE_SETS="estaticas:loading_screen_probes.txt:17"
            row_expect="loading_screen: callbacks on_start=1 on_render=4 on_stop=1 parts_loaded=4" ;;
        loading_screen_done)
            # APP-EXAMPLES L3: the SAME binary as loading_screen, read on its twelfth drawn frame, with the load done.
            # The row name is the relay and output name; the binary is EXAMPLE_BINARY.
            EXAMPLE_FRAMES=12
            PROBE_SETS="estaticas:loading_screen_done_probes.txt:15"
            row_expect="loading_screen: callbacks on_start=1 on_render=12 on_stop=1 parts_loaded=8" ;;
        manual_loop)
            # APP-EXAMPLES L5: the hand-driven loop, read on the 30th drawn frame, as for the other static scenes.
            EXAMPLE_FRAMES=30
            PROBE_SETS="estaticas:manual_loop_probes.txt:11"
            row_expect="manual_loop: presents=30 frames_drawn=30" ;;
        loading_screen_escape)
            # APP-EXAMPLES L4b: the same binary, run WITHOUT --frames, and Escape sent live while it waits for it. It
            # runs until the Escape, so there is no fixed frame to judge: the proof is the exit code 0 and the exact
            # line with quit_by=escape, which only the on_event path prints (the on_event calls app.quit(0)).
            EXAMPLE_FRAMES=""
            PROBE_SETS=""
            EXAMPLE_JUDGE_IMAGE=0
            EXAMPLE_LIVE_ESCAPE=1
            EXAMPLE_READY_LINE="loading_screen: scene ready"
            row_expect="loading_screen: callbacks on_start=1 on_stop=1 parts_loaded=8 quit_by=escape" ;;
        *) return 1 ;;
    esac
    # The binary the image holds: the row's own name, unless the row says otherwise (the second row of one binary).
    case "$1" in
        loading_screen_done|loading_screen_escape) EXAMPLE_BINARY=loading_screen ;;
        *) EXAMPLE_BINARY="$1" ;;
    esac
    EXAMPLE_EXPECT_LINE="$row_expect"
    EXAMPLE_NAME="$1"
}

# expect_line_ok <log> <line>: the example printed the line exactly once in its run log (APP-EXAMPLES L4). An empty
# line is not judged: such a row has no expected line.
expect_line_ok() {
    [ -z "$2" ] && return 0
    [ "$(grep -c -x -F -- "$2" "$1" || true)" -eq 1 ]
}

fail_usage() {
    echo "uso: run_example_capture.sh [--env NOME=VALOR ...] <exemplo> <container> <diretorio-de-saida>" \
        "(exemplos: first_window, shapes, textures, sprite_shadows, walk, loading_screen, loading_screen_done, loading_screen_escape, manual_loop)" >&2
    exit 2
}

# Words of the --env options, kept as one string of "--env X" pairs (POSIX sh has no arrays); values never contain
# spaces (ASAN_OPTIONS=a=1:b=2 style).
ENV_ARGS=""

parse_args() {
    while [ "$#" -gt 0 ]; do
        case "$1" in
            --env) [ "$#" -ge 2 ] || fail_usage; ENV_ARGS="$ENV_ARGS --env $2"; shift 2 ;;
            -*) fail_usage ;;
            *) break ;;
        esac
    done
    [ "$#" -eq 3 ] || fail_usage
    example_facts "$1" || fail_usage
    CONTAINER="$2"
    OUT_DIR="$3"
}

# run_example <budget-seconds>: the example through exec_fixture.sh (the verdict line first, rc from a file), under
# timeout INSIDE the container. WAYLAND_DISPLAY is overridden AFTER the one exec_fixture.sh always sets, so the example
# connects to the capture relay.
run_example() {
    # The live row streams its output: the driver waits, in the middle of the run, for the ready line (see
    # run_example_live). Every other row keeps the captured form, whose verdict line comes first.
    stream_arg=""
    if [ "${EXAMPLE_LIVE_ESCAPE:-0}" = 1 ]; then
        stream_arg="--stream"
    fi
    # shellcheck disable=SC2086 # ENV_ARGS is a list of "--env X" words, none with a space (parse_args)
    if [ -n "$EXAMPLE_FRAMES" ]; then
        "$SCRIPT_DIR/exec_fixture.sh" $stream_arg $ENV_ARGS --env "WAYLAND_DISPLAY=$(relay_socket_name "$EXAMPLE_NAME")" \
            "$CONTAINER" timeout -k "$EXAMPLE_KILL_GRACE_SECONDS" "$1" "$EXAMPLE_BINARY" --frames "$EXAMPLE_FRAMES"
    else
        "$SCRIPT_DIR/exec_fixture.sh" $stream_arg $ENV_ARGS --env "WAYLAND_DISPLAY=$(relay_socket_name "$EXAMPLE_NAME")" \
            "$CONTAINER" timeout -k "$EXAMPLE_KILL_GRACE_SECONDS" "$1" "$EXAMPLE_BINARY"
    fi
}

# send_escape_tap: one Escape press and release into the nested compositor, through the injector of the image
# (example_escape_tap; the guard refuses anywhere but the container, GL-09). Its output and its rc are KEPT, in
# <out>/<example>.escape_tap.log, one "tap <n> rc=<r>" line after the output of each tap: a live run that never exits
# is read from that file (APP-EXAMPLES L4b; a refused or unconnected injector looked like a tap that was never sent).
# The verdict is still the exact line the example prints after the Escape, not the injector's rc.
send_escape_tap() {
    ESCAPE_TAP_COUNT=$(( ${ESCAPE_TAP_COUNT:-0} + 1 ))
    tap_log="$OUT_DIR/$EXAMPLE_NAME.escape_tap.log"
    tap_rc=0
    "$SCRIPT_DIR/exec_fixture.sh" "$CONTAINER" example_escape_tap >>"$tap_log" 2>&1 || tap_rc=$?
    echo "tap $ESCAPE_TAP_COUNT rc=$tap_rc" >>"$tap_log"
}

# run_example_live <budget-seconds>: the live row's run (APP-EXAMPLES L4b). The example runs in the background, with no
# frame argument; from the moment its ready line is in its log, the driver sends one Escape a second until the example
# exits. No fixed sleep decides the start: a tap that arrives before the window has focus is lost, and the next one is
# sent. Prints the example's exit code (run_check writes it to <out>/<example>.example.rc).
run_example_live() {
    rc_file="$OUT_DIR/$EXAMPLE_NAME.example.rc"
    tap_log="$OUT_DIR/$EXAMPLE_NAME.escape_tap.log"
    : >"$tap_log"
    ESCAPE_TAP_COUNT=0
    run_check "$rc_file" run_example "$1" >/dev/null &
    runner=$!
    while kill -0 "$runner" 2>/dev/null; do
        if [ -n "$EXAMPLE_READY_LINE" ] && grep -q -x -F -- "$EXAMPLE_READY_LINE" "$rc_file.log" 2>/dev/null; then
            send_escape_tap
        fi
        sleep "$ESCAPE_TAP_PERIOD_SECONDS"
    done
    wait "$runner" || true
    example_rc="$(cat "$rc_file")"
    if [ "$example_rc" -ne 0 ]; then
        echo "run_example_capture: taps de Escape enviados=$ESCAPE_TAP_COUNT, saida do injetor ($tap_log):" >&2
        cat "$tap_log" >&2
    fi
    echo "$example_rc"
}

# example_exit_code <example-rc> <waited> <judged>: the driver's exit code. 3 when the example overran its budget
# (timeout's 124), whatever else happened; 0 only when the example exited 0, the capture was waited for and the judge
# passed; 1 otherwise.
example_exit_code() {
    if [ "$1" -eq 124 ]; then
        echo "$EXIT_OVERRUN"
        return 0
    fi
    if [ "$1" -eq 0 ] && [ "$2" -eq 0 ] && [ "$3" -eq 0 ]; then
        echo 0
        return 0
    fi
    echo 1
}

# probe_png <png> <probe-file> <count> <rc-file>: image_probe.py over the PNG; 0 only when it exits 0 AND reports
# exactly <count> probes, none failed (the counts are fixed by the table: a shorter or longer file is a failure).
probe_png() {
    probe_rc="$(run_check "$4" python3 "$TOOLS_DIR/image_probe.py" "$1" "$2")"
    [ "$probe_rc" -eq 0 ] && grep -q -x "image_probe.py: probes=$3 failed=0" "$4.log"
}

# probe_sets <png> <probes-dir> <set>...: probe_png once per "<label>:<file>:<count>" set, the file read under
# <probes-dir>, the rc file <out>/<example>/<label>.rc. Prints one line, "sondas_<label>=<0|1>" per set, and returns 0
# only when every set passed. No set at all is a failure (GL-40: a judge of nothing).
probe_sets() {
    png="$1"
    probes_dir="$2"
    shift 2
    [ "$#" -gt 0 ] || { echo "run_example_capture: nenhum conjunto de sondas"; return 1; }
    line="run_example_capture:"
    all_ok=0
    for probe_set in "$@"; do
        label="${probe_set%%:*}"
        rest="${probe_set#*:}"
        file="${rest%%:*}"
        count="${rest#*:}"
        set_ok=0
        probe_png "$png" "$probes_dir/$file" "$count" "$OUT_DIR/$EXAMPLE_NAME/$label.rc" || set_ok=1
        line="$line sondas_$label=$set_ok"
        [ "$set_ok" -eq 0 ] || all_ok=1
    done
    echo "$line"
    return "$all_ok"
}

# judge_example <size> <probes-dir> <set>...: the host-side judge over what docker cp brought out. One image, of
# <size>, before any probe; then every probe set. Prints one line, then the line of the sets.
judge_example() {
    size_wanted="$1"
    probes_dir="$2"
    shift 2
    dir="$OUT_DIR/$EXAMPLE_NAME"
    png_rc="$(run_check "$dir/png.rc" python3 "$TOOLS_DIR/raw_to_png.py" "$dir/frames" "$dir/png")"
    images="$(grep -c '^png ' "$dir/png.rc.log" || true)"
    size="$(sed -n 's/^png .* \([0-9][0-9]*x[0-9][0-9]*\)$/\1/p' "$dir/png.rc.log" | head -n 1)"
    echo "run_example_capture: raw_to_png=$png_rc imagens=$images tamanho=${size:-nenhum} esperado=$size_wanted"
    if [ "$png_rc" -ne 0 ] || [ "$images" -ne 1 ] || [ "$size" != "$size_wanted" ]; then
        return 1
    fi
    png="$dir/png/$(sed -n 's/^png \([^ ]*\) .*/\1/p' "$dir/png.rc.log" | head -n 1)"
    probe_sets "$png" "$probes_dir" "$@"
}

# report_overrun <example-rc> <budget-seconds>: the overrun's own message (D-W8-81), only for timeout's 124.
report_overrun() {
    [ "$1" -ne 124 ] || echo "run_example_capture: FAIL exemplo nao terminou em $2 s (--frames $EXAMPLE_FRAMES)" >&2
}

# capture_example <budget-seconds>: one capture of the example. Prints the verdict line and returns the driver's exit
# code (example_exit_code). A relay that never announced: the example never runs, the relay is stopped and the log
# copied out, in that order, so no relay is left in the container.
capture_example() {
    budget="$1"
    clean_mode_output "$EXAMPLE_NAME"
    start_capture_relay "$EXAMPLE_NAME"
    if ! wait_for_socket "$EXAMPLE_NAME"; then
        stop_capture_relay "$EXAMPLE_NAME"
        copy_out "$EXAMPLE_NAME"
        echo "run_example_capture: exemplo=$EXAMPLE_NAME exemplo_rc=nao-rodou espera=socket-falhou codigo=1"
        return 1
    fi
    if [ "$EXAMPLE_LIVE_ESCAPE" -eq 1 ]; then
        example_rc="$(run_example_live "$budget")"
    else
        example_rc="$(run_check "$OUT_DIR/$EXAMPLE_NAME.example.rc" run_example "$budget")"
    fi
    waited=0
    wait_for_capture_files "$EXAMPLE_NAME" || waited=1
    stop_capture_relay "$EXAMPLE_NAME"
    copy_out "$EXAMPLE_NAME"
    judged=0
    if [ "$EXAMPLE_JUDGE_IMAGE" -eq 1 ]; then
        # shellcheck disable=SC2086 # PROBE_SETS is a list of "<label>:<file>:<count>" words, none with a space
        judge_example "$CAPTURE_SIZE" "$FIXTURES_DIR" $PROBE_SETS || judged=1
    fi
    if ! expect_line_ok "$OUT_DIR/$EXAMPLE_NAME.example.rc.log" "$EXAMPLE_EXPECT_LINE"; then
        echo "run_example_capture: FAIL linha esperada ausente ou repetida: $EXAMPLE_EXPECT_LINE" >&2
        judged=1
    fi
    code="$(example_exit_code "$example_rc" "$waited" "$judged")"
    report_overrun "$example_rc" "$budget"
    echo "run_example_capture: exemplo=$EXAMPLE_NAME frames=$EXAMPLE_FRAMES exemplo_rc=$example_rc espera=$waited" \
        "julgamento=$judged codigo=$code"
    return "$code"
}

main() {
    parse_args "$@"
    mkdir -p "$OUT_DIR"
    code=0
    capture_example "$EXAMPLE_BUDGET_SECONDS" || code=$?
    exit "$code"
}

if [ "${1:-}" = "--selftest" ]; then
    # shellcheck source=run_example_capture_selftest.sh
    . "$SCRIPT_DIR/run_example_capture_selftest.sh"
    selftest_main
else
    main "$@"
fi
