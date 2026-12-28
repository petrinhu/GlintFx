#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# tests/tools/check_cachyos_onda.py - CI-PIN-PKG-C (D-WP1-0014, desenho 1a).
#
# Portao de correspondencia do artifact cachyos-repo-onda. Confere o que o
# gerador (tools/ci/env/lock/gerar_cachyos_repo.sh) vai publicar, e reconfere o
# artifact baixado. Regras:
#   - origem: todo binario do tar e' um pacote do lock com repo == cachyos,
#     com o mesmo nome, a mesma versao, o mesmo sha256 e o mesmo
#     pkgbuild_sha256sum do .BUILDINFO. Pacote de core/extra/multilib no tar
#     reprova (o Arch nunca sai da perna pelo artifact);
#   - fonte exato: cada pacote tem a receita em fonte/<pkgbase>/ com o
#     PKGBUILD de hash igual ao do binario, e cada fonte do .SRCINFO existe
#     com o sha256 da linha sha256sums;
#   - licenca: cada pkgbase tem ao menos um arquivo de licenca;
#   - manifesto e SOURCES.md: uma linha por binario, origem cachyos, e a frase
#     de ressalva do CLO (parecer, secao 7.4, item 3);
#   - piso (GODS_LAWS.md GL-40): zero binario, zero pacote cachyos no lock ou
#     lock sem linha do Arch reprovam. A contagem aparece na saida.
#
# Modos:
#   --publicar DIR  confere a pasta de publicacao do gerador (cachyos-onda.tar,
#                   cachyos.lock, manifesto.txt, SOURCES.md, cachyos-versoes.txt).
#   --selftest      controles com fixtures de texto: positivo, negativos
#                   (sabotagem nos dois sentidos) e varredura vazia.
#
# A decisao (decidir) e' pura; a leitura do tar e dos .pkg.tar.zst (zstd e tar)
# so' existe no modo --publicar, que roda no contenedor.

import contextlib
import errno
import hashlib
import io
import os
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import uuid
from pathlib import Path

FRASE_CLO = ('pode conter material GPL-2.0 (uapi) e um módulo ligado a GPL-3.0 (`gdbm`); o fonte correspondente está neste artifact, '
             "exceto o do mesa, cuja receita exata não é publicada pelo CachyOS e não é exigida pela licença do mesa (ver a nota do mesa)")
REPOS_ARCH = {"core", "extra", "multilib"}
# Excecao nomeada (ordem do lider, 27/12, e parecer do CLO): o pacote do mesa e publicado byte a byte sem a
# receita exata do build (nao publicada pelo CachyOS). A prova do binario continua pelo sha do .BUILDINFO e
# a licenca pelos textos do pacote. Qualquer outro pkgbase sem receita exata reprova.
SEM_RECEITA_EXATA = {"mesa"}
# D-WP1-0634 (lider, 27/12): cachyos-hooks sai sem texto de licenca, que nem o upstream nem o pacote trazem.
# So' vale com esta licenca no manifesto e esta ressalva no SOURCES.md (escrita pelo gerador).
SEM_TEXTO_DE_LICENCA = {"cachyos-hooks": (
    "GPL-3.0-or-later", "- cachyos-hooks: GPL-3.0-or-later, SEM arquivo de licenca no upstream")}
ARQUIVOS_PUBLICACAO = ("cachyos-onda.tar", "cachyos.lock", "manifesto.txt",
                       "SOURCES.md", "cachyos-versoes.txt")


FAMILIAS_DE_SOMA = ("sha256sums", "sha512sums", "b2sums")


def pares_do_srcinfo(texto):
    """Espelha o awk do gerador: source e a familia de soma da secao pkgbase
    (antes do primeiro pkgname). A familia e' a primeira declarada, na ordem
    sha256sums, sha512sums, b2sums. Devolve (por_arquitetura, familia, fontes,
    somas); familia vazia quando nao ha nenhuma soma."""
    fim = False
    fontes = []
    somas = {f: [] for f in FAMILIAS_DE_SOMA}
    por_arq = False
    for linha in texto.splitlines():
        s = linha.strip()
        if s.startswith("pkgname = "):
            fim = True
        if not fim:
            if s.startswith("source = "):
                fontes.append(s[len("source = "):])
            else:
                for f in FAMILIAS_DE_SOMA:
                    if s.startswith(f + " = "):
                        somas[f].append(s[len(f) + 3:])
        if re.match(r"(source|sha256sums|sha512sums|b2sums)_[A-Za-z0-9_]+ = ", s):
            por_arq = True
    familia = next((f for f in FAMILIAS_DE_SOMA if somas[f]), "")
    return por_arq, familia, fontes, somas.get(familia, [])


def hash_de(caminho, familia):
    """Hash do arquivo pela familia declarada pela receita."""
    if familia == "sha512sums":
        h = hashlib.sha512()
    elif familia == "b2sums":
        h = hashlib.blake2b(digest_size=64)
    else:
        h = hashlib.sha256()
    h.update(Path(caminho).read_bytes())
    return h.hexdigest()


def nome_do_arquivo_da_fonte(entrada):
    """`nome::url` usa o nome antes de `::`; `url` usa o ultimo segmento. Fonte git ganha
    `.tar`, o nome com que o gerador grava o `git archive`."""
    nome, separador, url = entrada.partition("::")
    if not separador:
        url = entrada
        nome = url.rsplit("/", 1)[-1] if "://" in url else url
    return nome + ".tar" if url.startswith("git+") else nome


def sem_assinaturas(entradas, somas):
    """Espelha fontes_sem_assinatura (fonte_git.sh): tira a assinatura destacada com soma SKIP
    quando a fonte que ela assina esta na lista com soma. Qualquer outro SKIP fica."""
    pares = list(zip(entradas, somas))
    com_soma = {e.split("::", 1)[0] for e, s in pares if s != "SKIP"}

    def assinatura_coberta(entrada, soma):
        base, ponto, sufixo = entrada.split("::", 1)[0].rpartition(".")
        return soma == "SKIP" and sufixo in ("sig", "asc", "sign") and base in com_soma

    return [p for p in pares if not assinatura_coberta(*p)]


