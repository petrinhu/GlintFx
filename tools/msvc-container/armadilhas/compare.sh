#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
# tools/msvc-container/armadilhas/compare.sh
#
# Roda cada arquivo desta pasta pelos dois compiladores - o cruzado GNU
# (x86_64-w64-mingw32-g++, ja presente nesta maquina) e o cl.exe REAL
# rodando na imagem glintfx-msvc:latest - e imprime os dois lados lado a
# lado. GODS_LAWS.md L-36: nao aceitar autorrelato, mostrar a saida
# literal de cada lado.
#
# Uso: tools/msvc-container/armadilhas/compare.sh
set -u
cd "$(dirname "$0")" || exit 1

if ! command -v x86_64-w64-mingw32-g++ >/dev/null 2>&1; then
    echo "ERRO: x86_64-w64-mingw32-g++ nao encontrado nesta maquina (compilador alternativo)." >&2
    exit 1
fi
if ! docker image inspect glintfx-msvc:latest >/dev/null 2>&1; then
    echo "ERRO: imagem glintfx-msvc:latest nao existe. Rode o passo 1 e 2 do tools/msvc-container/README.md primeiro." >&2
    exit 1
fi

encontrados=0
analisados=0

for arquivo in *.cpp; do
    encontrados=$((encontrados + 1))
    echo "############################################################"
    echo "### $arquivo"
    echo "############################################################"

    echo "--- MinGW cruzado (alternativo, ja presente nesta maquina) ---"
    # So a checagem de erro de compilacao importa aqui: o objeto nunca e lido depois, entao vai para /dev/null
    # e nao fica no /tmp do host (GL-09: nada de /tmp).
    x86_64-w64-mingw32-g++ -std=c++23 -Wall -Wextra -c "$arquivo" -o /dev/null 2>&1
    ec_mingw=$?
    echo "EXIT_CODE(mingw)=$ec_mingw"
    echo ""

    echo "--- cl.exe REAL (glintfx-msvc:latest) ---"
    # GODS_LAWS.md L-60: SELinux nega leitura de um diretorio do host
    # dentro do container_t se o volume nao for relabeled - ":ro,z" pede
    # ao Docker que relabele para a etiqueta compartilhada (minuscula,
    # decisao de 20/11/2026: nunca a privada, que tiraria o acesso de
    # quem mais usa a pasta), em vez de mexer na politica do sistema.
    # Teto da casa (L-11 global, itens 4 e 5): os valores de HOUSE_PIDS_LIMIT e HOUSE_MEMORY_BYTES de
    # tests/tools/check_host_alerts.py:282-283, fixos aqui e nunca lidos do ambiente. Sem ele, o container
    # pode esgotar a tabela de processos do host. --memory-swap igual a --memory nao deixa swap extra.
    docker run --rm --pids-limit 128 --memory 2147483648 --memory-swap 2147483648 \
        -v "$(pwd):/arm:ro,z" glintfx-msvc:latest \
        bash -c "cd /arm && cl /nologo /std:c++latest /Zc:__cplusplus /EHsc /W4 /c '$arquivo' /Fo/tmp/$(basename "$arquivo").obj" 2>&1
    ec_cl=$?
    echo "EXIT_CODE(cl)=$ec_cl"
    echo ""
    analisados=$((analisados + 1))
done

echo "encontrados=$encontrados analisados=$analisados"
[ "$encontrados" -eq "$analisados" ] || { echo "ABORTA: nem todo arquivo encontrado foi analisado"; exit 1; }
