#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# trava_busca_na_web.py - project hook that enforces GL-42: a CI job that failed twice in the
# last 24 h blocks the next push or rerun until a web search is recorded after its latest failure.
# Hook entry points: `pre` (PreToolUse on Bash, Agent and SendMessage), `post` (PostToolUse on WebSearch,
# WebFetch, the Firecrawl search tool, and on Agent and SendMessage to record a review dispatch).
# A third review of the same PR or slice (keys read from the dispatch title, recorded in the
# .trabalho/trava-busca/revisoes file) is blocked unless a web search came after the latest recorded review. `--selftest` runs the controls with a fake gh, no network.
# Standard library only (GL-07).
#
# Exit codes: 0 allows (a visible warning is printed when the check could not run, never silent green);
# 2 blocks, with the reason on stderr in pt-br, which Claude Code shows to the model.
#
# Read-only API use per push or rerun: the runs of the last 30 days (paged, at most MAX_PAGES pages), then
# the paged job list of each attempt of the failed runs (at most VIEW_CAP runs). Only jobs completed in the
# last 24 h, and only runs of petrinhu/GlintFx (head_repository), count. Cancelled runs do not count.

"""Deliberately over-broad trigger (GL-42), always checking petrinhu/GlintFx.

There is no shell parser and no target resolution: no shlex, no cd tracking, no remote lookup. The check
runs whenever the raw text of a Bash command, after joining backslash-newline pairs and removing quotes
and backslashes, contains `git` followed later by `push`, or `gh` followed later by `run` and then
`rerun`, with any flags, quoting, shell keywords or lines in between. Every target is treated as GlintFx,
so a push to another repository also runs one check. Known accepted false positives: a commit message,
echo or grep whose text contains "git ... push" triggers the check, which costs one web search and nothing
else. A false negative is not accepted: the rule trades precision for never letting a GlintFx push slip.
"""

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
LOOKBACK_S = 30 * 24 * 3600
PAGE = 100
MAX_PAGES = 10
FAILED = "failure"
VIEW_CAP = 10
STATE_REL = os.path.join(".trabalho", "trava-busca", "ultima-busca")
REVIEW_REL = os.path.join(".trabalho", "trava-busca", "revisoes")
SEARCH_TOOLS = {"WebSearch", "WebFetch", "mcp__claude_ai_Firecrawl__firecrawl_search"}
REVIEW_TOOLS = {"Agent", "SendMessage"}
REVIEW_RE = re.compile(r"revis|review", re.IGNORECASE)
PR_KEY_RE = re.compile(r"#(\d{1,6})\b")
SLICE_KEY_RE = re.compile(r"\b[A-Za-z]{1,4}\d{1,3}[A-Za-z]?(?:[.\-][A-Za-z0-9]+)*")
MAX_KEYS = 5

SAFE_NAME_RE = re.compile(r"[^A-Za-z0-9 ._()/-]")
# Over-broad on purpose (see the module docstring): the raw text, with quotes and backslashes removed.
PUSH_RE = re.compile(r"git[\s\S]*push", re.IGNORECASE)
RERUN_RE = re.compile(r"gh[\s\S]*run[\s\S]*rerun", re.IGNORECASE)


class GhError(Exception):
    """The check could not run: gh failed or its answer was not understood."""


