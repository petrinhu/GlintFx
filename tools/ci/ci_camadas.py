#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# ci_camadas.py - camadas de sistema do CI e conferencia da rodada (GODS_LAWS.md GL-04, emenda de 27/12/2026, e GL-40).
# Camada 1: Fedora e CachyOS completos e o Windows so' compilando (PR de fatia). Camada 2: Windows completo, Ubuntu e
# Arch (envio ao main, PR com o rotulo `fecha-parte`, disparo completo). O rotulo `ci-completo` fecha a fatia: camada
# 1 sem selecao de teste. No envio ao main, uma camada pode vir de outra rodada (tools/ci/ci_reuso.py). So biblioteca
# padrao (GL-07 do projeto).
#
# Usage:
#   ci_camadas.py decidir --mudancas <mudancas.json> --saida <arquivo>
#       trabalho `mudancas`: grava camada1 e camada2 em <arquivo> (GITHUB_OUTPUT) e o modo final em mudancas.json.
#       Ambiente: EVENT_NAME, DISPARO_MODO, LABELS_JSON, MODO, REUSO_CAMADA1, REUSO_CAMADA2.
#   ci_camadas.py conferir [--resumo <arquivo>]
#       trabalho `final`: sai 1 se um trabalho falhou ou foi cancelado, se um trabalho que o modo pede nao terminou em
#       success, ou se o modo ou o trabalho nao esta na tabela. Ambiente: NEEDS (toJSON(needs)), EVENT_NAME, REF_TYPE,
#       DISPARO_MODO, DISPARO_JOB, LABELS_JSON (os rotulos do PR: as camadas da rodada tem de ser as que eles pedem).

import argparse
import json
import os
import sys

ROTULO_PARTE = "fecha-parte"
SEMPRE = {"mudancas", "gitleaks"}
CAMADA1 = {"linux", "wayland-container", "lint", "ps-syntax", "sandbox", "sanitizer", "gl-codegen-host-cross", "clang", "fuzz"}
CAMADA2 = {
    "linux-camada2", "windows", "wayland-container-arch", "windows-lint", "windows-sanitizer",
    "windows-sanitizer-poligono", "windows-debug", "windows-debug-poligono", "windows-debug-varredura",
    "windows-montagem",
}
QUALQUER_CAMADA = {"parity", "debug"}
SO_NA_CAMADA1 = {"windows-compila"}  # o job `windows` da camada 2 ja' compila tudo
SO_TEXTO = {"linux", "parity"}
SO_DOCUMENTO = {"texto"}
SO_ETIQUETA = {"version-tag", "gitleaks"}  # o que a etiqueta roda (CI-SEGREDOS-NA-MARCA)
DISPARO_PARCIAL = {
    "fedora-lock": "fedora-lock",
    "cachyos-repo-gerar": "cachyos-repo-gerar",
    "mutante-fedora-compartilhado": "mutante-linux",
    "mutante-fedora-estatico": "mutante-linux",
    "mutante-windows-compartilhado": "mutante-windows",
    "mutante-windows-estatico": "mutante-windows",
    "mutante-wayland-plain": "wayland-container",
    "mutante-wayland-asan": "wayland-container",
}
SO_NO_PARCIAL = set(DISPARO_PARCIAL.values()) - CAMADA1  # geradores e mutantes: so' quando pedidos pelo nome
CONHECIDOS = (SEMPRE | CAMADA1 | CAMADA2 | QUALQUER_CAMADA | SO_NA_CAMADA1 | SO_DOCUMENTO | SO_ETIQUETA
              | SO_NO_PARCIAL)


def e_parcial(evento, disparo_modo):
    return evento == "workflow_dispatch" and disparo_modo != "completo"


def camadas(evento, disparo_modo, rotulos, modo):
    """(camada1, camada2): o que roda neste envio. Evento fora do PR e fora do disparo parcial roda tudo."""
    if modo not in ("completo", "subconjunto", "texto-sem-leitor"):
        raise ValueError(f"modo desconhecido: {modo!r}")
    if e_parcial(evento, disparo_modo) or modo == "texto-sem-leitor":
        return False, False
    return True, evento != "pull_request" or ROTULO_PARTE in rotulos


def modo_gravado(modo, camada2, reuso=False):
    """Modo que o ci_verde_completo.py le em mudancas.json: so' a rodada que executou as duas camadas fica `completo`."""
    if modo != "completo":
        return modo
    return "completo-reuso" if reuso else "completo" if camada2 else "completo-fatia"


