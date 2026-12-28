#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# tools/ci/imagem/arch/resolve_fontes.py - copy of the sources of the Arch image
# (CI-IMAGEM-ARCH, leader's order of 26/12/2026, "Igual ao ubuntu!").
#
# Chain of trust, one pkgbase at a time:
#   1. fontes.lock pins pkgbase, version, tag and commit of the packaging repository.
#   2. The tag is signed: `git verify-tag` with gpg.minTrustLevel=fully against a
#      throwaway copy of the pacman keyring, and the signed message has to say
#      "Package release <version>".
#   3. .SRCINFO is read as data first: a source scheme other than https, git+https
#      or hg+https, or a local file that is not in the tree, fails before makepkg.
#   4. keys/pgp of the authenticated tree are imported and must cover validpgpkeys;
#      `makepkg --verifysource` runs with PGP on.
#   5. Every copied file is checked again here with hashlib against .SRCINFO, and a
#      VCS source becomes an archive with the same recipe makepkg uses.
#   6. The packaging repository itself (PKGBUILD, patches) is part of the copy.
# GitLab builds /-/archive/ tarballs on request and has served the same tag with another
# top folder name (`name-<commit>/` instead of `name/`), so the signed sum stops matching.
# Only that name is rewritten back, and the result is used only if it matches the signed sum.
# The PKGBUILD is third-party shell code: this script runs only inside a disposable
# unprivileged container (see ci-imagem-arch.yml), never on a host.
#
#   --lista <pkgbase-arch.txt> --destino <dir> --lock <fontes.lock> --logs <dir>
#       Writes <dir>/<pkgbase>/<version>/, <dir>/MANIFESTO.txt ("STATUS pkgbase
#       version file sha256 origin", or "FALHA pkgbase version reason") and
#       <dir>/RESUMO.md (counts per class). Any FALHA makes it exit 1.
#   --conferir <dir> [--lista <pkgbase-arch.txt>]
#       Rejects a missing or empty MANIFESTO, a FALHA, an unknown status, a missing,
#       changed or unlisted file and, with --lista, a pkgbase without any line.
#   --selftest       doubles for git, makepkg and gpg; no network.
#   --selftest-gpg   real git and gpg: a key without certification is rejected.

import argparse
import contextlib
import hashlib
import io
import os
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import zlib
from concurrent.futures import ThreadPoolExecutor
import time
from pathlib import Path
from urllib.parse import urljoin

RAIZ_GITLAB = "https://gitlab.archlinux.org/archlinux/packaging/packages"
CHAVEIRO_PACMAN = "/etc/pacman.d/gnupg"
# GitLab limits anonymous clones; the waits before each new attempt.
ESPERAS = (0, 30, 90, 240)
CLASSES_OK = ("OK_SOMA", "OK_COMMIT", "OK_PGP", "OK_SUBMODULO", "ASSINATURA")
ESQUEMAS = ("https", "git+https", "hg+https")
SOMAS_FORTES = (("b2sums", "blake2b"), ("sha512sums", "sha512"), ("sha384sums", "sha384"),
                ("sha256sums", "sha256"), ("sha224sums", "sha224"))
EXT_ASSINATURA = (".sig", ".sign", ".asc")
# Official second address of a VCS source, used only after a download failure. The content is
# fixed by the checksum of the signed PKGBUILD, not by the address.
ESPELHOS = {
    "https://gitlab.kitware.com/cmake/cmake.git": "https://github.com/Kitware/CMake.git",
    "https://git.gnu.org.ua/gdbm.git": "https://git.savannah.gnu.org/git/gdbm.git",
    # The mirrors the coreutils maintainers keep; the signed tag, the sums and the gitlink
    # of the main source fix the content.
    "https://git.savannah.gnu.org/git/coreutils.git": "https://github.com/coreutils/coreutils.git",
    "https://git.savannah.gnu.org/git/gnulib.git": "https://github.com/coreutils/gnulib.git",
}


class Falha(Exception):
    """One reason why a pkgbase has no complete checked source."""


def executar_real(cmd, cwd=None, env=None, timeout=None, saida=None):
    """Returns (rc, stdout, stderr); with `saida`, stdout goes to that file."""
    try:
        if saida is None:
            p = subprocess.run(cmd, cwd=cwd, env=env, timeout=timeout, capture_output=True, text=True,
                               errors="replace", check=False)
            return p.returncode, p.stdout, p.stderr
        with open(saida, "wb") as destino:
            p = subprocess.run(cmd, cwd=cwd, env=env, timeout=timeout, stdout=destino,
                               stderr=subprocess.PIPE, check=False)
        return p.returncode, "", p.stderr.decode(errors="replace")
    except subprocess.TimeoutExpired:
        return 124, "", f"timeout after {timeout}s"
    except OSError as erro:
        return 127, "", str(erro)


EXECUTAR = executar_real


def tag_de(versao):
    # Packaging tags: the epoch separator ':' becomes '-' and '~' becomes '.'.
    return versao.replace(":", "-").replace("~", ".")


def projeto_de(pkgbase):
    # GitLab project paths do not take '+'.
    return re.sub(r"([a-zA-Z0-9]+)\+([a-zA-Z]+)", r"\1-\2", pkgbase).replace("+", "plus")


# makepkg reads --config instead of /etc/makepkg.conf: the image's own file, then every curl agent
# gets a connect cap, a minimum speed and a total cap. A stalled host fails in minutes, not in the
# ~50 min the job lost before. The sums and signatures are still checked; only the wait shrinks.
CURL_FALHA_RAPIDA = "--connect-timeout 30 --speed-limit 1000 --speed-time 60 --max-time 1200"
MAKEPKG_CONF_FALHA_RAPIDA = (
    "source /etc/makepkg.conf\n"
    f'DLAGENTS=("${{DLAGENTS[@]/curl /curl {CURL_FALHA_RAPIDA} }}")\n'
)
# git over HTTP: abort a transfer below 1000 B/s for 60 s (the same stall rule as curl).
GIT_FALHA_RAPIDA = {"GIT_HTTP_LOW_SPEED_LIMIT": "1000", "GIT_HTTP_LOW_SPEED_TIME": "60"}

# Second address of a plain file, (URL pattern, replacement). The signed sum decides what is
# accepted. gmplib.org refuses the CI runners. libedit: Debian's copy, under Debian's file name
# (leader's approval of 28/12/2026).
ESPELHOS_ARQUIVO = (
    (r"^https://gmplib\.org/download/gmp/(.+)$", r"https://ftp.gnu.org/gnu/gmp/\1"),
    (r"^https://thrysoee\.dk/editline/+libedit-(\d+)-([\d.]+)\.tar\.gz$",
     r"https://deb.debian.org/debian/pool/main/libe/libedit/libedit_\2-\1.orig.tar.gz"),
)


ARQUIVO_GITLAB = re.compile(r"^https://[^?#]+/-/archive/[^?#]+/([^/?#]+)\.tar\.gz$")


# The rebuild reads a file that just missed its signed sum: untrusted bytes, so bounded.
TETO_TAR = 512 * 1024 * 1024


def descomprimir(arquivo):
    """The content of a single-member gzip file, at most TETO_TAR bytes; ValueError otherwise."""
    fluxo, saida = zlib.decompressobj(wbits=31), bytearray()
    with open(arquivo, "rb") as f:
        while not fluxo.eof:
            bloco = f.read(1 << 20)
            if not bloco:
                raise ValueError("truncated gzip")
            saida += fluxo.decompress(bloco, TETO_TAR + 1 - len(saida))
            if len(saida) > TETO_TAR:
                raise ValueError("archive larger than the cap")
        if fluxo.unused_data or f.read(1):
            raise ValueError("data after the gzip member")
    return saida


