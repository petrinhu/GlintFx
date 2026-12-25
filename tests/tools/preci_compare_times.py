#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# preci_compare_times.py - infra trail C3 (30/09/2026): compares the
# per-test durations of the local preci run against the last GREEN run of
# the same mode, both read from the JUnit that `ctest --output-junit`
# writes. A test that got more than FACTOR times slower AND ended above
# FLOOR_S seconds reproves, naming the test and both numbers. The floor
# keeps a 0.1 s -> 0.5 s jitter from reproving; the factor keeps a slow
# test that merely drifted from reproving.
#
# The scope line is ALWAYS printed (GODS_LAWS.md GL-40), zero included:
#   comparacao: comparados N, sem base M (testes novos), reprovados K
# No base file is declared out loud ("sem base"), never silence. A base
# that exists but shares NO test name with the current run reproves: that
# is a broken comparison, not a clean one.
#
# CACHE STATE (cto-review, 30/09/2026): the same nested-build tests take
# 44.7 s with a hot ccache and 147.4 s with it off or cold (3.3x), which a
# 3x limit would call a regression. With --base-state/--now-state (the
# "estado=<k> acerto=<N> chamadas=<n>" strings preci.sh records) only two
# runs of COMPATIBLE state are compared: both "desligado", or both
# "ligado-quente". Anything else is declared out loud, counted on the
# scope line, and neither reproves nor passes silently:
#   comparacao: SUSPENSA (cache agora: <estado>, base: <estado>), comparados 0, reprovados 0
#
# Usage:
#   preci_compare_times.py --base <junit> --now <junit> [--factor 3] [--floor 5]
#                          [--base-state <s> --now-state <s>]
#   preci_compare_times.py --selftest

import os
import sys
import tempfile
import xml.etree.ElementTree as ElementTree

SCRIPT_NAME = "preci_compare_times.py"
DEFAULT_FACTOR = 3.0
DEFAULT_FLOOR_S = 5.0


def read_durations(junit_path):
    """({name: seconds}, error|None). A name appearing twice keeps the larger time."""
    try:
        root = ElementTree.parse(junit_path).getroot()
    except (OSError, ElementTree.ParseError) as exc:
        return None, f"{junit_path} ilegivel ({exc})"
    durations = {}
    for case in root.iter("testcase"):
        try:
            seconds = float(case.get("time", "0"))
        except ValueError:
            continue
        name = case.get("name", "?")
        durations[name] = max(seconds, durations.get(name, 0.0))
    return durations, None


def compare(base, now, factor, floor_s, isentos=()):
    """(comparados, sem_base, reprovados[(name, base_s, now_s)]).

    `isentos` (D-WP1-0180): names left out of the timing comparison only; the test still runs
    and still reproves when it fails. Named one by one by the caller, never by pattern.
    """
    compared = 0
    without_base = 0
    offenders = []
    for name, now_s in sorted(now.items()):
        if name in isentos:
            continue
        if name not in base:
            without_base += 1
            continue
        compared += 1
        base_s = base[name]
        if now_s > floor_s and now_s > factor * base_s:
            offenders.append((name, base_s, now_s))
    return compared, without_base, offenders


COMPARABLE_STATES = ("desligado", "ligado-quente")


def _state_key(state):
    for token in (state or "").split():
        if token.startswith("estado="):
            return token[len("estado="):]
    return "desconhecido"


def states_comparable(base_state, now_state):
    """True when no state was given (old behaviour) or both runs share a comparable one."""
    if base_state is None and now_state is None:
        return True
    base_key, now_key = _state_key(base_state), _state_key(now_state)
    return base_key == now_key and base_key in COMPARABLE_STATES


