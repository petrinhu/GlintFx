#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# conferir_lista_selftest.py - autoteste de tools/ci/conferir_lista.py (EFIC-CI-SELETIVO, E3, Ordem B,
# decisao D2; GODS_LAWS.md GL-20 e GL-40 do projeto). Os JSON de inventario, universo e selecao saem do
# `ctest --show-only=json-v1` REAL de um projeto CMake descartavel, criado em TMPDIR (nunca fixture
# colada a mao). Sem cmake ou ctest no PATH o autoteste reprova: nao ha pulo.
#
# GERADOR DO BUILD ANINHADO (defeito do CI do Arch, 27/11/2026): o cmake aninhado NAO herda o gerador
# do build que o chamou; sem -G cai em "Unix Makefiles", que so existe onde ha `make` (a imagem do
# Arch so instala ninja). Por isso o gerador vem, nesta ordem, de: CMAKE_GENERATOR do ambiente
# (registrado em tests/CMakeLists.txt com o mesmo gerador desta construcao), senao `ninja` no PATH.
# Sem gerador nenhum, o autoteste sai com o codigo de pulo do projeto (77, SKIP_RETURN_CODE no
# registro): pulo declarado e contado pelo agregado, nunca verde calado.
#
# Usage:
#   conferir_lista_selftest.py --selftest

import contextlib
import importlib.util
import io
import json
import os
import shutil
import subprocess
import sys
import tempfile

SCRIPT_NAME = "conferir_lista_selftest.py"
# Codigo de pulo do projeto (CTest SKIP_RETURN_CODE, o mesmo de check_container_fixture_link.py).
SKIP_RETURN_CODE = 77
ALVO =os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "ci", "conferir_lista.py"))

PROJETO_COM_TESTES = """cmake_minimum_required(VERSION 3.29)
project(probe NONE)
enable_testing()
add_test(NAME passa COMMAND sh -c "exit 0")
add_test(NAME outro COMMAND sh -c "exit 0")
add_test(NAME rotulado COMMAND sh -c "exit 0")
set_tests_properties(rotulado PROPERTIES LABELS unit)
"""

PROJETO_VAZIO = """cmake_minimum_required(VERSION 3.29)
project(probe_vazio NONE)
enable_testing()
"""


def _carregar_alvo():
    spec = importlib.util.spec_from_file_location("conferir_lista", ALVO)
    if spec is None or spec.loader is None:
        print(f"{SCRIPT_NAME}: nao carregou {ALVO}", file=sys.stderr)
        sys.exit(1)
    modulo = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(modulo)
    return modulo


def _ctest_json(build, arquivo_saida, *args):
    proc = subprocess.run(
        ["ctest", "--test-dir", build, "--show-only=json-v1", *args], capture_output=True, text=True
    )
    if proc.returncode != 0:
        raise RuntimeError(f"ctest {' '.join(args)} saiu {proc.returncode}: {proc.stderr.strip()}")
    with open(arquivo_saida, "w", encoding="utf-8") as handle:
        handle.write(proc.stdout)
    return arquivo_saida


def _gerador():
    """Gerador do build aninhado: CMAKE_GENERATOR do ambiente (o do build que chamou este autoteste),
    senao Ninja no PATH. None quando nao ha nenhum: quem chama sai com o pulo declarado."""
    declarado = os.environ.get("CMAKE_GENERATOR", "").strip()
    if declarado:
        return declarado
    if shutil.which("ninja") is not None:
        return "Ninja"
    return None


def _configurar(raiz, nome, conteudo, gerador):
    fonte = os.path.join(raiz, nome, "src")
    os.makedirs(fonte)
    with open(os.path.join(fonte, "CMakeLists.txt"), "w", encoding="utf-8") as handle:
        handle.write(conteudo)
    build = os.path.join(raiz, nome, "b")
    proc = subprocess.run(["cmake", "-G", gerador, "-S", fonte, "-B", build], capture_output=True, text=True)
    if proc.returncode != 0:
        raise RuntimeError(f"cmake {nome} saiu {proc.returncode}: {proc.stderr.strip()}")
    return build


