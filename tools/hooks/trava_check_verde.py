#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# trava_check_verde.py - project hook that enforces GL-50 (the leader's order of 26/12/2026: nothing of
# the framework is released for use without a green check). PreToolUse hook (`pre`) on Bash and on the
# GitHub MCP tools that merge a pull request or write a file. `--selftest` runs the controls against
# throwaway git repositories and a fake gh, with no network. Standard library only (GL-07).
#
# Exit codes: 0 allows; 2 blocks, with the reason on stderr in pt-br, which Claude Code shows to the
# model. The registration sets onFailure to block, so a crash or a timeout of this script also blocks.

"""Release lock of GL-50 (see the GL-50 section of GODS_LAWS.md for the order and its reading).

RED STAGE: this commit carries the selftest controls only. The hook below is a stub that allows every
command, so every control that expects a block fails until the implementation lands.
"""

import itertools
import json
import os
import re
import shutil
import subprocess
import sys

FRAMEWORK_API = "petrinhu/GlintFx"
CI_WORKFLOW = ".github/workflows/ci.yml"
SELFTEST_FLAG = "TRAVA_VERDE_SELFTEST"


def pre(event):
    """Stub of the red stage: allows everything."""
    return 0


def main(argv):
    if argv[:1] != ["pre"]:
        sys.stderr.write("uso: trava_check_verde.py pre|--selftest\n")
        return 1
    try:
        event = json.loads(sys.stdin.buffer.read().decode("utf-8", "replace"))
    except ValueError:
        return 0
    return pre(event)


# ---------------------------------------------------------------------------
# selftest: controls. Each control runs the real hook as a subprocess against
# throwaway git repositories (local bare origins reached through insteadOf, so
# the configured URL is the GitHub one and nothing leaves the machine) and a
# fake gh written into the lab, chosen by TRAVA_VERDE_GH_PY and never by PATH.
# ---------------------------------------------------------------------------

SELF = os.path.abspath(__file__)
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(SELF)))
LAB_DIR = os.path.join(ROOT, ".trabalho", "trava-verde", "selftest")

GITHUB_URL = {
    "fw": "git@github.com:petrinhu/GlintFx.git",
    "bus": "git@github.com:petrinhu/gusworld_ia_autocomm.git",
    "wiki": "git@github.com:petrinhu/GlintFx.wiki.git",
    "other": "git@github.com:someone/other.git",
}

FAKE_GH = r'''# fake gh for the trava_check_verde selftest: answers from spec.json and logs each call.
# Pure Python that starts no process of its own, so it cannot recurse.
import json
import os
import sys
from urllib.parse import parse_qs, urlsplit

HERE = os.path.dirname(os.path.abspath(__file__))
ARGS = sys.argv[1:]
with open(os.path.join(HERE, "calls.log"), "a", encoding="utf-8") as log:
    log.write(" ".join(ARGS) + "\n")
with open(os.path.join(HERE, "spec.json"), encoding="utf-8") as handle:
    SPEC = json.load(handle)


def answer(payload, code=0):
    sys.stdout.write(json.dumps(payload))
    sys.exit(code)


def not_found():
    sys.stderr.write("gh: Not Found (HTTP 404)\n")
    sys.exit(1)


if SPEC.get("gh_fail"):
    sys.stderr.write("gh: simulated failure\n")
    sys.exit(1)
if SPEC.get("garbage"):
    sys.stdout.write("<<not json>>")
    sys.exit(0)

if ARGS[:1] == ["api"] and len(ARGS) > 1:
    url = urlsplit(ARGS[1])
    parts = url.path.strip("/").split("/")
    query = {key: values[0] for key, values in parse_qs(url.query).items()}
    rest = parts[3:] if len(parts) > 3 and parts[0] == "repos" else []
    if rest == ["actions", "runs"]:
        def wanted(run):
            for key, field in (("head_sha", "head_sha"), ("branch", "head_branch"), ("event", "event")):
                if key in query and run.get(field) != query[key]:
                    return False
            return True
        runs = [run for run in SPEC["runs"] if wanted(run)]
        per_page = int(query.get("per_page", "30"))
        page = int(query.get("page", "1"))
        answer({"total_count": len(runs), "workflow_runs": runs[(page - 1) * per_page:page * per_page]})
    if rest[:1] == ["branches"]:
        sha = SPEC["branches"].get("/".join(rest[1:]))
        if sha is None:
            not_found()
        answer({"name": "/".join(rest[1:]), "commit": {"sha": sha}})
    if rest[:1] == ["commits"]:
        sha = SPEC["commits"].get("/".join(rest[1:]))
        if sha is None:
            not_found()
        answer({"sha": sha})
    if rest[:3] == ["git", "ref", "tags"]:
        obj = SPEC["remote_tags"].get("/".join(rest[3:]))
        if obj is None:
            not_found()
        answer({"ref": "refs/tags/" + "/".join(rest[3:]), "object": obj})
    if rest[:2] == ["git", "tags"] and len(rest) == 3:
        sha = SPEC["tag_objects"].get(rest[2])
        if sha is None:
            not_found()
        answer({"object": {"sha": sha, "type": "commit"}})
    not_found()

if ARGS[:2] == ["pr", "view"]:
    selector = ARGS[2] if len(ARGS) > 2 and not ARGS[2].startswith("-") else "_current"
    pr = SPEC["prs"].get(selector)
    if pr is None:
        sys.stderr.write("no pull requests found\n")
        sys.exit(1)
    answer(pr)

if ARGS[:2] == ["pr", "checks"] and len(ARGS) > 2:
    checks = SPEC["checks"].get(ARGS[2])
    if checks is None:
        sys.stderr.write("no checks reported\n")
        sys.exit(1)
    buckets = {str(check.get("bucket")) for check in checks}
    answer(checks, 8 if "pending" in buckets else (1 if buckets - {"pass", "skipping"} else 0))

if ARGS[:2] == ["alias", "list"]:
    for name, expansion in sorted(SPEC.get("aliases", {}).items()):
        sys.stdout.write("%s: %s\n" % (name, expansion))
    sys.exit(0)

sys.stderr.write("fake gh: unknown call\n")
sys.exit(1)
'''

