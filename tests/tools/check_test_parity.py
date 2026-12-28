#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_test_parity.py - TODO.md item PARITY-GATE (GODS_LAWS.md GL-04:
# "O comportamento deve ser igual em qualquer OS ... e cada fatia
# entregue prova isso em cada sistema", ordem do lider de 02/09/2026).
#
# Nasce do retrabalho descrito no proprio item: tres ondas foram
# declaradas fechadas com entrega existindo em UM sistema so, porque
# "fechou" dependia do julgamento do orquestrador em vez de uma
# medida mecanica. Este portao tira essa decisao da mao de quem
# revisa: confronta o inventario de testes REALMENTE registrados
# (`ctest -N`, GODS_LAWS.md L-45 - nunca o que o codigo-fonte
# PRETENDE registrar) de dois sistemas, e reprova todo nome que
# existe de um lado e falta do outro SEM uma linha em
# tests/parity_exceptions.txt cobrindo essa falta especifica.
#
# Tres arquivos de entrada, e so um deles e outro portao verificando
# ESTE portao:
#   - inventario Linux e inventario Windows: uma lista de nomes de
#     teste, um por linha (aceita tanto a saida crua de `ctest -N`
#     quanto uma lista ja limpa - ver parse_inventory_text() abaixo).
#   - tests/parity_exceptions.txt: AUSENCIAS aceitas (o par nao
#     existe no sistema que falta, com um motivo e um item de
#     TODO.md - ou o sentinela SEM-PENDENCIA quando a ausencia e
#     permanente por desenho). Um quinto campo opcional,
#     "PROVA-PARCIAL=<nome_do_teste_gemeo>", declara que o gemeo
#     citado no quarto campo (gemeo) EXISTE como ctest de verdade do
#     lado que falta, mas so prova uma parte (ex.: compila limpo, nao
#     executa a mutacao real) - o nome apos "PROVA-PARCIAL=" e
#     conferido por maquina contra o inventario do sistema declarado
#     em missing_on, nunca aceito de leitura humana (PARITY-ALIAS-
#     HYGIENE, D10, 23/09/2026).
#   - tests/parity_aliases.txt: PRESENCAS sob nome diferente (o par
#     existe nos dois lados, mecanismo diferente, mesmo nome logico
#     nao) - nunca checado contra TODO.md, porque nao ha "concluido
#     sem par" possivel quando o par ja existe dos dois lados. Um
#     terceiro campo opcional, "bilateral=<motivo>", declara que o
#     nome do lado "exclusivo" do par TAMBEM roda no outro sistema -
#     sem essa declaracao o portao reprova (PARITY-ALIAS-HYGIENE, D8,
#     23/09/2026: "reprovar salvo declaracao", nunca so avisar).
#   - TODO.md: usado so para ler o Status (coluna 9) da linha cujo ID
#     (coluna 2) uma excecao cita - a REGRA que da nome a este portao:
#     "excecao que aponta para item marcado como concluido reprova,
#     porque e exatamente a regra 'concluido sem par'" (verbatim do
#     CTO, TODO.md). Uma excecao esquecida depois que o item fechou e
#     o sintoma exato que motivou esta fatia.
#
# HIGIENE DA TABELA DE APELIDOS E DE EXCECOES (PARITY-ALIAS-HYGIENE,
# TODO.md W7-C, 23/09/2026): as duas tabelas acima eram checadas so
# quanto USO (um apelido/excecao cobre uma lacuna real hoje), nunca
# quanto a VERDADE DO PROPRIO REGISTRO - um apelido cujo nome nao
# existe em inventario nenhum (teste renomeado ou apagado, ninguem
# limpou a linha) passava calado, e o mesmo valia para uma excecao
# cujo par ja fechou ou cujo teste sumiu dos dois lados. GODS_LAWS.md
# GL-40 exige o piso de varredura: toda execucao real imprime "N
# apelidos, M mortos, K bilaterais declarados, J bilaterais sem
# declaracao" e "N excecoes, M mortas", e reprova em M>0 (apelido
# morto), J>0 (bilateral sem declaracao) e M>0 (excecao morta) -
# gemeo direto da GODS_LAWS.md L-17 (o mesmo defeito, o mesmo remedio,
# nos dois lados da tabela).
#
# LIMITACAO DECLARADA (para quem for confiar neste portao ler ANTES de
# confiar, GODS_LAWS.md GL-40: um portao vendido como mais forte do que
# e' vira falso conforto): a comparacao real (.github/workflows/ci.yml,
# job `parity`) une TODOS os legs Linux (Fedora/Ubuntu/Arch/CachyOS x
# compartilhado/estatico) num so conjunto antes de comparar contra a
# uniao dos legs Windows - ela compara SISTEMAS, nao distros. Uma
# lacuna exclusiva de UMA UNICA distro Linux (um teste que roda em
# Fedora mas nao em Arch, por exemplo) fica INVISIVEL a este portao,
# escondida dentro da uniao: o nome ainda "existe do lado Linux" porque
# alguma distro o registrou. Este portao nunca provou, e nunca
# prometeu provar, paridade ENTRE distros - so entre Linux e Windows
# como um todo.
#
# Usage:
#   check_test_parity.py --compare <inv-linux> <inv-windows> \
#       <exceptions.txt> <aliases.txt> <TODO.md>
#   check_test_parity.py --selftest
#
# Cada funcao faz uma coisa (GODS_LAWS.md GL-17).

import contextlib
import io
import os
import re
import sys
import tempfile
from dataclasses import dataclass, replace
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ci_systems  # noqa: E402

# ENCODING-WIN (05/09/2026, GODS_LAWS.md GL-40): TODO.md's own status
# column carries markers outside the Basic Latin/Latin-1 range (`✅`
# U+2705, `⏳` U+23F3) - the two symbols validate_exceptions() above
# embeds verbatim in a reproving message when an exception points at a
# CONCLUIDO item. Python's default stdout/stderr encoding is a FACT OF
# THE MACHINE, not of this script: on Linux/CI it is UTF-8, but the
# GitHub Actions Windows runner's console defaults to the legacy
# code page (cp1252), which has no slot for either symbol - MEDIDO ao
# vivo, run 33986752839, job "Windows - compartilhado": `print()`
# crashed with `UnicodeEncodeError: 'charmap' codec can't encode
# character '✅'` the moment a reproving message carrying `entry
# ['status_text']` reached stdout, both in --selftest (a fixture with
# the same fixture text real_main() also handles) and, unfixed, in the
# real `--compare` path too. Force UTF-8 here rather than downstream at
# every print call: `errors="backslashreplace"` is the fail-safe for
# whatever THIRD symbol TODO.md's status column grows next.
if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")
if hasattr(sys.stderr, "reconfigure"):
    sys.stderr.reconfigure(encoding="utf-8", errors="backslashreplace")

SCRIPT_NAME = "check_test_parity.py"

SEM_PENDENCIA = "SEM-PENDENCIA"

# CI-SPLIT-PER-OS A3a (D-A12, docs/plano-ci-split-per-os.md): fonte
# UNICA de sistemas, tools/ci/systems.txt via ci_systems.py - antes
# desta fatia, esta lista (e mais cinco outras copias, redigitadas a
# mao, no proprio arquivo e em check_measured_parity.py/ci.yml) vivia
# escrita a mao aqui. Quando A7 acrescentar uma distro nova, edita SO'
# tools/ci/systems.txt.
#
# D1 (achado do main): carregar no IMPORT (nivel de modulo) prendia
# TODO selftest ao arquivo REAL - a A7, a primeira distro nova, mudaria
# o resultado de autotestes que nunca deveriam depender do disco. D2
# (achado do main): `load_systems("tools/ci/systems.txt")` resolve
# relativo ao CWD do PROCESSO - o ctest roda a partir do diretorio de
# build, nunca da raiz do repo, e o caminho relativo simplesmente nao
# existe la. As tres pecas abaixo consertam os dois: a carga e' LAZY
# (so' na primeira vez que _current_ci_systems() e' de fato chamada,
# nunca no import), resolvida a partir de Path(__file__) (nunca do
# cwd), e selftest_main() troca a fonte por uma FIXTURE via
# set_ci_systems_override() antes de qualquer selftest rodar - nenhum
# --selftest toca tools/ci/systems.txt, exceto o controle dedicado que
# testa o arquivo real de proposito.
_CI_SYSTEMS_CACHE = None
_CI_SYSTEMS_OVERRIDE = None


def set_ci_systems_override(systems):
    """USADO SO' POR --selftest (selftest_main() chama isto antes de
    qualquer controle rodar): troca a fonte de sistemas por uma
    fixture em memoria, sem tocar o disco (D1). `None` restaura o
    carregamento lazy do arquivo real."""
    global _CI_SYSTEMS_OVERRIDE
    _CI_SYSTEMS_OVERRIDE = systems


def _load_real_ci_systems():
    """Resolve tools/ci/systems.txt a partir da LOCALIZACAO DO PROPRIO
    SCRIPT (D2), nunca do cwd do processo - este arquivo mora em
    <raiz-do-repo>/tests/tools/, entao o terceiro pai de __file__
    resolvido e' a raiz. Cache: carregado no maximo uma vez por
    processo real (nunca durante --selftest, que usa o override)."""
    global _CI_SYSTEMS_CACHE
    if _CI_SYSTEMS_CACHE is None:
        repo_root = Path(__file__).resolve().parents[2]
        systems_path = repo_root / "tools" / "ci" / "systems.txt"
        _CI_SYSTEMS_CACHE = ci_systems.load_systems(str(systems_path))
    return _CI_SYSTEMS_CACHE


def _current_ci_systems():
    if _CI_SYSTEMS_OVERRIDE is not None:
        return _CI_SYSTEMS_OVERRIDE
    return _load_real_ci_systems()


# CI-SPLIT-PER-OS A1 (docs/plano-ci-split-per-os.md secao 4.3): antes
# da A1 so' "linux"/"windows" existiam - o modo --compare uniao TODAS
# as pernas Linux (Fedora/Ubuntu/Arch/CachyOS x compartilhado/estatico)
# num so conjunto antes de comparar contra Windows, e uma lacuna
# exclusiva de UMA distro (ex.: um teste que roda em Fedora mas falta
# so' no CachyOS) fica invisivel dentro dessa uniao - o "nome ainda
# existe do lado Linux" porque outra distro o registrou. O modo novo
# (--per-system, abaixo) compara cada sistema contra a uniao de TODOS,
# e por isso os quatro slugs de distro entram como chave valida de
# sistema tambem (tests/parity_exceptions.txt aceita as duas formas ao
# mesmo tempo: "linux"/"windows" para --compare, os slugs para
# --per-system - nenhuma exceção antiga precisa mudar). "linux" fica de
# fora de _sistemas_per_system_esperados(): e' a chave AGREGADA que so'
# --compare usa; --per-system nunca aceita "linux" como slug de
# sistema (ci_systems.py ja proibe "linux" como slug, incondicional).
#
# As quatro funcoes abaixo substituem o que antes eram constantes de
# MODULO (SISTEMAS_VALIDOS/SISTEMAS_PER_SYSTEM_ESPERADOS/FAMILIA_POR_
# SLUG/_COMPARE_FAMILIES) - viram funcao, nunca mais valor fixado no
# import, porque cada uma tem de reagir ao override de --selftest.
def _sistemas_validos():
    return ci_systems.missing_on_vocabulary(_current_ci_systems())


def _sistemas_per_system_esperados():
    return ci_systems.all_slugs(_current_ci_systems())


def _familia_por_slug():
    return ci_systems.familia_por_slug(_current_ci_systems())


# CI-SPLIT-PER-OS A3a (D-A12): substitui a tupla ("linux", "windows")
# escrita a mao duas vezes mais abaixo neste arquivo - as DUAS
# familias agregadas que --compare conhece, derivadas da mesma fonte
# unica (as chaves de ci_systems.familia_por_slug() sao sempre
# exatamente essas duas, por construcao de ci_systems.py).
def _compare_families():
    return tuple(_familia_por_slug())


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


# PARITY-ALIAS-HYGIENE P-3, revisao independente (23/09/2026, achado
# bloqueante N6): todo `except SystemExit:` deste arquivo que nunca lia
# `.code` contava "levantou ALGUMA SystemExit" como prova de
# reprovacao - um mutante que troca sys.exit(1) por sys.exit(0) aqui
# em fail() sobrevivia a TODOS os controles de guarda do arquivo,
# porque sys.exit(0) tambem levanta SystemExit (GODS_LAWS.md L-45: o
# codigo de saida se le de uma VARIAVEL, nunca se infere do simples
# fato de a excecao ter sido levantada). Um controle so conta como
# "reprovou" quando o codigo e' exatamente o esperado.
def _expect_fail_exit(callable_fn, *args, **kwargs):
    try:
        callable_fn(*args, **kwargs)
    except SystemExit as exc:
        return exc.code == 1
    return False


# --- parsing -----------------------------------------------------------


# Aceita tanto a saida crua de `ctest -N` ("  Test #12: nome_test",
# mais a linha final "Total Tests: N", que e descartada) quanto uma
# lista ja limpa de nomes, um por linha - o mesmo ARQUIVO, e ate a
# mesma UNIAO de arquivos concatenados (ver o corolario abaixo), pode
# misturar as duas sem o chamador precisar normalizar antes.
_CTEST_LINE_RE = re.compile(r"^\s*Test\s+#\d+:\s+(\S+)\s*$")

# LAYERS-GATE-GFSS-GFUI sub-fatia L-5 (docs/plano-layers-l5.md, GODS_LAWS.md
# GL-40/GL-45, decisao do main em DECISOES_AUTONOMAS.md 23/09/2026): CTest
# marca um teste com a propriedade SKIP_RETURN_CODE que nunca chegou a
# rodar do MESMO jeito de sempre em `ctest -N` - so que quando o teste tem
# a propriedade DISABLED (nao usada por este projeto ate esta fatia, mas
# generica do CTest), a linha ganha o sufixo LITERAL " (Disabled)". MEDIDO
# ao vivo pelo implementador de L-5 antes deste conserto existir: o parser
# de ENTAO nao reconhecia essa forma e reprovava a listagem inteira como
# "entrada de inventario nao reconhecida" - nao uma paridade vermelha
# comum, um CRASH do proprio parser, na PRIMEIRA vez que qualquer perna
# alimentasse este portao com um teste desligado. `_CTEST_DISABLED_LINE_RE`
# reconhece a forma; `parse_inventory_text()` abaixo NAO conta esses nomes
# no conjunto de comparacao (um teste desligado no CTest nao prova
# comportamento nenhum, entao nao pode "salvar" a paridade por presenca
# calada) - mas tambem nunca os descarta em silencio: quem passa um
# `disabled_collector` (real_main - ver `_load_real_main_inputs()`) recebe
# a lista, impressa SEMPRE, mesmo vazia (GODS_LAWS.md GL-40).
_CTEST_DISABLED_LINE_RE = re.compile(r"^\s*Test\s+#\d+:\s+(\S+)\s+\(Disabled\)\s*$")

# ESTREIA-CTEST-HEADER (05/09/2026, achado do PRIMEIRO run real deste
# portao no servidor, 33989546515): `ctest -N` sempre abre com esta
# linha, ANTES de qualquer "Test #N:" - testes ou nao ("Test project
# /__w/GlintFx/GlintFx/build-shared" no Linux, "Test project D:/a/
# GlintFx/GlintFx/build-shared" no Windows, medido ao vivo baixando os
# dois artefatos reais).
_CTEST_PROJECT_HEADER_RE = re.compile(r"^Test project\b")

# O rodape que fecha uma listagem `ctest -N` com pelo menos um caso -
# "Total Tests: N", sempre a ultima linha desse bloco especifico.
_CTEST_TOTAL_RE = re.compile(r"^Total Tests:\s*\d+$")

# A OUTRA forma real de rodape (CTest imprime isto, sem "Total Tests:"
# nenhum, quando a listagem nao encontra teste algum) - nomeada
# explicitamente, nunca coberta por um "descarta o que nao bater com
# nada" generico (ver o corolario abaixo para o porque).
_CTEST_NO_TESTS_FOUND = "No tests were found!!!"

# Um nome de fixture/teste DESTE projeto, na convencao snake_case que
# GODS_LAWS.md GL-21 exige para todo identificador de codigo/teste -
# e' o UNICO formato que `echo "<nome>" >> parity_inventory.txt`
# (Containerfile/ci.yml, P-0) ou um `ctest -N` real jamais escrevem
# como linha solta. Usado so para reconhecer uma linha de LISTA LIMPA
# (nunca para validar o grupo capturado por _CTEST_LINE_RE acima, que
# fica deliberadamente permissivo - `\S+` - porque aquele nome vem
# sempre acompanhado do proprio prefixo "Test #N:" que ja o identifica
# sem ambiguidade).
_CLEAN_LIST_NAME_RE = re.compile(r"^[a-z][a-z0-9_]*$")

# CI-SPLIT-PER-OS A2 (docs/plano-ci-split-per-os.md secao 4.2):
# cabecalho de completude - o passo agregador do job (nunca uma
# fixture) escreve ESTA linha, uma vez, no fim do inventario. "STATUS"
# maiusculo por desenho: nunca colide com _CLEAN_LIST_NAME_RE (que
# exige minuscula) nem com um nome de fixture real (GODS_LAWS.md GL-21:
# todo identificador de codigo/teste e' snake_case, nunca MAIUSCULO).
_STATUS_LINE_RE = re.compile(r"^STATUS:\s*(completo|incompleto)(?:\s*\(pre-requisito=([^)]+)\))?\s*$")


# GODS_LAWS.md GL-40 corolario (achado nesta mesma auditoria, 05/09/2026,
# conserto de um SEGUNDO defeito medido no mesmo run 33995142570 - o
# apply_aliases() acima e este parser tem a MESMA forma de bug,
# perda silenciosa, em dois lugares diferentes): o job `parity`
# (ci.yml) CONCATENA a saida crua de varias legs `ctest -N` COM a
# lista ja limpa que o job `wayland-container` publica (P-0,
# parity-inv-linux-container) num SO arquivo (`cat inventarios/
# linux/*/parity_inventory.txt > uniao.txt`) antes de chamar este
# script - a uniao real MISTURA os dois formatos no MESMO arquivo, um
# ou mais blocos de ctest cru seguidos da lista limpa do container.
#
# A VERSAO ANTERIOR deste parser decidia o formato do ARQUIVO INTEIRO
# pela PRIMEIRA linha de conteudo - que numa uniao real e' SEMPRE um
# cabecalho de ctest (a lista limpa do container e' concatenada por
# ultimo). Uma vez em "modo ctest cru", a extracao virava uma lista
# branca que so aceitava "Test #N: nome" - a linha solta do container
# NUNCA bate esse padrao, e desaparecia em SILENCIO, mesmo fisicamente
# presente no arquivo (medido: `shell_smoke`/`window_smoke` estao na
# uniao real do run 33995142570 e o parser antigo nao os via).
#
# O CONSERTO decide por LINHA, nao pelo arquivo inteiro - as DUAS
# formas convivem no mesmo texto por desenho, entao a leitura tem que
# aceitar as duas ao mesmo tempo, nunca escolher uma. E cada forma
# reconhecida hoje e' NOMEADA explicitamente (cabecalho, "Test #N:
# nome", "Total Tests: N", "No tests were found!!!", ou um nome de
# lista limpa na convencao snake_case do projeto) - uma linha que nao
# bate com NENHUMA delas e' ENTRADA CORROMPIDA e reprova (fail(),
# GODS_LAWS.md GL-40 aplicado a leitura: a estrutura tem que reprovar o
# que nao sabe guardar, nunca descartar em silencio nem aceitar como
# se fosse um nome valido). LIMITACAO DECLARADA, ao trocar a lista
# branca generica de antes por esta enumeracao fechada: um formato de
# rodape que uma versao futura do CMake ainda nao escreveu hoje vai
# reprovar aqui como "corrompido" ate alguem nomea-lo explicitamente -
# um custo aceito de proposito (a alternativa, engolir qualquer coisa
# desconhecida, e' exatamente o defeito que este conserto existe para
# fechar).
def parse_inventory_text(text, disabled_collector=None):
    """`disabled_collector`, se dado (um `set`, mutado in place): recebe o
    nome de todo teste listado com o sufixo " (Disabled)" - NUNCA entram
    em `names` (um teste desligado nao prova comportamento, entao nao
    pode contar pra paridade por presenca calada), mas tambem nunca
    desaparecem sem que quem chamou tenha PEDIDO explicitamente pra
    guarda-los (LAYERS-GATE-GFSS-GFUI L-5, GODS_LAWS.md GL-40)."""
    content_lines = [ln.strip() for ln in text.splitlines()]
    content_lines = [ln for ln in content_lines if ln and not ln.startswith("#")]

    names = set()
    for line in content_lines:
        if _CTEST_PROJECT_HEADER_RE.match(line):
            continue
        if _STATUS_LINE_RE.match(line):
            continue
        m = _CTEST_LINE_RE.match(line)
        if m:
            names.add(m.group(1))
            continue
        m_disabled = _CTEST_DISABLED_LINE_RE.match(line)
        if m_disabled:
            if disabled_collector is not None:
                disabled_collector.add(m_disabled.group(1))
            continue
        if _CTEST_TOTAL_RE.match(line):
            continue
        if line == _CTEST_NO_TESTS_FOUND:
            continue
        if _CLEAN_LIST_NAME_RE.match(line):
            names.add(line)
            continue
        fail(
            f"linha de inventario nao reconhecida (nem cabecalho/rodape de ctest, nem "
            f"'Test #N: nome', nem 'Test #N: nome (Disabled)', nem nome de lista limpa "
            f"em snake_case): {line!r}"
        )
    return names


# CI-SPLIT-PER-OS A2: le a linha STATUS (ver _STATUS_LINE_RE acima) do
# MESMO texto bruto que parse_inventory_text() ja le - funcao PROPRIA,
# nunca misturada com aquela (GODS_LAWS.md GL-17: uma funcao, uma
# pergunta - "quais nomes existem" e "o inventario e' confiavel" sao
# perguntas diferentes). Retorna (status, pre_requisito) - status e'
# "completo"/"incompleto", ou None quando a linha nao existe (forma
# legada, linux/windows hoje: um unico `ctest -N`, sem passo que possa
# escapar sozinho atras de um irmao vermelho - nunca ganhou o cabecalho
# de completude, e ausencia da linha NAO e' erro).
def parse_inventory_status(text):
    for raw_line in text.splitlines():
        m = _STATUS_LINE_RE.match(raw_line.strip())
        if m:
            return m.groups()
    return None, None


_PROVA_PARCIAL_PREFIX = "PROVA-PARCIAL="
_BILATERAL_PREFIX = "bilateral="


def parse_exceptions_text(text, source_label="tests/parity_exceptions.txt"):
    exceptions = []
    for raw_line in text.splitlines():
        line = raw_line.strip()
        if not line or line.startswith("#"):
            continue
        parts = [p.strip() for p in line.split("|")]
        if len(parts) == 4:
            test_name, missing_on, gemeo, item = parts
            prova_parcial_gemeo = None
        elif len(parts) == 5:
            test_name, missing_on, gemeo, item, quinto = parts
            if not quinto.startswith(_PROVA_PARCIAL_PREFIX):
                fail(
                    f"{source_label}: quinto campo tem de comecar com "
                    f"{_PROVA_PARCIAL_PREFIX!r} (achou {quinto!r}): {line!r}"
                )
            prova_parcial_gemeo = quinto[len(_PROVA_PARCIAL_PREFIX):].strip()
            if not prova_parcial_gemeo:
                fail(
                    f"{source_label}: {_PROVA_PARCIAL_PREFIX!r} exige o nome do teste "
                    f"gemeo, nao vazio: {line!r}"
                )
        else:
            fail(
                f"{source_label}: linha malformada (esperava 4 ou 5 campos separados "
                f"por '|', achou {len(parts)}): {line!r}"
            )
        if missing_on not in _sistemas_validos():
            fail(
                f"{source_label}: sistema_onde_falta invalido {missing_on!r} para "
                f"{test_name!r} (esperado 'linux' ou 'windows')"
            )
        exceptions.append(
            {
                "test_name": test_name,
                "missing_on": missing_on,
                "gemeo": gemeo,
                "item": item,
                "prova_parcial_gemeo": prova_parcial_gemeo,
            }
        )
    return exceptions


def parse_aliases_text(text, source_label="tests/parity_aliases.txt"):
    aliases = []
    for raw_line in text.splitlines():
        line = raw_line.strip()
        if not line or line.startswith("#"):
            continue
        parts = [p.strip() for p in line.split("|")]
        if len(parts) == 2:
            linux_name, windows_name = parts
            bilateral_reason = None
        elif len(parts) == 3:
            linux_name, windows_name, terceiro = parts
            if not terceiro.startswith(_BILATERAL_PREFIX):
                fail(
                    f"{source_label}: terceiro campo tem de comecar com "
                    f"{_BILATERAL_PREFIX!r} (achou {terceiro!r}): {line!r}"
                )
            bilateral_reason = terceiro[len(_BILATERAL_PREFIX):].strip()
            if not bilateral_reason:
                fail(
                    f"{source_label}: {_BILATERAL_PREFIX!r} exige um motivo, nao vazio: "
                    f"{line!r}"
                )
        else:
            fail(
                f"{source_label}: linha malformada (esperava 2 ou 3 campos separados "
                f"por '|', achou {len(parts)}): {line!r}"
            )
        aliases.append(
            {
                "linux_name": linux_name,
                "windows_name": windows_name,
                "bilateral_reason": bilateral_reason,
            }
        )
    return aliases


# TODO.md e uma tabela markdown de 10 colunas, uma linha por item,
# sem pipe literal dentro de nenhuma celula (confirmado: zero pipe
# escapado no arquivo) - dividir por "|" e seguro. Cabecalho real:
# "| WSJF | ID | Onda | Grupo | Descricao Tecnica | Prioridade |
# Pre-requisito | Dificuldade | Status | Estado Auditado |" - ID e o
# indice 2, Status o indice 9, apos o split (indice 0 e o vazio antes
# do primeiro "|", indice 11 o vazio depois do ultimo).
_TODO_ROW_RE = re.compile(r"^\|.*\|$")


