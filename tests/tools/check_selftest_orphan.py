#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_selftest_orphan.py - TODO.md item GATE-SELFTEST-ORFAO
# (GODS_LAWS.md L-36/GL-40, L-17).
#
# THE DEFECT THIS CLOSES (achado de 10/09/2026, terceira reprovacao de
# WIN-CROSS-STAGE, por um terceiro revisor independente): uma
# ferramenta com autoteste que NADA MECANICO CHAMA so protege se um
# humano se lembrar de digitar o comando. A classe ja reincidiu QUATRO
# vezes neste repositorio: check_win32_test_link.py (achado na segunda
# reprovacao da mesma fatia), collect_measured.py e
# check_measured_parity.py (achados junto, sem ninguem pedir), e
# tools/win-vm-lab/provar-isolamento.sh (achado na terceira reprovacao
# - o mais grave dos quatro, porque e o autoteste que prova o
# ISOLAMENTO da maquina virtual Windows contra a sessao de trabalho do
# lider, GODS_LAWS.md GL-09/L-50).
#
# A CAUSA RAIZ, apontada pela pesquisa que a lei obriga na terceira
# volta (GODS_LAWS.md L-22/GL-42): o defeito nao e esforco de ninguem,
# e o METODO. O orquestrador declarou, no commit d9bdc2a, "40
# ferramentas tem autoteste, ZERO orfas restantes" - e verdadeiro so
# para tests/tools/, o unico diretorio que aquela varredura manual
# olhou. provar-isolamento.sh mora em tools/win-vm-lab/, fora dali, e
# passou batido - nao por descuido de uma pessoa, mas porque cada
# rodada manual repete o mesmo ponto cego geometrico (um diretorio por
# vez). A cura fecha a CLASSE, varrendo o REPOSITORIO inteiro, nunca
# mais uma instancia.
#
# REFERENCIA LIDA NA PESQUISA (GODS_LAWS.md L-37: para aprender a
# TECNICA, nunca para copiar a implementacao): a convencao de
# autotestes do nucleo do Linux (Documentation/dev-tools/kselftest.rst)
# resolve o mesmo problema de raiz com uma LISTA CENTRAL que vira fonte
# de verdade (o arquivo TEST_LIST/Makefile de cada diretorio) contra a
# qual o runner confere o que existe em disco - o principio geral
# reaproveitado aqui e "nunca confiar em alguem lembrar de registrar
# manualmente", nao o arquivo TEST_LIST em si. Este gate inverte a
# direcao (varre o CODIGO para descobrir o que deveria estar na lista,
# em vez de manter uma lista central escrita a mao) porque o
# TODO.md deste projeto ja pede exatamente isso: "o padrao de codigo
# que declara um autoteste... cruza contra o registro em
# tests/CMakeLists.txt".
#
# O QUE ESTE GATE FAZ: varre TODO o repositorio (git ls-files, tracked
# e untracked-nao-ignorado - mesma convencao de check_spdx.py) por
# arquivo .py/.sh/.ps1, procurando o padrao de CODIGO (nunca o nome do
# arquivo) que o proprio analisador de opcoes do script usa para
# reconhecer --selftest/-SelfTest como argumento de linha de comando -
# ver classify_dispatch_line() abaixo para os tres criterios, um por
# linguagem. Cruza cada ferramenta encontrada contra
# tests/CMakeLists.txt (o unico registro de ctest deste projeto),
# procurando um bloco add_test(...) que cite AO MESMO TEMPO o caminho
# da ferramenta e a flag de autoteste. Imprime SEMPRE as duas
# contagens (declaradas, registradas), mesmo quando batem, e reprova
# nomeando cada orfa (GODS_LAWS.md GL-40: zero e sinal de varredura
# quebrada, nunca "nada para proteger").
#
# CRITERIO POR CODIGO, NAO POR NOME DE ARQUIVO (exigencia do
# team-lead, respondendo exatamente ao jeito como as tres primeiras
# instancias passaram batido - varredura manual por NOME/diretorio).
# Uma linha e classificada como "este script despacha --selftest" so
# quando NAO comeca com o marcador de comentario da linguagem (`#`
# tanto em Python quanto em sh/PowerShell) E contem o literal
# ENTRE ASPAS "--selftest"/'--selftest' (Python/sh) ou o parametro
# `[switch]$SelfTest` (PowerShell) numa forma que so aparece em codigo
# de despacho real, nunca em prosa. Ver classify_dispatch_line() para
# o texto exato de cada um dos tres criterios.
#
# FALSOS POSITIVOS MEDIDOS NA ARVORE REAL EM 10/09/2026 (nao supostos -
# ver selftest_measured_false_positive_count_on_real_tree() abaixo,
# que roda o MESMO discover_declared_tools() deste gate contra o
# working tree de verdade dentro do proprio --selftest): ZERO. A
# arvore tem documentacao (.md), o proprio tests/CMakeLists.txt,
# tests/parity_aliases.txt, fixtures C++ (tests/preci_fixtures/) e
# .github/workflows/ci.yml mencionando "--selftest" em prosa ou como
# CHAMADOR (nunca como declarante) - nenhum e .py/.sh/.ps1 exceto os
# arquivos que genuinamente despacham a flag, entao o filtro de
# extensao already exclui a maior parte, e nenhuma linha de comentario
# dentro dos arquivos .py/.sh/.ps1 remanescentes casa com os criterios
# de codigo acima (medido por grep dedicado antes de escrever este
# gate).
#
# O QUE ESTE GATE NAO PEGA (declarado, GODS_LAWS.md GL-40 aplicado ao
# proximo leitor, nao so ao lider):
#
#   * Um script cujo autoteste sempre roda incondicionalmente (sem
#     flag nenhuma para esquecer - ex.: tools/ci/check-pkgconfig-
#     installed.ps1, que chama Invoke-SelfTest() sem nenhum parametro
#     [switch]$SelfTest correspondente). Fora de escopo por desenho:
#     esse script nao tem "modo esquecivel", so tem um modo.
#   * Uma forma de despacho nova que nenhum dos padroes hoje
#     conhecidos cobre (ex.: argparse.add_argument("--selftest", ...)
#     em vez de comparacao manual de sys.argv - nenhum script deste
#     projeto usa essa forma hoje, medido). O dia que um script usar
#     essa forma, este gate para de ve-lo ate alguem ensinar o
#     detector - exatamente o tipo de ponto cego que este gate existe
#     para reduzir, nao eliminar por completo.
#   * Registro em qualquer lugar que NAO seja tests/CMakeLists.txt
#     (ex.: um passo cru de shell em .github/workflows/ci.yml que
#     chama --selftest fora do ctest). O unico registro que CONTA para
#     este projeto e uma entrada de `ctest -N` - ver TODO.md's own
#     PARITY-GATE decision sobre os dez gates Windows que so existiam
#     como passo cru de CI e por isso eram invisiveis.
#
# EXCECOES DECLARADAS (tests/tools/selftest_orphan_exceptions.txt,
# mesma forma/regra-da-morte de tests/lib_source_exceptions.txt e
# tests/parity_absences.txt): uma orfa que nao pode entrar no ctest
# HOJE por decisao de escopo de outro item (ex.: check_plan_scope_
# diff.py, ja reservado ao item PLAN-SCOPE-COLUMNS) nunca vira silencio
# - vira linha, com motivo e item TODO aberto, impressa em toda rodada.
# Uma excecao cujo alvo deixa de estar orfao (foi registrado de
# verdade, ou sumiu) e' OBSOLETA e reprova ate a linha ser apagada -
# nunca fica esquecida depois de resolvida.
#
# Usage:
#   check_selftest_orphan.py --check <repo-root-directory>
#   check_selftest_orphan.py --selftest

import ast
import contextlib
import io
import os
import re
import subprocess
import sys
import tempfile
from itertools import zip_longest

import cmake_lexer

SCRIPT_NAME = "check_selftest_orphan.py"

_CANDIDATE_SUFFIXES = (".py", ".sh", ".ps1")

_PS1_SWITCH_RE = re.compile(r"\[switch\]\s*\$self[Tt]est\b", re.IGNORECASE)


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


# --- language classification ------------------------------------------


def language_for_path(relpath):
    if relpath.endswith(".py"):
        return "py"
    if relpath.endswith(".sh"):
        return "sh"
    if relpath.endswith(".ps1"):
        return "ps1"
    return None


def flag_for_language(language):
    return "-SelfTest" if language == "ps1" else "--selftest"


# --- per-language dispatch detection (GODS_LAWS.md GL-17: uma funcao, uma
# linguagem, nunca uma regex universal tentando cobrir as tres) -------


def _python_line_dispatches(stripped):
    if '"--selftest"' not in stripped and "'--selftest'" not in stripped:
        return False
    # Toda forma observada neste projeto compara o literal contra
    # sys.argv/args (==), ou o testa por pertencimento (in) ou prefixo
    # (.startswith(); nenhum script hoje usa esta ultima, mas a
    # inclusao e barata e documentada acima como ponto cego reduzido).
    # Uma linha so com o literal entre aspas, sem nenhum destes tres,
    # e prosa (ex.: um docstring citando o comando de uso) - nunca
    # despacho real.
    return ("==" in stripped) or (".startswith(" in stripped) or (" in " in stripped)