def decidir(lock, binarios, fontes, licencas, manifesto, sources_md, versoes):
    """Funcao pura. lock: lista de dict(repo,nome,versao,arq,sha,pbsha).
    binarios: dict arq -> dict(nome,versao,pkgbase,sha,pbsha,sig) do tar.
    fontes: dict pkgbase -> dict(pbsha, arquivos: dict nome->sha real,
            esperados: lista de (nome, sha do .SRCINFO), commit).
    licencas: dict pkgbase -> quantidade de arquivos de licenca.
    manifesto: lista de dict(nome,pkgbase,versao,origem,sha,licenca).
    Devolve (erros, contagens)."""
    erros = []
    cy_lock = {l["arq"]: l for l in lock if l["repo"] == "cachyos"}
    arch_lock = [l for l in lock if l["repo"] != "cachyos"]

    # Piso (GL-40): a varredura nao pode ser vazia.
    if not cy_lock:
        erros.append("piso: lock sem nenhum pacote cachyos (GL-40)")
    if not arch_lock:
        erros.append("piso: lock sem nenhum pacote do Arch (GL-40)")
    if not binarios:
        erros.append("piso: artifact sem nenhum binario (GL-40)")

    for l in lock:
        if l["repo"] == "cachyos" and l["pbsha"] in ("", "-"):
            erros.append(f"lock: {l['arq']} cachyos sem pkgbuild_sha256 (GL-40)")
        if l["repo"] != "cachyos" and l["pbsha"] != "-":
            erros.append(f"lock: {l['arq']} do Arch com pkgbuild_sha256 (formato) (GL-40)")
        if l["repo"] not in REPOS_ARCH | {"cachyos"}:
            erros.append(f"lock: repo inesperado {l['repo']} em {l['arq']} (GL-40)")

    # Origem: so' pacote cachyos pode estar no artifact.
    for arq, b in sorted(binarios.items()):
        l = cy_lock.get(arq)
        if l is None:
            erros.append(f"origem: {arq} nao e' pacote cachyos no lock (pode ser do Arch) (GL-40)")
            continue
        if b["nome"] != l["nome"] or b["versao"] != l["versao"]:
            erros.append(f"origem: {arq} tem nome/versao {b['nome']} {b['versao']}, lock diz {l['nome']} {l['versao']}")
        if b["sha"] != l["sha"]:
            erros.append(f"sha256: {arq} diverge do lock")
        if b["pbsha"] != l["pbsha"]:
            erros.append(f"fonte: {arq} pkgbuild_sha256sum do .BUILDINFO diverge do lock")
        if not b.get("sig"):
            erros.append(f"assinatura: {arq} sem .sig no artifact (GL-40)")

    for arq in sorted(cy_lock):
        if arq not in binarios:
            erros.append(f"artifact: {arq} esta no lock como cachyos mas nao foi publicado (GL-40)")

    # Fonte exato por pkgbase.
    pkgbases = sorted({b["pkgbase"] for b in binarios.values()})
    n_fontes_ok = 0
    for pb in pkgbases:
        f = fontes.get(pb)
        if f is None:
            erros.append(f"fonte: {pb} sem a pasta fonte/{pb}/ no artifact (GL-40)")
            continue
        if f.get("sem_receita"):
            if pb not in SEM_RECEITA_EXATA:
                erros.append(f"fonte: {pb} sem receita exata, sem excecao nomeada (GL-40)")
            elif f.get("pbsha") not in {b["pbsha"] for b in binarios.values() if b["pkgbase"] == pb}:
                erros.append(f"fonte: {pb} sem receita, com sha do .BUILDINFO diferente do binario")
            if licencas.get(pb, 0) < 1:
                erros.append(f"licenca: {pb} sem nenhum texto de licenca (GL-40)")
            continue
        if not f.get("commit"):
            erros.append(f"fonte: {pb} sem COMMIT (GL-40)")
        bin_pbsha = {b["pbsha"] for b in binarios.values() if b["pkgbase"] == pb}
        if f.get("pbsha") not in bin_pbsha:
            erros.append(f"fonte: {pb} PKGBUILD com sha {f.get('pbsha')} diferente do .BUILDINFO")
        if not f.get("esperados"):
            erros.append(f"fonte: {pb} sem nenhuma fonte no .SRCINFO (GL-40)")
        for nome, esperado in f.get("esperados", []):
            real = f.get("arquivos", {}).get(nome)
            if real is None:
                erros.append(f"fonte: {pb} sem o arquivo {nome} (GL-40)")
            elif real != esperado:
                erros.append(f"fonte: {pb} {nome} sha {real} diverge do .SRCINFO {esperado} (GL-40)")
        if f.get("esperados") and all(f.get("arquivos", {}).get(n) == s for n, s in f["esperados"]):
            n_fontes_ok += 1
        licenca, ressalva = SEM_TEXTO_DE_LICENCA.get(pb, (None, None))
        dispensado = (licenca is not None and ressalva in sources_md
                      and {m.get("licenca") for m in manifesto if m["pkgbase"] == pb} == {licenca})
        if licencas.get(pb, 0) < 1 and not dispensado:
            erros.append(f"licenca: {pb} sem nenhum texto de licenca (GL-40)")
        if licencas.get(pb, 0) and ressalva and ressalva in sources_md:
            erros.append(f"licenca: {pb} traz texto de licenca, mas SOURCES.md diz que nao ha (GL-40)")

    # Manifesto: uma linha por binario, origem cachyos.
    if len(manifesto) != len(binarios):
        erros.append(f"manifesto: {len(manifesto)} linha(s) para {len(binarios)} binario(s) (GL-40)")
    for m in manifesto:
        if m["origem"] != "cachyos":
            erros.append(f"manifesto: {m['nome']} com origem {m['origem']} (GL-40)")
    manifestados = {m["sha"] for m in manifesto}
    for arq, b in binarios.items():
        if b["sha"] not in manifestados:
            erros.append(f"manifesto: {arq} sem linha com o seu sha256")

    if FRASE_CLO not in sources_md:
        erros.append("SOURCES.md: falta a ressalva do CLO (parecer 7.4, item 3)")
    if not versoes:
        erros.append("cachyos-versoes.txt vazio (GL-40)")

    contagens = {
        "binarios": len(binarios),
        "cachyos_no_lock": len(cy_lock),
        "arch_no_lock": len(arch_lock),
        "fontes_conferidas": n_fontes_ok,
        "pkgbases": len(pkgbases),
        "manifesto": len(manifesto),
    }
    return erros, contagens


# ---------------------------------------------------------------------------
# Leitura real (so' no modo --publicar)
# ---------------------------------------------------------------------------

def ler_lock(caminho):
    linhas = []
    for crua in Path(caminho).read_text(encoding="utf-8").splitlines():
        if not crua.strip() or crua.startswith("#"):
            continue
        campos = crua.split()
        if len(campos) != 6:
            raise SystemExit(f"lock malformado (6 campos, achei {len(campos)}): {crua!r}")
        repo, nome, versao, arq, sha, pbsha = campos
        linhas.append({"repo": repo, "nome": nome, "versao": versao,
                       "arq": arq, "sha": sha, "pbsha": pbsha})
    return linhas


# Tempo maximo (GL-40): nenhum filho pode prender o gate. Producao: pacote real; teste: filhos
# do selftest. Estouro vira falha nomeada, nunca traceback.
TEMPO_LIMITE_PACOTE_S = 600
TEMPO_LIMITE_TESTE_S = 120


def ler_membro_do_pacote(pacote, membro):
    # GATE-SYMLINK-ENUMERATION: o zstd CLI recusa vinculo simbolico passado como caminho
    # (rc 1). Os bytes lidos pelo Python seguem o vinculo para arquivo; o zstd le pela entrada.
    try:
        z = subprocess.run(["zstd", "-dc", "-q"], input=Path(pacote).read_bytes(),
                           capture_output=True, check=True, timeout=TEMPO_LIMITE_PACOTE_S)
        t = subprocess.run(["tar", "-xOf", "-", membro], input=z.stdout, capture_output=True,
                           timeout=TEMPO_LIMITE_PACOTE_S)
    except subprocess.TimeoutExpired:
        raise SystemExit(f"{pacote.name}: zstd ou tar excedeu {TEMPO_LIMITE_PACOTE_S}s (GL-40)")
    if t.returncode != 0:
        raise SystemExit(f"{pacote.name}: sem {membro}: {t.stderr.decode(errors='replace')}")
    return t.stdout.decode("utf-8", errors="replace")


def sha256_de(caminho):
    return hashlib.sha256(Path(caminho).read_bytes()).hexdigest()


def ler_campo(texto, chave):
    for linha in texto.splitlines():
        if linha.startswith(chave + " = "):
            return linha[len(chave) + 3:].strip()
    return ""


def _e_vinculo_para_diretorio(p):
    """Vinculo cujo alvo e' diretorio. No Windows, tarfile.extractall cria todo vinculo com
    os.symlink(alvo) sem target_is_directory: o vinculo de diretorio vira vinculo de arquivo e
    is_dir() da False. O tipo, entao, vem do alvo: resolve() segue o vinculo. Quebrado ou em
    laco nao e' diretorio (False), e cai no ramo que reprova."""
    if p.is_dir():
        return True
    try:
        return p.resolve().is_dir()
    except (OSError, RuntimeError):
        return False


