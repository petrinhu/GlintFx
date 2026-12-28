#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_python_unbuffered.py - TODO.md item LAYERS-ORACLE-REPORT, sub-
# fatia J2 (docs/plano-w7c-adendo-revalidacao.md secao 3.J, achado N9,
# decisao D-A11, 24/09/2026).
#
# O FATO MEDIDO: nenhum portao Python registrado no ctest deste projeto
# roda sem buffer (`grep -n PYTHONUNBUFFERED` em tests/CMakeLists.txt,
# ci.yml e tools/preci.sh dava zero antes desta fatia). Sob `ctest`, a
# saida padrao (stdout) de um processo Python vai para um cano, nao
# para um terminal interativo - e a biblioteca padrao documenta que,
# nesse caso, stdout e' "block-buffered" enquanto stderr continua
# "line-buffered" (docs.python.org/3/library/sys.html, secao
# sys.stdout). Consequencia MEDIDA no run 35946636755: as linhas de
# erro de um portao Python aparecem no log ANTES das linhas de
# progresso normal do mesmo portao - nao e' defeito do portao, e' o
# comportamento documentado do interpretador, e vale para TODO portao
# Python deste projeto, nao so' o oraculo de camadas que a INBOX citou
# primeiro.
#
# O CONSERTO, em tests/CMakeLists.txt: `PYTHONUNBUFFERED=1` entra na
# propriedade ENVIRONMENT de TODO teste registrado no diretorio (lidos
# da propriedade de diretorio TESTS, no fim do arquivo - depois do
# ULTIMO add_test) - equivalente a chamar todo `python3`/`python` deste
# projeto com a flag `-u`. Uma variavel de ambiente extra em teste que
# nao e' Python (a maioria dos ctest daqui e' binario C++) e' inofensiva:
# nenhum executor de teste le PYTHONUNBUFFERED.
#
# ESTE SCRIPT E' O PORTAO QUE PROVA QUE O CONSERTO ACONTECEU E FICA: le
# `ctest --show-only=json-v1` (GODS_LAWS.md L-45 - o que o CTEST
# REALMENTE REGISTROU, nunca uma releitura estatica do CMakeLists.txt)
# do diretorio de build dado, e reprova se ALGUM teste registrado nao
# carrega PYTHONUNBUFFERED=1 no ENVIRONMENT dele. GODS_LAWS.md GL-40:
# zero teste lido e' varredura vazia, reprova tambem.
#
# O QUE ELE NAO VE: a variavel chegar ATE o processo Python de fato (um
# runner exotico que apague o ambiente antes de invocar o interpretador
# nao seria pego por este portao, que so' confere o que o ctest DIZ que
# vai passar, nunca o processo em execucao).

import json
import subprocess
import sys
import tempfile
from pathlib import Path

SCRIPT_NAME = "check_python_unbuffered.py"
REQUIRED_ENV_VALUE = "PYTHONUNBUFFERED=1"
# Captured once, at import, before any control can replace it.
REAL_SUBPROCESS_RUN = subprocess.run
# Set to True by selftest_main() on entry; the entry guard reads it.
_SELFTEST_RAN = False


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


def find_environment_values(test):
    """Devolve a lista ENVIRONMENT de um teste (um item de data['tests']
    do JSON de `ctest --show-only=json-v1`), ou [] se a propriedade nao
    existir - forma pura, sem tocar disco, pra ser testada sem
    subprocess algum."""
    for prop in test.get("properties", []):
        if prop.get("name") == "ENVIRONMENT":
            return prop.get("value") or []
    return []


def missing_pythonunbuffered(data):
    """Devolve (total_de_testes, [nomes sem PYTHONUNBUFFERED=1]), lendo
    o dict ja parseado do JSON de `ctest --show-only=json-v1`."""
    tests = data.get("tests", [])
    missing = [
        test.get("name", "<sem nome>")
        for test in tests
        if REQUIRED_ENV_VALUE not in find_environment_values(test)
    ]
    return len(tests), missing


def _run_ctest_show_only(build_dir):
    import subprocess

    try:
        completed = subprocess.run(
            ["ctest", "--show-only=json-v1", "--test-dir", str(build_dir)],
            capture_output=True,
            text=True,
            check=False,
        )
    except OSError as exc:
        fail(f"nao consegui executar 'ctest --show-only=json-v1 --test-dir {build_dir}': {exc}")
    if completed.returncode != 0:
        fail(
            f"'ctest --show-only=json-v1 --test-dir {build_dir}' saiu com codigo "
            f"{completed.returncode}: {completed.stderr.strip()}"
        )
    try:
        return json.loads(completed.stdout)
    except json.JSONDecodeError as exc:
        fail(f"saida de 'ctest --show-only=json-v1' nao e' JSON valido: {exc}")


