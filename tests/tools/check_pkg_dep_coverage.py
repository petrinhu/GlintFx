#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_pkg_dep_coverage.py - CI gate for a regression medida ao vivo
# em 06/09/2026 (GHA run 34056358894, commit 40c2622): a fatia D-W6b-3
# (cmake/GlintfxEgl.cmake) passou a exigir `pkg_check_modules(...
# REQUIRED egl wayland-egl)`, e NENHUM dos cinco alvos do CI instalava
# o pacote de sistema que fornece `egl.pc` - catorze jobs Linux caíram
# no mesmo `CMake Error ... FindPkgConfig.cmake ... Configuring
# incomplete`. Passava local porque a máquina do autor tem o pacote
# (GODS_LAWS.md L-44, o mesmo defeito que já derrubou o job `sanitizer`
# em 25/08/2026 por falta de libasan/libubsan - "portão que nunca
# rodou no ambiente real não é portão").
#
# O defeito de fundo, não só o sintoma: a lista de pacotes que cada job
# instala é escrita à mão em .github/workflows/ci.yml (ou no script de
# preparo), e nada confere essa lista contra o que cmake/*.cmake
# REALMENTE exige via pkg_check_modules(). Este portão fecha essa
# lacuna derivando os módulos REQUIRED ao vivo de cmake/*.cmake.
#
# D-A12 PARTE 4 (revisão do CTO, docs/plano-ci-split-per-os.md secao
# 4.4, aplicada em c4dece0): a tradução módulo pkg-config -> pacote de
# sistema NÃO mora mais numa tabela Python (MODULE_PACKAGES, removida
# nesta fatia) - mora no PRÓPRIO script que instala, cada
# tools/ci/env/<slug>.sh, em linhas legíveis por MÁQUINA (lidas como
# texto, nunca executadas):
#   # glintfx-pkgconfig: <modulo>=<pacote>
# Cada script declara só o que ELE realmente instala. O portão confere
# duas coisas, nunca uma tabela solta desalinhada do que se instala de
# verdade: (A) todo módulo REQUIRED tem declaração no script de CADA
# sistema da família linux (fonte: tools/ci/systems.txt); (B) o pacote
# declarado aparece de fato na linha de instalação do alvo (o próprio
# script, para as entradas do job `linux`; a linha inline do job, para
# lint/sanitizer/debug/clang, que continuam instalando via YAML).
#
# distro_family(image) TAMBÉM saiu (era "if 'fedora' in image", a
# mesma classe de hardcode que a D-A12 pediu para eliminar). O slug de
# um job SEM matrix próprio (lint/sanitizer/debug/clang, container:
# fedora:latest) é resolvido por correspondência EXATA entre esse
# `container:` e o `imagem:` de alguma entrada da matriz do job
# `linux` - fonte única, nunca comparação de substring por nome de
# distro.
#
# GATE-TREE-PARITY (mesma forma de check_dup_laws.py/check_no_x11.py):
# scanner de texto puro, sem executar nada e sem depender de PyYAML
# (ausente por padrão nos containers minimalistas deste projeto,
# GODS_LAWS.md L-51 - instalar um pacote python só para este portão
# seria o mesmo tipo de "conserto" frágil que ele existe para
# detectar) - por isso roda igual nos alvos e não é if(UNIX)-guardado
# em tests/CMakeLists.txt. ci_systems.py (biblioteca já usada pelos
# portões irmãos da A3a) é importado para ler tools/ci/systems.txt -
# não é PyYAML, é um parser de texto próprio do projeto.
#
# Usage:
#   check_pkg_dep_coverage.py <repo-root-directory>
#   check_pkg_dep_coverage.py --selftest
#
# Each function below does one thing (GODS_LAWS.md GL-17).

import contextlib
import errno
import glob
import io
import os
import subprocess
import re
import shutil
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ci_systems  # noqa: E402

SCRIPT_NAME = "check_pkg_dep_coverage.py"

_PKG_CHECK_MODULES_RE = re.compile(
    r"pkg_check_modules\(\s*\S+\s+REQUIRED\s+([^)]*)\)", re.DOTALL
)
_JOB_KEY_RE = re.compile(r"^  ([A-Za-z_][\w-]*):\s*$", re.MULTILINE)
_MATRIX_ENTRY_RE = re.compile(r"^ {10}- nome:.*$", re.MULTILINE)
_IMAGEM_RE = re.compile(r"imagem:\s*(\S+)")
_SLUG_RE = re.compile(r"^\s*slug:\s*(\S+)\s*$", re.MULTILINE)
_CONTAINER_RE = re.compile(r"^\s*container:\s*(\S+)\s*$", re.MULTILINE)

# "Configura a arvore principal" tem DUAS formas neste ci.yml, e as
# duas precisam ser reconhecidas ou o portao cega para 3 dos 14 job-
# runs reais (achado ao vivo, primeira rodada deste portao contra o
# commit 40c2622: so pegou 9 dos 14 vermelhos, porque `lint`/
# `sanitizer`/`debug` nunca escrevem "cmake -S ." no proprio ci.yml -
# delegam para tools/preci.sh, que configura por dentro,
# `cmake -S "$ROOT_DIR" -B ...`). `tools/preci.sh --selftest` sozinho
# e' a UNICA excecao: opera so sobre tests/preci_fixtures/, nunca sobre
# a arvore principal (o proprio cabecalho do script documenta isso) -
# por isso o padrao abaixo exige um dos tres flags REAIS depois de
# preci.sh, nunca so a palavra "preci.sh".
_CMAKE_CONFIGURE_RE = re.compile(
    r"cmake -S \.|tools/preci\.sh --(?:lint-only|sanitizer-only|debug-only|fast)\b"
)
# DOIS FORMATOS DISTINTOS, DOIS REGEX: o texto do proprio ci.yml
# continua com `run: >-` (YAML folded block scalar - linhas continuam
# por INDENTACAO, sem "\"). Os scripts tools/ci/env/*.sh sao BASH puro,
# onde continuacao e' "\" explicito no fim da linha - a mesma forma
# generica aplicada a um script com logica DEPOIS do comando (tools/ci/
# env/cachyos.sh) capturava CODIGO INTEIRO alem dele (medido: 79
# "pacotes", incluindo o corpo do laco de retry - so' nao quebrava por
# sorte, os tokens reais continuavam la dentro do lixo).
_PKG_MANAGER_INSTALL_RE = re.compile(
    r"(?:dnf -y install|apt-get install -y|pacman -Syu? --noconfirm)(.*?)(?=\n\n|- name:|\Z)",
    re.DOTALL,
)
_PKG_MANAGER_INSTALL_BASH_RE = re.compile(
    r"(?:dnf -y install|apt-get install -y|pacman -Syu? --noconfirm)"
    r"((?:[ \t]*[^\n]*\\\n)*[ \t]*[^\n>]*)"
)

# D-A12 parte 4: a anotacao legivel por maquina que cada tools/ci/env/
# <slug>.sh carrega, uma linha por (modulo, pacote). Lida como TEXTO -
# o script nunca e' executado por este portao.
_PKGCONFIG_ANNOTATION_RE = re.compile(
    r"^\s*#\s*glintfx-pkgconfig:\s*(\S+)=(\S+)\s*$", re.MULTILINE
)


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


# --- lado 1: o que cmake/*.cmake EXIGE ------------------------------------


def split_directory_links(paths):
    """GATE-SYMLINK-ENUMERATION: um vinculo simbolico para DIRETORIO nao e .cmake: sai da
    varredura sem ser aberto (abrir daria IsADirectoryError). Devolve (caminhos sem eles,
    quantos foram tirados); o chamador declara a contagem no relatorio."""
    dir_links = {p for p in paths if os.path.islink(p) and os.path.isdir(p)}
    return [p for p in paths if p not in dir_links], len(dir_links)


def required_pkgconfig_modules(cmake_dir):
    """Varre todo cmake/*.cmake por pkg_check_modules(... REQUIRED ...)
    e devolve ({modulo: [arquivo, ...]}, vinculos para diretorio pulados) -
    a proveniencia de cada modulo (qual arquivo o exige) entra no relatorio,
    nunca so o nome.
    """
    modules = {}
    paths, dir_link_count = split_directory_links(
        sorted(glob.glob(os.path.join(cmake_dir, "*.cmake")))
    )
    for path in paths:
        with open(path, "r", encoding="utf-8", errors="replace") as handle:
            text = handle.read()
        for match in _PKG_CHECK_MODULES_RE.finditer(text):
            for name in match.group(1).split():
                modules.setdefault(name, []).append(os.path.basename(path))
    return modules, dir_link_count


