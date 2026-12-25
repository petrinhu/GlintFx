#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_claude_md_state_numbers.py - GODS_LAWS.md L-36/GL-40 gate.
#
# INBOX (item novo do lider, 06/09/2026 - docs/auditoria-decisoes-
# autonomas.md F2): "não criar portão mecânico para número volátil em
# documento" (decisão de 25/08/2026) já custou o mesmo defeito QUATRO
# vezes em README.md, sempre depois de ser consertado uma vez - a
# lider mediu, no proprio registro da auditoria, quatro reincidencias
# em duas semanas. check_readme_volatile_numbers.py fechou essa classe
# para README.md; "o CLAUDE.md continua sem portao" (mesma auditoria,
# verbatim) - o proprio CLAUDE.md deste projeto documenta a REGRA
# ("todo numero que muda por fatia entra como o comando que o mede,
# nunca como o valor medido - comando nao apodrece, numero escrito
# sim", secao "Estado atual do repositorio") mas nunca teve nada
# mecanico vigiando-a - so' o "proximo editor tropeça nela", que e'
# exatamente a classe de controle humano a lei do lider sobre portoes
# existe para substituir.
#
# ESCOPO DELIBERADAMENTE ESTREITO (nao o documento inteiro): medido
# antes de escrever este gate (GODS_LAWS.md L-43, criterio fixado antes
# do dado) - um escaneamento de digito cru no CLAUDE.md INTEIRO produz
# dezenas de falsos positivos legitimos que o README nunca teve (itens
# de lista numerada, "C++23", labels de onda "W1"/"W2", nomes de item
# como "GFSS-*"/"R2D-*") - o README nao tem NADA disso porque o gate
# la' e' ancorado a dois paragrafos de narrativa especificos, nao ao
# arquivo inteiro. A secao "## Estado atual do repositorio" e'
# DIFERENTE: ela mesma se declara, no proprio texto, "esta secao nao
# carrega contador" - e' exatamente o unico lugar deste documento onde
# QUALQUER digito residual (fora das isencoes abaixo) e' uma violacao
# da propria regra que a secao anuncia, nao uma leitura falsa.
#
# ISENCOES (vocabulario fechado - o MESMO que check_readme_volatile_
# numbers.py ja provou zero falso positivo, mais duas novas, medidas
# contra a arvore real desta secao antes deste gate nascer):
#   1. Span entre crases (`...`) - codigo, comando, nome de arquivo.
#   2. Citacao de lei `L-NN`.
#   3. Data `DD/MM/AAAA` ou `DD/MM/AA` - fato calendario, nunca conta
#      derivada do repositorio.
#   4. Numero de versao `vA.B(.C(.D))` ou `A.B(.C(.D))` - identificador
#      congelado, nao contagem.
#   5. Hash de commit hexadecimal (7 a 40 caracteres hex) fora de crase
#      (a mesma prosa as vezes cita um SHA sem formatar como codigo).
#   6. Referencia de secao `§N` de outro documento (ex.: `ESCOPO.md
#      §1`) - identificador de estrutura daquele documento, nao uma
#      contagem derivada deste repositorio.
#
# Usage:
#   check_claude_md_state_numbers.py <claude-md-path>
#   check_claude_md_state_numbers.py --selftest

import re
import sys
from pathlib import Path

SCRIPT_NAME = "check_claude_md_state_numbers.py"

SECTION_HEADING = "## Estado atual do repositório"

_BACKTICK_SPAN_RE = re.compile(r"`[^`]*`")
_LAW_CITATION_RE = re.compile(r"\b(?:GL|GW|GM|L)-\d+\b")
_DATE_RE = re.compile(r"\b\d{1,2}/\d{1,2}/\d{2,4}\b")
_VERSION_RE = re.compile(r"\bv?\d+\.\d+(?:\.\d+)*\b")
_HEX_SHA_RE = re.compile(r"\b[0-9a-f]{7,40}\b")
_SECTION_REF_RE = re.compile(r"§\s*\d+")
# \b on both sides - a BARE number token, never a digit embedded inside
# an identifier that also has a letter (measured false positive this
# fixes: "Catch2"/"GoogleTest" in this section's own harness bullet -
# \b requires a transition between a \w and a non-\w character, and
# both 'h' and '2' in "Catch2" are \w, so there is no boundary between
# them for a bare \d to exploit; a standalone "56 commits" still
# matches in full).
_DIGIT_RE = re.compile(r"\b\d+\b")


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


