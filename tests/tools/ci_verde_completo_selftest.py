#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# ci_verde_completo_selftest.py - autoteste de tools/ci/ci_verde_completo.py (EFIC-CI-SELETIVO, E3,
# D-W8-1231; GODS_LAWS.md GL-40 e L-36 globais). Controles em memoria: nenhum GitHub, nenhum gh, nenhum
# git. Cada caso fixa o veredito esperado para um conjunto de trabalhos e um modo.
#
# Usage:
#   ci_verde_completo_selftest.py --selftest
#   ci_verde_completo_selftest.py --ci-yml <caminho/ci.yml>
#
# Regra que os controles travam: num run do modo `completo`, todo trabalho sai `success`, exceto o
# trabalho de etiqueta (nome de exibicao exato `NOME_REAL_TRABALHO_SO_EM_TAG`, igual ao `name:` do
# `ci.yml`), que pode sair `skipped`; e os dois de disparo manual (nomes literais copiados do `ci.yml`), que so'
# podem sair `skipped` fora de `workflow_dispatch` (D-WP1-0024, D1/D2). Um trabalho pulado com qualquer outro nome
# reprova; evento ausente ou vazio e' guarda (rc 2); zero trabalhos reprova (GL-40 do projeto).
#
# O nome literal NAO vem do instrumento: a fixture o escreve aqui, copiado do `name:` do job no
# `ci.yml` e de um run real (S6, rodada 46001049918). Se o instrumento e' trocado por um nome
# errado, o controle vermelho pega. Por isso `--ci-yml` confere, no arquivo real, que o nome do
# instrumento existe como `name:` do job `version-tag`: renomear o job reprova aqui, sem esperar o
# servidor.

import importlib.util
import os
import sys

SCRIPT_NAME = "ci_verde_completo_selftest.py"
ALVO = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "ci", "ci_verde_completo.py")
NOME_REAL_TRABALHO_SO_EM_TAG = "Versao == etiqueta (VERSION-TAG-SYNC)"
CHAVE_JOB_SO_EM_TAG = "version-tag"
CHAVE_JOB_DISPARO = "fedora-lock"  # chave do job de disparo manual (CI-PIN-PKG-B) no ci.yml
CHAVE_JOB_DISPARO_CACHYOS = "cachyos-repo-gerar"  # chave do job de disparo manual (CI-PIN-PKG-C) no ci.yml


def _carregar_alvo():
    caminho = os.path.normpath(ALVO)
    spec = importlib.util.spec_from_file_location("ci_verde_completo", caminho)
    if spec is None or spec.loader is None:
        print(f"{SCRIPT_NAME}: nao carregou {caminho}", file=sys.stderr)
        sys.exit(1)
    modulo = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(modulo)
    return modulo


def _job(nome, conclusao):
    return {"name": nome, "conclusion": conclusao}


def _verde_completo():
    return [
        _job("mudancas", "success"),
        _job("linux", "success"),
        _job("windows", "success"),
        _job("parity", "success"),
        _job("gitleaks", "success"),
        _job("leis", "success"),
        _job(NOME_REAL_TRABALHO_SO_EM_TAG, "skipped"),
    ]


