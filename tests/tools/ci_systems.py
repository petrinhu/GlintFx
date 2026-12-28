#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# ci_systems.py - CI-SPLIT-PER-OS A3a (D-A12, docs/plano-ci-split-per-
# os.md): carregador da FONTE UNICA de sistemas (tools/ci/systems.txt).
# Nao e' um portao de linha de comando como os outros scripts deste
# diretorio - e' uma BIBLIOTECA, importada por check_test_parity.py,
# check_measured_parity.py e check_ci_systems_source.py (GODS_LAWS.md
# GL-17: uma responsabilidade - carregar e validar o arquivo, nunca
# comparar contra o ci.yml, isso e' check_ci_systems_source.py, nem
# julgar paridade, isso e' os dois scripts de paridade).
#
# Antes desta fatia, a lista de sistemas existia REDIGITADA A MAO em
# onze lugares (varredura registrada em DECISOES_AUTONOMAS.md, D-A12):
# SISTEMAS_VALIDOS/SISTEMAS_PER_SYSTEM_ESPERADOS/FAMILIA_POR_SLUG/
# _slug_family (check_test_parity.py), PER_SYSTEM_SLUGS_ESPERADOS/
# LINUX_FAMILY_SLUGS (check_measured_parity.py), duas tuplas
# ("linux","windows") no --compare, e duas listas de `slug=` escritas
# a mao no passo do job `parity` (ci.yml). Nenhuma delas lia a outra -
# um sistema novo exigia editar os onze lugares, e um esquecido
# passava calado. Este modulo e' a UNICA fonte a partir de agora.
#
# `_slug_family()` (a funcao, nao o dict) do codigo antigo devolvia
# "linux" para QUALQUER slug desconhecido, por construcao (`"windows"
# if slug == "windows" else "linux"`) - um slug digitado errado (ex.:
# "rocky-9" antes de existir) nunca reprovava, so' virava "linux" em
# silencio. `slug_family()` abaixo reprova nomeando o slug (D-A12,
# vermelho de comportamento do plano).

import os
import re
import shutil
import sys
import tempfile

from pathlib import Path

from selftest_scratch import remove_scratch

_LINE_RE = re.compile(r"^([a-z0-9][a-z0-9-]*)\|(linux|windows)((?:\|(?:camada2|so-compartilhado))*)$")
_FAMILIAS_VALIDAS = ("linux", "windows")


class CiSystemsError(ValueError):
    """Erro de validacao de tools/ci/systems.txt - o chamador decide
    como reportar (fail() de portao, ou selftest que espera a
    excecao)."""


# A3a-fix (import circular achado ao vivo, TDD desta correcao):
# extract_job_block() morava em check_ci_systems_source.py e foi
# importada por check_ci_system_uniformity.py; quando check_ci_
# systems_source.py passou a importar extract_matrix_entries() DE
# check_ci_system_uniformity.py (para reaproveitar a extracao de
# entradas de matriz, R1), os dois modulos passaram a se importar um
# ao outro - ImportError na hora. Movida para ci_systems.py, a
# biblioteca comum que os dois JA importavam sem ciclo (GODS_LAWS.md
# GL-17, "extracao para modulo compartilhado registrada como debito
# conhecido" - virou bloqueador real, nao mais adiavel).
_JOB_HEADER_RE = re.compile(r"^  ([A-Za-z][A-Za-z0-9_-]*):\s*$")


def extract_job_block(ci_yml_text, job_name):
    target_re = re.compile(r"^  " + re.escape(job_name) + r":\s*$")
    lines = ci_yml_text.splitlines()
    start = None
    for i, line in enumerate(lines):
        if start is None:
            if target_re.match(line):
                start = i
            continue
        if _JOB_HEADER_RE.match(line) and not target_re.match(line):
            return "\n".join(lines[start:i])
    if start is not None:
        return "\n".join(lines[start:])
    return None


# GODS_LAWS.md GL-40 (piso de varredura nao-vazia) + D-A12 (M5/M6):
# arquivo vazio reprova; ausencia de QUALQUER sistema de uma das duas
# familias tambem reprova - um systems.txt sem windows nenhum faria
# todo consumidor Windows desaparecer calado.
def parse_systems_text(text, source_label="tools/ci/systems.txt"):
    """Retorna {slug: familia} - dict, nao lista: a ordem do arquivo
    nao importa pra quem consome (paridade compara CONJUNTOS)."""
    lines = [ln.strip() for ln in text.splitlines()]
    lines = [ln for ln in lines if ln and not ln.startswith("#")]
    if not lines:
        raise CiSystemsError(
            f"{source_label}: arquivo vazio - GODS_LAWS.md GL-40, piso de varredura nao-vazia"
        )
    systems = {}
    for line in lines:
        m = _LINE_RE.match(line)
        if not m:
            raise CiSystemsError(
                f"{source_label}: linha malformada (esperado 'slug|familia[|marca...]', slug em "
                f"[a-z0-9-]+, familia 'linux' ou 'windows', marca 'camada2' ou 'so-compartilhado'): {line!r}"
            )
        slug, familia = m.group(1), m.group(2)
        # D-A12 parte 5 (emenda, contradicao apontada pelo implementador,
        # M7): "linux" nunca foi slug individual - so' o agregado que
        # --compare ja usava. Proibido incondicionalmente, sem excecao
        # (ao contrario de "windows" abaixo).
        if slug == "linux":
            raise CiSystemsError(
                f"{source_label}: slug 'linux' proibido - e' nome de familia, nunca de sistema"
            )
        if slug in systems:
            raise CiSystemsError(f"{source_label}: slug {slug!r} repetido")
        systems[slug] = familia
    familias_presentes = set(systems.values())
    for familia in _FAMILIAS_VALIDAS:
        if familia not in familias_presentes:
            raise CiSystemsError(
                f"{source_label}: nenhum sistema da familia {familia!r} - pelo menos um "
                "sistema por familia e' exigido"
            )
    _check_family_named_slugs(systems, source_label)
    return systems


