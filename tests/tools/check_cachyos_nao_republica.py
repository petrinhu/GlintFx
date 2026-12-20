#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# tests/tools/check_cachyos_nao_republica.py - CI-PIN-PKG-C (D-WP1-0014).
#
# Trava de nao-republicacao: nenhum passo do CI publica os pacotes do Arch
# (core, extra, multilib) que a perna CachyOS baixa do Arch Linux Archive. Por
# parecer do CLO (secao 7.2), se um passo republicar um desses arquivos, ele
# volta a ser distribuicao nossa e precisa de fonte. Regras, varridas no
# .github/workflows/ci.yml inteiro:
#   R1  nenhum actions/cache aponta para o cache do pacman, para a pasta de
#       pacotes da perna ou para a onda CachyOS;
#   R2  nenhum upload-artifact aponta para o cache ou para a pasta de trabalho
#       do gerador (trabalho/, ala/, pkgs/, cache/);
#   R3  o job cachyos-repo-gerar tem exatamente um upload-artifact, e ele sobe
#       so' a pasta publicar/;
#   R4  nenhum passo publica imagem ou release (docker push, docker commit,
#       docker save, gh release, action-gh-release). ghcr.io so' aparece na
#       chave `imagem:` da matriz, por digest do projeto (recorte da F2);
#   R5  piso (GL-40): ha job gerador, ha upload-artifact varrido, e cada passo
#       varrido e' contado na saida. Zero varredura reprova.
#
# Modos:
#   (sem argumento) confere tests/ ... .github/workflows/ci.yml da arvore.
#   --selftest      fixtures: positivo e sabotagem em cada regra, varredura vazia.

import errno
import os
import re
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
CI_YML = REPO / ".github" / "workflows" / "ci.yml"
JOB_GERADOR = "cachyos-repo-gerar"
PROIBIDOS_IMAGEM = ("docker push", "docker commit", "docker save",
                    "gh release", "action-gh-release")
# R4, recorte (F2 da imagem pronta): o ghcr.io so' aparece na chave `imagem:` da matriz,
# com 12 espacos de recuo (como as outras chaves `imagem:` do ci.yml), e so' por digest
# do proprio projeto. Puxar a imagem pelo digest nao e' publicar; tag, outro dono e
# ghcr.io num passo continuam reprovados.
IMAGEM_PULL_PERMITIDA = re.compile(
    r"^ {12}imagem: ghcr\.io/petrinhu/glintfx-ci-ubuntu@sha256:[0-9a-f]{64}\s*$")
PROIBIDOS_CACHE = ("pacman", "/var/cache", "glintfx-onda", "cachyos")
PROIBIDOS_UPLOAD = ("pacman", "/var/cache", "trabalho/", "/ala", "/pkgs", "/cache/", "glintfx-onda")


def blocos_de_passo(linhas):
    """Devolve (indice, texto) de cada passo: `- name` ou `- uses` a 6 espacos."""
    inicios = [i for i, l in enumerate(linhas) if re.match(r"^ {6}- ", l)]
    blocos = []
    for k, i in enumerate(inicios):
        fim = inicios[k + 1] if k + 1 < len(inicios) else len(linhas)
        blocos.append((i, "\n".join(linhas[i:fim])))
    return blocos


def job_gerador(linhas):
    """Texto do job cachyos-repo-gerar (do cabecalho ate o proximo job de 2 espacos)."""
    inicio = None
    for i, l in enumerate(linhas):
        if re.match(rf"^  {re.escape(JOB_GERADOR)}:\s*$", l):
            inicio = i
            break
    if inicio is None:
        return None
    fim = len(linhas)
    for j in range(inicio + 1, len(linhas)):
        if re.match(r"^  [A-Za-z0-9_-]+:\s*$", linhas[j]):
            fim = j
            break
    return linhas[inicio:fim]


