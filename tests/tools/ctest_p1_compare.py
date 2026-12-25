#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# ctest_p1_compare.py - CI-SPLIT-PER-OS A5 etapa 3 (docs/plano-ci-split-per-os.md
# 4.8, P1 a P3 e regra 4; decisoes do CTO em D-A24, 29/09/2026): compara as 6
# rodadas de calibracao do ctest (r0 = serial, r1..r5 = paralelas), no MESMO
# SHA, lendo os artefatos `ctest-junit-<slug>-<modo>` baixados com
# `gh run download <run_id> -D <dir>` (um diretorio por rodada; cada artefato traz
# o JUnit e o ctest-show.json).
#
#   P1: por perna (sistema x modo), o CONJUNTO DE APROVADOS e' identico nas 6
#       rodadas. Diferenca reprova e o relatorio traz, para cada teste divergente,
#       o status e a DURACAO em cada rodada (o primeiro passo da investigacao e'
#       ler as duracoes do JUnit do teste divergente - nunca reexecutar).
#   P2: para cada teste, a maior duracao nas 5 rodadas paralelas (todas as pernas)
#       contra TIMEOUT/3 (TIMEOUT do json-v1; 120 s se nao tem). Quem nao tem folga
#       ganha, pela regra 4, TIMEOUT novo = 3 x maior duracao arredondado para CIMA em
#       multiplos de 30 s - nunca abaixo do TIMEOUT atual. So' RELATA (rc nao muda).
#   P3 (opcional, --jobs): duracao do passo "Testes (...)" de cada job, serial x pior
#       rodada paralela, lida das respostas de `gh api runs/<id>/jobs`. Ganho abaixo
#       de 50% REPROVA e a regua NAO se move (L-43): "P3 reprovado, ganho medido X%".
#
# Piso de varredura (GL-40): 0 pernas ou menos de 6 rodadas reprova.
#
# Usage:
#   ctest_p1_compare.py --rounds <r0> <r1> <r2> <r3> <r4> <r5> [--jobs <j0> ... <j5>]
#   ctest_p1_compare.py --selftest

import contextlib
import glob
import importlib.util
import json
import math
import os
import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ElementTree
from datetime import datetime

SCRIPT_NAME = "ctest_p1_compare.py"
ROUNDS = 6
GAIN_TARGET = 0.5
FIXTURES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fixtures")


def _load_aggregate():
    caminho = os.path.join(os.path.dirname(os.path.abspath(__file__)), "ctest_aggregate.py")
    spec = importlib.util.spec_from_file_location("glintfx_ctest_aggregate", caminho)
    modulo = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(modulo)
    return modulo


AGG = _load_aggregate()


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


def find_legs(round_dir, pulados=None, invalidos=None):
    """Pernas `ctest-junit-*` (diretorios) de uma rodada. Vinculo simbolico para DIRETORIO nao e' perna nova:
    e' pulado (nao entra no relatorio nem na contagem) e vai para `pulados`, que quem chama declara.
    Vinculo QUEBRADO, ou vinculo para ARQUIVO, com esse nome vai para `invalidos` como (nome, motivo): quem
    chama reprova nomeado (GL-40), nunca descarta calado. Um arquivo de verdade com esse nome nao e' perna
    (pre-existente, declarado no PR). Vinculo para arquivo DENTRO de uma perna continua sendo lido."""
    legs = []
    for d in sorted(os.listdir(round_dir)):
        if not d.startswith("ctest-junit-"):
            continue
        caminho = os.path.join(round_dir, d)
        if os.path.islink(caminho) and os.path.isdir(caminho):
            if pulados is not None:
                pulados.append(d)
            continue
        if os.path.islink(caminho) and not os.path.exists(caminho):
            if invalidos is not None:
                invalidos.append((d, "vinculo simbolico quebrado (nao aponta para pasta nem arquivo)"))
            continue
        if os.path.islink(caminho) and os.path.isfile(caminho):
            if invalidos is not None:
                invalidos.append((d, "vinculo simbolico para ARQUIVO (perna e' pasta, nao arquivo)"))
            continue
        if os.path.isdir(caminho):
            legs.append(d)
    return legs