# --- lado 2: o que cada alvo/script INSTALA e DECLARA ----------------------


def _read_env_script_text(env_dir, slug):
    """Le tools/ci/env/<slug>.sh cru. Devolve None se o script nao
    existir (o chamador decide como reportar a ausencia - nunca
    assumida coberta, GODS_LAWS.md GL-40)."""
    if env_dir is None:
        return None
    script_path = os.path.join(env_dir, f"{slug}.sh")
    if not os.path.isfile(script_path):
        return None
    with open(script_path, "r", encoding="utf-8", errors="replace") as handle:
        return handle.read()


# Shell comment: '#' opens a comment only at the start of a word (line
# start, or after a space or tab), as bash does. A '#' glued to a word
# (URL fragment, token inside a word) is not a comment and stays.
_SHELL_COMMENT_RE = re.compile(r"(?m)(?:^|(?<=[ \t]))#[^\n]*")


def strip_shell_comments(text):
    """Blank out comment text before any install command is searched
    for. Without this, a package named only in a comment counted as
    installed (measured 19/12/2026, before the fix)."""
    return _SHELL_COMMENT_RE.sub("", text)


def install_text_from_script(script_text):
    """Extrai o texto do comando de instalacao (dnf/apt-get/pacman) de
    um script bash real - regex de continuacao por "\\", nunca o
    generico de YAML (ver cabecalho, defeito medido do vazamento).
    Comentario sai ANTES da busca: comando comentado nao e' instalacao."""
    match = _PKG_MANAGER_INSTALL_BASH_RE.search(strip_shell_comments(script_text))
    return match.group(1) if match else ""


def parse_pkgconfig_annotations(script_text):
    """Devolve {modulo: [pacote, ...]} a partir das linhas
    '# glintfx-pkgconfig: <modulo>=<pacote>' do script - dado da
    PROPRIA distro, nunca hardcoded aqui (D-A12 parte 4)."""
    annotations = {}
    for module_name, package in _PKGCONFIG_ANNOTATION_RE.findall(script_text):
        annotations.setdefault(module_name, []).append(package)
    return annotations


def install_tokens(install_text):
    return set(re.split(r"[\s\\]+", install_text.strip()))


# --- alvos que configuram a arvore principal, e o slug de cada um ----------


def job_chunks(ci_yml_text):
    """Corta o arquivo em blocos por job de topo (chave com 2 espacos de
    indentacao sob `jobs:`), do inicio de uma chave ate o inicio da
    proxima (ou fim de arquivo) - mesma tecnica de fronteira por
    ancora textual que check_dup_laws.py ja usa para blocos DUP-BLOCK.
    """
    starts = [(m.start(), m.group(1)) for m in _JOB_KEY_RE.finditer(ci_yml_text)]
    chunks = []
    for i, (start, name) in enumerate(starts):
        end = starts[i + 1][0] if i + 1 < len(starts) else len(ci_yml_text)
        chunks.append((name, ci_yml_text[start:end]))
    return chunks


def linux_matrix_entries(linux_job_text):
    """Corta o job `linux` (matrix.include) em uma entrada por `- nome:`,
    cada uma com sua propria imagem/slug - as entradas de hoje nao sao
    hardcoded aqui, o corte segue as ancoras `- nome:` que ja existem
    no arquivo.
    """
    starts = [m.start() for m in _MATRIX_ENTRY_RE.finditer(linux_job_text)]
    entries = []
    for i, start in enumerate(starts):
        end = starts[i + 1] if i + 1 < len(starts) else len(linux_job_text)
        entries.append(linux_job_text[start:end])
    return entries


def build_image_to_slug(ci_yml_text):
    """Devolve {imagem: slug}, construido das entradas da matriz do
    job `linux` - fonte UNICA para resolver a familia de um job SEM
    matrix propria (lint/sanitizer/debug/clang), nunca mais por
    substring de nome de distro (distro_family() removida, D-A12
    parte 4)."""
    mapping = {}
    for job_name, chunk in job_chunks(ci_yml_text):
        if job_name != "linux":
            continue
        for entry in linux_matrix_entries(chunk):
            imagem_match = _IMAGEM_RE.search(entry)
            slug_match = _SLUG_RE.search(entry)
            if imagem_match and slug_match:
                mapping[imagem_match.group(1)] = slug_match.group(1)
    return mapping


def configure_targets(ci_yml_text, env_dir, image_to_slug):
    """Devolve uma lista de (rotulo, slug_or_None, texto_de_instalacao)
    - um item por job/entrada de matriz que de fato configura a arvore
    principal (contem "cmake -S ."). Job sem essa marca (gitleaks,
    leis, wayland-container - que builda via Containerfile separado,
    nunca via este CMakeLists.txt) fica de fora por construcao, nao
    por lista escrita a mao.

    Job `linux`: slug vem de `slug:` na propria entrada, texto de
    instalacao vem do script (env_dir/<slug>.sh) - e' quem de fato
    instala. Demais jobs (lint/sanitizer/debug/clang): slug resolvido
    via `image_to_slug` (build_image_to_slug(), construido da matriz
    linux); texto de instalacao vem da linha INLINE do proprio job -
    esses jobs continuam instalando por YAML, nao por script.
    """
    targets = []
    for job_name, chunk in job_chunks(ci_yml_text):
        if job_name == "linux":
            for entry in linux_matrix_entries(chunk):
                if not _CMAKE_CONFIGURE_RE.search(entry) and not _CMAKE_CONFIGURE_RE.search(chunk):
                    continue
                slug_match = _SLUG_RE.search(entry)
                if not slug_match:
                    continue
                nome_match = re.search(r"- nome:\s*(.+)$", entry, re.MULTILINE)
                label = f"linux/{nome_match.group(1).strip() if nome_match else '?'}"
                slug = slug_match.group(1)
                script_text = _read_env_script_text(env_dir, slug)
                if script_text is None:
                    targets.append((label, slug, None))
                    continue
                targets.append((label, slug, install_text_from_script(script_text)))
            continue

        if not _CMAKE_CONFIGURE_RE.search(chunk):
            continue
        container_match = _CONTAINER_RE.search(chunk)
        if not container_match:
            # Job sem `container:` que configura a arvore principal e'
            # o runner nativo (Windows) - GlintfxEgl.cmake so entra sob
            # if(UNIX) (CMakeLists.txt), entao nenhum modulo desta
            # verificacao se aplica a ele; nao e' lacuna, e' fora do
            # escopo da lei GL-05/GL-07 que esta verificacao cobre.
            continue
        imagem = container_match.group(1)
        slug = image_to_slug.get(imagem)
        install_match = _PKG_MANAGER_INSTALL_RE.search(strip_shell_comments(chunk))
        install_text = install_match.group(1) if install_match else ""
        targets.append((f"job/{job_name}", slug, install_text))
    return targets


# --- cruzamento -------------------------------------------------------


