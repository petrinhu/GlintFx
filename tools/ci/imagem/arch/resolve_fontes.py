#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# tools/ci/imagem/arch/resolve_fontes.py - copia das fontes da imagem Arch
# (CI-IMAGEM-ARCH, ordem do lider de 26/12/2026, "Igual ao ubuntu!").
#
# Para cada pkgbase da imagem (lista "<nome> <pkgbase> <versao>", gerada por
# confere_fonte.py pkgbase), clona o repositorio de empacotamento do Arch no tag
# <pkgver>-<pkgrel> (sem epoca: o git nao aceita ':' em tag) e roda
# `makepkg --verifysource`, que baixa cada fonte e confere o checksum do PKGBUILD.
# Fonte que nao confere ou nao baixa vai para a lista de FALHAS, impressa e
# gravada no MANIFESTO; nada e' escondido (GL-40).
#
#   --lista <pkgbase-arch.txt> --destino <dir> [--tempo-limite S]
#       Copia os arquivos que conferiram em <dir>/<pkgbase>/<versao>/ e grava
#       <dir>/MANIFESTO.txt: uma linha por fonte, "STATUS pkgbase versao arquivo
#       sha256 origem", e uma linha "FALHA ..." por pacote sem fonte exata.
#   --conferir <dir>
#       Reprova se o MANIFESTO faltar, se estiver vazio, ou se algum arquivo OK
#       nao existir ou tiver sha256 diferente do gravado.
#
# Fonte git (ex.: gcc, commit fixo no PKGBUILD) nao vira tarball: fica registrada
# como "GIT" com a URL e o commit, e a copia completa e' pendencia declarada.

import argparse
import hashlib
import os
import shutil
import subprocess
import sys
from pathlib import Path

RAIZ_GITLAB = "https://gitlab.archlinux.org/archlinux/packaging/packages"


def tag_de(versao):
    # GitLab nao aceita ':' em tag; a epoca ("1:3.6.2-1") nao entra no tag do empacotamento.
    return versao.split(":", 1)[-1]


def sha256(caminho):
    h = hashlib.sha256()
    with open(caminho, "rb") as f:
        for bloco in iter(lambda: f.read(1 << 20), b""):
            h.update(bloco)
    return h.hexdigest()


def ler_pares(lista):
    pares = []
    for linha in Path(lista).read_text(encoding="utf-8").splitlines():
        partes = linha.split()
        if len(partes) == 3:
            pares.append((partes[1], partes[2]))  # (pkgbase, versao); nome do binario nao muda a fonte
    return sorted(set(pares))


def resolver_um(pkgbase, versao, trabalho, tempo_limite):
    """Devolve (ok, linhas_manifesto, arquivos_copiados). Funcao de E/S, testada na prova."""
    tag = tag_de(versao)
    alvo = Path(trabalho) / pkgbase
    fontes = Path(trabalho) / "src" / pkgbase
    fontes.mkdir(parents=True, exist_ok=True)
    url = f"{RAIZ_GITLAB}/{pkgbase}.git"
    try:
        subprocess.run(["git", "clone", "--depth", "1", "--branch", tag, url, str(alvo)],
                       check=True, timeout=tempo_limite, capture_output=True)
    except (subprocess.SubprocessError, OSError) as erro:
        return False, [f"FALHA {pkgbase} {versao} clone do tag {tag}: {erro}"], []
    try:
        # --skippgpcheck: a assinatura PGP dos upstream nao fecha sem o chaveiro
        # importado (medido em 26/12: 115 de 158 falharam so' por PGP). O checksum
        # sha256/b2 do PKGBUILD continua conferido pelo makepkg; a falta da PGP e'
        # declarada em SOURCES.md (secao "Packages whose exact source was not obtained").
        proc = subprocess.run(["makepkg", "--verifysource", "--noconfirm", "--skippgpcheck"],
                              cwd=str(alvo), timeout=tempo_limite, capture_output=True, text=True,
                              env={**os.environ, "SRCDEST": str(fontes)})
    except subprocess.TimeoutExpired:
        return False, [f"FALHA {pkgbase} {versao} makepkg estourou {tempo_limite}s"], []
    if proc.returncode != 0:
        ultima = (proc.stderr or proc.stdout).strip().splitlines()[-1:] or ["sem saida"]
        return False, [f"FALHA {pkgbase} {versao} makepkg rc {proc.returncode}: {ultima[0]}"], []
    # SRCDEST separado do repositorio de empacotamento: so' entra na copia o que o
    # PKGBUILD baixou (fonte), nunca LICENSE, README ou o proprio PKGBUILD.
    linhas, arquivos = [], []
    for arq in sorted(p for p in fontes.iterdir() if p.is_file()):
        linhas.append(f"OK {pkgbase} {versao} {arq.name} {sha256(arq)} {RAIZ_GITLAB}/{pkgbase}/-/tree/{tag}")
        arquivos.append(arq)
    for arq in sorted(p for p in fontes.iterdir() if p.is_dir()):
        linhas.append(f"GIT {pkgbase} {versao} {arq.name} - {RAIZ_GITLAB}/{pkgbase}/-/tree/{tag} (fonte git: copia completa pendente)")
    return True, linhas, arquivos


