#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# test_name_inventory.py - CLAIM-CITATIONS sub-fatia E1
# (docs/plano-w7c.md sec. 3.E, decisoes D14/D15; docs/plano-w7c-adendo-
# revalidacao.md sec. 3.E). Fundacao de DOCS-COUNT-VOCAB (D2, "gramatica
# de citacao") e do proprio portao de citacao (E3, fora desta ordem):
# devolve o inventario FECHADO de nomes de teste que uma citacao "Proved
# by: <nome>" pode legitimamente citar neste projeto.
#
# TRES FONTES, NENHUMA REIMPLEMENTADA (GODS_LAWS.md L-33/L-17 - "um
# portao que mantem a propria lista curada so' muda o defeito de
# lugar" - a mesma razao de check_win32_test_link.py's own header):
#
#   1. add_test(NAME ...) e glintfx_add_test(nome) de tests/CMakeLists.
#      txt - reusa extract_add_test_blocks() de check_selftest_orphan.
#      py (E1b: agora ciente de comentario via cmake_lexer.strip_
#      comments - um nome que so' existe dentro de um comentario de
#      bloco #[[ ]] NAO entra no inventario).
#   2. Fixturas do container (tests/container/Containerfile) - reusa
#      parse_containerfile_fixtures() de check_container_fixture_
#      inventory.py.
#   3. Casos GLINTFX_TEST(nome) do harness proprio (GODS_LAWS.md GL-07:
#      sem Catch2/GoogleTest) - varredura textual de todo *.cpp
#      rastreado, linha que comeca (depois de strip) por
#      "GLINTFX_TEST(nome)".
#
# GODS_LAWS.md GL-40 (piso de varredura nao-vazia): inventario vazio
# reprova - e' sinal de leitor quebrado, nunca "nenhum teste existe".
#
# Usage:
#   test_name_inventory.py --check <repo-root>
#   test_name_inventory.py --selftest

import contextlib
import io
import os
import re
import subprocess
import sys
import tempfile

import check_container_fixture_inventory
import check_selftest_orphan
import cmake_lexer

SCRIPT_NAME = "test_name_inventory.py"

_NAME_KEYWORD_RE = re.compile(r"\bNAME\s+(\S+)")
_BARE_IDENTIFIER_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
_ADD_TEST_EXECUTABLE_RE = re.compile(r"\bglintfx_add_test_executable\(\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)")
_GLINTFX_TEST_LINE_RE = re.compile(r"^GLINTFX_TEST\(\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)")
_COMMAND_RE = re.compile(r"([A-Za-z_][A-Za-z0-9_]*)\s*\(")
_TOKEN_RE = re.compile(r'"[^"]*"|\S+')
_VAR_RE = re.compile(r"\$\{([A-Za-z_][A-Za-z0-9_]*)\}")
_MATH_EXPR_ARGS_RE = re.compile(r'\s*EXPR\s+([A-Za-z_][A-Za-z0-9_]*)\s+"(.*)"\s*$', re.S)
_INT_EXPR_RE = re.compile(r"\s*(\d+)\s*(?:([-+])\s*(\d+))?\s*$")


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


def read_text_lenient(path):
    try:
        with open(path, "r", encoding="utf-8", errors="surrogateescape") as handle:
            return handle.read()
    except OSError:
        return None


def split_directory_links(root, relpaths):
    """GATE-SYMLINK-ENUMERATION: devolve (relpaths sem os vinculos simbolicos para DIRETORIO, quantos
    foram tirados). Um vinculo para diretorio nao e arquivo: nao e aberto, e a contagem o declara."""
    dir_links = {
        p for p in relpaths
        if os.path.islink(os.path.join(root, p)) and os.path.isdir(os.path.join(root, p))
    }
    return [p for p in relpaths if p not in dir_links], len(dir_links)


# --- fonte 1: tests/CMakeLists.txt (add_test(NAME ...) / glintfx_add_test(nome)) --


def names_from_cmake_add_test(cmake_text):
    """Reusa extract_add_test_blocks() (check_selftest_orphan.py) -
    ela ja' extrai o conteudo balanceado de cada chamada "add_test(",
    e "glintfx_add_test(" casa a MESMA busca porque "add_test(" e'
    substring literal de "glintfx_add_test(" (o bloco extraido comeca
    logo apos o "add_test(" interno, e' so' o nome nu). Duas formas de
    bloco:
      - "NAME <nome> COMMAND ..." (add_test explicito deste projeto -
        confirmado por leitura: todo add_test() daqui usa a forma com
        palavra-chave, nenhum usa a forma posicional antiga do CMake);
      - um identificador nu sozinho (glintfx_add_test(nome))."""
    names = set()
    for block_text in check_selftest_orphan.extract_add_test_blocks(cmake_text):
        stripped = block_text.strip()
        if not stripped:
            continue
        match = _NAME_KEYWORD_RE.search(stripped)
        if match:
            names.add(match.group(1).strip('"'))
        elif _BARE_IDENTIFIER_RE.match(stripped):
            names.add(stripped)
    return names


# --- fonte 1b: glintfx_add_test_executable(nome) de tests/CMakeLists.txt ---


def names_from_glintfx_add_test_executable(cmake_text):
    """O executavel de um caso de teste (cmake/GlintfxTest.cmake:140: "the
    executable of a test case, without its ctest entry"). Um caso cujas
    entradas de ctest sao geradas por laco (png_hostile_sweep_test, shards)
    so' aparece aqui pelo nome, nunca no add_test(NAME ...). Lido sobre o
    texto SEM comentario (cmake_lexer, E0), para um nome dentro de comentario
    nao entrar no inventario."""
    code = cmake_lexer.strip_comments(cmake_text)
    return set(_ADD_TEST_EXECUTABLE_RE.findall(code))