def renomear_topo(tar, novo_de):
    """The bytes of a `git archive` tar with its top folder renamed, header by header, the way
    git writes them (ustar name and prefix). `novo_de(old, commit)` gives the new name.
    ValueError for anything else, such as a path that needs a pax record."""
    saida, i, antigo, novo, commit = bytearray(), 0, None, None, ""
    while i + 512 <= len(tar) and tar[i:i + 512] != bytes(512):
        cab = bytearray(tar[i:i + 512])
        campo = bytes(cab[124:136]).rstrip(b"\0 ")
        if not re.fullmatch(rb"[0-7]*", campo):  # int() would take a sign: -512 never advances
            raise ValueError("size field is not octal")
        fim = i + 512 + (int(campo or b"0", 8) + 511) // 512 * 512
        if fim > len(tar):
            raise ValueError("size past the end of the archive")
        corpo = tar[i + 512:fim]
        tipo = bytes(cab[156:157])
        if tipo == b"g":  # global pax header: its comment is the commit id
            achado = re.search(rb"comment=([0-9a-f]{40})\n", corpo)
            commit = achado.group(1).decode() if achado else ""
        elif tipo == b"x":
            raise ValueError("pax record")
        else:
            nome, prefixo = bytes(cab[:100]).split(b"\0")[0], bytes(cab[345:500]).split(b"\0")[0]
            caminho = prefixo + b"/" + nome if prefixo else nome
            if antigo is None:
                antigo = caminho.split(b"/")[0]
                novo = novo_de(antigo.decode(), commit).encode()
            if not caminho.startswith(antigo + b"/"):
                raise ValueError("more than one top folder")
            caminho = novo + caminho[len(antigo):]
            nome, prefixo = caminho, b""
            if len(caminho) > 100:
                corte = caminho.rfind(b"/", 0, min(len(caminho) - 1, 156))
                prefixo, nome = caminho[:max(corte, 0)], caminho[corte + 1:]
                if corte <= 0 or len(nome) > 100:
                    raise ValueError("path too long for ustar")
            cab[:100], cab[345:500] = nome.ljust(100, b"\0"), prefixo.ljust(155, b"\0")
            cab[148:156] = b" " * 8
            cab[148:156] = b"%07o\0" % sum(cab)
        saida += cab + corpo
        i = fim
    if antigo is None:
        raise ValueError("empty archive")
    registro = 512 * 20  # git pads with zeros to a whole record, after two empty blocks
    saida += bytes((len(saida) + 1024 + registro - 1) // registro * registro - len(saida))
    return bytes(saida)


def resumo_de(caminho, algoritmo="sha256"):
    h = hashlib.new(algoritmo)
    with open(caminho, "rb") as f:
        for bloco in iter(lambda: f.read(1 << 20), b""):
            h.update(bloco)
    return h.hexdigest()


def ler_pares(lista):
    pares = []
    for linha in Path(lista).read_text(encoding="utf-8").splitlines():
        partes = linha.split()
        if len(partes) == 3:
            pares.append((partes[1], partes[2]))  # (pkgbase, version)
    return sorted(set(pares))


def ler_lock(caminho):
    travas = {}
    for linha in Path(caminho).read_text(encoding="utf-8").splitlines():
        partes = linha.split()
        if not partes or partes[0].startswith("#"):
            continue
        if len(partes) != 4 or not re.fullmatch(r"[0-9a-f]{40}", partes[3]) or partes[0] in travas:
            raise ValueError(f"linha invalida ou repetida no lock: {linha}")
        travas[partes[0]] = tuple(partes[1:])
    return travas


class Fonte:
    """One entry of a source array of .SRCINFO, with its sums."""

    def __init__(self, entrada, somas):
        nome, separador, url = entrada.partition("::")
        if not separador:
            nome, url = "", entrada
        self.local = "://" not in url
        self.esquema = "" if self.local else url.split("://", 1)[0]
        self.vcs = self.esquema.split("+")[0] if "+" in self.esquema else ""
        self.url, _, fragmento = url.partition("#")
        self.assinada = "?signed" in url
        fragmento = fragmento.split("?")[0]
        self.chave_fragmento, _, self.valor_fragmento = fragmento.partition("=")
        self.url = self.url.split("?")[0] if self.vcs else url.split("#")[0]
        if nome:
            self.nome = nome
        elif self.vcs:
            self.nome = self.url.rstrip("/").rsplit("/", 1)[-1]
            if self.vcs == "git":
                self.nome = self.nome.split(".git")[0]
        else:
            self.nome = entrada.rsplit("/", 1)[-1]
        self.somas = somas

    def forte(self):
        """(algorithm, value) of the strongest real checksum, or None."""
        for chave, algoritmo in SOMAS_FORTES:
            if self.somas.get(chave, "SKIP") != "SKIP":
                return algoritmo, self.somas[chave]
        return None


def ler_srcinfo(texto):
    """Returns (sources, validpgpkeys) of the global section of .SRCINFO."""
    campos = {}
    for linha in texto.splitlines():
        if linha.startswith("pkgname"):
            break
        chave, separador, valor = linha.strip().partition(" = ")
        if separador:
            campos.setdefault(chave, []).append(valor)
    fontes = []
    for sufixo in ("", "_x86_64"):
        entradas = campos.get("source" + sufixo, [])
        for i, entrada in enumerate(entradas):
            somas = {}
            for chave in ("b2sums", "sha512sums", "sha384sums", "sha256sums", "sha224sums", "sha1sums",
                          "md5sums"):
                lista = campos.get(chave + sufixo, [])
                if lista:
                    if len(lista) != len(entradas):
                        raise Falha(f"{chave}{sufixo}: {len(lista)} somas para {len(entradas)} fontes")
                    somas[chave] = lista[i]
            fontes.append(Fonte(entrada, somas))
    chaves = [c.replace(" ", "").upper().rstrip("!") for c in campos.get("validpgpkeys", [])]
    return fontes, chaves


class Pacote:
    """Resolution of one pkgbase. Every command and its output go to the log."""

    def __init__(self, pkgbase, versao, cfg):
        self.pkgbase, self.versao, self.cfg = pkgbase, versao, cfg
        self.raiz = Path(cfg["trabalho"]) / pkgbase
        self.repo = self.raiz / "repo"
        self.srcdest = self.raiz / "src"
        self.gnupg = self.raiz / "g"
        self.pasta = Path(cfg["destino"]) / pkgbase / tag_de(versao)  # no ":" in a path
        self.log = Path(cfg["logs"]) / f"{pkgbase}.log"
        self.linhas = []
        self.pgp = ""  # why the upstream PGP did not verify, when it did not
        self.refeitos = set()  # archives whose top folder was renamed to match the signed sum
        self.env = {**os.environ, "GNUPGHOME": str(self.gnupg), "SRCDEST": str(self.srcdest),
                    "GIT_TERMINAL_PROMPT": "0", **GIT_FALHA_RAPIDA}

    def rodar(self, cmd, cwd=None, env=None, saida=None, registrar=True):
        rc, out, err = EXECUTAR(cmd, cwd=cwd, env=env or self.env, timeout=self.cfg["tempo_limite"],
                                saida=saida)
        with open(self.log, "a", encoding="utf-8") as log:
            log.write(f"$ {' '.join(cmd)}\n{out if registrar else ''}{err}[rc {rc}]\n")
        return rc, out, err

    def git(self, repo, *args, **kwargs):
        ambiente = {**self.env, "GIT_CONFIG_GLOBAL": os.devnull, "GIT_CONFIG_SYSTEM": os.devnull}
        return self.rodar(["git", "-c", "core.abbrev=no", "-C", str(repo), *args], env=ambiente, **kwargs)

    def linha(self, classe, arquivo, origem):
        self.linhas.append(f"{classe} {self.pkgbase} {self.versao} {arquivo.name} {resumo_de(arquivo)} {origem}")

    def clonar(self, tag):
        url = f"{RAIZ_GITLAB}/{projeto_de(self.pkgbase)}.git"
        for espera in self.cfg["esperas"]:
            time.sleep(espera)
            shutil.rmtree(self.repo, ignore_errors=True)
            rc, _, err = self.rodar(["git", "clone", "--depth", "1", "--branch", tag, url, str(self.repo)])
            if rc == 0:
                return
        raise Falha(f"clone do tag {tag} rc {rc}: {ultima(err)}")

    def autenticar(self, tag, commit):
        rc, out, _ = self.git(self.repo, "rev-parse", "HEAD")
        if rc != 0 or out.strip() != commit:
            raise Falha(f"commit do tag {out.strip() or '?'} diferente do lock {commit}")
        self.gnupg.mkdir(mode=0o700)
        for nome in ("pubring.gpg", "pubring.kbx", "trustdb.gpg"):
            origem = Path(self.cfg["chaveiro"]) / nome
            if origem.is_file():
                shutil.copy(origem, self.gnupg / nome)
        erro = autenticar_tag(self.git, self.repo, tag, self.versao, commit)
        if erro:
            raise Falha(erro)

    def importar_chaves(self, chaves):
        arquivos = sorted(str(p) for p in (self.repo / "keys" / "pgp").glob("*.asc"))
        if arquivos:
            self.rodar(["gpg", "--batch", "--import", *arquivos])
        if not chaves:
            return
        rc, out, _ = self.rodar(["gpg", "--batch", "--list-keys", "--with-colons", "--fingerprint",
                                 "--fingerprint"], registrar=False)
        presentes = {l.split(":")[9] for l in out.splitlines() if l.startswith("fpr:")}
        faltam = [c for c in chaves if c not in presentes]
        if rc != 0 or faltam:
            raise Falha(f"chave de validpgpkeys ausente do keys/pgp: {' '.join(faltam) or 'gpg falhou'}")

    def ler_antes_de_executar(self):
        info = self.repo / ".SRCINFO"
        if not info.is_file():
            raise Falha("sem .SRCINFO no repositorio de empacotamento")
        fontes, chaves = ler_srcinfo(info.read_text(encoding="utf-8", errors="replace"))
        for f in fontes:
            if f.local:
                alvo = (self.repo / f.url).resolve()
                if not alvo.is_file() or self.repo.resolve() not in alvo.parents:
                    raise Falha(f"fonte local ausente da arvore: {f.url}")
            elif f.esquema not in ESQUEMAS:
                raise Falha(f"esquema de fonte recusado ({f.esquema}): {f.url}")
            if not f.nome or "/" in f.nome or f.nome.startswith(".") or f.nome.split() != [f.nome]:
                raise Falha(f"nome de fonte recusado: {f.nome!r}")
        return fontes, chaves

    def baixar_do_espelho(self, fontes):
        """makepkg keeps a file already in SRCDEST, and still checks its sums."""
        for f in fontes:
            destino = self.srcdest / f.nome
            for padrao, novo in ESPELHOS_ARQUIVO:
                if re.match(padrao, f.url) and not destino.is_file():
                    self.rodar(["curl", "--fail", "--location", "--silent", "--show-error", "--proto", "=https",
                                "--max-time", "600", "-o", str(destino), re.sub(padrao, novo, f.url)])

    def refazer_arquivos(self, fontes):
        """For each GitLab archive that misses its signed sum: the two names GitLab gives the top
        folder, `name` and `name-<commit>`. Replaces the file only on an exact match."""
        refez = False
        for f in fontes:
            arquivo, forte = self.srcdest / f.nome, f.forte()
            achado = ARQUIVO_GITLAB.match(f.url)
            if not (achado and forte and arquivo.is_file()) or resumo_de(arquivo, forte[0]) == forte[1]:
                continue
            base = achado.group(1)
            tar, novo = self.raiz / "refeito.tar", self.raiz / "refeito.tar.gz"
            for com_commit in (False, True):
                def nome_novo(antigo, commit, com_commit=com_commit):
                    if antigo not in (base, f"{base}-{commit}") or (com_commit and not commit):
                        raise ValueError(f"unexpected top folder {antigo}")
                    return f"{base}-{commit}" if com_commit else base

                try:
                    tar.write_bytes(renomear_topo(descomprimir(arquivo), nome_novo))
                except (ValueError, OSError, zlib.error):
                    continue  # not such an archive: the sum failure stands
                # GNU gzip, not zlib: the signed sum is over the compressed bytes
                rc = self.rodar(["gzip", "-c", "-n", "-6", str(tar)], saida=str(novo))[0]
                if rc == 0 and resumo_de(novo, forte[0]) == forte[1]:
                    novo.replace(arquivo)
                    self.refeitos.add(f.nome)
                    refez = True
                    print(f"ARQUIVO {self.pkgbase} {f.nome}: top folder renamed, signed {forte[0]} matches")
                    break
        return refez

    def makepkg(self, fontes):
        self.srcdest.mkdir(exist_ok=True)
        ambiente = dict(self.env)
        # A dead host (no TCP connect) cost about 136 s per curl try; with the default connect
        # wait a package took about 52 min. The image's config, with curl's connect capped.
        config_curl = self.raiz / "makepkg.conf"
        config_curl.write_text(MAKEPKG_CONF_FALHA_RAPIDA, encoding="utf-8")
        comando = ["makepkg", "--config", str(config_curl), "--verifysource", "--noconfirm", "--nodeps"]
        for espera in self.cfg["esperas"] + (0,):
            time.sleep(espera)
            rc, out, err = self.rodar(comando, cwd=str(self.repo), env=ambiente)
            if rc != 0 and "did not pass the validity check" in out + err and self.refazer_arquivos(fontes):
                rc, out, err = self.rodar(comando, cwd=str(self.repo), env=ambiente)  # it checks again
            # only a download failure is worth another try; a sum or signature failure is final
            if rc == 0 or "Failure while downloading" not in out + err:
                break
            config = self.raiz / "espelhos.gitconfig"
            config.write_text("[include]\n\tpath = /etc/makepkg.d/gitconfig\n" + "".join(f'[url "{novo}"]\n\tinsteadOf = {velho}\n'
                                      for velho, novo in ESPELHOS.items()), encoding="utf-8")
            ambiente["MAKEPKG_GIT_CONFIG"] = str(config)
            self.baixar_do_espelho(fontes)
        if rc == 0:
            return
        erros = [l for l in (out + err).splitlines() if "ERROR" in l or "FAILED" in l or "fatal:" in l]
        motivo = "; ".join(e.strip() for e in erros[-4:]) or ultima(err or out)
        # makepkg downloads everything and checks the sums before the signatures: when only the
        # upstream PGP fails, our own checks decide, and only a strong checksum is accepted.
        if "PGP signatures could not be verified" not in out + err:
            raise Falha(f"makepkg rc {rc}: {motivo}")
        self.pgp = motivo

    def conferir_arquivo(self, f, fontes, conferidos):
        """A plain file: downloaded by makepkg or carried in the packaging tree."""
        caminho = self.srcdest / f.nome
        na_arvore = not caminho.is_file()
        if na_arvore:
            caminho = self.repo / (f.url if f.local else f.nome)
        if not caminho.is_file():
            raise Falha(f"arquivo da fonte nao foi obtido: {f.nome}")
        forte = f.forte()
        if forte and resumo_de(caminho, forte[0]) != forte[1]:
            raise Falha(f"soma diferente do .SRCINFO: {f.nome}")
        if f.local or na_arvore:
            return  # part of the packaging archive
        if forte:
            classe = "OK_SOMA"
        elif f.nome.endswith(EXT_ASSINATURA) and base_assinada(f.nome, fontes):
            classe = "ASSINATURA"
        elif any(o.nome in {f.nome + e for e in EXT_ASSINATURA} for o in fontes):
            if self.pgp:
                raise Falha(f"fonte sem soma forte e a PGP nao conferiu: {f.nome}")
            classe = "OK_PGP"  # makepkg verified the detached signature
        else:
            raise Falha(f"fonte sem soma forte e sem assinatura: {f.nome}")
        nota = " (top folder of the archive renamed)" if f.nome in self.refeitos else ""
        self.copiar(classe, caminho, f.url + nota)
        conferidos.add(f.nome)

    def copiar(self, classe, origem, endereco):
        alvo = self.pasta / origem.name
        shutil.copy2(origem, alvo)
        self.linha(classe, alvo, endereco)

    def arquivar(self, f, repo, ref, classe, endereco):
        """VCS source to tar, with the recipe of /usr/share/makepkg/source/<vcs>.sh."""
        alvo = self.pasta / f"{f.nome}-{re.sub(r'[^A-Za-z0-9._+-]', '_', ref)}.tar"
        if f.vcs == "git":
            rc, _, err = self.git(repo, "archive", "--format", "tar", ref, saida=str(alvo))
        else:
            rc, _, err = self.rodar(["hg", "--repository", str(repo), "archive", "--type", "tar", "--rev", ref, "-"],
                                    saida=str(alvo))
        if rc != 0:
            alvo.unlink(missing_ok=True)
            raise Falha(f"archive de {f.nome} em {ref} rc {rc}: {ultima(err)}")
        forte = f.forte()
        if forte:
            if resumo_de(alvo, forte[0]) != forte[1]:
                alvo.unlink()
                raise Falha(f"soma do archive diferente do .SRCINFO: {f.nome} em {ref}")
            classe = "OK_SOMA"
        elif classe is None:
            alvo.unlink()
            raise Falha(f"fonte VCS com SKIP sem commit nem assinatura: {f.nome}")
        self.linha(classe, alvo, endereco)

    def conferir_vcs(self, f, arquivadas):
        repo = self.srcdest / f.nome
        if not repo.is_dir():
            raise Falha(f"fonte VCS sem copia local: {f.nome}")
        chave, valor = f.chave_fragmento, f.valor_fragmento
        if chave not in ("tag", "commit", "revision"):
            raise Falha(f"fonte VCS sem commit, tag ou submodulo declarado: {f.nome} ({chave or 'sem fragmento'})")
        classe = None
        if chave == "commit":
            classe = "OK_COMMIT"
        elif f.assinada and not self.pgp:
            classe = "OK_PGP"
        ref = valor
        self.arquivar(f, repo, ref, classe, f.url)
        arquivadas.append((f, repo, ref))

    def submodulos(self, pendentes, arquivadas):
        """SKIP without fragment: only a submodule the checked main source declares,
        at the commit of its gitlink (also submodules of submodules)."""
        while pendentes:
            achou = None
            for f in pendentes:
                for principal, repo, ref in arquivadas:
                    commit = self.gitlink(principal, repo, ref, f.url)
                    if commit:
                        achou = (f, commit, principal)
                        break
                if achou:
                    break
            if not achou:
                nomes = ", ".join(f"{f.nome} ({f.url})" for f in pendentes)
                raise Falha(f"SKIP sem gitlink em projeto principal conferido: {nomes}")
            f, commit, principal = achou
            repo = self.srcdest / f.nome
            if not repo.is_dir() or self.git(repo, "cat-file", "-e", f"{commit}^{{commit}}")[0] != 0:
                raise Falha(f"submodulo {f.nome}: o commit {commit} do gitlink nao esta na copia")
            self.arquivar(f, repo, commit, "OK_SUBMODULO", f"{f.url} (gitlink de {principal.nome})")
            pendentes.remove(f)
            arquivadas.append((f, repo, commit))

    def gitlink(self, principal, repo, ref, url):
        if principal.vcs != "git":
            return None
        rc, out, _ = self.git(repo, "config", "--blob", f"{ref}:.gitmodules", "--list")
        if rc != 0:
            return None
        campos = dict(l.split("=", 1) for l in out.splitlines() if "=" in l)
        for chave, declarada in campos.items():
            if not (chave.startswith("submodule.") and chave.endswith(".url")):
                continue
            if declarada.startswith("."):
                declarada = urljoin(principal.url.removeprefix("git+").rstrip("/") + "/", declarada)
            if mesma_origem(declarada, url):
                caminho = campos.get(chave[:-4] + ".path")
                rc, arvore, _ = self.git(repo, "ls-tree", ref, "--", caminho or "")
                achado = re.match(r"160000 commit ([0-9a-f]{40})\t", arvore)
                if caminho and rc == 0 and achado:
                    return achado.group(1)
        return None

    def resolver(self, trava):
        self.raiz.mkdir(parents=True)
        self.pasta.mkdir(parents=True, exist_ok=True)
        if trava is None:
            raise Falha("pkgbase fora do lock (fontes.lock)")
        versao, tag, commit = trava
        if versao != self.versao or tag != tag_de(self.versao):
            raise Falha(f"lock diz versao {versao} tag {tag}; a imagem tem {self.versao}")
        self.clonar(tag)
        self.autenticar(tag, commit)
        fontes, chaves = self.ler_antes_de_executar()
        pacote = self.pasta / f"{self.pkgbase}-{tag}-empacotamento.tar"
        rc, _, err = self.git(self.repo, "archive", "--format", "tar", "HEAD", saida=str(pacote))
        if rc != 0:
            raise Falha(f"archive do empacotamento rc {rc}: {ultima(err)}")
        self.linha("OK_PGP", pacote, f"{RAIZ_GITLAB}/{projeto_de(self.pkgbase)}/-/tree/{tag}")
        self.importar_chaves(chaves)
        self.makepkg(fontes)
        esperados = {f.nome for f in fontes if not f.local}
        plantados = sorted(p.name for p in self.srcdest.iterdir() if p.name not in esperados)
        if plantados:
            raise Falha(f"arquivo plantado no SRCDEST, fora das fontes: {' '.join(plantados)}")
        arquivadas, pendentes, conferidos, erros = [], [], set(), []
        for f in fontes:
            try:
                if not f.vcs:
                    if f.nome not in conferidos:
                        self.conferir_arquivo(f, fontes, conferidos)
                elif not f.chave_fragmento and not f.forte():
                    pendentes.append(f)
                else:
                    self.conferir_vcs(f, arquivadas)
            except Falha as erro:
                erros.append(str(erro))
        try:
            self.submodulos(pendentes, arquivadas)
        except Falha as erro:
            erros.append(str(erro))
        if erros:
            raise Falha("; ".join(erros))


def ultima(texto):
    linhas = [l for l in texto.strip().splitlines() if l.strip() and "Aborting" not in l]
    return linhas[-1].strip() if linhas else "sem saida"


def base_assinada(nome, fontes):
    """Is there a source that this signature file signs (also the uncompressed one)?"""
    miolo = nome.rsplit(".", 1)[0]
    return any(not f.nome.endswith(EXT_ASSINATURA)
               and (f.nome == miolo or re.sub(r"\.(gz|xz|bz2|zst|lz)$", "", f.nome) == miolo)
               for f in fontes)


def mesma_origem(a, b):
    def limpa(url):
        url = url.removeprefix("git+").rstrip("/").removesuffix(".git").rstrip("/")
        # GNU Savannah serves one repository under two official names; the gitlink hash, not the
        # address, is what fixes the content.
        return re.sub(r"^(?:git|https)://git\.(?:sv|savannah)\.gnu\.org/(?:git/)?", "savannah:", url)

    return limpa(a) == limpa(b)


def autenticar_tag(git, repo, tag, versao, commit):
    """None, or why the signed packaging tag is not acceptable."""
    rc, _, err = git(repo, "-c", "gpg.minTrustLevel=fully", "verify-tag", "--raw", tag)
    if rc != 0:
        return f"verify-tag rc {rc} (assinatura ausente, ruim ou chave sem validade plena): {ultima(err)}"
    rc, texto, _ = git(repo, "cat-file", "tag", tag)
    cabecalho, _, mensagem = texto.partition("\n\n")
    campos = cabecalho.splitlines()
    if rc != 0 or f"object {commit}" not in campos or f"tag {tag}" not in campos:
        return "o objeto assinado do tag nao e deste commit e deste nome"
    primeira = mensagem.splitlines()[0].strip() if mensagem.splitlines() else ""
    if primeira != f"Package release {versao}":
        return f"mensagem assinada do tag ({primeira!r}) nao e a da versao {versao}"
    return None


def escrever_resumo(destino, manifesto, total, sem_pgp=()):
    contagem = {c: sum(1 for l in manifesto if l.startswith(c + " ")) for c in CLASSES_OK}
    falhas = [l for l in manifesto if l.startswith("FALHA ")]
    com_falha = {l.split()[1] for l in falhas}
    texto = ["# Measured by resolve_fontes.py in this run", "",
             f"pkgbases: {total - len(com_falha)} of {total} without failure.", "", "| class | files |",
             "|---|---|"]
    texto += [f"| {c} | {n} |" for c, n in contagem.items()]
    texto += [f"| FALHA | {len(falhas)} |", ""]
    texto += [f"- {l}" for l in falhas]
    texto += [""] + [f"- PGP upstream not verified: {l} (content fixed by the checksum of the "
                     "signed PKGBUILD)" for l in sem_pgp]
    (Path(destino) / "RESUMO.md").write_text("\n".join(texto) + "\n", encoding="utf-8")
    return com_falha


def _resolver_um(par, travas, cfg):
    """One package in its own folder; a worker thread never touches another package's files."""
    pkgbase, versao = par
    pacote = Pacote(pkgbase, versao, cfg)
    try:
        pacote.resolver(travas.get(pkgbase))
    except (Falha, OSError, ValueError) as erro:
        motivo = " ".join(str(erro).split())
        pacote.linhas.append(f"FALHA {pkgbase} {versao} {motivo}")
    shutil.rmtree(pacote.raiz, ignore_errors=True)
    return pacote


def cmd_resolver(lista, destino, tempo_limite, lock, logs, chaveiro=CHAVEIRO_PACMAN, so=None, esperas=ESPERAS,
                 paralelo=1):
    pares = ler_pares(lista)
    if not pares:
        print("FALHOU: lista de pkgbase vazia (GL-40: varredura vazia reprova)")
        return 1
    travas = ler_lock(lock)
    if not travas:
        print("FALHOU: fontes.lock vazio (GL-40)")
        return 1
    manifesto, sem_pgp = [], []
    sobram = sorted(set(travas) - {p for p, _ in pares})
    for pkgbase in sobram:
        manifesto.append(f"FALHA {pkgbase} - linha do lock sem pkgbase na imagem")
    if so:
        pares = [p for p in pares if p[0] in so]
    Path(destino).mkdir(parents=True, exist_ok=True)
    Path(logs).mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="ra-") as trabalho:
        cfg = {"trabalho": trabalho, "destino": destino, "logs": logs, "chaveiro": chaveiro,
               "tempo_limite": tempo_limite, "esperas": esperas}
        # packages resolve in parallel (a stalled host no longer holds the others); results come
        # back in the order of the list, so the manifest and the log do not depend on the timing
        with ThreadPoolExecutor(max_workers=max(1, paralelo)) as pool:
            resultados = pool.map(lambda par: _resolver_um(par, travas, cfg), pares)
            for pacote in resultados:
                manifesto.extend(pacote.linhas)
                if pacote.pgp and not any(l.startswith("FALHA ") for l in pacote.linhas):
                    sem_pgp.append(f"{pacote.pkgbase} {pacote.versao}: {pacote.pgp}")
                    print(f"PGP {pacote.pkgbase} {pacote.versao} {pacote.pgp}")
                print("\n".join(pacote.linhas), flush=True)
    (Path(destino) / "MANIFESTO.txt").write_text("\n".join(manifesto) + "\n", encoding="utf-8")
    com_falha = escrever_resumo(destino, manifesto, len(pares), sem_pgp)
    print(f"resolver: {len(pares) - len(com_falha)} de {len(pares)} pkgbase sem FALHA")
    return 1 if com_falha or not pares else 0