def _casos():
    """(nome, trabalhos, modo, rc_esperado, trecho_que_deve_aparecer_na_linha)."""
    verde = _verde_completo()
    com_pulado = _verde_completo()
    com_pulado[1] = _job("linux", "skipped")
    com_cancelado = _verde_completo()
    com_cancelado[2] = _job("windows", "cancelled")
    com_falha = _verde_completo()
    com_falha[3] = _job("parity", "failure")
    sem_conclusao = _verde_completo()
    sem_conclusao[4] = _job("gitleaks", "")
    tag_rodou = _verde_completo()
    tag_rodou[-1] = _job(NOME_REAL_TRABALHO_SO_EM_TAG, "success")
    tag_falhou = _verde_completo()
    tag_falhou[-1] = _job(NOME_REAL_TRABALHO_SO_EM_TAG, "failure")
    so_tag = [_job(NOME_REAL_TRABALHO_SO_EM_TAG, "skipped")]
    # nome de exibicao que NAO e' o esperado: nunca e' excecao, mesmo com o marcador no texto
    chave_como_nome = _verde_completo()
    chave_como_nome[-1] = _job(CHAVE_JOB_SO_EM_TAG, "skipped")
    sem_sufixo = _verde_completo()
    sem_sufixo[-1] = _job("Versao == etiqueta", "skipped")
    outra_caixa = _verde_completo()
    outra_caixa[-1] = _job("versao == etiqueta (version-tag-sync)", "skipped")
    espaco_no_fim = _verde_completo()
    espaco_no_fim[-1] = _job(NOME_REAL_TRABALHO_SO_EM_TAG + " ", "skipped")
    outro_com_marcador = _verde_completo()
    outro_com_marcador[1] = _job("Build (VERSION-TAG-SYNC)", "skipped")
    return [
        # positivo: tudo verde, modo completo, trabalho de etiqueta pulado com o nome exato e' o esperado
        ("positivo_completo_verde", verde, "completo", 0, "trabalhos: 7 de 7; pulados: 1; modo: completo"),
        # negativo: um trabalho pulado que nao e' o de etiqueta reprova
        ("negativo_pulado_nao_tag", com_pulado, "completo", 1, "pulados"),
        # vazio: zero trabalhos reprova (GL-40 do projeto)
        ("vazio_zero_trabalhos", [], "completo", 1, "zero trabalhos"),
        # so o trabalho de etiqueta (zero trabalhos de CI de fato) tambem reprova: nao e' verde de CI
        ("so_version_tag_reprova", so_tag, "completo", 1, "zero trabalhos"),
        # cancelado reprova
        ("cancelado_reprova", com_cancelado, "completo", 1, "cancelled"),
        # falha reprova
        ("falha_reprova", com_falha, "completo", 1, "failure"),
        # conclusao vazia (run ainda em curso, ou sem dado) reprova
        ("conclusao_vazia_reprova", sem_conclusao, "completo", 1, "sem conclusao"),
        # trabalho de etiqueta que rodou e passou tambem e' aceito
        ("version_tag_success_aceito", tag_rodou, "completo", 0, "modo: completo"),
        # trabalho de etiqueta que falhou reprova
        ("version_tag_failure_reprova", tag_falhou, "completo", 1, "failure"),
        # modo subconjunto nunca e' verde para este instrumento
        ("subconjunto_reprova", verde, "subconjunto", 1, "modo"),
        # modo desconhecido reprova
        ("modo_desconhecido_reprova", verde, "texto-sem-leitor", 1, "modo"),
        # a CHAVE do job (version-tag) nao e' o nome de exibicao: pulada, reprova
        ("chave_como_nome_reprova", chave_como_nome, "completo", 1, "pulado (skipped)"),
        # quase-acertos do nome exato: cada um reprova (sem substring, sem caixa frouxa, sem trim)
        ("quase_sem_sufixo_reprova", sem_sufixo, "completo", 1, "pulado (skipped)"),
        ("quase_outra_caixa_reprova", outra_caixa, "completo", 1, "pulado (skipped)"),
        ("quase_espaco_no_fim_reprova", espaco_no_fim, "completo", 1, "pulado (skipped)"),
        # outro nome com o marcador no texto nao e' excecao
        ("outro_nome_com_marcador_reprova", outro_com_marcador, "completo", 1, "pulado (skipped)"),
    ]


def _conferir_nome_no_yml(texto, nome, chave=CHAVE_JOB_SO_EM_TAG):
    """Devolve a lista de problemas (vazia = ok). Funcao pura sobre o texto do ci.yml.

    Regras: a chave `  <chave>:` existe no bloco de jobs; dentro do bloco dela, a linha
    `    name:` tem o valor `nome` exato; e a linha `name: <nome>` aparece exatamente uma vez no
    arquivo inteiro (comentario com o nome nao conta; duplicata reprova).
    """
    problemas = []
    linhas = texto.splitlines()
    inicio = None
    for i, linha in enumerate(linhas):
        if linha.rstrip() == f"  {chave}:":
            inicio = i
            break
    if inicio is None:
        return [f"chave do job {chave!r} ausente (linha '  {chave}:')"]
    nomes_no_bloco = []
    for linha in linhas[inicio + 1:]:
        if linha.strip() == "" or linha.lstrip().startswith("#"):
            continue
        indentacao = len(linha) - len(linha.lstrip(" "))
        if indentacao <= 2:
            break  # proxima chave irma do job (ou fim do bloco de jobs)
        if indentacao == 4 and linha.startswith("    name:"):
            nomes_no_bloco.append(linha[len("    name:"):].strip())
    if len(nomes_no_bloco) != 1:
        problemas.append(
            f"bloco do job {chave!r} tem {len(nomes_no_bloco)} linhas 'name:' (esperado 1)"
        )
    elif nomes_no_bloco[0] != nome:
        problemas.append(
            f"name do job {chave!r} e' {nomes_no_bloco[0]!r}, instrumento espera {nome!r}"
        )
    exatos = sum(1 for linha in linhas if linha.strip() == f"name: {nome}")
    if exatos != 1:
        problemas.append(f"a linha 'name: {nome}' aparece {exatos} vezes no arquivo (esperado 1)")
    return problemas


