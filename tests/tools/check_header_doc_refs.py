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
# Modes:
#   --check <raiz>   reads include/ of the tracked tree under <raiz>; exits 1 on any failure.
#   --selftest       builds temporary git repositories and checks each fixture's exit code and text.
#
# Rule A (dead citation): a path cited in a header must exist as a tracked file or directory. A bare
# name (CONTRACT.md) exists only as a root file. A citation split across two comment lines (joined
# with the rule below) is checked as one token, and reported at the line where it starts. A split
# after a dot is glued only when the word before it looks like a file stem and the next line starts
# with an extension (CONTRACT. / md), so a sentence that ends in a dot keeps its citation.
# Rule B (not received by the consumer): the installed headers may cite include/..., a file in the
# root of docs/, the public root files (README.md, CHANGELOG.md, LICENSE, PACKAGING.md,
# STEAMWORKS-EXCEPTION.md, installed next to LICENSE since 24/12/2026), a URL, and
# GODS_LAWS.md, which is cited as the id of a law (GL-NN). Anything else (docs/<subfolder>/, src/,
# tests/, tools/, cmake/, examples/, TODO.md, other root files) is an internal reference and fails.
# A plan or an audit (basename plano-* or auditoria-*) is internal in ANY folder, the root of docs/
# included: the docs/ index fixes those two types as internal (section 8 of the CTO decision).
# The template of a generated installed header (cmake/version_macros.hpp.in) is read as a header.
# A path of the machine that wrote the comment (/var/tmp/, /tmp/, /home/, /root/, .trabalho/) is
# never a citation the consumer can follow: it is dead by shape (rule A, fixtures A-4, A-6, A-7).
# Each failing citation is also counted by its class, decided by its shape and never by the verdict:
# docs-subpasta, src, tests, todo, manual-solto, absoluto, outro. The summary line always prints the
# seven counts, green or red (section 1, item 8 of the HEADER-DOC-PATHS order).
# Decision identifiers (D-WP1-NNNN, GL-NN, L-NN, finding ids) are not paths and are never checked.
# GODS_LAWS.md is accepted by rule B but not by rule A: a citation to it still needs the file.
#
# Floor (GL-40): zero headers or zero comment blocks swept fails, with the reader named.

import os
import re
import subprocess
import sys
import tempfile

from selftest_scratch import remove_scratch

PUBLIC_ROOT = frozenset({"README.md", "CHANGELOG.md", "LICENSE", "PACKAGING.md", "STEAMWORKS-EXCEPTION.md"})
LAW_FILE = "GODS_LAWS.md"
HEADER_SUFFIXES = (".h", ".hpp", ".inl")
# The template of a generated installed header is read like a header: the consumer receives the
# comments of the generated file, and they are written here. The gate reads the template from git.
GENERATED_TEMPLATES = ("cmake/version_macros.hpp.in",)
# Installed headers that CMake writes with no template tracked in git: declared in the output, never
# opened, so the gate never claims to have read them (GL-40: an absence is named, not skipped).
GENERATED_OUT_OF_SCOPE = ("export.hpp",)
# The name types the docs/ index fixes as internal in ANY folder (section 8 of the CTO decision).
INTERNAL_NAME_PREFIXES = ("auditoria-", "plano-")

# A path that starts with a repository folder, a bare *.md name, or a path of the machine that wrote
# the comment (/var/tmp, /tmp, /home, /root, .trabalho/): the last kind is never a citation the
# consumer can follow, so it is dead or internal by shape. The lookbehind keeps a token glued to a
# word, a slash, a dot or a dash (a URL host, a longer path) from matching.
TOKEN = re.compile(
    r"(?<![\w./-])("
    r"(?:docs|src|tests|tools|cmake|include|examples)/[\w./-]*\w"
    r"|\w[\w-]*\.md"
    r"|(?:/var/tmp|/tmp|/home|/root)/[\w./-]*\w"
    r"|\.trabalho/[\w./-]*\w"
    r")"
)
# The seven classes of the count (section 1, item 8 of the order): decided by the SHAPE of a
# citation, never by the verdict. Only citations that fail (dead or internal) are counted.
CLASSES = ("docs-subpasta", "src", "tests", "todo", "manual-solto", "absoluto", "outro")
TRAILING_PUNCT = ".,;:)`!?'\""
COMMENT_LINE = re.compile(r"^\s*(?://|/\*+|\*)\s?(.*?)\s*$")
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


def blocks_of(lines):
    """The comment blocks of one file: runs of consecutive comment lines, as (lineno, text)."""
    blocks = []
    index = 0
    while index < len(lines):
        if COMMENT_LINE.match(_without_closing(lines[index])) is None:
            index += 1
            continue
        block = []
        while index < len(lines):
            match = COMMENT_LINE.match(_without_closing(lines[index]))
            if match is None:
                break
            block.append((index + 1, match.group(1)))
            index += 1
        blocks.append(block)
    return blocks


