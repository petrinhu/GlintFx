#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_dash_pubdoc.py - CI gate for the house rule against the long
# dash (em dash U+2014 and en dash U+2013 "-") in text this project's own CLAUDE.md
# (project rule, "documento se decide pelo LEITOR") declares written
# for the EXTERNAL consumer, never for us. GODS_LAWS.md L-32 (global)
# already forbids this character in "texto user-facing"; the finding
# this gate closes (docs/decisoes-inbox-tres.md, item DASH-PUBDOC) is
# that the only mechanism enforcing L-32 today lives OUTSIDE this
# repository (~/.claude/hooks/no_mdash.py and
# ~/.claude/githooks/no_mdash_staged.py), classifies "public" by a
# name/folder list that does not know this project's own rule of who
# reads which document, never runs on the server, and does not travel
# with a clone - measured live: docs/api-conventions.md (70 dashes)
# and docs/gl-loop-portability-matrix.md (15) both declare themselves
# written for "a consumer of this library" and neither global hook's
# classifier matches `docs/*.md`.
#
# SAME SHAPE as tests/tools/check_spdx.py (copied on purpose, per the
# leader's decision recorded in docs/decisoes-inbox-tres.md §3.6): a
# portao that enumerates the WHOLE repository via `git ls-files -z`
# (tracked) and `git ls-files -z --others --exclude-standard`
# (untracked, not gitignored), registered as an ordinary, unguarded
# ctest case so it runs inside the SAME ctest invocation the five
# platforms already execute, chained into tools/git-hooks/pre-commit,
# listed in check_precommit_hook_chain.py's REQUIRED_GATES, and
# exercised by tools/preci.sh through the ctest stage it already runs
# (no dedicated preci.sh stanza needed - same as spdx_test/vendor_
# purity_test/readme_volatile_numbers_test, none of which get one
# either).
#
# SCOPE: `.md` and `.txt` files, plus the public C++ headers under
# include/ (`.hpp`, in_scope_dash below), are IN SCOPE at all (documentation
# and free text - never code, build, or config). Every other extension
# is out of scope by construction, not "exempt" (a distinct category:
# exempt is a document THAT IS in scope but declared internal).
#
# EXEMPTIONS - a CLOSED, NAMED enumeration (GODS_LAWS.md GL-40 item 5:
# a small, enumerable exception space is enumerated whole, never
# matched by a directory-wide pattern), decided in docs/decisoes-
# inbox-tres.md §3.6 by the reader each document names under this
# project's own GL-21 ("documento se decide pelo LEITOR"): the
# top-level canon files this project's own CLAUDE.md table already
# lists as leader/agent-facing, plus three closed docs/ prefixes for
# working documents this project writes to itself (plans, decisions,
# audits). A NEGATIVE pattern (public by default, exception named),
# never a positive "public documents" list - the same discipline
# check_spdx.py's own KNOWN_KHRONOS_VENDOR_FILES comment argues for:
# a document born tomorrow with a new name is covered by default,
# which is the exact way the GLOBAL hook's name/folder classifier
# failed here.
#
# Each function below does one thing (GODS_LAWS.md GL-17).

import os
import shutil
import stat
import subprocess
import sys

# GATE-ENV-SWEEP, categoria OUTPUT_ENCODING (TODO.md, mesmo remedio de
# tests/tools/check_measured_parity.py/check_test_parity.py/check_plan_
# scope_diff.py - arquivo inteiro por declaracao, mesma forma nos
# quatro): este script imprime FORBIDDEN_CHARS (os proprios travessoes
# longo, fora de Latin-1) nas suas mensagens de reprovacao e traz o
# mesmo caractere em fixtures do --selftest - print() em modo texto
# estrito quebra com UnicodeEncodeError num console Windows de
# codepage restrita sem este reconfigure.
if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")
if hasattr(sys.stderr, "reconfigure"):
    sys.stderr.reconfigure(encoding="utf-8", errors="backslashreplace")

SCRIPT_NAME = "check_dash_pubdoc.py"
FORBIDDEN_CHARS = ("\u2014", "\u2013")  # em dash, en dash

