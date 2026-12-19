#!/usr/bin/env sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# run_example_capture_selftest.sh - DEMO-1 D3 (D-W8-138 of /var/tmp/cto-w8/plano-d3.md): the controls of
# run_example_capture.sh, loaded once with `.` by that driver's own --selftest (CAPTURE-DRIVER-SELFTEST-SPLIT, D-W8-137:
# a driver's controls live beside it, never inside it). It has no main and no dispatch of its own. R2D-SHAPES S6
# (D-W8-1081): the table of examples, its probe files and the command line of a second example have controls here.
#
# No container and no docker daemon: the selftest puts DOUBLES of `docker` and of the example on PATH, and runs the REAL
# exec_fixture.sh, the REAL `timeout`, and the REAL tests/tools/raw_to_png.py and image_probe.py. The container
# functions of the relay session are stubbed in the wiring controls; they are proved by the real run in the CI (D6-red),
# never by these stubs. Expected values are LITERALS written here from the decisions (D-W8-72, D-W8-79, D-W8-81,
# D-W8-90, D-W8-1081, D-W8-1083).

SELFTEST_CHECKS=0

# run_control <control>: runs one control in a SUBSHELL, so a stub or a variable it leaves behind dies with it.
run_control() {
    ( "$@" )
}

selftest_check() {
    SELFTEST_CHECKS=$((SELFTEST_CHECKS + 1))
    if ! run_control "$@"; then
        echo "selftest: controle $SELFTEST_CHECKS FALHOU: $*" >&2
        exit 1
    fi
}

# -- doubles on PATH ---------------------------------------------------------------------------------------------------

# write_docker_double <bin-dir> <argv-log>: a `docker` that records its whole command line, then runs, HERE, what
# `docker exec [-e X ...] <container>` would run in the container.
write_docker_double() {
    cat >"$1/docker" <<EOF
#!/bin/sh
printf '%s\n' "\$*" >>"$2"
shift
while [ "\$1" = "-e" ]; do shift 2; done
shift
exec "\$@"
EOF
    chmod +x "$1/docker"
}

# write_example_double <bin-dir> <body> [<name>]: an example (first_window unless named) whose body is the given sh
# text.
write_example_double() {
    printf '#!/bin/sh\n%s\n' "$2" >"$1/${3:-first_window}"
    chmod +x "$1/${3:-first_window}"
}

# with_doubles <root>: PATH gets <root>/bin first, and exec_fixture.sh appends its log under <root> (never in the
# working directory of the test run).
with_doubles() {
    mkdir -p "$1/bin"
    PATH="$1/bin:$PATH"
    GLINTFX_MEASURED_LOG="$1/measured.log"
    export PATH GLINTFX_MEASURED_LOG
}

# -- the frame and the probe files -------------------------------------------------------------------------------------

# write_good_frame <frames-dir>: a 2x2 ARGB8888 frame as the relay writes it (B, G, R, A in memory; pixels (R, G, B)
# (1,2,3) (5,6,7) / (9,10,11) (13,14,15), alpha 255), plus the no-frame marker of the second connection.
write_good_frame() {
    mkdir -p "$1"
    printf '\003\002\001\377\007\006\005\377\013\012\011\377\017\016\015\377' >"$1/conn1_surface1.raw"
    printf 'width=2\nheight=2\nstride=8\nformat=0\n' >"$1/conn1_surface1.meta"
    printf 'nenhum quadro\n' >"$1/conn2_no_frame.txt"
}

# write_probes <file> <count> <line>: <count> copies of one probe line.
write_probes() {
    : >"$1"
    i=0
    while [ "$i" -lt "$2" ]; do
        printf '%s\n' "$3" >>"$1"
        i=$((i + 1))
    done
}

# judge_setup: a fresh JUDGE_ROOT with the good frame under OUT_DIR/first_window/frames, a static file of 12 good probes
# and a frames30 file of 9 good probes.
judge_setup() {
    JUDGE_ROOT="$(mktemp -d)"
    OUT_DIR="$JUDGE_ROOT/out"
    write_good_frame "$OUT_DIR/first_window/frames"
    write_probes "$JUDGE_ROOT/static.txt" 12 "0 0 010203FF"
    write_probes "$JUDGE_ROOT/frames30.txt" 9 "1 1 0D0E0FFF"
}

# judge_on <size>: judge_example over JUDGE_ROOT's two files (the sets of first_window), quiet; removes JUDGE_ROOT and
# returns the judge's status.
judge_on() {
    judge_example "$1" "$JUDGE_ROOT" estaticas:static.txt:12 frames30:frames30.txt:9 >/dev/null 2>&1
    rc=$?
    rm -rf "${JUDGE_ROOT:?}"
    return "$rc"
}

