#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_facade_export_boundary.py - GODS_LAWS.md L-36/GL-40 gate.
#
# CI run 34067447918 (commit ddd40b3): win32_facade_pin_test recompiled
# src/platform/window/display_facade.cpp/window_facade.cpp/src/core/
# err.cpp/err_code.cpp DIRECTLY, without linking glintfx::glintfx and
# without defining GLINTFX_LIBRARY_STATIC_DEFINE - the real cl.exe (not
# a Linux-configured cmake's __attribute__((visibility)) stand-in,
# tools/msvc-container/README.md) refuses to let the SAME translation
# unit both IMPORT (include/glintfx/platform/window/display.hpp's own
# GLINTFX_API declarations, __declspec(dllimport) with no DLL ever
# built here) and DEFINE a symbol: C4273 "inconsistent dll linkage",
# escalated to a hard error by /WX. Four Windows jobs fell.
#
# WHY NO LOCAL GATE CAUGHT THIS: win32_facade_pin_test is `if(WIN32)`-
# guarded (tests/CMakeLists.txt), so it never even EXISTS as a target
# on the machine that wrote it (Fedora, no MSVC). And on GCC/Clang the
# analogous mistake is invisible by construction - the Linux-flavored
# export.hpp's GLINTFX_API expands to `__attribute__((visibility
# ("default")))` on BOTH sides of the `#ifdef ..._EXPORTS` branch (see
# that generated header's own two identical branches), so there is no
# import/export ASYMMETRY for GCC to ever warn about. Only a REAL
# Windows configure (server) or a REAL cl.exe (tools/msvc-container/,
# which did not exist when win32_facade_pin_test was written) can ever
# observe this class of defect - this gate closes that gap WITHOUT
# needing either: it is a structural read of tests/CMakeLists.txt, not
# a compile.
#
# THE INVARIANT, computed mechanically (never a curated list of file
# names that rots, GODS_LAWS.md L-36's own "closed by FORM, not by
# list" precedent - see check_dep_zero.py's own header): a ".cpp under
# src/" is a BOUNDARY file iff it textually defines an out-of-line
# member (`Class::method(`) or free function named after some
# GLINTFX_API-decorated declaration under include/glintfx/. Any test
# target (tests/CMakeLists.txt) that lists a boundary file as a source,
# and neither links `glintfx::glintfx` nor defines
# `GLINTFX_LIBRARY_STATIC_DEFINE` anywhere in that SAME target's own
# block, reproves - the exact shape win32_facade_pin_test had.
#
# Usage:
#   check_facade_export_boundary.py <repo-root>
#   check_facade_export_boundary.py --selftest

import contextlib
import errno
import io
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

# O filho do RECUSA-TOTAL-VEREDITO roda com python -I, que tira o diretorio do script do sys.path:
# so' nesse caso o diretorio e' reposto, por caminho explicito (nunca por variavel de ambiente).
if sys.flags.isolated and "--recusa-total-filho" in sys.argv[1:2]:
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cmake_lexer

SCRIPT_NAME = "check_facade_export_boundary.py"

_API_DECL_RE = re.compile(
    r"GLINTFX_API\s*(?:static\s+)?(?:\[\[nodiscard\]\]\s*)?[\w:<>&*,\s]*?\b(\w+)\s*\("
)


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


_CLASS_OPEN_RE = re.compile(r"\b(?:class|struct)\s+(\w+)\b[^;{]*\{")


def _walk_tree(directory):
    """(arquivos sob directory, vinculos para diretorio sob directory), ordenados. os.walk nao segue
    vinculo para diretorio (followlinks=False): o vinculo e' contado, nunca aberto, qualquer que seja
    o nome dele, em qualquer versao do Python (GATE-SYMLINK-ENUMERATION)."""
    files, dir_links = [], []
    for dirpath, dirnames, filenames in os.walk(directory):
        for name in dirnames:
            full = os.path.join(dirpath, name)
            if os.path.islink(full):
                dir_links.append(Path(full))
        for name in filenames:
            files.append(Path(dirpath) / name)
    return sorted(files), sorted(dir_links)


def _directory_links(directory):
    """Vinculos simbolicos para DIRETORIO sob directory, qualquer que seja o nome."""
    return _walk_tree(directory)[1]


def _regular_paths(directory, suffix):
    """Os arquivos sob directory cujo nome termina em suffix (sem vinculo para diretorio, por construcao)."""
    return [p for p in _walk_tree(directory)[0] if p.name.endswith(suffix)]


def collect_api_symbol_names(include_dir):
    """Every GLINTFX_API-decorated declaration, as a (class_name, method_
    name) pair for a class member (class_name tracked via a simple brace-
    depth state machine - one class/struct open per header is the norm
    here, and this project's own headers never nest one GLINTFX_API type
    inside another), or (None, function_name) for a free function. A bare
    method NAME ALONE is not enough to grep a *.cpp for a plausible out-
    of-line definition: adapter classes with unrelated internal linkage
    share generic names (open/close/is_open/pump_events) with the public
    facades they back (measured false positives: display_adapter.cpp/
    window_state.cpp/seat_adapter.cpp all define an unrelated `open`/
    `close` of their own) - qualifying by class is what tells them apart."""
    pairs = set()
    for header in _regular_paths(include_dir, ".hpp"):
        text = header.read_text(encoding="utf-8", errors="replace")
        depth = 0
        current_class = None
        class_depth = None
        for line in text.splitlines():
            class_open = _CLASS_OPEN_RE.search(line)
            if class_open and current_class is None:
                current_class = class_open.group(1)
                class_depth = depth
            if "GLINTFX_API" in line:
                match = _API_DECL_RE.search(line)
                if match:
                    pairs.add((current_class, match.group(1)))
            depth += line.count("{") - line.count("}")
            if current_class is not None and depth <= class_depth:
                current_class = None
                class_depth = None
    return pairs


_DEFINITION_LOOKAHEAD = 500

# Characters that, found immediately before the matched name (skipping
# whitespace), mean this occurrence continues an EXPRESSION - a CALL,
# never a DEFINITION. A definition's own name is the first token of a
# statement: preceded by a return-type word, or by `;`/`}`/`{`/start-of-
# file - never by one of these.
_EXPRESSION_CONTINUATION_CHARS = set("=(,.&|+-*/!<>:")


def _is_definition_not_call(text, match_start, match_end):
    """Two independent signals, BOTH required (either alone produced a
    measured false positive - src/gfss/color_parse.cpp's own aggregate-
    initializer CALL to gltfx_rgba_from_srgb8(), `{.value = glintfx::
    gltfx_rgba_from_srgb8(encoded), .diagnostic = {}}` - the lookahead
    alone sees the LATER `{}` of `.diagnostic = {}` before the closing
    `;` and mistakes it for a definition body):
    1. LOOKAHEAD - a definition's parameter list is followed, once
       balanced, by `{` (possibly after `noexcept`/a multi-line list)
       with no `;` first; a call's closing `)` is followed by `;` or by
       an enclosing expression's own continuation well before any `{`.
    2. LOOKBEHIND - the character immediately before the matched name
        (skipping whitespace) must NOT be an expression-continuation
        character (see _EXPRESSION_CONTINUATION_CHARS) - a call is
        always the right-hand side of `=`, an argument after `(`/`,`, or
        similar; a definition's name is the first token of a statement."""
    window = text[match_end : match_end + _DEFINITION_LOOKAHEAD]
    brace_pos = window.find("{")
    semi_pos = window.find(";")
    if brace_pos == -1:
        return False
    if semi_pos != -1 and brace_pos >= semi_pos:
        return False

    before = text[:match_start].rstrip()
    if before and before[-1] in _EXPRESSION_CONTINUATION_CHARS:
        return False
    if before.endswith("return"):
        return False
    return True