def _shell_line_dispatches(stripped):
    # Rotulo de `case`: "--selftest)" - a forma que provar-isolamento.sh
    # e check_win32_test_link.py (portado) usam.
    if re.match(r"^--selftest\)", stripped):
        return True
    # Teste de igualdade: `[ "$1" = "--selftest" ]` / `[ "${1:-}" =
    # "--selftest" ]` - a forma que check_exports.sh/check_port_
    # privacy.sh usam. Exige o literal ENTRE ASPAS seguido de `=` na
    # mesma linha (nunca so o literal solto, que apareceria tambem
    # numa linha de uso/echo como "Uso: ... | --selftest").
    if '"--selftest"' in stripped and re.search(r"=\s*\"--selftest\"", stripped):
        return True
    return False


def _ps1_line_dispatches(stripped):
    return bool(_PS1_SWITCH_RE.search(stripped))


_DISPATCH_FUNCS = {
    "py": _python_line_dispatches,
    "sh": _shell_line_dispatches,
    "ps1": _ps1_line_dispatches,
}


def file_declares_own_selftest(language, text):
    dispatch_func = _DISPATCH_FUNCS[language]
    for raw_line in text.splitlines():
        stripped = raw_line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        if dispatch_func(stripped):
            return True
    return False


# --- pure discovery over an in-memory file map (used by both real_main
# and --selftest, so the exact same code path is what is proven) ------


def discover_declared_tools(file_texts):
    """file_texts: dict[relpath] -> text (candidatos ja filtrados por
    extensao, ou nao - filtra aqui tambem, por seguranca). Returns a
    sorted list of (relpath, language, flag)."""
    declared = []
    for relpath, text in file_texts.items():
        language = language_for_path(relpath)
        if language is None:
            continue
        if text is None:
            continue
        if file_declares_own_selftest(language, text):
            declared.append((relpath, language, flag_for_language(language)))
    declared.sort(key=lambda item: item[0])
    return declared


# --- add_test(...) block extraction (paren-balanced, quote-aware: um
# caminho jamais tem parenteses, mas a contagem respeita aspas mesmo
# assim para nunca confundir um generator-expression $<...> com um
# parenteses de verdade por acidente futuro) --------------------------


def extract_add_test_blocks(cmake_text):
    """CLAIM-CITATIONS sub-fatia E1b (docs/plano-w7c-adendo-revalidacao.
    md sec. 3.E, decisao D-A8): comentario removido primeiro, via
    cmake_lexer.strip_comments() (E0), antes de procurar "add_test(" -
    o defeito que isto fecha era VERDE FALSO: uma ferramenta orfa
    passava por "registrada" porque o texto "add_test(...)" da
    registracao morava dentro de um comentario de bloco (#[[ ... ]]),
    e o scanner antigo (paren-balanceado sobre o texto CRU, sem
    nenhuma nocao de comentario) achava o bloco do mesmo jeito.
    A contagem de profundidade de parenteses continua respeitando
    aspas (uma string pode ter "(" sem fechar) - isso nunca mudou."""
    stripped_text = cmake_lexer.strip_comments(cmake_text)
    blocks = []
    marker = "add_test("
    idx = 0
    while True:
        pos = stripped_text.find(marker, idx)
        if pos == -1:
            break
        start = pos + len(marker)
        depth = 1
        i = start
        in_string = False
        while i < len(stripped_text) and depth > 0:
            ch = stripped_text[i]
            if ch == '"' and (i == 0 or stripped_text[i - 1] != "\\"):
                in_string = not in_string
            elif not in_string:
                if ch == "(":
                    depth += 1
                elif ch == ")":
                    depth -= 1
            i += 1
        blocks.append(stripped_text[start : i - 1])
        idx = i
    return blocks


def match_key_for(relpath):
    """Ultimos dois componentes do caminho (dir-pai/nome-de-arquivo),
    para distinguir dois scripts de mesmo basename em diretorios
    diferentes - nunca so o basename, que colidiria."""
    parts = relpath.split("/")
    if len(parts) >= 2:
        return parts[-2] + "/" + parts[-1]
    return parts[-1]


def block_registers_tool(block_text, relpath, flag):
    key = match_key_for(relpath)
    if key not in block_text:
        return False
    return flag.lower() in block_text.lower()


# --- pure evaluation (o que --selftest exercita em vermelho e verde) --


def find_orphans(declared_tools, cmake_text):
    blocks = extract_add_test_blocks(cmake_text)
    orphans = []
    for relpath, _language, flag in declared_tools:
        if not any(block_registers_tool(block, relpath, flag) for block in blocks):
            orphans.append((relpath, flag))
    return orphans


# --- real mode -----------------------------------------------------------


def git_ls_files_z(root, extra_args):
    try:
        proc = subprocess.run(
            ["git", "-C", root, "ls-files", "-z", *extra_args],
            capture_output=True,
            check=False,
        )
    except OSError:
        # SELFTEST-PULO-ENGOLE-VERDE: sem binario git no PATH a arvore nao e
        # medida; o chamador declara PULADO. Nunca um traceback.
        return [], False
    if proc.returncode != 0:
        return [], False
    raw = proc.stdout
    if not raw:
        return [], True
    if raw.endswith(b"\0"):
        raw = raw[:-1]
    encoding = sys.getfilesystemencoding()
    paths = [chunk.decode(encoding, errors="surrogateescape") for chunk in raw.split(b"\0")]
    return paths, True


def scanned_paths(root):
    """Mesma convencao de check_spdx.py: tracked + untracked-nao-
    ignorado, nunca so tracked (um arquivo novo com --selftest, ainda
    nao commitado, e exatamente o caso que este gate precisa pegar
    ANTES do commit, nao depois)."""
    tracked, ok = git_ls_files_z(root, [])
    if not ok:
        return [], False
    untracked, ok = git_ls_files_z(root, ["--others", "--exclude-standard"])
    if not ok:
        return [], False
    return tracked + untracked, True


def split_directory_symlinks(root, paths):
    """Separa os vinculos simbolicos para DIRETORIO: open() os recusa e um
    diretorio nao e arquivo a julgar, entao saem da varredura e sao
    contados (o portao declara a contagem). Vinculo para ARQUIVO ou
    quebrado continua na lista e e lido como antes. Retorna
    (caminhos_que_ficam, quantos_vinculos_para_diretorio_sairam)."""
    kept = []
    dir_links = 0
    for relpath in paths:
        full = os.path.join(root, *relpath.split("/"))
        if os.path.islink(full) and os.path.isdir(full):
            dir_links += 1
            continue
        kept.append(relpath)
    return kept, dir_links


def read_text_lenient(path):
    try:
        with open(path, "r", encoding="utf-8", errors="surrogateescape") as handle:
            return handle.read()
    except OSError:
        return None


# --- declared exceptions (tests/tools/selftest_orphan_exceptions.txt,
# mesma forma e mesma regra de morte de tests/lib_source_exceptions.txt
# e tests/parity_absences.txt - GODS_LAWS.md GL-40: uma orfa que nao
# pode entrar na suite hoje por decisao de escopo de outro item nunca
# vira silencio, vira LINHA, com motivo e dono, e essa linha morre
# sozinha (reprova) no dia em que deixar de ser verdadeira) ----------


def parse_exceptions_text(text):
    """Retorna (dict[relpath] -> (motivo, item), lista de erros de
    forma). Nunca lanca - forma invalida vira erro reportado, nunca
    excecao Python nem pulo calado."""
    exceptions = {}
    errors = []
    for line_no, raw_line in enumerate(text.splitlines(), start=1):
        stripped = raw_line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        parts = stripped.split("|")
        if len(parts) != 3:
            errors.append(f"linha {line_no}: esperava 3 campos separados por '|', veio {stripped!r}")
            continue
        relpath, reason, item = (p.strip() for p in parts)
        if not relpath or not reason or not item:
            errors.append(f"linha {line_no}: campo vazio em {stripped!r}")
            continue
        if relpath in exceptions:
            errors.append(f"linha {line_no}: '{relpath}' ja aparece antes neste arquivo (duplicata)")
            continue
        exceptions[relpath] = (reason, item)
    return exceptions, errors


# Separa os orfaos em (exceptions_aplicadas, orfaos_reais,
# excecoes_obsoletas). Uma excecao so e' "aplicada" quando o caminho
# dela esta de fato entre os orfaos desta rodada; qualquer entrada do
# arquivo de excecoes que NAO esteja mais entre os orfaos (a
# ferramenta sumiu, parou de declarar autoteste, OU foi registrada de
# verdade) e' reportada como obsoleta e reprova - a mesma "regra da
# morte" que tests/parity_absences.txt ja aplica a suas proprias
# linhas.
def apply_exceptions(orphans, exceptions):
    orphan_paths = {relpath for relpath, _flag in orphans}
    applied = []
    remaining = []
    for relpath, flag in orphans:
        if relpath in exceptions:
            applied.append((relpath, flag, exceptions[relpath]))
        else:
            remaining.append((relpath, flag))
    stale = [relpath for relpath in exceptions if relpath not in orphan_paths]
    return applied, remaining, stale