# Exact top-level filenames this project's own CLAUDE.md ("Autoridade
# documental" table) and GODS_LAWS.md GL-21 ("documento se decide pelo
# LEITOR") already name as written for the leader or for agents
# working on this project, never for the external consumer.
EXEMPT_EXACT = frozenset(
    {
        "GODS_LAWS.md",
        "docs/manuals/CONTRACT.md",
        "docs/manuals/TESTES.md",
        "docs/manuals/AUDITORIAS.md",
        "TODO.md",
        "docs/decisions/DECISOES_AUTONOMAS.md",
        "CLAUDE.md",
        "docs/manuals/DEPLOY_CHECKLIST.md",
        "docs/manuals/ESCOPO.md",
        # GAP measured against docs/decisoes-inbox-tres.md's own closed
        # enumeration (SS3.6): that decision names three docs/ PREFIXES
        # (plano-, decisoes-, auditoria-), but its own SS3.2 fact table
        # already classifies docs/gfss-property-registry-v1.md's reader
        # as "nos (pt-br, especificacao de origem da fatia)" - the
        # SAME internal-reader category the three prefixes exist to
        # cover - and its own SS3.6 marks this exact file as
        # "[INFERENCIA] cai hoje na excecao pelo proprio cabecalho",
        # yet no prefix or exact name in the closed list actually
        # matches "gfss-property-registry-v1.md". Proving this gate
        # red against the real tree (GODS_LAWS.md L-36) surfaced the
        # gap live: without this line the gate also reproves this
        # pt-br, agent-facing spec document, which nobody asked to be
        # translated for the external consumer. Added here as its own
        # EXACT path (never a new prefix - this is one document, not a
        # new open-ended pattern) so the closed-enumeration mechanism
        # itself stays exactly what SS3.6 asked for ("listados
        # explicitamente por caminho ou padrao fechado"). The
        # decision's own warning still holds and is repeated here: the
        # day DOCS-PUB translates this file for the external consumer,
        # this line must be deleted in the SAME commit, or the
        # translated text keeps a false pass.
        "docs/gfss-property-registry-v1.md",
    }
)

# Three closed docs/ prefixes for this project's own working
# documents (plans, decisions, audits) - internal by their own
# declared readership, per docs/decisoes-inbox-tres.md §3.6.
EXEMPT_DOCS_PREFIXES = ("docs/plans/plano-", "docs/decisions/decisoes-", "docs/reviews/auditoria-")


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


# --- classification, closed by construction (GODS_LAWS.md GL-40 item 5) ---


def in_scope(path):
    """Only `.md` and `.txt` are ever in scope - everything else
    (code, build, config, binary) is out of scope by construction,
    never reported as exempt (a distinct category below)."""
    return path.endswith(".md") or path.endswith(".txt")


def in_scope_dash(path):
    """The universe of THIS gate: in_scope() plus the public headers
    under include/. Kept apart from in_scope() on purpose:
    check_docs_count_vocab.py imports in_scope() and its universe must
    not grow with files it was never calibrated against."""
    if in_scope(path):
        return True
    return path.startswith("include/") and path.endswith(".hpp")


def is_exempt(path):
    """path is already known to be in_scope() when this is called."""
    if path in EXEMPT_EXACT:
        return True
    if path.endswith(".md") and any(path.startswith(prefix) for prefix in EXEMPT_DOCS_PREFIXES):
        return True
    return False


# --- enumeration, identical mechanism to check_spdx.py -------------------


def git_ls_files_z(root, extra_args):
    """Runs `git -C root ls-files -z <extra_args>`, decoded via the
    filesystem encoding with surrogateescape - never crashes on a byte
    sequence that is not valid UTF-8. Returns (paths, ok); ok is False
    when git itself failed to run (not a git repository, or git
    missing) - the caller turns that into an explicit, named failure,
    never a silent empty result. DUPLICATED from check_spdx.py's own
    function of the same name (house convention: standalone scripts
    duplicate small helpers instead of sharing a module - see that
    file's own header)."""
    try:
        result = subprocess.run(
            ["git", "-C", root, "ls-files", "-z", *extra_args],
            capture_output=True,
        )
    except FileNotFoundError:
        return [], False
    if result.returncode != 0:
        return [], False
    raw = result.stdout
    if not raw:
        return [], True
    if raw.endswith(b"\0"):
        raw = raw[:-1]
    encoding = sys.getfilesystemencoding()
    paths = [chunk.decode(encoding, errors="surrogateescape") for chunk in raw.split(b"\0")]
    return paths, True