def coletar(pub):
    """Le o tar e a pasta de publicacao; devolve os argumentos de decidir()."""
    pub = Path(pub)
    for nome in ARQUIVOS_PUBLICACAO:
        if not (pub / nome).is_file():
            raise SystemExit(f"publicacao sem {nome} (GL-40)")
    lock = ler_lock(pub / "cachyos.lock")
    tmp = Path(tempfile.mkdtemp(prefix="cachyos-onda-"))
    with tarfile.open(pub / "cachyos-onda.tar") as tar:
        if hasattr(tarfile, "data_filter"):
            tar.extractall(tmp, filter="data")
        else:
            tar.extractall(tmp)

    # GATE-SYMLINK-ENUMERATION: so' arquivo e' pacote. Vinculo para DIRETORIO em binarios/ nao
    # e' pacote, tenha ou nao o sufixo .pkg.tar.zst: e' contado e declarado, nunca lido. Vinculo
    # para arquivo continua lido (is_file segue o link).
    bin_dir = tmp / "binarios"
    todas = sorted(bin_dir.iterdir()) if bin_dir.is_dir() else []
    dir_links = [p for p in todas if p.is_symlink() and _e_vinculo_para_diretorio(p)]
    if dir_links:
        print(f"check_cachyos_onda: {len(dir_links)} vinculo(s) simbolico(s) para diretorio "
              "fora da varredura (nao e arquivo)")
    # Toda entrada de binarios/ tem de ser arquivo ou vinculo para diretorio. Qualquer outra
    # coisa (vinculo quebrado, pasta real, fifo) reprova, com ou sem o sufixo .pkg.tar.zst.
    for entrada in todas:
        if entrada in dir_links or entrada.is_file():
            continue
        raise SystemExit(f"{entrada.name}: nao e arquivo nem vinculo para diretorio (GL-40)")
    pacotes = [p for p in todas if p.name.endswith(".pkg.tar.zst") and p not in dir_links]

    binarios = {}
    for pkg in pacotes:
        info = ler_membro_do_pacote(pkg, ".PKGINFO")
        bi = ler_membro_do_pacote(pkg, ".BUILDINFO")
        binarios[pkg.name] = {
            "nome": ler_campo(info, "pkgname"),
            "versao": ler_campo(info, "pkgver"),
            "pkgbase": ler_campo(info, "pkgbase"),
            "sha": sha256_de(pkg),
            "pbsha": ler_campo(bi, "pkgbuild_sha256sum"),
            "sig": (tmp / "binarios" / (pkg.name + ".sig")).is_file(),
        }

    fontes, licencas = {}, {}
    for pb in {b["pkgbase"] for b in binarios.values()}:
        d = tmp / "fonte" / pb
        if not d.is_dir():
            continue
        lic = tmp / "licencas" / pb
        # Texto de licenca tem conteudo; conteudo-binario.txt e' a lista de arquivos do mesa, nao licenca.
        licencas[pb] = sum(1 for p in lic.rglob("*") if p.is_file() and p.stat().st_size
                           and p.name != "conteudo-binario.txt") if lic.is_dir() else 0
        if (d / "SEM_RECEITA").is_file():
            fontes[pb] = {"sem_receita": True, "pbsha": (d / "SEM_RECEITA").read_text(encoding="utf-8").strip()}
            continue
        pb_path = d / "PKGBUILD"
        commit = (d / "COMMIT").read_text(encoding="utf-8").strip() if (d / "COMMIT").is_file() else ""
        por_arq, familia, entradas, sums = pares_do_srcinfo(
            (d / ".SRCINFO").read_text(encoding="utf-8")) if (d / ".SRCINFO").is_file() else (False, "", [], [])
        pares = sem_assinaturas(entradas, sums)
        if por_arq or not familia or len(entradas) != len(sums) or any(s == "SKIP" for _, s in pares):
            raise SystemExit(f"{pb}: .SRCINFO com arquitetura, sem soma, desigual ou SKIP (GL-40)")
        esperados, arquivos = [], {}
        for entrada, soma in pares:
            nome = nome_do_arquivo_da_fonte(entrada)
            esperados.append((nome, soma))
            # O gerador grava toda fonte em tarballs/ (as locais tambem); a copia
            # que fica na raiz da receita nao conta como fonte do artifact.
            cand = d / "tarballs" / nome
            if cand.is_file():
                arquivos[nome] = hash_de(cand, familia)
        fontes[pb] = {
            "commit": commit,
            "pbsha": sha256_de(pb_path) if pb_path.is_file() else "",
            "esperados": esperados,
            "arquivos": arquivos,
        }

    manifesto = []
    for linha in (pub / "manifesto.txt").read_text(encoding="utf-8").splitlines():
        if not linha.strip():
            continue
        c = linha.split(maxsplit=6)
        if len(c) < 6:
            raise SystemExit(f"manifesto malformado: {linha!r}")
        manifesto.append({"nome": c[0], "pkgbase": c[1], "versao": c[2],
                          "origem": c[3], "sha": c[4], "pbsha": c[5],
                          "licenca": c[6].strip() if len(c) > 6 else ""})
    sources_md = (pub / "SOURCES.md").read_text(encoding="utf-8")
    versoes = [v for v in (pub / "cachyos-versoes.txt").read_text(encoding="utf-8").splitlines() if v.strip()]
    return lock, binarios, fontes, licencas, manifesto, sources_md, versoes


def publicar(pub):
    lock, binarios, fontes, licencas, manifesto, sources_md, versoes = coletar(pub)
    erros, cont = decidir(lock, binarios, fontes, licencas, manifesto, sources_md, versoes)
    resumo = ", ".join(f"{k}={v}" for k, v in cont.items())
    if erros:
        print(f"check_cachyos_onda: REPROVADO ({resumo})", file=sys.stderr)
        for e in erros:
            print(f"  - {e}", file=sys.stderr)
        return 1
    print(f"check_cachyos_onda: OK ({resumo})")
    return 0


# ---------------------------------------------------------------------------
# Autoteste: fixtures de texto, controles positivo, negativos e varredura vazia.
# ---------------------------------------------------------------------------

def _fixture():
    lock = [
        {"repo": "core", "nome": "gcc", "versao": "16.2.1-1", "arq": "gcc-16.2.1-1-x86_64.pkg.tar.zst", "sha": "a1", "pbsha": "-"},
        {"repo": "extra", "nome": "libxau", "versao": "1.0.12-1", "arq": "libxau-1.0.12-1-x86_64.pkg.tar.zst", "sha": "a2", "pbsha": "-"},
        {"repo": "cachyos", "nome": "mesa", "versao": "3:26.3.1-5", "arq": "mesa-3:26.3.1-5-x86_64.pkg.tar.zst", "sha": "c1", "pbsha": "p1"},
        {"repo": "cachyos", "nome": "python", "versao": "3.14.10-3", "arq": "python-3.14.10-3-x86_64.pkg.tar.zst", "sha": "c2", "pbsha": "p2"},
    ]
    binarios = {
        "mesa-3:26.3.1-5-x86_64.pkg.tar.zst": {"nome": "mesa", "versao": "3:26.3.1-5", "pkgbase": "mesa", "sha": "c1", "pbsha": "p1", "sig": True},
        "python-3.14.10-3-x86_64.pkg.tar.zst": {"nome": "python", "versao": "3.14.10-3", "pkgbase": "python", "sha": "c2", "pbsha": "p2", "sig": True},
    }
    fontes = {
        "mesa": {"commit": "0a748aa", "pbsha": "p1", "esperados": [("mesa-26.3.1.tar.xz", "s1"), ("gamescope.patch", "s2")],
                 "arquivos": {"mesa-26.3.1.tar.xz": "s1", "gamescope.patch": "s2"}},
        "python": {"commit": "486", "pbsha": "p2", "esperados": [("Python-3.14.10.tar.xz", "s3")],
                   "arquivos": {"Python-3.14.10.tar.xz": "s3"}},
    }
    licencas = {"mesa": 3, "python": 1}
    manifesto = [
        {"nome": "mesa", "pkgbase": "mesa", "versao": "3:26.3.1-5", "origem": "cachyos", "sha": "c1", "pbsha": "p1"},
        {"nome": "python", "pkgbase": "python", "versao": "3.14.10-3", "origem": "cachyos", "sha": "c2", "pbsha": "p2"},
    ]
    sources_md = "texto\n> " + FRASE_CLO + "\n"
    versoes = ["mesa 3:26.3.1-5", "python 3.14.10-3"]
    return lock, binarios, fontes, licencas, manifesto, sources_md, versoes


def _sem_texto_de_licenca(args, base="cachyos-hooks", licenca="GPL-3.0-or-later", ressalva=True):
    """Acrescenta a fixture um pacote completo, menos o texto de licenca."""
    arq = base + "-1-1-any.pkg.tar.zst"
    args["lock"].append({"repo": "cachyos", "nome": base, "versao": "1-1", "arq": arq, "sha": "c4", "pbsha": "p4"})
    args["binarios"][arq] = {"nome": base, "versao": "1-1", "pkgbase": base, "sha": "c4", "pbsha": "p4", "sig": True}
    args["fontes"][base] = {"commit": "1", "pbsha": "p4", "esperados": [("f", "s4")], "arquivos": {"f": "s4"}}
    args["manifesto"].append({"nome": base, "pkgbase": base, "versao": "1-1", "origem": "cachyos",
                              "sha": "c4", "pbsha": "p4", "licenca": licenca})
    if ressalva:
        args["sources_md"] += SEM_TEXTO_DE_LICENCA["cachyos-hooks"][1] + "\n"


def _decidir_fixture(mod):
    lock, binarios, fontes, licencas, manifesto, sources_md, versoes = _fixture()
    args = {"lock": lock, "binarios": binarios, "fontes": fontes, "licencas": licencas,
            "manifesto": manifesto, "sources_md": sources_md, "versoes": versoes}
    mod(args)
    return decidir(**args)


