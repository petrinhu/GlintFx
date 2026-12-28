#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_ci_lista_fora_banco.py - LINT-LISTA-VAZIA (GODS_LAWS.md GL-04, GL-20, GL-40).
#
# windows-lint analyses the files that no Linux target compiles. The list comes from the artifact
# lint-fora-do-banco-linux, produced by a short job (configure only), so that windows-lint does not wait for the
# Fedora lint.
#
# WHAT THIS CHECK PROVES, in the text of .github/workflows/ci.yml: the short job runs
# `tools/preci.sh --lista-lint-windows` with PRECI_LISTA_FORA_DO_BANCO before the step that publishes the list; a
# missing file fails that step (if-no-files-found: error); no step creates the file by hand (an empty list is never
# presumed); windows-lint needs the short job and not `lint`. The upload itself is proven only by the server (GL-04).
#
# Usage:
#   check_ci_lista_fora_banco.py --check <path/to/ci.yml>
#   check_ci_lista_fora_banco.py --selftest
# Exit 0 = ok; 1 = REPROVA; 2 = usage.

import contextlib
import io
import os
import re
import sys
import tempfile

JOB = "gl-codegen-host-cross"
READER = "windows-lint"
PUBLISH_NAME = "name: Publicar a lista entregue ao lint Windows"
FILE_NAME = "lint-fora-do-banco-linux.txt"
PRODUCE_RE = re.compile(r"(?m)^\s*(?:run: )?tools/preci\.sh --lista-lint-windows$")
ENV_RE = re.compile(r"(?m)^\s+PRECI_LISTA_FORA_DO_BANCO: \S.*" + re.escape(FILE_NAME) + r"$")
BY_HAND_RE = re.compile(r"(?m)^(?!\s*#).*(?::\s*>+|touch|echo\b.*>|New-Item\b.*)\s*\S*" + re.escape(FILE_NAME))
NEEDS_RE = re.compile(r"(?m)^    needs:\s*\[?([^\]\n]*)\]?\s*$")
JOB_HEADER_RE = re.compile(r"^  [A-Za-z0-9_-]+:\s*$")
STEP_START_RE = re.compile(r"^      - ")


def job_lines(text, job):
    lines = text.splitlines()
    start = None
    for index, line in enumerate(lines):
        if line == f"  {job}:":
            start = index
            break
    if start is None:
        return None
    end = len(lines)
    for index in range(start + 1, len(lines)):
        if JOB_HEADER_RE.match(lines[index]):
            end = index
            break
    return lines[start + 1:end]


def split_steps(block):
    steps = []
    current = None
    for line in block:
        if STEP_START_RE.match(line):
            if current is not None:
                steps.append(current)
            current = [line]
        elif current is not None:
            current.append(line)
    if current is not None:
        steps.append(current)
    return ["\n".join(step) for step in steps]


def check_text(text):
    """Return (problems, step_count) for the ci.yml text."""
    block = job_lines(text, JOB)
    if block is None:
        return [f"job '{JOB}' ausente do ci.yml"], 0
    steps = split_steps(block)
    publish = [i for i, step in enumerate(steps) if PUBLISH_NAME in step]
    if not publish:
        return [f"passo '{PUBLISH_NAME}' ausente no job {JOB} (piso)"], len(steps)
    problems = []
    if not any(PRODUCE_RE.search(step) and ENV_RE.search(step) for step in steps[:publish[0]]):
        problems.append("nenhum passo antes da publicacao roda tools/preci.sh --lista-lint-windows com PRECI_LISTA_FORA_DO_BANCO")
    if not re.search(r"(?m)^\s+if-no-files-found: error$", steps[publish[0]]):
        problems.append("a publicacao nao reprova lista ausente (if-no-files-found: error)")
    if BY_HAND_RE.search(text):
        problems.append(f"um passo cria {FILE_NAME} a mao: lista vazia presumida")
    needs = NEEDS_RE.search("\n".join(job_lines(text, READER) or []))
    names = {name.strip() for name in needs.group(1).split(",")} if needs else set()
    if JOB not in names or "lint" in names:
        problems.append(f"{READER} tem de depender de {JOB}, e nao de lint: needs={sorted(names)}")
    return problems, len(steps)


SYNTH_HEAD = (
    "jobs:\n"
    "  mudancas:\n"
    "    runs-on: ubuntu-latest\n"
    "    steps:\n"
    "      - name: m\n"
    "        run: echo m\n"
)
SYNTH_TAIL = (
    "  ps-syntax:\n"
    "    runs-on: ubuntu-latest\n"
    "    steps:\n"
    "      - name: p\n"
    "        run: echo p\n"
)
SYNTH_PRODUCE = (
    "      - name: lista\n"
    "        env:\n"
    "          PRECI_LISTA_FORA_DO_BANCO: ${{ github.workspace }}/lint-fora-do-banco-linux.txt\n"
    "        run: |\n"
    "          tools/preci.sh --lista-lint-windows\n"
)
SYNTH_PUBLISH = (
    "      - " + PUBLISH_NAME + "\n"
    "        uses: actions/upload-artifact@v7\n"
    "        with:\n"
    "          path: lint-fora-do-banco-linux.txt\n"
    "          if-no-files-found: error\n"
)
SYNTH_BY_HAND = "      - name: a mao\n        run: |\n          [ -f lint-fora-do-banco-linux.txt ] || : > lint-fora-do-banco-linux.txt\n"