def iso(ts):
    return datetime.fromtimestamp(ts, timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")


def parse_ts(text):
    return datetime.fromisoformat(text.replace("Z", "+00:00")).timestamp()


def git_out(args, cwd):
    if cwd is None:
        return None
    try:
        proc = subprocess.run(["git", "-C", cwd] + args, capture_output=True, text=True, timeout=30)
    except (OSError, subprocess.SubprocessError):
        return None
    return proc.stdout.strip() if proc.returncode == 0 else None


def main_root(cwd):
    out = git_out(["worktree", "list", "--porcelain"], cwd)
    if not out:
        return None
    for line in out.splitlines():
        if line.startswith("worktree "):
            return line[len("worktree "):].strip()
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


def paged(path, key):
    """All items of a paginated gh list, PAGE per call and at most MAX_PAGES calls; returns (items, total)."""
    items = []
    page = 1
    sep = "&" if "?" in path else "?"
    while True:
        payload = gh_api("%s%sper_page=%d&page=%d" % (path, sep, PAGE, page))
        try:
            batch = payload[key]
            total = int(payload["total_count"])
        except (KeyError, TypeError, ValueError):
            raise GhError("lista do gh com formato inesperado")
        items.extend(batch)
        if not batch or len(items) >= total or page >= MAX_PAGES:
            return items, total
        page += 1


def gather_failures(now):
    """Return (failures, notes): failures is a list of (job name, epoch) for failed attempts completed in 24 h."""
    since = now - WINDOW_S
    created = urllib.parse.quote(">=" + iso(now - LOOKBACK_S), safe="")
    runs, total = paged("repos/%s/actions/runs?created=%s" % (REPO_SLUG, created), "workflow_runs")
    notes = []
    if total > len(runs):
        notes.append("execucoes conferidas: %d de %d dos ultimos 30 dias (teto de %d paginas)"
                     % (len(runs), total, MAX_PAGES))
    try:
        # head_repository is untrusted CI data: a fork's run never counts, only this repository's.
        own = [r for r in runs
               if str(((r.get("head_repository") or {}).get("full_name")) or "").lower() == REPO_SLUG.lower()]
        # A job completed in the window implies its run was updated in it, so older runs are skipped here;
        # the job completion time is checked again below.
        failed = sorted((r for r in own if r.get("conclusion") == FAILED
                         and parse_ts(r["updated_at"]) >= since),
                        key=lambda r: r["updated_at"], reverse=True)
    except (KeyError, TypeError, ValueError, AttributeError):
        raise GhError("lista de execucoes com formato inesperado")
    if len(failed) > VIEW_CAP:
        notes.append("so as %d execucoes falhas mais recentes foram conferidas" % VIEW_CAP)
        failed = failed[:VIEW_CAP]
    failures = []
    for run in failed:
        attempts = int(run.get("run_attempt") or 1)
        for number in range(1, attempts + 1):
            jobs, _ = paged("repos/%s/actions/runs/%s/attempts/%d/jobs" % (REPO_SLUG, run["id"], number), "jobs")
            try:
                for job in jobs:
                    if job.get("conclusion") != FAILED:
                        continue
                    when = parse_ts(job.get("completed_at") or run["updated_at"])
                    if when >= since:
                        failures.append((str(job["name"]), when))
            except (KeyError, TypeError, ValueError):
                raise GhError("lista de jobs com formato inesperado")
    return failures, notes


def safe_name(name):
    """Job name as printed: letters, digits, space and ._()/- only, at most 80 characters."""
    return SAFE_NAME_RE.sub("", name)[:80]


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


def review_fields(event):
    """(is_review, keys) of an Agent or SendMessage call: review wording in the title, keys from the title."""
    tool = event.get("tool_name")
    tool_input = event.get("tool_input") or {}
    if tool == "SendMessage":
        title = str(tool_input.get("summary") or "")
        kind = ""
    else:
        title = str(tool_input.get("description") or "")
        kind = str(tool_input.get("subagent_type") or "")
    keys = []
    for match in PR_KEY_RE.finditer(title):
        keys.append("pr" + match.group(1))
    for match in SLICE_KEY_RE.finditer(title):
        keys.append(match.group(0).lower())
    unique = []
    for key in keys:
        if key not in unique:
            unique.append(key)
    return bool(REVIEW_RE.search(title + " " + kind)), unique[:MAX_KEYS]


def read_reviews(root):
    """(key, epoch) pairs from the append-only file; corrupt lines are skipped, a missing file is empty."""
    path = os.path.join(root, REVIEW_REL)
    if not os.path.exists(path):
        return []
    pairs = []
    with open(path, encoding="utf-8") as handle:
        for line in handle:
            key, sep, when = line.rstrip("\n").partition("\t")
            if not sep or not key:
                continue
            try:
                pairs.append((key, float(when)))
            except ValueError:
                continue
    return pairs


def pre_review(event):
    try:
        is_review, keys = review_fields(event)
        if not is_review:
            return 0
        if not keys:
            warn("trava de revisao GL-42 sem PR ou fatia no titulo; a revisao nao foi contada")
            return 0
        cwd = event.get("cwd") or os.getcwd()
        root = main_root(cwd) or cwd
        now = time.time()
        pairs = read_reviews(root)
        last_search = read_state(os.path.join(root, STATE_REL))
        reviews = [(key, when) for key, when in pairs if key in keys and when >= now - LOOKBACK_S]
        blocks = blocking_jobs(reviews, last_search)
        if blocks:
            names = "; ".join("'%s' (%d revisoes)" % (safe_name(key), count) for key, count in blocks)
            sys.stderr.write(
                "TRAVA GL-42: revisao repetida da fatia ou PR: %s. Sem busca na web depois da ultima "
                "revisao. Antes de despachar outra revisao, faca uma busca na web (WebSearch ou WebFetch) "
                "sobre o problema e registre o que achou.\n" % names)
            return 2
        return 0
    except (OSError, ValueError, TypeError, AttributeError) as exc:
        warn("a trava de revisao GL-42 nao rodou (%s); a revisao foi permitida sem conferir"
             % exc.__class__.__name__)
        return 0


def post_review(event):
    try:
        is_review, keys = review_fields(event)
        if not is_review or not keys:
            return 0
        cwd = event.get("cwd") or os.getcwd()
        path = os.path.join(main_root(cwd) or cwd, REVIEW_REL)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        now = time.time()
        with open(path, "a", encoding="utf-8") as handle:
            for key in keys:
                handle.write("%s\t%r\n" % (key, now))
    except (OSError, ValueError, TypeError, AttributeError) as exc:
        warn("nao gravou a revisao da trava GL-42 (%s)" % exc.__class__.__name__)
    return 0


def pre(event):
    if event.get("tool_name") in REVIEW_TOOLS:
        return pre_review(event)
    if event.get("tool_name") != "Bash":
        return 0
    command = (event.get("tool_input") or {}).get("command") or ""
    cwd = event.get("cwd") or os.getcwd()
    text = re.sub(r"[\"'\\]", "", command.replace("\\\n", ""))
    if not (PUSH_RE.search(text) or RERUN_RE.search(text)):
        return 0
    now = time.time()
    root = main_root(cwd) or cwd
    last_search = read_state(os.path.join(root, STATE_REL))
    try:
        failures, notes = gather_failures(now)
    except GhError as exc:
        warn("a trava GL-42 nao rodou (%s); a publicacao foi permitida sem conferir falhas repetidas" % exc)
        return 0
    blocks = blocking_jobs(failures, last_search)
    if blocks:
        names = "; ".join("'%s' (%d falhas)" % (safe_name(name), count) for name, count in blocks)
        sys.stderr.write(
            "TRAVA GL-42: job repetido nas ultimas 24 h: %s. Sem busca na web depois da ultima falha. "
            "Antes de enviar ou repetir o CI, faca uma busca na web (WebSearch ou WebFetch) sobre o erro "
            "e registre o que achou.\n" % names)
        return 2
    if notes:
        warn("trava GL-42 parcial: %s" % "; ".join(notes))
    return 0


def post(event):
    if event.get("tool_name") in REVIEW_TOOLS:
        return post_review(event)
    if event.get("tool_name") not in SEARCH_TOOLS:
        return 0
    cwd = event.get("cwd") or os.getcwd()
    path = os.path.join(main_root(cwd) or cwd, STATE_REL)
    try:
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(repr(time.time()))
    except OSError as exc:
        warn("nao gravou a busca na web da trava GL-42 (%s)" % exc)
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
from urllib.parse import parse_qs, urlsplit
url = urlsplit(sys.argv[2] if len(sys.argv) > 2 else "")
query = parse_qs(url.query)
per_page = int(query.get("per_page", ["30"])[0])
page = int(query.get("page", ["1"])[0])
def window(items):
    return items[(page - 1) * per_page:page * per_page]
if "/attempts/" in url.path:
    run_id = url.path.split("/runs/")[1].split("/")[0]
    number = url.path.split("/attempts/")[1].split("/")[0]
    jobs = spec["attempts"].get(run_id + "/" + number, [])
    print(json.dumps({"total_count": len(jobs), "jobs": window(jobs)}))
else:
    print(json.dumps({"total_count": len(spec["runs"]), "workflow_runs": window(spec["runs"])}))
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
            "updated_at": iso(time.time() - hours_ago * 3600), "head_branch": "main",
            "head_repository": {"full_name": "petrinhu/GlintFx"}}