def real_main(args):
    if not args or args[0] != "--compare":
        fail(f"usage: {SCRIPT_NAME} --compare <build-dir>  |  --selftest")
    if len(args) != 2:
        fail(f"usage: {SCRIPT_NAME} --compare <build-dir>  |  --selftest")
    build_dir = Path(args[1])
    if not build_dir.is_dir():
        fail(f"diretorio de build nao encontrado: {build_dir}")

    data = _run_ctest_show_only(build_dir)
    total, missing = missing_pythonunbuffered(data)
    print(f"{SCRIPT_NAME}: {total} teste(s) lido(s) de 'ctest --show-only=json-v1 --test-dir {build_dir}'")
    if total == 0:
        fail("0 teste(s) lido(s) - varredura vazia (GODS_LAWS.md GL-40)")
    if missing:
        fail(
            f"{len(missing)} de {total} teste(s) sem {REQUIRED_ENV_VALUE!r} no ENVIRONMENT: "
            f"{sorted(missing)!r}"
        )
    print(f"{SCRIPT_NAME}: os {total} teste(s) carregam {REQUIRED_ENV_VALUE!r}")


# -- selftest --------------------------------------------------------

def _fake_show_only_json(tests):
    return {"kind": "ctestInfo", "version": {"major": 1, "minor": 0}, "tests": tests}


def _test_entry(name, environment=None, command=None):
    properties = []
    if environment is not None:
        properties.append({"name": "ENVIRONMENT", "value": environment})
    return {
        "name": name,
        "command": command or [f"/build/tests/{name}"],
        "properties": properties,
    }


def selftest_positive_control():
    """GREEN: todo teste com PYTHONUNBUFFERED=1 no ENVIRONMENT dele -
    zero faltando."""
    data = _fake_show_only_json(
        [
            _test_entry("version_test", environment=["PYTHONUNBUFFERED=1"]),
            _test_entry(
                "layers_oracle_test",
                environment=["PYTHONUNBUFFERED=1", "GLINTFX_LAYERS_ORACLE=ON"],
            ),
        ]
    )
    total, missing = missing_pythonunbuffered(data)
    if total != 2 or missing:
        print(f"selftest: POSITIVO FALHOU (total={total}, missing={missing!r})", file=sys.stderr)
        return False
    print(f"selftest: POSITIVO OK ({total} teste(s), 0 faltando)")
    return True


