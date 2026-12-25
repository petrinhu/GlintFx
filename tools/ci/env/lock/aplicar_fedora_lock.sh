#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# tools/ci/env/lock/aplicar_fedora_lock.sh - CI-PIN-PKG-B (ordem do CTO, D-W8-2090, item 3): aplica o lock Fedora da
# onda num ponto de instalacao, ANTES do `dnf -y install` do ponto. Chamado por tools/ci/env/fedora.sh, pelos cinco
# jobs Fedora do ci.yml (lint, sanitizer, gl-codegen-host-cross, debug, clang) e pelos dois estagios do
# tests/container/Containerfile. Faz tres coisas e nada mais:
#   1. copia o lock para /etc/dnf/versionlock.toml (o dnf5 le esse arquivo);
#   2. grava o repositorio updates-archive oficial com enabled=1 (versoes ja superadas, para o lock encontrar);
#   3. imprime o sha256 do lock e a contagem de entradas, e reprova se a contagem nao bater com a do dnf5.
#
# Uso: aplicar_fedora_lock.sh <pasta com fedora.versionlock.toml, fedora-updates-archive.repo e fedora-koji.txt>
#
# Quarto passo (CI-KOJI-PIN, 13/12/2026): instala, do Koji assinado, os pacotes que a trava fixa e
# que os espelhos perderam (fedora-koji.txt). Cada um tem sha256 fixo e assinatura OK com a chave do
# Fedora 45, ou o passo reprova. Mesmo padrao do KWin do #85.
#
# Piso (GODS_LAWS.md GL-40): lock vazio, repositorio sem a linha enabled=1, contagem diferente, ou um
# pacote do Koji com sha256 ou assinatura diferentes, reprovam.

set -eu

pasta="${1:?aplicar_fedora_lock: falta a pasta do lock}"
lock="$pasta/fedora.versionlock.toml"
archive="$pasta/fedora-updates-archive.repo"

fail() {
    echo "aplicar_fedora_lock: $1" >&2
    exit 1
}

[ -s "$lock" ] || fail "lock ausente ou vazio: $lock (GL-40)"
[ -s "$archive" ] || fail "repositorio updates-archive ausente ou vazio: $archive (GL-40)"

entradas="$(grep -c '^\[\[packages\]\]' "$lock" || true)"
[ "${entradas:-0}" -gt 0 ] || fail "lock sem nenhuma entrada (GL-40)"

install -m 0644 "$lock" /etc/dnf/versionlock.toml
sed 's/^enabled=.*/enabled=1/' "$archive" > /etc/yum.repos.d/fedora-updates-archive.repo
grep -q '^enabled=1$' /etc/yum.repos.d/fedora-updates-archive.repo || fail "updates-archive sem enabled=1 (GL-40)"

dnf_entradas="$(dnf5 --disablerepo='*' versionlock list 2>/dev/null | grep -c '^Package name:' || true)"
echo "aplicar_fedora_lock: lock sha256=$(sha256sum "$lock" | cut -c1-64) entradas=$entradas dnf5=$dnf_entradas"
[ "$dnf_entradas" -eq "$entradas" ] || fail "dnf5 le $dnf_entradas entrada(s) de $entradas no lock (GL-40)"

# Quarto passo: os pacotes travados que vem do Koji assinado (fedora-koji.txt). Campos: nome fonte versao release arquitetura chave sha256.
koji="$pasta/fedora-koji.txt"
[ -s "$koji" ] || fail "lista do Koji ausente ou vazia: $koji (GL-40)"
chave_fedora=/usr/share/pki/rpm-gpg/RPM-GPG-KEY-fedora-45-primary
[ -s "$chave_fedora" ] || fail "chave do Fedora 45 ausente: $chave_fedora (GL-40)"
rpmkeys --import "$chave_fedora" || fail "rpmkeys --import falhou para $chave_fedora (GL-40)"

baixa="$(mktemp -d)"
rpms=""
while read -r nome fonte versao release arch chave sha; do
    case "$nome" in
        ''|\#*) continue ;;
    esac
    arquivo="$nome-$versao-$release.$arch.rpm"
    url="https://kojipkgs.fedoraproject.org/packages/$fonte/$versao/$release/data/signed/$chave/$arch/$arquivo"
    curl -fsSL --max-time 900 -o "$baixa/$arquivo" "$url" || fail "download do Koji falhou: $url (GL-40)"
    obtido="$(sha256sum "$baixa/$arquivo" | cut -c1-64)"
    [ "$obtido" = "$sha" ] || fail "sha256 de $arquivo diferente do fixado em fedora-koji.txt (obtido $obtido) (GL-40)"
    saida="$(LC_ALL=C rpmkeys --checksig "$baixa/$arquivo" 2>&1)" || fail "rpmkeys --checksig falhou em $arquivo: $saida (GL-40)"
    printf '%s\n' "$saida" | grep -q 'digests signatures OK$' || fail "$arquivo sem assinatura OK: $saida (GL-40)"
    if printf '%s\n' "$saida" | grep -Eq 'NOKEY|NOT OK|MISSING'; then fail "assinatura reprovada em $arquivo: $saida (GL-40)"; fi
    rpms="$rpms $baixa/$arquivo"
done < "$koji"

[ -n "$rpms" ] || fail "fedora-koji.txt sem nenhum pacote (GL-40)"
# shellcheck disable=SC2086
dnf -y install --setopt=localpkg_gpgcheck=1 $rpms
rm -rf "$baixa"
