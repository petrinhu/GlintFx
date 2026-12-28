#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# seletor_selftest.py - autoteste do seletor unico do espelho e do CI (EFIC-SELETOR, lote de eficacia,
# D-W8-1231). Monta repositorios git temporarios sob TMPDIR e roda tools/ci/seletor.py por subprocesso, com
# um JSON de ctest e um codemodel de fixture pequenos. So biblioteca padrao (GL-07 do projeto).
#
# Casos (do plano de E1, secao 4):
#   1 positivo: so tests/x_test.cpp mudou -> subconjunto, so o teste x
#   2 negativo: CMakeLists.txt mudou -> completo
#   3 vazio: zero caminhos -> completo com motivo; subconjunto sem teste nem lint -> resolver sai com 1
#   4 texto lido: docs/a.md citado por um script de tests/tools -> subconjunto, nunca texto-sem-leitor
#   5 texto sem leitor: docs/b.md que ninguem cita nem varre -> texto-sem-leitor
#   6 varredura nao declarada: script novo com os.walk fora da lista -> sai com 2; com a linha, passa
#   7 arquivo nao rastreado: com --arvore, conta
#   7b dado de teste: tests/fixtures/c.txt que ninguem cita -> completo (C4b), nunca texto-sem-leitor
#   7c renomeacao com nome acentuado: os dois caminhos contam (leitura com -z)
#   7d base inexistente e base nao ancestral: completo com motivo, sem erro
#   7e linha orfa na lista (script que nao existe) -> sai com 2
#   8 teste sem 'command' no json-v1 (glintfx_add_test): o alvo se acha pelo nome do teste
#   9 leitor C3 seleciona o alvo que o tem; leitor C1 deixa o caminho C5 em completo
#   A1 docs/z.md que casa glob da lista e ninguem cita: subconjunto
#   A6 script que varre por argv sem linha na lista sai com 2
#
# O codigo deste arquivo escreve os scripts que pegam no caso 6 em tempo de execucao, dentro do repositorio
# temporario: como arquivo rastreado da arvore real, ele reprovaria a propria arvore.

import json
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

from selftest_git_fence import make_fenced_scratch_dir  # noqa: E402

ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
SELETOR = os.path.join(ROOT, "tools", "ci", "seletor.py")

GIT_ID = [
    "-c", "user.name=seletor-selftest",
    "-c", "user.email=seletor-selftest@invalid",
    "-c", "commit.gpgsign=false",
    "-c", "core.hooksPath=/dev/null",
]

LISTA_FIXTURE = (
    "# SPDX-License-Identifier: AGPL-3.0-or-later\n"
    "tests/tools/lendo.py tests/*\n"
)

BASE_FILES = {
    "CMakeLists.txt": "cmake_minimum_required(VERSION 3.20)\n",
    # registro CMake: lendo_test cita tests/tools/lendo.py (o consumidor que o piso exige)
    "tests/CMakeLists.txt": "add_test(NAME lendo_test COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/tools/lendo.py)\n",
    "tests/x_test.cpp": "int main() { return 0; }\n",
    "tests/y_test.cpp": "int main() { return 0; }\n",
    "tests/w_test.cpp": "int main() { return 0; }\n",
    "tests/tools/lendo.py": "print('le docs/a.md')\n",  # citacao em codigo: linha com '#' nao conta (N1)
    "docs/a.md": "# a\n",
    "docs/b.md": "# b\n",
    "tests/fixtures/c.txt": "dado\n",
    "tools/ci/varreduras-de-arvore.txt": LISTA_FIXTURE,
}

CTEST_FIXTURE = {
    "tests": [
        {"name": "x_test", "command": ["/build/tests/x_test"]},
        {"name": "y_test", "command": ["/build/tests/y_test"]},
        {"name": "lendo_test", "command": ["python3", "tests/tools/lendo.py"]},
        # como glintfx_add_test no ctest real: o json-v1 nao traz 'command'; o nome e o do alvo
        {"name": "w_test"},
    ]
}

# target -> lista de fontes, como o codemodel v2 do CMake as descreve.
TARGETS_FIXTURE = {
    "x_test": ["tests/x_test.cpp"],
    "y_test": ["tests/y_test.cpp"],
    "w_test": ["tests/w_test.cpp"],
}

RESULTS = []


def check(name, ok, detail=""):
    """Imprime o resultado e, numa condicao falsa, sai com 1 na hora (o gate de efeito do check exige isso)."""
    RESULTS.append((name, bool(ok)))
    status = "OK" if ok else "FALHOU"
    suffix = f" - {detail}" if detail and not ok else ""
    print(f"selftest: {name}: {status}{suffix}")
    if not ok:
        sys.exit(1)


def git(repo, *args):
    proc = subprocess.run(
        ["git", *GIT_ID, "-C", repo, *args],
        capture_output=True, text=True, encoding="utf-8", errors="replace",
    )
    if proc.returncode != 0:
        raise RuntimeError(f"git {' '.join(args)} saiu {proc.returncode}: {proc.stderr.strip()}")
    return proc.stdout


def head_of(repo, rev="HEAD"):
    return git(repo, "rev-parse", rev).strip()


def write_files(repo, files):
    for rel, text in files.items():
        path = os.path.join(repo, rel)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(text)


def make_repo(scratch, name, files):
    repo = os.path.join(scratch, name)
    os.makedirs(repo)
    git(repo, "init", "-q", "-b", "main")
    write_files(repo, files)
    git(repo, "add", "-A")
    git(repo, "commit", "-q", "-m", "base")
    return repo


def commit_all(repo, message="mudanca"):
    git(repo, "add", "-A")
    git(repo, "commit", "-q", "-m", message)
    return head_of(repo)


def make_build(scratch, targets, geradas=(), nome="build"):
    """Cria um diretorio de construcao de fixture com a resposta da File API (codemodel-v2). `geradas` lista os
    caminhos de fonte marcados com isGenerated (como o CMake marca o que um gerador escreve)."""
    build = os.path.join(scratch, nome)
    reply = os.path.join(build, ".cmake", "api", "v1", "reply")
    os.makedirs(reply)
    index = {"reply": {"codemodel-v2": {"jsonFile": "codemodel-v2-1.json", "kind": "codemodel", "version": {"major": 2, "minor": 6}}}}
    entries = []
    for name, sources in targets.items():
        target_file = f"target-{name}-Debug.json"
        entries.append({"name": name, "jsonFile": target_file})
        body = {"name": name, "type": "EXECUTABLE", "sources": [
            {"path": p, "compileGroupIndex": 0, **({"isGenerated": True} if p in geradas else {})} for p in sources]}
        with open(os.path.join(reply, target_file), "w", encoding="utf-8") as handle:
            json.dump(body, handle)
    codemodel = {"configurations": [{"name": "Debug", "targets": entries}]}
    with open(os.path.join(reply, "index-1.json"), "w", encoding="utf-8") as handle:
        json.dump(index, handle)
    with open(os.path.join(reply, "codemodel-v2-1.json"), "w", encoding="utf-8") as handle:
        json.dump(codemodel, handle)
    return build


def _ler_lint(scratch, label):
    caminho = os.path.join(scratch, f"{label}-lint.txt")
    if not os.path.exists(caminho):
        return None
    with open(caminho, encoding="utf-8") as handle:
        return [linha.strip() for linha in handle if linha.strip()]


def write_ctest(scratch, data=CTEST_FIXTURE):
    path = os.path.join(scratch, "ctest.json")
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(data, handle)
    return path


def run_seletor(*args):
    proc = subprocess.run(
        [sys.executable, SELETOR, *args],
        capture_output=True, text=True, encoding="utf-8", errors="replace",
    )
    return proc.returncode, proc.stdout, proc.stderr


def classificar(repo, scratch, label, *extra):
    saida = os.path.join(scratch, f"{label}.json")
    rc, out, err = run_seletor("classificar", "--raiz", repo, "--saida", saida, *extra)
    data = None
    if os.path.exists(saida):
        with open(saida, encoding="utf-8") as handle:
            data = json.load(handle)
    return rc, data, out + err


def resolver(scratch, label, mudancas_path, build, ctest_path, *extra):
    testes = os.path.join(scratch, f"{label}-testes.txt")
    lint = os.path.join(scratch, f"{label}-lint.txt")
    rc, out, err = run_seletor(
        "resolver", "--mudancas", mudancas_path, "--build", build,
        "--ctest-json", ctest_path, "--saida-testes", testes, "--saida-lint", lint, *extra,
    )
    tests = []
    if os.path.exists(testes):
        with open(testes, encoding="utf-8") as handle:
            tests = [line.strip() for line in handle if line.strip()]
    return rc, tests, out + err