def _one(pattern, root):
    achados = glob.glob(os.path.join(root, "**", pattern), recursive=True)
    return achados[0] if achados else None


def read_leg(round_dir, leg):
    """({nome: (status, duracao)}, {nome: timeout}) de uma perna numa rodada."""
    junit = _one("ctest-results-junit.xml", os.path.join(round_dir, leg))
    if junit is None:
        fail(f"{round_dir}/{leg}: ctest-results-junit.xml ausente")
    root = ElementTree.parse(junit).getroot()
    resultados = {}
    for case in root.iter("testcase"):
        status, _motivo = AGG.classify_case(case)
        try:
            duracao = float(case.get("time", "0"))
        except ValueError:
            duracao = 0.0
        resultados[case.get("name", "?")] = (status, duracao)
    timeouts = {}
    show = _one("ctest-show.json", os.path.join(round_dir, leg))
    if show is not None:
        with open(show, "r", encoding="utf-8") as handle:
            for teste in json.load(handle)["tests"]:
                for prop in teste.get("properties", []):
                    if prop["name"] == "TIMEOUT":
                        timeouts[teste["name"]] = float(prop["value"])
    return resultados, timeouts


def p1_errors(leg, por_rodada):
    """Diferencas no conjunto de aprovados entre as rodadas; devolve mensagens."""
    aprovados = [{n for n, (s, _d) in r.items() if s == "passou"} for r in por_rodada]
    uniao = set().union(*aprovados)
    divergentes = sorted(n for n in uniao if not all(n in a for a in aprovados))
    linhas = []
    for nome in divergentes:
        detalhe = " ".join(
            f"r{i}={por_rodada[i].get(nome, ('ausente', 0.0))[0]}/{por_rodada[i].get(nome, ('ausente', 0.0))[1]:.2f}s"
            for i in range(len(por_rodada))
        )
        linhas.append(f"P1 {leg}: {nome} nao e' aprovado em todas as rodadas - {detalhe} (investigar pelas duracoes; nunca reexecutar)")
    return linhas, len(aprovados[0])


def round_up_30(segundos):
    return int(math.ceil(segundos / 30.0) * 30)


def p2_report(maximos, timeouts):
    """[(nome, max, timeout_atual, timeout_novo|None)] dos testes sem folga (max >= TIMEOUT/3)."""
    fora = []
    for nome, maximo in sorted(maximos.items(), key=lambda kv: -kv[1]):
        atual = timeouts.get(nome, AGG.DEFAULT_TIMEOUT_S)  # fonte unica: ctest_aggregate.py
        if maximo >= atual / 3:
            novo = round_up_30(3 * maximo)
            fora.append((nome, maximo, atual, novo if novo > atual else None))
    return fora


# Passos que usam o grau de calibracao (I-1, CTO 29/09): so' os dois modos das pernas de
# calibracao. "Testes (ASan, rotulo unit)" e "Testes (Debug, suite inteira)" (Windows
# Sanitizer e Debug) sao passos de teste proprios, sem o grau, e reprovariam o P3 com 0%.
CALIBRATION_STEPS = ("Testes (compartilhado)", "Testes (estatico)")


def _step_seconds(job):
    for passo in job.get("steps", []):
        if passo.get("name", "") in CALIBRATION_STEPS:
            try:
                ini = datetime.fromisoformat(passo["started_at"].replace("Z", "+00:00"))
                fim = datetime.fromisoformat(passo["completed_at"].replace("Z", "+00:00"))
            except (KeyError, ValueError):
                return None
            return (fim - ini).total_seconds()
    return None


