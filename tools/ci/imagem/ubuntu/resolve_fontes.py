#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# tools/ci/imagem/ubuntu/resolve_fontes.py - condicao C1 e C5(b) do parecer do CLO, e a
# copia privada das fontes (decisao do CTO em .trabalho/w9b/ci-ubuntu-img/decisao-cto-c1.md).
#
# Para cada par (pacote-fonte, versao) da imagem, baixa o fonte pelas passadas, nesta ordem:
#   V   arquivo oficial (archive.ubuntu.com e security.ubuntu.com), pelo proprio apt;
#   A   snapshot da onda (--onda);
#   B1  snapshot do instante do build (--carimbo-build);
#   B2  snapshot da data de criacao da base (--carimbo-base).
# Antes de baixar, cada passada consulta o indice (apt-get source --print-uris, sem rede): par
# fora do indice vai a' proxima passada sem tentativa nem espera. Par no indice tem --tentativas.
# O apt roda isolado (fontes da imagem fora, listas numa pasta do programa) e cada .sources leva
# Snapshot: no, para que o snapshot da onda gravado em 50snapshot nao troque o arquivo oficial.
# Grava MANIFESTO.txt em --destino com uma linha por arquivo: "<par> <carimbo> <sha256> <arquivo>".
#
#   --onda <ONDA>  [--carimbo-build <C>] [--carimbo-base <C>] [--pares <arq>]
#                  [--destino <dir>] [--sources-dir <dir>] [--apt <cmd>] [--espera <s>]
#                  [--tentativas <n>] [--tempo-limite <s>] [--paralelo <n>] [--prazo <s>]
#                                               medir e guardar a copia (rc 0 so se N == M > 0)
#   --conferir <dir> [--pares <arq>]            confere MANIFESTO e arquivos de uma copia
#   --converter-iso <texto>                     "2026-11-20T12:00:00.1Z" -> "20261120T120000Z"
#   --selftest                                  fixtures com um apt falso
#
# Sem --pares, os pares sao os da propria imagem (dpkg-query, ${source:...}).

import contextlib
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
MANIFESTO = "MANIFESTO.txt"
ARQUIVO_OFICIAL = "arquivo-oficial"
CHAVE = "/usr/share/keyrings/ubuntu-archive-keyring.gpg"
PASSADAS_OFICIAIS = (
    ("http://archive.ubuntu.com/ubuntu/", "resolute resolute-updates"),
    ("http://security.ubuntu.com/ubuntu/", "resolute-security"),
)
ISOLAMENTO = ("Dir::Etc::sourcelist=/dev/null", "Dir::Etc::sourceparts={sources}", "Dir::State::lists={lists}")


def carimbo_de_iso(texto):
    """Devolve AAAAMMDDTHHMMSSZ, ou None se o texto nao for um instante ISO valido.
    Aceita 'Z' ou '+00:00' e recusa ano anterior a 2004 (rotulo de imagem sem data real)."""
    m = re.match(r"^(\d{4})-(\d{2})-(\d{2})T(\d{2}):(\d{2}):(\d{2})(\.\d+)?(Z|\+00:00)$", texto or "")
    if not m or int(m.group(1)) < 2004:
        return None
    return "".join(m.group(i) for i in range(1, 4)) + "T" + "".join(m.group(i) for i in range(4, 7)) + "Z"


def texto_de_fontes(passada, carimbo):
    """Conteudo do .sources de uma passada. Toda passada leva Snapshot: no e Signed-By."""
    if passada == "V":
        alvos = PASSADAS_OFICIAIS
    else:
        alvos = ((f"https://snapshot.ubuntu.com/ubuntu/{carimbo}/", "resolute resolute-updates resolute-security"),)
    blocos = []
    for uri, suites in alvos:
        blocos.append(f"Types: deb-src\nURIs: {uri}\nSuites: {suites}\nComponents: main universe\n"
                      f"Signed-By: {CHAVE}\nSnapshot: no\n")
    return "\n".join(blocos)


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


def _comando_apt(apt, sources_dir, lists_dir, *argumentos):
    """Linha do apt com o isolamento obrigatorio: nada das fontes da imagem, listas na pasta do programa."""
    opcoes = []
    for item in ISOLAMENTO:
        opcoes += ["-o", item.format(sources=sources_dir, lists=lists_dir)]
    return [apt, *opcoes, "-o", "Acquire::Retries=5", *argumentos]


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


def _arquivos_verificados(par, pasta, pulados=None):
    """Confere a pasta de trabalho do par contra o proprio .dsc. Devolve ([(arquivo, sha, caminho)], "")
    ou (None, motivo). So' entram os arquivos que o .dsc lista; o resto da pasta fica de fora.
    Vinculo simbolico para DIRETORIO nao e arquivo: fica fora da varredura e vai para `pulados`
    (GATE-SYMLINK-ENUMERATION); quem chama declara a contagem. Vinculo para arquivo continua lido."""
    nome, versao = par.split("=", 1)
    dscs = []
    for p in sorted(pasta.iterdir()):
        if not p.name.endswith(".dsc"):
            continue
        if p.is_symlink() and p.is_dir():
            if pulados is not None:
                pulados.append(p.name)
            continue
        dscs.append(p)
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