RUN_IDS = itertools.count(1)
HEAD_SHA = "a" * 40
NEW_MSG = "inbox/gusworld/20261226-2200-glintfx-teste.md"
PING_MSG = "inbox/glintfx/20261201-0000-gusworld-ping.md"
IMAGE_WORKFLOW = ".github/workflows/ci-imagem-arch.yml"


def q(path):
    """A path as one single-quoted shell word."""
    return "'" + path.replace("'", "'\\''") + "'"


def message(sender, dest, subject, body="Texto."):
    return "---\nde: %s\npara: %s\nassunto: \"%s\"\ndata: 2026-12-26 22:00\n---\n\n%s\n" % (sender, dest, subject, body)


def run_rec(sha, name="CI", path=CI_WORKFLOW, status="completed", conclusion="success", branch="main",
            event="push", repo=FRAMEWORK_API):
    return {"id": next(RUN_IDS), "name": name, "path": path, "head_sha": sha, "head_branch": branch,
            "event": event, "status": status, "conclusion": conclusion if status == "completed" else None,
            "head_repository": {"full_name": repo}}


def green(sha):
    return [run_rec(sha), run_rec(sha, "ci-imagem-arch", IMAGE_WORKFLOW)]


def running(sha):
    return [run_rec(sha, status="in_progress")]


