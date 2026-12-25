#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_container_kill_order.py - a regra "fatal_error_smoke roda por
# ULTIMO entre as fixtures do container" vivia SO' como comentario em
# .github/workflows/ci.yml (o proprio cabecalho do passo "WL-DISPLAY
# fatia C" ja dizia isso, verbatim, ha' semanas). Comentario nao e'
# portao: em 13/09/2026 CONTAINER-LEAK-COUNTER S4 (alloc_cycle_growth_
# smoke, commit e69fe40) foi acrescentada DEPOIS do passo que mata o
# compositor, precisando dele vivo pra reabrir display/shell/janela/
# contexto GL - o job real reprovou nas duas pernas (run 34771360899,
# jobs 103761435188/103761435190/103762867408), custando um ciclo
# inteiro de diagnostico antes do conserto (commit 8e88ac5, que trocou
# a ordem dos dois passos e virou a fonte deste item). Este script E'
# o mecanismo que falta pra ninguem repetir o erro calado.
#
# O QUE ESTE PORTAO PROVA: dentro do job `wayland-container` de ci.yml,
# nenhuma fixture roda DEPOIS de fatal_error_smoke.cpp (WL-DISPLAY
# fatia C) - a unica fixture que mata de proposito o kwin_wayland do
# proprio container (`std::system("pkill -x kwin_wayland")`, tests/
# container/fatal_error_smoke.cpp), sem reinicio (tests/container/
# run_compositor.sh's own header comment: o container sobrevive, o
# compositor nao). Qualquer fixture que precise do compositor vivo -
# e nenhuma fixture deste diretorio faz outra coisa - tem que rodar
# ANTES dela.
#
# COMO A ORDEM E' MEDIDA, ESTRUTURAL, NUNCA POR SUBSTRING SOLTA: a
# mesma fonte de verdade que tests/tools/check_container_fixture_
# inventory.py ja usa para "este passo executou UMA fixture real do
# container" - a linha `echo "<nome>" >> parity_inventory.txt` que
# cada passo real de fixture tem, sempre logo apos a chamada de
# tests/container/exec_fixture.sh (P-0). Casar por essa linha, e nao
# pela chamada de exec_fixture.sh em si, evita dois riscos: (1) a
# chamada de exec_fixture.sh carrega expressao condicional do GitHub
# Actions (${{ matrix.perna == 'asan' && ... }}) que dificultaria um
# regex confiavel; (2) o UNICO controle negativo deste job que tambem
# chama exec_fixture.sh (cn5, GODS_LAWS.md L-45/CONTAINER-LOG-SIGNAL-
# FIRST) nunca termina com um nome de fixture solto - termina com
# redirecionamento de shell - e por isso nunca gera uma linha de
# append, o que already o exclui deste inventario por CONSTRUCAO, sem
# precisar de lista de excecao nenhuma. A ORDEM das linhas de append
# no arquivo E' a ordem em que o job de fato executa as fixtures -
# GitHub Actions roda os passos de um `steps:` na ordem em que
# aparecem no YAML, sem excecao.
#
# PISO DE VARREDURA (GODS_LAWS.md GL-40): zero linhas de append
# encontradas no job e' coleta quebrada - o proprio verificador parou
# de enxergar o arquivo (job renomeado, indentacao mudou, o mecanismo
# de append foi substituido por outro) - nunca "nenhuma fixture no
# job", que nao e' um estado real deste projeto.
#
# ONDE ISTO RODA: e' verificacao de TEXTO de .github/workflows/ci.yml,
# nenhum Docker envolvido - mesma fronteira que container_fixture_
# inventory_test ja usa, e pelo mesmo motivo roda identico nas CINCO
# plataformas, sem entrada em tests/parity_exceptions.txt nem tests/
# parity_aliases.txt (nenhuma delas e' Windows-specific nem Unix-
# specific).
#
# Usage:
#   check_container_kill_order.py --compare <ci.yml>
#   check_container_kill_order.py --selftest
#
# Cada funcao faz uma coisa (GODS_LAWS.md GL-17).

import os
import re
import sys

SCRIPT_NAME = "check_container_kill_order.py"

WAYLAND_CONTAINER_JOB = "wayland-container"

# A UNICA fixture deste diretorio que mata o compositor do proprio
# container de proposito (tests/container/fatal_error_smoke.cpp,
# std::system("pkill -x kwin_wayland")) - constante nomeada, igual a
# WAYLAND_CONTAINER_JOB acima, em vez de tentar "descobrir" a intencao
# por leitura de comentario (fragil, nao estrutural).
KILLER_FIXTURE = "fatal_error_smoke"


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


# --- parsing -------------------------------------------------------------


# Job top-level dentro de `jobs:` neste arquivo e' sempre indentado por
# exatamente 2 espacos, com o nome do job e ":" sozinhos na linha
# (mesma verificacao que tests/tools/check_container_fixture_inventory.
# py's own extract_job_block ja prova contra o arquivo real - copiada
# aqui, nao importada, porque estes scripts sao atomos independentes
# por desenho desta casa, ver o restante de tests/tools/).
_JOB_HEADER_RE = re.compile(r"^  [A-Za-z][A-Za-z0-9_-]*:\s*$")