def cmd_conferir(dest, lista=None):
    manifesto = Path(dest) / "MANIFESTO.txt"
    if not manifesto.is_file():
        print("FALHOU: sem MANIFESTO.txt (GL-40)")
        return 1
    linhas = [l for l in manifesto.read_text(encoding="utf-8").splitlines() if l.strip()]
    erros, bases, listados = [], set(), set()
    for linha in linhas:
        partes = linha.split()
        if partes[0] == "FALHA":
            erros.append(linha)
        elif partes[0] not in CLASSES_OK or len(partes) < 6:
            erros.append(f"status desconhecido ou linha incompleta: {linha}")
        else:
            _, pkgbase, versao, arquivo, gravado = partes[:5]
            caminho = Path(dest) / pkgbase / tag_de(versao) / arquivo
            bases.add(pkgbase)
            listados.add(caminho)
            if not caminho.is_file():
                erros.append(f"falta o arquivo {pkgbase}/{versao}/{arquivo}")
            elif resumo_de(caminho) != gravado:
                erros.append(f"sha256 diferente: {pkgbase}/{versao}/{arquivo}")
    if not linhas or not bases:
        erros.append("MANIFESTO sem linha ou sem pkgbase (GL-40)")
    erros += [f"arquivo sem linha no MANIFESTO: {p.relative_to(dest)}"
              for p in Path(dest).glob("*/*/*") if p not in listados]
    if lista:
        pares = ler_pares(lista)
        erros += [f"pkgbase sem fonte no MANIFESTO: {p}" for p, _ in pares if p not in bases]
        if not pares:
            erros.append("lista de pkgbase vazia (GL-40)")
    for e in erros:
        print(f"FALHOU: {e}")
    print(f"conferir: {len(linhas)} linhas no MANIFESTO, {len(bases)} pkgbase, {len(erros)} erro(s)")
    return 1 if erros else 0