def job_rec(name, conclusion, hours_ago):
    return {"name": name, "conclusion": conclusion, "completed_at": iso(time.time() - hours_ago * 3600)}


def invoke(mode, directory, fake, command=None, tool=None, tool_input=None):
    if tool_input is not None:
        event = {"tool_name": tool, "tool_input": tool_input, "cwd": directory}
    elif mode == "pre":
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


@control("post registra o instante da busca na web")
def _c_post_records():
    directory, fake = fixture("post", GLINT_URL)
    rc, _, _ = invoke("post", directory, fake, tool="WebFetch")
    assert rc == 0, "rc %d" % rc
    value = read_state(os.path.join(directory, STATE_REL))
    assert value is not None and abs(value - time.time()) < 600, "estado nao gravado"


@control("git com -c antes do push nao esconde o push")
def _c_git_dash_c():
    runs, attempts = repeated_failure_runs()
    directory, fake = fixture("dashc_opt", GLINT_URL, runs, attempts)
    rc, _, err = invoke("pre", directory, fake, command="git -c user.name=x push origin w9c-x")
    assert rc == 2, "rc %d" % rc


@control("push para remoto nao resolvido roda a checagem")
def _c_push_unresolved():
    runs, attempts = repeated_failure_runs()
    directory, fake = fixture("unresolved", OTHER_URL, runs, attempts)
    rc, _, err = invoke("pre", directory, fake, command="git push $DEST main")
    assert rc == 2, "rc %d: %s" % (rc, err)


