#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# trava_busca_na_web.py - project hook that enforces GL-42: a CI job that failed twice in the
# last 24 h blocks the next push or rerun until a web search is recorded after its latest failure.
# Hook entry points: `pre` (PreToolUse on Bash), `post` (PostToolUse on WebSearch, WebFetch and the
# Firecrawl search tool). `--selftest` runs the controls with a fake gh, no network.
# Standard library only (GL-07).
#
# Exit codes: 0 allows (a visible warning is printed when the check could not run, never silent green);
# 2 blocks, with the reason on stderr in pt-br, which Claude Code shows to the model.
#
# Read-only API use per push or rerun: one run list, then one job list per attempt of each failed run
# (at most VIEW_CAP failed runs). Cancelled runs do not count.

import json
import os
import re
import shutil
import subprocess
import sys
import time
import urllib.parse
from datetime import datetime, timezone

REPO_SLUG = "petrinhu/GlintFx"
WINDOW_S = 24 * 3600
FAILED = "failure"
VIEW_CAP = 10
STATE_REL = os.path.join(".trabalho", "trava-busca", "ultima-busca")
SEARCH_TOOLS = {"WebSearch", "WebFetch", "mcp__claude_ai_Firecrawl__firecrawl_search"}

PUSH_RE = re.compile(r"""(?:^|[\s;&|(])git\s+(?:-C\s+("[^"]*"|'[^']*'|\S+)\s+)?push(?=\s|$)""")
RERUN_RE = re.compile(r"(?:^|[\s;&|(])gh\s+run\s+rerun(?=\s|$)")
REPO_FLAG_RE = re.compile(r"(?:^|\s)(?:-R|--repo)(?:\s+|=)(\S+)")


class GhError(Exception):
    """The check could not run: gh failed or its answer was not understood."""