def esperados(saidas, evento, ref_type, disparo_modo, disparo_job, rotulos):
    """Trabalhos que tem de terminar em success. ValueError = modo que a tabela nao conhece."""
    if ref_type == "tag":
        return set(SO_ETIQUETA)
    if e_parcial(evento, disparo_modo):
        if disparo_job not in DISPARO_PARCIAL:
            raise ValueError(f"disparo parcial de trabalho desconhecido: {disparo_job!r}")
        return SEMPRE | {DISPARO_PARCIAL[disparo_job]}
    modo = saidas.get("modo")
    if modo not in ("completo", "subconjunto", "texto-sem-leitor"):
        raise ValueError(f"modo desconhecido: {modo!r}")
    ligada = {}
    for camada, pedida in zip(("camada1", "camada2"), camadas(evento, disparo_modo, rotulos, modo)):
        if saidas.get(camada) not in ("true", "false"):
            raise ValueError(f"saida {camada} do trabalho mudancas ausente ou invalida: {saidas.get(camada)!r}")
        ligada[camada] = saidas[camada] == "true"
        if evento != "pull_request" and not ligada[camada] and not (evento == "push" and saidas.get(f"reuso_{camada}")):
            raise ValueError(f"evento {evento!r} tem de rodar as duas camadas: {camada} nem rodou nem foi reaproveitada")
        if evento == "pull_request" and ligada[camada] != pedida:
            raise ValueError(f"{camada} saiu {saidas[camada]}, e o modo {modo} com os rotulos {rotulos} pede {str(pedida).lower()}")
    if modo == "texto-sem-leitor":
        return set(SEMPRE)
    if saidas.get("so_documento") == "true":
        return SEMPRE | SO_DOCUMENTO
    if saidas.get("so_texto") == "true":
        return SEMPRE | SO_TEXTO
    espera = set(SEMPRE)
    if ligada["camada1"]:
        espera |= CAMADA1 | QUALQUER_CAMADA
        if not ligada["camada2"]:
            espera |= SO_NA_CAMADA1
    if saidas.get("texto_reuso") == "true":
        espera |= SO_DOCUMENTO
    if ligada["camada2"]:
        espera |= CAMADA2 | QUALQUER_CAMADA
    return espera


def conferir(needs, evento, ref_type, disparo_modo, disparo_job, rotulos):
    """Motivos de reprovacao (lista vazia = aprovado)."""
    motivos = [f"trabalho fora da tabela: {job}" for job in sorted(set(needs) - CONHECIDOS)]
    for job, info in sorted(needs.items()):
        if (info or {}).get("result") in ("failure", "cancelled"):
            motivos.append(f"{job} terminou em {info['result']}")
    try:
        espera = esperados((needs.get("mudancas") or {}).get("outputs") or {}, evento, ref_type, disparo_modo, disparo_job, rotulos)
    except ValueError as exc:
        return motivos + [str(exc)]
    for job in sorted(espera):
        resultado = (needs.get(job) or {}).get("result")
        if resultado not in ("success", "failure", "cancelled"):
            motivos.append(f"{job} e' pedido por este modo e terminou em {resultado!r}")
    return motivos


def descricao(needs, evento, ref_type, disparo_modo, disparo_job):
    if ref_type == "tag":
        return "etiqueta"
    if e_parcial(evento, disparo_modo):
        return f"disparo parcial ({disparo_job})"
    s = (needs.get("mudancas") or {}).get("outputs") or {}
    return (f"evento {evento}, modo {s.get('modo')}, camada 1: {s.get('camada1')}, camada 2: {s.get('camada2')}, "
            f"so_texto: {s.get('so_texto')}, so_documento: {s.get('so_documento')}, "
            f"camada 1 da rodada: {s.get('reuso_camada1') or 'esta'}, camada 2 da rodada: {s.get('reuso_camada2') or 'esta'}")


def cmd_decidir(args):
    evento = os.environ["EVENT_NAME"]
    rotulos = json.loads(os.environ.get("LABELS_JSON") or "[]") or []
    modo = os.environ["MODO"]
    c1, c2 = camadas(evento, os.environ.get("DISPARO_MODO", ""), rotulos, modo)
    reuso1, reuso2 = (evento == "push" and bool(os.environ.get(f"REUSO_CAMADA{c}")) for c in "12")
    c1, c2 = c1 and not reuso1, c2 and not reuso2
    with open(args.mudancas, encoding="utf-8") as handle:
        dados = json.load(handle)
    dados["modo"] = modo_gravado(dados["modo"], c2, reuso1 or reuso2)
    with open(args.mudancas, "w", encoding="utf-8") as handle:
        json.dump(dados, handle, ensure_ascii=False, indent=2)
    with open(args.saida, "a", encoding="utf-8") as handle:
        handle.write(f"camada1={str(c1).lower()}\ncamada2={str(c2).lower()}\n")
    print(f"- camada 1: **{str(c1).lower()}**; camada 2: **{str(c2).lower()}** (modo gravado: {dados['modo']})")
    return 0


def cmd_conferir(args):
    needs = json.loads(os.environ["NEEDS"])
    contexto = (os.environ.get("EVENT_NAME", ""), os.environ.get("REF_TYPE", ""), os.environ.get("DISPARO_MODO", ""),
                os.environ.get("DISPARO_JOB", ""))
    motivos = conferir(needs, *contexto, json.loads(os.environ["LABELS_JSON"]) or [])
    linhas = [f"rodada: {descricao(needs, *contexto)}"]
    linhas += [f"  {job}: {(info or {}).get('result')}" for job, info in sorted(needs.items())]
    linhas += [f"REPROVADO: {motivo}" for motivo in motivos] or ["APROVADO: todo trabalho que este modo pede terminou em success"]
    print("\n".join(linhas))
    if args.resumo:
        with open(args.resumo, "a", encoding="utf-8") as handle:
            handle.write("\n".join(["### Final", "```", *linhas, "```", ""]))
    return 1 if motivos else 0


def main(argv=None):
    parser = argparse.ArgumentParser(description="camadas de sistema do CI e conferencia da rodada")
    sub = parser.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("decidir")
    p.add_argument("--mudancas", required=True)
    p.add_argument("--saida", required=True)
    p.set_defaults(func=cmd_decidir)
    p = sub.add_parser("conferir")
    p.add_argument("--resumo")
    p.set_defaults(func=cmd_conferir)
    args = parser.parse_args(argv)
    return args.func(args)


if __name__ == "__main__":
    sys.exit(main())
