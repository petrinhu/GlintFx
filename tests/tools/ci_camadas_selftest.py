#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# ci_camadas_selftest.py - autoteste de tools/ci/ci_camadas.py (GODS_LAWS.md GL-04, emenda de 27/12/2026, e GL-40).
# Controles em memoria: nenhum GitHub, nenhum git.
#
# Usage:
#   ci_camadas_selftest.py --selftest
#   ci_camadas_selftest.py --ci-yml <caminho/ci.yml>
#       confere o ci.yml real contra a tabela: todo trabalho esta nela, o `if:` de cada um le a saida da camada dele,
#       e o trabalho `final` depende de todos os outros.

import os
import re
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "ci"))
import ci_camadas as cc  # noqa: E402

SCRIPT_NAME = "ci_camadas_selftest.py"
FATIA, PARTE = "ci-completo", "fecha-parte"

# (nome, evento, disparo_modo, rotulos, modo, esperado)
CASOS_CAMADAS = [
    ("PR de fatia", "pull_request", "", [], "subconjunto", (True, False)),
    ("PR que o seletor manda rodar inteiro", "pull_request", "", [], "completo", (True, False)),
    ("PR que fecha a fatia", "pull_request", "", [FATIA], "completo", (True, False)),
    ("PR que fecha a parte", "pull_request", "", [PARTE], "completo", (True, True)),
    ("PR com os dois rotulos", "pull_request", "", [FATIA, PARTE], "completo", (True, True)),
    ("rotulo parecido nao vale", "pull_request", "", ["fecha-parte-2", "Fecha-Parte"], "subconjunto", (True, False)),
    ("texto sem leitor", "pull_request", "", [], "texto-sem-leitor", (False, False)),
    ("envio ao main", "push", "", [], "completo", (True, True)),
    ("disparo completo", "workflow_dispatch", "completo", [], "completo", (True, True)),
    ("disparo parcial", "workflow_dispatch", "so-o-job-pedido", [], "texto-sem-leitor", (False, False)),
    ("evento nao previsto roda tudo", "schedule", "", [], "completo", (True, True)),
]


def _needs(rodou, falhou=(), **saidas):
    """needs como o toJSON(needs) entrega: `rodou` em success, `falhou` com o resultado dado, o resto skipped."""
    base = {job: {"result": "success" if job in rodou else "skipped", "outputs": {}} for job in cc.CONHECIDOS}
    for job, resultado in dict(falhou).items():
        base[job]["result"] = resultado
    base["mudancas"]["outputs"] = saidas
    return base


FATIA_JOBS = cc.SEMPRE | cc.CAMADA1 | cc.QUALQUER_CAMADA | cc.SO_NA_CAMADA1
TUDO = cc.SEMPRE | cc.CAMADA1 | cc.QUALQUER_CAMADA | cc.CAMADA2
S_FATIA = {"modo": "subconjunto", "camada1": "true", "camada2": "false", "so_texto": "false", "so_documento": "false"}
S_TUDO = dict(S_FATIA, modo="completo", camada2="true")
S_TEXTO = dict(S_FATIA, so_texto="true")
S_DOC = dict(S_TEXTO, so_documento="true")
S_REUSO1 = dict(S_TUDO, camada1="false", reuso_camada1="400")
S_REUSO = dict(S_REUSO1, camada2="false", reuso_camada2="401")
CAMADA2_JOBS = cc.SEMPRE | cc.CAMADA2 | cc.QUALQUER_CAMADA
S_SEM_LEITOR = {"modo": "texto-sem-leitor", "camada1": "false", "camada2": "false", "so_texto": "false", "so_documento": "false"}
PR, PUSH = ("pull_request", "branch", "", "", []), ("push", "branch", "", "", [])
PR_PARTE = PR[:4] + ([cc.ROTULO_PARTE],)
COMPLETO = ("workflow_dispatch", "branch", "completo", "nenhum", [])
PARCIAL = ("workflow_dispatch", "branch", "so-o-job-pedido", "mutante-wayland-asan", [])
SO_LOCK = PARCIAL[:3] + ("fedora-lock", [])


