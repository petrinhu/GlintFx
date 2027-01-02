#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_header_doc_refs.py - HEADER-DOC-PATHS: the comments of the installed headers (include/) may
# cite only what exists in the repository (rule A) and only what the consumer receives (rule B).
#
# Universe: `git ls-files` of the root, never the file system. A file ignored by git (a build*/
# folder, a .gitignore entry) does not exist for this gate, so a dead citation to it is caught.
#
# What is read: every comment, "//" or "/* */", at the start of a line or after code, with or without
# a "*" on the body lines. The text of a string or character literal is not a comment.
#
# Modes:
#   --check <raiz>   reads include/ of the tracked tree under <raiz>; exits 1 on any failure.
#   --selftest       builds temporary git repositories and checks each fixture's exit code and text.
#
# Rule A (dead citation): a path cited in a header must exist as a tracked file or directory. A bare
# name (CONTRACT.md) exists only as a root file. A citation split across two comment lines (joined
# with the rule below) is checked as one token, and reported at the line where it starts. A split
# after a dot is glued only when the word before it looks like a file stem and the next line starts
# with an extension (CONTRACT. / md), so a sentence that ends in a dot keeps its citation.
# Rule A, links into this repository: the only form is OWN_REPO/blob/main/<path>[#anchor]; <path> is
# one of CONSUMER_DOCS and is tracked; the anchor is the GitHub slug of a title of that document.
# wiki/, tree/, another branch or tag and the repository root fail.
# Rule B (not received by the consumer): the installed headers may cite only what the package
# installs (include/..., and the root files of PUBLIC_ROOT), a link of rule A and an external URL.
# docs/ (its root included), README.md, CHANGELOG.md, PACKAGING.md, the law file, src/, tests/,
# tools/, cmake/, examples/, TODO.md and the bare names of INTERNAL_BARE_NAMES are internal.
# The template of a generated installed header (cmake/version_macros.hpp.in) is read as a header.
# A path of the machine that wrote the comment (/var/tmp/, /tmp/, /home/, /root/, .trabalho/) is
# never a citation the consumer can follow: it is dead by shape (rule A, fixtures A-4, A-6, A-7).
# Each failing citation is also counted by its class, decided by its shape and never by the verdict:
# docs, src, tests, todo, manual-solto, absoluto, outro. The summary line always prints the seven
# counts and the sum of the ceilings, green or red.
# Decision identifiers (D-WP1-NNNN, GL-NN, L-NN, finding ids) are not paths and are never checked.
#
# Debt already in the tree (rule B only): tests/header_doc_refs_exceptions.txt, one line per file,
# "file | ceiling | TODO.md item". The number of internal citations of the file must EQUAL the
# ceiling: more fails (a new citation), fewer fails until the line goes down, and zero removes the
# line. A line whose item is closed or absent in TODO.md fails. A rule A failure is never excepted.
# Declared limit: the gate reads no history, so a change that raises a ceiling together with the
# citation passes it; the review of that file is what refuses it.
# Declared limit: a path glued after a slash (CI/tools/preci.sh, as in a URL of another host) is not
# read, and neither is a rule label (R11) left with no path beside it.
#
# Floor (GL-40): zero headers or zero comment blocks swept fails, and so does a missing exceptions
# file, or a missing TODO.md while there are exception lines, with the reader named.

import os
import re
import subprocess
import sys
import tempfile
from collections import Counter

from selftest_scratch import remove_scratch

# The root files the package installs: glintfx_install_license_files() in cmake/GlintfxInstall.cmake.
PUBLIC_ROOT = frozenset({"LICENSE", "STEAMWORKS-EXCEPTION.md"})
# Internal documents that a comment can name with no path and no extension.
INTERNAL_BARE_NAMES = ("README", "ESCOPO", "GODS_LAWS")
# The closed list of documents written for the consumer, the only targets of a link from a header.
CONSUMER_DOCS = frozenset({
    "docs/api-conventions.md",
    "docs/draw2d-portability-matrix.md",
    "docs/gl-loop-portability-matrix.md",
    "docs/node-view-and-matching.md",
    "docs/window-portability-matrix.md",
})
EXCEPTIONS_FILE = "tests/header_doc_refs_exceptions.txt"
TODO_FILE = "TODO.md"
# A Windows console is cp1252 by default and has no slot for the status marks of the TODO.md fixtures
# nor for whatever a header cites: force UTF-8 on both streams, as check_test_parity.py does.
for _stream in (sys.stdout, sys.stderr):
    if hasattr(_stream, "reconfigure"):
        _stream.reconfigure(encoding="utf-8", errors="backslashreplace")
HEADER_SUFFIXES = (".h", ".hpp", ".inl")
# The template of a generated installed header is read like a header: the consumer receives the
# comments of the generated file, and they are written here. The gate reads the template from git.
GENERATED_TEMPLATES = ("cmake/version_macros.hpp.in",)
# Installed headers that CMake writes with no template tracked in git: declared in the output, never
# opened, so the gate never claims to have read them (GL-40: an absence is named, not skipped).
GENERATED_OUT_OF_SCOPE = ("export.hpp",)

