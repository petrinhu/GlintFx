#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# tools/ci/imagem/ubuntu/resolve_fontes.py - condicao C1 e C5(b) do parecer do CLO, e a
# copia privada das fontes (decisao do CTO em .trabalho/w9b/ci-ubuntu-img/decisao-cto-c1.md).
#
# Para cada par (pacote-fonte, versao) da imagem, baixa o fonte pelo SOURCES.md. Passadas:
#   A   snapshot da onda (--onda);
#   B1  snapshot do instante do build (--carimbo-build);
#   B2  snapshot da data de criacao da base (--carimbo-base).
# Cada par tem ate --tentativas por passada. Grava MANIFESTO.txt em --destino com uma
# linha por arquivo: "<par> <carimbo> <sha256> <arquivo>". Imprime os totais.
#
#   --onda <ONDA>  [--carimbo-build <C>] [--carimbo-base <C>] [--pares <arq>]
#                  [--destino <dir>] [--sources-dir <dir>] [--apt <cmd>] [--espera <s>]
#                  [--tentativas <n>]           medir e guardar a copia (rc 0 so se N == M > 0)
#   --conferir <dir> [--pares <arq>]            confere MANIFESTO e arquivos de uma copia
#   --converter-iso <texto>                     "2026-11-20T12:00:00.1Z" -> "20261120T120000Z"
#   --selftest                                  fixtures com um apt falso
#
# Sem --pares, os pares sao os da propria imagem (dpkg-query, ${source:...}).

import hashlib
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path

NOME_SRC = "glintfx-snapshot-src.sources"
DEB_SRC = """Types: deb-src
URIs: https://snapshot.ubuntu.com/ubuntu/{carimbo}/
Suites: resolute resolute-updates resolute-security
Components: main universe
"""
MANIFESTO = "MANIFESTO.txt"


def carimbo_de_iso(texto):
    """Devolve AAAAMMDDTHHMMSSZ, ou None se o texto nao for um instante ISO valido."""
    m = re.match(r"^(\d{4})-(\d{2})-(\d{2})T(\d{2}):(\d{2}):(\d{2})(\.\d+)?Z$", texto or "")
    if not m:
        return None
    return "".join(m.group(i) for i in range(1, 4)) + "T" + "".join(m.group(i) for i in range(4, 7)) + "Z"


def _sha256(caminho):
    h = hashlib.sha256()
    with open(caminho, "rb") as f:
        for bloco in iter(lambda: f.read(1 << 20), b""):
            h.update(bloco)
    return h.hexdigest()