def run(base_path, now_path, factor, floor_s, base_state=None, now_state=None, isentos=()):
    now, error = read_durations(now_path)
    if error:
        print(f"{SCRIPT_NAME}: {error}", file=sys.stderr)
        return 1
    if not now:
        print(f"{SCRIPT_NAME}: {now_path} sem nenhum teste (varredura vazia)", file=sys.stderr)
        return 1
    if not os.path.exists(base_path):
        print(f"comparacao: comparados 0, sem base {len(now)} (nenhuma rodada verde anterior deste modo em {base_path}), reprovados 0")
        return 0
    base, error = read_durations(base_path)
    if error:
        print(f"{SCRIPT_NAME}: base {error}", file=sys.stderr)
        return 1
    if not states_comparable(base_state, now_state):
        print(
            f"comparacao: SUSPENSA (cache agora: {now_state}, base: {base_state}), "
            f"comparados 0, reprovados 0"
        )
        return 0
    compared, without_base, offenders = compare(base, now, factor, floor_s, isentos)
    print(f"comparacao: comparados {compared}, sem base {without_base} (testes novos), reprovados {len(offenders)}")
    for name in sorted(set(isentos) & set(now)):
        print(f"comparacao: {name} isento da comparacao de tempo (D-WP1-0180); o teste continua valendo")
    if base and compared == 0 and not (set(base) & set(now) & set(isentos)):
        print(f"{SCRIPT_NAME}: a base tem {len(base)} teste(s) e nenhum nome casa com a rodada atual: comparacao quebrada", file=sys.stderr)
        return 1
    for name, base_s, now_s in offenders:
        print(
            f"{SCRIPT_NAME}: {name} ficou {now_s / base_s if base_s else float('inf'):.1f}x mais lento "
            f"(base {base_s:.2f} s, agora {now_s:.2f} s; limite {factor:g}x e acima de {floor_s:g} s)",
            file=sys.stderr,
        )
    return 1 if offenders else 0


# --- selftest -----------------------------------------------------------


def _write_junit(path, cases):
    root = ElementTree.Element("testsuite")
    for name, seconds in cases.items():
        ElementTree.SubElement(root, "testcase", {"name": name, "time": repr(seconds)})
    ElementTree.ElementTree(root).write(path, encoding="utf-8", xml_declaration=True)


def _case(scratch, label, base_cases, now_cases, expect_rc, expect_text, expect_absent=(), states=(None, None), isentos=()):
    import contextlib
    import io

    base_path = os.path.join(scratch, f"{label}-base.xml")
    now_path = os.path.join(scratch, f"{label}-now.xml")
    if base_cases is not None:
        _write_junit(base_path, base_cases)
    _write_junit(now_path, now_cases)
    buffer = io.StringIO()
    with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
        rc = run(base_path, now_path, DEFAULT_FACTOR, DEFAULT_FLOOR_S, states[0], states[1], isentos)
    text = buffer.getvalue()
    ok = rc == expect_rc and all(needle in text for needle in expect_text) and not any(
        needle in text for needle in expect_absent
    )
    if not ok:
        print(f"selftest: {label} FALHOU (rc {rc}, esperado {expect_rc}; saida: {text.strip()})", file=sys.stderr)
        return False
    print(f"selftest: {label} OK")
    return True


