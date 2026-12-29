#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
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
#       chave `imagem:` da matriz, por digest do projeto, e so' as imagens do
#       Ubuntu e do Arch (CachyOS e pacotes de fontes continuam reprovados);
#   R5  piso (GL-40): ha job gerador, ha upload-artifact varrido, e cada passo
#       varrido e' contado na saida. Zero varredura reprova.
#
# Modos:
#   (sem argumento) confere tests/ ... .github/workflows/ci.yml da arvore.
#   --selftest      fixtures: positivo e sabotagem em cada regra, varredura vazia.

import contextlib
import errno
import io
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
CI_YML = REPO / ".github" / "workflows" / "ci.yml"
JOB_GERADOR = "cachyos-repo-gerar"
PROIBIDOS_IMAGEM = ("docker push", "docker commit", "docker save",
                    "gh release", "action-gh-release")
# R4, recorte (F2 da imagem pronta, e CI-IMAGEM-ARCH): o ghcr.io so' aparece na chave `imagem:` da matriz,
# com 12 espacos de recuo (como as outras chaves `imagem:` do ci.yml), e so' por digest
# do proprio projeto, numa lista fechada de duas imagens (ubuntu e arch). Puxar a imagem pelo digest nao e' publicar; tag, outro dono, outra imagem e
# ghcr.io num passo continuam reprovados.
IMAGEM_PULL_PERMITIDA = re.compile(
    r"^ {12}imagem: ghcr\.io/petrinhu/glintfx-ci-(?:ubuntu|arch)@sha256:[0-9a-f]{64}\s*$")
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


# R6 (C5 do parecer do CLO, F1): varre TODOS os workflows e os Dockerfiles das imagens da
# tabela fechada R6_IMAGENS (sem glob). Cada entrada exige todas as clausulas:
#   (a) docker push so' no job publicar do workflow da tabela, e so' depois de um passo que
#       roda `resolve_fontes.py --conferir` (copia das fontes conferida, 100% dos pares);
#   (c) o SOURCES.md do PROPRIO diretorio entra na imagem, os tres rotulos de fonte existem,
#       a RUN confere o ONDA_STAMP do argumento e a construcao roda confere_fonte.py rotulos;
#   (d) a RUN final confere a licenca de cada pacote (copyright no Ubuntu, licencas no Arch).
#   Workflow fora da tabela com docker push reprova. Zero workflow varrido reprova (GL-40).
R6_IMAGENS = {
    "ci-imagem-ubuntu.yml": ("ubuntu", "confere_fonte.py copyright"),
    "ci-imagem-arch.yml": ("arch", "confere_fonte.py licencas"),
}
R6_JOB_PUBLICAR = "publicar"
R6_CONFERIR = "resolve_fontes.py --conferir"
R6_PUSH = "docker push"
R6_ROTULOS = ("glintfx.source.snapshot", "glintfx.source.list", "glintfx.source.doc")
R6_CHECA_ONDA = 'test -n "$arg_onda" && test "$arg_onda" = "$ONDA_STAMP"'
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


def _r6_imagem(nome, texto, dockerfile):
    """Erros de uma entrada da tabela: o workflow e o Dockerfile dela."""
    diretorio, licenca = R6_IMAGENS[nome]
    caminho = f"{diretorio}/Dockerfile"
    erros = []
    if texto is None:
        erros.append(f"R6 {nome}: workflow da tabela ausente")
    else:
        total = sum(1 for _, l in _ativas(texto.splitlines()) if R6_PUSH in l.lower())
        bloco = _bloco_job_r6(texto, R6_JOB_PUBLICAR)
        if bloco is None:
            erros.append(f"R6 {nome}: job {R6_JOB_PUBLICAR} ausente")
        else:
            ativos = _ativas(bloco)
            pushes = [i for i, l in ativos if R6_PUSH in l.lower()]
            conferidos = [i for i, l in ativos if R6_CONFERIR in l]
            if len(pushes) != total:
                erros.append(f"R6 {nome}: docker push fora do job {R6_JOB_PUBLICAR}")
            if not pushes:
                erros.append(f"R6 {nome}: job {R6_JOB_PUBLICAR} sem docker push")
            if any(not any(c < p for c in conferidos) for p in pushes):
                erros.append(f"R6 {nome}: docker push sem {R6_CONFERIR} antes dele (100% dos pares)")
        if R6_CONFERE_ROTULOS not in texto:
            erros.append(f"R6 c {nome}: a construcao nao confere os rotulos de fonte (confere_fonte.py rotulos, C4)")
    if dockerfile is None:
        return erros + [f"R6: {caminho} ausente"]
    ativas = "\n".join(l for _, l in _ativas(dockerfile.splitlines()))
    if f"COPY tools/ci/imagem/{diretorio}/SOURCES.md /usr/share/doc/glintfx-ci/SOURCES.md" not in ativas:
        erros.append(f"R6 c: {caminho} nao copia o SOURCES.md do proprio diretorio para a imagem")
    for chave in R6_ROTULOS:
        if f"{chave}=" not in ativas:
            erros.append(f"R6 c: {caminho} nao grava o rotulo {chave} (C4)")
    if R6_CHECA_ONDA not in ativas:
        erros.append(f"R6 c: {caminho} nao confere o ONDA_STAMP do argumento contra o wave-stamp.env (C4)")
    if licenca not in ativas:
        erros.append(f"R6 d: {caminho} nao confere a licenca de cada pacote ({licenca}, C3)")
    return erros