# -- the exit code -----------------------------------------------------------------------------------------------------

selftest_overrun_is_exit_3() {
    [ "$(example_exit_code 124 0 0)" = 3 ] && [ "$(example_exit_code 124 1 1)" = 3 ]
}

# 137 is timeout -k's KILL, a death by signal that exec_fixture.sh reports: exit 1, never 3 (plano-d3.md:28).
# Only 124 is the overrun: its neighbours 123 and 125, timeout's own failures 125, 126 and 127, and SIGTERM's 143
# all exit 1 (D-W8-81, D-W8-138 item 4, D-W8-203). So does 255, what docker exec returns when the exec itself fails
# (D-W8-228).
selftest_exit_0_needs_every_part_clean() {
    [ "$(example_exit_code 0 0 0)" = 0 ] && [ "$(example_exit_code 1 0 0)" = 1 ] &&
        [ "$(example_exit_code 139 0 0)" = 1 ] && [ "$(example_exit_code 137 0 0)" = 1 ] &&
        [ "$(example_exit_code 123 0 0)" = 1 ] && [ "$(example_exit_code 125 0 0)" = 1 ] &&
        [ "$(example_exit_code 126 0 0)" = 1 ] && [ "$(example_exit_code 127 0 0)" = 1 ] &&
        [ "$(example_exit_code 143 0 0)" = 1 ] && [ "$(example_exit_code 255 0 0)" = 1 ] &&
        [ "$(example_exit_code 0 1 0)" = 1 ] && [ "$(example_exit_code 0 0 1)" = 1 ]
}

# The table of examples (D-W8-1081), each row against the literals of its decision (D-W8-72, D-W8-79, D-W8-1083).
selftest_table_first_window() {
    example_facts first_window && [ "$EXAMPLE_NAME" = first_window ] && [ "$EXAMPLE_FRAMES" = 30 ] &&
        [ "$PROBE_SETS" = "estaticas:first_window_probes.txt:12 frames30:first_window_probes_frames30.txt:9" ] &&
        [ "$EXAMPLE_BUDGET_SECONDS" = 60 ]
}

selftest_table_shapes() {
    example_facts shapes && [ "$EXAMPLE_NAME" = shapes ] && [ "$EXAMPLE_FRAMES" = 30 ] &&
        [ "$PROBE_SETS" = "estaticas:shapes_probes.txt:80" ]
}

selftest_table_textures() {
    example_facts textures && [ "$EXAMPLE_NAME" = textures ] && [ "$EXAMPLE_FRAMES" = 30 ] &&
        [ "$PROBE_SETS" = "estaticas:textures_probes.txt:89" ]
}

selftest_table_sprite_shadows() {
    example_facts sprite_shadows && [ "$EXAMPLE_NAME" = sprite_shadows ] && [ "$EXAMPLE_FRAMES" = 30 ] &&
        [ "$PROBE_SETS" = "estaticas:sprite_shadows_probes.txt:17" ]
}

selftest_table_walk() {
    example_facts walk && [ "$EXAMPLE_NAME" = walk ] && [ "$EXAMPLE_FRAMES" = 30 ] &&
        [ "$PROBE_SETS" = "estaticas:walk_probes.txt:2" ]
}

# LOADING-SCREEN (order of service APP-EXAMPLES, L2, L3, L5): the second row of one binary. The row name is the relay
# and output name; EXAMPLE_BINARY is the program the image holds. The rows carry their own frame and probe counts.
selftest_table_loading_screen_half() {
    example_facts loading_screen && [ "$EXAMPLE_NAME" = loading_screen ] && [ "$EXAMPLE_BINARY" = loading_screen ] &&
        [ "$EXAMPLE_FRAMES" = 4 ] && [ "$PROBE_SETS" = "estaticas:loading_screen_probes.txt:17" ] &&
        [ "$EXAMPLE_EXPECT_LINE" = "loading_screen: callbacks on_start=1 on_render=4 on_stop=1 parts_loaded=4" ]
}

selftest_table_loading_screen_done() {
    example_facts loading_screen_done && [ "$EXAMPLE_NAME" = loading_screen_done ] &&
        [ "$EXAMPLE_BINARY" = loading_screen ] && [ "$EXAMPLE_FRAMES" = 12 ] &&
        [ "$PROBE_SETS" = "estaticas:loading_screen_done_probes.txt:15" ] &&
        [ "$EXAMPLE_EXPECT_LINE" = "loading_screen: callbacks on_start=1 on_render=12 on_stop=1 parts_loaded=8" ]
}

