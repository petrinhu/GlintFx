#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_ci_system_uniformity.py - CI-SPLIT-PER-OS A3b (docs/plano-ci-
# split-per-os.md secao 4.4, 4 itens): a matriz enxuta so' varia nas
# chaves permitidas, nenhum passo fora do preparo bifurca comportamento
# por sistema, cada script de preparo tem entrada de matriz (e vice-
# versa), e todo alvo de tools/ci/systems.txt tem entrada com "piso de
# ferramentas". GODS_LAWS.md GL-04: paridade entre sistemas e' promessa
# publica, provada aqui, nao assumida.
#
# LEITURA DE TEXTO puro do ci.yml (GODS_LAWS.md GL-09, nunca executa
# nada) - mesmo padrao dos portoes irmaos (check_ci_systems_source.py,
# check_ci_step_independence.py, check_container_fixture_inventory.py).
# extract_job_block importado de ci_systems.py (A3a-fix: morava em
# check_ci_systems_source.py, mas esse modulo passou a importar
# extract_matrix_entries() DAQUI - import circular real, medido
# (ImportError). Movida para ci_systems.py, a biblioteca comum que os
# dois portoes ja importavam sem ciclo; a QUARTA copia da mesma funcao
# virava a QUINTA, reaproveitar reduz a divida em vez de aumenta-la,
# GODS_LAWS.md GL-17 regra de 3).
#
# Usage:
#   check_ci_system_uniformity.py --check <ci.yml> <systems.txt> <env_dir>
#   check_ci_system_uniformity.py --selftest

import builtins
import os
import re
import subprocess
import sys
import tempfile

from pathlib import Path

from selftest_scratch import remove_scratch

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ci_systems  # noqa: E402
from ci_systems import extract_job_block  # noqa: E402
from check_pkg_dep_coverage import install_text_from_script, install_tokens  # noqa: E402

SCRIPT_NAME = "check_ci_system_uniformity.py"

# Jobs "por sistema" no modelo astrometrica (um job por alvo). The fail-fast
# of EVERY matrix job does not come from this list: item (7) checks it
# by enumerating the jobs of ci.yml (FAIL-FAST-PORTAO). O job `windows` nao tem script de preparo proprio (FATO,
# D-A12 do CTO: "o preparo dele e' pwsh dentro do ci.yml") - os itens
# (3) e (4) desta fatia ficam restritos a familia LINUX por isso; os
# itens (1) e (2) continuam valendo para os dois jobs.
_JOBS_POR_SISTEMA = ("linux", "linux-camada2", "windows")
_JOBS_LINUX = ("linux", "linux-camada2")  # o segundo usa os passos do primeiro, por ancora YAML
_STEPS_ALIAS_RE = re.compile(r"^    steps: \*passos_linux\s*$")

# Nome do passo que legitimamente despacha por sistema (unico onde
# `matrix.slug` e' esperado, dentro do proprio `run:` - o item (2) so'
# proibe CONDICAO `if:` que cite sistema, nao o despacho em si).
_PASSO_DE_PREPARO = "Instalar toolchain"

_PISO_STEP_NAME = "Piso de ferramentas"


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


# --- (1) entradas de matriz diferem so' nas chaves permitidas ----------

# Extracao por INDENTACAO RELATIVA a propria linha "include:" - nunca
# um numero fixo de espacos (YAML aninha por indentacao, e um numero
# fixo quebra se o job mudar de profundidade). Cada entrada comeca com
# uma linha "- chave: valor" na indentacao "include_indent + 2"; campos
# seguintes da MESMA entrada ficam na indentacao "include_indent + 4".
_INCLUDE_LINE_RE = re.compile(r"^(\s*)include:\s*$")
_ENTRY_START_RE = re.compile(r"^- (\w+):\s*(.*)$")
_ENTRY_FIELD_RE = re.compile(r"^(\w+):\s*(.*)$")


def extract_matrix_entries(job_block_text):
    lines = job_block_text.splitlines()
    include_indent = None
    entries = []
    current = None
    for line in lines:
        if include_indent is None:
            m = _INCLUDE_LINE_RE.match(line)
            if m:
                include_indent = len(m.group(1))
            continue
        if not line.strip():
            continue
        indent = len(line) - len(line.lstrip(" "))
        if indent <= include_indent:
            break
        content = line.lstrip(" ")
        m_entry = _ENTRY_START_RE.match(content)
        if m_entry:
            if current is not None:
                entries.append(current)
            current = {m_entry.group(1): m_entry.group(2)}
            continue
        m_field = _ENTRY_FIELD_RE.match(content)
        if m_field and current is not None:
            current[m_field.group(1)] = m_field.group(2)
    if current is not None:
        entries.append(current)
    return entries


def _matrix_key_uniformity_errors(job_name, ci_yml_text):
    errors = []
    job_block = extract_job_block(ci_yml_text, job_name)
    if job_block is None:
        return errors  # job ausente e' erro de OUTRO check (2/3/4), nao deste
    entries = extract_matrix_entries(job_block)
    if not entries:
        errors.append(f"job {job_name!r}: matrix.include vazio ou nao encontrado")
        return errors
    chaves_base = frozenset(entries[0].keys())
    for i, entry in enumerate(entries):
        chaves = frozenset(entry.keys())
        if chaves != chaves_base:
            extras = sorted(chaves - chaves_base)
            faltando = sorted(chaves_base - chaves)
            rotulo = entry.get("nome", f"entrada #{i}")
            detalhe = []
            if extras:
                detalhe.append(f"chave(s) extra {extras}")
            if faltando:
                detalhe.append(f"chave(s) faltando {faltando}")
            errors.append(
                f"job {job_name!r}, entrada {rotulo!r}: difere da primeira entrada em "
                + " e ".join(detalhe)
            )
    return errors


# --- (2) nenhum passo fora do preparo bifurca por sistema, nem em if: --
# nem dentro do proprio `run:` -----------------------------------------
#
# S3 (revisao do main, achado real contra a arvore da A3b, nao suposto):
# o texto do plano (4.4, item 2) so' fala em `if:`, mas o PROPOSITO da
# secao - "o conserto por sistema mora so' no preparo" - e' violado
# igual por um condicional escondido dentro do shell: um passo SEM
# `if:` cujo `run:` faz `if [ "${{ matrix.slug }}" = arch ]; then ...;
# fi` bifurca por sistema do mesmo jeito, e o check antigo (so' linha
# `if:`) nao via. Cobrir os dois: a condicao YAML (`if:`, sem `${{ }}`,
# forma `matrix.slug == 'arch'`) E qualquer comparacao dentro do texto
# `run:` (bash, com `${{ }}` explicito: `= `, `==`, `!=`, `case ... in`,
# `[[ ... ]]`). Composicao de NOME/CAMINHO com `${{ matrix.slug }}`
# (ex.: `name: parity-inv-${{ matrix.slug }}-...`) continua permitida -
# so' reprova quando o valor e' COMPARADO, nao quando so' e' citado.

_STEP_NAME_RE = re.compile(r"^\s*-\s*name:\s*(.+?)\s*$")
_IF_LINE_RE = re.compile(r"^\s*if:\s*(.+?)\s*$")
_SISTEMA_REF_RE = re.compile(r"matrix\.(slug|imagem|nome)\b")
_RUN_SYSTEM_COMPARISON_RE = re.compile(
    r"\[\[?\s*\"?\$\{\{\s*matrix\.(?:slug|imagem)\s*\}\}\"?\s*(?:=|==|!=)"
    r"|(?:=|==|!=)\s*\"?\$\{\{\s*matrix\.(?:slug|imagem)\s*\}\}\"?"
    r"|case\s+\"?\$\{\{\s*matrix\.(?:slug|imagem)\s*\}\}\"?\s+in"
)