def iso(ts):
    return datetime.fromtimestamp(ts, timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")


def parse_ts(text):
    return datetime.fromisoformat(text.replace("Z", "+00:00")).timestamp()


def git_out(args, cwd):
    try:
        proc = subprocess.run(["git", "-C", cwd] + args, capture_output=True, text=True, timeout=30)
    except (OSError, subprocess.SubprocessError):
        return None
    return proc.stdout.strip() if proc.returncode == 0 else None


def origin_slug(cwd):
    url = git_out(["remote", "get-url", "origin"], cwd)
    if not url:
        return None
    match = re.search(r"github\.com[:/]([^/\s]+)/([^/\s]+?)(?:\.git)?/?$", url, re.IGNORECASE)
    return "%s/%s" % (match.group(1), match.group(2)) if match else None


def main_root(cwd):
    out = git_out(["worktree", "list", "--porcelain"], cwd)
    if not out:
        return None
    for line in out.splitlines():
        if line.startswith("worktree "):
            return line[len("worktree "):].strip()
    return None


def target_of(command, cwd):
    """Return (kind, directory, repo_flag) for a push or rerun of this kind, else None."""
    match = PUSH_RE.search(command)
    if match:
        directory = match.group(1).strip("\"'") if match.group(1) else cwd
        if not os.path.isabs(directory):
            directory = os.path.normpath(os.path.join(cwd, directory))
        return ("push", directory, None)
    if RERUN_RE.search(command):
        flag = REPO_FLAG_RE.search(command)
        return ("rerun", cwd, flag.group(1).strip("\"'") if flag else None)
    return None


def gh_argv():
    # Override used only by the selftest: a fake gh written in Python, run through the same interpreter.
    override = os.environ.get("TRAVA_BUSCA_GH_PY")
    if override:
        return [sys.executable, "-I", override]
    return ["gh"]


def gh_api(path):
    try:
        proc = subprocess.run(gh_argv() + ["api", path], capture_output=True, text=True, timeout=60)
    except (OSError, subprocess.SubprocessError) as exc:
        raise GhError("gh nao rodou (%s)" % exc.__class__.__name__)
    if proc.returncode != 0:
        first = (proc.stderr.strip().splitlines() or ["codigo %d" % proc.returncode])[0]
        raise GhError("gh falhou: %s" % first)
    try:
        return json.loads(proc.stdout)
    except ValueError:
        raise GhError("resposta do gh nao e JSON")


def gather_failures(now):
    """Return (failures, notes): failures is a list of (job name, epoch) for failed attempts in 24 h."""
    since = now - WINDOW_S
    listing = gh_api("repos/%s/actions/runs?per_page=100&created=%s"
                     % (REPO_SLUG, urllib.parse.quote(">=" + iso(since), safe="")))
    try:
        runs = listing["workflow_runs"]
        total = int(listing["total_count"])
        recent = [r for r in runs if parse_ts(r["updated_at"]) >= since]
    except (KeyError, TypeError, ValueError):
        raise GhError("lista de execucoes com formato inesperado")
    notes = []
    if total > len(runs):
        notes.append("a lista do gh veio truncada (%d de %d execucoes)" % (len(runs), total))
    failed = sorted((r for r in recent if r.get("conclusion") == FAILED),
                    key=lambda r: r["updated_at"], reverse=True)
    if len(failed) > VIEW_CAP:
        notes.append("so as %d execucoes falhas mais recentes foram conferidas" % VIEW_CAP)
        failed = failed[:VIEW_CAP]
    failures = []
    for run in failed:
        attempts = int(run.get("run_attempt") or 1)
        for number in range(1, attempts + 1):
            payload = gh_api("repos/%s/actions/runs/%s/attempts/%d/jobs" % (REPO_SLUG, run["id"], number))
            try:
                jobs = payload["jobs"]
                for job in jobs:
                    if job.get("conclusion") == FAILED:
                        when = job.get("completed_at") or run["updated_at"]
                        failures.append((job["name"], parse_ts(when)))
            except (KeyError, TypeError, ValueError):
                raise GhError("lista de jobs com formato inesperado")
    return failures, notes


def blocking_jobs(failures, last_search):
    """Jobs with at least two failures whose latest failure has no web search after it."""
    by_name = {}
    for name, when in failures:
        by_name.setdefault(name, []).append(when)
    blocks = []
    for name, times in sorted(by_name.items()):
        if len(times) < 2:
            continue
        latest = max(times)
        if last_search is None or last_search < latest:
            blocks.append((name, len(times)))
    return blocks


def read_state(path):
    try:
        with open(path, encoding="utf-8") as handle:
            return float(handle.read().strip())
    except (OSError, ValueError):
        return None


def warn(text):
    print(json.dumps({"systemMessage": "AVISO: " + text}))


def pre(event):
    if event.get("tool_name") != "Bash":
        return 0
    command = (event.get("tool_input") or {}).get("command") or ""
    cwd = event.get("cwd") or os.getcwd()
    target = target_of(command, cwd)
    if target is None:
        return 0
    kind, directory, repo_flag = target
    slug = repo_flag if (kind == "rerun" and repo_flag) else origin_slug(directory)
    if not slug or slug.lower() != REPO_SLUG.lower():
        return 0
    now = time.time()
    root = main_root(directory) or directory
    last_search = read_state(os.path.join(root, STATE_REL))
    try:
        failures, notes = gather_failures(now)
    except GhError as exc:
        warn("a trava GL-42 nao rodou (%s); a publicacao foi permitida sem conferir falhas repetidas" % exc)
        return 0
    blocks = blocking_jobs(failures, last_search)
    if blocks:
        names = "; ".join("'%s' (%d falhas)" % (name, count) for name, count in blocks)
        sys.stderr.write(
            "TRAVA GL-42: job repetido nas ultimas 24 h: %s. Sem busca na web depois da ultima falha. "
            "Antes de enviar ou repetir o CI, faca uma busca na web (WebSearch ou WebFetch) sobre o erro "
            "e registre o que achou.\n" % names)
        return 2
    if notes:
        warn("trava GL-42 parcial: %s" % "; ".join(notes))
    return 0


def post(event):
    if event.get("tool_name") not in SEARCH_TOOLS:
        return 0
    cwd = event.get("cwd") or os.getcwd()
    path = os.path.join(main_root(cwd) or cwd, STATE_REL)
    try:
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(repr(time.time()))
    except OSError as exc:
        sys.stderr.write("AVISO: nao gravou a busca na web da trava GL-42 (%s)\n" % exc)
    return 0


def main(argv):
    mode = argv[0] if argv else ""
    try:
        event = json.load(sys.stdin)
    except ValueError:
        if mode == "pre":
            warn("a trava GL-42 nao rodou (entrada do hook invalida); a publicacao foi permitida")
        return 0
    if mode == "pre":
        return pre(event)
    if mode == "post":
        return post(event)
    sys.stderr.write("uso: trava_busca_na_web.py pre|post|--selftest\n")
    return 1


# ---------------------------------------------------------------------------
# selftest: controls. Each control runs the real hook as a subprocess, with
# TRAVA_BUSCA_GH_PY pointing at a fake gh written into a fixture directory.
# ---------------------------------------------------------------------------

SELF = os.path.abspath(__file__)
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(SELF)))
GLINT_URL = "git@github.com:petrinhu/GlintFx.git"
OTHER_URL = "git@github.com:petrinhu/gusworld_ia_autocomm.git"

