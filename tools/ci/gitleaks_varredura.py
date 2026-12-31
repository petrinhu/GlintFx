#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# gitleaks_varredura.py - a busca de segredo do trabalho `gitleaks` do CI (GODS_LAWS.md GL-23, portao 4, e GL-40).
# Mora aqui, e nao no ci.yml, para o autoteste (tests/tools/gitleaks_varredura_selftest.py) rodar o mesmo comando que
# o portao roda. So biblioteca padrao (GL-07 do projeto).
#
# Alcance (decisao do lider, 27/12/2026): no PR, so os commits dele (base..cabeca); fora do PR, o historico do commit
# enviado. Nunca os outros ramos. O valor sai oculto (--redact). --remerge-diff: sem ele o git log nao mostra o que foi
# escrito dentro do proprio commit de mescla. Nao alcanca mescla de 3 ou mais pais. .gitleaksignore suprime por
# fingerprint de commit, nunca por termo generico.
#
# Reprova: clone raso, faixa com zero commits, linha de contagem do gitleaks ausente, todo codigo diferente de 0 dele
# e zero commits lidos (ele pode sair 0 quando o git log falha). Excecao unica ao ultimo: o gitleaks nao conta commit
# sem linha nova (vazio, so' apaga, so' renomeia, so' modo, so' binario); ai' o proprio git tem de confirmar que a
# faixa nao acrescenta linha nenhuma.
#
# Usage:
#   gitleaks_varredura.py      (na raiz do repositorio; ambiente: EVENT_NAME, BASE_SHA, HEAD_SHA)

import os
import re
import subprocess
import sys

LIDOS_RE = re.compile(r"\b(\d+) commits scanned")


def faixa(evento, base, cabeca):
    return f"{base}..{cabeca}" if evento == "pull_request" else "HEAD"


def _git(raiz, *args):
    return subprocess.run(["git", *args], cwd=raiz, capture_output=True, encoding="utf-8", errors="replace")


def _reprovar(motivo):
    print(f"FALHOU: {motivo}", file=sys.stderr, flush=True)
    return 1


def varrer(raiz, intervalo, gitleaks=("gitleaks",)):
    """0 = sem segredo em ao menos um commit lido; qualquer outro valor reprova."""
    raso = _git(raiz, "rev-parse", "--is-shallow-repository")
    if raso.returncode != 0 or raso.stdout.strip() != "false":
        return _reprovar("clone raso ou sem repositorio, o historico nao esta inteiro")
    contagem = _git(raiz, "rev-list", "--count", intervalo)
    if contagem.returncode != 0:
        return _reprovar(f"git rev-list da faixa {intervalo}: {contagem.stderr.strip()}")
    commits = int(contagem.stdout.strip())
    print(f"faixa: {intervalo} ({commits} commits)", flush=True)
    if commits == 0:
        return _reprovar(f"zero commits na faixa {intervalo} (GL-40)")
    busca = subprocess.run(
        [*gitleaks, "detect", "--no-banner", "--no-color", "--redact", "--verbose", "--source", ".",
         f"--log-opts=--remerge-diff {intervalo}"],
        cwd=raiz, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, encoding="utf-8", errors="replace")
    print(busca.stdout, end="", flush=True)
    if busca.returncode != 0:
        return busca.returncode
    return _conferir_leitura(raiz, intervalo, busca.stdout)


def _linhas_acrescentadas(raiz, intervalo):
    """Linhas de texto que a faixa acrescenta, contadas pelo git (binario conta zero). None se o git falhar."""
    saida = _git(raiz, "log", "--remerge-diff", "--numstat", "--format=", intervalo)
    if saida.returncode != 0:
        return None
    campos = [linha.split("\t") for linha in saida.stdout.splitlines()]
    return sum(int(c[0]) for c in campos if len(c) == 3 and c[0].isdigit())


def _conferir_leitura(raiz, intervalo, saida_do_gitleaks):
    """Piso da GL-40: o gitleaks nao conta commit sem linha nova, entao zero so' passa se o git confirmar isso."""
    achado = LIDOS_RE.search(saida_do_gitleaks)
    if not achado:
        return _reprovar(f"o gitleaks nao disse quantos commits leu da faixa {intervalo} (GL-40)")
    if int(achado.group(1)) > 0:
        return 0
    linhas = _linhas_acrescentadas(raiz, intervalo)
    if linhas is None or linhas > 0:
        return _reprovar(f"o gitleaks nao leu nenhum commit da faixa {intervalo}, e o git nao confirma que ela "
                         f"nao tem linha nova (linhas novas: {linhas}) (GL-40)")
    print(f"o gitleaks leu 0 commits e o git confirma: a faixa {intervalo} nao acrescenta nenhuma linha de texto")
    return 0


def main():
    intervalo = faixa(os.environ.get("EVENT_NAME", ""), os.environ.get("BASE_SHA", ""), os.environ.get("HEAD_SHA", ""))
    return varrer(os.getcwd(), intervalo)


if __name__ == "__main__":
    sys.exit(main())