def _autoteste():
    falhas = 0
    contados = 0

    # motivo None: the fixture must pass. Otherwise one error must contain motivo, so the control
    # proves the branch it names and not a neighbouring branch that fires on the same change.
    def controle(nome, motivo, mod):
        nonlocal falhas, contados
        contados += 1
        erros, cont = _decidir_fixture(mod)
        ok = not erros if motivo is None else any(motivo in e for e in erros)
        print(f"selftest {nome}: {'ok' if ok else 'FALHOU'} ({len(erros)} erro(s), {cont.get('binarios', 0)} binario(s))")
        if not ok:
            falhas += 1
            print(f"    esperado: {'nenhum erro' if motivo is None else repr(motivo)}")
            for e in erros:
                print(f"    erro: {e}")
        return erros

    mesa = "mesa-3:26.3.1-5-x86_64.pkg.tar.zst"
    python = "python-3.14.10-3-x86_64.pkg.tar.zst"
    controle("positivo: onda completa passa", None, lambda a: None)
    controle("negativo: arquivo do Arch no artifact (origem)",
             "libxau-1.0.12-1-x86_64.pkg.tar.zst nao e' pacote cachyos no lock",
             lambda a: a["binarios"].update({"libxau-1.0.12-1-x86_64.pkg.tar.zst": {
                 "nome": "libxau", "versao": "1.0.12-1", "pkgbase": "libxau", "sha": "a2", "pbsha": "-", "sig": True}}))
    controle("negativo: fonte de um pacote dividido ausente", "mesa sem o arquivo gamescope.patch",
             lambda a: a["fontes"]["mesa"]["arquivos"].pop("gamescope.patch"))
    controle("negativo: sha de fonte diverge do .SRCINFO", "python Python-3.14.10.tar.xz sha errado diverge do .SRCINFO s3",
             lambda a: a["fontes"]["python"]["arquivos"].update({"Python-3.14.10.tar.xz": "errado"}))
    FRASE_ANTIGA = ("pode conter material GPL-2.0 (uapi) e um módulo ligado a "
                    "GPL-3.0 (`gdbm`); o fonte correspondente está neste artifact")
    controle("negativo: ressalva do CLO antiga, que diz que todo fonte esta no artifact", "falta a ressalva do CLO",
             lambda a: a.update({"sources_md": "texto\n> " + FRASE_ANTIGA + "\n"}))
    controle("positivo: mesa sem receita exata, por excecao nomeada, passa", None,
             lambda a: a["fontes"].update({"mesa": {"sem_receita": True, "pbsha": "p1"}}))
    controle("negativo: python sem receita exata, sem excecao nomeada", "fonte: python sem receita exata",
             lambda a: a["fontes"].update({"python": {"sem_receita": True, "pbsha": "p2"}}))
    controle("negativo: pasta fonte de um pacote inteira ausente", "python sem a pasta fonte/python/",
             lambda a: a["fontes"].pop("python"))
    controle("negativo: binario sem assinatura", f"assinatura: {python} sem .sig",
             lambda a: a["binarios"][python].update({"sig": False}))
    controle("negativo: PKGBUILD diverge do .BUILDINFO", "mesa PKGBUILD com sha outro diferente do .BUILDINFO",
             lambda a: a["fontes"]["mesa"].update({"pbsha": "outro"}))
    controle("negativo: manifesto com uma linha a menos", "manifesto: 1 linha(s) para 2 binario(s)",
             lambda a: a["manifesto"].pop())
    controle("negativo: SOURCES.md sem a ressalva do CLO", "falta a ressalva do CLO",
             lambda a: a.update({"sources_md": "sem ressalva"}))
    controle("negativo: licenca ausente", "licenca: python sem nenhum texto de licenca",
             lambda a: a["licencas"].update({"python": 0}))
    controle("positivo: cachyos-hooks sem texto de licenca, com a ressalva, passa", None, _sem_texto_de_licenca)
    controle("negativo: cachyos-hooks sem texto de licenca e sem a ressalva",
             "licenca: cachyos-hooks sem nenhum texto de licenca",
             lambda a: _sem_texto_de_licenca(a, ressalva=False))
    controle("negativo: cachyos-hooks sem texto de licenca, com outra licenca no manifesto",
             "licenca: cachyos-hooks sem nenhum texto de licenca",
             lambda a: _sem_texto_de_licenca(a, licenca="GPL-2.0-only"))
    controle("negativo: cachyos-hooks com texto de licenca, e a ressalva ainda diz que nao ha",
             "licenca: cachyos-hooks traz texto de licenca",
             lambda a: (_sem_texto_de_licenca(a), a["licencas"].update({"cachyos-hooks": 1})))
    controle("negativo: outro pacote sem texto de licenca, com a mesma licenca e a ressalva",
             "licenca: xz sem nenhum texto de licenca", lambda a: _sem_texto_de_licenca(a, base="xz"))
    controle("negativo: lock sem a linha de um binario cachyos", f"origem: {python} nao e' pacote cachyos no lock",
             lambda a: a["lock"].pop(3))
    controle("negativo: origem declarada diferente de cachyos no manifesto", "manifesto: mesa com origem extra",
             lambda a: a["manifesto"][0].update({"origem": "extra"}))
    # One control per verdict branch that no control above isolates: each changes one field of
    # the passing fixture and names the reason that branch writes.
    controle("negativo: linha cachyos do lock sem pkgbuild_sha256", f"lock: {mesa} cachyos sem pkgbuild_sha256",
             lambda a: a["lock"][2].update({"pbsha": "-"}))
    controle("negativo: linha do Arch no lock com pkgbuild_sha256",
             "lock: gcc-16.2.1-1-x86_64.pkg.tar.zst do Arch com pkgbuild_sha256",
             lambda a: a["lock"][0].update({"pbsha": "p9"}))
    controle("negativo: repo desconhecido no lock", "lock: repo inesperado testing em zlib-1.3.1-1-x86_64.pkg.tar.zst",
             lambda a: a["lock"].append({"repo": "testing", "nome": "zlib", "versao": "1.3.1-1",
                                         "arq": "zlib-1.3.1-1-x86_64.pkg.tar.zst", "sha": "a3", "pbsha": "-"}))
    controle("negativo: versao do binario diverge do lock",
             f"origem: {mesa} tem nome/versao mesa 3:26.3.1-6, lock diz mesa 3:26.3.1-5",
             lambda a: a["binarios"][mesa].update({"versao": "3:26.3.1-6"}))
    controle("negativo: sha256 do binario diverge do lock", f"sha256: {python} diverge do lock",
             lambda a: a["binarios"][python].update({"sha": "c9"}))
    controle("negativo: pkgbuild_sha256sum do .BUILDINFO diverge do lock",
             f"fonte: {mesa} pkgbuild_sha256sum do .BUILDINFO diverge do lock",
             lambda a: a["binarios"][mesa].update({"pbsha": "p9"}))
    controle("negativo: pacote cachyos do lock nao publicado",
             "artifact: zstd-1.5.7-1-x86_64.pkg.tar.zst esta no lock como cachyos mas nao foi publicado",
             lambda a: a["lock"].append({"repo": "cachyos", "nome": "zstd", "versao": "1.5.7-1",
                                         "arq": "zstd-1.5.7-1-x86_64.pkg.tar.zst", "sha": "c3", "pbsha": "p3"}))
    controle("negativo: receita sem COMMIT", "fonte: mesa sem COMMIT",
             lambda a: a["fontes"]["mesa"].update({"commit": ""}))
    controle("negativo: .SRCINFO sem nenhuma fonte", "fonte: python sem nenhuma fonte no .SRCINFO",
             lambda a: a["fontes"]["python"].update({"esperados": []}))
    controle("negativo: linha do manifesto com sha256 de outro binario", f"manifesto: {python} sem linha com o seu sha256",
             lambda a: a["manifesto"][1].update({"sha": "c9"}))
    controle("negativo: cachyos-versoes.txt vazio", "cachyos-versoes.txt vazio",
             lambda a: a.update({"versoes": []}))

    # Varredura vazia (GL-40): zero em tudo tem de reprovar e nunca passar.
    # Each of the three floors must write its own reason; one floor must not hide another's absence.
    contados += 1
    erros_vazio, cont_vazio = _decidir_fixture(lambda a: (a.update({"binarios": {}, "manifesto": [], "lock": []})))
    pisos = ("piso: lock sem nenhum pacote cachyos", "piso: lock sem nenhum pacote do Arch",
             "piso: artifact sem nenhum binario")
    faltam = [p for p in pisos if not any(p in e for e in erros_vazio)]
    ok_vazio = not faltam
    print(f"selftest varredura vazia reprova: {'ok' if ok_vazio else 'FALHOU'} ({len(erros_vazio)} erro(s))")
    if not ok_vazio:
        falhas += 1
        print(f"    pisos sem motivo: {faltam}")

    falhas += _controles_de_vinculo()

    if falhas:
        print(f"check_cachyos_onda: {falhas} controle(s) falharam ({contados} controles de decidir)")
        return 1
    print(f"check_cachyos_onda: selftest verde ({contados} controles de decidir)")
    return 0


# ---------------------------------------------------------------------------
# GATE-SYMLINK-ENUMERATION: controles de vinculo simbolico em --publicar. Cada
# controle monta uma publicacao real e minima (tar com pacote zstd) num
# diretorio temporario e roda o --publicar de verdade, em processo filho. Um
# controle devolve True, False ou SELFTEST_SKIPPED: pulo declarado e nomeado,
# nunca True e fora da contagem de OK. Recusa do SO (total ou parcial) vira
# pulo; falta de zstd ou tar tambem. Num posix em que todos pulam, reprova.
# ---------------------------------------------------------------------------

SELFTEST_SKIPPED = object()
PACOTE_MINIMO = "zzpkg-1.0-1-x86_64.pkg.tar.zst"
DECLARA_VINCULO_DIR = "2 vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)"
MSG_GL40_ENTRADA = "nao e arquivo nem vinculo para diretorio (GL-40)"
NOMES_VINCULO = ("SYMLINK-DIR", "SYMLINK-ARQUIVO")
# Erros que significam "o SO recusa vinculo simbolico" (privilegio, nao suportado). Qualquer
# outro OSError (ENOSPC, EIO...) e' falha do ambiente e reprova nomeado, nunca vira PULADO.
ERRNOS_RECUSA_SO = {errno.EPERM, errno.EACCES, errno.ENOSYS}
for _nome in ("ENOTSUP", "EOPNOTSUPP"):
    if hasattr(errno, _nome):
        ERRNOS_RECUSA_SO.add(getattr(errno, _nome))