selftest_table_manual_loop() {
    example_facts manual_loop && [ "$EXAMPLE_NAME" = manual_loop ] && [ "$EXAMPLE_BINARY" = manual_loop ] &&
        [ "$EXAMPLE_FRAMES" = 30 ] && [ "$PROBE_SETS" = "estaticas:manual_loop_probes.txt:11" ] &&
        [ "$EXAMPLE_EXPECT_LINE" = "manual_loop: presents=30 frames_drawn=30" ]
}

# A name outside the table returns 1 and changes nothing.
selftest_table_refuses_an_unknown_example() {
    EXAMPLE_NAME=antes
    ! example_facts first_windows && [ "$EXAMPLE_NAME" = antes ] && ! example_facts "" && [ "$EXAMPLE_NAME" = antes ]
}

# count_probe_lines <file>: the probes of a file the way image_probe.py reads them (what is left of a line before '#').
count_probe_lines() {
    sed 's/#.*//' "$1" | grep -c '[^[:space:]]' || true
}

# Every probe file the table names exists in tests/fixtures and holds exactly the count the table fixes: the table and
# the files cannot drift apart (GL-40). Prints the scan, always.
selftest_table_probe_files_hold_their_counts() {
    found=0
    matched=0
    for name in first_window shapes textures sprite_shadows walk loading_screen loading_screen_done manual_loop; do
        example_facts "$name" || return 1
        for probe_set in $PROBE_SETS; do
            rest="${probe_set#*:}"
            found=$((found + 1))
            [ -f "$FIXTURES_DIR/${rest%%:*}" ] &&
                [ "$(count_probe_lines "$FIXTURES_DIR/${rest%%:*}")" = "${rest#*:}" ] && matched=$((matched + 1))
        done
    done
    echo "selftest: arquivos de sonda da tabela encontrados=$found conferidos=$matched" >&2
    # 9 files: first_window has two probe sets (estaticas and frames30); shapes, textures, sprite_shadows, walk and the
    # three LOADING-SCREEN rows have one each.
    [ "$found" -eq 9 ] && [ "$matched" -eq 9 ]
}

# -- the expected line of the example's run (APP-EXAMPLES L4 / L8) ---------------------------------------------------

# expect_line_ok is the judge of the line the example must print once: exactly one exact line, neither none nor two.
# A row with no expected line (empty) is not judged here. Red first: the function did not exist yet.
selftest_expect_line_must_appear_exactly_once() {
    log="$(mktemp)" || return 1
    printf 'loading_screen: first frame presented\nloading_screen: callbacks on_start=1 on_stop=1\n' >"$log"
    expect_line_ok "$log" "loading_screen: callbacks on_start=1 on_stop=1" || return 1
    expect_line_ok "$log" "" || return 1
    ! expect_line_ok "$log" "loading_screen: callbacks on_start=1" || return 1
    printf 'a\na\n' >"$log"
    ! expect_line_ok "$log" "a" || return 1
    printf 'a\n' >"$log"
    expect_line_ok "$log" "a"
}

# -- the example's command, through the REAL exec_fixture.sh and timeout -----------------------------------------------

# The docker double records the command line exec_fixture.sh built; the example double records its own arguments.
# selftest_example_command_reaches_the_container <example>: the row of the table decides the binary, the socket and
# the frames.
selftest_example_command_reaches_the_container() {
    example_facts "$1" || return 1
    binary="$EXAMPLE_BINARY"
    root="$(mktemp -d)" || return 1
    with_doubles "$root"
    write_docker_double "$root/bin" "$root/docker.argv"
    write_example_double "$root/bin" "printf '%s\\n' \"\$*\" >'$root/example.argv'; echo '$binary: duble rodou'" "$binary"
    CONTAINER=glintfx-teste
    run_example 60 >/dev/null 2>&1
    rc=$?
    argv="$(cat "$root/docker.argv" 2>/dev/null)"
    example_argv="$(cat "$root/example.argv" 2>/dev/null)"
    rm -rf "${root:?}"
    [ "$rc" -eq 0 ] || return 1
    case "$argv" in
        *" -e WAYLAND_DISPLAY=glintfx-cap-$1 glintfx-teste timeout -k 5 60 $binary --frames $EXAMPLE_FRAMES") ;;
        *) echo "$argv" >&2; return 1 ;;
    esac
    [ "$example_argv" = "--frames $EXAMPLE_FRAMES" ]
}

# -- the judge, with the REAL raw_to_png.py and image_probe.py ---------------------------------------------------------

# The positive control comes first: a good frame must PASS, or every negative case below would pass on a broken judge.
selftest_judge_passes_a_good_frame() {
    judge_setup
    judge_on 2x2
}

