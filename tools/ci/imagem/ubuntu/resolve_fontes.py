#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# tools/ci/imagem/ubuntu/resolve_fontes.py - condicao C5(b) do parecer do CLO: o passo de
# publicacao so' segue se o fonte de 100% dos pares (pacote-fonte, versao) da imagem se
# resolve pelo procedimento do SOURCES.md. Zero ou menos de 100% reprova (GL-40).
#
#   resolve_fontes.py --onda <ONDA_STAMP> [--pares <arquivo>] [--destino <dir>]
#       Sem --pares, le os pares da propria imagem (dpkg-query, ${source:...}).
#       Grava o deb-src da onda (SOURCES.md, passo 2), roda apt-get update e
#       apt-get source --download-only para cada par. Imprime "fontes resolvidas: N de M".
#   --selftest
#       Fixtures com um apt falso: tudo resolve (positivo), um par falha (negativo),
#       lista vazia (varredura vazia).

import os
import subprocess
import sys
import tempfile
from pathlib import Path

DEB_SRC = """Types: deb-src
URIs: https://snapshot.ubuntu.com/ubuntu/{onda}/
Suites: resolute resolute-updates resolute-security
Components: main universe
"""


def pares_da_imagem():
    saida = subprocess.run(
        ["dpkg-query", "-W", "-f=${source:Package}=${source:Version}\n"],
        check=True, capture_output=True, text=True,
    ).stdout
    return saida.splitlines()


def resolver(pares, apt, destino):
    """Devolve (resolvidos, falhas). Funcao com o apt injetado, para o autoteste."""
    unicos = sorted({p.strip() for p in pares if p.strip()})
    resolvidos, falhas = [], []
    for par in unicos:
        rc = subprocess.run([apt, "source", "--download-only", par], cwd=destino).returncode
        (resolvidos if rc == 0 else falhas).append(par)
    return resolvidos, falhas, len(unicos)


def _valor(argv, flag, padrao=""):
    if flag in argv:
        i = argv.index(flag)
        if i + 1 < len(argv):
            return argv[i + 1]
    return padrao


def _autoteste():
    falhas_st = 0

    def controle(nome, ok):
        nonlocal falhas_st
        print(f"selftest {nome}: {'ok' if ok else 'FALHOU'}")
        if not ok:
            falhas_st += 1

    with tempfile.TemporaryDirectory() as tmp:
        apt = Path(tmp) / "apt-falso"
        apt.write_text("#!/bin/sh\ncase \"$*\" in\n  *falha*) exit 1 ;;\nesac\nexit 0\n", encoding="utf-8")
        apt.chmod(0o755)
        destino = str(tmp)
        r, f, m = resolver(["ok=1.0", "ok2=2.0"], str(apt), destino)
        controle("positivo: 100% dos pares resolvem", not f and len(r) == m == 2)
        r, f, m = resolver(["ok=1.0", "falha=2.0"], str(apt), destino)
        controle("negativo: um par que nao resolve reprova (menos de 100%)", bool(f) and len(r) == 1 and m == 2)
        r, f, m = resolver([], str(apt), destino)
        controle("varredura vazia (zero pares) reprova", m == 0)

    if falhas_st:
        print(f"resolve_fontes: {falhas_st} controle(s) falharam")
        return 1
    print("resolve_fontes: selftest verde")
    return 0


def main(argv):
    if argv == ["--selftest"]:
        return _autoteste()
    onda = _valor(argv, "--onda")
    if not onda:
        print("uso: resolve_fontes.py --onda <ONDA_STAMP> [--pares <arquivo>] [--destino <dir>] [--sem-preparo]", file=sys.stderr)
        return 2
    pares_arq = _valor(argv, "--pares")
    pares = Path(pares_arq).read_text(encoding="utf-8").splitlines() if pares_arq else pares_da_imagem()
    if not [p for p in pares if p.strip()]:
        print("FALHOU: zero pares (pacote-fonte, versao): nada a resolver (GL-40)", file=sys.stderr)
        return 1
    destino = _valor(argv, "--destino", os.getcwd())
    apt = _valor(argv, "--apt", "apt-get")
    if "--sem-preparo" not in argv:
        sources_dir = Path(_valor(argv, "--sources-dir", "/etc/apt/sources.list.d"))
        (sources_dir / "glintfx-snapshot-src.sources").write_text(DEB_SRC.format(onda=onda), encoding="utf-8")
        subprocess.run([apt, "update"], check=True)
    resolvidos, falhas, total = resolver(pares, apt, destino)
    print(f"fontes resolvidas: {len(resolvidos)} de {total}")
    if falhas:
        print("FALHOU: pares sem fonte: " + ", ".join(falhas), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