def autoteste_gpg():
    """Real git and gpg: the same signed tag passes with a certified key and fails with
    a key that is only present in the keyring."""
    with tempfile.TemporaryDirectory(prefix="sg-") as tmp:
        raiz = Path(tmp)
        base = {**os.environ, "GIT_CONFIG_GLOBAL": os.devnull, "GIT_CONFIG_SYSTEM": os.devnull,
                "GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@example.invalid",
                "GIT_COMMITTER_NAME": "t", "GIT_COMMITTER_EMAIL": "t@example.invalid"}
        casas = {n: raiz / n for n in ("assina", "so_presente")}
        for casa in casas.values():
            casa.mkdir(mode=0o700)

        def rodar(cmd, casa, entrada=None):
            return subprocess.run(cmd, env={**base, "GNUPGHOME": str(casas[casa])}, input=entrada,
                                  capture_output=True, text=True, check=False, timeout=120)

        passos = [rodar(["gpg", "--batch", "--passphrase", "", "--quick-gen-key", "T <t@example.invalid>",
                         "default", "default", "never"], "assina"),
                  rodar(["git", "init", "-q", str(raiz / "r")], "assina"),
                  rodar(["git", "-C", str(raiz / "r"), "commit", "-q", "--allow-empty", "-m", "c"], "assina"),
                  rodar(["git", "-C", str(raiz / "r"), "tag", "-u", "t@example.invalid", "-m",
                         "Package release 1:1-1", "1-1-1"], "assina")]
        publica = rodar(["gpg", "--batch", "--armor", "--export"], "assina").stdout
        passos.append(rodar(["gpg", "--batch", "--import"], "so_presente", publica))
        ruins = [p for p in passos if p.returncode != 0]
        if ruins:
            print(f"selftest-gpg FALHOU na montagem: {ruins[0].stderr}")
            return 1
        commit = rodar(["git", "-C", str(raiz / "r"), "rev-parse", "HEAD"], "assina").stdout.strip()

        def veredito(casa):
            def git(repo, *args):
                p = rodar(["git", "-C", str(repo), *args], casa)
                return p.returncode, p.stdout, p.stderr

            return autenticar_tag(git, raiz / "r", "1-1-1", "1:1-1", commit)

        sem_nivel = rodar(["git", "-C", str(raiz / "r"), "verify-tag", "1-1-1"], "so_presente").returncode
        certificada, presente = veredito("assina"), veredito("so_presente")
        for casa in casas:
            with contextlib.suppress(OSError):
                rodar(["gpgconf", "--kill", "all"], casa)
    controles = [("key with full trust passes", certificada is None),
                 ("without minTrustLevel the uncertified key passes git", sem_nivel == 0),
                 ("key present but not certified fails", presente is not None and "verify-tag" in presente)]
    for nome, ok in controles:
        print(f"selftest-gpg {nome}: {'ok' if ok else 'FALHOU'}")
    return 0 if all(ok for _, ok in controles) else 1