def real_main(args):
    if len(args) != 1:
        fail("usage: check_selftest_orphan.py --check <repo-root-directory>")
    root = args[0]

    all_paths, ok = scanned_paths(root)
    if not ok:
        fail(f"'git ls-files' falhou em '{root}' (nao e repositorio git, ou git indisponivel)")

    all_paths, dir_links = split_directory_symlinks(root, all_paths)
    if dir_links:
        print(f"{SCRIPT_NAME}: {dir_links} vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)")

    if not all_paths:
        fail("varredura vazia: 0 arquivos rastreados ou nao-rastreados - GODS_LAWS.md GL-40")

    candidate_paths = [p for p in all_paths if p.endswith(_CANDIDATE_SUFFIXES)]

    file_texts = {}
    for relpath in candidate_paths:
        file_texts[relpath] = read_text_lenient(os.path.join(root, relpath))

    declared_tools = discover_declared_tools(file_texts)

    print(
        f"{SCRIPT_NAME}: {len(all_paths)} arquivo(s) varrido(s) no total, "
        f"{len(candidate_paths)} candidato(s) .py/.sh/.ps1, "
        f"{len(declared_tools)} ferramenta(s) com autoteste proprio declarado"
    )

    if not declared_tools:
        fail(
            "varredura vazia: nenhuma ferramenta com --selftest/-SelfTest proprio encontrada - "
            "GODS_LAWS.md GL-40, isto e sinal de detector quebrado, nunca 'nada para proteger' "
            "(este repositorio tem ferramentas com autoteste conhecidas)"
        )

    cmake_path = os.path.join(root, "tests", "CMakeLists.txt")
    cmake_text = read_text_lenient(cmake_path)
    if cmake_text is None:
        fail(f"nao foi possivel ler '{cmake_path}' - o unico registro de ctest deste projeto")

    orphans = find_orphans(declared_tools, cmake_text)
    registered_count = len(declared_tools) - len(orphans)

    print(
        f"{SCRIPT_NAME}: {registered_count} registrada(s) em tests/CMakeLists.txt "
        f"(add_test citando o caminho E a flag de autoteste), {len(orphans)} orfa(s) antes de excecoes"
    )

    exceptions_path = os.path.join(root, "tests", "tools", "selftest_orphan_exceptions.txt")
    exceptions_text = read_text_lenient(exceptions_path)
    if exceptions_text is None:
        fail(f"nao foi possivel ler '{exceptions_path}' - deve existir, mesmo vazio de linhas de dados")

    exceptions, parse_errors = parse_exceptions_text(exceptions_text)
    if parse_errors:
        print(f"{SCRIPT_NAME}: REPROVADO ({len(parse_errors)} erro(s) de forma em selftest_orphan_exceptions.txt):", file=sys.stderr)
        for error in parse_errors:
            print(f"  - {error}", file=sys.stderr)
        sys.exit(1)

    applied, remaining, stale = apply_exceptions(orphans, exceptions)

    print(f"{SCRIPT_NAME}: {len(exceptions)} excecao(oes) declarada(s) em selftest_orphan_exceptions.txt, {len(applied)} aplicada(s), {len(stale)} obsoleta(s)")
    for relpath, _flag, (reason, item) in applied:
        print(f"  - EXCECAO aplicada: {relpath} (item {item}): {reason}")

    if stale:
        print(f"{SCRIPT_NAME}: REPROVADO ({len(stale)} excecao(oes) obsoleta(s) - a ferramenta ja nao esta orfa ou ja nao existe/declara autoteste, apague a linha):", file=sys.stderr)
        for relpath in stale:
            print(f"  - {relpath}", file=sys.stderr)
        sys.exit(1)

    if remaining:
        print(f"{SCRIPT_NAME}: REPROVADO ({len(remaining)} orfa(s) sem excecao declarada):", file=sys.stderr)
        for relpath, flag in remaining:
            print(f"  - {relpath} declara {flag} no proprio analisador, mas nenhum add_test() "
                  f"em tests/CMakeLists.txt cita ambos, e nenhuma linha em selftest_orphan_exceptions.txt "
                  f"a cobre", file=sys.stderr)
        sys.exit(1)

    print(
        f"{SCRIPT_NAME}: {len(declared_tools)} ferramenta(s) com autoteste - "
        f"{registered_count} registrada(s), {len(applied)} sob excecao declarada, 0 orfa(s) sem dono"
    )


# --- fixtures and controls for --selftest -----------------------------


_PY_DISPATCH_BODY = (
    'import sys\n'
    'def main():\n'
    '    args = sys.argv[1:]\n'
    '    if args and args[0] == "--selftest":\n'
    '        print("selftest ok")\n'
    'if __name__ == "__main__":\n'
    '    main()\n'
)

_SH_DISPATCH_BODY = (
    '#!/usr/bin/env bash\n'
    'if [ "${1:-}" = "--selftest" ]; then\n'
    '  echo selftest ok\n'
    'fi\n'
)

_PS1_DISPATCH_BODY = (
    'param(\n'
    '    [Parameter(ParameterSetName = "SelfTest")][switch]$SelfTest\n'
    ')\n'
    'if ($SelfTest) { "selftest ok" }\n'
)


def selftest_positive_control_registered_tools_no_orphans():
    declared = discover_declared_tools(
        {
            "tests/tools/fake_check.py": _PY_DISPATCH_BODY,
            "tools/fake_check.sh": _SH_DISPATCH_BODY,
            "tools/ci/fake-check-win.ps1": _PS1_DISPATCH_BODY,
        }
    )
    if len(declared) != 3:
        print(f"selftest: controle POSITIVO FALHOU (esperava 3 ferramentas declaradas, veio {declared})", file=sys.stderr)
        return False
    cmake_text = (
        'add_test(\n'
        '    NAME fake_check_selftest\n'
        '    COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tools/fake_check.py" --selftest\n'
        ')\n'
        'add_test(\n'
        '    NAME fake_check_sh_selftest\n'
        '    COMMAND "${PROJECT_SOURCE_DIR}/tools/fake_check.sh" --selftest\n'
        ')\n'
        'add_test(\n'
        '    NAME fake_check_win_selftest\n'
        '    COMMAND "${GLINTFX_PWSH_EXECUTABLE}" -NoProfile -File\n'
        '        "${PROJECT_SOURCE_DIR}/tools/ci/fake-check-win.ps1" -SelfTest\n'
        ')\n'
    )
    orphans = find_orphans(declared, cmake_text)
    if orphans:
        print(f"selftest: controle POSITIVO FALHOU (esperava zero orfas, veio {orphans})", file=sys.stderr)
        return False
    print("selftest: controle POSITIVO OK (tres linguagens, tres registros, zero orfas)")
    return True


# VERMELHO - o defeito real das quatro instancias: a ferramenta
# declara --selftest no proprio codigo, mas tests/CMakeLists.txt nunca
# a cita. Precisa reprovar E nomear o caminho exato.
def selftest_orphan_reproves_by_name():
    declared = discover_declared_tools({"tools/orphan/never_called.sh": _SH_DISPATCH_BODY})
    cmake_text = "add_test(\n    NAME something_else\n    COMMAND some_other_tool\n)\n"
    orphans = find_orphans(declared, cmake_text)
    if not orphans:
        print("selftest: VERMELHO FALHOU (orfa deveria ter sido reprovada)", file=sys.stderr)
        return False
    if orphans[0][0] != "tools/orphan/never_called.sh":
        print(f"selftest: VERMELHO FALHOU (nao nomeou o caminho certo): {orphans}", file=sys.stderr)
        return False
    print(f"selftest: VERMELHO OK (orfa pega e nomeada): {orphans}")
    return True


# Controle: um add_test() cita o caminho certo mas SEM a flag de
# autoteste (ex.: so a invocacao REAL, sem --selftest) - continua orfa,
# nao pode ser confundido com registro.
def selftest_path_without_flag_still_orphan():
    declared = discover_declared_tools({"tests/tools/only_real_mode.py": _PY_DISPATCH_BODY})
    cmake_text = (
        'add_test(\n'
        '    NAME only_real_mode_test\n'
        '    COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tools/only_real_mode.py" "${PROJECT_SOURCE_DIR}"\n'
        ')\n'
    )
    orphans = find_orphans(declared, cmake_text)
    if not orphans:
        print("selftest: controle SEM-FLAG FALHOU (registro sem --selftest nao deveria contar como registrado)", file=sys.stderr)
        return False
    print(f"selftest: controle SEM-FLAG OK (caminho citado sem a flag continua orfao): {orphans}")
    return True


# Controle: dois scripts de MESMO basename em diretorios diferentes -
# match_key_for() usa os dois ultimos componentes exatamente para nao
# confundir um com o outro.
def selftest_same_basename_different_dir_not_confused():
    declared = discover_declared_tools(
        {
            "tools/a/check_thing.sh": _SH_DISPATCH_BODY,
            "tools/b/check_thing.sh": _SH_DISPATCH_BODY,
        }
    )
    cmake_text = (
        'add_test(\n'
        '    NAME a_selftest\n'
        '    COMMAND "${PROJECT_SOURCE_DIR}/tools/a/check_thing.sh" --selftest\n'
        ')\n'
    )
    orphans = find_orphans(declared, cmake_text)
    orphan_paths = [p for p, _flag in orphans]
    if orphan_paths != ["tools/b/check_thing.sh"]:
        print(f"selftest: controle MESMO-BASENAME FALHOU (esperava so tools/b orfao): {orphans}", file=sys.stderr)
        return False
    print("selftest: controle MESMO-BASENAME OK (a/check_thing.sh registrado reconhecido, b/check_thing.sh orfao pego, sem confundir os dois)")
    return True


# Controle NUNCA-POR-COMENTARIO (o requisito central do team-lead:
# criterio e por CODIGO, nunca documentacao/nome): um comentario que
# MENCIONA --selftest em prosa, sem nenhum despacho real, nao pode
# fazer um arquivo ser classificado como ferramenta.
def selftest_comment_only_mention_never_flagged():
    py_comment_only = (
        '#!/usr/bin/env python3\n'
        '# Uso:\n'
        '#   this_tool.py --check <root>\n'
        '#   this_tool.py --selftest\n'
        '#\n'
        '# --selftest ainda nao foi implementado.\n'
        'import sys\n'
        'print("apenas um script comum, sem despacho de --selftest")\n'
    )
    sh_usage_banner_only = (
        '#!/usr/bin/env bash\n'
        'echo "Uso: $0 --dominio <nome> | --selftest" >&2\n'
        'exit 2\n'
    )
    declared = discover_declared_tools(
        {
            "tools/doc_only.py": py_comment_only,
            "tools/usage_banner_only.sh": sh_usage_banner_only,
        }
    )
    if declared:
        print(f"selftest: controle NUNCA-POR-COMENTARIO FALHOU (nao deveria classificar nada): {declared}", file=sys.stderr)
        return False
    print("selftest: controle NUNCA-POR-COMENTARIO OK (mencao em comentario/banner de uso nunca vira ferramenta)")
    return True


