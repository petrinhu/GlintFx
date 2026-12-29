#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# ci_reuso.py - o envio ao main reaproveita a rodada completa verde da mesma arvore (GODS_LAWS.md GL-18 e GL-11,
# emendas de 27/12/2026). So biblioteca padrao (GL-07 do projeto).
#
# Chave: sha256 da lista de arquivos do commit (`git ls-tree -r`), sem TODO.md e sem docs/reviews/, o texto de status e
# de veredito. Marca: artefato `verde-<camada>-<chave>`, que o trabalho `final` sobe so' quando todos os trabalhos da
# camada (tools/ci/ci_camadas.py) terminaram em success, em modo completo. A camada 2 so' e' reaproveitada com a 1.
# Qualquer duvida roda a camada inteira e imprime o motivo.
#
# A marca e' so' o que a rodada disse de si, e por isso o commit dela e' conferido (`conferir_origem`): ou ele tem a
# arvore do HEAD, ou o PR estava atras do main e o HEAD e' a mesma mescla que a rodada testou (`mesma_mescla`, excecao
# de 28/12/2026 na GL-04).
#
# O texto de status e' lido por testes de texto. Se ele mudou desde a rodada reaproveitada, esses testes rodam: na suite
# inteira da camada 2, quando ela roda; no trabalho `texto`, quando as duas camadas sao reaproveitadas. Se o seletor
# disser que a mudanca pede mais que texto, nada e' reaproveitado.
#
# Usage:
#   ci_reuso.py decidir --saida <GITHUB_OUTPUT> --texto <texto.json>
#       trabalho `mudancas`: grava chave, reuso_camada1 e reuso_camada2 (id da rodada, ou vazio) e texto_reuso.
#   ci_reuso.py marcar --saida <GITHUB_OUTPUT> --pasta <pasta>
#       trabalho `final`, depois da conferencia: marca_camada1 e marca_camada2. Ambiente: NEEDS (toJSON(needs)).
# Ambiente do Actions: GITHUB_EVENT_NAME, GITHUB_REF, GITHUB_REPOSITORY, GITHUB_REPOSITORY_ID, GITHUB_RUN_ID, GH_TOKEN.

import argparse
import hashlib
import json
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ci_camadas  # noqa: E402
import seletor  # noqa: E402

ARQUIVO_CI = ".github/workflows/ci.yml"
STATUS = ("TODO.md", "docs/reviews/")
HEX_CHAVE = re.compile(r"[0-9a-f]{64}")
DATA_API = re.compile(r"\d{4}-\d\d-\d\dT\d\d:\d\d:\d\dZ")


class ErroApi(Exception):
    """Falha ao consultar a API do GitHub (rede, permissao, codigo de erro, resposta que nao e' JSON)."""


def _git(raiz, *args):
    return subprocess.run(["git", "-C", raiz, *args], capture_output=True, check=True, timeout=60).stdout


def _e_status(caminho):
    return caminho == STATUS[0].encode() or caminho.startswith(STATUS[1].encode())


def chave(raiz, commit="HEAD"):
    registros = [r for r in _git(raiz, "ls-tree", "-r", "-z", commit).split(b"\0") if r]
    h = hashlib.sha256()
    contados = 0
    for registro in registros:
        if not _e_status(registro.split(b"\t", 1)[1]):
            h.update(registro + b"\0")
            contados += 1
    if not contados:
        raise RuntimeError("arvore vazia ou commit inexistente")
    return h.hexdigest()


def nome_marca(camada, chave_):
    return f"verde-{camada}-{chave_}"


def _int(valor):
    return valor if isinstance(valor, int) and not isinstance(valor, bool) else None