class _Rodada:
    """Estado de uma rodada: as passadas V, A, B1 e B2 em ordem, cada uma com o indice dela."""

    def __init__(self, cfg, pares, saida):
        self.cfg = cfg
        self.pares = pares
        self.saida = saida
        self.resolvidos = {}
        self.motivos = {}
        self.recusados = []
        self.tempos = {}
        self.medida = None

    def _log(self, linha):
        if self.saida:
            self.saida(linha)

    def _motivo(self, par, texto):
        self.motivos.setdefault(par, []).append(texto)

    def _pasta_listas(self, nome):
        pasta = Path(tempfile.mkdtemp(dir=self.cfg["listas"], prefix=nome + "-"))
        (pasta / "partial").mkdir()
        return str(pasta)

    def _atualizar(self, nome, carimbo):
        """Grava os .sources da passada e roda apt update isolado. Devolve (motivo_ou_vazio, pasta_de_listas)."""
        Path(self.cfg["sources"], NOME_SRC).write_text(texto_de_fontes(nome, carimbo), encoding="utf-8")
        lists = self._pasta_listas(nome)
        cmd = _comando_apt(self.cfg["apt"], self.cfg["sources"], lists, "update", "--error-on=any")
        motivo = "sem tentativa"
        for t in range(self.cfg["tentativas"]):
            try:
                rc = _executar(cmd, None, self.cfg["tempo_limite"])
            except subprocess.TimeoutExpired:
                motivo = f"tempo limite de {self.cfg['tempo_limite']}s"
            else:
                if rc == 0:
                    return "", lists
                motivo = f"apt update saiu com rc {rc}"
            if t < self.cfg["tentativas"] - 1:
                time.sleep(self.cfg["espera"])
        return f"apt update falhou na passada {nome}: {motivo}", lists

    def _no_indice(self, par, lists):
        """apt-get source --print-uris, sem rede: rc 0 so' se o par esta no indice desta passada."""
        cmd = _comando_apt(self.cfg["apt"], self.cfg["sources"], lists, "source", "--only-source", "--print-uris", par)
        try:
            return _executar(cmd, None, self.cfg["tempo_limite"]) == 0
        except subprocess.TimeoutExpired:
            return False

    def _medir_onda(self, lists):
        fora = [p for p in self.pares if not self._no_indice(p, lists)]
        dentro = len(self.pares) - len(fora)
        self.medida = (dentro, len(self.pares))
        self._log(f"no indice da onda: {dentro} de {len(self.pares)} (fora: {', '.join(fora) or 'nenhum'})")

    def _tentar_par(self, par, lists):
        """Baixa o fonte de um par numa pasta so' dele, limpa antes de cada tentativa.
        Devolve (arquivos, motivo): arquivos None se nenhuma tentativa serviu."""
        motivo = "sem tentativa"
        pasta = Path(self.cfg["trabalho"]) / hashlib.sha256(par.encode("utf-8")).hexdigest()
        for t in range(self.cfg["tentativas"]):
            if time.monotonic() >= self.cfg["limite"]:
                return None, "prazo total esgotado antes desta tentativa"
            shutil.rmtree(pasta, ignore_errors=True)
            pasta.mkdir(parents=True)
            cmd = _comando_apt(self.cfg["apt"], self.cfg["sources"], lists, "source", "--only-source", "--download-only", par)
            try:
                rc = _executar(cmd, str(pasta), self.cfg["tempo_limite"])
            except subprocess.TimeoutExpired:
                motivo = f"tempo limite de {self.cfg['tempo_limite']}s na tentativa {t + 1} (grupo de processos morto)"
            else:
                if rc == 0:
                    pulados = []
                    arquivos, erro = _arquivos_verificados(par, pasta, pulados)
                    if pulados:
                        self._log(f"{par}: {len(pulados)} vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)")
                    if arquivos is not None:
                        return arquivos, ""
                    motivo = f"tentativa {t + 1}: {erro}"
                else:
                    motivo = f"apt source saiu com rc {rc} na tentativa {t + 1}"
            if t < self.cfg["tentativas"] - 1:
                time.sleep(self.cfg["espera"])
        return None, motivo

    def _fechar_par(self, nome, carimbo, par, arquivos, motivo):
        if arquivos is None:
            self._motivo(par, f"{nome}: {motivo}")
            return f"falhou: {motivo}"
        erro = _copiar_par(arquivos, self.cfg["destino"])
        if erro:
            self.recusados.append(par)
            self._motivo(par, f"{nome}: {erro}")
            return f"falhou: {erro}"
        self.resolvidos[par] = (nome, ARQUIVO_OFICIAL if nome == "V" else carimbo, arquivos)
        self.motivos.pop(par, None)
        return "ok"

    def _baixar(self, nome, carimbo, pares, lists):
        faltaram = []
        if not pares:
            return faltaram
        with ThreadPoolExecutor(max_workers=max(1, self.cfg["paralelo"])) as pool:
            feitos = {pool.submit(self._tentar_par, par, lists): par for par in pares}
            for k, futuro in enumerate(as_completed(feitos), start=1):
                par = feitos[futuro]
                arquivos, motivo = futuro.result()
                estado = self._fechar_par(nome, carimbo, par, arquivos, motivo)
                if arquivos is None:
                    faltaram.append(par)
                self._log(f"fonte {k} de {len(pares)} na passada {nome}: {par} {estado}")
        return faltaram

    def rodar(self, nome, carimbo, pendentes, medir):
        """Uma passada. Devolve os pares que ela deixa pendentes. A passada A mede o indice da onda
        mesmo sem pendentes: essa medida nao reprova nada."""
        if not pendentes and not medir:
            return []
        ini = time.monotonic()
        if ini >= self.cfg["limite"]:
            for par in pendentes:
                self._motivo(par, f"{nome}: prazo total esgotado antes desta passada")
            if medir:
                self._log("no indice da onda: nao medido (prazo total esgotado)")
            return list(pendentes)
        erro, lists = self._atualizar(nome, carimbo)
        if erro:
            if medir:
                self._log("no indice da onda: nao medido")
            for par in pendentes:
                self._motivo(par, f"{nome}: {erro}")
            self.tempos[nome] = time.monotonic() - ini
            return list(pendentes)
        if medir:
            self._medir_onda(lists)
        dentro, faltaram = [], []
        for par in pendentes:
            if self._no_indice(par, lists):
                dentro.append(par)
            else:
                self._motivo(par, f"{nome}: fora do indice")
                faltaram.append(par)
        faltaram += self._baixar(nome, carimbo, dentro, lists)
        self.tempos[nome] = time.monotonic() - ini
        return sorted(faltaram)