class Lab(object):
    """Repositories, git configuration and fake gh of one selftest run."""

    def __init__(self):
        shutil.rmtree(LAB_DIR, ignore_errors=True)
        os.makedirs(os.path.join(LAB_DIR, "nohooks"))
        self.counter = 0
        self.fake = os.path.join(LAB_DIR, "fake_gh.py")
        with open(self.fake, "w", encoding="utf-8") as handle:
            handle.write(FAKE_GH)
        self.env = self._env()
        self._write_gitconfig()
        for key in GITHUB_URL:
            self.git(["init", "-q", "--bare", self.origin(key)], cwd=LAB_DIR)
        self.fw = self.seed("fw", {"README.md": "framework\n"})
        self.fw_head = self.head(self.fw)
        self.bus = self.seed("bus", {
            "inbox/gusworld/archive/20260101-0000-glintfx-velha.md":
                message("glintfx", "gusworld", "Sorteio pronto", "O sorteio está pronto."),
            PING_MSG: message("gusworld", "glintfx", "Ping", "Tudo pronto por aí?"),
        })
        self.wiki = self.seed("wiki", {"Home.md": "# GlintFx\n"})
        self.other = self.seed("other", {"x.txt": "x\n"})
        self.spec()

    def _env(self):
        env = {key: value for key, value in os.environ.items()
               if not key.startswith("GIT_") and not key.startswith("TRAVA_VERDE_")}
        env.update({
            "GIT_CONFIG_GLOBAL": os.path.join(LAB_DIR, "gitconfig"),
            "GIT_CONFIG_NOSYSTEM": "1",
            "GIT_TERMINAL_PROMPT": "0",
            "TRAVA_VERDE_GH_PY": self.fake,
            "TRAVA_VERDE_BUS_DIR": os.path.join(LAB_DIR, "bus"),
            SELFTEST_FLAG: "1",
            "PYTHONIOENCODING": "utf-8",
        })
        return env

    def _write_gitconfig(self):
        def forward(path):
            return path.replace("\\", "/")
        lines = ["[user]", "\tname = trava", "\temail = trava@example.invalid", "[init]", "\tdefaultBranch = main",
                 "[core]", "\thooksPath = " + forward(os.path.join(LAB_DIR, "nohooks")), "\tautocrlf = false",
                 "[commit]", "\tgpgsign = false", "[tag]", "\tgpgsign = false"]
        for key, url in sorted(GITHUB_URL.items()):
            lines += ['[url "%s"]' % forward(self.origin(key)), "\tinsteadOf = " + url]
        with open(os.path.join(LAB_DIR, "gitconfig"), "w", encoding="utf-8") as handle:
            handle.write("\n".join(lines) + "\n")

    def origin(self, key):
        return os.path.join(LAB_DIR, key + "_origin.git")

    def git(self, args, cwd):
        proc = subprocess.run(["git"] + args, cwd=cwd, env=self.env, capture_output=True, timeout=120)
        if proc.returncode != 0:
            raise AssertionError("git %s falhou: %s" % (" ".join(args),
                                                        proc.stderr.decode("utf-8", "replace").strip()[:300]))
        return proc.stdout.decode("utf-8", "replace").strip()

    def clone(self, key, name=None):
        self.counter += 1
        dest = os.path.join(LAB_DIR, name or "%s%d" % (key, self.counter))
        self.git(["clone", "-q", GITHUB_URL[key], dest], cwd=LAB_DIR)
        return dest

    def write(self, repo, files):
        for rel, text in files.items():
            path = os.path.join(repo, *rel.split("/"))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "w", encoding="utf-8", newline="\n") as handle:
                handle.write(text)

    def commit(self, repo, files, title="x"):
        self.write(repo, files)
        self.git(["add", "--"] + sorted(files), cwd=repo)
        self.git(["commit", "-q", "-m", title], cwd=repo)
        return self.head(repo)

    def head(self, repo):
        return self.git(["rev-parse", "HEAD"], cwd=repo)

    def seed(self, key, files):
        repo = self.clone(key, key)
        self.commit(repo, files, "base")
        self.git(["push", "-q", "-u", "origin", "main"], cwd=repo)
        return repo

    def spec(self, **values):
        spec = {"runs": [], "branches": {"main": self.fw_head}, "commits": {"main": self.fw_head},
                "remote_tags": {}, "tag_objects": {}, "prs": {}, "checks": {}, "aliases": {},
                "gh_fail": False, "garbage": False}
        spec.update(values)
        with open(os.path.join(LAB_DIR, "spec.json"), "w", encoding="utf-8") as handle:
            json.dump(spec, handle)

    def run(self, command=None, cwd=None, tool="Bash", tool_input=None, env=None, raw_input=None):
        log = os.path.join(LAB_DIR, "calls.log")
        if os.path.exists(log):
            os.remove(log)
        event = {"hook_event_name": "PreToolUse", "tool_name": tool,
                 "tool_input": tool_input if tool_input is not None else {"command": command},
                 "cwd": cwd or self.fw}
        data = raw_input if raw_input is not None else json.dumps(event).encode("utf-8")
        proc = subprocess.run([sys.executable, "-I", SELF, "pre"], input=data, capture_output=True,
                              env=env or self.env, cwd=cwd or self.fw, timeout=180)
        return proc.returncode, proc.stdout.decode("utf-8", "replace"), proc.stderr.decode("utf-8", "replace")

    def calls(self):
        log = os.path.join(LAB_DIR, "calls.log")
        if not os.path.exists(log):
            return 0
        with open(log, encoding="utf-8") as handle:
            return len(handle.read().splitlines())


def expect(lab, command=None, cwd=None, block=True, has=None, calls=None, **kwargs):
    rc, out, err = lab.run(command, cwd, **kwargs)
    label = command if command is not None else kwargs.get("tool")
    want = 2 if block else 0
    assert rc == want, "%r: rc %d, esperado %d; stderr %r; stdout %r" % (label, rc, want, err.strip()[:400],
                                                                         out.strip()[:200])
    if block:
        assert "TRAVA GL-50" in err, "%r: bloqueou sem a marca da trava: %r" % (label, err[:300])
    if has:
        assert has in err + out, "%r: falta %r em %r" % (label, has, (err + out)[:500])
    if calls is not None:
        assert lab.calls() == calls, "%r: %d chamadas ao gh, esperado %d" % (label, lab.calls(), calls)
    return err + out


def bus_draft(lab, body, subject="Teste", path=NEW_MSG, sender="glintfx", dest="gusworld"):
    lab.write(lab.bus, {path: message(sender, dest, subject, body)})
    return os.path.join(lab.bus, *path.split("/"))


def bus_commit(lab, path=NEW_MSG):
    return "git -C %s add %s && git -C %s commit -m %s" % (q(lab.bus), path, q(lab.bus),
                                                          q("msg: glintfx->gusworld: teste"))


def pr_spec(lab, checks, runs=None, **values):
    pr = {"number": 5, "headRefOid": HEAD_SHA, "state": "OPEN"}
    lab.spec(prs={"5": pr, "_current": pr}, checks={"5": checks},
             runs=runs if runs is not None else [run_rec(HEAD_SHA, event="pull_request", branch="w9c-x")],
             **values)


CONTROLS = []


def control(name):
    def register(fn):
        CONTROLS.append((name, fn))
        return fn
    return register


