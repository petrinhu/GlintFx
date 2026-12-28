#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# ctest_aggregate.py - CI-SPLIT-PER-OS A2 (achados 4 e A1 da revisao do
# CTO, 29/09/2026): o resultado agregado de um job de ctest, MEDIDO da
# mesma forma nos dois sistemas (GL-04), por STATUS.
#
# HISTORICO DOS DOIS DEFEITOS (nao repetir):
#   1. `executados=$declarados` no ci.yml: a checagem `executados !=
#      declarados` era uma tautologia e um teste pulado passava calado.
#   2. A primeira medicao real contava as linhas "K/N Testing:" do
#      LastTest.log - mas o ctest REAL grava "Testing:" e "Test Passed."
#      tambem para teste Skipped (SKIP_RETURN_CODE) e Disabled, entao
#      pulado e desligado eram contados como "passou" (8 a 9 Skipped por
#      perna Linux e 2 por perna Windows no run 36202987723). O fixture
#      que o autoteste usava foi ESCRITO A MAO no formato que a
#      implementacao supunha - por isso o defeito nunca apareceu no
#      autoteste. Este autoteste usa arquivos GERADOS por ctest real (ver
#      tests/tools/fixtures/ctest_probe/ e a receita mais abaixo).
#
# FONTE DA MEDICAO: `ctest --output-junit <builddir>/ctest-results-
# junit.xml` (passo "Testes" do ci.yml, igual nos dois sistemas). Cada
# <testcase> vira exatamente um status:
#   falhou    - tem <failure> ou <error>;
#   pulou     - tem <skipped> (SKIP_RETURN_CODE);
#   desligado - status="disabled" (DISABLED TRUE);
#   passou    - qualquer outro.
# "declarados" e' o rodape "Total Tests: N" do `ctest -N` (L-45).
#
# "executados" = passou + falhou de verdade; "nao_rodou" = notrun contado como falha.
#
# Reprova se: declarados == 0 (varredura vazia, GL-40); JUnit ausente ou
# ilegivel; casos no JUnit != declarados (caso nao reportado = pulado
# calado); qualquer teste DESLIGADO; qualquer falha. Teste PULADO nao
# reprova (e' legitimo, ex.: sem GPU), mas e' impresso a parte e NUNCA
# entra em "passaram". Sempre imprime as seis contagens.
#
# Receita dos fixtures (cmake 4.3.0, 29/09/2026): projeto `project(probe
# NONE) enable_testing()` com add_test(NAME passa COMMAND sh -c "exit 0"),
# add_test(NAME pula77 COMMAND sh -c "exit 77") + SKIP_RETURN_CODE 77,
# add_test(NAME desligado ...) + DISABLED TRUE e add_test(NAME falha
# COMMAND sh -c "exit 1"); `ctest --output-junit x.xml` e `ctest -N`. Os
# quatro fixtures usam subconjuntos desses casos (mixed = os quatro).
#
# Usage:
#   ctest_aggregate.py --builddir <dir> --inventory <parity_inventory.txt>
#   ctest_aggregate.py --selftest

import os
import json
import re
import sys
import tempfile
import xml.etree.ElementTree as ElementTree

SCRIPT_NAME = "ctest_aggregate.py"
JUNIT_NAME = "ctest-results-junit.xml"
TOP_DURATIONS = 25
HEAVY_LIMIT_S = 40.0  # regua ABSOLUTA de pesados (regra 1, so AVISA desde 24/12/2026, REGUA-40S-DECLARADA): duracao do JUnit, sem olhar o TIMEOUT
DEFAULT_TIMEOUT_S = 120.0  # DART_TESTING_TIMEOUT: vale quando o teste nao tem TIMEOUT proprio
# Interruptor da REGRA 2 (folga do P2). A LISTA (duracao > TIMEOUT/3) e' impressa sempre. A
# REPROVACAO e' so' acima de TIMEOUT/FOLGA_REPROVA_FATOR (correcao do CTO, 29/09: com /3 a
# folga ficaria em ~11% pela regra 4, abaixo da variacao entre runners). None = nao reprova
# (etapa 2); a etapa 3 passa a 2 DEPOIS de aplicada a regra 4 aos TIMEOUTs medidos. Constante no
# codigo, nao flag de CLI, citada no plano 4.8 (item 4b).
FOLGA_REPROVA_FATOR = None
NESTED_LOCK = "glintfx_nested_build"
FIXTURES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fixtures", "ctest_probe")

_TOTAL_RE = re.compile(r"Total Tests: (\d+)")


def read_text(path):
    try:
        with open(path, "r", encoding="utf-8", errors="replace") as handle:
            return handle.read()
    except OSError:
        return None


def parse_declared(inventory_path):
    inventory = read_text(inventory_path)
    if inventory is None or not _TOTAL_RE.search(inventory):
        return None, (
            f"rodape 'Total Tests: N' nao encontrado em {inventory_path} - ctest -N nao terminou "
            f"de escrever, ou o formato mudou (GODS_LAWS.md GL-40)"
        )
    return int(_TOTAL_RE.search(inventory).group(1)), None