@control("-R de outro segmento nao vale para o gh run rerun")
def _c_repo_flag_other_segment():
    runs, attempts = repeated_failure_runs()
    directory, fake = fixture("rflag", GLINT_URL, runs, attempts)
    rc, _, err = invoke("pre", directory, fake,
                        command="gh run list -R petrinhu/gusworld_ia_autocomm && gh run rerun 123")
    assert rc == 2, "rc %d: %s" % (rc, err)


@control("-R em forma de HOST/OWNER/REPO ou URL e normalizado")
def _c_repo_flag_forms():
    runs, attempts = repeated_failure_runs()
    directory, fake = fixture("rforms", GLINT_URL, runs, attempts)
    for flag in ("github.com/PetrinHu/GlintFx", "--repo=https://github.com/petrinhu/glintfx.git"):
        rc, _, err = invoke("pre", directory, fake, command="gh run rerun 123 -R " + flag)
        assert rc == 2, "%s: rc %d" % (flag, rc)


@control("execucao de fork (head_repository alheio) nao conta")
def _c_fork_not_counted():
    runs, attempts = repeated_failure_runs()
    for run in runs:
        run["head_repository"] = {"full_name": "outro/GlintFx"}
    directory, fake = fixture("fork", GLINT_URL, runs, attempts)
    rc, _, err = invoke("pre", directory, fake, command="git push origin w9c-x")
    assert rc == 0, "rc %d: %s" % (rc, err)


@control("falha na segunda pagina de jobs conta")
def _c_jobs_paged():
    runs = [run_rec(2, FAILED, 1), run_rec(1, FAILED, 2)]
    attempts = {"2/1": [job_rec("ok%d" % i, "success", 1) for i in range(100)] + [job_rec("build", FAILED, 1)],
                "1/1": [job_rec("build", FAILED, 2)]}
    directory, fake = fixture("jobspaged", GLINT_URL, runs, attempts)
    rc, _, err = invoke("pre", directory, fake, command="git push origin w9c-x")
    assert rc == 2, "rc %d: %s" % (rc, err)


@control("falha na segunda pagina de execucoes conta")
def _c_runs_paged():
    runs = [run_rec(100 + i, "success", 1) for i in range(100)]
    runs += [run_rec(2, FAILED, 1), run_rec(1, FAILED, 2)]
    _, attempts = repeated_failure_runs()
    directory, fake = fixture("runspaged", GLINT_URL, runs, attempts)
    rc, _, err = invoke("pre", directory, fake, command="git push origin w9c-x")
    assert rc == 2, "rc %d: %s" % (rc, err)