def _casos_conferir():
    """(nome, needs, contexto, trecho do motivo; None = aprovado)."""
    casos = [
        ("fatia verde", _needs(FATIA_JOBS, **S_FATIA), PR, None),
        ("main verde", _needs(TUDO, **S_TUDO), PUSH, None),
        ("PR que fecha a parte, verde", _needs(TUDO, **S_TUDO), PR_PARTE, None),
        ("so texto verde", _needs(cc.SEMPRE | cc.SO_TEXTO, **S_TEXTO), PR, None),
        ("so documento verde", _needs(cc.SEMPRE | cc.SO_DOCUMENTO, **S_DOC), PR, None),
        ("texto sem leitor verde", _needs(cc.SEMPRE, **S_SEM_LEITOR), PR, None),
        ("etiqueta verde", _needs(cc.SO_ETIQUETA), ("push", "tag", "", "", []), None),
        ("disparo completo verde", _needs(TUDO, **S_TUDO), COMPLETO, None),
        ("disparo parcial verde", _needs(cc.SEMPRE | {"wayland-container"}, **S_SEM_LEITOR), PARCIAL, None),
        ("main com a camada 1 reaproveitada", _needs(CAMADA2_JOBS, **S_REUSO1), PUSH, None),
        ("main com as duas reaproveitadas", _needs(cc.SEMPRE, **S_REUSO), PUSH, None),
        ("main reaproveitado com texto de status", _needs(cc.SEMPRE | cc.SO_DOCUMENTO, **dict(S_REUSO, texto_reuso="true")), PUSH, None),
        ("reaproveitado sem o trabalho texto", _needs(cc.SEMPRE, **dict(S_REUSO, texto_reuso="true")), PUSH, "texto e' pedido"),
        ("reuso da camada 1 sem a camada 2 rodar", _needs(cc.SEMPRE, **dict(S_REUSO, reuso_camada2="")), PUSH, "camada2 nem rodou"),
        ("reuso da camada 1 com o parity pulado", _needs(CAMADA2_JOBS - {"parity"}, **S_REUSO1), PUSH, "parity e' pedido"),
        ("disparo completo nao reaproveita", _needs(cc.SEMPRE, **S_REUSO), COMPLETO, "tem de rodar as duas camadas"),
        ("etiqueta sem o version-tag", _needs(()), ("push", "tag", "", "", []), "version-tag e' pedido"),
        ("etiqueta sem o gitleaks", _needs({"version-tag"}), ("push", "tag", "", "", []), "gitleaks e' pedido"),
        ("disparo so' do gerador do Fedora, verde", _needs(cc.SEMPRE | {"fedora-lock"}, **S_SEM_LEITOR), SO_LOCK, None),
        ("disparo so' do gerador do Fedora, pulado", _needs(cc.SEMPRE, **S_SEM_LEITOR), SO_LOCK, "fedora-lock e' pedido"),
        ("disparo parcial sem o trabalho pedido", _needs(cc.SEMPRE, **S_SEM_LEITOR), PARCIAL, "wayland-container e' pedido"),
        ("disparo parcial desconhecido", _needs(cc.SEMPRE, **S_SEM_LEITOR), PARCIAL[:3] + ("outro", []), "trabalho desconhecido"),
        ("so documento sem o trabalho texto", _needs(cc.SEMPRE, **S_DOC), PR, "texto e' pedido"),
        ("main sem a camada 2", _needs(FATIA_JOBS, **S_FATIA), PUSH, "tem de rodar as duas camadas"),
        ("PR completo com tudo pulado", _needs(cc.SEMPRE, **dict(S_FATIA, modo="completo", camada1="false")), PR, "camada1 saiu false"),
        ("fecha-parte so' com a camada 1", _needs(FATIA_JOBS, **dict(S_FATIA, modo="completo")), PR_PARTE, "camada2 saiu false"),
        ("fatia com a camada 2 ligada", _needs(TUDO, **S_TUDO), PR, "camada2 saiu true"),
        ("trabalho falhou", _needs(FATIA_JOBS, {"lint": "failure"}, **S_FATIA), PR, "lint terminou em failure"),
        ("trabalho cancelado", _needs(FATIA_JOBS, {"debug": "cancelled"}, **S_FATIA), PR, "debug terminou em cancelled"),
        ("trabalho nao pedido falhou", _needs(FATIA_JOBS, {"windows": "failure"}, **S_FATIA), PR, "windows terminou em failure"),
        ("mudancas falhou, sem saidas", _needs({"gitleaks"}, {"mudancas": "failure"}), PR, "modo desconhecido"),
        ("modo desconhecido", _needs(FATIA_JOBS, **dict(S_FATIA, modo="outro")), PR, "modo desconhecido"),
        ("saida de camada vazia", _needs(FATIA_JOBS, **dict(S_FATIA, camada2="")), PR, "saida camada2"),
        ("trabalho fora da tabela", dict(_needs(FATIA_JOBS, **S_FATIA), novo={"result": "success"}), PR, "fora da tabela: novo"),
    ]
    # Vermelho de cada trabalho pedido: uma condicao errada que o pula reprova.
    for job in sorted(FATIA_JOBS - {"mudancas"}):
        casos.append((f"fatia com {job} pulado", _needs(FATIA_JOBS - {job}, **S_FATIA), PR, f"{job} e' pedido"))
    for job in sorted(TUDO - {"mudancas"}):
        casos.append((f"main com {job} pulado", _needs(TUDO - {job}, **S_TUDO), PUSH, f"{job} e' pedido"))
    return casos


