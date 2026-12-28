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
# `--confere-revisao <sha>` only prints the review judgement of a commit (it blocks nothing).

"""Release lock of GL-50 (the order and the orchestrator's reading are in the GL-50 section of GODS_LAWS.md).

The review half of the green check judges the change being released, never the verdicts of old changes:
the docs/reviews/veredito-*.md that the change adds or alters (a PR: from the merge-base with the main of GitHub
to its head; a merge on main: from the merge-base of the parents to the second one; a one-parent commit: from the
parent). A merge on main must be mechanical (same tree as git merge-tree). A tag, a release or a notice judges
every first-parent commit since the previous version tag that GitHub has at that commit, or the cut RANGE_CUT, capped at RANGE_MAX. Only
gh pr merge --merge is accepted. A change that touches only docs/reviews needs no verdict.

What it blocks unless the green check exists (the reason goes to stderr, exit 2):
- creating a tag (git tag, git update-ref refs/tags/...), pushing one (by name, refs/tags/..., the `tag`
  keyword, --tags, --follow-tags, push.followTags) and publishing a release (gh release create, gh release
  edit --draft=false): every CI run of the tagged commit on main, triggered by a push, must be completed with
  success, with at least one run of the main CI workflow (ci.yml), and the review of its range finished;
- merging a pull request (gh pr merge, the merge tool of the GitHub MCP server): every check of the head
  commit must be pass or skipping, with at least one check, no run of that commit still going, a successful
  run of the main CI workflow from the pull_request event (a manual dispatch does not count), the review of
  the change finished and no conflict with main;
- a commit or a push in the bus clone, or a push to the wiki, that would publish a glintfx message to another
  project (or a wiki page) whose text announces a release (ready, closed, available, released, published,
  merged, or a four-part version), while the head of main of the framework has no green check (a completed
  successful CI and a finished review, see review_reason);
  the same for a bus file written through the GitHub MCP server.
Always blocked: a direct push to main of the framework (also --all, --mirror and branch wildcards), a direct
write to main through the MCP server, and a hand-written GitHub API call that creates a release, a ref or a
tag, merges, or writes a file of the framework or of the bus.

Reading the command: a small shell lexer (quotes, escapes, comments, heredocs, $(...), backticks), the
variables assigned in the same command (then the hook's environment), cd and pushd (every directory a
command may run in is checked, because a subshell or an || branch can keep the old one), git -C, git -c,
git and gh aliases, and the wrappers bash -c, sh -c, eval, env, trap, flock, timeout, nice, taskset, xargs,
sudo, the project's pesado and any program followed by git or gh. A command the lexer cannot read blocks
only when its text names a release verb. Reading a command never runs it.

Failing closed: when gh cannot answer, answers something that is not JSON, or the hook's own deadline runs
out, the command that releases something is blocked. A read-only command (git tag -l, git push --dry-run,
gh pr view, gh release list, any --help) never reaches gh and is never blocked.

What it cannot see, by construction: a script or program that runs git or gh inside it (bash script.sh,
python, make); the user's shell aliases and functions; the leader's own terminal (! commands), the sessions
of other projects and the GitHub web interface; an announcement written without the listed words; an
announcement of something that is not yet in the head of main; and a verdict written as a file that is
false: the lock checks that the file exists in the released commit and is well formed and covers the code, not
that a person or an agent really reviewed it; nor a defect that only shows in the combination of two reviewed
changes (the CI of the merge commit covers that). A path or a value known only when the command runs blocks the release it feeds.
"""

import atexit
import fnmatch
import itertools
import json
import os
import re
import shlex
import shutil
import stat
import subprocess
import sys
import tempfile
import time
import unicodedata
import urllib.parse

FRAMEWORK_SLUG = "petrinhu/GlintFx"
FRAMEWORK = FRAMEWORK_SLUG.lower()
WIKI = FRAMEWORK + ".wiki"
BUS_REPO_NAME = "gusworld_ia_autocomm"
OWN_SLUG = "glintfx"
CI_WORKFLOW = ".github/workflows/ci.yml"
SELFTEST_FLAG = "TRAVA_VERDE_SELFTEST"
DEADLINE_S = 100.0
CALL_TIMEOUT_S = 25.0
RUNS_PER_PAGE = 100
RUNS_MAX_PAGES = 5
MAX_DEPTH = 8
UNKNOWN = "\0desconhecido"
START = time.monotonic()
MCP_MERGE = "mcp__github__merge_pull_request"
MCP_WRITES = ("mcp__github__push_files", "mcp__github__create_or_update_file", "mcp__github__delete_file")


class CheckFailed(Exception):
    """The hook could not obtain an answer it needs (gh, git or time): the release is blocked."""


class NotFound(CheckFailed):
    """GitHub answered 404."""


class Unparsed(Exception):
    """The lexer could not read the command."""


def clean(text, limit=80):
    """Text as printed: letters, digits and plain punctuation only (no control or escape sequence)."""
    return re.sub(r"[^\w .,:;()/#@+=~-]", "", str(text))[:limit]


# --- running git and gh ----------------------------------------------------

def time_left():
    left = DEADLINE_S - (time.monotonic() - START)
    if left < 2.0:
        raise CheckFailed("o tempo da trava acabou")
    return min(CALL_TIMEOUT_S, left)


def child_env():
    env = dict(os.environ)
    env.update({"GIT_TERMINAL_PROMPT": "0", "GIT_OPTIONAL_LOCKS": "0", "LC_ALL": "C", "GH_PROMPT_DISABLED": "1",
                "GH_NO_UPDATE_NOTIFIER": "1", "NO_COLOR": "1",
                # The lock judges the real history: local replace refs and grafts rewrite what git shows.
                "GIT_NO_REPLACE_OBJECTS": "1", "GIT_GRAFT_FILE": os.devnull})
    return env


def git(args, cwd):
    """(exit code, stdout) of git run in cwd; (None, "") when git could not run there."""
    try:
        proc = subprocess.run(["git", "-C", cwd] + args, capture_output=True, timeout=time_left(), env=child_env())
    except (OSError, subprocess.SubprocessError):
        return None, ""
    return proc.returncode, proc.stdout.decode("utf-8", "replace")


def gh_argv():
    fake = os.environ.get("TRAVA_VERDE_GH_PY")
    if fake:
        return [sys.executable, "-I", fake]
    if os.environ.get(SELFTEST_FLAG):
        raise CheckFailed("autoteste sem gh falso: o gh de verdade nunca roda num autoteste")
    return ["gh"]


def gh_json(args, cwd=None, ok_codes=(0,)):
    """The JSON answer of gh; NotFound on HTTP 404, CheckFailed on any other failure."""
    try:
        proc = subprocess.run(gh_argv() + args, capture_output=True, timeout=time_left(), cwd=cwd, env=child_env())
    except (OSError, subprocess.SubprocessError) as exc:
        raise CheckFailed("o gh não rodou (%s)" % exc.__class__.__name__)
    err = proc.stderr.decode("utf-8", "replace").strip()
    first = clean((err.splitlines() or ["código %d" % proc.returncode])[0], 160)
    if proc.returncode not in ok_codes:
        if "HTTP 404" in err:
            raise NotFound(first)
        raise CheckFailed("o gh falhou: %s" % first)
    try:
        return json.loads(proc.stdout.decode("utf-8", "replace"))
    except ValueError:
        raise CheckFailed("a resposta do gh não é JSON (%s)" % first)


# --- repositories ----------------------------------------------------------

SLUG_RE = re.compile(r"^(?:[a-z][a-z0-9+.-]*://(?:[^@/]+@)?github\.com(?::\d+)?/|git@github\.com:|github\.com/)?"
                     r"([A-Za-z0-9_.-]+)/([A-Za-z0-9_.-]+?)(?:\.git)?/?$", re.IGNORECASE)
REPOS = {}


def slug_of(text):
    """owner/name, lowercased, of a GitHub URL or slug; None for anything else (a local path, say)."""
    match = SLUG_RE.match(str(text or "").strip())
    return (match.group(1) + "/" + match.group(2)).lower() if match else None


def kind_of(slug):
    if not slug:
        return None
    if slug == FRAMEWORK:
        return "framework"
    if slug == WIKI:
        return "wiki"
    if slug.rsplit("/", 1)[-1] == BUS_REPO_NAME:
        return "bus"
    return "other"


def repo_at(d):
    """Top level, remotes (the URLs as configured, before insteadOf) and kinds of the repository that holds d;
    None when d is unknown or not inside a repository."""
    if d == UNKNOWN:
        return None
    if d not in REPOS:
        info = None
        rc, out = git(["rev-parse", "--show-toplevel"], d)
        if rc == 0 and out.strip():
            top = out.strip()
            _, cfg_text = git(["config", "--get-regexp", r"^remote\..*\.(url|pushurl)$"], top)
            remotes = {}
            for line in cfg_text.splitlines():
                key, _, value = line.partition(" ")
                remotes.setdefault(key[len("remote."):].rsplit(".", 1)[0], []).append(value.strip())
            kinds = {kind_of(slug_of(url)) for urls in remotes.values() for url in urls}
            kinds.discard(None)
            info = {"top": top, "remotes": remotes, "kinds": kinds}
        REPOS[d] = info
    return REPOS[d]


def gone(d):
    """True when d cannot hold a release: it exists and is not inside a repository (git would refuse)."""
    return d != UNKNOWN and os.path.isdir(d) and repo_at(d) is None


def cfg(top, key, inline=None):
    if inline and key.lower() in inline:
        return inline[key.lower()]
    rc, out = git(["config", "--get", key], top)
    return out.strip() if rc == 0 and out.strip() else None


def cfg_all(top, key, inline=None):
    if inline and key.lower() in inline:
        return [inline[key.lower()]]
    rc, out = git(["config", "--get-all", key], top)
    return [line.strip() for line in out.splitlines() if line.strip()] if rc == 0 else []


def cfg_true(top, key, inline=None):
    value = cfg(top, key, inline)
    return value is not None and value.lower() in ("true", "yes", "on", "1")


def current_branch(top):
    rc, out = git(["symbolic-ref", "--short", "-q", "HEAD"], top)
    return out.strip() if rc == 0 and out.strip() else None


def ref_exists(top, ref):
    rc, _ = git(["show-ref", "--verify", "--quiet", ref], top)
    return rc == 0


def commit_of(top, rev):
    if not rev or rev.startswith("-"):
        return None
    rc, out = git(["rev-parse", "--verify", "--quiet", rev + "^{commit}"], top)
    sha = out.strip()
    return sha if rc == 0 and re.fullmatch(r"[0-9a-f]{40}|[0-9a-f]{64}", sha) else None


def main_worktree(path):
    rc, out = git(["worktree", "list", "--porcelain"], path)
    if rc == 0:
        for line in out.splitlines():
            if line.startswith("worktree "):
                return line[len("worktree "):].strip()
    return None


def known_bus():
    """The bus clone: TRAVA_VERDE_BUS_DIR, or <vault>/gusworld_ia_autocomm next to this project, when it is a
    repository whose remote is the bus."""
    override = os.environ.get("TRAVA_VERDE_BUS_DIR")
    if override:
        candidates = [override]
    else:
        here = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
        root = main_worktree(here) or here
        candidates = [os.path.join(os.path.dirname(os.path.dirname(root)), BUS_REPO_NAME)]
    for candidate in candidates:
        info = repo_at(os.path.normpath(candidate)) if os.path.isdir(candidate) else None
        if info is not None and "bus" in info["kinds"]:
            return info
    return None


# --- the shell lexer -------------------------------------------------------

OPERATORS = ("&&", "||", ";;&", ";;", ";&", "|&", ";", "|", "&", "(", ")")
REDIRECTIONS = ("&>>", "<<<", "<<-", "<<", ">>", "&>", ">&", "<&", "<>", ">|", "<", ">")
NAME_RE = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
ASSIGN_RE = re.compile(r"^([A-Za-z_][A-Za-z0-9_]*)\+?=")


class Word(object):
    """A shell word. Each part is (kind, value, quoted), kind being lit (text), var (a variable name), sub (the
    text of a command substitution) or dyn (an expansion the hook does not evaluate)."""

    __slots__ = ("parts",)

    def __init__(self):
        self.parts = []

    def add(self, kind, value, quoted):
        if kind == "lit" and self.parts and self.parts[-1][0] == "lit" and self.parts[-1][2] == quoted:
            self.parts[-1] = ("lit", self.parts[-1][1] + value, quoted)
        else:
            self.parts.append((kind, value, quoted))

    def literal(self):
        if all(part[0] == "lit" for part in self.parts):
            return "".join(part[1] for part in self.parts)
        return None

    def quoted(self):
        return any(part[2] for part in self.parts)


class Heredoc(object):
    __slots__ = ("body", "expands")

    def __init__(self, expands):
        self.body = ""
        self.expands = expands


def closing_backtick(text, i):
    while i < len(text):
        if text[i] == "\\":
            i += 2
            continue
        if text[i] == "`":
            return i
        i += 1
    raise Unparsed("crase aberta")


def unescape_backticks(text):
    return re.sub(r"\\([$`\\])", r"\1", text)


def skip_double(text, i):
    """Index after the double quote that closes the string starting at text[i]."""
    while i < len(text):
        c = text[i]
        if c == "\\":
            i += 2
            continue
        if c == '"':
            return i + 1
        if c == "$" and text.startswith("(", i + 1):
            i = matching_paren(text, i + 1) + 1
            continue
        if c == "`":
            i = closing_backtick(text, i + 1) + 1
            continue
        i += 1
    raise Unparsed("aspas duplas abertas")


def matching_paren(text, j):
    """Index of the parenthesis that closes the one at text[j]."""
    depth, i = 0, j
    while i < len(text):
        c = text[i]
        if c == "\\":
            i += 2
            continue
        if c == "'":
            end = text.find("'", i + 1)
            if end < 0:
                break
            i = end + 1
            continue
        if c == '"':
            i = skip_double(text, i + 1)
            continue
        if c == "`":
            i = closing_backtick(text, i + 1) + 1
            continue
        if c == "(":
            depth += 1
        elif c == ")":
            depth -= 1
            if depth == 0:
                return i
        i += 1
    raise Unparsed("parêntese aberto")


def matching_brace(text, j):
    depth, i = 0, j
    while i < len(text):
        c = text[i]
        if c == "\\":
            i += 2
            continue
        if c == '"':
            i = skip_double(text, i + 1)
            continue
        if c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                return i
        i += 1
    raise Unparsed("chave aberta")


def substitutions_in(text):
    """Texts of the $(...) and backtick substitutions in text (a heredoc body, or the inside of ${...})."""
    found, i = [], 0
    while i < len(text):
        c = text[i]
        if c == "\\":
            i += 2
            continue
        if c == "$" and text.startswith("(", i + 1) and not text.startswith("((", i + 1):
            end = matching_paren(text, i + 1)
            found.append(text[i + 2:end])
            i = end + 1
            continue
        if c == "`":
            end = closing_backtick(text, i + 1)
            found.append(unescape_backticks(text[i + 1:end]))
            i = end + 1
            continue
        i += 1
    return found


def ansi_c_string(text, i):
    out = []
    escapes = {"n": "\n", "t": "\t", "\\": "\\", "'": "'", '"': '"', "e": "\x1b", "a": "\a", "r": "\r"}
    while i < len(text):
        c = text[i]
        if c == "\\" and i + 1 < len(text):
            out.append(escapes.get(text[i + 1], "\\" + text[i + 1]))
            i += 2
            continue
        if c == "'":
            return i + 1, "".join(out)
        out.append(c)
        i += 1
    raise Unparsed("aspas $'...' abertas")