# D-A12 parte 5 (emenda): um slug IGUAL AO NOME DE UMA FAMILIA (hoje,
# so' pode ser "windows" - "linux" ja foi barrado acima incondicional-
# mente) so' e' aceito se (M9) pertencer a ESSA MESMA familia - nunca
# "windows|linux" - e (M8) for o UNICO sistema dela - o unico sistema
# Windows suportado hoje sempre teve slug literal "windows", coincidindo
# com o nome da familia por ser o UNICO membro; no dia em que a familia
# ganhar um segundo sistema, o carregador reprova ate o slug "windows"
# ser renomeado - a decisao e' tomada ali, nunca antecipada aqui.
def _check_family_named_slugs(systems, source_label):
    for slug, familia in systems.items():
        if slug not in _FAMILIAS_VALIDAS:
            continue
        if slug != familia:
            raise CiSystemsError(
                f"{source_label}: slug {slug!r} e' nome de familia, mas foi declarado na "
                f"familia {familia!r} - so' e' aceito na PROPRIA familia {slug!r}"
            )
        membros = slugs_of_family(systems, familia)
        if len(membros) != 1:
            raise CiSystemsError(
                f"{source_label}: slug {slug!r} e' nome de familia - so' e' aceito enquanto "
                f"for o UNICO sistema da familia {familia!r} (hoje tem {sorted(membros)}) - "
                f"renomeie o slug {slug!r} antes de acrescentar outro sistema a essa familia"
            )


def parse_flags_text(text, source_label="tools/ci/systems.txt"):
    """{slug: frozenset(marcas)}, com a mesma validacao de parse_systems_text()."""
    systems = parse_systems_text(text, source_label)
    flags = {}
    for line in text.splitlines():
        m = _LINE_RE.match(line.strip())
        if m:
            flags[m.group(1)] = frozenset(m.group(3).split("|")) - {""}
    for familia in _FAMILIAS_VALIDAS:
        if all("camada2" in flags[slug] for slug in slugs_of_family(systems, familia)):
            raise CiSystemsError(f"{source_label}: a camada 1 ficou sem nenhum sistema da familia {familia!r}")
    return flags


def slugs_da_camada(flags, camada):
    """Sistemas que entregam lista de testes: camada "1" (PR de fatia) ou "2" (todos)."""
    if camada not in ("1", "2"):
        raise CiSystemsError(f"camada desconhecida: {camada!r} (validas: 1 e 2)")
    return frozenset(slug for slug, marcas in flags.items() if camada == "2" or "camada2" not in marcas)


def load_systems(path="tools/ci/systems.txt"):
    with open(path, "r", encoding="utf-8") as handle:
        text = handle.read()
    return parse_systems_text(text, source_label=path)


# D-A12, vermelho de comportamento: NUNCA "linux" por omissao (a
# regressao exata do `_slug_family()` antigo) - slug desconhecido e'
# erro, sempre, nomeando o slug que faltou.
def slug_family(systems, slug):
    if slug not in systems:
        raise CiSystemsError(f"slug {slug!r} nao existe em tools/ci/systems.txt")
    return systems[slug]


def slugs_of_family(systems, familia):
    return frozenset(slug for slug, f in systems.items() if f == familia)


def all_slugs(systems):
    """Tuple ordenado (nunca dict, pra ordem de mensagem de erro ser
    estavel) - equivalente ao antigo SISTEMAS_PER_SYSTEM_ESPERADOS."""
    return tuple(sorted(systems))


def missing_on_vocabulary(systems):
    """Vocabulario completo de `missing_on` aceito por --compare: as
    duas familias AGREGADAS ("linux"/"windows") mais cada slug
    individual - equivalente ao antigo SISTEMAS_VALIDOS. `dict.fromkeys`
    preserva ordem de 1a aparicao SEM duplicar - achado proprio:
    "windows" e' slug E nome de familia ao mesmo tempo (o unico
    sistema da familia windows), entao apareceria duas vezes sem isso."""
    return tuple(dict.fromkeys(list(_FAMILIAS_VALIDAS) + list(all_slugs(systems))))


def familia_por_slug(systems):
    """{familia: frozenset(slugs)} - equivalente ao antigo
    FAMILIA_POR_SLUG, agora DERIVADO de `systems` em vez de
    redigitado."""
    return {familia: slugs_of_family(systems, familia) for familia in _FAMILIAS_VALIDAS}


# A3a-fix R3 (revisao do CTO): o job `parity` do ci.yml fazia
# `slug="${resto%%-*}"` - corta no PRIMEIRO hifen, que quebra qualquer
# slug com hifen no proprio nome (medido: "rocky-9-compartilhado" virava
# slug "rocky", que nao existe em tools/ci/systems.txt - S4). A funcao
# abaixo casa pelo slug CONHECIDO mais LONGO que e' prefixo do resto,
# nunca corta cegamente no primeiro separador.
def slug_of_artifact_suffix(systems, resto):
    """Dado o 'resto' de um nome de artefato (ja sem o prefixo do tipo,
    ex.: 'rocky-9-compartilhado' ou 'fedora-estatico'), devolve o slug
    conhecido que e' prefixo dele, escolhendo o MAIS LONGO entre os
    candidatos - se dois slugs cadastrados fossem prefixo um do outro
    (ex.: 'rocky' e 'rocky-9'), o mais longo e' o correto."""
    candidatos = [slug for slug in systems if resto == slug or resto.startswith(slug + "-")]
    if not candidatos:
        raise CiSystemsError(
            f"nenhum slug de tools/ci/systems.txt e' prefixo de {resto!r} - "
            f"slugs conhecidos: {sorted(systems)}"
        )
    return max(candidatos, key=len)