# VERMELHO (piso de varredura vazia, GODS_LAWS.md GL-40): zero
# candidatos .py/.sh/.ps1 no mapa de arquivos - discover_declared_
# tools() tem que devolver lista vazia (o piso em si vive em real_main,
# testado separadamente pela leitura do codigo - aqui prova-se que a
# funcao pura nao inventa ferramenta do nada).
def selftest_empty_file_map_yields_zero_declared():
    declared = discover_declared_tools({})
    if declared:
        print(f"selftest: VERMELHO#2 FALHOU (mapa vazio deveria devolver zero ferramentas): {declared}", file=sys.stderr)
        return False
    print("selftest: VERMELHO#2 OK (mapa de arquivos vazio nao inventa ferramenta)")
    return True


# Controle: arquivo que NAO e .py/.sh/.ps1 (ex.: .md ou .cpp) contendo
# o literal --selftest em qualquer forma nunca e candidato - o filtro
# de extensao e a primeira linha de defesa contra documentacao/CI/
# fixtures.
def selftest_non_candidate_extension_ignored():
    declared = discover_declared_tools(
        {
            "docs/algum-plano.md": 'Rode `ferramenta.py --selftest` antes do push.\nif args[0] == "--selftest":\n',
            "tests/some_test.cpp": 'const char* flag = "--selftest";\n',
        }
    )
    if declared:
        print(f"selftest: controle EXTENSAO FALHOU (arquivo .md/.cpp nao e candidato): {declared}", file=sys.stderr)
        return False
    print("selftest: controle EXTENSAO OK (.md e .cpp nunca viram candidato, so .py/.sh/.ps1)")
    return True


# Controle add_test(...) com parenteses aninhados na mesma chamada
# (generator expression $<TARGET_FILE:x> nao tem parenteses de
# verdade, mas outra chamada pode legitimamente ter um argumento entre
# parenteses de CMake - prova que o extrator conta profundidade e para
# no fechamento certo, nao no primeiro ')' que aparecer).
def selftest_nested_parens_in_add_test_handled():
    cmake_text = (
        'add_test(NAME x COMMAND foo bar(baz) qux)\n'
        'add_test(\n'
        '    NAME real_selftest\n'
        '    COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tools/nested.py" --selftest\n'
        ')\n'
    )
    declared = discover_declared_tools({"tools/nested.py": _PY_DISPATCH_BODY})
    orphans = find_orphans(declared, cmake_text)
    if orphans:
        print(f"selftest: controle PARENTESES-ANINHADOS FALHOU: {orphans}", file=sys.stderr)
        return False
    blocks = extract_add_test_blocks(cmake_text)
    if len(blocks) != 2:
        print(f"selftest: controle PARENTESES-ANINHADOS FALHOU (esperava 2 blocos, veio {len(blocks)}): {blocks}", file=sys.stderr)
        return False
    print("selftest: controle PARENTESES-ANINHADOS OK (extrator para no fechamento certo, 2 blocos distintos)")
    return True


