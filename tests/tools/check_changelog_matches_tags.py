#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_changelog_matches_tags.py - CI gate for TODO.md item
# CHANGELOG-TAG-GATE (WM13). Ties CHANGELOG.md to the git tags
# `vA.B.C.D` that are reachable from HEAD.
#
# THE DEFECT THIS CLOSES, measured: the changelog fell behind the
# published tags twice - seven versions after 0.3.0.0 had no entry,
# and versions 0.4.1.0 to 0.5.2.0 had none either. No gate noticed.
#
# THE RULES:
#   - Every reachable `v*` tag has a `## [X]` section (X = the tag
#     without its `v`).
#   - Every `## [X]` section, except `[Unreleased]`, has a reachable
#     tag. ONE exception: X equals the version declared by
#     `project(glintfx VERSION ...)` at HEAD AND X is above the highest
#     reachable tag. That is the "ahead, not yet tagged" state that
#     check_version_matches_tag.py already accepts.
#   - The compare link of each version in the footer is
#     `compare/v<previous>...vX`, where <previous> is the highest tag
#     below X. The lowest version links to `tree/vX`.
#   - `[Unreleased]` links to `compare/v<highest tag>...HEAD`, EXCEPT in
#     the "ahead, not yet tagged" state (the declared version has its
#     section and is above the highest tag): then it links to
#     `compare/v<declared>...HEAD`. The version-bump change cannot point
#     at a tag that does not exist yet, so the link follows the declared
#     version until the tag is made. Any other state keeps the rule above.
#   - The base URL of the links is read from CHANGELOG.md itself. This
#     script holds no owner and no repository name.
#   - Floor (GL-40): zero sections or zero tags REPROVES. The counts are
#     printed on every run, pass or fail.
#   - A shallow clone with no reachable tags is a DECLARED SKIP: it
#     cannot see the tags, so it reproves nothing, same as
#     check_version_matches_tag.py. A tree that is not a git repository
#     is a DECLARED SKIP too.
#
# PLUMBING ONLY: tags are listed with `git for-each-ref --merged HEAD`,
# never with the porcelain tag verb (this machine guards that verb).
# The selftest builds its shallow-clone fixture with `git clone` and
# `git commit`, never with the tag verb.
#
# Modes:
#   check_changelog_matches_tags.py --check <repo-root-directory>
#   check_changelog_matches_tags.py --selftest
#
# The declared version is read from HEAD (`git show`), the same source
# check_version_matches_tag.py uses. CHANGELOG.md is read from the
# directory given, so a copy with an edited changelog can be checked.

import contextlib
import io
import os
import re
import shutil
import stat
import subprocess
import sys
import tempfile

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")
if hasattr(sys.stderr, "reconfigure"):
    sys.stderr.reconfigure(encoding="utf-8", errors="backslashreplace")

SCRIPT_NAME = "check_changelog_matches_tags.py"
CHANGELOG_NAME = "CHANGELOG.md"
UNRELEASED = "Unreleased"
SELFTEST_EXPECTED_CONTROLS = 20

SECTION_RE = re.compile(r"^## \[([^\]]+)\]", re.MULTILINE)
LINK_RE = re.compile(r"^\[([^\]]+)\]:[ \t]*(\S+)[ \t]*$", re.MULTILINE)
LINK_BASE_RE = re.compile(r"^(.*)/(?:compare|tree)/[^/]+$")
DECLARED_RE = re.compile(
    r"project\(\s*glintfx\s+VERSION\s+(\d+)\.(\d+)\.(\d+)\.(\d+)", re.IGNORECASE
)


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


# --- pure rules (no git, no filesystem) ----------------------------------


def parse_version(text):
    """'0.14.0.0' -> (0, 14, 0, 0). None when a component is not digits."""
    parts = text.split(".")
    if not all(part.isdigit() for part in parts):
        return None
    return tuple(int(part) for part in parts)


def parse_sections(text):
    """Every `## [X]` header except [Unreleased], in file order."""
    return [name for name in SECTION_RE.findall(text) if name != UNRELEASED]


def parse_links(text):
    """Footer link definitions, `[label]: url`, as a dict label -> url."""
    return {label: url for label, url in LINK_RE.findall(text)}


