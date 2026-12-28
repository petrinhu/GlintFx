#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_dup_laws.py - CI gate for the mitigation proposed in
# /var/tmp/glintfx-plan/separacao-leis-escopo.md section 5, applied in
# 26/08/2026 (fase 2 da separacao LEI/ESCOPO, ordem do lider: "As god
# laws sao leis minhas para voce executar ao fazer o projeto, nao
# decisoes sobre o projeto").
#
# PORT of the former tests/tools/check_dup_laws.sh (POSIX sh), retired
# in the same fatia that wrote this file (GATE-TREE-PARITY, GODS_LAWS.md
# GL-04, decisao do lider: "O comportamento deve ser igual em qualquer
# OS" - the sh version was if(UNIX)-guarded in tests/CMakeLists.txt, so
# GODS_LAWS.md/ESCOPO.md drift was never checked on the Windows CI job,
# even though the check itself is plain text comparison with no
# Unix-specific mechanism behind it). Registered here, unguarded, as an
# ordinary ctest case - the same shape check_layers.py and
# check_vendor_purity.py already proved works on all five platforms.
#
# GODS_LAWS.md e ESCOPO.md tem blocos DUPLICADOS por inteiro (nao
# ponteiro): as leis GL-05 e GL-07 por decisao explicita do lider (as
# duas opcoes apresentadas a ele diziam que duas copias divergem se so
# uma for editada, e ele escolheu duplicar mesmo assim), e GL-06, GL-19,
# GL-22, GL-26 e a LEI ZERO por duvida GENUINA de classificacao do
# orquestrador (regra aplicada: "onde houver duvida, DUPLICA", para o
# lider poder desfazer depois sem perder nada).
#
# Cada bloco duplicado e envolvido, nos DOIS arquivos, por um par de
# ancoras identicas:
#
#   <!-- DUP-BLOCK:ID:START -->
#   ...texto...
#   <!-- DUP-BLOCK:ID:END -->
#
# Este portao prova que as duas copias de cada ID continuam byte a
# byte iguais. Se um dia divergirem (alguem editou um lado e esqueceu
# do outro), ele reprova.
#
# Aplica GODS_LAWS.md GL-40 (piso de varredura nao-vazia) em DUAS
# camadas: (a) zero blocos encontrados em QUALQUER um dos dois
# arquivos e' reprovacao, nunca sucesso silencioso; (b) o conjunto de
# IDs tem de ser o MESMO nos dois arquivos - um ID que existe so de um
# lado (ancora apagada, renomeada, ou copia esquecida ao criar bloco
# novo) tambem reprova, mesmo que os blocos que EXISTEM nos dois
# batam.
#
# Usage:
#   check_dup_laws.py <repo-root-directory>
#   check_dup_laws.py --selftest
#
# --selftest runs the four original controls and the seventeen verdict
# controls listed in SELFTEST_EXPECTED_CONTROLS, against throwaway fixtures
# under tempfile.mkdtemp, never against the tracked tree.
#
# Each function below does one thing (GODS_LAWS.md GL-17).

import difflib
import os
import re
import shutil
import sys
import tempfile

SCRIPT_NAME = "check_dup_laws.py"

_ANCHOR_START_RE = re.compile(r"<!-- DUP-BLOCK:([A-Za-z0-9_-]+):START -->")


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


# --- extracao ----------------------------------------------------------


def block_ids(text):
    """Lists the block IDs present in a file's text, one per START
    anchor, in the order they appear. Matches only START - END pairing
    is verified in block_text() below.
    """
    return _ANCHOR_START_RE.findall(text)


def block_text(lines, block_id):
    """Extracts the text of ONE block (between its two anchors),
    excluding the anchor lines themselves - mirrors the sh version's
    own `sed -n '/START/,/END/p' | sed '1d;$d'` LINE-based semantics
    exactly (not a substring slice): find the START anchor's line
    index and the END anchor's line index, then join every line
    strictly between them. Returns None if the ID's START/END pair is
    not found. Operating on lines (not raw text) means trailing/
    leading blank lines INSIDE a block are preserved, never collapsed
    by a blanket strip - a divergence made only of blank lines would
    otherwise be masked, which the sh version's own line-based sed
    never allowed either.
    """
    start_marker = f"<!-- DUP-BLOCK:{block_id}:START -->"
    end_marker = f"<!-- DUP-BLOCK:{block_id}:END -->"
    start_i = None
    end_i = None
    for i, line in enumerate(lines):
        if start_i is None and start_marker in line:
            start_i = i
        elif start_i is not None and end_i is None and end_marker in line:
            end_i = i
            break
    if start_i is None or end_i is None:
        return None
    return "\n".join(lines[start_i + 1:end_i])


def sorted_unique(ids):
    return sorted(set(ids))


# --- checagem ------------------------------------------------------------