selftest_judge_rejects_zero_images() {
    judge_setup
    rm -f "$OUT_DIR/first_window/frames/conn1_surface1.raw" "$OUT_DIR/first_window/frames/conn1_surface1.meta"
    ! judge_on 2x2
}

selftest_judge_rejects_two_images() {
    judge_setup
    cp "$OUT_DIR/first_window/frames/conn1_surface1.raw" "$OUT_DIR/first_window/frames/conn1_surface2.raw"
    cp "$OUT_DIR/first_window/frames/conn1_surface1.meta" "$OUT_DIR/first_window/frames/conn1_surface2.meta"
    ! judge_on 2x2
}

# A 2x2 capture judged against the decided 640x480 is refused BEFORE any probe: no probe rc file is ever written.
selftest_judge_rejects_wrong_size_before_probes() {
    judge_setup
    static_rc="$OUT_DIR/first_window/estaticas.rc"
    judge_example 640x480 "$JUDGE_ROOT" estaticas:static.txt:12 frames30:frames30.txt:9 >/dev/null 2>&1 && return 1
    [ ! -e "$static_rc" ]
    rc=$?
    rm -rf "${JUDGE_ROOT:?}"
    return "$rc"
}

selftest_judge_rejects_missing_probe_file() {
    judge_setup
    rm -f "$JUDGE_ROOT/static.txt"
    ! judge_on 2x2
}

selftest_judge_rejects_empty_probe_file() {
    judge_setup
    write_probes "$JUDGE_ROOT/static.txt" 0 "unused"
    ! judge_on 2x2
}

selftest_judge_rejects_a_wrong_probe_count() {
    judge_setup
    write_probes "$JUDGE_ROOT/static.txt" 11 "0 0 010203FF"
    ! judge_on 2x2
}

selftest_judge_rejects_a_failed_probe() {
    judge_setup
    write_probes "$JUDGE_ROOT/frames30.txt" 9 "1 1 0D0E10FF"
    ! judge_on 2x2
}

# A judge given no probe set judges nothing: it fails, with a good frame of the right size (GL-40).
selftest_judge_rejects_no_probe_set() {
    judge_setup
    judge_example 2x2 "$JUDGE_ROOT" >/dev/null 2>&1
    rc=$?
    rm -rf "${JUDGE_ROOT:?}"
    [ "$rc" -ne 0 ]
}

# -- the wiring of capture_example -------------------------------------------------------------------------------------

# capture_example_with <budget> <socket-rc> <wait-rc> <judge-rc>: capture_example <budget> with the container
# collaborators replaced by stubs that record "<function> <args>" in CALLS_LOG. run_example is stubbed too (it records
# and returns STUB_EXAMPLE_RC, default 0), unless STUB_EXAMPLE_RC is "real". OUT_DIR is the caller's.
capture_example_with() {
    : >"$CALLS_LOG"
    (
        STUB_SOCKET_RC="$2"
        STUB_WAIT_RC="$3"
        STUB_JUDGE_RC="$4"
        start_capture_relay() { echo "start_capture_relay $1" >>"$CALLS_LOG"; }
        wait_for_socket() { echo "wait_for_socket $1" >>"$CALLS_LOG"; return "$STUB_SOCKET_RC"; }
        wait_for_capture_files() { echo "wait_for_capture_files $1" >>"$CALLS_LOG"; return "$STUB_WAIT_RC"; }
        stop_capture_relay() { echo "stop_capture_relay $1" >>"$CALLS_LOG"; }
        copy_out() { echo "copy_out $1" >>"$CALLS_LOG"; }
        judge_example() { echo "judge_example $*" >>"$CALLS_LOG"; return "$STUB_JUDGE_RC"; }
        if [ "${STUB_EXAMPLE_RC:-0}" != real ]; then
            run_example() {
                echo "run_example $1" >>"$CALLS_LOG"
                echo "duble do exemplo"
                return "${STUB_EXAMPLE_RC:-0}"
            }
        fi
        capture_example "$1"
    )
}

# The overrun, for real: the example double sleeps, the budget is 1 s, timeout kills it (124), and the driver exits 3
# with the budget's own message (D-W8-81, V-15).
selftest_overrun_exits_3_with_the_budget_message() {
    root="$(mktemp -d)" || return 1
    with_doubles "$root"
    write_docker_double "$root/bin" "$root/docker.argv"
    write_example_double "$root/bin" "echo 'first_window: duble dormindo'; exec sleep 30"
    # shellcheck disable=SC2034 # read by the REAL run_example, reached through capture_example_with
    CONTAINER=glintfx-teste
    OUT_DIR="$root/out"
    mkdir -p "$OUT_DIR"
    out="$(STUB_EXAMPLE_RC=real capture_example_with 1 0 0 0 2>&1)"
    rc=$?
    rm -rf "${root:?}"
    [ "$rc" -eq 3 ] || { echo "$out" >&2; return 1; }
    case "$out" in
        *"exemplo nao terminou em 1 s (--frames 30)"*) return 0 ;;
    esac
    echo "$out" >&2
    return 1
}

