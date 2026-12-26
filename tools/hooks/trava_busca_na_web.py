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
# Read-only API use per push or rerun: the runs of the last 30 days (paged, at most MAX_PAGES pages), then
# the paged job list of each attempt of the failed runs (at most VIEW_CAP runs). Only jobs completed in the
# last 24 h, and only runs of petrinhu/GlintFx (head_repository), count. Cancelled runs do not count.
# The shell command is split with shlex: every simple command is evaluated; an unresolved target runs the check.

import json
import os
import re
import shlex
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
SEARCH_TOOLS = {"WebSearch", "WebFetch", "mcp__claude_ai_Firecrawl__firecrawl_search"}

SAFE_NAME_RE = re.compile(r"[^A-Za-z0-9 ._()/-]")
GIT_OPTS_WITH_VALUE = {"-c", "--git-dir", "--work-tree", "--namespace", "--exec-path"}
PUSH_OPTS_WITH_VALUE = {"-o", "--push-option", "--receive-pack", "--exec"}
REPO_FLAGS = ("-R", "--repo")
WRAPPERS = {"env", "command", "exec", "nohup", "time"}
ASSIGN_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*=")
SHELL_PUNCT = set("();<>|&")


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


def normalize_slug(text):
    """host/owner/repo in lowercase from a URL, scp-like or HOST/OWNER/REPO form; None if not a repo address."""
    text = text.strip().strip("\"'")
    text = re.sub(r"^[a-z][a-z0-9+.-]*://", "", text, flags=re.IGNORECASE)
    text = re.sub(r"^[^@/]+@", "", text)
    if re.match(r"^[^/]*:", text):
        text = text.replace(":", "/", 1)
    parts = [p for p in text.strip("/").split("/") if p]
    if len(parts) == 3:
        host, owner, repo = parts
    elif len(parts) == 2:
        host, (owner, repo) = "github.com", parts
    else:
        return None
    if repo.lower().endswith(".git"):
        repo = repo[:-4]
    return "%s/%s/%s" % (host.lower(), owner.lower(), repo.lower())


def is_glint(slug):
    return slug == "github.com/" + REPO_SLUG.lower()


def origin_slug(cwd):
    if cwd is None:
        return None
    url = git_out(["remote", "get-url", "origin"], cwd)
    return normalize_slug(url) if url else None


def main_root(cwd):
    out = git_out(["worktree", "list", "--porcelain"], cwd)
    if not out:
        return None
    for line in out.splitlines():
        if line.startswith("worktree "):
            return line[len("worktree "):].strip()
    return None


def resolve_dir(base, target):
    """Directory after cd or -C, relative to base; None when it cannot be known statically."""
    if base is None or target == "-" or any(c in target for c in "$`"):
        return None
    target = os.path.expanduser(target)
    return os.path.normpath(target if os.path.isabs(target) else os.path.join(base, target))


def split_commands(command):
    """Simple commands as token lists, split at shell operators; None when the text does not parse."""
    lexer = shlex.shlex(command, posix=True, punctuation_chars=True)
    lexer.whitespace_split = True
    try:
        tokens = list(lexer)
    except ValueError:
        return None
    segments, current = [], []
    for tok in tokens:
        if tok and set(tok) <= SHELL_PUNCT:
            if current:
                segments.append(current)
            current = []
        else:
            current.append(tok)
    if current:
        segments.append(current)
    return segments


def remote_slug(remote, directory):
    """Slug of the push target: a URL given as is, or the URL of a remote name (--push). None if unresolved."""
    if any(c in remote for c in ":/@"):
        return normalize_slug(remote)
    url = git_out(["remote", "get-url", "--push", remote], directory)
    return normalize_slug(url) if url else None


def push_slug(args, directory):
    positional = []
    i = 0
    while i < len(args):
        if args[i] == "--":
            positional += args[i + 1:]
            break
        if args[i].startswith("-"):
            i += 2 if args[i] in PUSH_OPTS_WITH_VALUE else 1
            continue
        positional.append(args[i])
        i += 1
    remote = positional[0] if positional else (
        git_out(["config", "--get", "remote.pushDefault"], directory) or "origin")
    return remote_slug(remote, directory)