def check_dup_laws(gods_laws_path, escopo_path):
    """Mirrors check_dup_laws.sh's own check_dup_laws() shell function.
    Returns True (pass, prints the ok summary to stdout) or False
    (reprove, prints diagnostics to stderr) - never raises for an
    ordinary reprove.
    """
    with open(gods_laws_path, "r", encoding="utf-8", errors="replace") as handle:
        gods_laws_text = handle.read()
    with open(escopo_path, "r", encoding="utf-8", errors="replace") as handle:
        escopo_text = handle.read()
    gods_laws_lines = gods_laws_text.splitlines()
    escopo_lines = escopo_text.splitlines()

    ids_a = block_ids(gods_laws_text)
    ids_b = block_ids(escopo_text)

    if not ids_a and not ids_b:
        print(
            f"{SCRIPT_NAME}: varredura vazia (0 blocos DUP-BLOCK em qualquer um dos dois arquivos)",
            file=sys.stderr,
        )
        return False

    sorted_a = sorted_unique(ids_a)
    sorted_b = sorted_unique(ids_b)

    if sorted_a != sorted_b:
        print(
            f"{SCRIPT_NAME}: CONJUNTO DE IDs DIVERGENTE entre '{gods_laws_path}' e '{escopo_path}':",
            file=sys.stderr,
        )
        print(f"  IDs em {gods_laws_path}:", file=sys.stderr)
        for i in sorted_a:
            print(f"    - {i}", file=sys.stderr)
        print(f"  IDs em {escopo_path}:", file=sys.stderr)
        for i in sorted_b:
            print(f"    - {i}", file=sys.stderr)
        return False

    mismatch = False
    for block_id in sorted_a:
        text_a = block_text(gods_laws_lines, block_id)
        text_b = block_text(escopo_lines, block_id)
        if text_a != text_b:
            print(f"{SCRIPT_NAME}: bloco '{block_id}' DIVERGE entre os dois arquivos:", file=sys.stderr)
            diff = difflib.unified_diff(
                (text_a or "").splitlines(keepends=True),
                (text_b or "").splitlines(keepends=True),
                fromfile=gods_laws_path,
                tofile=escopo_path,
            )
            sys.stderr.writelines(diff)
            mismatch = True

    if mismatch:
        return False

    print(f"{SCRIPT_NAME}: {len(sorted_a)} bloco(s) duplicado(s) comparados, 0 divergencias")
    return True


# --- modo real -----------------------------------------------------------


def real_main(args):
    if len(args) != 1:
        fail("usage: check_dup_laws.py <repo-root-directory>")
    root = args[0]
    if not os.path.isdir(root):
        fail(f"directory not found: {root}")
    gods_laws = os.path.join(root, "GODS_LAWS.md")
    escopo = os.path.join(root, "docs", "manuals", "ESCOPO.md")
    if not os.path.isfile(gods_laws):
        fail(f"arquivo nao encontrado: {gods_laws}")
    if not os.path.isfile(escopo):
        fail(f"arquivo nao encontrado: {escopo}")
    if not check_dup_laws(gods_laws, escopo):
        fail("blocos duplicados divergiram ou conjunto de IDs nao bate (ver mensagem acima)")


# --- fixtures e controles do --selftest -----------------------------------


def make_scratch_workdir():
    # A hand written Unix path does not exist on every platform (Windows
    # has no /tmp). dir=os.environ.get("TMPDIR") without a hardcoded
    # fallback lets tempfile.mkdtemp fall through to gettempdir(), which
    # already checks TMPDIR/TEMP/TMP and then the platform default.
    return tempfile.mkdtemp(prefix="glintfx-dup-laws-selftest-", dir=os.environ.get("TMPDIR"))


def _make_capture():
    import contextlib
    import io

    class _Captured:
        __slots__ = ("result", "text")

        def __init__(self, result, text):
            self.result = result
            self.text = text

    def capture(fn):
        buffer = io.StringIO()
        with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
            result = fn()
        return _Captured(result, buffer.getvalue())

    return capture


# Positive control: two files with two identical blocks each. Expected:
# passes, citing "2 bloco(s)".
def selftest_positive_control(scratch, capture):
    a = os.path.join(scratch, "positive_a.md")
    b = os.path.join(scratch, "positive_b.md")
    fixture = (
        "# doc\n\n"
        "<!-- DUP-BLOCK:ALPHA:START -->\n"
        "texto identico alpha\n"
        "<!-- DUP-BLOCK:ALPHA:END -->\n\n"
        "<!-- DUP-BLOCK:BETA:START -->\n"
        "texto identico beta\n"
        "com duas linhas\n"
        "<!-- DUP-BLOCK:BETA:END -->\n"
    )
    with open(a, "w", encoding="utf-8") as handle:
        handle.write(fixture.replace("# doc", "# doc A"))
    with open(b, "w", encoding="utf-8") as handle:
        handle.write(fixture.replace("# doc", "# doc B"))

    outcome = capture(lambda: check_dup_laws(a, b))
    if outcome.result and "2 bloco(s)" in outcome.text:
        print("selftest: controle POSITIVO OK (dois blocos identicos aprovados)")
        return True
    print("selftest: controle POSITIVO FALHOU", file=sys.stderr)
    print(outcome.text, file=sys.stderr)
    return False


