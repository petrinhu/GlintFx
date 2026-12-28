#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# selftest_scratch.py - shared cleanup for the Python selftests' scratch folders
# (TODO.md SELFTEST-TMP-LEAK; GODS_LAWS.md GL-40).
#
# THE DEFECT (Windows, job 'Windows - estatico' of run 50445295240): a selftest
# removed its scratch folder with shutil.rmtree(..., ignore_errors=True). The git
# objects it created (.git/objects/*) are read-only on Windows, so os.unlink
# fails, the error is swallowed, and the folder stays in TMPDIR. The control
# check_selftest_tmp_leak.py then reproves. The fix below clears the read-only
# bit and retries; if the folder still exists, it raises instead of passing.
#
# This module is a library (no CLI, no selftest of its own): the five callers
# are the selftests that own a scratch folder, and check_selftest_tmp_leak.py
# is the control that measures the result.

import os
import shutil
import stat
import sys


def _clear_readonly_and_retry(func, path, _exc):
    # Windows: the blocking thing is the read-only bit of the file (git objects).
    # POSIX: unlink needs write permission on the parent directory instead.
    # Both are cleared with the other mode bits kept; only scratch folders reach here.
    for target in (os.path.dirname(path), path):
        if os.path.lexists(target):
            os.chmod(target, os.lstat(target).st_mode | stat.S_IWRITE)
    func(path)


def remove_scratch(path):
    """Remove `path` recursively. Never swallows an error: raises if it remains."""
    if sys.version_info >= (3, 12):
        shutil.rmtree(path, onexc=_clear_readonly_and_retry)
    else:
        shutil.rmtree(path, onerror=_clear_readonly_and_retry)
    if os.path.lexists(path):
        raise RuntimeError(f"pasta temporaria de selftest nao removida: {path}")