def lex_dollar(text, i, word, quoted):
    """Lex the expansion that starts with the $ at text[i]; returns the index after it."""
    nxt = text[i + 1] if i + 1 < len(text) else ""
    if nxt == "(":
        end = matching_paren(text, i + 1)
        inner = text[i + 2:end]
        if inner.startswith("(") and inner.endswith(")"):
            word.add("dyn", None, quoted)  # $((arithmetic))
        else:
            word.add("sub", inner, quoted)
        return end + 1
    if nxt == "{":
        end = matching_brace(text, i + 1)
        inner = text[i + 2:end]
        if NAME_RE.fullmatch(inner):
            word.add("var", inner, quoted)
        else:
            word.add("dyn", None, quoted)
            for sub in substitutions_in(inner):
                word.add("sub", sub, quoted)
        return end + 1
    if nxt == "'" and not quoted:
        end, value = ansi_c_string(text, i + 2)
        word.add("lit", value, True)
        return end
    if nxt == '"' and not quoted:
        return lex_double(text, i + 2, word)
    match = NAME_RE.match(text, i + 1)
    if match:
        word.add("var", match.group(0), quoted)
        return match.end()
    if nxt and (nxt.isdigit() or nxt in "@*#?$!-"):
        word.add("dyn", None, quoted)
        return i + 2
    word.add("lit", "$", quoted)
    return i + 1


def lex_double(text, i, word):
    """Lex the inside of a double-quoted string into word; returns the index after the closing quote."""
    chunk = []

    def spill():
        if chunk:
            word.add("lit", "".join(chunk), True)
            del chunk[:]
    while i < len(text):
        c = text[i]
        if c == '"':
            spill()
            word.add("lit", "", True)
            return i + 1
        if c == "\\" and i + 1 < len(text):
            nxt = text[i + 1]
            if nxt == "\n":
                i += 2
                continue
            if nxt in '$`"\\':
                chunk.append(nxt)
                i += 2
                continue
            chunk.append(c)
            i += 1
            continue
        if c == "$":
            spill()
            i = lex_dollar(text, i, word, True)
            continue
        if c == "`":
            spill()
            end = closing_backtick(text, i + 1)
            word.add("sub", unescape_backticks(text[i + 1:end]), True)
            i = end + 1
            continue
        chunk.append(c)
        i += 1
    raise Unparsed("aspas duplas abertas")


def read_heredocs(text, i, pending):
    """Consume the bodies of the heredocs opened on the line that just ended; returns the next index."""
    for doc, delimiter, strip_tabs in pending:
        lines = []
        while i < len(text):
            end = text.find("\n", i)
            line = text[i:] if end < 0 else text[i:end]
            i = len(text) if end < 0 else end + 1
            probe = line.rstrip("\r")
            if strip_tabs:
                probe = probe.lstrip("\t")
            if probe == delimiter:
                break
            lines.append(line)
        doc.body = "\n".join(lines)
    return i


def lex(text):
    """Tokens of a command text: ("w", Word), ("op", text), ("redir", text) and ("hd", Heredoc). Comments and
    heredoc bodies never become words. Raises Unparsed on a quote, a substitution or a heredoc left open."""
    tokens, pending = [], []
    box = {"word": None, "heredoc_op": None}
    i = 0

    def word():
        if box["word"] is None:
            box["word"] = Word()
        return box["word"]

    def flush():
        current = box["word"]
        if current is None:
            return
        box["word"] = None
        if box["heredoc_op"] is not None:
            op = box["heredoc_op"]
            box["heredoc_op"] = None
            doc = Heredoc(expands=not current.quoted())
            pending.append((doc, "".join(p[1] for p in current.parts if p[0] == "lit"), op == "<<-"))
            tokens.append(("hd", doc))
            return
        tokens.append(("w", current))

    while i < len(text):
        c = text[i]
        if c == "\\":
            if text.startswith("\n", i + 1):
                i += 2
                continue
            word().add("lit", text[i + 1:i + 2], True)
            i += 2
            continue
        if c in " \t\r":
            flush()
            i += 1
            continue
        if c == "\n":
            flush()
            tokens.append(("op", "\n"))
            i += 1
            if pending:
                i = read_heredocs(text, i, pending)
                del pending[:]
            continue
        if c == "#" and box["word"] is None:
            end = text.find("\n", i)
            i = len(text) if end < 0 else end
            continue
        if c == "'":
            end = text.find("'", i + 1)
            if end < 0:
                raise Unparsed("aspas simples abertas")
            word().add("lit", text[i + 1:end], True)
            i = end + 1
            continue
        if c == '"':
            i = lex_double(text, i + 1, word())
            continue
        if c == "$":
            i = lex_dollar(text, i, word(), False)
            continue
        if c == "`":
            end = closing_backtick(text, i + 1)
            word().add("sub", unescape_backticks(text[i + 1:end]), False)
            i = end + 1
            continue
        if c in "<>" and text.startswith("(", i + 1):
            end = matching_paren(text, i + 1)
            word().add("sub", text[i + 2:end], False)
            i = end + 1
            continue
        if c in ";&|()<>":
            current = box["word"]
            if c in "<>" and current is not None and (current.literal() or "").isdigit():
                box["word"] = None  # the file descriptor of a redirection, not a word
            flush()
            for symbol in REDIRECTIONS + OPERATORS:
                if text.startswith(symbol, i):
                    tokens.append(("redir" if symbol in REDIRECTIONS else "op", symbol))
                    i += len(symbol)
                    if symbol in ("<<", "<<-"):
                        box["heredoc_op"] = symbol
                    break
            continue
        word().add("lit", c, False)
        i += 1
    flush()
    if box["heredoc_op"] is not None:
        raise Unparsed("heredoc sem delimitador")
    return tokens


def simple_commands(tokens):
    """Simple commands: lists of ("w", Word), ("target", Word) and ("hd", Heredoc), in order."""
    commands, current, target_next = [], [], False
    for kind, value in tokens:
        if kind == "op":
            if current:
                commands.append(current)
            current, target_next = [], False
        elif kind == "redir":
            target_next = value not in ("<<", "<<-")
        elif kind == "hd":
            current.append(("hd", value))
        elif target_next:
            current.append(("target", value))
            target_next = False
        else:
            current.append(("w", value))
    if current:
        commands.append(current)
    return commands


def assignment(word):
    """(name, value word) when the word is NAME=value, else None."""
    if not word.parts or word.parts[0][0] != "lit" or word.parts[0][2]:
        return None
    match = ASSIGN_RE.match(word.parts[0][1])
    if not match:
        return None
    value = Word()
    value.add("lit", word.parts[0][1][match.end():], False)
    for part in word.parts[1:]:
        value.add(*part)
    return match.group(1), value


# --- reading the command ---------------------------------------------------

RESERVED = {"if", "then", "else", "elif", "fi", "do", "done", "while", "until", "for", "case", "esac", "select",
            "function", "time", "!", "{", "}", "in", "coproc"}
DECLARERS = {"export", "declare", "typeset", "local", "readonly"}
SHELLS = {"bash", "sh", "dash", "zsh", "ksh", "mksh", "ash", "yash", "posh"}
LATER = {"git", "gh", "eval"} | SHELLS
DATA = {"echo", "printf", "grep", "egrep", "fgrep", "rg", "ag", "ack", "cat", "tac", "head", "tail", "less", "more",
        "sed", "awk", "gawk", "mawk", "tr", "cut", "sort", "uniq", "wc", "test", "[", "[[", "true", "false", ":",
        "man", "info", "which", "whereis", "type", "help", "apropos", "ls", "stat", "file", "diff", "cmp", "jq",
        "yq", "column", "tee", "read", "printenv", "basename", "dirname", "realpath", "readlink", "date", "sleep",
        "fold", "fmt", "nl", "od", "xxd", "hexdump", "strings", "base64", "sha256sum", "md5sum", "alias",
        "unalias", "set", "unset", "shopt", "return", "exit", "shift", "wait", "kill", "mkdir", "touch"}
WRAPPED_TEXT = {"flock": ("-c", "--command"), "script": ("-c", "--command"), "su": ("-c", "--command"),
                "runuser": ("-c", "--command")}
GIT_VALUE_OPTIONS = {"-C", "-c", "--exec-path", "--namespace", "--config-env", "--super-prefix", "--attr-source"}
GIT_RELEASES = {"tag", "push", "commit", "update-ref", "send-pack", "http-push"}
GIT_BUILTINS = set((
    "add am annotate apply archive backfill bisect blame branch bugreport bundle cat-file check-attr check-ignore "
    "check-mailmap check-ref-format checkout checkout-index cherry cherry-pick citool clean clone column "
    "commit-graph commit-tree config count-objects credential daemon describe diagnose diff diff-files "
    "diff-index diff-tree difftool fast-export fast-import fetch fetch-pack filter-branch for-each-ref "
    "for-each-repo format-patch fsck gc get-tar-commit-id grep gui hash-object help hook index-pack init "
    "instaweb interpret-trailers lfs log ls-files ls-remote ls-tree mailinfo mailsplit maintenance merge "
    "merge-base merge-file merge-index merge-tree mergetool mktag mktree multi-pack-index mv name-rev notes "
    "pack-objects pack-refs patch-id prune prune-packed pull range-diff read-tree rebase receive-pack reflog "
    "refs remote repack replace replay request-pull rerere reset restore rev-list rev-parse revert rm scalar "
    "send-email shell shortlog show show-branch show-index show-ref sparse-checkout stash status stripspace "
    "submodule switch symbolic-ref unpack-file unpack-objects update-index update-server-info upload-archive "
    "upload-pack var verify-commit verify-pack verify-tag version whatchanged worktree write-tree").split())
GH_BUILTINS = set((
    "accessibility agent-task alias api attestation auth browse cache codespace completion config copilot "
    "extension gist gpg-key help issue label licenses org pr preview project release repo ruleset run search "
    "secret skills ssh-key status telemetry variable version workflow").split())
GH_ALIASES = {}


def program_name(arg):
    name = arg.replace("\\", "/").rsplit("/", 1)[-1].lower()
    return name[:-4] if name.endswith(".exe") else name


def quote_all(args):
    return "".join(" " + shlex.quote(a) for a in args if a is not None)


def value_after(args, names):
    for j, arg in enumerate(args):
        if arg is None:
            continue
        if arg in names:
            return args[j + 1] if j + 1 < len(args) else None
        for name in names:
            if name.startswith("--") and arg.startswith(name + "="):
                return arg[len(name) + 1:]
    return None


def parse_env(args):
    """(command words, directory or False, split string or False) of the arguments of env."""
    newdir, split, j = False, False, 0
    while j < len(args):
        arg = args[j]
        if arg is None:
            break
        if arg == "--":
            j += 1
            break
        if arg in ("-u", "--unset"):
            j += 2
            continue
        if arg in ("-C", "--chdir"):
            newdir = args[j + 1] if j + 1 < len(args) else None
            j += 2
            continue
        if arg.startswith("--chdir="):
            newdir = arg.split("=", 1)[1]
            j += 1
            continue
        if arg in ("-S", "--split-string"):
            split = args[j + 1] if j + 1 < len(args) else None
            j += 2
            break
        if arg.startswith("--split-string=") or (arg.startswith("-S") and len(arg) > 2):
            split = arg.split("=", 1)[1] if arg.startswith("--") else arg[2:]
            j += 1
            break
        if arg.startswith("-") and arg != "-":
            j += 1
            continue
        break
    return args[j:], newdir, split


def shell_invocation(args):
    """("text", string), ("script", path) or ("stdin", None) for the arguments of a shell."""
    has_c, from_stdin, j = False, False, 0
    while j < len(args):
        arg = args[j]
        if arg is None:
            break
        if arg == "--":
            j += 1
            break
        if arg in ("-o", "+o", "-O", "+O", "--rcfile", "--init-file"):
            j += 2
            continue
        if arg.startswith("--"):
            j += 1
            continue
        if len(arg) > 1 and arg[0] in "-+":
            if arg[0] == "-" and "c" in arg[1:]:
                has_c = True
            if arg[0] == "-" and "s" in arg[1:]:
                from_stdin = True
            j += 1
            continue
        break
    if has_c:
        return "text", (args[j] if j < len(args) else None)
    if from_stdin or j >= len(args):
        return "stdin", None
    return "script", args[j]


def git_dirs(dirs, paths):
    out = []
    for d in dirs:
        current = d
        for path in paths:
            if path is None or current == UNKNOWN:
                current = UNKNOWN
                break
            current = os.path.normpath(os.path.join(current, path))
        if current not in out:
            out.append(current)
    return out


def gh_alias(name):
    if "table" not in GH_ALIASES:
        GH_ALIASES["table"] = {}
        try:
            proc = subprocess.run(gh_argv() + ["alias", "list"], capture_output=True, timeout=time_left(),
                                  env=child_env())
            for line in proc.stdout.decode("utf-8", "replace").splitlines():
                key, sep, value = line.partition(":")
                if sep:
                    GH_ALIASES["table"][key.strip()] = value.strip()
        except (OSError, subprocess.SubprocessError, CheckFailed):
            pass
    return GH_ALIASES["table"].get(name)


class Shell(object):
    """What the hook knows of the shell while it reads the command: the directories a command may run in, and
    the variables assigned so far (None for a value known only when the command runs)."""

    def __init__(self, cwd, env):
        self.dirs = [os.path.normpath(cwd)] if cwd else [UNKNOWN]
        self.vars = {}
        self.env = env

    def child(self):
        copy = Shell.__new__(Shell)
        copy.dirs, copy.vars, copy.env = list(self.dirs), dict(self.vars), self.env
        return copy

    def lookup(self, name):
        return self.vars[name] if name in self.vars else self.env.get(name)

    def add_dir(self, d):
        if d not in self.dirs:
            self.dirs.append(d)

    def change_dir(self, args):
        """cd and pushd: later commands may run in the new directory and, through a subshell or an || branch,
        still in the old one, so both stay."""
        operands = [a for a in args if a is None or a == "-" or not a.startswith("-")]
        target = operands[0] if operands else (self.lookup("HOME") or os.path.expanduser("~"))
        if target is None or target == "-":
            self.add_dir(UNKNOWN)
            return
        for d in list(self.dirs):
            if d != UNKNOWN:
                self.add_dir(os.path.normpath(os.path.join(d, target)))