def varrer(texto):
    """Devolve (erros, contagens). Funcao pura, testada pelo autoteste."""
    erros = []
    linhas = texto.splitlines()
    n_cache = n_upload = 0

    for i, bloco in blocos_de_passo(linhas):
        # So' valores de path:/key: contam; comentario de YAML (inclusive o que
        # fica entre dois passos) nao e' caminho de upload nem de cache.
        chaves = [l.split(":", 1)[1].strip().lower() for l in bloco.splitlines()
                  if re.match(r"^\s*(path|key|restore-keys):", l)]
        valores = " \n ".join(chaves)
        if "actions/cache" in bloco.lower():
            n_cache += 1
            for p in PROIBIDOS_CACHE:
                if p in valores:
                    erros.append(f"R1 linha {i + 1}: actions/cache mexe em '{p}' (pacote do Arch, GODS_LAWS.md GL-40)")
                    break
        if "actions/upload-artifact" in bloco.lower():
            n_upload += 1
            for p in PROIBIDOS_UPLOAD:
                if p in valores:
                    erros.append(f"R2 linha {i + 1}: upload-artifact aponta para '{p}' (pasta de trabalho ou cache do Arch)")
                    break

    gerador = job_gerador(linhas)
    if gerador is None:
        erros.append(f"R3: job {JOB_GERADOR} ausente (piso, GL-40)")
        n_gerador_uploads = 0
    else:
        n_gerador_uploads = 0
        for _, bloco in blocos_de_passo(gerador):
            if "actions/upload-artifact" in bloco.lower():
                n_gerador_uploads += 1
                if not re.search(r"path:\s*\$\{\{ runner\.temp \}\}/saida/publicar/", bloco):
                    erros.append(f"R3: upload do {JOB_GERADOR} nao sobe so a pasta publicar/")
        if n_gerador_uploads != 1:
            erros.append(f"R3: {JOB_GERADOR} tem {n_gerador_uploads} upload-artifact, esperado 1")

    for p in PROIBIDOS_IMAGEM:
        for i, l in enumerate(linhas):
            if p in l.lower() and not l.lstrip().startswith("#"):
                erros.append(f"R4 linha {i + 1}: '{p}' publica imagem ou release (parecer CLO 7.2)")
    for i, l in enumerate(linhas):
        if "ghcr.io" in l.lower() and not l.lstrip().startswith("#") and not IMAGEM_PULL_PERMITIDA.match(l):
            erros.append(f"R4 linha {i + 1}: 'ghcr.io' fora da chave imagem: da matriz por digest do projeto (parecer CLO 7.2)")

    if n_upload == 0:
        erros.append("R5: nenhum upload-artifact varrido (piso, GL-40)")
    contagens = {"passos_upload": n_upload, "passos_cache": n_cache,
                 "uploads_no_gerador": n_gerador_uploads if gerador is not None else 0}
    return erros, contagens


def _ci_bom():
    return "\n".join([
        "name: ci",
        "jobs:",
        "  build:",
        "    steps:",
        "      - uses: actions/cache@v4",
        "        with:",
        "          path: ~/.cache/pip",
        "      - uses: actions/upload-artifact@v7",
        "        with:",
        "          path: build/out/",
        "  cachyos-repo-gerar:",
        "    steps:",
        "      - name: gera",
        "        run: echo gera",
        "      - uses: actions/upload-artifact@v7",
        "        with:",
        "          name: cachyos-repo-onda",
        "          path: ${{ runner.temp }}/saida/publicar/",
        "",
    ])


# R6 (C5 do parecer do CLO, F1): varre TODOS os workflows e o Dockerfile da imagem.
#   (a) docker push so' no workflow da imagem, dentro do job publicar, e so' depois de
#       um passo que roda o resolvedor de fonte (resolve_fontes.py, 100% dos pares);
#   (c) o SOURCES.md entra na imagem, os tres rotulos de fonte existem e a RUN confere o
#       ONDA_STAMP do argumento; a construcao confere os rotulos (confere_fonte.py rotulos);
#   (d) a RUN final confere o copyright de cada pacote (confere_fonte.py copyright).
#   Zero workflow varrido reprova (GL-40).
R6_WORKFLOW_IMAGEM = "ci-imagem-ubuntu.yml"
R6_JOB_PUBLICAR = "publicar"
R6_RESOLVEDOR = "resolve_fontes.py"
R6_PUSH = "docker push"
R6_ROTULOS = ("glintfx.source.snapshot", "glintfx.source.list", "glintfx.source.doc")
R6_COPY_SOURCES = "COPY tools/ci/imagem/ubuntu/SOURCES.md /usr/share/doc/glintfx-ci/SOURCES.md"
R6_CHECA_ONDA = 'test -n "$arg_onda" && test "$arg_onda" = "$ONDA_STAMP"'
R6_COPYRIGHT = "confere_fonte.py copyright"
R6_CONFERE_ROTULOS = "confere_fonte.py rotulos"