@control("listagem de execucoes cobre 30 dias")
def _c_window_30d():
    directory, fake = fixture("win30", GLINT_URL, [run_rec(3, "success", 1)])
    invoke("pre", directory, fake, command="git push origin w9c-x")
    with open(os.path.join(directory, "calls.log"), encoding="utf-8") as handle:
        first = handle.read().splitlines()[0]
    match = re.search(r"created=([^&\s]+)", first)
    assert match, "sem filtro created: %s" % first
    value = urllib.parse.unquote(match.group(1))
    assert value.startswith(">="), value
    expected = time.time() - 30 * 86400
    assert abs(parse_ts(value[2:]) - expected) < 600, "janela diferente de 30 dias: %s" % value


@control("job falho ha mais de 24 h nao conta, mesmo com run recente")
def _c_job_time_window():
    runs = [run_rec(2, FAILED, 1), run_rec(1, FAILED, 2)]
    attempts = {"2/1": [job_rec("build", FAILED, 30)], "1/1": [job_rec("build", FAILED, 2)]}
    directory, fake = fixture("jobtime", GLINT_URL, runs, attempts)
    rc, _, err = invoke("pre", directory, fake, command="git push origin w9c-x")
    assert rc == 0, "rc %d: %s" % (rc, err)


@control("nome de job e saneado e limitado antes de imprimir")
def _c_sanitize():
    for raw, shown in (("build\x1b[31m\nFAKE", "build31mFAKE"), ("x" * 200, "x" * 80)):
        runs, _ = repeated_failure_runs()
        attempts = {"2/1": [job_rec(raw, FAILED, 1)], "1/1": [job_rec(raw, FAILED, 2)]}
        directory, fake = fixture("sanitize", GLINT_URL, runs, attempts)
        rc, _, err = invoke("pre", directory, fake, command="git push origin w9c-x")
        assert rc == 2, "rc %d" % rc
        assert "\x1b" not in err, "escape ANSI impresso"
        assert "'%s'" % shown in err, "nome nao saneado: %r" % err
        assert "'%s'" % ("x" * 81) not in err, "nome nao limitado"


@control("aviso do post sai como systemMessage no stdout, nao no stderr")
def _c_post_stdout():
    directory, fake = fixture("poststdout", GLINT_URL)
    blocked = os.path.join(directory, ".trabalho", "trava-busca")
    os.makedirs(os.path.dirname(blocked), exist_ok=True)
    with open(blocked, "w", encoding="utf-8") as handle:
        handle.write("arquivo no lugar do diretorio")
    rc, out, err = invoke("post", directory, fake, tool="WebSearch")
    assert rc == 0, "rc %d" % rc
    assert err == "", "aviso no stderr: %r" % err
    assert "systemMessage" in json.loads(out), "sem systemMessage: %r" % out


def expect_block(name, command, origin=OTHER_URL, setup=None, other=False):
    runs, attempts = repeated_failure_runs()
    directory, fake = fixture(name, origin, runs, attempts)
    if setup is not None:
        setup(directory)
    if other:
        other_dir, _ = fixture(name + "_repo", OTHER_URL)
        command = command.replace("OTHER", other_dir)
    rc, _, err = invoke("pre", directory, fake, command=command)
    assert rc == 2, "rc %d: %s" % (rc, err)
    assert gh_calls(directory) >= 1, "bloqueou sem consultar o gh"


def expect_allow(name, command):
    runs, attempts = repeated_failure_runs()
    directory, fake = fixture(name, GLINT_URL, runs, attempts)
    rc, _, err = invoke("pre", directory, fake, command=command)
    assert rc == 0, "rc %d: %s" % (rc, err)
    assert gh_calls(directory) == 0, "consultou o gh sem push nem rerun"


def _setup_push_remote(directory):
    subprocess.run(["git", "-C", directory, "remote", "add", "glint", GLINT_URL], check=True)
    subprocess.run(["git", "-C", directory, "config", "branch.main.pushRemote", "glint"], check=True)