# --- fonte 3: GLINTFX_TEST(nome) em *.cpp -------------------------------


def names_from_glintfx_test_macro(cpp_text):
    """O regex e' ANCORADO (^GLINTFX_TEST\\() de proposito: uma linha
    de comentario sempre comeca por "//" ou "*" (dentro de um bloco
    /* */), entao ela nunca casa a ancora sozinha - uma mencao em
    prosa tipo "// GLINTFX_TEST(x) foi removido" fica de fora por
    construcao, sem precisar de um filtro de comentario separado (que
    seria codigo morto, nunca exercitado por mutante nenhum). O QUE
    ISTO NAO VE (GODS_LAWS.md L-40): uma linha DENTRO de um bloco
    /* ... */ que, apos strip(), comece literalmente por
    "GLINTFX_TEST(" sem nenhum "*"/"//" na frente - nenhum arquivo
    real deste repositorio faz isso hoje (GLINTFX_TEST so' aparece
    como macro de verdade, no estilo de invocacao do proprio
    test_registry.hpp)."""
    names = set()
    for raw_line in cpp_text.splitlines():
        match = _GLINTFX_TEST_LINE_RE.match(raw_line.strip())
        if match:
            names.add(match.group(1))
    return names


# --- montagem do inventario (funcao pura sobre texto ja' lido - o mesmo
# caminho de codigo roda em real_main e em --selftest) -----------------


def build_inventory_from_texts(cmake_text, containerfile_text, cpp_texts):
    """cpp_texts: dict[relpath] -> texto (ou None, ignorado)."""
    names = set()
    expanded, _holes = expand_cmake_registrations(cmake_text)
    names |= names_from_cmake_add_test(expanded)
    names |= names_from_glintfx_add_test_executable(expanded)
    if containerfile_text is not None:
        names |= check_container_fixture_inventory.parse_containerfile_fixtures(containerfile_text)
    for text in cpp_texts.values():
        if text is not None:
            names |= names_from_glintfx_test_macro(text)
    return names


# --- modo real -------------------------------------------------------


def real_main(args):
    if len(args) != 1:
        fail("usage: test_name_inventory.py --check <repo-root-directory>")
    root = args[0]

    cmake_path = os.path.join(root, "tests", "CMakeLists.txt")
    cmake_text = read_text_lenient(cmake_path)
    if cmake_text is None:
        fail(f"nao foi possivel ler '{cmake_path}' - o registro de ctest deste projeto")

    containerfile_path = os.path.join(root, "tests", "container", "Containerfile")
    containerfile_text = read_text_lenient(containerfile_path)
    if containerfile_text is None:
        fail(f"nao foi possivel ler '{containerfile_path}'")

    cpp_paths, ok = check_selftest_orphan.scanned_paths(root)
    if not ok:
        fail(f"'git ls-files' falhou em '{root}' (nao e repositorio git, ou git indisponivel)")
    cpp_paths = [p for p in cpp_paths if p.endswith(".cpp")]
    # GATE-SYMLINK-ENUMERATION: a link to a DIRECTORY is not a source file; it is counted and declared,
    # never opened (a silent skip there was the defect). A link to a file stays in the scan.
    cpp_paths, dir_link_count = split_directory_links(root, cpp_paths)
    if dir_link_count:
        print(f"{SCRIPT_NAME}: {dir_link_count} vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)")
    if not cpp_paths:
        fail("varredura vazia: 0 arquivo(s) .cpp rastreado(s) - GODS_LAWS.md GL-40")
    cpp_texts = {p: read_text_lenient(os.path.join(root, p)) for p in cpp_paths}

    _expanded, holes = expand_cmake_registrations(cmake_text)
    if holes:
        fail(
            f"{len(holes)} buraco(s) declarado(s) na expansao dos registros de teste "
            f"(GODS_LAWS.md GL-40): " + " | ".join(holes)
        )

    names = build_inventory_from_texts(cmake_text, containerfile_text, cpp_texts)

    print(
        f"{SCRIPT_NAME}: {len(cpp_paths)} arquivo(s) .cpp varrido(s), "
        f"{len(names)} nome(s) de teste no inventario (tests/CMakeLists.txt + "
        f"tests/container/Containerfile + GLINTFX_TEST)"
    )

    if not names:
        fail(
            "varredura vazia: inventario de nomes de teste ficou vazio - GODS_LAWS.md "
            "GL-40, isto e sinal de leitor quebrado, nunca 'nenhum teste existe'"
        )

    return names


# --- controles do --selftest -------------------------------------------


_FIXTURE_CMAKE_TEXT = (
    "add_test(\n"
    "    NAME real_registrado_test\n"
    "    COMMAND real_tool --check\n"
    ")\n"
    "glintfx_add_test(bare_name_test)\n"
    "\n"
    "if(WIN32)\n"
    "add_test(\n"
    "    NAME win32_only_test\n"
    "    COMMAND win32_tool\n"
    ")\n"
    "endif()\n"
    "\n"
    "#[[\n"
    "add_test(\n"
    "    NAME fantasma_test\n"
    "    COMMAND nunca_existiu\n"
    ")\n"
    "]]\n"
)


def _selftest_inventoried_names_from_cmake():
    names = names_from_cmake_add_test(_FIXTURE_CMAKE_TEXT)
    if "nome_inventado_test" in names:
        print(f"selftest: CMAKE-NAMES FALHOU (nome que nunca existiu apareceu): {names}", file=sys.stderr)
        return False
    if "real_registrado_test" not in names or "bare_name_test" not in names:
        print(f"selftest: CMAKE-NAMES FALHOU (nomes reais nao apareceram): {names}", file=sys.stderr)
        return False
    if "win32_only_test" not in names:
        print(f"selftest: CMAKE-NAMES FALHOU (nome so' dentro de if(WIN32) deveria aparecer): {names}", file=sys.stderr)
        return False
    print(f"selftest: CMAKE-NAMES OK (nomes reais e de if(WIN32) presentes, nome inventado ausente): {sorted(names)}")
    return True


