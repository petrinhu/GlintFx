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
    # Ref que comeca com traco viraria opcao do git archive.
    case "$_fg_ref" in ""|-*) echo "fonte_git: ref vazio ou com traco no inicio em $1" >&2; return 1 ;; esac
    rm -rf "$_fg_trab/clone"
    mkdir -p "$_fg_trab"
    git clone -q -- "$_fg_repo" "$_fg_trab/clone" || return 1
    # Como o makepkg (pacman, scripts/libmakepkg/source/git.sh.in): desliga export-subst e export-ignore
    # no clone, para o archive sair igual ao que a soma do .SRCINFO registra. Sem isso, o xz (que marca
    # arquivos com export-ignore) sai com outra soma.
    printf '* -export-subst -export-ignore\n' >"$_fg_trab/clone/.git/info/attributes" || return 1
    git -C "$_fg_trab/clone" -c core.abbrev=no archive --format tar "$_fg_ref" >"$_fg_saida" || return 1
    [ -s "$_fg_saida" ] || { echo "fonte_git: archive vazio para $_fg_ref" >&2; return 1; }
}

# Busca da receita de um pacote cachyos no clone do CachyOS-PKGBUILDS (o gerador e' o unico chamador).
# O nome da pasta nao diz qual receita gerou o binario: o zstd de 27/12/2026 saiu de zstd/zstd-pgo, cujo
# PKGBUILD declara pkgname=zstd. receita_pastas so' escolhe onde procurar; a prova e' o sha256 do PKGBUILD.