# Unico <skipped> que e' PULO de verdade (SKIP_RETURN_CODE=<n> ou
# SKIP_REGULAR_EXPRESSION). Qualquer outro <skipped> (status="notrun") -
# "Unable to find executable", "Required Files Missing", "Fixture
# dependency failed" - o ctest conta como FAILED (A4, CTO 29/09).
_TRUE_SKIP_RE = re.compile(r"^(?:SKIP_RETURN_CODE=\d+|SKIP_REGULAR_EXPRESSION_MATCHED)$")


def classify_case(case):
    """(status, motivo) - motivo so' quando um notrun conta como falha."""
    if case.find("failure") is not None or case.find("error") is not None:
        return "falhou", None
    skipped = case.find("skipped")
    if skipped is not None:
        mensagem = skipped.get("message", "")
        if _TRUE_SKIP_RE.match(mensagem):
            return "pulou", None
        return "falhou", f"{case.get('name')}: notrun '{mensagem or '<sem mensagem>'}' (o ctest conta como FAILED)"
    if case.get("status") == "disabled":
        return "desligado", None
    return "passou", None


def parse_junit(junit_path):
    """({status: n}, motivos, erro, duracoes) - erro e' None quando o JUnit foi lido;
    motivos = por que cada notrun contou como falha; duracoes = [(nome, segundos)]
    (A5: as medidas reais que calibram TIMEOUT e PROCESSORS sob --parallel)."""
    text = read_text(junit_path)
    if text is None:
        return None, [], f"{junit_path} ausente - o passo 'Testes' nao rodou ate o fim (ou nao usou --output-junit)", []
    try:
        root = ElementTree.fromstring(text)
    except ElementTree.ParseError as exc:
        return None, [], f"{junit_path} ilegivel ({exc})", []
    counts = {"passou": 0, "falhou": 0, "pulou": 0, "desligado": 0}
    motivos = []
    duracoes = []
    for case in root.iter("testcase"):
        status, motivo = classify_case(case)
        counts[status] += 1
        if motivo:
            motivos.append(motivo)
        try:
            duracoes.append((case.get("name", "?"), float(case.get("time", "0"))))
        except ValueError:
            pass
    return counts, motivos, None, duracoes


def verdict(declared, counts, errors, motivos=()):
    """Lista de causas de reprovacao (vazia = aprovado)."""
    problems = list(errors)
    if declared == 0:
        problems.append("piso de varredura vazia (GODS_LAWS.md GL-40): 'ctest -N' nao registrou teste nenhum")
    if declared is not None and counts is not None:
        total = sum(counts.values())
        if total != declared:
            problems.append(
                f"casos no JUnit ({total}) != declarados ({declared}) - teste declarado que nao "
                f"foi reportado (pulado calado)"
            )
    if counts is not None and counts["desligado"] > 0:
        problems.append(f"{counts['desligado']} teste(s) DESLIGADO(S) (DISABLED) - teste desligado nao conta como passou")
    if counts is not None and counts["falhou"] > 0:
        problems.append(f"{counts['falhou']} teste(s) falharam")
    problems.extend(f"notrun contado como falha - {m}" for m in motivos)
    return problems


def _props_of(testes, nome):
    return {p["name"]: p["value"] for p in testes.get(nome, {}).get("properties", [])}


def _load_tests_json(tests_json_path):
    """(testes_por_nome, erro)."""
    texto = read_text(tests_json_path)
    if texto is None:
        return None, f"{tests_json_path} ausente - sem `ctest --show-only=json-v1` nao se cruzam as duracoes com os trincos"
    try:
        return {t["name"]: t for t in json.loads(texto)["tests"]}, None
    except (ValueError, KeyError, TypeError) as exc:
        return None, f"{tests_json_path} ilegivel como json-v1 do ctest ({exc})"


def heavy_offenders(testes, duracoes, limite):
    """REGRA 1 (REGUA-40S-DECLARADA, CTO 24/12/2026): AVISO, nao reprova. Devolve [(nome, segundos)]
    dos testes acima da regua ABSOLUTA de `limite` segundos (duracao medida no JUnit, SEM olhar o
    TIMEOUT) sem RESOURCE_LOCK glintfx_nested_build nem PROCESSORS > 1 no json-v1. A lista de
    pesados e' lida do proprio ctest, nunca escrita a mao."""
    fora = []
    for nome, segundos in duracoes:
        if segundos <= limite:
            continue
        props = _props_of(testes, nome)
        travado = NESTED_LOCK in (props.get("RESOURCE_LOCK") or [])
        try:
            paralelo = int(props.get("PROCESSORS", 1)) > 1
        except (TypeError, ValueError):
            paralelo = False
        if not (travado or paralelo):
            fora.append((nome, segundos))
    return fora