def scanned_files(root):
    """The closed-by-construction universe: every path `git ls-files`
    (tracked) and `git ls-files --others --exclude-standard`
    (untracked, not gitignored) report. Returns (tracked, untracked, ok).
    """
    tracked, ok = git_ls_files_z(root, [])
    if not ok:
        return [], [], False
    untracked, ok = git_ls_files_z(root, ["--others", "--exclude-standard"])
    if not ok:
        return [], [], False
    return tracked, untracked, True


def count_dashes(root, path):
    """Reads root/path as UTF-8 (surrogateescape: a byte sequence that
    is not valid UTF-8 never crashes the gate) and returns the list of
    1-based line numbers containing at least one FORBIDDEN_CHAR, each
    paired with the count on that line. Returns None on an open/read
    failure - fail-closed, the same shape check_spdx.py's
    file_has_header() uses: a file the engine could not open is never
    silently "clean", it is its own, separately reported reason to
    reprove."""
    file_path = os.path.join(root, *path.split("/"))
    try:
        with open(file_path, "r", encoding="utf-8", errors="surrogateescape") as handle:
            lines = handle.readlines()
    except OSError:
        return None
    hits = []
    for line_number, line in enumerate(lines, start=1):
        occurrences = sum(line.count(char) for char in FORBIDDEN_CHARS)
        if occurrences:
            hits.append((line_number, occurrences))
    return hits


# --- checking --------------------------------------------------------------


def check_dash_pubdoc(root):
    tracked, untracked, ok = scanned_files(root)
    if not ok:
        print(
            f"{SCRIPT_NAME}: 'git ls-files' falhou em '{root}' (nao e "
            "repositorio git, ou git indisponivel) - varredura recusada, "
            "nunca presumida vazia",
            file=sys.stderr,
        )
        return False

    total_count = len(tracked) + len(untracked)
    if total_count == 0:
        print(f"{SCRIPT_NAME}: varredura vazia (0 arquivos rastreados ou nao rastreados)", file=sys.stderr)
        return False

    entries = [(p, False) for p in tracked] + [(p, True) for p in untracked]

    in_scope_count = 0
    exempt_count = 0
    analyzed_count = 0
    failed = []
    offenders = []  # (path, [(line, count), ...], is_untracked)

    symlink_skipped = 0
    # Only a symbolic link to a DIRECTORY is skipped: open() refuses it and a
    # directory is not a file to judge. A link to a FILE, or a broken link,
    # is followed and judged exactly as origin/main judged it.
    for path, is_untracked in entries:
        if os.path.islink(os.path.join(root, *path.split("/"))) and os.path.isdir(os.path.join(root, *path.split("/"))):
            symlink_skipped += 1
            continue
        if not in_scope_dash(path):
            continue
        in_scope_count += 1
        if is_exempt(path):
            exempt_count += 1
            continue
        hits = count_dashes(root, path)
        if hits is None:
            failed.append(path)
            continue
        analyzed_count += 1
        if hits:
            offenders.append((path, hits, is_untracked))

    if in_scope_count == 0:
        print(
            f"{SCRIPT_NAME}: varredura vazia (0 arquivo .md/.txt entre "
            f"{total_count} rastreado(s)/nao-rastreado(s))",
            file=sys.stderr,
        )
        return False

    if symlink_skipped:
        print(
            f"{SCRIPT_NAME}: {symlink_skipped} vinculo(s) simbolico(s) para diretorio fora da "
            "varredura (nao e arquivo)"
        )
    if failed:
        print(
            f"{SCRIPT_NAME}: varredura incompleta - {len(failed)} "
            f"arquivo(s) recusaram abrir, {analyzed_count}/{in_scope_count - exempt_count} "
            "analisados (GODS_LAWS.md GL-40 fail-closed):",
            file=sys.stderr,
        )
        for path in failed:
            print(f"{SCRIPT_NAME}: {root}/{path}: open refused", file=sys.stderr)
        if offenders:
            _print_offenders(root, offenders)
        return False

    if offenders:
        total_occurrences = sum(count for _, hits, _ in offenders for _, count in hits)
        print(
            f"{SCRIPT_NAME}: PROIBIDO (GODS_LAWS.md L-32, este projeto CLAUDE.md "
            f"'Autoridade documental'): {total_occurrences} travessao(oes) longo(s) "
            f"(U+2014 ou U+2013) em {len(offenders)} documento(s) publico(s):",
            file=sys.stderr,
        )
        _print_offenders(root, offenders)
        return False

    print(
        f"{SCRIPT_NAME}: 0 travessao(oes) (U+2014/U+2013) em documento publico "
        f"({in_scope_count} documento(s) no universo, {exempt_count} isento(s), "
        f"{analyzed_count} analisado(s), {len(tracked)} rastreado(s), "
        f"{len(untracked)} nao rastreado(s))"
    )
    return True