# expected_clean_calls: the calls of a clean run, in the driver's order, all with the run name first_window. The judge
# gets the decided size, the fixtures directory and the two decided probe sets.
expected_clean_calls() {
    fixtures="$REPO_ROOT/tests/fixtures"
    printf '%s\n' "start_capture_relay first_window" "wait_for_socket first_window" "run_example 60" \
        "wait_for_capture_files first_window" "stop_capture_relay first_window" "copy_out first_window" \
        "judge_example 640x480 $fixtures estaticas:first_window_probes.txt:12 frames30:first_window_probes_frames30.txt:9"
}

selftest_clean_run_calls_in_order_and_passes() {
    OUT_DIR="$(mktemp -d)" || return 1
    out="$(capture_example_with 60 0 0 0)"
    rc=$?
    calls="$(cat "$CALLS_LOG")"
    rm -rf "${OUT_DIR:?}"
    [ "$rc" -eq 0 ] && [ "$calls" = "$(expected_clean_calls)" ] &&
        [ "$out" = "run_example_capture: exemplo=first_window frames=30 exemplo_rc=0 espera=0 julgamento=0 codigo=0" ]
}

# A relay that never announced: the example never runs; the relay is stopped and the log copied out, in that order.
selftest_socket_failure_skips_the_example() {
    OUT_DIR="$(mktemp -d)" || return 1
    out="$(capture_example_with 60 1 0 0)"
    rc=$?
    calls="$(cat "$CALLS_LOG")"
    rm -rf "${OUT_DIR:?}"
    [ "$rc" -eq 1 ] &&
        [ "$calls" = "$(printf '%s\n' "start_capture_relay first_window" "wait_for_socket first_window" \
            "stop_capture_relay first_window" "copy_out first_window")" ] &&
        [ "$out" = "run_example_capture: exemplo=first_window exemplo_rc=nao-rodou espera=socket-falhou codigo=1" ]
}

selftest_failed_example_fails_the_run() {
    OUT_DIR="$(mktemp -d)" || return 1
    out="$(STUB_EXAMPLE_RC=1 capture_example_with 60 0 0 0)"
    rc=$?
    rm -rf "${OUT_DIR:?}"
    [ "$rc" -eq 1 ] &&
        [ "$out" = "run_example_capture: exemplo=first_window frames=30 exemplo_rc=1 espera=0 julgamento=0 codigo=1" ]
}

# A reused out directory would hand the judge the previous run's frames: first_window/ is removed first, nothing else.
selftest_stale_output_is_removed_first() {
    OUT_DIR="$(mktemp -d)" || return 1
    mkdir -p "$OUT_DIR/first_window/frames"
    echo stale >"$OUT_DIR/first_window/frames/conn1_surface9.meta"
    echo keep >"$OUT_DIR/outro.keep"
    capture_example_with 60 0 0 0 >/dev/null
    [ ! -e "$OUT_DIR/first_window/frames/conn1_surface9.meta" ] && [ -e "$OUT_DIR/outro.keep" ]
    rc=$?
    rm -rf "${OUT_DIR:?}"
    return "$rc"
}

# The script refuses a bad command line with its usage line and rc 2 (no arguments: a child started with --selftest
# would run this selftest again and spawn itself without end).
selftest_no_arguments_is_usage() {
    out="$(sh "$0" 2>&1)"
    rc=$?
    [ "$rc" -eq 2 ] || return 1
    case "$out" in
        *"uso: run_example_capture.sh"*) return 0 ;;
    esac
    return 1
}

# An example outside the table is bad usage too, before any container is touched (the old two-argument form, with no
# example, is one of them).
selftest_unknown_example_is_usage() {
    out="$(sh "$0" first_windows glintfx-teste saida 2>&1)"
    rc=$?
    out_old="$(sh "$0" glintfx-teste saida 2>&1)"
    rc_old=$?
    [ "$rc" -eq 2 ] && [ "$rc_old" -eq 2 ] || return 1
    case "$out" in
        *"uso: run_example_capture.sh"*"(exemplos: first_window, shapes, textures, sprite_shadows, walk, loading_screen, loading_screen_done, loading_screen_escape, manual_loop)"*) return 0 ;;
    esac
    return 1
}