def parse_todo_status_text(text):
    status_by_item = {}
    for line in text.splitlines():
        line = line.rstrip("\n")
        if not _TODO_ROW_RE.match(line.strip()):
            continue
        parts = line.split("|")
        if len(parts) != 12:
            continue
        item_id = parts[2].strip()
        status_text = parts[9].strip()
        if not item_id or item_id in ("ID", "---") or set(item_id) <= {"-"}:
            continue
        status_by_item[item_id] = {
            "status_text": status_text,
            "concluded": status_text.startswith("✅"),
        }
    return status_by_item


# --- comparison logic ----------------------------------------------------


# Aplica os apelidos: um nome que so aparece de um lado NAO e uma
# lacuna se QUALQUER UM dos parceiros dele (nome sob o outro sistema)
# existir no INVENTARIO INTEIRO do outro lado - deliberadamente
# checado contra o inventario completo, nao contra o conjunto "so
# daquele lado", para nao depender de o parceiro tambem ser exclusivo
# (um apelido correto quase sempre aponta pra um nome exclusivo do
# outro lado, mas checar a inclusao geral e o que torna a logica
# robusta por construcao, em vez de robusta so nos casos ja
# pensados). Devolve (so_linux, so_windows), os dois conjuntos que
# sobram depois de descontar apelidos - candidatos reais a lacuna.
#
# QUALQUER UM, NUNCA "O ULTIMO ESCRITO" (achado do lider, 05/09/2026,
# medido ao vivo no run 33995142570 - selftest_alias_shared_windows_
# partner_control acima reproduz a forma exata): um nome de UM lado
# pode ter MAIS DE UM apelido legitimo do OUTRO lado (um mecanismo
# Windows cobrindo tres fixtures Linux diferentes, por exemplo -
# tests/parity_aliases.txt tem hoje tres linhas para win32_display_
# connect_test). {b: a for a, b in aliases} e' um dict chaveado pelo
# nome que se repete - so guarda UM parceiro por chave, e o ULTIMO
# apelido escrito na lista SOBRESCREVE OS ANTERIORES EM SILENCIO
# (GODS_LAWS.md GL-40: "a estrutura nao pode guardar tudo que foi
# escrito" e' erro, nao detalhe de implementacao). A estrutura certa
# e' um dict de CONJUNTOS (setdefault(...).add(...)) - nada e'
# descartado, cada apelido escrito sobrevive, e o candidato so vira
# lacuna quando NENHUM dos parceiros registrados aparece no
# inventario do outro lado.
def apply_aliases(linux_only, windows_only, linux_inventory, windows_inventory, aliases):
    linux_to_win = {}
    win_to_linux = {}
    for alias in aliases:
        linux_name = alias["linux_name"]
        windows_name = alias["windows_name"]
        linux_to_win.setdefault(linux_name, set()).add(windows_name)
        win_to_linux.setdefault(windows_name, set()).add(linux_name)

    remaining_linux_only = set()
    for name in linux_only:
        partners = linux_to_win.get(name, ())
        if any(partner in windows_inventory for partner in partners):
            # pelo menos um parceiro existe de fato no lado Windows -
            # par confirmado sob outro nome, nao e lacuna.
            continue
        remaining_linux_only.add(name)

    remaining_windows_only = set()
    for name in windows_only:
        partners = win_to_linux.get(name, ())
        if any(partner in linux_inventory for partner in partners):
            continue
        remaining_windows_only.add(name)

    return remaining_linux_only, remaining_windows_only


# PARITY-ALIAS-HYGIENE (a), TODO.md W7-C, GODS_LAWS.md L-17/GL-40:
# um apelido MORTO e uma linha cuja dupla de nomes nao aparece em
# NENHUM inventario (nem Linux, nem Windows) - o teste que ele
# apontava foi renomeado ou apagado, e ninguem limpou tests/
# parity_aliases.txt. apply_aliases() acima nunca pega isto porque so
# olha para os nomes que JA sao candidatos a lacuna (linux_only/
# windows_only); um apelido morto nunca chega la, porque nenhum dos
# dois lados dele esta em inventario nenhum para comecar - por isso a
# checagem precisa iterar a TABELA DE APELIDOS diretamente, nao os
# conjuntos de lacuna.
#
# PARITY-ALIAS-HYGIENE (b), D8: um apelido BILATERAL e uma linha cujo
# nome do lado "exclusivo" TAMBEM roda no outro sistema (o parceiro
# nao e exclusivo de lado nenhum - ex.: dep_zero_binary_test roda
# incondicional, nos dois sistemas, mas o par declara windows como se
# fosse so dele). Nao esconde cobertura (o outro lado tem MAIS, nunca
# menos), mas fere a semantica que o cabecalho do arquivo declara -
# por isso reprova SALVO quando a linha traz o terceiro campo
# "bilateral=<motivo>" (D8: "reprovar salvo declaracao", nunca so
# avisar - a licao do ESLint #18665).
#
# PARITY-ALIAS-HYGIENE, sub-fatia P-2, achado IMPORTANTE do revisor
# independente (23/09/2026, /var/tmp/glintfx-plan/revisao-parity-
# alias-hygiene.md secao 4): a metade que faltava do proprio par (b) -
# uma linha com "bilateral=<motivo>" cujo par NAO e de fato bilateral
# (cada nome so existe do seu proprio lado) passava em silencio, sem
# entrar em nenhuma das tres listas acima, porque o `continue` do
# `not is_bilateral` disparava ANTES de olhar `bilateral_reason`. E a
# MESMA familia de defeito que esta fatia inteira existe para banir -
# "prosa nunca conferida por maquina" - so que na direcao oposta (falta
# de declaracao e punida; declaracao superflua/falsa nao era). Reprova
# sempre, sem excecao possivel: uma declaracao bilateral so e' honesta
# quando o fato que ela descreve e' verdadeiro.
#
# PARITY-ALIAS-HYGIENE, sub-fatia P-2, achado COSMETICO do revisor
# (mesma secao): um apelido MEIO-MORTO - um lado inteiro ausente de
# QUALQUER inventario, enquanto o outro lado existe de verdade (so do
# seu proprio lado, nunca bilateral) - nao e "morto" (exige os DOIS
# lados ausentes) nem "bilateral" (exige os dois lados presentes em
# ALGUM inventario para is_bilateral fazer sentido), entao escapava
# tambem do `continue`, silencioso, e so era pego mais tarde pela
# analise de lacuna generica no fim de run_comparison() - com uma
# mensagem que aponta para o nome orfao, nunca para a LINHA de apelido
# podre que o citou. Categoria propria, mensagem que nomeia qual lado
# sumiu - diagnostico melhor, nao lacuna nova (a analise generica
# continua reprovando o mesmo nome do jeito de sempre).
#
# SUPRESSAO POR IRMAO VIVO (achado do PROPRIO implementador, medido
# rodando --selftest contra este conserto antes de commitar): um nome
# de UM lado pode legitimamente ter VARIOS apelidos apontando pro
# MESMO parceiro do outro lado (tests/parity_aliases.txt tem hoje tres
# apelidos Linux para win32_display_connect_test - achado do lider,
# 05/09/2026, run 33995142570, ver apply_aliases() acima e o controle
# selftest_alias_shared_windows_partner_control). Sem a supressao
# abaixo, esta checagem quebrava EXATAMENTE aquele controle: a linha
# shell_smoke|win32_display_connect_test (shell_smoke e' fixture do
# container, so' publicado por um artefato separado - P-0 - nunca por
# `ctest -N`) passava a reprovar como "meio-morta" mesmo com DOIS
# irmaos (display_connect_failure_test, shell_requirements_test)
# provando que o parceiro Windows continua vivo. A linha so' conta
# como meio-morta de verdade quando NENHUM irmao do mesmo grupo (outro
# apelido apontando pro MESMO parceiro presente) tambem esta' vivo -
# um apelido redundante/nao confirmado nesta chamada nao e' o mesmo
# que um apelido comprovadamente podre.
# PARITY-ALIAS-HYGIENE, sub-fatia P-3 (23/09/2026, GODS_LAWS.md GL-17,
# achado bloqueante da revisao independente de P-2,
# /var/tmp/glintfx-plan/revisao-parity-p2.md secao 3): compute_alias_
# hygiene() cresceu de 31 para 74 linhas fisicas em P-2, estourando o
# teto duro de 40 (CONTRACT.md SS6.2). A checagem de "irmao vivo"
# estava DUPLICADA linha a linha entre o ramo linux_absent e o ramo
# windows_absent - so o dicionario e o inventario trocados - e o
# classificador por-apelido (dead/half_dead/bilateral) fazia o
# trabalho de tres perguntas ("e morto? e meio-morto, de que lado? e
# bilateral, declarado ou nao?") dentro de um laco so. Extraidos os
# tres atomos que a propria revisao nomeou: _build_alias_sibling_maps
# (o agrupamento, sem mudanca de logica), _has_live_sibling (a
# checagem repetida) e _classify_alias (a decisao por apelido,
# devolvendo so' a categoria e o lado - nunca decide O QUE FAZER com
# ela, so' fabricas menores). compute_alias_hygiene() vira so' o laco
# que despacha a categoria pro balde certo.
# PARITY-ALIAS-HYGIENE, sub-fatia P-3, 2a verificacao GL-12 do
# orquestrador (23/09/2026, GODS_LAWS.md GL-17, achado bloqueante da
# revisao independente: `_classify_alias` nascia com 6 parametros -
# `alias, combined_inventory, linux_inventory, windows_inventory,
# linux_to_win, win_to_linux` - estourando o teto duro de 4. Os quatro
# ultimos SEMPRE viajam juntos, nos quatro pontos onde a funcao e'
# chamada - por isso viram um unico parametro estruturado, nunca
# quatro soltos. `frozen=True` porque o contexto nao muda depois de
# montado (o mesmo espirito de imutabilidade que o dict de CONJUNTOS
# ja seguia).
@dataclass(frozen=True)
class AliasSiblingContext:
    combined_inventory: frozenset
    linux_inventory: frozenset
    windows_inventory: frozenset
    linux_to_win: dict
    win_to_linux: dict


def _build_alias_sibling_maps(aliases):
    # Dict de CONJUNTOS, nunca dict simples (GODS_LAWS.md GL-40/achado
    # do lider 05/09/2026, ver o comentario de apply_aliases() acima -
    # o mesmo motivo vale aqui: mais de um apelido pode apontar pro
    # mesmo parceiro, e nenhum pode ser sobrescrito em silencio).
    linux_to_win = {}
    win_to_linux = {}
    for alias in aliases:
        linux_to_win.setdefault(alias["linux_name"], set()).add(alias["windows_name"])
        win_to_linux.setdefault(alias["windows_name"], set()).add(alias["linux_name"])
    return linux_to_win, win_to_linux


def _build_alias_sibling_context(aliases, linux_inventory, windows_inventory):
    linux_to_win, win_to_linux = _build_alias_sibling_maps(aliases)
    return AliasSiblingContext(
        combined_inventory=linux_inventory | windows_inventory,
        linux_inventory=linux_inventory,
        windows_inventory=windows_inventory,
        linux_to_win=linux_to_win,
        win_to_linux=win_to_linux,
    )


# A checagem que estava duplicada entre os dois ramos de _classify_
# alias: um candidato so' tem "irmao vivo" quando ALGUM nome do grupo
# de apelidos que aponta pro MESMO parceiro aparece DE FATO no
# inventario do lado certo (nunca no inventario do lado errado, nem so
# "o grupo nao esta vazio" - os controles C1b-siblings-*/C1b-lado-
# errado-* abaixo provam as duas distincoes por mutacao).
def _has_live_sibling(partner_name, sibling_groups, live_inventory):
    return any(name in live_inventory for name in sibling_groups.get(partner_name, ()))


# Classifica UM apelido, devolvendo (categoria, lado) - lado so' e
# usado por half_dead/half_dead_suppressed, None nos demais casos, e
# categoria None significa "apelido normal, nada a reportar" (a
# checagem de is_bilateral pode nao achar problema nenhum: par nao-
# bilateral sem declaracao e o caso comum, coberto em outro lugar por
# apply_aliases()/run_comparison(), nao aqui). So' 2 parametros -
# `alias` (o que varia por chamada) e `context` (o que viaja junto,
# imutavel, ver AliasSiblingContext acima).
def _classify_alias(alias, context):
    linux_name = alias["linux_name"]
    windows_name = alias["windows_name"]
    linux_absent = linux_name not in context.combined_inventory
    windows_absent = windows_name not in context.combined_inventory

    if linux_absent and windows_absent:
        return "dead", None
    if linux_absent:
        suppressed = _has_live_sibling(windows_name, context.win_to_linux, context.linux_inventory)
        return ("half_dead_suppressed" if suppressed else "half_dead"), "linux"
    if windows_absent:
        suppressed = _has_live_sibling(linux_name, context.linux_to_win, context.windows_inventory)
        return ("half_dead_suppressed" if suppressed else "half_dead"), "windows"

    is_bilateral = linux_name in context.windows_inventory or windows_name in context.linux_inventory
    if not is_bilateral:
        # P-2, achado IMPORTANTE: declaracao bilateral cujo fato
        # descrito nao e' verdade - nao pode passar calada so porque o
        # par nao e' candidato a lacuna hoje.
        return ("bilateral_false" if alias["bilateral_reason"] else None), None
    return ("bilateral_declared" if alias["bilateral_reason"] else "bilateral_undeclared"), None


def compute_alias_hygiene(aliases, linux_inventory, windows_inventory):
    context = _build_alias_sibling_context(aliases, linux_inventory, windows_inventory)

    dead, half_dead, half_dead_suppressed = [], [], []
    bilateral_declared, bilateral_undeclared, bilateral_false = [], [], []
    # GODS_LAWS.md GL-40 (achado P-2, "metade provada vira provado"):
    # supressao por irmao vivo fica contada e visivel, nunca calada.
    buckets = {
        "dead": dead,
        "bilateral_declared": bilateral_declared,
        "bilateral_undeclared": bilateral_undeclared,
        "bilateral_false": bilateral_false,
    }

    for alias in aliases:
        category, side = _classify_alias(alias, context)
        if category is None:
            continue
        if category == "half_dead":
            half_dead.append((alias, side))
        elif category == "half_dead_suppressed":
            half_dead_suppressed.append((alias, side))
        else:
            buckets[category].append(alias)

    return (
        dead,
        bilateral_declared,
        bilateral_undeclared,
        bilateral_false,
        half_dead,
        half_dead_suppressed,
    )


# PARITY-ALIAS-HYGIENE (c), D9 - gemeo direto do apelido morto acima
# aplicado a tests/parity_exceptions.txt (GODS_LAWS.md L-17: o mesmo
# defeito, o mesmo remedio, no outro lado da tabela). Uma excecao e
# MORTA de duas formas: (1) o teste que ela cita nao existe em
# inventario nenhum (renomeado/apagado, orfa); (2) o teste que ela
# cita ja existe TAMBEM do lado declarado "onde falta" - a lacuna
# fechou e ninguem apagou a linha (a mesma regra "concluido sem par"
# que validate_exceptions ja aplica via TODO.md, aqui aplicada
# diretamente contra o inventario real, que e mais forte: pega mesmo
# quando ninguem lembrou de marcar o item como Concluido).
#
# PARITY-LOCAL-WIN-INVENTORY (achado do lider/main, run 36089901011,
# HEAD d47f358): `missing_on` de slug de distro (fedora/ubuntu/arch/
# cachyos) e' FORA do escopo desta funcao. --compare so' conhece as
# duas familias, "linux" (a UNIAO inteira) e "windows"; ele nao sabe
# distinguir uma distro da outra. Antes deste conserto, qualquer
# missing_on que nao fosse "windows" caia no `else linux_inventory` -
# ou seja, uma excecao 'x|arch|...' era julgada contra a UNIAO Linux
# inteira, e como x quase sempre existe em ALGUMA outra distro (e' por
# isso que a excecao existe), ela era declarada morta por um modo que
# nunca deveria opinar sobre distro nenhuma - MEDIDO: 75 exceções por
# slug reprovaram assim no run citado. O julgamento por distro e' do
# --per-system (D-A11, _format_per_system_exception_death_errors, que
# ja aplica a morte por PAR, nunca por familia inteira).
def _exceptions_out_of_compare_scope(exceptions):
    return [exc for exc in exceptions if exc["missing_on"] not in _compare_families()]


def compute_exception_hygiene(exceptions, linux_inventory, windows_inventory):
    combined_inventory = linux_inventory | windows_inventory
    dead = []
    for exc in exceptions:
        if exc["missing_on"] not in _compare_families():
            continue
        test_name = exc["test_name"]
        missing_side_inventory = (
            windows_inventory if exc["missing_on"] == "windows" else linux_inventory
        )
        if test_name not in combined_inventory:
            dead.append(exc)
            continue
        if test_name in missing_side_inventory:
            dead.append(exc)
    return dead


# PARITY-ALIAS-HYGIENE (d), D10: a forma PROVA-PARCIAL so e honesta
# quando o gemeo que ela cita EXISTE de verdade, como ctest
# registrado, no inventario do sistema declarado em missing_on - a
# mesma disciplina que compute_alias_hygiene/compute_exception_
# hygiene aplicam: nunca aceitar de leitura humana o que da para
# conferir por maquina (GODS_LAWS.md GL-40). Sem essa conferencia, a
# forma PROVA-PARCIAL seria so um jeito novo de calar o portao com
# prosa nunca verificada - exatamente o defeito que tests/
# parity_exceptions.txt:317 (gpu_kind_report_smoke) tem hoje, citando
# um ARQUIVO-FONTE (wgl_context_adapter.cpp), nunca um nome de ctest -
# essa linha continua como excecao comum ate ganhar um gemeo de
# verdade (D10: "se nao existir, a linha e uma ausencia e fica como
# esta").
def validate_prova_parcial(exceptions, linux_inventory, windows_inventory):
    errors = []
    for exc in exceptions:
        gemeo_nome = exc.get("prova_parcial_gemeo")
        if gemeo_nome is None:
            continue
        target_inventory = windows_inventory if exc["missing_on"] == "windows" else linux_inventory
        if gemeo_nome not in target_inventory:
            errors.append(
                f"{exc['test_name']}: excecao marca PROVA-PARCIAL com gemeo {gemeo_nome!r}, "
                f"mas esse nome nao existe no inventario {exc['missing_on']} (gemeo nao "
                "conferido por maquina - GODS_LAWS.md GL-40)"
            )
    return errors


# A regra que da nome ao portao: uma excecao cujo item aponta para
# uma linha CONCLUIDA em TODO.md e invalida, e reprova - mesmo que
# nenhuma lacuna real esteja usando ela agora. SEM-PENDENCIA e o
# unico item que escapa da checagem contra TODO.md (e so quando
# gemeo == "nenhum" - GODS_LAWS.md L-32 corolario: sentinela e para
# ausencia permanente por desenho, nao para lacuna real disfarcada).
def validate_exceptions(exceptions, todo_status):
    errors = []
    for exc in exceptions:
        item = exc["item"]
        if item == SEM_PENDENCIA:
            if exc["gemeo"] != "nenhum":
                errors.append(
                    f"{exc['test_name']}: excecao com item=SEM-PENDENCIA exige gemeo=nenhum "
                    f"(ausencia permanente nao tem par a documentar) - veio gemeo={exc['gemeo']!r}"
                )
            continue
        entry = todo_status.get(item)
        if entry is None:
            errors.append(
                f"{exc['test_name']}: excecao cita item {item!r}, que nao existe em TODO.md"
            )
            continue
        if entry["concluded"]:
            errors.append(
                f"{exc['test_name']}: excecao aponta para o item {item!r}, marcado como "
                f"CONCLUIDO ({entry['status_text']}) em TODO.md - regra 'concluido sem par' "
                "(GODS_LAWS.md GL-04/TODO.md PARITY-GATE): apague esta linha de "
                "tests/parity_exceptions.txt, o par que ela promete ja deveria existir"
            )
    return errors


# PARITY-ALIAS-HYGIENE, sub-fatia P-3 (23/09/2026, GODS_LAWS.md GL-17,
# achado de seguimento SS4.3 da revisao de P-2): run_comparison() ja
# violava o teto de 40 linhas ANTES de P-2 (73 linhas em 5d0c173) e
# P-2 agravou (+15, os dois lacos novos de half-dead/bilateral-falso).
# Cada bloco "calcula uma categoria, formata as mensagens dela" vira
# uma funcao nomeada - a mesma receita de extracao usada em
# compute_alias_hygiene() acima. run_comparison() fica so' a ORDEM em
# que as checagens rodam, nunca a formatacao delas.
def _empty_inventory_errors(linux_inventory, windows_inventory):
    errors = []
    if not linux_inventory:
        errors.append(
            "varredura vazia: o inventario Linux tem 0 testes - GODS_LAWS.md GL-40, "
            "isto e sinal de coleta quebrada, nunca de paridade"
        )
    if not windows_inventory:
        errors.append(
            "varredura vazia: o inventario Windows tem 0 testes - GODS_LAWS.md GL-40, "
            "isto e sinal de coleta quebrada, nunca de paridade"
        )
    return errors


def _format_alias_hygiene_errors(aliases, linux_inventory, windows_inventory):
    (
        alias_dead,
        _alias_bilateral_declared,
        alias_bilateral_undeclared,
        alias_bilateral_false,
        alias_half_dead,
        _alias_half_dead_suppressed,
    ) = compute_alias_hygiene(aliases, linux_inventory, windows_inventory)

    errors = []
    for alias in alias_dead:
        errors.append(
            f"apelido morto: {alias['linux_name']}|{alias['windows_name']} nao aparece em "
            "inventario nenhum (nem Linux, nem Windows) - tests/parity_aliases.txt"
        )
    for alias in alias_bilateral_undeclared:
        errors.append(
            f"apelido bilateral sem declaracao: {alias['linux_name']}|{alias['windows_name']} "
            "roda nos dois sistemas, precisa do terceiro campo 'bilateral=<motivo>' em "
            "tests/parity_aliases.txt"
        )
    for alias in alias_bilateral_false:
        errors.append(
            f"declaracao bilateral falsa: {alias['linux_name']}|{alias['windows_name']} traz "
            f"'bilateral={alias['bilateral_reason']}' em tests/parity_aliases.txt, mas o par "
            "NAO roda nos dois sistemas de verdade (nenhum dos dois nomes aparece no "
            "inventario do outro lado) - uma declaracao bilateral so e honesta quando o "
            "fato que ela descreve e verdadeiro (PARITY-ALIAS-HYGIENE P-2, GODS_LAWS.md GL-40)"
        )
    for alias, missing_side in alias_half_dead:
        errors.append(
            f"apelido meio-morto: {alias['linux_name']}|{alias['windows_name']} tem o lado "
            f"{missing_side} ausente de inventario nenhum (nem Linux, nem Windows) - "
            "tests/parity_aliases.txt aponta para um nome que foi renomeado ou apagado "
            "de um dos lados (PARITY-ALIAS-HYGIENE P-2)"
        )
    return errors


def _format_exception_hygiene_errors(exceptions, linux_inventory, windows_inventory):
    exception_dead = compute_exception_hygiene(exceptions, linux_inventory, windows_inventory)
    return [
        f"excecao morta: {exc['test_name']} (missing_on={exc['missing_on']}) em "
        "tests/parity_exceptions.txt nao aparece em inventario nenhum, ou ja existe "
        "tambem do lado declarado como faltante - apague a linha"
        for exc in exception_dead
    ]


def _format_gap_errors(linux_only, windows_only, exception_index):
    errors = []
    for name in sorted(linux_only):
        if (name, "windows") not in exception_index:
            errors.append(
                f"{name}: existe no inventario Linux e falta no Windows, sem excecao "
                "registrada em tests/parity_exceptions.txt"
            )
    for name in sorted(windows_only):
        if (name, "linux") not in exception_index:
            errors.append(
                f"{name}: existe no inventario Windows e falta no Linux, sem excecao "
                "registrada em tests/parity_exceptions.txt"
            )
    return errors


# O veredicto inteiro, como uma lista de erros - lista vazia significa
# que o portao passa. Reune os controles que --selftest exige provar
# em vermelho: piso de varredura vazia (GODS_LAWS.md GL-40), excecao
# invalida (validate_exceptions acima), lacuna sem excecao
# registrada, e a higiene das duas tabelas acrescentada por PARITY-
# ALIAS-HYGIENE (apelido morto, apelido bilateral sem declaracao,
# excecao morta, PROVA-PARCIAL com gemeo nao conferido).
def run_comparison(linux_inventory, windows_inventory, exceptions, aliases, todo_status):
    errors = _empty_inventory_errors(linux_inventory, windows_inventory)
    if not linux_inventory or not windows_inventory:
        # Sem os dois lados a comparacao de nomes nao tem sentido -
        # devolve so o(s) erro(s) de varredura vazia, nao um "todo
        # mundo falta do outro lado" espurio.
        return errors

    linux_only = linux_inventory - windows_inventory
    windows_only = windows_inventory - linux_inventory
    linux_only, windows_only = apply_aliases(
        linux_only, windows_only, linux_inventory, windows_inventory, aliases
    )

    errors.extend(validate_exceptions(exceptions, todo_status))
    errors.extend(_format_alias_hygiene_errors(aliases, linux_inventory, windows_inventory))
    errors.extend(_format_exception_hygiene_errors(exceptions, linux_inventory, windows_inventory))
    errors.extend(validate_prova_parcial(exceptions, linux_inventory, windows_inventory))

    exception_index = {(exc["test_name"], exc["missing_on"]) for exc in exceptions}
    errors.extend(_format_gap_errors(linux_only, windows_only, exception_index))

    return errors