# --- tags ------------------------------------------------------------------

@control("etiqueta com o CI do main rodando bloqueia")
def _tag_running(lab):
    lab.spec(runs=running(lab.fw_head))
    expect(lab, "git tag v9.0.0.1", has="rodando")


@control("etiqueta com o CI do main verde passa, depois de uma consulta ao gh")
def _tag_green(lab):
    lab.spec(runs=green(lab.fw_head))
    expect(lab, 'git tag -a v9.0.0.1 -m "versao 9"', block=False, calls=1)


@control("etiqueta em commit sem CI do main bloqueia (contou zero)")
def _tag_zero(lab):
    lab.spec(runs=[])
    expect(lab, "git tag v9.0.0.1", has="contou zero")


@control("etiqueta sem o CI principal, so com a imagem, bloqueia")
def _tag_no_ci(lab):
    lab.spec(runs=[run_rec(lab.fw_head, "ci-imagem-arch", IMAGE_WORKFLOW)])
    expect(lab, "git tag v9.0.0.1", has="ci.yml")


@control("execucao de PR, de etiqueta ou de fork nao vale pelo main")
def _tag_not_main(lab):
    sha = lab.fw_head
    lab.spec(runs=[run_rec(sha, event="pull_request", branch="w9c-x"), run_rec(sha, branch="v9.0.0.1"),
                   run_rec(sha, repo="outro/GlintFx")])
    expect(lab, "git tag v9.0.0.1", has="contou zero")


@control("execucao do main que falhou bloqueia e e nomeada")
def _tag_failed(lab):
    sha = lab.fw_head
    lab.spec(runs=[run_rec(sha), run_rec(sha, "ci-imagem-arch", IMAGE_WORKFLOW, conclusion="failure")])
    expect(lab, "git tag v9.0.0.1", has="ci-imagem-arch")


@control("leitura de etiqueta nunca e barrada nem consulta o gh")
def _tag_reads(lab):
    lab.spec(gh_fail=True)
    for command in ("git tag", "git tag -l", "git tag --list 'v*'", "git tag -n5", "git tag --contains HEAD",
                    "git tag -d v1", "git tag -v v1", "git log --tags --oneline", "git describe --tags",
                    "git tag --sort=-creatordate", "git show-ref --tags", "git tag -h"):
        expect(lab, command, block=False, calls=0)


@control("etiqueta com commit explicito confere aquele commit")
def _tag_explicit_target(lab):
    repo = lab.clone("fw")
    second = lab.commit(repo, {"b.txt": "b\n"})
    lab.spec(runs=green(lab.fw_head))
    expect(lab, "git tag v9.0.0.1 " + second, cwd=repo, has="contou zero")
    expect(lab, "git tag v9.0.0.1 HEAD~1", cwd=repo, block=False, calls=1)


@control("cd, git -C e variavel levam a etiqueta ao repositorio certo")
def _tag_dirs(lab):
    lab.spec(runs=running(lab.fw_head))
    fw = q(lab.fw)
    for command in ("cd %s && git tag v9" % fw, "git -C %s tag v9" % fw, 'F=%s; git -C "$F" tag v9' % fw,
                    'export F=%s; cd "$F"; git tag v9' % fw, "cd %s\ngit tag v9" % fw, "(cd %s && git tag v9)" % fw):
        expect(lab, command, cwd=lab.other, has="rodando")
    expect(lab, "git -C %s tag v9" % q(lab.other), cwd=lab.fw, block=False, calls=0)


@control("involucros, substituicoes e blocos nao escondem a etiqueta")
def _tag_wrappers(lab):
    lab.spec(runs=running(lab.fw_head))
    for command in ("bash -c 'git tag v9'", 'sh -ec "git tag v9"', "env A=1 git tag v9",
                    "CLAUDE_PUBLISH_OK=1 git tag v9", "timeout 60 git tag v9",
                    "flock -w 10 /x/lock ~/.local/bin/pesado --teto 35 -- git tag v9",
                    "nice -n 19 taskset -c 2-5 git tag v9", 'echo "$(git tag v9)"', "x=$(git tag v9)",
                    "echo `git tag v9`", "eval git tag v9", "if true; then git tag v9; fi", "{ git tag v9; }",
                    "true && git tag v9 || true", "git -c user.name=x tag v9", "gi\\\nt tag v9",
                    "for x in 1; do git tag v$x; done", "xargs git tag < /dev/null", "command git tag v9",
                    "/usr/bin/git tag v9", "bash <<'EOF'\ngit tag v9\nEOF"):
        expect(lab, command, has="rodando")


@control("apelido do git nao esconde a etiqueta")
def _tag_alias(lab):
    repo = lab.clone("fw")
    lab.git(["config", "alias.pub", "tag -a"], cwd=repo)
    lab.git(["config", "alias.shpub", "!git tag"], cwd=repo)
    lab.spec(runs=running(lab.fw_head))
    for command in ("git -c alias.mk='tag -a' mk v9 -m x", "git pub v9 -m x", "git shpub v9"):
        expect(lab, command, cwd=repo, has="rodando")