# A path that starts with a repository folder, a bare *.md name, or a path of the machine that wrote
# the comment (/var/tmp, /tmp, /home, /root, .trabalho/): the last kind is never a citation the
# consumer can follow, so it is dead or internal by shape. The lookbehind keeps a token glued to a
# word, a slash, a dot or a dash (a URL host, a longer path) from matching.
TOKEN = re.compile(
    r"(?<![\w./-])("
    r"(?:docs|src|tests|tools|cmake|include|examples)/[\w./-]*\w"
    r"|docs/"
    r"|\w[\w-]*\.md"
    r"|(?:/var/tmp|/tmp|/home|/root)/[\w./-]*\w"
    r"|\.trabalho/[\w./-]*\w"
    r"|(?:" + "|".join(INTERNAL_BARE_NAMES) + r")(?![\w-])"
    r")"
)
# A link into this repository, in any form, with or without the scheme; DOC_LINK is the only
# accepted one. With no scheme the host must not be glued to a longer path or address.
OWN_URL = re.compile(
    r"(?:https?://(?:www\.)?|(?<![\w./@-])(?:www\.)?)"
    r"(?:github\.com|raw\.githubusercontent\.com)/petrinhu/glintfx(?![\w-])[^\s<>()\[\]\"'`]*",
    re.IGNORECASE,
)
DOC_LINK = re.compile(r"https://github\.com/petrinhu/GlintFx/blob/main/(?P<path>[^#?]+)(?:#(?P<anchor>.+))?")
HEADING = re.compile(r"^#{1,6}\s+(.*?)\s*#*\s*$")
CODE_FENCE = re.compile(r"^\s*(```|~~~)")
MARKDOWN_LINK = re.compile(r"\[([^\]]*)\]\([^)]*\)")
CEILING = re.compile(r"[1-9][0-9]*")
# The seven classes of the count (section 1, item 8 of the order): decided by the SHAPE of a
# citation, never by the verdict. Only citations that fail (dead or internal) are counted.
CLASSES = ("docs", "src", "tests", "todo", "manual-solto", "absoluto", "outro")
TRAILING_PUNCT = ".,;:)`!?'\""
# The C++ lexemes that decide where a comment is: the comments themselves, and what can hold a "//",
# a "/*" or a quote without being one (raw string, string, number with digit separators, word,
# character literal). Order matters: a raw string prefix is also a word.
LEXEME = re.compile(
    r"(?P<comment>//(?:\\\r?\n|[^\n])*|/\*(?s:.*?)(?:\*/|\Z))"
    r'|(?:u8|[uUL])?R"(?P<delim>[^\s()\\"]{0,16})\((?s:.*?)\)(?P=delim)"'
    r'|"(?:\\(?s:.)|[^"\\\n])*"'
    r"|\.?\d(?:[eEpP][+-]|'?[\w.])*"
    r"|[A-Za-z_]\w*"
    r"|'(?:\\.|[^'\\\n])+'"
)
# What opens a comment line: "//", "/*" or the "*" of a block body. A body line may have none.
MARKER = re.compile(r"\s*(?://|/\*+|\*+(?!/))\s?")
CLOSING = "*/"


EXTENSION_START = re.compile(r"(?:md|cpp|hpp|h|inl|py|sh|cmake|txt|yml)\b")
FILE_STEM_ENDING_DOT = re.compile(r"\S*[_\-/A-Z]\S*\.$")


def joins_after_dot(text, line):
    """A line that ends in a dot glues onto the next line only when the word is a file-name stem
    ("CONTRACT.", "log_field_test.", "docs/x-v1.") and the next line starts with an extension.
    A sentence that ends in a dot ("forbids.") is not a split name, so it keeps its space."""
    return bool(FILE_STEM_ENDING_DOT.search(text)) and bool(EXTENSION_START.match(line))


def join_block(block):
    """Joins the comment lines of one block into one text; returns (text, [(offset, lineno)])."""
    text = ""
    offsets = []
    for lineno, line in block:
        glued = text[-1:] in "/-_" and line[:1].isalnum()
        if text and not (glued or joins_after_dot(text, line)):
            text += " "
        offsets.append((len(text), lineno))
        text += line
    return text, offsets


def line_of(offsets, position):
    """The line where the token that starts at `position` begins."""
    lineno = offsets[0][1]
    for offset, number in offsets:
        if offset <= position:
            lineno = number
    return lineno


def comment_lines(source):
    """Every comment line of a C++ source, wherever it starts: (lineno, words, follows_code)."""
    for match in LEXEME.finditer(source):
        comment = match.group("comment")
        if comment is None:
            continue
        start = match.start()
        lineno = source.count("\n", 0, start) + 1
        before = source[source.rfind("\n", 0, start) + 1:start]
        if comment.startswith("/*"):
            comment = comment.removesuffix(CLOSING)
        for index, line in enumerate(comment.split("\n")):
            marker = MARKER.match(line)
            words = line[marker.end():] if marker else line.lstrip()
            yield lineno + index, words.rstrip(), index == 0 and bool(before.strip())


def blocks_of(lines):
    """The comment blocks of one file: comments on consecutive lines, as (lineno, words). A comment
    that follows code starts a block of its own, so two trailing comments never glue into a path."""
    blocks = []
    for lineno, words, follows_code in comment_lines("\n".join(lines)):
        if blocks and not follows_code and lineno - blocks[-1][-1][0] <= 1:
            blocks[-1].append((lineno, words))
        else:
            blocks.append([(lineno, words)])
    return blocks


def citations_of(block):
    """Every citation in one block: (lineno, token)."""
    text, offsets = join_block(block)
    found = [
        (line_of(offsets, match.start()), match.group(0).rstrip(TRAILING_PUNCT))
        for match in OWN_URL.finditer(text)
    ]
    for match in TOKEN.finditer(text):
        token = match.group(1).rstrip(TRAILING_PUNCT)
        found.append((line_of(offsets, match.start()), token))
    return found


def tracked_paths(root):
    """The universe: what git tracks under `root`. Exits when there is no git or no file."""
    completed = subprocess.run(
        ["git", "-C", root, "ls-files", "-z"], capture_output=True, check=False
    )
    if completed.returncode != 0:
        raise SystemExit(f"header_doc_refs: '{root}' nao e um repositorio git; o universo e o git")
    paths = [item for item in completed.stdout.decode("utf-8").split("\0") if item]
    if not paths:
        raise SystemExit("header_doc_refs: git ls-files devolveu lista vazia; o portao nao le nada")
    return paths


def existing_names(paths):
    """Tracked files and every folder above them: what a citation may point to."""
    names = set(paths)
    for path in paths:
        parts = path.split("/")
        for count in range(1, len(parts)):
            names.add("/".join(parts[:count]))
    return names


def is_internal(token):
    """True when the consumer does not receive what `token` names (rule B)."""
    return token not in PUBLIC_ROOT and not token.startswith("include/")