# Negative control: same ID pair, one block diverges by one word.
# Expected: reproves, citing the divergent ID.
def selftest_negative_control(scratch, capture):
    a = os.path.join(scratch, "negative_a.md")
    b = os.path.join(scratch, "negative_b.md")
    with open(a, "w", encoding="utf-8") as handle:
        handle.write("<!-- DUP-BLOCK:GAMMA:START -->\nversao original do texto\n<!-- DUP-BLOCK:GAMMA:END -->\n")
    with open(b, "w", encoding="utf-8") as handle:
        handle.write("<!-- DUP-BLOCK:GAMMA:START -->\nversao EDITADA do texto\n<!-- DUP-BLOCK:GAMMA:END -->\n")

    outcome = capture(lambda: check_dup_laws(a, b))
    if outcome.result:
        print("selftest: controle NEGATIVO FALHOU (bloco divergente foi aprovado)", file=sys.stderr)
        return False
    if "GAMMA" not in outcome.text:
        print("selftest: controle NEGATIVO FALHOU (reprovou, mas nao citou o ID GAMMA)", file=sys.stderr)
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle NEGATIVO OK (bloco divergente reprovado e citado)")
    return True


# Empty-scan floor: neither file has any DUP-BLOCK at all. Expected:
# reproves with "varredura vazia" in the message.
def selftest_empty_scan_control(scratch, capture):
    a = os.path.join(scratch, "empty_a.md")
    b = os.path.join(scratch, "empty_b.md")
    with open(a, "w", encoding="utf-8") as handle:
        handle.write("# doc sem blocos\n")
    with open(b, "w", encoding="utf-8") as handle:
        handle.write("# outro doc sem blocos\n")

    outcome = capture(lambda: check_dup_laws(a, b))
    if outcome.result:
        print(
            "selftest: controle de VARREDURA VAZIA FALHOU (dois arquivos sem bloco algum deveriam reprovar)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    if "varredura vazia" not in outcome.text:
        print(
            "selftest: controle de VARREDURA VAZIA FALHOU (recusou, mas nao disse 'varredura vazia')",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle de VARREDURA VAZIA OK")
    return True


# Divergent ID set: a block exists ONLY in one of the two files (a
# deleted anchor, or a copy forgotten when a new block was created).
# Expected: reproves, even though the block that DOES exist in both is
# identical - the control the "only what exists in both" comparison
# alone would NEVER catch.
def selftest_id_set_mismatch_control(scratch, capture):
    a = os.path.join(scratch, "mismatch_a.md")
    b = os.path.join(scratch, "mismatch_b.md")
    with open(a, "w", encoding="utf-8") as handle:
        handle.write(
            "<!-- DUP-BLOCK:DELTA:START -->\nbloco presente nos dois, identico\n<!-- DUP-BLOCK:DELTA:END -->\n\n"
            "<!-- DUP-BLOCK:SO_EM_A:START -->\neste bloco so existe no arquivo A\n<!-- DUP-BLOCK:SO_EM_A:END -->\n"
        )
    with open(b, "w", encoding="utf-8") as handle:
        handle.write("<!-- DUP-BLOCK:DELTA:START -->\nbloco presente nos dois, identico\n<!-- DUP-BLOCK:DELTA:END -->\n")

    outcome = capture(lambda: check_dup_laws(a, b))
    if outcome.result:
        print(
            "selftest: controle de CONJUNTO DE IDs FALHOU (bloco so-em-A deveria ter reprovado, mas passou)",
            file=sys.stderr,
        )
        print(outcome.text, file=sys.stderr)
        return False
    if "SO_EM_A" not in outcome.text:
        print("selftest: controle de CONJUNTO DE IDs FALHOU (reprovou, mas nao citou SO_EM_A)", file=sys.stderr)
        print(outcome.text, file=sys.stderr)
        return False
    print("selftest: controle de CONJUNTO DE IDs OK (bloco orfao detectado mesmo com o par comum identico)")
    return True


# Verdict controls: the four controls above check the bool plus one word
# of the message. The ones below pin the exact lines each reprove path
# prints, the anchor-pairing edge cases block_text() decides, the rc
# real_main() hands to ctest, the dispatch of --selftest, and the order,
# count, id and byte edges.
# The floor is this list of function names. selftest_main() records the
# name of every control it actually calls, so a control that is removed,
# replaced by a duplicate or added without an update is named in the failure.
SELFTEST_EXPECTED_CONTROLS = (
    "selftest_positive_control",
    "selftest_negative_control",
    "selftest_empty_scan_control",
    "selftest_id_set_mismatch_control",
    "selftest_pass_summary_control",
    "selftest_id_set_report_control",
    "selftest_one_side_empty_control",
    "selftest_block_diff_report_control",
    "selftest_missing_end_anchor_control",
    "selftest_anchor_lines_and_preamble_control",
    "selftest_repeated_start_anchor_control",
    "selftest_real_main_exit_control",
    "selftest_main_dispatch_control",
    "selftest_selftest_flag_control",
    "selftest_block_order_control",
    "selftest_repeated_id_count_control",
    "selftest_hyphen_id_control",
    "selftest_non_utf8_control",
    "selftest_empty_id_control",
    "selftest_empty_block_vs_missing_control",
    "selftest_control_floor_control",
)


# Filled by selftest_main(); read by the entry-point guard at the bottom.
SELFTEST_RAN = []


def _run_gate(action):
    import contextlib
    import io

    out, err = io.StringIO(), io.StringIO()
    result, exit_code = None, None
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        try:
            result = action()
        except SystemExit as exc:
            exit_code = exc.code
        except Exception as exc:  # a crash is a verdict too, named in the message
            exit_code = f"exception {type(exc).__name__}"
    return result, exit_code, out.getvalue(), err.getvalue()


def _write_pair(scratch, label, text_a, text_b):
    a = os.path.join(scratch, f"{label}_a.md")
    b = os.path.join(scratch, f"{label}_b.md")
    for path, text in ((a, text_a), (b, text_b)):
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(text)
    return a, b


def _block(block_id, body):
    return f"<!-- DUP-BLOCK:{block_id}:START -->\n{body}<!-- DUP-BLOCK:{block_id}:END -->\n"


def _selftest_failed(label, detail):
    print(f"selftest: controle {label} FALHOU ({detail})", file=sys.stderr)
    return False


def selftest_pass_summary_control(scratch):
    a, b = _write_pair(scratch, "summary", _block("ALPHA", "um\n") + _block("BETA", "dois\n"), _block("BETA", "dois\n") + _block("ALPHA", "um\n"))
    result, code, out, err = _run_gate(lambda: check_dup_laws(a, b))
    expected = "check_dup_laws.py: 2 bloco(s) duplicado(s) comparados, 0 divergencias\n"
    if result is not True or code is not None or out != expected or err != "":
        return _selftest_failed("RESUMO DO APROVADO", f"result={result}, code={code}, out={out!r}, err={err!r}")
    print("selftest: controle RESUMO DO APROVADO OK")
    return True


def selftest_id_set_report_control(scratch):
    # Written in reverse order over nine IDs, so the sorted listing is the
    # gate's own work (9! orderings: an unsorted listing matches this order
    # by chance 1 time in 362880).
    common = "".join(
        _block(block_id, "comum\n")
        for block_id in ("SIGMA", "OMEGA", "MU", "LAMBDA", "KAPPA", "DELTA", "CHI", "BETA")
    )
    a, b = _write_pair(scratch, "idreport", _block("SO_EM_A", "orfao\n") + common, common)
    result, code, out, err = _run_gate(lambda: check_dup_laws(a, b))
    expected = (
        f"check_dup_laws.py: CONJUNTO DE IDs DIVERGENTE entre '{a}' e '{b}':\n"
        f"  IDs em {a}:\n"
        "    - BETA\n"
        "    - CHI\n"
        "    - DELTA\n"
        "    - KAPPA\n"
        "    - LAMBDA\n"
        "    - MU\n"
        "    - OMEGA\n"
        "    - SIGMA\n"
        "    - SO_EM_A\n"
        f"  IDs em {b}:\n"
        "    - BETA\n"
        "    - CHI\n"
        "    - DELTA\n"
        "    - KAPPA\n"
        "    - LAMBDA\n"
        "    - MU\n"
        "    - OMEGA\n"
        "    - SIGMA\n"
    )
    if result is not False or code is not None or out != "" or err != expected:
        return _selftest_failed("RELATÓRIO DE IDs", f"result={result}, code={code}, err={err!r}")
    print("selftest: controle RELATÓRIO DE IDs OK")
    return True


def selftest_one_side_empty_control(scratch):
    for label, text_a, text_b in (
        ("empty_left", "# sem blocos\n", _block("DELTA", "comum\n")),
        ("empty_right", _block("DELTA", "comum\n"), "# sem blocos\n"),
    ):
        a, b = _write_pair(scratch, label, text_a, text_b)
        result, code, _out, err = _run_gate(lambda a=a, b=b: check_dup_laws(a, b))
        listing_a = "    - DELTA\n" if label == "empty_right" else ""
        listing_b = "    - DELTA\n" if label == "empty_left" else ""
        expected = (
            f"check_dup_laws.py: CONJUNTO DE IDs DIVERGENTE entre '{a}' e '{b}':\n"
            f"  IDs em {a}:\n{listing_a}"
            f"  IDs em {b}:\n{listing_b}"
        )
        if result is not False or code is not None or err != expected:
            return _selftest_failed("UM LADO VAZIO", f"{label}: result={result}, code={code}, err={err!r}")
    a, b = _write_pair(scratch, "empty_both", "# sem blocos\n", "# sem blocos\n")
    result, code, out, err = _run_gate(lambda: check_dup_laws(a, b))
    expected = "check_dup_laws.py: varredura vazia (0 blocos DUP-BLOCK em qualquer um dos dois arquivos)\n"
    if result is not False or code is not None or out != "" or err != expected:
        return _selftest_failed("UM LADO VAZIO", f"empty_both: result={result}, code={code}, out={out!r}, err={err!r}")
    print("selftest: controle UM LADO VAZIO OK (só um arquivo sem bloco é conjunto divergente, não varredura vazia)")
    return True


def selftest_block_diff_report_control(scratch):
    a, b = _write_pair(scratch, "diffreport", _block("GAMMA", "linha comum\nversao original\n"), _block("GAMMA", "linha comum\nversao EDITADA\n"))
    result, code, out, err = _run_gate(lambda: check_dup_laws(a, b))
    header = "check_dup_laws.py: bloco 'GAMMA' DIVERGE entre os dois arquivos:\n"
    wanted = (f"--- {a}\n", f"+++ {b}\n", "\n-versao original", "+versao EDITADA")
    missing = [piece for piece in wanted if piece not in err]
    # The diff carries the block's text, never its anchor lines (block_text
    # excludes them, and the header says so).
    if "DUP-BLOCK" in err:
        missing.append("âncora DUP-BLOCK no diff")
    if result is not False or code is not None or out != "" or not err.startswith(header) or missing:
        return _selftest_failed("DIFF DO BLOCO", f"result={result}, code={code}, sem={missing}, err={err!r}")
    print("selftest: controle DIFF DO BLOCO OK")
    return True


def selftest_missing_end_anchor_control(scratch):
    whole = _block("EPSILON", "conteudo\n")
    open_only = "<!-- DUP-BLOCK:EPSILON:START -->\nconteudo\n"
    header = "check_dup_laws.py: bloco 'EPSILON' DIVERGE entre os dois arquivos:\n"
    for label, text_a, text_b, diff_line in (
        ("noend_right", whole, open_only, "\n-conteudo"),
        ("noend_left", open_only, whole, "\n+conteudo"),
    ):
        a, b = _write_pair(scratch, label, text_a, text_b)
        result, code, out, err = _run_gate(lambda a=a, b=b: check_dup_laws(a, b))
        if result is not False or code is not None or out != "" or not err.startswith(header) or diff_line not in err:
            return _selftest_failed("ÂNCORA END AUSENTE", f"{label}: result={result}, code={code}, err={err!r}")
    print("selftest: controle ÂNCORA END AUSENTE OK (bloco sem END de qualquer lado reprova)")
    return True


def selftest_anchor_lines_and_preamble_control(scratch):
    # Same block body, but a different preamble, an indented anchor line,
    # a stray END anchor and an unclosed START comment above the block on
    # side A only: none of that is a block, so the pair must pass.
    text_a = (
        "# doc\nprefacio A\n<!-- DUP-BLOCK:ZETA:END -->\n<!-- DUP-BLOCK:IOTA:START sem fechar\n"
        "  <!-- DUP-BLOCK:ZETA:START -->\nmesmo corpo\n<!-- DUP-BLOCK:ZETA:END -->\n"
    )
    text_b = "# doc\nprefacio B\n" + _block("ZETA", "mesmo corpo\n")
    a, b = _write_pair(scratch, "preamble", text_a, text_b)
    result, code, out, err = _run_gate(lambda: check_dup_laws(a, b))
    expected = "check_dup_laws.py: 1 bloco(s) duplicado(s) comparados, 0 divergencias\n"
    if result is not True or code is not None or out != expected or err != "":
        return _selftest_failed("ÂNCORAS E PREFÁCIO", f"result={result}, code={code}, out={out!r}, err={err!r}")
    print("selftest: controle ÂNCORAS E PREFÁCIO OK")
    return True


def selftest_repeated_start_anchor_control(scratch):
    text_a = "<!-- DUP-BLOCK:ETA:START -->\nantigo\n" + _block("ETA", "corpo\n")
    a, b = _write_pair(scratch, "repeated", text_a, _block("ETA", "corpo\n"))
    result, code, _out, err = _run_gate(lambda: check_dup_laws(a, b))
    header = "check_dup_laws.py: bloco 'ETA' DIVERGE entre os dois arquivos:\n"
    if result is not False or code is not None or not err.startswith(header) or "\n-antigo" not in err:
        return _selftest_failed("START REPETIDO", f"result={result}, code={code}, err={err!r}")
    print("selftest: controle START REPETIDO OK (o bloco começa na primeira âncora START)")
    return True


def _make_repo_root(scratch, label, gods_text, escopo_text):
    root = os.path.join(scratch, label)
    os.makedirs(os.path.join(root, "docs", "manuals"), exist_ok=True)
    for parts, text in ((("GODS_LAWS.md",), gods_text), (("docs", "manuals", "ESCOPO.md"), escopo_text)):
        if text is not None:
            with open(os.path.join(root, *parts), "w", encoding="utf-8") as handle:
                handle.write(text)
    return root


def selftest_real_main_exit_control(scratch):
    same = _block("THETA", "corpo\n")
    no_files = _make_repo_root(scratch, "main_no_files", None, None)
    no_escopo = _make_repo_root(scratch, "main_no_escopo", same, None)
    diverging = _make_repo_root(scratch, "main_diverging", same, _block("THETA", "outro\n"))
    matching = _make_repo_root(scratch, "main_matching", same, same)
    missing_dir = os.path.join(scratch, "main_missing")
    usage = "check_dup_laws.py: usage: check_dup_laws.py <repo-root-directory>\n"
    final = "check_dup_laws.py: blocos duplicados divergiram ou conjunto de IDs nao bate (ver mensagem acima)\n"
    cases = (
        ("argv vazio", [], 1, usage, True),
        ("dois argumentos", [matching, matching], 1, usage, True),
        ("pasta inexistente", [missing_dir], 1, f"check_dup_laws.py: directory not found: {missing_dir}\n", True),
        ("sem GODS_LAWS.md", [no_files], 1, f"check_dup_laws.py: arquivo nao encontrado: {os.path.join(no_files, 'GODS_LAWS.md')}\n", True),
        ("sem ESCOPO.md", [no_escopo], 1, f"check_dup_laws.py: arquivo nao encontrado: {os.path.join(no_escopo, 'docs', 'manuals', 'ESCOPO.md')}\n", True),
        ("blocos divergentes", [diverging], 1, final, False),
        ("blocos iguais", [matching], None, "", True),
    )
    for label, args, expected_code, expected_err, whole in cases:
        _result, code, _out, err = _run_gate(lambda args=args: real_main(args))
        err_ok = err == expected_err if whole else err.endswith(expected_err)
        if code != expected_code or not err_ok:
            return _selftest_failed("RC DO real_main", f"{label}: saida {code}, esperado {expected_code}, err={err!r}")
    print(f"selftest: controle RC DO real_main OK ({len(cases)} casos)")
    return True


def _selftest_dispatch_trap():
    raise RuntimeError("main() dispatched to the selftest")


def selftest_main_dispatch_control(scratch):
    # main() must send a repository root to real_main(), never to the
    # selftest; the trap turns a wrong dispatch into a named failure.
    matching = _make_repo_root(scratch, "dispatch_matching", _block("THETA", "corpo\n"), _block("THETA", "corpo\n"))
    cases = (
        ("sem argumento", [SCRIPT_NAME], 1, "", "check_dup_laws.py: usage: check_dup_laws.py <repo-root-directory>\n"),
        ("raiz valida", [SCRIPT_NAME, matching], None,
         "check_dup_laws.py: 1 bloco(s) duplicado(s) comparados, 0 divergencias\n", ""),
    )
    saved_argv, saved_selftest = sys.argv, globals()["selftest_main"]
    globals()["selftest_main"] = _selftest_dispatch_trap
    try:
        for label, argv, expected_code, expected_out, expected_err in cases:
            sys.argv = argv
            _result, code, out, err = _run_gate(main)
            if code != expected_code or out != expected_out or err != expected_err:
                return _selftest_failed("DESPACHO DO main", f"{label}: saida {code}, out={out!r}, err={err!r}")
    finally:
        sys.argv = saved_argv
        globals()["selftest_main"] = saved_selftest
    print(f"selftest: controle DESPACHO DO main OK ({len(cases)} casos)")
    return True


def selftest_block_order_control(scratch):
    # Two divergent blocks, the first written in file order after ZULU on
    # side A: the report lists them sorted by ID, ALFA before ZULU.
    a, b = _write_pair(
        scratch, "order",
        _block("ZULU", "x\n") + _block("ALFA", "y\n"),
        _block("ZULU", "x2\n") + _block("ALFA", "y2\n"),
    )
    result, code, out, err = _run_gate(lambda: check_dup_laws(a, b))
    first, second = err.find("bloco 'ALFA'"), err.find("bloco 'ZULU'")
    if result is not False or code is not None or out != "" or first < 0 or second < 0 or first > second:
        return _selftest_failed("ORDEM DOS BLOCOS", f"result={result}, code={code}, err={err!r}")
    print("selftest: controle ORDEM DOS BLOCOS OK (blocos divergentes saem em ordem de ID)")
    return True


def selftest_repeated_id_count_control(scratch):
    # The same ID twice on side A is one block: the summary counts distinct
    # IDs, and both files still agree on the first occurrence.
    a, b = _write_pair(scratch, "repeat_count", _block("ETA", "corpo\n") * 2, _block("ETA", "corpo\n"))
    result, code, out, err = _run_gate(lambda: check_dup_laws(a, b))
    expected = "check_dup_laws.py: 1 bloco(s) duplicado(s) comparados, 0 divergencias\n"
    if result is not True or code is not None or out != expected or err != "":
        return _selftest_failed("ID REPETIDO CONTA UMA VEZ", f"result={result}, code={code}, out={out!r}, err={err!r}")
    print("selftest: controle ID REPETIDO CONTA UMA VEZ OK")
    return True


def selftest_hyphen_id_control(scratch):
    # An ID with a hyphen is a valid anchor ID: the identical pair must be
    # found and counted, not reported as an empty scan.
    a, b = _write_pair(scratch, "hyphen", _block("ALFA-BETA", "corpo\n"), _block("ALFA-BETA", "corpo\n"))
    result, code, out, err = _run_gate(lambda: check_dup_laws(a, b))
    expected = "check_dup_laws.py: 1 bloco(s) duplicado(s) comparados, 0 divergencias\n"
    if result is not True or code is not None or out != expected or err != "":
        return _selftest_failed("ID COM HÍFEN", f"result={result}, code={code}, out={out!r}, err={err!r}")
    print("selftest: controle ID COM HÍFEN OK")
    return True


def selftest_non_utf8_control(scratch):
    # A stray byte outside UTF-8 in an identical block must not crash the
    # gate: both sides decode the same way and the pair passes.
    body = b"corpo \xff bruto\n"
    block = b"<!-- DUP-BLOCK:OMICRON:START -->\n" + body + b"<!-- DUP-BLOCK:OMICRON:END -->\n"
    a = os.path.join(scratch, "nonutf8_a.md")
    b = os.path.join(scratch, "nonutf8_b.md")
    for path in (a, b):
        with open(path, "wb") as handle:
            handle.write(block)
    result, code, out, err = _run_gate(lambda: check_dup_laws(a, b))
    expected = "check_dup_laws.py: 1 bloco(s) duplicado(s) comparados, 0 divergencias\n"
    if result is not True or code is not None or out != expected or err != "":
        return _selftest_failed("BYTE FORA DE UTF-8", f"result={result}, code={code}, out={out!r}, err={err!r}")
    print("selftest: controle BYTE FORA DE UTF-8 OK")
    return True


def selftest_empty_id_control(scratch):
    # An empty ID is not an anchor: the pair holds no block at all, so the
    # gate must reject it as an empty scan, with this exact message.
    text = "<!-- DUP-BLOCK::START -->\ncorpo\n<!-- DUP-BLOCK::END -->\n"
    a, b = _write_pair(scratch, "emptyid", text, text)
    result, code, out, err = _run_gate(lambda: check_dup_laws(a, b))
    expected = "check_dup_laws.py: varredura vazia (0 blocos DUP-BLOCK em qualquer um dos dois arquivos)\n"
    if result is not False or code is not None or out != "" or err != expected:
        return _selftest_failed("ID VAZIO NÃO É BLOCO", f"result={result}, code={code}, out={out!r}, err={err!r}")
    print("selftest: controle ID VAZIO NÃO É BLOCO OK")
    return True


def selftest_empty_block_vs_missing_control(scratch):
    # An empty block on side A (START then END, no body) against side B with
    # only the START anchor: the END is missing there, so the block diverges.
    # The empty body must not compare equal to a missing block.
    a, b = _write_pair(
        scratch, "emptyblock",
        "<!-- DUP-BLOCK:TAU:START -->\n<!-- DUP-BLOCK:TAU:END -->\n",
        "<!-- DUP-BLOCK:TAU:START -->\n",
    )
    result, code, out, err = _run_gate(lambda: check_dup_laws(a, b))
    header = "check_dup_laws.py: bloco 'TAU' DIVERGE entre os dois arquivos:\n"
    if result is not False or code is not None or out != "" or not err.startswith(header):
        return _selftest_failed("BLOCO VAZIO CONTRA AUSENTE", f"result={result}, code={code}, err={err!r}")
    print("selftest: controle BLOCO VAZIO CONTRA AUSENTE OK")
    return True


def selftest_selftest_flag_control(scratch):
    # main() with --selftest must call selftest_main() and nothing else. The
    # recorder stands in for the real run, so a dispatch that skips the
    # selftest leaves calls empty and fails by name.
    calls = []
    saved_argv, saved_selftest = sys.argv, globals()["selftest_main"]
    globals()["selftest_main"] = lambda: calls.append("selftest_main")
    try:
        sys.argv = [SCRIPT_NAME, "--selftest"]
        _result, code, out, err = _run_gate(main)
    finally:
        sys.argv = saved_argv
        globals()["selftest_main"] = saved_selftest
    if calls != ["selftest_main"] or code is not None or out != "" or err != "":
        return _selftest_failed("DESPACHO DO --selftest", f"calls={calls}, code={code}, out={out!r}, err={err!r}")
    print("selftest: controle DESPACHO DO --selftest OK")
    return True


def selftest_control_floor_control(scratch):
    # The floor compares function names: a missing name, an unknown name and
    # a repeated name must each be reported by name, and the full list passes.
    del scratch  # no fixture: the floor is checked on literal name lists
    full = list(SELFTEST_EXPECTED_CONTROLS)
    cases = (
        (full, True, ""),
        (
            [name for name in full if name != "selftest_non_utf8_control"],
            False,
            "check_dup_laws.py --selftest: FALHOU (piso do selftest: faltando selftest_non_utf8_control; sobrando nenhum; repetidos nenhum)\n",
        ),
        (
            full + ["selftest_fake_control"],
            False,
            "check_dup_laws.py --selftest: FALHOU (piso do selftest: faltando nenhum; sobrando selftest_fake_control; repetidos nenhum)\n",
        ),
        (
            full + ["selftest_hyphen_id_control"],
            False,
            "check_dup_laws.py --selftest: FALHOU (piso do selftest: faltando nenhum; sobrando nenhum; repetidos selftest_hyphen_id_control)\n",
        ),
    )
    for executed, want, expected_err in cases:
        result, code, out, err = _run_gate(lambda executed=executed: _control_floor_ok(executed))
        if result is not want or code is not None or out != "" or err != expected_err:
            return _selftest_failed("PISO DOS CONTROLES", f"executed={len(executed)} names: result={result}, code={code}, out={out!r}, err={err!r}")
    print("selftest: controle PISO DOS CONTROLES OK")
    return True


def _control_floor_ok(executed):
    missing = [name for name in SELFTEST_EXPECTED_CONTROLS if name not in executed]
    extra = sorted({name for name in executed if name not in SELFTEST_EXPECTED_CONTROLS})
    repeated = sorted({name for name in executed if executed.count(name) > 1})
    if not (missing or extra or repeated):
        return True
    print(
        "check_dup_laws.py --selftest: FALHOU (piso do selftest: faltando "
        f"{', '.join(missing) or 'nenhum'}; sobrando {', '.join(extra) or 'nenhum'}; "
        f"repetidos {', '.join(repeated) or 'nenhum'})",
        file=sys.stderr,
    )
    return False


def selftest_main():
    SELFTEST_RAN.append("selftest_main")
    scratch = make_scratch_workdir()
    capture = _make_capture()
    executed = []

    def run(control, *args):
        executed.append(control.__name__)
        return control(*args)

    try:
        controls = [
            run(selftest_positive_control, scratch, capture),
            run(selftest_negative_control, scratch, capture),
            run(selftest_empty_scan_control, scratch, capture),
            run(selftest_id_set_mismatch_control, scratch, capture),
            run(selftest_pass_summary_control, scratch),
            run(selftest_id_set_report_control, scratch),
            run(selftest_one_side_empty_control, scratch),
            run(selftest_block_diff_report_control, scratch),
            run(selftest_missing_end_anchor_control, scratch),
            run(selftest_anchor_lines_and_preamble_control, scratch),
            run(selftest_repeated_start_anchor_control, scratch),
            run(selftest_real_main_exit_control, scratch),
            run(selftest_main_dispatch_control, scratch),
            run(selftest_selftest_flag_control, scratch),
            run(selftest_block_order_control, scratch),
            run(selftest_repeated_id_count_control, scratch),
            run(selftest_hyphen_id_control, scratch),
            run(selftest_non_utf8_control, scratch),
            run(selftest_empty_id_control, scratch),
            run(selftest_empty_block_vs_missing_control, scratch),
            run(selftest_control_floor_control, scratch),
        ]
        if not _control_floor_ok(executed):
            sys.exit(1)
        if not all(controls):
            print("check_dup_laws.py --selftest: FALHOU (ver acima)", file=sys.stderr)
            sys.exit(1)
        print(f"check_dup_laws.py --selftest: os {len(controls)} controles OK")
    finally:
        shutil.rmtree(scratch, ignore_errors=True)


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    else:
        real_main(args)


if __name__ == "__main__":
    main()
    # Entry-point guard: a run with --selftest that never reached
    # selftest_main() (a dispatch that silently does nothing) exits 1.
    if sys.argv[1:2] == ["--selftest"] and not SELFTEST_RAN:
        print("check_dup_laws.py --selftest: FALHOU (o selftest não rodou)", file=sys.stderr)
        sys.exit(1)