# --- pushes to the framework ------------------------------------------------

@control("envio de etiqueta pelo nome, por refs/tags, por tag, por --tags e por --follow-tags bloqueia")
def _push_tags(lab):
    repo = lab.clone("fw")
    lab.git(["tag", "v9"], cwd=repo)
    lab.git(["tag", "-a", "v9a", "-m", "anotada"], cwd=repo)
    lab.spec(runs=running(lab.fw_head))
    for command in ("git push origin v9", "git push origin refs/tags/v9", "git push origin tag v9",
                    "git push --tags origin HEAD:refs/heads/w9c-x", "git push --follow-tags origin HEAD:refs/heads/w9c-x",
                    "git push origin +v9:refs/tags/v9", "git push origin HEAD:refs/tags/v10"):
        expect(lab, command, cwd=repo, has="rodando")
    lab.spec(runs=green(lab.fw_head))
    expect(lab, "git push origin v9", cwd=repo, block=False, calls=1)


@control("--tags sem etiqueta nova nao consulta o gh")
def _push_tags_none_new(lab):
    repo = lab.clone("fw")
    lab.git(["checkout", "-q", "-b", "w9c-x"], cwd=repo)
    lab.spec(gh_fail=True)
    expect(lab, "git push --tags origin w9c-x", cwd=repo, block=False, calls=0)


@control("envio direto ao main do framework bloqueia sem consultar o gh")
def _push_main(lab):
    repo = lab.clone("fw")
    lab.spec(runs=green(lab.fw_head))
    for command in ("git push origin HEAD:main", "git push origin main", "git push", "git push origin HEAD",
                    "git push origin --all", "git push --mirror", "git push origin w9c-x:refs/heads/main"):
        expect(lab, command, cwd=repo, has="main do framework", calls=0)


@control("envio de ramo de trabalho passa sem consultar o gh, mesmo com o gh fora")
def _push_branch(lab):
    repo = lab.clone("fw")
    lab.git(["checkout", "-q", "-b", "w9c-x"], cwd=repo)
    lab.spec(gh_fail=True)
    for command in ("git push origin w9c-x", "git push -u origin HEAD", "git push origin HEAD:w9c-x",
                    "git push --force-with-lease origin w9c-x", "git push"):
        expect(lab, command, cwd=repo, block=False, calls=0)


@control("envio de teste e ajuda nunca sao barrados")
def _push_dry(lab):
    lab.spec(gh_fail=True)
    for command in ("git push --dry-run --tags", "git push -n origin HEAD:main", "git push --help"):
        expect(lab, command, block=False, calls=0)


# --- releases --------------------------------------------------------------

@control("release de etiqueta nova confere o commit do alvo no main")
def _release_new(lab):
    lab.spec(runs=running(lab.fw_head))
    expect(lab, "gh release create v9.0.0.1 --target main --notes x", has="rodando")
    lab.spec(runs=green(lab.fw_head))
    expect(lab, "gh release create v9.0.0.1 --notes x", block=False)


@control("release de etiqueta que ja existe confere o commit dela, nao o main")
def _release_existing(lab):
    old = "1" * 40
    tag_object = "2" * 40
    lab.spec(runs=green(lab.fw_head), remote_tags={"v9": {"sha": tag_object, "type": "tag"}},
             tag_objects={tag_object: old})
    expect(lab, "gh release create v9 --generate-notes", has="contou zero")


@control("leitura de release e release de outro repositorio passam sem consultar o gh")
def _release_reads(lab):
    lab.spec(gh_fail=True)
    for command in ("gh release list", "gh release view v1", "gh release create --help", "gh release download v1",
                    "gh release edit v1 --notes x", "gh release create v1 -R someone/other",
                    "gh release upload v1 a.zip"):
        expect(lab, command, block=False, calls=0)


@control("publicar rascunho de release (--draft=false) confere")
def _release_publish_draft(lab):
    lab.spec(runs=running(lab.fw_head))
    expect(lab, "gh release edit v9.0.0.1 --draft=false", has="rodando")


# --- merges ----------------------------------------------------------------

@control("merge com check falho bloqueia e nomeia o check")
def _merge_failed(lab):
    pr_spec(lab, [{"name": "Fedora", "bucket": "pass"}, {"name": "Windows", "bucket": "fail"}])
    expect(lab, "gh pr merge 5 --merge", has="Windows")


@control("merge com check pendente ou cancelado bloqueia")
def _merge_pending(lab):
    for bucket in ("pending", "cancel"):
        pr_spec(lab, [{"name": "Fedora", "bucket": bucket}])
        expect(lab, "gh pr merge 5 --squash", has="Fedora")


@control("merge sem check nenhum bloqueia (contou zero)")
def _merge_zero(lab):
    pr_spec(lab, [])
    expect(lab, "gh pr merge 5 --merge", has="contou zero")