def p3_report(jobs_por_rodada):
    """([(job, serial, pior_paralelo, ganho)], erros)."""
    def por_nome(dados):
        return {j["name"]: _step_seconds(j) for j in dados["jobs"]}
    serial = por_nome(jobs_por_rodada[0])
    paralelos = [por_nome(d) for d in jobs_por_rodada[1:]]
    linhas, erros = [], []
    for job, s in sorted(serial.items()):
        if s is None:
            continue
        piores = [p.get(job) for p in paralelos if p.get(job) is not None]
        if not piores:
            erros.append(f"P3 {job}: sem passo de calibracao (Testes compartilhado/estatico) nas rodadas paralelas")
            continue
        pior = max(piores)
        ganho = 1 - pior / s if s > 0 else 0.0
        linhas.append((job, s, pior, ganho))
        if pior > s * GAIN_TARGET:
            erros.append(f"P3 reprovado, ganho medido {ganho * 100:.0f}% em {job} (serial {s:.0f} s, pior paralela {pior:.0f} s; alvo {int((1 - GAIN_TARGET) * 100)}%)")
    return linhas, erros


def compare(round_dirs, jobs_files=None):
    """(rc, linhas de relatorio, erros)."""
    if len(round_dirs) != ROUNDS:
        return 1, [], [f"{ROUNDS} rodadas esperadas (r0 serial + r1..r5 paralelas), recebi {len(round_dirs)}"]
    relatorio, erros = [], []
    legs_por_rodada = []
    for rd in round_dirs:
        pulados, invalidos = [], []
        legs_por_rodada.append(find_legs(rd, pulados, invalidos))
        for d, motivo in invalidos:
            erros.append(f"GL-40: perna {d} em {os.path.basename(rd)} e' {motivo}: reprova, nunca descartada em silencio")
        if pulados:
            relatorio.append(f"{os.path.basename(rd)}: {len(pulados)} vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo): {', '.join(pulados)}")
    legs = legs_por_rodada[0]
    if not legs:
        return 1, relatorio, erros + [f"varredura vazia: nenhuma perna `ctest-junit-*` em {round_dirs[0]} - GL-40"]
    maximos, timeouts = {}, {}
    for leg in legs:
        por_rodada = []
        for rd, legs_rd in zip(round_dirs, legs_por_rodada):
            if leg not in legs_rd:
                erros.append(f"{leg} ausente na rodada {rd}")
                break
            resultados, tos = read_leg(rd, leg)
            por_rodada.append(resultados)
            timeouts.update(tos)
        else:
            e, n = p1_errors(leg, por_rodada)
            erros.extend(e)
            relatorio.append(f"P1 {leg}: {n} aprovado(s) na rodada serial; conjunto {'IDENTICO' if not e else 'DIFERENTE'} nas {ROUNDS} rodadas")
            for r in por_rodada[1:]:
                for nome, (_s, d) in r.items():
                    maximos[nome] = max(maximos.get(nome, 0.0), d)
    fora = p2_report(maximos, timeouts)
    relatorio.append(f"P2: {len(maximos)} teste(s) medidos, {len(fora)} sem folga (max >= TIMEOUT/3)")
    for nome, maximo, atual, novo in fora:
        relatorio.append(
            f"P2 {nome}: max {maximo:.2f} s, TIMEOUT {atual:g} s -> "
            + (f"TIMEOUT novo {novo} s (regra 4: 3 x max, multiplo de 30 s)" if novo else "TIMEOUT atual ja cobre 3 x max (nao se baixa)")
        )
    if jobs_files:
        dados = []
        for caminho in jobs_files:
            with open(caminho, "r", encoding="utf-8") as handle:
                dados.append(json.load(handle))
        linhas, e3 = p3_report(dados)
        # Piso de varredura (GL-40): menos jobs medidos que pernas do P1 (ou zero) e' coleta
        # quebrada, nunca "P3 ok" (CALIBRATION_STEPS com nomes inexistentes passava calado).
        if len(linhas) < max(1, len(legs)):
            e3.append(
                f"P3: {len(linhas)} job(s) medido(s), menos que as {len(legs)} perna(s) do P1 - varredura vazia (GL-40), "
                f"coleta quebrada (o nome do passo de calibracao mudou?)"
            )
        relatorio.append(f"P3: {len(linhas)} job(s) com passo de calibracao (Testes compartilhado/estatico) medido")
        relatorio.extend(f"P3 {j}: serial {s:.0f} s, pior paralela {p:.0f} s, ganho {g * 100:.0f}%" for j, s, p, g in linhas)
        erros.extend(e3)
    return (1 if erros else 0), relatorio, erros