# A3a-fix R3: monta a string "slug1=<dir>/slug1.txt slug2=<dir>/slug2.txt
# ..." que os passos do job `parity` hoje montam com um laco bash
# proprio (`while IFS='|' read -r slug familia; do ...; done <
# tools/ci/systems.txt`) - regra de leitura DUPLICADA em bash, diferente
# da regra real do parser Python (R3 do CTO). Uma unica funcao, usada
# pelos dois pontos (check_test_parity.py --per-system e check_measured_
# parity.py --per-system).
def args_per_system(systems, directory):
    return " ".join(f"{slug}={directory}/{slug}.txt" for slug in sorted(systems))


# A3a-fix F1 (revisao do CTO, GODS_LAWS.md GL-45 do projeto: "nenhum
# outro desenho que gaste um processo por item, em lugar nenhum"): o
# job `parity` chamava `python3 ... slug-of-artifact`/`family-of` UMA
# VEZ POR ARTEFATO (E por arquivo, no laco interno do MEASURED) - um
# processo Python por item varrido. `split_artifacts()` faz tudo num
# UNICO processo: varre os "legs" baixados, resolve slug e familia de
# cada um (mesma logica de slug_of_artifact_suffix()/slug_family(), sem
# subprocess), concatena os arquivos que batem com `file_glob` no
# arquivo por sistema e na uniao (linux/windows), e devolve os numeros
# (legs encontrados, "Total Tests:" extraido de cada leg) para quem
# chama decidir o piso de varredura (GODS_LAWS.md GL-40) - nunca faz
# I/O de disco alem de ler/escrever os proprios arquivos.
class ArtifactSplitResult:
    __slots__ = ("legs_found", "per_leg", "per_system_counts")

    def __init__(self, legs_found, per_leg, per_system_counts):
        self.legs_found = legs_found
        self.per_leg = per_leg  # lista de (slug, leg_name, total_tests_or_None)
        self.per_system_counts = per_system_counts  # {slug: bytes_escritos}


def split_artifacts(
    systems, artifacts_dir, prefix, per_system_dir, union_linux_path, union_windows_path, file_glob="*"
):
    import fnmatch
    import os

    os.makedirs(per_system_dir, exist_ok=True)
    per_system_files = {}
    union_files = {"linux": open(union_linux_path, "w", encoding="utf-8"), "windows": open(union_windows_path, "w", encoding="utf-8")}
    per_leg = []
    legs_found = 0
    per_system_counts = {}
    try:
        for leg_dir in sorted(Path(artifacts_dir).iterdir()):
            if not leg_dir.is_dir():
                continue
            leg_name = leg_dir.name
            if not leg_name.startswith(prefix):
                continue
            resto = leg_name[len(prefix):]
            slug = slug_of_artifact_suffix(systems, resto)
            familia = slug_family(systems, slug)
            legs_found += 1

            if slug not in per_system_files:
                per_system_files[slug] = open(Path(per_system_dir) / f"{slug}.txt", "a", encoding="utf-8")
                per_system_counts.setdefault(slug, 0)

            total_tests = None
            arquivos = sorted(p for p in leg_dir.iterdir() if p.is_file() and fnmatch.fnmatch(p.name, file_glob))
            for arquivo in arquivos:
                conteudo = arquivo.read_text(encoding="utf-8", errors="replace")
                per_system_files[slug].write(conteudo)
                per_system_counts[slug] += len(conteudo)
                union_files[familia].write(conteudo)
                if total_tests is None:
                    for line in conteudo.splitlines():
                        if line.startswith("Total Tests:"):
                            total_tests = line[len("Total Tests:"):].strip()
                            break
            per_leg.append((slug, leg_name, total_tests))
    finally:
        for handle in per_system_files.values():
            handle.close()
        for handle in union_files.values():
            handle.close()

    return ArtifactSplitResult(legs_found, per_leg, per_system_counts)


# Camada 1 reaproveitada: uma rodada de origem completa traz tambem a camada 2 (o Windows e os marcados `camada2`), que
# taparia a falta do artefato desta rodada. Roda antes do download desta rodada; tudo num processo so'.
def keep_only_layer1(systems, flags, directory, prefix):
    """Apaga de `directory` os legs da camada 2 da rodada de origem. Devolve os nomes apagados."""
    base = Path(directory)
    legs = sorted(p for p in base.iterdir() if p.is_dir() and p.name.startswith(prefix)) if base.is_dir() else []
    ficam = {slug for slug in slugs_of_family(systems, "linux") if "camada2" not in flags[slug]}
    tirar = [leg for leg in legs if slug_of_artifact_suffix(systems, leg.name[len(prefix):]) not in ficam]
    if len(tirar) == len(legs):
        raise CiSystemsError(f"{directory}: nenhum artefato {prefix}* da camada 1 na rodada de origem (GL-40)")
    for leg in tirar:
        shutil.rmtree(leg)
    return [leg.name for leg in tirar]


def missing_legs(systems, flags, nomes, prefix, camada):
    """Artefatos que faltam: cada sistema da camada entrega os seus modos. Na camada 1 o Windows so' compila."""
    esperados = set()
    for slug in slugs_da_camada(flags, camada):
        modos = {"compartilhado"} if "so-compartilhado" in flags[slug] else {"compartilhado", "estatico"}
        if camada == "1" and systems[slug] == "windows":
            modos = {"so-compila"}
        esperados |= {f"{prefix}{slug}-{modo}" for modo in modos}
    return sorted(esperados - set(nomes))


# --- selftest -----------------------------------------------------