def names_to_keys(names, kind, problems):
    """Map each version string to its numeric tuple. A name that is not
    numeric is recorded as a problem and left out of the map."""
    keys = {}
    for name in names:
        key = parse_version(name)
        if key is None:
            problems.append(f"{kind} malformada: {name}")
        else:
            keys[name] = key
    return keys


def link_base(links, problems):
    """The one base URL shared by every compare/tree link, or None.
    Mixed bases and links of another shape are problems."""
    if not links:
        problems.append("nenhum link de comparacao no rodape do CHANGELOG.md")
        return None
    bases = set()
    for label, url in links.items():
        match = LINK_BASE_RE.match(url)
        if match is None:
            problems.append(f"link [{label}] nao e compare/ nem tree/: {url}")
        else:
            bases.add(match.group(1))
    if len(bases) != 1:
        problems.append(f"bases diferentes nos links do rodape: {sorted(bases)}")
        return None
    return bases.pop()


def ahead_version(tag_keys, section_keys, declared):
    """The declared version when the tree is in the "ahead, not yet tagged"
    state: it has its `## [X]` section, it has no tag, and it is above the
    highest reachable tag. None in every other state."""
    if declared is None or declared not in section_keys or declared in tag_keys:
        return None
    if section_keys[declared] <= max(tag_keys.values()):
        return None
    return declared


def expected_links(base, ordered, unreleased_target):
    """Expected footer URL per label. `ordered` is every version (tags and
    sections) sorted ascending; the first one links to tree/, every other
    one to compare/ against its predecessor in that order. `[Unreleased]`
    compares `unreleased_target` (the highest tag, or the declared version
    in the ahead state) with HEAD."""
    expected = {}
    for index, name in enumerate(ordered):
        if index == 0:
            expected[name] = f"{base}/tree/v{name}"
        else:
            expected[name] = f"{base}/compare/v{ordered[index - 1]}...v{name}"
    expected[UNRELEASED] = f"{base}/compare/v{unreleased_target}...HEAD"
    return expected


def check_link_labels(labels, expected, links, problems):
    for label in labels:
        actual = links.get(label)
        if actual is None:
            problems.append(f"link [{label}] ausente no rodape")
        elif actual != expected[label]:
            problems.append(
                f"link [{label}] errado: {actual} (esperado {expected[label]})"
            )


def check_section_tag_pairs(tag_keys, section_keys, declared, problems):
    """Every tag has a section; every section has a tag, except the
    declared version when it is above the highest tag."""
    highest_name = max(tag_keys, key=tag_keys.get)
    for name in tag_keys:
        if name not in section_keys:
            problems.append(f"seção faltando para a etiqueta v{name}")
    for name, key in section_keys.items():
        if name in tag_keys:
            continue
        ahead_and_declared = name == declared and key > tag_keys[highest_name]
        if not ahead_and_declared:
            problems.append(
                f"seção [{name}] sem etiqueta v{name}, e nao e a versao "
                "declarada acima da maior etiqueta"
            )
    return highest_name


def check_changelog(text, tags, declared):
    """Pure-text rule. `text` is CHANGELOG.md, `tags` the reachable tag
    versions without the `v`, `declared` the version string from
    project() or None. Returns the problems; empty means pass."""
    problems = []
    sections = parse_sections(text)
    if not sections:
        problems.append("PISO: zero secoes `## [X]` no CHANGELOG.md (varredura vazia reprova)")
    if not tags:
        problems.append("PISO: zero etiquetas v* alcancaveis a partir de HEAD (varredura vazia reprova)")
    if not sections or not tags:
        return problems
    if len(set(sections)) != len(sections):
        problems.append("seção duplicada no CHANGELOG.md")

    tag_keys = names_to_keys(tags, "etiqueta", problems)
    section_keys = names_to_keys(sections, "seção", problems)
    if not tag_keys or not section_keys:
        return problems

    highest = check_section_tag_pairs(tag_keys, section_keys, declared, problems)

    all_keys = {**tag_keys, **section_keys}
    ordered = sorted(all_keys, key=all_keys.get)
    base = link_base(parse_links(text), problems)
    if base is None:
        return problems
    unreleased_target = ahead_version(tag_keys, section_keys, declared) or highest
    expected = expected_links(base, ordered, unreleased_target)
    check_link_labels(list(section_keys) + [UNRELEASED], expected, parse_links(text), problems)
    return problems


# --- git plumbing (never the porcelain tag verb) -------------------------