def _print_offenders(root, offenders):
    for path, hits, is_untracked in offenders:
        suffix = " (nao rastreado)" if is_untracked else ""
        occurrence_count = sum(count for _, count in hits)
        lines_text = ", ".join(f"linha {line} ({count}x)" for line, count in hits)
        print(f"{SCRIPT_NAME}: {root}/{path}{suffix}: {occurrence_count} travessao(oes) - {lines_text}", file=sys.stderr)


# --- real mode -----------------------------------------------------------


def real_main(args):
    if len(args) != 1:
        fail("usage: check_dash_pubdoc.py <repo-root-directory>")
    root = args[0]
    if not os.path.isdir(root):
        fail(f"directory not found: {root}")
    if not check_dash_pubdoc(root):
        fail("travessao (U+2014 ou U+2013) em documento publico nao isento (ver mensagem acima)")


# --- selftest fixtures and controls -----------------------------------


def make_scratch_workdir():
    # Imported here, on the --selftest path only, so the check mode of
    # this gate still runs when the file is copied and called on its own.
    # The import comes before anything is created: a copy without the
    # sibling module fails here and leaves nothing in the temporary folder.
    import selftest_git_fence

    return selftest_git_fence.make_fenced_scratch_dir("glintfx-dash-pubdoc-selftest-")


def _clear_readonly_and_retry(func, path, _exc_info_or_exc):
    """DUPLICATED from check_spdx.py's own function of the same name -
    see that file's header on the house convention, and check_dep_
    zero.py's own comment on why BOTH the failing path and its parent
    need the chmod (Windows blocks on the FILE's own read-only
    attribute; POSIX blocks on the PARENT directory's write bit)."""
    for target in (os.path.dirname(path), path):
        if target and os.path.exists(target):
            try:
                os.chmod(target, stat.S_IWRITE | stat.S_IREAD | stat.S_IEXEC)
            except OSError:
                pass
    func(path)


def remove_tree_tolerant(path, ignore_errors=False):
    """DUPLICATED from check_spdx.py's own function of the same name -
    see that file's header for the full measured account of why plain
    shutil.rmtree(ignore_errors=True) is not enough on Windows."""
    if not os.path.exists(path):
        return
    kwargs = {"onexc": _clear_readonly_and_retry} if sys.version_info >= (3, 12) else {"onerror": _clear_readonly_and_retry}
    try:
        shutil.rmtree(path, **kwargs)
    except OSError:
        if not ignore_errors:
            raise


def init_fixture_repo(root):
    os.makedirs(root, exist_ok=True)
    subprocess.run(["git", "-C", root, "init", "-q"], check=True)
    subprocess.run(["git", "-C", root, "config", "user.email", "selftest@check-dash-pubdoc.invalid"], check=True)
    subprocess.run(["git", "-C", root, "config", "user.name", "check_dash_pubdoc selftest"], check=True)


def track_all(root):
    subprocess.run(["git", "-C", root, "add", "-A"], check=True)


def write_file(root, relative_path, content):
    full_path = os.path.join(root, *relative_path.split("/"))
    os.makedirs(os.path.dirname(full_path), exist_ok=True)
    with open(full_path, "w", encoding="utf-8") as handle:
        handle.write(content)


class Capture:
    def __init__(self, result, text):
        self.result = result
        self.text = text


