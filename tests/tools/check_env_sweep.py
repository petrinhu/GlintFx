#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_env_sweep.py - CI gate for TODO.md's GATE-ENV-SWEEP ("Enumeracao
# FECHADA dos portoes que comparam contra um fato capturado numa maquina
# especifica").
#
# ORIGIN (TODO.md, GATE-ENV-SWEEP): numa noite (26->27/08/2026) a mesma
# doenca apareceu em quatro encarnacoes independentes - contagem de
# testes dependente de ferramenta opcional, contagem por nucleo, ordem
# de lista, forma da lista vazia - mais o fim de linha do checkout do
# Windows, e todas foram achadas pelo CI, uma por rodada de meia hora,
# nunca por leitura de codigo. Duas mais apareceram em 04/09/2026: o
# mesmo fim de linha, agora em check_dep_zero.py (commit 605fbd6), e um
# falso positivo de "o compilador esta disponivel?" que nao distinguia
# ferramenta ausente de conceito que nao existe naquele formato de
# binario (commit d316ed5). O revisor de 27/08 procurou uma quinta
# encarnacao e declarou honestamente que a busca dele foi DIRIGIDA, nao
# enumeracao fechada - recusou afirmar que a superficie estava fechada.
#
# O QUE ESTE PORTAO NAO E (limitacao declarada, GODS_LAWS.md GL-40 "nao
# esconde o que nao faz"): isto NAO e um analisador semantico que prova
# ausencia de qualquer comparacao-contra-ambiente futura possivel - o
# proprio orquestrador desta fatia avisou que uma heuristica "esperta"
# produziria ruido que ninguem le. Este portao e, em vez disso, uma
# VARREDURA MECANICA por um vocabulario FECHADO de PRIMITIVAS que leem
# um fato da maquina em execucao (nunca do repositorio) -
# _ENV_FACT_SIGNALS abaixo, cada uma com o exato incidente que a
# motivou -, exigindo que toda ocorrencia carregue uma DECLARACAO por
# perto (comentario citando por que aquele uso e seguro, ou o que foi
# feito para neutralizar o risco). A varredura e FECHADA no sentido em
# que a LISTA DE PRIMITIVAS e enumeravel e revisavel por um humano em
# um minuto (nao um heuristica opaca) - achar uma OITAVA primitiva no
# futuro e trabalho de acrescentar UMA linha a essa lista, nomeada e
# datada, nao de reescrever o mecanismo.
#
# ONDE ISTO VARRE, DECLARADO (a ordem exata do FATO no TODO.md):
# tests/tools/, tests/container/, cmake/, tools/ci/ e .github/workflows/
# ci.yml, INTEIROS - ver SWEPT_DIRS/SWEPT_SINGLE_FILES abaixo. Extensoes
# reconhecidas: .py, .sh, .cmake, .in, .ps1, .yml (medido ao vivo contra
# a arvore real: `find tools/ci -type f`, `find cmake -type f`,
# `find tests/tools tests/container -type f`, e o unico arquivo
# .github/workflows/ci.yml - nenhuma outra extensao existe hoje sob
# essas quatro pastas).
#
# CLASSIFICACAO: "propriedade do repositorio" (um valor gravado NO
# proprio commit - uma lista curada, uma constante, um arquivo versionado
# como hostconfig_baseline.txt) nunca precisa de declaracao aqui, porque
# nao e fato do ambiente; so entra no radar deste portao quando o codigo
# em volta usa uma das _ENV_FACT_SIGNALS abaixo - "isto e um fato da
# MAQUINA que executa" (numero de nucleos, se uma ferramenta opcional
# esta instalada, ordem que docker/JSON promete, forma de
# ausencia/nulo de uma API externa, terminador de linha do checkout,
# disponibilidade real de um compilador). A DECLARACAO exigida e uma
# busca textual por um marcador que ja e convencao viva deste
# repositorio (ver _DECLARATION_MARKERS abaixo, todos observados ao vivo
# nos proprios consertos que geraram este item) numa janela de linhas
# ao redor do sinal - nunca a INEXISTENCIA do sinal (GODS_LAWS.md GL-40:
# recusar alto e melhor que aprovar em silencio).
#
# NOTA HONESTA (a MESMA do proprio item do TODO.md, preservada aqui): o
# baseline do container (tests/container/hostconfig_baseline.txt) e ele
# mesmo um FATO CONGELADO capturado numa maquina - mas ali e' o
# REMEDIO, nao a DOENCA: falha fechado por desenho (uma mudanca de
# versao do Docker reprova ate ser re-medido, nunca aprova em silencio)
# e e' re-medido a cada mudanca de versao, exatamente o oposto do
# defeito que este portao existe para pegar (uma comparacao que
# SILENCIOSAMENTE muda de veredito conforme a maquina, sem ninguem
# perceber). Arquivos de baseline GRAVADOS E VERSIONADOS
# (hostconfig_baseline.txt) nao entram no vocabulario de sinais - sao a
# resposta certa, nao o problema.
#
# CALIBRACAO (exigencia do orquestrador): --selftest roda tambem
# calibrate_against_known_incidents(), que reexecuta a varredura real
# contra a ARVORE REAL do projeto (nao fixture sintetica) e confere que
# cada uma das encarnacoes conhecidas (ver _KNOWN_INCIDENTS abaixo -
# quantidade nao fixada aqui, GODS_LAWS.md CLAUDE.md "DOC-ESTADO":
# `len(_KNOWN_INCIDENTS)` e o comando que mede, uma linha por incidente,
# arquivo+marcador+commit) e encontrada pelo vocabulario de sinais E ja
# carrega declaracao - a MESMA prova que o revisor de 27/08 pediu e nao
# pode dar sozinho.
#
# Each function below does one thing (GODS_LAWS.md GL-17).