def _expect_error(func, *args, **kwargs):
    try:
        func(*args, **kwargs)
    except CiSystemsError:
        return True
    return False


def selftest_parse_positive_control():
    systems = parse_systems_text("fedora|linux\nwindows|windows\n")
    if systems != {"fedora": "linux", "windows": "windows"}:
        print(f"selftest: PARSE-POSITIVO FALHOU: {systems}")
        return False
    print("selftest: PARSE-POSITIVO OK (duas linhas bem formadas, dict correto)")
    return True


def selftest_parse_ignores_comments_and_blank_lines():
    systems = parse_systems_text("# comentario\n\nfedora|linux\n\nwindows|windows\n# fim\n")
    if systems != {"fedora": "linux", "windows": "windows"}:
        print(f"selftest: PARSE-COMENTARIO FALHOU: {systems}")
        return False
    print("selftest: PARSE-COMENTARIO OK (comentario e linha em branco ignorados)")
    return True


# M5 do plano: systems.txt vazio (ou so' comentarios) reprova.
def selftest_empty_file_reproves():
    for texto in ("", "# so' comentario\n", "\n\n"):
        if not _expect_error(parse_systems_text, texto):
            print(f"selftest: VAZIO-REPROVA FALHOU (texto {texto!r} deveria ter reprovado)")
            return False
    print("selftest: VAZIO-REPROVA OK (arquivo vazio ou so' comentarios reprova, GODS_LAWS.md GL-40)")
    return True


# M6 do plano: nenhum sistema windows reprova.
def selftest_missing_windows_family_reproves():
    if not _expect_error(parse_systems_text, "fedora|linux\nubuntu|linux\n"):
        print("selftest: SEM-WINDOWS FALHOU (deveria ter reprovado)")
        return False
    print("selftest: SEM-WINDOWS OK (nenhum sistema da familia windows reprova)")
    return True


def selftest_missing_linux_family_reproves():
    if not _expect_error(parse_systems_text, "windows|windows\n"):
        print("selftest: SEM-LINUX FALHOU (deveria ter reprovado)")
        return False
    print("selftest: SEM-LINUX OK (nenhum sistema da familia linux reprova)")
    return True


# M4 do plano: slug repetido reprova.
def selftest_duplicate_slug_reproves():
    if not _expect_error(parse_systems_text, "fedora|linux\nfedora|linux\nwindows|windows\n"):
        print("selftest: SLUG-REPETIDO FALHOU (deveria ter reprovado)")
        return False
    print("selftest: SLUG-REPETIDO OK (slug repetido reprova)")
    return True


# D-A12 parte 5 (emenda, M7): "linux" nunca e' slug, incondicionalmente
# - ao contrario de "windows" (ver os controles seguintes).
def selftest_linux_slug_always_reproves():
    for texto in ("linux|linux\nwindows|windows\n", "linux|windows\nfedora|linux\nwindows|windows\n"):
        if not _expect_error(parse_systems_text, texto):
            print(f"selftest: LINUX-SLUG-SEMPRE-REPROVA FALHOU ({texto!r} deveria ter reprovado)")
            return False
    print("selftest: LINUX-SLUG-SEMPRE-REPROVA OK (M7 - 'linux' nunca e' slug, mesmo dentro da familia windows)")
    return True


# D-A12 parte 5 (emenda): "windows|windows" sozinho, sendo o UNICO
# sistema da familia windows, e' ACEITO - contradicao real que a
# versao anterior desta fatia proibia por engano (o unico sistema
# Windows suportado hoje sempre teve slug literal "windows").
def selftest_windows_slug_accepted_when_only_member_control():
    systems = parse_systems_text("fedora|linux\nwindows|windows\n")
    if systems != {"fedora": "linux", "windows": "windows"}:
        print(f"selftest: WINDOWS-SLUG-ACEITO FALHOU: {systems}")
        return False
    print("selftest: WINDOWS-SLUG-ACEITO OK ('windows|windows' aceito quando e' o unico sistema da familia)")
    return True


# D-A12 parte 5 (emenda, M9): "windows" como slug, mas declarado na
# familia ERRADA (linux) - nunca aceito, mesmo que fosse o unico
# membro daquela familia.
def selftest_windows_slug_wrong_family_reproves():
    if not _expect_error(parse_systems_text, "windows|linux\nfedora|linux\nwindows-real|windows\n"):
        print("selftest: WINDOWS-SLUG-FAMILIA-ERRADA FALHOU (deveria ter reprovado)")
        return False
    print("selftest: WINDOWS-SLUG-FAMILIA-ERRADA OK (M9 - 'windows|linux' reprova, slug so' e' aceito na PROPRIA familia)")
    return True


# D-A12 parte 5 (emenda, M8): "windows|windows" deixa de ser o UNICO
# sistema da familia windows (um segundo sistema windows-arm64|windows
# chega) - o carregador reprova citando o slug "windows", ate ele ser
# renomeado.
def selftest_windows_slug_second_family_member_reproves():
    if not _expect_error(parse_systems_text, "fedora|linux\nwindows|windows\nwindows-arm64|windows\n"):
        print("selftest: WINDOWS-SLUG-SEGUNDO-MEMBRO FALHOU (deveria ter reprovado)")
        return False
    print(
        "selftest: WINDOWS-SLUG-SEGUNDO-MEMBRO OK (M8 - 'windows' deixa de ser o unico "
        "sistema da familia windows, reprova citando o slug)"
    )
    return True


def selftest_malformed_line_reproves():
    for texto in ("fedora\n", "fedora|\n", "fedora|LINUX\n", "Fedora|linux\n", "fedora|linux|extra\n"):
        if not _expect_error(parse_systems_text, texto):
            print(f"selftest: LINHA-MALFORMADA FALHOU ({texto!r} deveria ter reprovado)")
            return False
    print("selftest: LINHA-MALFORMADA OK (forma diferente de 'slug|familia' reprova)")
    return True