def _selftest_results(scratch):
    return [
        _case(scratch, "sem mudanca", {"a": 1.0, "b": 2.0, "c": 6.0}, {"a": 1.1, "b": 2.0, "c": 6.5},
              0, ["comparados 3, sem base 0 (testes novos), reprovados 0"]),
        # The fake test sleeps 4x longer than in the base, above the floor.
        _case(scratch, "teste de mentira 4x mais lento", {"dorminhoco": 2.0, "ok": 1.0}, {"dorminhoco": 8.0, "ok": 1.0},
              1, ["comparados 2", "reprovados 1", "dorminhoco ficou 4.0x mais lento", "base 2.00 s, agora 8.00 s"]),
        # The real case of this trail, MEASURED (30/09/2026, this machine, 3 runs each, the
        # check_noexcept_alloc.py of each commit over its own archived tree, `git archive` into a
        # scratch git repo): 05fc6c5 = 0.612/0.535/0.550 s, median 0.55; 3413e66 = 21.72/19.36/19.63 s,
        # median 19.63. The gate became 35.7x slower and must reprove.
        _case(scratch, "noexcept_alloc 0,55 s (05fc6c5) para 19,63 s (3413e66), medidos", {"noexcept_alloc_test": 0.55}, {"noexcept_alloc_test": 19.63},
              1, ["noexcept_alloc_test ficou 35.7x mais lento", "base 0.55 s, agora 19.63 s"]),
        _case(scratch, "4x mas abaixo do piso de 5 s", {"rapido": 0.5}, {"rapido": 2.0},
              0, ["reprovados 0"]),
        _case(scratch, "acima do piso mas so 2x", {"medio": 3.0}, {"medio": 6.0},
              0, ["reprovados 0"]),
        _case(scratch, "sem base declarada", None, {"a": 1.0, "b": 2.0},
              0, ["comparados 0, sem base 2", "nenhuma rodada verde anterior"]),
        _case(scratch, "teste novo nao reprova e e contado", {"a": 1.0}, {"a": 1.0, "novo": 30.0},
              0, ["comparados 1, sem base 1 (testes novos), reprovados 0"]),
        _case(scratch, "base sem nenhum nome em comum reprova", {"x": 1.0}, {"y": 1.0},
              1, ["comparados 0", "comparacao quebrada"]),
        # Cache state (cto-review): a hot base against a cold run is SUSPENDED, never a false regression.
        _case(scratch, "base quente contra rodada fria: suspensa", {"aninhado": 44.7}, {"aninhado": 147.4},
              0, ["comparacao: SUSPENSA", "comparados 0, reprovados 0"], states=("estado=ligado-quente acerto=97 chamadas=4263", "estado=ligado-frio acerto=12 chamadas=1421")),
        _case(scratch, "base quente contra quente 4x mais lenta: reprova", {"aninhado": 44.7}, {"aninhado": 178.8},
              1, ["aninhado ficou 4.0x mais lento"], states=("estado=ligado-quente acerto=97 chamadas=4263", "estado=ligado-quente acerto=97 chamadas=4263")),
        _case(scratch, "desligado contra desligado 4x mais lento: reprova", {"aninhado": 40.0}, {"aninhado": 160.0},
              1, ["aninhado ficou 4.0x mais lento"], states=("estado=desligado acerto=na chamadas=0", "estado=desligado acerto=na chamadas=0")),
        _case(scratch, "desligado contra quente: suspensa", {"aninhado": 147.4}, {"aninhado": 44.7},
              0, ["comparacao: SUSPENSA"], states=("estado=desligado acerto=na chamadas=0", "estado=ligado-quente acerto=97 chamadas=4263")),
        _case(scratch, "fria contra fria: suspensa", {"aninhado": 100.0}, {"aninhado": 400.0},
              0, ["comparacao: SUSPENSA"], states=("estado=ligado-frio acerto=12 chamadas=1421", "estado=ligado-frio acerto=12 chamadas=1421")),
        _case(scratch, "base sem estado registrado: suspensa", {"aninhado": 44.7}, {"aninhado": 178.8},
              0, ["comparacao: SUSPENSA", "estado=desconhecido"], states=("estado=desconhecido", "estado=ligado-quente acerto=97 chamadas=4263")),
        # D-WP1-0180 (lider): install_includedir_test leaves the TIMING comparison only. Three cases
        # prove it: the same slow number reproves without the exemption; with it, it passes; and the
        # exemption does not hide another test that is slow in the same run.
        _case(scratch, "sem isencao: install_includedir_test 1,91 s para 11,7 s reprova", {"install_includedir_test": 1.91}, {"install_includedir_test": 11.7},
              1, ["install_includedir_test ficou 6.1x mais lento"]),
        _case(scratch, "isento (D-WP1-0180): install_includedir_test 1,91 s para 11,7 s nao reprova", {"install_includedir_test": 1.91}, {"install_includedir_test": 11.7},
              0, ["isento da comparacao de tempo", "reprovados 0"], expect_absent=("install_includedir_test ficou",), isentos=("install_includedir_test",)),
        _case(scratch, "isento nao esconde outro teste lento na mesma rodada", {"install_includedir_test": 1.91, "outro": 2.0}, {"install_includedir_test": 11.7, "outro": 9.0},
              1, ["reprovados 1", "outro ficou 4.5x mais lento"], expect_absent=("install_includedir_test ficou",), isentos=("install_includedir_test",)),
    ]


def selftest_main():
    _selftest_entry_guard_control()
    # The scratch directory is removed on every way out (green or red).
    with tempfile.TemporaryDirectory(prefix="glintfx-preci-compare-selftest-") as scratch:
        results = _selftest_results(scratch)
    if not all(results):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    print(f"{SCRIPT_NAME} --selftest: os {len(results)} controles OK")