# --- real mode -------------------------------------------------------


def _read_file(path):
    try:
        with open(path, "r", encoding="utf-8") as handle:
            return handle.read()
    except OSError as exc:
        fail(f"arquivo nao encontrado: {path} ({exc})")


# PARITY-ALIAS-HYGIENE P-3 (23/09/2026, GODS_LAWS.md GL-17, achado da
# verificacao GL-12 do orquestrador): real_main() estava em 49 linhas
# fisicas em `5d0c173` e `07499e3` (fundacao/P-2 - nao violava) e
# chegou a 57 nesta fatia - dividido por responsabilidade, o mesmo
# criterio que a revisao original usou pra `compute_alias_hygiene()`:
# ler os argumentos, carregar os cinco arquivos de entrada, imprimir
# as contagens (o piso GL-40), e decidir o codigo de saida. Cada parte
# nomeada, real_main() fica so' a ORDEM em que elas rodam.
#
# 2a verificacao GL-12 (achado bloqueante da revisao independente):
# `_print_real_main_counts` nascia com 5 parametros soltos - os
# mesmos cinco que `_load_real_main_inputs` ja devolve juntos.
# Agrupados numa unica estrutura nomeada, o mesmo remedio de
# AliasSiblingContext acima.
@dataclass(frozen=True)
class RealMainInputs:
    linux_inventory: frozenset
    windows_inventory: frozenset
    linux_disabled: frozenset
    windows_disabled: frozenset
    exceptions: list
    aliases: list
    todo_status: dict


def _parse_real_main_args(args):
    if len(args) != 5:
        fail(
            "usage: check_test_parity.py --compare <inv-linux> <inv-windows> "
            "<exceptions.txt> <aliases.txt> <TODO.md>"
        )
    return args


def _load_real_main_inputs(args):
    linux_inv_path, windows_inv_path, exceptions_path, aliases_path, todo_path = args
    linux_disabled = set()
    windows_disabled = set()
    linux_inventory = parse_inventory_text(_read_file(linux_inv_path), linux_disabled)
    windows_inventory = parse_inventory_text(_read_file(windows_inv_path), windows_disabled)
    return RealMainInputs(
        linux_inventory=linux_inventory,
        windows_inventory=windows_inventory,
        linux_disabled=frozenset(linux_disabled),
        windows_disabled=frozenset(windows_disabled),
        exceptions=parse_exceptions_text(_read_file(exceptions_path)),
        aliases=parse_aliases_text(_read_file(aliases_path)),
        todo_status=parse_todo_status_text(_read_file(todo_path)),
    )


# PARITY-ALIAS-HYGIENE (TODO.md W7-C, GODS_LAWS.md GL-40): as tres
# linhas abaixo imprimem SEMPRE, ganhe ou perca o portao - o piso de
# varredura exige a contagem, nao so o veredicto. Calculadas aqui (nao
# dentro de run_comparison) porque valem mesmo quando um inventario
# vem vazio: nesse caso todo apelido/excecao aparece "morto" por
# definicao (nao ha nada em inventario nenhum para bater), o que e'
# verdade honesta, nao um segundo erro de varredura vazia disfarcado -
# a lista de erros que decide REPROVADO continua vindo so de
# run_comparison().
def _print_real_main_counts(inputs):
    print(
        f"{SCRIPT_NAME}: inventario Linux={len(inputs.linux_inventory)} teste(s), "
        f"Windows={len(inputs.windows_inventory)} teste(s), "
        f"{len(inputs.exceptions)} excecao(oes), {len(inputs.aliases)} apelido(s), "
        f"{len(inputs.todo_status)} item(ns) lido(s) de TODO.md"
    )
    # LAYERS-GATE-GFSS-GFUI L-5 (GODS_LAWS.md GL-40): piso de varredura
    # impresso SEMPRE, ganhe ou perca o portao, mesmo com as duas
    # contagens em zero - um teste "(Disabled)" nunca conta pra
    # paridade (nao prova comportamento), mas tambem nunca some calado.
    print(
        f"{SCRIPT_NAME}: desligados (Disabled) Linux={len(inputs.linux_disabled)} teste(s) "
        f"{sorted(inputs.linux_disabled)}, Windows={len(inputs.windows_disabled)} teste(s) "
        f"{sorted(inputs.windows_disabled)}"
    )
    (
        alias_dead,
        alias_bilateral_declared,
        alias_bilateral_undeclared,
        alias_bilateral_false,
        alias_half_dead,
        alias_half_dead_suppressed,
    ) = compute_alias_hygiene(inputs.aliases, inputs.linux_inventory, inputs.windows_inventory)
    print(
        f"{SCRIPT_NAME}: {len(inputs.aliases)} apelido(s), {len(alias_dead)} morto(s), "
        f"{len(alias_bilateral_declared)} bilateral(is) declarado(s), "
        f"{len(alias_bilateral_undeclared)} bilateral(is) sem declaracao, "
        f"{len(alias_bilateral_false)} bilateral(is) falso(s), "
        f"{len(alias_half_dead)} meio-morto(s), "
        f"{len(alias_half_dead_suppressed)} meio-morto(s) suprimido(s) por irmao vivo"
    )
    exception_dead = compute_exception_hygiene(inputs.exceptions, inputs.linux_inventory, inputs.windows_inventory)
    exceptions_fora_de_escopo = _exceptions_out_of_compare_scope(inputs.exceptions)
    print(
        f"{SCRIPT_NAME}: {len(inputs.exceptions)} excecao(oes), {len(exception_dead)} morta(s), "
        f"{len(exceptions_fora_de_escopo)} fora do escopo de --compare (slug de distro, "
        "julgadas so' por --per-system)"
    )


def _exit_with_verdict(errors, success_message="paridade OK - nenhuma lacuna sem excecao registrada"):
    if errors:
        print(f"{SCRIPT_NAME}: REPROVADO ({len(errors)} problema(s)):", file=sys.stderr)
        for error in errors:
            print(f"  - {error}", file=sys.stderr)
        sys.exit(1)
    print(f"{SCRIPT_NAME}: {success_message}")


def real_main(args):
    args = _parse_real_main_args(args)
    inputs = _load_real_main_inputs(args)
    _print_real_main_counts(inputs)
    errors = run_comparison(
        inputs.linux_inventory, inputs.windows_inventory, inputs.exceptions, inputs.aliases, inputs.todo_status
    )
    _exit_with_verdict(errors)


# --- textual mode (PARITY-LOCAL-MIRROR, TODO.md W7-C, GODS_LAWS.md ------
# GL-04/L-17/GL-40) ----------------------------------------------------------
#
# --compare (real_main acima) so roda contra o servidor: precisa do
# inventario `ctest -N` REAL dos dois sistemas, que so existe dentro de
# um run de CI. Duas vezes em dois dias (N2, N3 - TODO.md,
# docs/plano-w7c-adendo-revalidacao.md SS3.I) a regra "excecao aponta
# para item concluido reprova" (validate_exceptions() acima) so mordeu
# la, nunca nesta maquina, porque nada localmente chama essa funcao
# contra dado real - so' o --selftest, com fixture sintetica.
#
# --textual fecha a METADE que nao depende de inventario nenhum: a
# FORMA de cada linha de tests/parity_exceptions.txt e tests/
# parity_aliases.txt (parse_exceptions_text/parse_aliases_text ja
# reprovam malformado via fail(), reusadas aqui sem copiar - GODS_LAWS.md
# GL-17), e o item de cada excecao contra o Status de TODO.md
# (validate_exceptions(), a MESMA funcao que --compare chama, nunca uma
# copia). O que fica de fora, declarado (GODS_LAWS.md GL-40: um portao
# vendido como mais forte do que e' vira falso conforto): lacuna de
# INVENTARIO (teste que existe de um lado e falta do outro sem excecao)
# so' o servidor prova, porque o inventario do sistema que falta nesta
# maquina nao existe aqui - tentar prever lendo o CMakeLists ja foi
# medido enganoso ("ctest -N mede so metade").
@dataclass(frozen=True)
class TextualMainInputs:
    exceptions: list
    aliases: list
    todo_status: dict


def _parse_textual_main_args(args):
    if len(args) != 3:
        fail(
            "usage: check_test_parity.py --textual <exceptions.txt> <aliases.txt> <TODO.md>"
        )
    return args


def _load_textual_main_inputs(args):
    exceptions_path, aliases_path, todo_path = args
    return TextualMainInputs(
        exceptions=parse_exceptions_text(_read_file(exceptions_path)),
        aliases=parse_aliases_text(_read_file(aliases_path)),
        todo_status=parse_todo_status_text(_read_file(todo_path)),
    )


# GODS_LAWS.md GL-40: piso impresso SEMPRE, mesmo com tudo zerado - as
# contagens de excecoes e apelidos podem legitimamente ser zero (um
# projeto sem nenhuma lacuna aceita hoje), entao nao entram no piso de
# reprovacao abaixo; so a contagem de itens de TODO.md entra (ver
# _textual_empty_scan_errors).
def _print_textual_main_counts(inputs):
    print(
        f"{SCRIPT_NAME} --textual: {len(inputs.exceptions)} excecao(oes), "
        f"{len(inputs.aliases)} apelido(s), {len(inputs.todo_status)} item(ns) lido(s) de TODO.md"
    )


# TODO.md tem, hoje e em toda execucao real deste portao, centenas de
# linhas de item - ler zero e sinal de coleta quebrada (caminho errado,
# arquivo truncado, formato de tabela mudou sob o pe), nunca "tabela
# genuinamente vazia" (GODS_LAWS.md GL-40, o mesmo piso que
# _empty_inventory_errors aplica ao inventario do lado --compare).
def _textual_empty_scan_errors(inputs):
    if not inputs.todo_status:
        return [
            "varredura vazia: TODO.md nao tem item de tabela nenhum reconhecido - "
            "GODS_LAWS.md GL-40, isto e sinal de leitura quebrada, nunca de tabela vazia"
        ]
    return []


def textual_main(args):
    args = _parse_textual_main_args(args)
    inputs = _load_textual_main_inputs(args)
    _print_textual_main_counts(inputs)
    errors = _textual_empty_scan_errors(inputs)
    errors.extend(validate_exceptions(inputs.exceptions, inputs.todo_status))
    _exit_with_verdict(
        errors,
        "modo --textual OK - nenhuma excecao aponta para item concluido, nenhuma linha "
        "malformada (lacuna de INVENTARIO nao conferida aqui, so no servidor)",
    )


# --- per-system mode (CI-SPLIT-PER-OS A1, docs/plano-ci-split-per-os.md ---
# secao 4.3, C2/C3) -------------------------------------------------------
#
# O DEFEITO QUE ESTA FATIA CONSERTA: --compare (real_main() acima) une
# TODAS as pernas Linux (Fedora/Ubuntu/Arch/CachyOS x compartilhado/
# estatico) num so conjunto antes de comparar contra a uniao Windows -
# ele compara SISTEMAS OPERACIONAIS como um todo (Linux x Windows),
# nunca DISTRO CONTRA DISTRO. Uma lacuna exclusiva de uma UNICA distro
# (um teste que roda em Fedora/Ubuntu/Arch mas falta so' no CachyOS)
# fica invisivel: o nome "existe do lado Linux" porque as outras tres
# distros o registraram, entao a uniao nunca nota a distro que faltou.
# --per-system fecha esse buraco: a UNIAO DE REFERENCIA passa a ser a
# uniao de TODOS os sistemas (as quatro distros MAIS Windows, nunca so'
# dois lados), e CADA sistema e' comparado contra ela por conta propria
# - uma lacuna exclusiva do CachyOS reprova citando "cachyos", nao
# "Linux" generico.
#
# LIMITACAO DECLARADA DESTA FATIA (GODS_LAWS.md GL-40: portao vendido
# como mais forte do que e' vira falso conforto): --per-system NAO
# aplica tests/parity_aliases.txt (apelido cross-sistema) nem a higiene
# de apelido/excecao "morta" que --compare ja aplica - as duas foram
# desenhadas para o par Linux/Windows (um nome por LADO, nao por
# distro) e generaliza-las para N sistemas e' desenho que esta fatia
# (A1) nao recebeu especificacao para fazer; --per-system so' aplica a
# regra de morte de excecao contra item concluido (validate_exceptions(),
# a MESMA funcao que --compare ja usa) e a comparacao de presenca por
# sistema. Se um teste precisar de nome diferente por sistema um dia,
# essa extensao volta ao planejamento antes de ser escrita aqui.
@dataclass(frozen=True)
class PerSystemInputs:
    system_inventories: dict  # {slug: frozenset(nomes)}
    system_status: dict  # {slug: (status, pre_requisito)} - CI-SPLIT-PER-OS A2
    exceptions: list
    aliases: list
    todo_status: dict
    esperados: frozenset | None = None  # sistemas que esta rodada tem de entregar (camadas, GL-04); None = todos


def _parse_per_system_args(args):
    if len(args) < 3:
        fail(
            "usage: check_test_parity.py --per-system <exceptions.txt> <TODO.md> "
            "<slug>=<inventario> [<slug>=<inventario> ...] [--aliases <arquivo>] [--camada 1|2]"
        )
    exceptions_path, todo_path = args[0], args[1]
    aliases_path = None
    system_paths = {}
    resto = list(args[2:])
    if "--aliases" in resto:
        idx = resto.index("--aliases")
        if idx + 1 >= len(resto):
            fail("--per-system: --aliases exige um caminho de arquivo")
        aliases_path = resto[idx + 1]
        del resto[idx:idx + 2]
    camada = "2"
    if "--camada" in resto:
        idx = resto.index("--camada")
        camada = resto[idx + 1] if idx + 1 < len(resto) else ""
        if camada not in ("1", "2"):
            fail(f"--per-system: --camada exige 1 ou 2, veio {camada!r}")
        del resto[idx:idx + 2]
    for entry in resto:
        if "=" not in entry:
            fail(
                f"--per-system: argumento de sistema malformado (esperava 'slug=caminho'): {entry!r}"
            )
        slug, path = entry.split("=", 1)
        if slug not in _sistemas_per_system_esperados():
            fail(
                f"--per-system: slug de sistema invalido {slug!r} (validos: "
                f"{_sistemas_per_system_esperados()})"
            )
        if slug in system_paths:
            fail(f"--per-system: slug {slug!r} repetido")
        system_paths[slug] = path
    return exceptions_path, todo_path, system_paths, aliases_path, camada


def _esperados_da_camada(camada):
    systems_path = Path(__file__).resolve().parents[2] / "tools" / "ci" / "systems.txt"
    return ci_systems.slugs_da_camada(ci_systems.parse_flags_text(_read_file(systems_path)), camada)


def _load_per_system_inputs(exceptions_path, todo_path, system_paths, aliases_path, camada):
    system_texts = {slug: _read_file(path) for slug, path in system_paths.items()}
    system_inventories = {slug: frozenset(parse_inventory_text(text)) for slug, text in system_texts.items()}
    system_status = {slug: parse_inventory_status(text) for slug, text in system_texts.items()}
    aliases = parse_aliases_text(_read_file(aliases_path)) if aliases_path is not None else []
    return PerSystemInputs(
        system_inventories=system_inventories,
        system_status=system_status,
        exceptions=parse_exceptions_text(_read_file(exceptions_path)),
        aliases=aliases,
        todo_status=parse_todo_status_text(_read_file(todo_path)),
        esperados=_esperados_da_camada(camada),
    )


def _print_per_system_counts(inputs):
    for slug in sorted(inputs.system_inventories):
        print(
            f"{SCRIPT_NAME} --per-system: sistema {slug!r} = "
            f"{len(inputs.system_inventories[slug])} teste(s)"
        )
    print(
        f"{SCRIPT_NAME} --per-system: {len(inputs.system_inventories)} sistema(s) recebido(s), "
        f"{len(inputs.exceptions)} excecao(oes), {len(inputs.todo_status)} item(ns) lido(s) de TODO.md"
    )
    fora = sorted(set(_sistemas_per_system_esperados()) - inputs.esperados)
    if fora:
        print(f"{SCRIPT_NAME} --per-system: fora desta rodada pela camada 1 (GL-04), nao comparado(s): {fora}")


# GODS_LAWS.md GL-04 item 2 ("fatia nao fecha com paridade parcial") +
# GL-40 (piso de varredura nao-vazia): um sistema da lista de alvos SEM
# inventario nenhum (nunca recebeu --per-system slug=caminho) e' o
# mutante nomeado no proprio plano - "piso de sistemas desligado -> um
# sistema sem inventario passa calado" - e tem de reprovar citando o
# slug que faltou, nunca ser pulado em silencio. Inventario recebido
# mas VAZIO (0 testes) e' o mesmo defeito que _empty_inventory_errors()
# ja cobre para --compare, generalizado por sistema aqui.
def _per_system_piso_errors(system_inventories, esperados=None):
    errors = []
    recebidos = set(system_inventories)
    esperados = set(_sistemas_per_system_esperados() if esperados is None else esperados)
    faltando = sorted(esperados - recebidos)
    if faltando:
        errors.append(
            "piso de sistemas (GODS_LAWS.md GL-40): sistema(s) da lista de alvos sem "
            f"inventario nenhum recebido, nunca pulado(s) em silencio: {faltando}"
        )
    inesperados = sorted(recebidos - esperados)
    if inesperados:
        errors.append(
            f"sistema(s) fora da lista de alvos desta rodada ({sorted(esperados)}): "
            f"{inesperados} - amplie tools/ci/systems.txt antes de usar um slug novo"
        )
    for slug in sorted(system_inventories):
        if not system_inventories[slug]:
            errors.append(
                f"varredura vazia: o inventario do sistema {slug!r} tem 0 testes - "
                "GODS_LAWS.md GL-40, isto e sinal de coleta quebrada, nunca de paridade"
            )
    return errors


# CI-SPLIT-PER-OS A2 (docs/plano-ci-split-per-os.md secao 4.2): "perna
# incompleta [e' tratada] como reprovacao propria, com o nome do pre-
# requisito, e nao como N testes faltando" - um sistema cujo passo
# agregador escreveu STATUS: incompleto (o pre-requisito do job, ex.
# 'build', nao teve sucesso) tem o inventario DESCARTADO como fonte de
# verdade, nunca comparado nome a nome contra a uniao (isso produziria
# uma enxurrada de "N testes faltando" que esconderia a causa real).
def _per_system_incomplete_errors(system_status):
    errors = []
    for slug in sorted(system_status):
        status, pre_requisito = system_status[slug]
        if status == "incompleto":
            errors.append(
                f"sistema {slug!r} incompleto: pre-requisito {pre_requisito!r} nao teve "
                "sucesso - inventario nao e confiavel (GODS_LAWS.md GL-04/A2), nunca tratado "
                "como lacuna de teste"
            )
    return errors


# CI-SPLIT-PER-OS A1, achado da classificacao dos 215 problemas do run
# 36085750444 (categoria "a", 8 pares/2 nomes): uma excecao com
# missing_on="linux" e' o AGREGADO que --compare ja usava ANTES de
# --per-system existir - ela cobria TODA distro Linux de uma vez, nunca
# uma so'. Sem esta expansao, toda excecao linux/windows pre-existente
# (tests/parity_exceptions.txt inteiro) parava de cobrir qualquer coisa
# no modo por sistema, no dia em que ele nasceu. CI-SPLIT-PER-OS A3a
# (D-A12): _familia_por_slug() acima, nunca mais redigitado a mao.
def _exception_covers_slug(nome, slug, exception_index):
    """Uma excecao cobre um slug se citar o slug exato OU a familia
    dele (_familia_por_slug() acima) - `missing_on="windows"` NUNCA
    cobre um slug Linux, e vice-versa (a familia errada nao cobre nada)."""
    if (nome, slug) in exception_index:
        return True
    return any(
        slug in slugs_da_familia and (nome, familia) in exception_index
        for familia, slugs_da_familia in _familia_por_slug().items()
    )


# CI-SPLIT-PER-OS A1c (D-A11, docs/plano-ci-split-per-os.md secao 4.3):
# "o apelido atravessa FAMILIA, nunca preenche buraco DENTRO dela." Um
# apelido Linux/Windows (tests/parity_aliases.txt) casa um nome de CADA
# lado - ele explica por que o lado Windows nao tem o nome Linux (e
# vice-versa), nunca por que UMA distro Linux especifica nao tem o que
# OUTRA distro Linux tem (isso e' lacuna real dentro da familia,
# GODS_LAWS.md GL-04 item 1: cobertura que some numa distro so').
#
# CI-SPLIT-PER-OS A3a (D-A12, vermelho de comportamento do plano): a
# forma antiga (`"windows" if slug == "windows" else "linux"`) devolvia
# "linux" para QUALQUER slug desconhecido, por construcao - um slug
# digitado errado nunca reprovava, so' virava "linux" em silencio.
# ci_systems.slug_family() reprova nomeando o slug (CiSystemsError).
def _slug_family(slug):
    return ci_systems.slug_family(_current_ci_systems(), slug)


def _alias_own_family(nome, aliases):
    """(i): de qual familia `nome` e', segundo os apelidos declarados -
    "linux" se `nome` e' o linux_name de algum par, "windows" se e' o
    windows_name, None se `nome` nao aparece em apelido nenhum."""
    for alias in aliases:
        if alias["linux_name"] == nome:
            return "linux"
        if alias["windows_name"] == nome:
            return "windows"
    return None


def _alias_partners_in_family(nome, familia, aliases):
    """TODOS os parceiros de `nome` do lado `familia` - um nome pode
    ter mais de um parceiro (achado real contra o run 36085750444:
    `win32_facade_pin_test` tem DOIS - `facade_pin_smoke` e
    `window_active_after_map_smoke` -, e `win32_display_connect_test`
    tem TRES). Checar so' o primeiro encontrado esconderia um parceiro
    que prova o comportamento onde o primeiro nao prova (regra iii)."""
    parceiros = []
    for alias in aliases:
        if familia == "linux" and alias["windows_name"] == nome:
            parceiros.append(alias["linux_name"])
        if familia == "windows" and alias["linux_name"] == nome:
            parceiros.append(alias["windows_name"])
    return parceiros


def _alias_forgives_gap(nome, slug, system_inventories, aliases):
    """As tres regras (i)-(iii) de D-A11, cada uma nomeada por um
    mutante do plano: (i) `nome` tem de ser da familia OPOSTA a de
    `slug` (M-familia-errada); (ii) `nome` NAO pode estar em NENHUM
    sistema da familia de `slug` - nunca so' checado contra `slug`
    sozinho (M1: se `nome` reaparece em outro sistema da mesma
    familia, a lacuna em `slug` continua real); (iii) PELO MENOS UM
    parceiro de `nome`, do lado da familia de `slug`, tem de estar no
    inventario do PROPRIO `slug` - nunca so' em algum lugar da familia
    (M2), e nunca so' o PRIMEIRO parceiro encontrado quando ha mais
    de um (achado real, ver _alias_partners_in_family)."""
    familia_slug = _slug_family(slug)
    familia_nome = _alias_own_family(nome, aliases)
    if familia_nome is None or familia_nome == familia_slug:
        return False
    slugs_da_familia = [s for s in system_inventories if _slug_family(s) == familia_slug]
    if any(nome in system_inventories[s] for s in slugs_da_familia):
        return False
    parceiros = _alias_partners_in_family(nome, familia_slug, aliases)
    return any(parceiro in system_inventories.get(slug, set()) for parceiro in parceiros)


def compute_per_system_union_and_gaps(system_inventories, exceptions, aliases):
    """Retorna (uniao, lacunas) - `uniao` e' o conjunto de referencia
    (todo nome que aparece em QUALQUER sistema); `lacunas` e' {slug:
    [nomes]} com todo nome da uniao que falta EXATAMENTE nesse sistema,
    sem excecao (`_exception_covers_slug`) NEM apelido que perdoe
    (`_alias_forgives_gap`, D-A11)."""
    uniao = set()
    for nomes in system_inventories.values():
        uniao |= nomes
    exception_index = {(exc["test_name"], exc["missing_on"]) for exc in exceptions}
    lacunas = {}
    for slug, nomes in system_inventories.items():
        faltando = sorted(uniao - nomes)
        lacunas[slug] = [
            nome for nome in faltando
            if not _exception_covers_slug(nome, slug, exception_index)
            and not _alias_forgives_gap(nome, slug, system_inventories, aliases)
        ]
    return uniao, lacunas


def _format_per_system_gap_errors(lacunas):
    errors = []
    for slug in sorted(lacunas):
        for nome in lacunas[slug]:
            errors.append(
                f"{nome}: existe na uniao de todos os sistemas e falta em {slug!r}, sem "
                f"excecao registrada em tests/parity_exceptions.txt (linha "
                f"'{nome}|{slug}|<gemeo>|<item>')"
            )
    return errors


# D-A11: "a higiene de apelidos ... e' a de hoje, calculada sobre a
# uniao da familia Linux contra o Windows, sem mudanca" (M4) - nunca
# recalculada por sistema, que acusaria apelido normal de meio-morto
# so' porque UM slug especifico nao tem o nome (o apelido nunca
# prometeu que TODO slug Linux teria o nome, so' que a familia tem).
def _family_unions(system_inventories):
    linux_uniao = set()
    for slug in _familia_por_slug()["linux"]:
        linux_uniao |= system_inventories.get(slug, set())
    windows_uniao = set(system_inventories.get("windows", set()))
    return linux_uniao, windows_uniao


# D-A11: "morte de uma excecao e' por par (nome, sistema) ... relatada
# no sistema onde aconteceu" (M5) - uma excecao 'X|linux|...' cobre
# varios slugs Linux ao mesmo tempo, mas pode estar MORTA (o nome ja
# existe la, a ausencia que ela prometia acabou) em alguns e VIVA nos
# outros; nunca declarada morta ou viva pela familia inteira de uma vez.
def _format_per_system_exception_death_errors(exceptions, system_inventories):
    errors = []
    for exc in exceptions:
        nome, missing_on = exc["test_name"], exc["missing_on"]
        slugs_cobertos = sorted(_familia_por_slug().get(missing_on, {missing_on}))
        for slug in slugs_cobertos:
            if slug in system_inventories and nome in system_inventories[slug]:
                errors.append(
                    f"excecao morta no sistema {slug!r}: {nome}|{missing_on}|... - {nome} ja "
                    f"aparece no inventario de {slug!r} (tests/parity_exceptions.txt)"
                )
    return errors


