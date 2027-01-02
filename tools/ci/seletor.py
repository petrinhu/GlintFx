#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# seletor.py - seletor unico do espelho local (tools/preci.sh) e do CI (EFIC-SELETOR, lote de eficacia,
# D-W8-1231). Decide, a partir do que a mudanca tocou, quais testes e quais unidades de lint rodam. So
# biblioteca padrao (GL-07 do projeto).
#
# Dois subcomandos:
#   classificar --raiz <dir> (--base <rev> [--head <rev>] | --arvore) [--saida <arq>]
#       Classifica cada caminho tocado numa tabela fechada (C1 a C6) e decide o modo:
#       completo, subconjunto ou texto-sem-leitor. Imprime e grava um JSON.
#   resolver --mudancas <json> --build <dir> --saida-testes <arq> --saida-lint <arq>
#            [--ctest-json <arq> | --sem-inventario] [--raiz <dir>]
#       Lê o inventario de testes (ctest --show-only=json-v1) e o codemodel da CMake File API do diretorio
#       de construcao, e escreve a lista de testes e a de unidades de lint. A raiz efetiva e' --raiz, se dado,
#       senao o campo `raiz` do JSON (que e' da maquina que classificou); ela tem de ser a raiz do git (E1-fix2).
#
# Codigos de saida: 0 ok; 1 subconjunto sem teste nem lint (resolver, GL-40 do projeto) e so isso; 2 falha de
# guarda ou de insumo (conferencia de varredura, linha orfa, lista malformada, raiz errada, git, arquivo de
# entrada ilegivel ou qualquer outra excecao). Nenhuma falha vira "pulado" em silencio.
#
# Regras que o CI e o espelho dependem, todas nesta tabela e nao espalhadas:
#   - toda leitura do git sai com -z, porque nome com acento ou espaco vem entre aspas sem -z;
#   - as tabelas (lista de varreduras, busca de leitor) leem a ARVORE DE TRABALHO de --raiz, nao o <head>;
#   - base inexistente ou nao ancestral do head da completo com motivo, nunca erro.

import argparse
import fnmatch
import json
import os
import re
import subprocess
import sys

LISTA_REL = "tools/ci/varreduras-de-arvore.txt"

# Primitivas de varredura de arvore. Um script rastreado sob tests/ ou tools/ que as contenha precisa de ao
# menos uma linha em LISTA_REL. Casa prosa tambem ("find " em comentario): e de proposito, o custo e uma linha.
# Forma em texto (git ls-files, os.walk, ...) e forma em lista de argumentos (["git", ..., "ls-files"],
# ["find", ...], os.scandir, os.listdir, .iterdir(). A lista de argumentos e' a que um script em Python usa para
# chamar o git por subprocess, e o texto "git ls-files" nao aparece nela: por isso as duas formas.
PRIMITIVAS = re.compile(
    r"git ls-files|git grep|os\.walk|rglob|glob\.glob|\.glob\(|Get-ChildItem|find |os\.scandir|os\.listdir|\.iterdir\("
    r"|[\"']git[\"'][^\n\]]*[\"'](?:ls-files|ls-tree|grep|status)[\"']"
    r"|[\"']find[\"']"
)

# Arquivos que a conferencia embutida le: scripts e CMake, que sao o que escreve varredura.
CONFERIDOS_SUFIXOS = (".py", ".sh", ".ps1", ".cmake")

# Arquivos que contam como leitores de texto (citacao exata do caminho ou do nome do arquivo).
LEITORES_PREFIXOS = ("tests/", "tools/", "cmake/", ".github/")

CLASSES = (
    # (classe, nome, completo?)
    ("C1", "estrutura", True),
    ("C2", "biblioteca", False),
    ("C3", "teste compilado", False),
    ("C4", "script", False),
    ("C4b", "dado de teste", True),
    ("C5", "texto e dado", False),
    ("C6", "desconhecido", True),
)
COMPLETA = {classe for classe, _nome, completo in CLASSES if completo}

# Textos normativos da raiz (decisao do CTO sobre a mudanca so' de lei, decisao-cto.md secao 1). So' para estes,
# citacao em prosa nao conta como leitura: o nome tem de aparecer em forma de caminho. Limite declarado: um script
# que passe o nome nu numa lista de argumentos (`for f in GODS_LAWS.md CLAUDE.md`) nao e' pego; o leitor real
# recebe o caminho pelo add_test (`${...}/GODS_LAWS.md`), que e' pego, e o varredor da arvore tem linha na lista.
NORMATIVOS = ("GODS_LAWS.md", "CLAUDE.md")


def _forma_de_caminho(texto, nome):
    """O nome aparece em forma de caminho? Duas formas: (1) o nome fecha a linha, depois de '/' ou '=' ou no
    inicio da linha, sem espaco antes (`"$R"/GODS_LAWS.md`); (2) vem precedido de aspas, '/', '=', espaco ou inicio
    de linha, e seguido de aspas, crase, ')', ']', de um apostrofo que nao e' possessivo (`'` sem letra depois),
    ou de espaco seguido de '|', ';', '&', '>', '<' ou '\\'. Prosa como `GODS_LAWS.md GL-26`, `(GODS_LAWS.md` no
    fim da linha, e `CLAUDE.md's own` nao casam."""
    nome_re = re.escape(nome)
    padrao = (r"(?:(?<=[/=])|^)" + nome_re + r"[ \t]*$"
              + r"|(?:(?<=[\"'`/=\s])|^)" + nome_re
              + r"(?=[\"`)\]]|'(?![A-Za-z])|[ \t]+[|;&<>\\])")
    return re.search(padrao, texto, re.MULTILINE) is not None


# Caracteres de um caminho no texto (CI-TEXTO-LEVE, conserto A1 do plano-ci-texto.md).
TOKEN_CAMINHO = re.compile(r"[A-Za-z0-9_.\-/]")


def _cita_por_token(caminho, nome, texto, rastreados):
    """Nao normativo: cada ocorrencia do nome conta, salvo se o token que ela termina escreve um diretorio e nomeia
    OUTRO arquivo rastreado. O token e' a sequencia de [A-Za-z0-9_.-/] que termina no nome, sem './' e '/' do comeco. O caractere
    depois do nome tem de ficar fora do token, ou ser '.' (fim de frase). Nome solto continua contando."""
    i = texto.find(nome)
    while i >= 0:
        a = i
        while a > 0 and TOKEN_CAMINHO.match(texto[a - 1]):
            a -= 1
        fim = i + len(nome)
        depois_ok = fim >= len(texto) or not TOKEN_CAMINHO.match(texto[fim]) or texto[fim] == "."
        token = texto[a:fim]
        while token.startswith("./"):
            token = token[2:]
        token = token.lstrip("/")
        # So' deixa de contar o token que escreve um diretorio (tem '/') e nomeia OUTRO arquivo rastreado.
        outro = "/" in token and token != caminho and token in rastreados
        if depois_ok and not outro:
            return True
        i = texto.find(nome, i + 1)
    return False


def _cita_do_nome(caminho, nome, texto, rastreados):
    """O texto cita o caminho (ou o nome)? Para os normativos da raiz, so' em forma de caminho; para os demais, pelo
    token de caminho (_cita_por_token). `rastreados` e' o conjunto de arquivos rastreados do repositorio."""
    if caminho in NORMATIVOS:
        return _forma_de_caminho(texto, nome)
    return _cita_por_token(caminho, nome, texto, rastreados)


class Guarda(Exception):
    """Falha de guarda: sai com 2, com a mensagem, sem classificar."""


class SemAlvo(Exception):
    """Subconjunto sem teste nem unidade de lint: sai com 1 (GL-40 do projeto, nunca verde em silencio)."""