def _escrever_lista(caminho, nomes):
    with open(caminho, "w", encoding="utf-8") as handle:
        handle.write("".join(f"{n}\n" for n in nomes))
    return caminho


def _fixtures(raiz, gerador):
    """Gera os JSON reais e devolve um dicionario de caminhos."""
    com = _configurar(raiz, "com", PROJETO_COM_TESTES, gerador)
    vazio = _configurar(raiz, "vazio", PROJETO_VAZIO, gerador)
    f = {}
    f["inv"] = _ctest_json(com, os.path.join(raiz, "inv.json"))
    f["uni_unit"] = _ctest_json(com, os.path.join(raiz, "uni_unit.json"), "-L", "^unit$")
    f["uni_nada"] = _ctest_json(com, os.path.join(raiz, "uni_nada.json"), "-L", "nada_nao_existe")
    f["vazio"] = _ctest_json(vazio, os.path.join(raiz, "vazio.json"))
    return f, com


def _selecao(com, raiz, nome, lista_caminho, *filtros):
    return _ctest_json(com, os.path.join(raiz, nome), "--tests-from-file", lista_caminho, *filtros)


def _casos(raiz, com, f):
    """(nome, lista_nomes, inventario, universo, selecao_json, rc_esperado, veredito, trecho)."""
    l_com_outro = _escrever_lista(os.path.join(raiz, "l_com_outro.txt"), ["passa", "outro"])
    l_misto = _escrever_lista(os.path.join(raiz, "l_misto.txt"), ["passa", "nao_existe"])
    l_passa = _escrever_lista(os.path.join(raiz, "l_passa.txt"), ["passa"])
    l_passa_rot = _escrever_lista(os.path.join(raiz, "l_passa_rot.txt"), ["passa", "rotulado"])
    l_rot = _escrever_lista(os.path.join(raiz, "l_rot.txt"), ["rotulado"])
    # Fato do ambiente: o fim de linha de uma lista vem de quem a escreveu (CRLF no Windows, LF no Unix). O ctest
    # aceita os dois, e este caso prova que a conferencia tambem aceita.
    crlf = os.path.join(raiz, "l_crlf.txt")
    with open(crlf, "w", encoding="utf-8", newline="") as handle:
        handle.write("passa\r\noutro\r\n")
    sel_com_outro = _selecao(com, raiz, "sel_com_outro.json", l_com_outro)
    sel_misto = _selecao(com, raiz, "sel_misto.json", l_misto)
    sel_passa = _selecao(com, raiz, "sel_passa.json", l_passa)
    sel_passa_nada = _selecao(com, raiz, "sel_passa_nada.json", l_passa, "-L", "nada_nao_existe")
    sel_passa_rot_unit = _selecao(com, raiz, "sel_passa_rot_unit.json", l_passa_rot, "-L", "^unit$")
    sel_rot_unit = _selecao(com, raiz, "sel_rot_unit.json", l_rot, "-L", "^unit$")
    sel_crlf = _selecao(com, raiz, "sel_crlf.json", crlf)
    return [
        ("positivo_rodar", ["passa", "outro"], f["inv"], f["inv"], sel_com_outro, 0, "rodar", "ctest RODA neste passo: 2 de 2"),
        ("misto_nome_ausente_reprova", ["passa", "nao_existe"], f["inv"], f["inv"], sel_misto, 1, None, "ausentes do inventario: nao_existe"),
        ("selecao_diferente_de_E_reprova", ["passa", "outro"], f["inv"], f["inv"], sel_passa, 1, None, "difere de E"),
        ("inventario_vazio_reprova", ["passa"], f["vazio"], f["inv"], sel_passa, 1, None, "inventario vazio"),
        ("E_vazio_pular", ["passa"], f["inv"], f["uni_nada"], sel_passa_nada, 0, "pular", "ctest PULADO neste passo: 0 de 1"),
        ("E_nao_vazio_com_filtro_rodar", ["passa", "rotulado"], f["inv"], f["uni_unit"], sel_passa_rot_unit, 0, "rodar", "fora do filtro deste passo: 1"),
        ("lista_crlf_positivo", ["passa", "outro"], f["inv"], f["inv"], sel_crlf, 0, "rodar", "ctest RODA neste passo: 2 de 2"),
        ("E_unico_com_filtro_rodar", ["rotulado"], f["inv"], f["uni_unit"], sel_rot_unit, 0, "rodar", "ctest RODA neste passo: 1 de 1"),
    ]


