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
#       Cada pacote precisa de <raiz>/usr/share/licenses/<nome ou pkgbase>/ ou de
#       todos os identificadores do campo %LICENSE% em <raiz>/usr/share/licenses/spdx/
#       (convencao do Arch; os nomes antigos do Arch valem pelos textos SPDX da
#       tabela NOMES_ANTIGOS). So os ids de LACUNAS_NOMEADAS podem faltar, e saem
#       no log. Os pacotes de AVISOS_EXIGIDOS precisam do arquivo de aviso deles
#       na imagem. Reprova o resto, e a lista vazia (GL-40).

import argparse
import re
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


def licencas_de(raiz_db, nome, versao):
    """Os valores de %LICENSE% do pacote instalado (pode ser vazio)."""
    desc = Path(raiz_db) / f"{nome}-{versao}" / "desc"
    if not desc.is_file():
        return []
    linhas = desc.read_text(encoding="utf-8", errors="replace").splitlines()
    if "%LICENSE%" not in linhas:
        return []
    valores = []
    for linha in linhas[linhas.index("%LICENSE%") + 1:]:
        if not linha.strip():
            break
        valores.append(linha.strip())
    return valores


# Old Arch licence names and the SPDX texts that stand for them. Closed table.
NOMES_ANTIGOS = dict(
    GPL=("GPL-2.0-only", "GPL-3.0-only"),
    GPL2=("GPL-2.0-only",),
    GPL3=("GPL-3.0-only",),
    LGPL=("LGPL-2.1-only", "LGPL-3.0-only"),
    LGPL3=("LGPL-3.0-only",),
    PerlArtistic=("Artistic-1.0-Perl",),
)
NOMES_ANTIGOS["LGPL2.1"] = ("LGPL-2.1-only",)
# Packages whose image ships no text for these ids: needed by the runner tests, kept by the
# leader's order of 26/12/2026 and listed in SOURCES.md. Closed table, printed on every run.
LACUNAS_NOMEADAS = dict(
    libassuan=("FSFULLR",),
    licenses=("LicenseRef-None",),
)


# Packages whose licence asks for a notice that Arch does not ship: the image adds the file
# (Dockerfile) and the gate requires it. The value is (file, ids that the file covers).
AVISOS_EXIGIDOS = dict(
    e2fsprogs=("NOTICE", ("MIT",)),
)


def pedacos(valores):
    return [t for v in valores for t in re.split(r"[\s()]+", v) if t and t not in ("AND", "OR", "WITH")]


def spdx_presentes(valores, spdx, dispensados=()):
    """True se ha identificador e todos (menos os dispensados) tem texto em spdx/."""
    ids = pedacos(valores)
    textos = [x for i in ids if i not in dispensados for x in NOMES_ANTIGOS.get(i, (i,))]
    return bool(ids) and all(
        (spdx / f"{i}.txt").is_file() or (spdx / "exceptions" / f"{i}.txt").is_file() for i in textos)


def cmd_licencas(lista, raiz):
    pares = ler_lista(lista)
    if not pares:
        print("FALHOU: lista de pacotes vazia (GL-40: varredura vazia reprova)")
        return 1
    pasta = Path(raiz) / "usr" / "share" / "licenses"
    raiz_db = Path(raiz) / "var" / "lib" / "pacman" / "local"
    com_pasta, por_spdx, sem, por_lacuna = 0, 0, [], []
    for nome, versao in pares:
        valores = licencas_de(raiz_db, nome, versao)
        base = pkgbase_de(raiz_db, nome, versao) or nome
        lacunas = [i for i in pedacos(valores) if i in LACUNAS_NOMEADAS.get(nome, ())]
        if nome in AVISOS_EXIGIDOS:
            arquivo, cobertos = AVISOS_EXIGIDOS[nome]
            aviso = pasta / nome / arquivo
            if aviso.is_file() and aviso.stat().st_size and spdx_presentes(valores, pasta / "spdx", cobertos):
                com_pasta += 1
            else:
                sem.append(f"{nome} (falta {arquivo} ou texto de {', '.join(valores)})")
        elif (pasta / nome).is_dir() or (pasta / base).is_dir():
            com_pasta += 1
        elif spdx_presentes(valores, pasta / "spdx"):
            por_spdx += 1
        elif lacunas and spdx_presentes(valores, pasta / "spdx", lacunas):
            por_lacuna.append(f"{nome} ({', '.join(lacunas)})")
        else:
            sem.append(f"{nome} ({', '.join(valores) or 'sem %LICENSE%'})")
    print(f"licencas: {len(pares)} pacotes: {com_pasta} com pasta propria, {por_spdx} pelo spdx/, "
          f"{len(por_lacuna)} com lacuna nomeada, {len(sem)} sem texto de licenca")
    for n in por_lacuna:
        print(f"LICENCA-LACUNA-NOMEADA: {n}")
    for n in sem:
        print(f"SEM-LICENCA-NO-PACOTE: {n}")
    return 1 if sem else 0


SNAPSHOT_ARCH = "https://archive.archlinux.org/repos/"
LISTA_ARCH = "/etc/glintfx-ci/pacman-arch.txt"


def cmd_rotulos(onda, snapshot, lista):
    """Os rotulos de fonte da imagem, contra o ONDA_STAMP (vazio reprova)."""
    erros = []
    if not re.fullmatch(r"[0-9]{8}T[0-9]{6}Z", onda):
        erros.append(f"ONDA_STAMP invalido: {onda!r}")
    if snapshot != SNAPSHOT_ARCH:
        erros.append(f"glintfx.source.snapshot e {snapshot!r}, esperado {SNAPSHOT_ARCH}")
    if lista != LISTA_ARCH:
        erros.append(f"glintfx.source.list e {lista!r}, esperado {LISTA_ARCH}")
    for e in erros:
        print(f"FALHOU rotulos de fonte: {e}")
    if not erros:
        print(f"rotulos de fonte: conferidos para a onda {onda}")
    return 1 if erros else 0


def main(argv=None):
    parser = argparse.ArgumentParser(description="conferencias de fonte da imagem Arch")
    sub = parser.add_subparsers(dest="cmd", required=True)
    p1 = sub.add_parser("pkgbase")
    p1.add_argument("--lista", required=True)
    p1.add_argument("--saida", required=True)
    p2 = sub.add_parser("licencas")
    p2.add_argument("--lista", required=True)
    p2.add_argument("--raiz", required=True)
    p3 = sub.add_parser("rotulos")
    p3.add_argument("--onda", required=True)
    p3.add_argument("--snapshot", required=True)
    p3.add_argument("--lista", required=True)
    args = parser.parse_args(argv)
    if args.cmd == "rotulos":
        return cmd_rotulos(args.onda, args.snapshot, args.lista)
    if args.cmd == "pkgbase":
        return cmd_pkgbase(args.lista, args.saida)
    return cmd_licencas(args.lista, args.raiz)


if __name__ == "__main__":
    sys.exit(main())