def find_boundary_cpp_files(src_dir, api_pairs):
    """Every *.cpp under src_dir that contains an out-of-line DEFINITION
    (never a mere CALL - see _is_definition_not_call()) matching one of
    api_pairs: `ClassName::method(` for a class member, or a bare
    `function_name(` (GLINTFX_API free functions in this project are all
    distinctively `gltfx_*`-prefixed - see this file's own header
    comment) for a free function. Measured false positive this
    distinction fixes: src/gfss/color_parse.cpp merely CALLS
    gltfx_rgba_from_srgb8() - a bare-name match without it flagged that
    file as if it DEFINED the function."""
    boundary = set()
    for cpp in _regular_paths(src_dir, ".cpp"):
        text = cpp.read_text(encoding="utf-8", errors="replace")
        for class_name, method_name in api_pairs:
            if class_name is None:
                pattern = rf"(?<!::){re.escape(method_name)}\s*\("
            else:
                pattern = rf"\b{re.escape(class_name)}\s*::\s*{re.escape(method_name)}\s*\("
            found = False
            for match in re.finditer(pattern, text):
                if _is_definition_not_call(text, match.start(), match.end()):
                    found = True
                    break
            if found:
                # Sem .resolve(): cpp ja' esta sob src_dir (resolvido em check_facade_export_boundary); resolver um
                # vinculo para fora de src/ faria block_lists_source() estourar ValueError em relative_to().
                boundary.add(cpp)
                break
    return boundary


def strip_cmake_comments(text):
    """CLAIM-CITATIONS sub-fatia E1c (docs/plano-w7c-adendo-revalidacao.
    md sec. 3.E, decisao D-A8): delega a cmake_lexer.strip_comments()
    (E0) em vez do corte ingenuo (primeiro '#' de CADA linha) que este
    gate tinha antes. O corte antigo fechava a auto-isencao por prosa
    de UMA linha (ver o comentario original deste gate, preservado
    abaixo), mas tinha um ponto cego oposto e mais grave: um comentario
    de BLOCO (#[[ ... ]]) que se estende por VARIAS linhas nunca tem
    '#' de novo nas linhas seguintes a abertura - elas sobreviviam
    intactas ao corte por linha. Uma linha de PROSA dentro desse bloco
    que comece (apos indentacao) por "add_executable("/"glintfx_add_
    test(" virava um alvo FANTASMA para split_into_target_blocks()
    (a mesma regex, ancorada a inicio de linha, nao distingue prosa
    dentro de um comentario multi-linha de codigo real) - um "vermelho
    falso" contra um alvo que nunca existiu de verdade.

    A ORIGEM DO DEFEITO QUE ESTE GATE FECHA (preservado, ainda vale -
    o mesmo raciocinio que motivou block_is_exempt()/block_lists_
    source() lerem sempre texto sem comentario, nunca cmake_text bruto):
    um bloco que vaza para alem do proprio 'endif()' ate um comentario
    POSTERIOR (a propria narrativa deste arquivo, "Facade export-
    boundary gate", citando os dois tokens de isencao e cada nome de
    arquivo de fronteira por NOME, em prosa) se auto-isenta no momento
    em que a diretiva REAL (target_compile_definitions()/target_link_
    libraries()) e removida - cmake_lexer remove o comentario por
    inteiro tambem, entao essa prosa nunca chega a split_into_target_
    blocks() de qualquer forma."""
    return cmake_lexer.strip_comments(text)


def split_into_target_blocks(text):
    """Splits tests/CMakeLists.txt's text into (target_name, block_text)
    pairs, one per add_executable()/glintfx_add_test() call - a block
    runs from that call to the line right before the NEXT such call (or
    EOF). glintfx_add_test(name) targets always link glintfx::glintfx
    (cmake/GlintfxTest.cmake's own function body) and never appear as
    add_executable() blocks with source lists of their own, so they are
    never candidates for THIS gate - only recorded here so a later
    add_executable() block does not accidentally swallow their text."""
    starts = []
    for match in re.finditer(r"^\s*(?:add_executable|glintfx_add_test)\(\s*(\S+)", text, re.MULTILINE):
        starts.append((match.start(), match.group(1)))
    blocks = []
    for i, (pos, name) in enumerate(starts):
        end = starts[i + 1][0] if i + 1 < len(starts) else len(text)
        blocks.append((name, text[pos:end]))
    return blocks


def block_lists_source(block_text, cpp_path, src_dir, root=None):
    # Casa o caminho do vinculo (sob src/), o nome dele e, quando root (resolvido) e' dado, o caminho REAL
    # resolvido relativo a raiz. Vinculo para fora do repo nao tem caminho relativo: casa so' pelo nome,
    # e nunca estoura ValueError (PORTAO-LINK-CAMINHO-RELATIVO, reproduzido em repro_vinculo).
    rel = str(cpp_path.relative_to(Path(src_dir).parent))
    if _names_whole_component(block_text, rel) or _names_whole_component(block_text, cpp_path.name):
        return True
    if root is None:
        return False
    try:
        real_rel = cpp_path.resolve().relative_to(root).as_posix()
    except (ValueError, OSError):
        return False
    return _names_whole_component(block_text, real_rel)


def _names_whole_component(block_text, term):
    # ADENDO 2 (SUBSTRING-NAME): the term counts only as a whole path component, so 'utf8.cpp' does
    # not match inside 'utf16_to_utf8.cpp'. Before the term: start, space, quote, '/', ';' or '('.
    # After it: end, space, quote, ')' or ';'.
    pattern = r"(?<![^\s\"'/;(])" + re.escape(term) + r"(?![^\s\"');])"
    return re.search(pattern, block_text) is not None


def block_is_exempt(block_text):
    return "glintfx::glintfx" in block_text or "GLINTFX_LIBRARY_STATIC_DEFINE" in block_text