# VERMELHO da tabela E1: "registro dentro de #[[ ]] NAO entra no
# inventario" - exercita a consequencia direta da E1b (extract_add_
# test_blocks agora ciente de comentario via cmake_lexer).
# Guarda _BARE_IDENTIFIER_RE: um bloco sem a palavra-chave NAME so'
# vira nome quando e' um identificador NU sozinho (a forma real de
# glintfx_add_test(nome)) - nunca a forma posicional antiga do CMake
# (add_test(<nome> <comando> [<arg>...]), que nenhum add_test() deste
# projeto usa hoje, confirmado por leitura). Sem esta guarda, um bloco
# malformado ou uma forma futura sem NAME viraria um "nome de teste"
# com espaco dentro - lixo, nunca um nome real.
def _selftest_malformed_block_without_name_keyword_ignored():
    cmake_text = (
        "add_test(alvo_posicional comando_qualquer arg_extra)\n"
        "add_test(\n"
        "    NAME real_selftest\n"
        "    COMMAND real_tool\n"
        ")\n"
    )
    names = names_from_cmake_add_test(cmake_text)
    if "real_selftest" not in names:
        print(f"selftest: BLOCO-MALFORMADO FALHOU (nome real com NAME sumiu): {names}", file=sys.stderr)
        return False
    for name in names:
        if " " in name:
            print(f"selftest: BLOCO-MALFORMADO FALHOU (bloco sem NAME virou 'nome' com espaco): {names}", file=sys.stderr)
            return False
    print(f"selftest: BLOCO-MALFORMADO OK (forma posicional sem NAME nunca vira nome de teste): {sorted(names)}")
    return True


def _selftest_bracket_commented_registration_excluded():
    names = names_from_cmake_add_test(_FIXTURE_CMAKE_TEXT)
    if "fantasma_test" in names:
        print(f"selftest: COMENTARIO-DE-BLOCO FALHOU (registro dentro de #[[ ]] entrou no inventario): {names}", file=sys.stderr)
        return False
    print("selftest: COMENTARIO-DE-BLOCO OK (add_test dentro de #[[ ]] nunca entra no inventario)")
    return True


def _selftest_container_fixture_names_included():
    containerfile_text = (
        "FROM builder AS build\n"
        "COPY --from=build /out/some_fixture /usr/local/bin/some_fixture\n"
        "COPY run_compositor.sh /usr/local/bin/run_compositor.sh\n"
    )
    names = build_inventory_from_texts(_FIXTURE_CMAKE_TEXT, containerfile_text, {})
    if "some_fixture" not in names:
        print(f"selftest: CONTAINER-FIXTURES FALHOU (fixture do Containerfile nao apareceu): {names}", file=sys.stderr)
        return False
    if "run_compositor.sh" in names:
        print(f"selftest: CONTAINER-FIXTURES FALHOU (copia sem --from= nao e fixture, nao deveria aparecer): {names}", file=sys.stderr)
        return False
    print("selftest: CONTAINER-FIXTURES OK (fixture do Containerfile no inventario, infraestrutura sem --from= de fora)")
    return True


def _selftest_glintfx_test_macro_names_included():
    cpp_text = (
        "// comentario que menciona GLINTFX_TEST(nao_e_caso) em prosa\n"
        "GLINTFX_TEST(caso_real_um) {\n"
        "}\n"
        "GLINTFX_TEST(caso_real_dois) {\n"
        "}\n"
    )
    names = names_from_glintfx_test_macro(cpp_text)
    if "nao_e_caso" in names:
        print(f"selftest: GLINTFX-TEST-MACRO FALHOU (mencao em comentario virou caso): {names}", file=sys.stderr)
        return False
    if names != {"caso_real_um", "caso_real_dois"}:
        print(f"selftest: GLINTFX-TEST-MACRO FALHOU (casos reais nao batem): {names}", file=sys.stderr)
        return False
    print(f"selftest: GLINTFX-TEST-MACRO OK: {sorted(names)}")
    return True


# VERMELHO (piso de varredura vazia, GODS_LAWS.md GL-40): as tres fontes
# vazias tem que devolver inventario vazio - o piso em si (real_main
# reprovando) se prova por leitura do codigo, aqui prova-se que a
# funcao pura nao inventa nome do nada.
def _selftest_all_sources_empty_yields_empty_inventory():
    empty_cmake_text = "#[[\nnada aqui e' codigo\n]]\n"
    names = build_inventory_from_texts(empty_cmake_text, None, {})
    if names:
        print(f"selftest: TUDO-VAZIO FALHOU (deveria devolver conjunto vazio): {names}", file=sys.stderr)
        return False
    print("selftest: TUDO-VAZIO OK (sem add_test real, sem Containerfile, sem .cpp - inventario vazio)")
    return True