def varrer_r6(workflows, dockerfile, dockerfile_arch=None):
    """Devolve (erros, contagens). Funcao pura, testada pelo autoteste."""
    erros = []
    if not workflows:
        erros.append("R6: nenhum workflow varrido (piso, GL-40)")
    n_push = 0
    for nome, texto in sorted(workflows.items()):
        for i, l in _ativas(texto.splitlines()):
            if R6_PUSH in l.lower():
                n_push += 1
                if nome not in R6_IMAGENS:
                    erros.append(f"R6 {nome} linha {i + 1}: docker push fora da tabela de imagens (parecer CLO 7.2)")
    dockerfiles = {"ubuntu": dockerfile, "arch": dockerfile_arch}
    for nome, (diretorio, _) in R6_IMAGENS.items():
        erros += _r6_imagem(nome, workflows.get(nome), dockerfiles[diretorio])
    return erros, {"workflows_varridos": len(workflows), "pushes_r6": n_push, "imagens_r6": len(R6_IMAGENS)}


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
        "        run: sh -c 'python3 /t/resolve_fontes.py --conferir /copia'",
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


def _ci_arch_bom():
    return (_ci_imagem_bom().replace("tools/ci/imagem/ubuntu/", "tools/ci/imagem/arch/")
            .replace("name: imagem", "name: imagem-arch"))


def _dockerfile_arch_bom():
    return (_dockerfile_bom().replace("tools/ci/imagem/ubuntu/", "tools/ci/imagem/arch/")
            .replace("confere_fonte.py copyright", "confere_fonte.py licencas"))


def _autoteste_r6_arch(falhas_ref):
    wf = {"ci.yml": _ci_bom(), "ci-imagem-ubuntu.yml": _ci_imagem_bom(), "ci-imagem-arch.yml": _ci_arch_bom()}
    df, dfa = _dockerfile_bom(), _dockerfile_arch_bom()

    def controle(nome, erros, marca):
        ok = not erros if marca is None else any(marca in e for e in erros)
        print(f"selftest {nome}: {'ok' if ok else 'FALHOU'} ({len(erros)} erro(s))")
        if not ok:
            falhas_ref[0] += 1

    def com(nome, texto):
        return dict(wf, **{nome: texto})

    controle("R6 positivo: Arch como deve ser passa", varrer_r6(wf, df, dfa)[0], None)
    controle("R6 negativo a: publicar do Arch sem --conferir antes do push",
             varrer_r6(com("ci-imagem-arch.yml", _ci_arch_bom().replace("--conferir", "--lista")), df, dfa)[0],
             "ci-imagem-arch.yml: docker push sem resolve_fontes.py --conferir")
    controle("R6 negativo a: publicar do Ubuntu sem --conferir antes do push",
             varrer_r6(com("ci-imagem-ubuntu.yml", _ci_imagem_bom().replace("--conferir", "--onda")), df, dfa)[0],
             "ci-imagem-ubuntu.yml: docker push sem resolve_fontes.py --conferir")
    controle("R6 negativo c: Dockerfile do Arch com o SOURCES.md do Ubuntu",
             varrer_r6(wf, df, dfa.replace("imagem/arch/SOURCES.md", "imagem/ubuntu/SOURCES.md"))[0],
             "arch/Dockerfile nao copia o SOURCES.md")
    controle("R6 negativo d: Dockerfile do Arch sem a licencas que reprova",
             varrer_r6(wf, df, dfa.replace("confere_fonte.py licencas", "true"))[0],
             "arch/Dockerfile nao confere a licenca")
    controle("R6 negativo a: ci-imagem-cachyos.yml com docker push",
             varrer_r6(com("ci-imagem-cachyos.yml", _ci_arch_bom()), df, dfa)[0],
             "ci-imagem-cachyos.yml linha")
    controle("R6 negativo: Dockerfile da tabela ausente", varrer_r6(wf, df, None)[0], "arch/Dockerfile ausente")


def _autoteste_r6(falhas_ref):
    def controle(nome, erros, esperar_erro):
        ok = bool(erros) == esperar_erro
        print(f"selftest {nome}: {'ok' if ok else 'FALHOU'} ({len(erros)} erro(s))")
        if not ok:
            falhas_ref[0] += 1

    wf = {"ci.yml": _ci_bom(), "ci-imagem-ubuntu.yml": _ci_imagem_bom(), "ci-imagem-arch.yml": _ci_arch_bom()}
    df = _dockerfile_bom()
    dfa = _dockerfile_arch_bom()

    def r6(workflows, dockerfile):
        return varrer_r6(workflows, dockerfile, dfa)

    controle("R6 positivo: workflows e imagem como devem ser passam", r6(wf, df)[0], False)
    controle("R6 negativo a: docker push no ci.yml", r6(dict(wf, **{"ci.yml": _ci_bom() + "      - run: docker push x\n"}), df)[0], True)
    sem_resolver = _ci_imagem_bom().replace("resolve_fontes.py", "outro.py")
    controle("R6 negativo a: publicar sem o resolvedor de fonte", r6(dict(wf, **{"ci-imagem-ubuntu.yml": sem_resolver}), df)[0], True)
    fora = _ci_imagem_bom().replace("      - name: resolver\n        run: sh -c 'python3 /t/resolve_fontes.py --conferir /copia'\n", "")
    fora = fora.replace("  construir:\n", "  construir:\n    steps:\n      - run: sh -c 'python3 /t/resolve_fontes.py --conferir /copia'\n", 1)
    controle("R6 negativo a: resolvedor fora do job publicar", r6(dict(wf, **{"ci-imagem-ubuntu.yml": fora}), df)[0], True)
    ordem = _ci_imagem_bom().replace("docker push tag", "docker push tag\n        run: sh -c 'python3 /t/resolve_fontes.py --conferir /copia'")
    ordem = ordem.replace("      - name: resolver\n        run: sh -c 'python3 /t/resolve_fontes.py --conferir /copia'\n", "")
    controle("R6 negativo a: o push vem antes do resolvedor", r6(dict(wf, **{"ci-imagem-ubuntu.yml": ordem}), df)[0], True)
    controle("R6 negativo c: sem COPY do SOURCES.md", r6(wf, df.replace("COPY tools/ci/imagem/ubuntu/SOURCES.md", "COPY outro"))[0], True)
    controle("R6 negativo c: sem o rotulo glintfx.source.snapshot", r6(wf, df.replace('glintfx.source.snapshot="x"', 'outro="x"'))[0], True)
    controle("R6 negativo c: sem a checagem do ONDA_STAMP do argumento", r6(wf, df.replace('test -n "$arg_onda"', 'true'))[0], True)
    controle("R6 negativo d: sem a conferencia de copyright no Dockerfile", r6(wf, df.replace("confere_fonte.py copyright", "outro.py"))[0], True)
    sem_rotulos_ci = _ci_imagem_bom().replace("confere_fonte.py rotulos", "outro.py")
    controle("R6 negativo c: a construcao nao confere os rotulos", r6(dict(wf, **{"ci-imagem-ubuntu.yml": sem_rotulos_ci}), df)[0], True)
    controle("R6 varredura vazia (zero workflows) reprova", r6({}, df)[0], True)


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
# workflow: sai da varredura sem ser aberto e e' contado e declarado. Cada vinculo e' criado e
# testado A PARTE: a recusa do SO pula so' o controle que recusou (sentinela SELFTEST_SKIPPED, por
# identidade, nunca True). So reprova se TODOS os controles de vinculo pularem num posix.
SELFTEST_SKIPPED = object()
DECLARACAO_VINCULOS = "{n} vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)"