def check_coverage(cmake_dir, ci_yml_text, env_dir, systems):
    """Devolve (ok: bool, relatorio: str). Nunca declara sucesso sem
    contar (GODS_LAWS.md GL-40): imprime encontrados/conferidos/
    faltando sempre, mesmo quando tudo bate.

    Duas verificacoes (D-A12 parte 4):
    (A) todo slug de familia linux (tools/ci/systems.txt) tem script,
        o script declara (glintfx-pkgconfig) todo modulo REQUIRED, e
        cada pacote declarado esta de fato na instalacao DO PROPRIO
        SCRIPT.
    (B) todo alvo que configura a arvore (job `linux` e os demais,
        lint/sanitizer/debug/clang) tem slug resolvido, e cada pacote
        que o script do seu slug declara para um modulo REQUIRED esta
        de fato na instalacao DESTE ALVO especifico (para os jobs fora
        da matriz, a instalacao inline pode divergir da do script).
    """
    modules, dir_link_count = required_pkgconfig_modules(cmake_dir)
    if not modules:
        return False, "varredura vazia: nenhum pkg_check_modules(... REQUIRED ...) encontrado em cmake/*.cmake"

    linux_slugs = sorted(ci_systems.slugs_of_family(systems, "linux"))
    if not linux_slugs:
        return False, "varredura vazia: nenhum slug de familia linux em tools/ci/systems.txt"

    lines = []
    lines.append(f"modulos REQUIRED encontrados: {len(modules)}")
    if dir_link_count:
        lines.append(f"{dir_link_count} vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)")
    for name, sources in sorted(modules.items()):
        lines.append(f"  - {name} (exigido por: {', '.join(sources)})")

    missing = []
    annotations_by_slug = {}

    # --- verificacao (A): por slug de familia linux ---
    lines.append(f"slugs de familia linux conferidos: {len(linux_slugs)}")
    for slug in linux_slugs:
        script_text = _read_env_script_text(env_dir, slug)
        if script_text is None:
            missing.append((f"script/{slug}", None, f"tools/ci/env/{slug}.sh nao encontrado (slug de familia linux em tools/ci/systems.txt)"))
            continue
        annotations = parse_pkgconfig_annotations(script_text)
        annotations_by_slug[slug] = annotations
        script_tokens = install_tokens(install_text_from_script(script_text))
        for module_name in modules:
            declared = annotations.get(module_name)
            if not declared:
                missing.append((f"script/{slug}", module_name, f"tools/ci/env/{slug}.sh nao declara 'glintfx-pkgconfig: {module_name}=...'"))
                continue
            for package in declared:
                if package not in script_tokens:
                    missing.append((f"script/{slug}", module_name, f"declara pacote '{package}' mas ele nao esta na propria instalacao de tools/ci/env/{slug}.sh"))
        lines.append(f"  - {slug}: {len(annotations)} modulo(s) declarado(s), {len(script_tokens)} pacote(s) instalado(s)")

    # --- verificacao (B): por alvo que configura a arvore ---
    image_to_slug = build_image_to_slug(ci_yml_text)
    targets = configure_targets(ci_yml_text, env_dir, image_to_slug)
    if not targets:
        return False, "varredura vazia: nenhum job/entrada de matriz configura a arvore principal (\"cmake -S .\") em .github/workflows/ci.yml"

    lines.append(f"alvos conferidos: {len(targets)}")
    for label, slug, install_text in targets:
        if slug is None:
            missing.append((label, None, "imagem do container nao corresponde a nenhuma entrada da matriz do job 'linux' (build_image_to_slug())"))
            continue
        if install_text is None:
            missing.append((label, None, f"tools/ci/env/{slug}.sh nao encontrado para este alvo"))
            continue
        tokens = install_tokens(install_text)
        annotations = annotations_by_slug.get(slug)
        if annotations is None:
            script_text = _read_env_script_text(env_dir, slug)
            annotations = parse_pkgconfig_annotations(script_text) if script_text else {}
        for module_name in modules:
            declared = annotations.get(module_name)
            if not declared:
                continue  # ja reportado pela verificacao (A), nao duplica
            if not any(package in tokens for package in declared):
                missing.append((label, module_name, f"nenhum de {declared} (declarado por tools/ci/env/{slug}.sh) presente na instalacao de {label}"))
        lines.append(f"  - {label} ({slug}): {len(tokens)} pacote(s) na linha de instalacao")

    lines.append(f"faltando: {len(missing)}")
    for label, module_name, detail in missing:
        lines.append(f"  - {label} / {module_name}: {detail}")

    report = "\n".join(lines)
    return (len(missing) == 0), report


# --- modo real -----------------------------------------------------------


def real_main(args):
    if len(args) != 1:
        fail("usage: check_pkg_dep_coverage.py <repo-root-directory>")
    root = args[0]
    if not os.path.isdir(root):
        fail(f"directory not found: {root}")
    cmake_dir = os.path.join(root, "cmake")
    ci_yml = os.path.join(root, ".github", "workflows", "ci.yml")
    env_dir = os.path.join(root, "tools", "ci", "env")
    systems_path = os.path.join(root, "tools", "ci", "systems.txt")
    if not os.path.isdir(cmake_dir):
        fail(f"diretorio nao encontrado: {cmake_dir}")
    if not os.path.isfile(ci_yml):
        fail(f"arquivo nao encontrado: {ci_yml}")
    if not os.path.isdir(env_dir):
        fail(f"diretorio nao encontrado: {env_dir}")
    if not os.path.isfile(systems_path):
        fail(f"arquivo nao encontrado: {systems_path}")
    with open(ci_yml, "r", encoding="utf-8", errors="replace") as handle:
        ci_yml_text = handle.read()
    try:
        systems = ci_systems.parse_systems_text(
            Path(systems_path).read_text(encoding="utf-8"), source_label=systems_path
        )
    except ci_systems.CiSystemsError as exc:
        fail(str(exc))

    ok, report = check_coverage(cmake_dir, ci_yml_text, env_dir, systems)
    print(report)
    if not ok:
        fail("cobertura de pacote de sistema incompleta (ver 'faltando' acima)")


# --- fixtures e controles do --selftest -----------------------------------


def make_scratch_workdir():
    return tempfile.mkdtemp(prefix="glintfx-pkg-dep-coverage-selftest-", dir=os.environ.get("TMPDIR"))


def _make_capture():
    import contextlib
    import io

    class _Captured:
        __slots__ = ("result", "text")

        def __init__(self, result, text):
            self.result = result
            self.text = text

    def capture(fn):
        buffer = io.StringIO()
        with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
            result = fn()
        return _Captured(result, buffer.getvalue())

    return capture


_FAKE_SYSTEMS = {"fedora": "linux", "windows": "windows"}

# A matriz do job `linux` so' tem `slug:`, sem `instalar:` - o texto de
# instalacao vem de env_dir/<slug>.sh (fixture propria, escrita por
# _write_fixture abaixo). O `lint` fixture, fora da matriz, resolve o
# slug por container: fedora:latest == imagem: fedora:latest.
_FIXTURE_CI_YML = """\
jobs:
  linux:
    strategy:
      matrix:
        include:
          - nome: Fedora - compartilhado
            slug: fedora
            imagem: fedora:latest
            modo: compartilhado
    steps:
      - name: Build
        run: |
          cmake -S . -B build

  lint:
    container: fedora:latest
    steps:
      - name: Instalar toolchain e ferramentas de lint
        run: >-
          dnf -y install gcc-c++ cmake wayland-devel {lint_egl}

      - name: Build
        run: |
          cmake -S . -B build

  gitleaks:
    runs-on: ubuntu-latest
    steps:
      - name: gitleaks detect
        run: gitleaks detect --no-banner --source .
"""

_FIXTURE_ENV_SCRIPT = """\
#!/usr/bin/env bash
set -eu
# glintfx-pkgconfig: wayland-client={script_egl_module_owner}
# glintfx-pkgconfig: wayland-egl={script_egl_module_owner}
# glintfx-pkgconfig: egl={script_egl}
dnf -y install gcc-c++ cmake wayland-devel {script_egl}
"""


def _write_fixture(scratch, script_egl, lint_egl=None, script_egl_module_owner="wayland-devel"):
    """script_egl: pacote declarado+instalado no SCRIPT para o modulo
    'egl' (vazio = nao instala nada, deixa a declaracao 'orfa' se ainda
    assim for escrita - os testes controlam isso separado). lint_egl:
    o que o job `lint` (fora da matriz) instala inline; por padrao
    igual a script_egl, salvo quando o teste quer fazer os dois
    divergirem (verificacao B)."""
    if lint_egl is None:
        lint_egl = script_egl
    cmake_dir = os.path.join(scratch, "cmake")
    os.makedirs(cmake_dir, exist_ok=True)
    with open(os.path.join(cmake_dir, "GlintfxEgl.cmake"), "w", encoding="utf-8") as handle:
        handle.write("pkg_check_modules(GlintfxEgl REQUIRED egl wayland-egl)\n")
    workflows_dir = os.path.join(scratch, ".github", "workflows")
    os.makedirs(workflows_dir, exist_ok=True)
    ci_yml_path = os.path.join(workflows_dir, "ci.yml")
    with open(ci_yml_path, "w", encoding="utf-8") as handle:
        handle.write(_FIXTURE_CI_YML.format(lint_egl=lint_egl))
    env_dir = os.path.join(scratch, "tools", "ci", "env")
    os.makedirs(env_dir, exist_ok=True)
    with open(os.path.join(env_dir, "fedora.sh"), "w", encoding="utf-8") as handle:
        handle.write(_FIXTURE_ENV_SCRIPT.format(script_egl=script_egl, script_egl_module_owner=script_egl_module_owner))
    return ci_yml_path, env_dir