import os
import re
import sys
import tempfile

SCRIPT_NAME = "check_env_sweep.py"

# --- the closed signal vocabulary (GODS_LAWS.md GL-40: enumeravel, nao
# heuristica) -----------------------------------------------------------
#
# Each entry: category name -> (regex, one-line origin note). The
# origin note is not read by the code - it exists so a human auditing
# this list sees WHY each primitive is here without leaving this file.
#
# TOOL_AVAILABILITY e CORE_COUNT sao NOMEADOS pela funcao-remedio real,
# nao pela primitiva generica (`shutil.which(`/`find_program(`/`nproc`
# sozinhos) - MEDIDO ao vivo contra a arvore inteira antes de decidir
# assim: a primitiva generica dispara em ONZE locais legitimos que
# apenas EXIGEM uma ferramenta e falham duro se ausente (nenhuma
# COMPARACAO contra contagem, nenhum veredito que muda goo com a
# maquina) - check_public_name_collision.py's own `shutil.which(cxx)`
# antes de compilar, check_pkgconfig_validate.py's own probes,
# GlintfxWaylandProtocols.cmake's own `find_program(WAYLAND_SCANNER)`,
# entre outros - e barrar todos eles seria exatamente o ruido que o
# orquestrador desta fatia avisou contra ("uma lista cheia de ruido,
# ninguem vai ler, vira decoracao"). A pergunta que TOOL_AVAILABILITY/
# CORE_COUNT existem para vigiar nao e "este arquivo usa uma
# ferramenta/contagem opcional", e' "o RESULTADO dessa leitura
# alimenta uma COMPARACAO contra um valor gravado em outro lugar" - e
# essa segunda pergunta so tem resposta positiva, hoje, nas DUAS
# funcoes-remedio abaixo (uma por incidente). Uma OITAVA ocorrencia
# futura, com outro nome, nao e' pega por este regex - limitacao
# declarada, nao escondida (mesma classe da limitacao de #ifdef que
# check_macro_balance.py's own header comment tambem declara).
_ENV_FACT_SIGNALS = {
    "TOOL_AVAILABILITY": (
        re.compile(r"\bcount_optional_tooling_tests\b"),
        "contagem de teste dependente de ferramenta opcional (TODO.md GATE-ENV-SWEEP, incidente "
        "historico; check_readme_test_count.py, aposentado em 06/09/2026, ver historico git)",
    ),
    "CORE_COUNT": (
        re.compile(r"\bmasked_paths_cpu_thermal_count\b|\bhost_thermal_throttle_dir_count\b"),
        "contagem por nucleo (TODO.md GATE-ENV-SWEEP, incidente 2; check_isolation.sh's own "
        "cpuN/thermal_throttle vs nproc, GODS_LAWS.md GL-40/ISO-BASELINE)",
    ),
    "LIST_ORDER": (
        re.compile(r"\bsort_json_arrays\b"),
        "ordem de lista (TODO.md GATE-ENV-SWEEP, incidente 3; check_isolation.sh's own "
        "ORDER-DRIFT/sort_json_arrays(), commit 118838a)",
    ),
    "EMPTY_REPRESENTATION": (
        re.compile(r"\bcollapse_null_outside_strings\b"),
        "forma da lista vazia, null vs [] (TODO.md GATE-ENV-SWEEP, incidente 4; check_isolation.sh's "
        "own collapse_null_outside_strings(), commit d4c97c9)",
    ),
    "LINE_ENDING": (
        re.compile(r'\\r\\n|\bCRLF\b|\bautocrlf\b|_read_lines_latin1\b|`[rn](?=[`"])'),
        "fim de linha do checkout do Windows (TODO.md GATE-ENV-SWEEP, incidentes 5 e 6; "
        "check_dep_zero.py's own _read_lines_latin1(), commit 605fbd6)",
    ),
    "COMPILER_AVAILABILITY": (
        re.compile(r"\brunning_as_windows_linker\b"),
        "falso positivo de 'compilador disponivel' (TODO.md GATE-ENV-SWEEP, incidente 7; "
        "check_dep_zero.py's own running_as_windows_linker(), commit d316ed5)",
    ),
    "CASE_SENSITIVITY": (
        re.compile(r"\bsame_path_platform_aware\b|\bos\.path\.normcase\b|\bon_case_insensitive_platform\b"),
        "sensibilidade a maiusculas do sistema de arquivos (TODO.md GATE-ENV-SWEEP, OITAVA categoria, "
        "acrescentada em 05/09/2026 pela revisao adversarial da W3 -- unica das oito que entrou ANTES de "
        "incidentar, e nao depois: o sistema de arquivos do Windows preserva a caixa mas nao a distingue, "
        "enquanto o do Unix distingue, entao comparar dois caminhos com igualdade crua da veredicto diferente "
        "conforme a maquina. O codigo de hoje ja trata isso nos tres pontos que precisam "
        "(check_dep_zero_trace.py's own same_path_platform_aware(), is_under_root() e "
        "on_case_insensitive_platform) -- inclusive um deles ja foi um achado historico, uma chamada que "
        "pulava o padrao que todas as irmas seguiam. O que faltava era o NOME no vocabulario, para que uma "
        "comparacao futura sem declaracao seja pega por varredura em vez de por incidente)",
    ),
    "PATH_SEPARATOR": (
        re.compile(r"\bto_posix_path\b|\bglintfx_pkgconfig_looks_rooted\b|\b_as_posix\b"),
        "separador de caminho (TODO.md GATE-ENV-SWEEP, incidentes 8 e 9; "
        "check_pkgconfig_validate.py's own to_posix_path(), commit da rodada 8 - um caminho "
        "montado em Python e outro impresso pelo CMake nomeiam o MESMO arquivo com grafias "
        "diferentes; e check_env_sweep.py's own _as_posix(), commit 275066e, que e o mesmo "
        "defeito na propria calibracao deste arquivo - todos os incidentes entao conhecidos "
        "batiam no Linux, zero no Windows. Mais uma categoria foi acrescentada em 05/09/2026 "
        "exatamente como o cabecalho deste arquivo previa: uma linha nomeada e datada, sem "
        "reescrever o mecanismo)",
    ),
}