def _usage():
    print(f"uso: {SCRIPT_NAME} --base <junit> --now <junit> [--factor N] [--floor S] [--base-state S --now-state S]  |  --selftest", file=sys.stderr)
    sys.exit(2)


def main():
    args = sys.argv[1:]
    if args == ["--selftest"]:
        selftest_main()
        return
    options = {"--factor": DEFAULT_FACTOR, "--floor": DEFAULT_FLOOR_S}
    paths = {}
    states = {}
    isentos = []
    index = 0
    while index < len(args):
        key = args[index]
        if key not in ("--base", "--now", "--factor", "--floor", "--base-state", "--now-state", "--isento") or index + 1 >= len(args):
            _usage()
        value = args[index + 1]
        if key == "--isento":
            isentos.append(value)
        elif key in options:
            try:
                options[key] = float(value)
            except ValueError:
                _usage()
        elif key in ("--base-state", "--now-state"):
            states[key] = value
        else:
            paths[key] = value
        index += 2
    if "--base" not in paths or "--now" not in paths:
        _usage()
    if ("--base-state" in states) != ("--now-state" in states):
        _usage()
    sys.exit(
        run(paths["--base"], paths["--now"], options["--factor"], options["--floor"],
            states.get("--base-state"), states.get("--now-state"), tuple(isentos))
    )


# Set to True only by _selftest_entry_guard_control(), once its cases pass, as the first
# statement of the selftest entry. _check_selftest_ran() reads it after main() returns.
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

_GUARD_MESSAGE = ("preci_compare_times.py: FALHOU: --selftest não rodou o selftest (o main não o despachou, "
                  "ou o controle GUARDA DA ENTRADA não foi chamado no início do selftest)")


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached the selftest entry must not exit with the status of the refusal."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print(_GUARD_MESSAGE, file=sys.stderr)
        sys.exit(1)


def _wiring_mismatch():
    """Reads this file with ast. Returns None when the wiring is the expected one, else the reason:
    (1) exactly one top-level `if __name__ == "__main__"` block, equal to _MAIN_BLOCK_SOURCE, so the
    guard is a direct statement on the normal exit and on the SystemExit handler; (2) the selftest
    entry calls the control as its first statement."""
    import ast

    with open(__file__, encoding="utf-8") as own:
        tree = ast.parse(own.read())
    expected = ast.parse(_MAIN_BLOCK_SOURCE).body[0]
    same_test = [node for node in tree.body
                 if isinstance(node, ast.If) and ast.dump(node.test) == ast.dump(expected.test)]
    if len(same_test) != 1:
        return f"o __main__ tem {len(same_test)} blocos, esperado 1"
    if ast.dump(same_test[0]) != ast.dump(expected):
        return "o bloco __main__ não é o esperado: a guarda falta ou não é chamada como instrução direta em todos os ramos"
    entries = [node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == "selftest_main"]
    if len(entries) != 1 or not entries[0].body:
        return "a entrada do selftest está ausente ou vazia"
    control_call = ast.dump(ast.parse("_selftest_entry_guard_control()").body[0])
    if ast.dump(entries[0].body[0]) != control_call:
        return "a entrada do selftest não chama o controle GUARDA DA ENTRADA como primeira instrução"
    return None


def _selftest_entry_guard_control():
    """GUARDA DA ENTRADA, in process (no child process): the guard fires on the argv cases
    below, and the wiring of this file is the expected one. Exits 1 naming the control."""
    import contextlib
    import io

    cases = (
        ("não rodou", ["preci_compare_times.py", "--selftest"], False, 1, _GUARD_MESSAGE + "\n"),
        ("rodou", ["preci_compare_times.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["preci_compare_times.py"], False, None, ""),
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
    if failure is None and "GUARDA DA ENTRADA" not in _GUARD_MESSAGE:
        failure = "a mensagem da guarda não nomeia o controle GUARDA DA ENTRADA"
    if failure is None:
        failure = _wiring_mismatch()
    if failure:
        print(f"preci_compare_times.py --selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    globals()["_SELFTEST_RAN"] = True
    print(f"preci_compare_times.py --selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e a fiação do __main__)")



if __name__ == "__main__":
    try:
        main()
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
