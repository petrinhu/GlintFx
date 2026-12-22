#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# check_ignored_fixtures.py - CI-SPLIT-PER-OS A5 etapa 3 (achado do CTO, 29/09/2026,
# L-17 gemeo, L-36): o preci local roda sobre a WORKING TREE e o CI sobre o BLOB
# commitado. Uma fixture que o `.gitignore` engole (foi o caso: `build-shared/`
# casa `build-*/` sob tests/tools/fixtures/p1_rounds/) existe em disco, o preci
# passa, e o CI reprova em toda perna por "arquivo ausente". Este portao le o
# que o git IGNORA sob as pastas de fixture e reprova se houver alguma:
#
#     git ls-files -o -i --exclude-standard -- tests/
#
# Pasta de fixture = qualquer componente de caminho `fixtures`, `fixture`,
# `preci_fixtures` ou que comece por `fixtures_`. Fora delas o git pode ignorar
# a vontade (`__pycache__`, `tests/container/_arch_ports_src/`, regenerados).
# So' e' util onde o arquivo ignorado EXISTE (o preci local); no CI a arvore
# clonada nao tem ignorado nenhum e o portao passa de forma vazia (o proprio
# teste que le a fixture falha, por outra razao).
#
# Piso de varredura (GL-40): imprime SEMPRE quantos arquivos ignorados o git ve sob
# tests/, quantos caem em pasta de fixture (tem de ser 0) e quantos arquivos de
# fixture estao RASTREADOS (piso > 0).
#
# Usage:
#   check_ignored_fixtures.py <raiz-do-repo>
#   check_ignored_fixtures.py --selftest

import os
import re
import subprocess
import sys
import tempfile

from selftest_scratch import remove_scratch

SCRIPT_NAME = "check_ignored_fixtures.py"
_FIXTURE_COMPONENT_RE = re.compile(r"^(?:fixtures?|preci_fixtures|fixtures_.*)$")


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


def git_lines(root, *args):
    try:
        saida = subprocess.run(["git", "-C", root, *args], capture_output=True, check=True).stdout
    except (OSError, subprocess.CalledProcessError) as exc:
        fail(f"git {' '.join(args)} falhou em {root} ({exc}) - varredura recusada, nunca presumida vazia")
    return [p.decode("utf-8", "surrogateescape") for p in saida.split(b"\0") if p]


def in_fixture_dir(path):
    return any(_FIXTURE_COMPONENT_RE.match(c) for c in path.split("/")[:-1])


def scan(root):
    """(ignorados_sob_tests, ignorados_em_fixture, fixtures_rastreadas, vinculos_para_diretorio).
    GATE-SYMLINK-ENUMERATION: a link to a DIRECTORY is not a fixture file: it is counted and
    declared, never counted in the floor. A link to a file stays in the floor."""
    ignorados = git_lines(root, "ls-files", "-z", "-o", "-i", "--exclude-standard", "--", "tests/")
    rastreados = git_lines(root, "ls-files", "-z", "--", "tests/")
    vinculos_dir = [p for p in rastreados if os.path.islink(os.path.join(root, p)) and os.path.isdir(os.path.join(root, p))]
    arquivos = [p for p in rastreados if p not in vinculos_dir]
    return ignorados, [p for p in ignorados if in_fixture_dir(p)], [p for p in arquivos if in_fixture_dir(p)], vinculos_dir


def run(root):
    ignorados, ruins, rastreadas, vinculos_dir = scan(root)
    print(
        f"{SCRIPT_NAME}: {len(ignorados)} arquivo(s) ignorado(s) sob tests/, {len(ruins)} em pasta de "
        f"fixture (tem de ser 0), {len(rastreadas)} arquivo(s) de fixture rastreado(s)"
    )
    if vinculos_dir:
        print(f"{SCRIPT_NAME}: {len(vinculos_dir)} vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)")
    problemas = [
        f"{p}: fixture IGNORADA pelo .gitignore - existe em disco (o preci passa) mas nao entra no commit (o CI reprova)"
        for p in ruins
    ]
    if not rastreadas:
        problemas.append("varredura vazia: nenhum arquivo de fixture rastreado sob tests/ - GL-40, coleta quebrada")
    for problema in problemas:
        print(f"{SCRIPT_NAME}: {problema}", file=sys.stderr)
    return 1 if problemas else 0


# --- selftest: repositorios git descartaveis ---------------------------


def _sh(cwd, *args):
    subprocess.run(args, cwd=cwd, check=True, capture_output=True)