@control("merge com execucao do commit de cabeca ainda rodando bloqueia")
def _merge_running(lab):
    pr_spec(lab, [{"name": "Fedora", "bucket": "pass"}],
            runs=[run_rec(HEAD_SHA, event="pull_request", branch="w9c-x", status="in_progress")])
    expect(lab, "gh pr merge 5 --merge", has="rodando")


@control("merge com todo check aprovado ou pulado passa")
def _merge_green(lab):
    pr_spec(lab, [{"name": "Fedora", "bucket": "pass"}, {"name": "Debug", "bucket": "skipping"}])
    expect(lab, "CLAUDE_PUBLISH_OK=1 gh pr merge 5 --repo petrinhu/GlintFx --merge --match-head-commit " + HEAD_SHA,
           block=False, calls=3)


@control("--match-head-commit diferente do commit de cabeca bloqueia")
def _merge_match(lab):
    pr_spec(lab, [{"name": "Fedora", "bucket": "pass"}])
    expect(lab, "gh pr merge 5 --merge --match-head-commit " + "b" * 40, has="match-head-commit")


@control("merge por URL e pelo ramo atual conferem o framework")
def _merge_forms(lab):
    pr_spec(lab, [{"name": "Windows", "bucket": "fail"}])
    expect(lab, "gh pr merge https://github.com/petrinhu/GlintFx/pull/5 --squash", has="Windows")
    expect(lab, "gh pr merge --merge", has="Windows")


@control("leitura de PR e merge em outro repositorio passam sem consultar o gh")
def _merge_reads(lab):
    lab.spec(gh_fail=True)
    for command in ("gh pr view 5", "gh pr checks 5", "gh pr merge --help", "gh pr merge 5 --disable-auto",
                    "gh pr list", "gh pr merge 5 -R someone/other", "gh pr create --fill", "gh run list"):
        expect(lab, command, block=False, calls=0)


@control("merge pelo servidor MCP do GitHub confere os checks")
def _merge_mcp(lab):
    pr_spec(lab, [{"name": "Windows", "bucket": "fail"}])
    expect(lab, tool="mcp__github__merge_pull_request",
           tool_input={"owner": "petrinhu", "repo": "GlintFx", "pullNumber": 5, "merge_method": "merge"},
           has="Windows")
    lab.spec(gh_fail=True)
    expect(lab, tool="mcp__github__merge_pull_request",
           tool_input={"owner": "someone", "repo": "other", "pullNumber": 5}, block=False, calls=0)


# --- the bus and the wiki --------------------------------------------------

@control("aviso novo no bus com o main sem verde bloqueia o commit; com verde passa")
def _bus_commit(lab):
    draft = bus_draft(lab, "O sorteio está pronto para uso.")
    try:
        lab.spec(runs=running(lab.fw_head))
        expect(lab, bus_commit(lab), has="pronto")
        lab.spec(runs=green(lab.fw_head))
        expect(lab, bus_commit(lab), block=False, calls=2)
    finally:
        os.remove(draft)


@control("aviso sem palavra de anuncio, ou que nao e do glintfx, passa sem consultar o gh")
def _bus_neutral(lab):
    lab.spec(gh_fail=True)
    cases = ((NEW_MSG, "glintfx", "gusworld", "Recebido; vamos olhar com calma."),
             ("inbox/glintfx/20261226-2200-gusworld-pronto.md", "gusworld", "glintfx", "Está pronto?"),
             ("inbox/site/20261226-2200-gusworld-pronto.md", "gusworld", "site", "Ficou pronto."))
    for path, sender, dest, body in cases:
        draft = bus_draft(lab, body, path=path, sender=sender, dest=dest)
        try:
            expect(lab, bus_commit(lab, path), block=False, calls=0)
        finally:
            os.remove(draft)


@control("arquivar mensagem lida passa sem consultar o gh")
def _bus_read_ack(lab):
    repo = lab.clone("bus")
    os.makedirs(os.path.join(repo, "inbox", "glintfx", "archive"), exist_ok=True)
    lab.git(["mv", PING_MSG, PING_MSG.replace("inbox/glintfx/", "inbox/glintfx/archive/")], cwd=repo)
    lab.spec(gh_fail=True)
    expect(lab, "git commit -m 'read: 20261201-0000-gusworld-ping.md' && git push", cwd=repo, block=False, calls=0)


@control("envio do bus com aviso ja commitado bloqueia sem verde")
def _bus_push_ahead(lab):
    repo = lab.clone("bus")
    lab.commit(repo, {NEW_MSG: message("glintfx", "gusworld", "Sorteio", "A revisão está fechada.")})
    lab.spec(runs=running(lab.fw_head))
    expect(lab, "git push", cwd=repo, has="fechada")
    expect(lab, "git push origin main", cwd=repo, has="fechada")
    lab.spec(runs=green(lab.fw_head))
    expect(lab, "git push origin main", cwd=repo, block=False)