# SO REAL, capturado no import: as politicas de recusa dos controles (_recusa_so) decidem por cima
# dele, nunca por cima de outra politica (um controle aninhado nao herda a recusa do outro).
_SYMLINK_REAL = os.symlink
# Teto dos subprocessos 'python -I' (GL-09): estouro vira FALHA nomeada, nunca traceback.
_TIMEOUT_FILHO_S = 60


# Recusa do SO (GATE-SYMLINK-ENUMERATION, rodada 4): so' estes errnos e NotImplementedError pulam.
# Qualquer outro OSError (ENOSPC, EIO, EROFS, EEXIST, ELOOP, ENAMETOOLONG, EMFILE, ENOENT, sem errno)
# NAO e recusa: reprova nomeado.
_ERRNOS_RECUSA_DO_SO = frozenset(
    e for e in (errno.EPERM, errno.EACCES, getattr(errno, "ENOSYS", None), getattr(errno, "ENOTSUP", None),
                getattr(errno, "EOPNOTSUPP", None)) if e is not None)


def _e_recusa_do_so(exc):
    if isinstance(exc, NotImplementedError):
        return True
    return isinstance(exc, OSError) and exc.errno in _ERRNOS_RECUSA_DO_SO


def _nome_errno(exc):
    if not isinstance(exc, OSError) or exc.errno is None:
        return "sem errno"
    return errno.errorcode.get(exc.errno, str(exc.errno))


def _symlink_ou_pulo(alvo, link, is_dir):
    """True: vinculo criado. SELFTEST_SKIPPED: o SO recusou (errno estreito). False: erro que nao e
    recusa, FALHOU nomeado aqui (quem chama propaga o False e o controle reprova)."""
    rel = os.path.relpath(alvo, start=os.path.dirname(link))
    try:
        os.symlink(rel, link, target_is_directory=is_dir)
    except (OSError, NotImplementedError) as exc:
        if _e_recusa_do_so(exc):
            return SELFTEST_SKIPPED
        print(f"selftest: controle de vinculo FALHOU (erro do SO que nao e recusa, errno={_nome_errno(exc)}: {exc!r}; "
              f"so EPERM, EACCES, ENOSYS, ENOTSUP, EOPNOTSUPP e NotImplementedError pulam)", file=sys.stderr)
        return False
    return True


def _pasta_com_ci(tmp):
    pasta = Path(tmp) / "workflows"
    pasta.mkdir()
    (pasta / "ci.yml").write_text("name: ci\n", encoding="utf-8")
    return pasta


def _controle_dir():
    """SYMLINK-DIR: vinculo para DIRETORIO sai da varredura, contado, sem ser aberto."""
    with tempfile.TemporaryDirectory(dir=os.environ.get("TMPDIR") or None) as tmp:
        pasta = _pasta_com_ci(tmp)
        alvo = Path(tmp) / "alvo-dir"
        alvo.mkdir()
        estado = _symlink_ou_pulo(alvo, pasta / "zz-dlink.yml", True)
        if estado is SELFTEST_SKIPPED:
            print("selftest SYMLINK-DIR: PULADO (o SO recusou vinculo simbolico; declarado)")
            return SELFTEST_SKIPPED
        if estado is False:
            return False
        try:
            lidos, pulados = workflows_da_pasta(pasta)
        except OSError as exc:
            print(f"selftest SYMLINK-DIR FALHOU (vinculo para diretorio deve ser pulado e declarado, nunca aberto): {exc}")
            return False
        ok = "zz-dlink.yml" not in lidos and pulados == 1
        print(f"selftest SYMLINK-DIR: {'ok' if ok else 'FALHOU'} (vinculo para diretorio fora da varredura, contado={pulados})")
        return ok


def _controle_arq():
    """SYMLINK-ARQUIVO: vinculo para ARQUIVO continua lido."""
    with tempfile.TemporaryDirectory(dir=os.environ.get("TMPDIR") or None) as tmp:
        pasta = _pasta_com_ci(tmp)
        alvo = Path(tmp) / "alvo.txt"
        alvo.write_text("name: arq\n", encoding="utf-8")
        estado = _symlink_ou_pulo(alvo, pasta / "zz-flink.yml", False)
        if estado is SELFTEST_SKIPPED:
            print("selftest SYMLINK-ARQUIVO: PULADO (o SO recusou vinculo simbolico; declarado)")
            return SELFTEST_SKIPPED
        if estado is False:
            return False
        try:
            lidos, _ = workflows_da_pasta(pasta)
        except OSError as exc:
            print(f"selftest SYMLINK-ARQUIVO FALHOU (vinculo para arquivo deve continuar lido): {exc}")
            return False
        ok = lidos.get("zz-flink.yml") == "name: arq\n"
        print(f"selftest SYMLINK-ARQUIVO: {'ok' if ok else 'FALHOU'} (vinculo para arquivo continua lido)")
        return ok