def _repo(files, gitignore="build-*/\n"):
    tmp = tempfile.mkdtemp(prefix="glintfx-ignfix-")
    _sh(tmp, "git", "init", "-q")
    with open(os.path.join(tmp, ".gitignore"), "w", encoding="utf-8") as handle:
        handle.write(gitignore)
    for rel, tracked in files:
        caminho = os.path.join(tmp, rel)
        os.makedirs(os.path.dirname(caminho), exist_ok=True)
        with open(caminho, "w", encoding="utf-8") as handle:
            handle.write("x\n")
        if tracked:
            _sh(tmp, "git", "add", "-f", "--", rel)
    return tmp


def _link(tmp, rel, alvo, is_dir):
    """GATE-SYMLINK-ENUMERATION: a relative link to `alvo`; False when the platform refuses links."""
    caminho = os.path.join(tmp, rel)
    os.makedirs(os.path.dirname(caminho), exist_ok=True)
    try:
        os.symlink(os.path.relpath(os.path.join(tmp, alvo), os.path.dirname(caminho)), caminho,
                   target_is_directory=is_dir)
    except (OSError, NotImplementedError) as exc:
        print(f"selftest: controle de vinculo PULADO (sem privilegio para vinculo simbolico: {exc})")
        return False
    _sh(tmp, "git", "add", "-f", "--", rel)
    return True


def _rc(root):
    import contextlib
    import io
    buffer = io.StringIO()
    with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
        rc = run(root)
    return rc, buffer.getvalue()


def _check(nome, condicao, detalhe=""):
    print(f"selftest: {nome} {'OK' if condicao else 'FALHOU'}" + ("" if condicao else f" - {detalhe}"))
    return condicao


def _run_selftest_controls():
    controles = []
    pulados = 0
    limpo = _repo([("tests/tools/fixtures/a/dados.json", True), ("tests/tools/__pycache__/x.pyc", False)])
    rc, saida = _rc(limpo)
    controles.append(_check("POSITIVO (fixture rastreada; __pycache__ ignorado fora de fixture nao conta)", rc == 0, saida))
    # O defeito real: tests/tools/fixtures/p1_rounds/.../build-shared/ engolido por `build-*/`.
    ruim = _repo([("tests/tools/fixtures/p1/r0/show.json", True), ("tests/tools/fixtures/p1/r0/build-shared/junit.xml", False)])
    rc, saida = _rc(ruim)
    controles.append(_check("NEGATIVO (build-shared/ sob fixtures ignorado) reprova, citando o arquivo",
                            rc == 1 and "build-shared/junit.xml" in saida, saida))
    ruim2 = _repo([("tests/tools/fixtures/ok.json", True), ("tests/preci_fixtures/dirty/CMakeCache.txt", False)], gitignore="CMakeCache.txt\n")
    rc, saida = _rc(ruim2)
    controles.append(_check("NEGATIVO 2 (preci_fixtures/, ignorado por outro padrao) reprova", rc == 1 and "CMakeCache.txt" in saida, saida))
    vazio = _repo([("tests/tools/outra/coisa.py", True)])
    rc, saida = _rc(vazio)
    controles.append(_check("PISO: nenhuma fixture rastreada reprova (varredura vazia)", rc == 1 and "varredura vazia" in saida, saida))
    # GATE-SYMLINK-ENUMERATION: vinculo para DIRETORIO dentro de fixtures nao e arquivo de fixture:
    # fica fora do piso, contado e declarado. Vinculo para ARQUIVO continua contado.
    dirlink = _repo([("tests/tools/fixtures/a/dados.json", True)])
    if _link(dirlink, "tests/tools/fixtures/zz-dlink.json", "tests/tools/fixtures/a", True):
        rc, saida = _rc(dirlink)
        controles.append(_check("SYMLINK-DIR vinculo para diretorio em fixtures e' pulado e declarado; piso conta so o arquivo (1)",
                                rc == 0 and "1 arquivo(s) de fixture rastreado(s)" in saida
                                and "1 vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)" in saida, saida))
    else:
        pulados += 1
    fileink = _repo([("tests/tools/fixtures/a/dados.json", True)])
    if _link(fileink, "tests/tools/fixtures/zz-flink.json", "tests/tools/fixtures/a/dados.json", False):
        rc, saida = _rc(fileink)
        controles.append(_check("SYMLINK-ARQUIVO vinculo para arquivo continua contado no piso (2)",
                                rc == 0 and "2 arquivo(s) de fixture rastreado(s)" in saida, saida))
    else:
        pulados += 1
    if pulados == 2 and os.name == "posix":
        print(f"{SCRIPT_NAME} --selftest: vinculos PULADOS num POSIX (reprova: sem prova do GATE-SYMLINK-ENUMERATION)", file=sys.stderr)
        sys.exit(1)
    if pulados:
        print(f"{SCRIPT_NAME} --selftest: controles de vinculo PULADOS (sem privilegio): {pulados} de 2, declarados")
    controles.append(_check("componente `fixtures_x` conta como pasta de fixture", in_fixture_dir("tests/fixtures_x/a.txt")))
    controles.append(_check("componente parecido (`myfixtures`) NAO conta", not in_fixture_dir("tests/myfixtures/a.txt")))
    if not all(controles):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    print(f"{SCRIPT_NAME} --selftest: os {len(controles)} controles OK")