@control("envio do bus sem aviso pendente passa sem consultar o gh")
def _bus_push_clean(lab):
    repo = lab.clone("bus")
    lab.spec(gh_fail=True)
    expect(lab, "git push", cwd=repo, block=False, calls=0)


@control("commit no bus por cd, e por caminho que so se sabe na hora, confere o aviso")
def _bus_dirs(lab):
    draft = bus_draft(lab, "Disponível no principal.")
    try:
        lab.spec(runs=running(lab.fw_head))
        expect(lab, "cd %s && git add -A && git commit -m x" % q(lab.bus), cwd=lab.fw, has="disponivel")
        expect(lab, 'cd "$(pwd)" && git commit -m x', cwd=lab.fw, has="disponivel")
    finally:
        os.remove(draft)


@control("acento, versao e assunto contam como anuncio")
def _bus_words(lab):
    lab.spec(runs=running(lab.fw_head))
    for subject, body, word in (("Revisão", "A revisão está concluída.", "concluida"),
                                ("Versão", "Saiu a 0.18.0.0.", "0.18.0.0"),
                                ("Sorteio disponível", "Veja abaixo.", "disponivel")):
        draft = bus_draft(lab, body, subject=subject)
        try:
            expect(lab, bus_commit(lab), has=word)
        finally:
            os.remove(draft)


@control("commit no bus com caminho so leva aquele caminho")
def _bus_pathspec(lab):
    draft = bus_draft(lab, "Pronto.")
    try:
        lab.spec(gh_fail=True)
        expect(lab, "git -C %s commit -m x -- %s" % (q(lab.bus), PING_MSG), block=False, calls=0)
    finally:
        os.remove(draft)


@control("escrita no bus pelo servidor MCP do GitHub confere o aviso")
def _bus_mcp(lab):
    lab.spec(runs=running(lab.fw_head))
    content = message("glintfx", "gusworld", "Sorteio", "Está pronto.")
    tool_input = {"owner": "petrinhu", "repo": "gusworld_ia_autocomm", "path": NEW_MSG, "content": content,
                  "message": "msg", "branch": "main"}
    expect(lab, tool="mcp__github__create_or_update_file", tool_input=tool_input, has="pronto")
    files = [{"path": NEW_MSG, "content": content}]
    expect(lab, tool="mcp__github__push_files",
           tool_input={"owner": "petrinhu", "repo": "gusworld_ia_autocomm", "branch": "main", "files": files,
                       "message": "m"}, has="pronto")
    lab.spec(gh_fail=True)
    other = dict(tool_input, path="inbox/glintfx/20261226-2200-gusworld-x.md",
                 content=message("gusworld", "glintfx", "x", "pronto"))
    expect(lab, tool="mcp__github__create_or_update_file", tool_input=other, block=False, calls=0)


@control("envio a wiki com pagina que anuncia, e o main sem verde, bloqueia")
def _wiki(lab):
    repo = lab.clone("wiki")
    lab.commit(repo, {"Home.md": "# GlintFx\n\nO sorteio está disponível.\n"})
    lab.spec(runs=running(lab.fw_head))
    expect(lab, "git push", cwd=repo, has="disponivel")
    lab.spec(runs=green(lab.fw_head))
    expect(lab, "git push", cwd=repo, block=False)


# --- the GitHub API written by hand, and direct writes to main --------------

@control("escrita crua na API de release, referencia, merge ou bus bloqueia sem consultar o gh")
def _api_writes(lab):
    lab.spec(gh_fail=True)
    for command in ("gh api -X POST repos/petrinhu/GlintFx/releases -f tag_name=v9",
                    "gh api repos/petrinhu/GlintFx/git/refs -f ref=refs/tags/v9 -f sha=abc",
                    "gh api -X PUT repos/petrinhu/GlintFx/pulls/5/merge",
                    "gh api --method PATCH repos/petrinhu/GlintFx/releases/1 -F draft=false",
                    "gh api graphql -f query='mutation { mergePullRequest(input: {pullRequestId: \"x\"}) "
                    "{ clientMutationId } }'",
                    "gh api -X PUT repos/petrinhu/gusworld_ia_autocomm/contents/inbox/gusworld/x.md "
                    "-f message=m -f content=eA=="):
        expect(lab, command, calls=0)


@control("leitura pela API passa sem consultar o gh")
def _api_reads(lab):
    lab.spec(gh_fail=True)
    for command in ("gh api repos/petrinhu/GlintFx/releases", "gh api 'repos/petrinhu/GlintFx/actions/runs?head_sha=x'",
                    "gh api graphql -f query='query { viewer { login } }'",
                    "gh api -X GET repos/petrinhu/GlintFx/pulls -f state=open"):
        expect(lab, command, block=False, calls=0)