FAKE_GH = '''# fake gh for the trava_busca_na_web selftest: answers from spec.json, logs each call.
import json
import os
import sys

here = os.path.dirname(os.path.abspath(__file__))
with open(os.path.join(here, "calls.log"), "a", encoding="utf-8") as log:
    log.write(" ".join(sys.argv[1:]) + "\\n")
with open(os.path.join(here, "spec.json"), encoding="utf-8") as handle:
    spec = json.load(handle)
if spec.get("gh_fail"):
    sys.stderr.write("gh: simulated failure\\n")
    sys.exit(1)
if spec.get("garbage"):
    print("<<not json>>")
    sys.exit(0)
path = sys.argv[2] if len(sys.argv) > 2 else ""
if "/attempts/" in path:
    run_id = path.split("/runs/")[1].split("/")[0]
    number = path.split("/attempts/")[1].split("/")[0]
    print(json.dumps({"jobs": spec["attempts"].get(run_id + "/" + number, [])}))
else:
    print(json.dumps({"total_count": len(spec["runs"]), "workflow_runs": spec["runs"]}))
'''


def fixture(name, origin_url, runs=(), attempts=None, gh_fail=False, garbage=False):
    directory = os.path.join(ROOT, ".trabalho", "trava-busca", "selftest", name)
    shutil.rmtree(directory, ignore_errors=True)
    os.makedirs(directory)
    subprocess.run(["git", "init", "-q", directory], check=True)
    if origin_url:
        subprocess.run(["git", "-C", directory, "remote", "add", "origin", origin_url], check=True)
    fake = os.path.join(directory, "fake_gh.py")
    with open(fake, "w", encoding="utf-8") as handle:
        handle.write(FAKE_GH)
    spec = {"runs": list(runs), "attempts": attempts or {}, "gh_fail": gh_fail, "garbage": garbage}
    with open(os.path.join(directory, "spec.json"), "w", encoding="utf-8") as handle:
        json.dump(spec, handle)
    return directory, fake


def run_rec(run_id, conclusion, hours_ago, attempt=1):
    return {"id": run_id, "name": "ci", "conclusion": conclusion, "run_attempt": attempt,
            "updated_at": iso(time.time() - hours_ago * 3600), "head_branch": "main"}


def job_rec(name, conclusion, hours_ago):
    return {"name": name, "conclusion": conclusion, "completed_at": iso(time.time() - hours_ago * 3600)}


def invoke(mode, directory, fake, command=None, tool=None):
    if mode == "pre":
        event = {"tool_name": "Bash", "tool_input": {"command": command}, "cwd": directory}
    else:
        event = {"tool_name": tool, "tool_input": {}, "cwd": directory}
    env = dict(os.environ)
    env["TRAVA_BUSCA_GH_PY"] = fake
    proc = subprocess.run([sys.executable, "-I", SELF, mode], input=json.dumps(event),
                          capture_output=True, text=True, env=env, cwd=directory, timeout=120)
    return proc.returncode, proc.stdout, proc.stderr


def gh_calls(directory):
    path = os.path.join(directory, "calls.log")
    if not os.path.exists(path):
        return 0
    with open(path, encoding="utf-8") as handle:
        return len(handle.read().splitlines())


def repeated_failure_runs():
    runs = [run_rec(2, FAILED, 1), run_rec(1, FAILED, 2)]
    attempts = {"2/1": [job_rec("build", FAILED, 1)], "1/1": [job_rec("build", FAILED, 2)]}
    return runs, attempts


CONTROLS = []


def control(name):
    def register(fn):
        CONTROLS.append((name, fn))
        return fn
    return register


@control("push de outro repositorio passa sem chamar gh")
def _c_other_repo():
    runs, attempts = repeated_failure_runs()
    directory, fake = fixture("other", OTHER_URL, runs, attempts)
    rc, _, _ = invoke("pre", directory, fake, command="git push origin main")
    assert rc == 0, "rc %d" % rc
    assert gh_calls(directory) == 0, "chamou gh para repositorio alheio"


@control("push do GlintFx sem falha repetida passa")
def _c_clean_push():
    directory, fake = fixture("clean", GLINT_URL, [run_rec(3, "success", 1)])
    rc, _, _ = invoke("pre", directory, fake, command="git push origin w9c-x")
    assert rc == 0, "rc %d" % rc
    assert gh_calls(directory) == 1, "esperava uma chamada (lista), veio %d" % gh_calls(directory)


@control("job que falhou duas vezes sem busca bloqueia")
def _c_block_no_search():
    runs, attempts = repeated_failure_runs()
    directory, fake = fixture("block", GLINT_URL, runs, attempts)
    rc, _, err = invoke("pre", directory, fake, command="git push origin w9c-x")
    assert rc == 2, "rc %d" % rc
    assert "'build'" in err and "TRAVA GL-42" in err, err


@control("busca registrada depois da ultima falha libera")
def _c_search_after():
    runs, attempts = repeated_failure_runs()
    directory, fake = fixture("after", GLINT_URL, runs, attempts)
    invoke("post", directory, fake, tool="WebSearch")
    rc, _, err = invoke("pre", directory, fake, command="git push origin w9c-x")
    assert rc == 0, "rc %d: %s" % (rc, err)


