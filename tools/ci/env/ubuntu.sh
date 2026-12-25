#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# tools/ci/env/ubuntu.sh - CI-SPLIT-PER-OS A3b (docs/plano-ci-split-
# per-os.md secao 4.4): preparo do alvo Ubuntu. TRES responsabilidades
# e nada mais (secao 4.4): instalar, exportar CC/CXX ($GITHUB_ENV) e
# imprimir as versoes. A3c (D-A13): exporta tambem GLINTFX_PREP_SHA
# (sha256 do PROPRIO script) - o passo "Checkout e' repositorio git" do
# ci.yml confere esse valor contra o script real apos o checkout
# definitivo, provando que o script que rodou (via checkout de
# bootstrap, sem git) e' byte-a-byte o mesmo que o repo real tem.
# COMPORTAMENTO IDENTICO ao campo `instalar` que vivia na matriz do job
# `linux` antes desta fatia (ci.yml, entradas "Ubuntu - compartilhado/
# estatico") - mesmos pacotes, mesma ordem, so' o LOCAL mudou.
#
# gcc-14/g++-14 explicitos (PKG-NATIVE, 27/08/2026): o g++ padrao do
# 24.04 e' o 13.3 (C++23 parcial); o piso de toolchain do projeto e'
# GCC 14. python3 explicito pelo mesmo motivo de fedora.sh (DEPZERO-
# TRACE) - MEDIDO: Ubuntu tem pacote "python3" (apt), expondo /usr/
# bin/python3.
#
# glintfx-pkgconfig (D-A12 parte 4, revisao do CTO): ver o comentario
# em fedora.sh - mesma forma legivel por maquina, traducao propria
# desta distro.
# glintfx-pkgconfig: wayland-client=libwayland-dev
# glintfx-pkgconfig: wayland-egl=libwayland-dev
# glintfx-pkgconfig: egl=libegl-dev

set -eu

CC_BIN="gcc-14"
CXX_BIN="g++-14"

# CI-PIN-PKG-A (D-W8-2091, ordem do CTO): a onda inteira congela num
# instante so' (tools/ci/wave-stamp.env). Lido por "$(dirname "$0")", que
# funciona tambem do checkout de bootstrap, onde a arvore vem inteira.
. "$(dirname "$0")/../wave-stamp.env"

# CI-IMAGEM-UBUNTU F1 (plano do CTO, secoes 2 a 4): modo "imagem pronta". Com a
# marca /etc/glintfx-ci/ubuntu-pronta.env, gravada pelo Dockerfile de
# tools/ci/imagem/ubuntu, o preparo nao atualiza indice nem usa o snapshot: confere
# a marca, instala so' o que a imagem ja tem, sem download, e confere a lista
# gravada contra a instalada. Sem a marca, segue o caminho de hoje, inalterado.
MARCA_IMAGEM=/etc/glintfx-ci/ubuntu-pronta.env
MODO_IMAGEM=0
if [ -f "$MARCA_IMAGEM" ]; then
    MODO_IMAGEM=1
fi
TENTATIVAS_INSTALACAO=5

marca_valor() {
    grep -E "^$1=" "$MARCA_IMAGEM" | head -n 1 | cut -d= -f2-
}