# Positive control: script declara e instala egl+wayland-*; job `lint`
# instala o mesmo pacote. Esperado: aprova.
def selftest_positive_control(scratch, capture):
    fixture_dir = os.path.join(scratch, "positive")
    os.makedirs(fixture_dir, exist_ok=True)
    ci_yml_path, env_dir = _write_fixture(fixture_dir, "libglvnd-devel")
    with open(ci_yml_path, "r", encoding="utf-8") as handle:
        ci_text = handle.read()

    outcome = capture(lambda: check_coverage(os.path.join(fixture_dir, "cmake"), ci_text, env_dir, _FAKE_SYSTEMS))
    ok, report = outcome.result
    if ok and "faltando: 0" in report:
        print("selftest: controle POSITIVO OK (cobertura completa aprovada)")
        return True
    print("selftest: controle POSITIVO FALHOU", file=sys.stderr)
    print(report, file=sys.stderr)
    return False


# V1 (main, revisao D-A12 parte 4): remover a declaracao de um modulo
# no script reprova, citando o slug e o modulo. Fixture: reescreve o
# script SEM a linha 'glintfx-pkgconfig: egl=...'.
def selftest_missing_annotation_reproves(scratch, capture):
    fixture_dir = os.path.join(scratch, "v1-sem-anotacao")
    os.makedirs(fixture_dir, exist_ok=True)
    ci_yml_path, env_dir = _write_fixture(fixture_dir, "libglvnd-devel")
    script_path = os.path.join(env_dir, "fedora.sh")
    with open(script_path, "r", encoding="utf-8") as handle:
        script_text = handle.read()
    script_sem_egl = script_text.replace("# glintfx-pkgconfig: egl=libglvnd-devel\n", "")
    with open(script_path, "w", encoding="utf-8") as handle:
        handle.write(script_sem_egl)
    with open(ci_yml_path, "r", encoding="utf-8") as handle:
        ci_text = handle.read()

    outcome = capture(lambda: check_coverage(os.path.join(fixture_dir, "cmake"), ci_text, env_dir, _FAKE_SYSTEMS))
    ok, report = outcome.result
    if ok:
        print("selftest: V1-SEM-ANOTACAO FALHOU (modulo sem declaracao foi aprovado)", file=sys.stderr)
        print(report, file=sys.stderr)
        return False
    if "fedora" not in report or "egl" not in report or "nao declara" not in report:
        print("selftest: V1-SEM-ANOTACAO FALHOU (reprovou, mas nao citou slug/modulo/motivo certos)", file=sys.stderr)
        print(report, file=sys.stderr)
        return False
    print("selftest: V1-SEM-ANOTACAO OK (modulo sem declaracao detectado, citando o slug)")
    return True


# V2 (main): declarar um pacote que NAO esta na linha de instalacao
# reprova - tanto quando a divergencia e' no PROPRIO SCRIPT (verificacao
# A) quanto quando e' so' no job fora da matriz (verificacao B).
def selftest_declared_package_not_installed_in_script_reproves(scratch, capture):
    fixture_dir = os.path.join(scratch, "v2-script-diverge")
    os.makedirs(fixture_dir, exist_ok=True)
    # declara 'egl=libglvnd-devel' mas o script so' instala outro
    # pacote para o modulo egl (script_egl != o declarado)
    ci_yml_path, env_dir = _write_fixture(fixture_dir, "mesa-libegl-devel")
    script_path = os.path.join(env_dir, "fedora.sh")
    with open(script_path, "r", encoding="utf-8") as handle:
        script_text = handle.read()
    # forca a declaracao a apontar para um pacote que a instalacao NAO tem
    script_divergente = script_text.replace(
        "# glintfx-pkgconfig: egl=mesa-libegl-devel\n", "# glintfx-pkgconfig: egl=libglvnd-devel\n"
    )
    with open(script_path, "w", encoding="utf-8") as handle:
        handle.write(script_divergente)
    with open(ci_yml_path, "r", encoding="utf-8") as handle:
        ci_text = handle.read()

    outcome = capture(lambda: check_coverage(os.path.join(fixture_dir, "cmake"), ci_text, env_dir, _FAKE_SYSTEMS))
    ok, report = outcome.result
    if ok:
        print("selftest: V2-SCRIPT-DIVERGE FALHOU (pacote declarado ausente da instalacao foi aprovado)", file=sys.stderr)
        print(report, file=sys.stderr)
        return False
    if "libglvnd-devel" not in report or "nao esta na propria instalacao" not in report:
        print("selftest: V2-SCRIPT-DIVERGE FALHOU (reprovou, mas nao citou o pacote/motivo certos)", file=sys.stderr)
        print(report, file=sys.stderr)
        return False
    print("selftest: V2-SCRIPT-DIVERGE OK (pacote declarado sem instalacao real detectado)")
    return True


# V2b: o script bate consigo mesmo (declara e instala o mesmo pacote),
# mas o job `lint`, FORA da matriz, instala outro - a verificacao (B)
# tem de pegar isso mesmo com a verificacao (A) inteira verde.
def selftest_declared_package_not_installed_in_other_job_reproves(scratch, capture):
    fixture_dir = os.path.join(scratch, "v2b-lint-diverge")
    os.makedirs(fixture_dir, exist_ok=True)
    ci_yml_path, env_dir = _write_fixture(fixture_dir, "libglvnd-devel", lint_egl="mesa-libegl-devel")
    with open(ci_yml_path, "r", encoding="utf-8") as handle:
        ci_text = handle.read()

    outcome = capture(lambda: check_coverage(os.path.join(fixture_dir, "cmake"), ci_text, env_dir, _FAKE_SYSTEMS))
    ok, report = outcome.result
    if ok:
        print("selftest: V2B-LINT-DIVERGE FALHOU (job lint sem o pacote declarado foi aprovado)", file=sys.stderr)
        print(report, file=sys.stderr)
        return False
    if "job/lint" not in report:
        print("selftest: V2B-LINT-DIVERGE FALHOU (reprovou, mas nao citou 'job/lint')", file=sys.stderr)
        print(report, file=sys.stderr)
        return False
    print("selftest: V2B-LINT-DIVERGE OK (job fora da matriz com instalacao divergente do script detectado)")
    return True


# V3 (main, ja existia antes com outro nome): slug de familia linux SEM
# script - nunca pode virar "cobertura ok" por omissao (GODS_LAWS.md
# GL-40). Esperado: reprova citando o slug, e NAO e' ignorado.
def selftest_missing_env_script_control(scratch, capture):
    fixture_dir = os.path.join(scratch, "v3-script-ausente")
    os.makedirs(fixture_dir, exist_ok=True)
    ci_yml_path, env_dir = _write_fixture(fixture_dir, "libglvnd-devel")
    os.remove(os.path.join(env_dir, "fedora.sh"))
    with open(ci_yml_path, "r", encoding="utf-8") as handle:
        ci_text = handle.read()

    outcome = capture(lambda: check_coverage(os.path.join(fixture_dir, "cmake"), ci_text, env_dir, _FAKE_SYSTEMS))
    ok, report = outcome.result
    if ok:
        print("selftest: V3-SCRIPT-AUSENTE FALHOU (script fedora.sh ausente foi aprovado)", file=sys.stderr)
        print(report, file=sys.stderr)
        return False
    # As duas verificacoes reprovam por conta propria: (A) pelo slug sem script, (B) pelo alvo sem
    # script. Cada uma tem a sua frase, para que uma nao esconda a ausencia da outra.
    if (
        "fedora" not in report
        or "nao encontrado (slug de familia linux" not in report
        or "nao encontrado para este alvo" not in report
    ):
        print("selftest: V3-SCRIPT-AUSENTE FALHOU (reprovou, mas nao citou o slug/motivo certo)", file=sys.stderr)
        print(report, file=sys.stderr)
        return False
    print("selftest: V3-SCRIPT-AUSENTE OK (script ausente detectado, nunca assumido coberto)")
    return True