def capture_stderr(callable_):
    import contextlib
    import io

    buffer = io.StringIO()
    with contextlib.redirect_stderr(buffer):
        result = callable_()
    return Capture(result, buffer.getvalue())


# Positive fixture: clean public doc, exempt canon file WITH a dash
# (must not be charged), non-.md/.txt file with a dash (out of scope,
# must not be charged either).
def make_positive_fixture(root):
    write_file(root, "docs/api-conventions.md", "# api\n\nNo dash here, only a comma, and a period.\n")
    write_file(root, "GODS_LAWS.md", "Lei interna com travessao — permitido aqui, leitor e' o proprio time.\n")
    write_file(root, "docs/plans/plano-onda.md", "Plano interno com travessao — tambem permitido.\n")
    write_file(root, "src/foo.cpp", "// comentario com travessao \u2014 fora de escopo, nao e .md/.txt\n")
    write_file(root, "src/privado.hpp", "// header privado com travessao \u2014 fora de escopo\n")
    write_file(root, "include/glintfx/limpo.hpp", "// header publico limpo\n")
    track_all(root)


def selftest_positive_control(scratch):
    root = os.path.join(scratch, "positive")
    init_fixture_repo(root)
    make_positive_fixture(root)
    if check_dash_pubdoc(root):
        print(
            "selftest: controle POSITIVO OK (doc publico limpo passa; "
            "GODS_LAWS.md e docs/plans/plano-*.md com travessao nao sao cobrados; "
            "src/foo.cpp com travessao fora de escopo nao e cobrado)"
        )
        return True
    print("selftest: controle POSITIVO FALHOU", file=sys.stderr)
    return False


def selftest_negative_control(scratch):
    root = os.path.join(scratch, "negative")
    init_fixture_repo(root)
    make_positive_fixture(root)
    write_file(root, "docs/gl-loop-portability-matrix.md", "Linha limpa.\nLinha com travessao — aqui, duas vezes — nesta linha.\n")
    track_all(root)

    output = capture_stderr(lambda: check_dash_pubdoc(root))
    if output.result:
        print("selftest: controle NEGATIVO FALHOU (deveria ter reprovado docs/gl-loop-portability-matrix.md)", file=sys.stderr)
        return False

    ok = True
    if "docs/gl-loop-portability-matrix.md" not in output.text:
        print("selftest: controle NEGATIVO FALHOU (nao citou o arquivo ofensor)", file=sys.stderr)
        ok = False
    if "linha 2 (2x)" not in output.text:
        print("selftest: controle NEGATIVO FALHOU (nao contou as 2 ocorrencias na linha 2)", file=sys.stderr)
        ok = False
    # "GODS_LAWS.md" nao entra nesta lista: a propria mensagem de
    # reprovacao cita "GODS_LAWS.md L-32" (a lei, nao o arquivo), entao
    # o nome aparece no texto de qualquer reprovacao por construcao -
    # nao seria um teste do isento, seria um falso-positivo do proprio
    # selftest. O isento GODS_LAWS.md ja e' coberto por
    # selftest_positive_control (onde ele tem travessao e o controle
    # POSITIVO exige que o portao ainda passe).
    for isento in ("docs/plans/plano-onda.md", "src/foo.cpp", "src/privado.hpp"):
        if isento in output.text:
            print(f"selftest: controle NEGATIVO FALHOU (cobrou '{isento}', que deveria estar isento/fora de escopo)", file=sys.stderr)
            ok = False
    if ok:
        print("selftest: controle NEGATIVO OK (arquivo ofensor citado com a linha e a contagem certas, nada isento cobrado)")
    return ok