class Reader(object):
    """Reads a command text and collects what it may release (actions), without running any of it."""

    def __init__(self):
        self.actions = []

    def text(self, text, shell, depth):
        if depth > MAX_DEPTH:
            self.actions.append(("unread", "aninhamento fundo demais"))
            return
        try:
            commands = simple_commands(lex(text))
        except Unparsed as exc:
            self.actions.append(("unread", str(exc)))
            return
        for items in commands:
            self.command(items, shell, depth)

    def expand(self, word, shell, depth):
        """The value of a word, or None when it depends on something the hook cannot know. A command
        substitution inside it is read first, as the shell runs it first."""
        out, known = [], True
        for index, (kind, value, quoted) in enumerate(word.parts):
            if kind == "lit":
                if index == 0 and not quoted and value.startswith("~"):
                    value = os.path.expanduser(value)
                out.append(value)
            elif kind == "var":
                resolved = shell.lookup(value)
                if resolved is None:
                    known = False
                else:
                    out.append(resolved)
            elif kind == "sub":
                self.text(value, shell.child(), depth + 1)
                known = False
            else:
                known = False
        return "".join(out) if known else None

    def command(self, items, shell, depth):
        for kind, value in items:
            if kind == "target":
                self.expand(value, shell, depth)  # a substitution in a redirection target still runs
            elif kind == "hd" and value.expands:
                try:
                    subs = substitutions_in(value.body)
                except Unparsed as exc:
                    self.actions.append(("unread", str(exc)))
                    subs = []
                for sub in subs:
                    self.text(sub, shell.child(), depth + 1)
        heredocs = [value for kind, value in items if kind == "hd"]
        words = [value for kind, value in items if kind == "w"]
        while words and words[0].literal() in RESERVED:
            words = words[1:]
        assigns = []
        while words and assignment(words[0]) is not None:
            assigns.append(assignment(words[0]))
            words = words[1:]
        values = [(name, self.expand(value, shell, depth)) for name, value in assigns]
        if not words:
            shell.vars.update(values)
            return
        if words[0].literal() in DECLARERS:
            for w in words[1:]:
                split = assignment(w)
                if split is not None:
                    shell.vars[split[0]] = self.expand(split[1], shell, depth)
            return
        argv = [self.expand(w, shell, depth) for w in words]
        if argv[0] in ("cd", "pushd"):
            shell.change_dir(argv[1:])
            return
        if argv[0] == "popd":
            shell.add_dir(UNKNOWN)
            return
        self.program(argv, shell, depth, dict(values), heredocs)

    def later(self, argv, start):
        for j in range(start, len(argv)):
            if argv[j] is not None and program_name(argv[j]) in LATER:
                return j
        return None

    def program(self, argv, shell, depth, env, heredocs):
        """Follow wrappers to the program that really runs, and record an action when it is git or gh."""
        i, appended = 0, False
        while i < len(argv):
            arg = argv[i]
            if arg is None:
                i = self.later(argv, i + 1)
                if i is None:
                    return
                continue
            if ASSIGN_RE.match(arg):  # env A=1 cmd, sudo A=1 cmd
                i += 1
                continue
            name = program_name(arg)
            if name == "git":
                self.git(argv[i:], shell, depth, env)
                return
            if name == "gh":
                self.gh(argv[i:], shell, depth)
                return
            if name in SHELLS:
                mode, value = shell_invocation(argv[i + 1:])
                if mode == "text":
                    if value is None:
                        self.actions.append(("unread", "shell -c com texto que só se sabe na hora"))
                    else:
                        self.text(value, shell.child(), depth + 1)
                elif mode == "stdin":
                    for doc in heredocs:
                        self.text(doc.body, shell.child(), depth + 1)
                    if not heredocs:
                        self.actions.append(("stdin", "um shell lendo comandos da entrada padrão"))
                return
            if name == "eval":
                rest = argv[i + 1:]
                if any(a is None for a in rest):
                    self.actions.append(("unread", "eval com texto que só se sabe na hora"))
                else:
                    self.text(" ".join(rest), shell.child(), depth + 1)
                return
            if name == "trap":
                if len(argv) > i + 1 and argv[i + 1] is not None:
                    self.text(argv[i + 1], shell.child(), depth + 1)
                return
            if name in WRAPPED_TEXT:
                text = value_after(argv[i + 1:], WRAPPED_TEXT[name])
                if text is not None:
                    self.text(text, shell.child(), depth + 1)
                    return
            if name == "env":
                rest, newdir, split = parse_env(argv[i + 1:])
                target = shell
                if newdir is not False:
                    target = shell.child()
                    target.dirs = git_dirs(shell.dirs, [newdir])
                if split is not False:
                    if split is None:
                        self.actions.append(("unread", "env -S com texto que só se sabe na hora"))
                    else:
                        self.text(split + quote_all(rest), target, depth + 1)
                    return
                self.program(rest, target, depth, env, heredocs)
                return
            if name == "xargs" and not appended:
                argv = argv + [None]  # xargs adds the words it reads from its input
                appended = True
            if name in DATA:
                return
            i = self.later(argv, i + 1)
            if i is None:
                return

    def git(self, argv, shell, depth, env, seen=()):
        i, paths, inline = 1, [], {}
        other_repo = any(env.get(k) or shell.lookup(k) for k in ("GIT_DIR", "GIT_WORK_TREE"))
        while i < len(argv):
            arg = argv[i]
            if arg is None:
                self.actions.append(("unread", "opção do git que só se sabe na hora"))
                return
            if arg in GIT_VALUE_OPTIONS:
                value = argv[i + 1] if i + 1 < len(argv) else None
                if arg == "-C":
                    paths.append(value)
                elif arg == "-c" and value is not None:
                    key, _, val = value.partition("=")
                    inline[key.lower()] = val
                i += 2
                continue
            if arg.startswith(("--git-dir", "--work-tree")) or arg == "--bare":
                other_repo = True
                i += 1 if ("=" in arg or arg == "--bare") else 2
                continue
            if arg.startswith("-"):
                i += 1
                continue
            break
        if i >= len(argv):
            return
        sub, rest = argv[i], argv[i + 1:]
        if any(a in ("-h", "--help") for a in rest):
            return
        dirs = [UNKNOWN] if other_repo else git_dirs(shell.dirs, paths)
        if sub in GIT_RELEASES:
            self.actions.append(("git", sub, dirs, rest, inline))
            return
        if sub in GIT_BUILTINS or sub in seen or len(seen) >= 5:
            return
        expansion = inline.get("alias." + sub.lower())
        if expansion is None:
            for d in dirs:
                info = repo_at(d)
                if info is not None:
                    expansion = cfg(info["top"], "alias." + sub)
                    if expansion:
                        break
        if not expansion:
            return
        if expansion.startswith("!"):
            child = shell.child()
            child.dirs = [repo_at(d)["top"] if repo_at(d) else d for d in dirs]
            self.text(expansion[1:] + quote_all(rest), child, depth + 1)
            return
        try:
            words = shlex.split(expansion)
        except ValueError:
            self.actions.append(("unread", "apelido do git ilegível"))
            return
        self.git(argv[:i] + words + rest, shell, depth, env, seen + (sub,))

    def gh(self, argv, shell, depth, seen=()):
        args = argv[1:]
        if not args or any(a in ("-h", "--help") for a in args):
            return
        sub, second = args[0], (args[1] if len(args) > 1 else None)
        if sub is None:
            self.actions.append(("unread", "subcomando do gh que só se sabe na hora"))
            return
        if sub == "pr" and second == "merge":
            self.actions.append(("merge", list(shell.dirs), args[2:]))
        elif sub == "release" and second in ("create", "new", "edit"):
            self.actions.append(("release", list(shell.dirs), args[2:], "edit" if second == "edit" else "create"))
        elif sub == "api":
            self.actions.append(("api", list(shell.dirs), args[1:]))
        elif sub not in GH_BUILTINS and sub not in seen and len(seen) < 5:
            expansion = gh_alias(sub)
            if not expansion:
                return
            if expansion.startswith("!"):
                self.text(expansion[1:] + quote_all(args[1:]), shell.child(), depth + 1)
                return
            try:
                words = shlex.split(expansion)
            except ValueError:
                self.actions.append(("unread", "apelido do gh ilegível"))
                return
            self.gh(["gh"] + words + args[1:], shell, depth, seen + (sub,))


# --- the green check -------------------------------------------------------

GREEN = {}
CI_GREEN = {}
HEAD_OF_MAIN = {}
STATUS_PT = {"in_progress": "rodando", "queued": "na fila", "waiting": "esperando", "requested": "pedida",
             "pending": "pendente"}
CONCLUSION_PT = {"failure": "falhou", "cancelled": "cancelada", "timed_out": "estourou o tempo",
                 "skipped": "pulada", "action_required": "pede ação", "startup_failure": "não começou",
                 "stale": "velha", "neutral": "neutra", "success": "verde"}
BUCKET_PT = {"fail": "falhou", "pending": "pendente", "cancel": "cancelado", "skipping": "pulado", "pass": "passou"}


def list_runs(params):
    runs, page = [], 1
    while True:
        query = urllib.parse.urlencode(dict(params, per_page=RUNS_PER_PAGE, page=page))
        payload = gh_json(["api", "repos/%s/actions/runs?%s" % (FRAMEWORK_SLUG, query)])
        try:
            batch = list(payload["workflow_runs"])
            total = int(payload["total_count"])
        except (KeyError, TypeError, ValueError):
            raise CheckFailed("lista de execuções do CI com formato inesperado")
        runs.extend(run for run in batch if isinstance(run, dict))
        if not batch or len(runs) >= total:
            return runs
        if page >= RUNS_MAX_PAGES:
            raise CheckFailed("execuções demais para conferir")
        page += 1


def run_state(run):
    if run.get("status") != "completed":
        return STATUS_PT.get(run.get("status"), clean(run.get("status"), 20))
    return CONCLUSION_PT.get(run.get("conclusion"), clean(run.get("conclusion"), 20))


def runs_text(runs):
    shown = "; ".join("%s %s" % (clean(run.get("name"), 60), run_state(run)) for run in runs[:6])
    return shown + (" e mais %d" % (len(runs) - 6) if len(runs) > 6 else "")


def ci_green(sha):
    """(True, "") when every run of the commit on main, triggered by a push, is completed with success, with at
    least one run of the main CI workflow; else (False, the reason in pt-br)."""
    if sha not in CI_GREEN:
        runs = [run for run in list_runs({"head_sha": sha, "branch": "main", "event": "push"})
                if str(((run.get("head_repository") or {}).get("full_name")) or "").lower() == FRAMEWORK
                and str(run.get("head_sha") or "") == sha]
        if not runs:
            verdict = (False, "nenhuma execução de CI do main neste commit (contou zero, GL-40)")
        elif not any(str(run.get("path") or "").split("@")[0] == CI_WORKFLOW for run in runs):
            verdict = (False, "o CI principal (%s) não rodou neste commit" % CI_WORKFLOW)
        else:
            bad = [run for run in runs if run.get("status") != "completed" or run.get("conclusion") != "success"]
            verdict = (True, "") if not bad else (False, "CI do main ainda sem verde: " + runs_text(bad))
        CI_GREEN[sha] = verdict
    return CI_GREEN[sha]


def framework_top():
    """The clone that holds the framework's commits, which the review check reads: TRAVA_VERDE_FW_DIR (set only by
    the selftest) or the repository this hook lives in."""
    return os.environ.get("TRAVA_VERDE_FW_DIR") or ROOT


def main_green(sha, top):
    """(True, "") when the commit sha is green for a release: its CI on main is green (ci_green), it is on main and
    the review of its range is finished (review_reason, read in the clone top); else (False, the reason in pt-br)."""
    key = (top, sha)
    if key not in GREEN:
        ok, why = ci_green(sha)
        if ok:
            gap = review_reason(top, sha)
            ok, why = (False, "revisão não terminada: " + gap) if gap else (True, "")
        GREEN[key] = (ok, why)
    return GREEN[key]


REVIEW_DIR = "docs/reviews"
VERDICT_FILE_RE = re.compile(r"docs/reviews/veredito-[^/]+\.md")
VERDICT_LINE_RE = re.compile(r"^Veredito:(.*)$", re.MULTILINE)
REVISED_LINE_RE = re.compile(r"^Commit revisado:(.*)$", re.MULTILINE)
# The last commit of main before the review requirement: nothing up to it is judged by the range of a release.
RANGE_CUT = "be935b88149760f292ed0413fa113d2004831efb"  # all 40 characters: git reads a short name as a ref first
RANGE_MAX = 200
VERSION_TAG_RE = re.compile(r"refs/tags/v\d+\.\d+\.\d+\.\d+")


def selftest_value(name, default):
    """A value that only the selftest may replace, through the environment."""
    return (os.environ.get(name) if os.environ.get(SELFTEST_FLAG) else None) or default


# The review reads history in a repository of its own that only borrows the objects of the clone, so that no local
# or global setting of the machine changes what git computes: merge drivers, merge.default, info/attributes,
# core.attributesFile, diff.ignoreSubmodules, commit-graph, shallow, replace refs, grafts. git reads attributes
# from $GIT_DIR/info/attributes, core.attributesFile and the system file (https://git-scm.com/docs/gitattributes),
# and GIT_CONFIG_GLOBAL, GIT_CONFIG_SYSTEM and GIT_ALTERNATE_OBJECT_DIRECTORIES are in https://git-scm.com/docs/git.
ISOLATED = {}


def isolated_env(home):
    env = {key: value for key, value in os.environ.items() if not key.upper().startswith("GIT_")}
    env.update({"HOME": home, "XDG_CONFIG_HOME": home, "GIT_CONFIG_NOSYSTEM": "1",
                "GIT_CONFIG_GLOBAL": os.path.join(home, "gitconfig"), "GIT_ATTR_NOSYSTEM": "1",
                "GIT_NO_REPLACE_OBJECTS": "1", "GIT_GRAFT_FILE": os.path.join(home, "no-grafts"),
                "GIT_TERMINAL_PROMPT": "0", "LC_ALL": "C"})
    return env


def isolated_repo(top):
    """(git directory, environment) of the isolated repository that borrows the objects of top."""
    if top not in ISOLATED:
        rc, common = git(["rev-parse", "--git-common-dir"], top)
        format_rc, object_format = git(["rev-parse", "--show-object-format"], top)
        if rc != 0 or format_rc != 0 or not common.strip():
            raise CheckFailed("não achei os objetos do clone do framework")
        objects = os.path.abspath(os.path.join(top, common.strip(), "objects"))
        try:
            base = os.path.join(ROOT, ".trabalho", "trava-verde")
            os.makedirs(base, exist_ok=True)
            home = tempfile.mkdtemp(prefix="iso-", dir=base)
            atexit.register(remove_tree, home)
            open(os.path.join(home, "gitconfig"), "w").close()
            repo = os.path.join(home, "repo.git")
            env = isolated_env(home)
            subprocess.run(["git", "init", "-q", "--bare", "--template=",
                            "--object-format=" + object_format.strip(), repo],
                           check=True, capture_output=True, timeout=time_left(), env=env)
            os.makedirs(os.path.join(repo, "objects", "info"), exist_ok=True)
            with open(os.path.join(repo, "objects", "info", "alternates"), "w", encoding="utf-8",
                      newline="\n") as handle:
                handle.write(objects.replace("\\", "/") + "\n")
        except (OSError, subprocess.SubprocessError) as exc:
            raise CheckFailed("não consegui montar o repositório isolado da revisão (%s)" % exc.__class__.__name__)
        ISOLATED[top] = (repo, env)
    return ISOLATED[top]


def iso_git(args, top):
    """Like git(), in the isolated repository of top."""
    repo, env = isolated_repo(top)
    try:
        proc = subprocess.run(["git", "--git-dir=" + repo, "-c", "core.commitGraph=false",
                               "-c", "core.attributesFile=" + os.path.join(os.path.dirname(repo), "no-attributes")]
                              + args, capture_output=True, timeout=time_left(), env=env, cwd=repo)
    except (OSError, subprocess.SubprocessError):
        return None, ""
    return proc.returncode, proc.stdout.decode("utf-8", "replace")


