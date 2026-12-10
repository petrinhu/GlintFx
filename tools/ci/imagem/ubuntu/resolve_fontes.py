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


def _preparar(sources_dir, carimbo, apt, espera, tentativas, tempo_limite=600):
    """Grava o deb-src do carimbo e roda apt update, com novas tentativas e limite de tempo. True se fechou."""
    (Path(sources_dir) / NOME_SRC).write_text(DEB_SRC.format(carimbo=carimbo), encoding="utf-8")
    for t in range(tentativas):
        try:
            if subprocess.run([apt, "-o", "Acquire::Retries=5", "update"], timeout=tempo_limite).returncode == 0:
                return True
        except subprocess.TimeoutExpired:
            pass
        if t < tentativas - 1:
            time.sleep(espera)
    return False


def _arquivos_do_par(par, destino):
    """Arquivos de fonte do par na copia: nome_versao(.|-)*, com a versao sem epoca."""
    nome, versao = par.split("=", 1)
    sem_epoca = versao.split(":", 1)[-1]
    prefixo = f"{nome}_{sem_epoca}"
    return sorted(f for f in os.listdir(destino)
                  if f.startswith(prefixo) and len(f) > len(prefixo) and f[len(prefixo)] in ".-")


def _tentar_par(par, apt, destino, tentativas, espera, tempo_limite, prazo):
    """Baixa o fonte de um par. Devolve (arquivos, motivo): arquivos None se nenhuma tentativa serviu.
    Cada tentativa tem tempo limite; o prazo total (instante monotonic) corta as tentativas restantes."""
    motivo = "sem tentativa"
    for t in range(tentativas):
        if time.monotonic() >= prazo:
            return None, "prazo total esgotado antes desta tentativa"
        try:
            rc = subprocess.run(
                [apt, "-o", "Acquire::Retries=5", "source", "--download-only", par],
                cwd=destino, timeout=tempo_limite,
            ).returncode
        except subprocess.TimeoutExpired:
            rc, motivo = None, f"tempo limite de {tempo_limite}s na tentativa {t + 1}"
        else:
            if rc == 0:
                arquivos = _arquivos_do_par(par, destino)
                if arquivos:
                    return arquivos, ""
                motivo = "apt terminou sem arquivo de fonte"
            else:
                motivo = f"apt source saiu com rc {rc} na tentativa {t + 1}"
        if t < tentativas - 1:
            time.sleep(espera)
    return None, motivo


def _escrever_manifesto(destino, resolvidos):
    linhas = ["# par carimbo sha256 arquivo (gerado por resolve_fontes.py)"]
    for par in sorted(resolvidos):
        _, carimbo, arquivos = resolvidos[par]
        for arq in arquivos:
            linhas.append(f"{par} {carimbo} {_sha256(os.path.join(destino, arq))} {arq}")
    (Path(destino) / MANIFESTO).write_text("\n".join(linhas) + "\n", encoding="utf-8")