def _casos_ci_yml():
    """(nome, texto, nome_esperado_pelo_instrumento, tem_que_reprovar)."""
    base = (
        "name: ci\n"
        "jobs:\n"
        "  linux:\n"
        "    name: Linux\n"
        "    runs-on: ubuntu-24.04\n"
        "  version-tag:\n"
        f"    name: {NOME_REAL_TRABALHO_SO_EM_TAG}\n"
        "    runs-on: ubuntu-24.04\n"
    )
    renomeado = base.replace(f"    name: {NOME_REAL_TRABALHO_SO_EM_TAG}", "    name: Versao == tag")
    so_comentario = base.replace(
        f"    name: {NOME_REAL_TRABALHO_SO_EM_TAG}",
        f"    # name: {NOME_REAL_TRABALHO_SO_EM_TAG}\n    name: Outro",
    )
    duplicado = base + (
        "  outro:\n"
        f"    name: {NOME_REAL_TRABALHO_SO_EM_TAG}\n"
        "    runs-on: ubuntu-24.04\n"
    )
    sem_chave = base.replace("  version-tag:", "  outro-job:")
    return [
        ("ci_yml_nome_real_passa", base, NOME_REAL_TRABALHO_SO_EM_TAG, False),
        ("ci_yml_renomeado_reprova", renomeado, NOME_REAL_TRABALHO_SO_EM_TAG, True),
        ("ci_yml_so_em_comentario_reprova", so_comentario, NOME_REAL_TRABALHO_SO_EM_TAG, True),
        ("ci_yml_duplicado_reprova", duplicado, NOME_REAL_TRABALHO_SO_EM_TAG, True),
        ("ci_yml_sem_chave_reprova", sem_chave, NOME_REAL_TRABALHO_SO_EM_TAG, True),
        ("ci_yml_vazio_reprova", "", NOME_REAL_TRABALHO_SO_EM_TAG, True),
    ]


NOME_REAL_TRABALHO_TEXTO = "Texto (pedido so de documento, Fedora estatico, sem compilar)"  # `name:` do job texto (copiado do ci.yml, 11/12/2026)
CHAVE_JOB_TEXTO = "texto"
# `name:` of the two mutant jobs (copied from ci.yml): they run only in a partial workflow_dispatch.
NOME_REAL_WINDOWS_COMPILA = "Windows so compila (MSVC, compartilhado)"  # `name:` do job windows-compila (copiado do ci.yml)
NOME_REAL_MUTANTE_LINUX = "Mutante Fedora (disparo parcial)"
NOME_REAL_MUTANTE_WINDOWS = "Mutante Windows (disparo parcial)"
NOME_REAL_TRABALHO_SO_EM_DISPARO = "Gera o lock Fedora da onda (CI-PIN-PKG-B)"  # `name:` do job fedora-lock (copiado do ci.yml)
NOME_REAL_TRABALHO_SO_EM_DISPARO_CACHYOS = "Gera o repositorio CachyOS da onda (CI-PIN-PKG-C)"  # `name:` do job cachyos-repo-gerar (copiado do ci.yml)