def extract_job_block(ci_yml_text, job_name):
    target_re = re.compile(r"^  " + re.escape(job_name) + r":\s*$")
    lines = ci_yml_text.splitlines()
    start = None
    for i, line in enumerate(lines):
        if start is None:
            if target_re.match(line):
                start = i
            continue
        if _JOB_HEADER_RE.match(line) and not target_re.match(line):
            return "\n".join(lines[start:i])
    if start is not None:
        return "\n".join(lines[start:])
    return None


# Mesma regex que check_container_fixture_inventory.py's own _APPEND_RE
# - casa a linha inteira "echo "<nome>" >> parity_inventory.txt" por
# estrutura (a linha tem essa forma exata), nunca por "a palavra
# aparece em algum lugar da linha" (GODS_LAWS.md L-17: criterio largo
# ja editou o item errado neste projeto).
_APPEND_RE = re.compile(r'echo\s+"([A-Za-z0-9_]+)"\s*>>\s*parity_inventory\.txt')


def parse_fixture_order(job_block_text):
    """Devolve a lista de nomes de fixture, NA ORDEM em que os passos
    do job aparecem no arquivo - que e' a ordem em que o GitHub Actions
    de fato os executa."""
    order = []
    for line in job_block_text.splitlines():
        m = _APPEND_RE.search(line)
        if m:
            order.append(m.group(1))
    return order


# --- comparison logic ------------------------------------------------------


# Veredicto inteiro como lista de erros - vazia significa que o portao
# passa. Piso de varredura (GODS_LAWS.md GL-40) primeiro: zero fixtures
# e' coleta quebrada, nunca "job sem fixture nenhuma".
def run_check(fixture_order):
    errors = []

    if not fixture_order:
        errors.append(
            f"varredura vazia: nenhuma linha 'echo \"<nome>\" >> parity_inventory.txt' "
            f"encontrada no job {WAYLAND_CONTAINER_JOB!r} de .github/workflows/ci.yml - "
            "GODS_LAWS.md GL-40, isto e sinal de coleta quebrada, nunca de ausencia real "
            "de fixtures"
        )
        return errors

    if KILLER_FIXTURE not in fixture_order:
        # Fora de escopo deste portao (que verifica ORDEM, nao
        # presenca): se a fixture assassina sumir do job, nao ha
        # posicao nenhuma pra comparar, e a regra de ordem fica
        # vacuamente satisfeita. Outro portao cobriria a presenca.
        return errors

    killer_index = fixture_order.index(KILLER_FIXTURE)
    after_killer = fixture_order[killer_index + 1 :]
    for name in after_killer:
        errors.append(
            f"{name}: roda DEPOIS de {KILLER_FIXTURE!r} no job {WAYLAND_CONTAINER_JOB!r} - "
            f"{KILLER_FIXTURE!r} mata o compositor deste container de proposito (tests/"
            "container/fatal_error_smoke.cpp) e run_compositor.sh nunca o reinicia; "
            f"qualquer fixture que precise do compositor vivo tem que rodar ANTES de "
            f"{KILLER_FIXTURE!r}, nunca depois (medido quebrando de verdade: run "
            "34771360899, jobs 103761435188/103761435190)"
        )

    return errors


# --- real mode -------------------------------------------------------------


def _read_file(path):
    try:
        with open(path, "r", encoding="utf-8") as handle:
            return handle.read()
    except OSError as exc:
        fail(f"arquivo nao encontrado: {path} ({exc})")


def real_main(args):
    if len(args) != 1:
        fail("usage: check_container_kill_order.py --compare <ci.yml>")
    (ci_yml_path,) = args

    ci_yml_text = _read_file(ci_yml_path)

    job_block = extract_job_block(ci_yml_text, WAYLAND_CONTAINER_JOB)
    if job_block is None:
        fail(f"job {WAYLAND_CONTAINER_JOB!r} nao encontrado em {ci_yml_path}")

    fixture_order = parse_fixture_order(job_block)

    print(f"{SCRIPT_NAME}: {len(fixture_order)} fixture(s) no job {WAYLAND_CONTAINER_JOB!r}, na ordem: " + ", ".join(fixture_order))

    errors = run_check(fixture_order)
    if errors:
        print(f"{SCRIPT_NAME}: REPROVADO ({len(errors)} problema(s)):", file=sys.stderr)
        for error in errors:
            print(f"  - {error}", file=sys.stderr)
        sys.exit(1)

    if KILLER_FIXTURE in fixture_order:
        print(f"{SCRIPT_NAME}: OK - {KILLER_FIXTURE!r} e' a ultima fixture do job, nenhuma depois dela")
    else:
        print(f"{SCRIPT_NAME}: OK - {KILLER_FIXTURE!r} nao esta no job, regra de ordem vacuamente satisfeita")


# --- fixtures and controls for --selftest -----------------------------