def _step_bifurca_por_sistema_errors(job_name, ci_yml_text):
    errors = []
    job_block = extract_job_block(ci_yml_text, job_name)
    if job_block is None:
        return errors
    nome_atual = "<passo sem nome ainda>"
    for line in job_block.splitlines():
        m_name = _STEP_NAME_RE.match(line)
        if m_name:
            nome_atual = m_name.group(1)
            continue
        if nome_atual == _PASSO_DE_PREPARO:
            continue
        m_if = _IF_LINE_RE.match(line)
        if m_if:
            condicao = m_if.group(1)
            if _SISTEMA_REF_RE.search(condicao):
                errors.append(
                    f"job {job_name!r}, passo {nome_atual!r}: if: cita sistema fora do preparo "
                    f"({condicao!r}) - GODS_LAWS.md GL-04, paridade exige comportamento igual em "
                    f"todo sistema"
                )
            continue
        if _RUN_SYSTEM_COMPARISON_RE.search(line):
            errors.append(
                f"job {job_name!r}, passo {nome_atual!r}: run: compara sistema fora do preparo "
                f"({line.strip()!r}) - GODS_LAWS.md GL-04, o conserto por sistema mora so' no "
                f"preparo; citar ${{{{ matrix.slug }}}} para compor nome/caminho continua "
                f"permitido, so' a COMPARACAO reprova"
            )
    return errors


# --- (3) todo tools/ci/env/*.sh tem entrada de matriz, e vice-versa ----
# Restrito a familia LINUX (FATO: windows nao tem script de preparo
# proprio - D-A12 do CTO, "o preparo dele e' pwsh dentro do ci.yml").


def _env_scripts(env_dir):
    """(slugs dos scripts em env_dir, quantos vinculos para diretorio foram pulados). So' conta
    arquivo: um diretorio chamado slug.sh, ou um vinculo para diretorio, nao e script."""
    slugs = set()
    dir_links = 0
    for path in sorted(Path(env_dir).glob("*.sh")):
        if path.is_symlink() and path.is_dir():
            dir_links += 1
        elif path.is_file():
            slugs.add(path.stem)
    return slugs, dir_links


def _env_script_correspondence_errors(env_dir, systems):
    errors = []
    linux_slugs = set(ci_systems.slugs_of_family(systems, "linux"))
    script_slugs, _dir_links = _env_scripts(env_dir)

    so_no_systems = sorted(linux_slugs - script_slugs)
    for slug in so_no_systems:
        errors.append(
            f"slug {slug!r} (familia linux, tools/ci/systems.txt) nao tem script "
            f"tools/ci/env/{slug}.sh"
        )
    so_no_script = sorted(script_slugs - linux_slugs)
    for slug in so_no_script:
        errors.append(
            f"tools/ci/env/{slug}.sh existe mas {slug!r} nao e' um slug de familia linux em "
            f"tools/ci/systems.txt"
        )
    return errors


# --- (5) todo script de familia linux instala python3/python -----------
# B1 (revisao do CTO): o plano (secao 4.7) exige python3 explicito em
# TODO script, sem excecao por "a imagem ja traz de fabrica" - "de
# fabrica" e' fato do dia da medicao, nao garantia. tools/ci/env/
# cachyos.sh chegou a essa fatia SEM o pacote, com essa mesma
# justificativa (defeito real, corrigido no script). Reaproveita a
# extracao de check_pkg_dep_coverage.py (install_text_from_script/
# install_tokens), nunca reimplementada aqui - mesmo padrao de reduzir
# divida em vez de aumentar (GODS_LAWS.md GL-17).
#
# --- (6) A3c (D-A13), G4: todo script de familia linux instala git ----
# tambem - mesma forma que (5), generalizada para nao triplicar a
# mesma checagem. A regressao real (run 36110716884) foi exatamente
# git faltando no momento em que um passo precisava dele; G1/G2
# (check_ci_step_independence.py) provam a ORDEM certa no ci.yml, G4
# prova que o PACOTE esta mesmo declarado no script de cada sistema.

_PYTHON_PACKAGE_TOKENS = frozenset({"python3", "python"})
_GIT_PACKAGE_TOKENS = frozenset({"git"})


def _script_installs_package_errors(env_dir, systems, package_tokens, motivo):
    errors = []
    linux_slugs = sorted(ci_systems.slugs_of_family(systems, "linux"))
    for slug in linux_slugs:
        script_path = Path(env_dir) / f"{slug}.sh"
        if not script_path.is_file():
            continue  # ja reportado pelo item (3), nao duplica
        script_text = script_path.read_text(encoding="utf-8", errors="replace")
        tokens = install_tokens(install_text_from_script(script_text))
        if not (tokens & package_tokens):
            nomes = "/".join(sorted(package_tokens))
            errors.append(f"tools/ci/env/{slug}.sh nao instala {nomes} explicitamente ({motivo})")
    return errors


def _script_installs_python_errors(env_dir, systems):
    return _script_installs_package_errors(
        env_dir, systems, _PYTHON_PACKAGE_TOKENS, "docs/plans/plano-ci-split-per-os.md secao 4.7"
    )


def _script_installs_git_errors(env_dir, systems):
    return _script_installs_package_errors(
        env_dir, systems, _GIT_PACKAGE_TOKENS, "A3c/D-A13, G4 - regressao real do run 36110716884"
    )


# --- (4) todo alvo de tools/ci/systems.txt tem entrada, com piso -------
# Restrito a familia LINUX pelo mesmo motivo do item (3) - o piso de
# ferramentas (passo dedicado) so' existe no job `linux` nesta fatia.


def _target_has_entry_and_floor_errors(ci_yml_text, systems):
    errors = []
    linux_slugs = set(ci_systems.slugs_of_family(systems, "linux"))
    blocks = {name: extract_job_block(ci_yml_text, name) for name in _JOBS_LINUX}
    if blocks["linux"] is None:
        fail("job 'linux' nao encontrado no ci.yml")
    blocks = {name: block for name, block in blocks.items() if block is not None}

    matrix_slugs = set()
    for block in blocks.values():
        for entry in extract_matrix_entries(block):
            if "slug" in entry:
                matrix_slugs.add(entry["slug"])

    sem_entrada = sorted(linux_slugs - matrix_slugs)
    for slug in sem_entrada:
        errors.append(
            f"slug {slug!r} (tools/ci/systems.txt, familia linux) nao tem entrada na matriz "
            f"dos jobs {list(blocks)}"
        )

    for name, block in blocks.items():
        lines = block.splitlines()
        if name != "linux" and any(_STEPS_ALIAS_RE.match(line) for line in lines):
            continue  # same steps as `linux`, checked there
        tem_piso = any(
            _STEP_NAME_RE.match(line) and _STEP_NAME_RE.match(line).group(1) == _PISO_STEP_NAME for line in lines
        )
        if not tem_piso and linux_slugs:
            errors.append(
                f"job {name!r} nao tem passo {_PISO_STEP_NAME!r} - alvo(s) {sorted(linux_slugs)} "
                f"sem piso de ferramentas provado"
            )
    return errors


# --- (7) fail-fast of every matrix job (FAIL-FAST-PORTAO) ----------------
# Jobs are enumerated from the ci.yml itself, never from _JOBS_POR_SISTEMA:
# every job with `strategy:` and `matrix:` must carry `fail-fast` with the
# exact expression that keeps the matrix complete on pull_request unless the
# `ci-completo` or the `fecha-parte` label is set. GitHub's default is true, so a missing key is
# an error. The exemption list is CLOSED: adding an entry is a decision of
# the main, never a side effect of editing the checker.
_FAIL_FAST_EXPECTED = (
    "${{ github.event_name == 'pull_request' && "
    "!contains(github.event.pull_request.labels.*.name, 'ci-completo') && "
    "!contains(github.event.pull_request.labels.*.name, 'fecha-parte') }}"
)
_FAIL_FAST_EXEMPT = {
    "windows-debug-varredura": (
        "false",
        "exempt by decision of the main: born in 250095e6, after the EFIC-FAIL-FAST rule (00dac1e7)",
    ),
}
_JOBS_HEADER_RE = re.compile(r"^jobs:\s*$")
_TOP_KEY_RE = re.compile(r"^[^\s#]")
_JOB_KEY_RE = re.compile(r"^  ([A-Za-z0-9_][A-Za-z0-9_.-]*):\s*$")
_STRATEGY_RE = re.compile(r"^    strategy:\s*$")
_MATRIX_RE = re.compile(r"^      matrix:\s*$")
_FAIL_FAST_KEY_RE = re.compile(r"^      fail-fast:\s*(.*?)\s*$")