def _passadas(onda, build, base):
    """Ordem fixa: V (arquivo oficial), A (onda), B1 (build), B2 (base). Sem carimbo, a passada nao roda."""
    lista = [("V", ""), ("A", onda)]
    if build:
        lista.append(("B1", build))
    if base:
        lista.append(("B2", base))
    return lista


def resolver_c1(pares, apt, destino, sources_dir, onda, build=None, base=None, espera=30, tentativas=3,
                tempo_limite=240, paralelo=4, prazo=3600, saida=None):
    """Resolve cada par pelas passadas V, A, B1, B2 e grava MANIFESTO.txt em destino.
    Cada par baixa numa pasta propria e so' entra na copia o que o proprio .dsc lista, com o sha256 certo.
    tempo_limite: segundos por chamada do apt. prazo: segundos para a rodada inteira; esgotado, nenhuma
    passada nova e nenhum update, e o que faltar reprova com motivo. saida: funcao que recebe cada linha
    de progresso (None: silencioso). Devolve {resolvidos, falhas, motivos, total, tempos, medida}."""
    unicos = sorted({p.strip() for p in pares if p.strip()})
    trabalho = tempfile.mkdtemp(prefix="fontes-trabalho-")
    listas = tempfile.mkdtemp(prefix="fontes-listas-")
    cfg = {"apt": apt, "destino": destino, "sources": sources_dir, "listas": listas, "trabalho": trabalho,
           "espera": espera, "tentativas": tentativas, "tempo_limite": tempo_limite, "paralelo": paralelo,
           "limite": time.monotonic() + prazo}
    rodada = _Rodada(cfg, unicos, saida)
    pendentes = list(unicos)
    try:
        for nome, carimbo in _passadas(onda, build, base):
            pendentes = rodada.rodar(nome, carimbo, pendentes, medir=(nome == "A"))
    finally:
        shutil.rmtree(trabalho, ignore_errors=True)
        shutil.rmtree(listas, ignore_errors=True)
    _escrever_manifesto(destino, rodada.resolvidos)
    falhas = sorted(set(pendentes) | set(rodada.recusados))
    return {"resolvidos": rodada.resolvidos, "falhas": falhas,
            "motivos": {p: "; ".join(rodada.motivos.get(p, [])) for p in falhas},
            "total": len(unicos), "tempos": rodada.tempos, "medida": rodada.medida}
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
par = args[-1]
if "--print-uris" in args:
    sys.exit(0)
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


def opcao(chave):
    for i, a in enumerate(args):
        if a == "-o" and i + 1 < len(args) and args[i + 1].startswith(chave + "="):
            return args[i + 1].split("=", 1)[1]
    return ""


pasta_fontes = opcao("Dir::Etc::sourceparts")
texto = open(os.path.join(pasta_fontes, "glintfx-snapshot-src.sources")).read() if pasta_fontes else ""
ativo = "V" if ("archive.ubuntu.com" in texto or "security.ubuntu.com" in texto) else ""
for linha in texto.splitlines():
    if linha.startswith("URIs:") and not ativo:
        ativo = linha.split("/ubuntu/")[1].strip().strip("/")
open(cfg["log"], "a").write(json.dumps({"args": args, "ativo": ativo, "sources": texto}) + "\\n")
if "update" in args:
    sys.exit(100 if ativo in cfg.get("update_falha", []) else 0)
par = args[-1]
nome, versao = par.split("=")
if "--print-uris" in args:
    sys.exit(0 if ativo in cfg["mapa"].get(nome, []) else 1)
sem = versao.split(":")[-1]
contador = os.path.join(cfg["dir"], "t-" + nome)
n = int(open(contador).read()) + 1 if os.path.exists(contador) else 1
open(contador, "w").write(str(n))
if nome in cfg["falha_uma_vez"] and n == 1:
    sys.exit(1)
if ativo not in cfg["mapa"].get(nome, []):
    sys.exit(1)
defeito = cfg.get("defeito", {}).get(nome, "normal")
if defeito == "neto":
    neto = subprocess.Popen(["sh", "-c", "sleep 10; echo x > '" + os.path.join(cfg["dir"], "marca-neto") + "'"])
    open(os.path.join(cfg["dir"], "pid-neto"), "w").write(str(neto.pid))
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
fonte_dsc = nome + "-from" if (nome in cfg.get("trocar", []) and "--only-source" not in args) else nome
linhas = ["Format: 3.0 (quilt)", "Source: " + fonte_dsc, "Version: " + ver, "Checksums-Sha256:"]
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
    threading.Thread(target=lambda: httpd.serve_forever(poll_interval=0.05), daemon=True).start()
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