def rerun_slug(args, directory):
    """The -R of this gh run rerun only; without it, the origin of the directory."""
    repo = None
    i = 0
    while i < len(args):
        tok = args[i]
        if tok in REPO_FLAGS and i + 1 < len(args):
            repo = args[i + 1]
            i += 2
            continue
        if tok.startswith("--repo="):
            repo = tok.split("=", 1)[1]
        elif tok.startswith("-R") and len(tok) > 2:
            repo = tok[2:]
        i += 1
    if repo is not None:
        return normalize_slug(repo)
    return origin_slug(directory)


def git_parts(tokens, directory):
    """Skip git global options (-C dir moves the directory, -c k=v and --no-pager are dropped)."""
    i = 1
    while i < len(tokens) and tokens[i].startswith("-"):
        if tokens[i] == "-C" and i + 1 < len(tokens):
            directory = resolve_dir(directory, tokens[i + 1])
            i += 2
            continue
        i += 2 if tokens[i] in GIT_OPTS_WITH_VALUE else 1
    if i >= len(tokens):
        return directory, "", []
    return directory, tokens[i], tokens[i + 1:]


def targets_of(command, cwd):
    """(kind, slug, directory) for each push or rerun of the command; slug None means unresolved."""
    segments = split_commands(command)
    if segments is None:
        return [("unparsed", None, cwd)] if re.search(r"\b(?:git|gh)\b", command) else []
    found = []
    directory = cwd
    for tokens in segments:
        while tokens and (ASSIGN_RE.match(tokens[0]) or os.path.basename(tokens[0]) in WRAPPERS):
            tokens = tokens[1:]
        if not tokens:
            continue
        head = os.path.basename(tokens[0])
        if head == "cd":
            directory = resolve_dir(directory, tokens[1] if len(tokens) > 1 else "~")
        elif head == "git":
            seg_dir, sub, rest = git_parts(tokens, directory)
            if sub == "push":
                found.append(("push", push_slug(rest, seg_dir), seg_dir))
        elif head == "gh" and tokens[1:3] == ["run", "rerun"]:
            found.append(("rerun", rerun_slug(tokens[3:], directory), directory))
    return found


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


def pre(event):
    if event.get("tool_name") != "Bash":
        return 0
    command = (event.get("tool_input") or {}).get("command") or ""
    cwd = event.get("cwd") or os.getcwd()
    # An unresolved target (None slug) runs the check too: unknown never means allowed.
    pending = [d for _, slug, d in targets_of(command, cwd) if slug is None or is_glint(slug)]
    if not pending:
        return 0
    directory = pending[0] or cwd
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


@control("cd para outro repositorio antes do push passa")
def _c_cd_other():
    runs, attempts = repeated_failure_runs()
    directory, fake = fixture("cdother", GLINT_URL, runs, attempts)
    other, _ = fixture("cdother_repo", OTHER_URL)
    rc, _, err = invoke("pre", directory, fake, command="cd %s && git push origin main" % shlex.quote(other))
    assert rc == 0, "rc %d: %s" % (rc, err)
    assert gh_calls(directory) == 0, "chamou gh apos cd para outro repositorio"


@control("git com -c antes do push nao esconde o push")
def _c_git_dash_c():
    runs, attempts = repeated_failure_runs()
    directory, fake = fixture("dashc_opt", GLINT_URL, runs, attempts)
    rc, _, err = invoke("pre", directory, fake, command="git -c user.name=x push origin w9c-x")
    assert rc == 2, "rc %d" % rc


@control("push por URL de outro repositorio resolve o alvo, nao a origin")
def _c_push_url_other():
    runs, attempts = repeated_failure_runs()
    directory, fake = fixture("pushurl", GLINT_URL, runs, attempts)
    rc, _, err = invoke("pre", directory, fake,
                        command="git push git@github.com:petrinhu/gusworld_ia_autocomm.git main")
    assert rc == 0, "rc %d: %s" % (rc, err)
    assert gh_calls(directory) == 0, "chamou gh para push por URL alheia"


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