def _job_names(ci_yml_text):
    names = []
    in_jobs = False
    for line in ci_yml_text.splitlines():
        if not in_jobs:
            in_jobs = bool(_JOBS_HEADER_RE.match(line))
            continue
        if _TOP_KEY_RE.match(line):
            break
        match = _JOB_KEY_RE.match(line)
        if match:
            names.append(match.group(1))
    return names


def _is_matrix_job_block(block_lines):
    return any(_STRATEGY_RE.match(line) for line in block_lines) and any(
        _MATRIX_RE.match(line) for line in block_lines
    )


def _fail_fast_scan(ci_yml_text):
    """Returns (scanned, exempt, no_matrix, errors): matrix blocks, exempt ones, strategy blocks without matrix
    (declared, out of reach of the check), and the problems."""
    errors = []
    scanned = 0
    exempt = 0
    no_matrix = 0
    for job_name in _job_names(ci_yml_text):
        block = extract_job_block(ci_yml_text, job_name)
        if block is None:
            continue
        block_lines = block.splitlines()
        if not _is_matrix_job_block(block_lines):
            if any(_STRATEGY_RE.match(line) for line in block_lines):
                no_matrix += 1
            continue
        scanned += 1
        values = [m.group(1) for m in map(_FAIL_FAST_KEY_RE.match, block.splitlines()) if m]
        if not values:
            errors.append(
                f"job {job_name!r}: chave fail-fast ausente no strategy (o padrao do GitHub e true; reprova)"
            )
            continue
        if len(values) > 1:
            errors.append(f"job {job_name!r}: chave fail-fast repetida ({len(values)} ocorrencias)")
            continue
        value = values[0]
        if job_name in _FAIL_FAST_EXEMPT:
            exempt += 1
            exempt_value, reason = _FAIL_FAST_EXEMPT[job_name]
            if value != exempt_value:
                errors.append(
                    f"job {job_name!r}: fail-fast = {value!r}, isencao exige {exempt_value!r} (motivo: {reason})"
                )
            continue
        if value != _FAIL_FAST_EXPECTED:
            errors.append(
                f"job {job_name!r}: fail-fast = {value!r}, esperada a expressao exata "
                f"(pull_request sem os rotulos ci-completo e fecha-parte)"
            )
    return scanned, exempt, no_matrix, errors


def _fail_fast_report(scanned, exempt, no_matrix):
    return (
        f"fail-fast varreu {scanned} bloco(s) de matriz, {exempt} isento(s), "
        f"{no_matrix} strategy sem matrix, fora do alcance"
    )


def _fail_fast_errors(ci_yml_text):
    scanned, _exempt, _no_matrix, errors = _fail_fast_scan(ci_yml_text)
    if scanned == 0:
        errors.append("fail-fast: varredura vazia - 0 blocos strategy/matrix no ci.yml (GL-40: contou zero, reprova)")
    return errors


# --- veredito completo --------------------------------------------------


def run_check(ci_yml_text, systems, env_dir):
    errors = []
    for job_name in _JOBS_POR_SISTEMA:
        errors.extend(_matrix_key_uniformity_errors(job_name, ci_yml_text))
        errors.extend(_step_bifurca_por_sistema_errors(job_name, ci_yml_text))
    errors.extend(_env_script_correspondence_errors(env_dir, systems))
    errors.extend(_script_installs_python_errors(env_dir, systems))
    errors.extend(_script_installs_git_errors(env_dir, systems))
    errors.extend(_target_has_entry_and_floor_errors(ci_yml_text, systems))
    errors.extend(_fail_fast_errors(ci_yml_text))
    return errors


# --- modo real -----------------------------------------------------------


def _read_file(path):
    try:
        with open(path, "r", encoding="utf-8") as handle:
            return handle.read()
    except OSError as exc:
        fail(f"arquivo nao encontrado: {path} ({exc})")


def real_main(args):
    if len(args) != 3:
        fail("usage: check_ci_system_uniformity.py --check <ci.yml> <systems.txt> <env_dir>")
    ci_yml_path, systems_path, env_dir = args

    ci_yml_text = _read_file(ci_yml_path)
    try:
        systems = ci_systems.parse_systems_text(_read_file(systems_path), source_label=systems_path)
    except ci_systems.CiSystemsError as exc:
        fail(str(exc))

    if not Path(env_dir).is_dir():
        fail(f"diretorio nao encontrado: {env_dir}")

    # GATE-SYMLINK-ENUMERATION: a link to a DIRECTORY is not a script; it is counted and declared, never read.
    _slugs, dir_links = _env_scripts(env_dir)
    if dir_links:
        print(f"{SCRIPT_NAME}: {dir_links} vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)")

    scanned, exempt, no_matrix, _ff_errors = _fail_fast_scan(ci_yml_text)
    print(f"{SCRIPT_NAME}: {_fail_fast_report(scanned, exempt, no_matrix)}")
    errors = run_check(ci_yml_text, systems, env_dir)
    if errors:
        print(f"{SCRIPT_NAME}: REPROVADO ({len(errors)} problema(s)):", file=sys.stderr)
        for error in errors:
            print(f"  - {error}", file=sys.stderr)
        sys.exit(1)

    print(
        f"{SCRIPT_NAME}: OK - matriz enxuta uniforme, nenhum passo bifurca por sistema fora do "
        f"preparo, scripts de env/ correspondem a systems.txt, todo alvo linux tem entrada + piso"
    )


# --- selftest --------------------------------------------------------

_FAKE_SYSTEMS = {"fedora": "linux", "ubuntu": "linux", "windows": "windows"}

_FAKE_CI_YML_GOOD = """\
jobs:
  linux:
    strategy:
      fail-fast: ${{ github.event_name == 'pull_request' && !contains(github.event.pull_request.labels.*.name, 'ci-completo') && !contains(github.event.pull_request.labels.*.name, 'fecha-parte') }}
      matrix:
        include:
          - nome: Fedora - compartilhado
            slug: fedora
            imagem: fedora:latest
            modo: compartilhado
          - nome: Fedora - estatico
            slug: fedora
            imagem: fedora:latest
            modo: estatico
          - nome: Ubuntu - compartilhado
            slug: ubuntu
            imagem: ubuntu:latest
            modo: compartilhado
    steps:
      - name: Instalar toolchain
        run: bash tools/ci/env/${{ matrix.slug }}.sh
      - name: Piso de ferramentas
        run: echo ok
      - name: Versoes da toolchain
        run: echo ok
  windows:
    strategy:
      fail-fast: ${{ github.event_name == 'pull_request' && !contains(github.event.pull_request.labels.*.name, 'ci-completo') && !contains(github.event.pull_request.labels.*.name, 'fecha-parte') }}
      matrix:
        include:
          - nome: Windows - compartilhado
            slug: windows
            modo: compartilhado
    steps:
      - name: Instalar toolchain
        run: echo pwsh aqui
"""


# tempfile.mkdtemp() (stdlib, portatil - GODS_LAWS.md L-44, nunca
# caminho absoluto de sessao/maquina em arquivo versionado): cada
# selftest ganha um diretorio TEMPORARIO proprio, nunca reaproveitado
# entre selftests nem escrito num caminho fixo.
# B1 (revisao do CTO)/G4 (A3c): scripts fixture precisam de uma linha
# de instalacao MINIMA com "python3" E "git", senao as checagens (5) e
# (6) reprovam todo selftest que usa esta fixture, mesmo os que testam
# outra coisa. `com_python=False`/`com_git=False` sao os casos
# NEGATIVOS, usados so' pelos selftests dos proprios itens (5)/(6).
def _fake_env_dir(rotulo, slugs, com_python=True, com_git=True):
    d = Path(tempfile.mkdtemp(prefix=f"glintfx-uniformity-selftest-{rotulo}-"))
    pacotes = ["gcc"]
    if com_python:
        pacotes.append("python3")
    if com_git:
        pacotes.append("git")
    for slug in slugs:
        (d / f"{slug}.sh").write_text(f"#!/usr/bin/env bash\ndnf -y install {' '.join(pacotes)}\n")
    return str(d)


# --- (7) fail-fast controls (FAIL-FAST-PORTAO) ---------------------------