def main(argv=None):
    p = argparse.ArgumentParser(description="copia das fontes da imagem Arch")
    p.add_argument("--lista")
    p.add_argument("--destino")
    p.add_argument("--lock")
    p.add_argument("--logs")
    p.add_argument("--so", nargs="*", help="resolve only these pkgbases (diagnosis)")
    p.add_argument("--tempo-limite", type=int, default=900)
    # 3 by default: GitLab limits anonymous clones (see ESPERAS), so more workers only add retries
    p.add_argument("--paralelo", type=int, default=3)
    p.add_argument("--conferir")
    p.add_argument("--selftest", action="store_true")
    p.add_argument("--selftest-gpg", action="store_true")
    a = p.parse_args(argv)
    if a.selftest:
        return autoteste()
    if a.selftest_gpg:
        return autoteste_gpg()
    if a.conferir:
        return cmd_conferir(a.conferir, a.lista)
    if not (a.lista and a.destino and a.lock and a.logs):
        p.error("use --lista, --destino, --lock e --logs, ou --conferir")
    return cmd_resolver(a.lista, a.destino, a.tempo_limite, a.lock, a.logs, so=a.so, paralelo=a.paralelo)


# ---------------------------------------------------------------------------
# Selftest (no network). The doubles stand in for git, makepkg, gpg and hg by
# replacing EXECUTAR, so it runs on every system. Each control runs alone and an
# exception counts as a failed control (GL-40: zero controls fails).
# ---------------------------------------------------------------------------
_V = "1:1.8.13-1"
_T = "1-1.8.13-1"
_C = "a" * 40
_FPR = "B" * 40


def _soma(dados):
    return hashlib.sha256(dados).hexdigest()


def _srcinfo(fontes, somas, chaves=()):
    linhas = ["pkgbase = alvo"]
    linhas += [f"\tsource = {f}" for f in fontes]
    linhas += [f"\tvalidpgpkeys = {k}" for k in chaves]
    linhas += [f"\tsha256sums = {s}" for s in somas]
    return "\n".join(linhas + ["", "pkgname = alvo", ""])