def synth_doc(*steps, needs="[mudancas, gl-codegen-host-cross]"):
    return (SYNTH_HEAD + f"  {JOB}:\n    runs-on: ubuntu-latest\n    steps:\n" + "".join(steps)
            + f"  {READER}:\n    needs: {needs}\n    steps:\n      - name: w\n        run: echo w\n" + SYNTH_TAIL)


def selftest():
    global _SELFTEST_RAN
    _selftest_entry_guard_control()
    _SELFTEST_RAN = True
    cases = [
        ("positivo: lista produzida, publicada com erro se faltar, leitor sem o lint", synth_doc(SYNTH_PRODUCE, SYNTH_PUBLISH), True),
        ("negativo: ninguem produz a lista", synth_doc(SYNTH_PUBLISH), False),
        ("negativo: lista produzida depois da publicacao", synth_doc(SYNTH_PUBLISH, SYNTH_PRODUCE), False),
        ("negativo: produtor sem o caminho da lista", synth_doc(SYNTH_PRODUCE.replace("PRECI_LISTA_FORA_DO_BANCO", "OUTRA"), SYNTH_PUBLISH), False),
        ("negativo: publicacao so' avisa", synth_doc(SYNTH_PRODUCE, SYNTH_PUBLISH.replace("found: error", "found: warn")), False),
        ("negativo: lista vazia criada a mao", synth_doc(SYNTH_PRODUCE, SYNTH_BY_HAND, SYNTH_PUBLISH), False),
        ("negativo: sem o passo de publicar (piso)", synth_doc(SYNTH_PRODUCE), False),
        ("negativo: leitor espera o lint", synth_doc(SYNTH_PRODUCE, SYNTH_PUBLISH, needs="[mudancas, lint, gl-codegen-host-cross]"), False),
        ("negativo: leitor nao espera o produtor", synth_doc(SYNTH_PRODUCE, SYNTH_PUBLISH, needs="mudancas"), False),
    ]
    falhas = 0
    for nome, doc, esperado_ok in cases:
        problems, count = check_text(doc)
        obtido_ok = not problems
        if obtido_ok != esperado_ok:
            falhas += 1
            print(f"AUTOTESTE FALHOU: {nome}: esperado ok={esperado_ok}, obtido ok={obtido_ok} {problems}")
        else:
            print(f"autoteste ok: {nome} (passos={count})")
    # check_file is the verdict the ctest reads by its exit code: a negative file must give rc 1.
    with tempfile.TemporaryDirectory() as folder:
        path = os.path.join(folder, "ci.yml")
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(synth_doc(SYNTH_PUBLISH))
        with contextlib.redirect_stdout(io.StringIO()):
            rc = check_file(path)
    if rc != 1:
        falhas += 1
        print(f"AUTOTESTE FALHOU: check_file sobre arquivo sem produtor deu rc {rc}, esperado 1")
    else:
        print("autoteste ok: check_file reprova arquivo sem produtor (rc 1)")
    if falhas:
        print(f"CHECK-CI-LISTA-FORA-BANCO SELFTEST: REPROVA ({falhas} caso(s))")
        return 1
    print(f"CHECK-CI-LISTA-FORA-BANCO SELFTEST: ok casos={len(cases)}")
    return 0


def check_file(path):
    with open(path, encoding="utf-8") as handle:
        text = handle.read()
    problems, count = check_text(text)
    if problems:
        for problem in problems:
            print(f"CHECK-CI-LISTA-FORA-BANCO: REPROVA: {problem}")
        return 1
    print(f"CHECK-CI-LISTA-FORA-BANCO: ok passos_no_job_{JOB}={count}")
    return 0


def main(argv):
    if argv == ["--selftest"]:
        return selftest()
    if len(argv) == 2 and argv[0] == "--check":
        return check_file(argv[1])
    print("uso: check_ci_lista_fora_banco.py --check <ci.yml> | --selftest", file=sys.stderr)
    return 2


# Set to True by the selftest entry (selftest()) right after the entry-guard
# control below passes; read by _check_selftest_ran() once main() is done.
_SELFTEST_RAN = False


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached the selftest (a
    dispatch removed, for example) must not exit 0."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print("check_ci_lista_fora_banco.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)", file=sys.stderr)
        sys.exit(1)


EXPECTED_MAIN_BLOCK = 'try:\n    sys.exit(main(sys.argv[1:]))\nexcept SystemExit as exit_request:\n    if exit_request.code in (None, 0):\n        _check_selftest_ran(sys.argv)\n    raise\n_check_selftest_ran(sys.argv)\n'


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
        ("não rodou", ["check_ci_lista_fora_banco.py", "--selftest"], False, 1,
         "check_ci_lista_fora_banco.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)\n"),
        ("rodou", ["check_ci_lista_fora_banco.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["check_ci_lista_fora_banco.py"], False, None, ""),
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
        sys.exit(main(sys.argv[1:]))
    except SystemExit as exit_request:
        # sys.exit(0) or sys.exit(None) inside main() must not skip the guard.
        if exit_request.code in (None, 0):
            _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