def _controle_quebrado():
    """SYMLINK-QUEBRADO-NOME: vinculo QUEBRADO com nome .yml. A main NAO o pula: abre e quebra (OSError)."""
    with tempfile.TemporaryDirectory(dir=os.environ.get("TMPDIR") or None) as tmp:
        pasta = _pasta_com_ci(tmp)
        estado = _symlink_ou_pulo(Path(tmp) / "zz-nao-existe.txt", pasta / "zz-quebrado.yml", False)
        if estado is SELFTEST_SKIPPED:
            print("selftest SYMLINK-QUEBRADO-NOME: PULADO (o SO recusou vinculo simbolico; declarado)")
            return SELFTEST_SKIPPED
        if estado is False:
            return False
        try:
            workflows_da_pasta(pasta)
        except OSError:
            print("selftest SYMLINK-QUEBRADO-NOME OK (vinculo quebrado com nome .yml quebra alto, como na main)")
            return True
        print("selftest SYMLINK-QUEBRADO-NOME FALHOU (vinculo quebrado com nome .yml deve quebrar como na main, nunca sumir calado)")
        return False


def _controle_dir_real():
    """DIR-REAL-NOME: diretorio REAL (sem vinculo) com nome .yml. A main NAO o pula: abre e quebra (OSError)."""
    with tempfile.TemporaryDirectory(dir=os.environ.get("TMPDIR") or None) as tmp:
        pasta = _pasta_com_ci(tmp)
        (pasta / "zz-dirreal.yml").mkdir()
        try:
            workflows_da_pasta(pasta)
        except OSError:
            print("selftest DIR-REAL-NOME OK (diretorio real com nome .yml quebra alto, como na main)")
            return True
        print("selftest DIR-REAL-NOME FALHOU (diretorio real com nome .yml deve quebrar como na main, nunca sumir calado)")
        return False


def _controle_declaracao_vinculo():
    """DECLARACAO-VINCULO: a linha 'N vinculo(s)...' sai da main DE VERDADE. Copia o script e o
    ci.yml/Dockerfile reais para uma arvore temporaria, poe um vinculo para diretorio em
    .github/workflows, roda o script num 'python -I' e exige rc 0 e a linha declarada."""
    real = Path(__file__).resolve().parents[2]
    with tempfile.TemporaryDirectory(dir=os.environ.get("TMPDIR") or None) as tmp:
        raiz = Path(tmp) / "arvore"
        for sub in ("tests/tools", ".github/workflows", "tools/ci/imagem/ubuntu", "tools/ci/imagem/arch"):
            (raiz / sub).mkdir(parents=True)
        (raiz / "tests/tools/check_cachyos_nao_republica.py").write_bytes(Path(__file__).read_bytes())
        (raiz / ".github/workflows/ci.yml").write_bytes((real / ".github/workflows/ci.yml").read_bytes())
        for nome, (diretorio, _) in R6_IMAGENS.items():
            for rel in (f".github/workflows/{nome}", f"tools/ci/imagem/{diretorio}/Dockerfile"):
                (raiz / rel).write_bytes((real / rel).read_bytes())
        alvo = Path(tmp) / "alvo-dir"
        alvo.mkdir()
        estado = _symlink_ou_pulo(alvo, raiz / ".github/workflows/zz-dlink.yml", True)
        if estado is SELFTEST_SKIPPED:
            print("selftest DECLARACAO-VINCULO: PULADO (o SO recusou vinculo simbolico; declarado)")
            return SELFTEST_SKIPPED
        if estado is False:
            return False
        env = {"TMPDIR": tmp, "PATH": os.environ.get("PATH", "")}
        if os.environ.get("SYSTEMROOT"):
            env["SYSTEMROOT"] = os.environ["SYSTEMROOT"]
        try:
            r = subprocess.run([sys.executable, "-I", str(raiz / "tests/tools/check_cachyos_nao_republica.py")],
                               capture_output=True, text=True, encoding="utf-8", errors="replace", env=env,
                               check=False, timeout=_TIMEOUT_FILHO_S)
        except subprocess.TimeoutExpired:
            print(f"selftest DECLARACAO-VINCULO FALHOU (TIMEOUT: o filho passou de {_TIMEOUT_FILHO_S} s)")
            return False
    saida = r.stdout + r.stderr
    ok = r.returncode == 0 and ("check_cachyos_nao_republica: " + DECLARACAO_VINCULOS.format(n=1)) in saida
    print(f"selftest DECLARACAO-VINCULO {'OK' if ok else 'FALHOU'} (main real com 1 vinculo para diretorio: rc={r.returncode}, linha declarada={'sim' if ok else 'nao'})")
    if not ok:
        print(saida, file=sys.stderr)
    return ok


def veredito_vinculos(resultados):
    """O unico veredito de vinculo: devolve (falhou, pulados). Falha so' se TODOS pularem num posix."""
    pulados = sum(1 for r in resultados if r is SELFTEST_SKIPPED)
    falhou = pulados == len(resultados) and os.name == "posix"
    if falhou:
        print("selftest VINCULO-RECUSADO-NUM-POSIX FALHOU (todos os controles de vinculo pulados num posix)")
    return falhou, pulados