# Estados de quem ja' morreu: Z (zumbi) e X ou x (EXIT_DEAD, visivel em /proc por um instante enquanto o pai coleta).
DEAD_STATES = ("Z", "X", "x")


def _read_stat(pid):
    with open(f"/proc/{pid}/stat", encoding="utf-8") as arq:
        return arq.read()


def _pid_vivo(pid, read_stat=_read_stat):
    """True se o processo existe e nao morreu (Linux: /proc/<pid>/stat, campo de estado)."""
    try:
        estado = read_stat(pid).rsplit(")", 1)[1].split()[0]
    except (FileNotFoundError, ProcessLookupError):
        return False
    return estado not in DEAD_STATES


def _still_alive_after(pid, alive, seconds, step=0.05):
    """Espera ate' `alive(pid)` ser False ou o prazo passar. Devolve a ULTIMA observacao."""
    deadline = time.monotonic() + seconds
    while True:
        living = alive(pid)
        if not living or time.monotonic() >= deadline:
            return living
        time.sleep(step)


def _log_apt(cfg_dir):
    registros = []
    caminho = os.path.join(cfg_dir, "apt.log")
    if os.path.exists(caminho):
        for linha in open(caminho, encoding="utf-8"):
            registros.append(json.loads(linha))
    return registros


# SELFTEST-PULO-ENGOLE-VERDE (GL-40): controle que nao pode rodar aqui devolve SELFTEST_SKIPPED, nunca True.
SELFTEST_SKIPPED = object()


def _vinculo_ou_pula(alvo, link, e_diretorio):
    """Cria link -> alvo (relativo ao diretorio do link). False se o SO recusa vinculo simbolico."""
    rel = os.path.relpath(alvo, start=os.path.dirname(link))
    try:
        os.symlink(rel, link, target_is_directory=e_diretorio)
    except (OSError, NotImplementedError):
        return False
    return True


def _dsc_de_teste(pasta, nome_dsc):
    conteudo = b"tar pkg"
    (pasta / "pkg_1.0.orig.tar.xz").write_bytes(conteudo)
    digest = hashlib.sha256(conteudo).hexdigest()
    (pasta / nome_dsc).write_text(
        "Format: 3.0 (quilt)\nSource: pkg\nVersion: 1.0\nChecksums-Sha256:\n"
        f" {digest} {len(conteudo)} pkg_1.0.orig.tar.xz\n", encoding="utf-8")


def _caso_symlink_dir():
    """SYMLINK-DIR: vinculo para diretorio com nome .dsc e' pulado, contado e declarado."""
    with tempfile.TemporaryDirectory() as tmp:
        pasta = Path(tmp) / "pasta"
        pasta.mkdir()
        (Path(tmp) / "alvo-dir").mkdir()
        if not _vinculo_ou_pula(os.path.join(tmp, "alvo-dir"), str(pasta / "zz-dlink.dsc"), True):
            return SELFTEST_SKIPPED
        pulados = []
        arquivos, erro = _arquivos_verificados("pkg=1.0", pasta, pulados)
        return arquivos is None and "esperado 1" in erro and len(pulados) == 1


def _caso_symlink_copia_legitima():
    """SYMLINK-DIR: o vinculo para diretorio nao recusa a copia legitima (.dsc real ao lado)."""
    with tempfile.TemporaryDirectory() as tmp:
        pasta = Path(tmp) / "pasta"
        pasta.mkdir()
        _dsc_de_teste(pasta, "pkg_1.0.dsc")
        (Path(tmp) / "alvo-dir").mkdir()
        if not _vinculo_ou_pula(os.path.join(tmp, "alvo-dir"), str(pasta / "zz-dlink.dsc"), True):
            return SELFTEST_SKIPPED
        pulados = []
        arquivos, erro = _arquivos_verificados("pkg=1.0", pasta, pulados)
        nomes = [a[0] for a in arquivos] if arquivos is not None else []
        return erro == "" and nomes == ["pkg_1.0.dsc", "pkg_1.0.orig.tar.xz"] and len(pulados) == 1


def _caso_symlink_arquivo():
    """SYMLINK-ARQUIVO: vinculo para arquivo com nome .dsc continua lido."""
    with tempfile.TemporaryDirectory() as tmp:
        pasta = Path(tmp) / "pasta"
        pasta.mkdir()
        _dsc_de_teste(pasta, "real.txt")
        if not _vinculo_ou_pula(str(pasta / "real.txt"), str(pasta / "zz-flink.dsc"), False):
            return SELFTEST_SKIPPED
        pulados = []
        arquivos, erro = _arquivos_verificados("pkg=1.0", pasta, pulados)
        return arquivos is not None and erro == "" and pulados == []


def _caso_dsc_quebrado_ao_lado():
    """y1: vinculo QUEBRADO nao e' vinculo para diretorio: conta, e a copia e' rejeitada como na main."""
    with tempfile.TemporaryDirectory() as tmp:
        pasta = Path(tmp) / "pasta"
        pasta.mkdir()
        _dsc_de_teste(pasta, "pkg_1.0.dsc")
        if not _vinculo_ou_pula(str(pasta / "nao-existe"), str(pasta / "zz.dsc"), False):
            return SELFTEST_SKIPPED
        arquivos, erro = _arquivos_verificados("pkg=1.0", pasta, [])
        return arquivos is None and erro == "o apt deixou 2 arquivo(s) .dsc, esperado 1"