# MEDIDO, NUNCA SUPOSTO: roda o inventario de verdade contra o
# working tree real deste repositorio (mesmo caminho de codigo de
# real_main), provando que a fundacao nao esta vazia na arvore real -
# mesma convencao de check_selftest_orphan.py's own selftest_measured_
# false_positive_count_on_real_tree(). Pula, declarado e contado, se
# git nao funcionar neste ambiente.
def _selftest_measured_inventory_on_real_tree(repo_root=None):
    if repo_root is None:
        here = os.path.dirname(os.path.abspath(__file__))
        repo_root = os.path.abspath(os.path.join(here, "..", ".."))
    cmake_path = os.path.join(repo_root, "tests", "CMakeLists.txt")
    cmake_text = read_text_lenient(cmake_path)
    if cmake_text is None:
        print("selftest: MEDIDO-ARVORE-REAL PULADO (tests/CMakeLists.txt indisponivel aqui - declarado, nao calado)")
        return SELFTEST_SKIPPED
    containerfile_text = read_text_lenient(os.path.join(repo_root, "tests", "container", "Containerfile"))
    cpp_paths, ok = check_selftest_orphan.scanned_paths(repo_root)
    if not ok:
        print("selftest: MEDIDO-ARVORE-REAL PULADO (git ls-files indisponivel aqui - declarado, nao calado)")
        return SELFTEST_SKIPPED
    cpp_paths = [p for p in cpp_paths if p.endswith(".cpp")]
    cpp_paths, _dir_links = split_directory_links(repo_root, cpp_paths)
    cpp_texts = {p: read_text_lenient(os.path.join(repo_root, p)) for p in cpp_paths}
    _expanded, holes = expand_cmake_registrations(cmake_text)
    if holes:
        print(f"selftest: MEDIDO-ARVORE-REAL FALHOU (buracos declarados na expansao): {holes}", file=sys.stderr)
        return False
    names = build_inventory_from_texts(cmake_text, containerfile_text, cpp_texts)
    print(
        f"selftest: MEDIDO-ARVORE-REAL: {len(cpp_paths)} arquivo(s) .cpp, "
        f"{len(names)} nome(s) de teste no inventario real"
    )
    if not names:
        print("selftest: MEDIDO-ARVORE-REAL FALHOU (inventario vazio contra a arvore real)", file=sys.stderr)
        return False
    return True


# VERMELHO (PORTAO-CITACOES-CEGO-FOREACH, contorno pela D-WP1-0196; esta
# fatia): "glintfx_add_test_executable(<nome>)" declara o executavel de um
# caso de teste (cmake/GlintfxTest.cmake:140), e o inventario nao o lia. O
# png_hostile_sweep_test so' existe por esta forma (os shards sao gerados por
# laco), e a citacao dele caia como inexistente.
def _selftest_add_test_executable_name_inventoried():
    cmake_text = "glintfx_add_test_executable(png_hostile_sweep_test)\n"
    names = build_inventory_from_texts(cmake_text, None, {})
    if "png_hostile_sweep_test" not in names:
        print(f"selftest: EXECUTAVEL-DE-CASO FALHOU (nome de glintfx_add_test_executable fora do inventario): {sorted(names)}", file=sys.stderr)
        return False
    print("selftest: EXECUTAVEL-DE-CASO OK (glintfx_add_test_executable(<nome>) entra no inventario)")
    return True


def _selftest_add_test_executable_in_comment_not_inventoried():
    cmake_text = "# glintfx_add_test_executable(comentado_test)\n"
    names = build_inventory_from_texts(cmake_text, None, {})
    if "comentado_test" in names:
        print(f"selftest: EXECUTAVEL-COMENTADO FALHOU (nome dentro de comentario entrou no inventario): {sorted(names)}", file=sys.stderr)
        return False
    print("selftest: EXECUTAVEL-COMENTADO OK (nome de glintfx_add_test_executable dentro de comentario fica de fora)")
    return True


# VERMELHO (PORTAO-CITACOES-CEGO-FOREACH, D-WP1-0196; esta fatia): um foreach
# que registra testes por laco (glintfx_add_test(${item}) e add_test(NAME x_${i}))
# so' deixava nomes com "${" no inventario; os nomes de verdade sumiam. Aqui o
# controle e' um foreach de 3 itens literais e um RANGE, e cada nome tem de
# entrar no inventario, sem "$".
FOREACH_FIXTURE_CMAKE_TEXT = (
    "set(lote_shards 2)\n"
    "math(EXPR lote_last \"${lote_shards} - 1\")\n"
    "foreach(lote_item IN ITEMS registrado_a_test registrado_b_test registrado_c_test)\n"
    "    glintfx_add_test(${lote_item})\n"
    "endforeach()\n"
    "foreach(lote_shard RANGE ${lote_last})\n"
    "    add_test(NAME lote_shard_${lote_shard}_test\n"
    "             COMMAND lote_tool --shard=${lote_shard})\n"
    "endforeach()\n"
)


def _selftest_foreach_registered_names_inventoried():
    names = build_inventory_from_texts(FOREACH_FIXTURE_CMAKE_TEXT, None, {})
    expected = {
        "registrado_a_test",
        "registrado_b_test",
        "registrado_c_test",
        "lote_shard_0_test",
        "lote_shard_1_test",
    }
    if not expected <= names or any("$" in name for name in names):
        print(f"selftest: FOREACH-INVENTARIO FALHOU (nomes de foreach fora do inventario, ou com '$'): {sorted(names)}", file=sys.stderr)
        return False
    print(f"selftest: FOREACH-INVENTARIO OK (3 itens literais e 2 de RANGE entram no inventario): {sorted(names)}")
    return True


# VERMELHO (GL-40, ausencia declarada e contada): foreach cuja lista nao se
# expande (IN LISTS de variavel que nunca recebeu set) tem de virar buraco
# declarado, nunca pulo calado.
_FOREACH_UNEXPANDABLE_CMAKE_TEXT = (
    "foreach(lote_solto IN LISTS lista_nunca_definida)\n"
    "    glintfx_add_test(${lote_solto})\n"
    "endforeach()\n"
)


