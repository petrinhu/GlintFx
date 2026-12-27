#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# ci_verde_completo.py - instrumento da linha CI-VERDE-<parte> (EFIC-CI-SELETIVO, E3, D-W8-1231;
# GODS_LAWS.md GL-18 e GL-40 do projeto, L-36 global). Diz se um run do CI foi COMPLETO de verdade: o modo
# decidido pelo trabalho `mudancas` tem de ser `completo`, e todo trabalho tem de ter saido `success`,
# com excecoes por nome exato: o trabalho de etiqueta pode sair `skipped` (ele so roda em etiqueta), e os dois de
# disparo manual (fedora-lock, cachyos-repo-gerar) podem sair `skipped` so' fora de `workflow_dispatch` (D-WP1-0024,
# D1/D2). Evento ausente ou vazio e' guarda (rc 2). Zero trabalhos reprova (piso de varredura nao-vazia, GL-40 do
# projeto). So biblioteca padrao (GL-07 do projeto).
#
# O trabalho de etiqueta e' identificado pelo NOME DE EXIBICAO exato (`name:` do job no ci.yml), que e' o
# unico campo que `gh run view --json jobs` devolve: a chave do job (`version-tag`) nao vem no JSON. O
# texto e' fixado aqui e conferido contra o ci.yml real pelo `ci_verde_completo_selftest.py --ci-yml`
# (portao), entao renomear o job reprova no CI local, e nao so no servidor. Nome diferente nunca e'
# excecao (GL-40): igualdade exata, sem substring e sem caixa frouxa.
#
# Usage:
#   ci_verde_completo.py <run-id> [--repo <dono/nome>] [--dir-mudancas <dir>]
#
# Codigos de saida: 0 verde completo; 1 reprovado (o veredito diz por que); 2 guarda (insumo ausente:
# gh, JSON ou artefato `mudancas`). Nenhuma falha de insumo vira verde.
#
# Insumos: `gh run view <id> --json jobs,headSha,event` (conclusao por trabalho) e o artefato `mudancas`
# baixado para <dir>, de onde se le `mudancas.json` (campo `modo`).

import json
import os
import subprocess
import sys
import tempfile

SCRIPT_NAME = "ci_verde_completo.py"
TRABALHO_SO_EM_TAG = "Versao == etiqueta (VERSION-TAG-SYNC)"  # `name:` do job `version-tag` no ci.yml
# CI-PIN-PKG-B: o job que gera o lock Fedora so roda no disparo manual; em qualquer outro run sai `skipped`.
# Excecao declarada igual a do trabalho de etiqueta: pode sair skipped, nunca falhar.
TRABALHO_SO_EM_DISPARO = "Gera o lock Fedora da onda (CI-PIN-PKG-B)"  # `name:` do job `fedora-lock` no ci.yml
# CI-PIN-PKG-C: o job que gera o repositorio CachyOS da onda tambem so' roda no disparo manual, pelo mesmo motivo.
TRABALHO_SO_EM_DISPARO_CACHYOS = "Gera o repositorio CachyOS da onda (CI-PIN-PKG-C)"  # `name:` do job `cachyos-repo-gerar`
SO_EM_EVENTO_ESPECIAL = (TRABALHO_SO_EM_TAG, TRABALHO_SO_EM_DISPARO, TRABALHO_SO_EM_DISPARO_CACHYOS)
# Os dois de disparo manual so' podem sair `skipped` FORA de `workflow_dispatch`. Num run de disparo, pulado reprova
# (D-WP1-0024, D1/D2 do CTO): o job tem de rodar nele. O trabalho de etiqueta segue a regra antiga.
TRABALHOS_DISPARO = (TRABALHO_SO_EM_DISPARO, TRABALHO_SO_EM_DISPARO_CACHYOS)
# CI-TEXTO-LEVE (GL-04 do projeto, emenda de 11/12/2026): o trabalho `texto` roda so' no pedido so' de documento,
# que nunca e' completo. Num run completo ele tem de sair `skipped`; qualquer outra conclusao reprova.
TRABALHO_TEXTO = "Texto (pedido so de documento, Fedora estatico, sem compilar)"  # `name:` do job `texto` no ci.yml
# The mutant jobs run only in a partial workflow_dispatch (modo `parcial`, refused here): in a complete run they are skipped.
TRABALHO_MUTANTE_LINUX = "Mutante Fedora (disparo parcial)"  # `name:` do job `mutante-linux` no ci.yml
TRABALHO_MUTANTE_WINDOWS = "Mutante Windows (disparo parcial)"  # `name:` do job `mutante-windows` no ci.yml
# Camada 1 do Windows (GL-04, emenda de 27/12/2026): so' roda quando a camada 2 nao roda, ou seja, fora do run completo.
TRABALHO_WINDOWS_COMPILA = "Windows so compila (MSVC, compartilhado)"  # `name:` do job `windows-compila` no ci.yml
FORA_DO_COMPLETO = {
    TRABALHO_WINDOWS_COMPILA: "camada 1 do Windows",
    TRABALHO_TEXTO: "pedido so de documento",
    TRABALHO_MUTANTE_LINUX: "disparo parcial",
    TRABALHO_MUTANTE_WINDOWS: "disparo parcial",
}
EVENTO_DISPARO = "workflow_dispatch"
MODOS_ACEITOS = ("completo",)


class Guarda(Exception):
    """Insumo ausente ou ilegivel: sai com 2, sem veredito."""


