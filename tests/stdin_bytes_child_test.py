#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
"""stdin_bytes_child_test.py <probe> <work-dir> <alloc-probe>: the public gltfx_read_stdin_bytes(), each case in
a child process whose standard input this script controls (pipe, file, null device, and on POSIX a
non-blocking pipe, a terminal and a closed descriptor)."""

import errno
import os
import subprocess
import sys
import time

TIMEOUT_S = 30
SENSITIVE = bytes([0x00, 0x0D, 0x0A, 0x1A, 0xFF])


def patterned(size):
    return bytes((i * 31 + 7) & 0xFF for i in range(size))


def parse(output):
    """The probe's one line as ('ok', bytes) or ('err', code, rejected)."""
    fields = output.decode("ascii").split()
    if fields[0] == "ok":
        data = b"" if fields[2] == "-" else bytes.fromhex(fields[2])
        assert len(data) == int(fields[1]), "size and bytes disagree"
        return ("ok", data)
    return ("err", fields[1], fields[2])


def run_probe(probe, max_bytes=0, **stdin_args):
    done = subprocess.run([probe, str(max_bytes)], stdout=subprocess.PIPE, timeout=TIMEOUT_S,
                          check=True, **stdin_args)
    return parse(done.stdout)


def case_pipe_round_trip(probe, _work):
    assert run_probe(probe, input=SENSITIVE) == ("ok", SENSITIVE)


def case_writer_closes_without_bytes(probe, _work):
    assert run_probe(probe, input=b"") == ("ok", b"")


def case_input_above_one_chunk(probe, _work):
    data = patterned(200000)
    assert run_probe(probe, input=data) == ("ok", data)


def case_redirected_file(probe, work):
    data = SENSITIVE + patterned(70000)
    path = os.path.join(work, "stdin_bytes_child_test.bin")
    with open(path, "wb") as out:
        out.write(data)
    with open(path, "rb") as source:
        assert run_probe(probe, stdin=source) == ("ok", data)


def case_null_device(probe, _work):
    assert run_probe(probe, stdin=subprocess.DEVNULL) == ("ok", b"")


def case_cap_exact_passes(probe, _work):
    data = patterned(1000)
    assert run_probe(probe, 1000, input=data) == ("ok", data)


def case_cap_plus_one_fails_with_no_bytes(probe, _work):
    got = run_probe(probe, 1000, input=patterned(1001))
    assert got == ("err", "limit_exceeded", "stdin_size"), got


def case_nonblocking_pipe_with_a_slow_writer(probe, _work):
    data = patterned(3000)
    read_end, write_end = os.pipe()
    os.set_blocking(read_end, False)
    with subprocess.Popen([probe, "0"], stdin=read_end, stdout=subprocess.PIPE) as child:
        os.close(read_end)
        for start in range(0, len(data), 1000):
            time.sleep(0.1)
            os.write(write_end, data[start:start + 1000])
        os.close(write_end)
        output, _ = child.communicate(timeout=TIMEOUT_S)
    assert parse(output) == ("ok", data)


def case_terminal_is_refused(probe, _work):
    master, slave = os.openpty()
    try:
        got = run_probe(probe, stdin=slave)
    finally:
        os.close(master)
        os.close(slave)
    assert got == ("err", "invalid_argument", "stdin_terminal"), got


def case_closed_descriptor_fails(probe, _work):
    done = subprocess.run([probe, "0"], stdout=subprocess.PIPE, timeout=TIMEOUT_S, check=True,
                          preexec_fn=lambda: os.close(0))
    fields = done.stdout.decode("ascii").split()
    assert fields[:2] == ["err", "io_failure"] and int(fields[3]) == errno.EBADF, fields


ALL_SYSTEMS = [case_pipe_round_trip, case_writer_closes_without_bytes, case_input_above_one_chunk,
               case_redirected_file, case_null_device, case_cap_exact_passes,
               case_cap_plus_one_fails_with_no_bytes]
# The Windows console refusal is measured in stdin_read_to_end_win_test.cpp.
POSIX_ONLY = [case_nonblocking_pipe_with_a_slow_writer, case_terminal_is_refused,
              case_closed_descriptor_fails]


def case_vector_is_allocated_on_the_consumer_side(alloc_probe, work):
    data = patterned(1000)
    path = os.path.join(work, "stdin_bytes_alloc.bin")
    with open(path, "wb") as out:
        out.write(data)
    with open(path, "rb") as source:
        done = subprocess.run([alloc_probe], stdin=source, stdout=subprocess.PIPE,
                              timeout=TIMEOUT_S, check=True)
    size, matching = (int(field) for field in done.stdout.split())
    assert size == len(data) and matching >= 1, (size, matching)


def main(argv):
    probe, work, alloc_probe = argv[1], argv[2], argv[3]
    os.makedirs(work, exist_ok=True)
    cases = [(case, probe) for case in ALL_SYSTEMS + (POSIX_ONLY if os.name == "posix" else [])]
    cases.append((case_vector_is_allocated_on_the_consumer_side, alloc_probe))
    failures = 0
    for case, program in cases:
        try:
            case(program, work)
            print(f"[PASS] {case.__name__}")
        except (AssertionError, subprocess.SubprocessError, OSError, IndexError, ValueError) as why:
            failures += 1
            print(f"[FAIL] {case.__name__}: {type(why).__name__}: {str(why)[:300]}")
    print(f"--- {len(cases)} case(s), {failures} failure(s) ---")
    return 1 if failures or not cases else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
