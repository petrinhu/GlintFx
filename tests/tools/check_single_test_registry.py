#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_single_test_registry.py - DEMO-1 D1-fix-a (D-W8-91, achado I-3 da revisao
# da D1): tests/CMakeLists.txt e' o UNICO registro de teste deste projeto. Dezenas
# de ferramentas leem aquele arquivo por TEXTO e tratam-no como o registro inteiro
# (check_selftest_orphan.py, check_ctest_parallel_policy.py, blob_selftests.py,
# entre outras). Um teste registrado em OUTRO arquivo (um `*.cmake` incluido por
# `include()`, um `CMakeLists.txt` de subdiretorio) existe para o ctest mas e'
# invisivel para elas: escapa do portao de corrida entre testes e vira falso orfao.
# Comentario ("NOTE for the next editor") nao e' portao (GL-40); este e'.
#
# O QUE FAZ: varre todo arquivo `CMakeLists.txt` e `*.cmake` do repositorio (git
# ls-files, rastreados e nao rastreados nao ignorados) e reprova se algum, fora das
# exclusoes abaixo, tiver uma chamada de CODIGO (comentario nao conta, pelo mesmo
# lexico dos outros portoes: cmake_lexer.strip_comments) a `add_test(` ou a
# `glintfx_add_test(`. A mensagem nomeia arquivo, linha e nome do teste.
#
# EXCLUSOES, cada uma impressa com o motivo (fail-closed: o que nao esta aqui nao
# e' excluido):
#   1. tests/CMakeLists.txt - e' o registro.
#   2. cmake/GlintfxTest.cmake - SO' o `add_test` que esta dentro da DEFINICAO de
#      `function(glintfx_add_test ...)`; qualquer outro naquele arquivo reprova.
#   3. projeto CMake INDEPENDENTE: arquivo cujo diretorio (ou ancestral) tem um
#      CMakeLists.txt com chamada `project(` em codigo. O teste de um projeto
#      assim roda no cmake aninhado dele, nunca no ctest principal. O
#      CMakeLists.txt da RAIZ tem `project(` por ser o projeto principal e NAO e'
#      excluido por isso.
#   4. vinculo simbolico para DIRETORIO com nome de CMake (`*.cmake`): nao e
#      arquivo, e open() o recusa. Pulado e contado na linha
#      "N vinculo(s) simbolico(s) para diretorio fora da varredura". Vinculo
#      para ARQUIVO nao e pulado: o alvo continua lido e julgado.
#
# Piso de varredura (GL-40): imprime SEMPRE `arquivos_varridos=<n> excluidos=<e>
# registros_fora=<k>`; n == 0 reprova; a ausencia de tests/CMakeLists.txt no
# universo tambem (registro sumido nao e' "nenhum registro fora").
#
# Usage:
#   check_single_test_registry.py <raiz-do-repo>
#   check_single_test_registry.py --selftest

import contextlib
import io
import os
import re
import subprocess
import sys
import tempfile

import cmake_lexer

from selftest_scratch import remove_scratch

SCRIPT_NAME = "check_single_test_registry.py"
REGISTRY = "tests/CMakeLists.txt"
DEFINITION_FILE = "cmake/GlintfxTest.cmake"

_UNIVERSE_RE = re.compile(r"(?:^|/)CMakeLists\.txt$|\.cmake$")
_REGISTER_RE = re.compile(r"^[ \t]*(add_test|glintfx_add_test)[ \t]*\(", re.I | re.M)
_PROJECT_RE = re.compile(r"^[ \t]*project[ \t]*\(", re.I | re.M)
_FUNC_OPEN_RE = re.compile(r"^[ \t]*function[ \t]*\([ \t]*glintfx_add_test\b", re.I | re.M)
_FUNC_CLOSE_RE = re.compile(r"^[ \t]*endfunction[ \t]*\(", re.I | re.M)
_FIRST_ARG_RE = re.compile(r"\(\s*(?:NAME\s+)?([^\s)]+)", re.I)


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


def git_universe(root):
    """Caminhos CMake do repositorio: rastreados mais nao rastreados nao ignorados
    (mesma convencao de check_spdx.py), para o preci local ver o arquivo novo."""
    try:
        saida = subprocess.run(
            ["git", "-C", root, "ls-files", "-z", "--cached", "--others", "--exclude-standard"],
            capture_output=True, check=True,
        ).stdout
    except (OSError, subprocess.CalledProcessError) as exc:
        fail(f"git ls-files falhou em {root} ({exc}) - varredura recusada, nunca presumida vazia")
    todos = {p.decode("utf-8", "surrogateescape") for p in saida.split(b"\0") if p}
    return sorted(p for p in todos if _UNIVERSE_RE.search(p))


