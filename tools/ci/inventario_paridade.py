#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# inventario_paridade.py - grava o inventario de paridade de um builddir (CI-TEXTO-LEVE, parte paridade;
# GODS_LAWS.md GL-40 e GL-45 do projeto). Chama `ctest -N` e grava em <saida> so' as linhas que o
# check_test_parity.py sabe ler.
#
# Por que existe: num pedido so de texto o executavel dos testes nao e' compilado, e `ctest -N` escreve,
# para cada teste sem executavel, um diagnostico de varias linhas ("Could not find executable",
# "Looked in the following places:" e os caminhos). Esse diagnostico nao e' inventario: o nome do teste
# continua na linha "Test #N: nome" que o ctest escreve junto. O parser de paridade reprova o diagnostico
# por design (GL-40: reprovar o que nao sabe guardar), entao o filtro fica aqui, no produtor, e nao no
# parser. Filtro so tira o diagnostico conhecido, conta o que tirou, e reprova qualquer outra linha
# desconhecida: nunca descarta em silencio.
#
# Usage:
#   inventario_paridade.py <builddir> <saida>
#
# Codigos de saida: 0 gravado; 1 o ctest falhou ou apareceu linha desconhecida; 2 uso errado.

import re
import subprocess
import sys

SCRIPT_NAME = "inventario_paridade.py"

# Linhas que o check_test_parity.py ja le: cabecalho do ctest, "Test #N: nome", rodape e a forma sem teste.
_LINHAS_DO_INVENTARIO = re.compile(
    r"^(Test project\b|\s*Test\s+#\d+:|Total Tests:\s*\d+$|No tests were found!!!$)"
)
# Diagnostico de executavel ausente (uma linha por teste, mais o bloco de caminhos que a segue).
_DIAG_SEM_EXECUTAVEL = re.compile(r"^Could not find executable \S")
_DIAG_PROCURADO = "Looked in the following places:"
# Caminho escrito pelo CTest dentro do bloco: tem separador de diretorio (Linux "/", Windows "\" ou "/").
_DIAG_CAMINHO = re.compile(r"^\s*\S*[/\\]\S*\s*$")


def filtrar(texto):
    """Devolve (mantidas, descartadas, desconhecidas) para a saida crua de `ctest -N`.

    mantidas: linhas a gravar, na ordem; descartadas: quantas linhas de diagnostico saíram;
    desconhecidas: linhas que nao sao do inventario nem do diagnostico conhecido (reprovam).
    Funcao pura: o autoteste trava o comportamento sem rodar o ctest.
    """
    mantidas = []
    descartadas = 0
    desconhecidas = []
    no_bloco_de_caminhos = False
    for linha in texto.splitlines():
        if linha.strip() == "":
            mantidas.append(linha)
            no_bloco_de_caminhos = False
            continue
        if _LINHAS_DO_INVENTARIO.match(linha):
            mantidas.append(linha)
            no_bloco_de_caminhos = False
            continue
        if _DIAG_SEM_EXECUTAVEL.match(linha):
            descartadas += 1
            no_bloco_de_caminhos = False
            continue
        if linha == _DIAG_PROCURADO:
            descartadas += 1
            no_bloco_de_caminhos = True
            continue
        if no_bloco_de_caminhos and _DIAG_CAMINHO.match(linha):
            descartadas += 1
            continue
        desconhecidas.append(linha)
    return mantidas, descartadas, desconhecidas


def _rodar_ctest_n(builddir):
    try:
        proc = subprocess.run(
            ["ctest", "--test-dir", builddir, "-N"], capture_output=True, text=True, encoding="utf-8", errors="replace"
        )
    except FileNotFoundError as exc:
        print(f"{SCRIPT_NAME}: ctest ausente no PATH ({exc})", file=sys.stderr)
        return None
    if proc.returncode != 0:
        print(f"{SCRIPT_NAME}: ctest -N saiu {proc.returncode}: {proc.stderr.strip()}", file=sys.stderr)
        return None
    return proc.stdout


def main(argv):
    if len(argv) != 2:
        print(f"uso: {SCRIPT_NAME} <builddir> <saida>", file=sys.stderr)
        return 2
    builddir, saida = argv
    texto = _rodar_ctest_n(builddir)
    if texto is None:
        return 1
    mantidas, descartadas, desconhecidas = filtrar(texto)
    if desconhecidas:
        print(f"{SCRIPT_NAME}: REPROVADO: {len(desconhecidas)} linha(s) desconhecida(s) na saida de ctest -N (GL-40):",
              file=sys.stderr)
        for linha in desconhecidas[:20]:
            print(f"  {linha!r}", file=sys.stderr)
        return 1
    with open(saida, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(mantidas) + "\n")
    print(f"{SCRIPT_NAME}: gravado {saida}; diagnostico de executavel ausente descartado: {descartadas} linha(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