def _casos_evento():
    """(nome, trabalhos, modo, evento, rc_esperado, trecho). Disparo manual: pulado so' fora de workflow_dispatch."""
    base = _verde_completo()[:-1]  # sem o trabalho de etiqueta
    lock = _job(NOME_REAL_TRABALHO_SO_EM_DISPARO, "skipped")
    cachyos = _job(NOME_REAL_TRABALHO_SO_EM_DISPARO_CACHYOS, "skipped")
    return [
        ("disparo_lock_pulado_em_dispatch_reprova", base + [lock], "completo", "workflow_dispatch", 1, "workflow_dispatch"),
        ("disparo_cachyos_pulado_em_dispatch_reprova", base + [cachyos], "completo", "workflow_dispatch", 1, "workflow_dispatch"),
        ("disparo_ambos_success_em_dispatch_verde", base + [
            _job(NOME_REAL_TRABALHO_SO_EM_DISPARO, "success"),
            _job(NOME_REAL_TRABALHO_SO_EM_DISPARO_CACHYOS, "success"),
        ], "completo", "workflow_dispatch", 0, "modo: completo"),
        ("push_ambos_pulados_verde", base + [lock, cachyos], "completo", "push", 0, "modo: completo"),
        ("evento_vazio_guarda", base + [lock], "completo", "", 2, "GUARDA"),
        ("evento_ausente_guarda", base + [lock], "completo", None, 2, "GUARDA"),
        # quase-nome: o nome exato com sufixo nunca e' excecao, em nenhum evento
        ("quase_nome_pulado_em_push_reprova", base + [_job(NOME_REAL_TRABALHO_SO_EM_DISPARO + " extra", "skipped")],
         "completo", "push", 1, "pulado (skipped)"),
        ("quase_nome_pulado_em_dispatch_reprova", base + [_job(NOME_REAL_TRABALHO_SO_EM_DISPARO + " extra", "skipped")],
         "completo", "workflow_dispatch", 1, "pulado (skipped)"),
        # trabalho texto (pedido so de documento): so' pode sair skipped num run completo (GL-04, 11/12/2026)
        ("texto_pulado_em_completo_verde", base + [_job(NOME_REAL_TRABALHO_TEXTO, "skipped")],
         "completo", "push", 0, "modo: completo"),
        ("texto_success_em_completo_reprova", base + [_job(NOME_REAL_TRABALHO_TEXTO, "success")],
         "completo", "push", 1, "pedido so de documento"),
        ("texto_failure_em_completo_reprova", base + [_job(NOME_REAL_TRABALHO_TEXTO, "failure")],
         "completo", "push", 1, "pedido so de documento"),
        ("texto_vazio_em_completo_reprova", base + [_job(NOME_REAL_TRABALHO_TEXTO, "")],
         "completo", "push", 1, "sem conclusao"),
        ("mutantes_pulados_em_completo_verde", base + [
            _job(NOME_REAL_MUTANTE_LINUX, "skipped"), _job(NOME_REAL_MUTANTE_WINDOWS, "skipped"),
        ], "completo", "push", 0, "modo: completo"),
        ("mutante_success_em_completo_reprova", base + [_job(NOME_REAL_MUTANTE_LINUX, "success")],
         "completo", "push", 1, "disparo parcial"),
        # camadas (GL-04, 27/12/2026): a rodada de fatia grava `completo-fatia`, que nunca vale como verde completo
        ("fatia_verde_reprova", base + [_job(NOME_REAL_WINDOWS_COMPILA, "success")],
         "completo-fatia", "pull_request", 1, "modo: completo-fatia recusado"),
        ("windows_compila_pulado_em_completo_verde", base + [_job(NOME_REAL_WINDOWS_COMPILA, "skipped")],
         "completo", "push", 0, "modo: completo"),
        ("windows_compila_success_em_completo_reprova", base + [_job(NOME_REAL_WINDOWS_COMPILA, "success")],
         "completo", "push", 1, "camada 1 do Windows"),
        ("disparo_parcial_verde_reprova", [_job("mudancas", "success"), _job(NOME_REAL_MUTANTE_LINUX, "success")],
         "parcial", "workflow_dispatch", 1, "modo: parcial recusado"),
    ]


def _pinos(alvo):
    """(nome, ok). Trava por igualdade: a constante do instrumento tem de ser o nome copiado do ci.yml."""
    return [
        ("pino_nome_tag", alvo.TRABALHO_SO_EM_TAG == NOME_REAL_TRABALHO_SO_EM_TAG),
        ("pino_nome_disparo", alvo.TRABALHO_SO_EM_DISPARO == NOME_REAL_TRABALHO_SO_EM_DISPARO),
        ("pino_nome_disparo_cachyos", alvo.TRABALHO_SO_EM_DISPARO_CACHYOS == NOME_REAL_TRABALHO_SO_EM_DISPARO_CACHYOS),
        ("pino_tupla_excecoes", alvo.SO_EM_EVENTO_ESPECIAL == (
            NOME_REAL_TRABALHO_SO_EM_TAG, NOME_REAL_TRABALHO_SO_EM_DISPARO, NOME_REAL_TRABALHO_SO_EM_DISPARO_CACHYOS)),
    ]