# CLAIM-CITATIONS sub-fatia E1b (docs/plano-w7c-adendo-revalidacao.md
# sec. 3.E): o VERDE FALSO real que extract_add_test_blocks() consumir
# cmake_lexer.strip_comments() (E0) fecha. ANTES da E1b, este controle
# passava (a ferramenta parecia registrada porque o texto "add_test(
# NAME comentado_test ...)" morava dentro de um comentario de bloco
# #[[ ]], e o scanner antigo nao pulava comentario nenhum) - e' o
# proprio verde falso que a tabela da secao 3.E do adendo descreve.
# DEPOIS, tem de reprovar como orfao (a citacao de registro dentro do
# comentario nao conta mais).
def selftest_registration_inside_bracket_comment_still_orphan():
    cmake_text = (
        "#[[\n"
        "add_test(\n"
        "    NAME comentado_selftest\n"
        "    COMMAND \"${CMAKE_CURRENT_SOURCE_DIR}/tools/comentado.py\" --selftest\n"
        ")\n"
        "]]\n"
        "add_test(\n"
        "    NAME outro_selftest\n"
        "    COMMAND \"${CMAKE_CURRENT_SOURCE_DIR}/tools/outro.py\" --selftest\n"
        ")\n"
    )
    declared = discover_declared_tools(
        {
            "tools/comentado.py": _PY_DISPATCH_BODY,
            "tools/outro.py": _PY_DISPATCH_BODY,
        }
    )
    orphans = find_orphans(declared, cmake_text)
    orphan_paths = [p for p, _flag in orphans]
    if orphan_paths != ["tools/comentado.py"]:
        print(
            f"selftest: REGISTRO-DENTRO-DE-COMENTARIO FALHOU (esperava so' tools/comentado.py orfao, "
            f"registro dentro de #[[ ]] nao pode contar): {orphans}",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: REGISTRO-DENTRO-DE-COMENTARIO OK (add_test dentro de #[[ ]] nao registra mais - "
        f"orfao pego e nomeado): {orphans}"
    )
    return True


# MEDIDO, NUNCA SUPOSTO: roda o discover_declared_tools() de verdade
# (mesmo caminho de codigo do real_main) contra o working tree real
# deste repositorio, e verifica que zero arquivo fora de tests/tools/,
# tools/, tools/ci/ e tools/win-vm-lab/ e classificado - ou seja, que
# nenhum .md/.txt/.yml/.cpp (ja filtrados por extensao) e, mais
# importante, nenhum .py/.sh/.ps1 SEM despacho real (fixtures,
# scripts de instalacao, diagnostico) e classificado por engano. Pula,
# declarado e contado (nunca calado), quando `git` nao funciona neste
# ambiente (ex.: arvore extraida sem historico) - a MESMA convencao de
# skip declarado que check_spdx.py/check_dup_laws.py ja usam para
# controles que precisam de um repositorio git de verdade.
def selftest_measured_false_positive_count_on_real_tree():
    here = os.path.dirname(os.path.abspath(__file__))
    repo_root = os.path.abspath(os.path.join(here, "..", ".."))
    all_paths, ok = scanned_paths(repo_root)
    all_paths, _dir_links = split_directory_symlinks(repo_root, all_paths)
    if not ok or not all_paths:
        print("selftest: controle MEDIDO-ARVORE-REAL PULADO (sem repositorio git utilizavel aqui - declarado, nao calado)")
        return SELFTEST_SKIPPED
    candidate_paths = [p for p in all_paths if p.endswith(_CANDIDATE_SUFFIXES)]
    file_texts = {p: read_text_lenient(os.path.join(repo_root, p)) for p in candidate_paths}
    declared = discover_declared_tools(file_texts)
    # Diretorios onde uma ferramenta com autoteste de verdade mora
    # legitimamente neste projeto - lista MEDIDA em 10/09/2026 (tests/
    # container/, tests/tools/, tools/, tools/ci/, tools/win-vm-lab/),
    # nao uma verdade fixa "por definicao": e um retrato da arvore
    # naquela data, e a arvore cresce. tests/container/ entrou nela em
    # 11/09/2026, menos de 24h depois da medicao anterior, quando a
    # fatia 1 criou tests/container/exec_fixture.sh - uma ferramenta
    # legitima fora dos quatro diretorios de entao. Um achado FORA
    # desta lista e UMA DE DUAS COISAS, nunca presumida sem checar
    # qual: (a) falso positivo do detector (comentario/banner que
    # parece despacho de flag, ver os selftests acima), ou (b) um
    # diretorio novo e legitimo que a lista ainda nao capturou. O
    # conserto do caso (b) e ACRESCENTAR o diretorio aqui, com a data,
    # nunca silenciar ou alargar o controle para aceitar qualquer
    # caminho - isso mataria o proprio proposito dele, que e pegar o
    # caso (a).
    allowed_prefixes = ("tests/container/", "tests/tools/", "tools/")
    false_positives = [relpath for relpath, _lang, _flag in declared if not relpath.startswith(allowed_prefixes)]
    print(
        f"selftest: controle MEDIDO-ARVORE-REAL: {len(candidate_paths)} candidato(s) .py/.sh/.ps1 "
        f"na arvore real, {len(declared)} classificado(s) como ferramenta com autoteste proprio, "
        f"{len(false_positives)} falso(s) positivo(s) fora de {', '.join(allowed_prefixes)}"
    )
    if false_positives:
        print(
            "selftest: controle MEDIDO-ARVORE-REAL FALHOU "
            f"(achado fora da lista permitida {allowed_prefixes}): {false_positives}. "
            "Isto significa UMA DE DUAS COISAS - (a) falso positivo do detector "
            "(ferramenta classificada por engano, corrija discover_declared_tools), ou "
            "(b) diretorio novo e legitimo (acrescente-o a allowed_prefixes, com a data, "
            "neste arquivo). NUNCA alargue allowed_prefixes para um prefixo generico so "
            "para silenciar isto - o controle existe para pegar o caso (a).",
            file=sys.stderr,
        )
        return False
    return True


# Controle: uma excecao valida (o caminho esta genuinamente entre os
# orfaos) e' aplicada e some da lista de "orfaos sem dono".
def selftest_exception_applied_removes_from_remaining():
    orphans = [("tests/tools/check_plan_scope_diff.py", "--selftest")]
    exceptions, errors = parse_exceptions_text(
        "tests/tools/check_plan_scope_diff.py|motivo de teste|PLAN-SCOPE-COLUMNS\n"
    )
    if errors:
        print(f"selftest: controle EXCECAO-APLICADA FALHOU (parse nao deveria ter erro): {errors}", file=sys.stderr)
        return False
    applied, remaining, stale = apply_exceptions(orphans, exceptions)
    if len(applied) != 1 or remaining or stale:
        print(f"selftest: controle EXCECAO-APLICADA FALHOU: applied={applied} remaining={remaining} stale={stale}", file=sys.stderr)
        return False
    print("selftest: controle EXCECAO-APLICADA OK (orfao coberto por excecao sai de 'sem dono')")
    return True


# VERMELHO - excecao OBSOLETA: o arquivo de excecoes cita um caminho
# que NAO esta mais entre os orfaos (foi registrado de verdade, ou
# deixou de existir/declarar autoteste) - tem que reprovar, nunca
# ficar esquecida.
def selftest_stale_exception_reproves():
    orphans = []  # nada orfao nesta rodada - a ferramenta foi registrada
    exceptions, _errors = parse_exceptions_text(
        "tests/tools/algo_ja_registrado.py|motivo velho|ALGUM-ITEM\n"
    )
    applied, remaining, stale = apply_exceptions(orphans, exceptions)
    if not stale:
        print("selftest: VERMELHO EXCECAO-OBSOLETA FALHOU (deveria ter marcado a excecao como obsoleta)", file=sys.stderr)
        return False
    if stale != ["tests/tools/algo_ja_registrado.py"]:
        print(f"selftest: VERMELHO EXCECAO-OBSOLETA FALHOU (nome errado): {stale}", file=sys.stderr)
        return False
    print(f"selftest: VERMELHO EXCECAO-OBSOLETA OK (excecao morta pega e nomeada): {stale}")
    return True


# Controle: excecao mal formada (numero errado de campos separados por
# '|', ou campo vazio) reprova na LEITURA, nunca vira excecao valida
# por acidente de parsing tolerante.
def selftest_malformed_exception_line_reproves():
    _exceptions, errors = parse_exceptions_text("caminho/sem/motivo/nem/item\n")
    if not errors:
        print("selftest: controle EXCECAO-MALFORMADA FALHOU (linha sem 3 campos deveria reprovar o parse)", file=sys.stderr)
        return False
    _exceptions2, errors2 = parse_exceptions_text("caminho/ok.py||ITEM\n")
    if not errors2:
        print("selftest: controle EXCECAO-MALFORMADA FALHOU (motivo vazio deveria reprovar o parse)", file=sys.stderr)
        return False
    print(f"selftest: controle EXCECAO-MALFORMADA OK (forma invalida sempre reportada, nunca engolida): {errors} / {errors2}")
    return True


# --- GATE-SYMLINK-ENUMERATION: controles de vinculo simbolico ----------
# Mesma forma dos controles de check_law_prefix.py (bb8ed692): alvo
# relativo ao diretorio do vinculo, tipo declarado (target_is_directory),
# e pulo DECLARADO com contagem quando o SO nao deixa criar vinculo.


def _symlink_or_skip(target, link, is_dir):
    """Cria link -> target com alvo relativo ao diretorio do proprio link.
    Retorna False quando o SO recusa vinculo (sem privilegio): o controle
    vira pulo declarado, nunca silencio."""
    assert os.path.exists(target), "alvo do vinculo nao existe: %s" % target
    rel = os.path.relpath(target, start=os.path.dirname(link))
    try:
        os.symlink(rel, link, target_is_directory=is_dir)
    except (OSError, NotImplementedError) as exc:
        print("selftest: controle de vinculo PULADO (sem privilegio para vinculo simbolico: %s)" % exc)
        return False
    return True


def _repo_with_symlink(tmp, link_name, is_dir):
    """Repo temporario: tools/real.py (ferramenta de verdade) e um vinculo
    rastreado link_name, para diretorio (dirX) ou para o arquivo real.
    Retorna False quando o SO nao deixa criar o vinculo."""
    os.makedirs(os.path.join(tmp, "tools"))
    os.makedirs(os.path.join(tmp, "dirX"))
    with open(os.path.join(tmp, "tools", "real.py"), "w", encoding="utf-8") as handle:
        handle.write(_PY_DISPATCH_BODY)
    target = os.path.join(tmp, "dirX") if is_dir else os.path.join(tmp, "tools", "real.py")
    if not _symlink_or_skip(target, os.path.join(tmp, link_name), is_dir):
        return False
    subprocess.run(["git", "-C", tmp, "init", "-q"], check=True)
    subprocess.run(["git", "-C", tmp, "add", "--", "."], check=True)
    return True


def selftest_symlink_dir_control():
    """SYMLINK-DIR (vermelho antes do filtro): vinculo rastreado com nome
    de fonte (.py) apontando para DIRETORIO sai da varredura e e CONTADO.
    Esperado literal: 1 vinculo fora, so tools/real.py e candidato. Retorna
    None quando o SO recusa vinculo (pulo declarado)."""
    with tempfile.TemporaryDirectory() as tmp:
        if not _repo_with_symlink(tmp, "zz-dlink.py", True):
            return None
        paths, ok = scanned_paths(tmp)
        paths, dir_links = split_directory_symlinks(tmp, paths)
        candidates = sorted(p for p in paths if p.endswith(_CANDIDATE_SUFFIXES))
        if not ok or dir_links != 1 or candidates != ["tools/real.py"]:
            print("selftest: SYMLINK-DIR FALHOU (esperava 1 vinculo para diretorio contado e "
                  "candidatos ['tools/real.py'], veio "
                  "vinculos=%s candidatos=%s)" % (dir_links, candidates), file=sys.stderr)
            return False
    print("selftest: SYMLINK-DIR OK (vinculo para diretorio fora da varredura, contado: 1)")
    return True


def selftest_symlink_file_control():
    """SYMLINK-ARQUIVO (continua lido): vinculo para ARQUIVO nao sai da
    varredura; o texto lido por ele e classificado como ferramenta. Esperado
    literal: 0 vinculos para diretorio, candidatos tools/real.py e
    zz-flink.py. Retorna None quando o SO recusa vinculo."""
    with tempfile.TemporaryDirectory() as tmp:
        if not _repo_with_symlink(tmp, "zz-flink.py", False):
            return None
        paths, ok = scanned_paths(tmp)
        paths, dir_links = split_directory_symlinks(tmp, paths)
        candidates = sorted(p for p in paths if p.endswith(_CANDIDATE_SUFFIXES))
        texts = {p: read_text_lenient(os.path.join(tmp, *p.split("/"))) for p in candidates}
        declared = [relpath for relpath, _lang, _flag in discover_declared_tools(texts)]
        if (not ok or dir_links != 0 or candidates != ["tools/real.py", "zz-flink.py"]
                or declared != ["tools/real.py", "zz-flink.py"]):
            print("selftest: SYMLINK-ARQUIVO FALHOU (esperava 0 vinculos para diretorio e "
                  "['tools/real.py', 'zz-flink.py'] lidos, veio "
                  "vinculos=%s candidatos=%s declarados=%s)" % (dir_links, candidates, declared), file=sys.stderr)
            return False
    print("selftest: SYMLINK-ARQUIVO OK (vinculo para arquivo continua lido e classificado)")
    return True

def selftest_real_run_dir_link():
    """CAMINHO REAL (GL-20): `check_selftest_orphan.py --check <raiz>` por subprocesso, a
    forma que o CMake usa, sobre um repo minimo com um vinculo .py para DIRETORIO. Esperado
    literal: o vinculo sai da varredura e e declarado; so tests/tools/real.py e candidato;
    rc 0. Retorna None quando o SO recusa vinculo (pulo declarado)."""
    with tempfile.TemporaryDirectory() as tmp:
        os.makedirs(os.path.join(tmp, "tests", "tools"))
        os.makedirs(os.path.join(tmp, "tests", "dirX"))
        with open(os.path.join(tmp, "tests", "tools", "real.py"), "w", encoding="utf-8") as handle:
            handle.write(_PY_DISPATCH_BODY)
        with open(os.path.join(tmp, "tests", "CMakeLists.txt"), "w", encoding="utf-8") as handle:
            handle.write('add_test(NAME real_selftest COMMAND python3 '
                         '"${CMAKE_CURRENT_SOURCE_DIR}/tools/real.py" --selftest)\n')
        with open(os.path.join(tmp, "tests", "tools", "selftest_orphan_exceptions.txt"), "w", encoding="utf-8"):
            pass
        if not _symlink_or_skip(os.path.join(tmp, "tests", "dirX"),
                                os.path.join(tmp, "tests", "tools", "zz-dlink.py"), True):
            return None
        subprocess.run(["git", "-C", tmp, "init", "-q"], check=True)
        subprocess.run(["git", "-C", tmp, "add", "--", "."], check=True)
        done = subprocess.run([sys.executable, os.path.abspath(__file__), "--check", tmp],
                              capture_output=True, text=True, check=False)
    lines = (done.stdout + done.stderr).splitlines()
    want = [
        "check_selftest_orphan.py: 1 vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)",
        "check_selftest_orphan.py: 3 arquivo(s) varrido(s) no total, 1 candidato(s) .py/.sh/.ps1, "
        "1 ferramenta(s) com autoteste proprio declarado",
    ]
    if done.returncode != 0 or any(line not in lines for line in want):
        print("selftest: CAMINHO-REAL-VINCULO-DIRETORIO FALHOU (esperava rc 0 e as duas linhas %r; veio rc %d "
              "e saida %r)" % (want, done.returncode, done.stdout + done.stderr), file=sys.stderr)
        return False
    print("selftest: CAMINHO-REAL-VINCULO-DIRETORIO OK (vinculo para diretorio declarado, fora dos candidatos)")
    return True


# SELFTEST-PULO-ENGOLE-VERDE (GL-40): um controle que nao pode rodar aqui devolve
# SELFTEST_SKIPPED, nunca True. O relatorio do --selftest nomeia o pulado como PULADO
# e nao o conta como OK.
SELFTEST_SKIPPED = object()


def _symlink_control_to_named(name, result):
    # SELFTEST-PULO-ENGOLE-VERDE: o mapeamento de um controle de vinculo e puro. Um controle
    # que nao pode rodar (None) vira o sentinela PULADO por identidade, nunca True; True e
    # False passam como estao.
    if result is None:
        return (name, SELFTEST_SKIPPED)
    return (name, result)


SYMLINK_CONTROL_NAMES = (
    "symlink_dir_skips_dir_link",
    "symlink_file_stays_read",
    "real_run_dir_link_declared",
)


def _symlink_controls_to_report(symlink_results, is_posix):
    # GATE-SYMLINK-ENUMERATION (PR #187 rodada 4): funcao pura da montagem dos controles de
    # vinculo. Devolve (named, reprova). named: lista (nome, valor), com None mapeado para o
    # sentinela PULADO por _symlink_control_to_named. reprova: a frase da regra quando TODOS
    # os controles de vinculo ficaram PULADOS num posix; None nos demais casos (parcial ou
    # nao-posix apenas declara o pulado nomeado).
    named = [_symlink_control_to_named(name, result) for name, result in zip(SYMLINK_CONTROL_NAMES, symlink_results)]
    if is_posix and all(result is None for result in symlink_results):
        return named, "REPROVA (TODOS os controles de vinculo PULADOS num Linux: sem prova do GATE-SYMLINK-ENUMERATION)"
    return named, None


def _selftest_symlink_control_mapping():
    # SELFTEST-PULO-ENGOLE-VERDE: None tem de virar SELFTEST_SKIPPED (por identidade), True
    # continua True e False continua False. O mutante "True if ... is None" morre aqui.
    cases = [(None, SELFTEST_SKIPPED), (True, True), (False, False)]
    got = [_symlink_control_to_named("controle", result) for result, _ in cases]
    ok = all(pair[0] == "controle" and pair[1] is want for pair, (_, want) in zip(got, cases))
    print(f"{SCRIPT_NAME} --selftest: MAPEIA-VINCULO {'OK' if ok else 'FALHOU'}: None vira PULADO por identidade; True e False passam como estao")
    return ok


def _selftest_pulo_sem_git_declared():
    # SELFTEST-PULO-ENGOLE-VERDE: sem binario git no PATH, o controle medido na
    # arvore real tem de se declarar PULADO (o sentinela), nunca devolver True.
    with tempfile.TemporaryDirectory() as empty_path:
        saved_path = os.environ.get("PATH")
        os.environ["PATH"] = empty_path
        captured = io.StringIO()
        try:
            with contextlib.redirect_stdout(captured):
                result = selftest_measured_false_positive_count_on_real_tree()
        finally:
            if saved_path is None:
                os.environ.pop("PATH", None)
            else:
                os.environ["PATH"] = saved_path
    ok = result is SELFTEST_SKIPPED and "pulado" in captured.getvalue().lower()
    print(f"{SCRIPT_NAME} --selftest: PULO-SEM-GIT {'OK' if ok else 'FALHOU'}: sem git no PATH, o controle medido se declara PULADO (nao conta como OK)")
    return ok


def _selftest_relatorio_pulo():
    # SELFTEST-PULO-ENGOLE-VERDE (GL-40): a regra do relatorio e' ela mesma um controle.
    saved_failed = _SELFTEST_VERDICT_FAILED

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
    _set_verdict_failed(saved_failed)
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
        _fail_selftest(f"{SCRIPT_NAME} --selftest: FALHOU: {', '.join(reprovados) or 'lista de controles vazia'}")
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


def _selftest_symlink_report_case(symlink_results, is_posix):
    # GATE-SYMLINK-ENUMERATION rodada 4: roda selftest_main com resultados simulados e SEM a
    # suite de base (base_controls=[]), para nao reentrar na suite inteira. Sem monkeypatch.
    captured = io.StringIO()
    code = None
    saved_failed = _SELFTEST_VERDICT_FAILED
    try:
        with contextlib.redirect_stdout(captured), contextlib.redirect_stderr(captured):
            selftest_main(symlink_results=symlink_results, is_posix=is_posix, base_controls=[])
    except SystemExit as exit_request:
        code = exit_request.code
    finally:
        _set_verdict_failed(saved_failed)
    return code, captured.getvalue()


def _selftest_symlink_all_skipped_posix_reproves():
    code, text = _selftest_symlink_report_case([None, None, None], True)
    ok = code == 1 and "TODOS os controles de vinculo PULADOS" in text and "GATE-SYMLINK-ENUMERATION" in text
    print(f"{SCRIPT_NAME} --selftest: SIMBOLICO-TODOS-PULADOS-POSIX {'OK' if ok else 'FALHOU'}: todos os controles de vinculo PULADOS num posix reprovam (rc 1, com a frase da regra)")
    return ok


def _selftest_symlink_partial_skip_named():
    code, text = _selftest_symlink_report_case([None, True, True], True)
    ok = code is None and "PULADO(S)" in text and "symlink_dir_skips_dir_link" in text and "3 de 4" in text and "os 4 controles OK" not in text
    print(f"{SCRIPT_NAME} --selftest: SIMBOLICO-PARCIAL-PULADO-NOMEADO {'OK' if ok else 'FALHOU'}: pulado parcial num posix e' declarado com o nome do controle e fica fora dos OK")
    return ok


def _selftest_symlink_all_skipped_nonposix_declared():
    code, text = _selftest_symlink_report_case([None, None, None], False)
    ok = code is None and "PULADO(S)" in text and "REPROVA" not in text and "TODOS os controles" not in text
    print(f"{SCRIPT_NAME} --selftest: SIMBOLICO-TODOS-PULADOS-NAO-POSIX {'OK' if ok else 'FALHOU'}: fora de posix, todos os vinculos PULADOS sao declarados e nao reprovam")
    return ok


def _selftest_symlink_no_skip_no_pulado():
    code, text = _selftest_symlink_report_case([True, True, True], True)
    ok = code is None and "PULADO(S)" not in text and "os 4 controles OK" in text
    print(f"{SCRIPT_NAME} --selftest: SIMBOLICO-SEM-PULADO {'OK' if ok else 'FALHOU'}: vinculos todos rodados e passando nao declaram pulado")
    return ok


def selftest_main(symlink_results=None, is_posix=None, base_controls=None):
    # base_controls=None roda a suite de base; [] e' o seam dos controles de regra acima.
    global _SELFTEST_RAN, _SELFTEST_GUARD_CHECKED
    if not _SELFTEST_GUARD_CHECKED:
        # First entry only: some controls call this selftest again in process.
        _SELFTEST_GUARD_CHECKED = True
        _selftest_entry_guard_control()
    _SELFTEST_RAN = True
    if base_controls is None:
        base_controls = [
            ("positive_control_registered_tools_no_orphans", selftest_positive_control_registered_tools_no_orphans()),
            ("orphan_reproves_by_name", selftest_orphan_reproves_by_name()),
            ("path_without_flag_still_orphan", selftest_path_without_flag_still_orphan()),
            ("same_basename_different_dir_not_confused", selftest_same_basename_different_dir_not_confused()),
            ("comment_only_mention_never_flagged", selftest_comment_only_mention_never_flagged()),
            ("empty_file_map_yields_zero_declared", selftest_empty_file_map_yields_zero_declared()),
            ("non_candidate_extension_ignored", selftest_non_candidate_extension_ignored()),
            ("nested_parens_in_add_test_handled", selftest_nested_parens_in_add_test_handled()),
            ("registration_inside_bracket_comment_still_orphan", selftest_registration_inside_bracket_comment_still_orphan()),
            ("measured_false_positive_count_on_real_tree", selftest_measured_false_positive_count_on_real_tree()),
            ("exception_applied_removes_from_remaining", selftest_exception_applied_removes_from_remaining()),
            ("stale_exception_reproves", selftest_stale_exception_reproves()),
            ("malformed_exception_line_reproves", selftest_malformed_exception_line_reproves()),
            ("pulo_sem_git_declared", _selftest_pulo_sem_git_declared()),
            ("relatorio_pulo", _selftest_relatorio_pulo()),
            ("symlink_all_skipped_posix_reproves", _selftest_symlink_all_skipped_posix_reproves()),
            ("symlink_partial_skip_named", _selftest_symlink_partial_skip_named()),
            ("symlink_all_skipped_nonposix_declared", _selftest_symlink_all_skipped_nonposix_declared()),
            ("symlink_no_skip_no_pulado", _selftest_symlink_no_skip_no_pulado()),
            ("main_block_calls_guard", _selftest_main_block_calls_guard_control()),
            ("verdict_flag_exits_1", _selftest_verdict_flag_control()),
            ("finish_exits_1_on_verdict", _selftest_finish_exits_1_on_verdict()),
            ("symlink_reprova_exits_1", _selftest_symlink_reprova_exits_1()),
            ("entry_guard_control_ran", _guard_control_ran()),
            ("entry_guard_failure_exits_1", _selftest_entry_guard_failure_exits_1()),
            ("control_floor_source", _selftest_control_floor_source_control()),
        ]
        floor_problems = _control_floor_problems([(name, True) for name, _value in base_controls])
        if floor_problems:
            _fail_selftest(f"{SCRIPT_NAME} --selftest: FALHOU (piso de controles): " + "; ".join(floor_problems))
    if symlink_results is None:
        symlink_results = [selftest_symlink_dir_control(), selftest_symlink_file_control(), selftest_real_run_dir_link()]
    if is_posix is None:
        is_posix = os.name == "posix"
    named, reprova = _symlink_controls_to_report(symlink_results, is_posix)
    if reprova:
        _fail_selftest(f"{SCRIPT_NAME} --selftest: {reprova}")
    controls = list(base_controls) + named
    controls.append(("symlink_control_none_is_skipped_sentinel", _selftest_symlink_control_mapping()))
    failing_controls = [name for name, ok in controls if ok is not True and ok is not SELFTEST_SKIPPED]
    if failing_controls:
        _fail_selftest(f"{SCRIPT_NAME} --selftest: FALHOU: {', '.join(failing_controls)}")
    _selftest_report_and_exit(controls)


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    elif args and args[0] == "--check":
        real_main(args[1:])
    else:
        fail("usage: check_selftest_orphan.py --check <repo-root-directory>  |  --selftest")


# Set to True by the selftest entry (selftest_main()) right after the entry-guard
# control below passes; read by _check_selftest_ran() once main() is done.
_SELFTEST_RAN = False
# The selftest re-enters itself; the guard control runs on the first entry only.
_SELFTEST_GUARD_CHECKED = False
# Set True only when the entry-guard control passes; the base list reports it.
_SELFTEST_GUARD_CONTROL_RAN = False
# Set True by every failure branch of the selftest just before it exits 1. The __main__
# wrapper re-checks it, so a failure branch that exits 0 still ends the run with rc 1.
_SELFTEST_VERDICT_FAILED = False


def _set_verdict_failed(value):
    global _SELFTEST_VERDICT_FAILED
    _SELFTEST_VERDICT_FAILED = value


def _finish_selftest(argv, exit_code):
    """Single end of the run. One expression decides the rc: a failed verdict is 1 whatever
    exit_code says. _selftest_finish_exits_1_on_verdict() reads this body and stops the run
    with an uncaught exception (rc 1, bypassing this exit) if the expression is weakened."""
    try:
        _check_selftest_ran(argv)
    except SystemExit:
        pass
    rc = 1 if _SELFTEST_VERDICT_FAILED else exit_code
    sys.exit(rc)


def _guard_control_ran():
    return _SELFTEST_GUARD_CONTROL_RAN


def _fail_selftest(message):
    """The one failure exit of the selftest: prints the message, records the verdict
    and exits 1. The __main__ wrapper re-checks the verdict, so a sys.exit(0) that
    replaces the exit here still ends the run with rc 1."""
    print(message, file=sys.stderr)
    _set_verdict_failed(True)
    sys.exit(1)


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached the selftest (a
    dispatch removed, for example) must not exit 0."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        _fail_selftest("check_selftest_orphan.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)")
    if _SELFTEST_VERDICT_FAILED:
        _fail_selftest("check_selftest_orphan.py: FALHOU: o selftest registrou falha antes de sair (veredito reprovado)")