# NONA CATEGORIA: OUTPUT_ENCODING (05/09/2026, TODO.md GATE-ENV-SWEEP,
# achado da auditoria que consertou tests/tools/check_test_parity.py,
# GHA run 33986752839, job "Windows - compartilhado"). Um `print()`
# carregando o marcador `check_test_parity.py`'s own validate_exceptions()
# embute quando uma excecao aponta pra item CONCLUIDO em TODO.md ('✅')
# crashou com `UnicodeEncodeError: 'charmap' codec can't encode
# character '✅'` - o console do runner Windows usa cp1252 por
# padrao, e cp1252 nao tem slot pra ponto de codigo acima de 0xFF.
# A codificacao padrao de stdout/stderr E' um FATO DA MAQUINA (UTF-8 no
# Linux/CI, cp1252 no console Windows) - a MESMA doenca que as oito
# categorias acima cacam - mas com a FORMA INVERTIDA, por isso vive
# FORA de _ENV_FACT_SIGNALS em vez de dentro dele:
#   - as oito acima: o SINAL e' a PRESENCA de uma funcao-remedio JA
#     NOMEADA (to_posix_path, same_path_platform_aware, ...) sem
#     declaracao POR PERTO (janela de _DECLARATION_WINDOW linhas);
#   - esta: o SINAL e' um caractere fora de Latin-1/cp1252 (ord > 0xFF)
#     em QUALQUER lugar do arquivo, e a "declaracao" e' a PRESENCA vs
#     AUSENCIA do remedio (`sys.stdout.reconfigure`/`sys.stderr.
#     reconfigure`) - que se aplica UMA VEZ, no topo do arquivo, nunca
#     perto de cada print. Uma janela de linhas nao faz sentido aqui:
#     o remedio de check_test_parity.py fica a mais de 400 linhas do
#     sinal mais distante (a linha 511) - por isso a declaracao desta
#     categoria e' ARQUIVO INTEIRO, nao janela: um desvio deliberado do
#     formato das outras oito, decidido e datado aqui, nao um descuido
#     de quem escreveu.
#
# LIMITACAO DECLARADA, restrita a arquivos .py (mesma classe da
# limitacao que check_macro_balance.py's own header comment ja
# declara): o crash medido e' especifico do modo texto ESTRITO do
# `print()` do Python (encode() contra sys.stdout.encoding) - bash/sh
# escreve bytes crus sem validar codificacao, e o PowerShell moderno
# (pwsh, o que este projeto usa no job `windows`) ja fala UTF-8 por
# padrao em Write-Host/Write-Error. Os dois `⚠️` achados em
# .github/workflows/ci.yml (linhas 108 e 840, MEDIDO 05/09/2026) vivem
# em comentario YAML puro, nunca alcancam um `run:` executado - por
# isso esta categoria so varre `.py`, nao os seis tipos de arquivo que
# as outras oito cobrem (GODS_LAWS.md GL-40: nao esconde o que nao
# faz). Varredura da arvore real nesta mesma auditoria: 1 de 20
# scripts Python do repo (check_test_parity.py) tinha o risco - ja
# corrigido, e o unico hoje; a categoria nao existe pra pegar esse,
# existe pro proximo, escrito por alguem que nunca ouviu falar disto.
_OUTPUT_ENCODING_SIGNAL = re.compile(r"[^\x00-\xFF]")
_OUTPUT_ENCODING_REMEDY = re.compile(r"\.reconfigure\s*\(")

# A match is DECLARED when one of these markers (case-insensitive)
# appears within _DECLARATION_WINDOW lines of it - every marker below
# is vocabulary this repository's own commits ALREADY use for exactly
# this reasoning (never a new tag invented by this gate).
_DECLARATION_MARKERS = (
    "gods_laws.md gl-04",
    "gods_laws.md gl-40",
    "env-drift",
    "order-drift",
    "measured (",
    "fato do ambiente",
    "declared absence",
    "ausencia declarada",
    "ausência declarada",
    "propriedade do repositorio",
    "propriedade do repositório",
    "environment fact",
)

_DECLARATION_WINDOW = 50

# --- what this gate sweeps, declared (TODO.md GATE-ENV-SWEEP's own text)

SWEPT_DIRS = ("tests/tools", "tests/container", "cmake", "tools/ci")
SWEPT_SINGLE_FILES = (".github/workflows/ci.yml",)
_SWEPT_EXTENSIONS = (".py", ".sh", ".cmake", ".in", ".ps1", ".yml")


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


# --- enumeration ---------------------------------------------------------