# --- selftest: rodadas REAIS de ctest (tests/tools/fixtures/p1_rounds) ---


def _rounds(variante):
    base = os.path.join(FIXTURES, "p1_rounds", variante)
    return [os.path.join(base, f"r{i}") for i in range(ROUNDS)]


def _tmp_selftest():
    """Diretorio temporario do selftest, em TMPDIR; some ao sair do bloco (context manager, sem rm proprio)."""
    return tempfile.TemporaryDirectory(prefix="p1-vinculo-selftest-", dir=os.environ.get("TMPDIR") or None)


def _copia_rodadas(variante, tmp):
    """Copia das 6 rodadas reais para `tmp` (a fixture nao e' alterada); devolve os caminhos da copia."""
    copias = []
    for origem in _rounds(variante):
        destino = os.path.join(tmp, os.path.basename(origem))
        shutil.copytree(origem, destino)
        copias.append(destino)
    return copias


def _check(nome, condicao, detalhe=""):
    print(f"selftest: {nome} {'OK' if condicao else 'FALHOU'}" + ("" if condicao else f" - {detalhe}"))
    return condicao


# SELFTEST-PULO-ENGOLE-VERDE (GL-40): caso que nao pode rodar aqui devolve SELFTEST_SKIPPED, nunca True.
SELFTEST_SKIPPED = object()


def _perna_ref(rodada):
    return sorted(d for d in os.listdir(rodada) if d.startswith("ctest-junit-"))[0]


def _caso_vinculo_dir():
    """SYMLINK-DIR: vinculo para o diretorio de uma perna nao vira perna nova nem infla a contagem, e e'
    declarado em cada uma das 6 rodadas (a varredura de pernas roda em todas)."""
    with _tmp_selftest() as tmp:
        rodadas = _copia_rodadas("ok", tmp)
        perna_ref = _perna_ref(rodadas[0])
        try:
            for rd in rodadas:
                os.symlink(perna_ref, os.path.join(rd, "ctest-junit-zz-dlink"), target_is_directory=True)
        except (OSError, NotImplementedError):
            return SELFTEST_SKIPPED
        rc, rel, erros = compare(rodadas)
    texto = "\n".join(rel)
    declarado = "vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)"
    ok = rc == 0 and "P1 ctest-junit-zz-dlink" not in texto and texto.count(declarado) == ROUNDS
    return ok, texto + str(erros)


def _caso_vinculo_arquivo():
    """SYMLINK-ARQUIVO: o JUnit de uma perna que e' vinculo para arquivo continua lido (a perna conta)."""
    with _tmp_selftest() as tmp:
        rodadas = _copia_rodadas("ok", tmp)
        perna_ref = _perna_ref(rodadas[0])
        junit = _one("ctest-results-junit.xml", os.path.join(rodadas[0], perna_ref))
        try:
            os.replace(junit, junit + ".real")
            os.symlink(os.path.basename(junit) + ".real", junit)
        except (OSError, NotImplementedError):
            return SELFTEST_SKIPPED
        try:
            rc, rel, erros = compare(rodadas)
        except SystemExit as exc:  # fail() do leitor: o controle registra FALHOU, nao derruba o --selftest
            rc, rel, erros = 1, [], [f"leitor saiu com {exc.code}"]
    texto = "\n".join(rel)
    return rc == 0 and f"P1 {perna_ref}: " in texto and "IDENTICO" in texto, texto + str(erros)


def _caso_vinculo_quebrado():
    """VINCULO-QUEBRADO: vinculo simbolico QUEBRADO com nome ctest-junit-* reprova nomeado (GL-40); nunca some calado."""
    with _tmp_selftest() as tmp:
        rodadas = _copia_rodadas("ok", tmp)
        try:
            for rd in rodadas:
                os.symlink("nao-existe-perna", os.path.join(rd, "ctest-junit-zz-quebrado"))
        except (OSError, NotImplementedError):
            return SELFTEST_SKIPPED
        rc, rel, erros = compare(rodadas)
    texto = "\n".join(rel)
    ok = rc == 1 and any("ctest-junit-zz-quebrado" in e and "GL-40" in e for e in erros) and "P1 ctest-junit-zz-quebrado" not in texto
    return ok, texto + str(erros)