def code_of(text):
    """Texto sem comentario, mesmas linhas. Arquivo vazio nao tem codigo."""
    return cmake_lexer.strip_comments(text) if text.strip() else ""


def line_of(code, offset):
    return code.count("\n", 0, offset) + 1


def definition_ranges(code):
    """(inicio, fim) de cada function(glintfx_add_test ...) ... endfunction()."""
    ranges = []
    for abre in _FUNC_OPEN_RE.finditer(code):
        fecha = _FUNC_CLOSE_RE.search(code, abre.end())
        ranges.append((abre.start(), fecha.end() if fecha else len(code)))
    return ranges


def find_registrations(code):
    """[(offset, linha, comando, nome_do_teste)] de cada chamada de codigo."""
    achados = []
    for achado in _REGISTER_RE.finditer(code):
        primeiro = _FIRST_ARG_RE.match(code, achado.end() - 1)
        nome = primeiro.group(1) if primeiro else "?"
        achados.append((achado.start(), line_of(code, achado.start()), achado.group(1).lower(), nome))
    return achados


def independent_dirs(codes):
    """Diretorios (nao a raiz) cujo CMakeLists.txt tem `project(` em codigo."""
    dirs = set()
    for path, code in codes.items():
        if os.path.basename(path) == "CMakeLists.txt" and os.path.dirname(path) and _PROJECT_RE.search(code):
            dirs.add(os.path.dirname(path))
    return dirs


def owning_project(path, dirs):
    atual = os.path.dirname(path)
    while atual:
        if atual in dirs:
            return atual
        atual = os.path.dirname(atual)
    return None


def evaluate(root, paths):
    """(varridos, excluidos[(caminho, motivo)], isentos[str], violacoes[str], erros[str])."""
    codes, erros = {}, []
    for path in paths:
        try:
            with open(os.path.join(root, path), encoding="utf-8", errors="replace") as handle:
                codes[path] = code_of(handle.read())
        except OSError as exc:
            erros.append(f"{path}: ilegivel ({exc}) - varredura recusada")
    dirs = independent_dirs(codes)
    excluidos, isentos, violacoes = [], [], []
    for path in sorted(codes):
        code = codes[path]
        if path == REGISTRY:
            excluidos.append((path, "e' o registro unico de teste"))
            continue
        dono = owning_project(path, dirs)
        if dono:
            excluidos.append((path, f"projeto CMake independente ({dono}/CMakeLists.txt tem project())"))
            continue
        ranges = definition_ranges(code) if path == DEFINITION_FILE else []
        for offset, linha, comando, nome in find_registrations(code):
            if comando == "add_test" and any(a <= offset < b for a, b in ranges):
                isentos.append(f"{path}:{linha}: add_test({nome}) dentro da definicao de function(glintfx_add_test)")
                continue
            violacoes.append(f"{path}:{linha}: {comando}({nome}) fora de {REGISTRY} - o teste escapa dos portoes que leem o registro por texto")
    return len(codes), excluidos, isentos, violacoes, erros


def _is_dir_link(root, path):
    caminho = os.path.join(root, *path.split("/"))
    return os.path.islink(caminho) and os.path.isdir(caminho)


def report(root, paths):
    # GATE-SYMLINK-ENUMERATION: vinculo simbolico para DIRETORIO nao e arquivo;
    # open() o recusa e a varredura inteira morria. Pulado, contado e declarado.
    # Vinculo para ARQUIVO nao entra aqui: continua lido como antes.
    vinculos_dir = {p for p in paths if _is_dir_link(root, p)}
    paths = [p for p in paths if p not in vinculos_dir]
    varridos, excluidos, isentos, violacoes, erros = evaluate(root, paths)
    print(f"{SCRIPT_NAME}: arquivos_varridos={varridos} excluidos={len(excluidos)} registros_fora={len(violacoes)}")
    if vinculos_dir:
        print(f"{SCRIPT_NAME}: {len(vinculos_dir)} vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)")
    for caminho, motivo in excluidos:
        print(f"{SCRIPT_NAME}: excluido {caminho} - {motivo}")
    for item in isentos:
        print(f"{SCRIPT_NAME}: isento {item}")
    problemas = list(erros) + list(violacoes)
    if varridos == 0:
        problemas.append("varredura vazia: nenhum CMakeLists.txt/*.cmake no universo - GL-40, coleta quebrada")
    elif not any(c == REGISTRY for c, _ in excluidos):
        problemas.append(f"{REGISTRY} ausente do universo - o registro unico sumiu ou a coleta esta quebrada")
    for problema in problemas:
        print(f"{SCRIPT_NAME}: {problema}", file=sys.stderr)
    return 1 if problemas else 0