def _rodar_caso(modulo, raiz, nome, lista_nomes, inv, uni, sel, rc_esperado, veredito_esperado, trecho):
    lista = _escrever_lista(os.path.join(raiz, f"lista_{nome}.txt"), lista_nomes)
    saida = os.path.join(raiz, f"veredito_{nome}.txt")
    if os.path.exists(saida):
        os.remove(saida)
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        rc = modulo.main(["--lista", lista, "--inventario", inv, "--universo", uni, "--selecao", sel, "--saida-veredito", saida])
    problemas = []
    if trecho not in buf.getvalue():
        problemas.append(f"linha impressa sem {trecho!r}")
    if rc != rc_esperado:
        problemas.append(f"rc={rc}, esperado {rc_esperado}")
    if veredito_esperado is not None:
        if not os.path.isfile(saida):
            problemas.append("veredito nao gravado")
        else:
            with open(saida, encoding="utf-8") as handle:
                lido = handle.read().strip()
            if lido != veredito_esperado:
                problemas.append(f"veredito {lido!r}, esperado {veredito_esperado!r}")
    if rc_esperado != 0 and os.path.exists(saida):
        problemas.append("veredito gravado com rc != 0")
    return problemas


def _insumos_ruins(modulo, raiz, inv):
    """rc 2 para insumo ilegivel, sem veredito."""
    problemas = []
    sem_lista = os.path.join(raiz, "nao_existe_lista.txt")
    saida = os.path.join(raiz, "veredito_ruim.txt")
    rc = modulo.main(["--lista", sem_lista, "--inventario", inv, "--universo", inv, "--selecao", inv, "--saida-veredito", saida])
    if rc != 2:
        problemas.append(f"lista ausente: rc={rc}, esperado 2")
    sem_chave = os.path.join(raiz, "sem_tests.json")
    with open(sem_chave, "w", encoding="utf-8") as handle:
        json.dump({"kind": "ctestInfo"}, handle)
    lista = _escrever_lista(os.path.join(raiz, "lista_ruim.txt"), ["passa"])
    rc = modulo.main(["--lista", lista, "--inventario", sem_chave, "--universo", inv, "--selecao", inv, "--saida-veredito", saida])
    if rc != 2:
        problemas.append(f"JSON sem 'tests': rc={rc}, esperado 2")
    if os.path.exists(saida):
        problemas.append("veredito gravado com insumo ruim")
    return problemas


def selftest_main():
    global _SELFTEST_RAN
    _selftest_entry_guard_control()
    _SELFTEST_RAN = True
    if shutil.which("cmake") is None or shutil.which("ctest") is None:
        print(f"{SCRIPT_NAME}: cmake e ctest sao obrigatorios no PATH (sem pulo)", file=sys.stderr)
        return 1
    gerador = _gerador()
    if gerador is None:
        print(
            f"{SCRIPT_NAME}: sem gerador de CMake: CMAKE_GENERATOR ausente no ambiente e `ninja` fora do PATH "
            f"- pulo declarado (codigo {SKIP_RETURN_CODE}), nao e' verde",
            file=sys.stderr,
        )
        return SKIP_RETURN_CODE
    modulo = _carregar_alvo()
    raiz = tempfile.mkdtemp(prefix="conferir-lista-")
    falhas = []
    try:
        f, com = _fixtures(raiz, gerador)
        casos = _casos(raiz, com, f)
        for nome, lista_nomes, inv, uni, sel, rc_esperado, vered, trecho in casos:
            problemas = _rodar_caso(modulo, raiz, nome, lista_nomes, inv, uni, sel, rc_esperado, vered, trecho)
            if problemas:
                falhas.append(f"{nome}: " + "; ".join(problemas))
        falhas.extend(_insumos_ruins(modulo, raiz, f["inv"]))
    except RuntimeError as exc:
        print(f"{SCRIPT_NAME}: {exc}", file=sys.stderr)
        return 1
    finally:
        shutil.rmtree(raiz, ignore_errors=True)
    total = len(casos) + 1
    if falhas:
        for falha in falhas:
            print(f"{SCRIPT_NAME}: FALHOU: {falha}", file=sys.stderr)
        print(f"{SCRIPT_NAME} --selftest: FALHOU ({len(falhas)} de {total})", file=sys.stderr)
        return 1
    print(f"{SCRIPT_NAME} --selftest: os {total} grupos de controle OK ({len(casos)} casos e insumo ruim)")
    return 0