_FAKE_CI_YML_GOOD_ORDER = """\
jobs:
  other-job:
    steps:
      - run: echo "not_this_one" >> parity_inventory.txt

  wayland-container:
    steps:
      - run: |
          docker exec glintfx-wltest-clean a
          echo "a" >> parity_inventory.txt
      - run: |
          docker exec glintfx-wltest-clean b
          echo "b" >> parity_inventory.txt
      - run: |
          docker exec glintfx-wltest-clean fatal_error_smoke
          echo "fatal_error_smoke" >> parity_inventory.txt

  lint:
    steps:
      - run: echo "also_not_this" >> parity_inventory.txt
"""

_FAKE_CI_YML_BAD_ORDER = """\
jobs:
  wayland-container:
    steps:
      - run: |
          docker exec glintfx-wltest-clean a
          echo "a" >> parity_inventory.txt
      - run: |
          docker exec glintfx-wltest-clean fatal_error_smoke
          echo "fatal_error_smoke" >> parity_inventory.txt
      - run: |
          docker exec glintfx-wltest-clean alloc_cycle_growth_smoke
          echo "alloc_cycle_growth_smoke" >> parity_inventory.txt
"""

_FAKE_CI_YML_NO_FIXTURES = """\
jobs:
  wayland-container:
    steps:
      - run: echo hello world
      - run: docker build -t x .
"""


def selftest_bad_order_reproves():
    """VERMELHO#1 - uma fixture depois da que mata o compositor tem
    que reprovar. Este e' exatamente o cenario que quebrou o job real
    em 13/09/2026 antes do commit 8e88ac5."""
    order = parse_fixture_order(extract_job_block(_FAKE_CI_YML_BAD_ORDER, WAYLAND_CONTAINER_JOB))
    errors = run_check(order)
    if not errors:
        print("selftest: VERMELHO#1 FALHOU (fixture depois da que mata o compositor deveria ter reprovado)", file=sys.stderr)
        return False
    if not any("alloc_cycle_growth_smoke" in e and KILLER_FIXTURE in e for e in errors):
        print(f"selftest: VERMELHO#1 FALHOU (reprovou, mas nao citou 'alloc_cycle_growth_smoke' depois de {KILLER_FIXTURE!r}): {errors}", file=sys.stderr)
        return False
    print(f"selftest: VERMELHO#1 OK (fixture fora de ordem pega, nomeada): {errors}")
    return True


def selftest_good_order_passes():
    """A ordem certa (fatal_error_smoke por ultimo) tem que passar,
    zero erros."""
    order = parse_fixture_order(extract_job_block(_FAKE_CI_YML_GOOD_ORDER, WAYLAND_CONTAINER_JOB))
    errors = run_check(order)
    if errors:
        print(f"selftest: ORDEM CERTA FALHOU (esperava zero erros, veio {errors})", file=sys.stderr)
        return False
    print("selftest: ORDEM CERTA OK (fatal_error_smoke por ultimo, zero erro)")
    return True


def selftest_no_fixtures_reproves():
    """VERMELHO#2 - piso de varredura (GODS_LAWS.md GL-40): zero passos
    de fixture no job tem que reprovar, nunca passar calado."""
    order = parse_fixture_order(extract_job_block(_FAKE_CI_YML_NO_FIXTURES, WAYLAND_CONTAINER_JOB))
    errors = run_check(order)
    if not errors:
        print("selftest: VERMELHO#2 FALHOU (job sem fixture nenhuma deveria ter reprovado pelo piso)", file=sys.stderr)
        return False
    if not any("varredura vazia" in e and WAYLAND_CONTAINER_JOB in e for e in errors):
        print(f"selftest: VERMELHO#2 FALHOU (sem 'varredura vazia'/{WAYLAND_CONTAINER_JOB}): {errors}", file=sys.stderr)
        return False
    print(f"selftest: VERMELHO#2 OK (piso de varredura pego): {errors}")
    return True


def selftest_killer_absent_is_vacuous():
    """Se a fixture assassina nao estiver no job (fora do escopo deste
    portao), a regra de ordem e' vacuamente satisfeita - nao e' erro
    de piso (ha' fixtures), so nao ha' o que comparar."""
    order = ["a", "b", "c"]
    errors = run_check(order)
    if errors:
        print(f"selftest: AUSENCIA DA ASSASSINA FALHOU (deveria ser vacuamente satisfeito, veio {errors})", file=sys.stderr)
        return False
    print("selftest: AUSENCIA DA ASSASSINA OK (sem a fixture assassina no job, ordem vacuamente satisfeita)")
    return True


def selftest_parsing_round_trip():
    """extract_job_block tem que isolar SO' o bloco do job pedido -
    nomes de outros jobs (not_this_one/also_not_this) nunca podem
    vazar pro parsing de fixture_order."""
    block = extract_job_block(_FAKE_CI_YML_GOOD_ORDER, WAYLAND_CONTAINER_JOB)
    if block is None or "not_this_one" in block or "also_not_this" in block:
        print(f"selftest: PARSING FALHOU (extract_job_block vazou de outro job): {block!r}", file=sys.stderr)
        return False
    order = parse_fixture_order(block)
    if order != ["a", "b", "fatal_error_smoke"]:
        print(f"selftest: PARSING FALHOU (ordem lida nao bate com a esperada): {order}", file=sys.stderr)
        return False
    print(f"selftest: PARSING OK (bloco escopado ao job, ordem correta lida): {order}")
    return True