def _selftest_entry_guard_control(probe_cases=None):
    """In-process control of the guard above: the sentinel is set to False,
    then True, and restored in finally. Exits 1 naming the case on failure.
    probe_cases replaces the built-in cases (used by the failure-exit control)."""
    global _SELFTEST_GUARD_CONTROL_RAN
    import contextlib
    import io

    cases = probe_cases if probe_cases is not None else (
        ("rodou", ["check_selftest_orphan.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["check_selftest_orphan.py"], False, None, ""),
        ("--selftest só no lugar do nome do script", ["--selftest"], False, None, ""),
        ("não rodou", ["check_selftest_orphan.py", "--selftest"], False, 1,
         "check_selftest_orphan.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)\n"),
    )
    saved = globals()["_SELFTEST_RAN"]
    saved_failed = _SELFTEST_VERDICT_FAILED
    # Only the selftest entry may set it, and only after this control: here it must still be off.
    failure = None if saved is False else f"sentinela ligada antes do selftest: {saved!r}"
    try:
        for label, argv, ran, expected_code, expected_err in cases:
            if failure:
                break
            globals()["_SELFTEST_RAN"] = ran
            _set_verdict_failed(False)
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
        _set_verdict_failed(saved_failed)
    if failure:
        _fail_selftest(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})")
    _SELFTEST_GUARD_CONTROL_RAN = True
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos)")