def cmd_resolver(lista, destino, tempo_limite):
    pares = ler_pares(lista)
    if not pares:
        print("FALHOU: lista de pkgbase vazia (GL-40: varredura vazia reprova)")
        return 1
    dest = Path(destino)
    dest.mkdir(parents=True, exist_ok=True)
    trabalho = Path(os.environ.get("TMPDIR", "/tmp")) / "resolve-arch"
    shutil.rmtree(trabalho, ignore_errors=True)
    trabalho.mkdir(parents=True)
    manifesto, falhas = [], 0
    for pkgbase, versao in pares:
        ok, linhas, arquivos = resolver_um(pkgbase, versao, trabalho, tempo_limite)
        manifesto.extend(linhas)
        for l in linhas:
            print(l)
        if not ok:
            falhas += 1
            continue
        pasta = dest / pkgbase / versao
        pasta.mkdir(parents=True, exist_ok=True)
        for arq in arquivos:
            shutil.copy2(arq, pasta / arq.name)
    (dest / "MANIFESTO.txt").write_text("\n".join(manifesto) + "\n", encoding="utf-8")
    print(f"resolver: {len(pares) - falhas} de {len(pares)} pkgbase com fonte conferido; {falhas} em FALHA")
    # GL-40: uma FALHA reprova. A publicacao (job publicar) so' roda com a copia completa.
    return 1 if falhas else 0


def cmd_conferir(dest):
    manifesto = Path(dest) / "MANIFESTO.txt"
    if not manifesto.is_file():
        print("FALHOU: sem MANIFESTO.txt (GL-40)")
        return 1
    linhas = [l for l in manifesto.read_text(encoding="utf-8").splitlines() if l.strip()]
    if not linhas:
        print("FALHOU: MANIFESTO vazio (GL-40)")
        return 1
    erros = []
    for l in linhas:
        if not l.startswith("OK "):
            continue
        partes = l.split()
        pkgbase, versao, arq, gravado = partes[1], partes[2], partes[3], partes[4]
        caminho = Path(dest) / pkgbase / versao / arq
        if not caminho.is_file():
            erros.append(f"falta o arquivo {pkgbase}/{versao}/{arq}")
        elif sha256(caminho) != gravado:
            erros.append(f"sha256 diferente: {pkgbase}/{versao}/{arq}")
    for e in erros:
        print(f"FALHOU: {e}")
    print(f"conferir: {len(linhas)} linhas no MANIFESTO, {len(erros)} erro(s)")
    return 1 if erros else 0


def main(argv=None):
    p = argparse.ArgumentParser(description="copia das fontes da imagem Arch")
    p.add_argument("--lista")
    p.add_argument("--destino")
    p.add_argument("--tempo-limite", type=int, default=900)
    p.add_argument("--conferir")
    a = p.parse_args(argv)
    if a.conferir:
        return cmd_conferir(a.conferir)
    if not (a.lista and a.destino):
        p.error("use --lista e --destino, ou --conferir")
    return cmd_resolver(a.lista, a.destino, a.tempo_limite)


if __name__ == "__main__":
    sys.exit(main())