def _executar(cmd, cwd, tempo_limite):
    """Roda cmd numa sessao propria e devolve o rc. No limite, mata o grupo inteiro (netos inclusos)
    e levanta subprocess.TimeoutExpired. Um neto que sobreviva ao pai nao pode escrever depois do limite."""
    proc = subprocess.Popen(cmd, cwd=cwd, start_new_session=True)
    try:
        return proc.wait(timeout=tempo_limite)
    except subprocess.TimeoutExpired:
        try:
            os.killpg(proc.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
        proc.wait()
        raise


def _preparar(sources_dir, carimbo, apt, espera, tentativas, tempo_limite=600):
    """Grava o deb-src do carimbo e roda apt update, com novas tentativas e limite de tempo. True se fechou."""
    (Path(sources_dir) / NOME_SRC).write_text(DEB_SRC.format(carimbo=carimbo), encoding="utf-8")
    for t in range(tentativas):
        try:
            if _executar([apt, "-o", "Acquire::Retries=5", "update"], None, tempo_limite) == 0:
                return True
        except subprocess.TimeoutExpired:
            pass
        if t < tentativas - 1:
            time.sleep(espera)
    return False


def _campos_dsc(texto):
    """Campos do cabecalho do .dsc e a lista (sha, arquivo) de Checksums-Sha256; linha malformada vira None."""
    campos, listados, atual = {}, [], None
    for linha in texto.splitlines():
        if linha[:1] in (" ", "\t"):
            if atual == "Checksums-Sha256":
                partes = linha.split()
                listados.append((partes[0], partes[2]) if len(partes) == 3 else None)
            continue
        chave, dois_pontos, valor = linha.partition(":")
        if dois_pontos and chave and " " not in chave:
            atual = chave
            campos.setdefault(chave, valor.strip())
        else:
            atual = None
    return campos, listados


def _arquivos_verificados(par, pasta):
    """Confere a pasta de trabalho do par contra o proprio .dsc. Devolve ([(arquivo, sha, caminho)], "")
    ou (None, motivo). So' entram os arquivos que o .dsc lista; o resto da pasta fica de fora."""
    nome, versao = par.split("=", 1)
    dscs = sorted(p for p in pasta.iterdir() if p.name.endswith(".dsc"))
    if len(dscs) != 1:
        return None, f"o apt deixou {len(dscs)} arquivo(s) .dsc, esperado 1"
    dsc = dscs[0]
    campos, listados = _campos_dsc(dsc.read_text(encoding="utf-8", errors="replace"))
    if campos.get("Source") != nome:
        return None, f"o .dsc e do pacote {campos.get('Source')!r}, nao de {nome!r}"
    if campos.get("Version") != versao:
        return None, f"o .dsc e da versao {campos.get('Version')!r}, nao de {versao!r} (outra revisao)"
    if not listados or any(x is None for x in listados):
        return None, "o .dsc nao tem Checksums-Sha256 valido"
    arquivos = [(dsc.name, _sha256(dsc), dsc)]
    for sha, arq in listados:
        if arq in ("", ".", "..") or "/" in arq:
            return None, f"nome de arquivo invalido no .dsc: {arq!r}"
        caminho = pasta / arq
        if not caminho.is_file():
            return None, f"arquivo listado no .dsc ausente: {arq}"
        if _sha256(caminho) != sha:
            return None, f"sha256 diverge do .dsc: {arq}"
        arquivos.append((arq, sha, caminho))
    return arquivos, ""


def _tentar_par(par, apt, trabalho, tentativas, espera, tempo_limite, prazo):
    """Baixa o fonte de um par numa pasta so' dele, limpa antes de cada tentativa.
    Devolve (arquivos, motivo): arquivos None se nenhuma tentativa serviu. Cada tentativa tem tempo limite;
    o prazo total (instante monotonic) corta as tentativas restantes."""
    motivo = "sem tentativa"
    pasta = Path(trabalho) / hashlib.sha256(par.encode("utf-8")).hexdigest()
    for t in range(tentativas):
        if time.monotonic() >= prazo:
            return None, "prazo total esgotado antes desta tentativa"
        shutil.rmtree(pasta, ignore_errors=True)
        pasta.mkdir(parents=True)
        try:
            rc = _executar([apt, "-o", "Acquire::Retries=5", "source", "--download-only", par], str(pasta), tempo_limite)
        except subprocess.TimeoutExpired:
            motivo = f"tempo limite de {tempo_limite}s na tentativa {t + 1} (grupo de processos morto)"
        else:
            if rc == 0:
                arquivos, erro = _arquivos_verificados(par, pasta)
                if arquivos is not None:
                    return arquivos, ""
                motivo = f"tentativa {t + 1}: {erro}"
            else:
                motivo = f"apt source saiu com rc {rc} na tentativa {t + 1}"
        if t < tentativas - 1:
            time.sleep(espera)
    return None, motivo


def _copiar_par(arquivos, destino):
    """Junta os arquivos do par na copia. Nome ja presente com o mesmo sha256 e aceito; com sha256 diferente
    reprova o par inteiro, sem copiar nada dele. Devolve "" ou o motivo."""
    for arq, sha, _caminho in arquivos:
        existente = Path(destino) / arq
        if existente.exists() and _sha256(existente) != sha:
            return f"colisao de nome com outro par: {arq} tem sha256 diferente"
    for arq, _sha, caminho in arquivos:
        existente = Path(destino) / arq
        if not existente.exists():
            shutil.copyfile(caminho, existente)
    return ""


def _escrever_manifesto(destino, resolvidos):
    linhas = ["# par carimbo sha256 arquivo (gerado por resolve_fontes.py)"]
    for par in sorted(resolvidos):
        _, carimbo, arquivos = resolvidos[par]
        for arq, sha, _caminho in arquivos:
            linhas.append(f"{par} {carimbo} {sha} {arq}")
    (Path(destino) / MANIFESTO).write_text("\n".join(linhas) + "\n", encoding="utf-8")


def resolver_c1(pares, apt, destino, sources_dir, onda, build=None, base=None, espera=30, tentativas=3,
                tempo_limite=240, paralelo=4, prazo=3600, saida=None):
    """Baixa o fonte de cada par pelas passadas (A, B1, B2), em paralelo, grava MANIFESTO.txt em destino.
    Cada par baixa numa pasta propria e so' entra na copia o que o proprio .dsc lista, com o sha256 certo.
    tempo_limite: segundos por tentativa de um par. prazo: segundos para a rodada inteira (depois disso,
    o que faltar reprova com motivo). saida: funcao que recebe cada linha de progresso (None: silencioso).
    Devolve {resolvidos: {par: (passada, carimbo, [(arquivo, sha, caminho)])}, falhas: [par],
    motivos: {par: motivo}, total: M}."""
    unicos = sorted({p.strip() for p in pares if p.strip()})
    limite = time.monotonic() + prazo
    resolvidos, motivos, recusados = {}, {}, []
    pendentes = list(unicos)
    passadas = [("A", onda)]
    if build:
        passadas.append(("B1", build))
    if base:
        passadas.append(("B2", base))
    trabalho = tempfile.mkdtemp(prefix="fontes-trabalho-")
    try:
        for passada, carimbo in passadas:
            if not pendentes:
                break
            if not _preparar(sources_dir, carimbo, apt, espera, tentativas):
                for par in pendentes:
                    motivos[par] = f"apt update do snapshot {carimbo} falhou"
                continue
            faltaram = []
            with ThreadPoolExecutor(max_workers=max(1, paralelo)) as pool:
                feitos = {pool.submit(_tentar_par, par, apt, trabalho, tentativas, espera, tempo_limite, limite): par
                          for par in pendentes}
                for k, futuro in enumerate(as_completed(feitos), start=1):
                    par = feitos[futuro]
                    arquivos, motivo = futuro.result()
                    if arquivos is None:
                        faltaram.append(par)
                        motivos[par] = motivo
                        estado = f"falhou: {motivo}"
                    else:
                        erro = _copiar_par(arquivos, destino)
                        if erro:
                            recusados.append(par)
                            motivos[par] = erro
                            estado = f"falhou: {erro}"
                        else:
                            resolvidos[par] = (passada, carimbo, arquivos)
                            motivos.pop(par, None)
                            estado = "ok"
                    if saida:
                        saida(f"fonte {k} de {len(pendentes)} na passada {passada}: {par} {estado}")
            pendentes = sorted(faltaram)
    finally:
        shutil.rmtree(trabalho, ignore_errors=True)
    _escrever_manifesto(destino, resolvidos)
    falhas = sorted(set(pendentes) | set(recusados))
    return {"resolvidos": resolvidos, "falhas": falhas,
            "motivos": {p: motivos.get(p, "") for p in falhas}, "total": len(unicos)}


def conferir_copia(pares, destino):
    """Devolve a lista de erros da copia em `destino` frente aos `pares` (GL-40: zero reprova)."""
    erros = []
    mf = Path(destino) / MANIFESTO
    if not mf.is_file():
        return [f"{MANIFESTO} ausente"]
    linhas = [l.split() for l in mf.read_text(encoding="utf-8").splitlines() if l.strip() and not l.startswith("#")]
    if not linhas:
        erros.append(f"{MANIFESTO} sem nenhuma linha (GL-40)")
    por_par = {}
    for l in linhas:
        if len(l) != 4:
            erros.append(f"linha malformada no {MANIFESTO}: {' '.join(l)}")
            continue
        par, _carimbo, sha, arq = l
        por_par.setdefault(par, []).append((sha, arq))
        arquivo = Path(destino) / arq
        if not arquivo.is_file():
            erros.append(f"arquivo ausente na copia: {arq}")
        elif _sha256(arquivo) != sha:
            erros.append(f"sha256 diverge: {arq}")
    for par in sorted({p.strip() for p in pares if p.strip()}):
        if par not in por_par:
            erros.append(f"par sem entrada no {MANIFESTO}: {par}")
        elif not any(arq.endswith(".dsc") for _, arq in por_par[par]):
            erros.append(f"par sem .dsc na copia: {par}")
    return erros


APT_REDE = """#!PYEXE
import hashlib, json, os, sys, urllib.request
cfg = json.load(open(os.environ["FAKE_CFG"]))
args = sys.argv[1:]
if "update" in args:
    sys.exit(0)
par = args[args.index("source") + 2]
nome, versao = par.split("=")
sfx = versao.split(":")[-1]
modo = cfg["modos"].get(nome, "ok")
try:
    corpo = urllib.request.urlopen(cfg["base"] + "/" + modo + "/" + nome, timeout=60).read()
except Exception as exc:
    print("rede: " + str(exc), file=sys.stderr)
    sys.exit(1)
arq = nome + "_" + sfx + ".orig.tar.xz"
open(arq, "wb").write(corpo)
dsc = nome + "_" + sfx + ".dsc"
open(dsc, "w").write("Source: %s\\nVersion: %s\\nChecksums-Sha256:\\n %s %d %s\\n"
                     % (nome, versao, hashlib.sha256(corpo).hexdigest(), len(corpo), arq))
sys.exit(0)
"""


APT_FALSO = """#!PYEXE
import hashlib, json, os, subprocess, sys, time
cfg = json.load(open(os.environ["FAKE_CFG"]))
args = sys.argv[1:]
if "update" in args:
    sys.exit(0)
par = args[args.index("source") + 2]
nome, versao = par.split("=")
sem = versao.split(":")[-1]
contador = os.path.join(cfg["dir"], "t-" + nome)
n = int(open(contador).read()) + 1 if os.path.exists(contador) else 1
open(contador, "w").write(str(n))
if nome in cfg["falha_uma_vez"] and n == 1:
    sys.exit(1)
ativo = ""
for linha in open(cfg["sources"]):
    if linha.startswith("URIs:"):
        ativo = linha.split("/ubuntu/")[1].strip().strip("/")
if ativo not in cfg["mapa"].get(nome, []):
    sys.exit(1)
defeito = cfg.get("defeito", {}).get(nome, "normal")
if defeito == "neto":
    subprocess.Popen(["sh", "-c", "sleep 2; echo x > '" + os.path.join(cfg["dir"], "marca-neto") + "'"])
    time.sleep(30)
    sys.exit(0)
def sha(b):
    return hashlib.sha256(b).hexdigest()
ver = "%s-1" % sem if defeito == "outra_revisao" else versao
sfx = ver.split(":")[-1]
arq = nome + "_" + sfx + ".orig.tar.xz"
conteudo = ("tar " + nome).encode()
lista = [(arq, conteudo, sha(b"outro") if defeito == "hash" else sha(conteudo), True)]
if defeito == "partial":
    open(arq + ".partial", "wb").write(b"parcial")
extra = cfg.get("extra", {}).get(nome)
if extra:
    corpo = extra["conteudo"].encode()
    lista.append((extra["arquivo"], corpo, sha(corpo), extra["escrever"]))
for nome_arq, corpo, digest, escreve in lista:
    if escreve:
        open(nome_arq, "wb").write(corpo)
linhas = ["Format: 3.0 (quilt)", "Source: " + nome, "Version: " + ver, "Checksums-Sha256:"]
linhas += [" %s %d %s" % (digest, len(corpo), nome_arq) for nome_arq, corpo, digest, _ in lista]
open(nome + "_" + sfx + ".dsc", "w").write("\\n".join(linhas) + "\\n")
sys.exit(0)
"""


def _servidor_falso():
    """Servidor HTTP local: /pendura/* nao responde a tempo, /503/* devolve 503, o resto 200."""
    import http.server
    import threading

    class Manipulador(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            if self.path.startswith("/pendura/"):
                time.sleep(5)
                self.send_response(200)
                self.end_headers()
                return
            if self.path.startswith("/503/"):
                self.send_response(503)
                self.end_headers()
                return
            self.send_response(200)
            self.end_headers()
            self.wfile.write(b"fonte")

        def log_message(self, *args):
            pass

    httpd = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Manipulador)
    httpd.daemon_threads = True
    threading.Thread(target=httpd.serve_forever, daemon=True).start()
    return httpd, f"http://127.0.0.1:{httpd.server_address[1]}"


def _ambiente_rede(tmp, base, modos):
    """Apt de rede falso apontado para o servidor local. Devolve (apt, sources, destino)."""
    raiz = Path(tmp)
    apt = raiz / "apt-rede"
    cfg = raiz / "cfg-rede.json"
    sources = raiz / "src"
    sources.mkdir(exist_ok=True)
    dest = raiz / "copia-rede"
    dest.mkdir(exist_ok=True)
    apt.write_text(APT_REDE.replace("PYEXE", sys.executable), encoding="utf-8")
    apt.chmod(0o755)
    cfg.write_text(json.dumps({"base": base, "modos": modos}), encoding="utf-8")
    os.environ["FAKE_CFG"] = str(cfg)
    return str(apt), str(sources), str(dest)


def _autoteste():
    falhas_st = 0
    ONDA, BUILD, BASE = "20261127T000000Z", "20261209T210000Z", "20261120T120000Z"

    def controle(nome, fn):
        nonlocal falhas_st
        try:
            ok = bool(fn())
        except Exception as exc:  # o vermelho aparece como FALHOU, com o motivo
            print(f"selftest {nome}: FALHOU ({type(exc).__name__}: {exc})")
            falhas_st += 1
            return
        print(f"selftest {nome}: {'ok' if ok else 'FALHOU'}")
        if not ok:
            falhas_st += 1

    def ambiente(tmp, mapa, falha_uma_vez=(), defeito=None, extra=None):
        """Apt falso: resolve o par so' se o carimbo ativo (o da URIs do deb-src) estiver em mapa."""
        raiz = Path(tmp)
        apt = raiz / "apt-falso"
        cfg = raiz / "cfg.json"
        sources = raiz / "src"
        sources.mkdir(exist_ok=True)
        dest = raiz / "copia"
        dest.mkdir(exist_ok=True)
        apt.write_text(APT_FALSO.replace("PYEXE", sys.executable), encoding="utf-8")
        apt.chmod(0o755)
        cfg.write_text(json.dumps({"dir": str(raiz), "sources": str(sources / NOME_SRC),
                                   "mapa": mapa, "falha_uma_vez": list(falha_uma_vez),
                                   "defeito": defeito or {}, "extra": extra or {}}), encoding="utf-8")
        os.environ["FAKE_CFG"] = str(cfg)
        return str(apt), str(sources), str(dest)

    def t_positivo():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"a": [ONDA], "b": [ONDA]})
            r = resolver_c1(["a=1.0", "b=2.0"], apt, dest, src, ONDA, espera=0)
            return not r["falhas"] and len(r["resolvidos"]) == r["total"] == 2 \
                and all(v[0] == "A" for v in r["resolvidos"].values())

    def t_retry():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"a": [ONDA]}, falha_uma_vez=["a"])
            r = resolver_c1(["a=1.0"], apt, dest, src, ONDA, espera=0, tentativas=3)
            tent = int(open(os.path.join(tmp, "t-a")).read())
            return not r["falhas"] and tent == 2

    def t_passada_build():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"b": [BUILD]})
            r = resolver_c1(["b=2.0"], apt, dest, src, ONDA, build=BUILD, espera=0)
            return not r["falhas"] and r["resolvidos"]["b=2.0"][0] == "B1" and r["resolvidos"]["b=2.0"][1] == BUILD

    def t_passada_base():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"c": [BASE]})
            r = resolver_c1(["c=3.0"], apt, dest, src, ONDA, build=BUILD, base=BASE, espera=0)
            return not r["falhas"] and r["resolvidos"]["c=3.0"][0] == "B2" and r["resolvidos"]["c=3.0"][1] == BASE

    def t_tres_passadas_falham():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"d": []})
            r = resolver_c1(["d=4.0"], apt, dest, src, ONDA, build=BUILD, base=BASE, espera=0)
            return r["falhas"] == ["d=4.0"] and not r["resolvidos"] and r["total"] == 1

    def t_manifesto_e_conferencia():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"a": [ONDA], "b": [BUILD]})
            r = resolver_c1(["a=1.0", "b=2.0"], apt, dest, src, ONDA, build=BUILD, espera=0)
            linhas = [l.split() for l in open(os.path.join(dest, MANIFESTO), encoding="utf-8")
                      if l.strip() and not l.startswith("#")]
            ok_linhas = {l[0] for l in linhas} == {"a=1.0", "b=2.0"} and all(len(l) == 4 for l in linhas)
            ok_carimbo = any(l[0] == "b=2.0" and l[1] == BUILD for l in linhas)
            return ok_linhas and ok_carimbo and conferir_copia(["a=1.0", "b=2.0"], dest) == []

    def t_conferir_sem_dsc():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"a": [ONDA]})
            resolver_c1(["a=1.0"], apt, dest, src, ONDA, espera=0)
            os.remove(os.path.join(dest, "a_1.0.dsc"))
            return bool(conferir_copia(["a=1.0"], dest))

    def t_conferir_sha_adulterado():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"a": [ONDA]})
            resolver_c1(["a=1.0"], apt, dest, src, ONDA, espera=0)
            with open(os.path.join(dest, "a_1.0.orig.tar.xz"), "w", encoding="utf-8") as f:
                f.write("adulterado")
            return bool(conferir_copia(["a=1.0"], dest))

    def t_conferir_par_fora_do_manifesto():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"a": [ONDA]})
            resolver_c1(["a=1.0"], apt, dest, src, ONDA, espera=0)
            return bool(conferir_copia(["a=1.0", "x=9.0"], dest))

    def t_zero_pares():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {})
            r = resolver_c1([], apt, dest, src, ONDA, espera=0)
            return r["total"] == 0

    def t_carimbo_iso():
        return carimbo_de_iso("2026-11-20T12:00:00.123456789Z") == "20261120T120000Z" \
            and carimbo_de_iso("") is None and carimbo_de_iso("lixo") is None

    def t_pendura_respeita_tempo_limite():
        with tempfile.TemporaryDirectory() as tmp:
            httpd, base = _servidor_falso()
            try:
                apt, src, dest = _ambiente_rede(tmp, base, {"lento": "pendura"})
                ini = time.monotonic()
                r = resolver_c1(["lento=1.0"], apt, dest, src, ONDA, espera=0, tentativas=2, tempo_limite=1)
                dur = time.monotonic() - ini
            finally:
                httpd.shutdown()
            return r["falhas"] == ["lento=1.0"] and dur < 15 and "tempo" in r["motivos"]["lento=1.0"]

    def t_503_reprova_com_motivo():
        with tempfile.TemporaryDirectory() as tmp:
            httpd, base = _servidor_falso()
            try:
                apt, src, dest = _ambiente_rede(tmp, base, {"quebrado": "503"})
                r = resolver_c1(["quebrado=1.0"], apt, dest, src, ONDA, espera=0, tentativas=2, tempo_limite=10)
            finally:
                httpd.shutdown()
            return r["falhas"] == ["quebrado=1.0"] and bool(r["motivos"].get("quebrado=1.0"))

    def t_paralelo_e_progresso():
        with tempfile.TemporaryDirectory() as tmp:
            httpd, base = _servidor_falso()
            try:
                apt, src, dest = _ambiente_rede(tmp, base, {})
                linhas = []
                r = resolver_c1(["a=1.0", "b=2.0", "c=3.0"], apt, dest, src, ONDA, espera=0, tentativas=1,
                                tempo_limite=10, paralelo=3, saida=linhas.append)
            finally:
                httpd.shutdown()
            return not r["falhas"] and len(r["resolvidos"]) == 3 and sum(1 for l in linhas if " de 3" in l) == 3

    def t_prazo_total_reprova_com_motivo():
        with tempfile.TemporaryDirectory() as tmp:
            httpd, base = _servidor_falso()
            try:
                apt, src, dest = _ambiente_rede(tmp, base, {})
                r = resolver_c1(["a=1.0"], apt, dest, src, ONDA, espera=0, tentativas=1, tempo_limite=10, prazo=0)
            finally:
                httpd.shutdown()
            return r["falhas"] == ["a=1.0"] and "prazo" in r["motivos"]["a=1.0"]

    def t_partial_nao_entra_na_copia():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"a": [ONDA]}, defeito={"a": "partial"})
            r = resolver_c1(["a=1.0"], apt, dest, src, ONDA, espera=0, tentativas=1)
            return not r["falhas"] and not os.path.exists(os.path.join(dest, "a_1.0.orig.tar.xz.partial")) \
                and conferir_copia(["a=1.0"], dest) == []

    def t_outra_revisao_reprova():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"pkg": [ONDA]}, defeito={"pkg": "outra_revisao"})
            r = resolver_c1(["pkg=1.0"], apt, dest, src, ONDA, espera=0, tentativas=1)
            return r["falhas"] == ["pkg=1.0"] and not os.path.exists(os.path.join(dest, "pkg_1.0-1.orig.tar.xz"))

    def t_hash_trocado_reprova():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"a": [ONDA]}, defeito={"a": "hash"})
            r = resolver_c1(["a=1.0"], apt, dest, src, ONDA, espera=0, tentativas=1)
            return r["falhas"] == ["a=1.0"] and not os.path.exists(os.path.join(dest, "a_1.0.orig.tar.xz"))

    def t_listado_ausente_reprova():
        with tempfile.TemporaryDirectory() as tmp:
            extra = {"a": {"arquivo": "a_1.0.debian.tar.xz", "conteudo": "deb", "escrever": False}}
            apt, src, dest = ambiente(tmp, {"a": [ONDA]}, extra=extra)
            r = resolver_c1(["a=1.0"], apt, dest, src, ONDA, espera=0, tentativas=1)
            return r["falhas"] == ["a=1.0"]

    def t_colisao_hash_diferente_reprova():
        with tempfile.TemporaryDirectory() as tmp:
            extra = {"b": {"arquivo": "a_1.0.orig.tar.xz", "conteudo": "diferente", "escrever": True}}
            apt, src, dest = ambiente(tmp, {"a": [ONDA], "b": [ONDA]}, extra=extra)
            r = resolver_c1(["a=1.0", "b=2.0"], apt, dest, src, ONDA, espera=0, tentativas=1, paralelo=1)
            with open(os.path.join(dest, "a_1.0.orig.tar.xz"), encoding="utf-8") as f:
                conteudo_a = f.read()
            return r["falhas"] == ["b=2.0"] and "colis" in r["motivos"]["b=2.0"] and conteudo_a == "tar a"

    def t_colisao_mesmo_hash_aceita():
        with tempfile.TemporaryDirectory() as tmp:
            extra = {"b": {"arquivo": "a_1.0.orig.tar.xz", "conteudo": "tar a", "escrever": True}}
            apt, src, dest = ambiente(tmp, {"a": [ONDA], "b": [ONDA]}, extra=extra)
            r = resolver_c1(["a=1.0", "b=2.0"], apt, dest, src, ONDA, espera=0, tentativas=1, paralelo=1)
            return not r["falhas"] and len(r["resolvidos"]) == 2 and conferir_copia(["a=1.0", "b=2.0"], dest) == []

    def t_neto_morto_no_limite():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"n": [ONDA]}, defeito={"n": "neto"})
            r = resolver_c1(["n=1.0"], apt, dest, src, ONDA, espera=0, tentativas=1, tempo_limite=1)
            time.sleep(3)
            return r["falhas"] == ["n=1.0"] and not os.path.exists(os.path.join(tmp, "marca-neto"))

    controle("positivo: 100% dos pares resolvem na onda", t_positivo)
    controle("retry: um erro transitorio e resolvido na nova tentativa", t_retry)
    controle("passada B1: par fora da onda resolve pelo snapshot do build", t_passada_build)
    controle("passada B2: par que falta nas duas primeiras resolve pela base", t_passada_base)
    controle("tres passadas falham: o par fica em falhas", t_tres_passadas_falham)
    controle("MANIFESTO com carimbo por par, e conferencia integra passa", t_manifesto_e_conferencia)
    controle("conferir reprova o .dsc ausente", t_conferir_sem_dsc)
    controle("conferir reprova sha256 adulterado", t_conferir_sha_adulterado)
    controle("conferir reprova par da imagem sem entrada no MANIFESTO", t_conferir_par_fora_do_manifesto)
    controle("zero pares: total 0 (reprova no CLI, GL-40)", t_zero_pares)
    controle("carimbo: converte ISO e recusa texto invalido", t_carimbo_iso)
    controle("tempo limite: uma tentativa que pendura nao trava o passo", t_pendura_respeita_tempo_limite)
    controle("503 do snapshot: reprova o par com motivo, sem travar", t_503_reprova_com_motivo)
    controle("paralelo: tres pares em paralelo, um progresso por par", t_paralelo_e_progresso)
    controle("prazo total: esgotado, reprova cada par pendente com o motivo", t_prazo_total_reprova_com_motivo)
    controle("partial do par nao entra na copia", t_partial_nao_entra_na_copia)
    controle("outra revisao do mesmo pacote (1.0-1 contra 1.0) reprova o par", t_outra_revisao_reprova)
    controle("sha256 diferente do .dsc reprova o par", t_hash_trocado_reprova)
    controle("arquivo listado no .dsc e ausente reprova o par", t_listado_ausente_reprova)
    controle("colisao de nome com hash diferente reprova o segundo par", t_colisao_hash_diferente_reprova)
    controle("colisao de nome com o mesmo hash e aceita", t_colisao_mesmo_hash_aceita)
    controle("neto vivo depois do limite: o grupo inteiro morre", t_neto_morto_no_limite)

    if falhas_st:
        print(f"resolve_fontes: {falhas_st} controle(s) falharam")
        return 1
    print("resolve_fontes: selftest verde")
    return 0