WINERRORS_RECUSA_SO = {5, 1314}  # ERROR_ACCESS_DENIED, ERROR_PRIVILEGE_NOT_HELD


def _e_recusa(exc):
    """True quando o erro e' o SO recusando vinculo simbolico (privilegio ou nao suportado)."""
    if isinstance(exc, NotImplementedError):
        return True
    return exc.errno in ERRNOS_RECUSA_SO or getattr(exc, "winerror", None) in WINERRORS_RECUSA_SO


def _vinculo_disponivel(raiz):
    """True se o SO cria vinculo simbolico. Recusa do SO devolve False; qualquer outro erro
    levanta (quem chama o transforma em falha nomeada)."""
    # Nome unico por chamada: varias sondas na mesma raiz nao podem colidir.
    try:
        os.symlink("alvo", os.path.join(raiz, "vinculo-sonda-" + uuid.uuid4().hex))
    except NotImplementedError:
        return False
    except OSError as exc:
        if _e_recusa(exc):
            return False
        raise
    return True


def _tem_ferramentas():
    return bool(shutil.which("zstd") and shutil.which("tar"))


def _publicacao_minima(raiz, vinculos=(), diretorios=(), base="zzpkg",
                       fontes=(("src.tar.xz", "src.tar.xz"),), sem_receita=False,
                       licenca=("LICENSE", "GPL de teste\n")):
    """Publicacao real e minima em raiz/pub: um pacote zstd (zzpkg) com fonte, licenca,
    assinatura, manifesto, SOURCES.md com a ressalva do CLO e cachyos-onda.tar.
    vinculos: (nome, alvo, e_diretorio) dentro de binarios/. Vinculo para arquivo ganha
    linha no lock, assinatura e manifesto, como um binario real; vinculo para diretorio
    nao entra no lock nem no manifesto. diretorios: pastas reais dentro de binarios/.
    base: o pkgbase. fontes: (entrada do .SRCINFO, arquivo gravado em tarballs/; None grava nada e
    poe SKIP na soma). sem_receita: so' SEM_RECEITA em fonte/, como a excecao do mesa.
    licenca: (nome, conteudo) do unico arquivo em licencas/<base>/."""
    raiz = Path(raiz)
    stage, pub = raiz / "stage", raiz / "pub"
    for d in (stage / "binarios", stage / "fonte" / base / "tarballs",
              stage / "licencas" / base, pub):
        d.mkdir(parents=True, exist_ok=True)
    pkgbuild = b"pkgname=zzpkg\n"
    pbsha = hashlib.sha256(pkgbuild).hexdigest()
    pasta = stage / "fonte" / base
    if sem_receita:
        (pasta / "SEM_RECEITA").write_text(pbsha + "\n", encoding="utf-8")
    else:
        (pasta / "PKGBUILD").write_bytes(pkgbuild)
        fonte = b"fonte de teste\n"
        srcinfo = f"pkgbase = {base}\n\tpkgver = 1.0\n"
        for entrada, arquivo in fontes:
            if arquivo:
                (pasta / "tarballs" / arquivo).write_bytes(fonte)
            soma = hashlib.sha256(fonte).hexdigest() if arquivo else "SKIP"
            srcinfo += f"\tsource = {entrada}\n\tsha256sums = {soma}\n"
        (pasta / ".SRCINFO").write_text(srcinfo + "\npkgname = zzpkg\n", encoding="utf-8")
        (pasta / "COMMIT").write_text("0a748aa\n", encoding="utf-8")
    (stage / "licencas" / base / licenca[0]).write_text(licenca[1], encoding="utf-8")

    interno = io.BytesIO()
    with tarfile.open(fileobj=interno, mode="w") as t:
        for nome, dados in ((".PKGINFO", f"pkgname = zzpkg\npkgbase = {base}\npkgver = 1.0-1\n".encode()),
                            (".BUILDINFO", f"pkgbuild_sha256sum = {pbsha}\n".encode())):
            ti = tarfile.TarInfo(nome)
            ti.size = len(dados)
            t.addfile(ti, io.BytesIO(dados))
    zst = subprocess.run(["zstd", "-q", "-c"], input=interno.getvalue(),
                         capture_output=True, check=True, timeout=TEMPO_LIMITE_TESTE_S).stdout
    (stage / "binarios" / PACOTE_MINIMO).write_bytes(zst)
    sha = hashlib.sha256(zst).hexdigest()
    (stage / "binarios" / (PACOTE_MINIMO + ".sig")).write_bytes(b"assinatura de teste\n")
    lock = [f"core gcc 16.2.1-1 gcc-16.2.1-1-x86_64.pkg.tar.zst {'0' * 64} -",
            f"cachyos zzpkg 1.0-1 {PACOTE_MINIMO} {sha} {pbsha}"]
    manifesto = [f"zzpkg {base} 1.0-1 cachyos {sha} {pbsha}"]
    for nome, alvo, e_dir in vinculos:
        os.symlink(alvo, stage / "binarios" / nome, target_is_directory=e_dir)
        if not e_dir:
            os.symlink(PACOTE_MINIMO + ".sig", stage / "binarios" / (nome + ".sig"))
            lock.append(f"cachyos zzpkg 1.0-1 {nome} {sha} {pbsha}")
            manifesto.append(f"zzpkg {base} 1.0-1 cachyos {sha} {pbsha}")
    for nome in diretorios:
        (stage / "binarios" / nome).mkdir()
    (pub / "cachyos.lock").write_text("\n".join(lock) + "\n", encoding="utf-8")
    (pub / "manifesto.txt").write_text("\n".join(manifesto) + "\n", encoding="utf-8")
    (pub / "SOURCES.md").write_text("fontes de teste\n> " + FRASE_CLO + "\n", encoding="utf-8")
    (pub / "cachyos-versoes.txt").write_text("zzpkg 1.0-1\n", encoding="utf-8")
    with tarfile.open(pub / "cachyos-onda.tar", "w") as tar:
        for d in ("binarios", "fonte", "licencas"):
            tar.add(stage / d, arcname=d)
    return pub


def _rodar_publicar(pub, raiz, nome):
    """Roda --publicar em processo filho; o TMPDIR do filho fica dentro da raiz temporaria,
    para que o diretorio de extracao do script nao vaze para o TMPDIR do usuario."""
    tmp_filho = Path(raiz) / ("tmp-" + nome)
    tmp_filho.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ)
    env["TMPDIR"] = str(tmp_filho)
    try:
        r = subprocess.run([sys.executable, "-I", os.path.abspath(__file__), "--publicar", str(pub)],
                           capture_output=True, text=True, encoding="utf-8", errors="replace",
                           env=env, check=False, timeout=TEMPO_LIMITE_TESTE_S)
    except subprocess.TimeoutExpired:
        return 124, f"TIMEOUT: --publicar excedeu {TEMPO_LIMITE_TESTE_S}s (GL-40)"
    return r.returncode, r.stdout + r.stderr


def _pulo(nome, motivo):
    print(f"selftest controle {nome}: PULADO ({motivo}, declarado)")
    return SELFTEST_SKIPPED


def _montar_ou_pular(controle, pasta, raiz, vinculos=(), diretorios=()):
    """Monta a publicacao minima; recusa (total ou parcial) do SO vira pulo nomeado: None."""
    try:
        # Pasta unica por publicacao: varios controles dividem a mesma raiz temporaria.
        unica = Path(raiz) / f"{pasta}-{uuid.uuid4().hex[:8]}"
        return _publicacao_minima(unica, vinculos, diretorios)
    except OSError as exc:
        if not _e_recusa(exc):
            raise  # falha do ambiente (ENOSPC, EIO...): reprova nomeado pelo chamador
        _pulo(controle, f"recusa do SO ao criar vinculo: {exc}")
        return None


def _controle_symlink_dir(raiz):
    # Dois vinculos para diretorio: um com o sufixo .pkg.tar.zst e um sem ele. Os dois
    # tem de ser contados e declarados (nao so os que casam com o glob).
    pub = _montar_ou_pular("SYMLINK-DIR", "dir", raiz, [
        ("zz-dlink.pkg.tar.zst", "../licencas", True),
        ("zz-dlink-sem-sufixo", "../licencas", True)])
    if pub is None:
        return SELFTEST_SKIPPED
    rc, out = _rodar_publicar(pub, raiz, "dir")
    ok = rc == 0 and DECLARA_VINCULO_DIR in out and "binarios=1" in out
    print(f"selftest controle SYMLINK-DIR: {'ok' if ok else 'FALHOU'} "
          f"(vinculos para diretorio fora da varredura, contados e declarados; rc={rc})")
    if not ok:
        print(out, file=sys.stderr)
    return ok