def _cenario(**mudancas):
    base = {
        "srcinfo": _srcinfo(["https://exemplo.invalid/a-1.tar.gz"], [_soma(b"tarball")]),
        "baixados": {"a-1.tar.gz": b"tarball"},
        "repos": [],
        "gitmodules": "",
        "gitlink": "",
        "verify_rc": 0,
        "head": _C,
        "mensagem": f"Package release {_V}",
        "trava": f"alvo {_V} {_T} {_C}",
        "chaves": [],
    }
    base.update(mudancas)
    return base


class _Duble:
    def __init__(self, c):
        self.c = c
        self.chamadas = []
        self.ambientes = []
        self.configs = []

    def __call__(self, cmd, cwd=None, env=None, timeout=None, saida=None):
        self.chamadas.append(list(cmd))
        self.ambientes.append(dict(env or {}))
        c = self.c
        if cmd[0] == "makepkg":
            if "--config" in cmd:  # the file is removed with the package: read it here
                self.configs.append(Path(cmd[cmd.index("--config") + 1]).read_text(encoding="utf-8"))
            falta = [n for n in c.get("so_curl", ()) if not (Path(env["SRCDEST"]) / n).is_file()]
            if falta:
                return 1, "", f"==> ERROR: Failure while downloading {falta[0]}"
            if c.get("so_espelho") and "insteadOf" not in _config_do_git(env):
                return 1, "", "==> ERROR: Failure while downloading alvo git repo"
            destino = Path(env["SRCDEST"])
            for nome, dados in c["baixados"].items():
                if not (destino / nome).is_file():  # like makepkg: a file already there is kept
                    (destino / nome).write_bytes(dados)
            for nome, soma in c.get("confere_soma", {}).items():
                if _soma((destino / nome).read_bytes()) != soma:
                    return 1, "", (f"    {nome} ... FAILED\n"
                                   "==> ERROR: One or more files did not pass the validity check!")
            for nome in c["repos"]:
                (destino / nome).mkdir(exist_ok=True)
            if c.get("pgp_falha"):
                return 1, "", "==> ERROR: One or more PGP signatures could not be verified!"
            return 0, "", ""
        if cmd[0] == "gzip":  # real tool: the exact bytes are what is under test
            return executar_real(cmd, cwd=cwd, env=env, timeout=timeout, saida=saida)
        if cmd[0] == "curl":
            Path(cmd[cmd.index("-o") + 1]).write_bytes(c["espelho"][cmd[-1]])
            return 0, "", ""
        if cmd[0] == "gpg":
            if "--list-keys" in cmd:
                return 0, "".join(f"fpr:::::::::{k}:\n" for k in c["chaves"]), ""
            return 0, "", ""
        if "clone" in cmd:
            alvo = Path(cmd[-1])
            alvo.mkdir(parents=True)
            (alvo / ".SRCINFO").write_text(c["srcinfo"], encoding="utf-8")
            (alvo / "PKGBUILD").write_text("# fake\n", encoding="utf-8")
            return 0, "", ""
        if "rev-parse" in cmd:
            return 0, c["head"] + "\n", ""
        if "verify-tag" in cmd:
            return c["verify_rc"], "", "fake verify-tag"
        if "cat-file" in cmd and "tag" in cmd:
            return 0, f"object {c['head']}\ntype commit\ntag {_T}\ntagger x <x> 0 +0000\n\n{c['mensagem']}\n", ""
        if "cat-file" in cmd:
            return 0, "", ""
        if "config" in cmd:
            return (0, c["gitmodules"], "") if c["gitmodules"] else (1, "", "no .gitmodules")
        if "ls-tree" in cmd:
            return 0, c["gitlink"], ""
        if "archive" in cmd:
            repo = Path(cmd[cmd.index("-C") + 1]).name if "-C" in cmd else "?"
            Path(saida).write_bytes(f"tar of {repo}".encode())
            return 0, "", ""
        return 127, "", f"unexpected command {cmd}"


def _config_do_git(env):
    caminho = Path(env.get("MAKEPKG_GIT_CONFIG", os.devnull))  # makepkg nulls GIT_CONFIG_GLOBAL
    return caminho.read_text(encoding="utf-8") if caminho.is_file() else ""


def _rodar(c, tmp):
    """Runs cmd_resolver on one fake package; returns (rc, manifest text, double)."""
    global EXECUTAR
    tmp = Path(tmp)
    (tmp / "lista.txt").write_text(f"alvo alvo {_V}\n", encoding="utf-8")
    (tmp / "fontes.lock").write_text(c["trava"] + "\n", encoding="utf-8")
    (tmp / "chaveiro").mkdir()
    duble = _Duble(c)
    antes = EXECUTAR
    EXECUTAR = duble
    try:
        with contextlib.redirect_stdout(io.StringIO()):
            rc = cmd_resolver(str(tmp / "lista.txt"), str(tmp / "copia"), 60, str(tmp / "fontes.lock"),
                              str(tmp / "logs"), str(tmp / "chaveiro"), esperas=(0,))
    finally:
        EXECUTAR = antes
    return rc, (tmp / "copia" / "MANIFESTO.txt").read_text(encoding="utf-8"), duble


def _espera(c, classes=(), falha=None):
    """One control: resolve the scenario and compare the manifest classes."""
    with tempfile.TemporaryDirectory() as tmp:
        rc, texto, _ = _rodar(c, tmp)
    vistas = [l.split()[0] for l in texto.splitlines()]
    if falha is not None:
        return rc != 0 and any(l.startswith("FALHA ") and falha in l for l in texto.splitlines())
    return rc == 0 and "FALHA" not in vistas and all(k in vistas for k in classes)


def _controle_minimo_de_confianca():
    with tempfile.TemporaryDirectory() as tmp:
        _, _, duble = _rodar(_cenario(), tmp)
    return any("verify-tag" in c and "gpg.minTrustLevel=fully" in c for c in duble.chamadas)


def _controle_pastas_portaveis():
    """An epoch must not leave ':' in any path of the copy (Windows and artifacts refuse it)."""
    with tempfile.TemporaryDirectory() as tmp:
        rc, _, _ = _rodar(_cenario(), tmp)
        partes = [p.name for p in (Path(tmp) / "copia").rglob("*")]
    return rc == 0 and _T in partes and not any(":" in n for n in partes)


def _controle_conferir(texto, esperado_ok):
    with tempfile.TemporaryDirectory() as tmp:
        (Path(tmp) / "MANIFESTO.txt").write_text(texto, encoding="utf-8")
        (Path(tmp) / "alvo" / "1").mkdir(parents=True)
        (Path(tmp) / "alvo" / "1" / "f").write_bytes(b"x")
        with contextlib.redirect_stdout(io.StringIO()):
            rc = cmd_conferir(tmp)
    return (rc == 0) == esperado_ok


def _controle_licencas(licenca, com_pasta, spdx, esperado_ok, nome="alvo", base="alvo", aviso=False):
    import confere_fonte

    with tempfile.TemporaryDirectory() as tmp:
        raiz = Path(tmp)
        if aviso:
            alvo = raiz / "usr" / "share" / "licenses" / nome
            alvo.mkdir(parents=True, exist_ok=True)
            (alvo / "NOTICE").write_text("notice", encoding="utf-8")
        (raiz / "lista.txt").write_text(f"{nome} 1-1\n", encoding="utf-8")
        desc = raiz / "var" / "lib" / "pacman" / "local" / f"{nome}-1-1"
        desc.mkdir(parents=True)
        (desc / "desc").write_text(f"%NAME%\n{nome}\n\n%BASE%\n{base}\n\n%LICENSE%\n{licenca}\n\n", encoding="utf-8")
        (raiz / "usr" / "share" / "licenses" / "spdx").mkdir(parents=True)
        if com_pasta:
            (raiz / "usr" / "share" / "licenses" / (base if com_pasta == "base" else nome)).mkdir()
        for nome in spdx:
            (raiz / "usr" / "share" / "licenses" / "spdx" / f"{nome}.txt").write_text("x", encoding="utf-8")
        with contextlib.redirect_stdout(io.StringIO()):
            rc = confere_fonte.cmd_licencas(str(raiz / "lista.txt"), str(raiz))
    return (rc == 0) == esperado_ok


def _controle_pgp_declarada(c):
    with tempfile.TemporaryDirectory() as tmp:
        rc, texto, _ = _rodar(c, tmp)
        resumo = (Path(tmp) / "copia" / "RESUMO.md").read_text(encoding="utf-8")
    return rc == 0 and "OK_SOMA alvo" in texto and "PGP upstream not verified: alvo" in resumo


_URL_ARQUIVO = "https://gitlab.exemplo.invalid/g/a/-/archive/v1/a-v1.tar.gz"