@control("quebra de linha separa comandos e o push nao some")
def _c_newline_separator():
    expect_block("nl", "cd OTHER\ngit push origin main", other=True)


@control("# dentro de palavra nao esconde o push")
def _c_hash_in_word():
    expect_block("hash", "echo a#b && git push origin main")


@control("if/then nao esconde o push")
def _c_if_then():
    expect_block("ifthen", "if true; then git push origin main; fi")


@control("laco do nao esconde o push")
def _c_for_do():
    expect_block("fordo", "for x in 1; do git push origin main; done")


@control("chaves nao escondem o push")
def _c_braces():
    expect_block("braces", "{ git push origin main; }")


@control("bash -c nao esconde o push")
def _c_bash_c():
    expect_block("bashc", "bash -c 'git push origin main'")


@control("cd dentro de subshell para outro repositorio nao libera o push")
def _c_subshell_cd():
    expect_block("subcd", "(cd OTHER) && git push origin main", origin=GLINT_URL, other=True)


@control("cd depois de || para outro repositorio nao libera o push")
def _c_or_cd():
    expect_block("orcd", "false || cd OTHER; git push origin main", origin=GLINT_URL, other=True)


@control("git push --repo= para o GlintFx com origin alheio bloqueia")
def _c_push_repo_flag():
    expect_block("pushrepo", "git push --repo=git@github.com:petrinhu/GlintFx.git origin w9c-x")


@control("pushRemote da branch para o GlintFx bloqueia git push sem argumentos")
def _c_push_remote_config():
    expect_block("pushremote", "git push", setup=_setup_push_remote)


@control("gh -R de outro repositorio antes de run rerun bloqueia")
def _c_gh_repo_before_run():
    expect_block("ghR", "gh -R petrinhu/gusworld_ia_autocomm run rerun 123")


@control("contrabarra com quebra de linha nao esconde o push")
def _c_backslash_newline():
    expect_block("bsnl", "gi\\\nt pu\\\nsh origin main")


@control("comandos sem push nem rerun nao consultam o gh")
def _c_negative_controls():
    expect_allow("neg_status", "git status")
    expect_allow("neg_list", "gh run list")
    expect_allow("neg_ls", "ls")
    expect_allow("neg_order_push", "echo push; git status")
    expect_allow("neg_order_rerun", "gh rerun run")


# Revisoes (GL-42, terceira revisao): a chave da fatia vem do titulo, em minusculas.
SLICE_KEY = "d1-fix-b"


def review_input(title, tool="Agent"):
    if tool == "SendMessage":
        return {"to": "agente-1", "summary": title, "message": "revise de novo"}
    return {"description": title, "subagent_type": "bigtech:qa-engineer", "prompt": "Revise o diff."}


def dispatch(directory, fake, title, tool="Agent"):
    """Pre, e o Post que grava a revisao se o pre deixou passar; devolve (rc, stderr)."""
    tool_input = review_input(title, tool)
    rc, _, err = invoke("pre", directory, fake, tool=tool, tool_input=tool_input)
    if rc == 0:
        invoke("post", directory, fake, tool=tool, tool_input=tool_input)
    return rc, err


def system_message(out):
    try:
        return str(json.loads(out)["systemMessage"])
    except (ValueError, KeyError, TypeError):
        return ""


def write_reviews(directory, rows):
    path = os.path.join(directory, REVIEW_REL)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "a", encoding="utf-8") as handle:
        for key, when in rows:
            handle.write("%s\t%r\n" % (key, when))


@control("terceira revisao sem busca bloqueia; as duas primeiras passam; sem gh")
def _c_review_third_blocks():
    directory, fake = fixture("review3", GLINT_URL)
    for _ in range(2):
        rc, err = dispatch(directory, fake, "Revisão adversarial da D1-fix-b")
        assert rc == 0, "revisao passou com rc %d: %s" % (rc, err)
    rc, err = dispatch(directory, fake, "Revisão adversarial da D1-fix-b")
    assert rc == 2, "3a revisao sem busca: rc %d" % rc
    assert "TRAVA GL-42" in err and "revis" in err.lower(), err
    assert gh_calls(directory) == 0, "revisao consultou o gh"