# --- expansao dos lacos de registro (PORTAO-CITACOES-CEGO-FOREACH, D-WP1-0196)
#
# Um foreach que registra teste (glintfx_add_test(${item}) ou add_test(NAME
# x_${i})) so' vira nomes depois de desenrolado. A expansao e' textual e roda
# antes do extrator acima: cada foreach cujo corpo contem "add_test" e' trocado
# pelo corpo repetido, com a variavel do laco substituida por cada item. As
# listas que ela aceita: IN ITEMS (literal), IN LISTS (variavel de set()) e
# RANGE de um inteiro (variavel de set() ou math(EXPR ... "${x} - 1")), tudo
# lido em ordem de texto, como o CMake le. Foreach sem registro passa intacto.
# Forma que nao se expande, e nome que ainda tem "${" depois do desenrolar,
# viram BURACO DECLARADO e reprovam (GODS_LAWS.md GL-40: ausencia declarada E
# contada, nunca pulo calado). Escopo de funcao e set(... PARENT_SCOPE) nao
# sao modelados: foreach dentro de function() nao existe neste arquivo.


def _commands(code):
    """Comandos de primeiro nivel do texto (nome, argumentos, inicio, fim).
    Os argumentos nunca sao varridos por outro comando; o corpo de um
    foreach e' o texto entre ele e o endforeach correspondente."""
    out = []
    pos = 0
    n = len(code)
    while True:
        match = _COMMAND_RE.search(code, pos)
        if match is None:
            return out
        depth = 1
        k = match.end()
        quoted = False
        while k < n and depth:
            char = code[k]
            if quoted:
                quoted = char != '"'
            elif char == '"':
                quoted = True
            elif char == "(":
                depth += 1
            elif char == ")":
                depth -= 1
            k += 1
        if depth:
            fail("comando CMake sem ')' de fechamento - arquivo de registro malformado (GL-40)")
        out.append((match.group(1).lower(), code[match.end() : k - 1], match.start(), k))
        pos = k


def _tokens(text):
    return [t[1:-1] if len(t) >= 2 and t[0] == '"' and t[-1] == '"' else t for t in _TOKEN_RE.findall(text)]


def _subst_single(text, table):
    """Troca cada ${x} por seu unico valor; None se sobrar variavel sem valor
    unico (desconhecida, vazia ou lista de varios valores)."""

    def replace(match):
        values = table.get(match.group(1))
        if values is not None and len(values) == 1:
            return values[0]
        return match.group(0)

    out = _VAR_RE.sub(replace, text)
    return None if "${" in out else out


def _resolve_tokens(tokens, table):
    """Lista de valores dos argumentos, com ${x} expandido (lista inteira
    quando o argumento e' so' ${x}); None se algum valor ficou sem resolver."""
    out = []
    for token in tokens:
        if "${" not in token:
            out.append(token)
            continue
        whole = _VAR_RE.fullmatch(token)
        if whole is not None:
            values = table.get(whole.group(1))
            if values is None:
                return None
            out.extend(values)
            continue
        single = _subst_single(token, table)
        if single is None:
            return None
        out.append(single)
    return out


def _apply_set(table, args):
    tokens = _tokens(args)
    if not tokens:
        return
    values = tokens[1:]
    for keyword in ("CACHE", "PARENT_SCOPE"):
        if keyword in values:
            values = values[: values.index(keyword)]
    table[tokens[0]] = _resolve_tokens(values, table)


def _apply_math(table, args):
    match = _MATH_EXPR_ARGS_RE.match(args)
    if match is None:
        return
    expression = _subst_single(match.group(2), table)
    value = None
    if expression is not None:
        parts = _INT_EXPR_RE.match(expression)
        if parts is not None:
            total = int(parts.group(1))
            if parts.group(2) is not None:
                total += int(parts.group(3)) if parts.group(2) == "+" else -int(parts.group(3))
            value = [str(total)]
    table[match.group(1)] = value


def _foreach_spec(args, table):
    """(variavel, valores) do foreach; valores None quando a lista nao se expande."""
    tokens = _tokens(args)
    if not tokens:
        return "", None
    var, rest = tokens[0], tokens[1:]
    if rest[:2] == ["IN", "ITEMS"]:
        return var, _resolve_tokens(rest[2:], table)
    if rest[:2] == ["IN", "LISTS"]:
        return var, table.get(rest[2]) if len(rest) == 3 else None
    if rest[:1] == ["RANGE"]:
        if len(rest) != 2:
            return var, None
        last = _resolve_tokens([rest[1]], table)
        if last is None or len(last) != 1 or not last[0].isdigit():
            return var, None
        return var, [str(index) for index in range(int(last[0]) + 1)]
    return var, _resolve_tokens(rest, table)


def _matching_endforeach(commands, start):
    depth = 0
    for index in range(start, len(commands)):
        name = commands[index][0]
        if name == "foreach":
            depth += 1
        elif name == "endforeach":
            depth -= 1
            if depth == 0:
                return index
    return None


def _unroll(code, table):
    """Texto com os foreach de registro desenrolados, e a lista de buracos."""
    commands = _commands(code)
    holes = []
    pieces = []
    cursor = 0
    index = 0
    while index < len(commands):
        name, args, start, _end = commands[index]
        if name == "set":
            _apply_set(table, args)
        elif name == "math":
            _apply_math(table, args)
        elif name == "foreach":
            close = _matching_endforeach(commands, index)
            if close is None:
                holes.append("foreach sem endforeach()")
                index += 1
                continue
            body = code[_end : commands[close][2]]
            if "add_test" in body:
                var, values = _foreach_spec(args, table)
                if values is None:
                    holes.append(f"foreach({var}) com lista que nao se expande: {' '.join(args.split())[:90]}")
                else:
                    pieces.append(code[cursor:start])
                    for value in values:
                        text, inner_holes = _unroll(body.replace("${%s}" % var, value), dict(table))
                        pieces.append(text)
                        holes.extend(inner_holes)
                    cursor = commands[close][3]
            index = close + 1
            continue
        index += 1
    pieces.append(code[cursor:])
    return "".join(pieces), holes