def _selftest_entry_guard_failure_exits_1():
    """The failure branch of the entry-guard control must exit 1, never 0.
    A probe case that cannot pass forces the branch; the sentinel is restored."""
    probe = (("forçado", ["check_selftest_orphan.py", "--selftest"], False, 0, ""),)
    saved = globals()["_SELFTEST_RAN"]
    saved_failed = _SELFTEST_VERDICT_FAILED
    results = []
    try:
        # Scenario 1: a case that cannot pass. Scenario 2: sentinel already on before the entry.
        for sentinel_before, expected_label in ((False, "forçado"), (True, "sentinela ligada")):
            captured = io.StringIO()
            code = None
            globals()["_SELFTEST_RAN"] = sentinel_before
            try:
                with contextlib.redirect_stdout(captured), contextlib.redirect_stderr(captured):
                    _selftest_entry_guard_control(probe_cases=probe)
            except SystemExit as exit_request:
                code = exit_request.code
            results.append(code == 1 and expected_label in captured.getvalue())
    finally:
        globals()["_SELFTEST_RAN"] = saved
        _set_verdict_failed(saved_failed)
    return all(results) and len(results) == 2


def _is_guard_call(node):
    return (
        isinstance(node, ast.Expr)
        and isinstance(node.value, ast.Call)
        and isinstance(node.value.func, ast.Name)
        and node.value.func.id == "_finish_selftest"
    )


def _finish_shape_ok(source_text):
    """Pure check of _finish_selftest(): 'rc' is assigned once as `1 if
    _SELFTEST_VERDICT_FAILED else exit_code`, and the only sys.exit call in the
    function is sys.exit(rc). Any other shape returns False."""
    tree = ast.parse(source_text)
    funcs = [node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == "_finish_selftest"]
    if len(funcs) != 1:
        return False
    rc_assigns = [
        node for node in ast.walk(funcs[0])
        if isinstance(node, ast.Assign)
        and len(node.targets) == 1
        and isinstance(node.targets[0], ast.Name)
        and node.targets[0].id == "rc"
    ]
    if len(rc_assigns) != 1:
        return False
    value = rc_assigns[0].value
    verdict_ok = (
        isinstance(value, ast.IfExp)
        and isinstance(value.test, ast.Name) and value.test.id == "_SELFTEST_VERDICT_FAILED"
        and isinstance(value.body, ast.Constant) and value.body.value == 1
        and isinstance(value.orelse, ast.Name) and value.orelse.id == "exit_code"
    )
    exits = [
        node for node in ast.walk(funcs[0])
        if isinstance(node, ast.Call)
        and isinstance(node.func, ast.Attribute) and node.func.attr == "exit"
        and isinstance(node.func.value, ast.Name) and node.func.value.id == "sys"
    ]
    exit_ok = (
        len(exits) == 1
        and len(exits[0].args) == 1
        and isinstance(exits[0].args[0], ast.Name) and exits[0].args[0].id == "rc"
    )
    checks_dispatch = any(
        isinstance(node, ast.Call) and isinstance(node.func, ast.Name) and node.func.id == "_check_selftest_ran"
        for node in ast.walk(funcs[0])
    )
    return verdict_ok and exit_ok and checks_dispatch


_MAIN_BLOCK_GOOD = (
    'if __name__ == "__main__":\n'
    '    try:\n'
    '        main()\n'
    '    except SystemExit as exit_request:\n'
    '        if exit_request.code in (None, 0):\n'
    '            _check_selftest_ran(sys.argv)\n'
    '        raise\n'
    '    _check_selftest_ran(sys.argv)\n'
)


_BASE_CONTROL_NAMES = (
    "positive_control_registered_tools_no_orphans",
    "orphan_reproves_by_name",
    "path_without_flag_still_orphan",
    "same_basename_different_dir_not_confused",
    "comment_only_mention_never_flagged",
    "empty_file_map_yields_zero_declared",
    "non_candidate_extension_ignored",
    "nested_parens_in_add_test_handled",
    "registration_inside_bracket_comment_still_orphan",
    "measured_false_positive_count_on_real_tree",
    "exception_applied_removes_from_remaining",
    "stale_exception_reproves",
    "malformed_exception_line_reproves",
    "pulo_sem_git_declared",
    "relatorio_pulo",
    "symlink_all_skipped_posix_reproves",
    "symlink_partial_skip_named",
    "symlink_all_skipped_nonposix_declared",
    "symlink_no_skip_no_pulado",
    "main_block_calls_guard",
    "verdict_flag_exits_1",
    "finish_exits_1_on_verdict",
    "symlink_reprova_exits_1",
    "entry_guard_control_ran",
    "entry_guard_failure_exits_1",
    "control_floor_source",
)