def _git(raiz, *args):
    proc = subprocess.run(["git", "-C", raiz, *args], capture_output=True)
    if proc.returncode != 0:
        raise Guarda(f"git {' '.join(args)} saiu {proc.returncode}: {proc.stderr.decode('utf-8', 'replace').strip()}")
    return proc.stdout


def _decode(raw):
    try:
        return raw.decode("utf-8")
    except UnicodeDecodeError as exc:
        raise Guarda(f"caminho que nao e UTF-8 valido: {raw!r} ({exc})")


def _rev_existe(raiz, rev):
    proc = subprocess.run(["git", "-C", raiz, "rev-parse", "--verify", "-q", rev + "^{commit}"], capture_output=True)
    return proc.returncode == 0


def _e_ancestral(raiz, base, head):
    proc = subprocess.run(["git", "-C", raiz, "merge-base", "--is-ancestor", base, head], capture_output=True)
    if proc.returncode == 0:
        return True
    if proc.returncode == 1:
        return False
    raise Guarda(f"git merge-base saiu {proc.returncode}: {proc.stderr.decode('utf-8', 'replace').strip()}")


def tracked(raiz):
    """Indexado e nao rastreado que nao e ignorado: o que a conferencia e a leitura de texto precisam ver."""
    bruto = _git(raiz, "ls-files", "-z", "--cached", "--others", "--exclude-standard")
    return sorted({_decode(p) for p in bruto.split(b"\0") if p})


def mudancas_arvore(raiz):
    """Indexado, nao indexado e nao rastreado (porcelain v1 com -z). Renomeacao ocupa dois campos NUL."""
    fields = _git(raiz, "status", "--porcelain=v1", "-z", "--untracked-files=all").split(b"\0")
    out = []
    i = 0
    while i < len(fields):
        field = fields[i]
        i += 1
        if not field:
            continue
        xy = field[:2]
        out.append(_decode(field[3:]))
        if xy[:1] in (b"R", b"C") or xy[1:2] in (b"R", b"C"):
            out.append(_decode(fields[i]))
            i += 1
    return out


def mudancas_base(raiz, base, head):
    """Caminhos de `git diff --name-status -M -z base head`. Renomeacao conta os dois caminhos."""
    fields = _git(raiz, "diff", "--name-status", "-M", "-z", base, head).split(b"\0")
    out = []
    i = 0
    while i < len(fields):
        status = fields[i]
        i += 1
        if not status:
            continue
        if status[:1] in (b"R", b"C"):
            out.append(_decode(fields[i]))
            out.append(_decode(fields[i + 1]))
            i += 2
        else:
            out.append(_decode(fields[i]))
            i += 1
    return out


def classe_de(caminho):
    """Primeira regra que casa vence. Tabela fechada: nova classe ou regra nova muda este arquivo, e so ele."""
    nome = caminho.rsplit("/", 1)[-1]
    if (caminho.startswith(".github/") and caminho.endswith(".md")
            and not caminho.startswith((".github/workflows/", ".github/actions/"))):
        return "C5", "C5: documento sob .github/ (.md fora de workflows e actions; CI-TEXTO-LEVE)"
    if (nome == "CMakeLists.txt" or caminho.endswith(".cmake")
            or caminho.startswith(("cmake/", ".github/", "tools/ci/", "tests/harness/", "tests/container/",
                                   "third_party/"))
            or caminho in ("tools/preci.sh", ".clang-format", ".clang-tidy")):
        return "C1", "C1: estrutura (CMake, .github, tools/ci, harness, container, third_party)"
    if caminho.startswith(("include/", "src/")):
        return "C2", "C2: biblioteca (include/, src/)"
    if caminho.startswith("tests/") and caminho.endswith((".cpp", ".hpp", ".h")):
        return "C3", "C3: teste compilado (.cpp/.hpp/.h sob tests/)"
    if caminho.startswith(("tests/", "tools/")) and caminho.endswith((".py", ".sh", ".ps1")):
        return "C4", "C4: script (.py/.sh/.ps1 sob tests/ ou tools/)"
    if caminho.startswith("tests/"):
        return "C4b", "C4b: dado de teste sob tests/ (completo: pode ser carregado pela pasta)"
    if caminho.endswith((".py", ".sh", ".ps1", ".cpp", ".hpp", ".h", ".cmake")):
        return "C6", "C6: codigo fora das pastas conhecidas (desconhecido)"
    return "C5", "C5: texto e dado fora de tests/"


def ler_varreduras(raiz, rastreados):
    """Le `<script> <glob>` por linha. Linha orfa (script que nao existe) e malformada saem com 2."""
    caminho = os.path.join(raiz, LISTA_REL)
    if not os.path.isfile(caminho):
        raise Guarda(f"lista de varreduras ausente: {LISTA_REL}")
    linhas = []
    with open(caminho, encoding="utf-8") as handle:
        for numero, bruto in enumerate(handle, 1):
            texto = bruto.strip()
            if not texto or texto.startswith("#"):
                continue
            partes = texto.split()
            if len(partes) != 2:
                raise Guarda(f"{LISTA_REL}:{numero}: linha malformada (esperado '<script> <glob>'): {texto!r}")
            script, glob = partes
            if script not in rastreados:
                raise Guarda(f"{LISTA_REL}:{numero}: linha orfa, o script {script!r} nao esta rastreado")
            linhas.append((script, glob))
    return linhas


def conferir_varreduras(raiz, rastreados, linhas):
    """Todo script sob tests/ ou tools/ com primitiva de varredura precisa de uma linha na lista."""
    declarados = {script for script, _glob in linhas}
    faltantes = []
    for caminho in rastreados:
        if not caminho.startswith(("tests/", "tools/")):
            continue
        if not (caminho.endswith(CONFERIDOS_SUFIXOS) or caminho.rsplit("/", 1)[-1] == "CMakeLists.txt"):
            continue
        if caminho in declarados:
            continue
        try:
            with open(os.path.join(raiz, caminho), encoding="utf-8", errors="replace") as handle:
                texto = handle.read()
        except OSError:
            continue
        if PRIMITIVAS.search(texto):
            faltantes.append(caminho)
    if faltantes:
        raise Guarda(
            "varredura de arvore sem linha em " + LISTA_REL + ": " + ", ".join(faltantes)
            + " (declare <script> <glob> para cada um; o seletor nao classifica com varredura nao declarada)"
        )


def ler_leitores_texto(raiz, rastreados):
    """Texto dos arquivos que podem citar outro caminho: sob tests/, tools/, cmake/, .github/ e CMakeLists.txt."""
    textos = {}
    for caminho in rastreados:
        if not (caminho.startswith(LEITORES_PREFIXOS) or caminho.rsplit("/", 1)[-1] == "CMakeLists.txt"):
            continue
        try:
            with open(os.path.join(raiz, caminho), "rb") as handle:
                textos[caminho] = handle.read()
        except OSError:
            continue
    return textos


def _texto_util(leitor, ctx):
    """Texto do leitor que sobra depois do que o papel dele nao executa: comentario C/C++ para Compilado; linha com
    '#' para Script e Orquestrador. Cacheado no contexto, uma vez por leitor."""
    cache = ctx.setdefault("util", {})
    if leitor not in cache:
        texto = ctx["bruto"][leitor].decode("utf-8", "replace")
        papel = papel_de(leitor)
        if papel == PAPEL_COMPILADO:
            texto = _sem_comentarios_cpp(texto)
        elif papel in (PAPEL_SCRIPT, PAPEL_ORQ):
            texto = "\n".join(ln for ln in texto.splitlines() if "#" not in ln)
        cache[leitor] = texto
    return cache[leitor]