# run_control must contain what a control leaves behind: a stub defined inside one run_control never reaches the code
# after it (the class of rev-d2bfix IMP-2). The expected answer is the literal name of the socket, never read from code.
selftest_run_control_contains_a_stub() {
    leak_a_stub() { relay_socket_name() { echo stub-vazado; }; }
    run_control leak_a_stub
    [ "$(relay_socket_name first_window)" = "glintfx-cap-first_window" ]
}

# fake_failing_control and fake_passing_control: the two controls the gate is checked with (no selftest_ prefix, so
# they are never counted among the real ones).
fake_failing_control() { return 1; }
fake_passing_control() { return 0; }

# selftest_gate_fails_a_failing_control: the gate itself, checked OUTSIDE selftest_check, because a blind gate cannot
# vouch for itself (rev-d2bfix2 IMP-A): a failing control must make selftest_check exit non-zero and name it, and a
# passing one must not. It counts as one control.
selftest_gate_fails_a_failing_control() {
    SELFTEST_CHECKS=$((SELFTEST_CHECKS + 1))
    if out="$( (selftest_check fake_failing_control) 2>&1)"; then
        echo "selftest: controle $SELFTEST_CHECKS FALHOU: o portao aprovou um controle que falha" >&2
        exit 1
    fi
    case "$out" in
        *"FALHOU: fake_failing_control"*) ;;
        *) echo "selftest: controle $SELFTEST_CHECKS FALHOU: o portao nao nomeou o controle que falhou" >&2; exit 1 ;;
    esac
    if ! (selftest_check fake_passing_control) >/dev/null 2>&1; then
        echo "selftest: controle $SELFTEST_CHECKS FALHOU: o portao reprovou um controle que passa" >&2
        exit 1
    fi
}

# -- APP-EXAMPLES L4b: the live Escape run (the row, its command without --frames, and the tap loop) --------------------

selftest_table_loading_screen_escape() {
    example_facts loading_screen_escape && [ "$EXAMPLE_NAME" = loading_screen_escape ] &&
        [ "$EXAMPLE_BINARY" = loading_screen ] && [ -z "$EXAMPLE_FRAMES" ] && [ "$EXAMPLE_JUDGE_IMAGE" -eq 0 ] &&
        [ "$EXAMPLE_LIVE_ESCAPE" -eq 1 ] && [ "$EXAMPLE_READY_LINE" = "loading_screen: scene ready" ] &&
        [ "$EXAMPLE_EXPECT_LINE" = "loading_screen: callbacks on_start=1 on_stop=1 parts_loaded=8 quit_by=escape" ]
}

# capture_escape_with: capture_example for the live row, with the capture collaborators stubbed and the example double
# printing the ready line, then waiting 0.5 s, then STUB_EXAMPLE_LAST, and returning STUB_EXAMPLE_RC. The tap loop and
# the expected-line judge are the REAL ones, with a 0.1 s tap period; the tap itself is only recorded (its proof is the
# CI run).
capture_escape_with() {
    : >"$CALLS_LOG"
    (
        ESCAPE_TAP_PERIOD_SECONDS=0.1
        start_capture_relay() { echo "start_capture_relay $1" >>"$CALLS_LOG"; }
        wait_for_socket() { return 0; }
        wait_for_capture_files() { echo "wait_for_capture_files $1" >>"$CALLS_LOG"; return 0; }
        stop_capture_relay() { :; }
        copy_out() { :; }
        judge_example() { echo "judge_example" >>"$CALLS_LOG"; return 0; }
        send_escape_tap() { echo "send_escape_tap" >>"$CALLS_LOG"; }
        run_example() {
            echo "run_example $1" >>"$CALLS_LOG"
            echo "loading_screen: scene ready"
            sleep 0.5
            echo "$STUB_EXAMPLE_LAST"
            return "${STUB_EXAMPLE_RC:-0}"
        }
        capture_example 60
    )
}

# The live run passes when the example exits 0 with the exact line, quit_by=escape. The tap is sent while the example
# waits, and there is no image judge (no fixed frame).
selftest_escape_run_taps_and_passes() {
    example_facts loading_screen_escape || return 1
    OUT_DIR="$(mktemp -d)" || return 1
    out="$(STUB_EXAMPLE_RC=0 STUB_EXAMPLE_LAST="loading_screen: callbacks on_start=1 on_stop=1 parts_loaded=8 quit_by=escape" capture_escape_with 2>&1)"
    rc=$?
    calls="$(cat "$CALLS_LOG")"
    rm -rf "${OUT_DIR:?}"
    [ "$rc" -eq 0 ] &&
        printf '%s\n' "$calls" | grep -q -x "send_escape_tap" &&
        ! printf '%s\n' "$calls" | grep -q -x "judge_example" &&
        [ "$(printf '%s\n' "$out" | tail -n 1)" = "run_example_capture: exemplo=loading_screen_escape frames= exemplo_rc=0 espera=0 julgamento=0 codigo=0" ]
}