def run(root):
    return report(root, git_universe(root))


# --- selftest: arvores de fixture descartaveis (git so' no controle de universo) ---

_REGISTRY_OK = "add_test(NAME a_test COMMAND a)\n"
_DEF_OK = (
    "function(glintfx_add_test name)\n"
    "    add_executable(${name} ${name}.cpp)\n"
    "    add_test(NAME ${name} COMMAND ${name})\n"
    "endfunction()\n"
)


def _tree(files):
    tmp = tempfile.mkdtemp(prefix="glintfx-singlereg-")
    for rel, conteudo in files.items():
        caminho = os.path.join(tmp, rel)
        os.makedirs(os.path.dirname(caminho), exist_ok=True)
        with open(caminho, "w", encoding="utf-8") as handle:
            handle.write(conteudo)
    return tmp, sorted(files)


def _rc(files):
    tmp, paths = _tree(files)
    buffer = io.StringIO()
    with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
        rc = report(tmp, paths)
    return rc, buffer.getvalue()


def _check(nome, condicao, detalhe=""):
    print(f"selftest: {nome} {'OK' if condicao else 'FALHOU'}" + ("" if condicao else f" - {detalhe}"))
    return condicao


def _universe_in_git_fixture():
    """Exercita git_universe + _UNIVERSE_RE de ponta a ponta num repositorio git
    descartavel (a regressao M8: universo sem *.cmake, o caso exato do I-3)."""
    arvore = _base(**{"x.cmake": "add_test(NAME rastreado_test COMMAND x)\n",
                      "y.cmake": "add_test(NAME solto_test COMMAND x)\n", "z.txt": "add_test(\n"})
    tmp, _ = _tree(arvore)
    subprocess.run(["git", "-C", tmp, "init", "-q"], check=True, capture_output=True)
    subprocess.run(["git", "-C", tmp, "add", "--", "CMakeLists.txt", REGISTRY, DEFINITION_FILE, "x.cmake", "z.txt"],
                   check=True, capture_output=True)
    universo = git_universe(tmp)
    buffer = io.StringIO()
    with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
        rc = run(tmp)
    saida = buffer.getvalue()
    return ("x.cmake" in universo and "y.cmake" in universo and "z.txt" not in universo and len(universo) == 5
            and rc == 1 and "arquivos_varridos=5" in saida and "x.cmake:1" in saida and "y.cmake:1" in saida)


def _base(**extra):
    arvore = {"CMakeLists.txt": "project(x)\n", REGISTRY: _REGISTRY_OK, DEFINITION_FILE: _DEF_OK}
    arvore.update(extra)
    return arvore


def _rc_paths(tmp, paths):
    buffer = io.StringIO()
    with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
        rc = report(tmp, paths)
    return rc, buffer.getvalue()


def _symlink_or_skip(tmp, rel, alvo):
    """Cria tmp/rel como vinculo para `alvo` (caminho absoluto). Devolve False,
    declarado, se o SO nao deixar criar vinculo (Windows sem privilegio)."""
    caminho = os.path.join(tmp, *rel.split("/"))
    relativo = os.path.relpath(alvo, os.path.dirname(caminho))
    try:
        os.symlink(relativo, caminho, target_is_directory=os.path.isdir(alvo))
    except OSError as exc:
        print(f"selftest: vinculo simbolico indisponivel neste SO ({exc}) - controle pulado e declarado")
        return False
    return True


# SELFTEST-PULO-ENGOLE-VERDE (GL-40): um controle de vinculo que nao pode rodar
# devolve SELFTEST_SKIPPED, nunca True. Ele fica FORA da contagem "os N controles OK"
# e o relatorio o nomeia como PULADO.
SELFTEST_SKIPPED = object()
CONTROLES_DE_VINCULO = ("SYMLINK-DIR", "SYMLINK-ARQUIVO")


def selftest_main():
    # One scratch root per selftest run (SELFTEST-TMP-LEAK): every _tree() fixture goes inside it
    # (tempfile.tempdir points there), and it is removed in `finally`, even when a control fails.
    root = tempfile.mkdtemp(prefix="glintfx-singlereg-selftest-", dir=os.environ.get("TMPDIR"))
    previous = tempfile.tempdir
    tempfile.tempdir = root
    try:
        _run_selftest_controls()
    finally:
        tempfile.tempdir = previous
        remove_scratch(root)