def _registration_holes(text):
    """Registro que ainda nao tem nome literal depois do desenrolar."""
    holes = []
    for name, args, _start, _end in _commands(text):
        if name == "add_test":
            tokens = _tokens(args)
            if len(tokens) < 2 or tokens[0] != "NAME":
                holes.append(f"add_test sem NAME: {' '.join(args.split())[:90]}")
            elif not _BARE_IDENTIFIER_RE.match(tokens[1]):
                holes.append(f"add_test com nome nao literal: {tokens[1]}")
        elif name in ("glintfx_add_test", "glintfx_add_test_executable"):
            tokens = _tokens(args)
            if not tokens or not _BARE_IDENTIFIER_RE.match(tokens[0]):
                holes.append(f"{name} com nome nao literal: {' '.join(args.split())[:90]}")
    return holes


def expand_cmake_registrations(cmake_text):
    """(texto desenrolado, buracos declarados). Os buracos reprovam no portao."""
    code = cmake_lexer.strip_comments(cmake_text)
    text, holes = _unroll(code, {})
    holes.extend(_registration_holes(text))
    return text, holes


def _selftest_unexpandable_foreach_declared_as_hole():
    _, holes = expand_cmake_registrations(_FOREACH_UNEXPANDABLE_CMAKE_TEXT)
    if not holes:
        print("selftest: FOREACH-BURACO FALHOU (foreach nao expandido saiu sem buraco declarado)", file=sys.stderr)
        return False
    print(f"selftest: FOREACH-BURACO OK (foreach nao expandido vira buraco declarado): {holes}")
    return True


# SELFTEST-PULO-ENGOLE-VERDE (GL-40): um controle que nao pode rodar aqui devolve
# SELFTEST_SKIPPED, nunca True. O relatorio do --selftest nomeia o pulado como PULADO
# e nao o conta como OK.
SELFTEST_SKIPPED = object()


def _selftest_pulo_sem_git_declared():
    # SELFTEST-PULO-ENGOLE-VERDE: sem binario git no PATH, o controle medido na
    # arvore real tem de se declarar PULADO (o sentinela), nunca devolver True.
    with tempfile.TemporaryDirectory() as empty_path:
        saved_path = os.environ.get("PATH")
        os.environ["PATH"] = empty_path
        captured = io.StringIO()
        try:
            with contextlib.redirect_stdout(captured):
                result = _selftest_measured_inventory_on_real_tree()
        finally:
            if saved_path is None:
                os.environ.pop("PATH", None)
            else:
                os.environ["PATH"] = saved_path
    ok = result is SELFTEST_SKIPPED and "pulado" in captured.getvalue().lower()
    print(f"{SCRIPT_NAME} --selftest: PULO-SEM-GIT {'OK' if ok else 'FALHOU'}: sem git no PATH, o controle medido se declara PULADO (nao conta como OK)")
    return ok


def _selftest_pulo_sem_cmake_declared():
    # SELFTEST-PULO-ENGOLE-VERDE: raiz sem tests/CMakeLists.txt faz o controle medido
    # se declarar PULADO (sitio "indisponivel"), nunca devolver True.
    with tempfile.TemporaryDirectory() as tmp:
        captured = io.StringIO()
        with contextlib.redirect_stdout(captured):
            result = _selftest_measured_inventory_on_real_tree(tmp)
    text = captured.getvalue()
    ok = result is SELFTEST_SKIPPED and "tests/CMakeLists.txt indisponivel" in text and "pulado" in text.lower()
    print(f"{SCRIPT_NAME} --selftest: PULO-SEM-CMAKE {'OK' if ok else 'FALHOU'}: sem tests/CMakeLists.txt, o controle medido se declara PULADO (nao conta como OK)")
    return ok


def _selftest_relatorio_pulo():
    # SELFTEST-PULO-ENGOLE-VERDE (GL-40): a regra do relatorio e' ela mesma um controle.
    def exit_of(table):
        captured = io.StringIO()
        try:
            with contextlib.redirect_stdout(captured), contextlib.redirect_stderr(captured):
                _selftest_report_and_exit(table)
        except SystemExit as exit_request:
            return exit_request.code, captured.getvalue()
        return None, captured.getvalue()

    mixed_code, mixed_text = exit_of([("passa", True), ("pulado-x", SELFTEST_SKIPPED)])
    all_code, _ = exit_of([("pulado-a", SELFTEST_SKIPPED)])
    plain_code, plain_text = exit_of([("a", True), ("b", True)])
    # SELFTEST-PULO-ENGOLE-VERDE: um controle False reprova (rc != 0 e != 77) e nomeia
    # o falho como FALHOU; falha vence pulo (rc != 0 mesmo com um PULADO na lista).
    falha_code, falha_text = exit_of([("ok", True), ("quebrado", False)])
    misto_code, misto_text = exit_of([("falha", False), ("pulado", SELFTEST_SKIPPED)])
    # SELFTEST-PULO-ENGOLE-VERDE: a truthy value that is not True (1) must also reprovar.
    truthy_code, truthy_text = exit_of([("truthy", 1)])
    ok = (
        mixed_code is None
        and "PULADO" in mixed_text
        and "pulado-x" in mixed_text
        and "os 2 controles OK" not in mixed_text
        and all_code == 77
        and plain_code is None
        and "os 2 controles OK" in plain_text
        and falha_code not in (None, 0, 77)
        and "FALHOU" in falha_text
        and "quebrado" in falha_text
        and misto_code not in (None, 0, 77)
        and "falha" in misto_text
        and truthy_code not in (None, 0, 77)
        and "FALHOU" in truthy_text
        and "truthy" in truthy_text
    )
    print(f"{SCRIPT_NAME} --selftest: RELATORIO-PULO {'OK' if ok else 'FALHOU'}: pulado nomeado, nao contado como OK; so-pulado sai 77")
    return ok