_FAIL_FAST_LINE = "      fail-fast: " + _FAIL_FAST_EXPECTED


def selftest_fail_fast_positive_control():
    # Both blocks of the good fixture carry the exact expression: two blocks scanned, zero errors.
    scanned, _exempt, _no_matrix, errors = _fail_fast_scan(_FAKE_CI_YML_GOOD)
    if scanned != 2 or errors:
        print(f"selftest: FAIL-FAST-POSITIVO FALHOU (esperava 2 blocos e zero erros, veio {scanned} e {errors})",
              file=sys.stderr)
        return False
    print("selftest: FAIL-FAST-POSITIVO OK (2 blocos com a expressao exata passam)")
    return True


def selftest_fail_fast_wrong_value_reproves():
    # Only the first block (linux) gets `false`: the error must name that job.
    ci_false = _FAKE_CI_YML_GOOD.replace(_FAIL_FAST_LINE, "      fail-fast: false", 1)
    errors = _fail_fast_errors(ci_false)
    if not any("'linux'" in error and "fail-fast" in error for error in errors):
        print(f"selftest: FAIL-FAST-NEGATIVO FALHOU (deveria nomear 'linux' com fail-fast errado: {errors})",
              file=sys.stderr)
        return False
    print(f"selftest: FAIL-FAST-NEGATIVO OK (valor errado reprova nomeando o job: {errors})")
    return True


def selftest_fail_fast_empty_scan_reproves():
    # A ci.yml with no strategy/matrix block must not pass silently (GL-40: zero blocks reproves).
    errors = _fail_fast_errors("jobs:\n  linux:\n    steps: []\n")
    if not any("varredura vazia" in error for error in errors):
        print(f"selftest: FAIL-FAST-VAZIO FALHOU (deveria reprovar varredura vazia: {errors})", file=sys.stderr)
        return False
    print(f"selftest: FAIL-FAST-VAZIO OK (zero blocos reprova: {errors})")
    return True


_FAIL_FAST_EXEMPT_BLOCK = (
    "  windows-debug-varredura:\n"
    "    strategy:\n"
    "      fail-fast: {value}\n"
    "      matrix:\n"
    "        include:\n"
    "          - slug: windows\n"
    "    steps: []\n"
)


def selftest_fail_fast_exempt_exact_reproves():
    # The exempt job carries `false || true`: CONTAINS `false`, so only an exact comparison refuses it.
    # Through run_check, and the refusal must name the job and the reason of the exemption.
    ci_superset = _FAKE_CI_YML_GOOD + _FAIL_FAST_EXEMPT_BLOCK.format(value="false || true")
    env_dir = _fake_env_dir("isencao-subconjunto", ["fedora", "ubuntu"])
    errors = run_check(ci_superset, _FAKE_SYSTEMS, env_dir)
    if not any("'windows-debug-varredura'" in error and "250095e6" in error for error in errors):
        print(f"selftest: FAIL-FAST-ISENCAO-EXATA FALHOU (deveria nomear o job isento e o motivo: {errors})",
              file=sys.stderr)
        return False
    print(f"selftest: FAIL-FAST-ISENCAO-EXATA OK (isencao que contem false reprova com o motivo: {errors})")
    return True


def selftest_fail_fast_exempt_exact_false_passes():
    # Positive twin: the exact `false` on the exempt job passes and is counted as exempt.
    ci_exato = _FAKE_CI_YML_GOOD + _FAIL_FAST_EXEMPT_BLOCK.format(value="false")
    env_dir = _fake_env_dir("isencao-exata", ["fedora", "ubuntu"])
    errors = run_check(ci_exato, _FAKE_SYSTEMS, env_dir)
    scanned, exempt, _no_matrix, _ff = _fail_fast_scan(ci_exato)
    if errors or scanned != 3 or exempt != 1:
        print(f"selftest: FAIL-FAST-ISENCAO-EXATA-POSITIVO FALHOU (esperava zero erros, 3 blocos e 1 isento: "
              f"{errors}, {scanned}, {exempt})", file=sys.stderr)
        return False
    print("selftest: FAIL-FAST-ISENCAO-EXATA-POSITIVO OK (false exato passa e conta como isento)")
    return True


def selftest_fail_fast_superset_value_reproves():
    # The exact expression plus extra text CONTAINS the expression: an exact comparison must still reprove it.
    ci_superset = _FAKE_CI_YML_GOOD.replace(_FAIL_FAST_LINE, _FAIL_FAST_LINE + " || false", 1)
    errors = _fail_fast_errors(ci_superset)
    if not any("'linux'" in error and "fail-fast" in error for error in errors):
        print(f"selftest: FAIL-FAST-SUBCONJUNTO FALHOU (expressao com sufixo deveria reprovar 'linux': {errors})",
              file=sys.stderr)
        return False
    print(f"selftest: FAIL-FAST-SUBCONJUNTO OK (expressao que contem a exata reprova: {errors})")
    return True


def selftest_fail_fast_missing_key_through_run_check_reproves():
    # End to end through run_check (the path real_main takes): a matrix job without the key must be named.
    ci_sem_chave = _FAKE_CI_YML_GOOD.replace(_FAIL_FAST_LINE + "\n", "", 1)
    env_dir = _fake_env_dir("sem-chave", ["fedora", "ubuntu"])
    errors = run_check(ci_sem_chave, _FAKE_SYSTEMS, env_dir)
    if not any("'linux'" in error and "ausente" in error for error in errors):
        print(f"selftest: FAIL-FAST-CHAVE-AUSENTE FALHOU (run_check deveria nomear 'linux' sem a chave: {errors})",
              file=sys.stderr)
        return False
    print(f"selftest: FAIL-FAST-CHAVE-AUSENTE OK (run_check reprova o job sem a chave: {errors})")
    return True


def selftest_fail_fast_no_matrix_count_is_printed():
    # A strategy block without matrix is outside the reach of the check: the real --check must DECLARE the count.
    ci_com_strategy_sem_matrix = _FAKE_CI_YML_GOOD + (
        "  sem-matriz:\n    strategy:\n      fail-fast: false\n    steps: []\n"
    )
    env_dir = _fake_env_dir("sem-matriz", ["fedora", "ubuntu"])
    scratch = tempfile.mkdtemp(prefix="glintfx-uniformity-selftest-semmatriz-")
    ci_path = os.path.join(scratch, "ci.yml")
    systems_path = os.path.join(scratch, "systems.txt")
    Path(ci_path).write_text(ci_com_strategy_sem_matrix, encoding="utf-8")
    Path(systems_path).write_text("fedora|linux\nubuntu|linux\nwindows|windows\n", encoding="utf-8")
    proc = subprocess.run(
        [sys.executable, os.path.abspath(__file__), "--check", ci_path, systems_path, env_dir],
        capture_output=True, text=True,
    )
    if "1 strategy sem matrix, fora do alcance" not in proc.stdout:
        print(f"selftest: FAIL-FAST-SEM-MATRIX FALHOU (--check deveria declarar 1 strategy sem matrix: "
              f"stdout={proc.stdout!r})", file=sys.stderr)
        return False
    print("selftest: FAIL-FAST-SEM-MATRIX OK (--check declara o strategy sem matrix fora do alcance)")
    return True


def selftest_positive_control():
    env_dir = _fake_env_dir("good", ["fedora", "ubuntu"])
    errors = run_check(_FAKE_CI_YML_GOOD, _FAKE_SYSTEMS, env_dir)
    if errors:
        print(f"selftest: controle POSITIVO FALHOU (esperava zero erros, veio {errors})", file=sys.stderr)
        return False
    print("selftest: controle POSITIVO OK (matriz uniforme, sem bifurcacao, scripts batem, piso presente)")
    return True