def check_facade_export_boundary(repo_root):
    # .resolve() ANTES de qualquer comparacao (CI run 34124767196, job
    # Windows: ValueError em relative_to() porque cpp_path chegava
    # resolvido - boundary.add(cpp.resolve()), abaixo - e src_dir nao,
    # e o TEMP do runner tem duas formas do MESMO diretorio, 8.3 curta
    # (RUNNER~1) e longa (runneradmin), cada lado com uma). Resolver
    # aqui, uma vez, deixa toda a arvore downstream (include_dir,
    # src_dir e todo cpp_path que find_boundary_cpp_files() enumera a
    # partir dele) na MESMA forma canonica - block_lists_source() nao
    # precisa saber disso.
    include_dir = (Path(repo_root) / "include" / "glintfx").resolve()
    src_dir = (Path(repo_root) / "src").resolve()
    root_resolved = Path(repo_root).resolve()
    cmake_file = Path(repo_root) / "tests" / "CMakeLists.txt"

    if not include_dir.is_dir():
        print(f"{SCRIPT_NAME}: diretorio nao encontrado: {include_dir}", file=sys.stderr)
        return False
    if not src_dir.is_dir():
        print(f"{SCRIPT_NAME}: diretorio nao encontrado: {src_dir}", file=sys.stderr)
        return False
    try:
        cmake_text = cmake_file.read_text(encoding="utf-8")
    except OSError as exc:
        print(f"{SCRIPT_NAME}: nao foi possivel ler {cmake_file} ({exc})", file=sys.stderr)
        return False

    dir_links = len(_directory_links(include_dir)) + len(_directory_links(src_dir))
    if dir_links:
        print(f"{SCRIPT_NAME}: {dir_links} vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)")

    api_names = collect_api_symbol_names(include_dir)
    boundary_files = find_boundary_cpp_files(src_dir, api_names)
    # Blocos sao fatiados e casados (block_is_exempt/block_lists_source)
    # SEMPRE sobre texto sem comentario - nunca sobre cmake_text bruto -
    # ou uma narrativa em prosa explicando a fronteira (que cita os dois
    # tokens de isencao e cada nome de arquivo de fronteira por NOME)
    # isenta o proprio alvo que ela descreve (ver strip_cmake_comments()).
    blocks = split_into_target_blocks(strip_cmake_comments(cmake_text))

    # GL-40: varredura vazia reprova, com a contagem dita. Zero alvo ou zero arquivo de fronteira nunca e' verde.
    if not blocks or not boundary_files:
        print(
            f"{SCRIPT_NAME}: FALHOU, varredura vazia ({len(blocks)} alvo(s) e {len(boundary_files)} arquivo(s) de "
            f"fronteira em {src_dir} e {cmake_file}): nada foi olhado",
            file=sys.stderr,
        )
        return False

    violations = []
    for target_name, block_text in blocks:
        if block_is_exempt(block_text):
            continue
        for cpp_path in boundary_files:
            if block_lists_source(block_text, cpp_path, src_dir, root_resolved):
                violations.append((target_name, cpp_path.name))

    if violations:
        print(
            f"{SCRIPT_NAME}: PROIBIDO ({len(violations)} alvo(s) recompila(m) fonte de fronteira "
            f"GLINTFX_API sem 'glintfx::glintfx' nem 'GLINTFX_LIBRARY_STATIC_DEFINE'):",
            file=sys.stderr,
        )
        for target_name, cpp_name in sorted(violations):
            print(f"  {target_name}: {cpp_name}", file=sys.stderr)
        return False

    print(
        f"{SCRIPT_NAME}: {len(boundary_files)} arquivo(s) de fronteira, {len(blocks)} alvo(s) "
        f"varrido(s), 0 violacao(oes)"
    )
    return True


# --- selftest ------------------------------------------------------------


def selftest_positive_boundary_detected(tmp_dir):
    include_dir = Path(tmp_dir) / "include" / "glintfx"
    include_dir.mkdir(parents=True, exist_ok=True)
    (include_dir / "thing.hpp").write_text(
        "class gltfx_thing {\n public:\n  GLINTFX_API static gltfx_thing open() noexcept;\n};\n",
        encoding="utf-8",
    )
    src_dir = Path(tmp_dir) / "src"
    src_dir.mkdir(parents=True, exist_ok=True)
    (src_dir / "thing_facade.cpp").write_text(
        "gltfx_thing gltfx_thing::open() noexcept { return {}; }\n", encoding="utf-8"
    )
    api_pairs = collect_api_symbol_names(include_dir)
    if ("gltfx_thing", "open") not in api_pairs:
        print(
            f"selftest: controle POSITIVE-BOUNDARY FALHOU (par ('gltfx_thing', 'open') nao "
            f"extraido, achou {api_pairs})",
            file=sys.stderr,
        )
        return False
    boundary = find_boundary_cpp_files(src_dir, api_pairs)
    if len(boundary) != 1:
        print(
            f"selftest: controle POSITIVE-BOUNDARY FALHOU (esperava 1 arquivo de fronteira, achou {len(boundary)})",
            file=sys.stderr,
        )
        return False
    print("selftest: controle POSITIVE-BOUNDARY OK (thing_facade.cpp reconhecido como fronteira)")
    return True


def selftest_non_boundary_not_flagged(tmp_dir):
    include_dir = Path(tmp_dir) / "include2" / "glintfx"
    include_dir.mkdir(parents=True, exist_ok=True)
    (include_dir / "thing.hpp").write_text(
        "class gltfx_thing {\n public:\n  GLINTFX_API static gltfx_thing open() noexcept;\n};\n",
        encoding="utf-8",
    )
    src_dir = Path(tmp_dir) / "src2"
    src_dir.mkdir(parents=True, exist_ok=True)
    (src_dir / "pure_atom.cpp").write_text(
        "int internal_only_helper() { return 42; }\n", encoding="utf-8"
    )
    api_names = collect_api_symbol_names(include_dir)
    boundary = find_boundary_cpp_files(src_dir, api_names)
    if boundary:
        print("selftest: controle NON-BOUNDARY FALHOU (arquivo interno marcado como fronteira)", file=sys.stderr)
        return False
    print("selftest: controle NON-BOUNDARY OK (arquivo interno nao marcado como fronteira)")
    return True


def selftest_violation_detected(tmp_dir):
    repo = Path(tmp_dir) / "repo_violation"
    (repo / "include" / "glintfx").mkdir(parents=True, exist_ok=True)
    (repo / "src" / "platform").mkdir(parents=True, exist_ok=True)
    (repo / "tests").mkdir(parents=True, exist_ok=True)
    (repo / "include" / "glintfx" / "thing.hpp").write_text(
        "class gltfx_thing {\n public:\n  GLINTFX_API static gltfx_thing open() noexcept;\n};\n",
        encoding="utf-8",
    )
    (repo / "src" / "platform" / "thing_facade.cpp").write_text(
        "gltfx_thing gltfx_thing::open() noexcept { return {}; }\n", encoding="utf-8"
    )
    (repo / "tests" / "CMakeLists.txt").write_text(
        'add_executable(bad_test "thing_test.cpp"\n'
        '    "${PROJECT_SOURCE_DIR}/src/platform/thing_facade.cpp"\n'
        ")\n"
        "target_link_libraries(bad_test PRIVATE glintfx_test_harness)\n",
        encoding="utf-8",
    )
    ok = check_facade_export_boundary(repo)
    if ok:
        print("selftest: controle VIOLATION-DETECTED FALHOU (deveria reprovar bad_test)", file=sys.stderr)
        return False
    print("selftest: controle VIOLATION-DETECTED OK (bad_test reprovado)")
    return True


# PORTAO-LINK-CAMINHO-RELATIVO (L-17 gemeo, GL-40): a varredura vazia reprova. Sem arquivo de fronteira,
# o portao dizia "0 violacao(oes)" e saia 0: nada foi olhado e o verde afirmava o contrario.
def selftest_empty_boundary_reproves(tmp_dir):
    repo = Path(tmp_dir) / "repo_empty_boundary"
    (repo / "include" / "glintfx").mkdir(parents=True, exist_ok=True)
    (repo / "src" / "platform").mkdir(parents=True, exist_ok=True)
    (repo / "tests").mkdir(parents=True, exist_ok=True)
    (repo / "include" / "glintfx" / "thing.hpp").write_text(
        "class gltfx_thing {\n public:\n  GLINTFX_API static gltfx_thing open() noexcept;\n};\n",
        encoding="utf-8",
    )
    (repo / "src" / "platform" / "pure.cpp").write_text("int helper() { return 1; }\n", encoding="utf-8")
    (repo / "tests" / "CMakeLists.txt").write_text(
        'add_executable(ok_test "ok_test.cpp"\n    "${PROJECT_SOURCE_DIR}/src/platform/pure.cpp"\n)\n',
        encoding="utf-8",
    )
    ok = check_facade_export_boundary(repo) is False
    print(
        "selftest: controle EMPTY-BOUNDARY-REPROVES "
        f"{'OK' if ok else 'FALHOU'} (zero arquivo de fronteira reprova, nunca 0 violacao)"
    )
    return ok


