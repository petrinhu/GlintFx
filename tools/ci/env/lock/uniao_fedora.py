#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# tools/ci/env/lock/uniao_fedora.py - CI-PIN-PKG-B (ordem do CTO,
# .trabalho/cto-w8/decisao-ci-pin-pacotes.md, item 3): a UNIAO dos pacotes
# Fedora que o CI instala, lida dos proprios pontos de instalacao e nunca
# copiada a mao. Pontos lidos:
#   - tools/ci/env/fedora.sh (a matriz `linux`);
#   - .github/workflows/ci.yml (os jobs lint, sanitizer, gl-codegen-host-cross,
#     debug e clang, com `dnf -y install` em passo `run:`);
#   - tests/container/Containerfile (o estagio builder e o estagio final: as
#     linhas `RUN ... dnf -y install ...`, com continuacao por barra invertida).
#
# Saida: uma linha por pacote, em ordem, na stdout. Sem nenhum pacote ou sem
# nenhum ponto num arquivo REPROVA (GODS_LAWS.md GL-40: varredura vazia nunca
# vira sucesso). Diagnostico (contagem por arquivo) vai para a stderr.
#
# Modos:
#   (sem argumento)  imprime a uniao do repositorio
#   --selftest       controles em texto: um ponto simples, continuacao por
#                    barra, bloco YAML `>-`, comentario ignorado, terminal com
#                    `&&` e varredura vazia reprovada
#
# Este arquivo so le texto. Nao instala nada e nao toca rede.

import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[4]
FONTES = (
    ("fedora.sh", REPO / "tools" / "ci" / "env" / "fedora.sh", "script"),
    ("ci.yml", REPO / ".github" / "workflows" / "ci.yml", "yaml"),
    ("Containerfile", REPO / "tests" / "container" / "Containerfile", "script"),
)
MARCA = "dnf -y install"
SEPARADORES = ("&&", ";", "||")


NOME_PACOTE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._+-]*$")
OPERADOR_SHELL = re.compile(r"[<>|&;]")


def _tokens(trecho):
    """Pacotes de um trecho de linha de instalacao. Para no primeiro operador
    de shell (separador de comando, redirecao, pipe): o que vem depois nao e'
    lista de instalacao (`> log 2>&1`, `|| rc=$?`, `then`, `fi`...). Cada
    token restante e' nome de pacote, opcao (`-x`/`--x`) ou pacote local
    (`*.rpm` com caminho); qualquer outra coisa reprova com o token nomeado."""
    saida = []
    for token in trecho.split():
        if token == "\\":
            continue
        bruto = token.rstrip("\\")
        if not bruto:
            continue
        if OPERADOR_SHELL.search(bruto):
            break
        saida.append(bruto)
    return saida


def _filtrar(tokens):
    """Nomes de pacote de uma lista de tokens. Opcoes e RPMs locais saem
    declarados (contados em `DESCARTADOS`); o resto que nao e' nome reprova."""
    nomes = []
    for t in tokens:
        if t.startswith("-"):
            DESCARTADOS["opcao"] += 1
        elif "/" in t and t.endswith(".rpm"):
            DESCARTADOS["rpm local"] += 1
        elif NOME_PACOTE.match(t):
            nomes.append(t)
        else:
            raise ValueError(f"token que nao e' pacote, opcao nem rpm local: {t!r} (GL-40)")
    return nomes


DESCARTADOS = {"opcao": 0, "rpm local": 0}


def _extrair_script(texto):
    """Pontos de um script ou Containerfile: a marca na linha (nao comentario),
    seguida das linhas que terminam em barra invertida e da linha final."""
    pontos = []
    linhas = texto.splitlines()
    i = 0
    while i < len(linhas):
        bruta = linhas[i]
        if bruta.lstrip().startswith("#") or MARCA not in bruta:
            i += 1
            continue
        resto = bruta.split(MARCA, 1)[1]
        pacotes = _tokens(resto)
        fim = bruta.rstrip().endswith("\\")
        i += 1
        while fim and i < len(linhas):
            seguinte = linhas[i]
            pacotes += _tokens(seguinte)
            fim = seguinte.rstrip().endswith("\\")
            i += 1
        pontos.append(pacotes)
    return pontos


def _extrair_yaml(texto):
    """Pontos de um workflow: a marca em linha `run:` (ou bloco `>-`). As
    linhas seguintes entram enquanto tiverem a MESMA indentacao da linha da
    marca, nao forem vazias e nao comecarem por `#`. Ao primeiro desvio, o
    bloco acabou."""
    pontos = []
    linhas = texto.splitlines()
    for i, bruta in enumerate(linhas):
        if bruta.lstrip().startswith("#") or MARCA not in bruta:
            continue
        indent = len(bruta) - len(bruta.lstrip())
        pacotes = _tokens(bruta.split(MARCA, 1)[1])
        if _bloco_dobrado(linhas, i, indent):
            # `run: >-`: linhas de mesma indentacao sao continuacao do comando.
            j = i + 1
            while j < len(linhas):
                seguinte = linhas[j]
                if not seguinte.strip() or seguinte.lstrip().startswith("#"):
                    break
                if len(seguinte) - len(seguinte.lstrip()) != indent:
                    break
                pacotes += _tokens(seguinte)
                j += 1
        else:
            # `run: |`: cada linha e' um comando; a instalacao continua so' com barra invertida.
            fim = bruta.rstrip().endswith("\\")
            j = i + 1
            while fim and j < len(linhas):
                seguinte = linhas[j]
                pacotes += _tokens(seguinte)
                fim = seguinte.rstrip().endswith("\\")
                j += 1
        pontos.append(pacotes)
    return pontos