# D-A11: "linha de escopo sempre impressa: apelidos: N linhas; perdoes
# aplicados: fedora a, ubuntu b, ...; excecoes expandidas por familia:
# c; lacunas por sistema: ..." (GODS_LAWS.md GL-40) - reusa os mesmos
# predicados de compute_per_system_union_and_gaps() (nunca reimplementa
# a regra), so' para CONTAR em vez de filtrar.
def _print_per_system_scope_line(system_inventories, exceptions, aliases, lacunas):
    uniao = set()
    for nomes in system_inventories.values():
        uniao |= nomes
    exception_index = {(exc["test_name"], exc["missing_on"]) for exc in exceptions}
    familias_expandidas = sum(1 for exc in exceptions if exc["missing_on"] in _familia_por_slug())
    perdoes_por_slug = {}
    for slug, nomes in system_inventories.items():
        faltando = sorted(uniao - nomes)
        perdoes_por_slug[slug] = sum(
            1 for nome in faltando
            if not _exception_covers_slug(nome, slug, exception_index)
            and _alias_forgives_gap(nome, slug, system_inventories, aliases)
        )
    perdoes_txt = ", ".join(f"{slug} {perdoes_por_slug[slug]}" for slug in sorted(perdoes_por_slug))
    lacunas_txt = ", ".join(f"{slug} {len(lacunas.get(slug, []))}" for slug in sorted(system_inventories))
    print(
        f"{SCRIPT_NAME} --per-system: apelidos: {len(aliases)} linha(s); perdoes aplicados: "
        f"{perdoes_txt}; excecoes expandidas por familia: {familias_expandidas}; "
        f"lacunas por sistema: {lacunas_txt}"
    )


# CI-SPLIT-PER-OS A2, achado proprio (GODS_LAWS.md GL-04): a linha
# STATUS: incompleto (parse_inventory_status()) precisa de um QUINTO
# dado (system_status) que os quatro parametros antigos desta funcao
# ja tinham esgotado (GODS_LAWS.md GL-17: no maximo 4). Recebe o
# PerSystemInputs inteiro em vez de agrupar mais um solto - o mesmo
# remedio que o resto do arquivo ja usa (AliasSiblingContext,
# RealMainInputs) quando um conjunto de dados cresce junto.
def run_per_system_comparison(inputs):
    errors = _per_system_piso_errors(inputs.system_inventories, inputs.esperados)
    errors.extend(_per_system_incomplete_errors(inputs.system_status))
    if errors:
        # Sistema faltando, vazio ou incompleto: a uniao ficaria
        # mentirosa (um nome pareceria faltar em TODO MUNDO menos quem
        # tem), entao nao compara - o mesmo desvio que run_comparison()
        # ja faz quando um dos dois lados vem vazio.
        return errors
    errors.extend(validate_exceptions(inputs.exceptions, inputs.todo_status))
    linux_uniao, windows_uniao = _family_unions(inputs.system_inventories)
    errors.extend(_format_alias_hygiene_errors(inputs.aliases, linux_uniao, windows_uniao))
    errors.extend(_format_per_system_exception_death_errors(inputs.exceptions, inputs.system_inventories))
    _uniao, lacunas = compute_per_system_union_and_gaps(inputs.system_inventories, inputs.exceptions, inputs.aliases)
    errors.extend(_format_per_system_gap_errors(lacunas))
    _print_per_system_scope_line(inputs.system_inventories, inputs.exceptions, inputs.aliases, lacunas)
    return errors


def per_system_main(args):
    inputs = _load_per_system_inputs(*_parse_per_system_args(args))
    _print_per_system_counts(inputs)
    errors = run_per_system_comparison(inputs)
    _exit_with_verdict(
        errors,
        "modo --per-system OK - nenhum sistema tem lacuna sem excecao registrada para ele",
    )


# --- fixtures and controls for --selftest -----------------------------


def _alias_fixture(linux_name, windows_name, bilateral_reason=None):
    return {
        "linux_name": linux_name,
        "windows_name": windows_name,
        "bilateral_reason": bilateral_reason,
    }


def _todo_fixture(item_id, status_text):
    return (
        "| WSJF | ID | Onda | Grupo | Descricao Tecnica | Prioridade | "
        "Pre-requisito | Dificuldade | Status | Estado Auditado |\n"
        f"| (pontuar) | {item_id} | W1 | Fundacao | descricao ficticia de selftest | "
        f"Alta | — | Media | {status_text} | — |\n"
    )


# Controle POSITIVO: inventarios identicos, sem excecao nenhuma
# precisa. Esperado: passa, zero erro.
def selftest_positive_control():
    linux_inv = {"a_test", "b_test"}
    windows_inv = {"a_test", "b_test"}
    errors = run_comparison(linux_inv, windows_inv, [], [], {})
    if errors:
        print(f"selftest: controle POSITIVO FALHOU (esperava zero erros, veio {errors})", file=sys.stderr)
        return False
    print("selftest: controle POSITIVO OK (inventarios identicos, zero erro)")
    return True


# VERMELHO #1 (o gatilho central do portao): um teste existe no
# Linux, falta no Windows, e NENHUMA excecao cobre isso. Esperado:
# reprova, citando o nome do teste.
def selftest_unregistered_gap_reproves():
    linux_inv = {"a_test", "somente_linux_test"}
    windows_inv = {"a_test"}
    errors = run_comparison(linux_inv, windows_inv, [], [], {})
    if not errors:
        print("selftest: VERMELHO#1 FALHOU (lacuna sem excecao deveria ter reprovado)", file=sys.stderr)
        return False
    if not any("somente_linux_test" in e for e in errors):
        print(f"selftest: VERMELHO#1 FALHOU (reprovou, mas nao citou o teste): {errors}", file=sys.stderr)
        return False
    print(f"selftest: VERMELHO#1 OK (lacuna sem excecao pega): {errors}")
    return True