# item (1): uma entrada com campo EXTRA que as outras nao tem.
def selftest_extra_field_in_one_entry_reproves():
    ci_extra = _FAKE_CI_YML_GOOD.replace(
        "          - nome: Ubuntu - compartilhado\n            slug: ubuntu\n            imagem: ubuntu:latest\n            modo: compartilhado\n",
        "          - nome: Ubuntu - compartilhado\n            slug: ubuntu\n            imagem: ubuntu:latest\n            modo: compartilhado\n            instalar: apt-get install -y foo\n",
    )
    env_dir = _fake_env_dir("extra", ["fedora", "ubuntu"])
    errors = run_check(ci_extra, _FAKE_SYSTEMS, env_dir)
    if not any("extra" in e and "instalar" in e for e in errors):
        print(f"selftest: CAMPO-EXTRA FALHOU (deveria citar 'instalar' como chave extra): {errors}", file=sys.stderr)
        return False
    print(f"selftest: CAMPO-EXTRA OK: {errors}")
    return True


# item (2): O RED DE ESTREIA que o proprio plano descreve (docs/plano-
# ci-split-per-os.md secao 4.4): "um passo `if: matrix.nome == 'Arch -
# compartilhado'` fora do preparo: nenhum portao de hoje o pega
# (vermelho); depois reprova." Cenario reproduzido literalmente.
def selftest_if_citing_system_outside_preparo_reproves():
    ci_bifurcado = _FAKE_CI_YML_GOOD.replace(
        "      - name: Versoes da toolchain\n        run: echo ok\n",
        "      - name: Versoes da toolchain\n        if: matrix.nome == 'Arch - compartilhado'\n        run: echo ok\n",
    )
    env_dir = _fake_env_dir("bifurca", ["fedora", "ubuntu"])
    errors = run_check(ci_bifurcado, _FAKE_SYSTEMS, env_dir)
    if not any("Versoes da toolchain" in e and "matrix.nome" in e for e in errors):
        print(f"selftest: IF-BIFURCA-SISTEMA FALHOU (deveria pegar o if: fora do preparo): {errors}", file=sys.stderr)
        return False
    print(f"selftest: IF-BIFURCA-SISTEMA OK (red de estreia do plano reproduzido e pego): {errors}")
    return True


# item (2), controle negativo: if: no PROPRIO preparo NAO reprova (e' o
# unico passo onde citar sistema seria legitimo, ainda que hoje ele
# desapche via run:, nao via if:).
def selftest_if_in_preparo_itself_does_not_reprove():
    ci_if_no_preparo = _FAKE_CI_YML_GOOD.replace(
        "      - name: Instalar toolchain\n        run: bash tools/ci/env/${{ matrix.slug }}.sh\n",
        "      - name: Instalar toolchain\n        if: matrix.slug != ''\n        run: bash tools/ci/env/${{ matrix.slug }}.sh\n",
    )
    env_dir = _fake_env_dir("preparo-if", ["fedora", "ubuntu"])
    errors = run_check(ci_if_no_preparo, _FAKE_SYSTEMS, env_dir)
    if any("Instalar toolchain" in e for e in errors):
        print(f"selftest: IF-NO-PREPARO-CONTROLE FALHOU (nao deveria reprovar o proprio preparo): {errors}", file=sys.stderr)
        return False
    print("selftest: IF-NO-PREPARO-CONTROLE OK (if: no proprio preparo nao reprova)")
    return True


# S3 (achado real do main, revisao contra a arvore da A3b): um passo
# SEM if: cujo run: bifurca por sistema DENTRO do shell escapava do
# portao antigo (que so' olhava a linha if:). Vermelho de estreia
# reproduzido com a MESMA fixture que o main usou para achar o
# defeito, antes do fix.
def selftest_run_comparison_outside_preparo_reproves():
    ci_s3 = _FAKE_CI_YML_GOOD.replace(
        "      - name: Versoes da toolchain\n        run: echo ok\n",
        "      - name: Versoes da toolchain\n        run: |\n"
        "          if [ \"${{ matrix.slug }}\" = arch ]; then\n"
        "            echo especial\n"
        "          fi\n",
    )
    env_dir = _fake_env_dir("s3-run-if", ["fedora", "ubuntu"])
    errors = run_check(ci_s3, _FAKE_SYSTEMS, env_dir)
    if not any("Versoes da toolchain" in e and "run:" in e for e in errors):
        print(f"selftest: S3-RUN-COMPARA-SISTEMA FALHOU (deveria pegar o if bash dentro do run:): {errors}", file=sys.stderr)
        return False
    print(f"selftest: S3-RUN-COMPARA-SISTEMA OK (achado do main reproduzido e pego): {errors}")
    return True


# controle POSITIVO do S3: citar ${{ matrix.slug }} para COMPOR nome de
# artefato/caminho (sem comparar) continua permitido - o proprio passo
# "Instalar toolchain" da fixture ja faz isso
# (bash tools/ci/env/${{ matrix.slug }}.sh) e nunca reprovou; este
# controle prova o mesmo padrao num passo QUALQUER, fora do preparo.
def selftest_run_slug_composition_outside_preparo_does_not_reprove():
    ci_composicao = _FAKE_CI_YML_GOOD.replace(
        "      - name: Versoes da toolchain\n        run: echo ok\n",
        "      - name: Versoes da toolchain\n"
        "        run: echo \"nome do artefato: parity-inv-${{ matrix.slug }}-${{ matrix.modo }}\"\n",
    )
    env_dir = _fake_env_dir("composicao-nome", ["fedora", "ubuntu"])
    errors = run_check(ci_composicao, _FAKE_SYSTEMS, env_dir)
    if any("Versoes da toolchain" in e for e in errors):
        print(f"selftest: COMPOSICAO-NOME-CONTROLE FALHOU (citar slug em nome/caminho nao deveria reprovar): {errors}", file=sys.stderr)
        return False
    print("selftest: COMPOSICAO-NOME-CONTROLE OK (compor nome de artefato com slug continua permitido)")
    return True


# item (3): script sem entrada correspondente em systems.txt.
def selftest_orphan_script_reproves():
    env_dir = _fake_env_dir("orfao", ["fedora", "ubuntu", "manjaro"])
    errors = run_check(_FAKE_CI_YML_GOOD, _FAKE_SYSTEMS, env_dir)
    if not any("manjaro" in e for e in errors):
        print(f"selftest: SCRIPT-ORFAO FALHOU (deveria citar 'manjaro'): {errors}", file=sys.stderr)
        return False
    print(f"selftest: SCRIPT-ORFAO OK: {errors}")
    return True


# item (3), espelho: slug de familia linux SEM script correspondente.
def selftest_missing_script_reproves():
    env_dir = _fake_env_dir("sem-script", ["fedora"])
    errors = run_check(_FAKE_CI_YML_GOOD, _FAKE_SYSTEMS, env_dir)
    if not any("ubuntu" in e and "script" in e for e in errors):
        print(f"selftest: SCRIPT-FALTANDO FALHOU (deveria citar 'ubuntu' sem script): {errors}", file=sys.stderr)
        return False
    print(f"selftest: SCRIPT-FALTANDO OK: {errors}")
    return True


# item (5), B1 (revisao do CTO): mutante exato do CTO - "tirar o python
# do arch.sh tem de reprovar no portao, sem imagem" (prova local, sem
# baixar nenhuma imagem de distro - L-51).
def selftest_script_without_python_reproves():
    env_dir = _fake_env_dir("sem-python", ["fedora", "ubuntu"], com_python=True)
    Path(env_dir, "fedora.sh").write_text("#!/usr/bin/env bash\ndnf -y install gcc\n")
    errors = run_check(_FAKE_CI_YML_GOOD, _FAKE_SYSTEMS, env_dir)
    if not any("fedora" in e and "python" in e for e in errors):
        print(f"selftest: SEM-PYTHON FALHOU (deveria citar 'fedora' sem python3/python): {errors}", file=sys.stderr)
        return False
    print(f"selftest: SEM-PYTHON OK (mutante do CTO reproduzido e pego): {errors}")
    return True


# item (5), controle negativo: script COM python3 nao reprova (a
# fixture positiva ja prova isso; este controle isola o motivo).
def selftest_script_with_python_does_not_reprove():
    env_dir = _fake_env_dir("com-python", ["fedora", "ubuntu"], com_python=True)
    errors = run_check(_FAKE_CI_YML_GOOD, _FAKE_SYSTEMS, env_dir)
    if any("python" in e for e in errors):
        print(f"selftest: COM-PYTHON-CONTROLE FALHOU (script com python3 nao deveria reprovar): {errors}", file=sys.stderr)
        return False
    print("selftest: COM-PYTHON-CONTROLE OK (script com python3 nunca reprova)")
    return True