def class_of(token):
    """The class of a citation by its shape. Never by the verdict."""
    if token.startswith(("/", ".trabalho/")):
        return "absoluto"
    if token == TODO_FILE:
        return "todo"
    if token.startswith("src/"):
        return "src"
    if token.startswith(("tests/", "tools/")):
        return "tests"
    if token.startswith("docs/"):
        return "docs"
    if "/" not in token and token.endswith(".md") and token not in PUBLIC_ROOT:
        return "manual-solto"
    return "outro"


def classify(token, names):
    """'A' for a dead citation, 'B' for an internal one, '' for an accepted one."""
    if token in INTERNAL_BARE_NAMES:
        return "B"
    if token not in names and token.rstrip("/") not in names:
        return "A"
    if is_internal(token):
        return "B"
    return ""


def slugs_of(lines):
    """The anchors GitHub gives to the titles of a document; a code fence holds no title."""
    slugs, seen, fence = set(), {}, None
    for line in lines:
        mark = CODE_FENCE.match(line)
        if mark:
            if fence is None:
                fence = mark.group(1)
            elif mark.group(1) == fence:
                fence = None
            continue
        heading = None if fence else HEADING.match(line)
        if heading is None:
            continue
        title = MARKDOWN_LINK.sub(r"\1", heading.group(1))
        slug = re.sub(r"[^\w\- ]", "", title.lower()).replace(" ", "-")
        count = seen.get(slug, 0)
        seen[slug] = count + 1
        slugs.add(f"{slug}-{count}" if count else slug)
    return slugs


def link_problem(root, url, names):
    """'' for a good link into this repository, else why it is dead (rule A)."""
    match = DOC_LINK.fullmatch(url)
    if match is None:
        return "forma recusada: só https://github.com/petrinhu/GlintFx/blob/main/<documento>"
    path, anchor = match.group("path"), match.group("anchor")
    if path not in CONSUMER_DOCS:
        return "documento fora da lista fechada do consumidor"
    if path not in names:
        return "o documento não existe no repositório"
    if anchor is not None and anchor not in slugs_of(read_lines(root, path)):
        return "a âncora não casa título nenhum do documento"
    return ""


def read_lines(root, rel):
    """The lines of one tracked file, read from the working tree."""
    with open(os.path.join(root, rel), encoding="utf-8", errors="replace") as handle:
        return handle.read().split("\n")


def sweep(root, rels, names):
    """Reads the comments of `rels`: (blocks, citations as (rel, line, token, status, why))."""
    blocks_total = 0
    cited = []
    for rel in rels:
        for block in blocks_of(read_lines(root, rel)):
            blocks_total += 1
            for lineno, token in citations_of(block):
                if OWN_URL.match(token):
                    why = link_problem(root, token, names)
                    status = "A" if why else ""
                else:
                    status = classify(token, names)
                    why = "não existe no repositório" if status == "A" else "o consumidor não recebe"
                cited.append((rel, lineno, token, status, why))
    return blocks_total, cited


def parse_exceptions(text):
    """"file | ceiling | item" lines: ({file: (ceiling, item)}, failures)."""
    entries, failures = {}, []
    for raw in text.split("\n"):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        parts = [part.strip() for part in line.split("|")]
        if len(parts) != 3:
            failures.append(f"{EXCEPTIONS_FILE}: linha malformada (arquivo | teto | item): {line!r}")
        elif not CEILING.fullmatch(parts[1]):
            failures.append(f"{EXCEPTIONS_FILE}: teto inválido (inteiro maior que zero): {line!r}")
        elif parts[0] in entries:
            failures.append(f"{EXCEPTIONS_FILE}: arquivo repetido: {line!r}")
        else:
            entries[parts[0]] = (int(parts[1]), parts[2])
    return entries, failures


def load_exceptions(root, paths):
    """The tracked exceptions file; a missing one is a floor failure, never an empty list."""
    if EXCEPTIONS_FILE not in paths:
        return {}, [f"piso (GL-40): '{EXCEPTIONS_FILE}' não está rastreado no git; o portão não o leu"]
    return parse_exceptions("\n".join(read_lines(root, EXCEPTIONS_FILE)))


def load_todo_status(root, paths):
    """Status by item id of TODO.md, read with the parser of the parity gate."""
    if TODO_FILE not in paths:
        return {}, [f"piso (GL-40): '{TODO_FILE}' não está rastreado no git; o portão não o leu"]
    import check_test_parity

    return check_test_parity.parse_todo_status_text("\n".join(read_lines(root, TODO_FILE))), []


def ratchet_failures(entries, counts, todo_status):
    """Each exception line against the count of its file and the status of its item."""
    failures = []
    for path, (ceiling, item) in sorted(entries.items()):
        found = counts.get(path, 0)
        entry = todo_status.get(item)
        where = f"{EXCEPTIONS_FILE}: {path}:"
        if entry is None:
            failures.append(f"{where} o item {item!r} não existe em TODO.md")
        elif entry["concluded"]:
            failures.append(f"{where} o item {item!r} está concluído em TODO.md; a exceção morreu")
        if found > ceiling:
            failures.append(f"{where} {found} citação(ões) interna(s), acima do teto {ceiling}; reescreva a nova")
        elif found == 0:
            failures.append(f"{where} zero citações, abaixo do teto {ceiling}; apague a linha")
        elif found < ceiling:
            failures.append(f"{where} {found} citação(ões), abaixo do teto {ceiling}; baixe a linha para {found}")
    return failures


def floor_failures(headers, templates, blocks_total):
    """GL-40: what the gate should have read and did not."""
    failures = []
    if not headers:
        failures.append("piso (GL-40): zero cabeçalhos varridos em include/; o portão não leu nada")
    for template in GENERATED_TEMPLATES:
        if template not in templates:
            failures.append(
                f"piso (GL-40): molde de cabeçalho gerado '{template}' não está rastreado no git; o portão não o leu"
            )
    if blocks_total == 0:
        failures.append("piso (GL-40): zero blocos de comentário lidos; o portão leu nada")
    return failures