# D-A12, vermelho de comportamento citado no plano: slug desconhecido
# NUNCA vira "linux" por omissao - o defeito exato do `_slug_family()`
# antigo.
def selftest_slug_family_unknown_slug_reproves():
    systems = {"fedora": "linux", "windows": "windows"}
    if not _expect_error(slug_family, systems, "rocky-9"):
        print("selftest: SLUG-FAMILY-DESCONHECIDO FALHOU (deveria ter reprovado, nunca 'linux' por omissao)")
        return False
    print("selftest: SLUG-FAMILY-DESCONHECIDO OK (slug desconhecido reprova, nunca linux por omissao)")
    return True


def selftest_slug_family_known_slugs():
    systems = {"fedora": "linux", "arch": "linux", "windows": "windows"}
    if slug_family(systems, "fedora") != "linux" or slug_family(systems, "windows") != "windows":
        print("selftest: SLUG-FAMILY-CONHECIDO FALHOU")
        return False
    print("selftest: SLUG-FAMILY-CONHECIDO OK (slug conhecido devolve a familia certa)")
    return True


def selftest_derived_helpers():
    systems = {"fedora": "linux", "ubuntu": "linux", "windows": "windows"}
    if all_slugs(systems) != ("fedora", "ubuntu", "windows"):
        print(f"selftest: DERIVADOS FALHOU (all_slugs): {all_slugs(systems)}")
        return False
    vocab = missing_on_vocabulary(systems)
    if set(vocab) != {"linux", "windows", "fedora", "ubuntu"}:
        print(f"selftest: DERIVADOS FALHOU (missing_on_vocabulary): {vocab}")
        return False
    # "windows" e' slug E nome de familia ao mesmo tempo - achado
    # proprio, mutation testing: sem cuidado, a tupla teria "windows"
    # DUAS vezes (uma como familia agregada, outra como slug), feio em
    # qualquer mensagem que a imprima.
    if len(vocab) != len(set(vocab)):
        print(f"selftest: DERIVADOS FALHOU (missing_on_vocabulary tem duplicata - 'windows' aparece 2x): {vocab}")
        return False
    familia = familia_por_slug(systems)
    if familia != {"linux": frozenset({"fedora", "ubuntu"}), "windows": frozenset({"windows"})}:
        print(f"selftest: DERIVADOS FALHOU (familia_por_slug): {familia}")
        return False
    print("selftest: DERIVADOS OK (all_slugs/missing_on_vocabulary/familia_por_slug consistentes, sem duplicata)")
    return True


# A3a-fix R3, S4 reproduzido: "rocky-9-compartilhado" cortado no
# primeiro hifen vira "rocky", que nao existe - a mesma sabotagem que o
# CTO fez no bash, aplicada aqui contra a funcao Python.
def selftest_slug_of_artifact_suffix_hyphenated_slug():
    systems = {"fedora": "linux", "rocky-9": "linux", "windows": "windows"}
    if slug_of_artifact_suffix(systems, "rocky-9-compartilhado") != "rocky-9":
        print(
            f"selftest: SLUG-DE-ARTEFATO-HIFEN FALHOU: "
            f"{slug_of_artifact_suffix(systems, 'rocky-9-compartilhado')!r}"
        )
        return False
    if slug_of_artifact_suffix(systems, "fedora-estatico") != "fedora":
        print("selftest: SLUG-DE-ARTEFATO-HIFEN FALHOU (fedora-estatico)")
        return False
    print("selftest: SLUG-DE-ARTEFATO-HIFEN OK (slug com hifen no proprio nome casado pelo prefixo mais longo)")
    return True


def selftest_slug_of_artifact_suffix_unknown_reproves():
    systems = {"fedora": "linux", "windows": "windows"}
    if not _expect_error(slug_of_artifact_suffix, systems, "manjaro-compartilhado"):
        print("selftest: SLUG-DE-ARTEFATO-DESCONHECIDO FALHOU (deveria ter reprovado)")
        return False
    print("selftest: SLUG-DE-ARTEFATO-DESCONHECIDO OK (nenhum slug conhecido e prefixo, reprova)")
    return True


def selftest_args_per_system():
    systems = {"fedora": "linux", "windows": "windows"}
    args = args_per_system(systems, "/tmp/persystem")
    if args != "fedora=/tmp/persystem/fedora.txt windows=/tmp/persystem/windows.txt":
        print(f"selftest: ARGS-PER-SYSTEM FALHOU: {args!r}")
        return False
    print(f"selftest: ARGS-PER-SYSTEM OK: {args!r}")
    return True


def selftest_flags_and_layers():
    texto = "fedora|linux\nubuntu|linux|camada2|so-compartilhado\nwindows|windows\n"
    flags = parse_flags_text(texto)
    ok = (
        parse_systems_text(texto) == {"fedora": "linux", "ubuntu": "linux", "windows": "windows"}
        and flags == {"fedora": frozenset(), "ubuntu": frozenset({"camada2", "so-compartilhado"}), "windows": frozenset()}
        and slugs_da_camada(flags, "1") == {"fedora", "windows"}
        and slugs_da_camada(flags, "2") == {"fedora", "ubuntu", "windows"}
        and _expect_error(slugs_da_camada, flags, "")
        and _expect_error(parse_flags_text, "fedora|linux\nwindows|windows|camada2\n")
        and _expect_error(parse_systems_text, "fedora|linux|camada3\nwindows|windows\n")
    )
    print(f"selftest: MARCAS-E-CAMADAS {'OK (marca lida, camada 1 sem os marcados, camada vazia ou marca nova reprova)' if ok else f'FALHOU: {flags}'}")
    return ok