# GODS_LAWS.md GL-17 P-3, 3a verificacao GL-12 (achado bloqueante N7 da
# revisao independente, DIVIDA DA FUNDACAO desde `5d0c173` - a mesma
# doenca que motivou a fatia inteira, achada agora numa familia que
# P-2/P-3 nunca tocaram): VERMELHO#1 acima so' confere que o NOME do
# teste aparece na mensagem, nunca a DIRECAO. Um mutante que troca o
# texto "existe no inventario Linux e falta no Windows"/"existe no
# inventario Windows e falta no Linux" entre os dois lacos de
# _format_gap_errors() sobrevive - o nome continua la', so' a direcao
# mentiria. Este controle tem lacuna dos DOIS lados AO MESMO TEMPO,
# com nomes distintos, e confere a frase inteira de cada lado.
def selftest_gap_message_names_correct_direction_reproves():
    linux_inv = {"a_test", "somente_linux_direcao_test"}
    windows_inv = {"a_test", "somente_windows_direcao_test"}
    errors = run_comparison(linux_inv, windows_inv, [], [], {})
    linux_ok = any(
        "somente_linux_direcao_test" in e and "existe no inventario Linux e falta no Windows" in e
        for e in errors
    )
    windows_ok = any(
        "somente_windows_direcao_test" in e and "existe no inventario Windows e falta no Linux" in e
        for e in errors
    )
    if not (linux_ok and windows_ok):
        print(
            f"selftest: GAP-DIRECAO FALHOU (a mensagem de lacuna nao nomeia a direcao certa "
            f"para cada lado - texto pode ter trocado de lugar entre os dois lacos de "
            f"_format_gap_errors): {errors}",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: GAP-DIRECAO OK (lacuna Linux-falta-Windows e Windows-falta-Linux nao "
        "trocam de texto entre si)"
    )
    return True


# VERMELHO #2 (a regra que da nome ao portao): uma excecao aponta
# para um item marcado CONCLUIDO em TODO.md. Esperado: reprova, mesmo
# que a excecao "resolvesse" uma lacuna real presente nos
# inventarios.
def selftest_exception_pointing_to_concluded_item_reproves():
    linux_inv = {"a_test", "so_linux_test"}
    windows_inv = {"a_test"}
    exceptions = [
        {"test_name": "so_linux_test", "missing_on": "windows", "gemeo": "algum_gemeo", "item": "FAKE-CONCLUIDO"}
    ]
    todo_status = parse_todo_status_text(_todo_fixture("FAKE-CONCLUIDO", "✅ Concluído"))
    errors = run_comparison(linux_inv, windows_inv, exceptions, [], todo_status)
    if not errors:
        print("selftest: VERMELHO#2 FALHOU (excecao para item concluido deveria ter reprovado)", file=sys.stderr)
        return False
    if not any("CONCLUIDO" in e or "FAKE-CONCLUIDO" in e for e in errors):
        print(f"selftest: VERMELHO#2 FALHOU (reprovou, mas nao citou o item concluido): {errors}", file=sys.stderr)
        return False
    print(f"selftest: VERMELHO#2 OK (excecao para item concluido pega): {errors}")
    return True


# Controle: a MESMA excecao do vermelho #2, mas contra um item ainda
# Pendente. Esperado: passa - excecao legitima, lacuna coberta.
def selftest_exception_pointing_to_pending_item_passes():
    linux_inv = {"a_test", "so_linux_test"}
    windows_inv = {"a_test"}
    exceptions = [
        {"test_name": "so_linux_test", "missing_on": "windows", "gemeo": "algum_gemeo", "item": "FAKE-PENDENTE"}
    ]
    todo_status = parse_todo_status_text(_todo_fixture("FAKE-PENDENTE", "⏳ Pendente"))
    errors = run_comparison(linux_inv, windows_inv, exceptions, [], todo_status)
    if errors:
        print(f"selftest: controle ITEM-PENDENTE FALHOU (excecao para item pendente deveria ter passado): {errors}", file=sys.stderr)
        return False
    print("selftest: controle ITEM-PENDENTE OK (excecao para item ainda pendente aceita)")
    return True


# VERMELHO #3 (piso de varredura nao-vazia, GODS_LAWS.md GL-40):
# inventario vazio de um lado. Esperado: reprova, mensagem cita
# "varredura vazia".
def selftest_empty_inventory_reproves():
    errors = run_comparison(set(), {"a_test"}, [], [], {})
    if not errors:
        print("selftest: VERMELHO#3 FALHOU (inventario Linux vazio deveria ter reprovado)", file=sys.stderr)
        return False
    if not any("varredura vazia" in e for e in errors):
        print(f"selftest: VERMELHO#3 FALHOU (reprovou, mas sem 'varredura vazia'): {errors}", file=sys.stderr)
        return False
    print(f"selftest: VERMELHO#3 OK (inventario vazio pego): {errors}")
    return True


# VERMELHO #3b (P-2, PARITY-ALIAS-HYGIENE, achado do orquestrador
# 23/09/2026: sabotagem numa copia de 7beb354 desligando SO o `if not
# windows_inventory:` deixava o --selftest inteiro verde, porque
# VERMELHO#3 acima so exercita o lado Linux vazio - o piso de
# varredura GL-40 vale para os DOIS lados, e faltava o controle
# simetrico que prova isso do lado Windows). Esperado: reprova,
# mensagem cita "varredura vazia", com o inventario Linux desta vez
# NAO vazio (para isolar exatamente o ramo Windows do `if`).
def selftest_empty_inventory_windows_reproves():
    errors = run_comparison({"a_test"}, set(), [], [], {})
    if not errors:
        print("selftest: VERMELHO#3b FALHOU (inventario Windows vazio deveria ter reprovado)", file=sys.stderr)
        return False
    if not any("varredura vazia" in e for e in errors):
        print(f"selftest: VERMELHO#3b FALHOU (reprovou, mas sem 'varredura vazia'): {errors}", file=sys.stderr)
        return False
    print(f"selftest: VERMELHO#3b OK (inventario Windows vazio pego): {errors}")
    return True


# Controle de APELIDO: dois nomes diferentes, um por sistema,
# declarados equivalentes - nao deve virar lacuna, mesmo sem nenhuma
# excecao.
def selftest_alias_control():
    linux_inv = {"a_test", "display_connect_failure_test"}
    windows_inv = {"a_test", "win32_display_connect_test"}
    aliases = [_alias_fixture("display_connect_failure_test", "win32_display_connect_test")]
    errors = run_comparison(linux_inv, windows_inv, [], aliases, {})
    if errors:
        print(f"selftest: controle APELIDO FALHOU (par com apelido nao deveria reprovar): {errors}", file=sys.stderr)
        return False
    print("selftest: controle APELIDO OK (par sob nomes diferentes nao conta como lacuna)")
    return True


# Controle APELIDO-COMPARTILHADO (achado do líder, 05/09/2026, medido
# ao vivo no run 33995142570 - win32_display_connect_test reprovou
# como "faltando no Linux" mesmo tendo TRES apelidos legítimos em
# tests/parity_aliases.txt: display_connect_failure_test,
# shell_requirements_test e shell_smoke, todos apontando para o MESMO
# nome Windows). apply_aliases() montava win_to_linux como um dict
# simples ({b: a for a, b in aliases}) - chaveado pelo nome Windows,
# ele so guarda UM parceiro por chave, e o ULTIMO apelido escrito na
# lista SOBRESCREVE OS ANTERIORES em silêncio. A perda é muda: não
# aparece como erro de parsing, só como uma reprovação (ou, pior,
# uma aprovação indevida) sem explicação.
#
# Este controle reproduz a FORMA EXATA da reprovação real (run
# 33995142570): tres apelidos para o mesmo parceiro Windows, na
# MESMA ordem de tests/parity_aliases.txt (display_connect_failure_
# test, depois shell_requirements_test, depois shell_smoke por
# ultimo). shell_smoke e' um fixture do CONTAINER (P-0) - so entra no
# inventario Linux por um artefato SEPARADO (parity-inv-linux-
# container), nunca por `ctest -N` - entao um inventario Linux real
# pode legitimamente ter os dois PRIMEIROS nomes e nao ter o
# TERCEIRO. Contra o dict simples de hoje ({b: a for a, b in
# aliases}), a chave "win32_display_connect_test" so guarda o
# ULTIMO valor escrito - "shell_smoke" - e perde silenciosamente os
# dois primeiros. Como "shell_smoke" nao esta neste inventario Linux
# sintetico (os dois primeiros estao), apply_aliases() de hoje falha
# em achar QUALQUER parceiro valido e reprova um par que na verdade
# existe sob outros dois nomes - a MESMA forma do falso-vermelho
# medido ao vivo.
def selftest_alias_shared_windows_partner_control():
    linux_inv = {
        "a_test",
        "display_connect_failure_test",
        "shell_requirements_test",
        # "shell_smoke" DELIBERADAMENTE AUSENTE - e' o fixture do
        # container, publicado por um artefato separado (P-0), nunca
        # por `ctest -N`; um inventario Linux real pode legitimamente
        # nao o ter ainda neste ponto da comparacao.
    }
    windows_inv = {"a_test", "win32_display_connect_test"}
    aliases = [
        _alias_fixture("display_connect_failure_test", "win32_display_connect_test"),
        _alias_fixture("shell_requirements_test", "win32_display_connect_test"),
        _alias_fixture("shell_smoke", "win32_display_connect_test"),
    ]
    errors = run_comparison(linux_inv, windows_inv, [], aliases, {})
    if errors:
        print(
            "selftest: controle APELIDO-COMPARTILHADO FALHOU (win32_display_connect_test "
            "tem DOIS parceiros Linux presentes no inventario - display_connect_failure_test "
            f"e shell_requirements_test - nenhum deveria sobrar como lacuna): {errors}",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: controle APELIDO-COMPARTILHADO OK (varios nomes Linux para o mesmo "
        "parceiro Windows sobrevivem todos, nenhum apelido descartado em silencio)"
    )
    return True


# Controle SEM-PENDENCIA: excecao para ausencia permanente por
# desenho, sem item de TODO.md - deve passar, e NAO deve ser checada
# contra TODO.md (o dicionario de status fica vazio de proposito).
def selftest_sem_pendencia_control():
    linux_inv = {"a_test"}
    windows_inv = {"a_test", "so_windows_probe_test"}
    exceptions = [
        {"test_name": "so_windows_probe_test", "missing_on": "linux", "gemeo": "nenhum", "item": SEM_PENDENCIA}
    ]
    errors = run_comparison(linux_inv, windows_inv, exceptions, [], {})
    if errors:
        print(f"selftest: controle SEM-PENDENCIA FALHOU (deveria ter passado): {errors}", file=sys.stderr)
        return False
    print("selftest: controle SEM-PENDENCIA OK (ausencia permanente por desenho aceita sem item)")
    return True


# Controle: SEM-PENDENCIA com gemeo preenchido (diferente de
# "nenhum") e uma excecao malformada - "nenhum item cobre isto" e
# "existe um gemeo" sao afirmacoes incompativeis. Esperado: reprova.
def selftest_sem_pendencia_with_gemeo_reproves():
    exceptions = [
        {"test_name": "algum_teste", "missing_on": "linux", "gemeo": "outro_teste", "item": SEM_PENDENCIA}
    ]
    errors = validate_exceptions(exceptions, {})
    if not errors:
        print("selftest: controle SEM-PENDENCIA+GEMEO FALHOU (deveria ter reprovado)", file=sys.stderr)
        return False
    print(f"selftest: controle SEM-PENDENCIA+GEMEO OK (inconsistencia pega): {errors}")
    return True


# Controle: excecao citando item que nao existe em TODO.md nenhum -
# nunca deve passar em silencio (evita excecao com ID digitado
# errado escapando pela mesma porta de SEM-PENDENCIA).
def selftest_unknown_item_reproves():
    exceptions = [
        {"test_name": "algum_teste", "missing_on": "linux", "gemeo": "outro_teste", "item": "ITEM-QUE-NAO-EXISTE"}
    ]
    errors = validate_exceptions(exceptions, {})
    if not errors:
        print("selftest: controle ITEM-DESCONHECIDO FALHOU (deveria ter reprovado)", file=sys.stderr)
        return False
    print(f"selftest: controle ITEM-DESCONHECIDO OK (item inexistente pego): {errors}")
    return True


# Prova de parsing: exercita parse_exceptions_text/parse_aliases_text/
# parse_todo_status_text/parse_inventory_text contra texto real, nao
# so as funcoes internas com dict ja pronto.
def selftest_parsing_round_trip():
    exceptions_text = (
        "# comentario\n"
        "\n"
        "meu_teste|windows|outro_teste|ITEM-1\n"
        "outro|linux|nenhum|SEM-PENDENCIA\n"
        "gpu_teste|windows|arquivo.cpp|ITEM-2|PROVA-PARCIAL=gemeo_win_test\n"
    )
    exceptions = parse_exceptions_text(exceptions_text)
    if exceptions != [
        {
            "test_name": "meu_teste",
            "missing_on": "windows",
            "gemeo": "outro_teste",
            "item": "ITEM-1",
            "prova_parcial_gemeo": None,
        },
        {
            "test_name": "outro",
            "missing_on": "linux",
            "gemeo": "nenhum",
            "item": SEM_PENDENCIA,
            "prova_parcial_gemeo": None,
        },
        {
            "test_name": "gpu_teste",
            "missing_on": "windows",
            "gemeo": "arquivo.cpp",
            "item": "ITEM-2",
            "prova_parcial_gemeo": "gemeo_win_test",
        },
    ]:
        print(f"selftest: PARSING FALHOU (exceptions): {exceptions}", file=sys.stderr)
        return False

    aliases_text = "# comentario\na_linux|a_windows\nb_linux|b_windows|bilateral=roda nos dois\n"
    aliases = parse_aliases_text(aliases_text)
    if aliases != [
        _alias_fixture("a_linux", "a_windows"),
        _alias_fixture("b_linux", "b_windows", bilateral_reason="roda nos dois"),
    ]:
        print(f"selftest: PARSING FALHOU (aliases): {aliases}", file=sys.stderr)
        return False

    todo_text = _todo_fixture("ITEM-1", "✅ Concluído")
    status = parse_todo_status_text(todo_text)
    if "ITEM-1" not in status or not status["ITEM-1"]["concluded"]:
        print(f"selftest: PARSING FALHOU (todo status): {status}", file=sys.stderr)
        return False

    ctest_text = "  Test #1: foo_test\n  Test #2: bar_test\nTotal Tests: 2\n"
    inv = parse_inventory_text(ctest_text)
    if inv != {"foo_test", "bar_test"}:
        print(f"selftest: PARSING FALHOU (inventory): {inv}", file=sys.stderr)
        return False

    print("selftest: PARSING OK (excecoes, apelidos, status TODO.md e inventario ctest)")
    return True


# VERMELHO NOVO (ESTREIA-CTEST-HEADER, 05/09/2026 - o defeito real
# medido no run 33989546515): a linha "Test project <caminho>" que
# `ctest -N` sempre imprime primeiro NUNCA pode virar nome de teste,
# nos dois formatos de caminho reais (Linux com "/", Windows com
# "D:/"). Sem este controle, o parser antigo passava aqui em silencio
# - foi exatamente essa ausencia que deixou a estreia no servidor
# reprovar citando o caminho da maquina como se fosse um nome de
# teste igual dos dois lados.
def selftest_ctest_project_header_not_swallowed():
    linux_ctest_text = (
        "Test project /__w/GlintFx/GlintFx/build-shared\n"
        "  Test  #1: foo_test\n"
        "  Test  #2: bar_test\n"
        "\n"
        "Total Tests: 2\n"
    )
    windows_ctest_text = (
        "Test project D:/a/GlintFx/GlintFx/build-shared\n"
        "  Test  #1: foo_test\n"
        "\n"
        "Total Tests: 1\n"
    )
    linux_inv = parse_inventory_text(linux_ctest_text)
    windows_inv = parse_inventory_text(windows_ctest_text)
    if linux_inv != {"foo_test", "bar_test"}:
        print(
            f"selftest: CABECALHO-CTEST FALHOU (lado Linux engoliu cabecalho/rodape): {linux_inv}",
            file=sys.stderr,
        )
        return False
    if windows_inv != {"foo_test"}:
        print(
            f"selftest: CABECALHO-CTEST FALHOU (lado Windows engoliu cabecalho/rodape): {windows_inv}",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: CABECALHO-CTEST OK ('Test project <caminho>' nunca vira nome de "
        "teste, Linux e Windows)"
    )
    return True


# Controle-irmao, e o mais perigoso de esquecer: o MESMO cabecalho,
# mas com ZERO testes reais depois dele - o caso exato que uma
# correcao demasiado agressiva (uma lista negra generica demais, por
# exemplo "descarta qualquer linha que pareca cabecalho") poderia
# apagar em silencio, fazendo o inventario parecer nao-vazio quando
# na verdade nao existe teste nenhum. Esperado: conjunto REALMENTE
# vazio, para o piso de varredura (VERMELHO#3 acima, GODS_LAWS.md
# GL-40) continuar pegando este caso como coleta quebrada em vez de
# aceita-lo como paridade.
def selftest_ctest_header_only_yields_empty_inventory():
    ctest_text = "Test project /__w/GlintFx/GlintFx/build-shared\n\nTotal Tests: 0\n"
    inv = parse_inventory_text(ctest_text)
    if inv:
        print(
            f"selftest: CABECALHO-SOZINHO FALHOU (esperava inventario vazio, veio {inv})",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: CABECALHO-SOZINHO OK (cabecalho sem teste nenhum continua vazio, "
        "piso de GL-40 intacto)"
    )
    return True


# Controle UNIAO-MISTA (achado do lider, 05/09/2026, medido ao vivo no
# run 33995142570 - a mesma sessao que motivou o conserto de apply_
# aliases() acima, mas um defeito DIFERENTE e mais grave: P-0 (docs/
# plano-w6a-janela.md fatia 1) publica o inventario do container
# (parity-inv-linux-container) como uma TERCEIRA fonte Linux, e o job
# `parity` (ci.yml) CONCATENA essa lista ja limpa (bare names, um por
# linha, sem "Test project"/"Test #N:" nenhum) DEPOIS da uniao de
# varias saidas cruas de `ctest -N` (uma por leg) no MESMO arquivo -
# exatamente a forma real medida: `parity_linux_union.txt` do run
# citado tem nove blocos "Test project .../Test #N: nome/.../Total
# Tests: N" seguidos por uma linha solta "shell_smoke" no final.
#
# parse_inventory_text() de ANTES deste conserto decidia o formato do
# ARQUIVO INTEIRO pela PRIMEIRA linha de conteudo - que e sempre um
# cabecalho de ctest numa uniao real, porque a lista limpa do
# container e sempre concatenada por ultimo. Uma vez em "modo ctest
# cru", a extracao vira uma lista branca que so aceita "Test #N: nome"
# - a linha solta do container NUNCA bate esse padrao, e desaparece em
# SILENCIO, mesmo fisicamente presente no arquivo. Este controle
# reproduz a MESMA forma: multiplos blocos de ctest cru, terminando
# com uma linha limpa de nome de fixture do container - contra o
# parser de antes, o nome do container simplesmente nao aparece no
# conjunto resultante.
def selftest_mixed_ctest_and_clean_list_control():
    mixed_text = (
        "Test project /__w/GlintFx/GlintFx/build-shared\n"
        "  Test  #1: foo_test\n"
        "  Test  #2: bar_test\n"
        "\n"
        "Total Tests: 2\n"
        "Test project /__w/GlintFx/GlintFx/build-static\n"
        "  Test  #1: foo_test\n"
        "\n"
        "Total Tests: 1\n"
        "shell_smoke\n"
        "window_smoke\n"
    )
    names = parse_inventory_text(mixed_text)
    expected = {"foo_test", "bar_test", "shell_smoke", "window_smoke"}
    if names != expected:
        print(
            f"selftest: controle UNIAO-MISTA FALHOU (esperava {expected}, veio {names} - "
            "nome(s) do container perdido(s) na mistura com saida crua de ctest)",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: controle UNIAO-MISTA OK (saida crua de ctest e lista limpa do "
        "container no MESMO arquivo, nenhum nome perdido)"
    )
    return True


# Controle ENTRADA-CORROMPIDA (o outro lado do mesmo achado, GL-40
# aplicado a LEITURA em vez de a tabela de apelidos): uma linha que
# nao e cabecalho, nao e "Test #N: nome", nao e o rodape "Total Tests:
# N", nao e a mensagem "No tests were found!!!" e nao tem a forma de
# um nome de fixture deste projeto (snake_case, GODS_LAWS.md GL-21) nao
# bate com NENHUMA das formas reconhecidas - e tem que doer (fail(),
# GODS_LAWS.md GL-40), nunca virar um nome de teste fantasma nem
# desaparecer em silencio.
def selftest_corrupted_inventory_line_reproves():
    garbled_text = (
        "Test project /__w/GlintFx/GlintFx/build-shared\n"
        "  Test  #1: foo_test\n"
        "isto aqui nao e saida crua de ctest nem um nome limpo!!\n"
        "Total Tests: 1\n"
    )
    if _expect_fail_exit(parse_inventory_text, garbled_text):
        print(
            "selftest: controle ENTRADA-CORROMPIDA OK (linha sem forma reconhecida "
            "reprova, GODS_LAWS.md GL-40, em vez de virar nome fantasma ou sumir)"
        )
        return True
    print(
        "selftest: controle ENTRADA-CORROMPIDA FALHOU (linha corrompida deveria ter "
        "reprovado)",
        file=sys.stderr,
    )
    return False


# LAYERS-GATE-GFSS-GFUI L-5 (GODS_LAWS.md GL-40/GL-45, DECISOES_AUTONOMAS.md
# 23/09/2026): CTest marca um teste registrado com SKIP_RETURN_CODE mas
# tambem com a propriedade DISABLED (generica do CTest) com o sufixo " (Disabled)"
# em `ctest -N`. MEDIDO ao vivo pelo implementador de L-5, ANTES deste
# conserto existir: essa linha derrubava `parse_inventory_text()` inteiro
# com "linha de inventario nao reconhecida", nao uma paridade vermelha
# comum - um CRASH do proprio parser. Este controle prova as DUAS metades:
# (1) a forma NOVA e' reconhecida sem quebrar, fica fora de `names` (um
# teste desligado nao prova comportamento) e aparece no disabled_collector
# quando pedido; (2) reproduz, sem reimplementar o parser inteiro, que a
# MESMA linha bateria em fail() se a regra nova nao existisse - a mesma
# forma do crash medido ao vivo.
def _check_disabled_line_parsed():
    """Metade 1: a linha `(Disabled)` e' reconhecida sem quebrar o
    parse, fica FORA de `names` e DENTRO do `disabled_collector`."""
    text = (
        "Test project /__w/GlintFx/GlintFx/build-shared\n"
        "  Test #1: layers_test\n"
        "  Test #2: layers_oracle_test (Disabled)\n"
        "Total Tests: 2\n"
    )
    disabled = set()
    names = parse_inventory_text(text, disabled)
    if names != {"layers_test"}:
        print(
            f"selftest: DISABLED-LINE FALHOU (names esperava so' layers_test, veio {names})",
            file=sys.stderr,
        )
        return False
    if disabled != {"layers_oracle_test"}:
        print(
            f"selftest: DISABLED-LINE FALHOU (disabled_collector esperava "
            f"layers_oracle_test, veio {disabled})",
            file=sys.stderr,
        )
        return False
    return True


def _check_disabled_line_would_crash_without_fix():
    """Metade 2: reproduz a forma do parser DE ANTES desta fatia (sem
    `_CTEST_DISABLED_LINE_RE`) - confere que a MESMA linha bateria em
    NENHUMA outra forma reconhecida, ou seja, cairia em `fail()` no
    parser real, exatamente como foi medido ao vivo (achado da revisao
    independente, 23/09/2026: extraida da funcao principal pra manter
    as duas sob o teto de 40 linhas de GL-17)."""
    problem_line = "  Test #2: layers_oracle_test (Disabled)"
    old_form_matches = bool(_CTEST_LINE_RE.match(problem_line))
    also_clean_list = bool(_CLEAN_LIST_NAME_RE.match(problem_line.strip()))
    if old_form_matches or also_clean_list:
        print(
            "selftest: DISABLED-LINE FALHOU (o mutante nao reproduziu o crash - a "
            "linha bateria em outra forma reconhecida, o que invalidaria a prova)",
            file=sys.stderr,
        )
        return False
    return True


def selftest_disabled_line_recognized_not_swallowed():
    ok = _check_disabled_line_parsed() and _check_disabled_line_would_crash_without_fix()
    if ok:
        print(
            "selftest: DISABLED-LINE OK (reconhecido sem quebrar o parse, fora de "
            "'names', dentro do disabled_collector; confirmado que SEM esta regra a "
            "mesma linha cairia em fail() - o crash real medido pelo implementador de L-5)"
        )
    return ok


# CI-SPLIT-PER-OS A2 (docs/plano-ci-split-per-os.md secao 4.2): parsing
# puro de parse_inventory_status(), separado de qualquer coisa que
# envolva run_per_system_comparison() (essa parte fica em
# _per_system_mode_controls() mais abaixo - GODS_LAWS.md GL-17, "quais
# nomes existem" e "o inventario e' confiavel" sao perguntas
# diferentes, e o CONTROLE de cada uma tambem). Tres formas na mesma
# funcao (regra de 3 do GL-17 nao se aplica aqui - sao 3 ramos do MESMO
# regex, nao 3 abstracoes candidatas a extrair):
def selftest_parse_inventory_status_control():
    completo_status, completo_pre = parse_inventory_status("foo_test\nSTATUS: completo\n")
    if (completo_status, completo_pre) != ("completo", None):
        print(
            f"selftest: STATUS-PARSE FALHOU (completo, sem pre-requisito): {(completo_status, completo_pre)!r}",
            file=sys.stderr,
        )
        return False
    incompleto_status, incompleto_pre = parse_inventory_status(
        "foo_test\nSTATUS: incompleto (pre-requisito=build)\n"
    )
    if (incompleto_status, incompleto_pre) != ("incompleto", "build"):
        print(
            f"selftest: STATUS-PARSE FALHOU (incompleto, pre-requisito=build): "
            f"{(incompleto_status, incompleto_pre)!r}",
            file=sys.stderr,
        )
        return False
    legado_status, legado_pre = parse_inventory_status("foo_test\nbar_test\n")
    if (legado_status, legado_pre) != (None, None):
        print(
            f"selftest: STATUS-PARSE FALHOU (forma legada, sem linha STATUS nenhuma, "
            f"tinha de vir (None, None)): {(legado_status, legado_pre)!r}",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: STATUS-PARSE OK (completo, incompleto com pre-requisito, e a forma "
        "legada sem linha STATUS - as tres formas que parse_inventory_status() aceita)"
    )
    return True


# VERMELHO DE ESTREIA desta sub-fatia: ANTES de _STATUS_LINE_RE ser
# tratada dentro de parse_inventory_text() (o `if _STATUS_LINE_RE.
# match(line): continue` logo apos o cabecalho de ctest), uma linha
# "STATUS: completo" nao batia em NENHUM ramo do parser (nao e'
# cabecalho/rodape de ctest, nao e' "Test #N: nome", e _CLEAN_LIST_
# NAME_RE exige minusculas - "STATUS:" tem maiuscula e dois-pontos) -
# ou seja, cairia exatamente no mesmo fail() que ENTRADA-CORROMPIDA
# testa acima. Visto vermelho de verdade (NameError/fail()) antes do
# `continue` ser escrito. Este controle prova as duas metades juntas,
# no MESMO texto: a linha STATUS nao quebra o parse E nao vira nome de
# teste fantasma.
def selftest_status_line_ignored_by_name_parser():
    text = "foo_test\nbar_test\nSTATUS: incompleto (pre-requisito=build)\n"
    names = parse_inventory_text(text)
    if names != {"foo_test", "bar_test"}:
        print(
            f"selftest: STATUS-LINHA-IGNORADA-PELO-PARSER-DE-NOMES FALHOU (esperava "
            f"{{'foo_test', 'bar_test'}}, veio {names} - a linha STATUS quebrou o parse "
            "ou virou nome fantasma)",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: STATUS-LINHA-IGNORADA-PELO-PARSER-DE-NOMES OK (parse_inventory_text() "
        "nunca quebra nem inventa nome por causa da linha STATUS)"
    )
    return True


# PARITY-ALIAS-HYGIENE C1 (VERMELHO): um apelido cujos dois nomes nao
# aparecem em inventario nenhum - o teste que ele apontava sumiu e a
# linha ficou orfa. Esperado: reprova, citando o par.
def selftest_alias_dead_reproves():
    linux_inv = {"a_test"}
    windows_inv = {"a_test"}
    aliases = [_alias_fixture("apelido_morto_linux", "apelido_morto_windows")]
    errors = run_comparison(linux_inv, windows_inv, [], aliases, {})
    if not errors:
        print("selftest: PARITY-ALIAS-HYGIENE C1 FALHOU (apelido morto deveria ter reprovado)", file=sys.stderr)
        return False
    if not any("apelido morto" in e and "apelido_morto_linux" in e for e in errors):
        print(f"selftest: PARITY-ALIAS-HYGIENE C1 FALHOU (reprovou, mas nao citou o apelido morto): {errors}", file=sys.stderr)
        return False
    print(f"selftest: PARITY-ALIAS-HYGIENE C1 OK (apelido morto pego): {errors}")
    return True


# PARITY-ALIAS-HYGIENE C1b (VERMELHO, P-2, achado COSMETICO do
# revisor): apelido MEIO-morto - um lado inteiro ausente de inventario
# nenhum, enquanto o outro lado existe de verdade (so do seu proprio
# lado, nunca bilateral). Diferente de C1 (os DOIS lados ausentes):
# aqui o lado Windows do par foi renomeado/apagado, mas o lado Linux
# continua existindo, hoje, como um nome real. Esperado: reprova com
# a categoria propria "apelido meio-morto", nomeando qual lado sumiu -
# a analise de lacuna generica tambem reprova o mesmo nome (nao e'
# suprimida), entao os dois erros coexistem.
#
# CONSERTO DA TAUTOLOGIA (P-3, 23/09/2026, achado bloqueante da
# revisao independente de P-2, /var/tmp/glintfx-plan/revisao-parity-
# p2.md secao 2.3): a versao anterior usava fixtures chamadas
# "meio_morto_linux_ok_test"/"meio_morto_windows_apagado_test" e
# conferia "linux" in e / "windows" in e na MENSAGEM formatada - a
# asserção passava so' porque o proprio NOME DO APELIDO contem a
# substring do lado, nunca porque checou o lado de verdade (provado
# por mutacao: trocar o rotulo do lado sobrevivia aos 31 controles
# antigos). O conserto tem duas partes, as duas obrigatorias: (1) os
# nomes de fixture daqui pra baixo NUNCA contem "linux"/"windows" como
# substring; (2) a asserção confere o `side` ESTRUTURADO que
# compute_alias_hygiene() devolve (chamado direto, sem passar pela
# formatacao de string de run_comparison()), por igualdade exata -
# nunca por substring de mensagem.
# Helper comum aos seis controles C1b* abaixo (P-3, verificacao GL-12
# rodada 2 do orquestrador): confere as DUAS coisas que a rodada 2
# achou que o "side" estruturado sozinho nao prova - (1) a mensagem
# CITA o apelido certo, (2) o TEXTO dela nomeia o lado certo na frase
# exata "tem o lado X ausente" (nunca substring solta, que colidiria
# com o "(nem Linux, nem Windows)" fixo de toda mensagem meio-morta).
# Um mutante que troca so' o {missing_side} da FORMATACAO (nunca o
# dado que compute_alias_hygiene() devolve) sobrevivia sem isto.
def _check_half_dead_message(errors, alias_substring, expected_side, label):
    if not any("apelido meio-morto" in e and alias_substring in e for e in errors):
        print(
            f"selftest: {label} FALHOU (reprovou, mas nao citou o apelido meio-morto): {errors}",
            file=sys.stderr,
        )
        return False
    if not any(f"tem o lado {expected_side} ausente" in e for e in errors):
        print(
            f"selftest: {label} FALHOU (o TEXTO da mensagem nao nomeia o lado "
            f"{expected_side!r} - so' o dado estruturado nao basta): {errors}",
            file=sys.stderr,
        )
        return False
    return True


# Variante para os controles com DOIS apelidos meio-mortos do mesmo
# lado (C1b-siblings-*): cada substring precisa aparecer numa mensagem
# PROPRIA que tambem nomeia o lado certo no texto - devolve quantos
# dos `alias_substrings` bateram os dois criterios juntos.
def _count_half_dead_messages(errors, alias_substrings, expected_side):
    phrase = f"tem o lado {expected_side} ausente"
    return sum(
        1
        for substring in alias_substrings
        if any("apelido meio-morto" in e and substring in e and phrase in e for e in errors)
    )


def selftest_alias_half_dead_reproves():
    linux_inv = {"a_test", "alfa_presente_test"}
    windows_inv = {"a_test"}
    aliases = [_alias_fixture("alfa_presente_test", "alfa_sumido_test")]
    errors = run_comparison(linux_inv, windows_inv, [], aliases, {})
    if not errors:
        print("selftest: PARITY-ALIAS-HYGIENE C1b FALHOU (apelido meio-morto deveria ter reprovado)", file=sys.stderr)
        return False
    if not _check_half_dead_message(errors, "alfa_presente_test", "windows", "PARITY-ALIAS-HYGIENE C1b"):
        return False
    _dead, _decl, _undecl, _false, half_dead, _supp = compute_alias_hygiene(
        aliases, linux_inv, windows_inv
    )
    if half_dead != [(aliases[0], "windows")]:
        print(
            f"selftest: PARITY-ALIAS-HYGIENE C1b FALHOU (lado estruturado errado - esperava "
            f"'windows', veio {half_dead}): rotulo trocado nao morre mais so por substring",
            file=sys.stderr,
        )
        return False
    print(f"selftest: PARITY-ALIAS-HYGIENE C1b OK (apelido meio-morto pego, lado 'windows' conferido por valor): {errors}")
    return True


# PARITY-ALIAS-HYGIENE C1b-linux (VERMELHO, achado do orquestrador,
# verificacao GL-12 sobre c1de2ad, familia "metade provada vira
# provado" - feedback_metade_provada_vira_provado.md): C1b acima so'
# exercita o ramo `windows_absent` de compute_alias_hygiene (lado
# Windows apagado, lado Linux vivo). O ramo IRMAO, `linux_absent`
# (lado Linux apagado, lado Windows vivo), nunca tinha controle
# proprio - um mutante que troca a checagem real de pertencimento
# (`name in linux_inventory for name in win_to_linux.get(...)`) por
# `True for name in ...` SOBREVIVE contra os 25 controles anteriores,
# porque o proprio apelido sempre aparece no seu proprio grupo
# (`win_to_linux[windows_name]` inclui `linux_name`) - o mutante conta
# a si mesmo como "irmao vivo" sem nunca checar o inventario de
# verdade. Esperado: reprova, com a categoria "apelido meio-morto" e
# o lado "linux" nomeado - conferido por VALOR (side, P-3), nomes de
# fixture sem "linux"/"windows" embutido (ver comentario de C1b acima).
def selftest_alias_half_dead_linux_side_reproves():
    linux_inv = {"a_test"}
    windows_inv = {"a_test", "beta_presente_test"}
    aliases = [_alias_fixture("beta_sumido_test", "beta_presente_test")]
    errors = run_comparison(linux_inv, windows_inv, [], aliases, {})
    if not errors:
        print("selftest: PARITY-ALIAS-HYGIENE C1b-linux FALHOU (apelido meio-morto deveria ter reprovado)", file=sys.stderr)
        return False
    if not _check_half_dead_message(errors, "beta_sumido_test", "linux", "PARITY-ALIAS-HYGIENE C1b-linux"):
        return False
    _dead, _decl, _undecl, _false, half_dead, _supp = compute_alias_hygiene(
        aliases, linux_inv, windows_inv
    )
    if half_dead != [(aliases[0], "linux")]:
        print(
            f"selftest: PARITY-ALIAS-HYGIENE C1b-linux FALHOU (lado estruturado errado - "
            f"esperava 'linux', veio {half_dead})",
            file=sys.stderr,
        )
        return False
    print(f"selftest: PARITY-ALIAS-HYGIENE C1b-linux OK (ramo linux_absent pego, lado 'linux' conferido por valor): {errors}")
    return True


# PARITY-ALIAS-HYGIENE C1b-siblings-linux (VERMELHO, mesma
# verificacao GL-12): a supressao por irmao vivo tem que checar
# PERTENCIMENTO REAL no inventario, nunca so' "o grupo nao esta
# vazio". Aqui DOIS apelidos Linux, nenhum dos dois existe em lugar
# nenhum, apontam para o MESMO parceiro Windows vivo - um mutante que
# conta qualquer nome do grupo como prova de vida (em vez de checar se
# ele esta' de fato no inventario) suprimiria os DOIS em silencio,
# porque cada um "encontraria" o outro (tambem morto) no mesmo grupo.
# Esperado: os dois reprovam como meio-mortos, nenhum suprimido. Nomes
# de fixture sem "linux"/"windows" embutido, side conferido por valor
# (P-3, ver comentario de C1b acima).
def selftest_alias_half_dead_linux_dead_siblings_not_counted_reproves():
    linux_inv = {"a_test"}
    windows_inv = {"a_test", "gama_presente_test"}
    aliases = [
        _alias_fixture("gama_orfa_um_test", "gama_presente_test"),
        _alias_fixture("gama_orfa_dois_test", "gama_presente_test"),
    ]
    errors = run_comparison(linux_inv, windows_inv, [], aliases, {})
    ok_count = _count_half_dead_messages(errors, ["gama_orfa_um_test", "gama_orfa_dois_test"], "linux")
    if ok_count != 2:
        print(
            f"selftest: PARITY-ALIAS-HYGIENE C1b-siblings-linux FALHOU (esperava os dois "
            f"irmaos mortos reprovando com 'tem o lado linux ausente' cada um, achou "
            f"{ok_count}): {errors}",
            file=sys.stderr,
        )
        return False
    _dead, _decl, _undecl, _false, half_dead, _supp = compute_alias_hygiene(
        aliases, linux_inv, windows_inv
    )
    sides = {alias["linux_name"]: side for alias, side in half_dead}
    if sides != {"gama_orfa_um_test": "linux", "gama_orfa_dois_test": "linux"}:
        print(
            f"selftest: PARITY-ALIAS-HYGIENE C1b-siblings-linux FALHOU (lado estruturado "
            f"errado, esperava os dois em 'linux', veio {sides})",
            file=sys.stderr,
        )
        return False
    print(f"selftest: PARITY-ALIAS-HYGIENE C1b-siblings-linux OK (irmao morto nao conta como vivo, lado conferido por valor): {errors}")
    return True


# PARITY-ALIAS-HYGIENE C1b-siblings-windows: gemeo direto do controle
# acima no OUTRO ramo (`windows_absent`) - o mesmo defeito, o mesmo
# remedio, no lado espelhado (GODS_LAWS.md L-17). Um nome Linux vivo
# com DOIS apelidos Windows, nenhum dos dois existe em lugar nenhum.
def selftest_alias_half_dead_windows_dead_siblings_not_counted_reproves():
    linux_inv = {"a_test", "delta_presente_test"}
    windows_inv = {"a_test"}
    aliases = [
        _alias_fixture("delta_presente_test", "delta_orfa_um_test"),
        _alias_fixture("delta_presente_test", "delta_orfa_dois_test"),
    ]
    errors = run_comparison(linux_inv, windows_inv, [], aliases, {})
    ok_count = _count_half_dead_messages(errors, ["delta_orfa_um_test", "delta_orfa_dois_test"], "windows")
    if ok_count != 2:
        print(
            f"selftest: PARITY-ALIAS-HYGIENE C1b-siblings-windows FALHOU (esperava os dois "
            f"irmaos mortos reprovando com 'tem o lado windows ausente' cada um, achou "
            f"{ok_count}): {errors}",
            file=sys.stderr,
        )
        return False
    _dead, _decl, _undecl, _false, half_dead, _supp = compute_alias_hygiene(
        aliases, linux_inv, windows_inv
    )
    sides = {alias["windows_name"]: side for alias, side in half_dead}
    if sides != {"delta_orfa_um_test": "windows", "delta_orfa_dois_test": "windows"}:
        print(
            f"selftest: PARITY-ALIAS-HYGIENE C1b-siblings-windows FALHOU (lado estruturado "
            f"errado, esperava os dois em 'windows', veio {sides})",
            file=sys.stderr,
        )
        return False
    print(f"selftest: PARITY-ALIAS-HYGIENE C1b-siblings-windows OK (irmao morto nao conta como vivo, lado conferido por valor): {errors}")
    return True


# PARITY-ALIAS-HYGIENE C1b-lado-errado-linux (VERMELHO, achado do
# orquestrador, segunda rodada de verificacao GL-12 sobre c77b215): os
# dois mutantes "True for name in ..." morrem agora (C1b-linux/
# C1b-siblings-*), mas um mutante de OUTRA familia sobrevivia contra
# os 29 controles anteriores - trocar `name in linux_inventory` (linha
# 496) por `name in (linux_inventory | windows_inventory)` (a UNIAO)
# deixa um "irmao" cujo nome so existe do lado WINDOWS contar como
# prova de vida do lado LINUX, o que e' logicamente impossivel (um
# nome que so aparece no inventario Windows nunca rodou como teste
# Linux - ele nao da NENHUMA cobertura Linux ao parceiro). O irmao
# "epsilon_fantasma_test" aqui existe de verdade (aparece em
# windows_inv, entao nao e' ele mesmo um apelido morto - e' um segundo
# apelido legitimo bilateral, so' para forjar o grupo de irmaos do
# parceiro), mas NUNCA no lado Linux - nao pode suprimir o meio-morto
# de epsilon_orfa_test. Esperado: reprova, "apelido meio-morto" com o
# lado "linux" (conferido por VALOR, P-3), apesar do irmao existir do
# lado errado. Nome de fixture sem "linux"/"windows" embutido.
def selftest_alias_half_dead_linux_sibling_must_be_linux_side_reproves():
    linux_inv = {"a_test"}
    windows_inv = {"a_test", "epsilon_presente_test", "epsilon_fantasma_test"}
    aliases = [
        _alias_fixture("epsilon_orfa_test", "epsilon_presente_test"),
        _alias_fixture(
            "epsilon_fantasma_test",
            "epsilon_presente_test",
            bilateral_reason=(
                "fixture de teste - este nome existe so do lado windows, usado so "
                "para forjar o grupo de irmaos do parceiro (nao e' o que este "
                "controle prova, so' precisa nao gerar erro proprio)"
            ),
        ),
    ]
    errors = run_comparison(linux_inv, windows_inv, [], aliases, {})
    if not _check_half_dead_message(
        errors, "epsilon_orfa_test", "linux", "PARITY-ALIAS-HYGIENE C1b-lado-errado-linux"
    ):
        return False
    _dead, _decl, _undecl, _false, half_dead, _supp = compute_alias_hygiene(
        aliases, linux_inv, windows_inv
    )
    half_dead_orfa = [side for alias, side in half_dead if alias["linux_name"] == "epsilon_orfa_test"]
    if half_dead_orfa != ["linux"]:
        print(
            f"selftest: PARITY-ALIAS-HYGIENE C1b-lado-errado-linux FALHOU (lado estruturado "
            f"errado, esperava ['linux'], veio {half_dead_orfa})",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: PARITY-ALIAS-HYGIENE C1b-lado-errado-linux OK (irmao do lado errado nao "
        f"suprime, lado conferido por valor): {errors}"
    )
    return True


# PARITY-ALIAS-HYGIENE C1b-lado-errado-windows: gemeo direto do
# controle acima no ramo `windows_absent` (linha 505, mesma familia de
# mutante - GODS_LAWS.md L-17). O irmao "zeta_fantasma_test"
# compartilha o MESMO linux_name do candidato (`linux_to_win` e'
# chaveado por linux_name nesse ramo), existe de verdade do lado
# Linux, mas nunca do lado Windows - nao pode suprimir o meio-morto de
# zeta_orfa_test. Nome de fixture sem "linux"/"windows" embutido, side
# conferido por VALOR (P-3).
def selftest_alias_half_dead_windows_sibling_must_be_windows_side_reproves():
    linux_inv = {"a_test", "zeta_presente_test", "zeta_fantasma_test"}
    windows_inv = {"a_test"}
    aliases = [
        _alias_fixture("zeta_presente_test", "zeta_orfa_test"),
        _alias_fixture(
            "zeta_presente_test",
            "zeta_fantasma_test",
            bilateral_reason=(
                "fixture de teste - este nome existe so do lado linux, usado so "
                "para forjar o grupo de irmaos do parceiro (nao e' o que este "
                "controle prova, so' precisa nao gerar erro proprio)"
            ),
        ),
    ]
    errors = run_comparison(linux_inv, windows_inv, [], aliases, {})
    if not _check_half_dead_message(
        errors, "zeta_orfa_test", "windows", "PARITY-ALIAS-HYGIENE C1b-lado-errado-windows"
    ):
        return False
    _dead, _decl, _undecl, _false, half_dead, _supp = compute_alias_hygiene(
        aliases, linux_inv, windows_inv
    )
    half_dead_orfa = [side for alias, side in half_dead if alias["windows_name"] == "zeta_orfa_test"]
    if half_dead_orfa != ["windows"]:
        print(
            f"selftest: PARITY-ALIAS-HYGIENE C1b-lado-errado-windows FALHOU (lado estruturado "
            f"errado, esperava ['windows'], veio {half_dead_orfa})",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: PARITY-ALIAS-HYGIENE C1b-lado-errado-windows OK (irmao do lado errado nao "
        f"suprime, lado conferido por valor): {errors}"
    )
    return True


# Controle do PISO (GODS_LAWS.md GL-40): a supressao por irmao vivo tem
# que deixar rastro contavel, nunca ser silenciosa. Reusa o cenario
# exato de selftest_alias_shared_windows_partner_control (tres
# apelidos Linux para o MESMO parceiro Windows, shell_smoke ausente do
# inventario sintetico de proposito) e confere o RETORNO CRU de
# compute_alias_hygiene(): zero meio-mortos de verdade (a supressao
# funcionou), mas exatamente UM suprimido, e e' o shell_smoke.
def selftest_half_dead_suppressed_count_visible():
    linux_inv = {
        "a_test",
        "display_connect_failure_test",
        "shell_requirements_test",
        # shell_smoke DELIBERADAMENTE ausente - ver o comentario de
        # selftest_alias_shared_windows_partner_control acima.
    }
    windows_inv = {"a_test", "win32_display_connect_test"}
    aliases = [
        _alias_fixture("display_connect_failure_test", "win32_display_connect_test"),
        _alias_fixture("shell_requirements_test", "win32_display_connect_test"),
        _alias_fixture("shell_smoke", "win32_display_connect_test"),
    ]
    _dead, _decl, _undecl, _false, half_dead, half_dead_suppressed = compute_alias_hygiene(
        aliases, linux_inv, windows_inv
    )
    if half_dead:
        print(
            f"selftest: PISO-MEIO-MORTO-SUPRIMIDO FALHOU (nao deveria haver meio-morto de "
            f"verdade aqui, os tres tem irmao vivo): {half_dead}",
            file=sys.stderr,
        )
        return False
    if len(half_dead_suppressed) != 1 or half_dead_suppressed[0][0]["linux_name"] != "shell_smoke":
        print(
            f"selftest: PISO-MEIO-MORTO-SUPRIMIDO FALHOU (esperava exatamente 1 suprimido, "
            f"o shell_smoke): {half_dead_suppressed}",
            file=sys.stderr,
        )
        return False
    print(
        f"selftest: PISO-MEIO-MORTO-SUPRIMIDO OK (1 suprimido por irmao vivo, contado e "
        f"visivel, nunca calado): {half_dead_suppressed}"
    )
    return True


# PARITY-ALIAS-HYGIENE C2 (VERMELHO): apelido cujo lado "exclusivo"
# tambem roda no outro sistema, sem o terceiro campo declarando isso
# - D8, "reprovar salvo declaracao". Esperado: reprova.
def selftest_alias_bilateral_undeclared_reproves():
    linux_inv = {"a_test", "dep_zero_binary_test"}
    windows_inv = {"a_test", "dep_zero_binary_test", "dep_zero_binary_win_test"}
    aliases = [_alias_fixture("dep_zero_binary_test", "dep_zero_binary_win_test")]
    errors = run_comparison(linux_inv, windows_inv, [], aliases, {})
    if not errors:
        print("selftest: PARITY-ALIAS-HYGIENE C2 FALHOU (apelido bilateral sem declaracao deveria ter reprovado)", file=sys.stderr)
        return False
    if not any("bilateral sem declaracao" in e and "dep_zero_binary_test" in e for e in errors):
        print(f"selftest: PARITY-ALIAS-HYGIENE C2 FALHOU (reprovou, mas nao citou o bilateral): {errors}", file=sys.stderr)
        return False
    print(f"selftest: PARITY-ALIAS-HYGIENE C2 OK (bilateral sem declaracao pego): {errors}")
    return True


# Controle-irmao de C2: a MESMA forma bilateral, mas COM o terceiro
# campo preenchido - deve contar e passar, nunca reprovar.
def selftest_alias_bilateral_declared_control():
    linux_inv = {"a_test", "dep_zero_binary_test"}
    windows_inv = {"a_test", "dep_zero_binary_test", "dep_zero_binary_win_test"}
    aliases = [
        _alias_fixture(
            "dep_zero_binary_test",
            "dep_zero_binary_win_test",
            bilateral_reason="roda nos dois lados por ser fonte incondicional",
        )
    ]
    errors = run_comparison(linux_inv, windows_inv, [], aliases, {})
    if errors:
        print(f"selftest: controle BILATERAL-DECLARADO FALHOU (deveria ter passado): {errors}", file=sys.stderr)
        return False
    print("selftest: controle BILATERAL-DECLARADO OK (bilateral com motivo conta e passa)")
    return True


# PARITY-ALIAS-HYGIENE C2b (VERMELHO, P-2, achado IMPORTANTE do
# revisor independente, 23/09/2026, provado sem mutacao contra o
# commit 5d0c173: uma linha com "bilateral=<motivo>" cujo par NAO e'
# de fato bilateral (cada nome so existe do seu proprio lado, nenhum
# aparece no inventario do OUTRO sistema) passava calada - o `continue`
# do `not is_bilateral` disparava antes de olhar bilateral_reason, e a
# declaracao nunca entrava em nenhuma das tres listas antigas (nao
# conta como morta, nao conta como bilateral declarada, nao conta como
# bilateral sem declaracao). Esperado: reprova, citando "declaracao
# bilateral falsa" e o par. Os dois nomes SAO um par de apelido valido
# (existem cada um so do seu lado, cobrindo a lacuna um do outro) -
# isola exatamente o defeito da declaracao, sem lacuna generica junto.
def selftest_alias_bilateral_false_declaration_reproves():
    linux_inv = {"a_test", "falso_bilateral_linux_test"}
    windows_inv = {"a_test", "falso_bilateral_windows_test"}
    aliases = [
        _alias_fixture(
            "falso_bilateral_linux_test",
            "falso_bilateral_windows_test",
            bilateral_reason="mentira, na verdade nao roda nos dois sistemas",
        )
    ]
    errors = run_comparison(linux_inv, windows_inv, [], aliases, {})
    if not errors:
        print(
            "selftest: PARITY-ALIAS-HYGIENE C2b FALHOU (declaracao bilateral falsa deveria "
            "ter reprovado)",
            file=sys.stderr,
        )
        return False
    if not any(
        "declaracao bilateral falsa" in e and "falso_bilateral_linux_test" in e for e in errors
    ):
        print(
            f"selftest: PARITY-ALIAS-HYGIENE C2b FALHOU (reprovou, mas nao citou a declaracao "
            f"bilateral falsa): {errors}",
            file=sys.stderr,
        )
        return False
    print(f"selftest: PARITY-ALIAS-HYGIENE C2b OK (declaracao bilateral falsa pega): {errors}")
    return True


# GODS_LAWS.md GL-17 P-3, 3a verificacao GL-12 (achado bloqueante N4 da
# revisao independente): a mensagem "excecao morta" nunca tinha o
# TEXTO conferido alem do nome do teste - um espaco duplo inserido no
# MEIO da frase (`"nao aparece em  inventario"`) sobrevivia. Mesmo
# padrao de _check_half_dead_message (rodada 2): a frase EXATA, nao so
# o nome.
#
# Revisao FINAL (achado bloqueante NOVO A, mesma familia de N4): a
# mensagem tambem cita `(missing_on={exc['missing_on']})`, e nenhum
# controle conferia ESSE campo - um mutante que fixa a constante
# "missing_on=linux" na formatacao, independente do valor real,
# sobrevivia por inteiro (os dois cenarios C3a/C3b usavam "windows"
# nos dois, entao a lacuna nunca foi exercitada). Conferido aqui, e os
# dois cenarios abaixo passam a usar lados DIFERENTES entre si - senao
# a checagem vira tautologica pelo MESMO motivo que motivou N7 (o
# valor certo por coincidencia bater com o unico valor testado).
def _check_exception_dead_message(errors, test_name, missing_on, label):
    if not any(
        "excecao morta" in e
        and test_name in e
        and f"missing_on={missing_on}" in e
        and "nao aparece em inventario nenhum, ou ja existe tambem do lado declarado" in e
        for e in errors
    ):
        print(
            f"selftest: {label} FALHOU (reprovou, mas a mensagem nao bate a frase exata "
            f"de 'excecao morta' com missing_on={missing_on!r}): {errors}",
            file=sys.stderr,
        )
        return False
    return True


# PARITY-ALIAS-HYGIENE C3a (VERMELHO): excecao cujo teste ja existe
# TAMBEM do lado declarado como faltante - a lacuna fechou e a linha
# ficou para tras (gemeo L-17 do apelido morto). Esperado: reprova.
def selftest_exception_dead_gap_closed_reproves():
    linux_inv = {"a_test", "so_linux_antes_test"}
    windows_inv = {"a_test", "so_linux_antes_test"}
    exceptions = [
        {
            "test_name": "so_linux_antes_test",
            "missing_on": "windows",
            "gemeo": "nenhum",
            "item": SEM_PENDENCIA,
            "prova_parcial_gemeo": None,
        }
    ]
    errors = run_comparison(linux_inv, windows_inv, exceptions, [], {})
    if not errors:
        print("selftest: PARITY-ALIAS-HYGIENE C3a FALHOU (excecao com lacuna ja fechada deveria ter reprovado)", file=sys.stderr)
        return False
    if not _check_exception_dead_message(errors, "so_linux_antes_test", "windows", "PARITY-ALIAS-HYGIENE C3a"):
        return False
    print(f"selftest: PARITY-ALIAS-HYGIENE C3a OK (excecao com par ja fechado pega): {errors}")
    return True


# PARITY-ALIAS-HYGIENE C3b (VERMELHO): excecao cujo teste nao existe
# em inventario nenhum - orfa, teste renomeado ou apagado. Esperado:
# reprova. `missing_on="linux"` (revisao FINAL, achado NOVO A) - lado
# DIFERENTE de C3a de proposito, para a checagem de missing_on acima
# nao virar tautologica testando so' um valor possivel.
def selftest_exception_dead_orphaned_reproves():
    linux_inv = {"a_test"}
    windows_inv = {"a_test"}
    exceptions = [
        {
            "test_name": "teste_que_nao_existe_mais",
            "missing_on": "linux",
            "gemeo": "nenhum",
            "item": SEM_PENDENCIA,
            "prova_parcial_gemeo": None,
        }
    ]
    errors = run_comparison(linux_inv, windows_inv, exceptions, [], {})
    if not errors:
        print("selftest: PARITY-ALIAS-HYGIENE C3b FALHOU (excecao orfa deveria ter reprovado)", file=sys.stderr)
        return False
    if not _check_exception_dead_message(errors, "teste_que_nao_existe_mais", "linux", "PARITY-ALIAS-HYGIENE C3b"):
        return False
    print(f"selftest: PARITY-ALIAS-HYGIENE C3b OK (excecao orfa pega): {errors}")
    return True


# PARITY-LOCAL-WIN-INVENTORY (achado do lider/main, run 36089901011,
# HEAD d47f358, GODS_LAWS.md GL-04): compute_exception_hygiene() so
# conhece DUAS familias - `missing_on == "windows"` cai no lado
# Windows, e QUALQUER outra coisa (inclusive um slug de distro como
# "arch"/"cachyos"/"ubuntu") cai no `else linux_inventory`, que e a
# UNIAO Linux inteira. Uma excecao 'x|arch|...' cujo x existe em
# QUALQUER outra distro Linux (o caso normal - a excecao existe
# justamente porque falta so' NAQUELA distro) e' julgada morta por um
# modo que nao entende distro nenhuma - MEDIDO: 75 exceções por slug
# reprovaram assim no run citado. O julgamento por distro e' do
# --per-system (D-A11, _format_per_system_exception_death_errors, que
# ja aplica a morte por PAR, nao por familia inteira) - --compare
# passa a PULAR essas exceções, nunca julga-las.
def selftest_exception_dead_ignores_distro_slug_missing_on():
    linux_inv = {"a_test", "so_fedora_e_ubuntu_test"}
    windows_inv = {"a_test", "so_fedora_e_ubuntu_test"}
    exceptions = [
        {
            "test_name": "so_fedora_e_ubuntu_test",
            "missing_on": "arch",
            "gemeo": "nenhum",
            "item": SEM_PENDENCIA,
            "prova_parcial_gemeo": None,
        }
    ]
    errors = run_comparison(linux_inv, windows_inv, exceptions, [], {})
    if errors:
        print(
            f"selftest: PARITY-LOCAL-WIN-INVENTORY FALHOU (excecao com missing_on='arch' "
            f"nao pode ser julgada por --compare, que so conhece linux/windows): {errors}",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: PARITY-LOCAL-WIN-INVENTORY OK (excecao de slug de distro nunca julgada "
        "'morta' por --compare - o julgamento por distro e' do --per-system)"
    )
    return True


# Gemeo negativo explicito, pedido pelo lider/main: a MESMA situacao
# (teste existe na uniao Linux), mas com missing_on="linux" (familia
# que o --compare DE FATO conhece) continua reprovando como morta -
# prova que o pulo acima e' seletivo por slug de distro, nunca um
# desligamento geral da checagem para a familia Linux inteira.
def selftest_exception_dead_linux_family_still_reproves_negative_twin():
    linux_inv = {"a_test", "so_fedora_e_ubuntu_test"}
    windows_inv = {"a_test", "so_fedora_e_ubuntu_test"}
    exceptions = [
        {
            "test_name": "so_fedora_e_ubuntu_test",
            "missing_on": "linux",
            "gemeo": "nenhum",
            "item": SEM_PENDENCIA,
            "prova_parcial_gemeo": None,
        }
    ]
    errors = run_comparison(linux_inv, windows_inv, exceptions, [], {})
    if not _check_exception_dead_message(
        errors, "so_fedora_e_ubuntu_test", "linux", "PARITY-LOCAL-WIN-INVENTORY-GEMEO-NEGATIVO"
    ):
        return False
    print(
        "selftest: PARITY-LOCAL-WIN-INVENTORY-GEMEO-NEGATIVO OK (missing_on='linux' "
        "continua reprovando como morta - o pulo e' seletivo, so' para slug de distro)"
    )
    return True


# PARITY-LOCAL-WIN-INVENTORY (item 2 do pedido): a contagem das
# excecoes puladas por serem slug de distro tem de aparecer numa linha
# de escopo SEMPRE, mesmo quando zero (GODS_LAWS.md GL-40) - nunca um
# pulo silencioso que ninguem consegue auditar.
def selftest_exceptions_out_of_compare_scope_count_always_printed():
    exceptions = [
        {
            "test_name": "so_fedora_e_ubuntu_test",
            "missing_on": "arch",
            "gemeo": "nenhum",
            "item": SEM_PENDENCIA,
            "prova_parcial_gemeo": None,
        }
    ]
    fora_de_escopo = _exceptions_out_of_compare_scope(exceptions)
    if len(fora_de_escopo) != 1:
        print(
            f"selftest: PARITY-LOCAL-WIN-INVENTORY-ESCOPO FALHOU (esperava 1 excecao fora do "
            f"escopo, veio {len(fora_de_escopo)}): {fora_de_escopo}",
            file=sys.stderr,
        )
        return False
    fora_de_escopo_vazio = _exceptions_out_of_compare_scope([])
    if fora_de_escopo_vazio != []:
        print(
            f"selftest: PARITY-LOCAL-WIN-INVENTORY-ESCOPO FALHOU (lista vazia de excecoes "
            f"deveria dar 0 fora do escopo, veio {fora_de_escopo_vazio}): {fora_de_escopo_vazio}",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: PARITY-LOCAL-WIN-INVENTORY-ESCOPO OK (contagem de excecoes fora do "
        "escopo de --compare calculavel e' 0 quando nao ha nenhuma, nunca ausente)"
    )
    return True


# PARITY-ALIAS-HYGIENE C4a (VERMELHO): excecao com PROVA-PARCIAL
# cujo gemeo citado NAO existe no inventario do sistema declarado em
# missing_on - a forma nao pode ser aceita de leitura humana.
# Esperado: reprova.
def selftest_prova_parcial_gemeo_absent_reproves():
    linux_inv = {"a_test", "gpu_kind_report_smoke"}
    windows_inv = {"a_test"}
    exceptions = [
        {
            "test_name": "gpu_kind_report_smoke",
            "missing_on": "windows",
            "gemeo": "wgl_context_adapter.cpp",
            "item": "WIN-RUNNER-PROPRIO",
            "prova_parcial_gemeo": "gpu_kind_report_compile_win_test",
        }
    ]
    todo_status = parse_todo_status_text(_todo_fixture("WIN-RUNNER-PROPRIO", "🔍 Em verificação"))
    errors = run_comparison(linux_inv, windows_inv, exceptions, [], todo_status)
    if not errors:
        print("selftest: PARITY-ALIAS-HYGIENE C4a FALHOU (PROVA-PARCIAL com gemeo ausente deveria ter reprovado)", file=sys.stderr)
        return False
    if not any("PROVA-PARCIAL" in e and "gpu_kind_report_compile_win_test" in e for e in errors):
        print(f"selftest: PARITY-ALIAS-HYGIENE C4a FALHOU (reprovou, mas nao citou o gemeo ausente): {errors}", file=sys.stderr)
        return False
    print(f"selftest: PARITY-ALIAS-HYGIENE C4a OK (PROVA-PARCIAL com gemeo nao conferido pego): {errors}")
    return True


# Controle-irmao de C4a: o MESMO cenario, mas com o gemeo REALMENTE
# presente no inventario do sistema que falta - deve contar e passar.
def selftest_prova_parcial_gemeo_present_control():
    linux_inv = {"a_test", "gpu_kind_report_smoke"}
    windows_inv = {"a_test", "gpu_kind_report_compile_win_test"}
    exceptions = [
        {
            "test_name": "gpu_kind_report_smoke",
            "missing_on": "windows",
            "gemeo": "wgl_context_adapter.cpp",
            "item": "WIN-RUNNER-PROPRIO",
            "prova_parcial_gemeo": "gpu_kind_report_compile_win_test",
        },
        # O proprio gemeo (o teste de compilacao Windows-only) precisa
        # da sua propria excecao, como qualquer nome exclusivo de um
        # lado - sem ela, o gap analysis abaixo reprovaria um segundo
        # problema, sem relacao com o que este controle prova.
        {
            "test_name": "gpu_kind_report_compile_win_test",
            "missing_on": "linux",
            "gemeo": "nenhum",
            "item": SEM_PENDENCIA,
            "prova_parcial_gemeo": None,
        },
    ]
    todo_status = parse_todo_status_text(_todo_fixture("WIN-RUNNER-PROPRIO", "🔍 Em verificação"))
    errors = run_comparison(linux_inv, windows_inv, exceptions, [], todo_status)
    if errors:
        print(f"selftest: controle PROVA-PARCIAL-PRESENTE FALHOU (deveria ter passado): {errors}", file=sys.stderr)
        return False
    print("selftest: controle PROVA-PARCIAL-PRESENTE OK (gemeo conferido no inventario, aceito)")
    return True


# --- P-3, achados de seguimento SS4.1 da revisao de P-2 --------------
#
# TRES GUARDAS DE PARSING NUNCA VISTAS VERMELHAS (GODS_LAWS.md L-36:
# "portao so conta depois de PROVADO vermelho"). As tres guardas ja
# existiam antes de P-2 e nunca tinham controle proprio - MUT-5, MUT-6
# e MUT-8 da revisao de P-2 (remover cada guarda) sobreviviam aos 31
# controles antigos porque nenhum deles chamava o parser com a entrada
# malformada especifica. Mesmo padrao de
# selftest_corrupted_inventory_line_reproves() acima: try/except
# SystemExit, nunca ler codigo de saida da tela (GODS_LAWS.md L-45).


# MUT-5: motivo vazio de "bilateral=" em parse_aliases_text().
def selftest_alias_bilateral_reason_empty_reproves():
    if _expect_fail_exit(parse_aliases_text, "a_linux|a_windows|bilateral=\n"):
        print(
            "selftest: BILATERAL-MOTIVO-VAZIO OK (terceiro campo 'bilateral=' sem motivo "
            "reprova, GODS_LAWS.md GL-40, em vez de aceitar motivo vazio calado)"
        )
        return True
    print(
        "selftest: BILATERAL-MOTIVO-VAZIO FALHOU (motivo vazio de 'bilateral=' deveria ter "
        "reprovado)",
        file=sys.stderr,
    )
    return False


# GODS_LAWS.md L-36 (achado bloqueante da revisao independente de P-3,
# 23/09/2026, MUT-N5): o prefixo "bilateral=" e' case-sensitive por
# desenho (so' a forma minuscula exata e' aceita), mas nenhum controle
# jamais provou isso - uma regressao pra case-insensitive (ex.:
# `terceiro.lower().startswith(...)`) sobrevivia inteira. Duas
# variantes de maiuscula, as duas tem de reprovar.
def selftest_alias_bilateral_prefix_is_case_sensitive_reproves():
    for variante in ("Bilateral=motivo\n", "BILATERAL=motivo\n"):
        linha = f"a_linux|a_windows|{variante}"
        if not _expect_fail_exit(parse_aliases_text, linha):
            print(
                f"selftest: BILATERAL-PREFIXO-CASE-SENSITIVE FALHOU (variante {variante!r} "
                f"deveria ter reprovado - 'bilateral=' e' case-sensitive por desenho): {linha!r}",
                file=sys.stderr,
            )
            return False
    print(
        "selftest: BILATERAL-PREFIXO-CASE-SENSITIVE OK (variantes de maiuscula do prefixo "
        "'bilateral=' reprovam, GODS_LAWS.md L-36)"
    )
    return True


# GODS_LAWS.md L-36, revisao FINAL (achado bloqueante NOVO B, mesma
# familia de N5): o guard real e' `terceiro.startswith(_BILATERAL_
# PREFIX)` - duas invariantes independentes, (a) maiuscula exata (ja
# provada acima) e (b) POSICAO no inicio do campo. O controle acima
# so' prova (a). Um mutante que troca `startswith` por `_BILATERAL_
# PREFIX in terceiro` (aceita o prefixo em QUALQUER posicao do
# terceiro campo, nao so' no inicio) sobrevivia por inteiro - nenhuma
# fixture do arquivo tinha "bilateral=" fora da posicao 0.
def selftest_alias_bilateral_prefix_must_be_at_start_reproves():
    linha = "a_linux|a_windows|xbilateral=motivo\n"
    if not _expect_fail_exit(parse_aliases_text, linha):
        print(
            f"selftest: BILATERAL-PREFIXO-POSICAO FALHOU (prefixo fora do inicio do campo "
            f"deveria ter reprovado - 'bilateral=' so' e' aceito na POSICAO 0, "
            f"GODS_LAWS.md L-36): {linha!r}",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: BILATERAL-PREFIXO-POSICAO OK (prefixo 'bilateral=' fora da posicao "
        "inicial reprova, GODS_LAWS.md L-36)"
    )
    return True


# MUT-6: gemeo vazio de "PROVA-PARCIAL=" em parse_exceptions_text().
def selftest_prova_parcial_gemeo_empty_reproves():
    linha = "meu_teste|windows|outro_teste|ITEM-1|PROVA-PARCIAL=\n"
    if _expect_fail_exit(parse_exceptions_text, linha):
        print(
            "selftest: PROVA-PARCIAL-GEMEO-VAZIO OK (quinto campo 'PROVA-PARCIAL=' sem nome "
            "reprova, GODS_LAWS.md GL-40, em vez de aceitar gemeo vazio calado)"
        )
        return True
    print(
        "selftest: PROVA-PARCIAL-GEMEO-VAZIO FALHOU (gemeo vazio de 'PROVA-PARCIAL=' deveria "
        "ter reprovado)",
        file=sys.stderr,
    )
    return False


# MUT-8: missing_on fora de SISTEMAS_VALIDOS em parse_exceptions_text().
def selftest_exception_invalid_missing_on_reproves():
    linha = "meu_teste|macos|outro_teste|ITEM-1\n"
    if _expect_fail_exit(parse_exceptions_text, linha):
        print(
            "selftest: MISSING-ON-INVALIDO OK (sistema_onde_falta fora de "
            "('linux', 'windows') reprova, GODS_LAWS.md GL-40)"
        )
        return True
    print(
        "selftest: MISSING-ON-INVALIDO FALHOU (sistema_onde_falta invalido deveria ter "
        "reprovado)",
        file=sys.stderr,
    )
    return False


# PARITY-ALIAS-HYGIENE P-3, achado do orquestrador ao aceitar a
# revisao final (23/09/2026, GODS_LAWS.md GL-20/GL-40): o comentario
# acima de _expect_fail_exit() explica por que o codigo de saida tem
# de vir de uma VARIAVEL (`exc.code == 1`) e nunca do simples fato de
# SystemExit ter sido levantada - sys.exit(0) tambem levanta
# SystemExit. Mas nenhum dos 39 controles anteriores chama
# _expect_fail_exit() com uma funcao que sai com codigo DIFERENTE de
# 1: todo `callable_fn` real deste arquivo, quando reprova, sai com
# exatamente 1. Um mutante que trocasse a funcao por
# `except SystemExit: return True` sobrevivia a todos eles - o
# proprio guardiao dos outros 39 controles ficava sem guardiao. Este
# meta-controle fecha o buraco, testando _expect_fail_exit() em SI
# MESMO com (a) uma funcao que sai com codigo 0 e (b) uma funcao que
# RETORNA sem sair nenhuma - as duas tem de ser recusadas (False).
def selftest_expect_fail_exit_meta_control():
    def _exits_zero():
        sys.exit(0)

    def _returns_without_exit():
        return "nao levantou nada"

    if _expect_fail_exit(_exits_zero):
        print(
            "selftest: EXPECT-FAIL-EXIT-META FALHOU (sys.exit(0) deveria ter sido recusado)",
            file=sys.stderr,
        )
        return False
    if _expect_fail_exit(_returns_without_exit):
        print(
            "selftest: EXPECT-FAIL-EXIT-META FALHOU (retorno sem sair deveria ter sido recusado)",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: EXPECT-FAIL-EXIT-META OK (exit(0) e retorno-sem-sair, ambos recusados)"
    )
    return True


# --- P-3, achado de seguimento SS4.2 da revisao de P-2 ----------------
#
# real_main() (--compare, o MODO REAL) nunca tinha cobertura nenhuma
# de ctest/--selftest - MUT-7 da revisao de P-2 (trocar as contagens
# impressas alias_dead <-> alias_half_dead no piso GL-40) sobrevivia
# porque nenhum dos 31 controles antigos jamais invocava real_main().
# As duas funcoes abaixo fecham isso ponta a ponta, sobre arquivos
# sinteticos em diretorio temporario descartavel (nunca a arvore
# real), capturando stdout e o codigo de saida DA VARIAVEL da excecao
# SystemExit (GODS_LAWS.md L-45 - nunca inferido da tela).
#
# 2a verificacao GL-12 (achado bloqueante da revisao independente):
# `_run_real_main_capturing` nascia com 5 parametros de texto soltos -
# agrupados no mesmo espirito de RealMainInputs acima, so' que com o
# TEXTO CRU (antes do parse) que os controles escrevem em arquivo.
@dataclass(frozen=True)
class RealMainFixtureTexts:
    linux_text: str
    windows_text: str
    exceptions_text: str
    aliases_text: str
    todo_text: str


def _write_temp(tmpdir, name, content):
    path = os.path.join(tmpdir, name)
    with open(path, "w", encoding="utf-8") as handle:
        handle.write(content)
    return path


def _run_real_main_capturing(fixture_texts):
    with tempfile.TemporaryDirectory() as tmpdir:
        args = [
            _write_temp(tmpdir, "linux.txt", fixture_texts.linux_text),
            _write_temp(tmpdir, "windows.txt", fixture_texts.windows_text),
            _write_temp(tmpdir, "exceptions.txt", fixture_texts.exceptions_text),
            _write_temp(tmpdir, "aliases.txt", fixture_texts.aliases_text),
            _write_temp(tmpdir, "TODO.md", fixture_texts.todo_text),
        ]
        buffer = io.StringIO()
        exit_code = None
        with contextlib.redirect_stdout(buffer):
            try:
                real_main(args)
            except SystemExit as exc:
                exit_code = exc.code
        return exit_code, buffer.getvalue()


# Cenario com os dois inventarios identicos e nenhuma tabela auxiliar:
# tudo em zero (0 apelidos, 0 excecoes) - prova que o piso GL-40 imprime
# as duas linhas de contagem MESMO quando nada existe pra contar,
# nunca so quando ha problema.
def selftest_real_main_zero_counts_prints_piso():
    exit_code, output = _run_real_main_capturing(
        RealMainFixtureTexts("a_test\nb_test\n", "a_test\nb_test\n", "", "", "")
    )
    if exit_code not in (None, 0):
        print(
            f"selftest: REAL-MAIN-ZERO FALHOU (esperava sucesso, saiu com codigo {exit_code!r}): "
            f"{output}",
            file=sys.stderr,
        )
        return False
    if "0 apelido(s), 0 morto(s)" not in output or "0 excecao(oes), 0 morta(s)" not in output:
        print(
            f"selftest: REAL-MAIN-ZERO FALHOU (piso GL-40 nao imprimiu as contagens zeradas): "
            f"{output!r}",
            file=sys.stderr,
        )
        return False
    print("selftest: REAL-MAIN-ZERO OK (--compare imprime as contagens mesmo todas zeradas)")
    return True


# Cenario com 1 apelido morto e 2 meio-mortos (contagens DIFERENTES de
# proposito): mata MUT-7 (trocar alias_dead <-> alias_half_dead no
# print de real_main()) porque a mensagem certa so aparece quando as
# duas contagens NAO estao trocadas.
def selftest_real_main_counts_distinguish_dead_from_half_dead():
    exit_code, output = _run_real_main_capturing(
        RealMainFixtureTexts(
            "a_test\nalive_um_test\nalive_dois_test\n",
            "a_test\n",
            "",
            "morto_linux_test|morto_windows_test\n"
            "alive_um_test|sumido_um_test\n"
            "alive_dois_test|sumido_dois_test\n",
            "",
        )
    )
    if exit_code != 1:
        print(
            f"selftest: REAL-MAIN-CONTAGENS FALHOU (esperava reprovar com codigo 1, veio "
            f"{exit_code!r}): {output}",
            file=sys.stderr,
        )
        return False
    if "3 apelido(s), 1 morto(s)" not in output or "2 meio-morto(s)" not in output:
        print(
            f"selftest: REAL-MAIN-CONTAGENS FALHOU (esperava '3 apelido(s), 1 morto(s)' e "
            f"'2 meio-morto(s)' na saida, contagens trocadas ou erradas): {output!r}",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: REAL-MAIN-CONTAGENS OK (--compare distingue morto de meio-morto na linha "
        "impressa, nunca trocados)"
    )
    return True


# PARITY-ALIAS-HYGIENE P-3, verificacao GL-12 RODADA 2 do orquestrador
# (achado bloqueante novo, mesma tautologia com outra roupa): os dois
# cenarios de real_main() acima nunca tinham meio-morto E suprimido
# JUNTOS na mesma chamada - selftest_real_main_zero_counts_prints_piso
# tem os dois zerados, selftest_real_main_counts_distinguish_dead_
# from_half_dead tem 2 meio-mortos e 0 suprimidos. Um mutante que troca
# a contagem IMPRESSA de suprimidos (`len(alias_half_dead_suppressed)`)
# por uma constante `0` sobrevive aos dois, porque "suprimido = 0" ja'
# era o valor certo nos dois cenarios - a mutacao nunca muda a saida
# observavel. Este cenario tem os DOIS categorias com contagem
# DIFERENTE de zero ao mesmo tempo (1 meio-morto de verdade, 1
# suprimido por irmao vivo), sobre o mesmo padrao de
# selftest_half_dead_suppressed_count_visible() (varios apelidos
# apontando pro MESMO parceiro, um deles com irmao vivo) - so' que
# passando pelo modo REAL (--compare/real_main), nunca so' pela funcao
# interna.
def selftest_real_main_half_dead_and_suppressed_counts_distinct():
    exit_code, output = _run_real_main_capturing(
        RealMainFixtureTexts(
            "a_test\nvivo_um_test\nvivo_dois_test\n",
            "a_test\nparceiro_test\n",
            "",
            # vivo_um_test e orfa_suprimida_test apontam pro MESMO
            # parceiro Windows vivo ("parceiro_test") -
            # orfa_suprimida_test nao existe em lugar nenhum, mas tem
            # irmao vivo (vivo_um_test) no mesmo grupo, entao e'
            # SUPRIMIDO, nao meio-morto de verdade. vivo_dois_test
            # aponta pra um parceiro que nao existe em lugar nenhum,
            # SEM irmao - e' meio-morto de verdade.
            "vivo_um_test|parceiro_test\n"
            "orfa_suprimida_test|parceiro_test\n"
            "vivo_dois_test|sumido_test\n",
            "",
        )
    )
    if exit_code != 1:
        print(
            f"selftest: REAL-MAIN-SUPRIMIDO-E-MEIO-MORTO FALHOU (esperava reprovar com codigo "
            f"1, veio {exit_code!r}): {output}",
            file=sys.stderr,
        )
        return False
    if "1 meio-morto(s), 1 meio-morto(s) suprimido(s) por irmao vivo" not in output:
        print(
            f"selftest: REAL-MAIN-SUPRIMIDO-E-MEIO-MORTO FALHOU (esperava '1 meio-morto(s), 1 "
            f"meio-morto(s) suprimido(s) por irmao vivo' na saida - contagem de suprimidos "
            f"trocada por constante nao morre mais so' com os dois cenarios zerados): "
            f"{output!r}",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: REAL-MAIN-SUPRIMIDO-E-MEIO-MORTO OK (--compare imprime meio-morto e "
        "suprimido corretos quando os dois valem mais que zero ao mesmo tempo)"
    )
    return True


# PARITY-LOCAL-MIRROR I1 (24/09/2026, TODO.md W7-C, GODS_LAWS.md
# GL-04/GL-20/GL-40) - os controles do modo --textual, ponta a ponta
# (arquivo em disco -> textual_main() -> stdout+stderr capturados),
# no mesmo molde de _run_real_main_capturing acima. Diferente
# daquele helper, redireciona TAMBEM stderr para o mesmo buffer: a
# mensagem de "REPROVADO" que prova a estreia contra o caso real
# (gpu_kind_report_smoke/WIN-RUNNER-PROPRIO, docs/plano-w7c-adendo-
# revalidacao.md SS3.I) sai por stderr (_exit_with_verdict acima),
# e a citacao literal do nome/item so e verificavel capturando as
# duas saidas - a mesma coisa que quem roda o comando no terminal
# ve junta.
@dataclass(frozen=True)
class TextualMainFixtureTexts:
    exceptions_text: str
    aliases_text: str
    todo_text: str


def _run_textual_main_capturing(fixture_texts):
    with tempfile.TemporaryDirectory() as tmpdir:
        args = [
            _write_temp(tmpdir, "exceptions.txt", fixture_texts.exceptions_text),
            _write_temp(tmpdir, "aliases.txt", fixture_texts.aliases_text),
            _write_temp(tmpdir, "TODO.md", fixture_texts.todo_text),
        ]
        buffer = io.StringIO()
        exit_code = None
        with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
            try:
                textual_main(args)
            except SystemExit as exc:
                exit_code = exc.code
        return exit_code, buffer.getvalue()


# Controle POSITIVO: excecao apontando para item PENDENTE, apelido
# bem formado - passa, e o piso GL-40 imprime as tres contagens.
def selftest_textual_positive_control():
    exit_code, output = _run_textual_main_capturing(
        TextualMainFixtureTexts(
            "algum_teste|windows|motivo qualquer, com mais de quatro palavras|ITEM-A\n",
            "nome_linux_test|nome_windows_test\n",
            _todo_fixture("ITEM-A", "⏳ Pendente"),
        )
    )
    if exit_code not in (None, 0):
        print(
            f"selftest: TEXTUAL-POSITIVO FALHOU (esperava sucesso, saiu com codigo {exit_code!r}): "
            f"{output}",
            file=sys.stderr,
        )
        return False
    if "1 excecao(oes), 1 apelido(s), 1 item(ns) lido(s) de TODO.md" not in output:
        print(
            f"selftest: TEXTUAL-POSITIVO FALHOU (piso GL-40 nao imprimiu as tres contagens): "
            f"{output!r}",
            file=sys.stderr,
        )
        return False
    print("selftest: TEXTUAL-POSITIVO OK (modo --textual passa com excecao pendente)")
    return True


# O VERMELHO central desta sub-fatia: reproduz, com fixture sintetica,
# a FORMA EXATA do caso real medido em 023e1c7 (excecao de
# gpu_kind_report_smoke apontando para WIN-RUNNER-PROPRIO, que virou
# Concluido em 84877aa e so foi consertado em c0fb96f depois de
# avisado ao main - docs/plano-w7c-adendo-revalidacao.md N2). Mutante
# que mata: pular a chamada a validate_exceptions() dentro de
# textual_main() - sem ela este controle passaria calado (exit 0),
# exatamente o furo que esta sub-fatia existe para fechar.
def selftest_textual_concluded_item_reproves():
    exit_code, output = _run_textual_main_capturing(
        TextualMainFixtureTexts(
            "gpu_kind_report_smoke|windows|mutacao real nao provada no lado Windows nesta "
            "maquina|WIN-RUNNER-PROPRIO\n",
            "",
            _todo_fixture("WIN-RUNNER-PROPRIO", "✅ Concluído"),
        )
    )
    if exit_code != 1:
        print(
            f"selftest: TEXTUAL-VERMELHO-023e1c7 FALHOU (esperava reprovar com codigo 1, veio "
            f"{exit_code!r}): {output}",
            file=sys.stderr,
        )
        return False
    if "gpu_kind_report_smoke" not in output or "WIN-RUNNER-PROPRIO" not in output:
        print(
            f"selftest: TEXTUAL-VERMELHO-023e1c7 FALHOU (reprovou, mas nao citou o caso real "
            f"de 023e1c7/c0fb96f): {output!r}",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: TEXTUAL-VERMELHO-023e1c7 OK (excecao apontando para item concluido "
        "reprova no modo --textual - reproduz o caso real de 023e1c7, consertado em c0fb96f)"
    )
    return True


# Linha malformada de tests/parity_exceptions.txt (nem 4 nem 5 campos)
# tem de reprovar DENTRO do modo --textual, nao so quando chamado por
# --compare: parse_exceptions_text() e reusada, nunca copiada
# (GODS_LAWS.md GL-17), e fail() ali chama sys.exit(1) direto.
def selftest_textual_malformed_exception_reproves():
    exit_code, _output = _run_textual_main_capturing(
        TextualMainFixtureTexts(
            "nome_quebrado|so|tres_campos\n",
            "",
            _todo_fixture("ITEM-A", "⏳ Pendente"),
        )
    )
    if exit_code != 1:
        print(
            f"selftest: TEXTUAL-EXCECAO-MALFORMADA FALHOU (esperava reprovar com codigo 1, "
            f"veio {exit_code!r})",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: TEXTUAL-EXCECAO-MALFORMADA OK (linha malformada de parity_exceptions.txt "
        "reprova no modo --textual)"
    )
    return True


# O gemeo para tests/parity_aliases.txt: linha malformada (nem 2 nem
# 3 campos) tambem reprova no modo --textual.
def selftest_textual_malformed_alias_reproves():
    exit_code, _output = _run_textual_main_capturing(
        TextualMainFixtureTexts(
            "",
            "so_um_campo_sem_par\n",
            _todo_fixture("ITEM-A", "⏳ Pendente"),
        )
    )
    if exit_code != 1:
        print(
            f"selftest: TEXTUAL-APELIDO-MALFORMADO FALHOU (esperava reprovar com codigo 1, "
            f"veio {exit_code!r})",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: TEXTUAL-APELIDO-MALFORMADO OK (linha malformada de parity_aliases.txt "
        "reprova no modo --textual)"
    )
    return True


# Piso GL-40 do proprio modo --textual: TODO.md sem NENHUMA linha de
# tabela reconhecida (formato mudou sob o pe, caminho errado, arquivo
# truncado) tem de reprovar como varredura vazia, nunca passar calado
# so porque nao havia excecao nenhuma para citar.
def selftest_textual_empty_todo_reproves():
    exit_code, output = _run_textual_main_capturing(
        TextualMainFixtureTexts("", "", "so prosa aqui, nenhuma linha de tabela\n")
    )
    if exit_code != 1:
        print(
            f"selftest: TEXTUAL-TODO-VAZIO FALHOU (esperava reprovar com codigo 1, veio "
            f"{exit_code!r}): {output}",
            file=sys.stderr,
        )
        return False
    if "varredura vazia" not in output:
        print(
            f"selftest: TEXTUAL-TODO-VAZIO FALHOU (reprovou, mas nao com a mensagem de "
            f"varredura vazia - GODS_LAWS.md GL-40): {output!r}",
            file=sys.stderr,
        )
        return False
    print("selftest: TEXTUAL-TODO-VAZIO OK (TODO.md sem item nenhum reconhecido reprova)")
    return True


def _textual_mode_controls():
    return [
        selftest_textual_positive_control(),
        selftest_textual_concluded_item_reproves(),
        selftest_textual_malformed_exception_reproves(),
        selftest_textual_malformed_alias_reproves(),
        selftest_textual_empty_todo_reproves(),
    ]


# --- CI-SPLIT-PER-OS A1: controles do modo --per-system ------------------


def _per_system_full_inventory(faltando_em=None, nome_faltante="b_test"):
    """Cinco sistemas identicos ({a_test, b_test}), exceto o slug
    `faltando_em` (se dado), que perde `nome_faltante` - a fixtura
    compartilhada por quase todo controle abaixo, para nao repetir os
    cinco dicionarios em cada funcao (GODS_LAWS.md GL-17, regra de 3)."""
    inventario = {slug: frozenset({"a_test", "b_test"}) for slug in _sistemas_per_system_esperados()}
    if faltando_em is not None:
        inventario[faltando_em] = frozenset(inventario[faltando_em] - {nome_faltante})
    return inventario


# Constroi o PerSystemInputs que run_per_system_comparison() agora
# exige (GODS_LAWS.md GL-17: a funcao passou a receber o pacote inteiro
# em vez de 5 parametros soltos) - `system_status` vazio por padrao
# (nenhum sistema incompleto), so' os poucos controles de A2 passam algo.
def _per_system_inputs(inventario, exceptions=(), aliases=(), todo_status=None, system_status=None):
    return PerSystemInputs(
        system_inventories=inventario,
        system_status=system_status or {},
        exceptions=list(exceptions),
        aliases=list(aliases),
        todo_status=todo_status or {},
    )


def selftest_per_system_positive_control():
    inventario = _per_system_full_inventory()
    errors = run_per_system_comparison(_per_system_inputs(inventario))
    if errors:
        print(f"selftest: cinco sistemas identicos, sem lacuna, reprovou - erros: {errors}", file=sys.stderr)
        return False
    print("selftest: PER-SYSTEM-POSITIVO OK (cinco sistemas identicos, nenhuma lacuna)")
    return True


# C2 (docs/plano-ci-split-per-os.md secao 5, A1): "autoteste com
# inventario sem um nome so' no CachyOS ... reprova citando 'cachyos'"
# - o TESTE VERMELHO DE ESTREIA desta fatia. Antes desta fatia existir,
# nao havia run_per_system_comparison() nenhuma para chamar (NameError,
# vermelho genuino, visto antes desta funcao ser escrita).
def selftest_per_system_gap_only_in_one_system_reproves():
    inventario = _per_system_full_inventory(faltando_em="cachyos")
    errors = run_per_system_comparison(_per_system_inputs(inventario))
    encontrou = any("b_test" in e and "'cachyos'" in e for e in errors)
    if not encontrou:
        print(
            f"selftest: lacuna exclusiva do cachyos nao foi reprovada citando o slug - erros: {errors}",
            file=sys.stderr,
        )
        return False
    print("selftest: PER-SYSTEM-LACUNA-UNICA OK (lacuna so' no cachyos reprova citando 'cachyos')")
    return True


# Mutante nomeado no proprio plano (secao 7, linha A1: "Mutantes:
# voltar a uniao -> C2 passa (tem de reprovar)"): esta e' a PROVA POR
# ESCRITO de que a comparacao antiga (--compare, run_comparison(), a
# uniao Linux inteira contra Windows) e' cega exatamente a esta lacuna
# - a mesma entrada que selftest_per_system_gap_only_in_one_system_
# reproves() acima reprova, aqui passa calada quando reduzida a uniao
# Linux x Windows (fedora+ubuntu+arch+cachyos unidos = so' perde
# b_test se TODAS perderem, nao so' uma).
def selftest_per_system_naive_union_would_miss_the_gap_control():
    linux_uniao = frozenset({"a_test", "b_test"})  # fedora+ubuntu+arch+cachyos unidos
    windows_uniao = frozenset({"a_test", "b_test"})
    errors = run_comparison(linux_uniao, windows_uniao, [], [], {})
    if errors:
        print(
            "selftest: premissa do controle quebrada - a comparacao por uniao (antiga) "
            f"deveria passar calada aqui, mas reprovou: {errors}",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: PER-SYSTEM-MUTANTE-UNIAO OK (comparacao por uniao, antiga, passa calada na "
        "mesma lacuna que --per-system pega - prova de por que esta fatia existe)"
    )
    return True


def selftest_per_system_declared_exception_suppresses_gap():
    inventario = _per_system_full_inventory(faltando_em="cachyos")
    excecoes = [
        {
            "test_name": "b_test",
            "missing_on": "cachyos",
            "gemeo": "nenhum",
            "item": SEM_PENDENCIA,
            "prova_parcial_gemeo": None,
        }
    ]
    errors = run_per_system_comparison(_per_system_inputs(inventario, exceptions=excecoes))
    if errors:
        print(f"selftest: excecao declarada para cachyos nao suprimiu a lacuna - erros: {errors}", file=sys.stderr)
        return False
    print("selftest: PER-SYSTEM-EXCECAO-DECLARADA OK (excecao 'b_test|cachyos|...' suprime a lacuna)")
    return True


# CI-SPLIT-PER-OS A1, achado da classificacao dos 215 do run
# 36085750444 (categoria "a"): uma excecao com missing_on="linux" (o
# AGREGADO que --compare ja usava) tem de cobrir QUALQUER slug Linux,
# nunca so' um. O vermelho REAL que motivou este controle: `win32_
# runner_probe_test|linux|...|SEM-PENDENCIA` (tests/parity_exceptions.txt)
# nao cobria 'arch' no --per-system de ae5dd7e - 8 pares reprovaram
# exatamente por isso na estreia do modo em produção.
def selftest_per_system_family_exception_covers_all_linux_slugs():
    # b_test genuinamente ausente de TODA a familia Linux (nunca so' de
    # UM slug) - depois de A1c (M5, morte por par), uma excecao
    # 'linux' truthful nao pode citar um nome que ja existe em algum
    # membro da familia, senao ela mesma sai morta ali (por desenho).
    inventario = _per_system_alias_inventory(
        fedora=["a_test"], ubuntu=["a_test"], arch=["a_test"], cachyos=["a_test"], windows=["a_test", "b_test"]
    )
    excecoes = [
        {"test_name": "b_test", "missing_on": "linux", "gemeo": "nenhum", "item": SEM_PENDENCIA, "prova_parcial_gemeo": None}
    ]
    errors = run_per_system_comparison(_per_system_inputs(inventario, exceptions=excecoes))
    if errors:
        print(f"selftest: excecao de familia 'linux' nao cobriu todos os slugs Linux - erros: {errors}", file=sys.stderr)
        return False
    print("selftest: PER-SYSTEM-EXCECAO-FAMILIA-LINUX OK ('b_test|linux|...' cobre qualquer slug Linux)")
    return True


# Gemeo negativo: excecao de familia ERRADA (windows) nunca pode cobrir
# um slug Linux - prova que a expansao e' por familia, nao "qualquer
# excecao existente para este nome vale".
def selftest_per_system_windows_exception_never_covers_linux_slug():
    # b_test genuinamente ausente do Windows (nunca so' do arch) -
    # torna a excecao 'windows' truthful, sem disparar a morte por par
    # de A1c por um motivo alheio ao que este controle prova.
    inventario = _per_system_alias_inventory(
        fedora=["a_test", "b_test"], ubuntu=["a_test", "b_test"], arch=["a_test"],
        cachyos=["a_test", "b_test"], windows=["a_test"],
    )
    excecoes = [
        {"test_name": "b_test", "missing_on": "windows", "gemeo": "nenhum", "item": SEM_PENDENCIA, "prova_parcial_gemeo": None}
    ]
    errors = run_per_system_comparison(_per_system_inputs(inventario, exceptions=excecoes))
    encontrou = any("b_test" in e and "'arch'" in e for e in errors)
    if not encontrou:
        print(f"selftest: excecao 'windows' cobriu indevidamente o slug 'arch' - erros: {errors}", file=sys.stderr)
        return False
    print("selftest: PER-SYSTEM-EXCECAO-FAMILIA-WINDOWS-NAO-VAZA OK (familia errada nunca cobre)")
    return True


# O outro mutante nomeado no plano: "piso de sistemas desligado -> um
# sistema sem inventario passa calado". Aqui "windows" nunca recebe
# --per-system slug=caminho nenhum (dict sem a chave, nao inventario
# vazio - os dois defeitos sao distintos e os dois tem de reprovar).
def selftest_per_system_missing_system_reproves():
    inventario = _per_system_full_inventory()
    del inventario["windows"]
    errors = run_per_system_comparison(_per_system_inputs(inventario))
    encontrou = any("windows" in e for e in errors)
    if not encontrou:
        print(f"selftest: sistema esperado (windows) sem inventario nenhum nao reprovou - erros: {errors}", file=sys.stderr)
        return False
    print("selftest: PER-SYSTEM-PISO-SISTEMA-AUSENTE OK (sistema esperado sem inventario reprova)")
    return True


# Camada 1 (GL-04, 27/12/2026): Ubuntu e Arch fora por camada passam; a mesma falta na camada 2, um sistema da
# camada 1 sem lista, e um sistema de fora que apareceu, reprovam. A lacuna entre os presentes continua pega.
def selftest_per_system_layer_one():
    camada1 = frozenset({"fedora", "cachyos", "windows"})
    todos = _per_system_full_inventory()
    so_camada1 = {slug: nomes for slug, nomes in todos.items() if slug in camada1}
    sem_windows = {slug: nomes for slug, nomes in so_camada1.items() if slug != "windows"}
    com_lacuna = dict(so_camada1, windows=frozenset({"a_test"}))
    casos = [
        ("camada 1 completa", so_camada1, camada1, None),
        ("camada 2 sem ubuntu e arch", so_camada1, None, "['arch', 'ubuntu']"),
        ("camada 1 sem windows", sem_windows, camada1, "['windows']"),
        ("sistema de fora na camada 1", todos, camada1, "fora da lista de alvos desta rodada"),
        ("lacuna no windows", com_lacuna, camada1, "b_test"),
    ]
    for nome, inventario, esperados, trecho in casos:
        errors = run_per_system_comparison(replace(_per_system_inputs(inventario), esperados=esperados))
        if (trecho is None and errors) or (trecho is not None and not any(trecho in e for e in errors)):
            print(f"selftest: PER-SYSTEM-CAMADA-1 FALHOU ({nome}): {errors}", file=sys.stderr)
            return False
    if not _expect_fail_exit(_parse_per_system_args, ["e.txt", "TODO.md", "fedora=/x", "--camada", "3"]):
        print("selftest: PER-SYSTEM-CAMADA-1 FALHOU (--camada 3 deveria reprovar)", file=sys.stderr)
        return False
    print("selftest: PER-SYSTEM-CAMADA-1 OK (fora por camada passa; sumido, inesperado e lacuna reprovam)")
    return True


def selftest_per_system_empty_inventory_reproves():
    inventario = _per_system_full_inventory()
    inventario["arch"] = frozenset()
    errors = run_per_system_comparison(_per_system_inputs(inventario))
    encontrou = any("arch" in e and "0 testes" in e for e in errors)
    if not encontrou:
        print(f"selftest: sistema com inventario vazio (arch) nao reprovou - erros: {errors}", file=sys.stderr)
        return False
    print("selftest: PER-SYSTEM-VARREDURA-VAZIA OK (inventario recebido mas com 0 testes reprova)")
    return True


def selftest_per_system_unexpected_slug_rejected():
    ok = _expect_fail_exit(_parse_per_system_args, ["exc.txt", "TODO.md", "bogus-slug=/tmp/x"])
    if not ok:
        print("selftest: slug fora de SISTEMAS_PER_SYSTEM_ESPERADOS nao foi recusado por --per-system", file=sys.stderr)
        return False
    print("selftest: PER-SYSTEM-SLUG-INVALIDO OK (slug desconhecido em --per-system e' recusado)")
    return True


def selftest_per_system_exception_pointing_to_concluded_item_reproves():
    """--per-system reusa validate_exceptions() sem copiar - a mesma
    regra de morte 'concluido sem par' que --compare ja aplica vale
    aqui tambem, por construcao (a funcao e' a mesma, nao uma copia)."""
    inventario = _per_system_full_inventory(faltando_em="cachyos")
    excecoes = [
        {
            "test_name": "b_test",
            "missing_on": "cachyos",
            "gemeo": "outro_test",
            "item": "ITEM-FECHADO",
            "prova_parcial_gemeo": None,
        }
    ]
    todo_status = {"ITEM-FECHADO": {"status_text": "✅ Concluido", "concluded": True}}
    errors = run_per_system_comparison(_per_system_inputs(inventario, exceptions=excecoes, todo_status=todo_status))
    encontrou = any("CONCLUIDO" in e for e in errors)
    if not encontrou:
        print(f"selftest: excecao apontando para item concluido nao reprovou em --per-system - erros: {errors}", file=sys.stderr)
        return False
    print("selftest: PER-SYSTEM-EXCECAO-CONCLUIDA OK (regra de morte de --compare vale em --per-system)")
    return True


# --- CI-SPLIT-PER-OS A2: perna incompleta e' reprovacao propria -------
#
# docs/plano-ci-split-per-os.md secao 4.2: "check_test_parity.py trata
# perna incompleta como reprovacao propria, com o nome do pre-
# requisito, e nao como N testes faltando" - os tres controles abaixo
# provam, respectivamente: (1) STATUS: completo em todos os sistemas
# nao introduz erro nenhum por si so' (controle positivo do recurso
# novo, distinto do positivo geral que ja existia antes de A2); (2)
# STATUS: incompleto num sistema reprova UMA VEZ, citando o slug e o
# pre-requisito, e _per_system_incomplete_errors() faz
# run_per_system_comparison() retornar CEDO (mesma linha de
# `if errors: return errors` que o piso ja usava) - entao NUNCA produz
# a enxurrada "N testes faltando" que a comparacao nome-a-nome geraria
# se comparasse um inventario que o proprio job disse ser nao-confiavel;
# (3) a forma legada (nenhuma linha STATUS, `system_status={}` como os
# controles anteriores a A2 sempre passaram) continua sem erro nenhum -
# prova de retrocompatibilidade com linux/windows hoje.


def selftest_per_system_status_completo_is_not_an_error():
    inventario = _per_system_full_inventory()
    system_status = {slug: ("completo", None) for slug in inventario}
    errors = run_per_system_comparison(_per_system_inputs(inventario, system_status=system_status))
    if errors:
        print(
            f"selftest: STATUS-COMPLETO-EM-TODOS FALHOU (esperava zero erros, veio {errors})",
            file=sys.stderr,
        )
        return False
    print("selftest: PER-SYSTEM-STATUS-COMPLETO OK (STATUS: completo em todo sistema, zero erro)")
    return True


def selftest_per_system_status_incompleto_reproves_citing_prerequisite():
    # cachyos tambem perde 'b_test' aqui (_per_system_full_inventory),
    # mas isso e' de proposito: prova que a lacuna NAO aparece na lista
    # de erros quando o sistema esta incompleto - se comparasse nome a
    # nome mesmo assim, 'b_test' apareceria como lacuna e este controle
    # pegaria o regresso.
    inventario = _per_system_full_inventory(faltando_em="cachyos")
    system_status = {slug: ("completo", None) for slug in inventario}
    system_status["cachyos"] = ("incompleto", "build")
    errors = run_per_system_comparison(_per_system_inputs(inventario, system_status=system_status))
    encontrou_incompleto = any(
        "cachyos" in e and "build" in e and "incompleto" in e for e in errors
    )
    if not encontrou_incompleto:
        print(
            f"selftest: PER-SYSTEM-STATUS-INCOMPLETO FALHOU (nao reprovou citando slug e "
            f"pre-requisito): {errors}",
            file=sys.stderr,
        )
        return False
    vazou_lacuna_de_nome = any("b_test" in e and "existe na uniao" in e for e in errors)
    if vazou_lacuna_de_nome:
        print(
            f"selftest: PER-SYSTEM-STATUS-INCOMPLETO FALHOU (perna incompleta virou 'N "
            f"testes faltando' em vez de reprovacao propria - plano secao 4.2): {errors}",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: PER-SYSTEM-STATUS-INCOMPLETO OK (sistema incompleto reprova citando "
        "slug e pre-requisito, nunca vira lacuna nome-a-nome)"
    )
    return True


def selftest_per_system_status_legacy_no_line_is_not_an_error():
    # Forma real de linux/windows hoje: nenhuma linha STATUS no
    # inventario, entao parse_inventory_status() devolve (None, None)
    # para cada slug - simulado aqui em vez de _load_per_system_inputs()
    # porque este controle testa run_per_system_comparison() isolada,
    # nao a leitura de arquivo (essa ja e' o selftest STATUS-PARSE
    # acima, _inventory_parsing_controls()).
    inventario = _per_system_full_inventory()
    system_status = {slug: (None, None) for slug in inventario}
    errors = run_per_system_comparison(_per_system_inputs(inventario, system_status=system_status))
    if errors:
        print(
            f"selftest: PER-SYSTEM-STATUS-LEGADO FALHOU (ausencia de linha STATUS nao "
            f"pode virar erro - esperava zero, veio {errors})",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: PER-SYSTEM-STATUS-LEGADO OK (forma legada sem linha STATUS nenhuma, "
        "retrocompativel com linux/windows de hoje)"
    )
    return True


# --- CI-SPLIT-PER-OS A1c (D-A11): apelidos e excecoes de familia -------


def _per_system_alias_inventory(fedora=(), ubuntu=(), arch=(), cachyos=(), windows=()):
    return {
        "fedora": frozenset(fedora),
        "ubuntu": frozenset(ubuntu),
        "arch": frozenset(arch),
        "cachyos": frozenset(cachyos),
        "windows": frozenset(windows),
    }


# O VERMELHO REAL da A1c (docs/plano-ci-split-per-os.md secao 7, linha
# A1c): apelido L|W, com L em TODAS as distros Linux e W so' no
# Windows - o caso comum (win32_runner_probe_test e companhia). Antes
# desta fatia (921f320/2f4de6b), --per-system nao aplicava apelido
# nenhum: W apareceria como lacuna em fedora/ubuntu/arch/cachyos, e L
# como lacuna em windows. Depois: zero erros - e' exatamente o padrao
# que causou 132 dos 215 problemas do run 36085750444.
def selftest_per_system_alias_forgives_across_family_uniformly():
    inventario = _per_system_alias_inventory(
        fedora=["l_test"], ubuntu=["l_test"], arch=["l_test"], cachyos=["l_test"], windows=["w_test"]
    )
    aliases = [_alias_fixture("l_test", "w_test")]
    errors = run_per_system_comparison(_per_system_inputs(inventario, aliases=aliases))
    if errors:
        print(f"selftest: apelido L\\|W nao perdoou uniformemente todas as distros Linux - erros: {errors}", file=sys.stderr)
        return False
    print("selftest: PER-SYSTEM-APELIDO-UNIFORME OK (L\\|W perdoa W em toda distro Linux e L no Windows)")
    return True


# M1: regra (ii) - w_test reaparece em fedora (visao "bilateral"), e a
# ausencia em ubuntu deixa de ser perdoavel: w_test NAO esta mais
# ausente de TODA a familia Linux, entao o perdao (que so vale para
# ausencia total da familia oposta) nao se aplica mais.
def selftest_per_system_alias_reappearing_partner_breaks_forgiveness():
    inventario = _per_system_alias_inventory(
        fedora=["l_test", "w_test"], ubuntu=["l_test"], arch=["l_test"], cachyos=["l_test"], windows=["w_test"]
    )
    aliases = [_alias_fixture("l_test", "w_test")]
    errors = run_per_system_comparison(_per_system_inputs(inventario, aliases=aliases))
    encontrou = any("w_test" in e and "'ubuntu'" in e for e in errors)
    if not encontrou:
        print(f"selftest: w_test reaparecendo no fedora nao quebrou o perdao em ubuntu - erros: {errors}", file=sys.stderr)
        return False
    print("selftest: PER-SYSTEM-APELIDO-REGRA-II OK (parceiro reaparecendo em OUTRO slug Linux quebra o perdao)")
    return True


# M2: regra (iii) - l_test so' existe no fedora (nao no ubuntu), entao
# o "parceiro no PROPRIO sistema" falha para ubuntu: nem l_test (lacuna
# real, familia errada) nem w_test (parceiro ausente do proprio ubuntu)
# podem ser perdoados ali.
def selftest_per_system_alias_partner_must_be_in_the_slug_itself():
    inventario = _per_system_alias_inventory(
        fedora=["l_test", "comum"], ubuntu=["comum"], arch=["l_test", "comum"],
        cachyos=["l_test", "comum"], windows=["w_test", "comum"],
    )
    aliases = [_alias_fixture("l_test", "w_test")]
    errors = run_per_system_comparison(_per_system_inputs(inventario, aliases=aliases))
    tem_l = any("l_test" in e and "'ubuntu'" in e for e in errors)
    tem_w = any("w_test" in e and "'ubuntu'" in e for e in errors)
    if not (tem_l and tem_w):
        print(f"selftest: ubuntu sem l_test tinha de reportar l_test E w_test - erros: {errors}", file=sys.stderr)
        return False
    print("selftest: PER-SYSTEM-APELIDO-REGRA-III OK (parceiro em OUTRO slug da familia nao perdoa o proprio slug)")
    return True


# Achado real contra o run 36085750444 (reprocessamento pos-A1c, 15
# problemas remanescentes): `win32_facade_pin_test` tem DOIS parceiros
# Linux (`facade_pin_smoke` e `window_active_after_map_smoke`) e
# `win32_display_connect_test` tem TRES. Um nome com N>1 parceiros so'
# precisa de UM presente no proprio slug - nunca so' o primeiro
# encontrado na lista de apelidos (que pode ser, por azar de ordem,
# exatamente o que NAO existe naquele slug).
def selftest_per_system_alias_second_partner_forgives_when_first_does_not():
    # w_test tem DOIS parceiros Linux (l1_test, l2_test) - fedora so'
    # tem l1_test, ubuntu/arch/cachyos so' tem l2_test. w_test tem de
    # sair perdoado em TODO slug Linux (cada um tem PELO MENOS um
    # parceiro), mesmo que nenhum slug tenha os DOIS parceiros juntos.
    # l1_test/l2_test em si continuam lacuna real onde faltam (regra i:
    # sao da MESMA familia do slug, apelido nunca cobre isso) - so' o
    # que este controle prova e' que w_test (a familia OPOSTA) nao
    # aparece em erro nenhum.
    inventario = _per_system_alias_inventory(
        fedora=["l1_test", "comum"], ubuntu=["l2_test", "comum"],
        arch=["l2_test", "comum"], cachyos=["l2_test", "comum"], windows=["w_test", "comum"],
    )
    aliases = [_alias_fixture("l1_test", "w_test"), _alias_fixture("l2_test", "w_test")]
    errors = run_per_system_comparison(_per_system_inputs(inventario, aliases=aliases))
    encontrou = any("w_test" in e and "existe na uniao" in e for e in errors)
    if encontrou:
        print(f"selftest: w_test nao foi perdoado em todo slug Linux, mesmo com um parceiro presente em cada um - erros: {errors}", file=sys.stderr)
        return False
    print("selftest: PER-SYSTEM-APELIDO-MULTIPLOS-PARCEIROS OK (perdoa com QUALQUER parceiro presente, nao so' o primeiro)")
    return True


# M5: morte de excecao por PAR (nome, sistema), nunca pela familia
# inteira - x_test|linux declara ausencia em TODA distro Linux, mas
# x_test na verdade existe no fedora: a excecao esta MORTA no fedora
# (a ausencia que ela prometia acabou), e continua VIVA em ubuntu/
# arch/cachyos (onde x_test genuinamente falta).
def selftest_per_system_exception_death_is_per_pair_not_per_family():
    inventario = _per_system_alias_inventory(
        fedora=["x_test", "comum"], ubuntu=["comum"], arch=["comum"], cachyos=["comum"], windows=["comum"]
    )
    excecoes = [
        {"test_name": "x_test", "missing_on": "linux", "gemeo": "nenhum", "item": SEM_PENDENCIA, "prova_parcial_gemeo": None}
    ]
    errors = run_per_system_comparison(_per_system_inputs(inventario, exceptions=excecoes))
    morta_no_fedora = any("morta" in e and "x_test" in e and "'fedora'" in e for e in errors)
    morta_em_outro = any(
        "morta" in e and "x_test" in e and slug in e for e in errors for slug in ("'ubuntu'", "'arch'", "'cachyos'")
    )
    if not morta_no_fedora or morta_em_outro:
        print(f"selftest: morte da excecao nao foi por par (nome,sistema) - erros: {errors}", file=sys.stderr)
        return False
    print("selftest: PER-SYSTEM-EXCECAO-MORTE-POR-PAR OK (morta so' no sistema onde o nome reapareceu)")
    return True


# M4: higiene de apelidos continua calculada sobre a UNIAO da familia,
# nunca por sistema - o cenario limpo (positive control acima) ja prova
# isto indiretamente (zero erros totais), mas este controle isola a
# alegacao: um apelido comum, com L em so' UM slug Linux (nao em
# todos), nao pode virar "meio-morto" so' por causa disso.
def selftest_per_system_alias_hygiene_stays_on_family_union():
    inventario = _per_system_alias_inventory(
        fedora=["l_test", "comum"], ubuntu=["comum"], arch=["comum"], cachyos=["comum"], windows=["w_test", "comum"]
    )
    aliases = [_alias_fixture("l_test", "w_test")]
    errors = run_per_system_comparison(_per_system_inputs(inventario, aliases=aliases))
    encontrou_hygiene = any("meio-morto" in e or "morto" in e and "apelido" in e for e in errors)
    if encontrou_hygiene:
        print(f"selftest: higiene de apelido acusou meio-morto so' porque um slug Linux nao tem o nome - erros: {errors}", file=sys.stderr)
        return False
    print("selftest: PER-SYSTEM-APELIDO-HIGIENE-POR-FAMILIA OK (higiene nao penaliza cobertura parcial dentro da familia)")
    return True


# CI-SPLIT-PER-OS A3a (D-A12, vermelho de comportamento fixado no
# plano): _slug_family("rocky-9") tinha que devolver "linux" em
# silencio ANTES desta fatia (a forma antiga, `"windows" if slug ==
# "windows" else "linux"`, nunca reprovava um slug desconhecido) -
# depois, e' erro, nomeando o slug. Prova o defeito exato que
# ci_systems.slug_family() (D-A12) existe para fechar.
def selftest_slug_family_unknown_slug_is_error_not_linux_by_default():
    try:
        _slug_family("rocky-9")
    except ci_systems.CiSystemsError as exc:
        if "rocky-9" not in str(exc):
            print(f"selftest: SLUG-FAMILY-DESCONHECIDO-NAO-VIRA-LINUX FALHOU (reprovou, mas nao citou o slug): {exc}", file=sys.stderr)
            return False
        print("selftest: SLUG-FAMILY-DESCONHECIDO-NAO-VIRA-LINUX OK (slug desconhecido e' erro, nunca 'linux' por omissao)")
        return True
    print("selftest: SLUG-FAMILY-DESCONHECIDO-NAO-VIRA-LINUX FALHOU (deveria ter reprovado - a regressao exata do _slug_family antigo)", file=sys.stderr)
    return False


def _per_system_alias_controls():
    return [
        selftest_per_system_alias_forgives_across_family_uniformly(),
        selftest_per_system_alias_reappearing_partner_breaks_forgiveness(),
        selftest_per_system_alias_partner_must_be_in_the_slug_itself(),
        selftest_per_system_alias_second_partner_forgives_when_first_does_not(),
        selftest_per_system_exception_death_is_per_pair_not_per_family(),
        selftest_per_system_alias_hygiene_stays_on_family_union(),
        selftest_slug_family_unknown_slug_is_error_not_linux_by_default(),
    ]


def _per_system_mode_controls():
    return [
        selftest_per_system_positive_control(),
        selftest_per_system_gap_only_in_one_system_reproves(),
        selftest_per_system_naive_union_would_miss_the_gap_control(),
        selftest_per_system_declared_exception_suppresses_gap(),
        selftest_per_system_family_exception_covers_all_linux_slugs(),
        selftest_per_system_windows_exception_never_covers_linux_slug(),
        selftest_per_system_missing_system_reproves(),
        selftest_per_system_empty_inventory_reproves(),
        selftest_per_system_layer_one(),
        selftest_per_system_unexpected_slug_rejected(),
        selftest_per_system_exception_pointing_to_concluded_item_reproves(),
        selftest_per_system_status_completo_is_not_an_error(),
        selftest_per_system_status_incompleto_reproves_citing_prerequisite(),
        selftest_per_system_status_legacy_no_line_is_not_an_error(),
        *_per_system_alias_controls(),
    ]


# PARITY-ALIAS-HYGIENE P-3 (23/09/2026, GODS_LAWS.md GL-17): selftest_
# main() cresceu de 31 para 36 chamadas nesta fatia - mais uma linha
# nova a cada controle acrescentado, PARA SEMPRE, e' exatamente o
# padrao "quem paga a proxima feature" que a lei pede pra vigiar.
# Divide a lista, agrupada por o que cada bloco prova, em quatro
# funcoes nomeadas - cada uma so' MONTA a lista do seu grupo (a
# chamada de cada selftest_* continua acontecendo aqui, na mesma
# ordem de antes, print incluso).
def _core_controls():
    return [
        selftest_positive_control(),
        selftest_unregistered_gap_reproves(),
        selftest_gap_message_names_correct_direction_reproves(),
        selftest_exception_pointing_to_concluded_item_reproves(),
        selftest_exception_pointing_to_pending_item_passes(),
        selftest_empty_inventory_reproves(),
        selftest_empty_inventory_windows_reproves(),
        selftest_alias_control(),
        selftest_alias_shared_windows_partner_control(),
        selftest_sem_pendencia_control(),
        selftest_sem_pendencia_with_gemeo_reproves(),
        selftest_unknown_item_reproves(),
    ]


def _inventory_parsing_controls():
    return [
        selftest_parsing_round_trip(),
        selftest_ctest_project_header_not_swallowed(),
        selftest_ctest_header_only_yields_empty_inventory(),
        selftest_mixed_ctest_and_clean_list_control(),
        selftest_corrupted_inventory_line_reproves(),
        selftest_disabled_line_recognized_not_swallowed(),
        selftest_parse_inventory_status_control(),
        selftest_status_line_ignored_by_name_parser(),
    ]


def _alias_hygiene_controls():
    return [
        selftest_alias_dead_reproves(),
        selftest_alias_half_dead_reproves(),
        selftest_alias_half_dead_linux_side_reproves(),
        selftest_alias_half_dead_linux_dead_siblings_not_counted_reproves(),
        selftest_alias_half_dead_windows_dead_siblings_not_counted_reproves(),
        selftest_alias_half_dead_linux_sibling_must_be_linux_side_reproves(),
        selftest_alias_half_dead_windows_sibling_must_be_windows_side_reproves(),
        selftest_half_dead_suppressed_count_visible(),
        selftest_alias_bilateral_undeclared_reproves(),
        selftest_alias_bilateral_declared_control(),
        selftest_alias_bilateral_false_declaration_reproves(),
        selftest_exception_dead_gap_closed_reproves(),
        selftest_exception_dead_orphaned_reproves(),
        selftest_exception_dead_ignores_distro_slug_missing_on(),
        selftest_exception_dead_linux_family_still_reproves_negative_twin(),
        selftest_exceptions_out_of_compare_scope_count_always_printed(),
        selftest_prova_parcial_gemeo_absent_reproves(),
        selftest_prova_parcial_gemeo_present_control(),
    ]


def _parsing_guard_and_real_main_controls():
    return [
        selftest_alias_bilateral_reason_empty_reproves(),
        selftest_alias_bilateral_prefix_is_case_sensitive_reproves(),
        selftest_alias_bilateral_prefix_must_be_at_start_reproves(),
        selftest_prova_parcial_gemeo_empty_reproves(),
        selftest_exception_invalid_missing_on_reproves(),
        selftest_expect_fail_exit_meta_control(),
        selftest_real_main_zero_counts_prints_piso(),
        selftest_real_main_counts_distinguish_dead_from_half_dead(),
        selftest_real_main_half_dead_and_suppressed_counts_distinct(),
    ]


# CI-SPLIT-PER-OS A3a (D-A12, D1 - achado do main): a fixture que
# TODO o resto do --selftest usa - nenhum controle deste arquivo toca
# tools/ci/systems.txt, exceto selftest_real_ci_systems_loads_from_
# script_location() abaixo, que testa o arquivo real de proposito.
# Acrescentar uma distro nova ao arquivo real nunca muda o resultado
# de nenhum outro controle.
_SELFTEST_CI_SYSTEMS = {
    "fedora": "linux",
    "ubuntu": "linux",
    "arch": "linux",
    "cachyos": "linux",
    "windows": "windows",
}


# D2 (achado do main): o caminho resolvido a partir de Path(__file__)
# tem de funcionar mesmo quando o processo roda de outro cwd - o
# ctest roda a partir do diretorio de build, nunca da raiz do repo.
# Chama _load_real_ci_systems() DIRETAMENTE (nunca via override), pra
# provar o caminho de producao de verdade. Confere so' a FORMA (carrega
# sem erro, tem pelo menos um sistema `windows` e um `linux`) - NUNCA o
# conjunto exato de slugs (D1: a A7 acrescentando uma distro tem que
# deixar este controle intacto, e' o mesmo cuidado que motivou D1).
def selftest_real_ci_systems_loads_from_script_location():
    global _CI_SYSTEMS_CACHE
    _CI_SYSTEMS_CACHE = None  # forca recarregar, nunca confiar em cache de chamada anterior
    try:
        systems = _load_real_ci_systems()
    except (OSError, ci_systems.CiSystemsError) as exc:
        print(f"selftest: CI-SYSTEMS-CAMINHO-REAL FALHOU (tools/ci/systems.txt nao carregou): {exc}", file=sys.stderr)
        return False
    familias_presentes = set(systems.values())
    if familias_presentes != {"linux", "windows"}:
        print(f"selftest: CI-SYSTEMS-CAMINHO-REAL FALHOU (esperava as familias linux e windows, veio {familias_presentes})", file=sys.stderr)
        return False
    print(
        "selftest: CI-SYSTEMS-CAMINHO-REAL OK (tools/ci/systems.txt real carrega via "
        "Path(__file__), nao depende do cwd - D2)"
    )
    return True


def selftest_main():
    _selftest_entry_guard_control()
    set_ci_systems_override(_SELFTEST_CI_SYSTEMS)
    try:
        controls = [
            *_core_controls(),
            *_inventory_parsing_controls(),
            *_alias_hygiene_controls(),
            *_parsing_guard_and_real_main_controls(),
            *_textual_mode_controls(),
            *_per_system_mode_controls(),
            selftest_real_ci_systems_loads_from_script_location(),
        ]
    finally:
        set_ci_systems_override(None)
    if not all(controls):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    print(f"{SCRIPT_NAME} --selftest: os {len(controls)} controles OK")


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    elif args and args[0] == "--compare":
        real_main(args[1:])
    elif args and args[0] == "--textual":
        textual_main(args[1:])
    elif args and args[0] == "--per-system":
        per_system_main(args[1:])
    else:
        fail(
            "usage: check_test_parity.py --compare <inv-linux> <inv-windows> <exceptions.txt> "
            "<aliases.txt> <TODO.md>  |  --textual <exceptions.txt> <aliases.txt> <TODO.md>  |  "
            "--per-system <exceptions.txt> <TODO.md> <slug>=<inventario> [...]  |  --selftest"
        )


# Set to True only by _selftest_entry_guard_control(), once its cases pass, as the first
# statement of the selftest entry. _check_selftest_ran() reads it after main() returns.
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

_GUARD_MESSAGE = ("check_test_parity.py: FALHOU: --selftest não rodou o selftest (o main não o despachou, "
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
    entries = [node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == "selftest_main"]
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
        ("não rodou", ["check_test_parity.py", "--selftest"], False, 1, _GUARD_MESSAGE + "\n"),
        ("rodou", ["check_test_parity.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["check_test_parity.py"], False, None, ""),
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