def print_summary(headers, templates, dir_links, blocks_total, cited, counts, entries):
    """The counts, printed green or red (GL-40)."""
    dead = sum(1 for c in cited if c[3] == "A")
    internal = sum(1 for c in cited if c[3] == "B")
    excepted = sum(counts[path] for path, (ceiling, _) in entries.items() if 0 < counts[path] <= ceiling)
    per_class = {name: 0 for name in CLASSES}
    for _, _, token, status, _ in cited:
        if status:
            per_class[class_of(token)] += 1
    print(
        f"header_doc_refs: cabecalhos={len(headers)} blocos={blocks_total} citacoes={len(cited)} "
        f"mortas={dead} internas={internal} internas_por_excecao={excepted} "
        f"arquivos_com_excecao={len(entries)} soma_tetos={sum(c for c, _ in entries.values())} "
        f"aceitas={len(cited) - dead - internal} "
        + " ".join(f"{name}={per_class[name]}" for name in CLASSES)
    )
    if dir_links:
        print(f"header_doc_refs: {len(dir_links)} vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)")
    print(
        f"header_doc_refs: moldes lidos={len(templates)} ({', '.join(templates) or 'nenhum'}); "
        f"gerados fora da varredura, sem molde rastreado: {', '.join(GENERATED_OUT_OF_SCOPE)}"
    )


def check_root(root):
    paths = tracked_paths(root)
    names = existing_names(paths)
    # GATE-SYMLINK-ENUMERATION: a link to a DIRECTORY is not a header; it is counted and declared,
    # never opened. A link to a file stays in the scan and is read through the link.
    dir_links = [p for p in paths if os.path.islink(os.path.join(root, p)) and os.path.isdir(os.path.join(root, p))]
    headers = sorted(
        p for p in paths
        if p.startswith("include/") and p.endswith(HEADER_SUFFIXES) and p not in dir_links
    )
    templates = [t for t in GENERATED_TEMPLATES if t in paths]
    blocks_total, cited = sweep(root, headers + templates, names)
    counts = Counter(rel for rel, _, _, status, _ in cited if status == "B")
    entries, failures = load_exceptions(root, paths)
    todo_status = {}
    if entries:
        todo_status, todo_failures = load_todo_status(root, paths)
        failures += todo_failures
    print_summary(headers, templates, dir_links, blocks_total, cited, counts, entries)
    failures += floor_failures(headers, templates, blocks_total)
    failures += ratchet_failures(entries, counts, todo_status)
    for rel, lineno, token, status, why in cited:
        excepted = status == "B" and rel in entries and counts[rel] <= entries[rel][0]
        if status and not excepted:
            failures.append(f"{status}: {rel}:{lineno}: '{token}' - {why}")
    for failure in failures:
        print(failure)
    return 1 if failures else 0


# ---------------------------------------------------------------- selftest

def _todo_row(item, status):
    return f"| 1 | {item} | W9 | x | x | x | - | x | {status} | - |\n"


TODO_FIXTURE = _todo_row("PUBLIC-HEADER-CITES-DOCS", "⏳ Pendente") + _todo_row("ITEM-FECHADO", "✅ Concluído")
EXCEPTIONS_FIXTURE = "# SPDX-License-Identifier: AGPL-3.0-or-later\n# fatia C1\n"
# A consumer document with a punctuated title (its slug keeps three hyphens), a repeated title and
# a "heading" inside a code fence, which is not a heading.
CONSUMER_DOC_FIXTURE = (
    "# Conventions\n\n## R4: A missing `field` - never (undefined) behavior\n\n"
    "```\n## Fenced out\n```\n### Twice\n### Twice\n"
)
OWN_REPO = "https://github.com/petrinhu/GlintFx"
DOC_URL = OWN_REPO + "/blob/main/docs/api-conventions.md"

FIXTURE_BASE = {
    "GODS_LAWS.md": "# leis\n",
    "README.md": "# readme\n",
    "LICENSE": "license\n",
    "STEAMWORKS-EXCEPTION.md": "# exception\n",
    "TODO.md": TODO_FIXTURE,
    "tests/header_doc_refs_exceptions.txt": EXCEPTIONS_FIXTURE,
    "docs/api-conventions.md": CONSUMER_DOC_FIXTURE,
    "include/glintfx/ok.hpp": "// ok header\n#pragma once\n",
    # The generated-header template (cmake/version_macros.hpp.in) is read too. It has no comment in
    # the base, so the commentless-header floor (piso-2) keeps its meaning.
    "cmake/version_macros.hpp.in": "#define GLINTFX_TEMPLATE_FIXTURE 1\n",
}


def _symlink_or_skip(target, link, is_dir):
    """GATE-SYMLINK-ENUMERATION: creates link -> target with a relative target resolved from the
    link's own directory, and target_is_directory for a directory (on Windows the flag decides the
    kind of link). False when the platform refuses symlinks (no privilege): the control is then
    declared as skipped, never silent."""
    rel = os.path.relpath(target, start=os.path.dirname(link))
    try:
        os.symlink(rel, link, target_is_directory=is_dir)
    except (OSError, NotImplementedError) as exc:
        print("selftest: controle de vinculo PULADO (sem privilegio para vinculo simbolico: %s)" % exc)
        return False
    return True