def slack_offenders(testes, duracoes):
    """REGRA 2 (folga do P2): [(nome, duracao, timeout)] com duracao > TIMEOUT/3, o TIMEOUT
    lido do proprio teste no json-v1 (120 s quando nao tem)."""
    fora = []
    for nome, segundos in duracoes:
        props = _props_of(testes, nome)
        try:
            timeout = float(props["TIMEOUT"]) if "TIMEOUT" in props else DEFAULT_TIMEOUT_S
        except (TypeError, ValueError):
            timeout = DEFAULT_TIMEOUT_S
        if segundos > timeout / 3:
            fora.append((nome, segundos, timeout))
    return fora


# E3 Ordem B, item (d): nome de teste do `ctest -N` ("  Test  #n: nome").
_NOME_TESTE_RE = re.compile(r"^\s*Test\s+#\d+:\s+(\S+)\s*$", re.MULTILINE)


def junit_names(junit_path):
    """Nomes de todo <testcase> do JUnit, em qualquer status (None se ilegivel)."""
    text = read_text(junit_path)
    if text is None:
        return None
    try:
        root = ElementTree.fromstring(text)
    except ElementTree.ParseError:
        return None
    return {case.get("name", "") for case in root.iter("testcase")}


def verificar_lista(lista_path, inventory_path, junit_path, declared):
    """--lista (E3 Ordem B, item d): o JUnit tem de reportar exatamente lista & inventario, e o rodape
    'Total Tests' do inventario filtrado tem de ser o tamanho desse conjunto. Devolve as causas (vazia = ok)."""
    lista_txt = read_text(lista_path)
    inv_txt = read_text(inventory_path)
    if lista_txt is None:
        return [f"--lista ilegivel: {lista_path}"]
    if inv_txt is None:
        return [f"inventario ilegivel para --lista: {inventory_path}"]
    lista = {linha.strip() for linha in lista_txt.splitlines() if linha.strip()}
    inventario = set(_NOME_TESTE_RE.findall(inv_txt))
    esperados = lista & inventario
    reportados = junit_names(junit_path)
    if reportados is None:
        return [f"{junit_path} ausente ou ilegivel - --lista nao tem o que conferir"]
    print(f"lista {len(lista)}; inventario {len(inventario)}; esperados {len(esperados)}; reportados {len(reportados)}")
    problems = []
    faltaram = sorted(esperados - reportados)
    sobraram = sorted(reportados - esperados)
    if faltaram or sobraram:
        problems.append(f"JUnit diverge da lista: faltaram {faltaram or '-'}; sobraram {sobraram or '-'}")
    if declared is not None and declared != len(esperados):
        problems.append(f"Total Tests do filtrado ({declared}) != tamanho de lista & inventario ({len(esperados)})")
    return problems


def tudo_fora(lista_path, tests_json, fora):
    """How many tests the list has when every one of them carries a label that the leg leaves out (`ctest -LE`); else 0."""
    lista = {linha.strip() for linha in (read_text(lista_path) or "").splitlines() if linha.strip()}
    testes, _erro = _load_tests_json(tests_json)
    fora_da_perna = {n for n in lista if any(re.search(fora, r) for r in _props_of(testes or {}, n).get("LABELS", []))}
    return len(lista) if fora_da_perna == lista else 0