if [ "$MODO_IMAGEM" -eq 1 ]; then
    echo "modo: imagem pronta"
    # Guarda 1: a marca tem de ser desta onda, desta base, deste Dockerfile,
    # deste ubuntu.sh e deste manifesto da onda. Os dois ultimos sao conferidos
    # aqui e na construcao (Dockerfile), pelo sha256 dos arquivos do checkout.
    # Nenhum dos cinco campos pode estar vazio (GL-40: varredura vazia reprova).
    marca_onda="$(marca_valor ONDA_STAMP)"
    marca_base="$(marca_valor BASE)"
    marca_sha="$(marca_valor DOCKERFILE_SHA)"
    marca_sh="$(marca_valor UBUNTU_SH_SHA)"
    marca_manifesto="$(marca_valor MANIFESTO_SHA)"
    dockerfile_co="$(dirname "$0")/../imagem/ubuntu/Dockerfile"
    manifesto_co="$(dirname "$0")/../wave-manifest/ubuntu.txt"
    base_co="$(sed -n 's/^ARG BASE=//p' "$dockerfile_co" | head -n 1)"
    sha_co="$(sha256sum "$dockerfile_co" | cut -c1-64)"
    sh_co="$(sha256sum "$0" | cut -c1-64)"
    manifesto_sha_co="$(sha256sum "$manifesto_co" | cut -c1-64)"
    if [ -z "$marca_onda" ] || [ -z "$marca_base" ] || [ -z "$marca_sha" ] || [ -z "$marca_sh" ] || [ -z "$marca_manifesto" ]; then
        echo "FALHOU: imagem velha ou vazia: a marca $MARCA_IMAGEM nao traz os cinco campos ONDA_STAMP, BASE, DOCKERFILE_SHA, UBUNTU_SH_SHA e MANIFESTO_SHA (GL-40)" >&2
        exit 1
    fi
    if [ "$marca_onda" != "$ONDA_STAMP" ] || [ "$marca_base" != "$base_co" ] || [ "$marca_sha" != "$sha_co" ] || [ "$marca_sh" != "$sh_co" ] || [ "$marca_manifesto" != "$manifesto_sha_co" ]; then
        echo "FALHOU: imagem velha: a marca nao bate com a onda, a base, o Dockerfile, o ubuntu.sh ou o manifesto deste checkout (marca: onda=$marca_onda, esperada: onda=$ONDA_STAMP). Rode o workflow ci-imagem-ubuntu e troque o digest no ci.yml" >&2
        exit 1
    fi
fi

# ca-certificates vem ANTES do snapshot: sem ele o apt nao fala https com
# snapshot.ubuntu.com (o http redireciona para https). Ele e' lido do
# arquivo vivo do dia - lacuna declarada na D-W8-2093.
# `--yes` (e nao `-y`) de proposito: o portao de cobertura de pacote
# (tests/tools/check_pkg_dep_coverage.py) le a PRIMEIRA linha `apt-get
# install -y` como lista da distro; ca-certificates e' pre-requisito de
# transporte, nao pacote-alvo. Declarado no relatorio do CI-PIN-PKG-A.
# Repeticao de download por arquivo (04/12/2026): o espelho devolve 500/503
# no meio de um download, e o apt, sem esta opcao, desiste no primeiro erro.
# Equivale a `-o Acquire::Retries=5`, mas num arquivo de configuracao, para
# nao mexer na linha de instalacao da lista da distro, que o portao de
# cobertura de pacote (check_pkg_dep_coverage.py) le como primeira ocorrencia.
printf 'Acquire::Retries "5";\n' > /etc/apt/apt.conf.d/80ci-retries

# Esperas entre as tentativas (04/12/2026, ordem do coordenador): o espelho
# do snapshot ficou fora por dezenas de minutos (rodada 47378048351: 34 min
# de tentativas e 503). Soma: 900 s, uns 15 min, mais o timeout por tentativa
# do update. Isto NAO cobre queda de horas: essa so se resolve na troca de
# onda, com a copia duravel dos pacotes.
ESPERAS_S=(120 210 270 300)

# Repete um comando ate 5 vezes com ESPERAS_S entre as tentativas; reprova
# (retorno 1) se nenhuma fechar. Usada antes do snapshot, na instalacao do
# ca-certificates, que busca no arquivo vivo.
repete_com_espera() {
    rotulo_r="$1"
    shift
    tentativa_r=1
    while :; do
        rc_r=0
        "$@" || rc_r=$?
        if [ "$rc_r" -eq 0 ]; then
            return 0
        fi
        if [ "$tentativa_r" -ge 5 ]; then
            echo "FALHOU: $rotulo_r nao fechou em 5 tentativas (rc=$rc_r)" >&2
            return 1
        fi
        espera_r=$(( ESPERAS_S[tentativa_r - 1] ))
        echo "AVISO: $rotulo_r com falha (tentativa $tentativa_r de 5, rc=$rc_r); nova tentativa em ${espera_r}s" >&2
        tentativa_r=$((tentativa_r + 1))
        sleep "$espera_r"
    done
}

# O update inicial, do arquivo vivo, fica como estava: o apt sai com rc 0
# mesmo com `Err:` em todos os indices (medido num container sem rede), entao
# ele nao reprova sozinho. Quem reprova e a instalacao do ca-certificates logo
# abaixo, que tem a repeticao.
# Bloco so' do caminho de hoje (sem marca): na imagem pronta nao ha indice a
# atualizar nem snapshot a escrever. O corpo fica sem recuo de proposito, para
# o diff da F1 ficar so' nas linhas novas.
if [ "$MODO_IMAGEM" -eq 0 ]; then
apt-get update
repete_com_espera "instalacao de ca-certificates" env DEBIAN_FRONTEND=noninteractive apt-get install --yes ca-certificates || exit 1