def _caso_dsc_diretorio_real_ao_lado():
    """y2: DIRETORIO REAL com nome .dsc nao e' vinculo: conta, e a copia e' rejeitada como na main."""
    with tempfile.TemporaryDirectory() as tmp:
        pasta = Path(tmp) / "pasta"
        pasta.mkdir()
        _dsc_de_teste(pasta, "pkg_1.0.dsc")
        (pasta / "zz.dsc").mkdir()
        arquivos, erro = _arquivos_verificados("pkg=1.0", pasta, [])
        return arquivos is None and erro == "o apt deixou 2 arquivo(s) .dsc, esperado 1"


TIMEOUT_FILHO_S = 240  # tempo maximo do processo filho do controle de recusa (e a mensagem usa a mesma constante)
VEREDITO_FILHO = "VINCULO-RECUSADO-NUM-POSIX: todos os controles de vinculo pularam num posix (reprova)"


def _filho_reprovou_pelo_vinculo(rc, saida, erro):
    """Causa do filho: sai com rc 1, declara o controle omitido, e a linha do veredito dos vinculos esta
    na saida, sem nenhum controle FALHOU nem Traceback. Outra causa de rc 1 reprova o pai."""
    texto = saida + erro
    return rc == 1 and "omitido no processo filho" in saida and VEREDITO_FILHO in texto \
        and "FALHOU" not in texto and "Traceback" not in texto


def _caso_veredito_filho():
    """VEREDITO-FILHO (negativo): so' a causa dos vinculos passa; outra causa, rc 0 ou saida sem o veredito reprova."""
    causa = _filho_reprovou_pelo_vinculo(1, "omitido no processo filho\n", VEREDITO_FILHO + "\n")
    outra = _filho_reprovou_pelo_vinculo(1, "omitido no processo filho\nselftest OUTRA: FALHOU - x\n", VEREDITO_FILHO + "\n")
    rc_zero = _filho_reprovou_pelo_vinculo(0, "omitido no processo filho\n", VEREDITO_FILHO + "\n")
    sem_veredito = _filho_reprovou_pelo_vinculo(1, "omitido no processo filho\n", "Traceback (x)\n")
    return causa and not outra and not rc_zero and not sem_veredito


def _caso_declaracao_vinculo_resolve():
    """DECLARACAO-VINCULO-RESOLVE: a passada real, com um apt falso que deixa um vinculo para pasta com nome .dsc
    ao lado do .dsc real, sai com a linha declarada e a contagem certa na saida (sem a linha, o controle FALHA)."""
    conteudo = b"tar pkg"
    digest = hashlib.sha256(conteudo).hexdigest()
    with tempfile.TemporaryDirectory(prefix="declaracao-vinculo-", dir=os.environ.get("TMPDIR") or None) as tmp:
        raiz = Path(tmp)
        apt = raiz / "apt-declaracao"
        apt.write_text(
            "#!" + sys.executable + "\n"
            "import os, sys\n"
            "if '--download-only' in sys.argv:\n"
            "    with open('pkg_1.0.orig.tar.xz', 'wb') as f:\n"
            "        f.write(" + repr(conteudo) + ")\n"
            "    with open('pkg_1.0.dsc', 'w', encoding='utf-8') as f:\n"
            "        f.write('Format: 3.0 (quilt)\\nSource: pkg\\nVersion: 1.0\\nChecksums-Sha256:\\n "
            + digest + " 7 pkg_1.0.orig.tar.xz\\n')\n"
            "    os.mkdir('dir')\n"
            "    os.symlink('dir', 'zz-dlink.dsc')\n"
            "sys.exit(0)\n", encoding="utf-8")
        apt.chmod(0o755)
        (raiz / "copia").mkdir()
        (raiz / "src").mkdir()
        linhas = []
        try:
            r = resolver_c1(["pkg=1.0"], str(apt), str(raiz / "copia"), str(raiz / "src"), "20261127T000000Z",
                            espera=0, tentativas=1, saida=linhas.append)
        except OSError:
            return SELFTEST_SKIPPED
    declarada = "pkg=1.0: 1 vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)"
    return declarada in linhas and "pkg=1.0" in r["resolvidos"] and not r["falhas"]


VINCULO_CASOS = (
    ("SYMLINK-DIR: vinculo para diretorio com .dsc e pulado, contado e declarado", _caso_symlink_dir),
    ("SYMLINK-DIR: vinculo para diretorio nao recusa a copia legitima", _caso_symlink_copia_legitima),
    ("SYMLINK-ARQUIVO: vinculo para arquivo .dsc continua lido", _caso_symlink_arquivo),
    ("DSC-QUEBRADO: vinculo quebrado ao lado do .dsc real continua rejeitado (como na main)", _caso_dsc_quebrado_ao_lado),
)


@contextlib.contextmanager
def _symlink_recusado():
    """Injeta a recusa do SO: os.symlink levanta OSError; a original volta no finally, sempre."""
    original = os.symlink

    def recusa(*_args, **_kwargs):
        raise OSError("recusa injetada pelo selftest")

    os.symlink = recusa
    try:
        yield
    finally:
        os.symlink = original


def _caso_recusa_injetada():
    """VINCULO-RECUSADO (SELFTEST-PULO-ENGOLE-VERDE, GL-40): com o SO recusando vinculo, cada caso
    devolve SELFTEST_SKIPPED (nunca True), e o veredito reprova num posix e so' la."""
    with _symlink_recusado():
        resultados = [(nome, caso()) for nome, caso in VINCULO_CASOS]
    todos_pulados = all(r is SELFTEST_SKIPPED for _n, r in resultados)
    reprova = os.name == "posix" and todos_pulados
    return todos_pulados and (reprova == (os.name == "posix"))