def run(builddir, inventory_path, junit_path=None, tests_json=None, heavy_limit=None, paralelismo=None, lista_path=None, fora=None):
    junit_path = junit_path or os.path.join(builddir, JUNIT_NAME)
    declared, declared_error = parse_declared(inventory_path)
    counts, motivos, junit_error, duracoes = parse_junit(junit_path)
    errors = [e for e in (declared_error, junit_error) if e]
    shown = "?" if declared is None else declared
    c = counts or {"passou": 0, "falhou": 0, "pulou": 0, "desligado": 0}
    # "executados" = os que o ctest de fato RODOU (passou + falhou de verdade);
    # notrun contado como falha (sem executavel, arquivo faltando, dependencia
    # de fixture) nunca executou e sai a parte em "nao_rodou" (C3, CTO 29/09:
    # rotulo que nao correspondia ao conteudo).
    nao_rodou = len(motivos)
    print(
        f"declarados: {shown}, executados: {c['passou'] + c['falhou'] - nao_rodou}, passaram: {c['passou']}, "
        f"falharam: {c['falhou']}, pulados: {c['pulou']}, desligados: {c['desligado']}, nao_rodou: {nao_rodou}"
    )
    if duracoes:
        maiores = sorted(duracoes, key=lambda d: -d[1])[:TOP_DURATIONS]
        print("duracoes (maiores primeiro, s): " + " ".join(f"{n}={t:.2f}" for n, t in maiores))
        print(f"soma dos tempos: {sum(t for _n, t in duracoes):.1f} s")
    if lista_path and tests_json and fora and declared == 0 and counts is None:
        quantos = tudo_fora(lista_path, tests_json, fora)
        if quantos:
            print(f"agregado PULADO: os {quantos} teste(s) da lista tem rotulo fora desta perna (-LE {fora}); outra perna os roda")
            return 0
    problems = verdict(declared, counts, errors, motivos)
    if lista_path is not None:
        problems.extend(verificar_lista(lista_path, inventory_path, junit_path, declared))
    if tests_json is not None:
        testes, erro_json = _load_tests_json(tests_json)
        if erro_json:
            problems.append(erro_json)
        else:
            grau = os.environ.get("GLINTFX_PARALELISMO", "") if paralelismo is None else paralelismo
            n_proc = sum(1 for t in testes.values() if "PROCESSORS" in _props_of(testes, t["name"]))
            n_lock = sum(1 for t in testes.values() if "RESOURCE_LOCK" in _props_of(testes, t["name"]))
            # Linha de escopo do plano 4.8, SEMPRE impressa; o grau vem do passo "Testes"
            # (GLINTFX_PARALELISMO, gravado em $GITHUB_ENV) e ausente reprova.
            print(f"testes: {len(testes)}, com PROCESSORS: {n_proc}, com RESOURCE_LOCK: {n_lock}, paralelismo: {grau or '?'}")
            if not grau:
                problems.append("GLINTFX_PARALELISMO ausente - o passo 'Testes' nao gravou o grau (linha de escopo do plano 4.8)")
            limite = HEAVY_LIMIT_S if heavy_limit is None else heavy_limit
            pesados = heavy_offenders(testes, duracoes, limite)
            # REGRA 1 (REGUA-40S-DECLARADA, CTO 24/12/2026): so' AVISA, nao reprova. A linha sai
            # SEMPRE (GL-40, inclusive com zero); com nome, o ::warning:: do CI repete a mesma linha.
            linha = (
                f"regua de pesados (regra 1, so aviso): {len(pesados)} teste(s) acima de {limite:g} s "
                f"sem RESOURCE_LOCK {NESTED_LOCK} nem PROCESSORS"
                + (": " + ", ".join(f"{n} ({s:.1f} s)" for n, s in sorted(pesados, key=lambda p: -p[1])) if pesados else "")
            )
            print(linha)
            if pesados:
                print("::warning::" + linha)
            folga = slack_offenders(testes, duracoes)
            # SEMPRE impressa, inclusive com zero (GL-40).
            print(
                f"folga P2: {len(folga)} teste(s) acima de TIMEOUT/3"
                + (": " + " ".join(f"{n}={t:.1f}/{to:g}" for n, t, to in sorted(folga, key=lambda f: -f[1])) if folga else "")
            )
            if FOLGA_REPROVA_FATOR:
                problems.extend(
                    f"teste {n} levou {t:.1f} s (> TIMEOUT/{FOLGA_REPROVA_FATOR} = {to / FOLGA_REPROVA_FATOR:g} s) - folga do P2"
                    for n, t, to in folga if t > to / FOLGA_REPROVA_FATOR
                )
    for problem in problems:
        print(f"{SCRIPT_NAME}: {problem}", file=sys.stderr)
    return 1 if problems else 0


# --- selftest: arquivos GERADOS por ctest real ------------------------


def _fixture(name):
    return os.path.join(FIXTURES, name)


def _capture(runner):
    import contextlib
    import io

    buffer = io.StringIO()
    with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
        rc = runner()
    return rc, buffer.getvalue()


def _case(name, expect_rc, junit, inventory, expect_text=(), junit_text=None, tests_json=None, heavy_limit=None, proibido=(), paralelismo="1", lista=None):
    """Roda `run` contra fixtures reais. `junit_text` substitui o conteudo do
    JUnit (mutante feito sobre o arquivo REAL)."""
    import tempfile

    with tempfile.TemporaryDirectory() as tmp:
        junit_path = os.path.join(tmp, JUNIT_NAME)
        if junit is not None or junit_text is not None:
            with open(junit_path, "w", encoding="utf-8") as handle:
                handle.write(junit_text if junit_text is not None else read_text(_fixture(junit)))
        json_path = _fixture(tests_json) if tests_json else None
        lista_path = None
        if lista:
            lista_path = os.path.join(tmp, "lista.txt")
            with open(lista_path, "w", encoding="utf-8") as handle:
                handle.write("".join(f"{nome}\n" for nome in lista))
        rc, output = _capture(lambda: run(tmp, inventory if os.path.isabs(inventory) else _fixture(inventory), None, json_path, heavy_limit, paralelismo, lista_path=lista_path))
    faltando = [t for t in expect_text if t not in output]
    citados = [t for t in proibido if t in output.split("duracoes")[0] or f"teste {t}" in output]
    if rc != expect_rc or faltando or citados:
        print(f"selftest: {name} FALHOU (rc={rc}, esperado {expect_rc}; faltou {faltando}; citou {citados}): {output!r}", file=sys.stderr)
        return False
    print(f"selftest: {name} OK")
    return True