def enumerate_swept_files(project_root):
    """Every file under SWEPT_DIRS (recursively) plus SWEPT_SINGLE_FILES,
    restricted to _SWEPT_EXTENSIONS - the extensions actually present
    under those directories today (measured live against the real
    tree, see this file's own header comment). A directory that does
    not exist is silently skipped here (os.walk over a missing path
    yields nothing) - require_nonempty_scan() below is what turns an
    overall empty result into a hard failure, never a per-directory
    silent skip.
    """
    files = []
    for rel_dir in SWEPT_DIRS:
        abs_dir = os.path.join(project_root, rel_dir)
        for dirpath, _dirnames, filenames in os.walk(abs_dir):
            for name in filenames:
                if name.endswith(_SWEPT_EXTENSIONS):
                    files.append(os.path.join(dirpath, name))
    for rel_file in SWEPT_SINGLE_FILES:
        abs_file = os.path.join(project_root, rel_file)
        if os.path.isfile(abs_file):
            files.append(abs_file)
    return sorted(files)


def read_lines(path):
    try:
        with open(path, "r", encoding="utf-8", errors="replace") as handle:
            return handle.readlines()
    except OSError as exc:
        print(f"{SCRIPT_NAME}: {path}: open refused ({exc})", file=sys.stderr)
        return []


def has_nearby_declaration(lines, match_lineno_zero_based):
    lo = max(0, match_lineno_zero_based - _DECLARATION_WINDOW)
    hi = min(len(lines), match_lineno_zero_based + _DECLARATION_WINDOW + 1)
    window_text = "".join(lines[lo:hi]).lower()
    return any(marker in window_text for marker in _DECLARATION_MARKERS)


# --- the sweep itself ----------------------------------------------------


def sweep_file(path):
    """Returns a list of dicts, one per env-fact signal match in this
    file: {file, line, category, declared}. Every match is reported
    regardless of declared/undeclared - the caller decides what counts
    as a failure (GODS_LAWS.md GL-40: the count is never hidden, even
    the ones that pass).
    """
    lines = read_lines(path)
    hits = []
    for category, (pattern, _origin) in _ENV_FACT_SIGNALS.items():
        for idx, line in enumerate(lines):
            if pattern.search(line):
                hits.append({
                    "file": path,
                    "line": idx + 1,
                    "category": category,
                    "declared": has_nearby_declaration(lines, idx),
                })

    # OUTPUT_ENCODING (nona categoria, ver o comentario acima de
    # _OUTPUT_ENCODING_SIGNAL): restrita a .py, e declarada por ARQUIVO
    # INTEIRO, nunca por janela - o remedio (`.reconfigure(`) e' lido
    # uma vez aqui, nao recalculado por ocorrencia.
    if path.endswith(".py"):
        file_has_remedy = any(_OUTPUT_ENCODING_REMEDY.search(line) for line in lines)
        for idx, line in enumerate(lines):
            if _OUTPUT_ENCODING_SIGNAL.search(line):
                hits.append({
                    "file": path,
                    "line": idx + 1,
                    "category": "OUTPUT_ENCODING",
                    "declared": file_has_remedy,
                })
    return hits


def _propagate_declaration_within_file(hits):
    """A rich declaration comment sits ONCE, at a signal's OWN
    definition (`def _read_lines_latin1(...)`, `sort_json_arrays()
    {`), not repeated at every CALL site that reuses the same name
    elsewhere in the file - measured live against
    tests/tools/check_dep_zero.py, whose _read_lines_latin1() is
    called from two functions ~90 lines apart, only one of which sits
    inside the declaration's own window. Treat declared/undeclared as
    a property of the (file, category) PAIR, not of each individual
    line: if ANY occurrence of a category's signal in a file carries a
    nearby declaration, every occurrence of that SAME category in that
    SAME file is considered declared - the risk was named once, by
    name, and every reuse of that name inherits the reasoning. This
    still requires the declaration to sit near a REAL occurrence of
    the primitive (never "anywhere in the file, unrelated") - it only
    relaxes "near every call site" to "near at least one".
    """
    declared_pairs = {(h["file"], h["category"]) for h in hits if h["declared"]}
    for h in hits:
        if (h["file"], h["category"]) in declared_pairs:
            h["declared"] = True
    return hits


def sweep_all(project_root):
    files = enumerate_swept_files(project_root)
    all_hits = []
    for path in files:
        all_hits.extend(sweep_file(path))
    _propagate_declaration_within_file(all_hits)
    return files, all_hits


# --- GL-40 floor ------------------------------------------------------


def require_nonempty_scan(value, what):
    if not value:
        print(f"{SCRIPT_NAME}: varredura vazia ({what})", file=sys.stderr)
        return False
    return True


# --- the check itself --------------------------------------------------


def check_env_sweep(project_root):
    files, hits = sweep_all(project_root)
    if not require_nonempty_scan(
        files, f"0 arquivo(s) varrido(s) sob {', '.join(SWEPT_DIRS)} + {', '.join(SWEPT_SINGLE_FILES)}"
    ):
        return False

    undeclared = [h for h in hits if not h["declared"]]
    declared = [h for h in hits if h["declared"]]

    by_category = {}
    for h in hits:
        by_category.setdefault(h["category"], 0)
        by_category[h["category"]] += 1
    category_report = ", ".join(f"{cat}={n}" for cat, n in sorted(by_category.items()))

    if undeclared:
        print(
            f"{SCRIPT_NAME}: {len(undeclared)} comparacao(oes) contra FATO DO AMBIENTE sem "
            "declaracao por perto (TODO.md GATE-ENV-SWEEP):",
            file=sys.stderr,
        )
        for h in undeclared:
            print(f"  {h['file']}:{h['line']}:{h['category']}", file=sys.stderr)
        return False

    print(
        f"{SCRIPT_NAME}: {len(files)} arquivo(s) varrido(s), {len(hits)} sinal(is) de fato-do-ambiente "
        f"encontrado(s) ({category_report or 'nenhuma categoria'}), {len(declared)} declarado(s), "
        f"0 sem declaracao"
    )
    return True