def veredito(trabalhos, modo, evento):
    """Devolve (rc, linha). rc 0 so' com modo completo, zero reprovas e todo trabalho aceito.
    rc 2 (guarda) quando o evento do run vem ausente ou vazio: nunca vira verde.

    Funcao pura: nao chama gh nem le arquivo. E' o que o autoteste trava (tests/tools/
    ci_verde_completo_selftest.py) com fixtures em memoria.
    """
    if not isinstance(evento, str) or not evento:
        return 2, "GUARDA: evento do run ausente ou vazio (sem veredito)"
    if modo not in MODOS_ACEITOS:
        return 1, f"REPROVADO: modo: {modo} recusado (o instrumento so aceita completo)"

    motivos = []
    verdes = 0
    pulados = 0
    de_ci = 0
    for trabalho in trabalhos:
        nome = trabalho.get("name", "?")
        conclusao = trabalho.get("conclusion", "")
        if conclusao == "skipped":
            pulados += 1
        if nome in FORA_DO_COMPLETO:
            # nao conta como CI de fato; num run completo so' pode sair pulado
            if conclusao == "skipped":
                verdes += 1
            elif conclusao == "":
                motivos.append(f"{nome} sem conclusao (run em curso ou dado ausente)")
            else:
                motivos.append(f"{nome} saiu {conclusao} ({FORA_DO_COMPLETO[nome]} nao roda em run completo)")
            continue
        if nome not in SO_EM_EVENTO_ESPECIAL:
            de_ci += 1
        if nome in SO_EM_EVENTO_ESPECIAL:
            if conclusao == "success":
                verdes += 1
            elif conclusao == "skipped" and (nome not in TRABALHOS_DISPARO or evento != EVENTO_DISPARO):
                verdes += 1
            elif conclusao == "skipped":
                motivos.append(f"{nome} pulado (skipped) em run de workflow_dispatch (o disparo manual tem de rodar)")
            else:
                motivos.append(f"{nome} saiu {conclusao or 'sem conclusao'}")
            continue
        if conclusao == "success":
            verdes += 1
        elif conclusao == "skipped":
            motivos.append(f"{nome} pulado (skipped) fora do trabalho de etiqueta")
        elif conclusao == "":
            motivos.append(f"{nome} sem conclusao (run em curso ou dado ausente)")
        else:
            motivos.append(f"{nome} saiu {conclusao}")

    total = len(trabalhos)
    resumo = f"trabalhos: {verdes} de {total}; pulados: {pulados}; modo: {modo}"
    if de_ci == 0:
        return 1, f"REPROVADO: zero trabalhos de CI (GL-40 do projeto); {resumo}"
    if motivos:
        return 1, "REPROVADO: " + "; ".join(motivos) + f"; {resumo}"
    return 0, resumo


def _gh(*args):
    try:
        proc = subprocess.run(["gh", *args], capture_output=True, text=True)
    except FileNotFoundError as exc:
        raise Guarda(f"gh ausente no PATH ({exc})")
    if proc.returncode != 0:
        raise Guarda(f"gh {' '.join(args)} saiu {proc.returncode}: {proc.stderr.strip()}")
    return proc.stdout


def _ler_run(run_id, repo):
    args = ["run", "view", str(run_id), "--json", "jobs,headSha,event"]
    if repo:
        args += ["-R", repo]
    try:
        return json.loads(_gh(*args))
    except json.JSONDecodeError as exc:
        raise Guarda(f"JSON de gh run view ilegivel: {exc}")


def _baixar_modo(run_id, repo, pasta):
    args = ["run", "download", str(run_id), "-n", "mudancas", "-D", pasta]
    if repo:
        args += ["-R", repo]
    _gh(*args)
    caminho = os.path.join(pasta, "mudancas.json")
    if not os.path.isfile(caminho):
        raise Guarda(f"artefato mudancas sem mudancas.json em {pasta}")
    try:
        with open(caminho, encoding="utf-8") as handle:
            dados = json.load(handle)
    except (OSError, json.JSONDecodeError) as exc:
        raise Guarda(f"mudancas.json ilegivel: {exc}")
    modo = dados.get("modo")
    if not isinstance(modo, str) or not modo:
        raise Guarda("mudancas.json sem campo modo")
    return modo


def main(argv):
    if not argv or argv[0] in ("-h", "--help"):
        print(f"uso: {SCRIPT_NAME} <run-id> [--repo <dono/nome>] [--dir-mudancas <dir>]", file=sys.stderr)
        return 2
    run_id = argv[0]
    repo = None
    pasta = None
    resto = argv[1:]
    while resto:
        flag = resto.pop(0)
        if flag == "--repo" and resto:
            repo = resto.pop(0)
        elif flag == "--dir-mudancas" and resto:
            pasta = resto.pop(0)
        else:
            print(f"{SCRIPT_NAME}: argumento desconhecido {flag!r}", file=sys.stderr)
            return 2
    try:
        if pasta is None:
            pasta = tempfile.mkdtemp(prefix="ci-verde-", dir=os.environ.get("TMPDIR") or None)
        run = _ler_run(run_id, repo)
        modo = _baixar_modo(run_id, repo, pasta)
    except Guarda as exc:
        print(f"{SCRIPT_NAME}: GUARDA - {exc}", file=sys.stderr)
        return 2
    trabalhos = run.get("jobs") or []
    rc, linha = veredito(trabalhos, modo, run.get("event"))
    if rc == 2:
        print(f"{SCRIPT_NAME}: {linha}", file=sys.stderr)
        return 2
    print(f"run {run_id} (headSha {run.get('headSha', '?')}, evento {run.get('event', '?')}): {linha}")
    return rc


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