def _cita_util(leitor, caminho, nome, ctx):
    """Um leitor cita o caminho (ou o nome) de forma que conta? CMake: so' numa invocacao (o lexer ja separou
    comentario). Os outros: no texto que sobra. Citacao so' em comentario nao e' leitor (decisao do CTO, N1)."""
    if papel_de(leitor) == PAPEL_CMAKE:
        return any(_cita_chamada(c, caminho, nome, ctx["rastreados"]) for c in ctx["cmake"][leitor]["chamadas"])
    return _cita_do_nome(caminho, nome, _texto_util(leitor, ctx), ctx["rastreados"])


def leitores_de(caminho, classe, textos, varreduras, ctx):
    """C4: os scripts que citam o nome do arquivo (um nivel). C5: quem cita o caminho ou o nome de forma que conta
    (ver _cita_util), e os scripts de varredura cujo glob casa o caminho. Sem nenhum, texto sem leitor."""
    nome = caminho.rsplit("/", 1)[-1]
    achados = []
    for leitor in sorted(textos):
        if leitor != caminho and _cita_util(leitor, caminho, nome, ctx):
            achados.append(leitor)
    if classe == "C5":
        for script, glob in varreduras:
            if fnmatch.fnmatchcase(caminho, glob) and script != caminho and script not in achados:
                achados.append(script)
    return sorted(set(achados))


# --- Rodada 3: papel do leitor e efeito (decisao do CTO, E1 rodada 3) ------------------------------------------
#
# Um leitor de p (um arquivo que cita p, ou que o varre por glob) tem um PAPEL, e o papel dá o EFEITO da citacao.
# A tabela e' esta, e tudo se decide no TEXTO, dentro do classificar, igual em todo sistema. O resolver so cruza
# nomes com o inventario.
#   CMake: lexer tira comentarios e respeita aspas e colchetes. Efeito pela invocacao que contem p.
#   Orquestrador (.github/, tools/preci.sh): linha com '#' nao conta; citacao e' leitor e nao seleciona teste.
#   Script (.py/.sh/.ps1 de C1 ou C4): seleciona os testes que citam o script (regra do CMake). Piso de dois niveis.
#   Compilado (.cpp/.hpp/.h de C1, C3, C6): comentarios C/C++ saem; citacao que sobra num literal ou no codigo: completo.
#   Dado (C4b e o resto de C1): consumidores do dado pelas regras do CMake e do Script, um nivel; sem consumidor: completo.
#   Codigo de fora (C6 nao compilado): completo.
# Texto fora de tests/ (C5 lido por outro texto): nao executa nada, nao seleciona e nao torna completo.

PAPEL_CMAKE = "CMake"
PAPEL_ORQ = "Orquestrador"
PAPEL_SCRIPT = "Script"
PAPEL_COMPILADO = "Compilado"
PAPEL_DADO = "Dado"
PAPEL_FORA = "Codigo de fora"
PAPEL_TEXTO = "Texto"


def papel_de(leitor):
    """Papel do leitor, pela tabela do CTO. Ordem: a primeira que casa vence."""
    cls = classe_de(leitor)[0]
    nome = leitor.rsplit("/", 1)[-1]
    if nome == "CMakeLists.txt" or leitor.endswith(".cmake") or leitor.startswith("cmake/"):
        return PAPEL_CMAKE
    if leitor.startswith(".github/") or leitor == "tools/preci.sh":
        return PAPEL_ORQ
    if cls in ("C1", "C4") and leitor.endswith((".py", ".sh", ".ps1")):
        return PAPEL_SCRIPT
    if leitor.endswith((".cpp", ".hpp", ".h")) and cls in ("C1", "C3", "C6"):
        return PAPEL_COMPILADO
    if cls == "C6":
        return PAPEL_FORA
    if cls in ("C4b", "C1"):
        return PAPEL_DADO
    return PAPEL_TEXTO


def cmake_chamadas(texto):
    """Invocacoes de nivel de comando de um arquivo CMake. Comentarios '#' e '#[[ ]]' saem; aspas e colchetes sao
    respeitados (um argumento entre aspas ou colchetes e' texto, nao codigo). Cada chamada: nome, linha, argumentos
    e o tipo de cada argumento ('q' aspas, 'b' colchetes, 'w' palavra nua, 'p' parentese aninhado)."""
    tokens = []
    i, n, linha = 0, len(texto), 1
    while i < n:
        c = texto[i]
        if c == "\n":
            linha += 1
            i += 1
            continue
        if c in " \t\r":
            i += 1
            continue
        if c == "#":
            m = re.match(r"#\[(=*)\[", texto[i:i + 80])
            if m:
                fim = "]" + m.group(1) + "]"
                j = texto.find(fim, i + m.end())
                j = n if j < 0 else j + len(fim)
                linha += texto.count("\n", i, j)
                i = j
                continue
            j = texto.find("\n", i)
            i = n if j < 0 else j
            continue
        if c in "()":
            tokens.append(("(" if c == "(" else ")", c, linha))
            i += 1
            continue
        if c == '"':
            j = i + 1
            buf = []
            while j < n and texto[j] != '"':
                if texto[j] == "\\" and j + 1 < n:
                    buf.append(texto[j:j + 2])
                    j += 2
                    continue
                buf.append(texto[j])
                j += 1
            tokens.append(("q", "".join(buf), linha))
            linha += texto.count("\n", i, j)
            i = j + 1
            continue
        m = re.match(r"\[(=*)\[", texto[i:i + 80])
        if m:
            fim = "]" + m.group(1) + "]"
            j = texto.find(fim, i + m.end())
            j = n if j < 0 else j
            tokens.append(("b", texto[i + m.end():j], linha))
            linha += texto.count("\n", i, j)
            i = n if j >= n else j + len(fim)
            continue
        m = re.match(r'[^\s()#"]+', texto[i:])
        palavra = m.group(0)
        tokens.append(("w", palavra, linha))
        i += len(palavra)
    chamadas = []
    k = 0
    while k < len(tokens):
        tipo, valor, ln = tokens[k]
        if tipo == "w" and k + 1 < len(tokens) and tokens[k + 1][0] == "(":
            args, kinds, prof = [], [], 0
            k += 2
            while k < len(tokens):
                tt, vv, _ = tokens[k]
                if tt == "(":
                    prof += 1
                    args.append("(")
                    kinds.append("p")
                elif tt == ")":
                    if prof == 0:
                        break
                    prof -= 1
                    args.append(")")
                    kinds.append("p")
                else:
                    args.append(vv)
                    kinds.append(tt)
                k += 1
            chamadas.append({"name": valor, "line": ln, "args": args, "kinds": kinds})
        k += 1
    return chamadas


def _sem_comentarios_cpp(texto):
    """Texto C/C++ com os comentarios trocados por espacos. Literais, raw strings e o separador 1'000 ficam."""
    out = []
    i, n = 0, len(texto)
    while i < n:
        c = texto[i]
        if texto.startswith("//", i):
            j = texto.find("\n", i)
            j = n if j < 0 else j
            out.append(" " * (j - i))
            i = j
            continue
        if texto.startswith("/*", i):
            j = texto.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r"[^\n]", " ", texto[i:j]))
            i = j
            continue
        if c == "R" and texto.startswith('R"', i) and (i == 0 or not (texto[i - 1].isalnum() or texto[i - 1] == "_")):
            m = re.match(r'R"([^()\\ \t\n]{0,16})\(', texto[i:i + 40])
            if m:
                fim = ")" + m.group(1) + '"'
                j = texto.find(fim, i + m.end())
                j = n if j < 0 else j + len(fim)
                out.append(texto[i:j])
                i = j
                continue
        if c == '"':
            j = i + 1
            while j < n and texto[j] != '"':
                j += 2 if texto[j] == "\\" else 1
            j = min(n, j + 1)
            out.append(texto[i:j])
            i = j
            continue
        if c == "'":
            prev = texto[i - 1] if i > 0 else ""
            nxt = texto[i + 1] if i + 1 < n else ""
            if prev.isalnum() and nxt.isalnum():  # separador de digito: 1'000
                out.append(c)
                i += 1
                continue
            j = i + 1
            while j < n and texto[j] != "'":
                j += 2 if texto[j] == "\\" else 1
            j = min(n, j + 1)
            out.append(texto[i:j])
            i = j
            continue
        out.append(c)
        i += 1
    return "".join(out)