def _ativas(linhas):
    return [(i, l) for i, l in enumerate(linhas) if not l.lstrip().startswith("#")]


def _bloco_job_r6(texto, nome):
    """Linhas do job `nome` (de 2 espacos), ou None se nao existe."""
    linhas = texto.splitlines()
    inicio = None
    for i, l in enumerate(linhas):
        if re.match(rf"^  {re.escape(nome)}:\s*$", l):
            inicio = i
            break
    if inicio is None:
        return None
    fim = len(linhas)
    for j in range(inicio + 1, len(linhas)):
        if re.match(r"^  [A-Za-z0-9_-]+:\s*$", linhas[j]):
            fim = j
            break
    return linhas[inicio:fim]


def varrer_r6(workflows, dockerfile):
    """Devolve (erros, contagens). Funcao pura, testada pelo autoteste."""
    erros = []
    if not workflows:
        erros.append("R6: nenhum workflow varrido (piso, GL-40)")
    n_push = 0
    for nome, texto in sorted(workflows.items()):
        for i, l in _ativas(texto.splitlines()):
            if R6_PUSH in l.lower():
                n_push += 1
                if nome != R6_WORKFLOW_IMAGEM:
                    erros.append(f"R6 {nome} linha {i + 1}: docker push fora do workflow da imagem (parecer CLO 7.2)")

    texto_img = workflows.get(R6_WORKFLOW_IMAGEM)
    if texto_img is not None:
        total_img = sum(1 for _, l in _ativas(texto_img.splitlines()) if R6_PUSH in l.lower())
        bloco = _bloco_job_r6(texto_img, R6_JOB_PUBLICAR)
        if bloco is None:
            erros.append(f"R6: job {R6_JOB_PUBLICAR} ausente no workflow da imagem")
        else:
            ativos = _ativas(bloco)
            pushes = [i for i, l in ativos if R6_PUSH in l.lower()]
            resolvedores = [i for i, l in ativos if R6_RESOLVEDOR in l]
            if len(pushes) != total_img:
                erros.append(f"R6: docker push fora do job {R6_JOB_PUBLICAR} no workflow da imagem")
            if not pushes:
                erros.append(f"R6: job {R6_JOB_PUBLICAR} sem docker push")
            for p in pushes:
                if not any(r < p for r in resolvedores):
                    erros.append(f"R6: docker push sem o resolvedor de fonte antes dele ({R6_RESOLVEDOR}, 100% dos pares)")
                    break
        if R6_CONFERE_ROTULOS not in texto_img:
            erros.append("R6 c: a construcao nao confere os rotulos de fonte (confere_fonte.py rotulos, C4)")

    if R6_COPY_SOURCES not in dockerfile:
        erros.append("R6 c: o Dockerfile nao copia o SOURCES.md para a imagem")
    for chave in R6_ROTULOS:
        if f"{chave}=" not in dockerfile:
            erros.append(f"R6 c: o Dockerfile nao grava o rotulo {chave} (C4)")
    if R6_CHECA_ONDA not in dockerfile:
        erros.append("R6 c: o Dockerfile nao confere o ONDA_STAMP do argumento contra o wave-stamp.env (C4)")
    if R6_COPYRIGHT not in dockerfile:
        erros.append("R6 d: o Dockerfile nao confere o copyright de cada pacote (C3)")
    return erros, {"workflows_varridos": len(workflows), "pushes_r6": n_push}


def _ci_imagem_bom():
    return "\n".join([
        "name: imagem",
        "jobs:",
        "  construir:",
        "    steps:",
        "      - name: rotulos",
        "        run: python3 tools/ci/imagem/ubuntu/confere_fonte.py rotulos --onda x",
        "  publicar:",
        "    steps:",
        "      - name: resolver",
        "        run: sh -c 'python3 /t/resolve_fontes.py --onda x'",
        "      - name: publicar",
        "        run: docker push tag",
        "",
    ])


def _dockerfile_bom():
    return "\n".join([
        "COPY tools/ci/imagem/ubuntu/SOURCES.md /usr/share/doc/glintfx-ci/SOURCES.md",
        'LABEL glintfx.source.snapshot="x" \\',
        '      glintfx.source.list="y" \\',
        '      glintfx.source.doc="z"',
        '    test -n "$arg_onda" && test "$arg_onda" = "$ONDA_STAMP"; \\',
        "    python3 /opt/x/confere_fonte.py copyright --lista l --raiz /; \\",
        "",
    ])