def _caso_vinculo_arquivo_com_nome():
    """VINCULO-ARQUIVO-COM-NOME: vinculo para ARQUIVO com nome ctest-junit-* nao e' perna (perna e' pasta):
    reprova nomeado (GL-40); nao e' lido como perna e nao some calado."""
    with _tmp_selftest() as tmp:
        rodadas = _copia_rodadas("ok", tmp)
        try:
            for rd in rodadas:
                alvo = os.path.join(rd, "zz-alvo.txt")
                with open(alvo, "w", encoding="utf-8") as f:
                    f.write("nao e pasta\n")
                os.symlink("zz-alvo.txt", os.path.join(rd, "ctest-junit-zz-arq"))
        except (OSError, NotImplementedError):
            return SELFTEST_SKIPPED
        rc, rel, erros = compare(rodadas)
    texto = "\n".join(rel)
    ok = rc == 1 and any("ctest-junit-zz-arq" in e and "GL-40" in e and "ARQUIVO" in e for e in erros) \
        and "P1 ctest-junit-zz-arq" not in texto
    return ok, texto + str(erros)


VINCULO_CASOS = (
    ("SYMLINK-DIR: vinculo para diretorio de perna nao duplica a perna nem infla a contagem, e e' declarado em cada rodada", _caso_vinculo_dir),
    ("SYMLINK-ARQUIVO: JUnit de perna que e' vinculo para arquivo continua lido (perna conta, rc 0)", _caso_vinculo_arquivo),
    ("VINCULO-QUEBRADO: vinculo quebrado com nome ctest-junit-* reprova nomeado (GL-40), nunca some calado", _caso_vinculo_quebrado),
    ("VINCULO-ARQUIVO-COM-NOME: vinculo para arquivo com nome ctest-junit-* reprova nomeado (GL-40)", _caso_vinculo_arquivo_com_nome),
)


def _registra_vinculos(controles):
    """Roda os casos de vinculo. Caso que pulou vai so' para a linha PULADO (nao conta como OK, nunca vira True)."""
    resultados = []
    for nome, caso in VINCULO_CASOS:
        try:
            res = caso()
        except OSError as exc:  # p.ex. TMPDIR somente leitura: falha nomeada, nunca traceback
            res = (False, f"diretorio temporario indisponivel: {exc}")
        resultados.append((nome, res))
        if res is SELFTEST_SKIPPED:
            print(f"selftest: {nome} PULADO (sem privilegio para vinculo simbolico, declarado)")
        else:
            ok, detalhe = res
            controles.append(_check(nome, ok, detalhe))
    return resultados


def _vinculos_reprovam(resultados):
    """Num posix, todos os casos de vinculo pulados reprovam o --selftest. Fora de posix, nao."""
    return os.name == "posix" and all(res is SELFTEST_SKIPPED for _nome, res in resultados)


@contextlib.contextmanager
def _symlink_recusado():
    """Injeta a recusa do SO: os.symlink levanta OSError; a original volta no finally, sempre."""
    original = os.symlink

    def recusa(*_args, **_kwargs):
        raise OSError("recusa injetada pelo selftest")

    os.symlink = recusa
    try:
        yield
    finally:
        os.symlink = original


def _caso_recusa_injetada():
    """VINCULO-RECUSADO: com o SO recusando vinculo, cada caso devolve SELFTEST_SKIPPED (nunca True) e o veredito
    reprova num posix (e so' la)."""
    lista = []
    with _symlink_recusado():
        resultados = _registra_vinculos(lista)
    todos_pulados = all(res is SELFTEST_SKIPPED for _nome, res in resultados)
    return todos_pulados and lista == [] and _vinculos_reprovam(resultados) == (os.name == "posix")


TIMEOUT_FILHO_S = 120  # tempo maximo do processo filho do controle de recusa (a mensagem usa a mesma constante)
VEREDITO_FILHO = "VINCULO-RECUSADO-NUM-POSIX: todos os controles de vinculo pularam num posix (reprova)"