# item (6), A3c/G4, MO3 (revisao do CTO): "git tirado de um env script"
# tem de reprovar - mesma forma do item (5), gemeo para o pacote git.
def selftest_mo3_script_without_git_reproves():
    env_dir = _fake_env_dir("sem-git", ["fedora", "ubuntu"], com_git=False)
    errors = run_check(_FAKE_CI_YML_GOOD, _FAKE_SYSTEMS, env_dir)
    if not any("fedora" in e and "git" in e for e in errors):
        print(f"selftest: MO3-SEM-GIT FALHOU (deveria citar 'fedora' sem git): {errors}", file=sys.stderr)
        return False
    print(f"selftest: MO3-SEM-GIT OK (mutante do CTO reproduzido e pego): {errors}")
    return True


# item (6), controle negativo: script COM git nao reprova.
def selftest_script_with_git_does_not_reprove():
    env_dir = _fake_env_dir("com-git", ["fedora", "ubuntu"], com_git=True)
    errors = run_check(_FAKE_CI_YML_GOOD, _FAKE_SYSTEMS, env_dir)
    if any("nao instala git" in e for e in errors):
        print(f"selftest: COM-GIT-CONTROLE FALHOU (script com git nao deveria reprovar): {errors}", file=sys.stderr)
        return False
    print("selftest: COM-GIT-CONTROLE OK (script com git nunca reprova)")
    return True


# item (4): slug de familia linux sem entrada de matriz nenhuma.
def selftest_target_without_matrix_entry_reproves():
    systems_com_arch = dict(_FAKE_SYSTEMS)
    systems_com_arch["arch"] = "linux"
    env_dir = _fake_env_dir("sem-entrada", ["fedora", "ubuntu", "arch"])
    errors = run_check(_FAKE_CI_YML_GOOD, systems_com_arch, env_dir)
    if not any("arch" in e and "entrada" in e for e in errors):
        print(f"selftest: ALVO-SEM-ENTRADA FALHOU (deveria citar 'arch' sem entrada): {errors}", file=sys.stderr)
        return False
    print(f"selftest: ALVO-SEM-ENTRADA OK: {errors}")
    return True


# item (4): job linux SEM o passo "Piso de ferramentas".
def selftest_missing_piso_step_reproves():
    ci_sem_piso = _FAKE_CI_YML_GOOD.replace(
        "      - name: Piso de ferramentas\n        run: echo ok\n", ""
    )
    env_dir = _fake_env_dir("sem-piso", ["fedora", "ubuntu"])
    errors = run_check(ci_sem_piso, _FAKE_SYSTEMS, env_dir)
    if not any("Piso de ferramentas" in e for e in errors):
        print(f"selftest: PISO-AUSENTE FALHOU (deveria citar o passo ausente): {errors}", file=sys.stderr)
        return False
    print(f"selftest: PISO-AUSENTE OK: {errors}")
    return True


def selftest_job_not_found_reproves():
    """`run_check()` chama `fail()` via `_target_has_entry_and_floor_errors`
    quando o job 'linux' nao existe - GODS_LAWS.md GL-40, coleta quebrada
    nunca deve virar 'zero problema' calado."""
    ci_sem_linux = "jobs:\n  windows:\n    strategy:\n      matrix:\n        include:\n          - slug: windows\n    steps: []\n"
    env_dir = _fake_env_dir("sem-job", ["fedora", "ubuntu"])
    try:
        run_check(ci_sem_linux, _FAKE_SYSTEMS, env_dir)
    except SystemExit:
        print("selftest: JOB-INEXISTENTE OK (job 'linux' ausente reprova via fail(), nunca zero problema calado)")
        return True
    print("selftest: JOB-INEXISTENTE FALHOU (deveria ter reprovado - job 'linux' nao existe)", file=sys.stderr)
    return False


# GATE-SYMLINK-ENUMERATION (GL-40): um vinculo simbolico para DIRETORIO chamado slug.sh nao e script.
# Nao satisfaz a presenca (ubuntu segue sem script e reprova com a frase literal) e e' contado e
# declarado no --check, nunca lido. Um vinculo para ARQUIVO continua sendo script.
SELFTEST_SKIPPED = None


def _symlink_or_skip(link, target, is_dir, rotulo):
    """True when the link was made; None (declared skip, named, outside the OK count) when the OS refuses it."""
    try:
        os.symlink(target, link, target_is_directory=is_dir)
    except (OSError, NotImplementedError) as exc:
        print(f"selftest: {rotulo} PULADO (o SO recusou o vinculo simbolico: {exc}; declarado, fora dos OK)")
        return None
    return True


def selftest_symlink_dir_is_not_a_script_and_is_declared(rotulo="SYMLINK-DIR"):
    env_dir = _fake_env_dir("dirlink", ["fedora"])
    target = tempfile.mkdtemp(prefix="glintfx-uniformity-selftest-dirtarget-")
    if _symlink_or_skip(os.path.join(env_dir, "ubuntu.sh"), target, True, rotulo) is None:
        return SELFTEST_SKIPPED
    errors = _env_script_correspondence_errors(env_dir, _FAKE_SYSTEMS)
    expected_errors = ["slug 'ubuntu' (familia linux, tools/ci/systems.txt) nao tem script tools/ci/env/ubuntu.sh"]
    expected_scripts = ({"fedora"}, 1)
    if errors != expected_errors or _env_scripts(env_dir) != expected_scripts:
        print(f"selftest: SYMLINK-DIR FALHOU (vinculo para diretorio nao e script: esperava {expected_errors} "
              f"e {expected_scripts}, veio {errors} e {_env_scripts(env_dir)})", file=sys.stderr)
        return False
    print("selftest: SYMLINK-DIR OK (vinculo para diretorio nao satisfaz a presenca, contado e declarado)")
    return True


def selftest_symlink_file_env_script_still_counts():
    env_dir = _fake_env_dir("filelink", ["fedora"])
    made = _symlink_or_skip(os.path.join(env_dir, "ubuntu.sh"), os.path.join(env_dir, "fedora.sh"), False, "SYMLINK-ARQUIVO")
    if made is None:
        return SELFTEST_SKIPPED
    errors = run_check(_FAKE_CI_YML_GOOD, _FAKE_SYSTEMS, env_dir)
    if errors != [] or _env_scripts(env_dir) != ({"fedora", "ubuntu"}, 0):
        print(f"selftest: SYMLINK-ARQUIVO FALHOU (vinculo para arquivo continua script: esperava [] e "
              f"({{'fedora', 'ubuntu'}}, 0), veio {errors} e {_env_scripts(env_dir)})", file=sys.stderr)
        return False
    print("selftest: SYMLINK-ARQUIVO OK (vinculo para arquivo continua script e e' lido pelo --check)")
    return True


def selftest_symlink_refusal_is_a_declared_skip():
    # SYMLINK-RECUSADO: the OS refusing a symbolic link is a DECLARED skip (SELFTEST_SKIPPED), never True.
    real_symlink = os.symlink

    def refused(*_args, **_kwargs):
        raise OSError(1, "simulado: SO recusa vinculo simbolico")

    os.symlink = refused
    try:
        result = selftest_symlink_dir_is_not_a_script_and_is_declared("SYMLINK-RECUSADO (simulado)")
    finally:
        os.symlink = real_symlink
    if result is not SELFTEST_SKIPPED:
        print(f"selftest: SYMLINK-RECUSADO FALHOU (recusa do SO deve ser pulo declarado, veio {result!r})", file=sys.stderr)
        return False
    print("selftest: SYMLINK-RECUSADO OK (recusa do SO e' pulo declarado, nunca True)")
    return True


_PRESENCA_UBUNTU = "slug 'ubuntu' (familia linux, tools/ci/systems.txt) nao tem script tools/ci/env/ubuntu.sh"