def selftest_shell_wrapped_python_without_command_string_caught():
    """MUTANTE QUE MATA (tabela J1/J2 do adendo): um teste cujo COMANDO
    e' um roteiro de shell (run_compositor.sh) que so' chama Python por
    dentro - "command" nao contem a palavra "python" em lugar nenhum -
    mas ficou SEM PYTHONUNBUFFERED=1 no ENVIRONMENT. Um portao que
    filtrasse "so' testes cujo comando contem python" nunca acusaria
    este caso; este portao tem de acusar, porque olha o ENVIRONMENT de
    TODO teste, nunca o texto do comando."""
    data = _fake_show_only_json(
        [
            _test_entry("version_test", environment=["PYTHONUNBUFFERED=1"]),
            _test_entry(
                "container_run_compositor_selftest",
                environment=[],
                command=["/bin/sh", "/build/tests/container/run_compositor.sh", "--selftest"],
            ),
        ]
    )
    total, missing = missing_pythonunbuffered(data)
    if total != 2 or missing != ["container_run_compositor_selftest"]:
        print(
            f"selftest: WRAPPER-SHELL FALHOU (total={total}, missing={missing!r}, esperava "
            f"['container_run_compositor_selftest'])",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: WRAPPER-SHELL OK (teste sem 'python' no comando, mas sem a variavel, e' "
        "acusado do mesmo jeito - o mutante 'so filtra por texto do comando' morreria aqui)"
    )
    return True


def selftest_missing_environment_property_counted():
    """Teste sem a propriedade ENVIRONMENT alguma (nunca setada) conta
    como faltando, nao como "nao se aplica"."""
    data = _fake_show_only_json([_test_entry("err_code_test", environment=None)])
    total, missing = missing_pythonunbuffered(data)
    if total != 1 or missing != ["err_code_test"]:
        print(f"selftest: SEM-ENVIRONMENT FALHOU (total={total}, missing={missing!r})", file=sys.stderr)
        return False
    print("selftest: SEM-ENVIRONMENT OK (ausencia total da propriedade conta como faltando)")
    return True


def selftest_empty_tests_list_reproves():
    """Piso de varredura vazia (GODS_LAWS.md GL-40): zero teste no JSON
    tem de reprovar - nunca "nada a conferir, passa"."""
    data = _fake_show_only_json([])
    total, _missing = missing_pythonunbuffered(data)
    if total != 0:
        print(f"selftest: LISTA-VAZIA FALHOU (setup errado: total={total}, esperava 0)", file=sys.stderr)
        return False
    print("selftest: LISTA-VAZIA OK (missing_pythonunbuffered devolve total=0 - real_main() reprova aqui)")
    return True


def _make_scratch_ctest_dir(with_test=True):
    """Fabrica um build-dir MINIMO (CTestTestfile.cmake de verdade) -
    com um teste sem PYTHONUNBUFFERED quando with_test=True, ou
    COMPLETAMENTE VAZIO (zero add_test, ctest --show-only devolve
    "tests": [] de verdade - conferido ao vivo) quando with_test=False.
    Quem chama e' responsavel por limpar com shutil.rmtree."""
    scratch = Path(tempfile.mkdtemp(prefix="glintfx-python-unbuffered-selftest-"))
    content = (
        'add_test(fake_test "/bin/true")\n'
        'set_tests_properties(fake_test PROPERTIES LABELS "unit")\n'
    ) if with_test else ""
    (scratch / "CTestTestfile.cmake").write_text(content, encoding="utf-8")
    return scratch


def selftest_real_main_reproves_malformed_ctestfile():
    """Ponta a ponta (litmus 'if False' aplicado a TODO piso de
    real_main(), 24/09/2026): nenhum controle antes deste fazia o
    PROPRIO `ctest --show-only=json-v1` falhar (`completed.returncode
    != 0`) - so' a falta de build-dir era testada, e essa e' pega mais
    cedo pelo `is_dir()`. Aqui o diretorio EXISTE (passa o `is_dir()`),
    mas o CTestTestfile.cmake dentro dele e' sintaxe CMake invalida de
    proposito - ctest de verdade sai com codigo != 0 nisso (conferido
    ao vivo, RC=8). real_main() tem de sair 1."""
    import shutil

    if shutil.which("ctest") is None:
        print("selftest: REAL-MAIN-CTESTFILE-INVALIDO pulado (ctest nao esta no PATH)")
        return True
    scratch = Path(tempfile.mkdtemp(prefix="glintfx-python-unbuffered-selftest-"))
    (scratch / "CTestTestfile.cmake").write_text("isto nao e sintaxe CMake valida (((\n", encoding="utf-8")
    try:
        return _run_real_main_expecting_exit_1(scratch, "REAL-MAIN-CTESTFILE-INVALIDO")
    finally:
        shutil.rmtree(scratch, ignore_errors=True)


def _probe_ctest_show_only_available(scratch):
    """Confere, com uma chamada REAL, se 'ctest --show-only=json-v1'
    roda neste ambiente contra o build-dir fabricado - devolve
    (disponivel, motivo_se_nao)."""
    import subprocess

    try:
        probe = subprocess.run(
            ["ctest", "--show-only=json-v1", "--test-dir", str(scratch)],
            capture_output=True, text=True, check=False,
        )
    except OSError as exc:
        return False, f"ctest indisponivel neste ambiente: {exc}"
    if probe.returncode != 0:
        return False, f"ctest --show-only nao rodou: {probe.stderr.strip()!r}"
    return True, ""


def selftest_real_main_reproves_missing_build_dir():
    """Ponta a ponta (litmus 'if False' aplicado a TODO piso de
    real_main(), 24/09/2026): nenhum controle antes deste passava um
    build-dir INEXISTENTE - `if not build_dir.is_dir(): fail(...)`
    desligado nunca mudava nenhum resultado, porque nenhum controle o
    exercitava. real_main() com um caminho que nunca existiu tem de
    sair 1."""
    missing_dir = Path(tempfile.gettempdir()) / "glintfx-python-unbuffered-nao-existe"
    try:
        real_main(["--compare", str(missing_dir)])
    except SystemExit as exc:
        if exc.code != 1:
            print(f"selftest: REAL-MAIN-DIR-AUSENTE FALHOU (codigo {exc.code}, esperava 1)",
                  file=sys.stderr)
            return False
        print("selftest: REAL-MAIN-DIR-AUSENTE OK (build-dir inexistente reprova, codigo 1)")
        return True
    print("selftest: REAL-MAIN-DIR-AUSENTE FALHOU (nao reprovou - esperava exit 1)", file=sys.stderr)
    return False


def _run_real_main_expecting_exit_1(scratch, label):
    """Roda real_main() ponta a ponta contra `scratch` e confere que
    sai com codigo 1 - fatorado (teto de linhas GL-17) entre o controle
    de teste sem a variavel e o de lista vazia, que fazem a MESMA
    dança de SystemExit."""
    try:
        real_main(["--compare", str(scratch)])
    except SystemExit as exc:
        if exc.code != 1:
            print(f"selftest: {label} FALHOU (codigo {exc.code}, esperava 1)", file=sys.stderr)
            return False
        print(f"selftest: {label} OK (codigo 1)")
        return True
    print(f"selftest: {label} FALHOU (nao reprovou - esperava exit 1)", file=sys.stderr)
    return False


def selftest_real_main_reproves_on_missing():
    """Ponta a ponta: real_main() roda 'ctest --show-only=json-v1' de
    verdade contra um build-dir fabricado (_make_scratch_ctest_dir, sem
    PYTHONUNBUFFERED em teste nenhum) e tem de sair 1 (bate no `if
    missing: fail(...)`)."""
    import shutil

    scratch = _make_scratch_ctest_dir(with_test=True)
    try:
        available, motivo = _probe_ctest_show_only_available(scratch)
        if not available:
            print(f"selftest: REAL-MAIN pulado ({motivo})")
            return True
        return _run_real_main_expecting_exit_1(scratch, "REAL-MAIN")
    finally:
        shutil.rmtree(scratch, ignore_errors=True)


def selftest_real_main_reproves_on_empty_test_list():
    """Ponta a ponta (achado da revisao main, litmus 'if False' em
    24/09/2026): selftest_empty_tests_list_reproves acima so' confere
    missing_pythonunbuffered() PURO - nunca passa pelo `if total == 0:
    fail(...)` de real_main(). Um mutante que troca esse `if` por `if
    False:` sobrevivia (nenhum controle chamava real_main() sobre um
    build-dir SEM teste nenhum). real_main() sobre
    _make_scratch_ctest_dir(with_test=False) tem de sair 1."""
    import shutil

    scratch = _make_scratch_ctest_dir(with_test=False)
    try:
        available, motivo = _probe_ctest_show_only_available(scratch)
        if not available:
            print(f"selftest: REAL-MAIN-LISTA-VAZIA pulado ({motivo})")
            return True
        return _run_real_main_expecting_exit_1(scratch, "REAL-MAIN-LISTA-VAZIA")
    finally:
        shutil.rmtree(scratch, ignore_errors=True)


# Verdict controls: the real_main() controls above only ever expect exit 1
# and need a working ctest. The ones below answer subprocess.run with a
# canned result, so every branch of _run_ctest_show_only() and real_main()
# runs on every platform, and they pin the exact lines and rc of each
# path, the passing one included. Removing one of them trips the floor.
SELFTEST_CONTROL_NAMES = (
    "selftest_positive_control",
    "selftest_shell_wrapped_python_without_command_string_caught",
    "selftest_missing_environment_property_counted",
    "selftest_empty_tests_list_reproves",
    "selftest_real_main_reproves_missing_build_dir",
    "selftest_real_main_reproves_malformed_ctestfile",
    "selftest_real_main_reproves_on_missing",
    "selftest_real_main_reproves_on_empty_test_list",
    "selftest_real_main_verdict_control",
    "selftest_ctest_failure_paths_control",
    "selftest_real_main_usage_control",
    "selftest_main_dispatch_control",
    "selftest_check_harness_control",
    "selftest_main_entry_control",
    "selftest_verdict_control",
    "selftest_decision_control",
    "selftest_entry_guard_control",
    "selftest_floor_control",
)


def _run_gate(action):
    import contextlib
    import io

    out, err = io.StringIO(), io.StringIO()
    exit_code = None
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        try:
            action()
        except SystemExit as exc:
            exit_code = exc.code
        except Exception as exc:  # a crash is a verdict too, named in the message
            exit_code = f"exception {type(exc).__name__}"
    return exit_code, out.getvalue(), err.getvalue()


def _run_with_fake_ctest(outcome, action):
    """Runs action() with subprocess.run answering `outcome`: an exception
    instance is raised, a (returncode, stdout, stderr) tuple is returned.
    Also returns every argv the gate handed to subprocess.run."""
    import subprocess

    calls = []

    def fake_run(args, **_kwargs):
        calls.append(list(args))
        if isinstance(outcome, BaseException):
            raise outcome
        returncode, stdout, stderr = outcome
        return subprocess.CompletedProcess(args, returncode, stdout=stdout, stderr=stderr)

    original = subprocess.run
    subprocess.run = fake_run
    try:
        return _run_gate(action) + (calls,)
    finally:
        subprocess.run = original


def _make_verdict_build_dir():
    return Path(tempfile.mkdtemp(prefix="glintfx-python-unbuffered-verdict-"))


def _selftest_check_cases(label, build_dir, cases, reaches_ctest=True):
    expected_calls = [["ctest", "--show-only=json-v1", "--test-dir", str(build_dir)]] if reaches_ctest else []
    for case, args, outcome, expected_code, expected_out, expected_err in cases:
        code, out, err, calls = _run_with_fake_ctest(outcome, lambda args=args: real_main(args))
        if code != expected_code or out != expected_out or err != expected_err or calls != expected_calls:
            print(
                f"selftest: {label} FALHOU ({case}: código {code}, esperado {expected_code}, out={out!r}, "
                f"err={err!r}, ctest={calls!r})",
                file=sys.stderr,
            )
            return False
    print(f"selftest: {label} OK ({len(cases)} casos)")
    return True


def selftest_real_main_verdict_control():
    import shutil

    build_dir = _make_verdict_build_dir()
    command = f"'ctest --show-only=json-v1 --test-dir {build_dir}'"
    covered = json.dumps(_fake_show_only_json([
        _test_entry("a_test", environment=["PYTHONUNBUFFERED=1"]),
        _test_entry("b_test", environment=["OTHER=1", "PYTHONUNBUFFERED=1"]),
    ]))
    # Eight missing names in reverse alphabetical order: the JSON order and
    # the sorted order differ, so dropping sorted() changes the message.
    uncovered = json.dumps(_fake_show_only_json([
        _test_entry("hotel_test", environment=["OTHER=1"]),
        _test_entry("golf_test", environment=["OTHER=1"]),
        _test_entry("foxtrot_test", environment=["OTHER=1"]),
        _test_entry("echo_test", environment=["OTHER=1"]),
        _test_entry("delta_test", environment=["OTHER=1"]),
        _test_entry("charlie_test", environment=["OTHER=1"]),
        _test_entry("bravo_test", environment=["OTHER=1"]),
        _test_entry("b_test", environment=["PYTHONUNBUFFERED=1"]),
        {"name": "alpha_test", "properties": [{"name": "ENVIRONMENT", "value": None}]},
    ]))
    empty = json.dumps(_fake_show_only_json([]))
    args = ["--compare", str(build_dir)]
    cases = (
        ("todos cobertos", args, (0, covered, ""), None,
         f"check_python_unbuffered.py: 2 teste(s) lido(s) de {command}\n"
         "check_python_unbuffered.py: os 2 teste(s) carregam 'PYTHONUNBUFFERED=1'\n", ""),
        ("oito sem a variável", args, (0, uncovered, ""), 1,
         f"check_python_unbuffered.py: 9 teste(s) lido(s) de {command}\n",
         "check_python_unbuffered.py: 8 de 9 teste(s) sem 'PYTHONUNBUFFERED=1' no ENVIRONMENT: "
         "['alpha_test', 'bravo_test', 'charlie_test', 'delta_test', 'echo_test', "
         "'foxtrot_test', 'golf_test', 'hotel_test']\n"),
        ("lista vazia", args, (0, empty, ""), 1,
         f"check_python_unbuffered.py: 0 teste(s) lido(s) de {command}\n",
         "check_python_unbuffered.py: 0 teste(s) lido(s) - varredura vazia (GODS_LAWS.md GL-40)\n"),
        ("json sem chave tests", args, (0, "{}", ""), 1,
         f"check_python_unbuffered.py: 0 teste(s) lido(s) de {command}\n",
         "check_python_unbuffered.py: 0 teste(s) lido(s) - varredura vazia (GODS_LAWS.md GL-40)\n"),
        ("teste sem nome", args, (0, json.dumps({"tests": [{"properties": []}]}), ""), 1,
         f"check_python_unbuffered.py: 1 teste(s) lido(s) de {command}\n",
         "check_python_unbuffered.py: 1 de 1 teste(s) sem 'PYTHONUNBUFFERED=1' no ENVIRONMENT: ['<sem nome>']\n"),
        ("teste sem properties", args, (0, json.dumps({"tests": [{"name": "gamma_test"}]}), ""), 1,
         f"check_python_unbuffered.py: 1 teste(s) lido(s) de {command}\n",
         "check_python_unbuffered.py: 1 de 1 teste(s) sem 'PYTHONUNBUFFERED=1' no ENVIRONMENT: ['gamma_test']\n"),
    )
    try:
        return _selftest_check_cases("VEREDITO DO real_main", build_dir, cases)
    finally:
        shutil.rmtree(build_dir, ignore_errors=True)


def selftest_ctest_failure_paths_control():
    import shutil

    build_dir = _make_verdict_build_dir()
    command = f"'ctest --show-only=json-v1 --test-dir {build_dir}'"
    args = ["--compare", str(build_dir)]
    cases = (
        ("ctest não executa", args, FileNotFoundError("ctest ausente"), 1, "",
         f"check_python_unbuffered.py: nao consegui executar {command}: ctest ausente\n"),
        ("ctest sem permissão", args, PermissionError("negado"), 1, "",
         f"check_python_unbuffered.py: nao consegui executar {command}: negado\n"),
        ("ctest sai com erro", args, (8, "", "  sintaxe ruim \n"), 1, "",
         f"check_python_unbuffered.py: {command} saiu com codigo 8: sintaxe ruim\n"),
        ("saída não é JSON", args, (0, "isto nao e JSON", ""), 1, "",
         "check_python_unbuffered.py: saida de 'ctest --show-only=json-v1' nao e' JSON valido: "
         "Expecting value: line 1 column 1 (char 0)\n"),
        ("ctest morto por sinal", args, (-9, "", "boom\n"), 1, "",
         f"check_python_unbuffered.py: {command} saiu com codigo -9: boom\n"),
    )
    try:
        return _selftest_check_cases("FALHAS DO ctest", build_dir, cases)
    finally:
        shutil.rmtree(build_dir, ignore_errors=True)


def selftest_real_main_usage_control():
    import shutil

    build_dir = _make_verdict_build_dir()
    missing_dir = build_dir / "missing"
    regular_file = build_dir / "arquivo"
    regular_file.write_text("x", encoding="utf-8")
    covered = (0, json.dumps(_fake_show_only_json([_test_entry("a_test", environment=["PYTHONUNBUFFERED=1"])])), "")
    usage = "check_python_unbuffered.py: usage: check_python_unbuffered.py --compare <build-dir>  |  --selftest\n"
    cases = (
        ("argv vazio", [], covered, 1, "", usage),
        ("sem --compare", ["--outro", str(build_dir)], covered, 1, "", usage),
        ("só --compare", ["--compare"], covered, 1, "", usage),
        ("argumento a mais", ["--compare", str(build_dir), "extra"], covered, 1, "", usage),
        ("pasta inexistente", ["--compare", str(missing_dir)], covered, 1, "",
         f"check_python_unbuffered.py: diretorio de build nao encontrado: {missing_dir}\n"),
        ("arquivo em vez de pasta", ["--compare", str(regular_file)], covered, 1, "",
         f"check_python_unbuffered.py: diretorio de build nao encontrado: {regular_file}\n"),
    )
    try:
        return _selftest_check_cases("USO DO real_main", build_dir, cases, reaches_ctest=False)
    finally:
        shutil.rmtree(build_dir, ignore_errors=True)


def _selftest_dispatch_trap():
    raise RuntimeError("main() dispatched to the selftest")


def selftest_main_dispatch_control():
    """main() must send --compare to real_main(), never to the selftest;
    the trap turns a wrong dispatch into a named failure."""
    import shutil

    build_dir = _make_verdict_build_dir()
    covered = (0, json.dumps(_fake_show_only_json([_test_entry("a_test", environment=["PYTHONUNBUFFERED=1"])])), "")
    command = f"'ctest --show-only=json-v1 --test-dir {build_dir}'"
    cases = (
        ("sem argumento", [SCRIPT_NAME], 1, "",
         "check_python_unbuffered.py: usage: check_python_unbuffered.py --compare <build-dir>  |  --selftest\n"),
        ("--compare válido", [SCRIPT_NAME, "--compare", str(build_dir)], None,
         f"check_python_unbuffered.py: 1 teste(s) lido(s) de {command}\n"
         "check_python_unbuffered.py: os 1 teste(s) carregam 'PYTHONUNBUFFERED=1'\n", ""),
    )
    saved_argv, saved_selftest = sys.argv, globals()["selftest_main"]
    globals()["selftest_main"] = _selftest_dispatch_trap
    try:
        for label, argv, expected_code, expected_out, expected_err in cases:
            sys.argv = argv
            code, out, err, _calls = _run_with_fake_ctest(covered, main)
            if code != expected_code or out != expected_out or err != expected_err:
                print(
                    f"selftest: DESPACHO DO main FALHOU ({label}: código {code}, out={out!r}, err={err!r})",
                    file=sys.stderr,
                )
                return False
    finally:
        sys.argv = saved_argv
        globals()["selftest_main"] = saved_selftest
        shutil.rmtree(build_dir, ignore_errors=True)
    if subprocess.run is not REAL_SUBPROCESS_RUN or sys.argv is not saved_argv or globals()["selftest_main"] is not saved_selftest:
        print(
            "selftest: DESPACHO DO main FALHOU (o seam não restaurou subprocess.run, sys.argv e selftest_main)",
            file=sys.stderr,
        )
        return False
    print(f"selftest: DESPACHO DO main OK ({len(cases)} casos)")
    return True


def selftest_check_harness_control():
    """The case checker must accept the right outcome and reject each wrong
    part (code, stdout, stderr, ctest argv); a checker that accepts
    everything would pass every gate mutant."""
    import contextlib
    import io
    import shutil

    build_dir = _make_verdict_build_dir()
    try:
        args = ["--compare", str(build_dir)]
        covered = (0, json.dumps(_fake_show_only_json([_test_entry("a_test", environment=["PYTHONUNBUFFERED=1"])])), "")
        good_out = (
            f"check_python_unbuffered.py: 1 teste(s) lido(s) de 'ctest --show-only=json-v1 --test-dir {build_dir}'\n"
            "check_python_unbuffered.py: os 1 teste(s) carregam 'PYTHONUNBUFFERED=1'\n"
        )
        good = ("certo", args, covered, None, good_out, "")
        wrong_cases = (
            (("errado", args, covered, 1, good_out, ""), True),
            (("errado", args, covered, None, good_out + "x", ""), True),
            (("errado", args, covered, None, good_out, "algo\n"), True),
            (("errado", args, covered, None, good_out, ""), False),
        )
        with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
            accepted = _selftest_check_cases("HARNESS certo", build_dir, (good,))
            rejected = [
                _selftest_check_cases("HARNESS errado", build_dir, (case,), reaches_ctest=reaches)
                for case, reaches in wrong_cases
            ]
    finally:
        shutil.rmtree(build_dir, ignore_errors=True)
    if accepted is not True or any(result is not False for result in rejected):
        print("selftest: HARNESS DOS CONTROLES FALHOU (aceita o certo e recusa cada errado)", file=sys.stderr)
        return False
    print(f"selftest: HARNESS DOS CONTROLES OK ({len(wrong_cases)} erros recusados)")
    return True


def _floor_problems(names):
    """Compares the names of the controls that ran with the literal tuple
    SELFTEST_CONTROL_NAMES. Returns a list of problems, each naming the
    controls that are missing, extra or repeated."""
    problems = []
    missing = [name for name in SELFTEST_CONTROL_NAMES if name not in names]
    extra = [name for name in names if name not in SELFTEST_CONTROL_NAMES]
    repeated = [name for index, name in enumerate(names) if names.count(name) > 1 and name not in names[:index]]
    if missing:
        problems.append(f"faltando: {missing!r}")
    if extra:
        problems.append(f"sobrando: {extra!r}")
    if repeated:
        problems.append(f"repetido: {repeated!r}")
    return problems


def _run_control(control):
    """Runs one control with its output captured. Returns (name, ok,
    captured_stderr). A control that raises, or that does not return True,
    fails under its own name."""
    import contextlib
    import io

    name = getattr(control, "__name__", "<sem nome>")
    out, err = io.StringIO(), io.StringIO()
    try:
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            ok = control()
    except Exception as exc:
        return name, False, err.getvalue() + f"{SCRIPT_NAME}: {name} lançou {type(exc).__name__}\n"
    return name, ok is True, err.getvalue()


def _verdict_of_controls(results):
    """Writes the captured stderr and the name of each failing control.
    Returns True only when every control passed."""
    for name, ok, captured in results:
        if not ok:
            sys.stderr.write(captured)
            print(f"{SCRIPT_NAME} --selftest: FALHOU ({name})", file=sys.stderr)
    return all(ok for _name, ok, _captured in results)


def selftest_decision_control():
    """selftest_main decides the exit by itself: one failing control, a wrong
    name list, or a clean run each produce a literal exit code and output.
    The controls are injected stubs, so no real control runs twice."""
    import contextlib
    import io

    def stub(name, ok):
        def control():
            return ok

        control.__name__ = name
        return control

    names = SELFTEST_CONTROL_NAMES
    all_ok = tuple(stub(name, True) for name in names)
    one_fails = tuple(stub(name, name != "selftest_floor_control") for name in names)
    renamed = tuple(stub(name, True) for name in names[:-1]) + (stub("selftest_extra", True),)
    cases = (
        ("tudo passa", all_ok, None,
         "check_python_unbuffered.py --selftest: os 18 controles OK\n", ""),
        ("um falha", one_fails, 1, "",
         "check_python_unbuffered.py --selftest: FALHOU (selftest_floor_control)\n"),
        ("nomes errados", renamed, 1, "",
         "check_python_unbuffered.py --selftest: FALHOU (piso do selftest: faltando: ['selftest_floor_control'])\n"
         "check_python_unbuffered.py --selftest: FALHOU (piso do selftest: sobrando: ['selftest_extra'])\n"),
    )
    for label, injected, expected_code, expected_out, expected_err in cases:
        out, err = io.StringIO(), io.StringIO()
        code = None
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            try:
                selftest_main(injected)
            except SystemExit as exc:
                code = exc.code
        if code != expected_code or out.getvalue() != expected_out or err.getvalue() != expected_err:
            print(
                f"selftest: DECISÃO DO selftest FALHOU ({label}: código {code!r}, out={out.getvalue()!r}, "
                f"err={err.getvalue()!r})",
                file=sys.stderr,
            )
            return False
    print(f"selftest: DECISÃO DO selftest OK ({len(cases)} casos)")
    return True


def selftest_entry_guard_control():
    """The entry guard turns a --selftest that never ran into exit 1 with its
    literal message. The module sentinel is set to False, then True, and
    restored in finally."""
    import contextlib
    import io

    saved = globals()["_SELFTEST_RAN"]
    cases = (
        ("não rodou", ["script", "--selftest"], False, 1,
         "check_python_unbuffered.py: FALHOU: --selftest não rodou o selftest\n"),
        ("rodou", ["script", "--selftest"], True, None, ""),
        ("sem --selftest", ["script", "--compare", "x"], False, None, ""),
    )
    try:
        for label, argv, ran, expected_code, expected_err in cases:
            globals()["_SELFTEST_RAN"] = ran
            out, err = io.StringIO(), io.StringIO()
            code = None
            with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
                try:
                    _check_selftest_ran(argv)
                except SystemExit as exc:
                    code = exc.code
            if code != expected_code or err.getvalue() != expected_err or out.getvalue():
                print(
                    f"selftest: GUARDA DA ENTRADA FALHOU ({label}: código {code!r}, err={err.getvalue()!r})",
                    file=sys.stderr,
                )
                return False
    finally:
        globals()["_SELFTEST_RAN"] = saved
    print(f"selftest: GUARDA DA ENTRADA OK ({len(cases)} casos)")
    return True


def selftest_floor_control():
    """The floor compares control names with the literal tuple: a missing,
    an extra or a repeated name, or a non-control in place of one, is named."""
    names = SELFTEST_CONTROL_NAMES
    cases = (
        ("completo", names, []),
        ("repetido dois", names[:-2] + ("selftest_positive_control", "selftest_shell_wrapped_python_without_command_string_caught"),
         ["faltando: ['selftest_entry_guard_control', 'selftest_floor_control']",
          "repetido: ['selftest_positive_control', 'selftest_shell_wrapped_python_without_command_string_caught']"]),
        ("faltando um", names[1:], ["faltando: ['selftest_positive_control']"]),
        ("sobrando um", names + ("selftest_extra_control",), ["sobrando: ['selftest_extra_control']"]),
        ("repetido três vezes", names[:-2] + ("selftest_positive_control", "selftest_positive_control"),
         ["faltando: ['selftest_entry_guard_control', 'selftest_floor_control']",
          "repetido: ['selftest_positive_control']"]),
        ("repetido no lugar do piso", names[:-1] + ("selftest_positive_control",),
         ["faltando: ['selftest_floor_control']", "repetido: ['selftest_positive_control']"]),
        ("não-controle no lugar do piso", names[:-1] + ("<sem nome>",),
         ["faltando: ['selftest_floor_control']", "sobrando: ['<sem nome>']"]),
    )
    for label, ran, expected in cases:
        problems = _floor_problems(ran)
        if problems != expected:
            print(f"selftest: PISO POR NOME FALHOU ({label}: {problems!r})", file=sys.stderr)
            return False
    print(f"selftest: PISO POR NOME OK ({len(cases)} casos)")
    return True


def selftest_verdict_control():
    """The verdict names each failing control and returns False; when every
    control passes it returns True and writes nothing."""
    import contextlib
    import io

    def run(results):
        out, err = io.StringIO(), io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            verdict = _verdict_of_controls(results)
        return verdict, out.getvalue(), err.getvalue()

    cases = (
        ("todos passam", (("um_a", True, ""), ("um_b", True, "")), (True, "", "")),
        ("um falha", (("um_a", True, ""), ("um_b", False, "dentro do controle\n")),
         (False, "", "dentro do controle\ncheck_python_unbuffered.py --selftest: FALHOU (um_b)\n")),
    )
    for label, results, expected in cases:
        if run(results) != expected:
            print(f"selftest: VEREDITO DOS CONTROLES FALHOU ({label}: {run(results)!r})", file=sys.stderr)
            return False

    def noisy():
        print("ruido", file=sys.stderr)
        return True

    def noisy_failing():
        print("pista", file=sys.stderr)
        return False

    def truthy():
        return 1

    def boom():
        raise KeyError("x")

    leak = io.StringIO()
    with contextlib.redirect_stderr(leak):
        ran = (
            _run_control(noisy),
            _run_control(noisy_failing),
            _run_control(truthy),
            _run_control(boom),
            _run_control(True),
        )
    expected_ran = (
        ("noisy", True, "ruido\n"),
        ("noisy_failing", False, "pista\n"),
        ("truthy", False, ""),
        ("boom", False, "check_python_unbuffered.py: boom lançou KeyError\n"),
        ("<sem nome>", False, "check_python_unbuffered.py: <sem nome> lançou TypeError\n"),
    )
    if ran != expected_ran or leak.getvalue() != "":
        print(f"selftest: VEREDITO DOS CONTROLES FALHOU (captura: {ran!r}, vazou={leak.getvalue()!r})", file=sys.stderr)
        return False
    print(f"selftest: VEREDITO DOS CONTROLES OK ({len(cases) + len(expected_ran)} casos)")
    return True


def selftest_main_entry_control():
    """main() with --selftest must call selftest_main() exactly once. A
    sentinel takes the place of the real selftest, so nothing else runs."""
    import contextlib
    import io

    calls = []
    saved_argv, saved_selftest = sys.argv, globals()["selftest_main"]
    globals()["selftest_main"] = lambda: calls.append("chamado")
    sys.argv = [SCRIPT_NAME, "--selftest"]
    out, err = io.StringIO(), io.StringIO()
    code = None
    try:
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            try:
                main()
            except SystemExit as exc:
                code = exc.code
    finally:
        sys.argv = saved_argv
        globals()["selftest_main"] = saved_selftest
    if calls != ["chamado"] or code is not None or out.getvalue() or err.getvalue():
        print(
            f"selftest: ENTRADA DO selftest FALHOU (chamadas {calls!r}, código {code!r}, "
            f"out={out.getvalue()!r}, err={err.getvalue()!r})",
            file=sys.stderr,
        )
        return False
    print("selftest: ENTRADA DO selftest OK (main chama selftest_main uma vez)")
    return True


def selftest_main(injected=None):
    global _SELFTEST_RAN
    _SELFTEST_RAN = True
    controls = injected if injected is not None else (
        selftest_positive_control,
        selftest_shell_wrapped_python_without_command_string_caught,
        selftest_missing_environment_property_counted,
        selftest_empty_tests_list_reproves,
        selftest_real_main_reproves_missing_build_dir,
        selftest_real_main_reproves_malformed_ctestfile,
        selftest_real_main_reproves_on_missing,
        selftest_real_main_reproves_on_empty_test_list,
        selftest_real_main_verdict_control,
        selftest_ctest_failure_paths_control,
        selftest_real_main_usage_control,
        selftest_main_dispatch_control,
        selftest_check_harness_control,
        selftest_main_entry_control,
        selftest_verdict_control,
        selftest_decision_control,
        selftest_entry_guard_control,
        selftest_floor_control,
    )
    results = [_run_control(control) for control in controls]
    problems = _floor_problems([name for name, _ok, _captured in results])
    _verdict_of_controls(results)
    failed = [name for name, ok, _captured in results if not ok]
    if problems:
        for problem in problems:
            print(f"{SCRIPT_NAME} --selftest: FALHOU (piso do selftest: {problem})", file=sys.stderr)
        sys.exit(1)
    if failed:
        sys.exit(1)
    print(f"{SCRIPT_NAME} --selftest: os {len(results)} controles OK")


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    else:
        real_main(args)


def _check_selftest_ran(argv):
    """Runs after main() returns: --selftest that never reached selftest_main()
    (for example, a dispatch that was removed) must not exit 0."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print(f"{SCRIPT_NAME}: FALHOU: --selftest não rodou o selftest", file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    main()
    _check_selftest_ran(sys.argv)