def extract_state_section(text, heading=SECTION_HEADING):
    """Returns the text from `heading` (exclusive of the heading line
    itself) up to the next `## ` heading, or None if `heading` is not
    found at all - a missing section is a FACT to report (GODS_LAWS.md
    GL-40), never silently skipped as if it passed."""
    start = text.find(heading)
    if start == -1:
        return None
    body_start = start + len(heading)
    rest = text[body_start:]
    match = re.search(r"\n## ", rest)
    end = body_start + match.start() if match else len(text)
    return text[body_start:end]


def strip_exemptions(section_text):
    stripped = _BACKTICK_SPAN_RE.sub("", section_text)
    stripped = _LAW_CITATION_RE.sub("", stripped)
    stripped = _DATE_RE.sub("", stripped)
    stripped = _VERSION_RE.sub("", stripped)
    stripped = _HEX_SHA_RE.sub("", stripped)
    stripped = _SECTION_REF_RE.sub("", stripped)
    return stripped


def find_violations(section_text):
    """Returns a list of (line_number, line_text) pairs, 1-indexed
    RELATIVE TO THE SECTION, for every line that still carries a digit
    after every exemption above is stripped."""
    stripped = strip_exemptions(section_text)
    violations = []
    for line_no, line in enumerate(stripped.splitlines(), start=1):
        if _DIGIT_RE.search(line):
            violations.append((line_no, line.strip()))
    return violations


def check_claude_md_state_numbers(claude_md_path):
    try:
        text = Path(claude_md_path).read_text(encoding="utf-8")
    except OSError as exc:
        print(f"{SCRIPT_NAME}: nao foi possivel ler {claude_md_path} ({exc})", file=sys.stderr)
        return False

    section = extract_state_section(text)
    if section is None:
        print(
            f"{SCRIPT_NAME}: secao {SECTION_HEADING!r} nao encontrada em {claude_md_path} "
            f"(GODS_LAWS.md GL-40: ausencia e' falha, nunca sucesso silencioso)",
            file=sys.stderr,
        )
        return False

    violations = find_violations(section)
    if violations:
        print(
            f"{SCRIPT_NAME}: {len(violations)} linha(s) da secao {SECTION_HEADING!r} carregam "
            f"digito fora das isencoes (numero volatil escrito em vez do comando que o mede):",
            file=sys.stderr,
        )
        for line_no, line in violations:
            print(f"  secao:linha {line_no}: {line[:160]}", file=sys.stderr)
        return False

    print(
        f"{SCRIPT_NAME}: 0 digito(s) fora das isencoes em {SECTION_HEADING!r} "
        f"({len(section.splitlines())} linha(s) varrida(s))"
    )
    return True


# --- selftest ------------------------------------------------------------


def selftest_clean_section_passes():
    text = (
        f"# Doc\n\n{SECTION_HEADING}\n\n"
        "Regra: nenhum numero solto aqui. Data valida: 21/08/2026. Lei: GL-04. "
        "Versao: `v0.1.0.0`. Comando: `git rev-list --count HEAD`. SHA: `a1b2c3d`.\n\n"
        "## Outra secao\n\nConteudo com 42 numeros aqui - fora do escopo, ignorado.\n"
    )
    section = extract_state_section(text)
    if section is None:
        print("selftest: controle CLEAN-SECTION FALHOU (secao nao encontrada)", file=sys.stderr)
        return False
    violations = find_violations(section)
    if violations:
        print(f"selftest: controle CLEAN-SECTION FALHOU (achou {violations})", file=sys.stderr)
        return False
    print("selftest: controle CLEAN-SECTION OK (secao limpa nao reprova)")
    return True


def selftest_gl_citation_exempt():
    text = (
        f"# Doc\n\n{SECTION_HEADING}\n\n"
        "Lei do projeto: GL-04 e GW-17, citacao de lei nao e numero solto.\n\n"
        "## Outra secao\n\nignorado\n"
    )
    section = extract_state_section(text)
    violations = find_violations(section)
    if violations:
        print(
            "selftest: controle GL-EXEMPT FALHOU (GL-04 e GW-17 sao citacao, nao deveriam reprovar)",
            file=sys.stderr,
        )
        return False
    print("selftest: controle GL-EXEMPT OK (citacao GL-NN e isenta, como L-NN)")
    return True