# Verdict controls: the controls above call run_check() and the parsers and
# only look for a word in the errors. The ones below pin, as literals written
# by hand, the exact lines and the exit code of every path of real_main(), the
# parsers on ordered fixtures, the dispatch of main(), the entry guard and the
# floor. The floor compares the NAMES of the controls actually run (recorded by
# control()) with the literal tuple below: a control removed, duplicated, added
# or replaced by a literal fails naming the control at fault.
# The gate's own message texts copied below ("nao encontrado", "nao esta",
# "ultima", "ausencia") keep the gate's wording without accents on purpose:
# this change is scoped to the selftest. Every message the selftest writes
# itself is pt-br with accents.
SELFTEST_CONTROL_NAMES = (
    "VERMELHO#1",
    "ORDEM CERTA",
    "VERMELHO#2",
    "AUSÊNCIA DA ASSASSINA",
    "PARSING",
    "LINHAS DO real_main",
    "ORDEM DO ARQUIVO",
    "RECORTE DO JOB",
    "LEITURA DO ARQUIVO",
    "DESPACHO DO main",
    "GUARDA DA ENTRADA",
    "FLOOR BY NAME",
    "VERDICT EXIT",
)
# Set to True by selftest_main() only after every control passed; read by the
# entry guard at the bottom, so a dispatch that skips the selftest fails.
_SELFTEST_RAN = False

_PREFIX = "check_container_kill_order.py: "
_USAGE_COMPARE = _PREFIX + "usage: check_container_kill_order.py --compare <ci.yml>\n"
_USAGE_MAIN = _PREFIX + "usage: check_container_kill_order.py --compare <ci.yml>  |  --selftest\n"
_OK_LAST = _PREFIX + "OK - 'fatal_error_smoke' e' a ultima fixture do job, nenhuma depois dela\n"
_OK_ABSENT = _PREFIX + "OK - 'fatal_error_smoke' nao esta no job, regra de ordem vacuamente satisfeita\n"
_AFTER_TAIL = (
    ": roda DEPOIS de 'fatal_error_smoke' no job 'wayland-container' - 'fatal_error_smoke' mata o "
    "compositor deste container de proposito (tests/container/fatal_error_smoke.cpp) e "
    "run_compositor.sh nunca o reinicia; qualquer fixture que precise do compositor vivo tem que "
    "rodar ANTES de 'fatal_error_smoke', nunca depois (medido quebrando de verdade: run "
    "34771360899, jobs 103761435188/103761435190)\n"
)
_EMPTY_SCAN = (
    "  - varredura vazia: nenhuma linha 'echo \"<nome>\" >> parity_inventory.txt' encontrada no job "
    "'wayland-container' de .github/workflows/ci.yml - GODS_LAWS.md GL-40, isto e sinal de coleta "
    "quebrada, nunca de ausencia real de fixtures\n"
)
# Eight fixtures in reverse alphabetical order: a gate that sorts, dedups or
# reorders what it reads changes the literal lines below.
_REVERSE_EIGHT = ("zeta", "theta", "sigma", "omega", "kappa", "gamma", "delta", "alpha")


def _steps(names):
    return "".join(
        f"      - run: |\n          docker exec glintfx-wltest-clean {name}\n"
        f"          echo \"{name}\" >> parity_inventory.txt\n"
        for name in names
    )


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


_SELFTEST_FAILURES = 0


def _selftest_failed(label, detail):
    global _SELFTEST_FAILURES
    _SELFTEST_FAILURES += 1
    print(f"selftest: controle {label} FALHOU ({detail})", file=sys.stderr)
    return False


def _os_error_text(path):
    # The OS's own wording, read without the gate: the literal the message must carry.
    try:
        with open(path, "r", encoding="utf-8") as handle:
            handle.read()
    except OSError as exc:
        return str(exc)
    return ""


def _write(scratch, name, text):
    path = os.path.join(scratch, name)
    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(text)
    return path