def _autoteste_r6(falhas_ref):
    def controle(nome, erros, esperar_erro):
        ok = bool(erros) == esperar_erro
        print(f"selftest {nome}: {'ok' if ok else 'FALHOU'} ({len(erros)} erro(s))")
        if not ok:
            falhas_ref[0] += 1

    wf = {"ci.yml": _ci_bom(), "ci-imagem-ubuntu.yml": _ci_imagem_bom()}
    df = _dockerfile_bom()
    controle("R6 positivo: workflows e imagem como devem ser passam", varrer_r6(wf, df)[0], False)
    controle("R6 negativo a: docker push no ci.yml", varrer_r6(dict(wf, **{"ci.yml": _ci_bom() + "      - run: docker push x\n"}), df)[0], True)
    sem_resolver = _ci_imagem_bom().replace("resolve_fontes.py", "outro.py")
    controle("R6 negativo a: publicar sem o resolvedor de fonte", varrer_r6(dict(wf, **{"ci-imagem-ubuntu.yml": sem_resolver}), df)[0], True)
    fora = _ci_imagem_bom().replace("      - name: resolver\n        run: sh -c 'python3 /t/resolve_fontes.py --onda x'\n", "")
    fora = fora.replace("  construir:\n", "  construir:\n    steps:\n      - run: sh -c 'python3 /t/resolve_fontes.py --onda x'\n", 1)
    controle("R6 negativo a: resolvedor fora do job publicar", varrer_r6(dict(wf, **{"ci-imagem-ubuntu.yml": fora}), df)[0], True)
    ordem = _ci_imagem_bom().replace("docker push tag", "docker push tag\n        run: sh -c 'python3 /t/resolve_fontes.py --onda x'")
    ordem = ordem.replace("      - name: resolver\n        run: sh -c 'python3 /t/resolve_fontes.py --onda x'\n", "")
    controle("R6 negativo a: o push vem antes do resolvedor", varrer_r6(dict(wf, **{"ci-imagem-ubuntu.yml": ordem}), df)[0], True)
    controle("R6 negativo c: sem COPY do SOURCES.md", varrer_r6(wf, df.replace("COPY tools/ci/imagem/ubuntu/SOURCES.md", "COPY outro"))[0], True)
    controle("R6 negativo c: sem o rotulo glintfx.source.snapshot", varrer_r6(wf, df.replace('glintfx.source.snapshot="x"', 'outro="x"'))[0], True)
    controle("R6 negativo c: sem a checagem do ONDA_STAMP do argumento", varrer_r6(wf, df.replace('test -n "$arg_onda"', 'true'))[0], True)
    controle("R6 negativo d: sem a conferencia de copyright no Dockerfile", varrer_r6(wf, df.replace("confere_fonte.py copyright", "outro.py"))[0], True)
    sem_rotulos_ci = _ci_imagem_bom().replace("confere_fonte.py rotulos", "outro.py")
    controle("R6 negativo c: a construcao nao confere os rotulos", varrer_r6(dict(wf, **{"ci-imagem-ubuntu.yml": sem_rotulos_ci}), df)[0], True)
    controle("R6 varredura vazia (zero workflows) reprova", varrer_r6({}, df)[0], True)


def workflows_da_pasta(pasta):
    """Le os *.yml da pasta: devolve ({nome: texto}, vinculos para diretorio pulados).
    GATE-SYMLINK-ENUMERATION: vinculo para DIRETORIO nao e' workflow; sai da varredura sem ser
    aberto (abrir daria IsADirectoryError) e main declara a contagem."""
    lidos, pulados = {}, 0
    for p in pasta.glob("*.yml"):
        if p.is_symlink() and p.is_dir():
            pulados += 1
            continue
        lidos[p.name] = p.read_text(encoding="utf-8")
    return lidos, pulados


# GATE-SYMLINK-ENUMERATION (GL-40): vinculo simbolico para DIRETORIO em .github/workflows nao e
# workflow. Os controles montam uma pasta temporaria com um vinculo para diretorio e outro para
# arquivo, e rodam workflows_da_pasta de verdade. Quando o SO RECUSA criar o vinculo (falta de
# privilegio), o controle se declara PULADO e nao conta como OK. So reprova se TODOS os controles
# de vinculo pularem num posix (SELFTEST-PULO-ENGOLE-VERDE, GL-40).