def _vazio():
    return {"testes": set(), "alvos": set(), "completo": False, "motivos": []}


def _completo(motivo):
    e = _vazio()
    e["completo"] = True
    e["motivos"].append(motivo)
    return e


def _soma(a, b):
    a["testes"] |= b["testes"]
    a["alvos"] |= b["alvos"]
    a["completo"] = a["completo"] or b["completo"]
    a["motivos"] += b["motivos"]
    return a


def _cita_chamada(chamada, p, nome, rastreados):
    return any(_cita_do_nome(p, nome, a, rastreados) for a in chamada["args"])


def _efeito_chamada(c, p, nome, arquivo, chamadas, outros, rastreados, profundo=False):
    """Efeito de UMA invocacao de comando que cita p. Tabela do CTO: add_test, set_tests_properties, set_property(TEST),
    target_compile_definitions, message, option (texto de ajuda), set (com e sem CACHE). Qualquer outra: completo."""
    cmd = c["name"].lower()
    args, kinds = c["args"], c["kinds"]
    idx = [i for i, a in enumerate(args) if _cita_do_nome(p, nome, a, rastreados)]
    local = f"{arquivo}:{c['line']} {c['name']}"
    if cmd == "message":
        return _vazio()
    if cmd == "add_test":
        if "NAME" not in args or args.index("NAME") + 1 >= len(args):
            return _completo(f"{local}: add_test sem NAME literal")
        nome_teste = args[args.index("NAME") + 1]
        if "${" in nome_teste:
            return _completo(f"{local}: nome de teste com ${{}}")
        e = _vazio()
        e["testes"].add(nome_teste)
        return e
    if cmd == "set_tests_properties":
        if "PROPERTIES" not in args:
            return _completo(f"{local}: set_tests_properties sem PROPERTIES")
        fim = args.index("PROPERTIES")
        nomes = args[:fim]
        if not nomes or any("${" in x for x in nomes) or any(i < fim for i in idx):
            return _completo(f"{local}: nome com ${{}} ou citacao antes de PROPERTIES")
        e = _vazio()
        e["testes"] |= set(nomes)
        return e
    if cmd == "set_property":
        if args[:1] == ["TEST"] and "PROPERTY" in args:
            fim = args.index("PROPERTY")
            nomes = args[1:fim]
            if not nomes or any("${" in x for x in nomes):
                return _completo(f"{local}: nome de teste com ${{}}")
            e = _vazio()
            e["testes"] |= set(nomes)
            return e
        return _completo(f"{local}: set_property fora de TEST")
    if cmd == "target_compile_definitions":
        if not args or "${" in args[0] or any(i == 0 for i in idx):
            return _completo(f"{local}: alvo com ${{}} ou citacao no nome do alvo")
        e = _vazio()
        e["alvos"].add(args[0])
        return e
    if cmd == "option":
        if idx and all(i == 1 for i in idx):
            return _vazio()  # texto de ajuda de option()
        return _completo(f"{local}: citacao fora do texto de ajuda de option()")
    if cmd == "set":
        if not args:
            return _completo(f"{local}: set vazio")
        if "CACHE" in args:
            ci = args.index("CACHE")
            if idx and all(i == ci + 2 for i in idx):
                return _vazio()  # texto de ajuda de set(... CACHE)
            return _completo(f"{local}: citacao em set CACHE fora do texto de ajuda")
        if profundo:
            return _completo(f"{local}: segundo nivel de set (so um nivel e' seguido)")
        return _segue_variavel(args[0], c, arquivo, chamadas, outros, rastreados)
    return _completo(f"{local}: outra invocacao ({c['name']}) com a citacao de {p}")


def _segue_variavel(var, origem, arquivo, chamadas, outros, rastreados):
    """set(var ...) com a citacao no valor: segue cada ${var} do arquivo, um nivel. Completo se var aparece pelo nome
    sem ${} em outra invocacao, se aparece em outro arquivo CMake, ou se nao tem uso."""
    marca = "${" + var + "}"
    local = f"{arquivo}:{origem['line']} set({var})"
    for c2 in chamadas:
        if c2 is origem or (c2["name"].lower() == "set" and c2["args"][:1] == [var]):
            continue
        if any(k == "w" and a == var for a, k in zip(c2["args"], c2["kinds"])):
            return _completo(f"{local}: {var} sem ${{}} em {c2['name']} (linha {c2['line']})")
    for outro, texto in outros.items():
        if outro != arquivo and marca in texto:
            return _completo(f"{local}: {marca} tambem em {outro}")
    usos = [c2 for c2 in chamadas if c2 is not origem and any(marca in a for a in c2["args"])]
    if not usos:
        return _completo(f"{local}: {marca} sem uso")
    e = _vazio()
    for u in usos:
        _soma(e, _efeito_chamada(u, marca, marca, arquivo, chamadas, outros, rastreados, profundo=True))
    return e


def _efeito_arquivo_cmake(p, nome, arquivo, chamadas, outros, rastreados):
    """Efeito das invocacoes de um arquivo CMake que citam p (ou o nome). Comentario nao aparece aqui: nada."""
    e = _vazio()
    for c in chamadas:
        if _cita_chamada(c, p, nome, rastreados):
            _soma(e, _efeito_chamada(c, p, nome, arquivo, chamadas, outros, rastreados))
    return e


def _cita_em_cmake(p, nome, ctx):
    return any(_cita_chamada(c, p, nome, ctx["rastreados"]) for info in ctx["cmake"].values() for c in info["chamadas"])


def _efeito_cmake_todos(p, nome, ctx):
    e = _vazio()
    outros = {a: info["texto"] for a, info in ctx["cmake"].items()}
    for arquivo, info in ctx["cmake"].items():
        _soma(e, _efeito_arquivo_cmake(p, nome, arquivo, info["chamadas"], outros, ctx["rastreados"]))
    return e


def _testes_do_script(s, ctx):
    """Testes que citam o script s pela regra do CMake (um nivel, sem piso)."""
    return _efeito_cmake_todos(s, s.rsplit("/", 1)[-1], ctx)


def _efeito_script(s, ctx):
    """Efeito de um script que le ou varre: os testes que o citam. Piso de dois niveis: sem teste e fora do
    orquestrador, sobe um nivel (os scripts que citam o nome dele); se ainda nada, completo."""
    nome = s.rsplit("/", 1)[-1]
    e = _testes_do_script(s, ctx)
    if e["testes"] or e["alvos"] or e["completo"]:
        return e
    if nome.encode("utf-8") in ctx["orquestrador"]:
        return e  # o CI roda o script: nada a selecionar, sem piso
    for leitor, bruto in ctx["scripts"].items():
        if leitor != s and nome.encode("utf-8") in bruto:
            _soma(e, _testes_do_script(leitor, ctx))
    if e["testes"] or e["alvos"] or e["completo"]:
        return e
    return _completo(f"piso: {s} sem teste que o cite, fora do orquestrador e sem script que o cite")