def _controle_symlink_arquivo(raiz):
    pub = _montar_ou_pular("SYMLINK-ARQUIVO", "arq", raiz,
                           [("zz-flink.pkg.tar.zst", PACOTE_MINIMO, False)])
    if pub is None:
        return SELFTEST_SKIPPED
    rc, out = _rodar_publicar(pub, raiz, "arq")
    ok = rc == 0 and "binarios=2" in out and "vinculo(s) simbolico(s)" not in out
    print(f"selftest controle SYMLINK-ARQUIVO: {'ok' if ok else 'FALHOU'} "
          f"(vinculo para arquivo continua lido e conta como binario; rc={rc})")
    if not ok:
        print(out, file=sys.stderr)
    return ok


def _controle_entrada_invalida(controle, pasta, raiz, nome_entrada, vinculos=(), diretorios=()):
    """Entrada de binarios/ que nao e arquivo nem vinculo para diretorio: reprova (rc 1) com a
    mensagem GL-40 nomeada pela entrada. Sem OK e sem Traceback na saida."""
    pub = _montar_ou_pular(controle, pasta, raiz, vinculos, diretorios)
    if pub is None:
        return SELFTEST_SKIPPED
    rc, out = _rodar_publicar(pub, raiz, pasta)
    ok = (rc == 1 and f"{nome_entrada}: {MSG_GL40_ENTRADA}" in out
          and "OK (" not in out and "Traceback" not in out)
    print(f"selftest controle {controle}: {'ok' if ok else 'FALHOU'} "
          f"(entrada de binarios/ que nao e arquivo nem vinculo para diretorio reprova; rc={rc})")
    if not ok:
        print(out, file=sys.stderr)
    return ok


def _controle_vinculo_quebrado_com_sufixo(raiz):
    return _controle_entrada_invalida("VINCULO-QUEBRADO-COM-SUFIXO", "dq-com", raiz,
                                      "zz-dq.pkg.tar.zst",
                                      [("zz-dq.pkg.tar.zst", "nao-existe.pkg.tar.zst", False)])


def _controle_vinculo_quebrado_sem_sufixo(raiz):
    return _controle_entrada_invalida("VINCULO-QUEBRADO-SEM-SUFIXO", "dq-sem", raiz, "zz-dq",
                                      [("zz-dq", "nao-existe.pkg.tar.zst", False)])


def _controle_diretorio_real(raiz):
    return _controle_entrada_invalida("DIRETORIO-REAL", "dir-real", raiz, "zz-pasta-real",
                                      diretorios=("zz-pasta-real",))


def _controle_receita(raiz, controle, rc_esperado, trecho, **receita):
    """Publicacao no formato que o gerador grava para as receitas reais: rc e trecho da saida."""
    pub = _publicacao_minima(Path(raiz) / f"receita-{uuid.uuid4().hex[:8]}", **receita)
    rc, out = _rodar_publicar(pub, raiz, "receita-" + uuid.uuid4().hex[:8])
    ok = rc == rc_esperado and trecho in out and "Traceback" not in out
    print(f"selftest controle {controle}: {'ok' if ok else 'FALHOU'} (rc={rc}, esperado {rc_esperado})")
    if not ok:
        print(out, file=sys.stderr)
    return ok


@contextlib.contextmanager
def _symlink_recusado_quando(condicao, erro=errno.EPERM):
    """os.symlink levanta OSError quando condicao(args, kwargs) e' True; restaurado em finally."""
    saved = os.symlink

    def falso(*args, **kwargs):
        if condicao(args, kwargs):
            raise OSError(erro, "vinculo recusado pelo SO (controle injetado)")
        return saved(*args, **kwargs)

    os.symlink = falso
    try:
        yield
    finally:
        os.symlink = saved


def _resultados_de_vinculo(raiz, disponivel=None):
    """Devolve (resultados, motivo). Cada resultado e' True, False ou SELFTEST_SKIPPED.
    disponivel: resultado de UMA sonda ja feita pelo chamador (None: sonda agora).
    motivo: 'recusa' quando o SO recusa vinculo (total ou parcial), 'ferramentas' quando zstd ou
    tar faltam, None quando os controles rodaram."""
    if disponivel is None:
        disponivel = _vinculo_disponivel(raiz)
    if not disponivel:
        return [_pulo(n, "o SO recusa vinculo simbolico") for n in NOMES_VINCULO], "recusa"
    if not _tem_ferramentas():
        return [_pulo(n, "zstd ou tar ausentes: nenhum controle de vinculo foi exercitado")
                for n in NOMES_VINCULO], "ferramentas"
    resultados = [_seguro("SYMLINK-DIR", _controle_symlink_dir, raiz),
                  _seguro("SYMLINK-ARQUIVO", _controle_symlink_arquivo, raiz)]
    motivo = "recusa" if any(r is SELFTEST_SKIPPED for r in resultados) else None
    return resultados, motivo


def _veredito_vinculo(resultados, motivo, eh_posix):
    """Quantos controles de vinculo reprovam. Pulo nao conta como falha nem como OK, exceto
    num posix em que todos os controles pularam: reprova (recusa do SO ou falta de ferramentas)."""
    if eh_posix and all(r is SELFTEST_SKIPPED for r in resultados):
        if motivo == "ferramentas":
            print("check_cachyos_onda --selftest: VINCULO-NAO-EXERCITADO-NUM-POSIX FALHOU "
                  "(zstd ou tar ausentes: nenhum controle de vinculo foi exercitado)", file=sys.stderr)
        else:
            print("check_cachyos_onda --selftest: VINCULO-RECUSADO-NUM-POSIX FALHOU "
                  "(todos os controles de vinculo pulados num posix)", file=sys.stderr)
        return 1
    return resultados.count(False)


def _controle_recusado():
    """SYMLINK-RECUSADO: os.symlink recusado em todas as chamadas. Prova que o probe devolve False
    (nao True), que os controles pulam com SELFTEST_SKIPPED (nunca True), declarados e nomeados,
    fora da contagem de OK, e que num posix em que todos pulam o veredito reprova."""
    buf = io.StringIO()
    ok, detalhe = False, ""
    try:
        with _symlink_recusado_quando(lambda a, k: True), \
                tempfile.TemporaryDirectory(prefix="cachyos-onda-recusado-",
                                            dir=os.environ.get("TMPDIR") or None) as raiz, \
                contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf):
            probe = _vinculo_disponivel(raiz)
            if probe is not False:
                detalhe = f"probe devolveu {probe!r}, nao False"
            else:
                resultados, motivo = _resultados_de_vinculo(raiz)
                sem_true = not any(r is True for r in resultados)
                pulou = motivo == "recusa" and all(r is SELFTEST_SKIPPED for r in resultados)
                falhas_posix = _veredito_vinculo(resultados, motivo, True)
                falhas_nao_posix = _veredito_vinculo(resultados, motivo, False)
                texto = buf.getvalue()
                nomeados = all(n in texto for n in NOMES_VINCULO) and "PULADO" in texto
                ok = (sem_true and pulou and nomeados and falhas_posix == 1
                      and falhas_nao_posix == 0 and "VINCULO-RECUSADO-NUM-POSIX" in texto)
                detalhe = (f"sem_true={sem_true} pulou={pulou} nomeados={nomeados} "
                           f"falhas_posix={falhas_posix} falhas_nao_posix={falhas_nao_posix}")
    except Exception as exc:  # o controle nomeia a falha em vez de morrer com traceback
        detalhe = f"excecao {exc!r}"
    print(f"selftest controle SYMLINK-RECUSADO: {'ok' if ok else 'FALHOU'} "
          f"(os.symlink recusado injetado: pulo = SELFTEST_SKIPPED, declarado, nomeado, "
          f"fora do OK; posix reprova; {detalhe})")
    if not ok:
        print(buf.getvalue(), file=sys.stderr)
    return ok


def _controle_tempo_e_isolamento():
    """TEMPO-ESGOTADO-E-ISOLAMENTO: com subprocess.run forcado a estourar o tempo, o filho
    --publicar tem de sair com 124 e TIMEOUT nomeado, rodar com -I e com timeout; o zstd de
    producao tem de sair com SystemExit nomeado ('excedeu'), nunca traceback."""
    registros = []
    real_run = subprocess.run

    def falso_run(args, **kw):
        registros.append((list(args), kw.get("timeout")))
        raise subprocess.TimeoutExpired(args, kw.get("timeout") or 0)

    buf = io.StringIO()
    codigo, saida, excecao_ler = None, "", None
    with tempfile.TemporaryDirectory(prefix="cachyos-onda-tempo-",
                                     dir=os.environ.get("TMPDIR") or None) as raiz:
        pub = Path(raiz) / "pub"
        pub.mkdir()
        pacote = Path(raiz) / "fixture.pkg.tar.zst"
        pacote.write_bytes(b"")
        subprocess.run = falso_run
        try:
            with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf):
                codigo, saida = _rodar_publicar(pub, raiz, "tempo")
                try:
                    ler_membro_do_pacote(pacote, ".PKGINFO")
                except SystemExit as exc:
                    excecao_ler = str(exc)
                except Exception as exc:  # traceback sem nome: reprova
                    excecao_ler = f"NAO-NOMEADO {exc!r}"
        finally:
            subprocess.run = real_run
    publicar = registros[0] if registros else ([], None)
    zstd_ok = len(registros) > 1 and registros[1][1] is not None
    ok = ("-I" in publicar[0] and publicar[1] is not None and codigo == 124
          and "TIMEOUT" in saida and zstd_ok
          and excecao_ler is not None and "excedeu" in excecao_ler)
    print(f"selftest controle TEMPO-ESGOTADO-E-ISOLAMENTO: {'ok' if ok else 'FALHOU'} "
          f"(--publicar com -I e timeout; estouro nomeado, sem traceback)")
    if not ok:
        print(buf.getvalue(), file=sys.stderr)
    return ok


