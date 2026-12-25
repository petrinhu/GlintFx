#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# inventario_paridade_selftest.py - autoteste de tools/ci/inventario_paridade.py (CI-TEXTO-LEVE, parte
# paridade; GODS_LAWS.md GL-40 e GL-20 do projeto). Controles em memoria: nenhum ctest real.
#
# Trava o filtro do produtor: num pedido so de texto o executavel nao foi compilado, e o `ctest -N`
# escreve, para cada teste, um diagnostico de tres linhas que o parser de paridade reprova. O filtro
# tira SO esse diagnostico, conta o que tirou, e reprova qualquer outra linha desconhecida.
#
# Usage:
#   inventario_paridade_selftest.py --selftest

import importlib.util
import os
import sys

SCRIPT_NAME = "inventario_paridade_selftest.py"
ALVO = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "ci", "inventario_paridade.py")


def _carregar_alvo():
    caminho = os.path.normpath(ALVO)
    spec = importlib.util.spec_from_file_location("inventario_paridade", caminho)
    if spec is None or spec.loader is None:
        print(f"{SCRIPT_NAME}: nao carregou {caminho}", file=sys.stderr)
        sys.exit(1)
    modulo = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(modulo)
    return modulo


DIAG_UM_TESTE = (
    "Could not find executable /x/build-static/tests/a\n"
    "Looked in the following places:\n"
    "/x/build-static/tests/a\n"
    "/x/build-static/tests/Release/a\n"
)


def _casos(alvo):
    """(nome, texto, esperado) - esperado = (mantidas_contem, descartadas, desconhecidas)."""
    return [
        (
            "diagnostico_de_build_ausente_e_descartado_e_contado",
            "Test project /x/build-static\n" + DIAG_UM_TESTE + "  Test #1: a\nTotal Tests: 1\n",
            (["Test project /x/build-static", "  Test #1: a", "Total Tests: 1"], 4, []),
        ),
        (
            "linha_desconhecida_reprova_sem_ser_descartada",
            "Test project /x\n  Test #1: a\nlixo qualquer\nTotal Tests: 1\n",
            (["Test project /x", "  Test #1: a", "Total Tests: 1"], 0, ["lixo qualquer"]),
        ),
        (
            "caminho_windows_no_bloco_e_descartado",
            "Could not find executable D:\\a\\build\\tests\\a.exe\n"
            "Looked in the following places:\n"
            "D:\\a\\build\\tests\\a.exe\n"
            "  Test #1: a\nTotal Tests: 1\n",
            (["  Test #1: a", "Total Tests: 1"], 3, []),
        ),
        (
            "linha_sem_separador_depois_do_bloco_reprova",
            DIAG_UM_TESTE + "garbage\n  Test #1: a\n",
            (["  Test #1: a"], 4, ["garbage"]),
        ),
        (
            "rodape_sem_teste_e_mantido",
            "No tests were found!!!\n",
            (["No tests were found!!!"], 0, []),
        ),
        (
            "linha_de_teste_logo_apos_o_bloco_nao_e_engolida",
            DIAG_UM_TESTE + "  Test #2: b\n",
            (["  Test #2: b"], 4, []),
        ),
    ]


def selftest_main():
    _selftest_entry_guard_control()
    alvo = _carregar_alvo()
    falhas = []
    casos = _casos(alvo)
    for nome, texto, (mantidas_esp, desc_esp, desconh_esp) in casos:
        mantidas, descartadas, desconhecidas = alvo.filtrar(texto)
        if mantidas != mantidas_esp:
            falhas.append(f"{nome}: mantidas={mantidas!r}, esperado {mantidas_esp!r}")
        if descartadas != desc_esp:
            falhas.append(f"{nome}: descartadas={descartadas}, esperado {desc_esp}")
        if desconhecidas != desconh_esp:
            falhas.append(f"{nome}: desconhecidas={desconhecidas!r}, esperado {desconh_esp!r}")
    total = len(casos)
    if falhas:
        for f in falhas:
            print(f"{SCRIPT_NAME}: FALHOU: {f}", file=sys.stderr)
        print(f"{SCRIPT_NAME} --selftest: FALHOU ({len(falhas)} de {total})", file=sys.stderr)
        return 1
    print(f"{SCRIPT_NAME} --selftest: os {total} controles OK")
    return 0


# Set to True only by _selftest_entry_guard_control(), once its cases pass, as the first
# statement of the selftest entry. _check_selftest_ran() reads it after main() returns.
_SELFTEST_RAN = False

# The __main__ block as it must stand in this file; the control compares its ast.dump with the real one.
_MAIN_BLOCK_SOURCE = '''\
if __name__ == "__main__":
    try:
        if len(sys.argv) == 2 and sys.argv[1] == "--selftest":
            sys.exit(selftest_main())
        print(f"usage: {SCRIPT_NAME} --selftest", file=sys.stderr)
        sys.exit(2)
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
'''

_GUARD_MESSAGE = ("inventario_paridade_selftest.py: FALHOU: --selftest não rodou o selftest (o main não o despachou, "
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
        ("não rodou", ["inventario_paridade_selftest.py", "--selftest"], False, 1, _GUARD_MESSAGE + "\n"),
        ("rodou", ["inventario_paridade_selftest.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["inventario_paridade_selftest.py"], False, None, ""),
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
        print(f"inventario_paridade_selftest.py --selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    globals()["_SELFTEST_RAN"] = True
    print(f"inventario_paridade_selftest.py --selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e a fiação do __main__)")



if __name__ == "__main__":
    try:
        if len(sys.argv) == 2 and sys.argv[1] == "--selftest":
            sys.exit(selftest_main())
        print(f"usage: {SCRIPT_NAME} --selftest", file=sys.stderr)
        sys.exit(2)
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