# An example that ignores Escape overruns its budget: timeout's 124 is the driver's exit 3, whatever the line says.
selftest_escape_run_that_ignores_escape_overruns() {
    example_facts loading_screen_escape || return 1
    OUT_DIR="$(mktemp -d)" || return 1
    out="$(STUB_EXAMPLE_RC=124 STUB_EXAMPLE_LAST="loading_screen: callbacks on_start=1 on_stop=1" capture_escape_with 2>&1)"
    rc=$?
    rm -rf "${OUT_DIR:?}"
    [ "$rc" -eq 3 ] && case "$out" in *"codigo=3"*) return 0 ;; esac
    echo "$out" >&2
    return 1
}

# A live run that exits 0 WITHOUT quit_by=escape is not the Escape proof: the line is missing, and the run fails.
selftest_escape_run_without_quit_by_fails() {
    example_facts loading_screen_escape || return 1
    OUT_DIR="$(mktemp -d)" || return 1
    out="$(STUB_EXAMPLE_RC=0 STUB_EXAMPLE_LAST="loading_screen: callbacks on_start=1 on_stop=1 parts_loaded=8" capture_escape_with 2>&1)"
    rc=$?
    rm -rf "${OUT_DIR:?}"
    [ "$rc" -eq 1 ] && case "$out" in *"linha esperada ausente ou repetida"*) return 0 ;; esac
    echo "$out" >&2
    return 1
}

# The live row's command: no --frames argument, the relay socket of the row, the binary of the row.
selftest_escape_command_has_no_frames() {
    example_facts loading_screen_escape || return 1
    root="$(mktemp -d)" || return 1
    with_doubles "$root"
    write_docker_double "$root/bin" "$root/docker.argv"
    write_example_double "$root/bin" "printf '%s\\n' \"\$*\" >'$root/example.argv'; echo 'loading_screen: duble rodou'" "loading_screen"
    CONTAINER=glintfx-teste
    run_example 60 >/dev/null 2>&1
    rc=$?
    argv="$(cat "$root/docker.argv" 2>/dev/null)"
    example_argv="$(cat "$root/example.argv" 2>/dev/null)"
    rm -rf "${root:?}"
    [ "$rc" -eq 0 ] && [ -z "$example_argv" ] &&
        case "$argv" in
            *" -e WAYLAND_DISPLAY=glintfx-cap-loading_screen_escape glintfx-teste timeout -k 5 60 loading_screen") return 0 ;;
        esac
    echo "$argv" >&2
    return 1
}

# -- APP-EXAMPLES L4b diagnosis: a tap keeps the injector's output and rc (the live run of 60 s with no exit, CI #130) --

# The real send_escape_tap, with exec_fixture.sh replaced by a double that refuses: the refusal and its rc are kept in
# <out>/<example>.escape_tap.log, one "tap <n> rc=<r>" line after the output, so a run that never exits can be read.
selftest_escape_tap_keeps_the_injector_output_and_rc() {
    root="$(mktemp -d)" || return 1
    mkdir -p "$root/bin"
    printf '%s\n' 'echo "example_escape_tap: recusado (double)"' 'exit 1' >"$root/bin/exec_fixture.sh"
    chmod +x "$root/bin/exec_fixture.sh"
    OUT_DIR="$root/out"
    mkdir -p "$OUT_DIR"
    # SCRIPT_DIR is read-only here, so the real send_escape_tap text is taken from the driver with the double's path.
    fn_text="$(sed -n '/^send_escape_tap() {/,/^}/p' "$SCRIPT_DIR/run_example_capture.sh" | sed "s|\"\$SCRIPT_DIR/exec_fixture.sh\"|\"$root/bin/exec_fixture.sh\"|")"
    (
        CONTAINER=glintfx-teste
        EXAMPLE_NAME=loading_screen_escape
        eval "$fn_text"
        send_escape_tap
    )
    log="$(cat "$OUT_DIR/loading_screen_escape.escape_tap.log" 2>/dev/null)"
    rm -rf "${root:?}"
    case "$log" in
        *"example_escape_tap: recusado (double)"*"tap 1 rc=1"*) return 0 ;;
    esac
    echo "$log" >&2
    return 1
}

# -- APP-EXAMPLES L4b, live row: the driver must SEE the ready line while the example still runs --

