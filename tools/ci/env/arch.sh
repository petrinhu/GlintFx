#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# tools/ci/env/arch.sh - CI-SPLIT-PER-OS A3b (docs/plano-ci-split-per-
# os.md secao 4.4): preparo do alvo Arch. TRES responsabilidades e
# nada mais (secao 4.4): instalar, exportar CC/CXX ($GITHUB_ENV) e
# imprimir as versoes. A3c (D-A13): exporta tambem GLINTFX_PREP_SHA
# (sha256 do PROPRIO script) - o passo "Checkout e' repositorio git" do
# ci.yml confere esse valor contra o script real apos o checkout
# definitivo, provando que o script que rodou (via checkout de
# bootstrap, sem git) e' byte-a-byte o mesmo que o repo real tem.
# COMPORTAMENTO IDENTICO ao campo `instalar` que vivia na matriz do job
# `linux` antes desta fatia (ci.yml, entradas "Arch - compartilhado/
# estatico") - mesmos pacotes, mesma ordem, so' o LOCAL mudou.
# GODS_LAWS.md GL-04: CachyOS NAO reaproveita este script - imagem,
# repositorios e toolchain proprios, script proprio (cachyos.sh).
#
# python3 explicito (DEPZERO-TRACE): o nome do pacote no Arch e'
# "python" (pacman), nao "python3" - MEDIDO, 29/08/2026, o pacote
# "python" entrega o binario /usr/sbin/python3 tambem.
#
# glintfx-pkgconfig (D-A12 parte 4, revisao do CTO): ver o comentario
# em fedora.sh - mesma forma legivel por maquina, traducao propria
# desta distro.
# glintfx-pkgconfig: wayland-client=wayland
# glintfx-pkgconfig: wayland-egl=wayland
# glintfx-pkgconfig: egl=libglvnd

set -eu

CC_BIN="cc"
CXX_BIN="c++"

# CI-PIN-PKG-A (D-W8-2091, ordem do CTO): a onda inteira congela num
# instante so' (tools/ci/wave-stamp.env). A data do Arch sai do mesmo
# ONDA_STAMP por fatiamento - nao ha segunda variavel.
. "$(dirname "$0")/../wave-stamp.env"
arch_date="${ONDA_STAMP:0:4}/${ONDA_STAMP:4:2}/${ONDA_STAMP:6:2}"

# CI-IMAGEM-ARCH: modo "imagem pronta", como o do ubuntu.sh. Com a marca
# /etc/glintfx-ci/arch-pronta.env, gravada pelo Dockerfile de tools/ci/imagem/arch,
# o preparo nao toca o espelho nem instala: confere a marca, confere que os
# pacotes da linha de instalacao estao instalados e que a lista gravada bate com
# a instalada. Sem a marca, segue o caminho de instalacao.
MARCA_IMAGEM=/etc/glintfx-ci/arch-pronta.env
MODO_IMAGEM=0
if [ -f "$MARCA_IMAGEM" ]; then
    MODO_IMAGEM=1
fi

marca_valor() {
    grep -E "^$1=" "$MARCA_IMAGEM" | head -n 1 | cut -d= -f2-
}

if [ "$MODO_IMAGEM" -eq 1 ]; then
    echo "modo: imagem pronta"
    # Guarda 1: a marca tem de ser desta onda, desta base, deste Dockerfile,
    # deste arch.sh e deste manifesto da onda. Campo vazio reprova (GL-40).
    marca_onda="$(marca_valor ONDA_STAMP)"
    marca_base="$(marca_valor BASE)"
    marca_sha="$(marca_valor DOCKERFILE_SHA)"
    marca_sh="$(marca_valor ARCH_SH_SHA)"
    marca_manifesto="$(marca_valor MANIFESTO_SHA)"
    dockerfile_co="$(dirname "$0")/../imagem/arch/Dockerfile"
    manifesto_co="$(dirname "$0")/../wave-manifest/arch.txt"
    base_co="$(sed -n 's/^ARG BASE=//p' "$dockerfile_co" | head -n 1)"
    sha_co="$(sha256sum "$dockerfile_co" | cut -c1-64)"
    sh_co="$(sha256sum "$0" | cut -c1-64)"
    manifesto_sha_co="$(sha256sum "$manifesto_co" | cut -c1-64)"
    if [ -z "$marca_onda" ] || [ -z "$marca_base" ] || [ -z "$marca_sha" ] || [ -z "$marca_sh" ] || [ -z "$marca_manifesto" ]; then
        echo "FALHOU: imagem velha ou vazia: a marca $MARCA_IMAGEM nao traz os cinco campos ONDA_STAMP, BASE, DOCKERFILE_SHA, ARCH_SH_SHA e MANIFESTO_SHA (GL-40)" >&2
        exit 1
    fi
    if [ "$marca_onda" != "$ONDA_STAMP" ] || [ "$marca_base" != "$base_co" ] || [ "$marca_sha" != "$sha_co" ] || [ "$marca_sh" != "$sh_co" ] || [ "$marca_manifesto" != "$manifesto_sha_co" ]; then
        echo "FALHOU: imagem velha: a marca nao bate com a onda, a base, o Dockerfile, o arch.sh ou o manifesto deste checkout (marca: onda=$marca_onda, esperada: onda=$ONDA_STAMP). Rode o workflow ci-imagem-arch e troque o digest no ci.yml" >&2
        exit 1
    fi