def selftest_main():
    _selftest_entry_guard_control()
    alvo = _carregar_alvo()
    falhas = []
    casos = _casos()
    for nome, trabalhos, modo, rc_esperado, trecho in casos:
        rc, linha = alvo.veredito(trabalhos, modo, "push")
        if rc != rc_esperado:
            falhas.append(f"{nome}: rc={rc}, esperado {rc_esperado} (linha: {linha!r})")
            continue
        if trecho not in linha:
            falhas.append(f"{nome}: linha {linha!r} nao contem {trecho!r}")
    casos_evento = _casos_evento()
    for nome, trabalhos, modo, evento, rc_esperado, trecho in casos_evento:
        rc, linha = alvo.veredito(trabalhos, modo, evento)
        if rc != rc_esperado:
            falhas.append(f"{nome}: rc={rc}, esperado {rc_esperado} (linha: {linha!r})")
            continue
        if trecho not in linha:
            falhas.append(f"{nome}: linha {linha!r} nao contem {trecho!r}")
    for nome, texto, esperado, deve_reprovar in _casos_ci_yml():
        problemas = _conferir_nome_no_yml(texto, esperado)
        if bool(problemas) != deve_reprovar:
            falhas.append(f"{nome}: problemas={problemas!r}, esperado reprovar={deve_reprovar}")
    pinos = _pinos(alvo)
    for nome, ok in pinos:
        if not ok:
            falhas.append(f"{nome}: a constante do instrumento nao e' o nome copiado do ci.yml")
    # CI-PIN-PKG-B/C: o job de disparo manual pode sair skipped fora de disparo; falhar reprova sempre.
    base = _verde_completo()[:-1]
    rc_falhou, _ = alvo.veredito(base + [_job(alvo.TRABALHO_SO_EM_DISPARO, "failure")], "completo", "push")
    if rc_falhou != 1:
        falhas.append(f"disparo_falhou_reprova: rc={rc_falhou}, esperado 1")
    rc_cachyos_falhou, _ = alvo.veredito(base + [_job(alvo.TRABALHO_SO_EM_DISPARO_CACHYOS, "failure")], "completo", "push")
    if rc_cachyos_falhou != 1:
        falhas.append(f"disparo_cachyos_falhou_reprova: rc={rc_cachyos_falhou}, esperado 1")
    rc_pulado, _ = alvo.veredito(base + [_job(alvo.TRABALHO_SO_EM_DISPARO, "skipped")], "completo", "push")
    if rc_pulado != 0:
        falhas.append(f"disparo_pulado_passa: rc={rc_pulado}, esperado 0")
    total = len(casos) + len(casos_evento) + len(_casos_ci_yml()) + len(pinos) + 3
    if falhas:
        for f in falhas:
            print(f"{SCRIPT_NAME}: FALHOU: {f}", file=sys.stderr)
        print(f"{SCRIPT_NAME} --selftest: FALHOU ({len(falhas)} de {total})", file=sys.stderr)
        return 1
    print(f"{SCRIPT_NAME} --selftest: os {total} controles OK")
    return 0


def ci_yml_main(caminho):
    alvo = _carregar_alvo()
    try:
        with open(caminho, encoding="utf-8") as handle:
            texto = handle.read()
    except OSError as exc:
        print(f"{SCRIPT_NAME}: GUARDA - nao leu {caminho}: {exc}", file=sys.stderr)
        return 2
    for nome, chave in (
        (alvo.TRABALHO_SO_EM_TAG, CHAVE_JOB_SO_EM_TAG),
        (alvo.TRABALHO_SO_EM_DISPARO, CHAVE_JOB_DISPARO),
        (alvo.TRABALHO_SO_EM_DISPARO_CACHYOS, CHAVE_JOB_DISPARO_CACHYOS),
        (alvo.TRABALHO_TEXTO, CHAVE_JOB_TEXTO),
        (alvo.TRABALHO_WINDOWS_COMPILA, "windows-compila"),
        (alvo.TRABALHO_MUTANTE_LINUX, "mutante-linux"),
        (alvo.TRABALHO_MUTANTE_WINDOWS, "mutante-windows"),
    ):
        problemas = _conferir_nome_no_yml(texto, nome, chave)
        if problemas:
            for p in problemas:
                print(f"{SCRIPT_NAME} --ci-yml: REPROVADO: {p}", file=sys.stderr)
            return 1
        print(f"{SCRIPT_NAME} --ci-yml: nome {nome!r} existe como name de job no ci.yml")
    return 0