def _symlink_ou_pulo(alvo, link, is_dir):
    rel = os.path.relpath(alvo, start=os.path.dirname(link))
    try:
        os.symlink(rel, link, target_is_directory=is_dir)
    except (OSError, NotImplementedError) as exc:
        print(f"selftest: controle de vinculo PULADO (o SO recusou vinculo simbolico: {exc!r}; declarado, nao conta como OK)")
        return False
    return True


def _autoteste_vinculos_diretorio():
    """Devolve (falhas, pulados): pulados e' 2 quando o SO recusou os dois vinculos."""
    with tempfile.TemporaryDirectory(dir=os.environ.get("TMPDIR") or None) as tmp:
        pasta = Path(tmp) / "workflows"
        pasta.mkdir()
        (pasta / "ci.yml").write_text("name: ci\n", encoding="utf-8")
        alvo_dir = Path(tmp) / "alvo-dir"
        alvo_dir.mkdir()
        alvo_arq = Path(tmp) / "alvo.txt"
        alvo_arq.write_text("name: arq\n", encoding="utf-8")
        ok_link_dir = _symlink_ou_pulo(alvo_dir, pasta / "zz-dlink.yml", True)
        ok_link_arq = _symlink_ou_pulo(alvo_arq, pasta / "zz-flink.yml", False)
        if not (ok_link_dir and ok_link_arq):
            print("selftest SYMLINK-DIR: PULADO (o SO recusou vinculo simbolico; declarado)")
            print("selftest SYMLINK-ARQUIVO: PULADO (o SO recusou vinculo simbolico; declarado)")
            return 0, 2
        try:
            lidos, pulados = workflows_da_pasta(pasta)
        except OSError as exc:
            print(f"selftest SYMLINK-DIR FALHOU (vinculo para diretorio deve ser pulado e declarado, nunca aberto): {exc}")
            return 1, 0
        ok_dir = "zz-dlink.yml" not in lidos and pulados == 1
        ok_arq = lidos.get("zz-flink.yml") == "name: arq\n"
        print(f"selftest SYMLINK-DIR: {'ok' if ok_dir else 'FALHOU'} (vinculo para diretorio fora da varredura, contado={pulados})")
        print(f"selftest SYMLINK-ARQUIVO: {'ok' if ok_arq else 'FALHOU'} (vinculo para arquivo continua lido)")
        return (not ok_dir) + (not ok_arq), 0


def _autoteste_recusa_declara_pulo():
    """SYMLINK-RECUSADO: com o SO recusando vinculo, os dois controles de vinculo tem de se
    declarar PULADOS, nunca OK. Devolve True quando a declaracao acontece."""
    saved = os.symlink

    def recusa(*_args, **_kwargs):
        raise OSError(errno.EPERM, "vinculo recusado pelo SO (controle simulado)")

    os.symlink = recusa
    try:
        falhas, pulados = _autoteste_vinculos_diretorio()
    finally:
        os.symlink = saved
    ok = falhas == 0 and pulados == 2
    print(f"selftest SYMLINK-RECUSADO {'OK' if ok else 'FALHOU'} (o SO que recusa vinculo declara PULADO, nunca True)")
    return ok