# Work split between jobs: without both halves in the ci.yml, one half would run nowhere (GL-40).
TRECHOS_DAS_DIVISOES = {
    "lint": ['parte: ["1/2", "2/2"]', "PRECI_LINT_PARTE: ${{ matrix.parte }}",
             # The lint does not compile: a raw `ctest -N` prints a diagnostic per test, which the parity refuses.
             "run: python3 tools/ci/inventario_paridade.py build-preci parity_inventory.txt"],
    "parity": ['python3 tests/tools/ci_systems.py --tool conferir-pernas inventarios/todos parity-inv- "$CAMADA"',
               "python3 tests/tools/ci_systems.py --tool conferir-pernas medidas/todos measured- 2"],
    # The shared legs of linux and windows are the only ones that run the self-tests of tools (label ferramenta_ci).
    "linux": ["FORA: ${{ format('^({0}|{1})$', needs.mudancas.outputs.rotulos_fora || 'nenhum', "
              "matrix.modo == 'estatico' && 'montagem_propria|ferramenta_ci' || 'nenhum') }}"],
    "windows": ["FORA: ${{ format('^({0}|{1}|{2})$', needs.mudancas.outputs.rotulos_fora || 'nenhum', "
                "(matrix.modo == 'estatico' || needs.mudancas.outputs.so_texto != 'true') && 'montagem_propria' || 'nenhum', "
                "matrix.modo == 'estatico' && 'ferramenta_ci' || 'nenhum') }}"],
    "gitleaks": ["run: python3 tests/tools/gitleaks_varredura_selftest.py --selftest-real",
                 "run: python3 tools/ci/gitleaks_varredura.py"],
    "windows-montagem": ["ctest --test-dir build-montagem -L '^montagem_propria$' --no-tests=error --output-on-failure "
                         "--output-junit ctest-results-junit.xml"],
}

_JOB_RE = re.compile(r"^  ([a-z][\w-]*):\s*$")


def blocos(texto):
    """{trabalho: linhas do bloco}, a partir da linha `jobs:`."""
    trabalhos, atual, dentro = {}, None, False
    for linha in texto.splitlines():
        if linha.rstrip() == "jobs:":
            dentro = True
        elif dentro and _JOB_RE.match(linha):
            atual = trabalhos.setdefault(_JOB_RE.match(linha).group(1), [])
        elif atual is not None:
            atual.append(linha)
    return trabalhos


def problemas_do_ci_yml(texto):
    trabalhos = blocos(texto)
    if not trabalhos:
        return ["varredura vazia: nenhum trabalho no ci.yml (GL-40)"]
    outros = set(trabalhos) - {"final"}
    problemas = [f"trabalho {j} nao esta na tabela de ci_camadas.py" for j in sorted(outros - cc.CONHECIDOS)]
    problemas += [f"trabalho {j} da tabela nao existe no ci.yml" for j in sorted(cc.CONHECIDOS - outros)]
    leituras = [(cc.CAMADA1 | cc.SO_NA_CAMADA1 | cc.QUALQUER_CAMADA, "camada1 == 'true'"),
                (cc.CAMADA2 | cc.QUALQUER_CAMADA, "camada2 == 'true'"), (cc.SO_NA_CAMADA1, "camada2 != 'true'")]
    for grupo, trecho in leituras:
        for job in sorted(grupo & outros):
            condicao = next((l for l in trabalhos[job] if l.startswith("    if:")), "")
            if f"needs.mudancas.outputs.{trecho}" not in condicao:
                problemas.append(f"o `if:` de {job} nao le needs.mudancas.outputs.{trecho}")
    for job in sorted(cc.SO_NO_PARCIAL & outros):
        condicao = next((l for l in trabalhos[job] if l.startswith("    if:")), "")
        if "inputs.modo != 'completo'" not in condicao or "||" in condicao:
            problemas.append(f"o `if:` de {job} nao fica so' no disparo parcial")
    for job, trechos in TRECHOS_DAS_DIVISOES.items():
        linhas = [l.strip() for l in trabalhos.get(job, [])]
        problemas += [f"divisao: {job} sem a linha `{trecho}`" for trecho in trechos if trecho not in linhas]
    # CI-SEGREDOS-NA-MARCA: a busca de segredo roda em todo evento; um `if:` no trabalho a desligaria em algum.
    if any(l.startswith("    if:") for l in trabalhos.get("gitleaks", [])):
        problemas.append("gitleaks com `if:` no trabalho: a busca de segredo tem de rodar em todo evento")
    corpo = "\n".join(trabalhos.get("final", []))
    achado = re.search(r"^    needs:\s*\[([^\]]*)\]", corpo, re.MULTILINE)
    depende = {n.strip() for n in achado.group(1).split(",")} if achado else set()
    if depende != outros:
        problemas.append(f"final nao depende exatamente de todos os outros: diferenca {sorted(depende ^ outros)}")
    return problemas