fi

# Caminho de instalacao (sem marca). O corpo fica sem recuo: os portoes de
# cobertura leem a linha de instalacao no inicio da linha.
if [ "$MODO_IMAGEM" -eq 0 ]; then

# Uma linha so', no mirrorlist: o ALA por data. $repo e $arch ficam entre
# aspas simples para o pacman expandi-los, nao o shell.
printf '%s\n' 'Server = https://archive.archlinux.org/repos/'"$arch_date"'/$repo/os/$arch' \
    > /etc/pacman.d/mirrorlist

# Retry do banco (rodada 46249128747, 29/11/2026: o mirror do ALA caiu para
# menos de 1 byte/s e o `pacman -Syy` abortou em "Operation too slow" ao
# baixar extra.db). Falha de rede e' transitoria e o -Syy e' idempotente;
# nao muda pacote, versao nem imagem. Tres tentativas, com espera de 15 e
# 30 segundos entre elas. A linha de instalacao (-Syu) fica literal: os
# gates de cobertura leem essa linha, e ela nao muda.
pacman_com_retry() {
    local tentativa=1
    until pacman "$@"; do
        if [ "$tentativa" -ge 3 ]; then
            echo "arch.sh: pacman $* falhou em 3 tentativas" >&2
            return 1
        fi
        sleep $((tentativa * 15))
        tentativa=$((tentativa + 1))
    done
}

# -Syy força o banco a vir do ALA: o cache da imagem pode ser mais novo que
# o arquivo datado, e o pacman nao baixaria de novo. A linha seguinte
# (-Syu com a lista) e' a instalacao de sempre, so' que sobre o banco certo.
pacman_com_retry -Syy
pacman -Syu --noconfirm gcc cmake ninja pkgconf git \
    wayland wayland-protocols libglvnd python

fi

# Guarda 2 (conteudo, sem download), so' na imagem pronta: cada pacote da linha
# de instalacao tem de estar instalado. A lista sai da propria linha, sem repetir
# nomes; zero pacotes lidos reprova (GL-40).
if [ "$MODO_IMAGEM" -eq 1 ]; then
    pacotes_pedidos="$(sed -n '/^pacman -Syu /,/[^\\]$/p' "$0" | tr -d '\\' | tr -s ' \t' '\n\n' \
        | grep -Ev '^(pacman|-.*)?$' || true)"
    M_pedidos=0
    N_instalados=0
    for pacote in $pacotes_pedidos; do
        M_pedidos=$((M_pedidos + 1))
        if pacman -Q "$pacote" > /dev/null 2>&1; then
            N_instalados=$((N_instalados + 1))
        fi
    done
    if [ "$M_pedidos" -eq 0 ] || [ "$N_instalados" -ne "$M_pedidos" ]; then
        echo "FALHOU: guarda de conteudo: $N_instalados de $M_pedidos pacotes da linha de instalacao estao instalados (GL-40: N tem de ser igual a M e maior que zero)" >&2
        exit 1
    fi
    echo "guarda de conteudo: $N_instalados de $M_pedidos pacotes da linha de instalacao instalados, sem download"

    # Guarda 3 (integridade): a lista gravada na imagem e a instalada agora batem
    # nos dois sentidos. A identidade da imagem so' existe pelo digest no ci.yml.
    lista_viva="$(mktemp)"
    pacman -Q | sort > "$lista_viva"
    # O portao percorre so' o manifesto: cada sentido e' uma chamada.
    portao="$(dirname "$0")/../../../tests/tools/check_wave_manifest.py"
    gravada=/etc/glintfx-ci/pacman-arch.txt
    if ! python3 "$portao" --slug arch --manifesto "$gravada" --instalado-fixture "$lista_viva" \
        || ! python3 "$portao" --slug arch --manifesto "$lista_viva" --instalado-fixture "$gravada"; then
        echo "FALHOU: guarda de integridade: a lista gravada na imagem e a instalada nao batem" >&2
        exit 1
    fi
    echo "guarda de integridade: lista gravada ($(wc -l < /etc/glintfx-ci/pacman-arch.txt) linhas) e instalada ($(wc -l < "$lista_viva") linhas) batem"
    rm -f "$lista_viva"
fi

{
    echo "CC=${CC_BIN}"
    echo "CXX=${CXX_BIN}"
    echo "GLINTFX_PREP_SHA=$(sha256sum "$0" | awk '{print $1}')"
} >> "$GITHUB_ENV"

"$CC_BIN" --version
"$CXX_BIN" --version
cmake --version

# Portao de manifesto (CI-PIN-PKG-A): o instalado tem de bater com
# tools/ci/wave-manifest/arch.txt. Divergencia reprova o preparo e imprime
# as duas listas (GL-40: manifesto vazio reprova).
python3 "$(dirname "$0")/../../../tests/tools/check_wave_manifest.py" --slug arch