def _run_selftest_controls():
    c = []
    pulados = []
    rc, saida = _rc(_base())
    c.append(_check("POSITIVO (registro so' no lugar certo; definicao isenta; raiz com project() varrida) passa, linha de contagem exata",
                    rc == 0 and "arquivos_varridos=3 excluidos=1 registros_fora=0" in saida and "isento cmake/GlintfxTest.cmake:3" in saida, saida))

    rc, saida = _rc(_base(**{"tests/extra.cmake": "\n\nadd_test(\n    NAME fora_test\n    COMMAND x\n)\n"}))
    c.append(_check("NEGATIVO: add_test num *.cmake incluido reprova, nomeando arquivo, linha e teste",
                    rc == 1 and "tests/extra.cmake:3: add_test(fora_test)" in saida and "registros_fora=1" in saida, saida))

    rc, saida = _rc(_base(**{"src/CMakeLists.txt": "glintfx_add_test(solto_test)\n"}))
    c.append(_check("NEGATIVO: glintfx_add_test fora do registro reprova",
                    rc == 1 and "src/CMakeLists.txt:1: glintfx_add_test(solto_test)" in saida, saida))

    rc, saida = _rc(_base(**{"tests/extra.cmake": "ADD_TEST(NAME maiusculo_test COMMAND x)\n"}))
    c.append(_check("NEGATIVO: comando em maiuscula (CMake nao diferencia) reprova", rc == 1 and "maiusculo_test" in saida, saida))

    rc, saida = _rc({})
    c.append(_check("PISO: universo vazio reprova", rc == 1 and "varredura vazia" in saida and "arquivos_varridos=0" in saida, saida))

    rc, saida = _rc({"CMakeLists.txt": "project(x)\n", "src/CMakeLists.txt": "# nada\n"})
    c.append(_check("PISO: universo sem tests/CMakeLists.txt reprova", rc == 1 and "ausente do universo" in saida, saida))

    rc, saida = _rc(_base(**{"tests/c.cmake": "# add_test(NAME comentado_test COMMAND x)\n#[[ add_test(NAME bloco_test COMMAND x) ]]\n"}))
    c.append(_check("EXCLUSAO: add_test em comentario (de linha e de bloco) passa",
                    rc == 0 and "registros_fora=0" in saida, saida))

    rc, saida = _rc(_base(**{"tests/c2.cmake": "#[[\nadd_test(NAME bloco_multilinha_test COMMAND x)\n]]\n"}))
    c.append(_check("EXCLUSAO: add_test no INICIO de uma linha DENTRO de bloco #[[ ]] passa (so' strip_comments prova; # de linha nao)",
                    rc == 0 and "registros_fora=0" in saida, saida))

    c.append(_check("UNIVERSO (regex): CMakeLists.txt, a/b.cmake entram; c.txt e CMakeLists.txt.in nao",
                    all(_UNIVERSE_RE.search(p) for p in ("CMakeLists.txt", "a/CMakeLists.txt", "a/b.cmake"))
                    and not any(_UNIVERSE_RE.search(p) for p in ("c.txt", "a/CMakeLists.txt.in", "a/b.cmake.in"))))

    c.append(_check("UNIVERSO (git real): x.cmake rastreado e y.cmake nao rastreado (nao ignorado) entram; add_test neles reprova",
                    _universe_in_git_fixture()))

    rc, saida = _rc(_base(**{"tests/ind/CMakeLists.txt": "project(ind)\nadd_test(NAME ind_test COMMAND x)\n",
                             "tests/ind/helper.cmake": "add_test(NAME ind2_test COMMAND x)\n"}))
    c.append(_check("EXCLUSAO: add_test num projeto independente (project()) e no *.cmake dele passa, com motivo impresso",
                    rc == 0 and "excluido tests/ind/CMakeLists.txt - projeto CMake independente" in saida
                    and "excluido tests/ind/helper.cmake" in saida and "excluidos=3" in saida, saida))

    rc, saida = _rc(_base(**{"tests/ind/CMakeLists.txt": "# project(so_comentario)\nadd_test(NAME x_test COMMAND x)\n"}))
    c.append(_check("EXCLUSAO: project() so' em comentario NAO torna o projeto independente",
                    rc == 1 and "tests/ind/CMakeLists.txt:2" in saida, saida))

    arvore = _base()
    arvore["CMakeLists.txt"] = "project(x)\nadd_test(NAME raiz_test COMMAND x)\n"
    rc, saida = _rc(arvore)
    c.append(_check("EXCLUSAO: o CMakeLists.txt da raiz tem project() e MESMO ASSIM e' varrido", rc == 1 and "CMakeLists.txt:2: add_test(raiz_test)" in saida, saida))

    arvore = _base()
    arvore[DEFINITION_FILE] = _DEF_OK + "add_test(NAME solto_na_definicao_test COMMAND x)\n"
    rc, saida = _rc(arvore)
    c.append(_check("EXCLUSAO: add_test FORA da function em cmake/GlintfxTest.cmake reprova",
                    rc == 1 and "solto_na_definicao_test" in saida and "isento cmake/GlintfxTest.cmake:3" in saida, saida))

    rc, saida = _rc(_base(**{"cmake/Outro.cmake": _DEF_OK}))
    c.append(_check("EXCLUSAO: a isencao da definicao vale so' para cmake/GlintfxTest.cmake", rc == 1 and "cmake/Outro.cmake:3" in saida, saida))

    # GATE-SYMLINK-ENUMERATION: vinculo para DIRETORIO nao e arquivo (open() recusa
    # e derrubava a varredura inteira); vinculo para ARQUIVO continua sendo lido.
    externo = tempfile.mkdtemp(prefix="glintfx-singlereg-alvo-")
    os.makedirs(os.path.join(externo, "alvo-dir"))
    with open(os.path.join(externo, "alvo-dir", "x.cmake"), "w", encoding="utf-8") as handle:
        handle.write("set(X 1)\n")
    tmp, paths = _tree(_base(**{"tests/real.cmake": "set(REAL 1)\n"}))
    if _symlink_or_skip(tmp, "tests/zz-dlink.cmake", os.path.join(externo, "alvo-dir")):
        rc, saida = _rc_paths(tmp, sorted(paths + ["tests/zz-dlink.cmake"]))
        c.append(_check("SYMLINK-DIR: vinculo para diretorio com nome .cmake e' pulado e declarado com contagem; arquivos reais seguem varridos, rc 0",
                        rc == 0 and "1 vinculo(s) simbolico(s) para diretorio fora da varredura" in saida
                        and "arquivos_varridos=4 excluidos=1 registros_fora=0" in saida and "ilegivel" not in saida, saida))
    else:
        c.append(SELFTEST_SKIPPED)
        pulados.append("SYMLINK-DIR")

    with open(os.path.join(externo, "alvo.cmake"), "w", encoding="utf-8") as handle:
        handle.write("add_test(NAME alvo_arquivo_test COMMAND x)\n")
    tmp, paths = _tree(_base(**{"tests/real.cmake": "set(REAL 1)\n"}))
    if _symlink_or_skip(tmp, "tests/zz-flink.cmake", os.path.join(externo, "alvo.cmake")):
        rc, saida = _rc_paths(tmp, sorted(paths + ["tests/zz-flink.cmake"]))
        c.append(_check("SYMLINK-ARQUIVO: vinculo para arquivo continua lido: o add_test do alvo reprova, nomeando o vinculo e a linha, sem declarar pulado",
                        rc == 1 and "tests/zz-flink.cmake:1: add_test(alvo_arquivo_test)" in saida
                        and "vinculo(s) simbolico(s)" not in saida, saida))
    else:
        c.append(SELFTEST_SKIPPED)
        pulados.append("SYMLINK-ARQUIVO")

    reprovados = [v for v in c if v is not True and v is not SELFTEST_SKIPPED]
    if reprovados or not c:
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    if not pulados:
        print(f"{SCRIPT_NAME} --selftest: os {len(c)} controles OK")
        return
    ran = len(c) - len(pulados)
    print(
        f"{SCRIPT_NAME} --selftest: {ran} de {len(c)} controles rodaram e passaram; "
        f"{len(pulados)} controle(s) de vinculo PULADO(S) (sem privilegio): {', '.join(pulados)}"
    )
    # Posix cria vinculo simbolico sem privilegio: pular os dois controles de vinculo
    # ali e' o defeito que o pulo escondia. Reprova.
    if os.name == "posix" and all(nome in pulados for nome in CONTROLES_DE_VINCULO):
        print(f"{SCRIPT_NAME} --selftest: FALHOU: todos os controles de vinculo pularam num SO posix", file=sys.stderr)
        sys.exit(1)


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    elif len(args) == 1:
        sys.exit(run(args[0]))
    else:
        fail("usage: check_single_test_registry.py <raiz-do-repo>  |  --selftest")


if __name__ == "__main__":
    main()