# --- real mode -----------------------------------------------------------


def real_main(args):
    if len(args) != 1:
        fail("usage: check_env_sweep.py <project_root>")
    (project_root,) = args
    if not os.path.isdir(project_root):
        fail(f"project root not found: {project_root}")
    if not check_env_sweep(project_root):
        fail("comparacao contra fato do ambiente sem declaracao encontrada (ver mensagem acima)")


# --- calibration against the known incidents (`len(_KNOWN_INCIDENTS)`
# is the count - GODS_LAWS.md CLAUDE.md "DOC-ESTADO", never hardcoded
# here) ---------------------------------------------------------------
#
# One row per incident this item was born to close - see this file's
# own header comment for the full narrative. `marker` is text that
# MUST be found within _DECLARATION_WINDOW lines of the FIRST signal
# match in `file` for `category` - proving both that the signal
# vocabulary above actually fires on the real, historical location,
# and that the declaration search finds the real, historical comment.
# Incidente 1 (contagem de teste dependente de ferramenta opcional,
# tests/tools/check_readme_test_count.py) foi REMOVIDO desta lista em
# 06/09/2026: o arquivo que ele apontava foi aposentado (GODS_LAWS.md
# L-67, ver historico git) e nao existe mais para a calibracao
# reencontrar. O sinal TOOL_AVAILABILITY continua no vocabulario acima,
# vigiando qualquer uso futuro - a lista abaixo so perdeu a prova
# historica contra um arquivo que nao existe mais, nunca a vigilancia
# em si.
_KNOWN_INCIDENTS = (
    {
        "n": 2,
        "what": "contagem por nucleo",
        "file": "tests/container/check_isolation.sh",
        "category": "CORE_COUNT",
        "marker": "gods_laws.md gl-40",
    },
    {
        "n": 3,
        "what": "ordem de lista",
        "file": "tests/container/check_isolation.sh",
        "category": "LIST_ORDER",
        "marker": "order-drift",
    },
    {
        "n": 4,
        "what": "forma da lista vazia (null vs [])",
        "file": "tests/container/check_isolation.sh",
        "category": "EMPTY_REPRESENTATION",
        "marker": "gods_laws.md gl-40",
    },
    {
        "n": 5,
        "what": "fim de linha do checkout do Windows (noite de 26-27/08, mesma classe do incidente 6)",
        "file": "tests/tools/check_dep_zero.py",
        "category": "LINE_ENDING",
        "marker": "measured (",
    },
    {
        "n": 6,
        "what": "fim de linha no portao de dependencia zero (04/09, commit 605fbd6)",
        "file": "tests/tools/check_dep_zero.py",
        "category": "LINE_ENDING",
        "marker": "gods_laws.md gl-04",
    },
    {
        "n": 7,
        "what": "falso positivo de compilador disponivel (04/09, commit d316ed5)",
        "file": "tests/tools/check_dep_zero.py",
        "category": "COMPILER_AVAILABILITY",
        "marker": "gods_laws.md gl-04",
    },
)


def _as_posix(path):
    """`_KNOWN_INCIDENTS[*]['file']` is written once, with '/' (it is
    prose in this file, not a filesystem call) - `enumerate_swept_files()`
    builds `h["file"]` with `os.path.join()`/`os.walk()`, which on
    Windows yields '\\'-separated paths. `"...\\tests\\tools\\x.py".
    endswith("tests/tools/x.py")` is False on EVERY known-incident path
    (all of them cross a directory), which is exactly why --selftest
    found ZERO of them on the Windows runners (GATE-ENV-SWEEP
    calibration, measured 04/09/2026: forcing '/' -> '\\' on the real
    hits reproduces zero candidates for every incident on Linux too).
    Comparing on '/' only, here, fixes the match without touching how
    `h["file"]` is built or printed anywhere else.
    """
    return path.replace(os.sep, "/") if os.sep != "/" else path


def calibrate_against_known_incidents(project_root):
    """Reruns the REAL sweep against the REAL tree (never a fixture)
    and checks, for each known incident in `_KNOWN_INCIDENTS`, that the
    matching category fires in the expected file AND that the
    declaration window around the FIRST such match contains the
    expected marker text. Returns (found_count, total_count, per-
    incident detail) - never hides which ones were NOT found, exactly
    what the calibration exists to prove (TODO.md: "reencontrar as
    encarnacoes conhecidas... e a calibracao").
    """
    _files, hits = sweep_all(project_root)
    results = []
    for incident in _KNOWN_INCIDENTS:
        candidates = [
            h for h in hits
            if h["category"] == incident["category"] and _as_posix(h["file"]).endswith(incident["file"])
        ]
        if not candidates:
            results.append({**incident, "found": False, "reason": "categoria nao disparou naquele arquivo"})
            continue
        abs_file = os.path.join(project_root, incident["file"])
        lines = read_lines(abs_file)
        first = min(candidates, key=lambda h: h["line"])
        lo = max(0, first["line"] - 1 - _DECLARATION_WINDOW)
        hi = min(len(lines), first["line"] - 1 + _DECLARATION_WINDOW + 1)
        window_text = "".join(lines[lo:hi]).lower()
        if incident["marker"] not in window_text:
            results.append({
                **incident, "found": False,
                "reason": f"disparou em {first['file']}:{first['line']}, mas marcador '{incident['marker']}' nao esta na janela",
            })
            continue
        results.append({**incident, "found": True, "line": first["line"]})
    return results