@control("busca anterior a ultima falha ainda bloqueia")
def _c_search_before():
    runs, attempts = repeated_failure_runs()
    directory, fake = fixture("before", GLINT_URL, runs, attempts)
    state = os.path.join(directory, STATE_REL)
    os.makedirs(os.path.dirname(state), exist_ok=True)
    with open(state, "w", encoding="utf-8") as handle:
        handle.write(repr(time.time() - 3 * 3600))
    rc, _, _ = invoke("pre", directory, fake, command="git push origin w9c-x")
    assert rc == 2, "rc %d" % rc


@control("execucoes canceladas nao contam")
def _c_cancelled():
    runs = [run_rec(2, "cancelled", 1), run_rec(1, "cancelled", 2)]
    attempts = {"2/1": [job_rec("build", "cancelled", 1)], "1/1": [job_rec("build", "cancelled", 2)]}
    directory, fake = fixture("cancelled", GLINT_URL, runs, attempts)
    rc, _, _ = invoke("pre", directory, fake, command="git push origin w9c-x")
    assert rc == 0, "rc %d" % rc


@control("run com attempt 2 conta a falha de cada tentativa")
def _c_attempts():
    runs = [run_rec(7, FAILED, 1, attempt=2)]
    attempts = {"7/1": [job_rec("lint", FAILED, 2)], "7/2": [job_rec("lint", FAILED, 1)]}
    directory, fake = fixture("attempts", GLINT_URL, runs, attempts)
    rc, _, err = invoke("pre", directory, fake, command="git push origin w9c-x")
    assert rc == 2, "rc %d: %s" % (rc, err)
    assert "'lint'" in err, err


@control("prefixo de ambiente CLAUDE_PUBLISH_OK=1 e detectado")
def _c_env_prefix():
    runs, attempts = repeated_failure_runs()
    directory, fake = fixture("prefix", GLINT_URL, runs, attempts)
    rc, _, _ = invoke("pre", directory, fake, command="CLAUDE_PUBLISH_OK=1 git push origin w9c-x")
    assert rc == 2, "rc %d" % rc


@control("gh run rerun no GlintFx bloqueia")
def _c_rerun():
    runs, attempts = repeated_failure_runs()
    directory, fake = fixture("rerun", GLINT_URL, runs, attempts)
    rc, _, _ = invoke("pre", directory, fake, command="gh run rerun 123 --failed")
    assert rc == 2, "rc %d" % rc


@control("falha do gh permite e avisa (nunca verde silencioso)")
def _c_gh_fail_warns():
    directory, fake = fixture("ghfail", GLINT_URL, gh_fail=True)
    rc, out, _ = invoke("pre", directory, fake, command="git push origin w9c-x")
    assert rc == 0, "rc %d" % rc
    assert "nao rodou" in out and "systemMessage" in out, "sem aviso: %r" % out


@control("falhas com mais de 24 h nao contam")
def _c_window():
    runs = [run_rec(2, FAILED, 30), run_rec(1, FAILED, 31)]
    attempts = {"2/1": [job_rec("build", FAILED, 30)], "1/1": [job_rec("build", FAILED, 31)]}
    directory, fake = fixture("window", GLINT_URL, runs, attempts)
    rc, _, _ = invoke("pre", directory, fake, command="git push origin w9c-x")
    assert rc == 0, "rc %d" % rc


@control("git -C apontando para outro repositorio passa")
def _c_dash_c_other():
    runs, attempts = repeated_failure_runs()
    directory, fake = fixture("dashc", GLINT_URL, runs, attempts)
    other, _ = fixture("dashc_other", OTHER_URL)
    rc, _, _ = invoke("pre", directory, fake, command="git -C %s push origin main" % other)
    assert rc == 0, "rc %d" % rc
    assert gh_calls(directory) == 0, "chamou gh para o repositorio alheio via -C"


@control("post registra o instante da busca na web")
def _c_post_records():
    directory, fake = fixture("post", GLINT_URL)
    rc, _, _ = invoke("post", directory, fake, tool="WebFetch")
    assert rc == 0, "rc %d" % rc
    value = read_state(os.path.join(directory, STATE_REL))
    assert value is not None and abs(value - time.time()) < 600, "estado nao gravado"


def selftest():
    failures = []
    for name, fn in CONTROLS:
        try:
            fn()
        except AssertionError as exc:
            failures.append((name, str(exc)))
    for name, why in failures:
        print("FALHOU: %s: %s" % (name, why))
    if failures:
        return 1
    print("selftest: %d controles OK" % len(CONTROLS))
    return 0


if __name__ == "__main__":
    if len(sys.argv) >= 2 and sys.argv[1] == "--selftest":
        sys.exit(selftest())
    sys.exit(main(sys.argv[1:]))