def _autoteste():
    falhas = 0
    base = _ci_bom()

    def controle(nome, texto, esperar_erro):
        nonlocal falhas
        erros, cont = varrer(texto)
        ok = bool(erros) == esperar_erro
        print(f"selftest {nome}: {'ok' if ok else 'FALHOU'} ({len(erros)} erro(s), uploads varridos={cont.get('passos_upload', 0)})")
        if not ok:
            falhas += 1

    controle("positivo: ci sem republicacao passa", base, False)
    controle("negativo R1: cache do pacman", base.replace("path: ~/.cache/pip", "path: /var/cache/pacman/pkg"), True)
    controle("negativo R2: artifact com a pasta de trabalho", base.replace("path: build/out/", "path: ${{ runner.temp }}/saida/trabalho/ala/"), True)
    controle("negativo R3: gerador com dois uploads", base.replace("          path: ${{ runner.temp }}/saida/publicar/",
             "          path: ${{ runner.temp }}/saida/publicar/\n      - uses: actions/upload-artifact@v7\n        with:\n          path: x/"), True)
    controle("negativo R3: gerador sobe a pasta inteira", base.replace("saida/publicar/", "saida/"), True)
    controle("negativo R4: docker push no ci", base + "      - run: docker push ghcr.io/x/y\n", True)
    controle("negativo R4: gh release", base + "      - run: gh release create v1\n", True)
    # R4 (recorte, D-WP1-0406 nao; ver o commit): a chave imagem: da matriz pode apontar
    # para a imagem do proprio projeto, SO' por digest. Tag, outro dono e ghcr.io num passo
    # continuam reprovados.
    img_ok = "ghcr.io/petrinhu/glintfx-ci-ubuntu@sha256:" + "a" * 64
    controle("positivo R4: imagem da matriz por digest do proprio projeto passa",
             base + "            imagem: " + img_ok + "\n", False)
    controle("negativo R4: imagem da matriz com tag e digest",
             base + "            imagem: ghcr.io/petrinhu/glintfx-ci-ubuntu:onda-x@sha256:" + "a" * 64 + "\n", True)
    controle("negativo R4: imagem da matriz so' por tag",
             base + "            imagem: ghcr.io/petrinhu/glintfx-ci-ubuntu:latest\n", True)
    controle("negativo R4: imagem da matriz de outro dono",
             base + "            imagem: ghcr.io/outro/x@sha256:" + "a" * 64 + "\n", True)
    controle("negativo R4: digest com 63 digitos",
             base + "            imagem: ghcr.io/petrinhu/glintfx-ci-ubuntu@sha256:" + "a" * 63 + "\n", True)
    controle("negativo R4: ghcr.io num passo run, mesmo com digest do projeto",
             base + "      - run: docker pull " + img_ok + "\n", True)
    controle("negativo R5: sem nenhum upload", base.replace("uses: actions/upload-artifact@v7", "uses: actions/checkout@v4"), True)
    controle("negativo R3: sem job gerador", base.replace("  cachyos-repo-gerar:", "  outro:"), True)

    falhas_r6 = [0]
    _autoteste_r6(falhas_r6)
    falhas += falhas_r6[0]

    falhas_sym, pulados_sym = _autoteste_vinculos_diretorio()
    falhas += falhas_sym
    if pulados_sym == 2 and os.name == "posix":
        print("selftest VINCULO-RECUSADO-NUM-POSIX FALHOU (todos os controles de vinculo pulados num posix)")
        falhas += 1
    falhas += 0 if _autoteste_recusa_declara_pulo() else 1

    erros_vazio, _ = varrer("")
    ok_vazio = any("piso" in e or "R5" in e for e in erros_vazio) and bool(erros_vazio)
    print(f"selftest varredura vazia reprova: {'ok' if ok_vazio else 'FALHOU'} ({len(erros_vazio)} erro(s))")
    if not ok_vazio:
        falhas += 1

    if falhas:
        print(f"check_cachyos_nao_republica: {falhas} controle(s) falharam")
        return 1
    print("check_cachyos_nao_republica: selftest verde")
    return 0


def main(argv):
    if argv == ["--selftest"]:
        return _autoteste()
    if argv:
        print("uso: check_cachyos_nao_republica.py [--selftest]", file=sys.stderr)
        return 2
    texto = CI_YML.read_text(encoding="utf-8")
    erros, cont = varrer(texto)
    workflows, vinculos_dir = workflows_da_pasta(REPO / ".github" / "workflows")
    if vinculos_dir:
        print(f"check_cachyos_nao_republica: {vinculos_dir} vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)")
    dockerfile = (REPO / "tools" / "ci" / "imagem" / "ubuntu" / "Dockerfile").read_text(encoding="utf-8")
    erros6, cont6 = varrer_r6(workflows, dockerfile)
    erros = erros + erros6
    cont.update(cont6)
    resumo = ", ".join(f"{k}={v}" for k, v in cont.items())
    if cont.get("passos_upload", 0) == 0:
        print(f"check_cachyos_nao_republica: REPROVADO, zero upload varrido ({resumo}) (GL-40)", file=sys.stderr)
        return 1
    if erros:
        print(f"check_cachyos_nao_republica: REPROVADO ({resumo})", file=sys.stderr)
        for e in erros:
            print(f"  - {e}", file=sys.stderr)
        return 1
    print(f"check_cachyos_nao_republica: OK ({resumo})")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