def iso_commit(top, rev):
    if not rev or rev.startswith("-"):
        return None
    rc, out = iso_git(["rev-parse", "--verify", "--quiet", rev + "^{commit}"], top)
    sha = out.strip()
    return sha if rc == 0 and re.fullmatch(r"[0-9a-f]{40}|[0-9a-f]{64}", sha) else None


def need_commit(top, sha, what):
    if iso_commit(top, sha) is None:
        raise CheckFailed("%s %s não está no clone local (rode git fetch e tente de novo)" % (what, sha[:10]))


def is_ancestor(top, older, newer):
    rc, _ = iso_git(["merge-base", "--is-ancestor", older, newer], top)
    if rc not in (0, 1):
        raise CheckFailed("git merge-base falhou")
    return rc == 0


def merge_base(top, one, two):
    rc, out = iso_git(["merge-base", one, two], top)
    if rc != 0 or not out.strip():
        raise CheckFailed("não achei o merge-base de %s e %s" % (one[:10], two[:10]))
    return out.strip()


def changed_files(top, base, head):
    """[(status, path)] of the diff from base to head, renames shown as a delete and an add."""
    rc, out = iso_git(["diff", "--no-renames", "--no-ext-diff", "--ignore-submodules=none", "--name-status", "-z",
                       base, head], top)
    if rc != 0:
        raise CheckFailed("não consegui comparar %s com %s" % (base[:10], head[:10]))
    fields = out.split("\0")
    return list(zip(fields[0::2], fields[1::2]))


def outside_reviews(changes):
    return [path for _, path in changes if not path.startswith(REVIEW_DIR + "/")]


def read_verdict(top, head, name):
    """(value, reviewed commit, "") of a well formed verdict file of head; else (None, None, the reason)."""
    rc, text = iso_git(["show", "%s:%s" % (head, name)], top)
    if rc != 0:
        return None, None, "não consegui ler %s no commit" % clean(name, 80)
    values = [value.strip() for value in VERDICT_LINE_RE.findall(text)]
    if len(values) != 1:
        return None, None, "%s: precisa de exatamente uma linha Veredito (achei %d)" % (clean(name, 80), len(values))
    revised = {value.strip() for value in REVISED_LINE_RE.findall(text)}
    if len(revised) != 1 or not re.fullmatch(r"[0-9a-f]{40}", next(iter(revised), "")):
        return None, None, ("%s: as linhas Commit revisado precisam existir e citar o mesmo commit de 40 caracteres"
                            % clean(name, 80))
    return values[0], revised.pop(), ""


def change_reason(top, base, head):
    """Empty string when the change from base to head carries a finished review; else the reason in pt-br. Only the
    verdict files that the change itself adds or alters count. A change that touches only docs/reviews releases
    no code and needs none."""
    changes = changed_files(top, base, head)
    if not outside_reviews(changes):
        return ""
    current, stale = [], None
    for status, name in changes:
        if status not in ("A", "M") or not VERDICT_FILE_RE.fullmatch(name):
            continue
        value, reviewed, why = read_verdict(top, head, name)
        if why:
            return why
        if iso_commit(top, reviewed) is None or not is_ancestor(top, reviewed, head):
            return ("%s: o commit revisado %s não está no clone ou não é ancestral deste (veredito fantasma; se o "
                    "commit existe no GitHub, rode git fetch)" % (clean(name, 80), reviewed[:10]))
        later = outside_reviews(changed_files(top, reviewed, head))
        if later or reviewed == head:
            stale = later[0] if later else name
        else:
            current.append((name, value))
    if not current:
        if stale is not None:
            return "mudou depois da revisão, fora de docs/reviews: %s" % clean(stale, 80)
        return "falta o veredito desta mudança em docs/reviews/veredito-*.md (contou zero, GL-40)"
    for name, value in current:
        if value != "APROVADO":
            return "%s: o veredito não é APROVADO (%s)" % (clean(name, 80), clean(value, 40) or "vazio")
    return ""


def merge_tree(top, one, two):
    """(exit code, tree) of the merge of two commits done by git alone: 0 clean, 1 conflict."""
    rc, out = iso_git(["merge-tree", "--write-tree", one, two], top)
    if rc not in (0, 1):
        raise CheckFailed("git merge-tree falhou (precisa de git 2.38 ou mais novo)")
    return rc, (out.splitlines() or [""])[0].strip()


def pr_gap(top, head, main):
    """Review of a PR head against the main it would be merged into."""
    need_commit(top, main, "o commit do main")
    need_commit(top, head, "o commit de cabeça")
    why = change_reason(top, merge_base(top, main, head), head)
    if why:
        return why
    if merge_tree(top, main, head)[0] != 0:
        return "conflito com o main: resolva no ramo, e a cabeça nova precisa de veredito novo"
    return ""


def commit_gap(top, sha):
    """Review of one commit of main."""
    need_commit(top, sha, "o commit")
    rc, out = iso_git(["rev-list", "--parents", "-n", "1", sha], top)
    if rc != 0 or not out.split():
        raise CheckFailed("não consegui ler os pais de %s" % sha[:10])
    parents = out.split()[1:]
    if len(parents) == 1:
        return change_reason(top, parents[0], sha)
    if len(parents) != 2:
        return "commit com %d pais; a trava só julga um ou dois pais" % len(parents)
    rc, tree = iso_git(["rev-parse", "--verify", "--quiet", sha + "^{tree}"], top)
    code, mechanical = merge_tree(top, parents[0], parents[1])
    if rc != 0 or code != 0 or tree.strip() != mechanical:
        return "o merge tem mudança feita à mão (a árvore difere da do git merge-tree dos dois pais)"
    return change_reason(top, merge_base(top, parents[0], parents[1]), parents[1])


def range_gap(top, sha):
    """Review of every first-parent commit from sha back to the previous version tag that GitHub has, or the
    cut."""
    limit = int(selftest_value("TRAVA_VERDE_RANGE_MAX", RANGE_MAX))
    cut = selftest_value("TRAVA_VERDE_CUT", RANGE_CUT)
    if iso_commit(top, cut) != cut:
        raise CheckFailed("o corte da faixa %s não está no clone, ou o nome dele não resolve para ele mesmo"
                          % clean(cut, 40))
    rc, out = git(["for-each-ref", "--format=%(refname)%09%(objectname)%09%(*objectname)", "refs/tags"], top)
    if rc != 0:
        raise CheckFailed("não consegui listar as etiquetas locais")
    tagged = {}
    for line in out.splitlines():
        name, direct, peeled = (line.split("\t") + ["", ""])[:3]
        if VERSION_TAG_RE.fullmatch(name):
            tagged.setdefault(peeled or direct, []).append(name[len("refs/tags/"):])
    rc, out = iso_git(["rev-list", "--first-parent", "--max-count=%d" % (limit + 2), sha]
                  + ["^" + cut], top)
    if rc != 0:
        raise CheckFailed("não consegui listar os commits até %s" % sha[:10])
    chain = []
    for commit in out.split():
        # A local tag ends the range only when GitHub has it at this very commit.
        if commit != sha and any(remote_tag_commit(tag) == commit for tag in tagged.get(commit, ())):
            break
        chain.append(commit)
    if len(chain) > limit:
        return "faixa acima do teto de %d commits desde a etiqueta anterior ou o corte" % limit
    for commit in reversed(chain):
        why = commit_gap(top, commit)
        if why:
            return "commit %s do main: %s" % (commit[:10], why)
    return ""


def review_reason(top, sha):
    """Review of a release of sha (tag, release, notice): sha is on the main of GitHub and every commit of its
    range has a finished review."""
    main = main_head()
    need_commit(top, main, "o commit do main")
    need_commit(top, sha, "o commit")
    if not is_ancestor(top, sha, main):
        return "o commit %s não está no main do GitHub" % sha[:10]
    return range_gap(top, sha)


def review_report(sha_text):
    """--confere-revisao: print the judgement of a commit; releases and blocks nothing. It reads local git, and
    from GitHub only the version tags that would end the range."""
    top = framework_top()
    sha = commit_of(top, sha_text)
    main = commit_of(top, "refs/remotes/origin/main")
    if sha is None or main is None:
        print("REVISÃO NÃO CONFERIDA: falta no clone o commit pedido ou o origin/main (rode git fetch)")
        return 1
    try:
        rc, out = iso_git(["rev-list", "--first-parent", main], top)
        if rc != 0:
            raise CheckFailed("não consegui listar o main")
        if sha in out.split():
            what, why = "commit do main e a faixa dele", commit_gap(top, sha) or range_gap(top, sha)
        elif is_ancestor(top, sha, main):
            what, why = "commit já no main por um merge", "não é commit de primeiro pai; confira o commit de merge"
        else:
            what, why = "cabeça de PR contra o origin/main local", pr_gap(top, sha, main)
    except CheckFailed as exc:
        print("REVISÃO NÃO CONFERIDA: %s" % exc)
        return 1
    print("%s: %s (%s; origin/main local %s; o CI não foi consultado; do GitHub, só as etiquetas da faixa)"
          % ("REVISÃO NÃO TERMINADA" if why else "REVISÃO TERMINADA", sha[:10], what, main[:10]))
    if why:
        print("motivo: " + why)
    return 0


def main_head():
    if "sha" not in HEAD_OF_MAIN:
        payload = gh_json(["api", "repos/%s/branches/main" % FRAMEWORK_SLUG])
        try:
            sha = str(payload["commit"]["sha"])
        except (KeyError, TypeError):
            raise CheckFailed("resposta do gh sobre o main com formato inesperado")
        if not re.fullmatch(r"[0-9a-f]{40}", sha):
            raise CheckFailed("commit do main com formato inesperado")
        HEAD_OF_MAIN["sha"] = sha
    return HEAD_OF_MAIN["sha"]


def remote_tag_commit(tag):
    """The commit of a tag that already exists on GitHub; None when it does not exist there."""
    try:
        payload = gh_json(["api", "repos/%s/git/ref/tags/%s" % (FRAMEWORK_SLUG, urllib.parse.quote(tag, safe="/"))])
    except NotFound:
        return None
    obj = payload.get("object") if isinstance(payload, dict) else None
    for _ in range(5):
        if not isinstance(obj, dict):
            break
        sha, kind = str(obj.get("sha") or ""), obj.get("type")
        if kind == "commit" and re.fullmatch(r"[0-9a-f]{40}", sha):
            return sha
        if kind != "tag":
            break
        payload = gh_json(["api", "repos/%s/git/tags/%s" % (FRAMEWORK_SLUG, sha)])
        obj = payload.get("object") if isinstance(payload, dict) else None
    raise CheckFailed("etiqueta do GitHub com formato inesperado")


def remote_commit(ref):
    try:
        payload = gh_json(["api", "repos/%s/commits/%s" % (FRAMEWORK_SLUG, urllib.parse.quote(ref, safe="/"))])
    except NotFound:
        return None
    sha = str(payload.get("sha") or "") if isinstance(payload, dict) else ""
    if not re.fullmatch(r"[0-9a-f]{40}", sha):
        raise CheckFailed("commit do GitHub com formato inesperado")
    return sha


def target_reasons(top, label, rev):
    sha = commit_of(top, rev)
    if sha is None:
        return ["%s: não achei o commit %s, e sem ele não há como conferir o check verde"
                % (label, clean(rev if rev is not None else "que só se sabe na hora", 60))]
    ok, why = main_green(sha, framework_top())
    return [] if ok else ["%s no commit %s: %s" % (label, sha[:10], why)]


# --- announcements in the bus and in the wiki ------------------------------

CLAIM_WORDS = ("pronto", "pronta", "prontos", "prontas", "concluido", "concluida", "concluidos", "concluidas",
               "fechado", "fechada", "fechados", "fechadas", "fechou", "disponivel", "disponiveis", "liberado",
               "liberada", "liberados", "liberadas", "liberou", "publicado", "publicada", "publicados",
               "publicadas", "publicou", "lancado", "lancada", "lancados", "lancadas", "lancou", "entregue",
               "entregues", "entregou", "encerrado", "encerrada", "encerrou", "terminado", "terminada", "terminou",
               "finalizado", "finalizada", "finalizou", "mesclado", "mesclada", "mesclados", "mescladas", "mesclou",
               "ready", "done", "closed", "available", "released", "shipped", "merged", "published", "completed",
               "finished")
CLAIM_RE = re.compile(r"\b(%s)\b" % "|".join(CLAIM_WORDS))
VERSION_RE = re.compile(r"(?<![\w.])v?\d+\.\d+\.\d+\.\d+(?!\.?\d)(?!\w)")
FROM_RE = re.compile(r"^\s*de\s*:\s*[\"']?\s*([A-Za-z0-9_.-]+)", re.IGNORECASE | re.MULTILINE)


def fold(text):
    return "".join(ch for ch in unicodedata.normalize("NFKD", text) if not unicodedata.combining(ch)).lower()


def claim_words(text):
    """The words of the text that announce a release, folded to lower case without accents, in order."""
    folded, found = fold(text), []
    for match in list(CLAIM_RE.finditer(folded)) + list(VERSION_RE.finditer(folded)):
        if match.group(0) not in found:
            found.append(match.group(0))
    return found


def bus_message_path(path):
    """A message to another project, not yet archived: inbox/<slug>/<file>.md, slug not glintfx."""
    parts = path.replace("\\", "/").split("/")
    return (len(parts) >= 3 and parts[0] == "inbox" and parts[1] != OWN_SLUG and "archive" not in parts[2:-1]
            and parts[-1].lower().endswith((".md", ".txt")))


def own_message(path, text):
    """True for a message sent by this project: `de: glintfx` in the header, or -glintfx- in the file name."""
    if text.startswith("---"):
        end = text.find("\n---", 3)
        head = text[:end] if end > 0 else text[:2000]
    else:
        head = "\n".join(text.splitlines()[:12])
    match = FROM_RE.search(head)
    if match and match.group(1).lower() == OWN_SLUG:
        return True
    return ("-%s-" % OWN_SLUG) in path.replace("\\", "/").rsplit("/", 1)[-1].lower()


def matches_pathspec(path, specs):
    for spec in specs:
        spec = spec[2:] if spec.startswith("./") else spec
        if path == spec or path.startswith(spec.rstrip("/") + "/") or fnmatch.fnmatchcase(path, spec):
            return True
    return False


def upstream_of(top):
    rc, out = git(["rev-parse", "--abbrev-ref", "--symbolic-full-name", "@{u}"], top)
    if rc == 0 and out.strip():
        return out.strip()
    for candidate in ("origin/main", "origin/master"):
        rc, _ = git(["rev-parse", "--verify", "--quiet", candidate], top)
        if rc == 0:
            return candidate
    raise CheckFailed("o clone não tem ramo remoto para comparar")


def announcement_files(top, kind, push, pathspecs=None):
    """Files a commit (the index, the working tree and what an add in the same command may stage) or a push
    (the commits ahead of the remote, plus the same) may publish."""
    rc, out = git(["-c", "core.quotePath=false", "status", "--porcelain=v1", "-z", "--untracked-files=all"], top)
    if rc != 0:
        raise CheckFailed("git status falhou no clone do %s" % kind)
    entries, files, i = out.split("\0"), set(), 0
    while i < len(entries):
        entry = entries[i]
        i += 1
        if len(entry) < 4:
            continue
        status, path = entry[:2], entry[3:]
        if status[0] in "RC":
            i += 1  # the original path of a rename or a copy follows
        if "D" in status:
            continue
        if pathspecs is None or matches_pathspec(path, pathspecs):
            files.add(path)
    if push:
        upstream = upstream_of(top)
        rc, out = git(["-c", "core.quotePath=false", "diff", "--name-only", "-z", "--diff-filter=AMRC",
                       upstream + "...HEAD"], top)
        if rc != 0:
            raise CheckFailed("não consegui comparar o clone do %s com o remoto" % kind)
        files.update(p for p in out.split("\0") if p)
    return sorted(p for p in files if kind == "wiki" or bus_message_path(p))