@control("escrita direta no main do framework pelo servidor MCP bloqueia")
def _mcp_main(lab):
    lab.spec(gh_fail=True)
    files = [{"path": "README.md", "content": "x"}]
    expect(lab, tool="mcp__github__push_files",
           tool_input={"owner": "petrinhu", "repo": "GlintFx", "branch": "main", "files": files, "message": "m"},
           has="main do framework", calls=0)
    expect(lab, tool="mcp__github__create_or_update_file",
           tool_input={"owner": "petrinhu", "repo": "GlintFx", "branch": "w9c-x", "path": "README.md",
                       "content": "x", "message": "m"}, block=False, calls=0)


# --- failing closed --------------------------------------------------------

@control("gh fora do ar bloqueia etiqueta, release, merge e aviso")
def _gh_down(lab):
    lab.spec(gh_fail=True)
    expect(lab, "git tag v9", has="conferir")
    expect(lab, "gh release create v9 --notes x", has="conferir")
    expect(lab, "gh pr merge 5 --merge", has="conferir")
    draft = bus_draft(lab, "Pronto.")
    try:
        expect(lab, bus_commit(lab), has="conferir")
    finally:
        os.remove(draft)


@control("resposta do gh que nao e JSON bloqueia")
def _gh_garbage(lab):
    lab.spec(garbage=True)
    expect(lab, "gh pr merge 5 --merge", has="conferir")
    expect(lab, "git tag v9", has="conferir")


@control("comando que a trava nao consegue ler bloqueia so quando libera algo")
def _unparsed(lab):
    lab.spec(gh_fail=True)
    expect(lab, "git tag 'v9", calls=0)
    expect(lab, "echo 'git tag v9' | bash", calls=0)
    expect(lab, "echo 'oi", block=False, calls=0)
    expect(lab, "cat <<EOF\ngit tag v9\nEOF", block=False, calls=0)


# --- ordinary commands ------------------------------------------------------

@control("comandos comuns passam sem consultar o gh, mesmo com o gh fora")
def _ordinary(lab):
    lab.spec(gh_fail=True)
    for command in ("git status", "ls -la", 'git commit -m "gh pr merge 5, git tag v9 e git push --tags"',
                    "git add -A", "echo git tag v9", "printf '%s\\n' 'git push --tags'",
                    'grep -rn "gh release create" .', "cat > notas.txt <<'EOF'\ngit tag v9\ngh pr merge 5\nEOF",
                    "ls # git push --tags", "git log --oneline -3", "git diff --stat", "git fetch origin",
                    "git branch -a", "git stash list", "gh run view 1 --json jobs", "gh issue list",
                    "git worktree list", "git rev-parse HEAD"):
        expect(lab, command, block=False, calls=0)


@control("entrada do hook que nao e JSON avisa e libera")
def _bad_input(lab):
    rc, out, _ = lab.run(raw_input=b"<<nao e json>>")
    assert rc == 0 and "systemMessage" in out, "rc %d, stdout %r" % (rc, out)


# --- isolation of the selftest itself -------------------------------------

@control("o gh falso nao inicia processo nenhum")
def _fake_no_process(lab):
    found = re.search(r"\b(subprocess|Popen|multiprocessing|pty|os\.(system|exec\w*|spawn\w*|popen|fork))\b", FAKE_GH)
    assert found is None, "o gh falso cita %s" % (found.group(0) if found else "")


@control("autoteste dentro de autoteste recusa na hora")
def _no_nested_selftest(lab):
    proc = subprocess.run([sys.executable, "-I", SELF, "--selftest"], env=lab.env, capture_output=True, timeout=60)
    assert proc.returncode != 0, "o autoteste rodou dentro dele mesmo"
    assert b"dentro de outro" in proc.stderr, proc.stderr[:200]


@control("no autoteste, sem o gh falso, a trava bloqueia e nunca chama o gh de verdade")
def _no_real_gh(lab):
    env = dict(lab.env)
    del env["TRAVA_VERDE_GH_PY"]
    lab.spec(runs=green(lab.fw_head))
    rc, _, err = lab.run("git tag v9", env=env)
    assert rc == 2 and "gh falso" in err, "rc %d: %r" % (rc, err[:300])


def selftest():
    if os.environ.get(SELFTEST_FLAG):
        sys.stderr.write("trava_check_verde: autoteste dentro de outro autoteste recusado, sem recursao\n")
        return 3
    os.environ[SELFTEST_FLAG] = "1"
    lab = Lab()
    failures = []
    for name, fn in CONTROLS:
        try:
            fn(lab)
        except AssertionError as exc:
            failures.append((name, str(exc)))
    for name, why in failures:
        print("FALHOU: %s: %s" % (name, why))
    if failures:
        print("selftest: %d de %d controles falharam" % (len(failures), len(CONTROLS)))
        return 1
    print("selftest: %d controles OK" % len(CONTROLS))
    return 0


if __name__ == "__main__":
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(encoding="utf-8", errors="replace")
    if len(sys.argv) >= 2 and sys.argv[1] == "--selftest":
        sys.exit(selftest())
    sys.exit(main(sys.argv[1:]))