# A3a-fix F1: split_artifacts() concatena os legs de um download (forma
# "parity", um arquivo fixo por leg, com "Total Tests:") num UNICO
# processo - nunca subprocess por leg (GODS_LAWS.md GL-45 do projeto).
def selftest_split_artifacts_parity_shape():
    scratch = tempfile.mkdtemp(prefix="glintfx-ci-systems-selftest-")
    artifacts_dir = Path(scratch) / "artifacts"
    for nome, conteudo in (
        ("parity-inv-fedora-compartilhado", "Test #1: foo\nTotal Tests: 5\n"),
        ("parity-inv-windows-estatico", "Test #1: bar\nTotal Tests: 3\n"),
    ):
        leg = artifacts_dir / nome
        leg.mkdir(parents=True)
        (leg / "parity_inventory.txt").write_text(conteudo)

    systems = {"fedora": "linux", "windows": "windows"}
    per_system_dir = Path(scratch) / "persystem"
    union_linux = Path(scratch) / "union_linux.txt"
    union_windows = Path(scratch) / "union_windows.txt"
    result = split_artifacts(
        systems, str(artifacts_dir), "parity-inv-", str(per_system_dir), str(union_linux), str(union_windows),
        file_glob="parity_inventory.txt",
    )
    ok = (
        result.legs_found == 2
        and set(result.per_system_counts) == {"fedora", "windows"}
        and (per_system_dir / "fedora.txt").read_text() == "Test #1: foo\nTotal Tests: 5\n"
        and union_windows.read_text() == "Test #1: bar\nTotal Tests: 3\n"
        and any(slug == "fedora" and total == "5" for slug, _leg, total in result.per_leg)
    )
    if not ok:
        print(f"selftest: SPLIT-ARTIFACTS-PARITY FALHOU: legs_found={result.legs_found}, per_leg={result.per_leg}")
        return False
    print(f"selftest: SPLIT-ARTIFACTS-PARITY OK: {result.legs_found} leg(s), {result.per_leg}")
    return True


# forma "measured": varios arquivos .txt por leg (glob "*.txt"), sem
# "Total Tests:" - concatena todos dentro de um MESMO leg, ainda num
# unico processo.
def selftest_split_artifacts_measured_shape():
    scratch = tempfile.mkdtemp(prefix="glintfx-ci-systems-selftest-")
    artifacts_dir = Path(scratch) / "artifacts"
    leg = artifacts_dir / "measured-fedora-compartilhado"
    leg.mkdir(parents=True)
    (leg / "a.txt").write_text("MEASURED foo=1\n")
    (leg / "b.txt").write_text("MEASURED bar=2\n")

    systems = {"fedora": "linux", "windows": "windows"}
    per_system_dir = Path(scratch) / "persystem"
    union_linux = Path(scratch) / "union_linux.txt"
    union_windows = Path(scratch) / "union_windows.txt"
    result = split_artifacts(
        systems, str(artifacts_dir), "measured-", str(per_system_dir), str(union_linux), str(union_windows),
        file_glob="*.txt",
    )
    conteudo = (per_system_dir / "fedora.txt").read_text()
    if result.legs_found != 1 or "MEASURED foo=1" not in conteudo or "MEASURED bar=2" not in conteudo:
        print(f"selftest: SPLIT-ARTIFACTS-MEASURED FALHOU: legs_found={result.legs_found}, conteudo={conteudo!r}")
        return False
    print("selftest: SPLIT-ARTIFACTS-MEASURED OK (dois arquivos do mesmo leg concatenados)")
    return True


# leg com slug desconhecido (nenhum slug de systems.txt e' prefixo do
# resto) tem que reprovar via CiSystemsError, nunca ser ignorado em
# silencio (GODS_LAWS.md GL-40).
def selftest_split_artifacts_unknown_slug_reproves():
    scratch = tempfile.mkdtemp(prefix="glintfx-ci-systems-selftest-")
    artifacts_dir = Path(scratch) / "artifacts"
    leg = artifacts_dir / "parity-inv-manjaro-compartilhado"
    leg.mkdir(parents=True)
    (leg / "parity_inventory.txt").write_text("Total Tests: 1\n")

    systems = {"fedora": "linux", "windows": "windows"}
    if not _expect_error(
        split_artifacts,
        systems, str(artifacts_dir), "parity-inv-",
        str(Path(scratch) / "persystem"), str(Path(scratch) / "ul.txt"), str(Path(scratch) / "uw.txt"),
        "parity_inventory.txt",
    ):
        print("selftest: SPLIT-ARTIFACTS-SLUG-DESCONHECIDO FALHOU (deveria ter reprovado)")
        return False
    print("selftest: SPLIT-ARTIFACTS-SLUG-DESCONHECIDO OK (slug sem systems.txt correspondente reprova, nunca ignorado)")
    return True


def selftest_keep_only_layer1():
    texto = "fedora|linux\nubuntu|linux|camada2\nwindows|windows\n"
    systems, flags = parse_systems_text(texto), parse_flags_text(texto)
    pasta = Path(tempfile.mkdtemp(prefix="glintfx-ci-systems-selftest-"))
    legs = ("measured-fedora-container", "measured-ubuntu-compartilhado", "measured-windows-estatico", "outra-pasta")
    for nome in legs:
        (pasta / nome).mkdir()
        (pasta / nome / "a.txt").write_text("x")
    tirados = keep_only_layer1(systems, flags, str(pasta), "measured-")
    ok = (
        tirados == ["measured-ubuntu-compartilhado", "measured-windows-estatico"]
        and sorted(p.name for p in pasta.iterdir()) == ["measured-fedora-container", "outra-pasta"]
        and _expect_error(keep_only_layer1, systems, flags, str(pasta), "parity-inv-")
        and _expect_error(keep_only_layer1, systems, flags, str(pasta / "ausente"), "measured-")
    )
    print(f"selftest: SO-CAMADA1 {'OK (saem Ubuntu e Windows da origem; sem nada da camada 1, reprova)' if ok else f'FALHOU: {tirados}'}")
    return ok