def _arquivos_gitlab(tmp, conteudo="content"):
    """Real `git archive` as the oracle: the same commit under both top folder names GitLab
    has served, as ({name: gzip bytes}). One path is long enough to use the ustar prefix."""
    repo = Path(tmp) / "r"
    longo = repo / ("d" * 60) / ("e" * 45)
    longo.mkdir(parents=True)
    (longo / "f.c").write_text(conteudo, encoding="utf-8")
    (repo / "README").write_text("readme", encoding="utf-8")
    env = {**os.environ, "GIT_CONFIG_GLOBAL": os.devnull, "GIT_CONFIG_SYSTEM": os.devnull,
           "GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@example.invalid",
           "GIT_COMMITTER_NAME": "t", "GIT_COMMITTER_EMAIL": "t@example.invalid",
           "GIT_AUTHOR_DATE": "1700000000 +0000", "GIT_COMMITTER_DATE": "1700000000 +0000"}

    def git(*args):
        return subprocess.run(["git", "-C", str(repo), *args], env=env, capture_output=True, check=True,
                              timeout=60).stdout

    git("init", "-q")
    git("add", "-A")
    git("commit", "-q", "-m", "c")
    commit = git("rev-parse", "HEAD").decode().strip()
    saida = {}
    for chave, topo in (("curto", "a-v1"), ("longo", f"a-v1-{commit}")):
        tar = git("archive", "--format", "tar", f"--prefix={topo}/", "HEAD")
        saida[chave] = subprocess.run(["gzip", "-cn", "-6"], input=tar, capture_output=True, check=True,
                                      timeout=60).stdout
    return saida


def _controle_arquivo_gitlab(fixado, servido, url=_URL_ARQUIVO, outro_conteudo=False, aceita=True):
    """The signed sum pins the `fixado` archive; the server answers with the `servido` one."""
    with tempfile.TemporaryDirectory() as tmp:
        certos = _arquivos_gitlab(Path(tmp) / "1")
        dados = _arquivos_gitlab(Path(tmp) / "2", "tampered")[servido] if outro_conteudo else certos[servido]
    nome = url.rsplit("/", 1)[-1]
    soma = _soma(certos[fixado])
    c = _cenario(srcinfo=_srcinfo([url], [soma]), baixados={nome: dados}, confere_soma={nome: soma})
    with tempfile.TemporaryDirectory() as tmp:
        rc, texto, _ = _rodar(c, tmp)
        copia = Path(tmp) / "copia" / "alvo" / _T / nome
        if not aceita:
            return rc != 0 and "validity check" in texto and not copia.is_file()
        return (rc == 0 and copia.read_bytes() == certos[fixado]
                and f"{url} (top folder of the archive renamed)" in texto)


def _tar_com_tamanho(campo):
    """One ustar file header whose size field is `campo`, then the two end blocks."""
    cab = bytearray(512)
    cab[:6], cab[156:157] = b"a-v1/f", b"0"
    cab[124:124 + len(campo)] = campo
    return bytes(cab) + bytes(1024)


def _controle_tamanho_recusado(campo):
    try:
        renomear_topo(_tar_com_tamanho(campo), lambda antigo, commit: "a-v1")
    except ValueError:
        return True
    return False


def _controle_arquivo_hostil_nao_derruba_a_copia():
    """A served archive with a negative size: a FALHA line in the manifest, not a dead run."""
    dados = subprocess.run(["gzip", "-cn"], input=_tar_com_tamanho(b"-1000"), capture_output=True,
                           check=True, timeout=60).stdout
    soma = _soma(b"signed")
    c = _cenario(srcinfo=_srcinfo([_URL_ARQUIVO], [soma]), baixados={"a-v1.tar.gz": dados},
                 confere_soma={"a-v1.tar.gz": soma})
    return _espera(c, falha="validity check")


def _controle_teto_de_descompressao():
    """An archive that opens past the cap is not rebuilt: the checksum failure stands."""
    antes = globals().get("TETO_TAR")
    globals()["TETO_TAR"] = 1024
    try:
        return _controle_arquivo_gitlab("curto", "longo", aceita=False)
    finally:
        globals()["TETO_TAR"] = antes


def _controle_libedit_no_debian(conteudo, aceita):
    """thrysoee.dk is down: Debian keeps the same tarball under its own file name."""
    url = "https://thrysoee.dk/editline//libedit-20260512-3.1.tar.gz"
    debian = "https://deb.debian.org/debian/pool/main/libe/libedit/libedit_3.1-20260512.orig.tar.gz"
    c = _cenario(srcinfo=_srcinfo([url], [_soma(b"libedit")]), baixados={},
                 so_curl=["libedit-20260512-3.1.tar.gz"], espelho={debian: conteudo})
    if aceita:
        return _espera(c, ["OK_SOMA"])
    return _espera(c, falha="libedit-20260512-3.1.tar.gz")


def _controle_curl_falha_rapida():
    """makepkg runs with a config that sources the image's makepkg.conf and caps curl's stalls."""
    with tempfile.TemporaryDirectory() as tmp:
        _, _, duble = _rodar(_cenario(), tmp)
    return any("source /etc/makepkg.conf" in t and CURL_FALHA_RAPIDA in t for t in duble.configs)


def _controle_git_falha_rapida():
    """git over HTTP runs with the low-speed limits, not with the git defaults."""
    with tempfile.TemporaryDirectory() as tmp:
        _, _, duble = _rodar(_cenario(), tmp)
    return any(ambiente.get("GIT_HTTP_LOW_SPEED_TIME") == "60" for ambiente in duble.ambientes)


def _controle_paralelo_sem_bloqueio_e_em_ordem():
    """Package b finishes while a waits for it: a sequential loop would fail a after 10 s."""
    evento = threading.Event()
    original = Pacote.resolver

    def resolver(self, trava):
        if self.pkgbase == "a":
            if not evento.wait(10):
                raise Falha("a espera b, que nao rodou em paralelo")
            self.linhas.append(f"OK_SOMA a {self.versao} arq.tar - origem")
        else:
            self.linhas.append(f"OK_SOMA b {self.versao} arq.tar - origem")
            evento.set()

    Pacote.resolver = resolver
    try:
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            (tmp / "lista.txt").write_text(f"a a {_V}\nb b {_V}\n", encoding="utf-8")
            (tmp / "fontes.lock").write_text(f"a {_V} {_T} {_C}\nb {_V} {_T} {_C}\n", encoding="utf-8")
            (tmp / "chaveiro").mkdir()
            with contextlib.redirect_stdout(io.StringIO()):
                rc = cmd_resolver(str(tmp / "lista.txt"), str(tmp / "copia"), 60, str(tmp / "fontes.lock"),
                                  str(tmp / "logs"), str(tmp / "chaveiro"), esperas=(0,), paralelo=2)
            texto = (tmp / "copia" / "MANIFESTO.txt").read_text(encoding="utf-8")
    finally:
        Pacote.resolver = original
    return rc == 0 and [l.split()[1] for l in texto.splitlines() if l.strip()] == ["a", "b"]


