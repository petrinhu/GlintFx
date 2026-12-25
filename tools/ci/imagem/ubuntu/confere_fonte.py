#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# tools/ci/imagem/ubuntu/confere_fonte.py - conferencias de fonte da imagem pronta (F1,
# condicoes C3 e C4 do parecer do CLO, tree de .trabalho/w9b/ci-ubuntu-img/parecer-clo.md).
#
#   copyright --lista <dpkg-ubuntu.txt> --raiz <raiz>
#       Reprova se algum pacote da lista nao tem <raiz>/usr/share/doc/<pacote>/copyright,
#       ou se a lista esta vazia (GL-40). Imprime a contagem.
#   rotulos --onda <ONDA_STAMP> --snapshot <rotulo> --lista <rotulo>
#       Reprova se algum rotulo de fonte da imagem esta vazio ou nao e igual ao que a
#       onda manda: snapshot = https://snapshot.ubuntu.com/ubuntu/<ONDA_STAMP>/, lista =
#       /etc/glintfx-ci/dpkg-ubuntu.txt.
#   --selftest
#       Fixtures: positivo, negativo e varredura vazia em cada modo.

import sys
from pathlib import Path

LISTA_PADRAO = "/etc/glintfx-ci/dpkg-ubuntu.txt"


def nomes_da_lista(texto):
    return [l.split()[0] for l in texto.splitlines() if l.strip()]


def conferir_copyright(lista_texto, raiz):
    """Devolve (erros, total, com_arquivo). Funcao pura para o autoteste; is_file segue o link."""
    nomes = nomes_da_lista(lista_texto)
    if not nomes:
        return ["lista de pacotes vazia (GL-40: varredura vazia reprova)"], 0, 0
    faltando = []
    for nome in nomes:
        # dpkg lista "libc6:amd64"; o doc fica em usr/share/doc/libc6/, sem a arquitetura.
        pacote = nome.split(":", 1)[0]
        arquivo = Path(raiz) / "usr" / "share" / "doc" / pacote / "copyright"
        if not arquivo.is_file():
            faltando.append(nome)
    erros = [f"sem copyright: {f}" for f in faltando]
    return erros, len(nomes), len(nomes) - len(faltando)


def conferir_rotulos(onda, snapshot, lista):
    """Devolve a lista de erros. Funcao pura para o autoteste."""
    erros = []
    if not onda:
        erros.append("ONDA_STAMP vazio (GL-40)")
        return erros
    esperado_snapshot = f"https://snapshot.ubuntu.com/ubuntu/{onda}/"
    if not snapshot:
        erros.append("rotulo glintfx.source.snapshot vazio (GL-40)")
    elif snapshot != esperado_snapshot:
        erros.append(f"rotulo glintfx.source.snapshot diz {snapshot}, a onda manda {esperado_snapshot}")
    if not lista:
        erros.append("rotulo glintfx.source.list vazio (GL-40)")
    elif lista != LISTA_PADRAO:
        erros.append(f"rotulo glintfx.source.list diz {lista}, esperado {LISTA_PADRAO}")
    return erros


def _autoteste():
    import tempfile
    falhas = 0

    def controle(nome, obtido_erro, esperar_erro):
        nonlocal falhas
        ok = bool(obtido_erro) == esperar_erro
        print(f"selftest {nome}: {'ok' if ok else 'FALHOU'} ({len(obtido_erro)} erro(s))")
        if not ok:
            falhas += 1

    with tempfile.TemporaryDirectory() as tmp:
        raiz = Path(tmp)
        for nome in ("a", "b"):
            d = raiz / "usr" / "share" / "doc" / nome
            d.mkdir(parents=True)
            (d / "copyright").write_text("licenca\n", encoding="utf-8")
        lista = "a 1.0\nb 2.0\n"
        erros, total, _ = conferir_copyright(lista, raiz)
        controle("copyright positivo: todo pacote tem o arquivo", erros, False)
        (raiz / "usr" / "share" / "doc" / "b" / "copyright").unlink()
        erros, _, _ = conferir_copyright(lista, raiz)
        controle("copyright negativo: um pacote sem copyright reprova", erros, True)
        erros, _, _ = conferir_copyright("", raiz)
        controle("copyright varredura vazia reprova", erros, True)
        # Multiarch: dpkg lista "libc6:amd64", mas o doc fica em usr/share/doc/libc6/ (sem a arquitetura).
        d = raiz / "usr" / "share" / "doc" / "libc6"
        d.mkdir(parents=True)
        (d / "copyright").write_text("licenca\n", encoding="utf-8")
        erros, _, _ = conferir_copyright("libc6:amd64 2.0\n", raiz)
        controle("copyright multiarch: libc6:amd64 com copyright em libc6/ passa", erros, False)
        erros, _, _ = conferir_copyright("ausente:amd64 1.0\n", raiz)
        controle("copyright multiarch: ausente:amd64 sem doc reprova", erros, True)
        # Link simbolico: o doc de um pacote aponta para o doc de outro do mesmo fonte; conta como presente.
        (raiz / "usr" / "share" / "doc" / "ligado").symlink_to(d)
        erros, _, _ = conferir_copyright("ligado:amd64 1.0\n", raiz)
        controle("copyright link simbolico para doc de outro pacote conta como presente", erros, False)

    onda = "20261127T000000Z"
    snap = f"https://snapshot.ubuntu.com/ubuntu/{onda}/"
    controle("rotulos positivo: iguais a onda", conferir_rotulos(onda, snap, LISTA_PADRAO), False)
    controle("rotulos negativo: snapshot vazio", conferir_rotulos(onda, "", LISTA_PADRAO), True)
    controle("rotulos negativo: outra data", conferir_rotulos(onda, "https://snapshot.ubuntu.com/ubuntu/20261128T000000Z/", LISTA_PADRAO), True)
    controle("rotulos negativo: lista vazia", conferir_rotulos(onda, snap, ""), True)
    controle("rotulos negativo: ONDA_STAMP vazio", conferir_rotulos("", snap, LISTA_PADRAO), True)

    if falhas:
        print(f"confere_fonte: {falhas} controle(s) falharam")
        return 1
    print("confere_fonte: selftest verde")
    return 0


def main(argv):
    if argv == ["--selftest"]:
        return _autoteste()
    if len(argv) >= 1 and argv[0] == "copyright":
        lista, raiz = _valor(argv, "--lista"), _valor(argv, "--raiz")
        if not lista or not raiz:
            print("uso: confere_fonte.py copyright --lista <arquivo> --raiz <dir>", file=sys.stderr)
            return 2
        texto = Path(lista).read_text(encoding="utf-8")
        erros, total, com = conferir_copyright(texto, raiz)
        print(f"copyright: {com} de {total} pacotes com o arquivo de licenca")
        if erros:
            print("FALHOU: " + "; ".join(erros), file=sys.stderr)
            return 1
        return 0
    if len(argv) >= 1 and argv[0] == "rotulos":
        erros = conferir_rotulos(_valor(argv, "--onda"), _valor(argv, "--snapshot"), _valor(argv, "--lista"))
        if erros:
            print("FALHOU rotulos de fonte: " + "; ".join(erros), file=sys.stderr)
            return 1
        print("rotulos de fonte: iguais ao ONDA_STAMP")
        return 0
    print("uso: confere_fonte.py copyright|rotulos|--selftest", file=sys.stderr)
    return 2


def _valor(argv, flag):
    if flag in argv:
        i = argv.index(flag)
        if i + 1 < len(argv):
            return argv[i + 1]
    return ""


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