def _ci_yml_minimo():
    linhas = ["on:", "  push:", "jobs:"]
    for job in sorted(cc.CONHECIDOS):
        partes = [f"needs.mudancas.outputs.{c} == 'true'" for c, grupo in
                  (("camada1", cc.CAMADA1 | cc.SO_NA_CAMADA1 | cc.QUALQUER_CAMADA), ("camada2", cc.CAMADA2 | cc.QUALQUER_CAMADA))
                  if job in grupo]
        if job in cc.SO_NA_CAMADA1:
            partes.append("needs.mudancas.outputs.camada2 != 'true'")
        if job in cc.SO_NO_PARCIAL:
            partes.append("inputs.modo != 'completo'")
        condicao = [] if job == "gitleaks" else ["    if: " + (" || ".join(partes) or "true")]
        linhas += [f"  {job}:", *condicao, "    steps:"]
        linhas += [f"      {trecho}" for trecho in TRECHOS_DAS_DIVISOES.get(job, [])]
    return "\n".join(linhas + ["  final:", f"    needs: [{', '.join(sorted(cc.CONHECIDOS))}]", "    steps:"])


def _casos_ci_yml():
    """(nome, texto, trecho do problema; None = sem problema)."""
    bom = _ci_yml_minimo()
    return [
        ("ci.yml minimo", bom, None),
        ("ci.yml vazio", "", "varredura vazia"),
        ("trabalho novo sem classe", bom.replace("  final:", "  novo:\n    if: true\n  final:"), "novo nao esta na tabela"),
        ("trabalho removido", bom.replace("  fuzz:\n", "  # fuzz\n"), "fuzz da tabela nao existe"),
        ("camada trocada", bom.replace("  windows-lint:\n    if: needs.mudancas.outputs.camada2", "  windows-lint:\n    if: needs.mudancas.outputs.camada1"),
         "windows-lint nao le needs.mudancas.outputs.camada2"),
        ("gerador de volta no disparo completo", bom.replace("  fedora-lock:\n    if: inputs.modo != 'completo'",
                                                            "  fedora-lock:\n    if: (inputs.modo == 'completo' || inputs.job == 'fedora-lock')"),
         "fedora-lock nao fica so' no disparo parcial"),
        ("lint sem a parte 2", bom.replace('["1/2", "2/2"]', '["1/2"]'), "divisao: lint sem a linha `parte:"),
        ("lista crua do ctest no lint", bom.replace("python3 tools/ci/inventario_paridade.py build-preci", "ctest -N >"),
         "divisao: lint sem a linha `run: python3"),
        ("as medidas sem a conferencia dos modos", bom.replace("medidas/todos measured- 2", "medidas/todos x"),
         "divisao: parity sem a linha `python3"),
        ("ninguem roda montagem_propria no Windows", bom.replace("-L '^montagem_propria$'", "-L '^outro$'"),
         "divisao: windows-montagem sem a linha `ctest"),
        ("ninguem roda ferramenta_ci no Linux", bom.replace("matrix.modo == 'estatico' && 'montagem_propria|ferramenta_ci'",
                                                            "'montagem_propria|ferramenta_ci'"),
         "divisao: linux sem a linha `FORA"),
        ("ninguem roda ferramenta_ci no Windows", bom.replace("matrix.modo == 'estatico' && 'ferramenta_ci'", "'ferramenta_ci'"),
         "divisao: windows sem a linha `FORA"),
        ("gitleaks de volta a pular a etiqueta", bom.replace("  gitleaks:\n", "  gitleaks:\n    if: github.ref_type != 'tag'\n"),
         "gitleaks com `if:`"),
        ("busca de segredo sem o autoteste real", bom.replace("gitleaks_varredura_selftest.py --selftest-real", "x.py"),
         "divisao: gitleaks sem a linha `run: python3 tests"),
        ("final sem um trabalho", bom.replace("cachyos-repo-gerar, clang", "clang"), "diferenca ['cachyos-repo-gerar']"),
    ]