def selftest_real_main_lines(scratch):
    good = _write(scratch, "good.yml", _FAKE_CI_YML_GOOD_ORDER)
    bad = _write(scratch, "bad.yml", _FAKE_CI_YML_BAD_ORDER)
    empty = _write(scratch, "empty.yml", _FAKE_CI_YML_NO_FIXTURES)
    absent = _write(scratch, "absent.yml", "jobs:\n  wayland-container:\n    steps:\n" + _steps(("a", "b")))
    no_job = _write(scratch, "no_job.yml", "jobs:\n  lint:\n    steps:\n" + _steps(("a",)))
    two_after = _write(
        scratch, "two_after.yml",
        "jobs:\n  wayland-container:\n    steps:\n" + _steps(("a", "fatal_error_smoke", "y", "x")),
    )
    missing = os.path.join(scratch, "missing.yml")
    order_line = _PREFIX + "{} fixture(s) no job 'wayland-container', na ordem: {}\n"
    cases = (
        ("ordem certa", [good], None, order_line.format(3, "a, b, fatal_error_smoke") + _OK_LAST, ""),
        ("assassina ausente", [absent], None, order_line.format(2, "a, b") + _OK_ABSENT, ""),
        ("uma depois da assassina", [bad], 1, order_line.format(3, "a, fatal_error_smoke, alloc_cycle_growth_smoke"),
         _PREFIX + "REPROVADO (1 problema(s)):\n  - alloc_cycle_growth_smoke" + _AFTER_TAIL),
        ("duas depois, na ordem do arquivo", [two_after], 1, order_line.format(4, "a, fatal_error_smoke, y, x"),
         _PREFIX + "REPROVADO (2 problema(s)):\n  - y" + _AFTER_TAIL + "  - x" + _AFTER_TAIL),
        ("varredura vazia", [empty], 1, order_line.format(0, ""), _PREFIX + "REPROVADO (1 problema(s)):\n" + _EMPTY_SCAN),
        ("job ausente", [no_job], 1, "", _PREFIX + f"job 'wayland-container' nao encontrado em {no_job}\n"),
        ("arquivo inexistente", [missing], 1, "",
         _PREFIX + f"arquivo nao encontrado: {missing} ({_os_error_text(missing)})\n"),
        ("sem argumento", [], 1, "", _USAGE_COMPARE),
        ("dois argumentos", [good, good], 1, "", _USAGE_COMPARE),
    )
    for label, args, expected_code, expected_out, expected_err in cases:
        _result, code, out, err = _run_gate(lambda args=args: real_main(args))
        if code != expected_code or out != expected_out or err != expected_err:
            return _selftest_failed("LINHAS DO real_main", f"{label}: saída={code!r}, out={out!r}, err={err!r}")
    print(f"selftest: controle LINHAS DO real_main OK ({len(cases)} casos)")
    return True


def selftest_file_order(scratch):
    del scratch
    passing = "jobs:\n  wayland-container:\n    steps:\n" + _steps(_REVERSE_EIGHT + ("fatal_error_smoke",))
    failing = "jobs:\n  wayland-container:\n    steps:\n" + _steps(("fatal_error_smoke",) + _REVERSE_EIGHT)
    order = parse_fixture_order(extract_job_block(passing, WAYLAND_CONTAINER_JOB))
    expected = ["zeta", "theta", "sigma", "omega", "kappa", "gamma", "delta", "alpha", "fatal_error_smoke"]
    if order != expected or run_check(order) != []:
        return _selftest_failed("ORDEM DO ARQUIVO", f"oito antes da assassina: ordem={order!r}")
    errors = run_check(parse_fixture_order(extract_job_block(failing, WAYLAND_CONTAINER_JOB)))
    named = [error.split(":", 1)[0] for error in errors]
    if named != ["zeta", "theta", "sigma", "omega", "kappa", "gamma", "delta", "alpha"]:
        return _selftest_failed("ORDEM DO ARQUIVO", f"oito depois da assassina: nomeados={named!r}")
    # The killer listed twice: everything after the FIRST one is reproved.
    twice = run_check(["a", "fatal_error_smoke", "b", "fatal_error_smoke"])
    if [error.split(":", 1)[0] for error in twice] != ["b", "fatal_error_smoke"]:
        return _selftest_failed("ORDEM DO ARQUIVO", f"assassina duas vezes: {twice!r}")
    # Without the killer the verdict is an empty LIST, never another falsy value.
    vacuous = run_check(_REVERSE_EIGHT)
    if type(vacuous) is not list or vacuous != []:
        return _selftest_failed("ORDEM DO ARQUIVO", f"sem a assassina: {vacuous!r}")
    print("selftest: controle ORDEM DO ARQUIVO OK (4 casos, oito fixtures em ordem inversa)")
    return True


def selftest_job_block_scope(scratch):
    del scratch
    cases = (
        ("job no fim do arquivo",
         "jobs:\n  lint:\n    x: 1\n  wayland-container:\n    a: 1\n    b: 2",
         "  wayland-container:\n    a: 1\n    b: 2"),
        ("job seguido de outro job",
         "jobs:\n  wayland-container:\n    a: 1\n  lint:\n    b: 2\n",
         "  wayland-container:\n    a: 1"),
        ("mesmo cabeçalho repetido não corta o bloco",
         "jobs:\n  wayland-container:\n    a: 1\n  wayland-container:\n    b: 2\n  lint:\n    c: 3\n",
         "  wayland-container:\n    a: 1\n  wayland-container:\n    b: 2"),
        ("cabeçalho com espaço no fim",
         "jobs:\n  wayland-container:   \n    a: 1\n  lint:  \n    b: 2\n",
         "  wayland-container:   \n    a: 1"),
        ("indentação de quatro espaços não é job", "jobs:\n    wayland-container:\n      a: 1\n", None),
        ("nome com sufixo não é o job", "jobs:\n  wayland-container-x:\n    a: 1\n", None),
        ("nome parecido não é o job", "jobs:\n  wayland_container:\n    a: 1\n", None),
        ("arquivo vazio", "", None),
    )
    for label, text, expected in cases:
        block = extract_job_block(text, WAYLAND_CONTAINER_JOB)
        if block != expected:
            return _selftest_failed("RECORTE DO JOB", f"{label}: bloco={block!r}")
    lines = (
        ('          echo "ok_1" >> parity_inventory.txt', ["ok_1"]),
        ('echo  "spaced"   >>   parity_inventory.txt', ["spaced"]),
        ('echo "dash-name" >> parity_inventory.txt', []),
        ('echo "a" >> other_inventory.txt', []),
        ('echo "a" > parity_inventory.txt', []),
        ("echo a >> parity_inventory.txt", []),
    )
    for line, expected in lines:
        if parse_fixture_order(line) != expected:
            return _selftest_failed("RECORTE DO JOB", f"linha {line!r}: lida={parse_fixture_order(line)!r}")
    print(f"selftest: controle RECORTE DO JOB OK ({len(cases) + len(lines)} casos)")
    return True