def _make_repo(files, base, ignored=None, links=None):
    """Writes `files` (and `ignored`, on disk but kept out of git) under a new git repo inside `base`.
    `links` maps link -> (target, is_dir); None when the platform refuses symlinks."""
    root = tempfile.mkdtemp(prefix="caso-", dir=base)
    for name, text in {**files, **(ignored or {})}.items():
        path = os.path.join(root, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(text)
    if ignored:
        with open(os.path.join(root, ".gitignore"), "w", encoding="utf-8") as handle:
            handle.write("\n".join(ignored) + "\n")
    for link, (target, is_dir) in (links or {}).items():
        if not _symlink_or_skip(os.path.join(root, target), os.path.join(root, link), is_dir):
            return None
    subprocess.run(["git", "-C", root, "init", "-q"], check=True)
    subprocess.run(["git", "-C", root, "add", "-A"], check=True)
    return root


def _run_check(root):
    # The child always writes UTF-8, whatever the console code page of the machine (cp1252 on the
    # Windows runner): the parent reads UTF-8 strictly, so a wrong byte is a loud error, never None.
    child_env = {**os.environ, "PYTHONIOENCODING": "utf-8"}
    completed = subprocess.run(
        [sys.executable, os.path.abspath(__file__), "--check", root],
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="strict",
        env=child_env,
        check=False,
    )
    return completed.returncode, completed.stdout + completed.stderr


def _fixture(name, header, expect_rc, must_contain, extra=None, ignored=None, drop=(), exact=None,
             links=None):
    files = {**FIXTURE_BASE, "include/glintfx/a.hpp": header, **(extra or {})}
    for gone in drop:
        files.pop(gone)
    if name.startswith("piso-1"):
        # no include/ at all
        files = {k: v for k, v in files.items() if not k.startswith("include/")}
    if name.startswith("piso-2"):
        files.pop("include/glintfx/ok.hpp")  # only the commentless header: zero blocks swept
    return {"name": name, "files": files, "ignored": ignored, "rc": expect_rc,
            "has": must_contain, "exact": exact or {}, "links": links or {}}


def _fixtures():
    return [
        _fixture("A-red-1 citacao morta", "// see docs/nao-existe.md\n#pragma once\n", 1,
                 ["a.hpp:1:", "docs/nao-existe.md", "não existe"]),
        _fixture("A-red-2 quebra de linha", "// see docs/\n// nao-existe.md\n#pragma once\n", 1,
                 ["a.hpp:1:", "docs/nao-existe.md", "não existe"]),
        _fixture("A-red-3 nome solto fora da raiz", "// CONTRACT.md\n#pragma once\n", 1,
                 ["CONTRACT.md", "não existe"]),
        _fixture("B-red-1 documento interno", "// see docs/plans/p.md\n#pragma once\n", 1,
                 ["docs/plans/p.md", "o consumidor não recebe"],
                 extra={"docs/plans/p.md": "# plano\n"}),
        _fixture("B-red-2 teste, src e TODO",
                 "// see tests/x_test.cpp, src/y.hpp and TODO.md\n#pragma once\n", 1,
                 ["tests/x_test.cpp", "src/y.hpp", "TODO.md"],
                 extra={"tests/x_test.cpp": "int x;\n", "src/y.hpp": "int y;\n"},
                 exact={"o consumidor não recebe": 3}),
        _fixture("B-3 lei sem arquivo", "// see GODS_LAWS.md GL-19\n#pragma once\n", 1,
                 ["GODS_LAWS.md", "não existe"], drop=("GODS_LAWS.md",)),
        _fixture(
            "verde",
            "// see include/glintfx/ok.hpp, LICENSE, STEAMWORKS-EXCEPTION.md and\n"
            "// https://example.org/docs/README.md, and the system header /usr/include/stdio.h.\n"
            f"// {DOC_URL}\n"
            f"// {DOC_URL}#r4-a-missing-field---never-undefined-behavior\n"
            f"// (see {DOC_URL}#twice-1).\n"
            "#pragma once\n",
            0,
            ["mortas=0", "internas=0", "soma_tetos=0", "absoluto=0 outro=0", "export.hpp"],
        ),
        # HEADER-DOC-PATHS rule B, section 8 of the CTO decision: a plan or an audit is refused in ANY
        # folder, by the name type that the docs/ index fixes (plano-* and auditoria-*). The root of
        # docs/ is accepted for the other documents, but not for these two types.
        _fixture("C-red-1 auditoria na raiz de docs e interna",
                 "// see docs/auditoria-x.md\n#pragma once\n", 1,
                 ["a.hpp:1:", "docs/auditoria-x.md", "o consumidor não recebe"],
                 extra={"docs/auditoria-x.md": "# auditoria\n"}),
        _fixture("C-red-2 plano na raiz de docs e interno",
                 "// see docs/plano-x.md\n#pragma once\n", 1,
                 ["a.hpp:1:", "docs/plano-x.md", "o consumidor não recebe"],
                 extra={"docs/plano-x.md": "# plano\n"}),
        # The generated-header template is read like a header: a citation of cmake/ in it is refused,
        # and the reader that did it is named by file and line.
        _fixture("M-red-1 molde do cabecalho gerado e lido",
                 "#pragma once\n", 1,
                 ["cmake/version_macros.hpp.in:1:", "cmake/x.cmake", "o consumidor não recebe"],
                 extra={"cmake/version_macros.hpp.in": "// see cmake/x.cmake\n#define GLINTFX_TEMPLATE_FIXTURE 1\n",
                        "cmake/x.cmake": "# x\n"}),
        # GATE-TEMPLATE-FLOOR (GL-40): a template that is not tracked is not read, so the gate fails.
        _fixture("M-red-2 molde ausente reprova com o leitor nomeado",
                 "#pragma once\n", 1,
                 ["piso (GL-40)", "cmake/version_macros.hpp.in"],
                 drop=("cmake/version_macros.hpp.in",)),
        _fixture("piso-1 sem include", "", 1, ["zero cabeçalhos"]),
        _fixture("piso-2 cabecalho sem comentario", "#pragma once\nint x;\n", 1, ["zero blocos"]),
        _fixture("ignorado pelo git", "// see docs/ignored.md\n#pragma once\n", 1,
                 ["docs/ignored.md", "não existe"], ignored={"docs/ignored.md": "# ignorado\n"}),
        _fixture("A-4 caminho absoluto de /var/tmp", "// see /var/tmp/plano.md\n#pragma once\n", 1,
                 ["a.hpp:1:", "/var/tmp/plano.md", "não existe"]),
        _fixture("A-6 caminho .trabalho", "// see .trabalho/w9/ordem.md\n#pragma once\n", 1,
                 ["a.hpp:1:", ".trabalho/w9/ordem.md", "não existe"]),
        # The home shape is built by concatenation: a literal /home/<name>/ in a tracked file is
        # what check_machine_paths.py rejects (rule B), and this fixture is about the split line.
        _fixture("A-7 caminho /home quebrado na linha",
                 "// see /" + "home/\n// alguem/x.md\n#pragma once\n", 1,
                 ["a.hpp:1:", "/" + "home/alguem/x.md", "não existe"]),
        # A citation split after the dot of "CONTRACT.md": the line ends in "." and the next one
        # starts with a letter, so the join must glue them with no space (rule of section 1, item 3).
        _fixture("A-8 citacao partida no ponto da quebra",
                 "// see CONTRACT.\n// md\n#pragma once\n", 1,
                 ["a.hpp:1:", "CONTRACT.md", "não existe"]),
        # Guard for the join after a dot: a sentence that ends with "." must not glue onto the path
        # that starts the next line, or the citation vanishes (seen in err.hpp:139 and interpolate.hpp:74).
        _fixture("B-4 frase com ponto nao cola no caminho da linha seguinte",
                 "// the number is the only thing.\n// tests/x_test.cpp proves the degrade path.\n"
                 "#pragma once\n", 1,
                 ["a.hpp:2:", "tests/x_test.cpp", "o consumidor não recebe"],
                 extra={"tests/x_test.cpp": "int x;\n"}),
        _fixture(
            "contagem exata por classe",
            "// see docs/plans/p.md, src/y.hpp, tests/x_test.cpp, TODO.md, CONTRACT.md,\n"
            "// /var/tmp/x.md and cmake/z.cmake\n#pragma once\n",
            1,
            ["docs=1 src=1 tests=1 todo=1 manual-solto=1 absoluto=1 outro=1"],
            extra={"docs/plans/p.md": "# plano\n", "src/y.hpp": "int y;\n",
                   "tests/x_test.cpp": "int x;\n", "CONTRACT.md": "# manual\n"},
        ),
        # GATE-SYMLINK-ENUMERATION: a link to a DIRECTORY is not a header: skipped and declared,
        # never opened (open() raised IsADirectoryError and the gate died with rc 1 and no verdict).
        _fixture("SYMLINK-DIR vinculo para diretorio em include/ e' pulado e declarado",
                 "// ok header\n#pragma once\n", 0,
                 ["1 vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)"],
                 extra={"include/glintfx/sub/inner.txt": "x\n"},
                 links={"include/glintfx/zz-dlink.h": ("include/glintfx/sub", True)}),
        # A link to a FILE stays in the scan: read through the link, its dead citation is reported
        # under the link's own path.
        _fixture("SYMLINK-ARQUIVO vinculo para arquivo continua lido: citacao morta reprova pelo vinculo",
                 "// ok header\n#pragma once\n", 1,
                 ["zz-flink.h:1:", "docs/nao-existe.md", "não existe"],
                 extra={"include/glintfx/alvo.hpp": "// see docs/nao-existe.md\n#pragma once\n"},
                 links={"include/glintfx/zz-flink.h": ("include/glintfx/alvo.hpp", False)}),
        *_package_fixtures(),
        *_reader_fixtures(),
        *_url_fixtures(),
        *_exception_fixtures(),
    ]


def _reader_fixtures():
    """What is a comment: every comment is read wherever it starts, and only comments are read."""
    dead = "docs/nao-existe.md"
    return [
        _fixture("R-red-1 comentario de linha depois de codigo", f"#pragma once\nint x; // see {dead}\n", 1,
                 ["a.hpp:2:", dead, "não existe"]),
        _fixture("R-red-2 comentario de bloco depois de codigo",
                 f"#pragma once\nint x; /* see {dead} */\n", 1, ["a.hpp:2:", dead, "não existe"]),
        _fixture("R-red-3 linha de corpo de bloco sem asterisco",
                 f"#pragma once\n/*\n   see {dead}\n*/\n", 1, ["a.hpp:3:", dead, "não existe"]),
        _fixture("R-red-4 separador de digito nao abre literal",
                 f"#pragma once\nint x = 1'000; // see {dead}\n", 1, ["a.hpp:2:", dead, "não existe"]),
        _fixture("R-verde texto de literal nao e comentario",
                 "// ok\n#pragma once\n"
                 f'const char *s = "// see {dead}";\n'
                 f'const char *r = R"x(\n/* {dead} */\n)x";\n'
                 "const char q = '\"'; const int *p = nullptr;\n"
                 f'void f() {{ g(u8"/* {dead}"); }}\n',
                 0, ["mortas=0", "internas=0"]),
        _fixture("R-red-5 dois comentarios de codigo nao se colam num caminho",
                 "#pragma once\nint x; // under docs/\nint y; // nao-existe.md\n", 1,
                 ["'docs/'", "'nao-existe.md'"], extra={"docs/x.md": "# x\n"}),
    ]


def _package_fixtures():
    """Rule B: only what the package installs may be cited."""
    refused = "o consumidor não recebe"
    return [
        _fixture("P-red-1 docs na raiz nao vai no pacote",
                 "// see docs/api-conventions.md, include/glintfx/ok.hpp and https://example.org/x.\n"
                 "#pragma once\n", 1, ["a.hpp:1:", "docs/api-conventions.md", refused],
                 exact={refused: 1}),
        _fixture("P-red-2 README, CHANGELOG e PACKAGING nao vao no pacote",
                 "// see README.md, CHANGELOG.md and PACKAGING.md\n#pragma once\n", 1,
                 ["'README.md'", "'CHANGELOG.md'", "'PACKAGING.md'"],
                 extra={"CHANGELOG.md": "# c\n", "PACKAGING.md": "# p\n"}, exact={refused: 3}),
        _fixture("P-red-3 nomes internos sem extensao",
                 "// the README says so; ESCOPO Decisao 13; GODS_LAWS\n#pragma once\n", 1,
                 ["'README'", "'ESCOPO'", "'GODS_LAWS'"], exact={refused: 3}),
        _fixture("P-red-4 o arquivo de leis deixou de ser excecao",
                 "// see GODS_LAWS.md\n#pragma once\n", 1, ["'GODS_LAWS.md'", refused]),
        _fixture("P-red-5 pasta docs sem nome de arquivo",
                 "// see the docs/ folder\n#pragma once\n", 1, ["'docs/'", refused],
                 extra={"docs/x.md": "# x\n"}),
        _fixture("P-red-6 URL nao esconde a citacao vizinha",
                 f"// {DOC_URL} and docs/api-conventions.md\n#pragma once\n", 1,
                 ["'docs/api-conventions.md'", refused], exact={refused: 1}),
    ]


def _url_fixtures():
    """Rule A for links into this repository: form, closed list of documents, path and anchor."""
    registry = {"docs/gfss-property-registry-v1.md": "# r\n"}

    def bad(name, url, reason, extra=None):
        return _fixture(name, f"// {url}\n#pragma once\n", 1, ["a.hpp:1:", url, reason], extra=extra)

    return [
        bad("U-red-1 caminho inexistente", OWN_REPO + "/blob/main/docs/window-portability-matrix.md",
            "não existe"),
        bad("U-red-2 ancora inexistente", DOC_URL + "#r5-nothing", "âncora"),
        bad("U-red-3 titulo dentro de cerca nao e ancora", DOC_URL + "#fenced-out", "âncora"),
        bad("U-red-4 wiki", OWN_REPO + "/wiki/API-Core", "forma"),
        bad("U-red-5 tree", OWN_REPO + "/tree/main/docs/api-conventions.md", "forma"),
        bad("U-red-6 outra etiqueta", OWN_REPO + "/blob/v0.1.0.0/docs/api-conventions.md", "forma"),
        bad("U-red-7 raiz do repositorio", OWN_REPO, "forma"),
        bad("U-red-8 especificacao interna fora da lista fechada",
            OWN_REPO + "/blob/main/docs/gfss-property-registry-v1.md", "lista fechada", extra=registry),
        bad("U-red-9 README fora da lista fechada", OWN_REPO + "/blob/main/README.md", "lista fechada"),
        bad("U-red-10 link sem esquema", DOC_URL.removeprefix("https://"), "forma"),
        bad("U-red-11 link sem esquema com www", "www." + DOC_URL.removeprefix("https://"), "forma"),
    ]


def _exception_fixtures():
    """The ratchet of tests/header_doc_refs_exceptions.txt."""
    one = "// see docs/api-conventions.md\n#pragma once\n"
    two = "// see docs/api-conventions.md and README.md\n#pragma once\n"

    def lines(*rows):
        return {"tests/header_doc_refs_exceptions.txt": EXCEPTIONS_FIXTURE + "".join(r + "\n" for r in rows)}

    def row(ceiling, item="PUBLIC-HEADER-CITES-DOCS", path="include/glintfx/a.hpp"):
        return f"{path} | {ceiling} | {item}"

    return [
        _fixture("E-verde teto exato, com linhas de bloco", two, 0,
                 ["internas=2", "internas_por_excecao=2", "arquivos_com_excecao=1", "soma_tetos=2"],
                 extra=lines(row(2), "# fatia C2")),
        _fixture("E-red-1 teto estourado", two, 1, ["acima do teto", "'README.md'", "soma_tetos=1"],
                 extra=lines(row(1))),
        _fixture("E-red-2 teto folgado", one, 1, ["abaixo do teto", "baixe"], extra=lines(row(2))),
        _fixture("E-red-3 linha sem citacao", "// ok\n#pragma once\n", 1, ["abaixo do teto", "apague a linha"],
                 extra=lines(row(1))),
        _fixture("E-red-4 item fechado", one, 1, ["ITEM-FECHADO", "concluído"],
                 extra=lines(row(1, item="ITEM-FECHADO"))),
        _fixture("E-red-5 item inexistente", one, 1, ["ITEM-FANTASMA", "não existe em TODO.md"],
                 extra=lines(row(1, item="ITEM-FANTASMA"))),
        _fixture("E-red-6 linha malformada", one, 1, ["malformada"],
                 extra=lines("include/glintfx/a.hpp | 1")),
        _fixture("E-red-7 teto zero", one, 1, ["teto inválido"], extra=lines(row(0))),
        _fixture("E-red-8 teto nao numerico", one, 1, ["teto inválido"], extra=lines(row("um"))),
        _fixture("E-red-9 arquivo repetido", two, 1, ["repetido"], extra=lines(row(1), row(1))),
        _fixture("E-red-10 excecao nao cobre citacao morta", "// see docs/nao-existe.md\n#pragma once\n", 1,
                 ["docs/nao-existe.md", "não existe", "abaixo do teto"], extra=lines(row(1))),
        _fixture("piso-3 sem arquivo de excecoes", "// ok\n#pragma once\n", 1,
                 ["piso (GL-40)", "header_doc_refs_exceptions.txt"],
                 drop=("tests/header_doc_refs_exceptions.txt",)),
        _fixture("piso-4 excecao sem TODO.md", one, 1, ["piso (GL-40)", "TODO.md"], extra=lines(row(1)),
                 drop=("TODO.md",)),
    ]


def selftest():
    # Runs the fixtures with the parent on a cp1252 console, the code page of the Windows runner
    # where the child's accented output used to break the reader thread (HEADER-DOC-PATHS, CI 15/12).
    # The child must still write UTF-8 there: _run_check forces it.
    global _SELFTEST_RAN
    _selftest_entry_guard_control()
    _SELFTEST_RAN = True
    previous = os.environ.get("PYTHONIOENCODING")
    os.environ["PYTHONIOENCODING"] = "cp1252"
    try:
        return _selftest_cases()
    finally:
        if previous is None:
            del os.environ["PYTHONIOENCODING"]
        else:
            os.environ["PYTHONIOENCODING"] = previous


def _selftest_cases():
    # One scratch root per selftest run (SELFTEST-TMP-LEAK): every fixture repo lives inside it,
    # and it is removed in `finally`, even when a case fails.
    base = tempfile.mkdtemp(prefix="hdp-selftest-", dir=os.environ.get("TMPDIR") or None)
    try:
        return _run_fixture_cases(base)
    finally:
        remove_scratch(base)


def _run_fixture_cases(base):
    failures = []
    skipped = 0
    for case in _fixtures():
        root = _make_repo(case["files"], base, case["ignored"], case["links"])
        if root is None:
            skipped += 1
            print(f"PULADO {case['name']} (sem privilegio para vinculo simbolico, declarado)")
            continue
        rc, output = _run_check(root)
        missing = [text for text in case["has"] if text not in output]
        wrong = {
            text: output.count(text)
            for text, n in case["exact"].items()
            if output.count(text) != n
        }
        if rc != case["rc"] or missing or wrong:
            failures.append(
                f"{case['name']}: rc={rc} (esperado {case['rc']}), faltou {missing}, "
                f"contagem {wrong}\n{output}"
            )
        else:
            print(f"OK {case['name']}")
    if failures:
        print("FALHOU selftest header_doc_refs:")
        for failure in failures:
            print(failure)
        return 1
    if skipped and os.name == "posix":
        print("FALHOU selftest header_doc_refs: vinculos PULADOS num POSIX (reprova: sem prova do GATE-SYMLINK-ENUMERATION)")
        return 1
    print(f"selftest header_doc_refs: todos os casos passaram (pulados por falta de privilegio: {skipped})")
    return 0


def main(argv):
    if argv[:1] == ["--selftest"]:
        return selftest()
    if len(argv) == 2 and argv[0] == "--check":
        return check_root(argv[1])
    print("uso: check_header_doc_refs.py --check <raiz> | --selftest", file=sys.stderr)
    return 2


# Set to True by the selftest entry right after the entry-guard control below
# passes; read by _check_selftest_ran() once main() is done.
_SELFTEST_RAN = False


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached the selftest (a
    dispatch removed, for example) must not exit 0."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print("check_header_doc_refs.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)", file=sys.stderr)
        sys.exit(1)