def _controle_erro_nao_recusa(raiz):
    """ERRO-NAO-RECUSA: ENOSPC ao criar vinculo nao e recusa do SO. Tem de reprovar nomeado
    (FALHOU), nunca virar PULADO declarado."""
    buf = io.StringIO()
    with _symlink_recusado_quando(lambda a, k: True, errno.ENOSPC), \
            contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf):
        resultado = _seguro("SYMLINK-DIR", _controle_symlink_dir, raiz)
    texto = buf.getvalue()
    ok = resultado is False and "SYMLINK-DIR: FALHOU" in texto and "PULADO" not in texto
    print(f"selftest controle ERRO-NAO-RECUSA: {'ok' if ok else 'FALHOU'} "
          f"(ENOSPC simulado ao criar vinculo reprova nomeado; nunca PULADO)")
    if not ok:
        print(texto, file=sys.stderr)
    return ok


def _controle_recusa_so_diretorio(raiz):
    """SYMLINK-RECUSA-PARCIAL: o SO recusa so vinculo para diretorio. SYMLINK-DIR pula com
    motivo nomeado, SYMLINK-ARQUIVO roda, nada e' True e nao reprova (nao e recusa total)."""
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf), \
            _symlink_recusado_quando(lambda a, k: bool(k.get("target_is_directory"))):
        resultados, motivo = _resultados_de_vinculo(raiz)
        falhas = _veredito_vinculo(resultados, motivo, True)
    texto = buf.getvalue()
    ok = (resultados[0] is SELFTEST_SKIPPED and resultados[1] is True and falhas == 0
          and "SYMLINK-DIR" in texto and "PULADO" in texto and "recusa do SO ao criar vinculo" in texto)
    print(f"selftest controle SYMLINK-RECUSA-PARCIAL: {'ok' if ok else 'FALHOU'} "
          f"(SO recusa so vinculo para diretorio: SYMLINK-DIR pulado e declarado, "
          f"SYMLINK-ARQUIVO lido, nada reprova)")
    if not ok:
        print(texto, file=sys.stderr)
    return ok


def _controle_recusa_a_partir_da_segunda(raiz):
    """SYMLINK-RECUSA-A-PARTIR-DA-2A: a primeira chamada de os.symlink (o probe) passa; da
    segunda em diante o SO recusa. Os dois controles pulam com motivo nomeado e, num posix,
    o veredito reprova."""
    contador = [0]

    def a_partir_da_segunda(args, kwargs):
        contador[0] += 1
        return contador[0] >= 2

    buf = io.StringIO()
    with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf), \
            _symlink_recusado_quando(a_partir_da_segunda):
        resultados, motivo = _resultados_de_vinculo(raiz)
        falhas_posix = _veredito_vinculo(resultados, motivo, True)
        falhas_nao_posix = _veredito_vinculo(resultados, motivo, False)
    texto = buf.getvalue()
    ok = (all(r is SELFTEST_SKIPPED for r in resultados) and motivo == "recusa"
          and falhas_posix == 1 and falhas_nao_posix == 0
          and "recusa do SO ao criar vinculo" in texto and "VINCULO-RECUSADO-NUM-POSIX" in texto)
    print(f"selftest controle SYMLINK-RECUSA-A-PARTIR-DA-2A: {'ok' if ok else 'FALHOU'} "
          f"(probe passa, da 2a chamada em diante o SO recusa: pulos declarados; posix reprova)")
    if not ok:
        print(texto, file=sys.stderr)
    return ok


def _controle_sem_ferramentas(raiz, disponivel=None):
    """SEM-FERRAMENTAS: zstd ou tar ausentes. Nenhum controle de vinculo e' exercitado: a saida
    diz isso, num posix reprova, fora do posix nao reprova."""
    saved = shutil.which
    shutil.which = lambda *_a, **_k: None
    buf = io.StringIO()
    try:
        with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf):
            resultados, motivo = _resultados_de_vinculo(raiz, disponivel)
            falhas_posix = _veredito_vinculo(resultados, motivo, True)
            falhas_nao_posix = _veredito_vinculo(resultados, motivo, False)
    finally:
        shutil.which = saved
    texto = buf.getvalue()
    ok = (all(r is SELFTEST_SKIPPED for r in resultados) and motivo == "ferramentas"
          and falhas_posix == 1 and falhas_nao_posix == 0
          and "nenhum controle de vinculo foi exercitado" in texto
          and "VINCULO-NAO-EXERCITADO-NUM-POSIX" in texto)
    print(f"selftest controle SEM-FERRAMENTAS: {'ok' if ok else 'FALHOU'} "
          f"(zstd ou tar ausentes: nenhum vinculo exercitado, declarado; posix reprova)")
    if not ok:
        print(texto, file=sys.stderr)
    return ok


def _seguro(nome, fn, *args):
    """Roda um controle; excecao vira FALHOU nomeado, nunca traceback sem nome."""
    try:
        return fn(*args)
    except Exception as exc:
        print(f"selftest controle {nome}: FALHOU (excecao {exc!r})")
        return False


GUARDA_FILHO = "CACHYOS_SELFTEST_RECUSA_TOTAL_FILHO"
CODIGO_FILHO = """
import errno, importlib.util, os, sys
caminho, sistema, modo = sys.argv[1], sys.argv[2], sys.argv[3]
spec = importlib.util.spec_from_file_location("alvo_recusa_total", caminho)
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)


contador = [0]


class _OsProxy:
    name = sistema

    def __getattr__(self, nome):
        return getattr(os, nome)

    def symlink(self, *args, **kwargs):
        contador[0] += 1
        if modo == "total" or contador[0] >= 2:
            raise OSError(errno.EPERM, "recusa do SO (controle injetado)")
        return os.symlink(*args, **kwargs)


m.os = _OsProxy()
print("CACHYOS_FALHAS_RECUSA_TOTAL=" + str(m._controles_de_vinculo_locais()))
"""


def _zstd_de_teste(pasta):
    """Dublê local do zstd, so' no posix e so' quando o zstd real nao esta no PATH (container do
    CI sem o CLI). Identidade: lê a entrada e a devolve. Com isso os controles de vinculo
    exercitam a enumeracao e o fluxo de leitura de verdade, sem depender do zstd externo. A
    compressao real do zstd nao e' provada por este caminho: so' no ambiente que o tem."""
    if os.name != "posix" or shutil.which("zstd"):
        return None
    pasta = Path(pasta)
    pasta.mkdir(parents=True, exist_ok=True)
    f = pasta / "zstd"
    f.write_text("#!" + sys.executable + "\n"
                 "import shutil, sys\n"
                 "shutil.copyfileobj(sys.stdin.buffer, sys.stdout.buffer)\n", encoding="utf-8")
    f.chmod(0o755)
    return str(pasta)


def _controles_de_vinculo_locais():
    """Instala o dublê de zstd no PATH (so' se preciso) e roda os controles de vinculo."""
    with tempfile.TemporaryDirectory(prefix="cachyos-onda-zstd-de-teste-",
                                     dir=os.environ.get("TMPDIR") or None) as pasta:
        antigo = os.environ.get("PATH")
        novo = _zstd_de_teste(Path(pasta) / "bin")
        if novo:
            os.environ["PATH"] = novo + os.pathsep + (antigo or "")
        try:
            return _controles_de_vinculo_locais_base()
        finally:
            if antigo is None:
                os.environ.pop("PATH", None)
            else:
                os.environ["PATH"] = antigo