def selftest_read_errors(scratch):
    invalid = os.path.join(scratch, "invalid_utf8.yml")
    with open(invalid, "wb") as handle:
        handle.write(b"jobs:\n  wayland-container:\n    \xff\xfe\n")
    _result, code, out, err = _run_gate(lambda: real_main([invalid]))
    # Bytes that are not UTF-8 raise a non-OSError: the gate must never pass them.
    if code != "exception UnicodeDecodeError" or out != "" or err != "":
        return _selftest_failed("LEITURA DO ARQUIVO", f"utf-8 inválido: saída={code!r}, err={err!r}")
    # Environment fact (fato do ambiente, LINE_ENDING): the line ending built below is a synthetic
    # fixture of a Windows checkout's line ending, not a comparison against this machine's state.
    crlf = _write(scratch, "crlf.yml", _FAKE_CI_YML_GOOD_ORDER.replace("\n", "\r\n"))
    with open(crlf, "rb") as handle:
        has_crlf = b"\r\n" in handle.read()
    _result, code, out, err = _run_gate(lambda: real_main([crlf]))
    expected_out = _PREFIX + "3 fixture(s) no job 'wayland-container', na ordem: a, b, fatal_error_smoke\n" + _OK_LAST
    if not has_crlf or code is not None or out != expected_out or err != "":
        return _selftest_failed("LEITURA DO ARQUIVO", f"fim de linha CRLF: saída={code!r}, out={out!r}, err={err!r}")
    print("selftest: controle LEITURA DO ARQUIVO OK (2 casos)")
    return True


def _selftest_dispatch_trap():
    raise RuntimeError("main() dispatched to the selftest")


def selftest_main_dispatch(scratch):
    # main() sends --compare to real_main(), --selftest to the selftest (a
    # trap here) and anything else to the usage line, exit 1.
    good = _write(scratch, "dispatch_good.yml", _FAKE_CI_YML_GOOD_ORDER)
    cases = (
        ("sem argumento", [SCRIPT_NAME], 1, "", _USAGE_MAIN),
        ("modo desconhecido", [SCRIPT_NAME, "--outro", good], 1, "", _USAGE_MAIN),
        ("arquivo sem --compare", [SCRIPT_NAME, good], 1, "", _USAGE_MAIN),
        ("--compare sem arquivo", [SCRIPT_NAME, "--compare"], 1, "", _USAGE_COMPARE),
        ("--compare com arquivo", [SCRIPT_NAME, "--compare", good], None,
         _PREFIX + "3 fixture(s) no job 'wayland-container', na ordem: a, b, fatal_error_smoke\n" + _OK_LAST, ""),
        ("--selftest vai ao selftest", [SCRIPT_NAME, "--selftest"], "exception RuntimeError", "", ""),
    )
    saved_argv, saved_selftest = sys.argv, globals()["selftest_main"]
    globals()["selftest_main"] = _selftest_dispatch_trap
    try:
        for label, argv, expected_code, expected_out, expected_err in cases:
            sys.argv = argv
            _result, code, out, err = _run_gate(main)
            if code != expected_code or out != expected_out or err != expected_err:
                return _selftest_failed("DESPACHO DO main", f"{label}: saída={code!r}, out={out!r}, err={err!r}")
    finally:
        sys.argv = saved_argv
        globals()["selftest_main"] = saved_selftest
    print(f"selftest: controle DESPACHO DO main OK ({len(cases)} casos)")
    return True