def _filho_reprovou_pelo_vinculo(rc, saida, erro):
    """Causa do filho: sai com rc 1, declara o controle omitido, e a linha do veredito dos vinculos esta
    na saida, sem nenhum controle FALHOU nem Traceback. Outra causa de rc 1 reprova o pai."""
    texto = saida + erro
    return rc == 1 and "omitido no processo filho" in saida and VEREDITO_FILHO in texto \
        and "FALHOU" not in texto and "Traceback" not in texto


def _caso_veredito_filho():
    """VEREDITO-FILHO (negativo): so' a causa dos vinculos passa; outra causa, rc 0 ou saida sem o veredito reprova."""
    causa = _filho_reprovou_pelo_vinculo(1, "omitido no processo filho\n", VEREDITO_FILHO + "\n")
    outra = _filho_reprovou_pelo_vinculo(1, "omitido no processo filho\nselftest OUTRA: FALHOU - x\n", VEREDITO_FILHO + "\n")
    rc_zero = _filho_reprovou_pelo_vinculo(0, "omitido no processo filho\n", VEREDITO_FILHO + "\n")
    sem_veredito = _filho_reprovou_pelo_vinculo(1, "omitido no processo filho\n", "Traceback (x)\n")
    return causa and not outra and not rc_zero and not sem_veredito


def _caso_reprova_selftest_sob_recusa():
    """VINCULO-RECUSADO-NUM-POSIX: roda o --selftest deste arquivo num processo filho, com os.symlink recusado.
    `python -I` mantem o cwd fora do sys.path (um json.py ali nao entra). O filho recebe a flag
    --filho-sem-recursao e nao registra este controle. Num posix tem de sair com rc 1 e nomear o veredito;
    timeout e' falha nomeada. Fora de posix o controle se declara PULADO."""
    if os.name != "posix":
        return SELFTEST_SKIPPED
    if "--filho-sem-recursao" in sys.argv:  # barreira: um filho nunca abre outro filho (falha nomeada, sem spawn)
        print("VINCULO-RECUSADO-NUM-POSIX: recursao barrada no processo filho (FALHA)")
        return False
    codigo = (
        "import os, runpy, sys\n"
        "def _recusa(*_a, **_k):\n"
        "    raise OSError('recusa injetada pelo selftest')\n"
        "os.symlink = _recusa\n"
        "sys.argv = [sys.argv[1], '--selftest', '--filho-sem-recursao']\n"
        "runpy.run_path(sys.argv[0], run_name='__main__')\n"
    )
    try:
        proc = subprocess.run([sys.executable, "-I", "-c", codigo, os.path.abspath(__file__)],
                              capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=TIMEOUT_FILHO_S)
    except subprocess.TimeoutExpired:
        print(f"VINCULO-RECUSADO-NUM-POSIX: o filho do --selftest nao terminou em {TIMEOUT_FILHO_S} s (FALHA nomeada, nunca pulada)")
        return False
    return _filho_reprovou_pelo_vinculo(proc.returncode, proc.stdout, proc.stderr)