# Set to True by the selftest entry (selftest_main()) right after the entry-guard
# control below passes; read by _check_selftest_ran() once main() is done.
_SELFTEST_RAN = False


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached the selftest (a
    dispatch removed, for example) must not exit 0."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print("conferir_lista_selftest.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)", file=sys.stderr)
        sys.exit(1)


def _main_block_guard_failure():
    """None when the __main__ block calls _check_selftest_ran on the fall-through
    exit and inside the SystemExit handler, and that handler ends in raise; else
    a message naming the gap. Reads this file's own source with ast (no child
    process), so a removed or disabled call is seen even when the dispatch is intact."""
    import ast

    with open(__file__, encoding="utf-8") as handle:
        tree = ast.parse(handle.read(), filename=__file__)
    blocks = [
        node
        for node in tree.body
        if isinstance(node, ast.If)
        and isinstance(node.test, ast.Compare)
        and isinstance(node.test.left, ast.Name)
        and node.test.left.id == "__name__"
    ]
    if len(blocks) != 1:
        return f"bloco __main__ ausente ou duplicado ({len(blocks)})"

    def is_guard_call(stmt):
        return (
            isinstance(stmt, ast.Expr)
            and isinstance(stmt.value, ast.Call)
            and isinstance(stmt.value.func, ast.Name)
            and stmt.value.func.id == "_check_selftest_ran"
        )

    def guard_call_reached(stmts):
        # A raise or return ends the path: a call placed after it does not count.
        for stmt in stmts:
            if is_guard_call(stmt):
                return True
            if isinstance(stmt, (ast.Raise, ast.Return)):
                return False
            if isinstance(stmt, ast.If) and not isinstance(stmt.test, ast.Constant):
                if guard_call_reached(stmt.body):
                    return True
        return False

    body = blocks[0].body
    if not guard_call_reached(body):
        return "ramo de saída normal (fim do bloco) sem _check_selftest_ran"
    handlers = [
        handler
        for node in body
        if isinstance(node, ast.Try)
        for handler in node.handlers
        if isinstance(handler.type, ast.Name) and handler.type.id == "SystemExit"
    ]
    if not handlers:
        return "except SystemExit ausente no bloco __main__"
    for handler in handlers:
        if not handler.body or not isinstance(handler.body[-1], ast.Raise):
            return "except SystemExit não termina em raise"
        if not guard_call_reached(handler.body):
            return "except SystemExit sem _check_selftest_ran alcançável"
    return None


def _selftest_entry_guard_control():
    """In-process control of the guard above: the sentinel is set to False,
    then True, and restored in finally. Exits 1 naming the case on failure."""
    import contextlib
    import io

    cases = (
        ("não rodou", ["conferir_lista_selftest.py", "--selftest"], False, 1,
         "conferir_lista_selftest.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)\n"),
        ("rodou", ["conferir_lista_selftest.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["conferir_lista_selftest.py"], False, None, ""),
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
        block_failure = _main_block_guard_failure()
        if block_failure:
            failure = f"BLOCO-MAIN: {block_failure}"
    if failure:
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e bloco __main__)")


if __name__ == "__main__":
    try:
        if len(sys.argv) == 2 and sys.argv[1] == "--selftest":
            sys.exit(selftest_main())
        print(f"usage: {SCRIPT_NAME} --selftest", file=sys.stderr)
        sys.exit(2)
    except SystemExit as exit_request:
        # sys.exit(0) or sys.exit(None) inside main() must not skip the guard.
        if exit_request.code in (None, 0):
            _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