def _validar_marca(marca, nome, repo, repo_id, run_atual, api):
    """(rodada de origem, None) ou (None, motivo)."""
    origem = marca.get("workflow_run") if isinstance(marca, dict) else None
    if not isinstance(origem, dict) or not isinstance(marca.get("expired"), bool):
        return None, "resposta malformada da marca"
    if marca.get("name") != nome:
        return None, f"nome diferente da marca pedida ({marca.get('name')!r})"
    run_id, repo_origem, repo_cabeca = (_int(origem.get(k)) for k in ("id", "repository_id", "head_repository_id"))
    if run_id is None or repo_origem is None or repo_cabeca is None:
        return None, "resposta malformada da marca"
    if marca["expired"]:
        return None, "marca expirada"
    if repo_origem != repo_id or repo_cabeca != repo_id:
        return None, "veio de outro repositorio ou de fork"
    if run_id == run_atual:
        return None, "e' a propria rodada atual"
    try:
        rodada = api(f"repos/{repo}/actions/runs/{run_id}")
    except ErroApi as exc:
        return None, f"erro da API ao ler a rodada {run_id} ({exc})"
    if not isinstance(rodada, dict) or rodada.get("id") != run_id or not isinstance(rodada.get("head_sha"), str):
        return None, "resposta malformada da rodada de origem"
    if rodada.get("path") != ARQUIVO_CI:
        return None, "rodada de outro workflow"
    if rodada.get("event") not in ("pull_request", "push"):
        return None, f"rodada {run_id} veio do evento {rodada.get('event')!r}"
    if rodada.get("conclusion") != "success":
        return None, f"rodada {run_id} nao terminou em success ({rodada.get('conclusion')})"
    return rodada, None


def procurar(camada, chave_, evento, ref, api, repo, repo_id, run_atual):
    """(rodada de origem, None) se a camada pode ser reaproveitada; senao (None, motivo)."""
    if evento != "push" or ref != "refs/heads/main":
        return None, "so' o envio ao main reaproveita"
    nome = nome_marca(camada, chave_)
    try:
        resposta = api(f"repos/{repo}/actions/artifacts?name={nome}&per_page=100")
    except ErroApi as exc:
        return None, f"erro da API ao listar marcas ({exc})"
    artefatos = resposta.get("artifacts") if isinstance(resposta, dict) else None
    if not isinstance(artefatos, list):
        return None, "resposta malformada da API de artefatos"
    motivos = []
    for marca in artefatos:
        rodada, motivo = _validar_marca(marca, nome, repo, repo_id, run_atual, api)
        if rodada:
            return rodada, None
        motivos.append(motivo)
    return None, motivos[0] if motivos else "sem marca"


def _criada_em(rodada):
    """Data de criacao dada pelo GitHub. Nao usa `run_started_at`, que muda quando a rodada e' repetida."""
    data = rodada.get("created_at")
    if not isinstance(data, str) or not DATA_API.fullmatch(data):
        raise RuntimeError(f"data de criacao ausente ou malformada: {data!r}")
    return data


def mesma_mescla(raiz, rodada, api, repo, repo_id):
    """None se o HEAD e' a mescla que a rodada de PR testou; senao, o motivo. A prova vem do git, que refaz a mescla, e
    das datas do GitHub: o primeiro pai ja estava no main quando a rodada foi criada."""
    if rodada.get("event") != "pull_request":
        return "a rodada nao e' de PR"
    pais = _git(raiz, "rev-list", "--parents", "-n", "1", "HEAD").decode().split()[1:]
    if len(pais) != 2 or pais[1] != rodada["head_sha"]:
        return "o HEAD nao e' a mescla do main com esse commit"
    # Com conflito, a saida traz tambem os arquivos em conflito e nunca e' igual a uma arvore so'.
    refeita = subprocess.run(["git", "-C", raiz, "merge-tree", "--write-tree", "--no-messages", *pais],
                             capture_output=True, timeout=60).stdout
    if refeita.strip() != _git(raiz, "rev-parse", "HEAD^{tree}").strip():
        return "a mescla refeita pelo git nao da' a arvore do HEAD"
    resposta = api(f"repos/{repo}/actions/workflows/ci.yml/runs?event=push&branch=main&head_sha={pais[0]}&per_page=100")
    envios = resposta.get("workflow_runs") if isinstance(resposta, dict) else None
    if not isinstance(envios, list) or len(envios) != 1:
        return f"o envio de {pais[0]} ao main nao tem exatamente uma rodada"
    envio = envios[0]
    lido = [envio.get(k) for k in ("event", "head_branch", "head_sha", "path")] + [(envio.get("repository") or {}).get("id")]
    if lido != ["push", "main", pais[0], ARQUIVO_CI, repo_id]:
        return f"a rodada devolvida nao e' a do envio de {pais[0]} ao main"
    if _criada_em(envio) >= _criada_em(rodada):
        return f"{pais[0]} ainda nao estava no main quando a rodada comecou"
    return None