@contextlib.contextmanager
def _recusa_so(quando):
    """os.symlink que recusa (OSError) so' as chamadas para as quais quando(is_dir) for True."""
    saved = os.symlink

    def falso(src, dst, target_is_directory=False, **_kw):
        if quando(target_is_directory):
            raise OSError(errno.EPERM, "recusa do SO (controle simulado)")
        return _SYMLINK_REAL(src, dst, target_is_directory=target_is_directory)

    os.symlink = falso
    try:
        yield
    finally:
        os.symlink = saved


def _controle_recusado_identidade():
    """SYMLINK-RECUSADO: com o SO recusando tudo, CADA controle de vinculo devolve o sentinela
    SELFTEST_SKIPPED por identidade (nunca True, nunca False)."""
    with _recusa_so(lambda d: True):
        resultados = [_controle_dir(), _controle_arq(), _controle_quebrado(), _controle_declaracao_vinculo()]
    ok = all(r is SELFTEST_SKIPPED for r in resultados)
    print(f"selftest SYMLINK-RECUSADO {'OK' if ok else 'FALHOU'} (recusa total: os 4 controles de vinculo devolvem o sentinela PULADO por identidade)")
    return ok


def _so_real_aceita(is_dir):
    """Sonda do SO REAL (sem politica de teste: _SYMLINK_REAL). Devolve True se o SO cria o vinculo;
    SELFTEST_SKIPPED se o SO RECUSA (errno de recusa, tabela de _e_recusa_do_so); False, com FALHOU
    nomeado, para qualquer outro erro (ENOSPC, EIO...): nunca vira PULADO."""
    with tempfile.TemporaryDirectory(dir=os.environ.get("TMPDIR") or None) as tmp:
        alvo = Path(tmp) / "alvo"
        if is_dir:
            alvo.mkdir()
        else:
            alvo.write_text("x", encoding="utf-8")
        try:
            _SYMLINK_REAL(str(alvo), str(Path(tmp) / "link"), target_is_directory=is_dir)
        except (OSError, NotImplementedError) as exc:
            if _e_recusa_do_so(exc):
                return SELFTEST_SKIPPED
            print(f"selftest: sonda do SO real FALHOU (erro que nao e recusa, errno={_nome_errno(exc)}: {exc!r})")
            return False
    return True


def _complemento(r, nome, is_dir):
    """Complemento = o tipo que a politica NAO recusa. Esperado: True se o SO real aceita esse tipo
    (testado de verdade); PULADO declarado se o SO real tambem recusa. Qualquer outra coisa reprova."""
    sonda = _so_real_aceita(is_dir)
    if sonda is False:
        return False
    esperado = True if sonda is True else SELFTEST_SKIPPED
    if r is SELFTEST_SKIPPED:
        print(f"selftest {nome}: complemento PULADO (o SO real recusou este tipo de vinculo; declarado)")
    return r is esperado


def _controle_recusa_parcial_dir():
    """SYMLINK-RECUSA-PARCIAL-DIR: a politica recusa so' vinculo para diretorio. O de diretorio tem
    de pular por identidade; o de arquivo e' o complemento (testado, ou PULADO se o SO real recusar)."""
    with _recusa_so(lambda d: d):
        r_dir = _controle_dir()
        r_arq = _controle_arq()
    ok = r_dir is SELFTEST_SKIPPED and _complemento(r_arq, "SYMLINK-RECUSA-PARCIAL-DIR", is_dir=False)
    print(f"selftest SYMLINK-RECUSA-PARCIAL-DIR {'OK' if ok else 'FALHOU'} (dir pulado por identidade={r_dir is SELFTEST_SKIPPED}, arq={'testado' if r_arq is True else 'pulado' if r_arq is SELFTEST_SKIPPED else repr(r_arq)})")
    return ok


def _controle_recusa_parcial_arq():
    """SYMLINK-RECUSA-PARCIAL-ARQ: a politica recusa so' vinculo para arquivo. O de arquivo tem de
    pular por identidade; o de diretorio e' o complemento."""
    with _recusa_so(lambda d: not d):
        r_dir = _controle_dir()
        r_arq = _controle_arq()
    ok = r_arq is SELFTEST_SKIPPED and _complemento(r_dir, "SYMLINK-RECUSA-PARCIAL-ARQ", is_dir=True)
    print(f"selftest SYMLINK-RECUSA-PARCIAL-ARQ {'OK' if ok else 'FALHOU'} (arq pulado por identidade={r_arq is SELFTEST_SKIPPED}, dir={'testado' if r_dir is True else 'pulado' if r_dir is SELFTEST_SKIPPED else repr(r_dir)})")
    return ok


def _controle_recusa_a_partir_da_segunda():
    """SYMLINK-RECUSA-A-PARTIR-DA-2A: a 1a chamada de os.symlink passa, as seguintes recusam. O
    controle de diretorio (1a chamada) testa, ou pula se o SO real recusar; o de arquivo (2a) pula."""
    n = [0]

    def depois_da_primeira(_d):
        n[0] += 1
        return n[0] > 1

    with _recusa_so(depois_da_primeira):
        r_dir = _controle_dir()
        r_arq = _controle_arq()
    ok = _complemento(r_dir, "SYMLINK-RECUSA-A-PARTIR-DA-2A", is_dir=True) and r_arq is SELFTEST_SKIPPED
    print(f"selftest SYMLINK-RECUSA-A-PARTIR-DA-2A {'OK' if ok else 'FALHOU'} (1a chamada dir={'testado' if r_dir is True else 'pulado' if r_dir is SELFTEST_SKIPPED else repr(r_dir)}, 2a arq pulado por identidade={r_arq is SELFTEST_SKIPPED})")
    return ok