def selftest_exempt_exact_boundary_control(scratch):
    """Dois quase-isentos, nenhum dos dois o isento exato, precisam
    ser cobrados - a mesma disciplina de casamento exato de caminho
    que check_spdx.py's own comment exige (README.md nao esconde
    README.md.bak): 'docs/plans/planoZZZ.md' nao comeca com o prefixo
    'docs/plans/plano-' (falta o hifen logo apos 'plano'), e 'sub/TODO.md'
    tem o MESMO nome de arquivo que o isento exato 'TODO.md', mas em
    outro caminho - EXEMPT_EXACT casa o CAMINHO inteiro, nunca so o
    nome final."""
    root = os.path.join(scratch, "exempt_boundary")
    init_fixture_repo(root)
    write_file(root, "docs/plans/planoZZZ.md", "Nao comeca com 'docs/plans/plano-', deve ser cobrado — aqui.\n")
    write_file(root, "sub/TODO.md", "Mesmo nome do isento exato, caminho diferente, deve ser cobrado — aqui.\n")
    track_all(root)

    output = capture_stderr(lambda: check_dash_pubdoc(root))
    if output.result:
        print("selftest: controle EXEMPT-BOUNDARY FALHOU (deveria ter reprovado os dois arquivos)", file=sys.stderr)
        return False
    ok = True
    for exigido in ("docs/plans/planoZZZ.md", "sub/TODO.md"):
        if exigido not in output.text:
            print(f"selftest: controle EXEMPT-BOUNDARY FALHOU (nao citou '{exigido}')", file=sys.stderr)
            ok = False
    if ok:
        print("selftest: controle EXEMPT-BOUNDARY OK (quase-isento por prefixo e por nome-em-outro-caminho, nenhum dos dois e o isento exato, continuam exigindo)")
    return ok


def selftest_empty_scan_control(scratch):
    root = os.path.join(scratch, "empty")
    init_fixture_repo(root)
    write_file(root, "src/only.cpp", "int f();\n")
    track_all(root)

    output = capture_stderr(lambda: check_dash_pubdoc(root))
    if output.result:
        print("selftest: controle de VARREDURA VAZIA FALHOU (repo sem .md/.txt deveria ter sido recusado)", file=sys.stderr)
        return False
    if "varredura vazia" not in output.text:
        print("selftest: controle de VARREDURA VAZIA FALHOU (recusou, mas nao disse 'varredura vazia')", file=sys.stderr)
        return False
    print("selftest: controle de VARREDURA VAZIA OK (repo sem nenhum .md/.txt recusado)")
    return True


def selftest_not_a_repo_control(scratch):
    root = os.path.join(scratch, "not_a_repo")
    write_file(root, "README.md", "sem repo git por baixo\n")

    output = capture_stderr(lambda: check_dash_pubdoc(root))
    if output.result:
        print("selftest: controle de NAO-E-REPO FALHOU (diretorio sem .git deveria ter sido recusado)", file=sys.stderr)
        return False
    if "nao e" not in output.text or "repositorio git" not in output.text:
        print("selftest: controle de NAO-E-REPO FALHOU (recusou, mas nao disse o motivo)", file=sys.stderr)
        return False
    print("selftest: controle de NAO-E-REPO OK (diretorio sem .git recusado, nao presumido vazio)")
    return True


def selftest_untracked_control(scratch):
    """GATE-SPDX-UNTRACKED's same fix, proved here too: um arquivo
    criado e nunca `git add`ado precisa ser cobrado igual, nao invisivel
    ate ser staged."""
    root = os.path.join(scratch, "untracked")
    init_fixture_repo(root)
    write_file(root, "README.md", "limpo\n")
    track_all(root)
    write_file(root, "docs/novo-doc-publico.md", "Travessao — aqui, nunca staged.\n")

    output = capture_stderr(lambda: check_dash_pubdoc(root))
    if output.result:
        print("selftest: controle UNTRACKED FALHOU (arquivo nao rastreado com travessao deveria reprovar)", file=sys.stderr)
        return False
    if "docs/novo-doc-publico.md" not in output.text or "nao rastreado" not in output.text:
        print("selftest: controle UNTRACKED FALHOU (nao citou o arquivo nao rastreado como tal)", file=sys.stderr)
        return False
    print("selftest: controle UNTRACKED OK (arquivo nunca staged foi cobrado e marcado 'nao rastreado')")
    return True