# A hung git (lock, stuck hook, slow filesystem) must not hang CI, and a
# timeout reproves, never skips. 60 s is far above the milliseconds a local
# for-each-ref or rev-parse takes on this repository.
GIT_TIMEOUT_S = 60
TAG_REF_PREFIX = "refs/tags/v"


def run_git(root, args):
    return subprocess.run(
        ["git", "-C", root, *args],
        capture_output=True,
        text=True,
        check=False,
        timeout=GIT_TIMEOUT_S,
    )


def is_git_repo(root, git=run_git):
    """False for a directory that is not a repository. A missing git
    executable is NOT caught here: FileNotFoundError propagates and
    check_repo turns it into a reproof, never a declared skip."""
    result = git(root, ["rev-parse", "--git-dir"])
    return result.returncode == 0


def is_shallow(root, git=run_git):
    result = git(root, ["rev-parse", "--is-shallow-repository"])
    return result.returncode == 0 and result.stdout.strip() == "true"


def tag_version_from_refname(refname):
    """'refs/tags/v0.5.2.0' -> '0.5.2.0'. A line of any other shape raises:
    a tag that cannot be read must reprove, never vanish silently."""
    if not refname.startswith(TAG_REF_PREFIX):
        raise ValueError(f"ref de etiqueta inesperada: {refname!r}")
    return refname[len(TAG_REF_PREFIX):]


def reachable_tag_versions(root, git=run_git):
    """Versions of every `v[0-9]*` tag that is an ancestor of HEAD, without
    the `v`. Asks for the full ref name (`%(refname)`), never the short
    form: a branch with the same name as a tag turns the short form into
    `tags/v...`, and that tag would be lost. None when git fails."""
    result = git(
        root,
        ["for-each-ref", "--merged", "HEAD", "--format=%(refname)", "refs/tags/v[0-9]*"],
    )
    if result.returncode != 0:
        return None
    return [tag_version_from_refname(line) for line in result.stdout.splitlines() if line]


def read_declared(root, git=run_git):
    """`A.B.C.D` from `project(glintfx VERSION ...)` as committed at HEAD,
    or None when the file or the line cannot be read."""
    result = git(root, ["show", "HEAD:CMakeLists.txt"])
    if result.returncode != 0:
        return None
    match = DECLARED_RE.search(result.stdout)
    if not match:
        return None
    return ".".join(match.groups())


def read_changelog(root):
    try:
        with open(os.path.join(root, CHANGELOG_NAME), encoding="utf-8") as handle:
            return handle.read()
    except OSError:
        return None


# --- real mode -----------------------------------------------------------


def check_repo(root, git=run_git):
    """Git-facing entry point. A missing git executable, a hung git and a
    tag line that cannot be read all reprove. None of them is a skip."""
    try:
        return _check_repo(root, git)
    except FileNotFoundError:
        fail("'git' nao encontrado no PATH - o portao nao consegue olhar o historico: REPROVADO, nunca PULADO")
    except subprocess.TimeoutExpired:
        fail(f"git nao respondeu em {GIT_TIMEOUT_S} s em '{root}' - REPROVADO, nunca PULADO")
    except ValueError as error:
        fail(f"{error} - REPROVADO")


def _check_repo(root, git):
    if not is_git_repo(root, git):
        print(
            f"{SCRIPT_NAME}: '{root}' nao e um repositorio git - portao "
            "PULADO (a ligacao CHANGELOG-etiqueta so faz sentido com "
            "historico git)"
        )
        return True

    tags = reachable_tag_versions(root, git)
    if tags is None:
        fail(f"'git for-each-ref --merged HEAD' falhou em '{root}'")
    text = read_changelog(root)
    sections = parse_sections(text) if text is not None else []
    if not tags and is_shallow(root, git):
        print(f"{SCRIPT_NAME}: secoes={len(sections)} etiquetas=0 piso=PULADO")
        print(
            f"{SCRIPT_NAME}: PULADO - clone raso (git rev-parse "
            "--is-shallow-repository=true) sem etiqueta v* visivel: "
            "'nao pude olhar', nunca 'nao ha nada', entao o piso da "
            "GL-40 nao se aplica"
        )
        return True

    if text is None:
        print(f"{SCRIPT_NAME}: REPROVADO - '{CHANGELOG_NAME}' ausente em '{root}'", file=sys.stderr)
        return False
    declared = read_declared(root, git)
    if declared is None:
        fail(
            "nao foi possivel ler 'project(glintfx VERSION A.B.C.D ...)' de "
            "CMakeLists.txt no HEAD - erro de configuracao"
        )

    piso = "OK" if sections and tags else "FALHOU"
    print(f"{SCRIPT_NAME}: secoes={len(sections)} etiquetas={len(tags)} piso={piso}")
    problems = check_changelog(text, tags, declared)
    if problems:
        for problem in problems:
            print(f"{SCRIPT_NAME}: {problem}", file=sys.stderr)
        print(f"{SCRIPT_NAME}: REPROVADO - CHANGELOG.md e etiquetas em desacordo", file=sys.stderr)
        return False
    print(f"{SCRIPT_NAME}: OK - toda etiqueta tem secao e os links conferem")
    return True