# Regressao (defeito medido, nao suposto): um script bash com logica
# DEPOIS do comando de instalacao (retry, log, etc. - o proprio tools/
# ci/env/cachyos.sh real) nao pode fazer a extracao "vazar" codigo
# alheio para dentro dos tokens de pacote.
def selftest_bash_script_with_trailing_logic_does_not_leak(scratch, capture):
    script_com_logica_depois = """\
#!/usr/bin/env bash
set -eu
pacman -Syu --noconfirm gcc cmake ninja pkgconf git \\
    wayland wayland-protocols libglvnd >"$log" 2>&1
codigo=$?
cat "$log"
if [ "$codigo" -eq 0 ]; then
    echo "sucesso, isto NAO pode virar token de pacote"
fi
"""
    tokens = install_tokens(install_text_from_script(script_com_logica_depois))
    esperado = {"gcc", "cmake", "ninja", "pkgconf", "git", "wayland", "wayland-protocols", "libglvnd"}
    if tokens != esperado:
        print(
            f"selftest: BASH-NAO-VAZA-LOGICA FALHOU (esperava {sorted(esperado)}, veio {sorted(tokens)})",
            file=sys.stderr,
        )
        return False
    print(f"selftest: BASH-NAO-VAZA-LOGICA OK (extraiu exatamente {sorted(tokens)}, sem vazar o corpo do retry)")
    return True


# Varredura vazia: cmake/ sem nenhum pkg_check_modules(... REQUIRED
# ...). Esperado: reprova citando "varredura vazia".
def selftest_empty_scan_control(scratch, capture):
    fixture_dir = os.path.join(scratch, "empty")
    os.makedirs(fixture_dir, exist_ok=True)
    ci_yml_path, env_dir = _write_fixture(fixture_dir, "libglvnd-devel")
    cmake_dir = os.path.join(fixture_dir, "cmake")
    os.remove(os.path.join(cmake_dir, "GlintfxEgl.cmake"))
    with open(os.path.join(cmake_dir, "GlintfxOptions.cmake"), "w", encoding="utf-8") as handle:
        handle.write("option(GLINTFX_WERROR \"\" OFF)\n")
    with open(ci_yml_path, "r", encoding="utf-8") as handle:
        ci_text = handle.read()

    outcome = capture(lambda: check_coverage(cmake_dir, ci_text, env_dir, _FAKE_SYSTEMS))
    ok, report = outcome.result
    if ok:
        print("selftest: controle de VARREDURA VAZIA FALHOU (cmake/ sem modulo nenhum deveria reprovar)", file=sys.stderr)
        print(report, file=sys.stderr)
        return False
    if "varredura vazia" not in report:
        print("selftest: controle de VARREDURA VAZIA FALHOU (reprovou, mas nao disse 'varredura vazia')", file=sys.stderr)
        print(report, file=sys.stderr)
        return False
    print("selftest: controle de VARREDURA VAZIA OK")
    return True


# Modulo sem declaracao em NENHUM script: pkg_check_modules exige um
# modulo novo que nenhum tools/ci/env/*.sh conhece. Esperado: reprova
# nomeando o modulo, nunca assume cobertura por omissao (mesma classe
# de defeito, um nivel acima do V1).
def selftest_unmapped_module_control(scratch, capture):
    fixture_dir = os.path.join(scratch, "unmapped")
    os.makedirs(fixture_dir, exist_ok=True)
    ci_yml_path, env_dir = _write_fixture(fixture_dir, "libglvnd-devel")
    cmake_dir = os.path.join(fixture_dir, "cmake")
    os.remove(os.path.join(cmake_dir, "GlintfxEgl.cmake"))
    with open(os.path.join(cmake_dir, "GlintfxFutura.cmake"), "w", encoding="utf-8") as handle:
        handle.write("pkg_check_modules(GlintfxFutura REQUIRED libpulse)\n")
    with open(ci_yml_path, "r", encoding="utf-8") as handle:
        ci_text = handle.read()

    outcome = capture(lambda: check_coverage(cmake_dir, ci_text, env_dir, _FAKE_SYSTEMS))
    ok, report = outcome.result
    if ok:
        print("selftest: controle de MODULO SEM DECLARACAO FALHOU (modulo desconhecido foi aprovado)", file=sys.stderr)
        print(report, file=sys.stderr)
        return False
    if "libpulse" not in report:
        print("selftest: controle de MODULO SEM DECLARACAO FALHOU (reprovou, mas nao citou 'libpulse')", file=sys.stderr)
        print(report, file=sys.stderr)
        return False
    print("selftest: controle de MODULO SEM DECLARACAO OK (modulo desconhecido reprovado, nunca assumido coberto)")
    return True


# Os ramos do veredito de check_coverage() que nenhum outro controle isola: sem slug de familia
# linux, nenhum alvo que configure a arvore, e um alvo cuja imagem nao resolve slug. Cada caso
# parte da fixture positiva e muda uma coisa so; o relatorio tem de citar o motivo daquele ramo.
def selftest_verdict_branches_reprove(scratch, capture):
    fixture_dir = os.path.join(scratch, "ramos-do-veredito")
    os.makedirs(fixture_dir, exist_ok=True)
    ci_yml_path, env_dir = _write_fixture(fixture_dir, "libglvnd-devel")
    cmake_dir = os.path.join(fixture_dir, "cmake")
    with open(ci_yml_path, "r", encoding="utf-8") as handle:
        ci_text = handle.read()
    cases = (
        ("SEM-SLUG-LINUX", ci_text, {"windows": "windows"}, "nenhum slug de familia linux"),
        ("SEM-ALVO-QUE-CONFIGURA", ci_text.replace("cmake -S . -B build", "cmake --version"), _FAKE_SYSTEMS,
         "nenhum job/entrada de matriz configura"),
        ("IMAGEM-SEM-SLUG-NO-VEREDITO",
         ci_text.replace("  lint:\n    container: fedora:latest\n", "  lint:\n    container: rockylinux:9\n"),
         _FAKE_SYSTEMS, "imagem do container nao corresponde"),
    )
    all_ok = True
    for name, text, systems, reason in cases:
        ok, report = capture(lambda: check_coverage(cmake_dir, text, env_dir, systems)).result
        if ok or reason not in report:
            print(f"selftest: {name} FALHOU (ok={ok}, esperado reprovar citando {reason!r})", file=sys.stderr)
            print(report, file=sys.stderr)
            all_ok = False
        else:
            print(f"selftest: {name} OK")
    return all_ok


# resolucao de slug via imagem, controle positivo: build_image_to_slug()
# resolve 'fedora:latest' (container do job `lint`) para o slug
# 'fedora' por correspondencia EXATA com a matriz do job `linux` - a
# fixture positiva ja prova isso (job/lint aparece no relatorio); este
# controle prova o CONTRARIO: imagem sem entrada na matriz reprova, sem
# adivinhar por substring.
def selftest_unknown_image_reproves():
    ci_yml_imagem_desconhecida = _FIXTURE_CI_YML.format(lint_egl="libglvnd-devel").replace(
        "  lint:\n    container: fedora:latest\n", "  lint:\n    container: rockylinux:9\n"
    )
    image_to_slug = build_image_to_slug(ci_yml_imagem_desconhecida)
    targets = configure_targets(ci_yml_imagem_desconhecida, None, image_to_slug)
    lint_targets = [t for t in targets if t[0] == "job/lint"]
    if not lint_targets or lint_targets[0][1] is not None:
        print(f"selftest: IMAGEM-DESCONHECIDA FALHOU (esperava slug None para 'job/lint'): {lint_targets}", file=sys.stderr)
        return False
    print("selftest: IMAGEM-DESCONHECIDA OK (imagem sem entrada na matriz nao resolve slug, nunca adivinha)")
    return True


# Shell comment text is not an install command. Measured on 19/12/2026
# before the fix: a package named only inside a comment (whole-line or
# trailing) was counted as installed, so the gate passed while the real
# install line lacked it. Helper writes a custom fedora.sh over the
# standard fixture; the wayland annotations are kept so only egl is at stake.
def _write_custom_fedora_script(env_dir, body):
    header = (
        "#!/usr/bin/env bash\n"
        "set -eu\n"
        "# glintfx-pkgconfig: wayland-client=wayland-devel\n"
        "# glintfx-pkgconfig: wayland-egl=wayland-devel\n"
        "# glintfx-pkgconfig: egl=libglvnd-devel\n"
    )
    with open(os.path.join(env_dir, "fedora.sh"), "w", encoding="utf-8") as handle:
        handle.write(header + body)


def _run_custom_fedora_case(scratch, capture, case_name, body):
    fixture_dir = os.path.join(scratch, case_name)
    os.makedirs(fixture_dir, exist_ok=True)
    ci_yml_path, env_dir = _write_fixture(fixture_dir, "libglvnd-devel")
    _write_custom_fedora_script(env_dir, body)
    with open(ci_yml_path, "r", encoding="utf-8") as handle:
        ci_text = handle.read()
    outcome = capture(lambda: check_coverage(os.path.join(fixture_dir, "cmake"), ci_text, env_dir, _FAKE_SYSTEMS))
    return outcome.result