def selftest_dash_kinds_control(scratch):
    """Os dois travessoes (U+2014 e U+2013), em .md e em include/*.hpp,
    sao cobrados; header privado em src/ nao. Prova que o en-dash e o
    cabecalho publico entraram no portao, e que o escopo nao vazou."""
    root = os.path.join(scratch, "dash_kinds")
    init_fixture_repo(root)
    write_file(root, "README.md", "limpo\n")
    write_file(root, "docs/en-no-md.md", "Faixa 1990–1995 aqui.\n")
    write_file(root, "docs/em-no-md.md", "Pausa — aqui.\n")
    write_file(root, "include/glintfx/en-no-hpp.hpp", "// faixa 1–2 aqui\n")
    write_file(root, "include/glintfx/em-no-hpp.hpp", "// pausa — aqui\n")
    write_file(root, "src/privado.hpp", "// pausa — header privado, fora de escopo\n")
    track_all(root)

    output = capture_stderr(lambda: check_dash_pubdoc(root))
    if output.result:
        print("selftest: controle DASH-KINDS FALHOU (deveria ter reprovado os quatro arquivos)", file=sys.stderr)
        return False
    ok = True
    for exigido in ("docs/en-no-md.md", "docs/em-no-md.md", "include/glintfx/en-no-hpp.hpp", "include/glintfx/em-no-hpp.hpp"):
        if exigido not in output.text:
            print(f"selftest: controle DASH-KINDS FALHOU (nao citou '{exigido}')", file=sys.stderr)
            ok = False
    if "src/privado.hpp" in output.text:
        print("selftest: controle DASH-KINDS FALHOU (cobrou src/privado.hpp, header privado fora de escopo)", file=sys.stderr)
        ok = False
    if ok:
        print("selftest: controle DASH-KINDS OK (en-dash e em-dash, em .md e em include/*.hpp, cobrados; src/ fora de escopo)")
    return ok


def selftest_symlink_dir_control(scratch):
    # GATE-SYMLINK-ENUMERATION (fatia 1): a link to a directory with a
    # document extension is skipped and declared, never opened.
    root = os.path.join(scratch, "symlink-dir")
    init_fixture_repo(root)
    write_file(root, "docs/clean.md", "texto limpo, sem travessao\n")
    os.makedirs(os.path.join(root, "build-target"))
    os.symlink("build-target", os.path.join(root, "tracked-link.md"))
    track_all(root)
    os.symlink("build-target", os.path.join(root, "untracked-link.md"))

    # The skipped-link count is printed on stdout, so both streams are
    # captured here (capture_stderr() only takes stderr).
    import contextlib
    import io
    import types

    buffer = io.StringIO()
    with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
        result = check_dash_pubdoc(root)
    output = types.SimpleNamespace(result=result, text=buffer.getvalue())
    if not output.result:
        print("selftest: controle SYMLINK-DIR FALHOU (vinculo para diretorio com extensao de documento deveria ser pulado, e o repo passar)", file=sys.stderr)
        print(output.text, file=sys.stderr)
        return False
    if "open refused" in output.text:
        print("selftest: controle SYMLINK-DIR FALHOU (o vinculo para diretorio foi aberto como arquivo)", file=sys.stderr)
        return False
    if "2 vinculo(s) simbolico(s)" not in output.text:
        print("selftest: controle SYMLINK-DIR FALHOU (vinculos pulados nao foram declarados com contagem)", file=sys.stderr)
        return False
    print("selftest: controle SYMLINK-DIR OK (vinculo para diretorio com extensao de documento, rastreado e nao, pulado e declarado)")
    return True


def selftest_symlink_file_control(scratch):
    # GATE-SYMLINK-ENUMERATION (fatia 1, refinamento): a symbolic link
    # to a FILE is still a document to judge. Its target lives outside
    # the repo and carries a forbidden em-dash: it must still be reproved.
    root = os.path.join(scratch, "symlink-file")
    init_fixture_repo(root)
    write_file(root, "README.md", "texto limpo, sem travessao\n")
    write_file(scratch, "symlink-file-target/doc.md", "Pausa \u2014 aqui.\n")
    os.symlink("../symlink-file-target/doc.md", os.path.join(root, "doc-link.md"))
    track_all(root)

    output = capture_stderr(lambda: check_dash_pubdoc(root))
    if output.result:
        print("selftest: controle SYMLINK-ARQUIVO FALHOU (vinculo para documento com travessao deveria ser reprovado, o alvo nao pode sumir da varredura)", file=sys.stderr)
        return False
    if "doc-link.md" not in output.text:
        print("selftest: controle SYMLINK-ARQUIVO FALHOU (reprovou, mas nao citou doc-link.md)", file=sys.stderr)
        return False
    if "vinculo(s) simbolico(s)" in output.text:
        print("selftest: controle SYMLINK-ARQUIVO FALHOU (vinculo para arquivo foi pulado e declarado como fora da varredura)", file=sys.stderr)
        return False
    print("selftest: controle SYMLINK-ARQUIVO OK (vinculo para documento com travessao, alvo fora do repo, continua reprovado)")
    return True