def selftest_bare_digit_fails():
    text = (
        f"# Doc\n\n{SECTION_HEADING}\n\n"
        "Hoje o repositorio tem 56 commits e 9 casos de teste.\n\n"
        "## Outra secao\n\nignorado\n"
    )
    section = extract_state_section(text)
    violations = find_violations(section)
    if not violations:
        print(
            "selftest: controle BARE-DIGIT FALHOU (deveria reprovar '56 commits'/'9 casos')",
            file=sys.stderr,
        )
        return False
    print(f"selftest: controle BARE-DIGIT OK (reprovou {len(violations)} linha(s))")
    return True


def selftest_outside_section_ignored():
    text = (
        f"# Doc\n\n{SECTION_HEADING}\n\nlimpo aqui\n\n"
        "## Outra secao\n\n56 numeros soltos aqui, fora do escopo deste gate\n"
    )
    section = extract_state_section(text)
    violations = find_violations(section)
    if violations:
        print(
            "selftest: controle OUTSIDE-SECTION FALHOU (numero fora da secao nao deveria contar)",
            file=sys.stderr,
        )
        return False
    print("selftest: controle OUTSIDE-SECTION OK (numero fora da secao alvo e' ignorado)")
    return True


def selftest_missing_section_fails(tmp_path):
    text = "# Doc\n\nSem a secao alvo aqui.\n"
    tmp_path.write_text(text, encoding="utf-8")
    import contextlib
    import io

    with contextlib.redirect_stderr(io.StringIO()):
        ok = check_claude_md_state_numbers(tmp_path)
    if ok:
        print("selftest: controle MISSING-SECTION FALHOU (deveria reprovar)", file=sys.stderr)
        return False
    print("selftest: controle MISSING-SECTION OK (secao ausente reprova, nunca passa em silencio)")
    return True


def selftest_real_tree_passes(claude_md_path):
    ok = check_claude_md_state_numbers(claude_md_path)
    if not ok:
        print("selftest: controle REAL-TREE FALHOU (o CLAUDE.md real deveria passar hoje)", file=sys.stderr)
        return False
    print("selftest: controle REAL-TREE OK (o CLAUDE.md real deste repositorio passa)")
    return True


# Verdict controls: the controls above call find_violations() directly or
# check only the bool. The ones below pin the exact lines and the bool of
# every path of check_claude_md_state_numbers(), the rc real_main() hands to
# ctest, and the dispatch of main(). The floor compares the NAMES of the
# controls actually run (recorded by control()) with the literal tuple below:
# a control removed, duplicated, added or replaced by a literal fails naming
# the control at fault.
# Set only when selftest_main() finishes every control; read by the __main__
# guard, so a dispatch that skips the selftest cannot pass green.
SELFTEST_COMPLETED = False
SELFTEST_CONTROL_NAMES = (
    "CLEAN-SECTION",
    "GL-EXEMPT",
    "BARE-DIGIT",
    "OUTSIDE-SECTION",
    "MISSING-SECTION",
    "REAL-TREE",
    "LINHAS DO VEREDITO",
    "ISENÇÕES LITERAIS",
    "ESCOPO DA SEÇÃO",
    "ERRO DE LEITURA",
    "RC DO real_main",
    "DESPACHO DO main",
)

_HEADING_LITERAL = "## Estado atual do repositório"
_LONG_LINE = "9 " + "x" * 200
# The gate's own message texts copied below ("nao foi possivel", "nao
# encontrada", "numero volatil", "isencoes", "secao") keep the gate's wording
# without accents on purpose: this change is scoped to the selftest. Every
# message the selftest writes itself is pt-br with accents.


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


def _make_verdict_files(scratch):
    clean = scratch / "clean.md"
    # Each exemption is exercised on its own: the second line keeps a bare
    # embedded digit ("Catch2") and a digit inside a backtick span; the third
    # line is clean only because of the version, all-digit SHA, section-reference,
    # law-citation (GM-NN) and two-digit-year date exemptions.
    clean.write_text(
        f"# Doc\n\n{_HEADING_LITERAL}\n\nlimpo\nsem numero, Catch2 e `cmake -j 8`\n"
        "versao v1.2.3, sha 1234567, secao § 4, lei GM-03, data 21/08/26\n\n## Outra\n\n7 aqui\n",
        encoding="utf-8",
    )
    dirty = scratch / "dirty.md"
    dirty.write_text(
        f"# Doc\n\n{_HEADING_LITERAL}\n\nsem numero\n  tem 56 commits\n{_LONG_LINE}\n\n## Outra\n\nignorado\n",
        encoding="utf-8",
    )
    no_section = scratch / "no_section.md"
    no_section.write_text("# Doc\n\nSem a secao alvo aqui.\n", encoding="utf-8")
    return clean, dirty, no_section, scratch / "missing.md"


