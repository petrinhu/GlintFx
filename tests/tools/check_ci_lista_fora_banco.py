#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_ci_lista_fora_banco.py - LINT-LISTA-VAZIA (GODS_LAWS.md GL-04, GL-20, GL-40).
#
# WHAT WAS MISSING: the job `lint` (Fedora) publishes the artifact
# lint-fora-do-banco-linux only when tools/preci.sh reaches the clang-tidy
# stage. In a subset run where no C++ file changed, that stage is skipped,
# the file is never written, upload-artifact (if-no-files-found: warn)
# uploads nothing, and windows-lint fails with "artifact not found" on every
# such PR. The Windows side then cannot tell "nothing delivered" from
# "Linux did not run".
#
# WHAT THIS CHECK PROVES: the structure of .github/workflows/ci.yml. Inside
# the job `lint`, between the step `id: build` and the step that publishes
# the list, a step creates lint-fora-do-banco-linux.txt when
# steps.build.outcome == 'success', guarded by `[ -f ... ] ||` so an existing
# list is never truncated. The behaviour of the artifact upload itself is
# proven only by the server (GL-04): this gate proves the shape, not the
# artifact.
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

JOB = "lint"
BUILD_ID_RE = re.compile(r"(?m)^\s+id:\s*build\s*$")
PUBLISH_NAME = "name: Publicar a lista entregue ao lint Windows"
FILE_NAME = "lint-fora-do-banco-linux.txt"
OK_CONDITION_RE = re.compile(
    r"(?m)^\s*(?:-\s+)?if:\s*(?:\$\{\{\s*)?steps\.build\.outcome == 'success'"
)
GUARDED_CREATE_RE = re.compile(
    r"\[\s*-f\s+\S*" + re.escape(FILE_NAME) + r"\s*\]\s*\|\|\s*(?::\s*>|touch\s)"
)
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


def creates_guarded_list(step_text):
    for line in step_text.splitlines():
        stripped = line.strip()
        if stripped.startswith("#"):
            continue
        if GUARDED_CREATE_RE.search(stripped):
            return True
    return False


def check_text(text):
    """Return (problems, step_count) for the ci.yml text."""
    block = job_lines(text, JOB)
    if block is None:
        return [f"job '{JOB}' ausente do ci.yml"], 0
    steps = split_steps(block)
    publish = [i for i, step in enumerate(steps) if PUBLISH_NAME in step]
    if not publish:
        return [f"passo '{PUBLISH_NAME}' ausente no job {JOB} (piso)"], len(steps)
    publish_index = publish[0]
    build = [i for i, step in enumerate(steps) if BUILD_ID_RE.search(step)]
    if not build or build[0] >= publish_index:
        return ["passo `id: build` ausente ou depois da publicacao"], len(steps)
    build_index = build[0]
    ensured = [
        i
        for i in range(build_index + 1, publish_index)
        if OK_CONDITION_RE.search(steps[i]) and creates_guarded_list(steps[i])
    ]
    if not ensured:
        return [
            f"nenhum passo entre build e publicacao cria {FILE_NAME} "
            "com `[ -f ... ] || : >` sob steps.build.outcome == 'success'; "
            "sem o arquivo o windows-lint nao distingue 'nada entregue' de 'Linux nao rodou'"
        ], len(steps)
    return [], len(steps)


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
SYNTH_BUILD = (
    "      - name: preci.sh --lint-only\n"
    "        id: build\n"
    "        run: |\n"
    "          tools/preci.sh --lint-only\n"
)
SYNTH_ENSURE_OK = (
    "      - name: garantir lista\n"
    "        if: ${{ steps.build.outcome == 'success' }}\n"
    "        run: |\n"
    "          [ -f lint-fora-do-banco-linux.txt ] || : > lint-fora-do-banco-linux.txt\n"
)
SYNTH_ENSURE_NO_IF = (
    "      - name: garantir lista\n"
    "        run: |\n"
    "          [ -f lint-fora-do-banco-linux.txt ] || : > lint-fora-do-banco-linux.txt\n"
)
SYNTH_ENSURE_NO_GUARD = (
    "      - name: garantir lista\n"
    "        if: ${{ steps.build.outcome == 'success' }}\n"
    "        run: |\n"
    "          : > lint-fora-do-banco-linux.txt\n"
)
SYNTH_PUBLISH = (
    "      - " + PUBLISH_NAME + "\n"
    "        if: ${{ always() }}\n"
    "        uses: actions/upload-artifact@v7\n"
)


def synth_doc(*steps):
    return SYNTH_HEAD + "  lint:\n    runs-on: ubuntu-latest\n    steps:\n" + "".join(steps) + SYNTH_TAIL


def selftest():
    global _SELFTEST_RAN
    _selftest_entry_guard_control()
    _SELFTEST_RAN = True
    cases = [
        ("positivo: passo guardado sob sucesso entre build e publicacao", synth_doc(SYNTH_BUILD, SYNTH_ENSURE_OK, SYNTH_PUBLISH), True),
        ("negativo: sem passo que garanta o arquivo", synth_doc(SYNTH_BUILD, SYNTH_PUBLISH), False),
        ("negativo: passo sem condicao de sucesso do build", synth_doc(SYNTH_BUILD, SYNTH_ENSURE_NO_IF, SYNTH_PUBLISH), False),
        ("negativo: passo sem guarda -f (trunca lista gravada)", synth_doc(SYNTH_BUILD, SYNTH_ENSURE_NO_GUARD, SYNTH_PUBLISH), False),
        ("negativo: sem o passo de publicar (piso)", synth_doc(SYNTH_BUILD, SYNTH_ENSURE_OK), False),
        ("negativo: passo garantidor antes do build", synth_doc(SYNTH_ENSURE_OK, SYNTH_BUILD, SYNTH_PUBLISH), False),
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
            handle.write(synth_doc(SYNTH_BUILD, SYNTH_PUBLISH))
        with contextlib.redirect_stdout(io.StringIO()):
            rc = check_file(path)
    if rc != 1:
        falhas += 1
        print(f"AUTOTESTE FALHOU: check_file sobre arquivo sem passo garantidor deu rc {rc}, esperado 1")
    else:
        print("autoteste ok: check_file reprova arquivo sem passo garantidor (rc 1)")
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
