#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# fase.py - helper de FASE do CI-SPLIT-PER-OS A5 (F1, DESENHO.md 3.3), gemeo de fase.sh e de
# tools/ci/fase.ps1. Imprime `FASE <nome>: X.XX s` e `paralelismo aninhado: <n|ausente>` na saida
# padrao E no arquivo LATERAL <GLINTFX_FASES_DIR>/<GLINTFX_FASES_TESTE>.txt (o ctest corta a saida
# de teste aprovado em 1024 bytes; so' o arquivo lateral e' confiavel). Formato identico nas tres
# linguagens: tests/tools/fixtures/fase/esperado*.txt. Relogio: time.monotonic_ns, em centesimos.
#
# I-3 (CTO): o helper sempre ACRESCENTA ao lateral; a limpeza de <build>/fases/ antes do ctest e' de quem
# orquestra (preci e ci.yml), e quem le (F4/F9) reprova FASE repetida e mais de uma linha de paralelismo.
# FALHA FECHADA (I-1): erro ao gravar o lateral ou fim sem inicio ENCERRAM o script (excecao com o nome do
# arquivo ou da fase); GLINTFX_FASES_DIR ausente segue em silencio (so' a saida padrao).
#
# Uso:  import fase; fase.inicio("configure"); ...; fase.fim("configure"); fase.paralelismo()
#       python3 fase.py --selftest

import os
import subprocess
import sys
import tempfile
import time

_T0 = {}


def _agora_cs():
    return time.monotonic_ns() // 10_000_000


def _emitir(linha):
    print(linha, flush=True)
    pasta = os.environ.get("GLINTFX_FASES_DIR")
    teste = os.environ.get("GLINTFX_FASES_TESTE")
    if pasta and teste:
        arquivo = os.path.join(pasta, teste + ".txt")
        try:
            os.makedirs(pasta, exist_ok=True)
            with open(arquivo, "a", encoding="utf-8", newline="\n") as handle:
                handle.write(linha + "\n")
        except OSError as exc:
            raise OSError(f"fase.py: nao consegui gravar o arquivo lateral {arquivo}: {exc}") from exc


def registrar(nome, centesimos):
    _emitir(f"FASE {nome}: {centesimos // 100}.{centesimos % 100:02d} s")


def inicio(nome):
    _T0[nome] = _agora_cs()


def fim(nome):
    if nome not in _T0:
        raise RuntimeError(f"fase.fim('{nome}') sem fase.inicio")
    registrar(nome, _agora_cs() - _T0.pop(nome))


def paralelismo():
    _emitir("paralelismo aninhado: " + (os.environ.get("CMAKE_BUILD_PARALLEL_LEVEL") or "ausente"))


def _capturar(codigo, ambiente):
    """Roda `codigo` (Python) num processo filho com `ambiente`; devolve a saida padrao."""
    env = {k: v for k, v in os.environ.items() if not k.startswith(("GLINTFX_FASES_", "CMAKE_BUILD_PARALLEL"))}
    env.update(ambiente)
    env["PYTHONPATH"] = os.path.dirname(os.path.abspath(__file__))
    return subprocess.run([sys.executable, "-c", codigo], env=env, capture_output=True, text=True, check=False)


def _ler_fixture(caminho):
    """Bytes da fixture SEM o cabecalho SPDX (linhas iniciadas por `#`, GL-08)."""
    with open(caminho, "rb") as handle:
        return b"".join(l for l in handle.read().splitlines(keepends=True) if not l.startswith(b"#"))