def selftest_real_dir_named_script_reproves():
    # U4: a REAL directory named ubuntu.sh is not a script: the presence gate still reproves it.
    env_dir = _fake_env_dir("realdir", ["fedora"])
    Path(env_dir, "ubuntu.sh").mkdir()
    errors = _env_script_correspondence_errors(env_dir, _FAKE_SYSTEMS)
    if errors != [_PRESENCA_UBUNTU] or _env_scripts(env_dir) != ({"fedora"}, 0):
        print(f"selftest: DIR-REAL-NAO-SCRIPT FALHOU (diretorio real nao e script: esperava [{_PRESENCA_UBUNTU!r}], "
              f"veio {errors} e {_env_scripts(env_dir)})", file=sys.stderr)
        return False
    print("selftest: DIR-REAL-NAO-SCRIPT OK (diretorio real chamado slug.sh nao satisfaz a presenca)")
    return True


def selftest_broken_link_named_script_reproves():
    # U5/U7: a BROKEN link named ubuntu.sh is not a script. It must reprove by the presence gate, never crash
    # the install check, and never be accepted. A refused link is a declared skip.
    env_dir = _fake_env_dir("brokenlink", ["fedora"])
    if _symlink_or_skip(os.path.join(env_dir, "ubuntu.sh"), os.path.join(env_dir, "nao_existe.sh"),
                        False, "VINCULO-QUEBRADO-NAO-SCRIPT") is None:
        return SELFTEST_SKIPPED
    try:
        errors = run_check(_FAKE_CI_YML_GOOD, _FAKE_SYSTEMS, env_dir)
    except OSError as exc:
        print(f"selftest: VINCULO-QUEBRADO-NAO-SCRIPT FALHOU (vinculo quebrado derrubou o --check: {exc})", file=sys.stderr)
        return False
    if errors != [_PRESENCA_UBUNTU] or _env_scripts(env_dir) != ({"fedora"}, 0):
        print(f"selftest: VINCULO-QUEBRADO-NAO-SCRIPT FALHOU (vinculo quebrado nao e script: esperava "
              f"[{_PRESENCA_UBUNTU!r}] e ({{'fedora'}}, 0), veio {errors} e {_env_scripts(env_dir)})", file=sys.stderr)
        return False
    print("selftest: VINCULO-QUEBRADO-NAO-SCRIPT OK (vinculo quebrado nao satisfaz a presenca, nao derruba o --check)")
    return True


# PINNED by name: the rule "every link control skipped on posix reproves" is proved by running this script's own
# --selftest in a CHILD process (python -I, named time limit) with os.symlink refused. A child is recognised ONLY when
# it is isolated (sys.flags.isolated, set by `python -I` alone) AND carries the marker naming its parent (== getppid).
# The parent never treats itself as a child; a child never spawns a child (cut at the spawn point). Elsewhere, refusal
# is not a reproof: rc must be 0.
_PINNED_BOOT = (
    "import builtins, os, runpy, sys\n"
    "builtins._GLINTFX_FILHO_PAI = {pai}\n"
    "sys.path.insert(0, os.path.dirname(sys.argv[1]))\n"
    "def _recusa(*_a, **_k):\n"
    "    raise OSError(1, 'simulado: SO recusa vinculo simbolico')\n"
    "os.symlink = _recusa\n"
    "sys.argv = [sys.argv[1], '--selftest']\n"
    "runpy.run_path(sys.argv[0], run_name='__main__')\n"
)
_PINNED_MOTIVO = "todos os controles de vinculo pularam num posix"
_TEMPO_FILHO_S = 120  # named time limit for the child
# A forging invoker's sitecustomize on PYTHONPATH replaces os.symlink with a PYTHON function. TOTAL refuses every
# link; PARCIAL refuses only links to directories. Either way the replacement is not the native function.
_FORJADOR_SITECUSTOMIZE = (
    "import os\n"
    "def _recusa(*_a, **_k):\n"
    "    raise OSError(1, 'simulado: SO recusa vinculo simbolico')\n"
    "os.symlink = _recusa\n"
)
_FORJADOR_PARCIAL_SITECUSTOMIZE = (
    "import os\n"
    "_real = os.symlink\n"
    "def _recusa(src, dst, target_is_directory=False, **kw):\n"
    "    if target_is_directory:\n"
    "        raise OSError(1, 'simulado: SO recusa vinculo simbolico para diretorio')\n"
    "    return _real(src, dst, target_is_directory=target_is_directory, **kw)\n"
    "os.symlink = _recusa\n"
)
SUBSTITUIDO_MOTIVO = "os.symlink substituído: pulo não aceito"
FORJADO_NOME = "VINCULO-FORJADO-NAO-PASSA"
FORJADO_PARCIAL_NOME = "VINCULO-FORJADO-PARCIAL-NAO-PASSA"


def _classifica_filho(isolado, marca, pid_pai):
    """None: not a pinned child (not isolated, or no marker). True: isolated, marker names our parent. False: isolated,
    marker names another parent. Pure, so PREDICADOS-DO-FILHO pins each branch."""
    if not isolado or marca is None:
        return None
    return marca == pid_pai


def _roda_forjador(isolado, argv):
    """The forger control runs only in the top-level process; its own forged run is marked by an ARGUMENT
    (--sem-forjador), never by an environment variable, because a forger controls the environment."""
    return not isolado and "--sem-forjador" not in argv


def _symlink_nativo():
    f = os.symlink
    return type(f).__name__ == "builtin_function_or_method" and getattr(f, "__module__", None) in ("posix", "nt")


def _pulo_vale():
    """A declared link skip counts on posix only if os.symlink is the native function, or this process is a verified
    pinned child (its boot replaces os.symlink on purpose, and the marker names its parent)."""
    if os.name != "posix" or _symlink_nativo():
        return True
    return _classifica_filho(sys.flags.isolated, getattr(builtins, "_GLINTFX_FILHO_PAI", None), os.getppid()) is True


def _filho_isolado(nome):
    """None: not a pinned child, the control runs itself. True or False: this IS a pinned child and the marker check is
    its verdict. A marker naming another parent FAILS by name."""
    veredito = _classifica_filho(sys.flags.isolated, getattr(builtins, "_GLINTFX_FILHO_PAI", None), os.getppid())
    if veredito is None:
        return None
    if veredito:
        return True
    return _falha_filho(nome, "filho isolado com marcador de outro pai")


def selftest_predicados_do_filho():
    # PREDICADOS-DO-FILHO: pins every branch by name. U-isolated (isolated test dropped) lets a plain process with a
    # forged marker count as a child; U-pid (pid test dropped) accepts a child of another parent; U-forjado-true (the
    # forger flag read from the environment) disables the forger control.
    nome = "PREDICADOS-DO-FILHO"
    if not _classifica_filho(False, 99, 5) is None:
        return _falha_filho(nome, "processo nao isolado nao pode ser filho (U-isolated)")
    if not _classifica_filho(True, None, 5) is None:
        return _falha_filho(nome, "isolado sem marca nao e filho")
    if not _classifica_filho(True, 5, 5) is True:
        return _falha_filho(nome, "isolado com a marca do proprio pai deve ser filho")
    if not _classifica_filho(True, 6, 5) is False:
        return _falha_filho(nome, "isolado com marca de outro pai deve ser reprovado (U-pid)")
    builtins._GLINTFX_FORJADOR_FILHO = True
    try:
        if _roda_forjador(False, ["run", "--selftest"]) is not True:
            return _falha_filho(nome, "a bandeira de ambiente nao pode desligar o controle forjador (U-forjado-true)")
    finally:
        del builtins._GLINTFX_FORJADOR_FILHO
    if _roda_forjador(False, ["run", "--selftest", "--sem-forjador"]) is not False:
        return _falha_filho(nome, "o argumento --sem-forjador deve desligar o controle no proprio forjador")
    if _roda_forjador(True, ["run"]) is not False:
        return _falha_filho(nome, "filho isolado nunca roda o controle forjador")
    print(f"selftest: {nome} OK (guardas do filho e do forjador pinadas por ramo)")
    return True