# PORTAO-LINK-CAMINHO-RELATIVO (L-17 gemeo): um .cpp de fronteira que e' vinculo para fora de src/ estourava
# ValueError em relative_to() (cpp.resolve() saia de src_dir), sem contagem e com saida 1.
def selftest_symlinked_boundary_source_no_crash(tmp_dir):
    outside = Path(tmp_dir) / "outside_definition.cpp"
    outside.write_text("gltfx_thing gltfx_thing::open() noexcept { return {}; }\n", encoding="utf-8")
    repo = Path(tmp_dir) / "repo_symlink_boundary"
    (repo / "include" / "glintfx").mkdir(parents=True, exist_ok=True)
    (repo / "src" / "platform").mkdir(parents=True, exist_ok=True)
    (repo / "tests").mkdir(parents=True, exist_ok=True)
    (repo / "include" / "glintfx" / "thing.hpp").write_text(
        "class gltfx_thing {\n public:\n  GLINTFX_API static gltfx_thing open() noexcept;\n};\n",
        encoding="utf-8",
    )
    (repo / "src" / "platform" / "thing_facade.cpp").symlink_to(outside)
    (repo / "src" / "platform" / "pure.cpp").write_text("int helper() { return 1; }\n", encoding="utf-8")
    (repo / "tests" / "CMakeLists.txt").write_text(
        'add_executable(ok_test "ok_test.cpp"\n    "${PROJECT_SOURCE_DIR}/src/platform/pure.cpp"\n)\n',
        encoding="utf-8",
    )
    try:
        ok = check_facade_export_boundary(repo) is True
    except Exception as error:  # a varredura nao pode estourar: estouro vira FALHOU nomeado
        print(f"selftest: controle SYMLINK-BOUNDARY-NO-CRASH FALHOU (estourou {type(error).__name__}: {error})",
              file=sys.stderr)
        return False
    print(f"selftest: controle SYMLINK-BOUNDARY-NO-CRASH {'OK' if ok else 'FALHOU'} "
          "(.cpp de fronteira em vinculo para fora de src/ e' lido sem estourar)")
    return ok


# Vinculo em src/ para arquivo do repo FORA de src/: o alvo que compila o caminho REAL (fora de src/) tem de
# reprovar, tanto quanto o alvo que compila o nome do vinculo. Antes, a varredura so' casava o nome do vinculo.
def selftest_link_to_outside_target_reproves(tmp_dir):
    repo = Path(tmp_dir) / "repo_link_to_outside_target"
    for sub in ("include/glintfx", "src/platform", "tests", "elsewhere"):
        (repo / sub).mkdir(parents=True, exist_ok=True)
    (repo / "include" / "glintfx" / "thing.hpp").write_text(
        "class gltfx_thing {\n public:\n  GLINTFX_API static gltfx_thing open() noexcept;\n};\n",
        encoding="utf-8",
    )
    (repo / "elsewhere" / "real_def.cpp").write_text(
        "gltfx_thing gltfx_thing::open() noexcept { return {}; }\n", encoding="utf-8"
    )
    (repo / "src" / "platform" / "thing_facade.cpp").symlink_to(repo / "elsewhere" / "real_def.cpp")
    (repo / "tests" / "CMakeLists.txt").write_text(
        'add_executable(bad_real "x.cpp"\n    "${PROJECT_SOURCE_DIR}/elsewhere/real_def.cpp"\n)\n',
        encoding="utf-8",
    )
    try:
        with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
            ok = check_facade_export_boundary(repo) is False
    except Exception as error:
        print(f"selftest: controle LINK-TO-OUTSIDE-TARGET-REPROVES FALHOU (estourou {type(error).__name__}: {error})",
              file=sys.stderr)
        return False
    print(f"selftest: controle LINK-TO-OUTSIDE-TARGET-REPROVES {'OK' if ok else 'FALHOU'} "
          "(alvo que compila o caminho real de um vinculo de src/ reprova)")
    return ok


# GUARDA DE PARIDADE (nao e' conserto): a mesma resposta com caminho relativo ao cwd e absoluto.
# Ja' passava com o resolve() da correcao anterior; fica para travar a paridade, sem rotulo de conserto.
# O cwd volta ao original no finally; so' o caminho relativo muda, nunca o veredito.
def selftest_relative_root_same_verdict(tmp_dir):
    repo = Path(tmp_dir) / "repo_relative_root"
    (repo / "include" / "glintfx").mkdir(parents=True, exist_ok=True)
    (repo / "src" / "platform").mkdir(parents=True, exist_ok=True)
    (repo / "tests").mkdir(parents=True, exist_ok=True)
    (repo / "include" / "glintfx" / "thing.hpp").write_text(
        "class gltfx_thing {\n public:\n  GLINTFX_API static gltfx_thing open() noexcept;\n};\n",
        encoding="utf-8",
    )
    (repo / "src" / "platform" / "thing_facade.cpp").write_text(
        "gltfx_thing gltfx_thing::open() noexcept { return {}; }\n", encoding="utf-8"
    )
    (repo / "tests" / "CMakeLists.txt").write_text(
        'add_executable(bad_test "thing_test.cpp"\n'
        '    "${PROJECT_SOURCE_DIR}/src/platform/thing_facade.cpp"\n'
        ")\n"
        "target_link_libraries(bad_test PRIVATE glintfx_test_harness)\n",
        encoding="utf-8",
    )
    cwd_before = os.getcwd()
    try:
        os.chdir(tmp_dir)
        absolute_verdict = check_facade_export_boundary(str(repo))
        relative_verdict = check_facade_export_boundary("repo_relative_root")
    finally:
        os.chdir(cwd_before)
    ok = absolute_verdict is False and relative_verdict is False
    print(f"selftest: controle RELATIVE-ROOT-SAME-VERDICT (guarda de paridade) {'OK' if ok else 'FALHOU'} "
          f"(absoluto={absolute_verdict}, relativo={relative_verdict}, ambos devem ser False)")
    return ok


# CLAIM-CITATIONS sub-fatia E1c: o caso da INBOX WIN-CROSS-GATE-CMAKE-
# LEXER, plantado direto - um alvo que so' existe dentro de um
# comentario de bloco #[[ ]] (prosa de exemplo, nunca chega a compilar)
# nunca pode virar alvo FANTASMA reprovado por split_into_target_
# blocks(). Antes de cmake_lexer, as linhas dentro do comentario
# sobreviviam ao corte por linha (nenhuma tinha '#' proprio) e a
# primeira delas, "add_executable(fantasma_test ...", casava a regex
# ancorada a inicio de linha do mesmo jeito que codigo real.
def selftest_bracket_commented_target_never_a_phantom(tmp_dir):
    repo = Path(tmp_dir) / "repo_bracket_comment"
    (repo / "include" / "glintfx").mkdir(parents=True, exist_ok=True)
    (repo / "src" / "platform").mkdir(parents=True, exist_ok=True)
    (repo / "tests").mkdir(parents=True, exist_ok=True)
    (repo / "include" / "glintfx" / "thing.hpp").write_text(
        "class gltfx_thing {\n public:\n  GLINTFX_API static gltfx_thing open() noexcept;\n};\n",
        encoding="utf-8",
    )
    (repo / "src" / "platform" / "thing_facade.cpp").write_text(
        "gltfx_thing gltfx_thing::open() noexcept { return {}; }\n", encoding="utf-8"
    )
    (repo / "tests" / "CMakeLists.txt").write_text(
        "#[[\n"
        "Exemplo de uso, nunca compilado de verdade:\n"
        'add_executable(fantasma_test "thing_test.cpp"\n'
        '    "${PROJECT_SOURCE_DIR}/src/platform/thing_facade.cpp"\n'
        ")\n"
        "]]\n"
        'add_executable(real_ok_test "thing_test.cpp"\n'
        '    "${PROJECT_SOURCE_DIR}/src/platform/thing_facade.cpp"\n'
        ")\n"
        "target_link_libraries(real_ok_test PRIVATE glintfx::glintfx glintfx_test_harness)\n",
        encoding="utf-8",
    )
    ok = check_facade_export_boundary(repo)
    if not ok:
        print(
            "selftest: controle COMENTARIO-DE-BLOCO-FANTASMA FALHOU (fantasma_test dentro de "
            "#[[ ]] foi reprovado como se existisse de verdade)",
            file=sys.stderr,
        )
        return False
    print("selftest: controle COMENTARIO-DE-BLOCO-FANTASMA OK (alvo dentro de #[[ ]] nunca vira alvo real)")
    return True