# --- selftest fixtures ---------------------------------------------------

FIXTURE_BASE = "https://fixture.invalid/proj"


def changelog_text(sections, link_lines):
    body = ["# Changelog", "", "## [Unreleased]", ""]
    for name in sections:
        body += [f"## [{name}] - 2026-01-01", "", "- fixture entry.", ""]
    return "\n".join(body + link_lines) + "\n"


def text_controls():
    """Each control: (name, text, tags, declared, expect_ok, word).
    Every link line is a literal written here, not computed by the
    script, so the expected values cannot be copied from the code under
    test. `word`, when set, must appear in a reported problem."""
    b = FIXTURE_BASE
    ok_links = [
        f"[Unreleased]: {b}/compare/v0.6.0.0...HEAD",
        f"[0.6.0.0]: {b}/compare/v0.5.0.0...v0.6.0.0",
        f"[0.5.0.0]: {b}/tree/v0.5.0.0",
    ]
    ok_sections = ["0.6.0.0", "0.5.0.0"]
    tags = ["0.5.0.0", "0.6.0.0"]
    declared = "0.6.0.0"
    ahead_links = [
        f"[Unreleased]: {b}/compare/v0.7.0.0...HEAD",
        f"[0.7.0.0]: {b}/compare/v0.6.0.0...v0.7.0.0",
        f"[0.6.0.0]: {b}/compare/v0.5.0.0...v0.6.0.0",
        f"[0.5.0.0]: {b}/tree/v0.5.0.0",
    ]
    ahead_old_links = [f"[Unreleased]: {b}/compare/v0.6.0.0...HEAD"] + ahead_links[1:]
    return [
        ("POSITIVO-ALINHADO", changelog_text(ok_sections, ok_links), tags, declared, True, None),
        (
            "SECAO-FALTANDO",
            changelog_text(["0.5.0.0"], ok_links[:1] + [ok_links[2]]),
            tags, declared, False, "seção faltando",
        ),
        (
            "ETIQUETA-FALTANDO",
            changelog_text(["0.7.0.0"] + ok_sections, ok_links[:1] + [f"[0.7.0.0]: {b}/compare/v0.6.0.0...v0.7.0.0"] + ok_links[1:]),
            tags, declared, False, "sem etiqueta v0.7.0.0",
        ),
        (
            "LINK-ERRADO",
            changelog_text(ok_sections, [ok_links[0], f"[0.6.0.0]: {b}/compare/v0.4.0.0...v0.6.0.0", ok_links[2]]),
            tags, declared, False, "errado",
        ),
        (
            "LINK-DA-PRIMEIRA",
            changelog_text(ok_sections, [ok_links[0], ok_links[1], f"[0.5.0.0]: {b}/compare/v0.4.0.0...v0.5.0.0"]),
            tags, declared, False, "link [0.5.0.0] errado",
        ),
        (
            "UNRELEASED-ERRADO",
            changelog_text(ok_sections, [f"[Unreleased]: {b}/compare/v0.5.0.0...HEAD", ok_links[1], ok_links[2]]),
            tags, declared, False, "link [Unreleased] errado",
        ),
        (
            "EXCECAO-DECLARADA-ACIMA",
            changelog_text(["0.7.0.0"] + ok_sections, ahead_links),
            tags, "0.7.0.0", True, None,
        ),
        (
            "EXCECAO-DECLARADA-ABAIXO",
            changelog_text(["0.7.0.0", "0.6.0.0", "0.5.0.0"], ahead_links),
            ["0.5.0.0", "0.7.0.0"], declared, False, "sem etiqueta v0.6.0.0",
        ),
        (
            "PISO-ZERO-SECOES",
            changelog_text([], [ok_links[0]]),
            tags, declared, False, "PISO",
        ),
        (
            "PISO-ZERO-ETIQUETAS",
            changelog_text(["0.5.0.0"], [ok_links[0], ok_links[2]]),
            [], "0.5.0.0", False, "PISO",
        ),
        (
            "BASE-INCONSISTENTE",
            changelog_text(ok_sections, [ok_links[0], ok_links[1], f"[0.5.0.0]: https://other.invalid/x/tree/v0.5.0.0"]),
            tags, declared, False, "bases diferentes",
        ),
        (
            "LINK-UNRELEASED-AUSENTE",
            changelog_text(ok_sections, [ok_links[1], ok_links[2]]),
            tags, declared, False, "[Unreleased] ausente",
        ),
        (
            "AHEAD-LINK-ANTIGO",
            changelog_text(["0.7.0.0"] + ok_sections, ahead_old_links),
            tags, "0.7.0.0", False, "link [Unreleased] errado",
        ),
        (
            "NAO-AHEAD-LINK-SUPERIOR",
            changelog_text(ok_sections, [ahead_links[0], ok_links[1], ok_links[2]]),
            tags, declared, False, "link [Unreleased] errado",
        ),
    ]