@control("busca depois da segunda revisao libera a terceira")
def _c_review_search_after():
    directory, fake = fixture("review_after", GLINT_URL)
    for _ in range(2):
        dispatch(directory, fake, "Revisão adversarial da D1-fix-b")
    invoke("post", directory, fake, tool="WebSearch")
    rc, err = dispatch(directory, fake, "Revisão adversarial da D1-fix-b")
    assert rc == 0, "rc %d: %s" % (rc, err)


@control("busca entre o despacho e a conclusao da segunda revisao ainda bloqueia")
def _c_review_search_before():
    directory, fake = fixture("review_before", GLINT_URL)
    now = time.time()
    write_reviews(directory, [(SLICE_KEY, now - 3600), (SLICE_KEY, now - 1800)])
    state = os.path.join(directory, STATE_REL)
    os.makedirs(os.path.dirname(state), exist_ok=True)
    with open(state, "w", encoding="utf-8") as handle:
        handle.write(repr(now - 2700))
    rc, err = dispatch(directory, fake, "Revisão adversarial da D1-fix-b")
    assert rc == 2, "rc %d" % rc


@control("revisoes de PRs diferentes nao somam")
def _c_review_keys_apart():
    directory, fake = fixture("review_keys", GLINT_URL)
    for _ in range(2):
        rc, err = dispatch(directory, fake, "Revisão do PR #10")
        assert rc == 0, "rc %d: %s" % (rc, err)
    rc, err = dispatch(directory, fake, "Revisão do PR #11")
    assert rc == 0, "PR #11 contou PR #10: rc %d: %s" % (rc, err)


@control("dispatch que nao e revisao nao conta")
def _c_review_non_review_ignored():
    directory, fake = fixture("review_non", GLINT_URL)
    for _ in range(3):
        rc, err = dispatch(directory, fake, "Implementar D1-fix-b")
        assert rc == 0, "rc %d: %s" % (rc, err)
    assert not os.path.exists(os.path.join(directory, REVIEW_REL)), "implementacao foi gravada como revisao"


@control("revisao sem chave avisa e libera")
def _c_review_no_key():
    directory, fake = fixture("review_nokey", GLINT_URL)
    rc, out, err = invoke("pre", directory, fake, tool="Agent", tool_input=review_input("Revisão geral"))
    assert rc == 0, "rc %d: %s" % (rc, err)
    assert "sem PR ou fatia" in system_message(out), out


@control("arquivo de revisoes ilegivel avisa e libera, sem derrubar o hook")
def _c_review_unreadable():
    directory, fake = fixture("review_bad", GLINT_URL)
    os.makedirs(os.path.join(directory, REVIEW_REL))
    rc, out, err = invoke("pre", directory, fake, tool="Agent",
                          tool_input=review_input("Revisão da D1-fix-b"))
    assert rc == 0, "rc %d: %s" % (rc, err)
    assert "nao rodou" in system_message(out), out


@control("linha corrompida nao esconde as revisoes validas")
def _c_review_corrupt_line():
    directory, fake = fixture("review_corrupt", GLINT_URL)
    now = time.time()
    write_reviews(directory, [(SLICE_KEY, now - 3600)])
    with open(os.path.join(directory, REVIEW_REL), "a", encoding="utf-8") as handle:
        handle.write("lixo sem tabulacao\n")
    write_reviews(directory, [(SLICE_KEY, now - 1800)])
    rc, err = dispatch(directory, fake, "Revisão adversarial da D1-fix-b")
    assert rc == 2, "linha corrompida escondeu as revisoes: rc %d" % rc


@control("SendMessage que pede revisao conta como revisao")
def _c_review_send_message():
    directory, fake = fixture("review_send", GLINT_URL)
    for _ in range(2):
        rc, err = dispatch(directory, fake, "Revisão da D1-fix-b", tool="SendMessage")
        assert rc == 0, "rc %d: %s" % (rc, err)
    rc, err = dispatch(directory, fake, "Revisão da D1-fix-b", tool="SendMessage")
    assert rc == 2, "3a mensagem de revisao sem busca: rc %d" % rc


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