GUARDA_FILHO = "CACHYOS_SELFTEST_RECUSA_TOTAL_FILHO"
CODIGO_FILHO = """
import errno, importlib.util, os, sys
spec = importlib.util.spec_from_file_location("alvo_recusa_total", sys.argv[1])
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)


class _OsProxy:
    name = "posix"

    def __getattr__(self, nome):
        return getattr(os, nome)

    def symlink(self, *args, **kwargs):
        raise OSError(errno.EPERM, "recusa total do SO (controle injetado)")


m.os = _OsProxy()
resultados = [m._controle_dir(), m._controle_arq(), m._controle_quebrado(), m._controle_declaracao_vinculo()]
falhou, pulados = m.veredito_vinculos(resultados)
print("CAC_PULADOS_RECUSA_TOTAL=" + str(pulados))
sys.exit(1 if falhou else 0)
"""


def _controle_veredito_recusa_total():
    """RECUSA-TOTAL-VEREDITO: o unico ramo que reprova por vinculo ('todos pulam num posix') roda
    de verdade num 'python -I' com os.symlink recusado e os.name posix: exige rc 1, a linha
    VINCULO-RECUSADO-NUM-POSIX e 4 pulados. Guarda de ambiente: variavel herdada falha nomeado."""
    if os.environ.get(GUARDA_FILHO) is not None:
        print(f"selftest RECUSA-TOTAL-VEREDITO FALHOU ({GUARDA_FILHO} herdada: recursao barrada, o controle nao pode virar OK calado)")
        return False
    if os.name != "posix":
        print("selftest RECUSA-TOTAL-VEREDITO PULADO (fora do posix o veredito nao reprova: declarado)")
        return SELFTEST_SKIPPED
    with tempfile.TemporaryDirectory(prefix="cachyos-recusa-total-", dir=os.environ.get("TMPDIR") or None) as tmp:
        env = {"TMPDIR": tmp, GUARDA_FILHO: "1", "PATH": os.environ.get("PATH", "")}
        if os.environ.get("SYSTEMROOT"):
            env["SYSTEMROOT"] = os.environ["SYSTEMROOT"]
        try:
            r = subprocess.run([sys.executable, "-I", "-c", CODIGO_FILHO, os.path.abspath(__file__)],
                               capture_output=True, text=True, encoding="utf-8", errors="replace", env=env,
                               check=False, timeout=_TIMEOUT_FILHO_S)
        except subprocess.TimeoutExpired:
            print(f"selftest RECUSA-TOTAL-VEREDITO FALHOU (TIMEOUT: o filho passou de {_TIMEOUT_FILHO_S} s)")
            return False
    saida = r.stdout + r.stderr
    marcas = [l for l in saida.splitlines() if l.startswith("CAC_PULADOS_RECUSA_TOTAL=")]
    ok = r.returncode == 1 and "VINCULO-RECUSADO-NUM-POSIX" in saida and marcas == ["CAC_PULADOS_RECUSA_TOTAL=4"]
    print(f"selftest RECUSA-TOTAL-VEREDITO {'OK' if ok else 'FALHOU'} (subprocesso com os.symlink recusado e posix: rc={r.returncode}, pulados={marcas})")
    if not ok:
        print(saida, file=sys.stderr)
    return ok


def _levanta(exc):
    def falso(*_a, **_kw):
        raise exc
    return falso


def _controle_sonda_so_real_errno():
    """SONDA-SO-REAL-ERRNO: a sonda do SO real so' pula com errno de recusa. ENOSPC reprova nomeado
    (nunca PULADO); EPERM e NotImplementedError pulam; sem errno reprova. Expectativa literal."""
    global _SYMLINK_REAL
    real = _SYMLINK_REAL
    casos = [
        ("ENOSPC", _levanta(OSError(errno.ENOSPC, "No space left on device (controle)")), False),
        ("EPERM", _levanta(OSError(errno.EPERM, "recusa (controle)")), SELFTEST_SKIPPED),
        ("NotImplementedError", _levanta(NotImplementedError("sem suporte (controle)")), SELFTEST_SKIPPED),
        ("sem errno", _levanta(OSError("sem errno (controle)")), False),
    ]
    ok_total = True
    relatorio = []
    buf = io.StringIO()
    try:
        for nome, falso, esperado in casos:
            _SYMLINK_REAL = falso
            try:
                with contextlib.redirect_stdout(buf):
                    obtido = _so_real_aceita(True)
            except Exception as exc:  # a sonda deve devolver True/PULADO/False, nunca estourar
                obtido = exc
            ok = obtido is esperado
            ok_total = ok_total and ok
            relatorio.append(f"{nome}: {'ok' if ok else 'FALHOU obtido=' + repr(obtido)}")
    finally:
        _SYMLINK_REAL = real
    ok_total = ok_total and ("ENOSPC" in buf.getvalue())
    print(f"selftest SONDA-SO-REAL-ERRNO {'OK' if ok_total else 'FALHOU'} ({'; '.join(relatorio)})")
    return ok_total


def _controle_timeout_nomeado():
    """TIMEOUT-NOMEADO: os DOIS subprocessos do script (veredito e declaracao) levam timeout= e o
    estouro vira FALHA nomeada, nunca traceback. Um espiao no subprocess.run grava o kwarg de cada
    chamada e estoura: sem o kwarg (ou com outro valor), o controle reprova nomeado."""
    if os.name != "posix":
        print("selftest TIMEOUT-NOMEADO PULADO (fora do posix: os filhos nao rodam; declarado)")
        return SELFTEST_SKIPPED
    sonda = _so_real_aceita(True)
    if sonda is False:
        return False
    if sonda is SELFTEST_SKIPPED:
        print("selftest TIMEOUT-NOMEADO PULADO (o SO real recusou vinculo para diretorio: os filhos nao rodam; declarado)")
        return SELFTEST_SKIPPED
    registro = []
    real_run = subprocess.run

    def espiao(*_a, **kw):
        registro.append(kw.get("timeout"))
        raise subprocess.TimeoutExpired(cmd="espiao", timeout=kw.get("timeout") or 0)

    buf = io.StringIO()
    subprocess.run = espiao
    try:
        # Aceitacao forcada (sobre o SO real): a declaracao so' chega ao filho com o vinculo criado.
        with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf), _recusa_so(lambda d: False):
            r_veredito = _controle_veredito_recusa_total()
            r_decl = _controle_declaracao_vinculo()
    finally:
        subprocess.run = real_run
    ok = (r_veredito is False and r_decl is False and buf.getvalue().count("TIMEOUT") == 2
          and registro == [_TIMEOUT_FILHO_S, _TIMEOUT_FILHO_S])
    print(f"selftest TIMEOUT-NOMEADO {'OK' if ok else 'FALHOU'} (timeouts dos 2 filhos={registro}; estouro vira FALHA nomeada)")
    return ok