def _selftest_guard_is_wired():
    """Reads this file's own source with ast (no child process). The __main__
    block must run the guard after main() and inside its except SystemExit
    handler, and that handler must end in a bare raise. Returns the broken
    branch as text, or None when wired."""
    import ast

    def is_guard_call(stmt):
        return (isinstance(stmt, ast.Expr) and isinstance(stmt.value, ast.Call)
                and isinstance(stmt.value.func, ast.Name)
                and stmt.value.func.id == "_check_selftest_ran")

    with open(__file__, encoding="utf-8") as source:
        tree = ast.parse(source.read(), __file__)
    for node in tree.body:
        is_main_block = (isinstance(node, ast.If) and isinstance(node.test, ast.Compare)
                         and isinstance(node.test.left, ast.Name)
                         and node.test.left.id == "__name__")
        if not is_main_block:
            continue
        tries = [i for i, stmt in enumerate(node.body) if isinstance(stmt, ast.Try)]
        if len(tries) != 1:
            return "o bloco __main__ não tem um único try"
        try_index = tries[0]
        handlers = [h for h in node.body[try_index].handlers
                    if isinstance(h.type, ast.Name) and h.type.id == "SystemExit"]
        if not handlers:
            return "o try do __main__ não tem except SystemExit"
        handler = handlers[0]
        expected = ast.parse("if exit_request.code in (None, 0):\n    _check_selftest_ran(sys.argv)").body[0]
        if len(handler.body) != 2 or ast.dump(handler.body[0]) != ast.dump(expected):
            return "o except SystemExit não chama a guarda como statement direto no if da saída limpa"
        last = handler.body[1]
        if not (isinstance(last, ast.Raise) and last.exc is None):
            return "o except SystemExit não termina em raise nu"
        if not any(is_guard_call(stmt) for stmt in node.body[try_index + 1:]):
            return "a guarda não roda depois do try do __main__"
        return None
    return "bloco __main__ ausente"