def _selftest_report_and_exit(named_results):
    # SELFTEST-PULO-ENGOLE-VERDE (GL-40): um controle pulado nao e OK. Sem pulo, a
    # linha "os N controles OK" fica como estava; com pulo, nomeia cada PULADO e
    # sai 0 se algum controle rodou e passou; sai 77 so se NENHUM rodou.
    failed = [name for name, ok in named_results if ok is not SELFTEST_SKIPPED and not ok]
    skipped = [name for name, ok in named_results if ok is SELFTEST_SKIPPED]
    total = len(named_results)
    ran = total - len(skipped)
    # SELFTEST-PULO-ENGOLE-VERDE: reprovar nao depende so da lista 'failed'; qualquer
    # valor que nao seja True nem PULADO reprova e nomeia o controle.
    reprovados = [name for name, ok in named_results if ok is not True and ok is not SELFTEST_SKIPPED]
    if failed or reprovados or not named_results:
        print(f"{SCRIPT_NAME} --selftest: FALHOU: {', '.join(reprovados) or 'lista de controles vazia'}", file=sys.stderr)
        sys.exit(1)
    if not skipped:
        print(f"{SCRIPT_NAME} --selftest: os {ran} controles OK")
        return
    print(
        f"{SCRIPT_NAME} --selftest: {ran} de {total} controles rodaram e passaram; "
        f"{len(skipped)} PULADO(S), nao rodaram aqui e nao sao OK: {', '.join(skipped)}"
    )
    if ran == 0:
        print(f"{SCRIPT_NAME} --selftest: nenhum controle rodou (todos PULADOS)", file=sys.stderr)
        sys.exit(77)


# GATE-SYMLINK-ENUMERATION (GL-40): um vinculo simbolico para DIRETORIO com nome .cpp nao e arquivo de
# codigo. O --check conta o vinculo e declara a linha "N vinculo(s) simbolico(s) para diretorio fora da
# varredura (nao e arquivo)"; um vinculo para ARQUIVO .cpp continua lido pelo proprio link. Os controles
# rodam o --check de verdade (processo filho, o mesmo real_main) sobre um repositorio git temporario.
def _symlink_or_skip(target, link, is_dir):
    """Cria link -> target (alvo relativo ao diretorio do link; target_is_directory para diretorio).
    False quando a plataforma recusa vinculo simbolico (sem privilegio): o controle se declara PULADO."""
    rel = os.path.relpath(target, start=os.path.dirname(link))
    try:
        os.symlink(rel, link, target_is_directory=is_dir)
    except (OSError, NotImplementedError) as exc:
        print(f"selftest: controle de vinculo PULADO (sem privilegio para vinculo simbolico: {exc})")
        return False
    return True


