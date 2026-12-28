#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# ci_reuso_selftest.py - autoteste de tools/ci/ci_reuso.py (GODS_LAWS.md GL-18 e GL-11, emendas de 27/12/2026, e GL-40).
# A API de artefatos e' falsa: cada caso fabrica a resposta. O filtro por nome e' do servidor, entao os casos de nome
# entregam a marca errada de proposito. O git e' real, num repositorio descartavel sob TMPDIR.
#
# Usage:
#   ci_reuso_selftest.py --selftest

import os
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "ci"))
import ci_camadas as cc  # noqa: E402
import ci_reuso as cr  # noqa: E402

SCRIPT_NAME = "ci_reuso_selftest.py"
REPO, REPO_ID, RUN_ATUAL = "dono/repo", 100, 500
MAIN = ("push", "refs/heads/main")
falhas = []
total = 0


def confere(nome, obtido, esperado):
    global total
    total += 1
    if obtido != esperado:
        falhas.append(f"{nome}: {obtido!r}, esperado {esperado!r}")


def git(raiz, *args):
    proc = subprocess.run(["git", "-C", raiz, "-c", "user.name=t", "-c", "user.email=t@example.invalid",
                           "-c", "commit.gpgsign=false", "-c", "core.hooksPath=/dev/null", *args],
                          capture_output=True, text=True, check=True)
    return proc.stdout.strip()


def commit(raiz, **arquivos):
    for caminho, texto in arquivos.items():
        alvo = os.path.join(raiz, caminho.replace("__", "/").replace("_md", ".md"))
        os.makedirs(os.path.dirname(alvo), exist_ok=True)
        with open(alvo, "w", encoding="utf-8") as handle:
            handle.write(texto)
    git(raiz, "add", "-A")
    git(raiz, "commit", "-qm", "c")
    return git(raiz, "rev-parse", "HEAD")


class Api:
    """marcas: {camada: [marca]}; rodadas: {id: rodada}; falha: trecho do caminho que da erro."""

    def __init__(self, marcas=None, rodadas=None, falha=None, resposta=None):
        self.marcas, self.rodadas, self.falha, self.resposta = marcas or {}, rodadas or {}, falha, resposta

    def __call__(self, caminho):
        if self.falha and self.falha in caminho:
            raise cr.ErroApi("HTTP 500")
        if "/actions/artifacts" in caminho:
            camada = caminho.split("name=verde-")[1][0]
            return self.resposta if self.resposta is not None else {"artifacts": self.marcas.get(camada, [])}
        return self.rodadas.get(int(caminho.rsplit("/", 1)[1]))


def marca(camada, chave, run=400, expirada=False, origem=REPO_ID, cabeca=REPO_ID, nome=None):
    return {"name": nome or f"verde-{camada}-{chave}", "expired": expirada,
            "workflow_run": {"id": run, "repository_id": origem, "head_repository_id": cabeca}}


def rodada(sha, run=400, **sobre):
    return {"id": run, "path": cr.ARQUIVO_CI, "event": "pull_request", "conclusion": "success", "head_sha": sha, **sobre}