def caso_positivo(scratch):
    repo = make_repo(scratch, "positivo", BASE_FILES)
    base = head_of(repo)
    with open(os.path.join(repo, "tests", "x_test.cpp"), "a", encoding="utf-8") as handle:
        handle.write("// comentario\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "positivo", "--base", base, "--head", head)
    check("1 positivo: classifica subconjunto", rc == 0 and data and data["modo"] == "subconjunto",
          f"rc={rc} {text.strip()}")
    check("1 positivo: so tests/x_test.cpp, classe C3",
          data and data["caminhos"] == ["tests/x_test.cpp"]
          and data["por_caminho"][0]["classe"] == "C3", str(data))
    build = make_build(scratch, TARGETS_FIXTURE)
    ctest = write_ctest(scratch)
    rc_r, tests, text_r = resolver(scratch, "positivo", os.path.join(scratch, "positivo.json"), build, ctest)
    check("1 positivo: resolver seleciona so x_test", rc_r == 0 and tests == ["x_test"],
          f"rc={rc_r} testes={tests} {text_r.strip()}")
    lint = _ler_lint(scratch, "positivo")
    check("1 positivo: a lista de lint e' exatamente tests/x_test.cpp", lint == ["tests/x_test.cpp"], f"lint={lint}")


def caso_teste_sem_command(scratch):
    repo = make_repo(scratch, "sem_command", BASE_FILES)
    base = head_of(repo)
    with open(os.path.join(repo, "tests", "w_test.cpp"), "a", encoding="utf-8") as handle:
        handle.write("// w\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "sem_command", "--base", base, "--head", head)
    check("8 teste sem command: C3 mapeia pelo nome do alvo", rc == 0 and data and data["modo"] == "subconjunto",
          f"rc={rc} {text.strip()}")
    build = make_build(scratch, TARGETS_FIXTURE)
    ctest = write_ctest(scratch)
    rc_r, tests, text_r = resolver(scratch, "sem_command", os.path.join(scratch, "sem_command.json"), build, ctest)
    check("8 teste sem command: resolver seleciona w_test (e so ele)", rc_r == 0 and tests == ["w_test"],
          f"rc={rc_r} testes={tests} {text_r.strip()}")




def caso_glob_sem_citacao(scratch):
    # A1: docs/z.md que ninguem cita, mas que casa um glob da lista, nunca e texto-sem-leitor
    files = dict(BASE_FILES)
    files["docs/z.md"] = "# z\n"
    files["tools/ci/varreduras-de-arvore.txt"] = LISTA_FIXTURE + "tests/tools/lendo.py docs/*\n"
    repo = make_repo(scratch, "glob_sem_citacao", files)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "z.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "glob_sem_citacao", "--base", base, "--head", head)
    leitores = data["por_caminho"][0].get("leitores", []) if data else []
    check("A1 glob sem citacao: docs/z.md -> subconjunto, nunca texto-sem-leitor",
          rc == 0 and data and data["modo"] == "subconjunto" and "tests/tools/lendo.py" in leitores,
          f"rc={rc} modo={data and data['modo']} leitores={leitores} {text.strip()}")


def caso_argv_sem_linha(scratch):
    # A6: script que varre por argv (["git", ..., "ls-files"]) sem linha na lista sai com 2
    files = dict(BASE_FILES)
    files["tests/tools/argv_varre.py"] = (
        "# varre a arvore por argv\nimport subprocess\nsubprocess.run([\"git\", \"-C\", \".\", \"ls-files\"])\n")
    repo = make_repo(scratch, "argv_sem_linha", files)
    rc, _data, text = classificar(repo, scratch, "argv_sem_linha", "--arvore")
    check("A6 argv sem linha: script ['git', ..., 'ls-files'] sai com 2",
          rc == 2 and "argv_varre.py" in text, f"rc={rc} {text.strip()}")
    with open(os.path.join(repo, "tools", "ci", "varreduras-de-arvore.txt"), "a", encoding="utf-8") as handle:
        handle.write("tests/tools/argv_varre.py tests/*\n")
    rc2, _d2, text2 = classificar(repo, scratch, "argv_com_linha", "--arvore")
    check("A6 argv com linha: passa", rc2 == 0, f"rc={rc2} {text2.strip()}")



def caso_leitor_c3(scratch):
    # Decisao do CTO (rodada 3): .cpp que cita o doc so em COMENTARIO nao executa nada. Seleciona so o consumidor CMake.
    files = dict(BASE_FILES)
    files["tests/leitor_test.cpp"] = "// le docs/a.md em tempo de execucao\nint main() { return 0; }\n"
    repo = make_repo(scratch, "leitor_c3", files)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "a.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "leitor_c3", "--base", base, "--head", head)
    entrada = data["por_caminho"][0] if data else {}
    check("9 leitor C3 em comentario nao seleciona (regra do CTO)",
          rc == 0 and data and data["modo"] == "subconjunto" and entrada.get("testes") == ["lendo_test"],
          f"rc={rc} testes={entrada.get('testes')} {text.strip()}")


def caso_leitor_c3_literal(scratch):
    # Decisao do CTO: citacao que sobra num literal de .cpp (fora de comentario) dá completo
    files = dict(BASE_FILES)
    files["tests/leitor_test.cpp"] = 'const char* doc = "docs/a.md";\nint main() { return 0; }\n'
    repo = make_repo(scratch, "leitor_c3_literal", files)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "a.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "leitor_c3_literal", "--base", base, "--head", head)
    check("9c leitor C3 com citacao em literal: completo, com motivo",
          rc == 0 and data and data["modo"] == "completo" and "leitor_test.cpp" in data["motivo"],
          f"rc={rc} {text.strip()}")


def caso_leitor_c1(scratch):
    # B1-C1 por citacao em CODIGO (configure_file): continua dando completo, com a linha no motivo
    files = dict(BASE_FILES)
    files["tests/CMakeLists.txt"] = "configure_file(${CMAKE_CURRENT_SOURCE_DIR}/docs/a.md out.txt)\n"
    repo = make_repo(scratch, "leitor_c1", files)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "a.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "leitor_c1", "--base", base, "--head", head)
    check("9 leitor C1 por configure_file: docs/a.md -> completo, com a linha no motivo",
          rc == 0 and data and data["modo"] == "completo" and "tests/CMakeLists.txt:1" in data["motivo"]
          and "configure_file" in data["motivo"], f"rc={rc} {text.strip()}")


def caso_glob_c1(scratch):
    # Decisao do CTO: documento que so casa o glob de um varredor C1 segue a regra do Script. Aqui o varredor
    # tem um add_test que o cita: seleciona esse teste -> subconjunto. (Antes da rodada 3 dava completo.)
    files = dict(BASE_FILES)
    files["tools/ci/varredor.ps1"] = "# varre a arvore em silencio\n"
    files["docs/z.md"] = "# z\n"
    files["tests/CMakeLists.txt"] = "add_test(NAME varredor_test COMMAND pwsh ${CMAKE_CURRENT_SOURCE_DIR}/../tools/ci/varredor.ps1)\n"
    files["tools/ci/varreduras-de-arvore.txt"] = LISTA_FIXTURE + "tools/ci/varredor.ps1 docs/*\n"
    repo = make_repo(scratch, "glob_c1", files)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "z.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "glob_c1", "--base", base, "--head", head)
    entrada = data["por_caminho"][0] if data else {}
    check("9b leitor C1 so por glob: docs/z.md -> subconjunto com varredor_test, nao completo",
          rc == 0 and data and data["modo"] == "subconjunto" and entrada.get("testes") == ["varredor_test"],
          f"rc={rc} modo={data and data['modo']} testes={entrada.get('testes')} {text.strip()}")


def caso_cmake_positivo(scratch):
    # Decisao do CTO, positivo: docs/a.md como argumento de add_test dá so o teste nomeado
    files = dict(BASE_FILES)
    files["tests/tools/lendo.py"] = "print('ok')\n"  # sem outro leitor de docs/a.md: so o add_test decide
    files["tests/CMakeLists.txt"] = ("add_test(NAME doc_test COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/docs/a.md)\n"
                                     "add_test(NAME outro_test COMMAND true)\n")
    repo = make_repo(scratch, "cmake_positivo", files)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "a.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "cmake_positivo", "--base", base, "--head", head)
    entrada = data["por_caminho"][0] if data else {}
    check("D positivo: add_test com docs/a.md dá so doc_test",
          rc == 0 and data and data["modo"] == "subconjunto" and entrada.get("testes") == ["doc_test"],
          f"rc={rc} modo={data and data['modo']} testes={entrada.get('testes')} {text.strip()}")


def caso_cmake_negativo(scratch):
    # Decisao do CTO, negativo: um configure_file a mais, com o mesmo arquivo, dá completo com a linha no motivo
    files = dict(BASE_FILES)
    files["tests/tools/lendo.py"] = "print('ok')\n"
    files["tests/CMakeLists.txt"] = ("add_test(NAME doc_test COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/docs/a.md)\n"
                                     "configure_file(${CMAKE_CURRENT_SOURCE_DIR}/docs/a.md out.txt)\n")
    repo = make_repo(scratch, "cmake_negativo", files)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "a.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "cmake_negativo", "--base", base, "--head", head)
    check("D negativo: configure_file com docs/a.md dá completo, com a linha no motivo",
          rc == 0 and data and data["modo"] == "completo" and "tests/CMakeLists.txt:2" in data["motivo"]
          and "configure_file" in data["motivo"], f"rc={rc} motivo={data and data['motivo'][:200]} {text.strip()}")


def caso_cmake_piso(scratch):
    # Decisao do CTO, piso: docs/a.md citado por add_test e tambem por um script fora de comentario que nenhum
    # teste nem o CI alcança: dá completo, nunca so doc_test
    files = dict(BASE_FILES)
    files["tests/CMakeLists.txt"] = "add_test(NAME doc_test COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/docs/a.md)\n"
    files["tools/orfao.py"] = "# ninguem chama\nopen('docs/a.md')\n"
    repo = make_repo(scratch, "cmake_piso", files)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "a.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "cmake_piso", "--base", base, "--head", head)
    check("D piso: script orfao sem teste nem CI dá completo, nunca so doc_test",
          rc == 0 and data and data["modo"] == "completo" and "piso" in data["motivo"], f"rc={rc} {text.strip()}")


def caso_cmake_comentario_bloco(scratch):
    # Lexer: citacao so dentro de comentario de bloco CMake (#[[ ]]) ou de linha nao executa nada
    files = dict(BASE_FILES)
    files["tests/tools/lendo.py"] = "print('ok')\n"
    files["tests/CMakeLists.txt"] = ("#[[ add_test(NAME falso COMMAND docs/a.md) ]]\n"
                                     "# configure_file(${CMAKE_CURRENT_SOURCE_DIR}/docs/a.md out.txt)\n")
    repo = make_repo(scratch, "cmake_comentario", files)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "a.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "cmake_comentario", "--base", base, "--head", head)
    entrada = data["por_caminho"][0] if data else {}
    check("lexer CMake: citacao so em comentario nao e leitor (texto-sem-leitor, sem completo)",
          rc == 0 and data and data["modo"] == "texto-sem-leitor" and not entrada.get("completo"),
          f"rc={rc} modo={data and data['modo']} {text.strip()}")



def caso_cmake_so_comentario_texto(scratch):
    # N1 (ajuste pontual, decisao do CTO): citacao so em comentario CMake nao e leitor. Sem outro leitor, o caminho
    # e C5 sem leitor, e o modo e texto-sem-leitor (o resolver sai com 0, nao com 1).
    files = dict(BASE_FILES)
    files["tests/tools/lendo.py"] = "print('ok')\n"
    files["tests/CMakeLists.txt"] = "# configure_file(${CMAKE_CURRENT_SOURCE_DIR}/docs/a.md out.txt)\n"
    repo = make_repo(scratch, "so_comentario_texto", files)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "a.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "so_comentario_texto", "--base", base, "--head", head)
    check("N1 citacao so em comentario CMake: docs/a.md -> texto-sem-leitor, sem leitor",
          rc == 0 and data and data["modo"] == "texto-sem-leitor" and data["por_caminho"][0]["leitores"] == [],
          f"rc={rc} modo={data and data['modo']} {text.strip()}")
    build = make_build(scratch, TARGETS_FIXTURE)
    ctest = write_ctest(scratch)
    rc_r, tests, text_r = resolver(scratch, "so_comentario_texto", os.path.join(scratch, "so_comentario_texto.json"),
                                   build, ctest)
    check("N1 citacao so em comentario CMake: resolver sai com 0 e sem testes", rc_r == 0 and tests == [],
          f"rc={rc_r} testes={tests} {text_r.strip()}")


def caso_cabecalho_c3(scratch):
    # E1-fix1: um .hpp de teste (C3) poe na lista de lint as unidades .cpp que o incluem (por _includers)
    files = dict(BASE_FILES)
    files["tests/x_helper.hpp"] = "#pragma once\ninline int ajuda() { return 1; }\n"
    files["tests/x_test.cpp"] = '#include "x_helper.hpp"\nint main() { return ajuda() - 1; }\n'
    repo = make_repo(scratch, "cabecalho_c3", files)
    base = head_of(repo)
    with open(os.path.join(repo, "tests", "x_helper.hpp"), "a", encoding="utf-8") as handle:
        handle.write("// mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "cabecalho_c3", "--base", base, "--head", head)
    targets = dict(TARGETS_FIXTURE)
    targets["x_test"] = ["tests/x_test.cpp", "tests/x_helper.hpp"]
    build = make_build(scratch, targets)
    ctest = write_ctest(scratch)
    rc_r, tests, text_r = resolver(scratch, "cabecalho_c3", os.path.join(scratch, "cabecalho_c3.json"), build, ctest)
    lint = _ler_lint(scratch, "cabecalho_c3")
    check("1b cabecalho C3 incluido por x_test.cpp: lint e' tests/x_test.cpp",
          rc_r == 0 and lint == ["tests/x_test.cpp"] and tests == ["x_test"],
          f"rc={rc_r} lint={lint} testes={tests} {text_r.strip()}")


def caso_completo_lint_tests(scratch):
    # E1-fix1: no completo, a lista de lint leva as unidades .cpp do codemodel, nao so as de src/
    repo = make_repo(scratch, "completo_lint", BASE_FILES)
    base = head_of(repo)
    with open(os.path.join(repo, "CMakeLists.txt"), "a", encoding="utf-8") as handle:
        handle.write("# mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "completo_lint", "--base", base, "--head", head)
    build = make_build(scratch, TARGETS_FIXTURE)
    ctest = write_ctest(scratch)
    rc_r, tests, text_r = resolver(scratch, "completo_lint", os.path.join(scratch, "completo_lint.json"), build, ctest)
    lint = _ler_lint(scratch, "completo_lint")
    check("completo lista unidade de tests/ no lint (tests/x_test.cpp)",
          rc_r == 0 and data and data["modo"] == "completo" and "tests/x_test.cpp" in (lint or []),
          f"rc={rc_r} modo={data and data['modo']} lint={lint} {text_r.strip()}")


def caso_negativo(scratch):
    repo = make_repo(scratch, "negativo", BASE_FILES)
    base = head_of(repo)
    with open(os.path.join(repo, "CMakeLists.txt"), "a", encoding="utf-8") as handle:
        handle.write("# mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "negativo", "--base", base, "--head", head)
    check("2 negativo: CMakeLists.txt mudado -> completo",
          rc == 0 and data and data["modo"] == "completo", f"rc={rc} {text.strip()}")


def caso_vazio(scratch):
    repo = make_repo(scratch, "vazio", BASE_FILES)
    head = head_of(repo)
    rc, data, text = classificar(repo, scratch, "vazio", "--base", head, "--head", head)
    check("3 vazio: zero caminhos -> completo com motivo",
          rc == 0 and data and data["modo"] == "completo" and "zero caminhos" in data["motivo"],
          f"rc={rc} {text.strip()}")
    build = make_build(scratch, TARGETS_FIXTURE)
    ctest = write_ctest(scratch)
    rc_r, tests, _ = resolver(scratch, "vazio", os.path.join(scratch, "vazio.json"), build, ctest)
    check("3 vazio: completo leva todos os testes", rc_r == 0 and sorted(tests) == ["lendo_test", "w_test", "x_test", "y_test"],
          f"rc={rc_r} testes={tests}")
    # subconjunto sem teste nem lint: z_test.cpp nao esta em nenhum alvo do inventario
    # E1-fix1: um .cpp de teste entra na lista de lint por si; o caso sem nada e' um cabecalho que nenhuma unidade inclui
    files = dict(BASE_FILES)
    files["tests/z_helper.hpp"] = "#pragma once\n"
    repo_z = make_repo(scratch, "vazio_z", files)
    base_z = head_of(repo_z)
    with open(os.path.join(repo_z, "tests", "z_helper.hpp"), "a", encoding="utf-8") as handle:
        handle.write("// z\n")
    head_z = commit_all(repo_z)
    rc_z, data_z, _ = classificar(repo_z, scratch, "vazio_z", "--base", base_z, "--head", head_z)
    rc_rz, tests_z, text_rz = resolver(scratch, "vazio_z", os.path.join(scratch, "vazio_z.json"), build, ctest)
    check("3 vazio: subconjunto sem teste nem lint sai com 1",
          rc_z == 0 and data_z and data_z["modo"] == "subconjunto" and rc_rz == 1 and tests_z == [],
          f"classif_rc={rc_z} resolver_rc={rc_rz} testes={tests_z} {text_rz.strip()}")


def caso_texto_lido(scratch):
    repo = make_repo(scratch, "texto_lido", BASE_FILES)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "a.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "texto_lido", "--base", base, "--head", head)
    ok = rc == 0 and data and data["modo"] == "subconjunto" and data["modo"] != "texto-sem-leitor"
    leitores = data["por_caminho"][0].get("leitores", []) if data else []
    check("4 texto lido: docs/a.md -> subconjunto, leitor tests/tools/lendo.py",
          ok and "tests/tools/lendo.py" in leitores, f"rc={rc} leitores={leitores} {text.strip()}")
    build = make_build(scratch, TARGETS_FIXTURE)
    ctest = write_ctest(scratch)
    rc_r, tests, _ = resolver(scratch, "texto_lido", os.path.join(scratch, "texto_lido.json"), build, ctest)
    check("4 texto lido: o teste que cita o leitor entra", rc_r == 0 and tests == ["lendo_test"],
          f"rc={rc_r} testes={tests}")


def _ctest_com_rotulos():
    """CTEST_FIXTURE plus one tool selftest and one test of the complete run, labelled as the json-v1 of ctest does."""
    def rotulado(nome, rotulo):
        return {"name": nome, "command": ["python3", nome + ".py"],
                "properties": [{"name": "LABELS", "value": ["selftest", rotulo]}]}
    return {"tests": CTEST_FIXTURE["tests"] + [rotulado("ferramenta_selftest", "ferramenta_ci"),
                                               rotulado("so_completa_test", "so_rodada_completa")]}


def caso_rotulos_fora(scratch):
    # Tool selftests run only when a tool changes; the so_rodada_completa tests, only in the complete run.
    for label, mudado, fora, quer in (
            ("biblioteca", "src/core/a.cpp", "so_rodada_completa|ferramenta_ci", set()),
            ("ferramenta", "tests/tools/lendo.py", "so_rodada_completa", {"ferramenta_selftest"}),
            ("completo", "CMakeLists.txt", "", {"ferramenta_selftest", "so_completa_test"})):
        repo = make_repo(scratch, "rotulos_" + label, dict(BASE_FILES, **{"src/core/a.cpp": "int a();\n"}))
        base = head_of(repo)
        with open(os.path.join(repo, mudado), "a", encoding="utf-8") as handle:
            handle.write("\n")
        head = commit_all(repo)
        rc, data, text = classificar(repo, scratch, "rotulos_" + label, "--base", base, "--head", head)
        check(f"rotulos-fora ({label}): o classificar diz quais rotulos ficam fora",
              rc == 0 and data and data.get("rotulos_fora") == fora,
              f"rc={rc} rotulos_fora={data and data.get('rotulos_fora')!r} {text.strip()}")
        rc2, testes, saida = resolver(scratch, "rotulos_" + label, os.path.join(scratch, "rotulos_" + label + ".json"),
                                             make_build(scratch, TARGETS_FIXTURE, nome="b_" + label),
                                             write_ctest(scratch, _ctest_com_rotulos()))
        achados = {"ferramenta_selftest", "so_completa_test"} & set(testes)
        check(f"rotulos-fora ({label}): o resolver escolhe os rotulados certos",
              rc2 == 0 and achados == quer and len(testes) > len(achados),
              f"rc={rc2} achados={sorted(achados)} testes={testes} {saida.strip()}")


def _repo_leitor_do_arquivo(scratch, nome, arquivo):
    """Repo com um teste que le `arquivo` (cita o caminho, registrado no CMake) e uma mudanca so' nesse arquivo."""
    files = dict(BASE_FILES)
    files[arquivo] = "entrada da paridade\n"
    files["tests/tools/leitor_paridade.py"] = f"print('le {arquivo}')\n"
    files["tests/CMakeLists.txt"] = (
        BASE_FILES["tests/CMakeLists.txt"]
        + "add_test(NAME leitor_paridade_test COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/tools/leitor_paridade.py)\n")
    repo = make_repo(scratch, nome, files)
    base = head_of(repo)
    with open(os.path.join(repo, arquivo), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    return classificar(repo, scratch, nome, "--base", base, "--head", head)


def caso_paridade_gods_laws(scratch):
    # CI-TEXTO-LEVE (decisao do CTO, opcao c, parte 1): pedido so' de texto fora das entradas da paridade segue so_texto
    rc, data, text = _repo_leitor_do_arquivo(scratch, "paridade_gods", "GODS_LAWS.md")
    so = data.get("so_texto") if data else None
    check("paridade-texto: diff so' em GODS_LAWS.md (texto lido) segue so_texto verdadeiro",
          rc == 0 and so is True, f"rc={rc} so_texto={so} {text.strip()}")


def caso_paridade_todo(scratch):
    # TODO.md alone: only the text tests that open it, without compiling, and never as a document of the closed list
    # (GL-04, 11/12/2026). A named test missing from the CMake falls back to the reading of the tree.
    sys.path.insert(0, os.path.dirname(SELETOR))
    import seletor
    todos = getattr(seletor, "TESTES_DO_TODO", ("parity_textual_test",))
    for falta in (False, True):
        nomes = todos[1:] if falta else todos
        files = dict(BASE_FILES, **{"TODO.md": "tabela\n", "tests/dados.txt": "ver TODO.md\n"})
        files["tests/CMakeLists.txt"] = (
            BASE_FILES["tests/CMakeLists.txt"] + "set(dados ${CMAKE_CURRENT_SOURCE_DIR}/dados.txt)\n"
            + "".join(f"add_test(NAME {n} COMMAND python3 ${{CMAKE_CURRENT_SOURCE_DIR}}/tools/{n}.py)\n" for n in nomes))
        nome = f"paridade_todo_{falta}"
        repo = make_repo(scratch, nome, files)
        base = head_of(repo)
        with open(os.path.join(repo, "TODO.md"), "a", encoding="utf-8") as handle:
            handle.write("mudou\n")
        rc, data, text = classificar(repo, scratch, nome, "--base", base, "--head", commit_all(repo))
        data = data or {"por_caminho": [{}]}
        escolha = (data.get("modo"), data.get("so_texto"), data.get("so_documento"),
                   data["por_caminho"][0].get("testes") == sorted(todos))
        quer = ("completo", False, False, False) if falta else ("subconjunto", True, False, True)
        check(f"paridade-texto: diff so' em TODO.md, teste da lista {'ausente do' if falta else 'presente no'} CMake",
              rc == 0 and escolha == quer, f"rc={rc} (modo, so_texto, so_documento, testes da lista)={escolha}")


def caso_paridade_aliases(scratch):
    # CI-TEXTO-LEVE (opcao c, parte 1): tests/parity_aliases.txt e' entrada do check_test_parity; idem
    rc, data, text = _repo_leitor_do_arquivo(scratch, "paridade_aliases", "tests/parity_aliases.txt")
    so = data.get("so_texto") if data else None
    motivo = data.get("motivo_so_texto", "") if data else ""
    # tests/parity_aliases.txt e' C4b (dado sob tests/, completo): o modo ja sai completo antes da regra nova, entao o
    # so_texto cai pela classe. A regra o cobre tambem, por defesa; o efeito e' o mesmo: so_texto falso.
    modo = data.get("modo") if data else None
    check("paridade-texto: diff em tests/parity_aliases.txt deixa so_texto falso (C4b: modo completo)",
          rc == 0 and so is False and modo == "completo", f"rc={rc} so_texto={so} modo={modo} motivo={motivo!r}")


def _ctest_com_leitor_de_build(build):
    """Inventario com o leitor de texto de sempre (lendo_test, sem citar o build) e um segundo teste que cita o
    diretorio de build nos argumentos: e' o caso do DECISOES_AUTONOMAS.md lido pelos testes do dep_zero."""
    return {"tests": [
        {"name": "lendo_test", "command": ["python3", "tests/tools/lendo.py"]},
        {"name": "lendo_build_test", "command": ["python3", "tests/tools/lendo.py", "--build", build]},
    ]}


def caso_leitor_do_build_liga_build(scratch):
    # F2 (plano w9b 3.2, item 1, controle positivo): texto lido por um teste que cita o build -> o build roda
    files = dict(BASE_FILES)
    # o classificador le os nomes de teste do registro CMake: o segundo teste precisa estar registrado la
    files["tests/CMakeLists.txt"] = (
        BASE_FILES["tests/CMakeLists.txt"]
        + "add_test(NAME lendo_build_test COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/tools/lendo.py)\n")
    repo = make_repo(scratch, "leitor_build", files)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "a.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "leitor_build", "--base", base, "--head", head)
    build = make_build(scratch, TARGETS_FIXTURE)
    ctest = write_ctest(scratch, _ctest_com_leitor_de_build(build))
    rc_r, tests, text_r = resolver(scratch, "leitor_build", os.path.join(scratch, "leitor_build.json"), build, ctest)
    check("F2 positivo: leitor que cita o build liga precisa_build",
          rc_r == 0 and "precisa de build: sim" in text_r, f"rc={rc_r} {text_r.strip()}")
    check("F2 positivo: a contagem de leitores do build sai impressa (1 de 2, inventario 2)",
          "seletor: leitores do build: 1 de 2 testes selecionados; inventario examinado: 2 testes" in text_r,
          text_r.strip())
    check("F2 positivo: os dois testes do leitor entram na lista", sorted(tests) == ["lendo_build_test", "lendo_test"],
          f"testes={tests}")


def caso_leitor_sem_build_nao_liga(scratch):
    # F2 (controle negativo): texto lido por teste que NAO cita o build (Python, como o spdx) -> build segue pulado
    repo = make_repo(scratch, "leitor_sem_build", BASE_FILES)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "a.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    classificar(repo, scratch, "leitor_sem_build", "--base", base, "--head", head)
    build = make_build(scratch, TARGETS_FIXTURE)
    ctest = write_ctest(scratch)
    rc_r, tests, text_r = resolver(scratch, "leitor_sem_build", os.path.join(scratch, "leitor_sem_build.json"),
                                   build, ctest)
    check("F2 negativo: leitor Python sem o build nos argumentos deixa o build pulado",
          rc_r == 0 and "precisa de build: nao" in text_r and tests == ["lendo_test"],
          f"rc={rc_r} testes={tests} {text_r.strip()}")


def caso_inventario_vazio_reprova(scratch):
    # F2 (varredura vazia, GL-40): inventario sem nenhum teste nunca passa calado
    repo = make_repo(scratch, "inv_vazio", BASE_FILES)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "a.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    classificar(repo, scratch, "inv_vazio", "--base", base, "--head", head)
    build = make_build(scratch, TARGETS_FIXTURE)
    ctest = write_ctest(scratch, {"tests": []})
    rc_r, tests, text_r = resolver(scratch, "inv_vazio", os.path.join(scratch, "inv_vazio.json"), build, ctest)
    check("F2 varredura vazia: inventario sem teste reprova com a mensagem de inventario vazio",
          rc_r != 0 and "inventario vazio" in text_r and tests == [], f"rc={rc_r} testes={tests} {text_r.strip()}")


def caso_lint_sem_inventario(scratch):
    # D-WP1-0406 (CTO): o lint do Windows nao le inventario de testes. Com --sem-inventario, o resolver
    # nao le o inventario, seleciona zero testes e escreve so a lista de lint: o .cpp tocado entra nela.
    repo = make_repo(scratch, "lint_sem_inv", BASE_FILES)
    base = head_of(repo)
    with open(os.path.join(repo, "tests", "x_test.cpp"), "a", encoding="utf-8") as handle:
        handle.write("// mudou\n")
    head = commit_all(repo)
    classificar(repo, scratch, "lint_sem_inv", "--base", base, "--head", head)
    build = make_build(scratch, TARGETS_FIXTURE)
    testes = os.path.join(scratch, "lint_sem_inv-testes.txt")
    lint = os.path.join(scratch, "lint_sem_inv-lint.txt")
    rc, out, err = run_seletor(
        "resolver", "--mudancas", os.path.join(scratch, "lint_sem_inv.json"), "--build", build,
        "--sem-inventario", "--saida-testes", testes, "--saida-lint", lint,
    )
    tests = []
    if os.path.exists(testes):
        with open(testes, encoding="utf-8") as handle:
            tests = [line.strip() for line in handle if line.strip()]
    lint_lista = []
    if os.path.exists(lint):
        with open(lint, encoding="utf-8") as handle:
            lint_lista = [line.strip() for line in handle if line.strip()]
    texto = out + err
    check("lint sem inventario: rc 0 com a flag",
          rc == 0, f"rc={rc} {texto.strip()}")
    check("lint sem inventario: imprime que o inventario nao foi lido (modo lint)",
          "seletor: inventario de testes: nao lido (modo lint)" in texto, texto.strip())
    check("lint sem inventario: nenhum teste selecionado",
          tests == [], f"testes={tests}")
    check("lint sem inventario: o .cpp tocado entra na lista de lint",
          "tests/x_test.cpp" in lint_lista, f"lint={lint_lista}")


def caso_sem_inventario_com_ctest_json(scratch):
    # D-WP1-0406 (CTO): --sem-inventario nao se combina com --ctest-json: a combinacao sai com 2.
    repo = make_repo(scratch, "sem_inv_ctest", BASE_FILES)
    base = head_of(repo)
    with open(os.path.join(repo, "tests", "x_test.cpp"), "a", encoding="utf-8") as handle:
        handle.write("// mudou\n")
    head = commit_all(repo)
    classificar(repo, scratch, "sem_inv_ctest", "--base", base, "--head", head)
    build = make_build(scratch, TARGETS_FIXTURE)
    ctest = write_ctest(scratch)
    rc, out, err = run_seletor(
        "resolver", "--mudancas", os.path.join(scratch, "sem_inv_ctest.json"), "--build", build,
        "--sem-inventario", "--ctest-json", ctest,
        "--saida-testes", os.path.join(scratch, "sem_inv_ctest-testes.txt"),
        "--saida-lint", os.path.join(scratch, "sem_inv_ctest-lint.txt"),
    )
    check("sem-inventario com --ctest-json: sai com 2",
          rc == 2, f"rc={rc} {(out + err).strip()}")


def caso_texto_sem_leitor(scratch):
    repo = make_repo(scratch, "sem_leitor", BASE_FILES)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "b.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "sem_leitor", "--base", base, "--head", head)
    check("5 texto sem leitor: docs/b.md -> texto-sem-leitor",
          rc == 0 and data and data["modo"] == "texto-sem-leitor", f"rc={rc} {text.strip()}")
    build = make_build(scratch, TARGETS_FIXTURE)
    ctest = write_ctest(scratch)
    rc_r, tests, _ = resolver(scratch, "sem_leitor", os.path.join(scratch, "sem_leitor.json"), build, ctest)
    check("5 texto sem leitor: resolver sai 0 sem testes", rc_r == 0 and tests == [], f"rc={rc_r} testes={tests}")


def caso_varredura(scratch):
    repo = make_repo(scratch, "varredura", BASE_FILES)
    base = head_of(repo)
    with open(os.path.join(repo, "tests", "tools", "novo_varre.py"), "w", encoding="utf-8") as handle:
        handle.write("# varre a arvore\nimport os\nfor _ in os.walk('.'):\n    pass\n")
    head = commit_all(repo)
    rc, _data, text = classificar(repo, scratch, "varredura", "--base", base, "--head", head)
    check("6 varredura nao declarada: sai com 2", rc == 2 and "novo_varre.py" in text,
          f"rc={rc} {text.strip()}")
    with open(os.path.join(repo, "tools", "ci", "varreduras-de-arvore.txt"), "a", encoding="utf-8") as handle:
        handle.write("tests/tools/novo_varre.py tests/*\n")
    rc2, _data2, text2 = classificar(repo, scratch, "varredura_ok", "--base", base, "--head", head)
    check("6 varredura declarada: com a linha, passa", rc2 == 0, f"rc={rc2} {text2.strip()}")


def caso_orfa(scratch):
    repo = make_repo(scratch, "orfa", BASE_FILES)
    base = head_of(repo)
    with open(os.path.join(repo, "tools", "ci", "varreduras-de-arvore.txt"), "a", encoding="utf-8") as handle:
        handle.write("tests/tools/inexistente.py tests/*\n")
    with open(os.path.join(repo, "docs", "a.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, _data, text = classificar(repo, scratch, "orfa", "--base", base, "--head", head)
    check("7e linha orfa na lista: sai com 2", rc == 2 and "inexistente.py" in text, f"rc={rc} {text.strip()}")


def caso_arvore(scratch):
    repo = make_repo(scratch, "arvore", BASE_FILES)
    with open(os.path.join(repo, "tests", "x_novo_test.cpp"), "w", encoding="utf-8") as handle:
        handle.write("int main() { return 0; }\n")
    rc, data, text = classificar(repo, scratch, "arvore", "--arvore")
    check("7 arquivo nao rastreado: com --arvore, conta",
          rc == 0 and data and "tests/x_novo_test.cpp" in data["caminhos"], f"rc={rc} {text.strip()}")


def caso_dado_de_teste(scratch):
    repo = make_repo(scratch, "dado", BASE_FILES)
    base = head_of(repo)
    with open(os.path.join(repo, "tests", "fixtures", "c.txt"), "a", encoding="utf-8") as handle:
        handle.write("mais\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "dado", "--base", base, "--head", head)
    check("7b dado de teste: tests/fixtures/c.txt -> completo (C4b)",
          rc == 0 and data and data["modo"] == "completo" and data["por_caminho"][0]["classe"] == "C4b",
          f"rc={rc} {text.strip()}")


def caso_renomeacao(scratch):
    repo = make_repo(scratch, "renomeia", BASE_FILES)
    base = head_of(repo)
    git(repo, "mv", "docs/a.md", "docs/ação.md")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "renomeia", "--base", base, "--head", head)
    ok = rc == 0 and data and sorted(data["caminhos"]) == sorted(["docs/a.md", "docs/ação.md"])
    check("7c renomeacao acentuada: os dois caminhos contam", ok,
          f"rc={rc} caminhos={data and data['caminhos']} {text.strip()}")


def caso_base_invalida(scratch):
    repo = make_repo(scratch, "base_invalida", BASE_FILES)
    rc, data, text = classificar(repo, scratch, "base_invalida", "--base", "0" * 40, "--head", "HEAD")
    check("7d base inexistente: completo com motivo, sem erro",
          rc == 0 and data and data["modo"] == "completo" and "base" in data["motivo"], f"rc={rc} {text.strip()}")
    # base de outro ramo, que nao e ancestral do HEAD
    repo2 = make_repo(scratch, "nao_ancestral", BASE_FILES)
    base_b = head_of(repo2)
    git(repo2, "checkout", "-q", "-b", "lado", base_b)
    with open(os.path.join(repo2, "docs", "a.md"), "a", encoding="utf-8") as handle:
        handle.write("lado\n")
    side = commit_all(repo2, "lado")
    git(repo2, "checkout", "-q", "main")
    with open(os.path.join(repo2, "docs", "b.md"), "a", encoding="utf-8") as handle:
        handle.write("main\n")
    head2 = commit_all(repo2, "main")
    rc2, data2, text2 = classificar(repo2, scratch, "nao_ancestral", "--base", side, "--head", head2)
    check("7d base nao ancestral: completo com motivo, sem erro",
          rc2 == 0 and data2 and data2["modo"] == "completo" and "ancestral" in data2["motivo"],
          f"rc={rc2} {text2.strip()}")


def com_raiz(scratch, label, mudancas_path, raiz):
    """Copia o JSON de mudancas trocando so o campo `raiz`, como se a classificacao tivesse sido feita em outra
    maquina (E1-fix2)."""
    with open(mudancas_path, encoding="utf-8") as handle:
        dados = json.load(handle)
    dados["raiz"] = raiz
    caminho = os.path.join(scratch, f"{label}-raiz.json")
    with open(caminho, "w", encoding="utf-8") as handle:
        json.dump(dados, handle)
    return caminho


def _repo_cabecalho_c3(scratch, label):
    """Repositorio com x_helper.hpp (incluido por x_test.cpp) mudado: o caso que aciona _includers (E1-fix2)."""
    files = dict(BASE_FILES)
    files["tests/x_helper.hpp"] = "#pragma once\ninline int ajuda() { return 1; }\n"
    files["tests/x_test.cpp"] = '#include "x_helper.hpp"\nint main() { return ajuda() - 1; }\n'
    repo = make_repo(scratch, label, files)
    base = head_of(repo)
    with open(os.path.join(repo, "tests", "x_helper.hpp"), "a", encoding="utf-8") as handle:
        handle.write("// mudou\n")
    head = commit_all(repo)
    return repo, base, head


def caso_raiz_errada(scratch):
    # E1-fix2 (a) e (b): raiz do JSON de outra maquina (inexistente) ou subpasta do repositorio -> rc 2 com a
    # mensagem da guarda, em modo subconjunto e em modo completo (a guarda vale em todo modo)
    repo, base, head = _repo_cabecalho_c3(scratch, "raiz_errada")
    rc, data, text = classificar(repo, scratch, "raiz_errada", "--base", base, "--head", head)
    check("E1-fix2 (b) positivo base: classifica subconjunto", rc == 0 and data and data["modo"] == "subconjunto",
          f"rc={rc} {text.strip()}")
    targets = dict(TARGETS_FIXTURE)
    targets["x_test"] = ["tests/x_test.cpp", "tests/x_helper.hpp"]
    build = make_build(scratch, targets)
    ctest = write_ctest(scratch)
    origem = os.path.join(scratch, "raiz_errada.json")
    for rotulo, errada in (("maquina_outra", "/nao/existe/glintfx-raiz"), ("subpasta", os.path.join(repo, "tests"))):
        caminho = com_raiz(scratch, rotulo, origem, errada)
        rc_e, _tests, text_e = resolver(scratch, rotulo, caminho, build, ctest)
        check(f"E1-fix2 (b) raiz {rotulo} sem --raiz: rc 2 com a mensagem da guarda",
              rc_e == 2 and "nao e a raiz do repositorio" in text_e and "(passe --raiz)" in text_e,
              f"rc={rc_e} {text_e.strip()}")
    repo_c, base_c, head_c = _repo_cabecalho_c3(scratch, "raiz_completo")
    with open(os.path.join(repo_c, "CMakeLists.txt"), "a", encoding="utf-8") as handle:
        handle.write("# mudou\n")
    head_c = commit_all(repo_c, "completo")
    rc_c, data_c, text_c = classificar(repo_c, scratch, "raiz_completo", "--base", base_c, "--head", head_c)
    origem_c = os.path.join(scratch, "raiz_completo.json")
    caminho_c = com_raiz(scratch, "completo_errada", origem_c, "/nao/existe/glintfx-raiz")
    rc_ce, _tc, text_ce = resolver(scratch, "completo_errada", caminho_c, build, ctest)
    check("E1-fix2 (b) modo completo com raiz errada: rc 2 (a guarda vale em todo modo)",
          rc_c == 0 and data_c and data_c["modo"] == "completo" and rc_ce == 2
          and "nao e a raiz do repositorio" in text_ce, f"rc={rc_ce} modo={data_c and data_c['modo']} {text_ce.strip()}")


def caso_raiz_por_flag(scratch):
    # E1-fix2 (a): com --raiz certa, a raiz do JSON errada e' vencida, e os includers saem (rc 0)
    repo, base, head = _repo_cabecalho_c3(scratch, "raiz_flag")
    rc, data, text = classificar(repo, scratch, "raiz_flag", "--base", base, "--head", head)
    targets = dict(TARGETS_FIXTURE)
    targets["x_test"] = ["tests/x_test.cpp", "tests/x_helper.hpp"]
    build = make_build(scratch, targets)
    ctest = write_ctest(scratch)
    caminho = com_raiz(scratch, "raiz_flag", os.path.join(scratch, "raiz_flag.json"), "/nao/existe/glintfx-raiz")
    rc_r, tests, text_r = resolver(scratch, "raiz_flag_com", caminho, build, ctest, "--raiz", repo)
    lint = _ler_lint(scratch, "raiz_flag_com")
    check("E1-fix2 (a) --raiz certa vence a raiz do JSON: rc 0 e o includer entra no lint",
          rc_r == 0 and lint == ["tests/x_test.cpp"] and tests == ["x_test"],
          f"rc={rc_r} lint={lint} testes={tests} {text_r.strip()}")


def caso_unidade_ausente(scratch):
    # E1-fix2 (c): unidade do codemodel que nao abre e nao e' gerada -> rc 2 nomeando o caminho; a MESMA unidade
    # marcada isGenerated -> rc 0, saida de fora da busca de include, e o includer continua no lint
    repo, base, head = _repo_cabecalho_c3(scratch, "unidade_ausente")
    rc, data, text = classificar(repo, scratch, "unidade_ausente", "--base", base, "--head", head)
    targets = dict(TARGETS_FIXTURE)
    targets["x_test"] = ["tests/x_test.cpp", "tests/x_helper.hpp", "tests/fantasma_test.cpp"]
    build = make_build(scratch, targets, nome="build_nao_gerada")
    ctest = write_ctest(scratch)
    origem = os.path.join(scratch, "unidade_ausente.json")
    rc_a, _ta, text_a = resolver(scratch, "unidade_nao_gerada", origem, build, ctest)
    check("E1-fix2 (c) unidade ausente e nao gerada: rc 2 nomeando o caminho",
          rc_a == 2 and "tests/fantasma_test.cpp" in text_a, f"rc={rc_a} {text_a.strip()}")
    build_g = make_build(scratch, targets, geradas=("tests/fantasma_test.cpp",), nome="build_gerada")
    rc_g, tg, text_g = resolver(scratch, "unidade_gerada", origem, build_g, ctest)
    lint = _ler_lint(scratch, "unidade_gerada")
    check("E1-fix2 (c) mesma unidade marcada isGenerated: rc 0, contada fora da busca de include",
          rc_g == 0 and lint == ["tests/x_test.cpp"] and "geradas fora da busca de include: 1" in text_g,
          f"rc={rc_g} lint={lint} {text_g.strip()}")


def caso_ausentes_c4(scratch):
    # E1-fix2 (d): nome selecionado por script que nao esta no inventario do ctest nao e' falha: sai rc 0 com a
    # contagem impressa (lint de C3 junto, para nao cair em SemAlvo)
    files = dict(BASE_FILES)
    repo = make_repo(scratch, "ausentes_c4", files)
    base = head_of(repo)
    with open(os.path.join(repo, "tests", "tools", "lendo.py"), "a", encoding="utf-8") as handle:
        handle.write("# mudou\n")
    with open(os.path.join(repo, "tests", "x_test.cpp"), "a", encoding="utf-8") as handle:
        handle.write("// x\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "ausentes_c4", "--base", base, "--head", head)
    build = make_build(scratch, TARGETS_FIXTURE)
    sem_lendo = {"tests": [t for t in CTEST_FIXTURE["tests"] if t["name"] != "lendo_test"]}
    ctest = write_ctest(scratch, sem_lendo)
    rc_r, tests, text_r = resolver(scratch, "ausentes_c4", os.path.join(scratch, "ausentes_c4.json"), build, ctest)
    check("E1-fix2 (d) nome ausente do inventario: rc 0, selecao so x_test, contagem impressa",
          rc_r == 0 and tests == ["x_test"] and "ausentes deste inventario: 1" in text_r,
          f"rc={rc_r} testes={tests} {text_r.strip()}")


def caso_ausentes_sem_alvo(scratch):
    # E1-fix2 (d) no rc 1: a contagem sai antes do SemAlvo (a E3 trata o rc 1 como pulo declarado)
    files = dict(BASE_FILES)
    repo = make_repo(scratch, "ausentes_sem_alvo", files)
    base = head_of(repo)
    with open(os.path.join(repo, "tests", "tools", "lendo.py"), "a", encoding="utf-8") as handle:
        handle.write("# mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "ausentes_sem_alvo", "--base", base, "--head", head)
    build = make_build(scratch, TARGETS_FIXTURE)
    sem_lendo = {"tests": [t for t in CTEST_FIXTURE["tests"] if t["name"] != "lendo_test"]}
    ctest = write_ctest(scratch, sem_lendo)
    rc_r, tests, text_r = resolver(scratch, "ausentes_sem_alvo", os.path.join(scratch, "ausentes_sem_alvo.json"),
                                   build, ctest)
    check("E1-fix2 (d) rc 1 SemAlvo imprime a contagem dos ausentes",
          rc_r == 1 and tests == [] and "ausentes deste inventario: 1" in text_r,
          f"rc={rc_r} testes={tests} {text_r.strip()}")


def caso_mudancas_inexistente(scratch):
    # E1-fix2 (e): erro que nao e' SemAlvo nem Guarda sai com 2 e nomeia o arquivo, nunca com 1
    build = make_build(scratch, TARGETS_FIXTURE)
    ctest = write_ctest(scratch)
    nao_existe = os.path.join(scratch, "nao-existe.json")
    rc, _tests, text = resolver(scratch, "mudancas_inexistente", nao_existe, build, ctest)
    check("E1-fix2 (e) --mudancas inexistente: rc 2 nomeando o arquivo (nunca rc 1)",
          rc == 2 and "nao-existe.json" in text, f"rc={rc} {text.strip()}")


# --- Casos 9d a 9k (ordem de servico do CTO, decisao-cto.md secao 4): citacao de texto normativo ------------
# GODS_LAWS.md e CLAUDE.md so contam como leitura quando o nome aparece em forma de caminho; prosa nao conta.


def _leitores(data, caminho):
    for entrada in (data or {}).get("por_caminho", []):
        if entrada["caminho"] == caminho:
            return entrada.get("leitores", [])
    return []


def _testes(data, caminho):
    for entrada in (data or {}).get("por_caminho", []):
        if entrada["caminho"] == caminho:
            return entrada.get("testes", [])
    return []


def _motivo(data):
    return (data or {}).get("motivo", "")


def _leis_mudanca(scratch, name, extra, mudar=("GODS_LAWS.md",)):
    files = dict(BASE_FILES)
    files.update({"GODS_LAWS.md": "# leis\n", "CLAUDE.md": "# claude\n"})
    files.update(extra)
    repo = make_repo(scratch, name, files)
    base = head_of(repo)
    for arq in mudar:
        with open(os.path.join(repo, arq), "a", encoding="utf-8") as handle:
            handle.write("mudou\n")
    head = commit_all(repo)
    return repo, base, head


CMAKE_LEIS = (
    "add_test(NAME lendo_test COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/tools/lendo.py)\n"
)


def caso_leis_9d(scratch):
    # prosa num literal de .cpp (mensagem de falha) nao abre a lei: nao e leitor, modo nao e completo
    repo, base, head = _leis_mudanca(scratch, "leis_9d", {
        "tests/prosa_test.cpp": 'const char *doc = "tamanho 16, GODS_LAWS.md GL-26";\nint main() { return 0; }\n',
    })
    rc, data, text = classificar(repo, scratch, "leis_9d", "--base", base, "--head", head)
    ok = (rc == 0 and data is not None and data["modo"] != "completo"
          and "tests/prosa_test.cpp" not in _leitores(data, "GODS_LAWS.md"))
    check("9d prosa de .cpp: nao completo, o .cpp fora dos leitores",
          ok, f"rc={rc} modo={(data or {}).get('modo')} leitores={_leitores(data, 'GODS_LAWS.md')} {text.strip()}")


def caso_leis_9e(scratch):
    # leitor real num .cpp (caminho da lei num literal): continua completo, com o .cpp no motivo
    repo, base, head = _leis_mudanca(scratch, "leis_9e", {
        "tests/leitor_real_test.cpp": 'const char *law = "/GODS_LAWS.md";\nint main() { return 0; }\n',
    })
    rc, data, text = classificar(repo, scratch, "leis_9e", "--base", base, "--head", head)
    ok = rc == 0 and data is not None and data["modo"] == "completo" and "tests/leitor_real_test.cpp" in _motivo(data)
    check("9e leitor real em .cpp (/GODS_LAWS.md): completo, com o .cpp no motivo",
          ok, f"rc={rc} modo={(data or {}).get('modo')} {text.strip()}")


def caso_leis_9f(scratch):
    # script que abre a lei por caminho puxa o seu teste; script que so imprime prosa nao puxa o dele
    repo, base, head = _leis_mudanca(scratch, "leis_9f", {
        "tests/tools/leis.py": 'import os\nraiz = "."\nopen(os.path.join(raiz, "GODS_LAWS.md"))\n',
        "tests/tools/prosa.py": 'print("falhou, GODS_LAWS.md GL-40")\n',
        "tests/CMakeLists.txt": CMAKE_LEIS
        + "add_test(NAME leis_test COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/tools/leis.py)\n"
        + "add_test(NAME prosa_test COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/tools/prosa.py)\n",
    })
    rc, data, text = classificar(repo, scratch, "leis_9f", "--base", base, "--head", head)
    ok = (rc == 0 and data is not None and data["modo"] == "subconjunto"
          and _testes(data, "GODS_LAWS.md") == ["leis_test"])
    check("9f script que abre a lei por caminho: subconjunto, testes == [leis_test]",
          ok, f"rc={rc} modo={(data or {}).get('modo')} testes={_testes(data, 'GODS_LAWS.md')} {text.strip()}")


def caso_leis_9g(scratch):
    # dado com a lei em prosa, sem consumidor: nao puxa completo
    repo, base, head = _leis_mudanca(scratch, "leis_9g", {
        "tests/fixtures/x.txt": "# dado\n# ... (GODS_LAWS.md GL-09).\n",
    })
    rc, data, text = classificar(repo, scratch, "leis_9g", "--base", base, "--head", head)
    ok = rc == 0 and data is not None and data["modo"] != "completo"
    check("9g dado com a lei em prosa e sem consumidor: nao completo",
          ok, f"rc={rc} modo={(data or {}).get('modo')} {text.strip()}")


def caso_leis_9h(scratch):
    # dado em que a lei aparece como caminho (linha so com o nome) e sem consumidor: completo
    repo, base, head = _leis_mudanca(scratch, "leis_9h", {
        "tests/fixtures/y.txt": "GODS_LAWS.md\n",
    })
    rc, data, text = classificar(repo, scratch, "leis_9h", "--base", base, "--head", head)
    ok = rc == 0 and data is not None and data["modo"] == "completo" and "tests/fixtures/y.txt" in _motivo(data)
    check("9h dado com a lei como caminho (linha sozinha) e sem consumidor: completo",
          ok, f"rc={rc} modo={(data or {}).get('modo')} {text.strip()}")


def caso_leis_9i(scratch):
    # prosa do 9d, mas citando docs/a.md (fora da lista de normativos): continua completo
    repo, base, head = _leis_mudanca(scratch, "leis_9i", {
        "tests/prosa_docs_test.cpp": 'const char *doc = "docs/a.md";\nint main() { return 0; }\n',
    }, mudar=("docs/a.md",))
    rc, data, text = classificar(repo, scratch, "leis_9i", "--base", base, "--head", head)
    ok = rc == 0 and data is not None and data["modo"] == "completo"
    check("9i prosa citando docs/a.md (fora da lista): completo, prova o escopo",
          ok, f"rc={rc} modo={(data or {}).get('modo')} {text.strip()}")


def caso_leis_9j(scratch):
    # shell que abre a lei por caminho ("$raiz"/GODS_LAWS.md) seleciona o seu teste
    repo, base, head = _leis_mudanca(scratch, "leis_9j", {
        "tests/tools/cat_leis.sh": 'cat "$raiz"/GODS_LAWS.md | head\n',
        "tests/CMakeLists.txt": CMAKE_LEIS
        + "add_test(NAME cat_leis_test COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/tools/cat_leis.sh)\n",
    })
    rc, data, text = classificar(repo, scratch, "leis_9j", "--base", base, "--head", head)
    ok = rc == 0 and data is not None and "cat_leis_test" in _testes(data, "GODS_LAWS.md")
    check("9j shell que abre a lei por caminho: seleciona cat_leis_test",
          ok, f"rc={rc} testes={_testes(data, 'GODS_LAWS.md')} {text.strip()}")


def caso_leis_9k(scratch):
    # forma da PR #50: GODS_LAWS.md e CLAUDE.md mudados, teste de estado do CLAUDE.md e prosa num .cpp
    repo, base, head = _leis_mudanca(scratch, "leis_9k", {
        "tests/tools/check_claude_md_state_numbers.py": 'import os\nraiz = "."\nopen(os.path.join(raiz, "CLAUDE.md"))\n',
        "tests/prosa_test.cpp": 'const char *doc = "tamanho 16, GODS_LAWS.md GL-26";\nint main() { return 0; }\n',
        "tests/CMakeLists.txt": CMAKE_LEIS
        + "add_test(NAME claude_md_state_numbers_test COMMAND python3 "
          "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_claude_md_state_numbers.py)\n",
    }, mudar=("GODS_LAWS.md", "CLAUDE.md"))
    rc, data, text = classificar(repo, scratch, "leis_9k", "--base", base, "--head", head)
    ok = rc == 0 and data is not None and data["modo"] == "subconjunto"
    check("9k forma da PR #50 (lei e CLAUDE.md): subconjunto, nunca completo",
          ok, f"rc={rc} modo={(data or {}).get('modo')} testes_claude={_testes(data, 'CLAUDE.md')} {text.strip()}")



# --- Fatia 1 (decisao-cto-D.md): prosa em fim de linha e apostrofo nao contam como caminho -------------------


def caso_leis_1a(scratch):
    # prosa num dado, com o nome no fim da linha, precedido de espaco: nao e leitor
    repo, base, head = _leis_mudanca(scratch, "leis_1a", {
        "tests/fixtures/w.txt": "# dado sobre o GODS_LAWS.md\n",
    })
    rc, data, text = classificar(repo, scratch, "leis_1a", "--base", base, "--head", head)
    ok = rc == 0 and data is not None and "tests/fixtures/w.txt" not in _leitores(data, "GODS_LAWS.md")
    check("1a prosa em fim de linha, depois de espaco, num dado: nao e leitor",
          ok, f"rc={rc} leitores={_leitores(data, 'GODS_LAWS.md')} {text.strip()}")


def caso_leis_1b(scratch):
    # docstring de script que termina com o nome, depois de espaco: nao e leitor
    repo, base, head = _leis_mudanca(scratch, "leis_1b", {
        "tests/tools/doc.py": '"""Checa a regra do GODS_LAWS.md\n"""\n',
    })
    rc, data, text = classificar(repo, scratch, "leis_1b", "--base", base, "--head", head)
    ok = rc == 0 and data is not None and "tests/tools/doc.py" not in _leitores(data, "GODS_LAWS.md")
    check("1b docstring que termina com o nome, depois de espaco: nao e leitor",
          ok, f"rc={rc} leitores={_leitores(data, 'GODS_LAWS.md')} {text.strip()}")


def caso_leis_1c(scratch):
    # apostrofo de possessivo ("CLAUDE.md's") nao fecha caminho: nao e leitor
    repo, base, head = _leis_mudanca(scratch, "leis_1c", {
        "tests/fixtures/ap.txt": "# ver CLAUDE.md's own bullet\n",
    }, mudar=("CLAUDE.md",))
    rc, data, text = classificar(repo, scratch, "leis_1c", "--base", base, "--head", head)
    ok = rc == 0 and data is not None and "tests/fixtures/ap.txt" not in _leitores(data, "CLAUDE.md")
    check("1c apostrofo de possessivo (CLAUDE.md's): nao e leitor",
          ok, f"rc={rc} leitores={_leitores(data, 'CLAUDE.md')} {text.strip()}")


def caso_leis_1d(scratch):
    # guarda: caminho que termina a linha, depois de barra, num shell, continua leitor
    repo, base, head = _leis_mudanca(scratch, "leis_1d", {
        "tests/tools/cat_fim.sh": 'cat "$R"/GODS_LAWS.md\n',
    })
    rc, data, text = classificar(repo, scratch, "leis_1d", "--base", base, "--head", head)
    ok = rc == 0 and data is not None and "tests/tools/cat_fim.sh" in _leitores(data, "GODS_LAWS.md")
    check("1d guarda: caminho no fim da linha, depois de barra, e leitor",
          ok, f"rc={rc} leitores={_leitores(data, 'GODS_LAWS.md')} {text.strip()}")


def caso_leis_1e(scratch):
    # guarda: parentese antes do nome, no fim da linha, num dado: nao e leitor
    repo, base, head = _leis_mudanca(scratch, "leis_1e", {
        "tests/fixtures/pr.txt": "# ... (GODS_LAWS.md\n",
    })
    rc, data, text = classificar(repo, scratch, "leis_1e", "--base", base, "--head", head)
    ok = rc == 0 and data is not None and "tests/fixtures/pr.txt" not in _leitores(data, "GODS_LAWS.md")
    check("1e guarda: parentese antes do nome, no fim da linha: nao e leitor",
          ok, f"rc={rc} leitores={_leitores(data, 'GODS_LAWS.md')} {text.strip()}")



# --- Fatia 3 (decisao-cto-D.md): saida so_texto no classificar e trava no resolver --------------------------


def _so_texto_de(data):
    return (data or {}).get("so_texto")


def _cmake_lendo(extra_cmd=""):
    # lendo_test (add_test literal, script de texto) com um argumento extra opcional
    return ("add_test(NAME lendo_test COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/tools/lendo.py"
            + extra_cmd + ")\n")


def caso_so_texto_d1(scratch):
    # D1: prosa de docs/a.md lida por um add_test literal de texto -> so_texto verdadeiro
    files = dict(BASE_FILES)
    repo = make_repo(scratch, "so_texto_d1", files)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "a.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "so_texto_d1", "--base", base, "--head", head)
    check("D1 texto lido por add_test literal: so_texto verdadeiro",
          rc == 0 and _so_texto_de(data) is True, f"rc={rc} so_texto={_so_texto_de(data)} {text.strip()}")


def caso_so_texto_d2(scratch):
    # D2: o mesmo teste, com $<TARGET_FILE> nos argumentos -> so_texto falso
    files = dict(BASE_FILES)
    files["tests/CMakeLists.txt"] = _cmake_lendo(' "$<TARGET_FILE:x_test>"')
    repo = make_repo(scratch, "so_texto_d2", files)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "a.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "so_texto_d2", "--base", base, "--head", head)
    check("D2 teste com $<TARGET_FILE> nos argumentos: so_texto falso",
          rc == 0 and _so_texto_de(data) is False, f"rc={rc} so_texto={_so_texto_de(data)} {text.strip()}")


def caso_so_texto_d3(scratch):
    # D3: um .cpp de teste mudou (C3) -> so_texto falso
    repo = make_repo(scratch, "so_texto_d3", BASE_FILES)
    base = head_of(repo)
    with open(os.path.join(repo, "tests", "x_test.cpp"), "a", encoding="utf-8") as handle:
        handle.write("// mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "so_texto_d3", "--base", base, "--head", head)
    check("D3 um .cpp de teste mudou: so_texto falso",
          rc == 0 and _so_texto_de(data) is False, f"rc={rc} so_texto={_so_texto_de(data)} {text.strip()}")


def caso_so_texto_d4(scratch):
    # D4: um script de texto (C4) mudou -> so_texto falso
    repo = make_repo(scratch, "so_texto_d4", BASE_FILES)
    base = head_of(repo)
    with open(os.path.join(repo, "tests", "tools", "lendo.py"), "a", encoding="utf-8") as handle:
        handle.write("# mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "so_texto_d4", "--base", base, "--head", head)
    check("D4 um script C4 mudou: so_texto falso",
          rc == 0 and _so_texto_de(data) is False, f"rc={rc} so_texto={_so_texto_de(data)} {text.strip()}")


def caso_so_texto_d5(scratch):
    # D5: modo completo (CMakeLists mudou) ou texto-sem-leitor -> so_texto falso
    repo = make_repo(scratch, "so_texto_d5a", BASE_FILES)
    base = head_of(repo)
    with open(os.path.join(repo, "CMakeLists.txt"), "a", encoding="utf-8") as handle:
        handle.write("# mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "so_texto_d5a", "--base", base, "--head", head)
    check("D5 modo completo: so_texto falso",
          rc == 0 and data is not None and data["modo"] == "completo" and _so_texto_de(data) is False,
          f"rc={rc} modo={(data or {}).get('modo')} so_texto={_so_texto_de(data)} {text.strip()}")
    repo2 = make_repo(scratch, "so_texto_d5b", BASE_FILES)
    base2 = head_of(repo2)
    with open(os.path.join(repo2, "docs", "b.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head2 = commit_all(repo2)
    rc2, data2, text2 = classificar(repo2, scratch, "so_texto_d5b", "--base", base2, "--head", head2)
    check("D5 texto sem leitor: so_texto falso",
          rc2 == 0 and data2 is not None and data2["modo"] == "texto-sem-leitor" and _so_texto_de(data2) is False,
          f"rc={rc2} modo={(data2 or {}).get('modo')} so_texto={_so_texto_de(data2)} {text2.strip()}")


def caso_so_texto_d6(scratch):
    # D6: resolver com so_texto verdadeiro e um teste compilado selecionado -> sai com 2 (so_texto contradito)
    repo = make_repo(scratch, "so_texto_d6", BASE_FILES)
    mudancas = {"modo": "subconjunto", "raiz": repo, "so_texto": True, "motivo_so_texto": "teste",
                "por_caminho": [{"caminho": "docs/a.md", "classe": "C5", "leitores": [],
                                 "testes": ["x_test"], "alvos": []}]}
    mudancas_path = os.path.join(scratch, "so_texto_d6.json")
    with open(mudancas_path, "w", encoding="utf-8") as handle:
        json.dump(mudancas, handle)
    build = make_build(scratch, TARGETS_FIXTURE)
    ctest = write_ctest(scratch)
    rc, tests, text = resolver(scratch, "so_texto_d6", mudancas_path, build, ctest)
    check("D6 so_texto verdadeiro com teste compilado no codemodel: resolver sai com 2",
          rc == 2 and "so_texto contradito" in text, f"rc={rc} testes={tests} {text.strip()}")


def caso_so_texto_d9(scratch):
    # D9 (decisao do CTO, opcao i): so_texto verdadeiro e um teste que le o build (inventario) -> rc 0, precisa de
    # build sim, e o aviso de so_texto desligado na saida
    repo = make_repo(scratch, "so_texto_d9", BASE_FILES)
    mudancas = {"modo": "subconjunto", "raiz": repo, "so_texto": True, "motivo_so_texto": "teste",
                "por_caminho": [{"caminho": "docs/a.md", "classe": "C5", "leitores": ["tests/tools/lendo.py"],
                                 "testes": ["lendo_build_test"], "alvos": []}]}
    mudancas_path = os.path.join(scratch, "so_texto_d9.json")
    with open(mudancas_path, "w", encoding="utf-8") as handle:
        json.dump(mudancas, handle)
    build = make_build(scratch, TARGETS_FIXTURE)
    ctest = write_ctest(scratch, _ctest_com_leitor_de_build(build))
    rc, tests, text = resolver(scratch, "so_texto_d9", mudancas_path, build, ctest)
    check("D9 so_texto verdadeiro e teste que le o build: rc 0, precisa de build sim, aviso de so_texto desligado",
          rc == 0 and tests == ["lendo_build_test"] and "so_texto desligado" in text
          and "precisa de build: sim" in text, f"rc={rc} testes={tests} {text.strip()}")


def caso_so_texto_d6b(scratch):
    # D6b (guarda): so_texto verdadeiro com teste de texto selecionado -> resolver sai com 0
    repo = make_repo(scratch, "so_texto_d6b", BASE_FILES)
    mudancas = {"modo": "subconjunto", "raiz": repo, "so_texto": True, "motivo_so_texto": "teste",
                "por_caminho": [{"caminho": "docs/a.md", "classe": "C5", "leitores": ["tests/tools/lendo.py"],
                                 "testes": ["lendo_test"], "alvos": []}]}
    mudancas_path = os.path.join(scratch, "so_texto_d6b.json")
    with open(mudancas_path, "w", encoding="utf-8") as handle:
        json.dump(mudancas, handle)
    build = make_build(scratch, TARGETS_FIXTURE)
    ctest = write_ctest(scratch)
    rc, tests, text = resolver(scratch, "so_texto_d6b", mudancas_path, build, ctest)
    check("D6b so_texto verdadeiro com teste de texto: resolver sai com 0 e seleciona lendo_test",
          rc == 0 and tests == ["lendo_test"], f"rc={rc} testes={tests} {text.strip()}")


def caso_so_texto_d7(scratch):
    # D7: add_test com nome em ${} (nome nao literal) -> so_texto falso
    files = dict(BASE_FILES)
    files["tests/CMakeLists.txt"] = ('add_test(NAME "${NOME}_test" COMMAND python3 '
                                     '${CMAKE_CURRENT_SOURCE_DIR}/tools/lendo.py)\n')
    repo = make_repo(scratch, "so_texto_d7", files)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "a.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "so_texto_d7", "--base", base, "--head", head)
    check("D7 add_test com nome em ${}: so_texto falso",
          rc == 0 and _so_texto_de(data) is False, f"rc={rc} so_texto={_so_texto_de(data)} {text.strip()}")


def caso_so_texto_d8(scratch):
    # D8: teste de texto com o invólucro expect_exit_and_line (${CMAKE_COMMAND} -P ...) -> so_texto verdadeiro
    files = dict(BASE_FILES)
    files["tests/CMakeLists.txt"] = (
        "add_test(NAME lendo_test COMMAND \"${CMAKE_COMMAND}\" \"-DEXPECT_EXIT=0\" "
        "-P \"${CMAKE_CURRENT_SOURCE_DIR}/tools/expect_exit_and_line.cmake\" -- "
        "python3 ${CMAKE_CURRENT_SOURCE_DIR}/tools/lendo.py)\n")
    repo = make_repo(scratch, "so_texto_d8", files)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "a.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "so_texto_d8", "--base", base, "--head", head)
    check("D8 texto com o invólucro expect_exit_and_line: so_texto verdadeiro",
          rc == 0 and _so_texto_de(data) is True, f"rc={rc} so_texto={_so_texto_de(data)} {text.strip()}")



# --- CI-TEXTO-LEVE (A): conserto do seletor. Citacao por token de caminho, classe de .github/*.md e so_documento.
def _leitores_de_documento(data, caminho):
    for entrada in data["por_caminho"]:
        if entrada["caminho"] == caminho:
            return entrada.get("leitores", [])
    return []


def caso_a_literal_de_outro_readme(scratch):
    # (a) um literal "third_party/khronos/README.md" num .cpp nao torna README.md completo
    files = dict(BASE_FILES)
    files["tests/foo/lit.cpp"] = 'const char *k = "third_party/khronos/README.md";\n'
    files["third_party/khronos/README.md"] = "khronos\n"
    files["README.md"] = "raiz\n"
    repo = make_repo(scratch, "a_literal", files)
    base = head_of(repo)
    with open(os.path.join(repo, "README.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "a_literal", "--base", base, "--head", head)
    check("A(a) literal third_party/khronos/README.md nao torna README.md completo",
          rc == 0 and data and data["modo"] != "completo" and "tests/foo/lit.cpp" not in _leitores_de_documento(data, "README.md"),
          f"rc={rc} modo={data and data['modo']} leitores={_leitores_de_documento(data, 'README.md') if data else None} {text.strip()}")


def caso_b_cmake_cita_readme_com_source_dir(scratch):
    # (b) "${CMAKE_SOURCE_DIR}/README.md" num CMakeLists.txt continua citacao do README.md da raiz
    files = dict(BASE_FILES)
    files["tests/CMakeLists.txt"] = ('add_test(NAME rd_test COMMAND python3 "${CMAKE_SOURCE_DIR}/README.md")\n')
    files["README.md"] = "raiz\n"
    repo = make_repo(scratch, "b_cmake", files)
    base = head_of(repo)
    with open(os.path.join(repo, "README.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "b_cmake", "--base", base, "--head", head)
    check("A(b) ${CMAKE_SOURCE_DIR}/README.md num CMakeLists.txt continua citacao",
          rc == 0 and data and "tests/CMakeLists.txt" in _leitores_de_documento(data, "README.md"),
          f"rc={rc} leitores={_leitores_de_documento(data, 'README.md') if data else None} {text.strip()}")


def caso_c_script_cita_readme_solto(scratch):
    # (c) README.md solto num script continua citacao do README.md da raiz
    files = dict(BASE_FILES)
    files["tests/tools/rd.sh"] = "cat README.md\n"
    files["README.md"] = "raiz\n"
    repo = make_repo(scratch, "c_solto", files)
    base = head_of(repo)
    with open(os.path.join(repo, "README.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "c_solto", "--base", base, "--head", head)
    check("A(c) README.md solto num script continua citacao",
          rc == 0 and data and "tests/tools/rd.sh" in _leitores_de_documento(data, "README.md"),
          f"rc={rc} leitores={_leitores_de_documento(data, 'README.md') if data else None} {text.strip()}")


def caso_d_documento_com_nome_de_outro(scratch):
    # (d) docs/auditoria-plano-w7d.md nao cita docs/plano-w7d.md (a lista de dado so' cita o primeiro)
    files = dict(BASE_FILES)
    files["docs/plano-w7d.md"] = "plano\n"
    files["docs/auditoria-plano-w7d.md"] = "auditoria\n"
    files["tests/fixtures/lista.txt"] = "docs/auditoria-plano-w7d.md\n"
    repo = make_repo(scratch, "d_outro", files)
    base = head_of(repo)
    with open(os.path.join(repo, "docs", "plano-w7d.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "d_outro", "--base", base, "--head", head)
    check("A(d) docs/auditoria-plano-w7d.md nao cita docs/plano-w7d.md",
          rc == 0 and data and "tests/fixtures/lista.txt" not in _leitores_de_documento(data, "docs/plano-w7d.md"),
          f"rc={rc} leitores={_leitores_de_documento(data, 'docs/plano-w7d.md') if data else None} {text.strip()}")


def caso_e_classe_de_github_md(scratch):
    # (e) .github/CONTRIBUTING.md e C5; workflows/ e ISSUE_TEMPLATE/*.yml continuam C1
    sys.path.insert(0, os.path.join(ROOT, "tools", "ci"))
    import seletor as _seletor
    trio = {
        ".github/CONTRIBUTING.md": _seletor.classe_de(".github/CONTRIBUTING.md")[0],
        ".github/workflows/ci.yml": _seletor.classe_de(".github/workflows/ci.yml")[0],
        ".github/ISSUE_TEMPLATE/x.yml": _seletor.classe_de(".github/ISSUE_TEMPLATE/x.yml")[0],
    }
    check("A(e) .github/*.md fora de workflows e actions e C5; o resto de .github e C1",
          trio == {".github/CONTRIBUTING.md": "C5", ".github/workflows/ci.yml": "C1",
                   ".github/ISSUE_TEMPLATE/x.yml": "C1"}, f"{trio}")


def caso_f_so_documento(scratch):
    # (f) so_documento verdadeiro para docs/a.md mais CHANGELOG.md; falso se entrar AGENTS.md
    files = dict(BASE_FILES)
    files["tests/tools/lendo.py"] = "print('ok')\n"  # sem outro leitor de docs/a.md: so o add_test decide
    files["tests/CMakeLists.txt"] = ("add_test(NAME doc_test COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/docs/a.md)\n"
                                     "add_test(NAME outro_test COMMAND true)\n")
    files["CHANGELOG.md"] = "log\n"
    files["AGENTS.md"] = "agentes\n"
    repo = make_repo(scratch, "f_doc", files)
    base = head_of(repo)
    for rel in ("docs/a.md", "CHANGELOG.md"):
        with open(os.path.join(repo, rel), "a", encoding="utf-8") as handle:
            handle.write("mudou\n")
    head = commit_all(repo)
    rc, data, text = classificar(repo, scratch, "f_doc", "--base", base, "--head", head)
    check("A(f) so_documento verdadeiro para docs/a.md e CHANGELOG.md",
          rc == 0 and data and data.get("so_documento") is True,
          f"rc={rc} so_documento={data and data.get('so_documento')} so_texto={data and data.get('so_texto')} {text.strip()}")
    with open(os.path.join(repo, "AGENTS.md"), "a", encoding="utf-8") as handle:
        handle.write("mudou\n")
    head2 = commit_all(repo, "mudanca com AGENTS")
    rc2, data2, text2 = classificar(repo, scratch, "f_doc2", "--base", head, "--head", head2)
    check("A(f) so_documento falso quando entra AGENTS.md",
          rc2 == 0 and data2 and data2.get("so_documento") is False,
          f"rc={rc2} so_documento={data2 and data2.get('so_documento')} {text2.strip()}")



def main():
    _selftest_entry_guard_control()
    scratch = make_fenced_scratch_dir("seletor-selftest-", parent=os.environ.get("TMPDIR") or None)
    try:
        for caso in (caso_positivo, caso_teste_sem_command, caso_leitor_c3, caso_leitor_c1,
                     caso_glob_sem_citacao, caso_argv_sem_linha, caso_glob_c1,
                     caso_leitor_c3_literal, caso_cmake_positivo, caso_cmake_negativo, caso_cmake_piso,
                     caso_cmake_comentario_bloco, caso_cmake_so_comentario_texto, caso_cabecalho_c3, caso_completo_lint_tests, caso_negativo, caso_vazio, caso_texto_lido, caso_texto_sem_leitor, caso_paridade_gods_laws, caso_paridade_todo, caso_paridade_aliases, caso_rotulos_fora,
                     caso_varredura, caso_orfa, caso_arvore, caso_dado_de_teste, caso_renomeacao,
                     caso_base_invalida, caso_raiz_errada, caso_raiz_por_flag, caso_unidade_ausente,
                     caso_ausentes_c4, caso_ausentes_sem_alvo, caso_mudancas_inexistente,
                     caso_leitor_do_build_liga_build, caso_leitor_sem_build_nao_liga,
                     caso_inventario_vazio_reprova, caso_lint_sem_inventario,
                     caso_sem_inventario_com_ctest_json,
                     caso_leis_9d, caso_leis_9e, caso_leis_9f, caso_leis_9g, caso_leis_9h,
                     caso_leis_9i, caso_leis_9j, caso_leis_9k,
                     caso_leis_1a, caso_leis_1b, caso_leis_1c, caso_leis_1d, caso_leis_1e,
                     caso_so_texto_d1, caso_so_texto_d2, caso_so_texto_d3, caso_so_texto_d4, caso_so_texto_d5,
                     caso_so_texto_d6, caso_so_texto_d6b, caso_so_texto_d7, caso_so_texto_d8,
                     caso_so_texto_d9,
                     caso_a_literal_de_outro_readme, caso_b_cmake_cita_readme_com_source_dir,
                     caso_c_script_cita_readme_solto, caso_d_documento_com_nome_de_outro,
                     caso_e_classe_de_github_md, caso_f_so_documento):
            sub = tempfile.mkdtemp(prefix=caso.__name__ + "-", dir=scratch)
            try:
                caso(sub)
            except Exception as exc:  # um caso que quebra conta como reprovado, nunca como pulado
                check(f"{caso.__name__}: excecao", False, repr(exc))
    finally:
        shutil.rmtree(scratch, ignore_errors=True)
    falhas = [name for name, ok in RESULTS if not ok]
    print(f"selftest: {len(RESULTS)} verificacoes, {len(RESULTS) - len(falhas)} OK, {len(falhas)} falharam")
    if not RESULTS:
        print("selftest: FALHOU - zero verificacoes (GL-40 do projeto)", file=sys.stderr)
        return 1
    return 1 if falhas else 0


# Set to True only by _selftest_entry_guard_control(), once its cases pass, as the first
# statement of the selftest entry. _check_selftest_ran() reads it after main() returns.
_SELFTEST_RAN = False

# The __main__ block as it must stand in this file; the control compares its ast.dump with the real one.
_MAIN_BLOCK_SOURCE = '''\
if __name__ == "__main__":
    # Forma `--selftest` exigida pelo gate de blob (tests/tools/blob_selftests.py): roda sobre o indice.
    try:
        if sys.argv[1:] != ["--selftest"]:
            print("uso: seletor_selftest.py --selftest", file=sys.stderr)
            sys.exit(2)
        sys.exit(main())
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
'''

_GUARD_MESSAGE = ("seletor_selftest.py: FALHOU: --selftest não rodou o selftest (o main não o despachou, "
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
    entries = [node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == "main"]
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
        ("não rodou", ["seletor_selftest.py", "--selftest"], False, 1, _GUARD_MESSAGE + "\n"),
        ("rodou", ["seletor_selftest.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["seletor_selftest.py"], False, None, ""),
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
        print(f"seletor_selftest.py --selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    globals()["_SELFTEST_RAN"] = True
    print(f"seletor_selftest.py --selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e a fiação do __main__)")



if __name__ == "__main__":
    # Forma `--selftest` exigida pelo gate de blob (tests/tools/blob_selftests.py): roda sobre o indice.
    try:
        if sys.argv[1:] != ["--selftest"]:
            print("uso: seletor_selftest.py --selftest", file=sys.stderr)
            sys.exit(2)
        sys.exit(main())
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