printf 'APT::Snapshot "%s";\n' "$ONDA_STAMP" > /etc/apt/apt.conf.d/50snapshot

# O snapshot so' vale se o apt o usou de fato: a saida do update precisa
# citar snapshot.ubuntu.com, senao o congelamento falhou em silencio.
# Espelho do snapshot oscila: em 04/12/2026 respondeu 500/502/503 para
# resolute-updates e resolute-security, em rodadas seguidas. O apt NAO sai
# com erro nesse caso: imprime "W: Some index files failed to download.
# They have been ignored, or old ones used instead" e segue com lista
# antiga misturada a nova. Medido na rodada 47327377229: o perl-base do
# indice falho nao casava com o do indice bom, e o preparo reprovou so'
# na instalacao. Por isso o update so' vale se o log nao trouxer falha de
# busca: repete com espera, tempo limitado por tentativa, e reprova alto.
# Versoes e fonte nao mudam: mesmo ONDA_STAMP, mesma lista de fontes.
tentativa=1
while :; do
    rc_update=0
    snapshot_log="$(timeout 300 apt-get update 2>&1)" || rc_update=$?
    printf '%s\n' "$snapshot_log"
    falha_busca=0
    if printf '%s\n' "$snapshot_log" | grep -Eq '^(Err:|W: Failed to fetch|W: Some index files failed)'; then
        falha_busca=1
    fi
    cita_snapshot=0
    case "$snapshot_log" in
        *snapshot.ubuntu.com*) cita_snapshot=1 ;;
    esac
    if [ "$rc_update" -eq 0 ] && [ "$falha_busca" -eq 0 ] && [ "$cita_snapshot" -eq 1 ]; then
        break
    fi
    if [ "$tentativa" -ge 5 ]; then
        echo "FALHOU: apt-get update do snapshot nao fechou limpo em 5 tentativas (rc=$rc_update, falha_busca=$falha_busca, cita_snapshot=$cita_snapshot)" >&2
        exit 1
    fi
    espera=$(( ESPERAS_S[tentativa - 1] ))
    echo "AVISO: apt-get update do snapshot com falha (tentativa $tentativa de 5); nova tentativa em ${espera}s" >&2
    tentativa=$((tentativa + 1))
    sleep "$espera"
done
fi

# A instalacao tambem repete o install inteiro (04/12/2026): o download dos
# pacotes falhou tres vezes no mesmo dia com 500/503 do snapshot. Espera
# com o mesmo calendario do update. Reprova de vez na quinta tentativa.
# Lista de pacotes e fonte nao mudam.
# Guarda 2 (conteudo, sem download), so' na imagem pronta: a mesma linha de
# instalacao, uma tentativa so' e com a opcao que proibe o download. Se a imagem
# nao tem algum pacote, ou tem outra versao da candidata, o apt precisaria
# baixar algo, e a guarda reprova. A prova de que o apt sai com erro nesse caso
# e' o controle negativo do workflow ci-imagem-ubuntu (inferencia GL-27 ate' la).
if [ "$MODO_IMAGEM" -eq 1 ]; then
    printf 'APT::Get::Download "false";\n' > /etc/apt/apt.conf.d/90glintfx-offline
    TENTATIVAS_INSTALACAO=1
fi
tentativa_instalacao=1
while :; do
    rc_install=0
    DEBIAN_FRONTEND=noninteractive apt-get install -y \
        g++-14 gcc-14 cmake ninja-build pkg-config git \
        libwayland-dev libwayland-bin wayland-protocols libegl-dev python3 \
        || rc_install=$?
    if [ "$rc_install" -eq 0 ]; then
        break
    fi
    if [ "$tentativa_instalacao" -ge "$TENTATIVAS_INSTALACAO" ]; then
        if [ "$MODO_IMAGEM" -eq 1 ]; then
            echo "FALHOU: guarda de conteudo: a imagem nao tem o que a linha de instalacao exige, sem download (rc=$rc_install)" >&2
        else
            echo "FALHOU: apt-get install nao fechou em 5 tentativas (rc=$rc_install)" >&2
        fi
        exit 1
    fi
    espera_instalacao=$(( ESPERAS_S[tentativa_instalacao - 1] ))
    echo "AVISO: apt-get install com falha (tentativa $tentativa_instalacao de 5, rc=$rc_install); nova tentativa em ${espera_instalacao}s" >&2
    tentativa_instalacao=$((tentativa_instalacao + 1))
    sleep "$espera_instalacao"