def _efeito_dado(d, ctx):
    """Dado: consumidores pelas regras do CMake e do Script, um nivel. Sem consumidor: completo."""
    nome = d.rsplit("/", 1)[-1]
    e = _vazio()
    achou = False
    for arquivo, info in ctx["cmake"].items():
        if _cita_em_cmake(d, nome, {"cmake": {arquivo: info}, "rastreados": ctx["rastreados"]}):
            achou = True
    if achou:
        _soma(e, _efeito_cmake_todos(d, nome, ctx))
    for leitor, bruto in ctx["scripts"].items():
        if leitor != d and nome.encode("utf-8") in bruto:
            achou = True
            _soma(e, _testes_do_script(leitor, ctx))
    if not achou:
        return _completo(f"dado {d} sem consumidor")
    return e


def _efeito_compilado(bruto, p, nome, leitor, rastreados):
    """Compilado: citacao que sobra fora de comentario (literal ou codigo): completo. Comentario nao executa nada."""
    limpo = _sem_comentarios_cpp(bruto.decode("utf-8", "replace"))
    if _cita_do_nome(p, nome, limpo, rastreados):
        return _completo(f"{leitor}: citacao de {p} em literal ou codigo do compilado")
    return _vazio()


def efeito_do_leitor(p, nome, leitor, ctx):
    """Efeito de UM leitor sobre o caminho p, pelo papel dele (tabela do CTO)."""
    papel = papel_de(leitor)
    if papel == PAPEL_CMAKE:
        info = ctx["cmake"][leitor]
        return _efeito_arquivo_cmake(p, nome, leitor, info["chamadas"], {a: i["texto"] for a, i in ctx["cmake"].items()},
                                     ctx["rastreados"])
    if papel == PAPEL_SCRIPT:
        return _efeito_script(leitor, ctx)
    if papel == PAPEL_COMPILADO:
        return _efeito_compilado(ctx["bruto"][leitor], p, nome, leitor, ctx["rastreados"])
    if papel == PAPEL_DADO:
        return _efeito_dado(leitor, ctx)
    if papel == PAPEL_FORA:
        return _completo(f"{leitor}: codigo de fora, nao compilado")
    return _vazio()  # Orquestrador e Texto: nao selecionam teste


def contexto_de_leitura(textos):
    """Uma vez por classificacao: os arquivos CMake ja lexados, e os textos de orquestrador e de script."""
    ctx = {"cmake": {}, "orquestrador": b"", "scripts": {}, "bruto": textos}
    orq = []
    for arq, bruto in textos.items():
        papel = papel_de(arq)
        if papel == PAPEL_CMAKE:
            texto = bruto.decode("utf-8", "replace")
            ctx["cmake"][arq] = {"texto": texto, "chamadas": cmake_chamadas(texto)}
        elif papel == PAPEL_ORQ:
            orq.append(bruto)
        elif papel == PAPEL_SCRIPT:
            ctx["scripts"][arq] = bruto
    ctx["orquestrador"] = b"\n".join(orq)
    return ctx


def _resumo(e):
    return {"testes": sorted(e["testes"]), "alvos": sorted(e["alvos"]),
            "completo": e["completo"], "motivos": e["motivos"]}


def _entrada_c5_ou_c4(caminho, classe, ctx, textos, varreduras):
    """Efeito de um caminho C4 (o proprio script) ou C5 (lido por leitores), pela tabela do CTO."""
    nome = caminho.rsplit("/", 1)[-1]
    if classe == "C4":
        ef = _efeito_script(caminho, ctx)
        return ef, [{"leitor": caminho, "papel": PAPEL_SCRIPT, "efeito": _resumo(ef)}]
    ef = _vazio()
    registros = []
    if caminho == "TODO.md" and set(TESTES_DO_TODO) <= set(_add_tests_literais(ctx["cmake"])):
        ef["testes"] = set(TESTES_DO_TODO)
        return ef, [{"leitor": "tests/CMakeLists.txt", "papel": PAPEL_CMAKE, "efeito": _resumo(ef)}]
    for leitor in leitores_de(caminho, classe, textos, varreduras, ctx):
        e1 = efeito_do_leitor(caminho, nome, leitor, ctx)
        _soma(ef, e1)
        registros.append({"leitor": leitor, "papel": papel_de(leitor), "efeito": _resumo(e1)})
    return ef, registros



# so_texto (decisao-cto-D.md): so' texto, sem build. Um add_test de texto nao cita build, alvo ou gerador ($<), e
# ${CMAKE_COMMAND} so' entra no invólucro -P .../expect_exit_and_line.cmake.
PROIBIDOS_NO_TEXTO = ("TARGET_FILE", "_BINARY_DIR", "$<")
INVOLUCRO_TEXTO = "expect_exit_and_line.cmake"


def _add_test_de_texto(args):
    if any(p in a for a in args for p in PROIBIDOS_NO_TEXTO):
        return False
    if any("CMAKE_COMMAND" in a for a in args):
        return any(args[i] == "-P" and i + 1 < len(args) and args[i + 1].endswith(INVOLUCRO_TEXTO)
                   for i in range(len(args)))
    return True


def _add_tests_literais(cmake):
    """Name to argument lists of every add_test of the CMake files."""
    literais = {}
    for info in cmake.values():
        for c in info["chamadas"]:
            if c["name"].lower() == "add_test" and "NAME" in c["args"]:
                i = c["args"].index("NAME")
                if i + 1 < len(c["args"]):
                    literais.setdefault(c["args"][i + 1], []).append(c["args"])
    return literais


def _so_texto(modo, por_caminho, cmake):
    """(verdadeiro, motivo). Verdadeiro so' se o modo e' subconjunto, todo caminho e' texto (C5), nenhum alvo foi
    selecionado, e cada teste selecionado e' um add_test de nome literal cujos argumentos sao de texto."""
    if modo != "subconjunto":
        return False, f"modo {modo}: nao e' subconjunto"
    if any(e["classe"] != "C5" for e in por_caminho):
        return False, "ha caminho que nao e' texto (C1 a C4b ou C6)"
    if any(e["alvos"] for e in por_caminho):
        return False, "ha alvo do codemodel selecionado"
    nomes = sorted({t for e in por_caminho for t in e["testes"]})
    if not nomes:
        return False, "nenhum teste selecionado"
    literais = _add_tests_literais(cmake)
    for nome in nomes:
        if "${" in nome or nome not in literais:
            return False, f"{nome}: nome que nao e' add_test literal"
        if not all(_add_test_de_texto(args) for args in literais[nome]):
            return False, f"{nome}: add_test com build ou gerador nos argumentos"
    return True, f"{len(nomes)} teste(s) de texto, todos add_test literal, sem build"


# CI-TEXTO-LEVE (decisao do CTO, opcao c, parte 1): estas entradas alimentam o check_test_parity. Um pedido que as toca
# nao e' so' texto: o build, o conteiner e a paridade completa rodam.
ENTRADAS_DA_PARIDADE = ("tests/parity_aliases.txt", "tests/parity_exceptions.txt")

# The root TODO.md selects these text tests and nothing else (order of the leader, 27/12/2026). They are the tests that
# open the file (measured with strace over the text tests of the registry): the closed item of an exception, the wave,
# the table and the privacy search. A new test that reads TODO.md enters here.
TESTES_DO_TODO = (
    "check_wave_closure_coherence_test", "claim_citations_test", "header_doc_refs_test", "machine_paths_test",
    "measured_parity_textual_test", "noexcept_alloc_test", "parity_textual_test", "sibling_lists_test",
    "todo_dep_order_test", "todo_table_shape_test",
)