def _case_folga_reprova():
    """O interruptor FOLGA_REPROVA_FATOR=2 (etapa 3) faz a folga REPROVAR so' acima de
    TIMEOUT/2 (correcao do CTO, 29/09: com /3 a folga ficaria em ~11% pela regra 4,
    abaixo da variacao entre runners); a lista continua em TIMEOUT/3."""
    global FOLGA_REPROVA_FATOR
    anterior = FOLGA_REPROVA_FATOR
    FOLGA_REPROVA_FATOR = 2
    try:
        return all([
            _case("REGRA2 com FOLGA_REPROVA_FATOR=2 reprova acima de TIMEOUT/2 (TIMEOUT 3, 2 s > 1,5 s)", 1, "junit_slow.xml", "inventory_slow.txt",
                  ["teste lento_timeout_curto levou 2.0 s (> TIMEOUT/2 = 1.5 s)", "teste lento_trinco_timeout_curto levou 2.0 s (> TIMEOUT/2 = 1.5 s)"],
                  tests_json="show_slow.json", heavy_limit=40.0,
                  proibido=["lento_entre_terco_e_metade", "lento_com_trinco"]),
            _case("REGRA2: entre TIMEOUT/3 e TIMEOUT/2 (2 s, TIMEOUT 5) entra na LISTA mas NAO reprova", 1, "junit_slow.xml", "inventory_slow.txt",
                  ["lento_entre_terco_e_metade=2.0/5"], tests_json="show_slow.json", heavy_limit=40.0),
        ])
    finally:
        FOLGA_REPROVA_FATOR = anterior


def _case_default_timeout():
    """Caminho "sem TIMEOUT proprio" (cosmetico A5 do CTO): DEFAULT_TIMEOUT_S=3.0 dentro do
    selftest faz lento_com_trinco (2 s, sem TIMEOUT no json-v1) entrar na linha de folga; com o
    120 real ele nao entra. Mutante "o padrao de 120 e' ignorado" sobrevivia sem este caso."""
    global DEFAULT_TIMEOUT_S
    anterior = DEFAULT_TIMEOUT_S
    DEFAULT_TIMEOUT_S = 3.0
    try:
        return _case("REGRA2: o TIMEOUT padrao (sem TIMEOUT proprio) e' o que decide - DEFAULT_TIMEOUT_S=3.0 inclui lento_com_trinco",
                     0, "junit_slow.xml", "inventory_slow.txt", ["lento_com_trinco=2.0/3"],
                     tests_json="show_slow.json", heavy_limit=1.0)
    finally:
        DEFAULT_TIMEOUT_S = anterior


_REGUA_PREFIXO = "regua de pesados (regra 1"


def _regua(limite, junit="junit_slow.xml", inventory="inventory_slow.txt", tests_json="show_slow.json"):
    """(rc, saida, linhas, nomes): as linhas simples da regra 1 (o ::warning:: comeca com '::', por isso
    nao casa) e os nomes que a linha lista, lidos token a token pelo formato 'nome (s s)'. nomes = None
    quando a linha nao sai exatamente uma vez."""
    rc, output = _capture(lambda: run(FIXTURES, _fixture(inventory), _fixture(junit), _fixture(tests_json), limite, "1"))
    linhas = [linha for linha in output.splitlines() if linha.startswith(_REGUA_PREFIXO)]
    nomes = set(re.findall(r"(\S+) \(\d+\.\d s\)", linhas[0])) if len(linhas) == 1 else None
    return rc, output, linhas, nomes


def _check(name, ok, detalhe=""):
    if ok:
        print(f"selftest: {name} OK")
    else:
        print(f"selftest: {name} FALHOU {detalhe}", file=sys.stderr)
    return ok