def _controles():
    git = "git+https://exemplo.invalid/principal.git"
    sub = "git+https://exemplo.invalid/sub.git"
    soma_git = _soma(b"tar of principal")
    modulos = "submodule.m.path=m\nsubmodule.m.url=https://exemplo.invalid/sub.git\n"
    principal = _cenario(srcinfo=_srcinfo([git + "#tag=v1", sub], [soma_git, "SKIP"]), baixados={},
                         repos=["principal", "sub"], gitmodules=modulos, gitlink=f"160000 commit {'d' * 40}\tm\n")
    linha_ok = f"OK_SOMA alvo 1 f {_soma(b'x')} o\n"
    return [
        ("licence: own directory passes", lambda: _controle_licencas("BSD-3-Clause", True, [], True)),
        ("licence: all SPDX ids shipped passes", lambda: _controle_licencas(
            "GPL-2.0-only OR MIT", False, ["GPL-2.0-only", "MIT"], True)),
        ("licence: no directory and missing SPDX fails", lambda: _controle_licencas(
            "GPL-2.0-only AND MIT", False, ["MIT"], False)),
        ("licence: directory of the pkgbase passes", lambda: _controle_licencas(
            "MIT", "base", [], True, nome="alvo-libs")),
        ("licence: old Arch name with its texts passes", lambda: _controle_licencas(
            "GPL", False, ["GPL-2.0-only", "GPL-3.0-only"], True)),
        ("licence: old Arch name without a text fails", lambda: _controle_licencas(
            "GPL", False, ["GPL-2.0-only"], False)),
        ("licence: named gap of a needed package passes", lambda: _controle_licencas(
            "FSFULLR", False, [], True, nome="libassuan", base="libassuan")),
        ("licence: another gap of a named package fails", lambda: _controle_licencas(
            "Zlib", False, [], False, nome="libassuan", base="libassuan")),
        ("licence: e2fsprogs without its notice fails", lambda: _controle_licencas(
            "MIT", False, [], False, nome="e2fsprogs", base="e2fsprogs")),
        ("licence: e2fsprogs with its notice passes", lambda: _controle_licencas(
            "MIT", False, [], True, nome="e2fsprogs", base="e2fsprogs", aviso=True)),
        ("tag_de with epoch", lambda: tag_de("1:1.8.13-1") == "1-1.8.13-1"),
        ("tag_de without epoch", lambda: tag_de("1.26-2") == "1.26-2"),
        ("tag_de turns ~ into .", lambda: tag_de("1~rc1-1") == "1.rc1-1"),
        ("positive: checksum", lambda: _espera(_cenario(), ["OK_SOMA", "OK_PGP"])),
        ("positive: VCS source and submodule", lambda: _espera(principal, ["OK_SOMA", "OK_SUBMODULO"])),
        ("version folder is portable", _controle_pastas_portaveis),
        ("savannah aliases are one origin",lambda: mesma_origem(
            "git://git.sv.gnu.org/gnulib.git", "git+https://git.savannah.gnu.org/git/gnulib.git")),
        ("another host is another origin", lambda: not mesma_origem(
            "git://git.sv.gnu.org/gnulib.git", "git+https://exemplo.invalid/git/gnulib.git")),
        ("positive: SKIP with #commit", lambda: _espera(
            _cenario(srcinfo=_srcinfo([git + "#commit=" + "e" * 40], ["SKIP"]), baixados={}, repos=["principal"]),
            ["OK_COMMIT"])),
        ("diverging tag message fails", lambda: _espera(_cenario(mensagem="Package release 9-9"), falha="mensagem")),
        ("verify-tag rc 1 fails", lambda: _espera(_cenario(verify_rc=1), falha="verify-tag")),
        ("verify-tag asks for full trust", _controle_minimo_de_confianca),
        ("commit differs from the lock", lambda: _espera(_cenario(head="f" * 40), falha="commit")),
        ("pkgbase not in the lock", lambda: _espera(_cenario(trava=f"outro {_V} {_T} {_C}"), falha="lock")),
        ("missing validpgpkeys key", lambda: _espera(
            _cenario(srcinfo=_srcinfo(["https://exemplo.invalid/a-1.tar.gz"], [_soma(b"tarball")], [_FPR])),
            falha=_FPR)),
        ("refused scheme", lambda: _espera(
            _cenario(srcinfo=_srcinfo(["http://exemplo.invalid/a-1.tar.gz"], [_soma(b"tarball")])), falha="esquema")),
        ("downloaded file differs", lambda: _espera(_cenario(baixados={"a-1.tar.gz": b"other"}), falha="soma")),
        ("planted file in SRCDEST", lambda: _espera(
            _cenario(baixados={"a-1.tar.gz": b"tarball", "plantado": b"x"}), falha="plantado")),
        ("submodule without gitlink fails", lambda: _espera(dict(principal, gitlink=""), falha="sub")),
        ("SKIP without commit or PGP fails", lambda: _espera(
            _cenario(srcinfo=_srcinfo(["https://exemplo.invalid/a-1.tar.gz"], ["SKIP"])), falha="a-1.tar.gz")),
        ("VCS source without archive fails", lambda: _espera(
            _cenario(srcinfo=_srcinfo([git + "#tag=v1"], [soma_git]), baixados={}, repos=[]), falha="principal")),
        ("PGP failure with a checksum is accepted and declared", lambda: _controle_pgp_declarada(
            _cenario(pgp_falha=True))),
        ("PGP failure on a SKIP source fails", lambda: _espera(
            _cenario(srcinfo=_srcinfo(["https://exemplo.invalid/a-1.tar.gz"], ["SKIP"]), pgp_falha=True),
            falha="a-1.tar.gz")),
        ("PGP failure on a signed tag with SKIP fails", lambda: _espera(
            _cenario(srcinfo=_srcinfo([git + "?signed#tag=v1"], ["SKIP"]), baixados={}, repos=["principal"],
                     pgp_falha=True), falha="principal")),
        ("download failure falls back to the official mirror", lambda: _espera(
            _cenario(srcinfo=_srcinfo(["git+https://gitlab.kitware.com/cmake/cmake.git#tag=v1"],
                                      [_soma(b"tar of cmake")]), baixados={}, repos=["cmake"],
                     so_espelho=True), ["OK_SOMA"])),
        ("file download failure falls back to the official mirror", lambda: _espera(
            _cenario(srcinfo=_srcinfo(["https://gmplib.org/download/gmp/a.tar.lz"], [_soma(b"gmp")]),
                     baixados={}, so_curl=["a.tar.lz"],
                     espelho={"https://ftp.gnu.org/gnu/gmp/a.tar.lz": b"gmp"}), ["OK_SOMA"])),
        ("mirrored file with another content fails", lambda: _espera(
            _cenario(srcinfo=_srcinfo(["https://gmplib.org/download/gmp/a.tar.lz"], [_soma(b"gmp")]),
                     baixados={}, so_curl=["a.tar.lz"],
                     espelho={"https://ftp.gnu.org/gnu/gmp/a.tar.lz": b"other"}), falha="a.tar.lz")),
        ("GitLab archive served with the commit in the top folder is rebuilt to the signed sum",
         lambda: _controle_arquivo_gitlab("curto", "longo")),
        ("GitLab archive served without the commit is rebuilt to the signed sum",
         lambda: _controle_arquivo_gitlab("longo", "curto")),
        ("GitLab archive with other content still fails",
         lambda: _controle_arquivo_gitlab("curto", "longo", outro_conteudo=True, aceita=False)),
        ("an archive that is not from GitLab is never rewritten", lambda: _controle_arquivo_gitlab(
            "curto", "longo", url="https://exemplo.invalid/a-v1.tar.gz", aceita=False)),
        *[(f"download failure of {repo} has its official second address",
           lambda repo=repo: ESPELHOS.get(f"https://git.savannah.gnu.org/git/{repo}.git")
           == f"https://github.com/coreutils/{repo}.git") for repo in ("coreutils", "gnulib")],
        ("tar header with a size of -1000 is refused", lambda: _controle_tamanho_recusado(b"-1000")),
        ("tar header with a size of -7 is refused", lambda: _controle_tamanho_recusado(b"-7")),
        ("tar header with a size past the end is refused", lambda: _controle_tamanho_recusado(b"77777777")),
        ("a hostile archive is a FALHA, not a dead run", _controle_arquivo_hostil_nao_derruba_a_copia),
        ("an archive over the decompression cap is not rebuilt", _controle_teto_de_descompressao),
        ("libedit download failure falls back to Debian's copy",
         lambda: _controle_libedit_no_debian(b"libedit", True)),
        ("another content from Debian fails", lambda: _controle_libedit_no_debian(b"other", False)),
        ("makepkg runs with the fail-fast curl config", _controle_curl_falha_rapida),
        ("git over HTTP runs with the low-speed limits", _controle_git_falha_rapida),
        ("packages resolve in parallel and keep input order", _controle_paralelo_sem_bloqueio_e_em_ordem),
        ("check: good manifest passes", lambda: _controle_conferir(linha_ok, True)),
        ("check: FALHA rejected", lambda: _controle_conferir(linha_ok + "FALHA alvo 1 x\n", False)),
        ("check: unknown status rejected", lambda: _controle_conferir(linha_ok + "GIT alvo 1 g - o\n", False)),
        ("check: empty manifest rejected", lambda: _controle_conferir("", False)),
    ]


def autoteste():
    falhas = 0
    controles = _controles()
    for nome, fn in controles:
        try:
            ok = bool(fn())
            detalhe = ""
        except Exception as erro:  # a control that cannot run is a failed control
            ok, detalhe = False, f" [{type(erro).__name__}: {erro}]"
        print(f"selftest {nome}: {'ok' if ok else 'FALHOU'}{detalhe}")
        falhas += 0 if ok else 1
    print(f"selftest: {len(controles)} controle(s), {falhas} falha(s)")
    return 1 if falhas or not controles else 0


if __name__ == "__main__":
    sys.exit(main())