def repo_file_text(top, path):
    full = os.path.join(top, *path.split("/"))
    if os.path.isfile(full):
        try:
            with open(full, "rb") as handle:
                return handle.read(200000).decode("utf-8", "replace")
        except OSError:
            return None
    rc, out = git(["show", "HEAD:" + path], top)
    return out if rc == 0 else None


def claim_reasons(kind, claims):
    """Block when announcements exist and the head of main of the framework has no green CI."""
    if not claims:
        return []
    sha = main_head()
    ok, why = main_green(sha, framework_top())
    if ok:
        return []
    where = "aviso no bus" if kind == "bus" else "página da wiki"
    shown = "; ".join("%s (%s)" % (clean(path, 90), ", ".join(words[:4])) for path, words in claims[:3])
    return ["%s que anuncia liberação com o main do framework sem check verde (commit %s: %s): %s"
            % (where, sha[:10], why, shown)]


def announcement_reasons(info, kind, push, pathspecs=None):
    claims = []
    for path in announcement_files(info["top"], kind, push, pathspecs):
        text = repo_file_text(info["top"], path)
        if text is None or (kind == "bus" and not own_message(path, text)):
            continue
        words = claim_words(text)
        if words:
            claims.append((path, words))
    return claim_reasons(kind, claims)


# --- judging each action ---------------------------------------------------

TAG_LIST_FLAGS = {"-l", "--list", "-d", "--delete", "-v", "--verify"}
TAG_LIST_OPTIONS = {"--contains", "--no-contains", "--merged", "--no-merged", "--points-at", "--sort", "--format",
                    "--column", "--no-column", "--color", "--list", "--delete", "--verify"}
TAG_VALUE_OPTIONS = {"--message", "--file", "--local-user", "--cleanup", "--trailer"}
COMMIT_VALUE_OPTIONS = {"--message", "--file", "--reuse-message", "--reedit-message", "--template", "--author",
                        "--date", "--cleanup", "--fixup", "--squash", "--trailer"}
PUSH_VALUE_OPTIONS = {"--repo", "--push-option", "--receive-pack", "--exec"}
MERGE_VALUE_OPTIONS = {"-t", "--subject", "-b", "--body", "-F", "--body-file", "-A", "--author-email",
                       "--match-head-commit", "-R", "--repo"}
RELEASE_VALUE_OPTIONS = {"-t", "--title", "-n", "--notes", "-F", "--notes-file", "--target",
                         "--discussion-category", "--notes-start-tag", "-R", "--repo", "--tag"}
API_VALUE_OPTIONS = {"-X", "--method", "-f", "--raw-field", "-F", "--field", "-H", "--header", "-q", "--jq",
                     "-t", "--template", "--hostname", "-p", "--preview", "--cache", "--input"}
API_FIELD_OPTIONS = ("-f", "--raw-field", "-F", "--field", "--input")
MUTATION_RE = re.compile(r"\b(mergePullRequest|enablePullRequestAutoMerge|createRef|updateRef|updateRefs|"
                         r"createRelease|updateRelease|publishRelease|createCommitOnBranch|mergeBranch)\b")
FRAMEWORK_WRITE_RE = re.compile(r"^(releases|git/refs|git/tags|merges|pulls/[^/]+/merge|contents/)")
PR_URL_RE = re.compile(r"^https?://github\.com/([^/]+/[^/]+)/pull/(\d+)", re.IGNORECASE)
DANGER_RE = re.compile(r"(?<![\w-])git(?![\w-])[\s\S]*?(?<![\w-])(tag|push|commit|update-ref|send-pack|http-push)"
                       r"(?![\w-])|(?<![\w-])gh(?![\w-])[\s\S]*?(?<![\w-])(merge|release|api)(?![\w-])")
PREFILTER_RE = re.compile(r"(?<![\w.-])(git|gh)(?![\w-])")


def short_cluster(arg, value_letters):
    """For a cluster of short options (-am): (letters before the value-taking one, True when the value is the
    next word)."""
    for j, ch in enumerate(arg[1:], 1):
        if ch in value_letters:
            return arg[1:j + 1], j == len(arg) - 1
    return arg[1:], False


def tag_creation(rest):
    """(name, target) when this git tag call creates a tag, None for listing, deleting or verifying."""
    positionals, i = [], 0
    while i < len(rest):
        arg = rest[i]
        if arg is None:
            positionals.append(None)
            i += 1
            continue
        if arg == "--":
            positionals.extend(rest[i + 1:])
            break
        if arg in TAG_LIST_FLAGS:
            return None
        if arg.startswith("--"):
            name, eq, _ = arg.partition("=")
            if name in TAG_LIST_OPTIONS:
                return None
            i += 2 if (name in TAG_VALUE_OPTIONS and not eq) else 1
            continue
        if arg.startswith("-") and len(arg) > 1:
            letters, takes_next = short_cluster(arg, "mFu")
            if set(letters) & set("ldvn"):
                return None
            i += 2 if takes_next else 1
            continue
        positionals.append(arg)
        i += 1
    if not positionals:
        return None
    return positionals[0], (positionals[1] if len(positionals) > 1 else "HEAD")


def judge_tag(dirs, rest):
    created = tag_creation(rest)
    if created is None:
        return []
    name, target = created
    label = "etiqueta %s" % (clean(name, 60) if name is not None else "(nome que só se sabe na hora)")
    reasons = []
    for d in dirs:
        info = repo_at(d)
        if info is None:
            if not gone(d):
                reasons.append("%s num repositório que a trava não consegue identificar (caminho que só se sabe "
                               "na hora, ou pasta que ainda não existe)" % label)
            continue
        if "framework" in info["kinds"]:
            reasons.extend(target_reasons(info["top"], label, target))
    return reasons


def parse_push(rest):
    spec = {"dry": False, "tags": False, "follow": None, "mirror": False, "all": False, "delete": False,
            "repo": None, "positionals": []}
    i = 0
    while i < len(rest):
        arg = rest[i]
        if arg is None:
            spec["positionals"].append(None)
            i += 1
            continue
        if arg == "--":
            spec["positionals"].extend(rest[i + 1:])
            break
        if arg.startswith("--"):
            name, eq, value = arg.partition("=")
            flags = {"--dry-run": "dry", "--tags": "tags", "--mirror": "mirror", "--all": "all", "--branches": "all",
                     "--delete": "delete"}
            if name in flags:
                spec[flags[name]] = True
            elif name == "--follow-tags":
                spec["follow"] = True
            elif name == "--no-follow-tags":
                spec["follow"] = False
            elif name in PUSH_VALUE_OPTIONS:
                if not eq:
                    value = rest[i + 1] if i + 1 < len(rest) else None
                    i += 1
                if name == "--repo":
                    spec["repo"] = value
            i += 1
            continue
        if arg.startswith("-") and len(arg) > 1:
            letters, takes_next = short_cluster(arg, "o")
            spec["dry"] = spec["dry"] or "n" in letters
            spec["delete"] = spec["delete"] or "d" in letters
            i += 2 if takes_next else 1
            continue
        spec["positionals"].append(arg)
        i += 1
    return spec


def push_target(info, remote, inline):
    """(remote name, kind) of where a push goes."""
    top = info["top"]
    if remote is None:
        branch = current_branch(top)
        remote = ((branch and cfg(top, "branch.%s.pushRemote" % branch, inline)) or cfg(top, "remote.pushDefault", inline)
                  or (branch and cfg(top, "branch.%s.remote" % branch, inline)) or "origin")
    override = inline.get("remote.%s.url" % remote.lower())
    urls = [override] if override else info["remotes"].get(remote, [remote])
    kinds = {kind_of(slug_of(url)) for url in urls}
    for kind in ("framework", "wiki", "bus"):
        if kind in kinds:
            return remote, kind
    return remote, "other"


def destination(top, src, dst):
    """Full name of the ref a refspec updates on the remote (refs/heads/... or refs/tags/...), or None."""
    if dst:
        if dst.startswith("refs/"):
            return dst
        if src.startswith("refs/tags/") or (src and not src.startswith("refs/") and ref_exists(top, "refs/tags/" + src)
                                             and not ref_exists(top, "refs/heads/" + src)):
            return "refs/tags/" + dst
        return "refs/heads/" + dst
    if src.startswith("refs/"):
        return src
    if src in ("HEAD", "@"):
        branch = current_branch(top)
        return "refs/heads/" + branch if branch else None
    if ref_exists(top, "refs/tags/" + src):
        return "refs/tags/" + src
    return "refs/heads/" + src


def new_local_tags(top, remote, annotated_only):
    rc, out = git(["for-each-ref", "--format=%(refname)%09%(objectname)%09%(objecttype)", "refs/tags"], top)
    if rc != 0:
        raise CheckFailed("não consegui listar as etiquetas locais")
    local = []
    for line in out.splitlines():
        parts = line.split("\t")
        if len(parts) == 3 and (parts[2] == "tag" or not annotated_only):
            local.append((parts[0], parts[1]))
    if not local:
        return []
    rc, out = git(["ls-remote", "--tags", remote], top)
    if rc != 0:
        raise CheckFailed("não consegui listar as etiquetas do remoto (git ls-remote)")
    remote_refs = {}
    for line in out.splitlines():
        sha, _, ref = line.partition("\t")
        if ref and not ref.endswith("^{}"):
            remote_refs[ref.strip()] = sha.strip()
    return [ref for ref, sha in local if remote_refs.get(ref) != sha]


def framework_push_reasons(info, remote, refspecs, spec, inline):
    top = info["top"]
    if spec["mirror"] or cfg_true(top, "remote.%s.mirror" % remote, inline):
        return ["envio espelho (--mirror) ao repositório do framework: leva todo ramo, o main do framework "
                "incluído, e toda etiqueta"]
    if spec["all"]:
        return ["envio de todos os ramos (--all) ao repositório do framework: inclui o main do framework"]
    reasons, tags = [], []
    explicit = list(refspecs) or cfg_all(top, "remote.%s.push" % remote, inline)
    want_new = spec["tags"]
    follow = spec["follow"] if spec["follow"] is not None else cfg_true(top, "push.followTags", inline)
    tag_word = False
    for refspec in explicit:
        if refspec is None:
            reasons.append("envio ao framework com uma referência que só se sabe na hora")
            continue
        if tag_word:
            tag_word = False
            tags.append((refspec, "refs/tags/" + refspec))
            continue
        if refspec == "tag":
            tag_word = True
            continue
        body = refspec[1:] if refspec.startswith("+") else refspec
        src, colon, dst = body.partition(":")
        if spec["delete"] or (colon and not src):
            continue  # deleting a ref releases nothing
        if "*" in body:
            if "refs/tags/" in body:
                want_new = True
            else:
                reasons.append("envio com curinga (%s) ao repositório do framework: pode levar o main do framework"
                               % clean(refspec))
            continue
        dest = destination(top, src, dst)
        if dest == "refs/heads/main":
            reasons.append("envio direto ao main do framework (%s): o main só muda por PR mesclado depois do "
                           "check verde" % clean(refspec))
        elif dest is not None and dest.startswith("refs/tags/"):
            tags.append((src, dest))
    if not explicit:
        mode = (cfg(top, "push.default", inline) or "simple").lower()
        if mode == "matching":
            reasons.append("envio com push.default=matching ao repositório do framework: pode levar o main do "
                           "framework")
        elif mode != "nothing" and current_branch(top) == "main":
            reasons.append("envio direto ao main do framework (o ramo atual é o main): o main só muda por PR "
                           "mesclado depois do check verde")
    if want_new or follow:
        tags.extend((ref, ref) for ref in new_local_tags(top, remote, annotated_only=not want_new))
    for src, dest in tags:
        reasons.extend(target_reasons(top, "etiqueta %s" % clean(dest[len("refs/tags/"):], 60), src))
    return reasons


def judge_push(dirs, rest, inline):
    spec = parse_push(rest)
    if spec["dry"]:
        return []
    reasons = []
    for d in dirs:
        info = repo_at(d)
        if info is None:
            if not gone(d):
                reasons.append("envio (git push) de um repositório que a trava não consegue identificar")
            continue
        positionals = spec["positionals"]
        if positionals and positionals[0] is None:
            reasons.append("envio (git push) para um remoto que só se sabe na hora")
            continue
        remote = positionals[0] if positionals else spec["repo"]
        name, kind = push_target(info, remote, inline)
        if kind == "framework":
            reasons.extend(framework_push_reasons(info, name, positionals[1:], spec, inline))
        elif kind in ("bus", "wiki"):
            reasons.extend(announcement_reasons(info, kind, push=True))
    return reasons


def commit_pathspecs(rest):
    """Pathspecs of a commit, or None when it commits the index (and what an earlier add puts there)."""
    specs, i = [], 0
    while i < len(rest):
        arg = rest[i]
        if arg is None:
            return None
        if arg == "--":
            specs.extend(rest[i + 1:])
            break
        if arg.startswith("--"):
            name, eq, _ = arg.partition("=")
            if name == "--pathspec-from-file":
                return None
            i += 2 if (name in COMMIT_VALUE_OPTIONS and not eq) else 1
            continue
        if arg.startswith("-") and len(arg) > 1:
            _, takes_next = short_cluster(arg, "mFCct")
            i += 2 if takes_next else 1
            continue
        specs.append(arg)
        i += 1
    if any(spec is None for spec in specs):
        return None
    return specs or None


def judge_commit(dirs, rest):
    if "--dry-run" in rest:
        return []
    pathspecs = commit_pathspecs(rest)
    reasons = []
    for d in dirs:
        info = repo_at(d)
        if info is None:
            if gone(d):
                continue
            bus = known_bus()  # a directory known only at run time may be the bus: its pending messages count
            if bus is not None:
                reasons.extend(announcement_reasons(bus, "bus", push=False))
            continue
        if "bus" in info["kinds"]:
            reasons.extend(announcement_reasons(info, "bus", push=False, pathspecs=pathspecs))
    return reasons


def judge_update_ref(dirs, rest):
    positionals, stdin, delete, i = [], False, False, 0
    while i < len(rest):
        arg = rest[i]
        if arg == "-m":
            i += 2
            continue
        if arg in ("-d", "--delete"):
            delete = True
        elif arg == "--stdin":
            stdin = True
        elif arg is None or not arg.startswith("-"):
            positionals.append(arg)
        i += 1
    if delete:
        return []
    ref = positionals[0] if positionals else None
    if not stdin and ref is not None and not ref.startswith("refs/tags/"):
        return []
    if not stdin and not positionals:
        return []
    reasons = []
    for d in dirs:
        info = repo_at(d)
        if info is None:
            if not gone(d):
                reasons.append("git update-ref num repositório que a trava não consegue identificar")
            continue
        if "framework" not in info["kinds"]:
            continue
        if stdin or ref is None:
            reasons.append("git update-ref no repositório do framework com referências que a trava não lê; crie "
                           "a etiqueta com git tag, que ela confere")
            continue
        reasons.extend(target_reasons(info["top"], "etiqueta %s" % clean(ref[len("refs/tags/"):], 60),
                                      positionals[1] if len(positionals) > 1 else None))
    return reasons