# C1 (comment-only line): the commented install line names libglvnd-devel,
# the real install line does not. Expected: reproves, citing the package.
def selftest_comment_only_line_does_not_count(scratch, capture):
    ok, report = _run_custom_fedora_case(
        scratch,
        capture,
        "comment-only-line",
        "# dnf -y install libglvnd-devel\n"
        "dnf -y install gcc-c++ cmake wayland-devel\n",
    )
    if ok:
        print("selftest: COMENTARIO-LINHA-INTEIRA FALHOU (pacote so' em comentario de linha inteira foi contado como instalado)", file=sys.stderr)
        print(report, file=sys.stderr)
        return False
    if "libglvnd-devel" not in report or "nao esta na propria instalacao" not in report:
        print("selftest: COMENTARIO-LINHA-INTEIRA FALHOU (reprovou, mas nao citou o pacote/motivo certos)", file=sys.stderr)
        print(report, file=sys.stderr)
        return False
    print("selftest: COMENTARIO-LINHA-INTEIRA OK (pacote so' em comentario de linha inteira nao conta)")
    return True


# C2 (trailing comment on an install line): libglvnd-devel only appears
# after a '#' on the install line. Expected: reproves, citing the package.
def selftest_trailing_comment_does_not_count(scratch, capture):
    ok, report = _run_custom_fedora_case(
        scratch,
        capture,
        "trailing-comment",
        "dnf -y install gcc-c++ cmake wayland-devel  # libglvnd-devel\n",
    )
    if ok:
        print("selftest: COMENTARIO-FIM-DE-LINHA FALHOU (pacote so' em comentario no fim da linha foi contado como instalado)", file=sys.stderr)
        print(report, file=sys.stderr)
        return False
    if "libglvnd-devel" not in report or "nao esta na propria instalacao" not in report:
        print("selftest: COMENTARIO-FIM-DE-LINHA FALHOU (reprovou, mas nao citou o pacote/motivo certos)", file=sys.stderr)
        print(report, file=sys.stderr)
        return False
    print("selftest: COMENTARIO-FIM-DE-LINHA OK (pacote so' em comentario no fim da linha nao conta)")
    return True


# C3 (negative control): libglvnd-devel is REALLY installed on the same
# line that carries a trailing comment. Expected: approved, nothing missing.
# Guards against dropping the whole line that contains a '#'.
def selftest_real_package_next_to_comment_still_counts(scratch, capture):
    ok, report = _run_custom_fedora_case(
        scratch,
        capture,
        "real-package-with-comment",
        "dnf -y install gcc-c++ cmake wayland-devel libglvnd-devel  # nota: pacote real na mesma linha\n",
    )
    if not ok or "faltando: 0" not in report:
        print("selftest: CONTROLE-NEGATIVO-COMENTARIO FALHOU (pacote real na mesma linha de um comentario deixou de contar)", file=sys.stderr)
        print(report, file=sys.stderr)
        return False
    print("selftest: CONTROLE-NEGATIVO-COMENTARIO OK (pacote real na mesma linha de um comentario continua contado)")
    return True


# GATE-SYMLINK-ENUMERATION (GL-40): um vinculo simbolico para DIRETORIO em cmake/ nao e modulo.
# Os controles montam cmake/ com um vinculo para diretorio e com um vinculo para arquivo, e rodam
# check_coverage de verdade. Quando o SO RECUSA criar o vinculo (falta de privilegio), o controle
# devolve SELFTEST_SKIPPED, nunca True, e o relatorio o nomeia PULADO. So reprova se TODOS os
# controles de vinculo pularem num posix (SELFTEST-PULO-ENGOLE-VERDE, GL-40).
SELFTEST_SKIPPED = object()
# SO REAL, capturado no import (antes de qualquer politica de teste): o controle ERRNO-NAO-RECUSA
# empilha os seus erros sobre ele, nunca sobre a politica de outro controle.
_SYMLINK_REAL = os.symlink


# Recusa do SO (GATE-SYMLINK-ENUMERATION, rodada 4): so' estes errnos e NotImplementedError pulam.
# Qualquer outro OSError (ENOSPC, EIO, EROFS, EEXIST, ELOOP, ENAMETOOLONG, EMFILE, ENOENT, sem errno)
# NAO e recusa: reprova nomeado.
_ERRNOS_RECUSA_DO_SO = frozenset(
    e for e in (errno.EPERM, errno.EACCES, getattr(errno, "ENOSYS", None), getattr(errno, "ENOTSUP", None),
                getattr(errno, "EOPNOTSUPP", None)) if e is not None)


def _e_recusa_do_so(exc):
    if isinstance(exc, NotImplementedError):
        return True
    return isinstance(exc, OSError) and exc.errno in _ERRNOS_RECUSA_DO_SO


def _nome_errno(exc):
    if not isinstance(exc, OSError) or exc.errno is None:
        return "sem errno"
    return errno.errorcode.get(exc.errno, str(exc.errno))


def _symlink_or_skip(alvo, link, is_dir):
    """True: vinculo criado. SELFTEST_SKIPPED: o SO recusou (errno estreito). False: erro que nao e
    recusa, FALHOU nomeado aqui (quem chama propaga o False e o controle reprova)."""
    rel = os.path.relpath(alvo, start=os.path.dirname(link))
    try:
        os.symlink(rel, link, target_is_directory=is_dir)
    except (OSError, NotImplementedError) as exc:
        if _e_recusa_do_so(exc):
            return SELFTEST_SKIPPED
        print(f"selftest: controle de vinculo FALHOU (erro do SO que nao e recusa, errno={_nome_errno(exc)}: {exc!r}; "
              f"so EPERM, EACCES, ENOSYS, ENOTSUP, EOPNOTSUPP e NotImplementedError pulam)", file=sys.stderr)
        return False
    return True


def selftest_directory_symlink_control(scratch, capture):
    fixture_dir = os.path.join(scratch, "dirlink")
    os.makedirs(fixture_dir, exist_ok=True)
    ci_yml_path, env_dir = _write_fixture(fixture_dir, "libglvnd-devel")
    cmake_dir = os.path.join(fixture_dir, "cmake")
    target = os.path.join(fixture_dir, "zz-dir-target")
    os.makedirs(target, exist_ok=True)
    estado = _symlink_or_skip(target, os.path.join(cmake_dir, "zz-dlink.cmake"), True)
    if estado is not True:
        return estado
    with open(ci_yml_path, "r", encoding="utf-8") as handle:
        ci_text = handle.read()

    try:
        outcome = capture(lambda: check_coverage(cmake_dir, ci_text, env_dir, _FAKE_SYSTEMS))
    except OSError as exc:
        print(f"selftest: SYMLINK-DIR FALHOU (vinculo para diretorio deve ser pulado e declarado, nunca aberto): {exc}", file=sys.stderr)
        return False
    ok, report = outcome.result
    declared = "1 vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)"
    if ok and "faltando: 0" in report and declared in report:
        print("selftest: SYMLINK-DIR OK (vinculo para diretorio fora da varredura, contado e declarado; aprovado)")
        return True
    print("selftest: SYMLINK-DIR FALHOU (vinculo para diretorio deve ser pulado e declarado)", file=sys.stderr)
    print(report, file=sys.stderr)
    return False


def selftest_file_symlink_control(scratch, capture):
    fixture_dir = os.path.join(scratch, "filelink")
    os.makedirs(fixture_dir, exist_ok=True)
    ci_yml_path, env_dir = _write_fixture(fixture_dir, "libglvnd-devel")
    cmake_dir = os.path.join(fixture_dir, "cmake")
    target = os.path.join(fixture_dir, "zz-file-target.txt")
    with open(target, "w", encoding="utf-8") as handle:
        handle.write("pkg_check_modules(ZZ REQUIRED zzlink)\n")
    estado = _symlink_or_skip(target, os.path.join(cmake_dir, "zz-flink.cmake"), False)
    if estado is not True:
        return estado
    with open(ci_yml_path, "r", encoding="utf-8") as handle:
        ci_text = handle.read()

    outcome = capture(lambda: check_coverage(cmake_dir, ci_text, env_dir, _FAKE_SYSTEMS))
    ok, report = outcome.result
    if not ok and "zzlink" in report and "zz-flink.cmake" in report and "vinculo(s) simbolico(s)" not in report:
        print("selftest: SYMLINK-ARQUIVO OK (vinculo para arquivo continua lido: modulo nao declarado reprova pelo vinculo)")
        return True
    print("selftest: SYMLINK-ARQUIVO FALHOU (vinculo para arquivo deve continuar lido)", file=sys.stderr)
    print(report, file=sys.stderr)
    return False