def _caso_reprova_selftest_sob_recusa():
    """VINCULO-RECUSADO-NUM-POSIX: roda o --selftest deste arquivo num subprocesso com os.symlink recusado.
    `python -I` mantem o cwd fora do sys.path (um json.py ali nao entra). O filho recebe a flag
    --filho-sem-recursao e nao registra este controle. Num posix o filho tem de sair com rc 1 e nomear
    VINCULO-RECUSADO-NUM-POSIX; timeout e' falha nomeada; fora de posix o controle se declara PULADO."""
    if os.name != "posix":
        return SELFTEST_SKIPPED
    if "--filho-sem-recursao" in sys.argv:  # barreira: um filho nunca abre outro filho (falha nomeada, sem spawn)
        print("VINCULO-RECUSADO-NUM-POSIX: recursao barrada no processo filho (FALHA)")
        return False
    codigo = (
        "import os, runpy, sys\n"
        "def _recusa(*_a, **_k):\n"
        "    raise OSError('recusa injetada pelo selftest')\n"
        "os.symlink = _recusa\n"
        "sys.argv = [sys.argv[1], '--selftest', '--filho-sem-recursao']\n"
        "runpy.run_path(sys.argv[0], run_name='__main__')\n"
    )
    try:
        proc = subprocess.run([sys.executable, "-I", "-c", codigo, os.path.abspath(__file__)],
                              capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=TIMEOUT_FILHO_S)
    except subprocess.TimeoutExpired:
        print(f"VINCULO-RECUSADO-NUM-POSIX: o filho do --selftest nao terminou em {TIMEOUT_FILHO_S} s (FALHA nomeada, nunca pulada)")
        return False
    return _filho_reprovou_pelo_vinculo(proc.returncode, proc.stdout, proc.stderr)