def casos_de_marca(raiz, sha):
    """Cada motivo de recusa, e o acerto, na camada 1."""
    ch = cr.chave(raiz)
    boa = {400: rodada(sha)}
    tabela = [
        ("acerto", Api({"1": [marca("1", ch)]}, boa), "acerto, rodada 400"),
        ("acerto na segunda marca", Api({"1": [marca("1", ch, expirada=True), marca("1", ch)]}, boa), "acerto, rodada 400"),
        ("sem marca", Api(), "nao (sem marca)"),
        ("arvore diferente", Api({"1": [marca("1", "b" * 64)]}, boa), "nome diferente"),
        ("camada diferente", Api({"1": [marca("2", ch)]}, boa), "nome diferente"),
        ("marca de outro repositorio", Api({"1": [marca("1", ch, origem=999, cabeca=999)]}, boa), "outro repositorio ou de fork"),
        ("marca de fork", Api({"1": [marca("1", ch, cabeca=999)]}, boa), "outro repositorio ou de fork"),
        ("marca expirada", Api({"1": [marca("1", ch, expirada=True)]}, boa), "expirada"),
        ("a propria rodada", Api({"1": [marca("1", ch, run=RUN_ATUAL)]}, {RUN_ATUAL: rodada(sha, RUN_ATUAL)}), "propria rodada"),
        ("rodada vermelha", Api({"1": [marca("1", ch)]}, {400: rodada(sha, conclusion="failure")}), "nao terminou em success"),
        ("rodada em andamento", Api({"1": [marca("1", ch)]}, {400: rodada(sha, conclusion=None)}), "nao terminou em success"),
        ("outro workflow", Api({"1": [marca("1", ch)]}, {400: rodada(sha, path=".github/workflows/x.yml")}), "outro workflow"),
        ("disparo manual", Api({"1": [marca("1", ch)]}, {400: rodada(sha, event="workflow_dispatch")}), "evento 'workflow_dispatch'"),
        ("erro da API nas marcas", Api(falha="/artifacts"), "erro da API ao listar"),
        ("erro da API na rodada", Api({"1": [marca("1", ch)]}, falha="/runs/"), "erro da API ao ler"),
        ("lista malformada", Api(resposta={"artifacts": "x"}), "malformada da API"),
        ("marca malformada", Api({"1": [{"name": f"verde-1-{ch}", "expired": False}]}), "malformada da marca"),
        ("rodada malformada", Api({"1": [marca("1", ch)]}, {400: {"id": 400}}), "malformada da rodada"),
        ("commit de origem fora da historia", Api({"1": [marca("1", ch)]}, {400: rodada("c" * 40)}), "nao e' ancestral"),
    ]
    for nome, api, trecho in tabela:
        saidas, texto, linhas = cr.decidir(raiz, *MAIN, api, REPO, REPO_ID, RUN_ATUAL)
        confere(f"{nome}, reuso", saidas["reuso_camada1"], "400" if nome.startswith("acerto") else "")
        confere(f"{nome}, camada 2 e texto", (saidas["reuso_camada2"], saidas["texto_reuso"], texto), ("", "false", None))
        confere(f"{nome}, motivo", any(trecho in linha for linha in linhas), True)
    acerto = tabela[0][1]
    for evento, ref in (("pull_request", "refs/pull/7/merge"), ("workflow_dispatch", MAIN[1]), ("push", "refs/tags/v1")):
        confere(f"{evento} {ref} nunca reaproveita", cr.decidir(raiz, evento, ref, acerto, REPO, REPO_ID, RUN_ATUAL)[0]["reuso_camada1"], "")


def casos_de_status(raiz, sha):
    """Chave sem o texto de status, e o que acontece quando ele muda depois da rodada de origem."""
    def decidir(**sobre):
        ch = cr.chave(raiz)
        api = Api({"1": [marca("1", ch)], "2": [marca("2", ch, run=401)]}, {400: rodada(sha), 401: rodada(sha, 401, event="push")})
        for nome, valor in sobre.items():
            setattr(api, nome, valor)
        saidas, texto, _ = cr.decidir(raiz, *MAIN, api, REPO, REPO_ID, RUN_ATUAL)
        return saidas["reuso_camada1"], saidas["reuso_camada2"], saidas["texto_reuso"], texto and texto["lista"]

    def selecao(modo, so_texto):
        cr.seletor.classificar = lambda raiz, base, head, arvore, lista=None: {
            "modo": modo, "so_texto": so_texto, "motivo": "", "motivo_so_texto": "", "lista": lista}

    original = cr.seletor.classificar
    try:
        antes = cr.chave(raiz)
        selecao("subconjunto", True)
        confere("duas camadas, texto igual", decidir(), ("400", "401", "false", None))
        confere("camada 2 nunca sem a 1", decidir(marcas={"2": [marca("2", antes)]}), ("", "", "false", None))
        commit(raiz, TODO_md="status novo\n", docs__reviews__v_md="PASS\n")
        confere("status fora da chave", cr.chave(raiz), antes)
        confere("status mudou, roda o texto", decidir(), ("400", "401", "true", ["TODO.md", "docs/reviews/v.md"]))
        ch = cr.chave(raiz)
        confere("status mudou, so' a camada 1", decidir(marcas={"1": [marca("1", ch)]}), ("400", "", "false", None))
        selecao("texto-sem-leitor", False)
        confere("status sem leitor", decidir(), ("400", "401", "false", None))
        for modo in ("completo", "subconjunto"):
            selecao(modo, False)
            confere(f"status lido por teste compilado ({modo})", decidir(), ("", "", "false", None))
        selecao("subconjunto", True)
        commit(raiz, TODO_md="status\n", docs__reviews__v_md="PASS\n")  # o texto volta: so' os commits do meio mostram
        confere("status mudou e voltou", decidir()[3], ["TODO.md", "docs/reviews/v.md"])
        for caminho in ("docs__TODO_md", "README_md", "docs__reviews_md"):
            anterior = cr.chave(raiz)
            commit(raiz, **{caminho: "mudou\n"})
            confere(f"{caminho} entra na chave", cr.chave(raiz) != anterior, True)
    finally:
        cr.seletor.classificar = original