def judge_plumbing_push(dirs, sub):
    for d in dirs:
        info = repo_at(d)
        if (info is None and not gone(d)) or (info is not None and info["kinds"] & {"framework", "bus", "wiki"}):
            return ["git %s: envio por baixo do git push, que a trava não confere; use git push" % sub]
    return []


def gh_bool(value):
    """The value of a gh bool flag as gh reads it (Go's strconv.ParseBool, spf13/pflag bool.go): True for the
    bare flag and for 1, t, true; False for 0, f, false; None when absent or unreadable (gh refuses it)."""
    if value is True:
        return True
    if isinstance(value, str):
        if value.lower() in ("1", "t", "true"):
            return True
        if value.lower() in ("0", "f", "false"):
            return False
    return None


def gh_options(args, value_options):
    opts, positionals, i = {}, [], 0
    while i < len(args):
        arg = args[i]
        if arg is None:
            positionals.append(None)
            i += 1
            continue
        if arg == "--":
            positionals.extend(args[i + 1:])
            break
        if arg.startswith("--"):
            name, eq, value = arg.partition("=")
            if eq:
                opts[name] = value
            elif name in value_options:
                opts[name] = args[i + 1] if i + 1 < len(args) else None
                i += 1
            else:
                opts[name] = True
            i += 1
            continue
        if arg.startswith("-") and len(arg) > 1:
            name = arg[:2]
            if name in value_options:
                if len(arg) > 2:
                    opts[name] = arg[2:]
                else:
                    opts[name] = args[i + 1] if i + 1 < len(args) else None
                    i += 1
            else:
                for ch in arg[1:]:
                    opts["-" + ch] = True
            i += 1
            continue
        positionals.append(arg)
        i += 1
    return opts, positionals


def gh_repo_kind(repo, dirs):
    """framework, bus or other for a gh command: the --repo value, or the repository of the directory it runs
    in. Anything the hook cannot tell counts as the framework (failing closed)."""
    if repo is not None:
        kind = kind_of(slug_of(repo))
        return "framework" if kind in (None, "framework") else kind
    seen = []
    for d in dirs:
        info = repo_at(d)
        if info is None:
            if not gone(d):
                return "framework"
            continue
        for kind in ("framework", "bus"):
            if kind in info["kinds"]:
                return kind
        seen.append(info)
    return "other" if seen else "framework"


def pr_reasons(selector, cwd, match):
    args = ["pr", "view"] + ([selector, "-R", FRAMEWORK_SLUG] if selector else []) + ["--json", "number,headRefOid,state"]
    view = gh_json(args, cwd=cwd)
    try:
        number, head = int(view["number"]), str(view["headRefOid"])
    except (KeyError, TypeError, ValueError):
        raise CheckFailed("resposta do gh pr view com formato inesperado")
    label = "merge do PR #%d" % number
    if match is not None and (not isinstance(match, str) or not head.lower().startswith(match.lower())):
        return ["%s: o commit de cabeça é %s, não o de --match-head-commit (%s)" % (label, head[:10], clean(match, 40))]
    try:
        checks = gh_json(["pr", "checks", str(number), "-R", FRAMEWORK_SLUG, "--json", "name,bucket,state,workflow"],
                         ok_codes=(0, 1, 8))
    except CheckFailed as exc:
        if "no checks reported" not in str(exc):
            raise
        checks = []  # gh says so in words, with no JSON, when the head commit has no check at all
    if not isinstance(checks, list):
        raise CheckFailed("resposta do gh pr checks com formato inesperado")
    if not checks:
        return ["%s: nenhum check no commit de cabeça %s (contou zero, GL-40)" % (label, head[:10])]
    reasons = []
    bad = [check for check in checks if not isinstance(check, dict) or check.get("bucket") not in ("pass", "skipping")]
    if bad:
        reasons.append("%s: check do commit de cabeça %s sem verde: %s" % (label, head[:10], "; ".join(
            "%s %s" % (clean(check.get("name"), 60), BUCKET_PT.get(check.get("bucket"), clean(check.get("bucket"), 20)))
            if isinstance(check, dict) else "?" for check in bad[:6])))
    runs = list_runs({"head_sha": head})
    # A partial workflow_dispatch of the CI also ends green, with the test jobs skipped: only the PR's own run counts.
    if not any(run.get("event") == "pull_request" and run.get("conclusion") == "success"
               and str(run.get("path") or "").split("@")[0] == CI_WORKFLOW for run in runs):
        reasons.append("%s: o CI principal (%s) não tem execução verde do evento pull_request no commit de cabeça %s"
                       % (label, CI_WORKFLOW, head[:10]))
    still = [run for run in runs if run.get("status") != "completed"]
    if still:
        reasons.append("%s: execução do commit de cabeça %s ainda sem fim: %s" % (label, head[:10], runs_text(still)))
    # The merge does not require main to be releasable, so that a fix can always get in.
    gap = pr_gap(framework_top(), head, main_head())
    if gap:
        reasons.append("%s: revisão não terminada no commit de cabeça %s: %s" % (label, head[:10], gap))
    return reasons


def first_top(dirs):
    for d in dirs:
        info = repo_at(d)
        if info is not None:
            return info["top"]
    return None


def judge_merge(dirs, args):
    opts, positionals = gh_options(args, MERGE_VALUE_OPTIONS)
    if gh_bool(opts.get("--disable-auto")) is True:
        return []  # only switches auto-merge off; with a false value gh merges, and that is checked below
    other = [opts[name] for name in ("--squash", "-s", "--rebase", "-r") if name in opts]
    merge = gh_bool(opts.get("--merge", opts.get("-m"))) is True
    plain = merge and all(gh_bool(value) is False for value in other)
    repo = opts.get("--repo", opts.get("-R"))
    selector = positionals[0] if positionals else ""
    if selector is None or (("--repo" in opts or "-R" in opts) and not isinstance(repo, str)):
        return ["merge de PR com repositório ou número que só se sabe na hora"]
    match = PR_URL_RE.match(selector)
    if match:
        repo, selector = match.group(1), match.group(2)
    if gh_repo_kind(repo, dirs) != "framework":
        return []
    if not plain:
        return ["merge de PR no framework só com --merge (commit de merge); squash, rebase ou sem método não entram"]
    return pr_reasons(selector, None if selector else first_top(dirs), opts.get("--match-head-commit"))


def judge_release(dirs, args, mode):
    opts, positionals = gh_options(args, RELEASE_VALUE_OPTIONS)
    if mode == "edit" and gh_bool(opts.get("--draft")) is not False:
        return []  # only --draft set to a false value (false, 0, f, any case) publishes the draft
    repo = opts.get("--repo", opts.get("-R"))
    if ("--repo" in opts or "-R" in opts) and not isinstance(repo, str):
        return ["release com repositório que só se sabe na hora"]
    if gh_repo_kind(repo, dirs) != "framework":
        return []
    tag = positionals[0] if positionals else None
    if tag is None:
        return ["release sem etiqueta conhecida: a trava não consegue conferir o check verde"]
    label = "release %s" % clean(tag, 60)
    sha = remote_tag_commit(tag)
    if sha is None:
        target = opts.get("--target") or "main"
        if not isinstance(target, str):
            return ["%s com alvo que só se sabe na hora" % label]
        sha = remote_commit(target)
        if sha is None:
            return ["%s: não achei o commit %s no GitHub" % (label, clean(target, 60))]
    ok, why = main_green(sha, framework_top())
    return [] if ok else ["%s no commit %s: %s" % (label, sha[:10], why)]


def judge_api(dirs, args):
    opts, positionals = gh_options(args, API_VALUE_OPTIONS)
    if not positionals:
        return []
    endpoint = positionals[0]
    if endpoint is None:
        return ["chamada à API do GitHub com endereço que só se sabe na hora"]
    method = opts.get("-X", opts.get("--method"))
    if isinstance(method, str):
        method = method.upper()
    else:
        method = "POST" if any(option in opts for option in API_FIELD_OPTIONS) else "GET"
    path = endpoint.split("?", 1)[0].lstrip("/")
    if path.lower() == "graphql":
        text = " ".join(a for a in args if isinstance(a, str))
        if re.search(r"\bmutation\b", text) and MUTATION_RE.search(text):
            return ["mutação GraphQL que mescla, cria referência ou publica release: use gh pr merge, git tag ou gh "
                    "release create, que a trava confere"]
        return []
    if method not in ("POST", "PUT", "PATCH"):
        return []
    match = re.match(r"^repos/([^/]+)/([^/]+)/(.+)$", path)
    if not match:
        return []
    owner, name, tail = match.groups()
    if "{" in owner or "{" in name:
        kind = gh_repo_kind(None, dirs)  # gh fills the placeholders from the repository it runs in
    else:
        kind = kind_of((owner + "/" + name).lower())
    if kind == "framework" and FRAMEWORK_WRITE_RE.match(tail):
        return ["escrita crua na API do GitHub (%s %s): use gh release create, git tag ou gh pr merge, que a trava "
                "confere" % (method, clean(path, 80))]
    if kind == "bus" and tail.startswith("contents/"):
        return ["escrita no bus pela API do GitHub (%s): use git commit e git push no clone do bus, que a trava "
                "confere" % clean(path, 80)]
    return []


def judge_mcp(tool, tool_input):
    owner, repo = str(tool_input.get("owner") or ""), str(tool_input.get("repo") or "")
    kind = kind_of((owner + "/" + repo).lower()) if owner and repo else None
    if tool == MCP_MERGE:
        if kind != "framework":
            return []
        number = tool_input.get("pullNumber", tool_input.get("pull_number"))
        try:
            number = int(number)
        except (TypeError, ValueError):
            return ["merge pelo servidor MCP do GitHub sem número de PR legível"]
        if tool_input.get("merge_method") not in (None, "", "merge"):
            return ["merge pelo servidor MCP do GitHub no framework só com merge_method merge"]
        return pr_reasons(str(number), None, None)
    if kind == "framework":
        if str(tool_input.get("branch") or "") in ("", "main", "refs/heads/main"):
            return ["escrita direta no main do framework pelo servidor MCP do GitHub: o main só muda por PR "
                    "mesclado depois do check verde"]
        return []
    if kind != "bus":
        return []
    if tool == "mcp__github__push_files":
        files = [(str(f.get("path") or ""), str(f.get("content") or "")) for f in (tool_input.get("files") or [])
                 if isinstance(f, dict)]
    elif tool == "mcp__github__create_or_update_file":
        files = [(str(tool_input.get("path") or ""), str(tool_input.get("content") or ""))]
    else:
        files = []
    claims = [(path, claim_words(text)) for path, text in files if bus_message_path(path) and own_message(path, text)]
    return claim_reasons("bus", [(path, words) for path, words in claims if words])


def describe(action):
    if action[0] == "git":
        return {"tag": "etiqueta (git tag)", "push": "envio (git push)", "commit": "commit no bus",
                "update-ref": "git update-ref"}.get(action[1], "git " + action[1])
    return {"merge": "merge de PR", "release": "release", "api": "chamada à API do GitHub"}.get(action[0], "comando")


def judge(actions, raw):
    reasons = []
    for action in actions:
        try:
            kind = action[0]
            if kind == "git":
                sub, dirs, rest, inline = action[1:]
                if sub == "tag":
                    found = judge_tag(dirs, rest)
                elif sub == "push":
                    found = judge_push(dirs, rest, inline)
                elif sub == "commit":
                    found = judge_commit(dirs, rest)
                elif sub == "update-ref":
                    found = judge_update_ref(dirs, rest)
                else:
                    found = judge_plumbing_push(dirs, sub)
            elif kind == "merge":
                found = judge_merge(action[1], action[2])
            elif kind == "release":
                found = judge_release(action[1], action[2], action[3])
            elif kind == "api":
                found = judge_api(action[1], action[2])
            elif DANGER_RE.search(raw):
                found = ["a trava não consegue ler o comando (%s), e o texto dele cita um verbo de liberação; "
                         "reescreva o comando por partes, com o git ou o gh à vista" % action[1]]
            else:
                found = []
        except CheckFailed as exc:
            found = ["%s: não consegui conferir o check verde (%s); sem a conferência, a trava bloqueia"
                     % (describe(action), exc)]
        for reason in found:
            if reason not in reasons:
                reasons.append(reason)
    return reasons


def without_quotes(command):
    return re.sub(r"[\"'\\]", "", command.replace("\\\n", ""))


def block_text(reasons):
    lines = ["TRAVA GL-50: bloqueado. Ordem do líder: nada do framework se libera para uso sem check verde."]
    lines += ["- " + reason for reason in reasons[:8]]
    if len(reasons) > 8:
        lines.append("- e mais %d motivo(s)" % (len(reasons) - 8))
    lines.append("Espere o check verde (gh run list --commit <sha> e gh pr checks <número> mostram o estado) e "
                 "tente de novo. Liberar sem ele é decisão do líder.")
    return "\n".join(lines) + "\n"


def warn(text):
    print(json.dumps({"systemMessage": "AVISO: " + text}))


def pre(event):
    tool = event.get("tool_name")
    tool_input = event.get("tool_input") if isinstance(event.get("tool_input"), dict) else {}
    if tool == "Bash":
        command = str(tool_input.get("command") or "")
        if not PREFILTER_RE.search(without_quotes(command)):
            return 0
        reader = Reader()
        reader.text(command, Shell(event.get("cwd") or os.getcwd(), dict(os.environ)), 0)
        reasons = judge(reader.actions, without_quotes(command))
    elif tool == MCP_MERGE or tool in MCP_WRITES:
        try:
            reasons = judge_mcp(tool, tool_input)
        except CheckFailed as exc:
            reasons = ["%s: não consegui conferir o check verde (%s); sem a conferência, a trava bloqueia"
                       % (tool, exc)]
    else:
        return 0
    if not reasons:
        return 0
    sys.stderr.write(block_text(reasons))
    return 2


def main(argv):
    if len(argv) == 2 and argv[0] == "--confere-revisao":
        return review_report(argv[1])
    if argv[:1] != ["pre"]:
        sys.stderr.write("uso: trava_check_verde.py pre|--confere-revisao <sha>|--selftest\n")
        return 1
    try:
        event = json.loads(sys.stdin.buffer.read().decode("utf-8", "replace"))
        if not isinstance(event, dict):
            raise ValueError("not an object")
    except ValueError:
        # Falha fechada: sem o evento não se sabe se o comando libera algo do framework.
        sys.stderr.write("TRAVA GL-50: entrada que não é JSON; não deu para conferir o comando, e ele fica "
                         "bloqueado.\n")
        return 2
    try:
        return pre(event)
    except Exception as exc:  # a defect must neither open the lock on a release nor stop ordinary work
        tool_input = event.get("tool_input") if isinstance(event.get("tool_input"), dict) else {}
        command = without_quotes(str(tool_input.get("command") or ""))
        if event.get("tool_name") != "Bash" or DANGER_RE.search(command):
            sys.stderr.write("TRAVA GL-50: erro interno da trava (%s); o comando pode liberar algo do framework e "
                             "fica bloqueado.\n" % exc.__class__.__name__)
            return 2
        warn("a trava GL-50 teve um erro interno (%s) num comando que não libera nada, e o deixou passar"
             % exc.__class__.__name__)
        return 0