RUN_CABECALHO = re.compile(r"^(\s*)(?:- )?run:\s*(\S*)\s*$")


def _bloco_dobrado(linhas, i, indent):
    """True se o `run:` que contem a linha i e' bloco dobrado (`>`, `>-`).
    Procura o `run:` mais proximo acima, de indentacao menor que a da linha."""
    for k in range(i - 1, -1, -1):
        cab = RUN_CABECALHO.match(linhas[k])
        if cab and len(cab.group(1)) < indent:
            return cab.group(2).startswith(">")
    return False


def extrair(texto, formato):
    if formato == "yaml":
        pontos = _extrair_yaml(texto)
    else:
        pontos = _extrair_script(texto)
    return [_filtrar(p) for p in pontos]


def uniao(fontes):
    """fontes: lista de (nome, texto, formato). Devolve (pacotes, contagem).
    Reprova (ValueError) fonte sem ponto de instalacao e uniao vazia."""
    conjunto = set()
    contagem = {}
    for nome, texto, formato in fontes:
        pontos = extrair(texto, formato)
        if not pontos:
            raise ValueError(f"{nome}: nenhum ponto de instalacao 'dnf -y install' (varredura vazia, GL-40)")
        contagem[nome] = len(pontos)
        for pacotes in pontos:
            if not pacotes:
                raise ValueError(f"{nome}: ponto de instalacao sem pacote (GL-40)")
            conjunto.update(pacotes)
    if not conjunto:
        raise ValueError("uniao vazia (GL-40)")
    return sorted(conjunto), contagem


def _ler_fontes():
    return [(nome, caminho.read_text(encoding="utf-8"), formato) for nome, caminho, formato in FONTES]


def _autoteste():
    casos_ok = [
        ("ponto simples", "    dnf -y install gcc-c++ cmake\n", "script", ["cmake", "gcc-c++"]),
        ("continuacao por barra",
         "RUN dnf -y install gcc-c++ \\\n        libasan libubsan \\\n    && dnf clean all\n",
         "script", ["gcc-c++", "libasan", "libubsan"]),
        ("comentario ignorado",
         "# dnf -y install nao-conta\nRUN dnf -y install cmake\n", "script", ["cmake"]),
        ("prefixo com &&",
         "RUN printf x > f \\\n    && dnf -y install \\\n        kwin \\\n        binutils \\\n    && dnf clean all\n",
         "script", ["binutils", "kwin"]),
        ("bloco yaml >-",
         "    steps:\n      - name: x\n        run: >-\n          dnf -y install gcc-c++ cmake\n"
         "          wayland-devel python3\n\n      - uses: a/b\n",
         "yaml", ["cmake", "gcc-c++", "python3", "wayland-devel"]),
        ("bloco run | com laco de retry (CI-DNF-RETRY, a0a059fd)",
         "    steps:\n      - name: x\n        run: |\n          t=1\n          while :; do\n"
         "            dnf -y install gcc-c++ cmake \\\n            clang > \"$RUNNER_TEMP/log\" 2>&1 || rc=$?\n"
         "            cat \"$RUNNER_TEMP/log\"\n            if [ \"$rc\" -eq 0 ]; then break; fi\n"
         "          done\n\n      - uses: a/b\n",
         "yaml", ["clang", "cmake", "gcc-c++"]),
        ("rpm local e opcao do Containerfile (kwin do Koji, 2491aa97)",
         "RUN printf x > f \\\n    && dnf -y install --setopt=localpkg_gpgcheck=1 /var/tmp/kwin-koji/*.rpm \\\n"
         "        kwin \\\n        mesa-libEGL \\\n    && dnf clean all\n",
         "script", ["kwin", "mesa-libEGL"]),
    ]
    falhas = 0
    for nome, texto, formato, esperado in casos_ok:
        obtido = sorted(set(t for p in extrair(texto, formato) for t in p))
        ok = obtido == sorted(esperado)
        print(f"selftest {nome}: {'ok' if ok else 'FALHOU'} {obtido}")
        falhas += 0 if ok else 1
    for nome, fontes in [
        ("fonte sem ponto", [("vazia", "nada aqui\n", "script")]),
        ("ponto sem pacote", [("sem", "RUN dnf -y install \\\n    && dnf clean all\n", "script")]),
        ("token que nao e' pacote nem opcao", [("tok", "RUN dnf -y install gcc-c++ \"$PACOTE\"\n", "script")]),
    ]:
        try:
            uniao(fontes)
            print(f"selftest {nome}: FALHOU (aceitou varredura vazia)")
            falhas += 1
        except ValueError:
            print(f"selftest {nome}: ok (reprovou)")
    if falhas:
        print(f"uniao_fedora: {falhas} controle(s) falharam")
        return 1
    print("uniao_fedora: autoteste verde")
    return 0


def main(argv):
    if argv == ["--selftest"]:
        return _autoteste()
    if argv:
        print("uso: uniao_fedora.py [--selftest]", file=sys.stderr)
        return 2
    pacotes, contagem = uniao(_ler_fontes())
    for nome, quantos in contagem.items():
        print(f"uniao_fedora: {nome}: {quantos} ponto(s) de instalacao", file=sys.stderr)
    print(f"uniao_fedora: {len(pacotes)} pacote(s) na uniao", file=sys.stderr)
    print(f"uniao_fedora: descartados (declarados): opcoes {DESCARTADOS['opcao']}, "
          f"rpm local {DESCARTADOS['rpm local']}", file=sys.stderr)
    for pacote in pacotes:
        print(pacote)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    except ValueError as erro:
        print(f"uniao_fedora: {erro}", file=sys.stderr)
        sys.exit(1)