def _selftest_entry_guard_control():
    """In-process control of the guard above: the sentinel is set to False,
    then True, and restored in finally; then the __main__ wiring is read from
    this file's source. Exits 1 naming the case on failure."""
    import contextlib
    import io

    cases = (
        ("não rodou", ["check_header_doc_refs.py", "--selftest"], False, 1,
         "check_header_doc_refs.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)\n"),
        ("rodou", ["check_header_doc_refs.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["check_header_doc_refs.py"], False, None, ""),
        ("--selftest só no lugar do nome do script", ["--selftest"], False, None, ""),
    )
    saved = globals()["_SELFTEST_RAN"]
    # Only the selftest entry may set it, and only after this control: here it must still be off.
    failure = None if saved is False else f"sentinela ligada antes do selftest: {saved!r}"
    try:
        for label, argv, ran, expected_code, expected_err in cases:
            if failure:
                break
            globals()["_SELFTEST_RAN"] = ran
            out, err = io.StringIO(), io.StringIO()
            code = None
            with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
                try:
                    _check_selftest_ran(argv)
                except SystemExit as exc:
                    code = exc.code
            if code != expected_code or out.getvalue() or err.getvalue() != expected_err:
                failure = f"{label}: código {code!r}, err={err.getvalue()!r}"
    finally:
        globals()["_SELFTEST_RAN"] = saved
    if failure is None:
        wiring = _selftest_guard_is_wired()
        if wiring:
            failure = f"__main__: {wiring}"
    if failure:
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e a fiação do __main__)")


if __name__ == "__main__":
    try:
        exit_code = main(sys.argv[1:])
    except SystemExit as exit_request:
        # A failure exit already in flight (code 1) keeps its own rc; only a clean one is checked.
        if exit_request.code in (None, 0):
            _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
    sys.exit(exit_code)