def _case_regua_aviso():
    """REGRA 1 (REGUA-40S-DECLARADA, CTO 24/12/2026): AVISO, nao reprova. Lista cada pesado SEM trinco
    (RESOURCE_LOCK glintfx_nested_build ou PROCESSORS > 1) e nao lista os travados; a linha sai sempre,
    inclusive com zero; borda: no limite nao lista, um passo acima lista."""
    esperado = {"lento_sem_trinco", "lento_lock_de_outro_nome", "lento_timeout_curto", "lento_timeout_longo"}
    rc, saida, linhas, nomes = _regua(1.0)
    avisos = [linha for linha in saida.splitlines() if linha.startswith("::warning::regua de pesados")]
    ok = [
        _check("REGRA1: pesado sem trinco so AVISA (rc 0) e a linha lista exatamente os quatro sem trinco",
               rc == 0 and nomes == esperado, f"(rc={rc}, linhas={linhas!r})"),
        _check("REGRA1: o ::warning:: do CI sai uma vez, com os mesmos quatro nomes",
               len(avisos) == 1 and set(re.findall(r"(\S+) \(\d+\.\d s\)", avisos[0])) == esperado, f"({avisos!r})"),
    ]
    rc0, saida0, linhas0, _nomes0 = _regua(40.0, junit="junit_allpass.xml", inventory="inventory_allpass.txt")
    ok.append(_check("REGRA1: a linha sai tambem com ZERO, sem ::warning::",
                     rc0 == 0 and len(linhas0) == 1 and "0 teste(s) acima de 40 s" in linhas0[0] and "::warning::" not in saida0,
                     f"(rc={rc0}, linhas={linhas0!r})"))
    _rc_no, _saida_no, _linhas_no, nomes_no = _regua(2.00195)
    _rc_up, _saida_up, _linhas_up, nomes_up = _regua(2.00194)
    ok.append(_check("REGRA1 BORDA: no limite (2.00195 s) o lento_sem_trinco NAO lista; os outros tres listam",
                     nomes_no == esperado - {"lento_sem_trinco"}, f"({nomes_no!r})"))
    ok.append(_check("REGRA1 BORDA: um passo acima (2.00194 s) o lento_sem_trinco lista",
                     nomes_up == esperado, f"({nomes_up!r})"))
    return all(ok)


def _casos_lista_fora():
    """--fora: the label filter of the leg removed the whole non-empty list, so ctest wrote no JUnit. Every other empty
    selection still reproves: empty list, a test without the label, a name out of the registry, tests declared."""
    registro = {"tests": [{"name": "a", "properties": [{"name": "LABELS", "value": ["consume", "montagem"]}]},
                          {"name": "b", "properties": []}]}
    ok = []
    for nome, lista, total, rc_esperado in (
            ("LISTA-TODA-FORA", "a\n", 0, 0), ("LISTA-VAZIA", "", 0, 1), ("LISTA-COM-TESTE-SEM-ROTULO", "a\nb\n", 0, 1),
            ("LISTA-COM-NOME-FORA-DO-REGISTRO", "a\nzz\n", 0, 1), ("LISTA-TODA-FORA-COM-INVENTARIO", "a\n", 1, 1)):
        with tempfile.TemporaryDirectory() as tmp:
            textos = {"lista": lista, "inv": f"  Test #1: a\n\nTotal Tests: {total}\n", "json": json.dumps(registro)}
            for arquivo, texto in textos.items():
                with open(os.path.join(tmp, arquivo), "w", encoding="utf-8") as handle:
                    handle.write(texto)
            rc, saida = _capture(lambda: run(tmp, os.path.join(tmp, "inv"), None, os.path.join(tmp, "json"), None, "1",
                                             lista_path=os.path.join(tmp, "lista"), fora="^(x|montagem)$"))
        ok.append(_check(f"FORA {nome}: rc {rc_esperado}", rc == rc_esperado and ("agregado PULADO" in saida) == (rc == 0)))
    return ok


