#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# gitleaks_varredura_selftest.py - autoteste de tools/ci/gitleaks_varredura.py (CI-SEGREDOS-EM-MERGE-SELFTEST, GL-23
# portao 4 e GL-40). Repositorios git descartaveis; o segredo e' falso, sorteado na hora, e nunca entra no projeto.
#
# Usage:
#   gitleaks_varredura_selftest.py --selftest
#       controles do script com um scanner de mentira (ctest, em todo sistema; exige git, nao exige gitleaks).
#   gitleaks_varredura_selftest.py --selftest-real
#       os controles com o gitleaks do PATH (trabalho `gitleaks` do CI). Sem gitleaks, reprova.

import contextlib
import io
import os
import pathlib
import secrets
import shutil
import string
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "ci"))
import gitleaks_varredura as gv  # noqa: E402

SCRIPT_NAME = "gitleaks_varredura_selftest.py"
MARCA = "GLINTFX_FAKE_SELFTEST_TOKEN"

# Scanner de mentira: le o mesmo git log que os --log-opts pedem, acusa a MARCA e conta os commits.
DUBLE = f"""
import subprocess, sys
opcoes = next(a for a in sys.argv if a.startswith("--log-opts=")).split("=", 1)[1].split()
texto = subprocess.run(["git", "log", "-p", *opcoes], capture_output=True, encoding="utf-8", errors="replace").stdout
lidos = sum(1 for linha in texto.splitlines() if linha.startswith("commit "))
print(f"INF {{lidos}} commits scanned.")
sys.exit(1 if "{MARCA}" in texto else 0)
"""


def token_falso():
    """Formato de token do GitHub, sorteado: nunca foi emitido e nunca existe no fonte."""
    alfabeto = string.ascii_letters + string.digits
    return "gh" + "p_" + "".join(secrets.choice(alfabeto) for _ in range(36))


def git(raiz, *args):
    base = ["git", "-c", "user.name=selftest", "-c", "user.email=selftest@example.invalid",
            "-c", "commit.gpgsign=false", "-c", "core.hooksPath=" + os.devnull]
    return subprocess.run([*base, *args], cwd=raiz, check=True, capture_output=True, encoding="utf-8").stdout.strip()


def gravar(raiz, nome, texto):
    pathlib.Path(raiz, nome).write_text(texto, encoding="utf-8")
    git(raiz, "add", nome)


def repo_com_mescla(raiz, segredo=None):
    """main e um ramo, unidos por mescla; `segredo` so' entra na arvore do proprio commit de mescla. Devolve a base."""
    git(raiz, "init", "-q")
    git(raiz, "symbolic-ref", "HEAD", "refs/heads/main")
    gravar(raiz, "a.txt", "a\n")
    git(raiz, "commit", "-qm", "base")
    base = git(raiz, "rev-parse", "HEAD")
    git(raiz, "checkout", "-qb", "ramo")
    gravar(raiz, "b.txt", "b\n")
    git(raiz, "commit", "-qm", "ramo")
    git(raiz, "checkout", "-q", "main")
    gravar(raiz, "c.txt", "c\n")
    git(raiz, "commit", "-qm", "main")
    git(raiz, "merge", "-q", "--no-ff", "--no-commit", "ramo")
    if segredo:
        gravar(raiz, "config.txt", f'{MARCA} = "{segredo}"\n')
    git(raiz, "commit", "-qm", "mescla")
    return base


def rodar(raiz, intervalo, scanner):
    saida = io.StringIO()
    with contextlib.redirect_stdout(saida), contextlib.redirect_stderr(saida):
        codigo = gv.varrer(raiz, intervalo, scanner)
    return codigo, saida.getvalue()


def _pasta(raiz, nome):
    caminho = os.path.join(raiz, nome)
    os.mkdir(caminho)
    return caminho


def repo_sem_linha_nova(raiz):
    """Depois da mescla: um commit que so' apaga um arquivo e um commit vazio. Nenhum acrescenta linha."""
    repo_com_mescla(raiz)
    git(raiz, "rm", "-q", "a.txt")
    git(raiz, "commit", "-qm", "apaga")
    git(raiz, "commit", "-qm", "vazio", "--allow-empty")


def controles_sem_linha_nova(raiz, scanner_que_le_zero, scanner_mudo):
    """[(nome, passou)]: o piso do scanner so' cede quando o git confirma que nao havia linha a ler."""
    sem_nova = _pasta(raiz, "sem_nova")
    repo_sem_linha_nova(sem_nova)
    return [
        ("faixa que so' apaga passa", rodar(sem_nova, "HEAD~2..HEAD~1", scanner_que_le_zero)[0] == 0),
        ("faixa de commit vazio passa", rodar(sem_nova, "HEAD~1..HEAD", scanner_que_le_zero)[0] == 0),
        ("sem linha de contagem reprova mesmo sem linha nova", rodar(sem_nova, "HEAD~1..HEAD", scanner_mudo)[0] == 1),
    ]