def _os_error_text(path):
    # The OS's own wording, read without the gate: the literal the message must carry.
    try:
        Path(path).read_text(encoding="utf-8")
    except OSError as exc:
        return str(exc)
    return ""


def _selftest_failed(label, detail):
    print(f"selftest: controle {label} FALHOU ({detail})", file=sys.stderr)
    return False


def selftest_check_verdict_lines(scratch):
    clean, dirty, no_section, missing = _make_verdict_files(scratch)
    prefix = "check_claude_md_state_numbers.py: "
    cases = (
        ("seção limpa", clean, True,
         prefix + "0 digito(s) fora das isencoes em '## Estado atual do repositório' (5 linha(s) varrida(s))\n", ""),
        ("seção com número", dirty, False, "",
         prefix + "2 linha(s) da secao '## Estado atual do repositório' carregam digito fora das isencoes "
         "(numero volatil escrito em vez do comando que o mede):\n"
         "  secao:linha 4: tem 56 commits\n"
         "  secao:linha 5: 9 " + "x" * 158 + "\n"),
        ("seção ausente", no_section, False, "",
         prefix + f"secao '## Estado atual do repositório' nao encontrada em {no_section} "
         "(GODS_LAWS.md GL-40: ausencia e' falha, nunca sucesso silencioso)\n"),
    )
    for label, path, expected_result, expected_out, expected_err in cases:
        result, code, out, err = _run_gate(lambda path=path: check_claude_md_state_numbers(path))
        if result is not expected_result or code is not None or out != expected_out or err != expected_err:
            return _selftest_failed("LINHAS DO VEREDITO", f"{label}: resultado={result}, saída={code}, out={out!r}, err={err!r}")
    result, code, out, err = _run_gate(lambda: check_claude_md_state_numbers(missing))
    unreadable = prefix + f"nao foi possivel ler {missing} ({_os_error_text(missing)})\n"
    if result is not False or code is not None or out != "" or err != unreadable:
        return _selftest_failed("LINHAS DO VEREDITO", f"arquivo ilegível: resultado={result}, saída={code}, err={err!r}")
    # Bytes that are not UTF-8 raise a non-OSError: the gate must never return True.
    invalid = scratch / "invalid_utf8.md"
    invalid.write_bytes(b"# Doc\n\n" + _HEADING_LITERAL.encode("utf-8") + b"\n\n\xff\xfe limpo\n")
    result, code, out, err = _run_gate(lambda: check_claude_md_state_numbers(invalid))
    if result is True or code != "exception UnicodeDecodeError" or out != "" or err != "":
        return _selftest_failed("LINHAS DO VEREDITO", f"utf-8 inválido: resultado={result}, saída={code}, err={err!r}")
    print(f"selftest: controle LINHAS DO VEREDITO OK ({len(cases) + 2} casos)")
    return True


def selftest_exemption_literals(scratch):
    # Literal texts written by hand: each line isolates one exemption or one
    # kind of violation, so a gate that drops it shows up here.
    clean = scratch / "literal_clean.md"
    clean.write_text(
        "# Doc\n\n" + _HEADING_LITERAL + "\n\n"
        "data 1/8/2026 e 21/08/26\n"
        "versao v0.1.0.0, v1.2 e v1.2.3 em prosa\n"
        "sha 1234567890123456789012345678901234567890\n"
        "lei GL-04 e GM-03\n\n## Outra\n\n7 aqui\n",
        encoding="utf-8",
    )
    dirty = scratch / "literal_dirty.md"
    dirty.write_text(
        "# Doc\n\n" + _HEADING_LITERAL + "\n\nver XGL-04 aqui\n\n## Outra\n\nignorado\n",
        encoding="utf-8",
    )
    cases = (
        ("datas, versões, SHA de 40 dígitos e leis", clean, True,
         "check_claude_md_state_numbers.py: 0 digito(s) fora das isencoes em '## Estado atual do repositório' (6 linha(s) varrida(s))\n", ""),
        ("lei com prefixo colado (XGL-04)", dirty, False, "",
         "check_claude_md_state_numbers.py: 1 linha(s) da secao '## Estado atual do repositório' carregam digito fora das isencoes "
         "(numero volatil escrito em vez do comando que o mede):\n"
         "  secao:linha 3: ver XGL-04 aqui\n"),
    )
    for label, path, expected_result, expected_out, expected_err in cases:
        result, code, out, err = _run_gate(lambda path=path: check_claude_md_state_numbers(path))
        if result is not expected_result or code is not None or out != expected_out or err != expected_err:
            return _selftest_failed("ISENÇÕES LITERAIS", f"{label}: resultado={result}, saída={code}, out={out!r}, err={err!r}")
    print(f"selftest: controle ISENÇÕES LITERAIS OK ({len(cases)} casos)")
    return True