def _selftest():
    _selftest_entry_guard_control()
    aqui = os.path.dirname(os.path.abspath(__file__))
    fx = os.path.join(aqui, "fixtures", "fase")
    esperado = _ler_fixture(os.path.join(fx, "esperado.txt"))
    esperado_ausente = _ler_fixture(os.path.join(fx, "esperado_ausente.txt"))
    erros = []
    with tempfile.TemporaryDirectory(prefix="glintfx-fase-selftest-") as tmp:
        lateral = os.path.join(tmp, "fases")
        # 1. formato byte a byte contra a fixture unica, na saida padrao E no arquivo lateral
        r = _capturar("import fase; fase.registrar('configure',1234); fase.registrar('build',3005); "
                      "fase.registrar('resto',110); fase.paralelismo()",
                      {"GLINTFX_FASES_DIR": lateral, "GLINTFX_FASES_TESTE": "demo", "CMAKE_BUILD_PARALLEL_LEVEL": "4"})
        if r.stdout.encode() != esperado:
            erros.append(f"a saida padrao nao bate byte a byte com esperado.txt: {r.stdout!r} {r.stderr!r}")
        try:
            with open(os.path.join(lateral, "demo.txt"), "rb") as h:
                if h.read() != esperado:
                    erros.append("o arquivo lateral nao bate byte a byte com esperado.txt")
        except OSError as exc:
            erros.append(f"arquivo lateral ausente: {exc}")
        # 1b. o filtro de `#` vale SO' para a FIXTURE: fixture com e sem linhas `#` (topo, meio, fim) da o mesmo
        #     conteudo; uma linha `#` no MEIO da saida REAL nao e' descartada (a divergencia aparece)
        linhas = esperado.splitlines(keepends=True)
        com_hash = os.path.join(tmp, "com_hash.txt")
        with open(com_hash, "wb") as h:
            h.write(b"# a\n" + b"".join(linhas[:2]) + b"# b\n" + b"".join(linhas[2:]) + b"# c\n")
        if _ler_fixture(com_hash) != esperado:
            erros.append("a fixture com linhas # deveria dar o mesmo conteudo que sem elas")
        real_intruso = b"".join(linhas[:2]) + b"# intruso\n" + b"".join(linhas[2:])
        if real_intruso == esperado:
            erros.append("uma linha # no MEIO da saida real foi descartada (o filtro so' pode valer para a fixture)")
        # 2. CMAKE_BUILD_PARALLEL_LEVEL ausente vira `ausente`
        _capturar("import fase; fase.paralelismo()", {"GLINTFX_FASES_DIR": lateral, "GLINTFX_FASES_TESTE": "ausente"})
        try:
            with open(os.path.join(lateral, "ausente.txt"), "rb") as h:
                if h.read() != esperado_ausente:
                    erros.append("sem CMAKE_BUILD_PARALLEL_LEVEL o arquivo lateral deveria trazer 'ausente'")
        except OSError as exc:
            erros.append(f"arquivo lateral 'ausente' nao criado: {exc}")
        # 3. sem GLINTFX_FASES_DIR/TESTE: so' a saida padrao, nenhum arquivo novo
        antes = sorted(os.listdir(tmp))
        r = _capturar("import fase; fase.registrar('x',5)", {"CMAKE_BUILD_PARALLEL_LEVEL": "2"})
        if r.stdout != "FASE x: 0.05 s\n":
            erros.append(f"saida padrao sem lateral: {r.stdout!r}")
        if sorted(os.listdir(tmp)) != antes:
            erros.append("sem as variaveis, algo foi gravado")
    # 4. o relogio: ~0,25 s medido fica entre 0,20 s e 2,00 s
    r = _capturar("import fase, time; fase.inicio('r'); time.sleep(0.25); fase.fim('r')", {})
    import re
    m = re.fullmatch(r"FASE r: (\d+)\.(\d{2}) s\n", r.stdout)
    if not m:
        erros.append(f"saida do relogio fora do formato: {r.stdout!r} {r.stderr!r}")
    elif not 20 <= int(m.group(1)) * 100 + int(m.group(2)) <= 200:
        erros.append(f"0,25 s medido como {r.stdout!r} (fora de 0,20 a 2,00 s)")
    # 5. fim sem inicio reprova
    r = _capturar("import fase; fase.fim('inexistente')", {})
    if r.returncode == 0:
        erros.append("fase.fim sem fase.inicio deveria falhar")
    # 5b. FALHA FECHADA (I-1): lateral nao gravavel => rc != 0 com o nome do ARQUIVO .txt e a linha seguinte nao executa;
    #     fim sem inicio => rc != 0 e a linha seguinte nao executa (um ARQUIVO como pai do diretorio nao grava em SO nenhum)
    with tempfile.TemporaryDirectory(prefix="glintfx-fase-selftest-") as tmp4:
        pai = os.path.join(tmp4, "arquivo_pai")
        open(pai, "w").close()
        arquivo_lateral = os.path.join(pai, "sub", "nao.txt")
        r = _capturar("import fase; fase.registrar('x',5); print('SEGUINTE')",
                      {"GLINTFX_FASES_DIR": os.path.join(pai, "sub"), "GLINTFX_FASES_TESTE": "nao"})
        if r.returncode == 0:
            erros.append("lateral nao gravavel deveria falhar (rc != 0)")
        if arquivo_lateral not in r.stderr:
            erros.append(f"a mensagem nao nomeia o arquivo lateral {arquivo_lateral}: {r.stderr!r}")
        if "SEGUINTE" in r.stdout:
            erros.append("a linha seguinte executou depois do erro de gravacao")
    r = _capturar("import fase; fase.fim('inexistente'); print('SEGUINTE')", {})
    if r.returncode == 0 or "inexistente" not in r.stderr or "SEGUINTE" in r.stdout:
        erros.append(f"fim sem inicio deveria falhar nomeando a fase e sem executar a linha seguinte: rc={r.returncode} {r.stderr!r} {r.stdout!r}")
    for e in erros:
        print(f"fase.py --selftest: FALHOU - {e}", file=sys.stderr)
    if erros:
        return 1
    print("fase.py --selftest: OK - formato byte a byte (saida e lateral), ausente, sem lateral, relogio, fim sem inicio")
    return 0


# Set to True only by _selftest_entry_guard_control(), once its cases pass, as the first
# statement of the selftest entry. _check_selftest_ran() reads it after main() returns.
_SELFTEST_RAN = False

# The __main__ block as it must stand in this file; the control compares its ast.dump with the real one.
_MAIN_BLOCK_SOURCE = '''\
if __name__ == "__main__":
    try:
        if len(sys.argv) == 2 and sys.argv[1] == "--selftest":
            sys.exit(_selftest())
        print("Uso: import fase | fase.py --selftest", file=sys.stderr)
        sys.exit(2)
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
'''

_GUARD_MESSAGE = ("fase.py: FALHOU: --selftest não rodou o selftest (o main não o despachou, "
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
    entries = [node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == "_selftest"]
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
        ("não rodou", ["fase.py", "--selftest"], False, 1, _GUARD_MESSAGE + "\n"),
        ("rodou", ["fase.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["fase.py"], False, None, ""),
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
        print(f"fase.py --selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    globals()["_SELFTEST_RAN"] = True
    print(f"fase.py --selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e a fiação do __main__)")



if __name__ == "__main__":
    try:
        if len(sys.argv) == 2 and sys.argv[1] == "--selftest":
            sys.exit(_selftest())
        print("Uso: import fase | fase.py --selftest", file=sys.stderr)
        sys.exit(2)
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