def _autoteste(filho=False):
    falhas_st = 0
    ONDA, BUILD, BASE = "20261127T000000Z", "20261209T210000Z", "20261120T120000Z"

    vinculo_total = [0]
    vinculo_pulado = [0]

    def controle(nome, fn, vinculo=False):
        nonlocal falhas_st
        if vinculo:
            vinculo_total[0] += 1
        try:
            resultado = fn()
        except Exception as exc:  # o vermelho aparece como FALHOU, com o motivo
            print(f"selftest {nome}: FALHOU ({type(exc).__name__}: {exc})")
            falhas_st += 1
            return
        if resultado is SELFTEST_SKIPPED:  # o SO recusou vinculo simbolico: pulado, declarado, nunca True
            print(f"selftest {nome}: PULADO (sem privilegio para vinculo simbolico, declarado)")
            if vinculo:
                vinculo_pulado[0] += 1
            return
        ok = bool(resultado)
        print(f"selftest {nome}: {'ok' if ok else 'FALHOU'}")
        if not ok:
            falhas_st += 1

    def ambiente(tmp, mapa, falha_uma_vez=(), defeito=None, extra=None, update_falha=(), trocar=()):
        """Apt falso: resolve o par so' se a passada ativa (V, ou o carimbo da URIs) estiver em mapa."""
        raiz = Path(tmp)
        apt = raiz / "apt-falso"
        cfg = raiz / "cfg.json"
        sources = raiz / "src"
        sources.mkdir(exist_ok=True)
        dest = raiz / "copia"
        dest.mkdir(exist_ok=True)
        apt.write_text(APT_FALSO.replace("PYEXE", sys.executable), encoding="utf-8")
        apt.chmod(0o755)
        cfg.write_text(json.dumps({"dir": str(raiz), "log": str(raiz / "apt.log"),
                                   "mapa": mapa, "falha_uma_vez": list(falha_uma_vez),
                                   "defeito": defeito or {}, "extra": extra or {},
                                   "update_falha": list(update_falha), "trocar": list(trocar)}), encoding="utf-8")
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
            tent = sum(1 for reg in _log_apt(tmp) if "--download-only" in reg["args"])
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

    def t_converter_iso_recusa_1970():
        return carimbo_de_iso("1970-01-01T00:00:00Z") is None

    def t_converter_iso_mais_zero():
        return carimbo_de_iso("2026-11-06T10:28:50.132595+00:00") == "20261106T102850Z"

    def t_pendura_respeita_tempo_limite():
        with tempfile.TemporaryDirectory() as tmp:
            httpd, base = _servidor_falso()
            try:
                apt, src, dest = _ambiente_rede(tmp, base, {"lento": "pendura"})
                ini = time.monotonic()
                r = resolver_c1(["lento=1.0"], apt, dest, src, ONDA, espera=0, tentativas=1, tempo_limite=1)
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
            progresso = [l for l in linhas if l.startswith("fonte ")]
            return not r["falhas"] and len(r["resolvidos"]) == 3 and sum(1 for l in progresso if " de 3 " in l) == 3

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
            r = resolver_c1(["n=1.0"], apt, dest, src, ONDA, espera=0, tentativas=1, tempo_limite=5)
            caminho_pid = os.path.join(tmp, "pid-neto")
            if not os.path.exists(caminho_pid):  # controle positivo: sem neto criado o caso reprova, nunca passa vazio
                return False
            pid = int(open(caminho_pid, encoding="utf-8").read())
            alive = _still_alive_after(pid, _pid_vivo, 2.0)
            return r["falhas"] == ["n=1.0"] and not alive \
                and not os.path.exists(os.path.join(tmp, "marca-neto"))

    def t_dead_states():
        alive = [_pid_vivo(1, lambda _pid, state=state: f"7 (a) b) {state} 1 1") for state in "ZXxSRD"]
        return alive == [False, False, False, True, True, True]

    def t_vanished_is_dead():
        def vanished(_pid):
            raise ProcessLookupError(3, "simulado: ESRCH entre abrir e ler")

        try:
            return _pid_vivo(1, vanished) is False
        except ProcessLookupError:
            return False

    def t_live_process_still_fails():
        return _still_alive_after(1, lambda _pid: True, 0.2) is True

    def t_one_observation_decides():
        answers = iter([False, True])
        return _still_alive_after(1, lambda _pid: next(answers), 2.0) is False

    def t_so_no_arquivo_oficial():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"a": ["V"]})
            r = resolver_c1(["a=1.0"], apt, dest, src, ONDA, espera=0)
            linhas = open(os.path.join(dest, MANIFESTO), encoding="utf-8").read().splitlines()
            return not r["falhas"] and r["resolvidos"]["a=1.0"][0] == "V" \
                and any(l.startswith("a=1.0 " + ARQUIVO_OFICIAL + " ") for l in linhas)

    def t_fora_de_v_nao_baixa_em_v():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"a": [ONDA]})
            r = resolver_c1(["a=1.0"], apt, dest, src, ONDA, espera=0)
            baixou_em_v = any(reg["ativo"] == "V" and "--download-only" in reg["args"] for reg in _log_apt(tmp))
            return r["resolvidos"]["a=1.0"][0] == "A" and not baixou_em_v

    def t_fora_de_todos_reprova_sem_espera():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"d": []})
            ini = time.monotonic()
            r = resolver_c1(["d=4.0"], apt, dest, src, ONDA, build=BUILD, base=BASE, espera=30)
            dur = time.monotonic() - ini
            motivo = r["motivos"]["d=4.0"]
            return dur < 10 and all(p in motivo for p in ("V:", "A:", "B1:", "B2:"))

    def t_sources_com_snapshot_no_e_signed_by():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"a": [ONDA]})
            resolver_c1(["a=1.0"], apt, dest, src, ONDA, build=BUILD, espera=0)
            updates = [reg for reg in _log_apt(tmp) if "update" in reg["args"]]
            return updates and all("Snapshot: no" in reg["sources"] and f"Signed-By: {CHAVE}" in reg["sources"]
                                   for reg in updates)

    def t_apt_isolado_em_toda_chamada():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"a": [ONDA]})
            resolver_c1(["a=1.0"], apt, dest, src, ONDA, espera=0)
            registros = _log_apt(tmp)
            ok_opcoes = all("Dir::Etc::sourcelist=/dev/null" in reg["args"]
                            and any(a.startswith("Dir::Etc::sourceparts=") for a in reg["args"])
                            and any(a.startswith("Dir::State::lists=") for a in reg["args"])
                            for reg in registros)
            ok_update = all("--error-on=any" in reg["args"] for reg in registros if "update" in reg["args"])
            return registros and ok_opcoes and ok_update

    def t_update_que_falha_nao_e_fora_do_indice():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"a": []}, update_falha=["V"])
            r = resolver_c1(["a=1.0"], apt, dest, src, ONDA, espera=0, tentativas=1)
            motivo = r["motivos"].get("a=1.0", "")
            return r["falhas"] == ["a=1.0"] and "apt update" in motivo and "V: fora do indice" not in motivo

    def t_prazo_sem_update_depois():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"a": [ONDA]})
            resolver_c1(["a=1.0"], apt, dest, src, ONDA, espera=0, prazo=0)
            return not any("update" in reg["args"] for reg in _log_apt(tmp))

    def t_no_indice_da_onda_conta_os_de_v():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"a": ["V", ONDA], "b": [ONDA]})
            linhas = []
            resolver_c1(["a=1.0", "b=2.0"], apt, dest, src, ONDA, espera=0, saida=linhas.append)
            return any(l == "no indice da onda: 2 de 2 (fora: nenhum)" for l in linhas)

    def t_only_source_nao_troca_o_nome():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"coreutils": [ONDA]}, trocar=["coreutils"])
            r = resolver_c1(["coreutils=9.7-3"], apt, dest, src, ONDA, espera=0, tentativas=1)
            return not r["falhas"] and r["resolvidos"]["coreutils=9.7-3"][2][0][0] == "coreutils_9.7-3.dsc"

    def t_no_indice_nao_medido_nao_reprova():
        with tempfile.TemporaryDirectory() as tmp:
            apt, src, dest = ambiente(tmp, {"a": ["V"]}, update_falha=[ONDA])
            linhas = []
            r = resolver_c1(["a=1.0"], apt, dest, src, ONDA, espera=0, saida=linhas.append)
            return not r["falhas"] and "no indice da onda: nao medido" in linhas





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
    controle("data 1970 recusada na conversao do rotulo", t_converter_iso_recusa_1970)
    controle("+00:00 aceito e convertido como Z", t_converter_iso_mais_zero)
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
    controle("processo morto: lido do stat, Z, X e x contam como mortos; S, R e D como vivos", t_dead_states)
    controle("processo morto: sumir entre abrir e ler (ESRCH) conta como morto", t_vanished_is_dead)
    controle("espera do neto: um processo que segue vivo ate o prazo ainda reprova", t_live_process_still_fails)
    controle("espera do neto: a observacao que o viu morto decide, sem segunda leitura", t_one_observation_decides)
    controle("V: par so' no arquivo oficial resolve em V, com arquivo-oficial no MANIFESTO", t_so_no_arquivo_oficial)
    controle("V: par fora de V nao e baixado em V; resolve em A", t_fora_de_v_nao_baixa_em_v)
    controle("fora de todos os indices: reprova sem espera, com o motivo de cada passada", t_fora_de_todos_reprova_sem_espera)
    controle("toda passada: .sources com Snapshot: no e Signed-By", t_sources_com_snapshot_no_e_signed_by)
    controle("toda chamada do apt leva o isolamento, e o update leva --error-on=any", t_apt_isolado_em_toda_chamada)
    controle("update que falha nao e lido como fora do indice", t_update_que_falha_nao_e_fora_do_indice)
    controle("prazo esgotado: nenhum update depois dele", t_prazo_sem_update_depois)
    controle("no indice da onda conta os pares que V ja resolveu", t_no_indice_da_onda_conta_os_de_v)
    controle("no indice da onda nao medido nao reprova", t_no_indice_nao_medido_nao_reprova)
    controle("apt com --only-source: o nome do fonte nao vira o do binario", t_only_source_nao_troca_o_nome)


    for nome, caso in VINCULO_CASOS:
        controle(nome, caso, vinculo=True)
    controle("DSC-DIRETORIO-REAL: diretorio real .dsc ao lado do .dsc real continua rejeitado (como na main)", _caso_dsc_diretorio_real_ao_lado)
    controle("DECLARACAO-VINCULO-RESOLVE: a passada real declara o vinculo para pasta com a contagem certa na saida", _caso_declaracao_vinculo_resolve)
    controle("VEREDITO-FILHO: so' a causa dos vinculos aceita o filho; outra causa de rc 1 reprova o pai", _caso_veredito_filho)
    controle("VINCULO-RECUSADO: com o SO recusando vinculo, cada caso pula com SELFTEST_SKIPPED (nunca True) e o veredito reprova num posix", _caso_recusa_injetada)
    if filho:  # o filho do proprio controle nao se chama de novo (declarado, nao calado)
        print("selftest: VINCULO-RECUSADO-NUM-POSIX omitido no processo filho (declarado: o filho nao se chama de novo)")
    else:
        controle("VINCULO-RECUSADO-NUM-POSIX: o selftest inteiro com o SO recusando vinculo reprova (rc 1, nomeado)", _caso_reprova_selftest_sob_recusa)
    if os.name == "posix" and vinculo_total[0] and vinculo_pulado[0] == vinculo_total[0]:
        print("VINCULO-RECUSADO-NUM-POSIX: todos os controles de vinculo pularam num posix (reprova)")
        falhas_st += 1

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