def selftest_missing_legs():
    texto = "fedora|linux\nubuntu|linux|camada2|so-compartilhado\nwindows|windows\n"
    systems, flags = parse_systems_text(texto), parse_flags_text(texto)
    fatia = ["p-fedora-compartilhado", "p-fedora-estatico", "p-fedora-container", "p-windows-so-compila"]
    completa = fatia[:3] + ["p-ubuntu-compartilhado", "p-windows-compartilhado", "p-windows-estatico"]
    casos = [
        (fatia, "1", []),
        (completa, "2", []),
        (completa[:-1], "2", ["p-windows-estatico"]),
        (completa[:-2] + completa[-1:], "2", ["p-windows-compartilhado"]),
        (fatia[:-1], "1", ["p-windows-so-compila"]),
        ([], "1", ["p-fedora-compartilhado", "p-fedora-estatico", "p-windows-so-compila"]),
    ]
    obtidos = [missing_legs(systems, flags, nomes, "p-", camada) for nomes, camada, _ in casos]
    ok = obtidos == [esperado for _, _, esperado in casos]
    print(f"selftest: PERNAS {'OK (um so modo do Windows ausente reprova)' if ok else f'FALHOU: {obtidos}'}")
    return ok


# D-A12 parte (e) (achado do main): --selftest NUNCA toca o arquivo
# real - D1, a A7 acrescentando uma distro nao pode mudar o resultado
# de NENHUM --selftest deste projeto. O controle contra o arquivo REAL
# vira um MODO PROPRIO (--check), nunca uma entrada de --selftest -
# registrado como um add_test SEPARADO em tests/CMakeLists.txt.
def _run_selftest_controls():
    controls = [
        selftest_parse_positive_control(),
        selftest_parse_ignores_comments_and_blank_lines(),
        selftest_empty_file_reproves(),
        selftest_missing_windows_family_reproves(),
        selftest_missing_linux_family_reproves(),
        selftest_duplicate_slug_reproves(),
        selftest_linux_slug_always_reproves(),
        selftest_windows_slug_accepted_when_only_member_control(),
        selftest_windows_slug_wrong_family_reproves(),
        selftest_windows_slug_second_family_member_reproves(),
        selftest_malformed_line_reproves(),
        selftest_slug_family_unknown_slug_reproves(),
        selftest_slug_family_known_slugs(),
        selftest_derived_helpers(),
        selftest_slug_of_artifact_suffix_hyphenated_slug(),
        selftest_slug_of_artifact_suffix_unknown_reproves(),
        selftest_args_per_system(),
        selftest_flags_and_layers(),
        selftest_split_artifacts_parity_shape(),
        selftest_split_artifacts_measured_shape(),
        selftest_split_artifacts_unknown_slug_reproves(),
        selftest_keep_only_layer1(),
        selftest_missing_legs(),
    ]
    if not all(controls):
        print("ci_systems.py --selftest: FALHOU (ver acima)")
        raise SystemExit(1)
    print(f"ci_systems.py --selftest: os {len(controls)} controles OK")


# D2 (achado do main): resolve tools/ci/systems.txt a partir da
# LOCALIZACAO DO PROPRIO SCRIPT (nunca do cwd) - este arquivo mora em
# <raiz-do-repo>/tests/tools/, entao o terceiro pai resolvido e' a
# raiz. Mesmo idioma que check_test_parity.py/check_measured_
# parity.py ja usam para a mesma razao (o ctest roda a partir do
# diretorio de build).
def _real_systems_path():
    return Path(__file__).resolve().parents[2] / "tools" / "ci" / "systems.txt"


# Unico controle contra a ARVORE REAL deste modulo - fora do
# --selftest de proposito (ver o comentario de selftest_main() acima).
# So' a FORMA (as duas familias presentes), nunca o conjunto exato de
# slugs - a A7 acrescentando uma distro tem que deixar isto intacto.
def real_main():
    path = _real_systems_path()
    try:
        systems = load_systems(str(path))
    except (OSError, CiSystemsError) as exc:
        print(f"ci_systems.py: {path} nao carregou: {exc}", file=sys.stderr)
        raise SystemExit(1)
    familias_presentes = set(systems.values())
    faltando = set(_FAMILIAS_VALIDAS) - familias_presentes
    if faltando:
        print(f"ci_systems.py: familia(s) ausente(s) em {path}: {sorted(faltando)}", file=sys.stderr)
        raise SystemExit(1)
    print(
        f"ci_systems.py: OK - {path} carrega, {len(systems)} sistema(s), "
        f"familias {sorted(familias_presentes)}"
    )