# Labels of tests/CMakeLists.txt that a subset may leave out. A selftest of a CI tool runs when a script changes (class
# C4) or in a complete run; every other tool file (CMake, .github, tools/ci, data under tests/) already gives completo.
ROTULO_FERRAMENTA = "ferramenta_ci"
ROTULO_SO_COMPLETA = "so_rodada_completa"


def _rotulos_fora(modo, por_caminho):
    """Labels left out of this run, joined by '|' (the form `ctest -LE` takes). Empty in every mode but subconjunto."""
    if modo != "subconjunto":
        return ""
    if any(e["classe"] == "C4" for e in por_caminho):
        return ROTULO_SO_COMPLETA
    return f"{ROTULO_SO_COMPLETA}|{ROTULO_FERRAMENTA}"


def _e_documento_do_lider(caminho):
    """Lista fechada do lider (GL-04, emenda de 11/12/2026): docs/**, CHANGELOG.md e README.md da raiz, e .md de
    .github fora de workflows e actions. Ampliar esta lista e' decisao do lider, nunca de agente."""
    if caminho.startswith("docs/") or caminho in ("CHANGELOG.md", "README.md"):
        return True
    return (caminho.startswith(".github/") and caminho.endswith(".md")
            and not caminho.startswith((".github/workflows/", ".github/actions/")))


def classificar(raiz, base, head, arvore, lista=None):
    """`lista`: caminhos ja conhecidos (tools/ci/ci_reuso.py), no lugar do diff de base ate head."""
    rastreados = tracked(raiz)
    varreduras = ler_varreduras(raiz, set(rastreados))
    conferir_varreduras(raiz, rastreados, varreduras)
    motivo_base = None
    if lista is not None:
        caminhos, origem, head_usado = list(lista), base, head
    elif arvore:
        caminhos = mudancas_arvore(raiz)
        origem = "arvore"
        head_usado = "arvore"
    else:
        origem = base
        head_usado = head
        if not _rev_existe(raiz, base):
            motivo_base = f"base ausente: {base} nao existe neste repositorio"
            caminhos = []
        elif not _rev_existe(raiz, head):
            raise Guarda(f"head inexistente: {head}")
        elif not _e_ancestral(raiz, base, head):
            motivo_base = f"base {base} nao e ancestral de {head}"
            caminhos = []
        else:
            caminhos = mudancas_base(raiz, base, head)
    caminhos = sorted(set(caminhos))
    textos = ler_leitores_texto(raiz, rastreados)
    por_caminho = []
    contagem = {classe: 0 for classe, _n, _c in CLASSES}
    ctx = contexto_de_leitura(textos)
    ctx["rastreados"] = frozenset(rastreados)
    for caminho in caminhos:
        classe, regra = classe_de(caminho)
        if classe in ("C4", "C5"):
            ef, registros = _entrada_c5_ou_c4(caminho, classe, ctx, textos, varreduras)
        else:
            ef, registros = _vazio(), []
        leitores = [r["leitor"] for r in registros] if classe == "C5" else []
        contagem[classe] += 1
        por_caminho.append({"caminho": caminho, "classe": classe, "regra": regra, "leitores": leitores,
                            "efeitos": registros, "completo": ef["completo"], "motivos": ef["motivos"],
                            "testes": sorted(ef["testes"]), "alvos": sorted(ef["alvos"])})
    contagem["total"] = len(caminhos)

    if motivo_base:
        modo, motivo = "completo", motivo_base
    elif not caminhos:
        modo, motivo = "completo", "zero caminhos tocados"
    else:
        completos = [e for e in por_caminho if e["classe"] in COMPLETA or e["completo"]]
        if completos:
            modo = "completo"
            partes = []
            for e in completos:
                if e["classe"] in COMPLETA:
                    partes.append(f"{e['caminho']} ({e['classe']})")
                else:
                    partes.append(f"{e['caminho']} (C5): " + " | ".join(e["motivos"]))
            motivo = "caminho completo: " + "; ".join(partes)
        elif all(e["classe"] == "C5" and not e["leitores"] for e in por_caminho):
            modo = "texto-sem-leitor"
            motivo = f"todo caminho e texto sem leitor ({len(por_caminho)} caminhos)"
        else:
            modo = "subconjunto"
            sem_leitor = sum(1 for e in por_caminho if e["classe"] == "C5" and not e["leitores"])
            motivo = f"{len(por_caminho)} caminhos; {sem_leitor} de texto sem leitor (nao selecionam teste)"

    so_texto, motivo_so_texto = _so_texto(modo, por_caminho, ctx["cmake"])
    tocadas = [c for c in caminhos if c in ENTRADAS_DA_PARIDADE]
    if so_texto and tocadas:
        so_texto = False
        motivo_so_texto = f"toca entrada da paridade ({', '.join(tocadas)}): so_texto desligado"
    return {
        "modo": modo,
        "motivo": motivo,
        "so_texto": so_texto,
        "motivo_so_texto": motivo_so_texto,
        "rotulos_fora": _rotulos_fora(modo, por_caminho),
        "so_documento": bool(so_texto and all(_e_documento_do_lider(c) for c in caminhos)),
        "base": origem,
        "head": head_usado,
        "raiz": os.path.abspath(raiz),
        "caminhos": caminhos,
        "por_caminho": por_caminho,
        "contagem": contagem,
    }


def cmd_classificar(args):
    if not args.arvore and not args.base:
        raise Guarda("classificar precisa de --base <rev> ou de --arvore")
    if args.arvore and args.base:
        raise Guarda("--base e --arvore sao excludentes")
    resultado = classificar(args.raiz, args.base, args.head or "HEAD", args.arvore)
    texto = json.dumps(resultado, ensure_ascii=False, indent=2)
    print(texto)
    if args.saida:
        with open(args.saida, "w", encoding="utf-8") as handle:
            handle.write(texto + "\n")
    print(f"seletor: modo {resultado['modo']}: {resultado['motivo']}", file=sys.stderr)
    return 0


# --- resolver ------------------------------------------------------------------------------------------------


def _inventario_testes(build, ctest_json):
    if ctest_json:
        with open(ctest_json, encoding="utf-8") as handle:
            dados = json.load(handle)
    else:
        proc = subprocess.run(["ctest", "--test-dir", build, "--show-only=json-v1"], capture_output=True)
        if proc.returncode != 0:
            raise Guarda(f"ctest --show-only=json-v1 saiu {proc.returncode}: {proc.stderr.decode('utf-8', 'replace')}")
        dados = json.loads(proc.stdout.decode("utf-8"))
    testes = []
    for teste in dados.get("tests", []):
        rotulos = {r for p in teste.get("properties", []) if p.get("name") == "LABELS" for r in p.get("value", [])}
        testes.append({"name": teste["name"], "command": [str(c) for c in teste.get("command", [])], "rotulos": rotulos})
    return testes