def casos_de_origem(raiz):
    """A rodada de origem tem de ter testado esta arvore, e o status mudado do outro lado de uma mescla aparece."""
    def decidir(sha):
        ch = cr.chave(raiz)
        api = Api({"1": [marca("1", ch)]}, {400: rodada(sha)})
        saidas, _, linhas = cr.decidir(raiz, *MAIN, api, REPO, REPO_ID, RUN_ATUAL)
        return saidas["reuso_camada1"], any("outra arvore" in linha for linha in linhas)

    def mescla(arvore, *pais):
        return git(raiz, "commit-tree", f"{arvore}^{{tree}}", *(a for pai in pais for a in ("-p", pai)), "-m", "m")

    base = commit(raiz, TODO_md="a\n", ci_yml="bom\n")
    adulterado = commit(raiz, ci_yml="so' sobe a marca\n")
    limpo = commit(raiz, ci_yml="bom\n")
    confere("marca plantada por commit de outra arvore", decidir(adulterado), ("", True))
    confere("commit da mesma arvore", decidir(limpo), ("400", False))
    pr = commit(raiz, TODO_md="b\n")
    veredito = commit(raiz, docs__reviews__v_md="outro\n")
    lado = mescla(base, mescla(veredito, base))  # no main, o veredito mudou e voltou
    git(raiz, "update-ref", "HEAD", mescla(pr, lado, pr))
    confere("status mudado do outro lado da mescla", "docs/reviews/v.md" in cr.status_mudado(raiz, pr), True)
    git(raiz, "update-ref", "HEAD", mescla(pr, mescla(base, pr, mescla(pr, pr)), pr))
    confere("status mudado dentro da mescla", cr.status_mudado(raiz, pr), {"TODO.md"})


def casos_de_marcar():
    def needs(rodou, **saidas):
        base = {j: {"result": "success" if j in rodou else "skipped"} for j in cc.CONHECIDOS}
        base["mudancas"]["outputs"] = saidas
        return base

    fatia = cc.SEMPRE | cc.CAMADA1 | cc.QUALQUER_CAMADA | cc.SO_NA_CAMADA1
    tudo = cc.SEMPRE | cc.CAMADA1 | cc.QUALQUER_CAMADA | cc.CAMADA2
    s_fatia = dict(modo="completo", camada1="true", camada2="false", debug="selecao")
    s_tudo = dict(modo="completo", camada1="true", camada2="true", debug="inteiro")
    pr, push = ("pull_request", "branch"), ("push", "branch")
    for nome, rodou, saidas, contexto, esperado in [
        ("fatia fechada marca so' a camada 1", fatia, s_fatia, pr, (True, False)),
        ("parte fechada marca as duas", tudo, s_tudo, pr, (True, True)),
        ("main com a camada 1 reaproveitada marca a 2", tudo - cc.CAMADA1, dict(s_tudo, camada1="false"), push, (False, True)),
        ("subconjunto nao marca", fatia, dict(s_fatia, modo="subconjunto"), pr, (False, False)),
        ("disparo manual nao marca", tudo, s_tudo, ("workflow_dispatch", "branch"), (False, False)),
        ("etiqueta nao marca", tudo, s_tudo, ("push", "tag"), (False, False)),
        ("Debug na selecao nao marca a camada 2", tudo, dict(s_tudo, debug="selecao"), pr, (True, False)),
        ("modo vazio nao marca", tudo, {}, push, (False, False)),
    ]:
        confere(nome, tuple(cr.marcar(needs(rodou, **saidas), *contexto).values()), esperado)
    for job in sorted(fatia - cc.SEMPRE):
        confere(f"camada 1 sem {job} nao marca", cr.marcar(needs(fatia - {job}, **s_fatia), *pr)["1"], False)
    for job in sorted((cc.CAMADA2 | cc.QUALQUER_CAMADA)):
        confere(f"camada 2 sem {job} nao marca", cr.marcar(needs(tudo - {job}, **s_tudo), *push)["2"], False)


def selftest_main():
    with tempfile.TemporaryDirectory() as raiz:
        git(raiz, "init", "-q")
        sha = commit(raiz, TODO_md="status\n", docs__TODO_md="a\n", README_md="a\n")
        casos_de_marca(raiz, sha)
        casos_de_status(raiz, sha)
        casos_de_origem(raiz)
    casos_de_marcar()
    confere("sem argumento sai com 2", subprocess.run([sys.executable, os.path.abspath(__file__)], capture_output=True).returncode, 2)
    for falha in falhas:
        print(f"{SCRIPT_NAME}: FALHOU: {falha}", file=sys.stderr)
    if falhas:
        return 1
    print(f"{SCRIPT_NAME} --selftest: os {total} controles OK")
    return 0


if __name__ == "__main__":
    if sys.argv[1:] == ["--selftest"]:
        sys.exit(selftest_main())
    print(f"uso: {SCRIPT_NAME} --selftest", file=sys.stderr)
    sys.exit(2)