def selftest_section_scope(scratch):
    two_headings = scratch / "two_headings.md"
    two_headings.write_text(
        "# Doc\n\n" + _HEADING_LITERAL + "\n\nlimpo\n\n" + _HEADING_LITERAL + "\n\n56 commits\n",
        encoding="utf-8",
    )
    eof = scratch / "eof.md"
    eof.write_text("# Doc\n\n" + _HEADING_LITERAL + "\n\n56 commits\n", encoding="utf-8")
    cases = (
        ("dois títulos: vale o primeiro", two_headings, True,
         "check_claude_md_state_numbers.py: 0 digito(s) fora das isencoes em '## Estado atual do repositório' (3 linha(s) varrida(s))\n", ""),
        ("seção no fim do arquivo", eof, False, "",
         "check_claude_md_state_numbers.py: 1 linha(s) da secao '## Estado atual do repositório' carregam digito fora das isencoes "
         "(numero volatil escrito em vez do comando que o mede):\n"
         "  secao:linha 3: 56 commits\n"),
    )
    for label, path, expected_result, expected_out, expected_err in cases:
        result, code, out, err = _run_gate(lambda path=path: check_claude_md_state_numbers(path))
        if result is not expected_result or code is not None or out != expected_out or err != expected_err:
            return _selftest_failed("ESCOPO DA SEÇÃO", f"{label}: resultado={result}, saída={code}, out={out!r}, err={err!r}")
    print(f"selftest: controle ESCOPO DA SEÇÃO OK ({len(cases)} casos)")
    return True


def selftest_read_error_control(scratch):
    import pathlib

    clean, _dirty, _no_section, _missing = _make_verdict_files(scratch)

    def _read_denied(self, *args, **kwargs):
        raise PermissionError(13, "Permissão negada")

    # Seam: the gate's read_text is replaced for this one call and restored in finally.
    original_read_text = pathlib.Path.read_text
    pathlib.Path.read_text = _read_denied
    try:
        result, code, out, err = _run_gate(lambda: check_claude_md_state_numbers(clean))
    finally:
        pathlib.Path.read_text = original_read_text
    expected_err = (
        f"check_claude_md_state_numbers.py: nao foi possivel ler {clean} ([Errno 13] Permissão negada)\n"
    )
    if result is not False or code is not None or out != "" or err != expected_err:
        return _selftest_failed("ERRO DE LEITURA", f"permissão negada: resultado={result}, saída={code}, err={err!r}")
    print("selftest: controle ERRO DE LEITURA OK (permissão negada reprova com o erro do SO)")
    return True


def selftest_real_main_exit_control(scratch):
    clean, dirty, _no_section, missing = _make_verdict_files(scratch)
    usage = "check_claude_md_state_numbers.py: usage: check_claude_md_state_numbers.py <claude-md-path>\n"
    final = (
        "check_claude_md_state_numbers.py: numero volatil fora das isencoes na secao "
        "'Estado atual do repositorio' (ver mensagem acima)\n"
    )
    cases = (
        ("argv vazio", [], 1, usage, True),
        ("dois argumentos", [str(clean), str(clean)], 1, usage, True),
        ("arquivo inexistente", [str(missing)], 1, f"check_claude_md_state_numbers.py: file not found: {missing}\n", True),
        ("diretório no lugar do arquivo", [str(scratch)], 1, f"check_claude_md_state_numbers.py: file not found: {scratch}\n", True),
        ("seção com número", [str(dirty)], 1, final, False),
        ("seção limpa", [str(clean)], None, "", True),
    )
    for label, args, expected_code, expected_err, whole in cases:
        _result, code, _out, err = _run_gate(lambda args=args: real_main(args))
        err_ok = err == expected_err if whole else err.endswith(expected_err)
        if code != expected_code or not err_ok:
            return _selftest_failed("RC DO real_main", f"{label}: saída {code}, esperado {expected_code}, err={err!r}")
    print(f"selftest: controle RC DO real_main OK ({len(cases)} casos)")
    return True


def _selftest_dispatch_trap():
    raise RuntimeError("main() dispatched to the selftest")


