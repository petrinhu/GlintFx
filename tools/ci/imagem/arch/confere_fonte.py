#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# tools/ci/imagem/arch/confere_fonte.py - conferencias de fonte da imagem Arch
# (CI-IMAGEM-ARCH, ordem do lider de 26/12/2026; modelo: tools/ci/imagem/ubuntu).
#
#   pkgbase --lista <pacman-arch.txt> --saida <pkgbase-arch.txt>
#       Le o banco local do pacman (/var/lib/pacman/local/<nome>-<versao>/desc) e
#       grava "<nome> <pkgbase> <versao>" por linha. Reprova se a lista estiver
#       vazia ou se algum pacote nao tiver %BASE% (GL-40). O pkgbase e' a unidade
#       do PKGBUILD no repositorio de empacotamento, nao o nome do binario.
#   licencas --lista <pacman-arch.txt> --raiz <raiz>
#       Conta os pacotes com <raiz>/usr/share/licenses/<nome>/. Reprova se a lista
#       estiver vazia (GL-40). Os sem licenca sao IMPRESSOS, nao escondidos: a
#       conferencia humana (CLO) decide a ressalva deles em SOURCES.md.

import argparse
import sys
from pathlib import Path


def ler_lista(caminho):
    texto = Path(caminho).read_text(encoding="utf-8")
    linhas = [l.split(maxsplit=1) for l in texto.splitlines() if l.strip()]
    return [(p[0], p[1].strip() if len(p) > 1 else "") for p in linhas]


def pkgbase_de(raiz_db, nome, versao):
    """Devolve o %BASE% do pacote instalado, ou None. Funcao pura para o autoteste."""
    desc = Path(raiz_db) / f"{nome}-{versao}" / "desc"
    if not desc.is_file():
        return None
    linhas = desc.read_text(encoding="utf-8", errors="replace").splitlines()
    for i, linha in enumerate(linhas):
        if linha.strip() == "%BASE%" and i + 1 < len(linhas):
            return linhas[i + 1].strip() or None
    return None


def cmd_pkgbase(lista, saida, raiz_db="/var/lib/pacman/local"):
    pares = ler_lista(lista)
    if not pares:
        print("FALHOU: lista de pacotes vazia (GL-40: varredura vazia reprova)")
        return 1
    saida_linhas, faltando = [], []
    for nome, versao in pares:
        base = pkgbase_de(raiz_db, nome, versao)
        if base is None:
            faltando.append(f"{nome} {versao}")
        else:
            saida_linhas.append(f"{nome} {base} {versao}")
    if faltando:
        for f in faltando:
            print(f"FALHOU: sem %BASE% no banco do pacman: {f}")
        return 1
    Path(saida).write_text("\n".join(saida_linhas) + "\n", encoding="utf-8")
    print(f"pkgbase: {len(saida_linhas)} de {len(pares)} pacotes com %BASE%")
    return 0


def cmd_licencas(lista, raiz):
    pares = ler_lista(lista)
    if not pares:
        print("FALHOU: lista de pacotes vazia (GL-40: varredura vazia reprova)")
        return 1
    sem = [n for n, _ in pares if not (Path(raiz) / "usr" / "share" / "licenses" / n).is_dir()]
    com = len(pares) - len(sem)
    print(f"licencas: {com} de {len(pares)} pacotes com /usr/share/licenses/<nome>/")
    for n in sem:
        print(f"SEM-LICENCA-NO-PACOTE: {n}")
    return 0


def main(argv=None):
    parser = argparse.ArgumentParser(description="conferencias de fonte da imagem Arch")
    sub = parser.add_subparsers(dest="cmd", required=True)
    p1 = sub.add_parser("pkgbase")
    p1.add_argument("--lista", required=True)
    p1.add_argument("--saida", required=True)
    p2 = sub.add_parser("licencas")
    p2.add_argument("--lista", required=True)
    p2.add_argument("--raiz", required=True)
    args = parser.parse_args(argv)
    if args.cmd == "pkgbase":
        return cmd_pkgbase(args.lista, args.saida)
    return cmd_licencas(args.lista, args.raiz)


if __name__ == "__main__":
    sys.exit(main())