def _without_closing(line):
    stripped = line.rstrip()
    return stripped[: -len(CLOSING)] if stripped.endswith(CLOSING) else stripped


def citations_of(block):
    """Every citation in one block: (lineno, token)."""
    text, offsets = join_block(block)
    found = []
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
    if token == LAW_FILE:
        return False
    if os.path.basename(token).startswith(INTERNAL_NAME_PREFIXES):
        return True
    if "/" not in token:
        return token not in PUBLIC_ROOT
    if token.startswith("include/"):
        return False
    if token.startswith("docs/"):
        return "/" in token[len("docs/"):]
    return True


def class_of(token):
    """The class of a citation by its shape (section 1, item 8). Never by the verdict."""
    if token.startswith(("/", ".trabalho/")):
        return "absoluto"
    if token == "TODO.md":
        return "todo"
    if token.startswith("src/"):
        return "src"
    if token.startswith(("tests/", "tools/")):
        return "tests"
    if token.startswith("docs/") and "/" in token[len("docs/"):]:
        return "docs-subpasta"
    if "/" not in token and token.endswith(".md") and token != LAW_FILE and token not in PUBLIC_ROOT:
        return "manual-solto"
    return "outro"


def classify(token, names):
    """'A' for a dead citation, 'B' for an internal one, '' for an accepted one."""
    if token not in names and token.rstrip("/") not in names:
        return "A"
    if is_internal(token):
        return "B"
    return ""


def read_lines(root, rel):
    """The lines of one tracked file, read from the working tree."""
    with open(os.path.join(root, rel), encoding="utf-8", errors="replace") as handle:
        return handle.read().split("\n")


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
    blocks_total = 0
    cited = []
    for rel in headers + templates:
        for block in blocks_of(read_lines(root, rel)):
            blocks_total += 1
            for lineno, token in citations_of(block):
                cited.append((rel, lineno, token, classify(token, names)))
    dead = [c for c in cited if c[3] == "A"]
    internal = [c for c in cited if c[3] == "B"]
    by_law = [c for c in cited if c[2] == LAW_FILE and c[3] == ""]
    per_class = {name: 0 for name in CLASSES}
    for _, _, token, status in cited:
        if status in ("A", "B"):
            per_class[class_of(token)] += 1
    print(
        f"header_doc_refs: cabecalhos={len(headers)} blocos={blocks_total} citacoes={len(cited)} "
        f"mortas={len(dead)} internas={len(internal)} "
        f"aceitas={len(cited) - len(dead) - len(internal)} aceitas_por_lei={len(by_law)} "
        + " ".join(f"{name}={per_class[name]}" for name in CLASSES)
    )
    if dir_links:
        print(f"header_doc_refs: {len(dir_links)} vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)")
    print(
        f"header_doc_refs: moldes lidos={len(templates)} ({', '.join(templates) or 'nenhum'}); "
        f"gerados fora da varredura, sem molde rastreado: {', '.join(GENERATED_OUT_OF_SCOPE)}"
    )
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
    for rel, lineno, token, status in dead:
        failures.append(f"A: {rel}:{lineno}: '{token}' não existe no repositório")
    for rel, lineno, token, status in internal:
        failures.append(f"B: {rel}:{lineno}: '{token}' - o consumidor não recebe")
    for failure in failures:
        print(failure)
    return 1 if failures else 0


# ---------------------------------------------------------------- selftest

FIXTURE_BASE = {
    "GODS_LAWS.md": "# leis\n",
    "README.md": "# readme\n",
    "docs/api-conventions.md": "# convencoes\n",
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
                 extra={"tests/x_test.cpp": "int x;\n", "src/y.hpp": "int y;\n",
                        "TODO.md": "# tabela\n"},
                 exact={"o consumidor não recebe": 3}),
        _fixture("B-3 lei sem arquivo", "// see GODS_LAWS.md GL-19\n#pragma once\n", 1,
                 ["GODS_LAWS.md", "não existe"], drop=("GODS_LAWS.md",)),
        _fixture(
            "verde",
            "// see docs/api-conventions.md, include/glintfx/ok.hpp and https://example.org/x.\n"
            "// the law GODS_LAWS.md GL-19 and a split docs/api-\n"
            "// conventions.md citation, and the system header /usr/include/stdio.h.\n"
            "#pragma once\n",
            0,
            ["mortas=0", "internas=0", "absoluto=0 outro=0", "export.hpp"],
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
            ["docs-subpasta=1 src=1 tests=1 todo=1 manual-solto=1 absoluto=1 outro=1"],
            extra={"docs/plans/p.md": "# plano\n", "src/y.hpp": "int y;\n",
                   "tests/x_test.cpp": "int x;\n", "TODO.md": "# tabela\n",
                   "CONTRACT.md": "# manual\n"},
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