def _valor(argv, flag, padrao=""):
    if flag in argv:
        i = argv.index(flag)
        if i + 1 < len(argv):
            return argv[i + 1]
    return padrao


def _pares_de(argv):
    arq = _valor(argv, "--pares")
    if arq:
        return Path(arq).read_text(encoding="utf-8").splitlines()
    return pares_da_imagem()


def pares_da_imagem():
    saida = subprocess.run(
        ["dpkg-query", "-W", "-f=${source:Package}=${source:Version}\n"],
        check=True, capture_output=True, text=True,
    ).stdout
    return saida.splitlines()


def main(argv):
    if argv == ["--selftest"]:
        return _autoteste()
    if argv[:1] == ["--converter-iso"] and len(argv) == 2:
        carimbo = carimbo_de_iso(argv[1])
        if not carimbo:
            print(f"FALHOU: data de criacao ilegivel: {argv[1]!r} (GL-40)", file=sys.stderr)
            return 1
        print(carimbo)
        return 0
    if argv[:1] == ["--conferir"] and len(argv) >= 2:
        pares = [p for p in _pares_de(argv) if p.strip()]
        if not pares:
            print("FALHOU: zero pares na imagem (GL-40)", file=sys.stderr)
            return 1
        erros = conferir_copia(pares, argv[1])
        print(f"copia conferida: {len(pares)} pares pela lista da imagem")
        if erros:
            print("FALHOU: " + "; ".join(erros), file=sys.stderr)
            return 1
        return 0
    onda = _valor(argv, "--onda")
    if not onda:
        print("uso: resolve_fontes.py --onda <ONDA> [--carimbo-build C] [--carimbo-base C] [--pares A] "
              "[--destino D] [--sources-dir S] [--apt X] [--espera N] [--tentativas N] "
              "[--tempo-limite S] [--paralelo N] [--prazo S] | --conferir D | "
              "--converter-iso T | --selftest", file=sys.stderr)
        return 2
    pares = [p for p in _pares_de(argv) if p.strip()]
    if not pares:
        print("FALHOU: zero pares (pacote-fonte, versao): nada a resolver (GL-40)", file=sys.stderr)
        return 1
    build = _valor(argv, "--carimbo-build") or None
    base = _valor(argv, "--carimbo-base") or None
    r = resolver_c1(
        pares, _valor(argv, "--apt", "apt-get"), _valor(argv, "--destino", os.getcwd()),
        _valor(argv, "--sources-dir", "/etc/apt/sources.list.d"), onda, build=build, base=base,
        espera=int(_valor(argv, "--espera", "30")), tentativas=int(_valor(argv, "--tentativas", "3")),
        tempo_limite=int(_valor(argv, "--tempo-limite", "240")), paralelo=int(_valor(argv, "--paralelo", "4")),
        prazo=int(_valor(argv, "--prazo", "3600")),
        saida=lambda linha: print(linha, flush=True),
    )
    res = r["resolvidos"]

    def lista(passada):
        return ", ".join(sorted(p for p, v in res.items() if v[0] == passada)) or "nenhum"

    destino = _valor(argv, "--destino", os.getcwd())
    total_bytes = sum(f.stat().st_size for f in Path(destino).iterdir() if f.is_file())
    n_a = sum(1 for v in res.values() if v[0] == "A")
    n_b1 = sum(1 for v in res.values() if v[0] == "B1")
    n_b2 = sum(1 for v in res.values() if v[0] == "B2")
    print(f"fontes resolvidas: {len(res)} de {r['total']}")
    print(f"pelo snapshot da onda: {n_a}")
    print(f"pelo snapshot do build ({build or 'sem carimbo'}): {n_b1} ({lista('B1')})")
    print(f"pelo snapshot da base ({base or 'sem carimbo'}): {n_b2} ({lista('B2')})")
    print(f"bytes: {total_bytes}")
    if r["falhas"]:
        detalhe = "; ".join(f"{p} ({r['motivos'].get(p) or 'sem motivo'})" for p in r["falhas"])
        print("FALHOU: pares sem fonte nas passadas: " + detalhe, file=sys.stderr, flush=True)
        return 1
    if len(res) != r["total"] or r["total"] == 0:
        print(f"FALHOU: resolvidos {len(res)} de {r['total']} (exige N == M > 0, GL-40)", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