def selftest_entry_guard(scratch):
    # The entry guard turns a --selftest that never ran into exit 1 with its
    # literal message. The sentinel is set to False, then True, and restored.
    del scratch
    cases = (
        ("não rodou", [SCRIPT_NAME, "--selftest"], False, 1,
         _PREFIX + "FALHOU: --selftest não rodou o selftest (o main não o despachou)\n"),
        ("rodou", [SCRIPT_NAME, "--selftest"], True, None, ""),
        ("modo --compare", [SCRIPT_NAME, "--compare", "ci.yml"], False, None, ""),
        ("sem argumento", [SCRIPT_NAME], False, None, ""),
        ("--selftest só no lugar do nome do script", ["--selftest"], False, None, ""),
    )
    saved = globals()["_SELFTEST_RAN"]
    if saved is not False:
        # Only the end of selftest_main() may set it: here it must still be off.
        return _selftest_failed("GUARDA DA ENTRADA", f"sentinela ligada antes do fim do selftest: {saved!r}")
    try:
        for label, argv, ran, expected_code, expected_err in cases:
            globals()["_SELFTEST_RAN"] = ran
            _result, code, out, err = _run_gate(lambda argv=argv: _check_selftest_ran(argv))
            if code != expected_code or out != "" or err != expected_err:
                return _selftest_failed("GUARDA DA ENTRADA", f"{label}: saída={code!r}, err={err!r}")
    finally:
        globals()["_SELFTEST_RAN"] = saved
    # The real entry: main() with a --selftest whose selftest does nothing must itself exit 1 with the line.
    saved_selftest, saved_argv = globals()["selftest_main"], sys.argv
    globals()["selftest_main"] = lambda: None
    sys.argv = [SCRIPT_NAME, "--selftest"]
    globals()["_SELFTEST_RAN"] = False
    try:
        _result, code, out, err = _run_gate(main)
    finally:
        globals()["selftest_main"] = saved_selftest
        sys.argv = saved_argv
        globals()["_SELFTEST_RAN"] = saved
    expected_err = _PREFIX + "FALHOU: --selftest não rodou o selftest (o main não o despachou)\n"
    if code != 1 or out != "" or err != expected_err:
        return _selftest_failed("GUARDA DA ENTRADA", f"main sem despacho: saída={code!r}, err={err!r}")
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases) + 1} casos)")
    return True


def _floor_problems(ran):
    expected = list(SELFTEST_CONTROL_NAMES)
    tuple_repeated = list(dict.fromkeys(name for name in expected if expected.count(name) > 1))
    if tuple_repeated:
        return [f"repetido na tupla SELFTEST_CONTROL_NAMES: {tuple_repeated}"]
    missing = [name for name in expected if name not in ran]
    extra = [name for name in ran if name not in expected]
    repeated = list(dict.fromkeys(name for name in ran if ran.count(name) > 1))
    problems = []
    if missing:
        problems.append(f"faltando: {missing}")
    if extra:
        problems.append(f"sobrando: {extra}")
    if repeated:
        problems.append(f"repetido: {repeated}")
    if not problems and list(ran) != expected:
        divergent = [name for index, name in enumerate(ran) if index >= len(expected) or expected[index] != name]
        problems.append(f"fora de ordem: {divergent}")
    return problems


def selftest_floor_by_name(scratch):
    # Known-bad records: each must be named; the complete record passes.
    del scratch
    names = SELFTEST_CONTROL_NAMES
    cases = (
        ("completo", list(names), []),
        ("removido", list(names[1:]), ["faltando: ['VERMELHO#1']"]),
        ("duplicado", list(names) + ["PARSING"], ["repetido: ['PARSING']"]),
        ("acrescentado (contagem acima)", list(names) + ["EXTRA"], ["sobrando: ['EXTRA']"]),
        ("trocado por duplicata", list(names[:-1]) + ["VERMELHO#1"],
         [f"faltando: ['{names[-1]}']", "repetido: ['VERMELHO#1']"]),
        ("trocado por True (sem registro)", list(names[:-1]), [f"faltando: ['{names[-1]}']"]),
        ("fora de ordem", [names[1], names[0]] + list(names[2:]), ["fora de ordem: ['ORDEM CERTA', 'VERMELHO#1']"]),
        ("vazio", [], [f"faltando: {list(names)}"]),
    )
    for label, ran, expected in cases:
        problems = _floor_problems(ran)
        if problems != expected:
            return _selftest_failed("FLOOR BY NAME", f"{label}: {problems!r}")
    saved_names = globals()["SELFTEST_CONTROL_NAMES"]
    globals()["SELFTEST_CONTROL_NAMES"] = saved_names + ("PARSING",)
    try:
        tuple_problems = _floor_problems(list(names))
    finally:
        globals()["SELFTEST_CONTROL_NAMES"] = saved_names
    if tuple_problems != ["repetido na tupla SELFTEST_CONTROL_NAMES: ['PARSING']"]:
        return _selftest_failed("FLOOR BY NAME", f"tupla com duplicata: {tuple_problems!r}")
    # The verdict: a failed control or a broken floor is exit 1 with its FALHOU line; a clean record is 0.
    verdicts = (
        ("controle falso", [True, False], list(names), 1, f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)\n"),
        ("tudo verde", [True] * len(names), list(names), 0, ""),
        ("piso quebrado", [True] * (len(names) - 1), list(names[:-1]), 1,
         f"{SCRIPT_NAME} --selftest: FALHOU (piso de controles: faltando: ['{names[-1]}'])\n"),
    )
    for label, controls, ran, expected_code, expected_err in verdicts:
        code, _exit, _out, err = _run_gate(lambda controls=controls, ran=ran: _final_verdict(controls, ran))
        if code != expected_code or err != expected_err:
            return _selftest_failed("FLOOR BY NAME", f"veredito {label}: rc={code!r}, err={err!r}")
    # _selftest_failed returns False and writes its line to stderr only.
    saved_failures = globals()["_SELFTEST_FAILURES"]
    result, _code, out, err = _run_gate(lambda: _selftest_failed("FLOOR BY NAME", "amostra"))
    counted = globals()["_SELFTEST_FAILURES"] - saved_failures
    globals()["_SELFTEST_FAILURES"] = saved_failures
    if result is not False or counted != 1 or out != "" or err != "selftest: controle FLOOR BY NAME FALHOU (amostra)\n":
        return _selftest_failed("FLOOR BY NAME", f"_selftest_failed: {result!r}, out={out!r}, err={err!r}")
    print(f"selftest: controle FLOOR BY NAME OK ({len(cases) + len(verdicts) + 2} casos)")
    return True