def selftest_exempt_by_link_passes(tmp_dir):
    repo = Path(tmp_dir) / "repo_exempt_link"
    (repo / "include" / "glintfx").mkdir(parents=True, exist_ok=True)
    (repo / "src" / "platform").mkdir(parents=True, exist_ok=True)
    (repo / "tests").mkdir(parents=True, exist_ok=True)
    (repo / "include" / "glintfx" / "thing.hpp").write_text(
        "class gltfx_thing {\n public:\n  GLINTFX_API static gltfx_thing open() noexcept;\n};\n",
        encoding="utf-8",
    )
    (repo / "src" / "platform" / "thing_facade.cpp").write_text(
        "gltfx_thing gltfx_thing::open() noexcept { return {}; }\n", encoding="utf-8"
    )
    (repo / "tests" / "CMakeLists.txt").write_text(
        'add_executable(good_test "thing_test.cpp"\n'
        '    "${PROJECT_SOURCE_DIR}/src/platform/thing_facade.cpp"\n'
        ")\n"
        "target_link_libraries(good_test PRIVATE glintfx::glintfx glintfx_test_harness)\n",
        encoding="utf-8",
    )
    ok = check_facade_export_boundary(repo)
    if not ok:
        print("selftest: controle EXEMPT-BY-LINK FALHOU (good_test nao deveria reprovar)", file=sys.stderr)
        return False
    print("selftest: controle EXEMPT-BY-LINK OK (link glintfx::glintfx isenta o alvo)")
    return True


def selftest_exempt_by_static_define_passes(tmp_dir):
    repo = Path(tmp_dir) / "repo_exempt_define"
    (repo / "include" / "glintfx").mkdir(parents=True, exist_ok=True)
    (repo / "src" / "platform").mkdir(parents=True, exist_ok=True)
    (repo / "tests").mkdir(parents=True, exist_ok=True)
    (repo / "include" / "glintfx" / "thing.hpp").write_text(
        "class gltfx_thing {\n public:\n  GLINTFX_API static gltfx_thing open() noexcept;\n};\n",
        encoding="utf-8",
    )
    (repo / "src" / "platform" / "thing_facade.cpp").write_text(
        "gltfx_thing gltfx_thing::open() noexcept { return {}; }\n", encoding="utf-8"
    )
    (repo / "tests" / "CMakeLists.txt").write_text(
        'add_executable(win_test "thing_test.cpp"\n'
        '    "${PROJECT_SOURCE_DIR}/src/platform/thing_facade.cpp"\n'
        ")\n"
        "target_compile_definitions(win_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)\n"
        "target_link_libraries(win_test PRIVATE glintfx_test_harness)\n",
        encoding="utf-8",
    )
    ok = check_facade_export_boundary(repo)
    if not ok:
        print(
            "selftest: controle EXEMPT-BY-STATIC-DEFINE FALHOU (win_test nao deveria reprovar)",
            file=sys.stderr,
        )
        return False
    print("selftest: controle EXEMPT-BY-STATIC-DEFINE OK (GLINTFX_LIBRARY_STATIC_DEFINE isenta o alvo)")
    return True


def _selftest_substring_repo(tmp_dir, name, block_source):
    repo = Path(tmp_dir) / name
    (repo / "include" / "glintfx").mkdir(parents=True, exist_ok=True)
    (repo / "src" / "core" / "text").mkdir(parents=True, exist_ok=True)
    (repo / "tests").mkdir(parents=True, exist_ok=True)
    (repo / "include" / "glintfx" / "thing.hpp").write_text(
        "class gltfx_thing {\n public:\n  GLINTFX_API static gltfx_thing open() noexcept;\n};\n",
        encoding="utf-8",
    )
    (repo / "src" / "core" / "text" / "utf8.cpp").write_text(
        "gltfx_thing gltfx_thing::open() noexcept { return {}; }\n", encoding="utf-8"
    )
    (repo / "tests" / "CMakeLists.txt").write_text(
        f'add_executable(sub_test "sub_test.cpp"\n    "{block_source}"\n)\n',
        encoding="utf-8",
    )
    return repo


def selftest_substring_name(tmp_dir):
    """SUBSTRING-NAME (ADENDO 2): 'utf8.cpp' inside 'utf16_to_utf8.cpp' is not the boundary file."""
    other = _selftest_substring_repo(tmp_dir, "repo_substring_other", "${PROJECT_SOURCE_DIR}/src/core/utf16_to_utf8.cpp")
    own = _selftest_substring_repo(tmp_dir, "repo_substring_own", "${PROJECT_SOURCE_DIR}/src/core/text/utf8.cpp")
    failed = []
    if not check_facade_export_boundary(other):
        failed.append("(a) utf16_to_utf8.cpp reprovou sem ser fronteira")
    if check_facade_export_boundary(own):
        failed.append("(b) src/core/text/utf8.cpp nao reprovou sem isencao")
    if failed:
        for line in failed:
            print(f"selftest: controle SUBSTRING-NAME FALHOU: {line}", file=sys.stderr)
        return False
    print("selftest: controle SUBSTRING-NAME OK (casa o componente inteiro do caminho)")
    return True


def selftest_real_tree_passes(repo_root):
    ok = check_facade_export_boundary(repo_root)
    if not ok:
        print("selftest: controle REAL-TREE FALHOU (a arvore real deveria passar hoje)", file=sys.stderr)
        return False
    print("selftest: controle REAL-TREE OK (a arvore real deste repositorio passa)")
    return True


def selftest_real_tree_sabotaged_reproves(repo_root, tmp_dir):
    """GODS_LAWS.md L-36 (portao so conta depois de PROVADO vermelho
    CONTRA O QUE ELE DEVE BARRAR): as cinco fixtures sintaticas acima
    nunca tem a narrativa em prosa que a arvore REAL carrega ao lado de
    win32_facade_pin_test - nenhuma delas teria pego a regressao real
    (CI run 34067447918, commit ddd40b3: a linha 'target_compile_
    definitions(win32_facade_pin_test PRIVATE GLINTFX_LIBRARY_STATIC_
    DEFINE)' removida, e o portao continuou dizendo '0 violacoes',
    codigo zero, porque o bloco vazava para o comentario do proprio
    portao logo abaixo - ver strip_cmake_comments()). Este controle
    reproduz a MESMA sabotagem sobre uma COPIA da arvore real (nunca
    in-place - GODS_LAWS.md L-27) e exige reprovacao."""
    sabotaged = Path(tmp_dir) / "real_tree_sabotaged"
    shutil.copytree(Path(repo_root) / "include", sabotaged / "include")
    shutil.copytree(Path(repo_root) / "src", sabotaged / "src")
    (sabotaged / "tests").mkdir(parents=True, exist_ok=True)
    cmake_file = sabotaged / "tests" / "CMakeLists.txt"
    original = (Path(repo_root) / "tests" / "CMakeLists.txt").read_text(encoding="utf-8")
    needle = "    target_compile_definitions(win32_facade_pin_test PRIVATE GLINTFX_LIBRARY_STATIC_DEFINE)\n"
    if needle not in original:
        print(
            "selftest: controle REAL-TREE-SABOTAGED FALHOU (linha alvo da sabotagem nao encontrada - "
            "selftest esta desatualizado)",
            file=sys.stderr,
        )
        return False
    cmake_file.write_text(original.replace(needle, "", 1), encoding="utf-8")

    ok = check_facade_export_boundary(sabotaged)
    if ok:
        print(
            "selftest: controle REAL-TREE-SABOTAGED FALHOU (removeu a exencao real de "
            "win32_facade_pin_test e o portao continuou passando)",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: controle REAL-TREE-SABOTAGED OK (a arvore real, com a exencao real removida, reprova)"
    )
    return True