# --- selftest fixtures and controls -------------------------------------


def make_scratch_workdir():
    return tempfile.mkdtemp(prefix="glintfx-env-sweep-selftest-", dir=os.environ.get("TMPDIR"))


def _write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        handle.write(text)


def _make_fixture_root(scratch, label):
    root = os.path.join(scratch, label)
    os.makedirs(os.path.join(root, "tests", "tools"), exist_ok=True)
    return root


# Positive control: a signal WITH a declaration nearby. Expected:
# passes, 1 signal found, 0 undeclared.
def selftest_positive_control(scratch):
    root = _make_fixture_root(scratch, "positive")
    _write(
        os.path.join(root, "tests", "tools", "check_widget.py"),
        "# ENV-DRIFT (27/08/2026, GODS_LAWS.md GL-40): widget count depends on\n"
        "# an optional tool - declared and handled, same shape\n"
        "# check_readme_test_count.py's own count_optional_tooling_tests()\n"
        "# uses.\n"
        "import shutil\n"
        "if shutil.which('clang-format') is not None:\n"
        "    pass\n",
    )
    _files, hits = sweep_all(root)
    if not hits:
        print("selftest: controle POSITIVO FALHOU (esperava 1 sinal, achou 0)", file=sys.stderr)
        return False
    if any(not h["declared"] for h in hits):
        print(f"selftest: controle POSITIVO FALHOU (esperava todos declarados, achou {hits})", file=sys.stderr)
        return False
    print(f"selftest: controle POSITIVO OK ({len(hits)} sinal(is), todos declarados)")
    return True


# Negative control: the EXACT defect class this gate exists to catch -
# a core-count comparison with NO declaration anywhere nearby.
# Expected: check_env_sweep() reproves, citing file/line/category.
def selftest_negative_control(scratch):
    root = _make_fixture_root(scratch, "negative")
    _write(
        os.path.join(root, "tests", "tools", "check_widget.py"),
        "def masked_paths_cpu_thermal_count():\n"
        "    expected_widgets = 4\n"
        "    if _measure() != expected_widgets:\n"
        "        raise SystemExit(1)\n",
    )
    import contextlib
    import io

    buffer = io.StringIO()
    with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
        result = check_env_sweep(root)
    text = buffer.getvalue()
    if result:
        print("selftest: controle NEGATIVO FALHOU (esperava reprovar comparacao de nucleo sem declaracao, passou)", file=sys.stderr)
        return False
    if "CORE_COUNT" not in text:
        print(f"selftest: controle NEGATIVO FALHOU (reprovou, mas nao citou CORE_COUNT): {text}", file=sys.stderr)
        return False
    print("selftest: controle NEGATIVO OK (comparacao por nucleo sem declaracao reprovada, citando categoria)")
    return True


# Empty-scan floor: a root with none of the swept directories/files
# present must be REFUSED, never presumed clean.
def selftest_empty_scan_control(scratch):
    root = os.path.join(scratch, "empty_scan")
    os.makedirs(root, exist_ok=True)

    import contextlib
    import io

    buffer = io.StringIO()
    with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
        result = check_env_sweep(root)
    text = buffer.getvalue()
    if result:
        print("selftest: controle de VARREDURA VAZIA FALHOU (deveria recusar raiz sem nada varrivel, mas passou)", file=sys.stderr)
        return False
    if "varredura vazia" not in text:
        print("selftest: controle de VARREDURA VAZIA FALHOU (recusou, mas nao disse 'varredura vazia')", file=sys.stderr)
        return False
    print("selftest: controle de VARREDURA VAZIA OK (raiz sem nada varrivel recusada)")
    return True


# Inverse-of-the-obvious control: a file with ZERO env-fact signals
# (a plain gate that never touches machine facts) must pass cleanly,
# never be mistaken for an empty scan or a violation.
def selftest_file_without_signals_control(scratch):
    root = _make_fixture_root(scratch, "no_signals")
    _write(
        os.path.join(root, "tests", "tools", "check_plain.py"),
        "def check_plain():\n    return True\n",
    )
    _files, hits = sweep_all(root)
    if hits:
        print(f"selftest: controle SEM SINAL FALHOU (esperava 0 sinais, achou {hits})", file=sys.stderr)
        return False
    print("selftest: controle SEM SINAL OK (arquivo sem nenhum fato-do-ambiente nao gera sinal)")
    return True


# Baseline-file exemption, by construction (this file's own header
# comment, "Nota honesta"): a JSON/text baseline recorded and versioned
# (the same shape hostconfig_baseline.txt has) never matches any of the
# _ENV_FACT_SIGNALS regexes on its own - it is DATA, not code that
# reads a machine fact. Proven here so the exemption is not just prose.
def selftest_baseline_file_is_not_a_signal_control(scratch):
    root = _make_fixture_root(scratch, "baseline_exempt")
    os.makedirs(os.path.join(root, "tests", "container"), exist_ok=True)
    _write(
        os.path.join(root, "tests", "container", "hostconfig_baseline.txt"),
        '{"Privileged": false, "MaskedPaths": ["/proc/scsi", "/proc/sched_debug"]}\n',
    )
    _files, hits = sweep_all(root)
    if hits:
        print(f"selftest: controle de BASELINE FALHOU (esperava 0 sinais num arquivo de baseline, achou {hits})", file=sys.stderr)
        return False
    print("selftest: controle de BASELINE OK (arquivo de baseline gravado nao e' confundido com fato do ambiente)")
    return True