# ---------------------------------------------------------------------------
# selftest: controls. Each control runs the real hook as a subprocess against
# throwaway git repositories (local bare origins reached through insteadOf, so
# the configured URL is the GitHub one and nothing leaves the machine) and a
# fake gh written into the lab, chosen by TRAVA_VERDE_GH_PY and never by PATH.
# ---------------------------------------------------------------------------

SELF = os.path.abspath(__file__)
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(SELF)))
# One folder per run (the shared and the static build may run the selftest at the same time); removed when
# every control passes, kept for inspection when one fails.
LAB_DIR = os.path.join(ROOT, ".trabalho", "trava-verde", "selftest-%d" % os.getpid())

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
REVIEW_PATH = "docs/reviews/veredito-trava-teste.md"
NEW_MSG = "inbox/gusworld/20261226-2200-glintfx-teste.md"
PING_MSG = "inbox/glintfx/20261201-0000-gusworld-ping.md"
IMAGE_WORKFLOW = ".github/workflows/ci-imagem-arch.yml"


def q(path):
    """A path as one single-quoted shell word."""
    return "'" + path.replace("'", "'\\''") + "'"


def message(sender, dest, subject, body="Texto."):
    return "---\nde: %s\npara: %s\nassunto: \"%s\"\ndata: 2026-12-26 22:00\n---\n\n%s\n" % (sender, dest, subject, body)


def run_rec(sha, name="CI", path=CI_WORKFLOW, status="completed", conclusion="success", branch="main",
            event="push", repo=FRAMEWORK_SLUG):
    return {"id": next(RUN_IDS), "name": name, "path": path, "head_sha": sha, "head_branch": branch,
            "event": event, "status": status, "conclusion": conclusion if status == "completed" else None,
            "head_repository": {"full_name": repo}}


def green(sha):
    return [run_rec(sha), run_rec(sha, "ci-imagem-arch", IMAGE_WORKFLOW)]


def running(sha):
    return [run_rec(sha, status="in_progress")]


def remove_tree(path):
    """shutil.rmtree that also removes the read-only object files git leaves on Windows."""
    def retry(func, target, _info):
        try:
            os.chmod(target, stat.S_IWRITE)
            func(target)
        except OSError:
            pass
    if sys.version_info >= (3, 12):
        shutil.rmtree(path, onexc=retry)
    else:
        shutil.rmtree(path, onerror=retry)


class Lab(object):
    """Repositories, git configuration and fake gh of one selftest run."""

    def __init__(self):
        if os.path.isdir(LAB_DIR):
            remove_tree(LAB_DIR)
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
        self.env["TRAVA_VERDE_FW_DIR"] = self.fw
        self.fw_code = self.head(self.fw)
        self.env["TRAVA_VERDE_CUT"] = self.fw_code
        self.commit(self.fw, {REVIEW_PATH: verdict(self.fw_code)}, "docs(review): veredito da base")
        self.git(["push", "-q", "origin", "main"], cwd=self.fw)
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


def verdict(reviewed, value="APROVADO"):
    """A verdict file of the review lock: one Veredito line and one Commit revisado line."""
    return "# Revisão\n\nVeredito: %s\nCommit revisado: %s\n" % (value, reviewed)


def review_clone(lab, without_verdict=False):
    """A clone of the framework with commits of its own; the lock reads it through TRAVA_VERDE_FW_DIR. With
    without_verdict, the clone starts from the commit before the base verdict, so no verdict is in its history."""
    repo = lab.clone("fw")
    if without_verdict:
        lab.git(["checkout", "-q", "--detach", lab.fw_code], cwd=repo)
    return repo, dict(lab.env, TRAVA_VERDE_FW_DIR=repo)


def pr_spec(lab, checks, runs=None, head=None, **values):
    head = head or lab.fw_head
    pr = {"number": 5, "headRefOid": head, "state": "OPEN"}
    lab.spec(prs={"5": pr, "_current": pr}, checks={"5": checks},
             runs=runs if runs is not None else [run_rec(head, event="pull_request", branch="w9c-x")],
             **values)


def pr_branch(lab, repo, steps):
    """A PR branch from HEAD of repo, one commit per step: ("code", files), ("veredito-<x>", value) for a verdict
    on the commit before it, or ("veredito-<x>", value, text). Returns its head and leaves HEAD where it was."""
    base = lab.head(repo)
    for step in steps:
        if step[0] == "code":
            lab.commit(repo, step[1])
        else:
            text = step[2] if len(step) > 2 else verdict(lab.head(repo), step[1])
            lab.commit(repo, {"docs/reviews/%s.md" % step[0]: text}, "docs(review): " + step[0])
    head = lab.head(repo)
    lab.git(["checkout", "-q", "--detach", base], cwd=repo)
    return head


def merge_commit(lab, repo, *heads):
    """Merge commit of the heads into HEAD of repo, as gh pr merge --merge would do."""
    lab.git(["merge", "-q", "--no-ff", "--no-edit"] + list(heads), cwd=repo)
    return lab.head(repo)


def reviewed_pr(lab, repo, name):
    return pr_branch(lab, repo, [("code", {name + ".txt": name + "\n"}), ("veredito-" + name, "APROVADO")])


def review_tag(lab, repo, env, sha, has=None, main=None, remote_tags=None):
    """Tag sha with a green CI and main of GitHub at main (sha when not given); blocks when has is given."""
    lab.spec(runs=green(sha), branches={"main": main or sha}, commits={"main": main or sha},
             remote_tags=remote_tags or {})
    return expect(lab, "git tag v9.2.0.1 " + sha, cwd=repo, env=env, block=has is not None, has=has)


def review_merge(lab, repo, env, head, main, has=None, command="gh pr merge 5 --merge"):
    pr_spec(lab, [{"name": "Fedora", "bucket": "pass"}], head=head, branches={"main": main})  # the PR's own CI run
    return expect(lab, command, cwd=repo, env=env, block=has is not None, has=has)


def confere(lab, repo, env, sha):
    lab.spec(gh_fail=True)
    log = os.path.join(LAB_DIR, "calls.log")
    if os.path.exists(log):
        os.remove(log)
    proc = subprocess.run([sys.executable, "-I", SELF, "--confere-revisao", sha], cwd=repo, env=env,
                          capture_output=True, timeout=180)
    assert proc.returncode == 0, "rc %d: %r" % (proc.returncode, proc.stderr[:300])
    assert lab.calls() == 0, "o modo de leitura chamou o gh"
    return proc.stdout.decode("utf-8", "replace")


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
    expect(lab, 'git tag -a v9.0.0.1 -m "versao 9"', block=False, calls=2)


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
    expect(lab, "git tag v9.0.0.1 HEAD~1", cwd=repo, block=False, calls=2)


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
    expect(lab, "git push origin v9", cwd=repo, block=False, calls=2)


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


@control("publicar rascunho de release (--draft=false, =0, =f, =FALSE) confere")
def _release_publish_draft(lab):
    lab.spec(runs=running(lab.fw_head))
    # gh reads a bool flag with Go's strconv.ParseBool (spf13/pflag bool.go): 0, f, F, false, False and
    # FALSE all mean false, so each one publishes the draft.
    for value in ("false", "0", "f", "FALSE"):
        expect(lab, "gh release edit v9.0.0.1 --draft=" + value, has="rodando")


# --- merges ----------------------------------------------------------------

@control("merge com check falho bloqueia e nomeia o check, tambem com --disable-auto=false")
def _merge_failed(lab):
    pr_spec(lab, [{"name": "Fedora", "bucket": "pass"}, {"name": "Windows", "bucket": "fail"}])
    expect(lab, "gh pr merge 5 --merge", has="Windows")
    # --disable-auto=false (or =0, =f) leaves auto-merge alone and merges: it is no read-only form.
    for value in ("false", "0", "f"):
        expect(lab, "gh pr merge 5 --merge --disable-auto=" + value, has="Windows")


@control("merge com check pendente ou cancelado bloqueia")
def _merge_pending(lab):
    for bucket in ("pending", "cancel"):
        pr_spec(lab, [{"name": "Fedora", "bucket": bucket}])
        expect(lab, "gh pr merge 5 --merge", has="Fedora")


@control("merge sem check nenhum bloqueia (contou zero), em lista vazia ou na frase do gh")
def _merge_zero(lab):
    pr_spec(lab, [])
    expect(lab, "gh pr merge 5 --merge", has="contou zero")
    pr_spec(lab, None)
    expect(lab, "gh pr merge 5 --merge", has="contou zero")


@control("merge com execucao do commit de cabeca ainda rodando bloqueia")
def _merge_running(lab):
    pr_spec(lab, [{"name": "Fedora", "bucket": "pass"}],
            runs=[run_rec(lab.fw_head, event="pull_request", branch="w9c-x", status="in_progress")])
    expect(lab, "gh pr merge 5 --merge", has="rodando")


@control("disparo manual verde nao substitui o CI do PR no merge nem o do main na etiqueta")
def _merge_dispatch(lab):
    # A partial workflow_dispatch of ci.yml ends green with almost every job skipped.
    pr_spec(lab, [{"name": "gitleaks", "bucket": "pass"}, {"name": "Fedora", "bucket": "skipping"}],
            runs=[run_rec(lab.fw_head, event="workflow_dispatch", branch="w9c-x")])
    expect(lab, "gh pr merge 5 --merge", has="pull_request")
    lab.spec(runs=[run_rec(lab.fw_head, event="workflow_dispatch")], branches={"main": lab.fw_head},
             commits={"main": lab.fw_head})
    expect(lab, "git tag v9.1.0.7 " + lab.fw_head, has="contou zero")


@control("merge com todo check aprovado ou pulado passa")
def _merge_green(lab):
    pr_spec(lab, [{"name": "Fedora", "bucket": "pass"}, {"name": "Debug", "bucket": "skipping"}])
    expect(lab, "CLAUDE_PUBLISH_OK=1 gh pr merge 5 --repo petrinhu/GlintFx --merge --match-head-commit " + lab.fw_head,
           block=False, calls=4)


@control("--match-head-commit diferente do commit de cabeca bloqueia")
def _merge_match(lab):
    pr_spec(lab, [{"name": "Fedora", "bucket": "pass"}])
    expect(lab, "gh pr merge 5 --merge --match-head-commit " + "b" * 40, has="match-head-commit")


@control("merge por URL e pelo ramo atual conferem o framework")
def _merge_forms(lab):
    pr_spec(lab, [{"name": "Windows", "bucket": "fail"}])
    expect(lab, "gh pr merge https://github.com/petrinhu/GlintFx/pull/5 --merge", has="Windows")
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

# --- review: the green check also needs a finished verdict in the released commit (GL-50, 27/12) -----

@control("commit com CI verde e sem veredito bloqueia etiqueta e merge")
def _review_missing(lab):
    repo, env = review_clone(lab, without_verdict=True)
    sha = lab.commit(repo, {"x.txt": "sem revisao\n"}, "feat: sem revisao")
    lab.spec(runs=green(sha), branches={"main": sha}, commits={"main": sha})
    expect(lab, "git tag v9.1.0.1 " + sha, cwd=repo, env=env, has="veredito")
    pr_spec(lab, [{"name": "Fedora", "bucket": "pass"}], head=sha, runs=green(sha))
    expect(lab, "gh pr merge 5 --merge", cwd=repo, env=env, has="veredito")


@control("veredito que nao diz APROVADO bloqueia, mesmo com o CI verde")
def _review_changes(lab):
    repo, env = review_clone(lab)
    main = lab.head(repo)
    head = pr_branch(lab, repo, [("code", {"x.txt": "x\n"}), ("veredito-a", "REPROVADO")])
    merged = merge_commit(lab, repo, head)
    review_tag(lab, repo, env, merged, has="REPROVADO")
    review_merge(lab, repo, env, head, main, has="REPROVADO")


@control("codigo depois da revisao bloqueia; o merge revisado passa")
def _review_after_change(lab):
    repo, env = review_clone(lab)
    good = merge_commit(lab, repo, pr_branch(lab, repo, [("code", {"x.txt": "x\n"}), ("veredito-a", "APROVADO")]))
    review_tag(lab, repo, env, good)
    late = pr_branch(lab, repo, [("code", {"y.txt": "y\n"}), ("veredito-b", "APROVADO"),
                                 ("code", {"z.txt": "depois\n"})])
    review_merge(lab, repo, env, late, good, has="mudou depois da revisão")
    review_tag(lab, repo, env, merge_commit(lab, repo, late), has="mudou depois da revisão")


@control("veredito que cita commit que nao existe bloqueia (fantasma)")
def _review_unknown(lab):
    repo, env = review_clone(lab)
    main = lab.head(repo)
    lab.commit(repo, {"x.txt": "x\n"})
    head = lab.commit(repo, {REVIEW_PATH: verdict("9" * 40)}, "docs(review): fantasma")
    review_merge(lab, repo, env, head, main, has="fantasma")


@control("veredito fora de docs/reviews nao conta")
def _review_outside(lab):
    repo, env = review_clone(lab, without_verdict=True)
    base = lab.head(repo)
    sha = lab.commit(repo, {"docs/veredito-fora.md": verdict(base)}, "docs: fora")
    lab.spec(runs=green(sha), branches={"main": sha}, commits={"main": sha})
    expect(lab, "git tag v9.1.0.6 " + sha, cwd=repo, env=env, has="veredito")


@control("commit de cabeca fora do clone local bloqueia o merge")
def _review_not_local(lab):
    pr_spec(lab, [{"name": "Fedora", "bucket": "pass"}], head="c" * 40, runs=green("c" * 40))
    expect(lab, "gh pr merge 5 --merge", has="clone local")


@control("aviso no bus com o main sem veredito bloqueia, mesmo com CI verde")
def _review_bus(lab):
    repo, env = review_clone(lab, without_verdict=True)
    sha = lab.commit(repo, {"x.txt": "sem revisao\n"}, "feat: bus")
    lab.spec(runs=green(sha), branches={"main": sha}, commits={"main": sha})
    draft = bus_draft(lab, "Pronto.")
    try:
        expect(lab, bus_commit(lab), env=env, has="veredito")
    finally:
        os.remove(draft)


# --- review of the change being released (GL-50, second amendment of 27/12) ------------------------

def two_lines(first, second):
    return "Veredito: APROVADO\nCommit revisado: %s\n\nCommit revisado: %s\n" % (first, second)


def one_pr(lab, steps):
    repo, env = review_clone(lab)
    return repo, env, lab.head(repo), pr_branch(lab, repo, steps)


@control("T1: veredito antigo no main nao conta; o veredito novo da mudanca libera o merge")
def _t1(lab):
    repo, env = review_clone(lab)
    main = merge_commit(lab, repo, reviewed_pr(lab, repo, "velho"))
    review_merge(lab, repo, env, reviewed_pr(lab, repo, "novo"), main)


@control("T2: PR com codigo e sem veredito novo bloqueia, apesar do veredito antigo")
def _t2(lab):
    repo, env, main, head = one_pr(lab, [("code", {"x.txt": "x\n"})])
    review_merge(lab, repo, env, head, main, has="falta o veredito desta mudança")


@control("T3: codigo depois do commit revisado bloqueia o merge")
def _t3(lab):
    repo, env, main, head = one_pr(lab, [("code", {"x.txt": "x\n"}), ("veredito-a", "APROVADO"),
                                         ("code", {"y.txt": "y\n"})])
    review_merge(lab, repo, env, head, main, has="mudou depois da revisão")