def selftest_main(filho=False):
    _selftest_entry_guard_control()
    if not os.path.isdir(os.path.join(FIXTURES, "p1_rounds", "ok")):
        fail(f"fixtures ausentes em {FIXTURES}/p1_rounds - varredura vazia (GL-40)")
    controles = []
    rc, rel, erros = compare(_rounds("ok"))
    texto = "\n".join(rel)
    controles.append(_check("P1: 6 rodadas reais identicas passam", rc == 0 and "IDENTICO" in texto, f"{rc} {erros} {rel}"))
    controles.append(_check("P2: o teste de TIMEOUT 3 (2 s) ganha teto novo pela regra 4 (3 x 2 = 6 s -> 30 s)",
                            "P2 lento_timeout_apertado" in texto and "TIMEOUT novo 30 s" in texto, texto))
    controles.append(_check("P2: os testes com folga (rapido) nao sao listados", "P2 rapido" not in texto, texto))
    rc, rel, erros = compare(_rounds("diverge"))
    controles.append(_check("P1: um teste que falha SO' na rodada r3 reprova, com status e duracao por rodada",
                            rc == 1 and any("flaky" in e and "r3=" in e and "r0=passou" in e for e in erros), str(erros)))
    rc, rel, erros = compare(_rounds("diverge_serial"))
    controles.append(_check("P1: a divergencia so' na rodada SERIAL (r0) tambem reprova (r0 entra no conjunto)",
                            rc == 1 and any("flaky" in e and "r0=falhou" in e for e in erros), str(erros)))
    anterior = AGG.DEFAULT_TIMEOUT_S
    AGG.DEFAULT_TIMEOUT_S = 3.0
    try:
        _rc, rel, _e = compare(_rounds("ok"))
    finally:
        AGG.DEFAULT_TIMEOUT_S = anterior
    controles.append(_check("P2: o TIMEOUT padrao decide (DEFAULT_TIMEOUT_S=3.0 lista 'medio', 1 s, sem TIMEOUT proprio)",
                            "P2 medio" in "\n".join(rel), "\n".join(rel)))
    rc, rel, erros = compare(_rounds("serial_diferente"))
    texto = "\n".join(rel)
    controles.append(_check("P2 usa so' as rodadas PARALELAS (serial_lento: 3 s na serial, 1 s nas paralelas, TIMEOUT 5)",
                            rc == 0 and "P2 serial_lento" not in texto, texto + str(erros)))
    controles.append(_check("estrutura: menos de 6 rodadas reprova", compare(_rounds("ok")[:5])[0] == 1))
    controles.append(_check("varredura vazia: rodada sem pernas reprova", compare([FIXTURES] * ROUNDS)[0] == 1))
    # P3 com 0 jobs medidos e' varredura vazia (GL-40): CALIBRATION_STEPS com nomes inexistentes
    # NAO pode passar calado; e menos jobs que pernas do P1 tambem reprova.
    jobs_real = os.path.join(FIXTURES, "rerun_guard", "run36523231561_attempt1_jobs.json")
    global CALIBRATION_STEPS
    anteriores = CALIBRATION_STEPS
    CALIBRATION_STEPS = ("passo que nao existe",)
    try:
        rc_vazio, _r, erros_vazio = compare(_rounds("ok"), [jobs_real] * ROUNDS)
    finally:
        CALIBRATION_STEPS = anteriores
    controles.append(_check("P3: 0 jobs medidos (nomes de passo inexistentes) REPROVA, varredura vazia",
                            rc_vazio == 1 and any("varredura vazia" in e and "P3" in e for e in erros_vazio), str(erros_vazio)))
    rc_ok3, rel3, erros3 = compare(_rounds("ok"), [jobs_real] * ROUNDS)
    controles.append(_check("P3: jobs medidos >= pernas do P1 nao dispara o piso (o P3 reprova so' pelo ganho 0%)",
                            not any("varredura vazia" in e for e in erros3), str(erros3)))
    resultados_vinculo = _registra_vinculos(controles)
    controles.append(_check("VEREDITO-FILHO: so' a causa dos vinculos aceita o filho; outra causa de rc 1 reprova o pai",
                            _caso_veredito_filho()))
    controles.append(_check("VINCULO-RECUSADO: com o SO recusando vinculo, cada caso pula com SELFTEST_SKIPPED (nunca True) e o veredito reprova num posix",
                            _caso_recusa_injetada()))
    if filho:
        print("selftest: VINCULO-RECUSADO-NUM-POSIX omitido no processo filho (declarado: o filho nao se chama de novo)")
    else:
        res = _caso_reprova_selftest_sob_recusa()
        if res is SELFTEST_SKIPPED:
            print("selftest: VINCULO-RECUSADO-NUM-POSIX PULADO (fora de posix, declarado)")
        else:
            controles.append(_check("VINCULO-RECUSADO-NUM-POSIX: o --selftest inteiro com o SO recusando vinculo reprova (rc 1, nomeado)", res))
    if _vinculos_reprovam(resultados_vinculo):
        print("VINCULO-RECUSADO-NUM-POSIX: todos os controles de vinculo pularam num posix (reprova)", file=sys.stderr)
        sys.exit(1)
    controles.extend(_selftest_p3())
    if not all(controles):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    print(f"{SCRIPT_NAME} --selftest: os {len(controles)} controles OK")