def _tmpdir_utilizavel():
    t = os.environ.get("TMPDIR")
    return (not t) or (os.path.isdir(t) and os.access(t, os.W_OK))


def _controle_guarda_recursao():
    """RECUSA-TOTAL-GUARDA: com a variavel de guarda herdada, o veredito falha nomeado, nunca OK calado."""
    anterior = os.environ.get(GUARDA_FILHO)
    os.environ[GUARDA_FILHO] = "1"
    buf = io.StringIO()
    try:
        with contextlib.redirect_stdout(buf):
            resultado = _controle_veredito_recusa_total()
    finally:
        if anterior is None:
            os.environ.pop(GUARDA_FILHO, None)
        else:
            os.environ[GUARDA_FILHO] = anterior
    ok = resultado is False and "recursao barrada" in buf.getvalue()
    print(f"selftest RECUSA-TOTAL-GUARDA {'OK' if ok else 'FALHOU'} (variavel herdada: o controle falha nomeado, nunca vira OK calado)")
    return ok


def _politica_errno(quando):
    """os.symlink que falha com o erro de quando(n), n = numero da chamada (1-based): errno int, -1 =
    OSError sem errno, -2 = NotImplementedError, None = chamada real."""
    real = _SYMLINK_REAL
    n = [0]

    def falso(src, dst, target_is_directory=False, **_kw):
        n[0] += 1
        e = quando(n[0])
        if e is None:
            return real(src, dst, target_is_directory=target_is_directory)
        if e == -1:
            raise OSError("erro sem errno (controle)")
        if e == -2:
            raise NotImplementedError("sem suporte (controle)")
        raise OSError(e, os.strerror(e))

    return falso


_ERRNO_CASOS = [
    ("ENOSPC em todas", lambda n: errno.ENOSPC, "ENOSPC", [False, False, False]),
    ("ENOSPC so na 3a", lambda n: errno.ENOSPC if n == 3 else None, "ENOSPC", [True, True, False]),
    ("ENOSPC a partir da 2a", lambda n: errno.ENOSPC if n >= 2 else None, "ENOSPC", [True, False, False]),
    ("EIO em todas", lambda n: errno.EIO, "EIO", [False, False, False]),
    ("OSError sem errno", lambda n: -1, "sem errno", [False, False, False]),
    ("NotImplementedError (recusa)", lambda n: -2, None, [SELFTEST_SKIPPED] * 3),
    ("EPERM em todas (recusa do SO)", lambda n: errno.EPERM, None, [SELFTEST_SKIPPED] * 3),
]


def _controle_errno_nao_recusa():
    # ERRNO-NAO-RECUSA (GATE-SYMLINK-ENUMERATION, rodada 4): so' errno de recusa do SO pula. Qualquer
    # outro erro reprova NOMEADO, com o errno no texto, em qualquer chamada; nunca vira PULADO.
    ok_total = True
    relatorio = []
    with tempfile.TemporaryDirectory(dir=os.environ.get("TMPDIR") or None) as tmp:
        cmake_dir = os.path.join(tmp, "cmake")
        os.makedirs(cmake_dir)
        alvo = os.path.join(tmp, "zz-alvo.txt")
        with open(alvo, "w", encoding="utf-8") as handle:
            handle.write("x\n")
        real = os.symlink
        for ci, (nome, quando, marca, esperado) in enumerate(_ERRNO_CASOS):
            os.symlink = _politica_errno(quando)
            buf = io.StringIO()
            try:
                with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf):
                    obtido = [_symlink_ou_pulo(alvo, os.path.join(cmake_dir, f"zz-{ci}-{i}.link"), False) for i in range(3)]
            finally:
                os.symlink = real
            ok = obtido == esperado and (marca is None or marca in buf.getvalue())
            ok_total = ok_total and ok
            relatorio.append(f"{nome}: {'ok' if ok else 'FALHOU obtido=' + repr([x if x is not SELFTEST_SKIPPED else 'PULADO' for x in obtido])}")
    print(f"selftest: ERRNO-NAO-RECUSA {'OK' if ok_total else 'FALHOU'} ({'; '.join(relatorio)})")
    return ok_total