def _symlink_inventory_repo(links):
    """Repositorio git temporario: tests/CMakeLists.txt com um add_test real, um .cpp com GLINTFX_TEST,
    um alvo .txt com GLINTFX_TEST (so' alcancavel pelo vinculo) e `links` (link -> (alvo, e_diretorio)).
    None se o SO recusa vinculo simbolico."""
    root = tempfile.mkdtemp(prefix="name-inventory-symlink-selftest-", dir=os.environ.get("TMPDIR") or None)
    files = {
        os.path.join("tests", "CMakeLists.txt"): "add_test(NAME alpha_test COMMAND true)\n",
        os.path.join("tests", "container", "Containerfile"): "",
        os.path.join("tests", "x.cpp"): "GLINTFX_TEST(beta_test)\n",
        os.path.join("tests", "alvo.txt"): "GLINTFX_TEST(gamma_test)\n",
        os.path.join("tests", "sub", "inner.txt"): "x\n",
    }
    for name, text in files.items():
        path = os.path.join(root, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(text)
    for link, (target, is_dir) in links.items():
        if not _symlink_or_skip(os.path.join(root, target), os.path.join(root, link), is_dir):
            return None
    subprocess.run(["git", "-C", root, "init", "-q"], check=True)
    subprocess.run(["git", "-C", root, "add", "-A"], check=True)
    return root


def _run_inventory_check(root):
    completed = subprocess.run(
        [sys.executable, os.path.abspath(__file__), "--check", root],
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        check=False,
    )
    return completed.returncode, completed.stdout + completed.stderr


def _selftest_symlink_dir_control():
    link = os.path.join("tests", "zz-dlink.cpp")
    root = _symlink_inventory_repo({link: (os.path.join("tests", "sub"), True)})
    if root is None:
        print("selftest: SYMLINK-DIR PULADO (sem privilegio para vinculo simbolico, declarado)")
        return SELFTEST_SKIPPED if os.name != "posix" else False
    rc, out = _run_inventory_check(root)
    ok = (
        rc == 0
        and f"{SCRIPT_NAME}: 1 arquivo(s) .cpp varrido(s)," in out
        and "1 vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)" in out
    )
    if not ok:
        print(f"selftest: SYMLINK-DIR FALHOU (vinculo para diretorio deve ser pulado e declarado): rc={rc}\n{out}", file=sys.stderr)
        return False
    print("selftest: SYMLINK-DIR OK (vinculo .cpp para diretorio fora da varredura, contado e declarado; aprovado)")
    return True


def _selftest_symlink_file_control():
    link = os.path.join("tests", "zz-flink.cpp")
    root = _symlink_inventory_repo({link: (os.path.join("tests", "alvo.txt"), False)})
    if root is None:
        print("selftest: SYMLINK-ARQUIVO PULADO (sem privilegio para vinculo simbolico, declarado)")
        return SELFTEST_SKIPPED if os.name != "posix" else False
    rc, out = _run_inventory_check(root)
    ok = (
        rc == 0
        and f"{SCRIPT_NAME}: 2 arquivo(s) .cpp varrido(s), 3 nome(s) de teste no inventario" in out
        and "vinculo(s) simbolico(s)" not in out
    )
    if not ok:
        print(f"selftest: SYMLINK-ARQUIVO FALHOU (vinculo para arquivo deve continuar lido: gamma_test entra pelo link): rc={rc}\n{out}", file=sys.stderr)
        return False
    print("selftest: SYMLINK-ARQUIVO OK (vinculo .cpp para arquivo continua lido: nome que so existe no alvo entra no inventario)")
    return True


def selftest_main():
    _selftest_entry_guard_control()
    controls = [
        ("inventoried_names_from_cmake", _selftest_inventoried_names_from_cmake()),
        ("malformed_block_without_name_keyword_ignored", _selftest_malformed_block_without_name_keyword_ignored()),
        ("bracket_commented_registration_excluded", _selftest_bracket_commented_registration_excluded()),
        ("container_fixture_names_included", _selftest_container_fixture_names_included()),
        ("glintfx_test_macro_names_included", _selftest_glintfx_test_macro_names_included()),
        ("all_sources_empty_yields_empty_inventory", _selftest_all_sources_empty_yields_empty_inventory()),
        ("add_test_executable_name_inventoried", _selftest_add_test_executable_name_inventoried()),
        ("add_test_executable_in_comment_not_inventoried", _selftest_add_test_executable_in_comment_not_inventoried()),
        ("measured_inventory_on_real_tree", _selftest_measured_inventory_on_real_tree()),
        ("foreach_registered_names_inventoried", _selftest_foreach_registered_names_inventoried()),
        ("unexpandable_foreach_declared_as_hole", _selftest_unexpandable_foreach_declared_as_hole()),
        ("pulo_sem_git_declared", _selftest_pulo_sem_git_declared()),
        ("pulo_sem_cmake_declared", _selftest_pulo_sem_cmake_declared()),
        ("relatorio_pulo", _selftest_relatorio_pulo()),
        ("symlink_dir_control", _selftest_symlink_dir_control()),
        ("symlink_file_control", _selftest_symlink_file_control()),
    ]
    _selftest_report_and_exit(controls)


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    elif args and args[0] == "--check":
        real_main(args[1:])
    else:
        fail("usage: test_name_inventory.py --check <repo-root-directory>  |  --selftest")


# Set to True by the entry-guard control below once every case it runs has passed;
# read by _check_selftest_ran() on the exit paths of the __main__ block.
_SELFTEST_RAN = False


def _check_selftest_ran(argv):
    """A --selftest that never reached selftest_main() (a dispatch removed, for
    example) must not exit 0: it fails with rc 1 and says why."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print("test_name_inventory.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)", file=sys.stderr)
        sys.exit(1)


def _count_guard_calls(statements):
    """Counts the live calls _check_selftest_ran(sys.argv) among statements. A
    branch under a constant False test is dead code and does not count."""
    import ast

    count = 0
    for node in statements:
        if isinstance(node, ast.If):
            if isinstance(node.test, ast.Constant) and not node.test.value:
                count += _count_guard_calls(node.orelse)
            else:
                count += _count_guard_calls(node.body) + _count_guard_calls(node.orelse)
        elif (
            isinstance(node, ast.Expr)
            and isinstance(node.value, ast.Call)
            and isinstance(node.value.func, ast.Name)
            and node.value.func.id == "_check_selftest_ran"
            and [ast.unparse(arg) for arg in node.value.args] == ["sys.argv"]
        ):
            count += 1
    return count


def _selftest_entry_guard_control():
    """In-process control of the guard: parses this file's own source with ast and
    proves that the __main__ block calls _check_selftest_ran(sys.argv) after its
    try/except SystemExit and in the SystemExit handler, which ends in a bare
    raise. Then runs the guard's cases with the sentinel set to False and True,
    restored in finally. Exits 1 naming the control on failure."""
    import ast
    import contextlib
    import io

    with open(__file__, encoding="utf-8") as handle:
        tree = ast.parse(handle.read(), __file__)
    main_block = next(
        (
            node.body
            for node in tree.body
            if isinstance(node, ast.If)
            and isinstance(node.test, ast.Compare)
            and ast.unparse(node.test) == "__name__ == '__main__'"
        ),
        None,
    )
    try_node = next((node for node in main_block or [] if isinstance(node, ast.Try)), None)
    handler = next(
        (
            item
            for item in (try_node.handlers if try_node else [])
            if isinstance(item.type, ast.Name) and item.type.id == "SystemExit"
        ),
        None,
    )
    problem = None
    if main_block is None or try_node is None or handler is None:
        problem = "o bloco __main__ não tem o try/except SystemExit"
    elif not any(isinstance(stmt, ast.Raise) and stmt.exc is None for stmt in handler.body):
        problem = "o except SystemExit não termina em raise"
    elif _count_guard_calls(handler.body) != 1:
        problem = "o except SystemExit não chama a guarda"
    elif _count_guard_calls(main_block[main_block.index(try_node) + 1:]) != 1:
        problem = "o ramo normal do __main__ não chama a guarda"
    if problem:
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({problem})", file=sys.stderr)
        sys.exit(1)

    cases = (
        ("não rodou", ["test_name_inventory.py", "--selftest"], False, 1,
         "test_name_inventory.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)\n"),
        ("rodou", ["test_name_inventory.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["test_name_inventory.py"], False, None, ""),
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
    if failure:
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    globals()["_SELFTEST_RAN"] = True
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos, bloco __main__ confere)")


if __name__ == "__main__":
    try:
        main()
    except SystemExit as exit_request:
        # A clean exit from main() must not skip the guard; a failed one keeps its own rc.
        if exit_request.code in (None, 0):
            _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