# SELFTEST-PULO-ENGOLE-VERDE (GL-40): um controle que nao pode rodar aqui devolve SELFTEST_SKIPPED,
# nunca True; o relatorio o nomeia PULADO e nao o conta como OK.
SELFTEST_SKIPPED = object()
# Recusa do SO a criar vinculo: so' estes erros contam como pulo declarado. Qualquer outro OSError
# (ENOSPC, ...) e' falha de verdade e reprova nomeado.
_ERRNO_RECUSA = {errno.EPERM, errno.EACCES}
for _nome_errno in ("ENOSYS", "ENOTSUP", "EOPNOTSUPP"):
    if hasattr(errno, _nome_errno):
        _ERRNO_RECUSA.add(getattr(errno, _nome_errno))
TIMEOUT_FILHO_RECUSA_TOTAL = 120  # segundos; o filho e' um processo python -I que so' compoe e decide
_FILHO_RECUSA_TOTAL = "--recusa-total-filho"


def _e_recusa_do_so(exc):
    """True so para recusa do SO a vinculo: NotImplementedError, ou OSError com errno de permissao/suporte."""
    if isinstance(exc, NotImplementedError):
        return True
    return isinstance(exc, OSError) and exc.errno in _ERRNO_RECUSA


def _is_posix():
    return os.name == "posix"


def _make_link(root, link_rel, target_rel, target_is_directory):
    link = os.path.join(root, link_rel)
    target = os.path.relpath(os.path.join(root, target_rel), os.path.dirname(link))
    os.symlink(target, link, target_is_directory=target_is_directory)


def _symlink_facade_tree(base, include_dirlink, src_dirlink, file_link, real_header=True):
    """Arvore de fronteira com vinculos: o que cada controle liga e' 1 vinculo por ponto de enumeracao."""
    for sub in ("include/glintfx", "src", "tests", "zzdir", "elsewhere"):
        os.makedirs(os.path.join(base, sub))
    decl = "class gltfx_thing {\n public:\n  GLINTFX_API static gltfx_thing open() noexcept;\n};\n"
    if real_header:
        with open(os.path.join(base, "include", "glintfx", "thing.hpp"), "w", encoding="utf-8") as h:
            h.write(decl)
    with open(os.path.join(base, "elsewhere", "api.hpp"), "w", encoding="utf-8") as h:
        h.write(decl)
    with open(os.path.join(base, "src", "thing_facade.cpp"), "w", encoding="utf-8") as h:
        h.write("gltfx_thing gltfx_thing::open() noexcept { return {}; }\n")
    with open(os.path.join(base, "tests", "CMakeLists.txt"), "w", encoding="utf-8") as h:
        # GL-40: a varredura nao pode ser vazia; um alvo que lista so' fonte que nao e' de fronteira.
        h.write('add_executable(ok_test "ok_test.cpp")\n')
    if include_dirlink:
        _make_link(base, "include/glintfx/zz-dlink.hpp", "zzdir", target_is_directory=True)
    if src_dirlink:
        _make_link(base, "src/zz-dlink.cpp", "zzdir", target_is_directory=True)
    if file_link:
        _make_link(base, "include/glintfx/zz-flink.hpp", "elsewhere/api.hpp", target_is_directory=False)
    return base


def _skip_note(label, exc):
    if not _e_recusa_do_so(exc):
        print(f"selftest: controle {label} FALHOU (erro nao-recusa, nao e pulo: {exc!r})", file=sys.stderr)
        return False
    print(f"selftest: controle {label} PULADO (o SO recusou vinculo simbolico: {exc!r}; declarado, nao conta como OK)")
    return SELFTEST_SKIPPED


def _selftest_dirlink_control(label, include_dirlink, src_dirlink):
    # GATE-SYMLINK-ENUMERATION: um vinculo para DIRETORIO em cada ponto de enumeracao
    # (include/**/*.hpp, src/**/*.cpp) nao quebra o portao, e a contagem e declarada.
    with tempfile.TemporaryDirectory() as tmp:
        try:
            root = _symlink_facade_tree(os.path.join(tmp, "r"), include_dirlink, src_dirlink, file_link=False)
        except (OSError, NotImplementedError) as exc:
            return _skip_note(label, exc)
        buf = io.StringIO()
        try:
            with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(io.StringIO()):
                ok = check_facade_export_boundary(root)
        except OSError as exc:
            print(f"selftest: controle {label} FALHOU (vinculo para diretorio quebrou a varredura: {exc!r})", file=sys.stderr)
            return False
    declarado = "1 vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)" in buf.getvalue()
    if not (ok and declarado):
        print(f"selftest: controle {label} FALHOU (ok={ok}, declarado={declarado}): {buf.getvalue()!r}", file=sys.stderr)
        return False
    print(f"selftest: controle {label} OK (vinculo para diretorio fora da varredura, contado e declarado)")
    return True


def selftest_symlink_dir_include_point(tmp_dir):
    return _selftest_dirlink_control("SYMLINK-DIR-INCLUDE", include_dirlink=True, src_dirlink=False)


def selftest_symlink_dir_src_point(tmp_dir):
    return _selftest_dirlink_control("SYMLINK-DIR-SRC", include_dirlink=False, src_dirlink=True)


def selftest_symlink_file_still_read(tmp_dir):
    # SYMLINK-ARQUIVO: o unico GLINTFX_API da arvore esta num vinculo para ARQUIVO dentro de
    # include/glintfx; se o vinculo for pulado, a fronteira some. Tem de continuar lido.
    with tempfile.TemporaryDirectory() as tmp:
        try:
            root = _symlink_facade_tree(os.path.join(tmp, "r"), False, False, file_link=True, real_header=False)
        except (OSError, NotImplementedError) as exc:
            return _skip_note("SYMLINK-ARQUIVO", exc)
        try:
            pairs = collect_api_symbol_names(Path(root) / "include" / "glintfx")
        except OSError as exc:
            print(f"selftest: controle SYMLINK-ARQUIVO FALHOU (vinculo para arquivo quebrou: {exc!r})", file=sys.stderr)
            return False
    if ("gltfx_thing", "open") not in pairs:
        print(f"selftest: controle SYMLINK-ARQUIVO FALHOU (vinculo para arquivo deve continuar lido, achou {pairs})", file=sys.stderr)
        return False
    print("selftest: controle SYMLINK-ARQUIVO OK (vinculo para arquivo continua lido)")
    return True