# Pastas do HEAD cujo nome e' o pkgbase, ou cujo PKGBUILD declara o pkgbase ou o pkgname. Ordem fixa (primeiro
# a de mesmo nome, depois por caminho), que decide quando o mesmo PKGBUILD esta em duas pastas. O PKGBUILD e'
# lido como texto, nunca executado: nome montado por variavel so' e' achado pelo nome da pasta.
# Uso: receita_pastas <repo> <pkgbase> <pkgname>
receita_pastas() {
    {
        git -C "$1" ls-tree -r --name-only HEAD \
            | awk -v b="$2" '{ n = split($0, p, "/"); if (n >= 2 && p[n] == "PKGBUILD" && p[n - 1] == b) print }' \
            | LC_ALL=C sort
        git -C "$1" grep -lwF -e "$2" -e "$3" HEAD -- ':(glob)**/PKGBUILD' | sed 's/^HEAD://' | LC_ALL=C sort \
            | while IFS= read -r _rp_arq; do
                if git -C "$1" show "HEAD:$_rp_arq" | awk -v a="$2" -v b="$3" '
                    { sub(/#.*/, "") }
                    !dentro && /^[ \t]*(pkgbase|pkgname)[+]?=/ { dentro = 1; sub(/^[^=]*=/, ""); lista = ($0 ~ /^[(]/) }
                    dentro {
                        if (!lista || $0 ~ /[)]/) dentro = 0
                        gsub(/[()"\047]/, " ")
                        for (i = 1; i <= NF; i++) if ($i == a || $i == b) achou = 1
                    }
                    END { exit !achou }
                '; then
                    printf '%s\n' "$_rp_arq"
                fi
            done
    } | sed 's|/PKGBUILD$||' | awk '!visto[$0]++'
}

# Imprime "commit pasta" do PKGBUILD com o sha256 dado, ate 500 commits por pasta, na ordem das pastas e do
# commit mais novo ao mais antigo. Nada impresso: nenhuma pasta tem o hash, e quem chama decide (GL-40).
# Uso: receita_por_sha <repo> <sha256> <pasta>...
receita_por_sha() {
    _rs_repo="$1"
    _rs_sha="$2"
    shift 2
    for _rs_dir in "$@"; do
        for _rs_c in $(git -C "$_rs_repo" log -n 500 --format=%H -- "$_rs_dir"); do
            _rs_h="$(git -C "$_rs_repo" show "$_rs_c:$_rs_dir/PKGBUILD" 2>/dev/null | sha256sum | awk '{ print $1 }')"
            if [ "$_rs_h" = "$_rs_sha" ]; then
                echo "$_rs_c $_rs_dir"
                return 0
            fi
        done
    done
}

# Tira dos pares "fonte<TAB>soma" a assinatura destacada (X.sig, X.asc, X.sign) com soma SKIP, e so' quando o
# proprio X esta na lista com soma de verdade (zstd: source=(....tar.zst{,.sig})). Ela nao e' baixada nem
# publicada, porque nada a confere; X continua conferido. Qualquer outro SKIP fica na lista, e reprova.
# Uso: fontes_sem_assinatura <arquivo de pares>
fontes_sem_assinatura() {
    awk -F '\t' '
        { nome = $1; sub(/::.*/, "", nome) }
        NR == FNR { if ($2 != "SKIP") soma[nome] = 1; next }
        $2 == "SKIP" && sub(/[.](sig|asc|sign)$/, "", nome) && (nome in soma) { next }
        { print }
    ' "$1" "$1"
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

    if fonte_git_arquivo "git+file://$_fs_repo#tag=--list" "$_fs_base/d.tar" "$_fs_base/t4" 2>/dev/null; then
        echo "selftest fonte git ref que comeca com traco: FALHOU (aceitou)"; _fs_falhas=$((_fs_falhas + 1))
    else
        echo "selftest fonte git ref que comeca com traco: ok (reprovou)"
    fi

    # Receita em pasta de outro nome (o caso do zstd): zstd/zstd e zstd/zstd-pgo declaram pkgname=zstd.
    _fs_rec="$_fs_base/receitas"
    mkdir -p "$_fs_rec/zstd/zstd" "$_fs_rec/zstd/zstd-pgo" "$_fs_rec/zstd/lib32-zstd" "$_fs_rec/a/lista"
    git -C "$_fs_rec" init -q
    git -C "$_fs_rec" config core.hooksPath /dev/null
    printf 'pkgname=zstd\npkgrel=1\n' >"$_fs_rec/zstd/zstd/PKGBUILD"
    printf 'pkgname=zstd\npkgrel=1\n# pgo\n' >"$_fs_rec/zstd/zstd-pgo/PKGBUILD"
    printf '# pkgname=zstd\npkgname=lib32-zstd\ndepends=(zstd)\n' >"$_fs_rec/zstd/lib32-zstd/PKGBUILD"
    printf "pkgname=(\n  'outro'\n  'zstd'\n)\n" >"$_fs_rec/a/lista/PKGBUILD"
    git -C "$_fs_rec" add .
    git -C "$_fs_rec" -c user.name=ci -c user.email=ci@invalid -c commit.gpgsign=false commit -q -m r1
    _fs_c1="$(git -C "$_fs_rec" rev-parse HEAD)"
    _fs_pgo="$(sha256sum "$_fs_rec/zstd/zstd-pgo/PKGBUILD" | awk '{ print $1 }')"
    # r2: a receita pgo muda, e a pasta a/lista passa a ter o mesmo PKGBUILD de zstd/zstd (hash em duas pastas).
    printf 'pkgname=zstd\npkgrel=2\n# pgo\n' >"$_fs_rec/zstd/zstd-pgo/PKGBUILD"
    cp "$_fs_rec/zstd/zstd/PKGBUILD" "$_fs_rec/a/lista/PKGBUILD"
    git -C "$_fs_rec" -c user.name=ci -c user.email=ci@invalid -c commit.gpgsign=false commit -q -am r2
    _fs_dup="$(sha256sum "$_fs_rec/zstd/zstd/PKGBUILD" | awk '{ print $1 }')"

    _fs_confere() {
        if [ "$2" = "$3" ]; then echo "selftest $1: ok"; else echo "selftest $1: FALHOU (obtido '$2', esperado '$3')"; _fs_falhas=$((_fs_falhas + 1)); fi
    }
    _fs_pastas="$(receita_pastas "$_fs_rec" zstd zstd)"
    _fs_confere "receita: pastas que declaram o pacote, em ordem fixa" "$(printf '%s\n' "$_fs_pastas" | paste -sd' ' -)" "zstd/zstd a/lista zstd/zstd-pgo"
    _fs_confere "receita em pasta de outro nome" "$(receita_por_sha "$_fs_rec" "$_fs_pgo" $_fs_pastas)" "$_fs_c1 zstd/zstd-pgo"
    _fs_confere "receita: mesmo hash em duas pastas, vence a de mesmo nome" "$(receita_por_sha "$_fs_rec" "$_fs_dup" $_fs_pastas)" "$_fs_c1 zstd/zstd"
    _fs_confere "receita: nenhuma pasta tem o hash" "$(receita_por_sha "$_fs_rec" "$esperado" $_fs_pastas)" ""
    git -C "$_fs_rec" checkout -q "$_fs_c1"
    _fs_confere "receita: pkgname em lista de varias linhas" "$(receita_pastas "$_fs_rec" outro outro)" "a/lista"

    # Assinatura destacada com SKIP sai da lista so' quando a fonte que ela assina tem soma.
    printf 'https://x/z.tar.zst\tabc\nhttps://x/z.tar.zst.sig\tSKIP\n' >"$_fs_base/pares1"
    _fs_confere "fonte: assinatura SKIP de fonte com soma sai da lista" "$(fontes_sem_assinatura "$_fs_base/pares1")" "$(head -1 "$_fs_base/pares1")"
    printf 'https://x/z.tar.zst\tSKIP\nhttps://x/z.tar.zst.sig\tSKIP\nhttps://x/w.sig\tSKIP\n' >"$_fs_base/pares2"
    _fs_confere "fonte: SKIP sem prova continua na lista" "$(fontes_sem_assinatura "$_fs_base/pares2")" "$(cat "$_fs_base/pares2")"

    rm -rf "$_fs_base"
    [ "$_fs_falhas" -eq 0 ] || { echo "fonte_git: $_fs_falhas controle(s) falharam" >&2; return 1; }
    echo "fonte_git: autoteste verde"
}

if [ "${0##*/}" = "fonte_git.sh" ] && [ "${1:-}" = "--selftest" ]; then
    set -eu
    _fonte_git_selftest
fi