# Measured cause (CI #130, loading_screen_escape): exec_fixture.sh held the whole output until the fixture exited, so the
# driver's log had no ready line during the run and no tap was sent (taps enviados=0, exemplo_rc=124). With --stream the
# line must be in the log while the fixture is alive. A stub stands for the example: it prints the ready line, then
# sleeps; the driver's log is read during the sleep.
selftest_stream_shows_the_ready_line_before_exit() {
    root="$(mktemp -d)" || return 1
    printf '%s\n' 'echo "loading_screen: scene ready"' 'sleep 0.5' 'echo "loading_screen: after the sleep"' >"$root/stub.sh"
    log="$root/out.log"
    GLINTFX_MEASURED_LOG="$root/measured.log" "$SCRIPT_DIR/exec_fixture.sh" --stream --runner "sh $root/stub.sh" x loading_screen >"$log" 2>&1 &
    runner=$!
    seen=0
    i=0
    while [ "$i" -lt 25 ] && kill -0 "$runner" 2>/dev/null; do
        if grep -q -x -F -- "loading_screen: scene ready" "$log" 2>/dev/null; then
            seen=1
            break
        fi
        sleep 0.1
        i=$((i + 1))
    done
    wait "$runner" || true
    if [ "$seen" -ne 1 ]; then
        cat "$log" >&2
    fi
    rm -rf "${root:?}"
    [ "$seen" -eq 1 ]
}

selftest_main() {
    # selftest_main runs once per process (rev-d3a C-5): a second dispatch would run every control twice, and the
    # executor, which wants one exact OK line, would not see it. readonly, so no later line can disarm it
    # (rev-d2bfix3-d3afix I-4): a reset aborts the shell.
    [ -z "${SELFTEST_MAIN_STARTED:-}" ] || { echo "selftest: selftest_main chamado duas vezes" >&2; exit 1; }
    readonly SELFTEST_MAIN_STARTED=1
    CALLS_LOG="${TMPDIR:-/tmp}/run_example_capture.selftest.calls.$$"
    # The wiring controls below run first_window, the row the D3 controls were written for.
    example_facts first_window
    selftest_check selftest_overrun_is_exit_3
    selftest_check selftest_exit_0_needs_every_part_clean
    selftest_check selftest_table_first_window
    selftest_check selftest_table_shapes
    selftest_check selftest_table_textures
    selftest_check selftest_table_sprite_shadows
    selftest_check selftest_table_walk
    selftest_check selftest_table_refuses_an_unknown_example
    selftest_check selftest_table_probe_files_hold_their_counts
    selftest_check selftest_example_command_reaches_the_container first_window
    selftest_check selftest_example_command_reaches_the_container shapes
    selftest_check selftest_example_command_reaches_the_container textures
    selftest_check selftest_example_command_reaches_the_container sprite_shadows
    selftest_check selftest_example_command_reaches_the_container walk
    selftest_check selftest_table_loading_screen_half
    selftest_check selftest_table_loading_screen_done
    selftest_check selftest_table_manual_loop
    selftest_check selftest_table_loading_screen_escape
    selftest_check selftest_escape_run_taps_and_passes
    selftest_check selftest_escape_run_that_ignores_escape_overruns
    selftest_check selftest_escape_run_without_quit_by_fails
    selftest_check selftest_escape_command_has_no_frames
    selftest_check selftest_escape_tap_keeps_the_injector_output_and_rc
    selftest_check selftest_stream_shows_the_ready_line_before_exit
    selftest_check selftest_example_command_reaches_the_container loading_screen_done
    selftest_check selftest_expect_line_must_appear_exactly_once
    selftest_check selftest_example_command_reaches_the_container manual_loop
    selftest_check selftest_judge_passes_a_good_frame
    selftest_check selftest_judge_rejects_zero_images
    selftest_check selftest_judge_rejects_two_images
    selftest_check selftest_judge_rejects_wrong_size_before_probes
    selftest_check selftest_judge_rejects_missing_probe_file
    selftest_check selftest_judge_rejects_empty_probe_file
    selftest_check selftest_judge_rejects_a_wrong_probe_count
    selftest_check selftest_judge_rejects_a_failed_probe
    selftest_check selftest_judge_rejects_no_probe_set
    selftest_check selftest_overrun_exits_3_with_the_budget_message
    selftest_check selftest_clean_run_calls_in_order_and_passes
    selftest_check selftest_socket_failure_skips_the_example
    selftest_check selftest_failed_example_fails_the_run
    selftest_check selftest_stale_output_is_removed_first
    selftest_check selftest_no_arguments_is_usage
    selftest_check selftest_unknown_example_is_usage
    selftest_check selftest_run_control_contains_a_stub
    selftest_gate_fails_a_failing_control
    rm -f "$CALLS_LOG"
    echo "selftest: $SELFTEST_CHECKS controles OK"
}