def selftest_main():
    _selftest_entry_guard_control()
    root = tempfile.mkdtemp(prefix="glintfx-ignfix-", dir=os.environ.get("TMPDIR"))
    previous = tempfile.tempdir
    tempfile.tempdir = root
    try:
        _run_selftest_controls()
    finally:
        tempfile.tempdir = previous
        remove_scratch(root)


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    elif len(args) == 1:
        sys.exit(run(args[0]))
    else:
        fail("usage: check_ignored_fixtures.py <raiz-do-repo>  |  --selftest")


# Set to True only by _selftest_entry_guard_control(), after its controls pass; it is the
# first statement of the selftest entry. _check_selftest_ran() reads it once main() is done:
# a --selftest that never reached the selftest entry exits 1, naming the missing dispatch.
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


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached the selftest entry (a dispatch
    removed, or arguments refused) must not exit with the status of the refusal."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print(f"{SCRIPT_NAME}: FALHOU: --selftest não rodou o selftest "
              "(o main não o despachou ou recusou os argumentos)", file=sys.stderr)
        sys.exit(1)


def _wiring_mismatch():
    """Reads this file with ast. Returns None when the wiring is the expected one, else the reason:
    (1) exactly one top-level `if __name__ == "__main__"` block, equal to _MAIN_BLOCK_SOURCE, so the
    guard is a direct statement on every exit path; (2) the selftest entry calls the control
    as its first statement."""
    import ast

    with open(__file__, encoding="utf-8") as own:
        tree = ast.parse(own.read())
    expected = ast.parse(_MAIN_BLOCK_SOURCE).body[0]
    same_test = [node for node in tree.body
                 if isinstance(node, ast.If) and ast.dump(node.test) == ast.dump(expected.test)]
    if len(same_test) != 1:
        return f"o __main__ tem {len(same_test)} blocos, esperado 1"
    if ast.dump(same_test[0]) != ast.dump(expected):
        return "o bloco __main__ não é o esperado: a guarda falta ou não é chamada em todos os ramos"
    entries = [node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == "selftest_main"]
    if len(entries) != 1 or not entries[0].body:
        return "a entrada do selftest está ausente ou vazia"
    body = entries[0].body
    if isinstance(body[0], ast.Expr) and isinstance(body[0].value, ast.Constant) and isinstance(body[0].value.value, str):
        body = body[1:]
    control_call = ast.dump(ast.parse("_selftest_entry_guard_control()").body[0])
    if not body or ast.dump(body[0]) != control_call:
        return "a entrada do selftest não chama o controle como primeira instrução"
    return None


def _selftest_entry_guard_control():
    """GUARDA DA ENTRADA, in process (no child process): the guard fires on the argv cases
    below, and the wiring of this file is the expected one. Exits 1 naming the control."""
    import contextlib
    import io

    cases = (
        ("não rodou", [SCRIPT_NAME, "--selftest"], False, 1,
         f"{SCRIPT_NAME}: FALHOU: --selftest não rodou o selftest "
         "(o main não o despachou ou recusou os argumentos)\n"),
        ("rodou", [SCRIPT_NAME, "--selftest"], True, None, ""),
        ("sem --selftest", [SCRIPT_NAME], False, None, ""),
        ("--selftest só no lugar do nome do script", ["--selftest"], False, None, ""),
    )
    saved = globals()["_SELFTEST_RAN"]
    failure = None if saved is False else f"sentinela ligada antes do selftest: {saved!r}"
    expected_labels = ("não rodou", "rodou", "sem --selftest", "--selftest só no lugar do nome do script")
    if failure is None and tuple(case[0] for case in cases) != expected_labels:
        failure = f"lista de casos alterada: {[case[0] for case in cases]!r}"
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
        failure = _wiring_mismatch()
    if failure:
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    globals()["_SELFTEST_RAN"] = True
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e a fiação do __main__)")


if __name__ == "__main__":
    try:
        main()
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