def _codemodel(build):
    """Alvos e fontes pela CMake File API (codemodel v2). A consulta e criada antes do configure, por quem chama.
    Devolve (alvos, geradas): `alvos` mapeia alvo -> fontes; `geradas` e' o conjunto das fontes que o codemodel marca
    com isGenerated (escritas por um gerador: existem so' depois do build, e saem da busca de include)."""
    reply = os.path.join(build, ".cmake", "api", "v1", "reply")
    if not os.path.isdir(reply):
        raise Guarda(f"sem resposta da File API em {reply}: crie .cmake/api/v1/query/codemodel-v2 antes do configure")
    indices = sorted(n for n in os.listdir(reply) if n.startswith("index-") and n.endswith(".json"))
    if not indices:
        raise Guarda(f"sem index-*.json em {reply}")
    with open(os.path.join(reply, indices[-1]), encoding="utf-8") as handle:
        indice = json.load(handle)
    cm_info = indice.get("reply", {}).get("codemodel-v2")
    if not cm_info:
        raise Guarda("a resposta da File API nao tem codemodel-v2")
    with open(os.path.join(reply, cm_info["jsonFile"]), encoding="utf-8") as handle:
        codemodel = json.load(handle)
    alvos = {}
    geradas = set()
    for configuracao in codemodel.get("configurations", []):
        for alvo in configuracao.get("targets", []):
            with open(os.path.join(reply, alvo["jsonFile"]), encoding="utf-8") as handle:
                corpo = json.load(handle)
            fontes = []
            for fonte in corpo.get("sources", []):
                caminho = fonte.get("path", "")
                if os.path.isabs(caminho):
                    continue  # fonte fora da arvore nao e caminho do repositorio
                caminho = caminho.replace(os.sep, "/")
                fontes.append(caminho)
                if fonte.get("isGenerated") is True:
                    geradas.add(caminho)
            alvos.setdefault(corpo["name"], set()).update(fontes)
    return alvos, geradas


def _cita(teste, caminho):
    return caminho in " ".join(teste["command"])


def _le_a_build(teste, alvos, build):
    """F2 (plano w9b 3.2, item 1): o teste le a arvore de build quando algum argumento do comando (do segundo
    em diante) cita o diretorio que o resolver recebe em --build. Teste sem 'command' e sem alvo compilado nao se
    verifica por argumento: conta como leitor (errar para mais custa um build; errar para menos e' o defeito).
    Teste sem 'command' que e' alvo compilado ja liga o build pela propria compilacao."""
    if not teste["command"]:
        return _alvo_do_teste(teste) not in alvos
    padrao = re.compile(re.escape(build) + r"(?![-\w])")
    return any(padrao.search(arg) for arg in teste["command"][1:])


def _alvo_do_teste(teste):
    """Alvo do CMake que o teste executa. O ctest --show-only=json-v1 so traz 'command' em parte dos testes (no
    ctest real, 197 de 405 nao trazem): nesses, o teste leva o nome do alvo (glintfx_add_test), e e' esse o nome."""
    if teste["command"]:
        return os.path.basename(teste["command"][0])
    return teste["name"]


def _testes_de_fonte(testes, alvos, caminho):
    """Nomes dos testes cujo alvo tem `caminho` entre as fontes do codemodel (ou cujo comando o cita)."""
    nomes = set()
    for teste in testes:
        if caminho in alvos.get(_alvo_do_teste(teste), set()) or _cita(teste, caminho):
            nomes.add(teste["name"])
    return nomes


def _includers(raiz, unidades, cabecalho, geradas=frozenset()):
    """Unidades .cpp que incluem o cabecalho, por sufixo do caminho do include (sem include/ nem src/). Unidade
    gerada (isGenerated) sai da busca: não existe antes do build. Unidade não gerada que não abre é falha de guarda
    (E1-fix2), nunca um `continue` silencioso."""
    chave = cabecalho.split("/", 1)[1] if cabecalho.startswith(("include/", "src/")) else cabecalho
    padrao = re.compile(r'^[ \t]*#[ \t]*include[ \t]*[<"]([^>"]+)[>"]', re.MULTILINE)
    achados = []
    for unidade in sorted(unidades):
        if unidade in geradas:
            continue
        try:
            with open(os.path.join(raiz, unidade), encoding="utf-8", errors="replace") as handle:
                texto = handle.read()
        except OSError as exc:
            raise Guarda(f"unidade do codemodel {unidade!r} nao abre em {raiz} ({exc.strerror}) e nao e' gerada: "
                         "o codemodel e a arvore nao batem")
        for incluido in padrao.findall(texto):
            # casa nos dois sentidos: o include e' relativo ao arquivo que inclui ("x_helper.hpp" para
            # tests/x_helper.hpp) ou ao caminho do include ("glintfx/core/x.hpp" para include/glintfx/core/x.hpp)
            if incluido == chave or incluido.endswith("/" + chave) or chave.endswith("/" + incluido):
                achados.append(unidade)
                break
    return achados


# Sensibilidade a maiusculas e' fato do ambiente: o NTFS (Windows) preserva a caixa mas nao a distingue, e o Unix
# distingue. Por isso a raiz do git e a raiz do JSON passam pelo mesmo normcase(realpath) antes da igualdade; no
# Unix normcase e' identidade, e nos dois a comparacao fica igual em qualquer maquina.
def _norma_caminho(caminho):
    return os.path.normcase(os.path.realpath(caminho))


def _conferir_raiz(raiz):
    """E1-fix2 (b): a raiz efetiva tem de ser a raiz do git. Raiz de outra maquina (o campo `raiz` do JSON) ou uma
    subpasta do repositorio viram Guarda, antes de qualquer leitura. Usa o proprio git, sem _git: a mensagem e' a
    da guarda, e nao a da falha do git."""
    if not os.path.isdir(raiz):
        raise Guarda(f"raiz {raiz} nao e a raiz do repositorio (passe --raiz): o diretorio nao existe")
    proc = subprocess.run(["git", "-C", raiz, "rev-parse", "--show-toplevel"], capture_output=True)
    if proc.returncode != 0:
        raise Guarda(f"raiz {raiz} nao e a raiz do repositorio (passe --raiz): git nao acha repositorio aqui")
    topo = proc.stdout.decode("utf-8", "replace").strip()
    if _norma_caminho(topo) != _norma_caminho(raiz):
        raise Guarda(f"raiz {raiz} nao e a raiz do repositorio (passe --raiz); a raiz do repositorio e {topo}")