def controles_duble(raiz):
    """[(nome, passou)]."""
    duble = os.path.join(raiz, "duble.py")
    pathlib.Path(duble).write_text(DUBLE, encoding="utf-8")
    scanner = (sys.executable, duble)
    limpo, sujo = _pasta(raiz, "limpo"), _pasta(raiz, "sujo")
    repo_com_mescla(limpo)
    base = repo_com_mescla(sujo, token_falso())
    cabeca = git(sujo, "rev-parse", "HEAD")
    raso = os.path.join(raiz, "raso")
    git(raiz, "clone", "-q", "--depth", "1", pathlib.Path(limpo).as_uri(), raso)

    def mudo(texto):
        return (sys.executable, "-c", f"print({texto!r})")

    return [
        ("faixa do PR", gv.faixa("pull_request", "a", "b") == "a..b"),
        ("faixa fora do PR, etiqueta inclusive", gv.faixa("push", "", "") == "HEAD"),
        ("historico limpo passa", rodar(limpo, "HEAD", scanner)[0] == 0),
        ("segredo so' na mescla reprova", rodar(sujo, "HEAD", scanner)[0] == 1),
        ("segredo so' na mescla, faixa do PR, reprova", rodar(sujo, f"{base}..{cabeca}", scanner)[0] == 1),
        ("faixa com zero commits reprova", "zero commits" in rodar(limpo, "HEAD..HEAD", scanner)[1]),
        ("faixa inexistente reprova", rodar(limpo, "naoexiste..HEAD", scanner)[0] == 1),
        ("clone raso reprova", "clone raso" in rodar(raso, "HEAD", scanner)[1]),
        ("scanner que le zero commits reprova", rodar(limpo, "HEAD", mudo("INF 0 commits scanned."))[0] == 1),
        ("scanner sem a linha de contagem reprova", rodar(limpo, "HEAD", mudo("nada"))[0] == 1),
        ("linha so' na mescla e scanner que le zero reprova",
         rodar(sujo, "HEAD^!", mudo("INF 0 commits scanned."))[0] == 1),
        *controles_sem_linha_nova(raiz, mudo("INF 0 commits scanned."), mudo("nada")),
    ]


def controles_reais(raiz):
    """[(nome, passou)] com o gitleaks do PATH."""
    scanner = (shutil.which("gitleaks"),)
    segredo = token_falso()
    limpo, sujo = _pasta(raiz, "limpo"), _pasta(raiz, "sujo")
    repo_com_mescla(limpo)
    base = repo_com_mescla(sujo, segredo)
    cabeca = git(sujo, "rev-parse", "HEAD")
    todo = rodar(sujo, "HEAD", scanner)
    do_pr = rodar(sujo, f"{base}..{cabeca}", scanner)
    sem_opcao = subprocess.run([*scanner, "detect", "--no-banner", "--redact", "--source", ".", "--log-opts=HEAD"],
                               cwd=sujo, capture_output=True).returncode
    sem_nova = _pasta(raiz, "sem_nova")
    repo_sem_linha_nova(sem_nova)
    return [
        ("historico limpo passa", rodar(limpo, "HEAD", scanner)[0] == 0),
        ("faixa que so' apaga passa", rodar(sem_nova, "HEAD~2..HEAD~1", scanner)[0] == 0),
        ("faixa de commit vazio passa", rodar(sem_nova, "HEAD~1..HEAD", scanner)[0] == 0),
        ("o segredo nao aparece em git log -p sem diff de mescla", segredo not in git(sujo, "log", "-p", "HEAD")),
        ("segredo so' na mescla reprova", todo[0] == 1 and "leaks found" in todo[1]),
        ("segredo so' na mescla, faixa do PR, reprova", do_pr[0] == 1 and "leaks found" in do_pr[1]),
        ("o valor sai oculto", segredo not in todo[1] + do_pr[1]),
        ("sem --remerge-diff o mesmo repositorio passa (e' a opcao que pega)", sem_opcao == 0),
    ]


def selftest_main(controles):
    os.environ.update(GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM="1")  # so' neste processo e nos filhos
    with tempfile.TemporaryDirectory() as raiz:
        resultados = controles(raiz)
    falhas = [nome for nome, passou in resultados if not passou]
    for nome in falhas:
        print(f"{SCRIPT_NAME}: FALHOU: {nome}", file=sys.stderr)
    if falhas or not resultados:
        return 1
    print(f"{SCRIPT_NAME}: os {len(resultados)} controles OK")
    return 0


if __name__ == "__main__":
    if sys.argv[1:] == ["--selftest"]:
        sys.exit(selftest_main(controles_duble))
    if sys.argv[1:] == ["--selftest-real"]:
        if not shutil.which("gitleaks"):
            print(f"{SCRIPT_NAME}: FALHOU: gitleaks ausente do PATH", file=sys.stderr)
            sys.exit(1)
        sys.exit(selftest_main(controles_reais))
    print(f"uso: {SCRIPT_NAME} --selftest | --selftest-real", file=sys.stderr)
    sys.exit(2)