def _codigos_de_saida():
    """[(nome, codigo obtido, esperado)]: os modos reais deste arquivo, em processo filho."""
    def filho(*args):
        return subprocess.run([sys.executable, os.path.abspath(__file__), *args], capture_output=True).returncode
    with tempfile.TemporaryDirectory() as pasta:
        caminho = os.path.join(pasta, "ci.yml")
        saidas = []
        for nome, texto, esperado in (("ci.yml minimo", _ci_yml_minimo(), 0), ("ci.yml vazio", "", 1)):
            with open(caminho, "w", encoding="utf-8") as handle:
                handle.write(texto)
            saidas.append((nome, filho("--ci-yml", caminho), esperado))
    return saidas + [("sem argumento", filho(), 2)]


def selftest_main():
    falhas = []
    for nome, evento, disparo, rotulos, modo, esperado in CASOS_CAMADAS:
        obtido = cc.camadas(evento, disparo, rotulos, modo)
        if obtido != esperado:
            falhas.append(f"camadas, {nome}: {obtido}, esperado {esperado}")
    gravados = [("completo", True, False, "completo"), ("completo", False, False, "completo-fatia"),
                ("completo", True, True, "completo-reuso"), ("completo", False, True, "completo-reuso"),
                ("subconjunto", False, False, "subconjunto"), ("parcial", False, False, "parcial")]
    for *entrada, esperado in gravados:
        if cc.modo_gravado(*entrada) != esperado:
            falhas.append(f"modo_gravado{tuple(entrada)}: {cc.modo_gravado(*entrada)}, esperado {esperado}")
    try:
        cc.camadas("push", "", [], "")
        falhas.append("camadas com modo vazio nao levantou ValueError")
    except ValueError:
        pass
    conferencias = _casos_conferir()
    for nome, needs, contexto, trecho in conferencias:
        motivos = cc.conferir(needs, *contexto)
        if trecho is None and motivos or trecho is not None and not any(trecho in m for m in motivos):
            falhas.append(f"conferir, {nome}: {motivos}, esperado {trecho or 'nenhum motivo'}")
    for nome, texto, trecho in _casos_ci_yml():
        problemas = problemas_do_ci_yml(texto)
        if trecho is None and problemas or trecho is not None and not any(trecho in p for p in problemas):
            falhas.append(f"ci.yml, {nome}: {problemas}, esperado {trecho or 'nenhum problema'}")
    saidas = _codigos_de_saida()
    falhas += [f"codigo de saida, {nome}: {obtido}, esperado {esperado}" for nome, obtido, esperado in saidas if obtido != esperado]
    total = len(CASOS_CAMADAS) + len(gravados) + 1 + len(conferencias) + len(_casos_ci_yml()) + len(saidas)
    for falha in falhas:
        print(f"{SCRIPT_NAME}: FALHOU: {falha}", file=sys.stderr)
    if falhas:
        return 1
    print(f"{SCRIPT_NAME} --selftest: os {total} controles OK")
    return 0


def ci_yml_main(caminho):
    with open(caminho, encoding="utf-8") as handle:
        texto = handle.read()
    problemas = problemas_do_ci_yml(texto)
    for problema in problemas:
        print(f"{SCRIPT_NAME} --ci-yml: REPROVADO: {problema}", file=sys.stderr)
    if not problemas:
        print(f"{SCRIPT_NAME} --ci-yml: OK ({len(blocos(texto))} trabalhos; final depende de todos os outros)")
    return 1 if problemas else 0


if __name__ == "__main__":
    if sys.argv[1:] == ["--selftest"]:
        sys.exit(selftest_main())
    if len(sys.argv) == 3 and sys.argv[1] == "--ci-yml":
        sys.exit(ci_yml_main(sys.argv[2]))
    print(f"uso: {SCRIPT_NAME} --selftest | --ci-yml <ci.yml>", file=sys.stderr)
    sys.exit(2)