def _autoteste():
    global _SELFTEST_RAN
    _selftest_entry_guard_control()
    _SELFTEST_RAN = True
    falhas = 0
    if not _tmpdir_utilizavel():
        print(f"check_cachyos_nao_republica: FALHOU - TMPDIR inutilizavel ({os.environ.get('TMPDIR')!r} nao e diretorio gravavel): os controles nao rodam (GL-09)")
        return 1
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
    # CI-IMAGEM-ARCH: a imagem pronta do Arch do projeto entra pelo mesmo recorte. A do
    # CachyOS e os pacotes das copias de fontes nunca sao imagem de trabalho.
    sha = "@sha256:" + "a" * 64
    chave = "            imagem: ghcr.io/petrinhu/"
    controle("positivo R4: imagem do Arch do projeto por digest passa",
             base + chave + "glintfx-ci-arch" + sha + "\n", False)
    controle("negativo R4: imagem do CachyOS por digest (republicacao segue proibida)",
             base + chave + "glintfx-ci-cachyos" + sha + "\n", True)
    controle("negativo R4: pacote das fontes do Arch como imagem",
             base + chave + "glintfx-ci-arch-fontes" + sha + "\n", True)
    controle("negativo R4: imagem do Arch so' por tag",
             base + chave + "glintfx-ci-arch:latest\n", True)
    controle("negativo R4: imagem do Arch com digest de 63 digitos",
             base + chave + "glintfx-ci-arch@sha256:" + "a" * 63 + "\n", True)
    controle("negativo R4: ghcr.io do Arch num passo run",
             base + "      - run: docker pull ghcr.io/petrinhu/glintfx-ci-arch" + sha + "\n", True)
    controle("negativo R5: sem nenhum upload", base.replace("uses: actions/upload-artifact@v7", "uses: actions/checkout@v4"), True)
    controle("negativo R3: sem job gerador", base.replace("  cachyos-repo-gerar:", "  outro:"), True)

    falhas_r6 = [0]
    _autoteste_r6(falhas_r6)
    _autoteste_r6_arch(falhas_r6)
    falhas += falhas_r6[0]

    resultados_vinc = [_controle_dir(), _controle_arq(), _controle_quebrado(), _controle_declaracao_vinculo()]
    falhou_vinc, _ = veredito_vinculos(resultados_vinc)
    falhas += 1 if falhou_vinc else 0
    mais_controles = [
        _controle_dir_real(),
        _controle_recusado_identidade(),
        _controle_recusa_parcial_dir(),
        _controle_recusa_parcial_arq(),
        _controle_recusa_a_partir_da_segunda(),
        _controle_veredito_recusa_total(),
        _controle_timeout_nomeado(),
        _controle_errno_nao_recusa(),
        _controle_guarda_recursao(),
        _controle_sonda_so_real_errno(),
    ]
    falhas += sum(1 for r in resultados_vinc + mais_controles if r is False)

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
        print("check_cachyos_nao_republica: " + DECLARACAO_VINCULOS.format(n=vinculos_dir))
    dockerfiles = []
    for diretorio, _ in R6_IMAGENS.values():
        caminho = REPO / "tools" / "ci" / "imagem" / diretorio / "Dockerfile"
        dockerfiles.append(caminho.read_text(encoding="utf-8") if caminho.is_file() else None)
    erros6, cont6 = varrer_r6(workflows, *dockerfiles)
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


# Set to True by the selftest entry (_autoteste()) right after the entry-guard
# control below passes; read by _check_selftest_ran() once main() is done.
_SELFTEST_RAN = False


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached the selftest (a
    dispatch removed, for example) must not exit 0."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print("check_cachyos_nao_republica.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)", file=sys.stderr)
        sys.exit(1)


EXPECTED_MAIN_BLOCK = 'try:\n    sys.exit(main(sys.argv[1:]))\nexcept SystemExit as exit_request:\n    if exit_request.code in (None, 0):\n        _check_selftest_ran(sys.argv)\n    raise\n_check_selftest_ran(sys.argv)\n'


def _main_block_wiring_failure():
    """Reads this file's own source with ast and compares the __main__ block,
    statement by statement, with the expected wiring: the guard is a direct
    statement after the main call and another one inside the SystemExit handler.
    Returns None when the wiring matches, otherwise a short description."""
    import ast

    with open(__file__, encoding="utf-8") as handle:
        source = handle.read()
    main_test = ast.dump(ast.parse('__name__ == "__main__"', mode="eval").body)
    blocks = [node for node in ast.parse(source).body
              if isinstance(node, ast.If) and ast.dump(node.test) == main_test]
    if len(blocks) != 1:
        return f"bloco __main__ encontrado {len(blocks)} vez(es), eram 1"
    expected = ast.parse(EXPECTED_MAIN_BLOCK).body
    if [ast.dump(node) for node in blocks[0].body] != [ast.dump(node) for node in expected]:
        return "bloco __main__ difere da fiação esperada (guarda ausente ou em condição)"
    return None


def _selftest_entry_guard_control():
    """In-process control of the guard above: the sentinel is set to False,
    then True, and restored in finally. Exits 1 naming the case on failure."""
    import contextlib
    import io

    cases = (
        ("não rodou", ["check_cachyos_nao_republica.py", "--selftest"], False, 1,
         "check_cachyos_nao_republica.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)\n"),
        ("rodou", ["check_cachyos_nao_republica.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["check_cachyos_nao_republica.py"], False, None, ""),
        ("--selftest só no lugar do nome do script", ["--selftest"], False, None, ""),
    )
    saved = globals()["_SELFTEST_RAN"]
    # Only the selftest entry may set it, and only after this control: here it must still be off.
    failure = None if saved is False else f"sentinela ligada antes do selftest: {saved!r}"
    try:
        for label, argv, ran, expected_code, expected_err in cases:
            if failure:
                break
            globals()["_SELFTEST_RAN"] = ran
            out, err = io.StringIO(), io.StringIO()
            code = None
            with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
                try:
                    _check_selftest_ran(argv)
                except SystemExit as exc:
                    code = exc.code
            if code != expected_code or out.getvalue() or err.getvalue() != expected_err:
                failure = f"{label}: código {code!r}, err={err.getvalue()!r}"
    finally:
        globals()["_SELFTEST_RAN"] = saved
    if failure is None:
        failure = _main_block_wiring_failure()
    if failure:
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos)")


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    except SystemExit as exit_request:
        # sys.exit(0) or sys.exit(None) inside main() must not skip the guard.
        if exit_request.code in (None, 0):
            _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