def selftest_main():
    _selftest_entry_guard_control()
    scratch = make_scratch_workdir()
    try:
        controls = [
            selftest_positive_control(scratch),
            selftest_negative_control(scratch),
            selftest_exempt_exact_boundary_control(scratch),
            selftest_empty_scan_control(scratch),
            selftest_not_a_repo_control(scratch),
            selftest_untracked_control(scratch),
            selftest_dash_kinds_control(scratch),
            selftest_symlink_dir_control(scratch),
            selftest_symlink_file_control(scratch),
        ]
    finally:
        remove_tree_tolerant(scratch, ignore_errors=True)
    if not all(controls):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    print(f"{SCRIPT_NAME} --selftest: os {len(controls)} controles OK")


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    else:
        real_main(args)


# Set to True only by _selftest_entry_guard_control() when its controls pass, the first statement of
# selftest_main(). _check_selftest_ran() reads it once main() is done: a --selftest that never reached selftest_main() exits 1.
_SELFTEST_RAN = False

# The __main__ block as it must stand in this file; the control compares its ast.dump with the real one.
_MAIN_BLOCK_SOURCE = '''\
if __name__ == "__main__":
    try:
        main()
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
'''


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached selftest_main() (a dispatch
    removed, or arguments refused) must not exit with the status of the refusal."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print("check_dash_pubdoc.py: FALHOU: --selftest não rodou o selftest "
              "(o main não o despachou ou recusou os argumentos)", file=sys.stderr)
        sys.exit(1)


def _wiring_mismatch():
    """Reads this file with ast. Returns None when the wiring is the expected one, else the reason:
    (1) exactly one top-level `if __name__ == "__main__"` block, equal to _MAIN_BLOCK_SOURCE, so the
    guard is a direct statement on the normal exit and on the SystemExit handler; (2) selftest_main()
    calls the control as its first statement."""
    import ast

    with open(__file__, encoding="utf-8") as own:
        tree = ast.parse(own.read())
    expected = ast.parse(_MAIN_BLOCK_SOURCE).body[0]
    same_test = [node for node in tree.body
                 if isinstance(node, ast.If) and ast.dump(node.test) == ast.dump(expected.test)]
    if len(same_test) != 1:
        return f"o __main__ tem {len(same_test)} blocos, esperado 1"
    if ast.dump(same_test[0]) != ast.dump(expected):
        return "o bloco __main__ não é o esperado: a guarda falta ou não é chamada em todos os ramos"
    entries = [node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == "selftest_main"]
    if len(entries) != 1 or not entries[0].body:
        return "selftest_main() ausente ou vazio"
    control_call = ast.dump(ast.parse("_selftest_entry_guard_control()").body[0])
    if ast.dump(entries[0].body[0]) != control_call:
        return "selftest_main() não chama o controle como primeira instrução"
    return None


def _selftest_entry_guard_control():
    """GUARDA DA ENTRADA, in process (no child process): the guard fires on the argv cases
    below, and the wiring of this file is the expected one. Exits 1 naming the control."""
    import contextlib
    import io

    cases = (
        ("não rodou", ["check_dash_pubdoc.py", "--selftest"], False, 1,
         "check_dash_pubdoc.py: FALHOU: --selftest não rodou o selftest "
         "(o main não o despachou ou recusou os argumentos)\n"),
        ("rodou", ["check_dash_pubdoc.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["check_dash_pubdoc.py"], False, None, ""),
        ("--selftest só no lugar do nome do script", ["--selftest"], False, None, ""),
    )
    saved = globals()["_SELFTEST_RAN"]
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
        failure = _wiring_mismatch()
    if failure:
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    globals()["_SELFTEST_RAN"] = True
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e a fiação do __main__)")


if __name__ == "__main__":
    try:
        main()
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