# Set to True only by _selftest_entry_guard_control(), once its cases and the __main__ wiring
# pass, as the first statement of the selftest entry. _check_selftest_ran() reads it after main().
_SELFTEST_RAN = False

# The __main__ block as it must stand in this file; the control compares its ast.dump with the real one.
_MAIN_BLOCK_SOURCE = '''\
if __name__ == "__main__":
    try:
        if len(sys.argv) == 2 and sys.argv[1] == "--selftest":
            sys.exit(selftest_main())
        if len(sys.argv) == 3 and sys.argv[1] == "--ci-yml":
            sys.exit(ci_yml_main(sys.argv[2]))
        print(f"usage: {SCRIPT_NAME} --selftest | --ci-yml <caminho/ci.yml>", file=sys.stderr)
        sys.exit(2)
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
'''


def _check_selftest_ran(argv):
    """Runs after main(), also on the SystemExit path: a --selftest that never reached the selftest
    entry (a dispatch removed, for example) must not exit with the status of the refusal."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print(f"{SCRIPT_NAME}: FALHOU: --selftest não rodou o selftest (o main não o despachou, "
              "ou o controle GUARDA DA ENTRADA não foi chamado no início do selftest)", file=sys.stderr)
        sys.exit(1)


def _wiring_mismatch():
    """Reads this file with ast. Returns None when the wiring is the expected one, else the reason:
    (1) exactly one top-level `if __name__ == "__main__"` block, equal to _MAIN_BLOCK_SOURCE, so the
    guard is a direct statement on the normal exit and on the SystemExit handler; (2) the selftest
    entry calls the control as its first statement."""
    import ast

    with open(__file__, encoding="utf-8") as own:
        tree = ast.parse(own.read())
    expected = ast.parse(_MAIN_BLOCK_SOURCE).body[0]
    same_test = [node for node in tree.body
                 if isinstance(node, ast.If) and ast.dump(node.test) == ast.dump(expected.test)]
    if len(same_test) != 1:
        return f"o __main__ tem {len(same_test)} blocos, esperado 1"
    if ast.dump(same_test[0]) != ast.dump(expected):
        return "o bloco __main__ não é o esperado: a guarda falta ou não é chamada como instrução direta em todos os ramos"
    entries = [node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == "selftest_main"]
    if len(entries) != 1 or not entries[0].body:
        return "a entrada do selftest está ausente ou vazia"
    control_call = ast.dump(ast.parse("_selftest_entry_guard_control()").body[0])
    if ast.dump(entries[0].body[0]) != control_call:
        return "a entrada do selftest não chama o controle GUARDA DA ENTRADA como primeira instrução"
    return None


def _selftest_entry_guard_control():
    """GUARDA DA ENTRADA, in process (no child process): the guard fires on the argv cases below, and
    the wiring of this file is the expected one. Exits 1 naming the control on any failure."""
    import contextlib
    import io

    script = "ci_verde_completo_selftest.py"
    cases = (
        ("não rodou", [script, "--selftest"], False, 1,
         "ci_verde_completo_selftest.py: FALHOU: --selftest não rodou o selftest (o main não o despachou, "
         "ou o controle GUARDA DA ENTRADA não foi chamado no início do selftest)\n"),
        ("rodou", [script, "--selftest"], True, None, ""),
        ("sem --selftest", [script], False, None, ""),
        ("--selftest só no lugar do nome do script", ["--selftest"], False, None, ""),
    )
    saved = globals()["_SELFTEST_RAN"]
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
        failure = _wiring_mismatch()
    if failure:
        # os._exit, not sys.exit: the SystemExit handler after main() must not replace this status.
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.stderr.flush()
        os._exit(1)
    globals()["_SELFTEST_RAN"] = True
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e a fiação do __main__)")


if __name__ == "__main__":
    try:
        if len(sys.argv) == 2 and sys.argv[1] == "--selftest":
            sys.exit(selftest_main())
        if len(sys.argv) == 3 and sys.argv[1] == "--ci-yml":
            sys.exit(ci_yml_main(sys.argv[2]))
        print(f"usage: {SCRIPT_NAME} --selftest | --ci-yml <caminho/ci.yml>", file=sys.stderr)
        sys.exit(2)
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