def selftest_vinculo_recusado_num_posix_reproves():
    veredito = _filho_isolado("VINCULO-RECUSADO-NUM-POSIX")
    if veredito is not None:
        return veredito
    if _classifica_filho(sys.flags.isolated, getattr(builtins, "_GLINTFX_FILHO_PAI", None), os.getppid()) is not None:
        return _falha_filho("VINCULO-RECUSADO-NUM-POSIX", "filho tentou lancar outro filho (reentrada cortada)")
    try:
        proc = subprocess.run([sys.executable, "-I", "-c", _PINNED_BOOT.format(pai=os.getpid()), os.path.abspath(__file__)],
                              capture_output=True, text=True, timeout=_TEMPO_FILHO_S, check=False)
    except subprocess.TimeoutExpired:
        return _falha_filho("VINCULO-RECUSADO-NUM-POSIX", f"o filho passou do tempo-limite de {_TEMPO_FILHO_S} s")
    texto = proc.stdout + proc.stderr
    esperado_rc = 1 if os.name == "posix" else 0
    esperado_motivo = (_PINNED_MOTIVO in texto) if os.name == "posix" else (_PINNED_MOTIVO not in texto)
    if proc.returncode != esperado_rc or not esperado_motivo:
        print(f"selftest: VINCULO-RECUSADO-NUM-POSIX FALHOU (recusa total: esperava rc {esperado_rc} e o motivo "
              f"{_PINNED_MOTIVO!r} conforme o SO; veio rc={proc.returncode})", file=sys.stderr)
        print("  saida do filho, so para diagnostico (o veredito e o FALHOU acima):", file=sys.stderr)
        for linha in texto.splitlines()[-8:]:
            print(f"    {linha}", file=sys.stderr)
        return False
    print("selftest: VINCULO-RECUSADO-NUM-POSIX OK (recusa total: reprova num posix com o motivo; fora de posix passa)")
    return True


def _forjador_controle(nome, sitecustomize):
    # The selftest runs as a NON-isolated process under a forging sitecustomize (argument --sem-forjador, so the forger
    # control does not recurse). os.symlink is then not native, so the run must be rejected by name on posix. On
    # non-posix nothing is refused and rc is 0.
    if not _roda_forjador(sys.flags.isolated, sys.argv):
        print(f"selftest: {nome} OK (filho ou forjador nao relanca o controle forjador: guarda)")
        return True
    forjador = Path(tempfile.mkdtemp(prefix="glintfx-uniformity-selftest-forjador-"))
    (forjador / "sitecustomize.py").write_text(sitecustomize, encoding="utf-8")
    ambiente = dict(os.environ)
    ambiente["PYTHONPATH"] = os.pathsep.join(p for p in (str(forjador), ambiente.get("PYTHONPATH", "")) if p)
    try:
        proc = subprocess.run([sys.executable, os.path.abspath(__file__), "--selftest", "--sem-forjador"],
                              capture_output=True, text=True, timeout=_TEMPO_FILHO_S, check=False, env=ambiente)
    except subprocess.TimeoutExpired:
        return _falha_filho(nome, f"o forjador passou do tempo-limite de {_TEMPO_FILHO_S} s")
    texto = proc.stdout + proc.stderr
    if os.name == "posix":
        ok = proc.returncode == 1 and SUBSTITUIDO_MOTIVO in texto
    else:
        ok = proc.returncode == 0 and "FALHOU" not in texto
    if not ok:
        return _falha_filho(nome, f"o forjador passou: esperava rc {1 if os.name == 'posix' else 0} com "
                                  f"'{SUBSTITUIDO_MOTIVO}': veio rc={proc.returncode}")
    print(f"selftest: {nome} OK (os.symlink substituido por ambiente nao passa; num posix rejeitado nomeado)")
    return True


def selftest_vinculo_forjado_nao_passa():
    return _forjador_controle(FORJADO_NOME, _FORJADOR_SITECUSTOMIZE)


def selftest_vinculo_forjado_parcial_nao_passa():
    return _forjador_controle(FORJADO_PARCIAL_NOME, _FORJADOR_PARCIAL_SITECUSTOMIZE)


def _falha_filho(nome, motivo):
    print(f"selftest: {nome} FALHOU ({motivo})", file=sys.stderr)
    return False


LINK_NAMES = ("SYMLINK-DIR", "SYMLINK-ARQUIVO", "VINCULO-QUEBRADO-NAO-SCRIPT")


def _run_selftest_controls():
    # Link controls report on their own line ("vinculos: K ok, J PULADO(s)"), so the OS privilege never moves the
    # invariant "os N controles OK" line. A refused link is a declared skip (SELFTEST_SKIPPED), never True. Only when
    # every link control skips on posix nothing was proven, and that reproves (pinned by VINCULO-RECUSADO-NUM-POSIX).
    link_results = [
        selftest_symlink_dir_is_not_a_script_and_is_declared(),
        selftest_symlink_file_env_script_still_counts(),
        selftest_broken_link_named_script_reproves(),
    ]
    if any(c is False for c in link_results):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    if any(c is SELFTEST_SKIPPED for c in link_results) and not _pulo_vale():
        print(f"{SCRIPT_NAME} --selftest: VINCULO-SUBSTITUIDO-NAO-ACEITO FALHOU ({SUBSTITUIDO_MOTIVO})", file=sys.stderr)
        sys.exit(1)
    if os.name == "posix" and all(c is SELFTEST_SKIPPED for c in link_results):
        print(f"selftest: VINCULO-RECUSADO-NUM-POSIX: {_PINNED_MOTIVO} (reprova: nada foi provado) FALHOU", file=sys.stderr)
        sys.exit(1)
    non_link = [
        selftest_positive_control(),
        selftest_fail_fast_positive_control(),
        selftest_fail_fast_wrong_value_reproves(),
        selftest_fail_fast_empty_scan_reproves(),
        selftest_fail_fast_superset_value_reproves(),
        selftest_fail_fast_exempt_exact_reproves(),
        selftest_fail_fast_exempt_exact_false_passes(),
        selftest_fail_fast_missing_key_through_run_check_reproves(),
        selftest_fail_fast_no_matrix_count_is_printed(),
        selftest_extra_field_in_one_entry_reproves(),
        selftest_if_citing_system_outside_preparo_reproves(),
        selftest_if_in_preparo_itself_does_not_reprove(),
        selftest_run_comparison_outside_preparo_reproves(),
        selftest_run_slug_composition_outside_preparo_does_not_reprove(),
        selftest_orphan_script_reproves(),
        selftest_missing_script_reproves(),
        selftest_script_without_python_reproves(),
        selftest_script_with_python_does_not_reprove(),
        selftest_mo3_script_without_git_reproves(),
        selftest_script_with_git_does_not_reprove(),
        selftest_target_without_matrix_entry_reproves(),
        selftest_missing_piso_step_reproves(),
        selftest_job_not_found_reproves(),
        selftest_symlink_refusal_is_a_declared_skip(),
        selftest_real_dir_named_script_reproves(),
        selftest_vinculo_recusado_num_posix_reproves(),
        selftest_vinculo_forjado_nao_passa(),
        selftest_vinculo_forjado_parcial_nao_passa(),
        selftest_predicados_do_filho(),
    ]
    # Only True passes for the invariant controls; a skip never sits among them.
    if not all(c is True for c in non_link):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    ok_links = sum(1 for c in link_results if c is True)
    skipped = [name for c, name in zip(link_results, LINK_NAMES) if c is SELFTEST_SKIPPED]
    print(f"{SCRIPT_NAME} --selftest: os {len(non_link)} controles OK")
    print(f"{SCRIPT_NAME} --selftest: vinculos: {ok_links} ok, {len(skipped)} PULADO(s) declarado(s), "
          f"fora dos controles OK" + (f" ({', '.join(skipped)})" if skipped else ""))


def selftest_main():
    try:
        root = tempfile.mkdtemp(prefix="glintfx-uniformity-selftest-", dir=os.environ.get("TMPDIR"))
    except OSError as exc:
        print(f"{SCRIPT_NAME} --selftest: FALHOU (TMPDIR nao gravavel: {exc}; o selftest precisa de uma pasta temporaria "
              f"gravavel)", file=sys.stderr)
        sys.exit(1)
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
    elif args and args[0] == "--check":
        real_main(args[1:])
    else:
        fail("usage: check_ci_system_uniformity.py --check <ci.yml> <systems.txt> <env_dir>  |  --selftest")


if __name__ == "__main__":
    main()