done

# Guarda 2, sucesso (so' na imagem pronta): N de M pacotes da linha de instalacao
# estao instalados. M sai da propria linha (sem repetir nomes); N conta os que o
# dpkg lista como instalados. N == M > 0, senao reprova (GL-40).
if [ "$MODO_IMAGEM" -eq 1 ]; then
    pacotes_pedidos="$(awk '/rc_install=0/{f=1;next} f && /DEBIAN_FRONTEND/{next} f && /rc_install=/{exit} f' "$0" \
        | tr -d '\\' | tr -s ' \t' '\n\n' | grep -v '^$' || true)"
    M_pedidos=$(printf '%s\n' "$pacotes_pedidos" | awk 'NF{n++} END{print n+0}')
    N_instalados=0
    for pacote in $pacotes_pedidos; do
        if dpkg-query -W -f='${Status}' "$pacote" 2>/dev/null | grep -qx 'install ok installed'; then
            N_instalados=$((N_instalados + 1))
        fi
    done
    if [ "$M_pedidos" -eq 0 ] || [ "$N_instalados" -ne "$M_pedidos" ]; then
        echo "FALHOU: guarda de conteudo: $N_instalados de $M_pedidos pacotes da linha de instalacao estao instalados (GL-40: N tem de ser igual a M e maior que zero)" >&2
        exit 1
    fi
    echo "guarda de conteudo: $N_instalados de $M_pedidos pacotes da linha de instalacao instalados, sem download"
fi

{
    echo "CC=${CC_BIN}"
    echo "CXX=${CXX_BIN}"
    echo "GLINTFX_PREP_SHA=$(sha256sum "$0" | awk '{print $1}')"
} >> "$GITHUB_ENV"

"$CC_BIN" --version
"$CXX_BIN" --version
cmake --version

# Guarda 3 (integridade), so' na imagem pronta: a lista gravada na imagem
# (/etc/glintfx-ci/dpkg-ubuntu.txt) e a instalada agora batem nos dois sentidos,
# pelo mesmo portao de manifesto. Pega pacote instalado, removido ou trocado de
# versao DEPOIS do build, numa imagem ja construida. NAO pega uma imagem adulterada
# de ponta a ponta, que traga a lista e o dpkg coerentes entre si: a identidade da
# imagem so existe pelo digest fixado no ci.yml (F2).
if [ "$MODO_IMAGEM" -eq 1 ]; then
    lista_gravada=/etc/glintfx-ci/dpkg-ubuntu.txt
    lista_viva="$(mktemp)"
    dpkg-query -W -f='${binary:Package} ${Version}\n' | sort > "$lista_viva"
    if [ ! -s "$lista_viva" ]; then
        echo "FALHOU: guarda de integridade: varredura de instalados com zero itens (GL-40)" >&2
        exit 1
    fi
    python3 "$(dirname "$0")/../../../tests/tools/check_wave_manifest.py" --slug ubuntu \
        --manifesto "$lista_gravada" --instalado-fixture "$lista_viva"
    python3 "$(dirname "$0")/../../../tests/tools/check_wave_manifest.py" --slug ubuntu \
        --manifesto "$lista_viva" --instalado-fixture "$lista_gravada"
    n_gravada=$(awk 'NF{n++} END{print n+0}' "$lista_gravada")
    n_viva=$(awk 'NF{n++} END{print n+0}' "$lista_viva")
    echo "guarda de integridade: lista gravada ($n_gravada linhas) e instalada ($n_viva linhas) conferidas nos dois sentidos"
fi

# Portao de manifesto (CI-PIN-PKG-A): o instalado tem de bater com
# tools/ci/wave-manifest/ubuntu.txt. Divergencia reprova o preparo e
# imprime as duas listas (GL-40: manifesto vazio reprova).
python3 "$(dirname "$0")/../../../tests/tools/check_wave_manifest.py" --slug ubuntu