def selftest_main_dispatch_control(scratch):
    # main() must send a CLAUDE.md path to real_main(), never to the
    # selftest, and --selftest to the selftest; the trap turns a wrong
    # dispatch into a named failure.
    clean, _dirty, _no_section, _missing = _make_verdict_files(scratch)
    cases = (
        ("sem argumento", [SCRIPT_NAME], 1, "",
         "check_claude_md_state_numbers.py: usage: check_claude_md_state_numbers.py <claude-md-path>\n"),
        ("arquivo limpo", [SCRIPT_NAME, str(clean)], None,
         "check_claude_md_state_numbers.py: 0 digito(s) fora das isencoes em '## Estado atual do repositório' "
         "(5 linha(s) varrida(s))\n", ""),
        ("--selftest vai ao selftest", [SCRIPT_NAME, "--selftest"], "exception RuntimeError", "", ""),
    )
    saved_argv, saved_selftest = sys.argv, globals()["selftest_main"]
    globals()["selftest_main"] = _selftest_dispatch_trap
    try:
        for label, argv, expected_code, expected_out, expected_err in cases:
            sys.argv = argv
            _result, code, out, err = _run_gate(main)
            if code != expected_code or out != expected_out or err != expected_err:
                return _selftest_failed("DESPACHO DO main", f"{label}: saída {code}, out={out!r}, err={err!r}")
    finally:
        sys.argv = saved_argv
        globals()["selftest_main"] = saved_selftest
    print(f"selftest: controle DESPACHO DO main OK ({len(cases)} casos)")
    return True


def selftest_main():
    global SELFTEST_COMPLETED
    import tempfile

    ran = []

    def control(name, check, *args):
        # Records the name of every control that actually runs, so a control
        # replaced by a literal disappears from the record and fails the floor.
        ran.append(name)
        return check(*args)

    with tempfile.TemporaryDirectory(prefix="glintfx-claude-md-state-numbers-selftest-") as tmp_dir:
        tmp_path = Path(tmp_dir) / "CLAUDE.md"
        real_claude_md = Path(__file__).resolve().parents[2] / "CLAUDE.md"
        scratch = Path(tmp_dir)
        controls = [
            control("CLEAN-SECTION", selftest_clean_section_passes),
            control("GL-EXEMPT", selftest_gl_citation_exempt),
            control("BARE-DIGIT", selftest_bare_digit_fails),
            control("OUTSIDE-SECTION", selftest_outside_section_ignored),
            control("MISSING-SECTION", selftest_missing_section_fails, tmp_path),
            control("REAL-TREE", selftest_real_tree_passes, real_claude_md),
            control("LINHAS DO VEREDITO", selftest_check_verdict_lines, scratch),
            control("ISENÇÕES LITERAIS", selftest_exemption_literals, scratch),
            control("ESCOPO DA SEÇÃO", selftest_section_scope, scratch),
            control("ERRO DE LEITURA", selftest_read_error_control, scratch),
            control("RC DO real_main", selftest_real_main_exit_control, scratch),
            control("DESPACHO DO main", selftest_main_dispatch_control, scratch),
        ]
    expected = list(SELFTEST_CONTROL_NAMES)
    if ran != expected:
        missing = [name for name in expected if name not in ran]
        extra = list(dict.fromkeys(name for name in ran if name not in expected or ran.count(name) > 1))
        detail = f"faltando {missing}, sobrando {extra}" if (missing or extra) else "fora de ordem"
        print(f"{SCRIPT_NAME} --selftest: FALHOU (piso de controles: {detail})", file=sys.stderr)
        sys.exit(1)
    if not all(controls):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    SELFTEST_COMPLETED = True
    print(f"{SCRIPT_NAME} --selftest: os {len(controls)} controles OK")


def real_main(args):
    if len(args) != 1:
        fail("usage: check_claude_md_state_numbers.py <claude-md-path>")
    path = args[0]
    if not Path(path).is_file():
        fail(f"file not found: {path}")
    if not check_claude_md_state_numbers(path):
        fail("numero volatil fora das isencoes na secao 'Estado atual do repositorio' (ver mensagem acima)")


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    else:
        real_main(args)


if __name__ == "__main__":
    main()
    # The ctest entry must never pass green without the controls having run.
    if sys.argv[1:] == ["--selftest"] and not SELFTEST_COMPLETED:
        print(f"{SCRIPT_NAME} --selftest: FALHOU (o selftest não rodou: despacho do main)", file=sys.stderr)
        sys.exit(1)