def selftest_main():
    real = read_text(_fixture("junit_allpass.xml"))
    if real is None:
        print(f"{SCRIPT_NAME} --selftest: fixtures ausentes em {FIXTURES} - varredura vazia (GL-40)", file=sys.stderr)
        sys.exit(1)
    um_a_menos = re.sub(r'\t<testcase name="passa2".*?</testcase>\n', "", real, flags=re.DOTALL)
    sem_rodape = os.path.join(FIXTURES, "junit_allpass.xml")  # arquivo sem "Total Tests:"
    # Uma falha sozinha: o caso falho REAL do junit_mixed.xml no lugar de passa2, sem desligado nem
    # notrun que reprovem por outra causa. Sem o caso real, sobra o JUnit de dois casos e o controle
    # reprova pela contagem, nunca passa calado.
    falha_real = re.search(r'\t<testcase name="falha".*?</testcase>\n', read_text(_fixture("junit_mixed.xml")) or "", flags=re.DOTALL)
    so_uma_falha = re.sub(r'\t<testcase name="passa2".*?</testcase>\n', lambda _m: falha_real.group(0) if falha_real else "", real, flags=re.DOTALL)
    # Piso de zero declarados: rodape "Total Tests: 0" (o que o ctest -N imprime sem teste nenhum) e o
    # JUnit real sem caso nenhum, para que so o piso reprove.
    sem_casos = re.sub(r'\t<testcase .*?</testcase>\n', "", real, flags=re.DOTALL)
    with tempfile.TemporaryDirectory() as pasta_vazia:
        inventario_vazio = os.path.join(pasta_vazia, "inventory_empty.txt")
        with open(inventario_vazio, "w", encoding="utf-8") as handle:
            handle.write("Test project /probe/b\n\nTotal Tests: 0\n")
        piso_zero = _case("PISO-ZERO-DECLARADOS (Total Tests: 0, JUnit sem caso)", 1, None, inventario_vazio,
                          ["declarados: 0", "piso de varredura vazia"], junit_text=sem_casos)
    # A --lista path that cannot be read must reprove by itself: the JUnit and the inventory are the
    # passing pair of the POSITIVO control, so skipping the list check in silence would be rc 0.
    with tempfile.TemporaryDirectory() as list_dir:
        list_missing = os.path.join(list_dir, "list_that_does_not_exist.txt")
        list_rc, list_output = _capture(lambda: run(list_dir, _fixture("inventory_allpass.txt"),
                                                    _fixture("junit_allpass.xml"), None, None, "1",
                                                    lista_path=list_missing))
    list_unreadable = list_rc == 1 and "--lista ilegivel" in list_output
    if list_unreadable:
        print("selftest: LISTA-ILEGIVEL (caminho de --lista que nao existe) OK")
    else:
        print(f"selftest: LISTA-ILEGIVEL FALHOU (rc={list_rc}, esperado 1 com '--lista ilegivel'): {list_output!r}",
              file=sys.stderr)
    controls = [
        _case("POSITIVO (3 passaram, JUnit real)", 0, "junit_allpass.xml", "inventory_allpass.txt",
              ["declarados: 3, executados: 3, passaram: 3, falharam: 0, pulados: 0, desligados: 0, nao_rodou: 0"]),
        # A1: pulado NAO e' passou (1 passou + 1 pulado, ctest real).
        _case("PULADO-NAO-E-PASSOU (ctest real)", 0, "junit_skipped_only.xml", "inventory_skipped_only.txt",
              ["passaram: 1", "pulados: 1"]),
        _case("DESLIGADO-REPROVA (ctest real)", 1, "junit_skipped_disabled.xml", "inventory_skipped_disabled.txt",
              ["passaram: 1", "pulados: 1", "desligados: 1", "DESLIGADO"]),
        _case("FALHA-E-DESLIGADO (ctest real, os quatro status)", 1, "junit_mixed.xml", "inventory_mixed.txt",
              ["passaram: 1", "falharam: 1", "pulados: 1", "desligados: 1"]),
        # Mutante sobre o arquivo REAL: um caso some do JUnit (teste pulado calado).
        _case("CASO-NAO-REPORTADO (JUnit real sem passa2)", 1, None, "inventory_allpass.txt",
              ["casos no JUnit (2) != declarados (3)"], junit_text=um_a_menos),
        # A4 (CTO 29/09): o ctest real grava <skipped> status="notrun" tambem
        # para "Unable to find executable", "Required Files Missing" e
        # "Fixture dependency failed", que ELE conta como FAILED. Fixture
        # gerado por ctest real (9 casos: 1 passou, 2 pulados de verdade,
        # 1 desligado, 5 falhas - 3 delas notrun).
        _case("NOTRUN-NAO-E-PULADO (ctest real)", 1, "junit_notrun.xml", "inventory_notrun.txt",
              ["executados: 3", "passaram: 1", "falharam: 5", "pulados: 2", "desligados: 1", "nao_rodou: 3",
               "Unable to find executable", "Required Files Missing", "Fixture dependency failed",
               "duracoes (maiores primeiro, s): estoura=1.01", "soma dos tempos:"]),
        # Regra 1 (REGUA-40S-DECLARADA, CTO 24/12/2026): virou AVISO. Nao reprova; a linha de
        # aviso lista cada pesado SEM trinco e sai sempre. Casos e borda em _case_regua_aviso().
        _case_regua_aviso(),
        # Regra 2 (folga do P2): IMPRIME sempre; nao reprova enquanto FOLGA_REPROVA e' False.
        _case("REGRA2: a linha de folga lista quem passa de TIMEOUT/3", 0, "junit_slow.xml", "inventory_slow.txt",
              ["folga P2:", "lento_timeout_curto=2.0/3", "lento_trinco_timeout_curto=2.0/3"],
              tests_json="show_slow.json", heavy_limit=1.0),
        _case("REGRA2 sozinha nao reprova (limite alto, so' a folga): rc=0 com FOLGA_REPROVA_FATOR=None", 0, "junit_slow.xml", "inventory_slow.txt",
              ["folga P2: 3 teste(s) acima de TIMEOUT/3"], tests_json="show_slow.json", heavy_limit=40.0),
        # Linha de escopo do plano 4.8 (sempre impressa; contagens lidas do json-v1 real).
        _case("ESCOPO: 'testes: N, com PROCESSORS: a, com RESOURCE_LOCK: b, paralelismo: j'", 0, "junit_slow.xml", "inventory_slow.txt",
              ["testes: 10, com PROCESSORS: 1, com RESOURCE_LOCK: 5, paralelismo: 4"], tests_json="show_slow.json", heavy_limit=1.0, paralelismo="4"),
        _case("ESCOPO: grau ausente reprova (nunca 'desconhecido' calado)", 1, "junit_allpass.xml", "inventory_allpass.txt",
              ["GLINTFX_PARALELISMO ausente"], tests_json="show_slow.json", heavy_limit=40.0, paralelismo=""),
        _case("REGRA2: a linha de folga sai tambem com ZERO", 0, "junit_allpass.xml", "inventory_allpass.txt",
              ["folga P2: 0 teste(s) acima de TIMEOUT/3"], tests_json="show_slow.json", heavy_limit=40.0),
        _case_folga_reprova(),
        _case_default_timeout(),
        _case("REGRA1: json ausente reprova (nao se cruza sem os dados)", 1, "junit_slow.xml", "inventory_slow.txt",
              ["ausente"], tests_json="nao_existe.json", heavy_limit=1.0),
        _case("JUNIT-AUSENTE", 1, None, "inventory_allpass.txt", ["ausente"]),
        # E3 Ordem B (d): --lista. Positivo: o JUnit real reporta exatamente lista & inventario.
        _case("LISTA-POSITIVO (JUnit real, lista = inventario)", 0, "junit_allpass.xml", "inventory_allpass.txt",
              ["esperados 3; reportados 3"], lista=("passa1", "passa2", "passa3")),
        # Negativo isolado: mesmo numero de casos (3), mas passa2 virou passa9. So a comparacao por nome
        # reprova (rc 1, com 'faltaram' e 'sobraram' na linha).
        _case("LISTA-NEGATIVO (JUnit com um nome trocado, mesma contagem)", 1, None, "inventory_allpass.txt",
              ["faltaram ['passa2']", "sobraram ['passa9']"],
              junit_text=re.sub(r'testcase name="passa2"', 'testcase name="passa9"', real), lista=("passa1", "passa2", "passa3")),
        # The footer branch of --lista: passa3 renamed to passa2 keeps three cases (the footer says 3,
        # so the count check passes) and the name sets equal (lista & inventario = reported = passa1,
        # passa2). Only the comparison of the footer with the size of lista & inventario reproves.
        _case("LISTA-RODAPE-DIVERGE (JUnit com um nome repetido, mesma contagem)", 1, None, "inventory_allpass.txt",
              ["esperados 2; reportados 2", "Total Tests do filtrado (3) != tamanho de lista & inventario (2)"],
              junit_text=re.sub(r'testcase name="passa3"', 'testcase name="passa2"', real), lista=("passa1", "passa2")),
        # The list names zzfora, which the inventory does not declare, so lista & inventario = {passa1, passa2}.
        # The footer says 3 and must be compared with that intersection (2), not with the list (3). The real
        # JUnit is the input; the footer message is what the mutant esperados = lista does not print.
        _case("LISTA-FORA-DO-INVENTARIO (lista com nome que o inventario nao declara)", 1, "junit_allpass.xml",
              "inventory_allpass.txt", ["Total Tests do filtrado (3) != tamanho de lista & inventario (2)"],
              lista=("passa1", "passa2", "zzfora")),
        _case("JUNIT-ILEGIVEL", 1, None, "inventory_allpass.txt", ["ilegivel"], junit_text="<testsuite"),
        _case("RODAPE-AUSENTE", 1, "junit_allpass.xml", sem_rodape, ["Total Tests"]),
        _case("FALHA-SOZINHA-REPROVA (caso falho real no lugar de passa2)", 1, None, "inventory_allpass.txt",
              ["passaram: 2, falharam: 1, pulados: 0, desligados: 0, nao_rodou: 0", "1 teste(s) falharam"],
              junit_text=so_uma_falha),
        piso_zero,
        list_unreadable,
        *_casos_lista_fora(),
    ]
    if not all(controls):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    print(f"{SCRIPT_NAME} --selftest: os {len(controls)} controles OK")


def _parse_real_args(args):
    """(builddir, inventory, tests_json|None, lista|None, fora|None)."""
    usage = f"usage: {SCRIPT_NAME} --builddir <dir> --inventory <arquivo> [--tests-json <json-v1>] [--lista <arquivo>] [--fora <regex do -LE>]  |  --selftest"
    if len(args) < 4 or len(args) % 2 != 0 or args[0] != "--builddir" or args[2] != "--inventory":
        print(usage, file=sys.stderr)
        sys.exit(2)
    tests_json = None
    lista = None
    fora = None
    for flag, valor in zip(args[4::2], args[5::2]):
        if flag == "--tests-json" and tests_json is None:
            tests_json = valor
        elif flag == "--lista" and lista is None:
            lista = valor
        elif flag == "--fora" and fora is None:
            fora = valor
        else:
            print(usage, file=sys.stderr)
            sys.exit(2)
    return args[1], args[3], tests_json, lista, fora


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
        return
    builddir, inventory, tests_json, lista, fora = _parse_real_args(args)
    sys.exit(run(builddir, inventory, None, tests_json, lista_path=lista, fora=fora))


if __name__ == "__main__":
    main()