def selftest_broken_link_control(scratch, capture):
    # SYMLINK-QUEBRADO-NOME (GATE-SYMLINK-ENUMERATION): vinculo QUEBRADO com nome de filtro (.cmake).
    # A main NAO o pula: abre o alvo, quebra com OSError. O controle exige a mesma quebra.
    fixture_dir = os.path.join(scratch, "quebrado")
    os.makedirs(fixture_dir, exist_ok=True)
    ci_yml_path, env_dir = _write_fixture(fixture_dir, "libglvnd-devel")
    cmake_dir = os.path.join(fixture_dir, "cmake")
    estado = _symlink_or_skip(os.path.join(fixture_dir, "zz-nao-existe.txt"), os.path.join(cmake_dir, "zz-quebrado.cmake"), False)
    if estado is not True:
        return estado
    with open(ci_yml_path, "r", encoding="utf-8") as handle:
        ci_text = handle.read()
    try:
        capture(lambda: check_coverage(cmake_dir, ci_text, env_dir, _FAKE_SYSTEMS))
    except OSError:
        print("selftest: SYMLINK-QUEBRADO-NOME OK (vinculo quebrado com nome de filtro quebra alto, como na main)")
        return True
    print("selftest: SYMLINK-QUEBRADO-NOME FALHOU (vinculo quebrado com nome de filtro deve quebrar como na main, nunca sumir calado)", file=sys.stderr)
    return False


def selftest_real_dir_named_filter_control(scratch, capture):
    # DIR-REAL-NOME (GATE-SYMLINK-ENUMERATION): diretorio REAL (sem vinculo) com nome de filtro.
    # A main NAO o pula (so vinculo para diretorio sai): abre e quebra com OSError.
    fixture_dir = os.path.join(scratch, "dirreal")
    os.makedirs(fixture_dir, exist_ok=True)
    ci_yml_path, env_dir = _write_fixture(fixture_dir, "libglvnd-devel")
    cmake_dir = os.path.join(fixture_dir, "cmake")
    os.makedirs(os.path.join(cmake_dir, "zz-dirreal.cmake"), exist_ok=True)
    with open(ci_yml_path, "r", encoding="utf-8") as handle:
        ci_text = handle.read()
    try:
        capture(lambda: check_coverage(cmake_dir, ci_text, env_dir, _FAKE_SYSTEMS))
    except OSError:
        print("selftest: DIR-REAL-NOME OK (diretorio real com nome de filtro quebra alto, como na main)")
        return True
    print("selftest: DIR-REAL-NOME FALHOU (diretorio real com nome de filtro deve quebrar como na main, nunca sumir calado)", file=sys.stderr)
    return False


def vinculos_veredito(sym):
    """GATE-SYMLINK-ENUMERATION: o unico veredito de vinculo. Devolve (falhou, pulados).
    pulados conta os controles SELFTEST_SKIPPED; falhou so e' True quando TODOS pulam num posix."""
    pulados = sum(1 for c in sym if c is SELFTEST_SKIPPED)
    falhou = pulados == len(sym) and os.name == "posix"
    if falhou:
        print("check_pkg_dep_coverage.py --selftest: VINCULO-RECUSADO-NUM-POSIX FALHOU (todos os controles de vinculo pulados num posix)", file=sys.stderr)
    return falhou, pulados


# Teto do subprocesso 'python -I' (GL-09): estouro vira FALHA nomeada, nunca traceback.
_TIMEOUT_FILHO_S = 60
GUARDA_FILHO = "PKG_DEP_SELFTEST_RECUSA_TOTAL_FILHO"
CODIGO_FILHO = """
import errno, importlib.util, os, sys
spec = importlib.util.spec_from_file_location("alvo_recusa_total", sys.argv[1])
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)


class _OsProxy:
    name = "posix"

    def __getattr__(self, nome):
        return getattr(os, nome)

    def symlink(self, *args, **kwargs):
        raise OSError(errno.EPERM, "recusa total do SO (controle injetado)")


m.os = _OsProxy()
scratch = m.make_scratch_workdir()
capture = m._make_capture()
sym = [m.selftest_directory_symlink_control(scratch, capture),
       m.selftest_file_symlink_control(scratch, capture),
       m.selftest_broken_link_control(scratch, capture)]
falhou, pulados = m.vinculos_veredito(sym)
print("PKG_PULADOS_RECUSA_TOTAL=" + str(pulados))
sys.exit(1 if falhou else 0)
"""


def selftest_recusa_total_veredito(scratch, capture):
    # RECUSA-TOTAL-VEREDITO: a unica reprovacao por vinculo e' 'todos pulam num posix'. Roda o
    # veredito real num subprocesso 'python -I' com os.symlink recusado e os.name posix: exige rc 1
    # e a linha VINCULO-RECUSADO-NUM-POSIX, com os 3 controles pulados. Fora do posix: PULADO declarado.
    if os.environ.get(GUARDA_FILHO) is not None:
        print(f"selftest: RECUSA-TOTAL-VEREDITO FALHOU ({GUARDA_FILHO} herdada: recursao barrada, o controle nao pode virar OK calado)", file=sys.stderr)
        return False
    if os.name != "posix":
        print("selftest: RECUSA-TOTAL-VEREDITO PULADO (fora do posix o veredito nao reprova: declarado)")
        return SELFTEST_SKIPPED
    with tempfile.TemporaryDirectory(prefix="pkg-dep-recusa-total-", dir=os.environ.get("TMPDIR") or None) as tmp:
        env = {"TMPDIR": tmp, GUARDA_FILHO: "1", "PATH": os.environ.get("PATH", "")}
        if os.environ.get("SYSTEMROOT"):
            env["SYSTEMROOT"] = os.environ["SYSTEMROOT"]
        try:
            r = subprocess.run([sys.executable, "-I", "-c", CODIGO_FILHO, os.path.abspath(__file__)],
                               capture_output=True, text=True, encoding="utf-8", errors="replace",
                               env=env, check=False, timeout=_TIMEOUT_FILHO_S)
        except subprocess.TimeoutExpired:
            print(f"selftest: RECUSA-TOTAL-VEREDITO FALHOU (TIMEOUT: o filho passou de {_TIMEOUT_FILHO_S} s)", file=sys.stderr)
            return False
    saida = r.stdout + r.stderr
    marcas = [l for l in saida.splitlines() if l.startswith("PKG_PULADOS_RECUSA_TOTAL=")]
    ok = r.returncode == 1 and "VINCULO-RECUSADO-NUM-POSIX" in saida and marcas == ["PKG_PULADOS_RECUSA_TOTAL=3"]
    print(f"selftest: RECUSA-TOTAL-VEREDITO {'OK' if ok else 'FALHOU'} (subprocesso com os.symlink recusado e posix: rc={r.returncode}, pulados={marcas})")
    if not ok:
        print(saida, file=sys.stderr)
    return ok


def selftest_timeout_nomeado(scratch, capture):
    # TIMEOUT-NOMEADO: o subprocesso do veredito leva timeout= e o estouro vira FALHA nomeada. Um
    # espiao no subprocess.run grava o kwarg e estoura: sem o kwarg, o controle reprova nomeado.
    if os.name != "posix":
        print("selftest: TIMEOUT-NOMEADO PULADO (fora do posix o veredito nao chama o filho: declarado)")
        return SELFTEST_SKIPPED
    registro = {}
    real_run = subprocess.run

    def espiao(*_a, **kw):
        registro["timeout"] = kw.get("timeout")
        raise subprocess.TimeoutExpired(cmd="espiao", timeout=kw.get("timeout") or 0)

    buf = io.StringIO()
    subprocess.run = espiao
    try:
        with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf):
            resultado = selftest_recusa_total_veredito(scratch, capture)
    finally:
        subprocess.run = real_run
    ok = resultado is False and "TIMEOUT" in buf.getvalue() and registro.get("timeout") == _TIMEOUT_FILHO_S
    print(f"selftest: TIMEOUT-NOMEADO {'OK' if ok else 'FALHOU'} (subprocesso do veredito com timeout={registro.get('timeout')!r}; estouro vira FALHA nomeada)")
    return ok