def run_text_control(name, text, tags, declared, expect_ok, word):
    problems = check_changelog(text, tags, declared)
    passed = (not problems) == expect_ok
    if passed and word is not None:
        passed = any(word in problem for problem in problems)
    if passed:
        print(f"selftest: controle {name} OK")
    else:
        print(f"selftest: controle {name} FALHOU (problemas: {problems})", file=sys.stderr)
    return passed


def _git_fixture(path, args):
    subprocess.run(
        [
            "git", "-C", path,
            "-c", f"core.hooksPath={os.devnull}",
            "-c", "user.name=changelog-gate-selftest",
            "-c", "user.email=selftest@changelog-gate.invalid",
            *args,
        ],
        capture_output=True,
        check=True,
    )


def control_shallow_clone_skip(scratch):
    """A real shallow clone with no reachable tag must be a DECLARED skip:
    it prints PULADO and passes, never a silent pass and never a fail."""
    source = os.path.join(scratch, "shallow-source")
    os.makedirs(source)
    _git_fixture(source, ["init", "-q"])
    _git_fixture(source, ["commit", "-q", "--allow-empty", "-m", "fixture 1"])
    _git_fixture(source, ["commit", "-q", "--allow-empty", "-m", "fixture 2"])
    clone = os.path.join(scratch, "shallow-clone")
    subprocess.run(
        ["git", "clone", "--quiet", "--depth", "1", f"file://{source}", clone],
        capture_output=True,
        check=True,
    )
    if not is_shallow(clone):
        print("selftest: controle SHALLOW-CLONE-SKIP FALHOU (fixture nao ficou raso)", file=sys.stderr)
        return False
    buffer = io.StringIO()
    with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
        passed = check_repo(clone)
    output = buffer.getvalue()
    if not passed or "PULADO" not in output:
        print("selftest: controle SHALLOW-CLONE-SKIP FALHOU (clone raso sem etiqueta deve ser PULADO declarado)", file=sys.stderr)
        return False
    if "secoes=" not in output or "etiquetas=0" not in output:
        print("selftest: controle SHALLOW-CLONE-SKIP FALHOU (o pulo nao imprimiu a contagem: GL-40)", file=sys.stderr)
        return False
    print("selftest: controle SHALLOW-CLONE-SKIP OK (clone raso sem etiqueta e pulo declarado, com contagem)")
    return True


def _git_output(path, args):
    return subprocess.run(
        ["git", "-C", path, *args], capture_output=True, text=True, check=True
    ).stdout.strip()


def _init_commit(path):
    os.makedirs(path)
    _git_fixture(path, ["init", "-q"])
    _git_fixture(path, ["commit", "-q", "--allow-empty", "-m", "fixture"])
    return _git_output(path, ["rev-parse", "HEAD"])