def _final_verdict(controls, ran):
    """Exit code of the selftest: 0 only when the floor holds and every control passed."""
    problems = [] if ran is None else _floor_problems(ran)
    for problem in problems:
        print(f"{SCRIPT_NAME} --selftest: FALHOU (piso de controles: {problem})", file=sys.stderr)
    if problems:
        return 1
    if not all(controls):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        return 1
    return 0


def _finish(controls, ran):
    """Exits 1 when the verdict or the failure counter says so; returns only on a clean record."""
    rc = _final_verdict(controls, ran)
    if rc or _SELFTEST_FAILURES:
        sys.exit(1)


def selftest_verdict_exit(scratch):
    # The exit path of selftest_main, run in-process on fake records: a failing
    # control must exit 1 with its line, a clean record must return normally.
    del scratch
    names = list(SELFTEST_CONTROL_NAMES)
    saved_failures = globals()["_SELFTEST_FAILURES"]
    globals()["_SELFTEST_FAILURES"] = 0
    try:
        _result, code, out, err = _run_gate(lambda: selftest_main([lambda: False]))
        _result, clean_code, clean_out, clean_err = _run_gate(lambda: selftest_main([lambda: True]))
    finally:
        globals()["_SELFTEST_FAILURES"] = saved_failures
    if code != 1 or out != "" or err != f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)\n":
        return _selftest_failed("VERDICT EXIT", f"controle falho: saída={code!r}, out={out!r}, err={err!r}")
    if clean_code is not None or clean_out != "" or clean_err != "":
        return _selftest_failed("VERDICT EXIT", f"registro limpo: saída={clean_code!r}, out={clean_out!r}, err={clean_err!r}")
    print("selftest: controle VERDICT EXIT OK (2 casos)")
    return True


def selftest_main(injected=None):
    global _SELFTEST_RAN
    import shutil
    import tempfile

    ran = []

    def control(name, check, *args):
        # Records the name of every control that actually runs, so a control
        # replaced by a literal disappears from the record and fails the floor.
        ran.append(name)
        return check(*args)

    if injected is not None:
        # Seam of selftest_verdict_exit: the same verdict and exit path, over injected checks only.
        _finish([control("INJECTED", check) for check in injected], None)
        return

    scratch = tempfile.mkdtemp(prefix="glintfx-kill-order-selftest-")
    try:
        controls = [
            control("VERMELHO#1", selftest_bad_order_reproves),
            control("ORDEM CERTA", selftest_good_order_passes),
            control("VERMELHO#2", selftest_no_fixtures_reproves),
            control("AUSÊNCIA DA ASSASSINA", selftest_killer_absent_is_vacuous),
            control("PARSING", selftest_parsing_round_trip),
            control("LINHAS DO real_main", selftest_real_main_lines, scratch),
            control("ORDEM DO ARQUIVO", selftest_file_order, scratch),
            control("RECORTE DO JOB", selftest_job_block_scope, scratch),
            control("LEITURA DO ARQUIVO", selftest_read_errors, scratch),
            control("DESPACHO DO main", selftest_main_dispatch, scratch),
            control("GUARDA DA ENTRADA", selftest_entry_guard, scratch),
            control("FLOOR BY NAME", selftest_floor_by_name, scratch),
            control("VERDICT EXIT", selftest_verdict_exit, scratch),
        ]
    finally:
        shutil.rmtree(scratch, ignore_errors=True)
    _finish(controls, ran)
    _SELFTEST_RAN = True
    print(f"{SCRIPT_NAME} --selftest: os {len(controls)} controles OK")


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    elif args and args[0] == "--compare":
        real_main(args[1:])
    else:
        fail("usage: check_container_kill_order.py --compare <ci.yml>  |  --selftest")
    _check_selftest_ran(sys.argv)


def _check_selftest_ran(argv):
    """Runs after main() returns: a --selftest that never reached the end of
    selftest_main() (a dispatch removed, for example) must not exit 0."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print(f"{SCRIPT_NAME}: FALHOU: --selftest não rodou o selftest (o main não o despachou)", file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    try:
        main()
    except SystemExit as exc:
        # A failure recorded during the run exits 1 whatever code the exit path raised.
        if _SELFTEST_FAILURES and exc.code in (0, None):
            sys.exit(1)
        raise