@control("T4: rodada 1 reprovada e rodada 2 aprovada cobrindo a cabeca passa")
def _t4(lab):
    repo, env, main, head = one_pr(lab, [("code", {"x.txt": "x\n"}), ("veredito-r1", "REPROVADO"),
                                         ("code", {"x.txt": "conserto\n"}), ("veredito-r2", "APROVADO")])
    review_merge(lab, repo, env, head, main)
    review_tag(lab, repo, env, merge_commit(lab, repo, head))


@control("T5: veredito atual REPROVADO bloqueia, mesmo ao lado de um APROVADO")
def _t5(lab):
    repo, env, main, head = one_pr(lab, [("code", {"x.txt": "x\n"}), ("veredito-a", "APROVADO"),
                                         ("veredito-b", "REPROVADO")])
    reviewed = lab.git(["rev-parse", head + "~2"], cwd=repo)
    lab.git(["checkout", "-q", "--detach", head], cwd=repo)
    head = lab.commit(repo, {"docs/reviews/veredito-b.md": verdict(reviewed, "REPROVADO")})
    review_merge(lab, repo, env, head, main, has="REPROVADO")


@control("T6: duas linhas Commit revisado iguais passam, no merge e na etiqueta")
def _t6(lab):
    repo, env = review_clone(lab)
    main = lab.head(repo)
    code = lab.commit(repo, {"x.txt": "x\n"})
    head = lab.commit(repo, {REVIEW_PATH: two_lines(code, code)})
    lab.git(["checkout", "-q", "--detach", main], cwd=repo)
    review_merge(lab, repo, env, head, main)
    review_tag(lab, repo, env, merge_commit(lab, repo, head))


@control("T7: duas linhas Commit revisado diferentes bloqueiam, citando o arquivo")
def _t7(lab):
    repo, env = review_clone(lab)
    main = lab.head(repo)
    code = lab.commit(repo, {"x.txt": "x\n"})
    head = lab.commit(repo, {REVIEW_PATH: two_lines(code, main)})
    review_merge(lab, repo, env, head, main, has=REVIEW_PATH)


@control("T8: duas linhas Veredito bloqueiam")
def _t8(lab):
    for second in ("APROVADO", "REPROVADO com ressalva"):
        repo, env = review_clone(lab)
        main = lab.head(repo)
        code = lab.commit(repo, {"x.txt": "x\n"})
        head = lab.commit(repo, {REVIEW_PATH: verdict(code) + "Veredito: %s\n" % second})
        review_merge(lab, repo, env, head, main, has="Veredito")


@control("T10: main do GitHub fora do clone local bloqueia o merge")
def _t10(lab):
    repo, env, _, head = one_pr(lab, [("code", {"x.txt": "x\n"}), ("veredito-a", "APROVADO")])
    review_merge(lab, repo, env, head, "d" * 40, has="git fetch")


@control("T11: o julgamento usa o main do GitHub, nao o origin/main local atrasado")
def _t11(lab):
    repo, env = review_clone(lab)
    main = lab.commit(repo, {"ja-no-main.txt": "x\n"})
    head = pr_branch(lab, repo, [("code", {"docs/reviews/auditoria.md": "registro\n"})])
    review_merge(lab, repo, env, head, main)


@control("T12: main avancou sem conflito: merge e etiqueta no merge passam")
def _t12(lab):
    repo, env = review_clone(lab)
    base = lab.head(repo)
    head = reviewed_pr(lab, repo, "meu")
    main = merge_commit(lab, repo, reviewed_pr(lab, repo, "outro"))
    assert main != base
    review_merge(lab, repo, env, head, main)
    review_tag(lab, repo, env, merge_commit(lab, repo, head))


@control("T13: conflito com o main bloqueia o merge")
def _t13(lab):
    repo, env = review_clone(lab)
    head = pr_branch(lab, repo, [("code", {"c.txt": "um\n"}), ("veredito-a", "APROVADO")])
    main = merge_commit(lab, repo, pr_branch(lab, repo, [("code", {"c.txt": "dois\n"}),
                                                         ("veredito-b", "APROVADO")]))
    review_merge(lab, repo, env, head, main, has="conflito")


@control("T14: merge com edicao a mao bloqueia a etiqueta")
def _t14(lab):
    repo, env = review_clone(lab)
    head = reviewed_pr(lab, repo, "meu")
    lab.git(["merge", "-q", "--no-ff", "--no-commit", head], cwd=repo)
    lab.write(repo, {"mao.txt": "escrito no merge\n"})
    lab.git(["add", "--", "mao.txt"], cwd=repo)
    lab.git(["commit", "-q", "--no-edit"], cwd=repo)
    review_tag(lab, repo, env, lab.head(repo), has="feita à mão")


def hand_resolved_merge(lab, repo):
    """Two reviewed PRs on the same file; the second enters by a merge whose conflict was resolved by hand."""
    one = pr_branch(lab, repo, [("code", {"c.txt": "um\n"}), ("veredito-a", "APROVADO")])
    two = pr_branch(lab, repo, [("code", {"c.txt": "dois\n"}), ("veredito-b", "APROVADO")])
    merge_commit(lab, repo, one)
    proc = subprocess.run(["git", "merge", "-q", "--no-ff", "--no-commit", two], cwd=repo, env=lab.env,
                          capture_output=True, timeout=120)
    assert proc.returncode != 0, "o merge deveria dar conflito"
    lab.write(repo, {"c.txt": "mao\n"})
    lab.git(["add", "--", "c.txt"], cwd=repo)
    lab.git(["commit", "-q", "--no-edit"], cwd=repo)
    return lab.head(repo)


@control("configuracao e atributos locais nao fazem um merge a mao parecer mecanico")
def _local_merge_settings(lab):
    driver = "printf 'mao\\n' > %A"
    for setting in ("info", "attributesFile", "default"):
        repo, env = review_clone(lab)
        sha = hand_resolved_merge(lab, repo)
        review_tag(lab, repo, env, sha, has="feita à mão")
        lab.git(["config", "merge.evil.driver", driver], cwd=repo)
        if setting == "info":
            lab.write(repo, {".git/info/attributes": "c.txt merge=evil\n"})
        elif setting == "attributesFile":
            lab.write(repo, {".git/evil-attributes": "c.txt merge=evil\n"})
            lab.git(["config", "core.attributesFile", os.path.join(repo, ".git", "evil-attributes")], cwd=repo)
        else:
            lab.git(["config", "merge.default", "evil"], cwd=repo)
        review_tag(lab, repo, env, sha, has="feita à mão")


@control("configuracao local de diff nao esconde a mudanca de um submodulo")
def _local_diff_settings(lab):
    repo, env = review_clone(lab)
    lab.git(["update-index", "--add", "--cacheinfo", "160000," + lab.fw_code + ",sub"], cwd=repo)
    lab.git(["commit", "-q", "-m", "gitlink"], cwd=repo)
    lab.git(["config", "diff.ignoreSubmodules", "all"], cwd=repo)
    review_tag(lab, repo, env, lab.head(repo), has="falta o veredito")


@control("T15: merge que nao e --merge bloqueia sem consultar o gh, no gh e no MCP")
def _t15(lab):
    lab.spec(gh_fail=True)
    for flags in ("--squash", "--rebase", "-s", "-r", "", "--merge=false", "--merge --squash"):
        expect(lab, "gh pr merge 5 " + flags, has="--merge", calls=0)
    for method in ("squash", "rebase"):
        expect(lab, tool=MCP_MERGE, tool_input={"owner": "petrinhu", "repo": "GlintFx", "pullNumber": 5,
                                                "merge_method": method}, has="merge", calls=0)


@control("T16: commit de um pai so, com codigo e sem veredito, bloqueia a etiqueta")
def _t16(lab):
    repo, env = review_clone(lab)
    review_tag(lab, repo, env, lab.commit(repo, {"x.txt": "direto\n"}), has="falta o veredito")


@control("T17: mudanca so de docs/reviews dispensa veredito, no merge e na etiqueta")
def _t17(lab):
    repo, env, main, head = one_pr(lab, [("code", {"docs/reviews/auditoria.md": "registro\n"})])
    review_merge(lab, repo, env, head, main)
    review_tag(lab, repo, env, merge_commit(lab, repo, head))


@control("T18: veredito REPROVADO antigo, fora da mudanca, nao conta contra")
def _t18(lab):
    repo, env = review_clone(lab)
    old = merge_commit(lab, repo, pr_branch(lab, repo, [("code", {"docs/reviews/veredito-velho.md":
                                                                  verdict(lab.fw_code, "REPROVADO")})]))
    review_tag(lab, repo, env, merge_commit(lab, repo, reviewed_pr(lab, repo, "novo")), main=None)
    assert old


@control("T19: a faixa desde a etiqueta anterior acusa o merge sem veredito")
def _t19(lab):
    repo, env = review_clone(lab)
    lab.git(["tag", "v9.0.0.1"], cwd=repo)
    bad = merge_commit(lab, repo, pr_branch(lab, repo, [("code", {"x.txt": "x\n"})]))
    last = merge_commit(lab, repo, reviewed_pr(lab, repo, "novo"))
    review_tag(lab, repo, env, last, has=bad[:10])
    lab.git(["tag", "v9.1.0.1", bad], cwd=repo)
    review_tag(lab, repo, env, last, remote_tags={"v9.1.0.1": {"sha": bad, "type": "commit"}})


@control("corte: um ramo com o nome do corte nao esvazia a faixa")
def _cut_shadowed(lab):
    repo, env = review_clone(lab)
    bad = lab.commit(repo, {"x.txt": "sem revisao\n"})
    # The real constant, with no override: a branch named as its short form must change nothing.
    real = {key: value for key, value in env.items() if key != "TRAVA_VERDE_CUT"}
    lab.git(["branch", "be935b88", bad], cwd=repo)
    review_tag(lab, repo, real, bad, has="corte")
    # A cut that resolves to anything but itself (here a branch shadowing a short name) blocks.
    short = lab.fw_code[:8]
    lab.git(["branch", short, bad], cwd=repo)
    review_tag(lab, repo, dict(env, TRAVA_VERDE_CUT=short), bad, has="corte")


@control("faixa: etiqueta local que o GitHub nao tem nesse commit nao encurta a faixa")
def _local_only_tag(lab):
    repo, env = review_clone(lab)
    bad = merge_commit(lab, repo, pr_branch(lab, repo, [("code", {"x.txt": "x\n"})]))
    last = merge_commit(lab, repo, reviewed_pr(lab, repo, "novo"))
    lab.git(["tag", "v9.9.9.9", bad], cwd=repo)
    review_tag(lab, repo, env, last, has=bad[:10])
    review_tag(lab, repo, env, last, has=bad[:10], remote_tags={"v9.9.9.9": {"sha": last, "type": "commit"}})


@control("git replace e grafts locais nao mudam o que a trava julga")
def _local_rewrite(lab):
    repo, env = review_clone(lab)
    bad = lab.commit(repo, {"x.txt": "sem revisao\n"})
    # A replace ref that shows the unreviewed commit as the record-only commit of the base.
    lab.git(["replace", bad, lab.fw_head], cwd=repo)
    review_tag(lab, repo, env, bad, has="falta o veredito")
    lab.git(["replace", "-d", bad], cwd=repo)
    # A graft that makes the unreviewed commit a parent of the cut would empty the range.
    lab.write(repo, {".git/info/grafts": "%s %s\n" % (lab.fw_code, bad)})
    review_tag(lab, repo, env, bad, has="falta o veredito")


@control("T20: commits anteriores ao corte nao sao julgados")
def _t20(lab):
    repo, env = review_clone(lab)
    cut = lab.commit(repo, {"x.txt": "antes do corte\n"})
    last = merge_commit(lab, repo, reviewed_pr(lab, repo, "novo"))
    review_tag(lab, repo, env, last, has="falta o veredito")
    review_tag(lab, repo, dict(env, TRAVA_VERDE_CUT=cut), last)


@control("T21: faixa acima do teto bloqueia")
def _t21(lab):
    repo, env = review_clone(lab)
    for name in ("um", "dois", "tres"):
        last = merge_commit(lab, repo, reviewed_pr(lab, repo, name))
    review_tag(lab, repo, dict(env, TRAVA_VERDE_RANGE_MAX="2"), last, has="teto")


@control("T22: main nao liberavel nao impede o merge do PR de conserto")
def _t22(lab):
    repo, env = review_clone(lab)
    main = merge_commit(lab, repo, pr_branch(lab, repo, [("code", {"x.txt": "x\n"})]))
    review_tag(lab, repo, env, main, has="falta o veredito")
    review_merge(lab, repo, env, reviewed_pr(lab, repo, "conserto"), main)


@control("T23: merge de tres pais bloqueia")
def _t23(lab):
    repo, env = review_clone(lab)
    one, two = reviewed_pr(lab, repo, "um"), reviewed_pr(lab, repo, "dois")
    lab.commit(repo, {"base.txt": "x\n"})
    review_tag(lab, repo, dict(env, TRAVA_VERDE_CUT=lab.head(repo)), merge_commit(lab, repo, one, two),
               has="pais")


@control("T24: --confere-revisao imprime o julgamento, sem bloquear e sem chamar o gh")
def _t24(lab):
    repo, env = review_clone(lab)
    good = reviewed_pr(lab, repo, "bom")
    bad = pr_branch(lab, repo, [("code", {"x.txt": "x\n"})])
    assert "REVISÃO TERMINADA" in confere(lab, repo, env, good)
    assert "REVISÃO NÃO TERMINADA" in confere(lab, repo, env, bad)
    assert "REVISÃO TERMINADA" in confere(lab, repo, env, lab.fw_head)


@control("T25: aviso no bus com o main avancado: passa com CI verde, bloqueia com CI rodando")
def _t25(lab):
    repo, env = review_clone(lab)
    head = reviewed_pr(lab, repo, "meu")
    merge_commit(lab, repo, reviewed_pr(lab, repo, "outro"))
    main = merge_commit(lab, repo, head)
    draft = bus_draft(lab, "Pronto.")
    try:
        lab.spec(runs=green(main), branches={"main": main})
        expect(lab, bus_commit(lab), env=env, block=False)
        lab.spec(runs=running(main), branches={"main": main})
        expect(lab, bus_commit(lab), env=env, has="rodando")
    finally:
        os.remove(draft)


@control("etiqueta em commit verde que nao esta no main do GitHub bloqueia")
def _tag_off_main(lab):
    repo, env = review_clone(lab)
    main = lab.head(repo)
    review_tag(lab, repo, env, reviewed_pr(lab, repo, "fora"), main=main, has="não está no main")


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


@control("entrada do hook que nao e JSON bloqueia (falha fechada), sem chamar o gh")
def _bad_input(lab):
    lab.spec(gh_fail=True)
    rc, _, err = lab.run(raw_input=b"<<nao e json>>")
    assert rc == 2 and "conferir" in err, "rc %d: %r" % (rc, err[:300])
    assert lab.calls() == 0, "o gh foi chamado com entrada invalida"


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
        print("selftest: %d de %d controles falharam (laboratorio mantido em %s)" % (len(failures), len(CONTROLS),
                                                                                    LAB_DIR))
        return 1
    remove_tree(LAB_DIR)
    print("selftest: %d controles OK" % len(CONTROLS))
    return 0


if __name__ == "__main__":
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(encoding="utf-8", errors="replace")
    if len(sys.argv) >= 2 and sys.argv[1] == "--selftest":
        sys.exit(selftest())
    sys.exit(main(sys.argv[1:]))