def _resumo(r, argv, destino):
    res = r["resolvidos"]
    build = _valor(argv, "--carimbo-build") or None
    base = _valor(argv, "--carimbo-base") or None

    def lista(passada):
        return ", ".join(sorted(p for p, v in res.items() if v[0] == passada)) or "nenhum"

    cont = {k: sum(1 for v in res.values() if v[0] == k) for k in ("V", "A", "B1", "B2")}
    total_bytes = sum(f.stat().st_size for f in Path(destino).iterdir() if f.is_file())
    print(f"fontes resolvidas: {len(res)} de {r['total']}")
    print(f"pelo arquivo oficial: {cont['V']} ({lista('V')})")
    print(f"pelo snapshot da onda: {cont['A']} ({lista('A')})")
    print(f"pelo snapshot do build ({build or 'sem carimbo'}): {cont['B1']} ({lista('B1')})")
    print(f"pelo snapshot da base ({base or 'sem carimbo'}): {cont['B2']} ({lista('B2')})")
    tempos = ", ".join(f"{k}={v:.1f}s" for k, v in r["tempos"].items())
    print(f"segundos por passada: {tempos or 'nenhuma'}")
    print(f"bytes: {total_bytes}")
    return sum(cont.values()) == len(res)


def main(argv):
    if argv in (["--selftest"], ["--selftest", "--filho-sem-recursao"]):
        return _autoteste(filho=len(argv) == 2)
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
    destino = _valor(argv, "--destino", os.getcwd())
    sources = _valor(argv, "--sources-dir") or tempfile.mkdtemp(prefix="fontes-sources-")
    r = resolver_c1(
        pares, _valor(argv, "--apt", "apt-get"), destino, sources, onda, build=build, base=base,
        espera=int(_valor(argv, "--espera", "30")), tentativas=int(_valor(argv, "--tentativas", "3")),
        tempo_limite=int(_valor(argv, "--tempo-limite", "240")), paralelo=int(_valor(argv, "--paralelo", "4")),
        prazo=int(_valor(argv, "--prazo", "3600")),
        saida=lambda linha: print(linha, flush=True),
    )
    soma_bate = _resumo(r, argv, destino)
    if r["falhas"]:
        detalhe = "; ".join(f"{p} ({r['motivos'].get(p) or 'sem motivo'})" for p in r["falhas"])
        print("FALHOU: pares sem fonte nas passadas: " + detalhe, file=sys.stderr, flush=True)
        return 1
    if not soma_bate:
        print("FALHOU: V + A + B1 + B2 difere do total resolvido (GL-40)", file=sys.stderr)
        return 1
    if len(r["resolvidos"]) != r["total"] or r["total"] == 0:
        print(f"FALHOU: resolvidos {len(r['resolvidos'])} de {r['total']} (exige N == M > 0, GL-40)", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