# OUTPUT_ENCODING positive control: um caractere fora de cp1252 E o
# remedio (`.reconfigure(`) presentes no MESMO arquivo, mas separados
# por mais de _DECLARATION_WINDOW (50) linhas de enchimento - prova
# que a declaracao desta categoria E' ARQUIVO INTEIRO, nunca janela
# (se fosse janela, este controle reprovaria por engano).
def selftest_output_encoding_positive_control(scratch):
    root = _make_fixture_root(scratch, "output_encoding_positive")
    padding = "\n".join(f"# linha de enchimento {i}" for i in range(_DECLARATION_WINDOW + 10))
    _write(
        os.path.join(root, "tests", "tools", "check_widget.py"),
        "import sys\n"
        "sys.stdout.reconfigure(encoding='utf-8', errors='backslashreplace')\n"
        f"{padding}\n"
        "print('ok ✅')\n",
    )
    _files, hits = sweep_all(root)
    output_hits = [h for h in hits if h["category"] == "OUTPUT_ENCODING"]
    if not output_hits:
        print("selftest: controle POSITIVO OUTPUT_ENCODING FALHOU (esperava 1 sinal, achou 0)", file=sys.stderr)
        return False
    if any(not h["declared"] for h in output_hits):
        print(
            f"selftest: controle POSITIVO OUTPUT_ENCODING FALHOU (remedio esta a mais de "
            f"{_DECLARATION_WINDOW} linhas do sinal - deveria contar como declarado, escopo e' "
            f"arquivo inteiro, nao janela): {output_hits}",
            file=sys.stderr,
        )
        return False
    print(
        f"selftest: controle POSITIVO OUTPUT_ENCODING OK ({len(output_hits)} sinal(is), declarado "
        "por remedio em arquivo inteiro, mesmo fora da janela de linhas)"
    )
    return True


# OUTPUT_ENCODING negative control: a MESMA doenca que crashou
# check_test_parity.py de verdade, plantada e sem o remedio - GODS_LAWS.md
# L-36, todo portao novo nasce PROVADO VERMELHO antes de contar como
# portao.
def selftest_output_encoding_negative_control(scratch):
    root = _make_fixture_root(scratch, "output_encoding_negative")
    _write(
        os.path.join(root, "tests", "tools", "check_widget.py"),
        "print('ok ✅')\n",
    )
    import contextlib
    import io

    buffer = io.StringIO()
    with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
        result = check_env_sweep(root)
    text = buffer.getvalue()
    if result:
        print(
            "selftest: controle NEGATIVO OUTPUT_ENCODING FALHOU (esperava reprovar print fora de "
            "cp1252 sem reconfigure, passou)",
            file=sys.stderr,
        )
        return False
    if "OUTPUT_ENCODING" not in text:
        print(
            f"selftest: controle NEGATIVO OUTPUT_ENCODING FALHOU (reprovou, mas nao citou "
            f"OUTPUT_ENCODING): {text}",
            file=sys.stderr,
        )
        return False
    print("selftest: controle NEGATIVO OUTPUT_ENCODING OK (print fora de cp1252 sem remedio reprovado, citando categoria)")
    return True


# Limitacao declarada desta categoria (restrita a .py): um .ps1 com o
# MESMO caractere fora de cp1252 nao deve gerar sinal - o crash medido
# e' do modo texto estrito do Python, nao do pwsh (ver o comentario de
# _OUTPUT_ENCODING_SIGNAL acima).
def selftest_output_encoding_non_python_exempt_control(scratch):
    root = os.path.join(scratch, "output_encoding_non_python")
    os.makedirs(os.path.join(root, "tools", "ci"), exist_ok=True)
    _write(
        os.path.join(root, "tools", "ci", "warn.ps1"),
        "# aviso ⚠️ sem remedio - .ps1 nao entra nesta categoria, por desenho\n"
        "Write-Host 'ok'\n",
    )
    _files, hits = sweep_all(root)
    output_hits = [h for h in hits if h["category"] == "OUTPUT_ENCODING"]
    if output_hits:
        print(
            f"selftest: controle NAO-PYTHON OUTPUT_ENCODING FALHOU (esperava 0 sinais fora de .py, "
            f"achou {output_hits})",
            file=sys.stderr,
        )
        return False
    print("selftest: controle NAO-PYTHON OUTPUT_ENCODING OK (.ps1 fora do escopo desta categoria, por desenho)")
    return True


# LINE_ENDING controls for PowerShell backtick escapes (ENV-SWEEP-LINE-ENDING-PS).
# Inside double quotes a PowerShell backtick is the escape for a control
# character: backtick-r is CR and backtick-n is LF. The LINE_ENDING pattern
# used to see only the literal two characters backslash-r backslash-n, so a
# PowerShell comparison against a CR or LF went unswept. A backtick is an
# escape only when a double quote follows it (about_Special_Characters), so
# the pattern requires that lookahead: a backtick before a letter, such as a
# command word in a comment, is not a signal. GODS_LAWS.md GL-04: environment
# fact (fato do ambiente) - the CR and LF in these fixtures are the measured
# machine facts the gate must see.
def _check_capturing(root):
    import contextlib
    import io

    buffer = io.StringIO()
    with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
        result = check_env_sweep(root)
    return result, buffer.getvalue()