def selftest_symlink_dir_name_free(tmp_dir):
    # GATE-SYMLINK-ENUMERATION: vinculo para DIRETORIO cujo nome nao casa *.hpp nem *.cpp (zzsub) e'
    # contado e declarado, e o que esta dentro dele nunca e' lido como cabecalho.
    with tempfile.TemporaryDirectory() as tmp:
        base = os.path.join(tmp, "r")
        try:
            for sub in ("include/glintfx", "src", "tests", "hidden"):
                os.makedirs(os.path.join(base, sub))
            with open(os.path.join(base, "include", "glintfx", "thing.hpp"), "w", encoding="utf-8") as h:
                h.write("class gltfx_thing {\n public:\n  GLINTFX_API static gltfx_thing open() noexcept;\n};\n")
            with open(os.path.join(base, "src", "thing_facade.cpp"), "w", encoding="utf-8") as h:
                h.write("gltfx_thing gltfx_thing::open() noexcept { return {}; }\n")
            with open(os.path.join(base, "tests", "CMakeLists.txt"), "w", encoding="utf-8") as h:
                h.write('add_executable(ok_test "ok_test.cpp")\n')
            with open(os.path.join(base, "hidden", "hid.hpp"), "w", encoding="utf-8") as h:
                h.write("class gltfx_hidden {\n public:\n  GLINTFX_API static gltfx_hidden lurk() noexcept;\n};\n")
            _make_link(base, "include/glintfx/zzsub", "hidden", target_is_directory=True)
        except (OSError, NotImplementedError) as exc:
            return _skip_note("SYMLINK-DIR-NOME-LIVRE", exc)
        buf = io.StringIO()
        try:
            with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(io.StringIO()):
                ok = check_facade_export_boundary(base)
            pairs = collect_api_symbol_names(Path(base) / "include" / "glintfx")
        except OSError as exc:
            print(f"selftest: controle SYMLINK-DIR-NOME-LIVRE FALHOU (vinculo para diretorio quebrou a varredura: {exc!r})", file=sys.stderr)
            return False
    declarado = "1 vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)" in buf.getvalue()
    lido = ("gltfx_hidden", "lurk") in pairs
    if not (ok and declarado and not lido):
        print(f"selftest: controle SYMLINK-DIR-NOME-LIVRE FALHOU (ok={ok}, declarado={declarado}, lido_pelo_vinculo={lido}): {buf.getvalue()!r}", file=sys.stderr)
        return False
    print("selftest: controle SYMLINK-DIR-NOME-LIVRE OK (vinculo para diretorio com nome livre: contado, declarado, nunca lido)")
    return True


def selftest_refusal_declares_skip(tmp_dir):
    # SYMLINK-RECUSADO: com o SO recusando QUALQUER vinculo, cada controle de vinculo tem de devolver o
    # sentinela SELFTEST_SKIPPED por identidade (nunca bool), e a contagem de OK nao o inclui
    # (SELFTEST-PULO-ENGOLE-VERDE, GL-40). True no lugar do sentinela reprova aqui.
    saved = os.symlink

    def recusa(*_args, **_kwargs):
        raise OSError(errno.EPERM, "vinculo recusado pelo SO (controle simulado)")

    os.symlink = recusa
    try:
        sym = [
            selftest_symlink_dir_include_point(tmp_dir),
            selftest_symlink_dir_src_point(tmp_dir),
            selftest_symlink_file_still_read(tmp_dir),
            selftest_symlink_dir_name_free(tmp_dir),
        ]
    finally:
        os.symlink = saved
    ok = len(sym) == 4 and all(v is SELFTEST_SKIPPED and not isinstance(v, bool) for v in sym)
    print(f"selftest: controle SYMLINK-RECUSADO {'OK' if ok else 'FALHOU'} (o SO que recusa vinculo pula declarado: sentinela, nunca True, fora da contagem de OK)" + ("" if ok else f" - {sym!r}"))
    return ok


def _compose(base, sym):
    """Compoe os controles: base mais os de vinculo que nao pularam. Devolve (controles, pulados, posix_todos_pulados).
    Pulo declarado fica FORA da contagem de OK; so reprova num posix se TODOS os de vinculo pularem."""
    skipped = sum(1 for v in sym if v is SELFTEST_SKIPPED)
    controls = list(base)
    controls.extend(v for v in sym if v is not SELFTEST_SKIPPED)
    posix_all = skipped == len(sym) and _is_posix()
    return controls, skipped, posix_all


def _compose_controls():
    """CONTA-OK, REGRA-TODOS-PULADOS e RECUSA-PARCIAL-RC0 sobre valores injetados (sem SO): nenhum depende
    do privilegio de vinculo desta maquina, e cada mutante da composicao morre nomeando o controle."""
    global _is_posix
    saved = _is_posix
    _is_posix = lambda: True
    try:
        conta, pulados, _ = _compose([True, True], [True, SELFTEST_SKIPPED, True, True])
        _, _, posix_todos = _compose([True], [SELFTEST_SKIPPED] * 4)
        _, _, posix_parcial = _compose([True], [SELFTEST_SKIPPED, SELFTEST_SKIPPED, True, SELFTEST_SKIPPED])
        parcial, n_pulados, posix_rc0 = _compose([True] * 9, [SELFTEST_SKIPPED, SELFTEST_SKIPPED, True, SELFTEST_SKIPPED])
        _is_posix = lambda: False
        _, _, posix_nao = _compose([], [SELFTEST_SKIPPED, SELFTEST_SKIPPED])
        veredito_nao_posix = _fecha_vinculo([], posix_nao)
    finally:
        _is_posix = saved
    ok_nao_posix = posix_nao is False and veredito_nao_posix == []
    print(f"selftest: RECUSA-TOTAL-NAO-POSIX-RC0 recusa total fora do posix nao reprova (sem FALHOU) {'OK' if ok_nao_posix else 'FALHOU'}" + ("" if ok_nao_posix else f" - {posix_nao!r}, {veredito_nao_posix!r}"))
    ok_conta = len(conta) == 5 and pulados == 1 and all(v is True for v in conta)
    ok_regra = posix_todos is True and posix_parcial is False
    ok_rc0 = len(parcial) == 10 and n_pulados == 3 and posix_rc0 is False and all(v is True for v in parcial)
    print(f"selftest: CONTA-OK o pulo declarado sai da contagem de OK (2 base + 3 de vinculo, 1 pulado) {'OK' if ok_conta else 'FALHOU'}" + ("" if ok_conta else f" - {conta!r}, {pulados}"))
    print(f"selftest: REGRA-TODOS-PULADOS so todos pulados num posix reprovam (parcial passa) {'OK' if ok_regra else 'FALHOU'}" + ("" if ok_regra else f" - {posix_todos!r}, {posix_parcial!r}"))
    print(f"selftest: RECUSA-PARCIAL-RC0 so vinculo para diretorio recusado: 3 pulados, 10 controles, rc 0 {'OK' if ok_rc0 else 'FALHOU'}" + ("" if ok_rc0 else f" - {parcial!r}, {n_pulados}, {posix_rc0!r}"))
    return [ok_conta, ok_regra, ok_rc0, ok_nao_posix]


def selftest_erro_nao_recusa_reprova(tmp_dir):
    # ERRO-NAO-RECUSA-REPROVA: ENOSPC ao criar vinculo nao e pulo; o controle devolve False (reprova), nunca o sentinela.
    saved = os.symlink

    def cheio(*_args, **_kwargs):
        raise OSError(errno.ENOSPC, "disco cheio (controle simulado)")

    os.symlink = cheio
    try:
        with contextlib.redirect_stderr(io.StringIO()):
            valor = selftest_symlink_file_still_read(tmp_dir)
    finally:
        os.symlink = saved
    ok = valor is False
    print(f"selftest: controle ERRO-NAO-RECUSA-REPROVA {'OK' if ok else 'FALHOU'} (ENOSPC num vinculo nao e pulo: reprova nomeado)" + ("" if ok else f" - {valor!r}"))
    return ok