def selftest_guarda_recursao(scratch, capture):
    # RECUSA-TOTAL-GUARDA: com a variavel de guarda herdada, o veredito tem de falhar nomeado, nunca OK calado.
    anterior = os.environ.get(GUARDA_FILHO)
    os.environ[GUARDA_FILHO] = "1"
    buf = io.StringIO()
    try:
        with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf):
            resultado = selftest_recusa_total_veredito(scratch, capture)
    finally:
        if anterior is None:
            os.environ.pop(GUARDA_FILHO, None)
        else:
            os.environ[GUARDA_FILHO] = anterior
    ok = resultado is False and "recursao barrada" in buf.getvalue()
    print(f"selftest: RECUSA-TOTAL-GUARDA {'OK' if ok else 'FALHOU'} (variavel herdada: o controle falha nomeado, nunca vira OK calado)")
    return ok


def selftest_refusal_declares_skip(scratch, capture):
    # SYMLINK-RECUSADO: com o SO recusando vinculo, o controle de vinculo tem de devolver o
    # sentinela PULADO (nunca True) - SELFTEST-PULO-ENGOLE-VERDE, GL-40.
    saved = os.symlink

    def recusa(*_args, **_kwargs):
        raise OSError(errno.EPERM, "vinculo recusado pelo SO (controle simulado)")

    os.symlink = recusa
    try:
        resultado = selftest_directory_symlink_control(scratch, capture)
    finally:
        os.symlink = saved
    ok = resultado is SELFTEST_SKIPPED
    print(f"selftest: SYMLINK-RECUSADO {'OK' if ok else 'FALHOU'} (o SO que recusa vinculo declara PULADO, nunca True){'' if ok else ' - ' + repr(resultado)}")
    return ok


def _politica_errno(quando):
    """os.symlink que falha com o erro de quando(n), n = numero da chamada (1-based): errno int, -1 =
    OSError sem errno, -2 = NotImplementedError, None = chamada real."""
    real = _SYMLINK_REAL
    n = [0]

    def falso(src, dst, target_is_directory=False, **_kw):
        n[0] += 1
        e = quando(n[0])
        if e is None:
            return real(src, dst, target_is_directory=target_is_directory)
        if e == -1:
            raise OSError("erro sem errno (controle)")
        if e == -2:
            raise NotImplementedError("sem suporte (controle)")
        raise OSError(e, os.strerror(e))

    return falso


_ERRNO_CASOS = [
    ("ENOSPC em todas", lambda n: errno.ENOSPC, "ENOSPC", [False, False, False]),
    ("ENOSPC so na 3a", lambda n: errno.ENOSPC if n == 3 else None, "ENOSPC", [True, True, False]),
    ("ENOSPC a partir da 2a", lambda n: errno.ENOSPC if n >= 2 else None, "ENOSPC", [True, False, False]),
    ("EIO em todas", lambda n: errno.EIO, "EIO", [False, False, False]),
    ("OSError sem errno", lambda n: -1, "sem errno", [False, False, False]),
    ("NotImplementedError (recusa)", lambda n: -2, None, [SELFTEST_SKIPPED] * 3),
    ("EPERM em todas (recusa do SO)", lambda n: errno.EPERM, None, [SELFTEST_SKIPPED] * 3),
]


def selftest_errno_nao_recusa_control(scratch, capture):
    # ERRNO-NAO-RECUSA (GATE-SYMLINK-ENUMERATION, rodada 4): so' errno de recusa do SO pula. Qualquer
    # outro erro reprova NOMEADO, com o errno no texto, em qualquer chamada; nunca vira PULADO.
    ok_total = True
    relatorio = []
    with tempfile.TemporaryDirectory(dir=os.environ.get("TMPDIR") or None) as tmp:
        cmake_dir = os.path.join(tmp, "cmake")
        os.makedirs(cmake_dir)
        alvo = os.path.join(tmp, "zz-alvo.txt")
        with open(alvo, "w", encoding="utf-8") as handle:
            handle.write("x\n")
        real = os.symlink
        for ci, (nome, quando, marca, esperado) in enumerate(_ERRNO_CASOS):
            os.symlink = _politica_errno(quando)
            buf = io.StringIO()
            try:
                with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf):
                    obtido = [_symlink_or_skip(alvo, os.path.join(cmake_dir, f"zz-{ci}-{i}.link"), False) for i in range(3)]
            finally:
                os.symlink = real
            ok = obtido == esperado and (marca is None or marca in buf.getvalue())
            ok_total = ok_total and ok
            relatorio.append(f"{nome}: {'ok' if ok else 'FALHOU obtido=' + repr([x if x is not SELFTEST_SKIPPED else 'PULADO' for x in obtido])}")
    print(f"selftest: ERRNO-NAO-RECUSA {'OK' if ok_total else 'FALHOU'} ({'; '.join(relatorio)})")
    return ok_total


def selftest_main():
    _selftest_entry_guard_control()
    scratch = make_scratch_workdir()
    capture = _make_capture()
    try:
        sym = [
            selftest_directory_symlink_control(scratch, capture),
            selftest_file_symlink_control(scratch, capture),
            selftest_broken_link_control(scratch, capture),
        ]
        falhou_vinculo, pulados_sym = vinculos_veredito(sym)
        controls = [
            selftest_positive_control(scratch, capture),
            selftest_missing_annotation_reproves(scratch, capture),
            selftest_declared_package_not_installed_in_script_reproves(scratch, capture),
            selftest_declared_package_not_installed_in_other_job_reproves(scratch, capture),
            selftest_missing_env_script_control(scratch, capture),
            selftest_bash_script_with_trailing_logic_does_not_leak(scratch, capture),
            selftest_empty_scan_control(scratch, capture),
            selftest_unmapped_module_control(scratch, capture),
            selftest_unknown_image_reproves(),
            selftest_verdict_branches_reprove(scratch, capture),
            selftest_comment_only_line_does_not_count(scratch, capture),
            selftest_trailing_comment_does_not_count(scratch, capture),
            selftest_real_package_next_to_comment_still_counts(scratch, capture),
            selftest_refusal_declares_skip(scratch, capture),
            selftest_real_dir_named_filter_control(scratch, capture),
            selftest_guarda_recursao(scratch, capture),
            selftest_recusa_total_veredito(scratch, capture),
            selftest_errno_nao_recusa_control(scratch, capture),
            selftest_timeout_nomeado(scratch, capture),
        ]
        # Pulo declarado (SELFTEST_SKIPPED) nunca e' OK e nunca reprova; so o veredito reprova.
        controls.extend(c for c in sym if c is not SELFTEST_SKIPPED)
        if falhou_vinculo:
            controls.append(False)
        pulados = pulados_sym + sum(1 for c in controls if c is SELFTEST_SKIPPED)
        controls = [c for c in controls if c is not SELFTEST_SKIPPED]
        if not controls or any(c is not True for c in controls):
            print("check_pkg_dep_coverage.py --selftest: FALHOU (ver acima)", file=sys.stderr)
            sys.exit(1)
        if pulados:
            print(f"check_pkg_dep_coverage.py --selftest: {len(controls)} controles OK, {pulados} PULADO(S) (vinculo simbolico, declarado acima)")
        else:
            print(f"check_pkg_dep_coverage.py --selftest: os {len(controls)} controles OK")
    finally:
        shutil.rmtree(scratch, ignore_errors=True)


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    else:
        real_main(args)


# Set to True only by _selftest_entry_guard_control(), the first statement of selftest_main(), once its
# controls pass. _check_selftest_ran() reads it after main(): a --selftest that never reached selftest_main() exits 1.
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
    """Runs after main(): a --selftest that never reached selftest_main() (a dispatch removed, or the
    arguments refused) must not exit with the status of the refusal."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print("check_pkg_dep_coverage.py: FALHOU: --selftest não rodou o selftest "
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
        ("não rodou", ["check_pkg_dep_coverage.py", "--selftest"], False, 1,
         "check_pkg_dep_coverage.py: FALHOU: --selftest não rodou o selftest "
         "(o main não o despachou ou recusou os argumentos)\n"),
        ("rodou", ["check_pkg_dep_coverage.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["check_pkg_dep_coverage.py"], False, None, ""),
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