def resolver_c1(pares, apt, destino, sources_dir, onda, build=None, base=None, espera=30, tentativas=3,
                tempo_limite=240, paralelo=4, prazo=3600, saida=None):
    """Baixa o fonte de cada par pelas passadas (A, B1, B2), em paralelo, grava MANIFESTO.txt em destino.
    tempo_limite: segundos por tentativa de um par. prazo: segundos para a rodada inteira (depois disso,
    o que faltar reprova com motivo). saida: funcao que recebe cada linha de progresso (None: silencioso).
    Devolve {resolvidos: {par: (passada, carimbo, [arquivos])}, falhas: [par], motivos: {par: motivo}, total: M}."""
    unicos = sorted({p.strip() for p in pares if p.strip()})
    limite = time.monotonic() + prazo
    resolvidos, motivos = {}, {}
    pendentes = list(unicos)
    passadas = [("A", onda)]
    if build:
        passadas.append(("B1", build))
    if base:
        passadas.append(("B2", base))
    for passada, carimbo in passadas:
        if not pendentes:
            break
        if not _preparar(sources_dir, carimbo, apt, espera, tentativas):
            for par in pendentes:
                motivos[par] = f"apt update do snapshot {carimbo} falhou"
            continue
        faltaram = []
        with ThreadPoolExecutor(max_workers=max(1, paralelo)) as pool:
            feitos = {pool.submit(_tentar_par, par, apt, destino, tentativas, espera, tempo_limite, limite): par
                      for par in pendentes}
            for k, futuro in enumerate(as_completed(feitos), start=1):
                par = feitos[futuro]
                arquivos, motivo = futuro.result()
                if arquivos is None:
                    faltaram.append(par)
                    motivos[par] = motivo
                    estado = f"falhou: {motivo}"
                else:
                    resolvidos[par] = (passada, carimbo, arquivos)
                    motivos.pop(par, None)
                    estado = "ok"
                if saida:
                    saida(f"fonte {k} de {len(pendentes)} na passada {passada}: {par} {estado}")
        pendentes = sorted(faltaram)
    _escrever_manifesto(destino, resolvidos)
    return {"resolvidos": resolvidos, "falhas": sorted(pendentes),
            "motivos": {p: motivos.get(p, "") for p in pendentes}, "total": len(unicos)}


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
import json, os, sys, urllib.request
cfg = json.load(open(os.environ["FAKE_CFG"]))
args = sys.argv[1:]
if "update" in args:
    sys.exit(0)
par = args[args.index("source") + 2]
nome, versao = par.split("=")
modo = cfg["modos"].get(nome, "ok")
try:
    urllib.request.urlopen(cfg["base"] + "/" + modo + "/" + nome, timeout=60).read()
except Exception as exc:
    print("rede: " + str(exc), file=sys.stderr)
    sys.exit(1)
open(nome + "_" + versao + ".dsc", "w").write("dsc " + nome)
open(nome + "_" + versao + ".orig.tar.xz", "w").write("tar " + nome)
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

    def ambiente(tmp, mapa, falha_uma_vez=()):
        """Apt falso: resolve o par so' se o carimbo ativo (o da URIs do deb-src) estiver em mapa."""
        raiz = Path(tmp)
        apt = raiz / "apt-falso"
        cfg = raiz / "cfg.json"
        sources = raiz / "src"
        sources.mkdir(exist_ok=True)
        dest = raiz / "copia"
        dest.mkdir(exist_ok=True)
        apt.write_text(
            "#!" + sys.executable + "\n"
            "import json, os, sys\n"
            "cfg = json.load(open(os.environ['FAKE_CFG']))\n"
            "args = sys.argv[1:]\n"
            "if 'update' in args:\n"
            "    sys.exit(0)\n"
            "par = args[args.index('source') + 2]\n"
            "nome, versao = par.split('=')\n"
            "c = os.path.join(cfg['dir'], 't-' + nome)\n"
            "n = int(open(c).read()) + 1 if os.path.exists(c) else 1\n"
            "open(c, 'w').write(str(n))\n"
            "if nome in cfg['falha_uma_vez'] and n == 1:\n"
            "    sys.exit(1)\n"
            "ativo = ''\n"
            "for linha in open(cfg['sources']):\n"
            "    if linha.startswith('URIs:'):\n"
            "        ativo = linha.split('/ubuntu/')[1].strip().strip('/')\n"
            "if ativo not in cfg['mapa'].get(nome, []):\n"
            "    sys.exit(1)\n"
            "open(nome + '_' + versao + '.dsc', 'w').write('dsc ' + nome)\n"
            "open(nome + '_' + versao + '.orig.tar.xz', 'w').write('tar ' + nome)\n"
            "sys.exit(0)\n",
            encoding="utf-8",
        )
        apt.chmod(0o755)
        cfg.write_text(json.dumps({"dir": str(raiz), "sources": str(sources / NOME_SRC),
                                   "mapa": mapa, "falha_uma_vez": list(falha_uma_vez)}), encoding="utf-8")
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