def control_shadowed_tag_is_kept(scratch):
    """A branch named like a tag (`v0.5.2.0`) must not make the tag vanish:
    `%(refname:short)` would print `tags/v0.5.2.0` and the tag would be
    dropped without a word. The read must still return 0.5.2.0."""
    repo = os.path.join(scratch, "shadowed-tag")
    head = _init_commit(repo)
    _git_fixture(repo, ["update-ref", "refs/tags/v0.5.2.0", head])
    _git_fixture(repo, ["update-ref", "refs/heads/v0.5.2.0", head])
    try:
        tags = reachable_tag_versions(repo)
    except ValueError as error:
        print(f"selftest: controle SHADOWED-TAG FALHOU (linha de etiqueta ilegivel: {error})", file=sys.stderr)
        return False
    if tags != ["0.5.2.0"]:
        print(f"selftest: controle SHADOWED-TAG FALHOU (etiqueta sombreada sumiu: {tags!r})", file=sys.stderr)
        return False
    print("selftest: controle SHADOWED-TAG OK (ramo de mesmo nome nao esconde a etiqueta)")
    return True


def control_missing_changelog_reproves(scratch):
    """A git repository with a tag and no CHANGELOG.md must REPROVE, and
    the message must name the file."""
    repo = os.path.join(scratch, "no-changelog")
    head = _init_commit(repo)
    _git_fixture(repo, ["update-ref", "refs/tags/v0.1.0.0", head])
    buffer = io.StringIO()
    with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
        passed = check_repo(repo)
    if passed is not False or CHANGELOG_NAME not in buffer.getvalue():
        print("selftest: controle MISSING-CHANGELOG FALHOU (CHANGELOG.md ausente deveria reprovar nomeando o arquivo)", file=sys.stderr)
        return False
    print("selftest: controle MISSING-CHANGELOG OK (CHANGELOG.md ausente reprova e o nome aparece)")
    return True


def _git_not_installed(root, args):
    raise FileNotFoundError(2, "No such file or directory", "git")


def _git_hangs(root, args):
    raise subprocess.TimeoutExpired(["git", *args], GIT_TIMEOUT_S)


def _exit_code_of(function):
    """Runs `function`, returns (exit code, captured text) when it calls
    sys.exit, or (None, text) when it returns."""
    buffer = io.StringIO()
    with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
        try:
            function()
        except SystemExit as exit_request:
            return exit_request.code, buffer.getvalue()
    return None, buffer.getvalue()


def control_missing_git_reproves(scratch):
    """git absent from PATH is a reproof with a clear message, never the
    PULADO used for a directory that is not a repository."""
    code, text = _exit_code_of(lambda: check_repo(scratch, git=_git_not_installed))
    if code != 1 or "git' nao encontrado" not in text:
        print(f"selftest: controle GIT-AUSENTE FALHOU (code={code!r}, deveria ser rc 1 com 'git nao encontrado'; saida: {text!r})", file=sys.stderr)
        return False
    print("selftest: controle GIT-AUSENTE OK (git ausente reprova com rc 1, nunca PULADO)")
    return True


def control_hung_git_reproves(scratch):
    """A git that never answers is a reproof, never a skip."""
    code, text = _exit_code_of(lambda: check_repo(scratch, git=_git_hangs))
    if code != 1 or "nao respondeu" not in text:
        print(f"selftest: controle GIT-TIMEOUT FALHOU (code={code!r}, deveria ser rc 1 com 'nao respondeu'; saida: {text!r})", file=sys.stderr)
        return False
    print("selftest: controle GIT-TIMEOUT OK (git que nao responde reprova, nunca PULADO)")
    return True


def control_git_runs_with_timeout(scratch):
    """Every git call goes through run_git with a timeout set: the
    subprocess call's own keyword arguments are inspected."""
    seen = {}
    real_run = subprocess.run

    def recording_run(args, **kwargs):
        seen.update(kwargs)
        return subprocess.CompletedProcess(args, 0, "", "")

    subprocess.run = recording_run
    try:
        run_git(scratch, ["rev-parse", "--git-dir"])
    finally:
        subprocess.run = real_run
    if seen.get("timeout") != GIT_TIMEOUT_S:
        print(f"selftest: controle GIT-TIMEOUT-ARG FALHOU (timeout passado ao subprocess: {seen.get('timeout')!r})", file=sys.stderr)
        return False
    print(f"selftest: controle GIT-TIMEOUT-ARG OK (run_git passa timeout={GIT_TIMEOUT_S} s)")
    return True