# A3a-fix R3: modo de linha de comando, usado pelos QUATRO pontos do
# job `parity` que hoje reimplementam a mesma regra em bash (achado do
# CTO - duas copias da regra de familia, duas do slug-por-hifen, e a
# leitura do proprio arquivo com forma diferente da de ci_systems.py).
# Sempre contra o systems.txt REAL (_real_systems_path()) - o job
# `parity` roda no CI, nunca contra fixture.
def _tool_main(args):
    if not args:
        print(
            "usage: ci_systems.py --tool <args-per-system|family-of|slug-of-artifact|split-artifacts|so-camada1|conferir-pernas> ...",
            file=sys.stderr,
        )
        raise SystemExit(1)
    subcomando, resto = args[0], args[1:]
    try:
        systems = load_systems(str(_real_systems_path()))
    except (OSError, CiSystemsError) as exc:
        print(f"ci_systems.py --tool: {_real_systems_path()} nao carregou: {exc}", file=sys.stderr)
        raise SystemExit(1)

    try:
        if subcomando == "args-per-system":
            if len(resto) != 2:
                print("usage: ci_systems.py --tool args-per-system <diretorio> <camada>", file=sys.stderr)
                raise SystemExit(1)
            flags = parse_flags_text(_real_systems_path().read_text(encoding="utf-8"))
            print(args_per_system(slugs_da_camada(flags, resto[1]), resto[0]))
        elif subcomando == "family-of":
            if len(resto) != 1:
                print("usage: ci_systems.py --tool family-of <slug>", file=sys.stderr)
                raise SystemExit(1)
            print(slug_family(systems, resto[0]))
        elif subcomando == "slug-of-artifact":
            if len(resto) != 1:
                print("usage: ci_systems.py --tool slug-of-artifact <resto-do-nome>", file=sys.stderr)
                raise SystemExit(1)
            print(slug_of_artifact_suffix(systems, resto[0]))
        elif subcomando == "split-artifacts":
            if len(resto) not in (5, 6):
                print(
                    "usage: ci_systems.py --tool split-artifacts <artifacts_dir> <prefix> "
                    "<per_system_dir> <union_linux> <union_windows> [file_glob]",
                    file=sys.stderr,
                )
                raise SystemExit(1)
            artifacts_dir, prefix, per_system_dir, union_linux, union_windows = resto[:5]
            file_glob = resto[5] if len(resto) == 6 else "*"
            result = split_artifacts(
                systems, artifacts_dir, prefix, per_system_dir, union_linux, union_windows, file_glob
            )
            for slug, leg_name, total_tests in result.per_leg:
                print(f"{slug}\t{leg_name}\t{total_tests if total_tests is not None else ''}")
            print(f"##legs_found\t{result.legs_found}")
            print(f"##sistemas_separados\t{len(result.per_system_counts)}")
        elif subcomando == "so-camada1":
            if len(resto) != 2:
                print("usage: ci_systems.py --tool so-camada1 <diretorio> <prefixo>", file=sys.stderr)
                raise SystemExit(1)
            flags = parse_flags_text(_real_systems_path().read_text(encoding="utf-8"))
            print(f"tirados da rodada reaproveitada: {keep_only_layer1(systems, flags, *resto) or 'nenhum'}")
        elif subcomando == "conferir-pernas":
            if len(resto) != 3:
                print("usage: ci_systems.py --tool conferir-pernas <diretorio> <prefixo> <camada>", file=sys.stderr)
                raise SystemExit(1)
            flags = parse_flags_text(_real_systems_path().read_text(encoding="utf-8"))
            nomes = [p.name for p in Path(resto[0]).iterdir()] if Path(resto[0]).is_dir() else []
            faltam = missing_legs(systems, flags, nomes, resto[1], resto[2])
            if faltam:
                raise CiSystemsError(f"perna sem artefato: {', '.join(faltam)}")
            print(f"pernas da camada {resto[2]}: todas presentes")
        else:
            print(f"ci_systems.py --tool: subcomando desconhecido {subcomando!r}", file=sys.stderr)
            raise SystemExit(1)
    except CiSystemsError as exc:
        print(f"ci_systems.py --tool {subcomando}: {exc}", file=sys.stderr)
        raise SystemExit(1)


def selftest_main():
    _selftest_entry_guard_control()
    root = tempfile.mkdtemp(prefix="glintfx-ci-systems-selftest-", dir=os.environ.get("TMPDIR"))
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
        real_main()
    elif args and args[0] == "--tool":
        _tool_main(args[1:])
    else:
        print("usage: ci_systems.py --check  |  --selftest  |  --tool ...", file=sys.stderr)
        raise SystemExit(1)


# Set to True only by _selftest_entry_guard_control(), once its cases and the __main__ wiring
# pass, as the first statement of the selftest entry. _check_selftest_ran() reads it after main().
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
    """Runs after main(), also on the SystemExit path: a --selftest that never reached the selftest
    entry (a dispatch removed, for example) must not exit with the status of the refusal."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print("ci_systems.py: FALHOU: --selftest não rodou o selftest (o main não o despachou, "
              "ou o controle GUARDA DA ENTRADA não foi chamado no início do selftest)", file=sys.stderr)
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
    entries = [node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == "selftest_main"]
    if len(entries) != 1 or not entries[0].body:
        return "a entrada do selftest está ausente ou vazia"
    control_call = ast.dump(ast.parse("_selftest_entry_guard_control()").body[0])
    if ast.dump(entries[0].body[0]) != control_call:
        return "a entrada do selftest não chama o controle GUARDA DA ENTRADA como primeira instrução"
    return None


def _selftest_entry_guard_control():
    """GUARDA DA ENTRADA, in process (no child process): the guard fires on the argv cases below, and
    the wiring of this file is the expected one. Exits 1 naming the control on any failure."""
    import contextlib
    import io

    script = "ci_systems.py"
    cases = (
        ("não rodou", [script, "--selftest"], False, 1,
         "ci_systems.py: FALHOU: --selftest não rodou o selftest (o main não o despachou, "
         "ou o controle GUARDA DA ENTRADA não foi chamado no início do selftest)\n"),
        ("rodou", [script, "--selftest"], True, None, ""),
        ("sem --selftest", [script], False, None, ""),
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
        # os._exit, not sys.exit: the SystemExit handler after main() must not replace this status.
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.stderr.flush()
        os._exit(1)
    globals()["_SELFTEST_RAN"] = True
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e a fiação do __main__)")


if __name__ == "__main__":
    try:
        main()
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