def _controles_de_vinculo_locais_base():
    """Controles de vinculo que rodam neste processo. Devolve quantos falharam. A sonda do SO
    roda UMA vez e o resultado vale para o fluxo inteiro. Com o SO recusando vinculo (total),
    pula em declarado e nomeado tudo o que depende de vinculo; so' VINCULO-RECUSADO-NUM-POSIX
    pode reprovar, e so' num posix. Se o SO recusa so' a partir de certa chamada, os controles
    de recusa injetada pulam (ambiente ja recusa), e o veredito segue a regra de posix."""
    with tempfile.TemporaryDirectory(prefix="cachyos-onda-selftest-",
                                     dir=os.environ.get("TMPDIR") or None) as raiz:
        try:
            disponivel = _vinculo_disponivel(raiz)
        except OSError as exc:
            print(f"selftest controle SONDA-VINCULO: FALHOU (erro do SO que nao e recusa: {exc!r})")
            return 1
        resultados, motivo = _resultados_de_vinculo(raiz, disponivel)
        falhas = _veredito_vinculo(resultados, motivo, os.name == "posix")
        falhas += 0 if _controle_recusado() else 1
        falhas += 0 if _controle_erro_nao_recusa(raiz) else 1
        falhas += 0 if _controle_tempo_e_isolamento() else 1
        dependentes = (
            ("SEM-FERRAMENTAS", lambda: _controle_sem_ferramentas(raiz, disponivel)),
            ("SYMLINK-RECUSA-PARCIAL", lambda: _controle_recusa_so_diretorio(raiz)),
            ("SYMLINK-RECUSA-A-PARTIR-DA-2A", lambda: _controle_recusa_a_partir_da_segunda(raiz)),
            ("VINCULO-QUEBRADO-COM-SUFIXO", lambda: _controle_vinculo_quebrado_com_sufixo(raiz)),
            ("VINCULO-QUEBRADO-SEM-SUFIXO", lambda: _controle_vinculo_quebrado_sem_sufixo(raiz)),
            ("DIRETORIO-REAL", lambda: _controle_diretorio_real(raiz)),
            ("RECEITA-ASSINATURA-SKIP", lambda: _controle_receita(
                raiz, "RECEITA-ASSINATURA-SKIP", 0, "fontes_conferidas=1",
                fontes=(("https://x/z.tar.zst", "z.tar.zst"), ("https://x/z.tar.zst.sig", None)))),
            ("RECEITA-SKIP-SEM-PROVA", lambda: _controle_receita(
                raiz, "RECEITA-SKIP-SEM-PROVA", 1, "SKIP (GL-40)",
                fontes=(("https://x/z.tar.zst", None), ("https://x/z.tar.zst.sig", None)))),
            ("RECEITA-FONTE-GIT", lambda: _controle_receita(
                raiz, "RECEITA-FONTE-GIT", 0, "fontes_conferidas=1",
                fontes=(("zz::git+https://x/zz.git?signed#tag=1", "zz.tar"),
                        ("git+https://x/yy#tag=1", "yy#tag=1.tar")))),
            ("RECEITA-MESA-SEM-RECEITA", lambda: _controle_receita(
                raiz, "RECEITA-MESA-SEM-RECEITA", 0, "pkgbases=1", base="mesa", sem_receita=True)),
            ("LICENCA-MESA-SO-A-LISTA", lambda: _controle_receita(
                raiz, "LICENCA-MESA-SO-A-LISTA", 1, "licenca: mesa sem nenhum texto de licenca",
                base="mesa", sem_receita=True, licenca=("conteudo-binario.txt", "usr/lib/x.so\n"))),
            ("LICENCA-ZERO-BYTE", lambda: _controle_receita(
                raiz, "LICENCA-ZERO-BYTE", 1, "licenca: zzpkg sem nenhum texto de licenca",
                licenca=("LICENSE", ""))),
        )
        injetados = ("SYMLINK-RECUSA-PARCIAL", "SYMLINK-RECUSA-A-PARTIR-DA-2A")
        ambiente_recusa = motivo == "recusa"
        for nome, fn in dependentes:
            if not disponivel:
                _pulo(nome, "o SO recusa vinculo simbolico")
            elif nome == "SEM-FERRAMENTAS":
                if _seguro(nome, fn) is False:
                    falhas += 1
            elif not _tem_ferramentas():
                _pulo(nome, "zstd ou tar ausentes: nenhum controle de vinculo foi exercitado")
            elif ambiente_recusa and nome in injetados:
                _pulo(nome, "o SO ja recusa vinculo real: controle de recusa injetada nao se aplica")
            elif _seguro(nome, fn) is False:
                falhas += 1
    return falhas


def _controle_recusa_total(nome_controle, sistema, esperado, modo="total"):
    """RECUSA-TOTAL: recusa total do SO simulada num subprocesso 'python -I' com os.name
    injetado (nt ou posix). 'sem-falha': nao pode reprovar nada. 'so-numposix': so' a linha
    VINCULO-RECUSADO-NUM-POSIX pode falhar. A guarda de ambiente barra recursao: variavel
    herdada faz o controle falhar nomeado, nunca virar ok calado."""
    if os.environ.get(GUARDA_FILHO) is not None:
        print(f"selftest controle {nome_controle}: FALHOU ({GUARDA_FILHO} herdada: recursao "
              "barrada, o controle nao pode virar ok calado)")
        return False
    with tempfile.TemporaryDirectory(prefix="cachyos-onda-recusa-total-",
                                     dir=os.environ.get("TMPDIR") or None) as tmp:
        env = {"TMPDIR": tmp, GUARDA_FILHO: "1", "PATH": os.environ.get("PATH", "")}
        if os.environ.get("SYSTEMROOT"):
            env["SYSTEMROOT"] = os.environ["SYSTEMROOT"]
        try:
            r = subprocess.run([sys.executable, "-I", "-c", CODIGO_FILHO, os.path.abspath(__file__),
                                sistema, modo],
                               capture_output=True, text=True, encoding="utf-8", errors="replace",
                               env=env, check=False, timeout=TEMPO_LIMITE_TESTE_S)
        except subprocess.TimeoutExpired:
            print(f"selftest controle {nome_controle}: FALHOU (filho excedeu "
                  f"{TEMPO_LIMITE_TESTE_S}s: GL-40, falha nomeada e nao traceback)")
            return False
    saida = r.stdout + r.stderr
    marcas = [l for l in saida.splitlines() if l.startswith("CACHYOS_FALHAS_RECUSA_TOTAL=")]
    try:
        falhas = int(marcas[-1].split("=", 1)[1])
    except (IndexError, ValueError):
        falhas = -1
    linhas_falhou = [l for l in saida.splitlines() if "FALHOU" in l]
    if esperado == "sem-falha":
        ok = r.returncode == 0 and falhas == 0 and not linhas_falhou
    else:
        ok = (r.returncode == 0 and falhas == 1 and len(linhas_falhou) == 1
              and "VINCULO-RECUSADO-NUM-POSIX" in linhas_falhou[0])
    print(f"selftest controle {nome_controle}: {'ok' if ok else 'FALHOU'} "
          f"(recusa total do SO simulada com os.name={sistema!r}; falhas={falhas}; "
          f"esperado: {esperado})")
    if not ok:
        print(saida, file=sys.stderr)
    return ok


def _controle_guarda_recursao():
    """RECUSA-TOTAL-GUARDA: com a variavel de guarda herdada, o controle de recusa total tem de
    falhar nomeado (sem spawn), nunca devolver ok calado."""
    anterior = os.environ.get(GUARDA_FILHO)
    os.environ[GUARDA_FILHO] = "1"
    buf = io.StringIO()
    try:
        with contextlib.redirect_stdout(buf):
            resultado = _controle_recusa_total("RECUSA-TOTAL-GUARDA", "nt", "sem-falha")
    finally:
        if anterior is None:
            os.environ.pop(GUARDA_FILHO, None)
        else:
            os.environ[GUARDA_FILHO] = anterior
    ok = resultado is False and "recursao barrada" in buf.getvalue()
    print(f"selftest controle RECUSA-TOTAL-GUARDA: {'ok' if ok else 'FALHOU'} "
          f"(variavel de guarda herdada: o controle falha nomeado, nunca vira ok calado)")
    return ok


def _controle_recusa_total_nao_posix():
    return _controle_recusa_total("RECUSA-TOTAL-NAO-POSIX", "nt", "sem-falha")


def _controle_recusa_total_posix():
    return _controle_recusa_total("RECUSA-TOTAL-POSIX", "posix", "so-numposix")


def _controle_a_partir_da_2a_nao_posix():
    return _controle_recusa_total("RECUSA-A-PARTIR-DA-2A-AMBIENTE-NAO-POSIX", "nt", "sem-falha",
                                  "a-partir-da-2a")


def _controle_a_partir_da_2a_posix():
    return _controle_recusa_total("RECUSA-A-PARTIR-DA-2A-AMBIENTE-POSIX", "posix", "so-numposix",
                                  "a-partir-da-2a")


def _controles_de_vinculo():
    """Todos os controles de vinculo: os locais e os que simulam recusa total num subprocesso."""
    falhas = _controles_de_vinculo_locais()
    for fn in (_controle_guarda_recursao, _controle_recusa_total_nao_posix,
               _controle_recusa_total_posix, _controle_a_partir_da_2a_nao_posix,
               _controle_a_partir_da_2a_posix):
        falhas += 0 if _seguro(fn.__name__, fn) else 1
    return falhas


def main(argv):
    if argv == ["--selftest"]:
        return _autoteste()
    if len(argv) == 2 and argv[0] == "--publicar":
        return publicar(argv[1])
    print("uso: check_cachyos_onda.py --selftest | --publicar DIR", file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