def _clear_readonly_and_retry(func, path, _exc_info):
    for target in (os.path.dirname(path), path):
        if target and os.path.exists(target):
            try:
                os.chmod(target, stat.S_IWRITE | stat.S_IREAD | stat.S_IEXEC)
            except OSError:
                pass
    func(path)


def selftest_main():
    global _SELFTEST_RAN
    _selftest_entry_guard_control()
    _SELFTEST_RAN = True
    scratch = tempfile.mkdtemp(prefix="changelog-tags-selftest-")
    try:
        controls = [
            run_text_control(*control) for control in text_controls()
        ]
        controls.append(control_shallow_clone_skip(scratch))
        controls.append(control_shadowed_tag_is_kept(scratch))
        controls.append(control_missing_changelog_reproves(scratch))
        controls.append(control_missing_git_reproves(scratch))
        controls.append(control_hung_git_reproves(scratch))
        controls.append(control_git_runs_with_timeout(scratch))
        if len(controls) != SELFTEST_EXPECTED_CONTROLS:
            print(
                f"{SCRIPT_NAME} --selftest: FALHOU (piso do selftest: "
                f"{len(controls)} executados, {SELFTEST_EXPECTED_CONTROLS} esperados)",
                file=sys.stderr,
            )
            sys.exit(1)
        if not all(controls):
            print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
            sys.exit(1)
        print(f"{SCRIPT_NAME} --selftest: controles: {len(controls)} executados, "
              f"{SELFTEST_EXPECTED_CONTROLS} esperados - todos OK")
    finally:
        shutil.rmtree(scratch, onerror=_clear_readonly_and_retry, ignore_errors=True)


def main():
    args = sys.argv[1:]
    if args == ["--selftest"]:
        selftest_main()
        return
    if len(args) == 2 and args[0] == "--check":
        if not os.path.isdir(args[1]):
            fail(f"diretorio nao encontrado: {args[1]}")
        if not check_repo(args[1]):
            sys.exit(1)
        return
    fail(f"uso: {SCRIPT_NAME} --check <raiz> | --selftest")


# Set to True by the selftest entry (selftest_main()) right after the entry-guard
# control below passes; read by _check_selftest_ran() once main() is done.
_SELFTEST_RAN = False


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached the selftest (a
    dispatch removed, for example) must not exit 0."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print("check_changelog_matches_tags.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)", file=sys.stderr)
        sys.exit(1)


EXPECTED_MAIN_BLOCK = 'try:\n    main()\nexcept SystemExit as exit_request:\n    if exit_request.code in (None, 0):\n        _check_selftest_ran(sys.argv)\n    raise\n_check_selftest_ran(sys.argv)\n'


def _main_block_wiring_failure():
    """Reads this file's own source with ast and compares the __main__ block,
    statement by statement, with the expected wiring: the guard is a direct
    statement after the main call and another one inside the SystemExit handler.
    Returns None when the wiring matches, otherwise a short description."""
    import ast

    with open(__file__, encoding="utf-8") as handle:
        source = handle.read()
    main_test = ast.dump(ast.parse('__name__ == "__main__"', mode="eval").body)
    blocks = [node for node in ast.parse(source).body
              if isinstance(node, ast.If) and ast.dump(node.test) == main_test]
    if len(blocks) != 1:
        return f"bloco __main__ encontrado {len(blocks)} vez(es), eram 1"
    expected = ast.parse(EXPECTED_MAIN_BLOCK).body
    if [ast.dump(node) for node in blocks[0].body] != [ast.dump(node) for node in expected]:
        return "bloco __main__ difere da fiação esperada (guarda ausente ou em condição)"
    return None


def _selftest_entry_guard_control():
    """In-process control of the guard above: the sentinel is set to False,
    then True, and restored in finally. Exits 1 naming the case on failure."""
    import contextlib
    import io

    cases = (
        ("não rodou", ["check_changelog_matches_tags.py", "--selftest"], False, 1,
         "check_changelog_matches_tags.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)\n"),
        ("rodou", ["check_changelog_matches_tags.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["check_changelog_matches_tags.py"], False, None, ""),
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
        failure = _main_block_wiring_failure()
    if failure:
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos)")


if __name__ == "__main__":
    try:
        main()
    except SystemExit as exit_request:
        # sys.exit(0) or sys.exit(None) inside main() must not skip the guard.
        if exit_request.code in (None, 0):
            _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