def conferir_origem(raiz, rodada, api, repo, repo_id):
    """Recusa (RuntimeError) a rodada cujo commit nao prova, sem a marca, que ela testou a arvore do HEAD."""
    sha = rodada["head_sha"]
    if not re.fullmatch(r"[0-9a-f]{40}", sha):
        raise RuntimeError(f"commit de origem invalido: {sha!r}")
    if subprocess.run(["git", "-C", raiz, "merge-base", "--is-ancestor", sha, "HEAD"], capture_output=True).returncode:
        raise RuntimeError(f"o commit da rodada de origem ({sha}) nao e' ancestral do HEAD")
    if chave(raiz, sha) != chave(raiz):
        motivo = mesma_mescla(raiz, rodada, api, repo, repo_id)
        if motivo:
            raise RuntimeError(f"o commit da rodada de origem ({sha}) tem outra arvore, e {motivo}")


def status_mudado(raiz, sha):
    """Arquivos de status mudados entre a rodada de origem e o HEAD, na arvore final ou em qualquer commit do meio (a
    rodada de PR testou a mescla com o main da hora, que pode ter trazido um deles)."""
    final = _git(raiz, "diff", "--name-only", "--no-renames", "-z", sha, "HEAD", "--", *STATUS)
    meio = _git(raiz, "log", "--full-history", "-m", "--format=", "--name-only", "--no-renames", "-z", f"{sha}..HEAD", "--", *STATUS)
    return {os.fsdecode(p) for p in (final + b"\0" + meio).split(b"\0") if p.strip()}


def decidir(raiz, evento, ref, api, repo, repo_id, run_atual):
    """(saidas, classificacao do texto ou None, linhas do log)."""
    saidas = {"chave": "", "reuso_camada1": "", "reuso_camada2": "", "texto_reuso": "false"}
    linhas = []
    try:
        saidas["chave"] = chave(raiz)
        origens = {}
        for camada in ("1", "2"):
            if camada == "2" and "1" not in origens:
                linhas.append("reuso da camada 2: nao (a camada 1 roda)")
                break
            rodada, motivo = procurar(camada, saidas["chave"], evento, ref, api, repo, repo_id, run_atual)
            linhas.append(f"reuso da camada {camada}: " + (f"acerto, rodada {rodada['id']}" if rodada else f"nao ({motivo})"))
            if rodada:
                origens[camada] = rodada
        if not origens:
            return saidas, None, linhas
        for rodada in origens.values():
            conferir_origem(raiz, rodada, api, repo, repo_id)
        mudados = sorted(set().union(*(status_mudado(raiz, r["head_sha"]) for r in origens.values())))
        texto = seletor.classificar(raiz, "status", "HEAD", False, lista=mudados) if mudados else None
        linhas.append(f"texto de status mudado desde a rodada de origem: {len(mudados)} arquivo(s) {mudados}")
        if texto and texto["modo"] != "texto-sem-leitor" and not texto["so_texto"]:
            linhas.append(f"reuso recusado: o seletor pede mais que texto ({texto['modo']}: {texto['motivo']}; {texto['motivo_so_texto']})")
            return saidas, None, linhas
    except Exception as exc:  # qualquer erro: roda tudo, e o motivo sai impresso
        linhas.append(f"reuso recusado: {type(exc).__name__}: {exc}")
        return saidas, None, linhas
    for camada, rodada in origens.items():
        saidas[f"reuso_camada{camada}"] = str(rodada["id"])
    if len(origens) == 2 and texto and texto["modo"] == "subconjunto":
        saidas["texto_reuso"] = "true"
        return saidas, texto, linhas
    return saidas, None, linhas