def _main_block_calls_guard(source_text):
    """Pure check of the __main__ block: one _check_selftest_ran call after the try
    (top level) and one in the SystemExit handler, which ends in a bare raise."""
    tree = ast.parse(source_text)
    main_blocks = [
        node for node in tree.body
        if isinstance(node, ast.If)
        and isinstance(node.test, ast.Compare)
        and isinstance(node.test.left, ast.Name)
        and node.test.left.id == "__name__"
        and len(node.test.comparators) == 1
        and isinstance(node.test.comparators[0], ast.Constant)
        and node.test.comparators[0].value == "__main__"
    ]
    if len(main_blocks) != 1:
        return False
    block = main_blocks[0]
    tries = [stmt for stmt in block.body if isinstance(stmt, ast.Try)]
    if len(tries) != 1 or len(tries[0].handlers) != 1:
        return False
    top_guard_calls = [i for i, stmt in enumerate(block.body) if _is_guard_call(stmt)]
    if len(top_guard_calls) != 1 or top_guard_calls[0] <= block.body.index(tries[0]):
        return False
    handler = tries[0].handlers[0]
    if not (isinstance(handler.type, ast.Name) and handler.type.id == "SystemExit"):
        return False
    return sum(1 for node in ast.walk(handler) if _is_guard_call(node)) == 1


_MAIN_BLOCK_GOOD = (
    'if __name__ == "__main__":\n'
    '    try:\n'
    '        main()\n'
    '    except SystemExit as exit_request:\n'
    '        _finish_selftest(sys.argv, exit_request.code)\n'
    '    _finish_selftest(sys.argv, 0)\n'
)


def _selftest_main_block_calls_guard_control():
    """In-process control (no subprocess): the real __main__ block has the guarded
    shape, the synthetic good block has it, and each synthetic broken block lacks it."""
    with open(os.path.abspath(__file__), encoding="utf-8") as handle:
        real_ok = _main_block_calls_guard(handle.read())
    good_ok = _main_block_calls_guard(_MAIN_BLOCK_GOOD)
    negatives = (
        _MAIN_BLOCK_GOOD.replace("        _finish_selftest(sys.argv, exit_request.code)\n", "        pass\n"),
        _MAIN_BLOCK_GOOD.replace("\n    _finish_selftest(sys.argv, 0)\n", "\n"),
        _MAIN_BLOCK_GOOD.replace("except SystemExit as", "except Exception as"),
    )
    negatives_rejected = all(not _main_block_calls_guard(text) for text in negatives)
    if not real_ok:
        # Uncaught on purpose: a __main__ block without the guard can end with rc 0 through
        # its own handler, so the run stops here with the interpreter's rc 1 instead.
        raise RuntimeError(
            "selftest: controle BLOCO-MAIN-CHAMA-GUARDA FALHOU: o bloco __main__ do arquivo real "
            "perdeu a chamada da guarda"
        )
    ok = real_ok and good_ok and negatives_rejected
    if not ok:
        print(
            "selftest: controle BLOCO-MAIN-CHAMA-GUARDA FALHOU: o bloco __main__ tem de chamar "
            "_check_selftest_ran uma vez depois do try e uma vez no handler SystemExit, seguido de raise; "
            "os blocos sintéticos quebrados têm de ser reprovados",
            file=sys.stderr,
        )
    return ok


def _control_floor_problems(entries, floor=_BASE_CONTROL_NAMES):
    """entries: (name, is_call) pairs in run order. One pt-br sentence per divergence,
    each naming the control; an empty list means the names match the floor in order."""
    names = [name for name, _is_call in entries]
    problems = []
    for name in floor:
        count = names.count(name)
        if count == 0:
            problems.append(f"controle removido: '{name}'")
        elif count > 1:
            problems.append(f"controle duplicado: '{name}'")
    for name in names:
        if name not in floor:
            problems.append(f"controle sem piso (nome fora da tupla): '{name}'")
    for name, is_call in entries:
        if not is_call:
            problems.append(f"controle trocado por valor fixo, sem chamada: '{name}'")
    if not problems:
        for position, (expected, got) in enumerate(zip_longest(floor, names)):
            if expected != got:
                problems.append(f"controle fora de ordem na posição {position}: veio '{got}', o piso espera '{expected}'")
                break
    return problems


def _base_entries_from_source(source_text):
    """(name, is_call) for each entry of the base_controls literal in selftest_main."""
    tree = ast.parse(source_text)
    for node in ast.walk(tree):
        if isinstance(node, ast.FunctionDef) and node.name == "selftest_main":
            for stmt in ast.walk(node):
                if (
                    isinstance(stmt, ast.Assign)
                    and any(isinstance(t, ast.Name) and t.id == "base_controls" for t in stmt.targets)
                    and isinstance(stmt.value, ast.List)
                ):
                    entries = []
                    for elt in stmt.value.elts:
                        if isinstance(elt, ast.Tuple) and len(elt.elts) == 2 and isinstance(elt.elts[0], ast.Constant):
                            entries.append((elt.elts[0].value, isinstance(elt.elts[1], ast.Call)))
                        else:
                            entries.append(("?", False))
                    return entries
    return []


def _selftest_control_floor_source_control():
    """In-process control (no subprocess): the base_controls literal of this file matches
    the floor by name and order and every value is a call; synthetic broken lists are
    each rejected naming the control that diverges."""
    with open(os.path.abspath(__file__), encoding="utf-8") as handle:
        entries = _base_entries_from_source(handle.read())
    divergences = _control_floor_problems(entries) if len(entries) >= 2 else ["lista base_controls sem entradas"]
    if divergences:
        print("selftest: controle PISO-DOS-CONTROLES FALHOU: a lista base_controls do arquivo diverge do piso: " + "; ".join(divergences), file=sys.stderr)
        return False
    first, second = entries[0], entries[1]
    cases = (
        (entries[1:], "removido", first[0]),
        (entries + [entries[0]], "duplicado", first[0]),
        (entries + [("ghost_control", True)], "sem piso", "ghost_control"),
        ([(first[0], False)] + entries[1:], "valor fixo", first[0]),
        ([second, first] + entries[2:], "fora de ordem", second[0]),
    )
    named = all(
        any(kind in problem and name in problem for problem in _control_floor_problems(case))
        for case, kind, name in cases
    )
    if not named:
        print("selftest: controle PISO-DOS-CONTROLES FALHOU: um divergente sintético não foi nomeado", file=sys.stderr)
    return named


def _selftest_finish_exits_1_on_verdict():
    """The end of the run exits 1 when the verdict is failed, whatever the code it was given."""
    saved_failed = _SELFTEST_VERDICT_FAILED
    saved_ran = globals()["_SELFTEST_RAN"]
    code = None
    try:
        globals()["_SELFTEST_RAN"] = True
        _set_verdict_failed(True)
        with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
            try:
                _finish_selftest(["check_selftest_orphan.py", "--selftest"], 0)
            except SystemExit as exit_request:
                code = exit_request.code
    finally:
        globals()["_SELFTEST_RAN"] = saved_ran
        _set_verdict_failed(saved_failed)
    # The rc of the end of the run is checked by its source shape too. A weakened
    # expression would make every failure exit with the weakened rc (the failure
    # exit goes through it), so this check raises, uncaught: the interpreter exits
    # 1 without passing through _finish_selftest. The negative case proves the
    # shape check is not vacuous.
    with open(os.path.abspath(__file__), encoding="utf-8") as handle:
        finish_source = handle.read()
    if not _finish_shape_ok(finish_source) or _finish_shape_ok(finish_source.replace("    sys.exit(rc)\n", "    sys.exit(0)\n")):
        raise RuntimeError(
            "check_selftest_orphan.py --selftest: FALHOU (controle VEREDITO-DONO-DO-RC): "
            "o fim de _finish_selftest deixou de derivar o rc do veredito"
        )
    return code == 1


def _selftest_verdict_flag_control():
    """A failure already on the verdict makes the guard exit 1 with a message, and a clean verdict does not."""
    saved_failed = _SELFTEST_VERDICT_FAILED
    saved_ran = globals()["_SELFTEST_RAN"]
    argv = ["check_selftest_orphan.py", "--selftest"]
    code_failed = None
    captured = io.StringIO()
    clean_returned = False
    try:
        globals()["_SELFTEST_RAN"] = True
        _set_verdict_failed(True)
        with contextlib.redirect_stdout(captured), contextlib.redirect_stderr(captured):
            try:
                _check_selftest_ran(argv)
            except SystemExit as exit_request:
                code_failed = exit_request.code
        _set_verdict_failed(False)
        try:
            with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
                _check_selftest_ran(argv)
            clean_returned = True
        except SystemExit:
            clean_returned = False
    finally:
        globals()["_SELFTEST_RAN"] = saved_ran
        _set_verdict_failed(saved_failed)
    return code_failed == 1 and clean_returned and "FALHOU" in captured.getvalue()


def _selftest_symlink_reprova_exits_1():
    """The failure branch of selftest_main (every symlink control skipped on a
    posix) must exit 1 and name the rule, never exit 0."""
    captured = io.StringIO()
    code = None
    saved_failed = _SELFTEST_VERDICT_FAILED
    try:
        with contextlib.redirect_stdout(captured), contextlib.redirect_stderr(captured):
            selftest_main(symlink_results=[None, None, None], is_posix=True, base_controls=[])
    except SystemExit as exit_request:
        code = exit_request.code
    finally:
        _set_verdict_failed(saved_failed)
    return code == 1 and "REPROVA" in captured.getvalue()


if __name__ == "__main__":
    try:
        main()
    except SystemExit as exit_request:
        _finish_selftest(sys.argv, exit_request.code)
    _finish_selftest(sys.argv, 0)