def _selftest_p3():
    """P3 sobre a resposta REAL de `gh api runs/36523231561/attempts/1/jobs` (fixture do
    rerun_guard); a rodada 'paralela' mais rapida e' uma MUTACAO (tempos do passo Testes
    reduzidos a 40%)."""
    caminho = os.path.join(FIXTURES, "rerun_guard", "run36523231561_attempt1_jobs.json")
    with open(caminho, "r", encoding="utf-8") as handle:
        real = json.load(handle)
    linhas, erros = p3_report([real] * ROUNDS)
    saida = [_check("P3: rodada paralela igual a serial (ganho 0%) reprova citando o ganho medido",
                    any("ganho medido 0%" in e for e in erros), str(erros))]
    rapido = json.loads(json.dumps(real))
    for job in rapido["jobs"]:
        for passo in job["steps"]:
            if passo["name"].startswith("Testes ("):
                ini = datetime.fromisoformat(passo["started_at"].replace("Z", "+00:00"))
                fim = datetime.fromisoformat(passo["completed_at"].replace("Z", "+00:00"))
                passo["completed_at"] = (ini + (fim - ini) * 0.4).isoformat().replace("+00:00", "Z")
    linhas, erros = p3_report([real] + [rapido] * (ROUNDS - 1))
    saida.append(_check("P3: paralela a 40% da serial (ganho 60%) passa", not erros and linhas, str(erros)))
    # I-1 (CTO 29/09): so' "Testes (compartilhado)" e "Testes (estatico)" usam o grau de
    # calibracao; "Testes (ASan, rotulo unit)" e "Testes (Debug, suite inteira)" (Windows
    # Sanitizer e Debug) nao entram - com os dados REAIS da API reprovariam com 0% de ganho.
    linhas0, erros0 = p3_report([real] * ROUNDS)
    citados = " ".join(erros0) + " " + str(linhas0)
    saida.append(_check("P3 I-1: Windows Sanitizer e Debug (passos de teste proprios) NAO entram no universo",
                        "Sanitizer" not in citados and "Debug" not in citados, citados[:300]))
    saida.append(_check("P3 I-1: os jobs de calibracao (Testes compartilhado/estatico) entram",
                        bool(linhas0) and all(("compartilhado" in j or "estatico" in j) for j, *_ in linhas0), str(linhas0)))
    lento_so_nos_outros = json.loads(json.dumps(rapido))
    for job in lento_so_nos_outros["jobs"]:
        for passo in job["steps"]:
            if passo["name"] in ("Testes (ASan, rotulo unit)", "Testes (Debug, suite inteira)"):
                ini = datetime.fromisoformat(passo["started_at"].replace("Z", "+00:00"))
                passo["completed_at"] = (ini + __import__("datetime").timedelta(hours=1)).isoformat().replace("+00:00", "Z")
    _l, erros_x = p3_report([real] + [lento_so_nos_outros] * (ROUNDS - 1))
    saida.append(_check("P3 I-1: passos Sanitizer/Debug LENTOS nas paralelas nao reprovam o P3 (fora do universo)", not erros_x, str(erros_x)))
    return saida


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main(filho="--filho-sem-recursao" in args)
        return
    if not args or args[0] != "--rounds":
        fail("usage: ctest_p1_compare.py --rounds <r0> ... <r5> [--jobs <j0> ... <j5>]  |  --selftest")
    resto = args[1:]
    jobs = None
    if "--jobs" in resto:
        i = resto.index("--jobs")
        resto, jobs = resto[:i], resto[i + 1:]
    rc, relatorio, erros = compare(resto, jobs)
    print("\n".join(relatorio))
    for erro in erros:
        print(f"{SCRIPT_NAME}: {erro}", file=sys.stderr)
    sys.exit(rc)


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
        print("ctest_p1_compare.py: FALHOU: --selftest não rodou o selftest (o main não o despachou, "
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

    script = "ctest_p1_compare.py"
    cases = (
        ("não rodou", [script, "--selftest"], False, 1,
         "ctest_p1_compare.py: FALHOU: --selftest não rodou o selftest (o main não o despachou, "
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
