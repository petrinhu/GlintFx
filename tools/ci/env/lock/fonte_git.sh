#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# tools/ci/env/lock/fonte_git.sh - CI-PIN-PKG-C: fonte do tipo git do PKGBUILD
# (`source = nome::git+URL?signed#tag=X`, ou #commit=X, ou #branch=X).
#
# Por que existe: o gerador so' sabia baixar fonte por curl, e curl nao fala
# `git+https`. Reprovou na CI de 27/12/2026 com archlinux-keyring 20261204, que
# o CachyOS-PKGBUILDS traz como fonte git com soma sha256 (nao SKIP).
#
# Conteudo: o pacman (makepkg) confere fonte git pelo sha256 do `git archive` do
# ref, sem prefixo: `git -c core.abbrev=no -C <repo> archive --format tar <ref>`.
# Esta funcao so' clona, arquiva e grava o tar. A conferencia da soma continua no
# gerador (GL-40): sem soma igual ao .SRCINFO, a onda reprova.
#
# Declarado: `?signed` (verificacao GPG da tag) NAO e' feito aqui. A soma prova o
# conteudo; a assinatura da tag nao e' conferida por este caminho.
#
# Uso:
#   fonte_git_arquivo <git+URL[?signed]#tag=X|commit=X|branch=X> <tar de saida> <pasta de trabalho>
#   sh fonte_git.sh --selftest        (fixture local, nada de rede)

fonte_git_arquivo() {
    _fg_url="${1#git+}"
    _fg_saida="$2"
    _fg_trab="$3"
    case "$_fg_url" in
        *"#"*) ;;
        *) echo "fonte_git: sem fragmento #tag=, #commit= ou #branch= em $1" >&2; return 1 ;;
    esac
    _fg_ref="${_fg_url#*#}"
    _fg_repo="${_fg_url%%#*}"
    _fg_repo="${_fg_repo%%\?*}"
    case "$_fg_ref" in
        tag=*|commit=*|branch=*) _fg_ref="${_fg_ref#*=}" ;;
        *) echo "fonte_git: fragmento nao suportado em $1" >&2; return 1 ;;
    esac
    # `?signed` pode vir depois do fragmento (xz: #tag=v5.8.5?signed); sem o corte, o ref vira lixo.
    _fg_ref="${_fg_ref%%\?*}"
    [ -n "$_fg_ref" ] || { echo "fonte_git: ref vazio em $1" >&2; return 1; }
    rm -rf "$_fg_trab/clone"
    mkdir -p "$_fg_trab"
    git clone -q "$_fg_repo" "$_fg_trab/clone" || return 1
    # Como o makepkg (pacman, scripts/libmakepkg/source/git.sh.in): desliga export-subst e export-ignore
    # no clone, para o archive sair igual ao que a soma do .SRCINFO registra. Sem isso, o xz (que marca
    # arquivos com export-ignore) sai com outra soma.
    printf '* -export-subst -export-ignore\n' >"$_fg_trab/clone/.git/info/attributes" || return 1
    git -C "$_fg_trab/clone" -c core.abbrev=no archive --format tar "$_fg_ref" >"$_fg_saida" || return 1
    [ -s "$_fg_saida" ] || { echo "fonte_git: archive vazio para $_fg_ref" >&2; return 1; }
}

_fonte_git_selftest() {
    _fs_tmp="$(mktemp -d "${TMPDIR:-.}/fonte-git-selftest.XXXXXX")" || return 1
    # file:// exige caminho absoluto: sem TMPDIR (CI) o mktemp devolve relativo.
    _fs_base="$(cd "$_fs_tmp" && pwd)" || return 1
    _fs_repo="$_fs_base/repo"
    mkdir -p "$_fs_repo"
    git -C "$_fs_repo" init -q
    git -C "$_fs_repo" config core.hooksPath /dev/null
    printf 'um\n' >"$_fs_repo/arq.txt"
    printf 'so no clone\n' >"$_fs_repo/ignorado.txt"
    printf 'ignorado.txt export-ignore\n' >"$_fs_repo/.gitattributes"
    git -C "$_fs_repo" add arq.txt ignorado.txt .gitattributes
    git -C "$_fs_repo" -c user.name=ci -c user.email=ci@invalid -c commit.gpgsign=false commit -q -m v1
    git -C "$_fs_repo" -c user.name=ci -c user.email=ci@invalid tag -a v1 -m v1
    printf 'dois\n' >"$_fs_repo/arq.txt"
    git -C "$_fs_repo" -c user.name=ci -c user.email=ci@invalid -c commit.gpgsign=false commit -q -am v2
    git -C "$_fs_repo" -c user.name=ci -c user.email=ci@invalid tag -a v2 -m v2
    # A soma esperada usa o mesmo corte de atributos que o makepkg faz no clone.
    printf '* -export-subst -export-ignore\n' >"$_fs_repo/.git/info/attributes"

    _fs_falhas=0
    esperado="$(git -C "$_fs_repo" -c core.abbrev=no archive --format tar v1 | sha256sum | awk '{ print $1 }')"
    fonte_git_arquivo "git+file://$_fs_repo?signed#tag=v1" "$_fs_base/a.tar" "$_fs_base/t1" || _fs_falhas=$((_fs_falhas + 1))
    obtido="$(sha256sum "$_fs_base/a.tar" | awk '{ print $1 }')"
    if [ "$obtido" = "$esperado" ]; then echo "selftest fonte git tag: ok"; else echo "selftest fonte git tag: FALHOU"; _fs_falhas=$((_fs_falhas + 1)); fi

    fonte_git_arquivo "git+file://$_fs_repo#tag=v1?signed" "$_fs_base/c.tar" "$_fs_base/t3" || _fs_falhas=$((_fs_falhas + 1))
    if tar -tf "$_fs_base/c.tar" | grep -qx "ignorado.txt"; then echo "selftest fonte git export-ignore nao exclui arquivo: ok"; else echo "selftest fonte git export-ignore nao exclui arquivo: FALHOU"; _fs_falhas=$((_fs_falhas + 1)); fi
    if [ "$(sha256sum "$_fs_base/c.tar" | awk '{ print $1 }')" = "$esperado" ]; then echo "selftest fonte git ?signed apos o fragmento: ok"; else echo "selftest fonte git ?signed apos o fragmento: FALHOU"; _fs_falhas=$((_fs_falhas + 1)); fi

    errado="$(git -C "$_fs_repo" -c core.abbrev=no archive --format tar v2 | sha256sum | awk '{ print $1 }')"
    if [ "$obtido" != "$errado" ]; then echo "selftest fonte git tag distingue v1 de v2: ok"; else echo "selftest fonte git tag distingue v1 de v2: FALHOU"; _fs_falhas=$((_fs_falhas + 1)); fi

    if fonte_git_arquivo "git+file://$_fs_repo" "$_fs_base/b.tar" "$_fs_base/t2" 2>/dev/null; then
        echo "selftest fonte git sem fragmento: FALHOU (aceitou)"; _fs_falhas=$((_fs_falhas + 1))
    else
        echo "selftest fonte git sem fragmento: ok (reprovou)"
    fi

    rm -rf "$_fs_base"
    [ "$_fs_falhas" -eq 0 ] || { echo "fonte_git: $_fs_falhas controle(s) falharam" >&2; return 1; }
    echo "fonte_git: autoteste verde"
}

if [ "${0##*/}" = "fonte_git.sh" ] && [ "${1:-}" = "--selftest" ]; then
    set -eu
    _fonte_git_selftest
fi
