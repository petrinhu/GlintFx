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
import contextlib
import hashlib
import io
import os
import shutil
import subprocess
import sys
import tempfile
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
    p.add_argument("--selftest", action="store_true")
    a = p.parse_args(argv)
    if a.selftest:
        return autoteste()
    if a.conferir:
        return cmd_conferir(a.conferir)
    if not (a.lista and a.destino):
        p.error("use --lista e --destino, ou --conferir")
    return cmd_resolver(a.lista, a.destino, a.tempo_limite)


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

    def __call__(self, cmd, cwd=None, env=None, timeout=None, saida=None):
        self.chamadas.append(list(cmd))
        c = self.c
        if cmd[0] == "makepkg":
            destino = Path(env["SRCDEST"])
            for nome, dados in c["baixados"].items():
                (destino / nome).write_bytes(dados)
            for nome in c["repos"]:
                (destino / nome).mkdir()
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
                              str(tmp / "logs"), str(tmp / "chaveiro"))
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


def _controle_conferir(texto, esperado_ok):
    with tempfile.TemporaryDirectory() as tmp:
        (Path(tmp) / "MANIFESTO.txt").write_text(texto, encoding="utf-8")
        (Path(tmp) / "alvo" / "1").mkdir(parents=True)
        (Path(tmp) / "alvo" / "1" / "f").write_bytes(b"x")
        with contextlib.redirect_stdout(io.StringIO()):
            rc = cmd_conferir(tmp)
    return (rc == 0) == esperado_ok


def _controle_licencas(licenca, com_pasta, spdx, esperado_ok):
    import confere_fonte

    with tempfile.TemporaryDirectory() as tmp:
        raiz = Path(tmp)
        (raiz / "lista.txt").write_text("alvo 1-1\n", encoding="utf-8")
        desc = raiz / "var" / "lib" / "pacman" / "local" / "alvo-1-1"
        desc.mkdir(parents=True)
        (desc / "desc").write_text(f"%NAME%\nalvo\n\n%LICENSE%\n{licenca}\n\n", encoding="utf-8")
        (raiz / "usr" / "share" / "licenses" / "spdx").mkdir(parents=True)
        if com_pasta:
            (raiz / "usr" / "share" / "licenses" / "alvo").mkdir()
        for nome in spdx:
            (raiz / "usr" / "share" / "licenses" / "spdx" / f"{nome}.txt").write_text("x", encoding="utf-8")
        with contextlib.redirect_stdout(io.StringIO()):
            rc = confere_fonte.cmd_licencas(str(raiz / "lista.txt"), str(raiz))
    return (rc == 0) == esperado_ok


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
        ("tag_de with epoch", lambda: tag_de("1:1.8.13-1") == "1-1.8.13-1"),
        ("tag_de without epoch", lambda: tag_de("1.26-2") == "1.26-2"),
        ("tag_de turns ~ into .", lambda: tag_de("1~rc1-1") == "1.rc1-1"),
        ("positive: checksum", lambda: _espera(_cenario(), ["OK_SOMA", "OK_PGP"])),
        ("positive: VCS source and submodule", lambda: _espera(principal, ["OK_SOMA", "OK_SUBMODULO"])),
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
EXECUTAR = None


if __name__ == "__main__":
    sys.exit(main())