def resolver(mudancas, build, ctest_json, raiz, sem_inventario=False):
    """Devolve (testes, lint, total, precisa_build, ausentes, geradas_fora). `ausentes` são os nomes que a
    classificação selecionou e que não estão no inventário do ctest (E1-fix2 d); não é falha, mas é contado.
    `sem_inventario` (D-WP1-0406, só o passo de lint): não lê o inventário, seleciona zero testes e não conta ausentes."""
    _conferir_raiz(raiz)
    if sem_inventario:
        testes = []
    else:
        testes = _inventario_testes(build, ctest_json)
        if not testes:
            raise Guarda("inventario vazio: o ctest --show-only=json-v1 nao traz nenhum teste (GL-40 do projeto)")
    alvos, geradas = _codemodel(build)
    todas_fontes = set().union(*alvos.values()) if alvos else set()
    unidades_cpp = sorted(f for f in todas_fontes if f.endswith(".cpp"))
    geradas_fora = sorted(f for f in unidades_cpp if f in geradas)
    nomes = {t["name"] for t in testes}
    modo = mudancas["modo"]
    ausentes = set()

    if modo == "completo":
        selecionados = set(nomes)
        # E1-fix1 (ordem do CTO): o completo leva todas as unidades .cpp do codemodel, o mesmo universo do stage_tidy
        lint = list(unidades_cpp)
        precisa_build = True
    elif modo == "texto-sem-leitor":
        selecionados, lint, precisa_build = set(), [], False
    else:
        selecionados, lint = set(), set()
        precisa_build = False
        for entrada in mudancas["por_caminho"]:
            caminho, classe = entrada["caminho"], entrada["classe"]
            leitores = set(entrada.get("leitores", []))
            if classe == "C2":
                precisa_build = True
                selecionados |= nomes
                if caminho.endswith(".cpp"):
                    lint.add(caminho)
                elif caminho.endswith((".hpp", ".h")):
                    lint.update(_includers(raiz, unidades_cpp, caminho, geradas))
            elif classe == "C3":
                precisa_build = True
                # E1-fix1: .cpp de teste entra na lista de lint; cabecalho de teste põe as unidades que o incluem
                if caminho.endswith(".cpp"):
                    lint.add(caminho)
                elif caminho.endswith((".hpp", ".h")):
                    lint.update(_includers(raiz, unidades_cpp, caminho, geradas))
                for teste in testes:
                    alvo = _alvo_do_teste(teste)
                    if caminho in alvos.get(alvo, set()) or _cita(teste, caminho):
                        selecionados.add(teste["name"])
            elif classe in ("C4", "C5"):
                # o efeito ja foi decidido no classificar (tabela do CTO): aqui so cruza nomes com o inventario
                selecionados |= {nome for nome in entrada.get("testes", []) if nome in nomes}
                if not sem_inventario:
                    ausentes |= {nome for nome in entrada.get("testes", []) if nome not in nomes}
                for alvo in entrada.get("alvos", []):
                    selecionados |= {t["name"] for t in testes if _alvo_do_teste(t) == alvo}
        fora = set(filter(None, mudancas.get("rotulos_fora", "").split("|")))
        if any(e["classe"] == "C4" for e in mudancas["por_caminho"]):
            selecionados |= {t["name"] for t in testes if ROTULO_FERRAMENTA in t["rotulos"]}
        selecionados -= {t["name"] for t in testes if t["rotulos"] & fora}
        if not selecionados and not lint:
            erro = SemAlvo("subconjunto sem teste nem unidade de lint: a classificacao disse que havia o que conferir "
                           "(GL-40 do projeto)")
            erro.ausentes = sorted(ausentes)
            erro.geradas_fora = geradas_fora
            raise erro
    if any(_alvo_do_teste(t) in alvos for t in testes if t["name"] in selecionados):
        precisa_build = True  # teste compilado selecionado liga o build
    escolhidos = [t for t in testes if t["name"] in selecionados]
    leitores = [t["name"] for t in escolhidos if _le_a_build(t, alvos, os.path.abspath(build))]
    if leitores:
        precisa_build = True  # F2: teste selecionado que le a arvore de build liga o build, compilado ou nao
    if mudancas.get("so_texto") is True:
        # Decisao do CTO (opcao i): teste compilado selecionado contradiz o so_texto e sai com 2 (GL-40, item 2).
        # Teste que so' le o build desliga o so_texto: precisa_build ja' esta' ligado acima, e o cmd_resolver avisa.
        compilados = sorted(t["name"] for t in escolhidos if _alvo_do_teste(t) in alvos)
        if compilados:
            raise Guarda(f"so_texto contradito: o classificar disse so' texto, mas o inventario tem teste compilado "
                         f"({compilados}) (GL-40, item 2)")
    lista_testes = sorted(selecionados)
    lista_lint = sorted(lint)
    return lista_testes, lista_lint, len(nomes), precisa_build, sorted(ausentes), geradas_fora, leitores, len(escolhidos)


def _linhas_contagem(ausentes, geradas_fora, sem_inventario=False):
    """E1-fix2 (d) e (c): as contagens que o rc 0 e o rc 1 mostram, sempre, para que nada saia calado.
    Sem inventario (D-WP1-0406), os ausentes nao existem: a linha diz 'nao aplicavel', nunca 0 calado."""
    if sem_inventario:
        ausentes_linha = "seletor: ausentes deste inventario: nao aplicavel"
    else:
        nomes = f" ({', '.join(ausentes)})" if ausentes else ""
        ausentes_linha = f"seletor: ausentes deste inventario: {len(ausentes)}{nomes}"
    return [ausentes_linha,
            f"seletor: geradas fora da busca de include: {len(geradas_fora)}"]


def cmd_resolver(args):
    sem = args.sem_inventario
    if sem and args.ctest_json:
        print("seletor: --sem-inventario nao se combina com --ctest-json (D-WP1-0406)", file=sys.stderr)
        return 2
    with open(args.mudancas, encoding="utf-8") as handle:
        mudancas = json.load(handle)
    raiz = args.raiz or mudancas["raiz"]
    try:
        testes, lint, total, precisa_build, ausentes, geradas_fora, leitores, escolhidos = resolver(
            mudancas, args.build, args.ctest_json, raiz, sem_inventario=sem)
    except SemAlvo as exc:
        print(f"seletor: {exc}", file=sys.stderr)
        for linha in _linhas_contagem(exc.ausentes, exc.geradas_fora, sem):
            print(linha, file=sys.stderr)
        return 1
    with open(args.saida_testes, "w", encoding="utf-8") as handle:
        handle.write("".join(f"{nome}\n" for nome in testes))
    with open(args.saida_lint, "w", encoding="utf-8") as handle:
        handle.write("".join(f"{caminho}\n" for caminho in lint))
    if sem:
        print("seletor: inventario de testes: nao lido (modo lint)")
        print(f"seletor: {len(lint)} arquivos para lint; precisa de build: {'sim' if precisa_build else 'nao'}")
    else:
        print(f"seletor: {len(testes)} testes de {total} no inventario; {len(lint)} arquivos para lint; "
              f"precisa de build: {'sim' if precisa_build else 'nao'}")
        print(f"seletor: leitores do build: {len(leitores)} de {escolhidos} testes selecionados; "
              f"inventario examinado: {total} testes")
    if mudancas.get("so_texto") is True and leitores:
        print(f"seletor: so_texto desligado: teste(s) que leem o build {leitores}; o build roda (precisa de build: sim)")
    so_texto_efetivo = mudancas.get("so_texto") is True and not leitores
    print(f"seletor: so_texto efetivo: {'sim' if so_texto_efetivo else 'nao'}")
    for linha in _linhas_contagem(ausentes, geradas_fora, sem):
        print(linha)
    print(f"seletor: rotulos fora desta rodada: {mudancas.get('rotulos_fora') or 'nenhum'}")
    return 0


def main(argv=None):
    parser = argparse.ArgumentParser(description="seletor unico do espelho e do CI (EFIC-SELETOR)")
    sub = parser.add_subparsers(dest="comando", required=True)

    p_class = sub.add_parser("classificar", help="classifica os caminhos tocados e decide o modo")
    p_class.add_argument("--raiz", required=True)
    p_class.add_argument("--base")
    p_class.add_argument("--head")
    p_class.add_argument("--arvore", action="store_true")
    p_class.add_argument("--saida")
    p_class.set_defaults(func=cmd_classificar)

    p_res = sub.add_parser("resolver", help="escreve a lista de testes e a de lint")
    p_res.add_argument("--mudancas", required=True)
    p_res.add_argument("--build", required=True)
    p_res.add_argument("--saida-testes", required=True)
    p_res.add_argument("--saida-lint", required=True)
    p_res.add_argument("--ctest-json")
    p_res.add_argument("--sem-inventario", action="store_true",
                       help="so' o lint: nao le o inventario de testes; nao se combina com --ctest-json (D-WP1-0406)")
    p_res.add_argument("--raiz", help="raiz do repositorio; vence o campo `raiz` do JSON (E1-fix2)")
    p_res.set_defaults(func=cmd_resolver)

    args = parser.parse_args(argv)
    try:
        return args.func(args)
    except SemAlvo as exc:
        print(f"seletor: {exc}", file=sys.stderr)
        return 1
    except Guarda as exc:
        print(f"seletor: FALHOU - {exc}", file=sys.stderr)
        return 2
    except Exception as exc:  # E1-fix2 (e): qualquer outra excecao e' insumo ruim, nunca o rc 1 do SemAlvo
        print(f"seletor: FALHOU - {type(exc).__name__}: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