def selftest_line_ending_backtick_r_control(scratch):
    root = _make_fixture_root(scratch, "line_ending_backtick_r")
    _write(
        os.path.join(root, "tests", "tools", "check_newline.ps1"),
        "$limpo = $saida.Replace(\"`r\", '')\n",
    )
    result, text = _check_capturing(root)
    if result:
        print("selftest: controle CR de PS FALHOU (esperava reprovar \"`r\" sem declaracao, passou)", file=sys.stderr)
        return False
    if "LINE_ENDING" not in text:
        print(f"selftest: controle CR de PS FALHOU (reprovou, mas nao citou LINE_ENDING): {text}", file=sys.stderr)
        return False
    print("selftest: controle CR de PS OK (\"`r\" sem declaracao reprovado, citando LINE_ENDING)")
    return True


def selftest_line_ending_backtick_n_control(scratch):
    root = _make_fixture_root(scratch, "line_ending_backtick_n")
    _write(
        os.path.join(root, "tests", "tools", "check_newline_lf.ps1"),
        "$quebrado = \"a`n\"\n",
    )
    result, text = _check_capturing(root)
    if result:
        print("selftest: controle LF de PS FALHOU (esperava reprovar \"a`n\" sem declaracao, passou)", file=sys.stderr)
        return False
    if "LINE_ENDING" not in text:
        print(f"selftest: controle LF de PS FALHOU (reprovou, mas nao citou LINE_ENDING): {text}", file=sys.stderr)
        return False
    print("selftest: controle LF de PS OK (\"a`n\" sem declaracao reprovado, citando LINE_ENDING)")
    return True


def selftest_line_ending_backtick_word_control(scratch):
    root = _make_fixture_root(scratch, "line_ending_backtick_word")
    _write(
        os.path.join(root, "tests", "tools", "check_comment_run.ps1"),
        "# o texto `run: fica so em comentario, sem crase de escape\n",
    )
    _files, hits = sweep_all(root)
    line_ending_hits = [h for h in hits if h["category"] == "LINE_ENDING"]
    if line_ending_hits:
        print(f"selftest: controle de CRASE-PALAVRA FALHOU (esperava 0 sinais LINE_ENDING, achou {line_ending_hits})", file=sys.stderr)
        return False
    print("selftest: controle de CRASE-PALAVRA OK (crase antes de letra, como `run:`, nao e' escape de fim de linha)")
    return True


def selftest_calibration_control(project_root):
    """Runs calibrate_against_known_incidents() against the REAL
    project tree (the one --selftest was invoked from, resolved the
    same way real_main() would) and requires ALL of `_KNOWN_INCIDENTS`
    to be found - the calibration TODO.md's own GATE-ENV-SWEEP item
    demands.
    """
    results = calibrate_against_known_incidents(project_root)
    found = [r for r in results if r["found"]]
    missing = [r for r in results if not r["found"]]
    for r in results:
        status = "OK" if r["found"] else f"NAO ACHADO ({r.get('reason', '?')})"
        print(f"selftest: calibracao incidente {r['n']} ({r['what']}): {status}")
    if missing:
        print(
            f"selftest: controle de CALIBRACAO FALHOU ({len(found)}/{len(results)} encarnacoes "
            f"conhecidas reencontradas - faltam: {[m['n'] for m in missing]})",
            file=sys.stderr,
        )
        return False
    print(f"selftest: controle de CALIBRACAO OK ({len(found)}/{len(results)} encarnacoes conhecidas reencontradas)")
    return True


def _project_root_from_this_file():
    # tests/tools/check_env_sweep.py -> two parents up is the project root.
    return os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def _run_all_controls(scratch):
    return [
        selftest_positive_control(scratch),
        selftest_negative_control(scratch),
        selftest_empty_scan_control(scratch),
        selftest_file_without_signals_control(scratch),
        selftest_baseline_file_is_not_a_signal_control(scratch),
        selftest_output_encoding_positive_control(scratch),
        selftest_output_encoding_negative_control(scratch),
        selftest_output_encoding_non_python_exempt_control(scratch),
        selftest_line_ending_backtick_r_control(scratch),
        selftest_line_ending_backtick_n_control(scratch),
        selftest_line_ending_backtick_word_control(scratch),
        selftest_calibration_control(_project_root_from_this_file()),
    ]


def selftest_main():
    _selftest_entry_guard_control()
    scratch = make_scratch_workdir()
    try:
        controls = _run_all_controls(scratch)
        if not all(controls):
            print("check_env_sweep.py --selftest: FALHOU (ver acima)", file=sys.stderr)
            sys.exit(1)
        print(f"check_env_sweep.py --selftest: os {len(controls)} controles OK")
    finally:
        import shutil

        shutil.rmtree(scratch, ignore_errors=True)


def main():
    args = sys.argv[1:]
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
        print("check_env_sweep.py: FALHOU: --selftest não rodou o selftest "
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
        ("não rodou", ["check_env_sweep.py", "--selftest"], False, 1,
         "check_env_sweep.py: FALHOU: --selftest não rodou o selftest "
         "(o main não o despachou ou recusou os argumentos)\n"),
        ("rodou", ["check_env_sweep.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["check_env_sweep.py"], False, None, ""),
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