def _fecha_vinculo(controls, posix_all):
    """VINCULO-RECUSADO-NUM-POSIX: todos os controles de vinculo pulados num posix reprovam. E' o veredito
    usado pelo selftest E pelo filho do RECUSA-TOTAL-VEREDITO, para que o veredito seja o mesmo codigo."""
    if posix_all:
        print(f"{SCRIPT_NAME} --selftest: VINCULO-RECUSADO-NUM-POSIX FALHOU (todos os controles de vinculo pulados num posix)", file=sys.stderr)
        controls.append(False)
    return controls


def _filho_recusa_total():
    """Filho do RECUSA-TOTAL-VEREDITO (python -I): o SO recusa todo vinculo; compoe os controles de vinculo
    e fecha o veredito. Sai com rc 1 se reprovar. Sem -I, falha nomeado (nao herda ambiente do pai)."""
    if not sys.flags.isolated:
        print("RECUSA-TOTAL-VEREDITO filho sem -I: nao isolado, herdou o ambiente do pai", file=sys.stderr)
        sys.exit(3)
    saved = os.symlink

    def recusa(*_args, **_kwargs):
        raise OSError(errno.EPERM, "vinculo recusado pelo SO (filho simulado)")

    os.symlink = recusa
    try:
        sym = [
            selftest_symlink_dir_include_point(None),
            selftest_symlink_dir_src_point(None),
            selftest_symlink_file_still_read(None),
            selftest_symlink_dir_name_free(None),
        ]
    finally:
        os.symlink = saved
    controls, _skipped, posix_all = _compose([], sym)
    _fecha_vinculo(controls, posix_all)
    sys.exit(0 if all(controls) else 1)


def _recusa_total_veredito():
    """RECUSA-TOTAL-VEREDITO: num posix, o SO recusando todo vinculo tem de dar rc 1 com a linha
    VINCULO-RECUSADO-NUM-POSIX. Provado por subprocesso isolado (python -I), com timeout nomeado.
    Fora do posix, PULADO declarado. Devolve True/False, ou SELFTEST_SKIPPED."""
    if not _is_posix():
        print("selftest: RECUSA-TOTAL-VEREDITO PULADO (o SO nao e posix; declarado, nao conta como OK)")
        return SELFTEST_SKIPPED
    if _FILHO_RECUSA_TOTAL in sys.argv:
        print("selftest: RECUSA-TOTAL-VEREDITO FALHOU (guarda de recursao: o filho herdou este controle)", file=sys.stderr)
        return False
    try:
        proc = subprocess.run(
            [sys.executable, "-I", os.path.abspath(__file__), _FILHO_RECUSA_TOTAL],
            capture_output=True, text=True, timeout=TIMEOUT_FILHO_RECUSA_TOTAL,
        )
    except subprocess.TimeoutExpired:
        print(f"selftest: RECUSA-TOTAL-VEREDITO FALHOU (filho estourou o timeout nomeado de {TIMEOUT_FILHO_RECUSA_TOTAL}s)", file=sys.stderr)
        return False
    saida = proc.stdout + proc.stderr
    ok = proc.returncode == 1 and "VINCULO-RECUSADO-NUM-POSIX" in saida and "Traceback" not in saida
    print(f"selftest: RECUSA-TOTAL-VEREDITO recusa total num posix: filho rc 1 com a linha VINCULO-RECUSADO-NUM-POSIX {'OK' if ok else 'FALHOU'}" + ("" if ok else f" - rc={proc.returncode} {saida[-300:]!r}"))
    return ok


def selftest_main():
    _selftest_entry_guard_control()
    repo_root = Path(__file__).resolve().parents[2]
    with tempfile.TemporaryDirectory(prefix="glintfx-facade-export-boundary-selftest-") as tmp_dir:
        sym = [
            selftest_symlink_dir_include_point(tmp_dir),
            selftest_symlink_dir_src_point(tmp_dir),
            selftest_symlink_file_still_read(tmp_dir),
            selftest_symlink_dir_name_free(tmp_dir),
        ]
        base = [
            selftest_positive_boundary_detected(tmp_dir),
            selftest_non_boundary_not_flagged(tmp_dir),
            selftest_violation_detected(tmp_dir),
            selftest_empty_boundary_reproves(tmp_dir),
            selftest_symlinked_boundary_source_no_crash(tmp_dir),
            selftest_link_to_outside_target_reproves(tmp_dir),
            selftest_relative_root_same_verdict(tmp_dir),
            selftest_bracket_commented_target_never_a_phantom(tmp_dir),
            selftest_exempt_by_link_passes(tmp_dir),
            selftest_exempt_by_static_define_passes(tmp_dir),
            selftest_substring_name(tmp_dir),
            selftest_real_tree_passes(repo_root),
            selftest_real_tree_sabotaged_reproves(repo_root, tmp_dir),
            selftest_refusal_declares_skip(tmp_dir),
            selftest_erro_nao_recusa_reprova(tmp_dir),
        ]
        base.extend(_compose_controls())
        # Pulo declarado de vinculo nunca reprova; so' reprova se todos os controles de vinculo pularem num posix.
        controls, skipped, posix_all = _compose(base, sym)
        _fecha_vinculo(controls, posix_all)
        veredito = _recusa_total_veredito()
        if veredito is not SELFTEST_SKIPPED:
            controls.append(veredito)
    if not all(controls):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    nota = f", {skipped} PULADO(s) declarado(s): o SO recusou vinculo simbolico" if skipped else ""
    print(f"{SCRIPT_NAME} --selftest: os {len(controls)} controles OK{nota}")


def real_main(args):
    if len(args) != 1:
        fail("usage: check_facade_export_boundary.py <repo-root>")
    root = args[0]
    if not Path(root).is_dir():
        fail(f"directory not found: {root}")
    if not check_facade_export_boundary(root):
        fail("alvo(s) recompilam fonte de fronteira GLINTFX_API sem resolver o macro de export (ver mensagem acima)")


def main():
    args = sys.argv[1:]
    if args and args[0] == _FILHO_RECUSA_TOTAL:
        _filho_recusa_total()
    if args and args[0] == "--selftest":
        selftest_main()
    else:
        real_main(args)


# Set to True only by _selftest_entry_guard_control() when its controls pass, the first statement of
# selftest_main(). _check_selftest_ran() reads it once main() is done: a --selftest that never reached selftest_main() exits 1.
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
    """Runs after main(): a --selftest that never reached selftest_main() (a dispatch
    removed, or arguments refused) must not exit with the status of the refusal."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print(f"{SCRIPT_NAME}: FALHOU: --selftest não rodou o selftest "
              "(o main não o despachou ou recusou os argumentos)", file=sys.stderr)
        sys.exit(1)


def _wiring_mismatch():
    """Reads this file with ast. Returns None when the wiring is the expected one, else the reason:
    (1) exactly one top-level `if __name__ == "__main__"` block, equal to _MAIN_BLOCK_SOURCE, so the
    guard is a direct statement on the normal exit and on the SystemExit handler; (2) selftest_main()
    calls the control as its first statement."""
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
        return "selftest_main() ausente ou vazio"
    control_call = ast.dump(ast.parse("_selftest_entry_guard_control()").body[0])
    if ast.dump(entries[0].body[0]) != control_call:
        return "selftest_main() não chama o controle como primeira instrução"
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
