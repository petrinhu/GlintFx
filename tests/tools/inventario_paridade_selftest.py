#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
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


if __name__ == "__main__":
    if len(sys.argv) == 2 and sys.argv[1] == "--selftest":
        sys.exit(selftest_main())
    print(f"usage: {SCRIPT_NAME} --selftest", file=sys.stderr)
    sys.exit(2)