def marcar(needs, evento, ref_type):
    """{camada: a rodada prova a camada inteira?}. Chamado so' depois de o `final` aprovar a rodada."""
    saidas = (needs.get("mudancas") or {}).get("outputs") or {}
    if evento not in ("pull_request", "push") or ref_type != "branch" or saidas.get("modo") != "completo":
        return {"1": False, "2": False}
    camada2 = saidas.get("camada2") == "true"
    trabalhos = {
        "1": ci_camadas.CAMADA1 | ci_camadas.QUALQUER_CAMADA | (set() if camada2 else ci_camadas.SO_NA_CAMADA1),
        "2": ci_camadas.CAMADA2 | ci_camadas.QUALQUER_CAMADA,
    }
    verde = {c: all((needs.get(j) or {}).get("result") == "success" for j in jobs) for c, jobs in trabalhos.items()}
    verde["2"] = verde["2"] and saidas.get("debug") == "inteiro"
    return verde


def _api_gh(caminho):
    try:
        saida = subprocess.run(["gh", "api", caminho], capture_output=True, check=True, timeout=60).stdout
        return json.loads(saida)
    except subprocess.CalledProcessError as exc:
        raise ErroApi(f"gh api saiu com codigo {exc.returncode}") from exc
    except (OSError, subprocess.SubprocessError, ValueError) as exc:
        raise ErroApi(type(exc).__name__) from exc


def _gravar(caminho, saidas):
    with open(caminho, "a", encoding="utf-8") as handle:
        handle.writelines(f"{nome}={valor}\n" for nome, valor in saidas.items())


def cmd_decidir(args):
    amb = os.environ
    saidas, texto, linhas = decidir(
        os.getcwd(), amb["GITHUB_EVENT_NAME"], amb["GITHUB_REF"], _api_gh, amb["GITHUB_REPOSITORY"],
        int(amb["GITHUB_REPOSITORY_ID"]), int(amb["GITHUB_RUN_ID"]))
    print("\n".join(f"- {linha}" for linha in [f"chave da arvore: {saidas['chave'] or 'indisponivel'}", *linhas]))
    if texto:
        with open(args.texto, "w", encoding="utf-8") as handle:
            json.dump(texto, handle, ensure_ascii=False, indent=2)
    _gravar(args.saida, saidas)
    return 0


def cmd_marcar(args):
    needs = json.loads(os.environ["NEEDS"])
    marcas = marcar(needs, os.environ["GITHUB_EVENT_NAME"], os.environ["GITHUB_REF_TYPE"])
    chave_ = needs["mudancas"]["outputs"].get("chave", "") if any(marcas.values()) else ""
    if any(marcas.values()) and not HEX_CHAVE.fullmatch(chave_):
        print("marcas: nenhuma (chave ausente ou invalida)")
        marcas = dict.fromkeys(marcas, False)
    for camada, ok in marcas.items():
        print(f"marca da camada {camada}: {nome_marca(camada, chave_) if ok else 'nao'}")
        if ok:
            os.makedirs(args.pasta, exist_ok=True)
            with open(os.path.join(args.pasta, f"camada{camada}.txt"), "w", encoding="utf-8") as handle:
                handle.write(f"{nome_marca(camada, chave_)} rodada {os.environ['GITHUB_RUN_ID']}\n")
    _gravar(args.saida, {f"marca_camada{c}": str(ok).lower() for c, ok in marcas.items()})
    return 0


def main(argv=None):
    parser = argparse.ArgumentParser(description="reuso da rodada completa verde no envio ao main")
    sub = parser.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("decidir")
    p.add_argument("--saida", required=True)
    p.add_argument("--texto", required=True)
    p.set_defaults(func=cmd_decidir)
    p = sub.add_parser("marcar")
    p.add_argument("--saida", required=True)
    p.add_argument("--pasta", required=True)
    p.set_defaults(func=cmd_marcar)
    args = parser.parse_args(argv)
    return args.func(args)


if __name__ == "__main__":
    sys.exit(main())
