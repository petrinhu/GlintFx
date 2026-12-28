#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# run_com_armadilha.sh - roda um comando DENTRO de um bwrap (D-A27, C-1 do CTO, CI-SPLIT-PER-OS,
# GL-09/L-50 global): --unshare-all (sem rede, sem sessao, sem IPC), --die-with-parent, /tmp, /var/tmp, /run
# e /home privados (tmpfs), /var/tmp privado e VAZIO (diretorio descartavel no sistema de arquivos do hospedeiro: o consolidar.sh usa `cp --reflink=always`, que um tmpfs nao tem), /usr e /etc so' leitura, e a raiz do repositorio re-ligada so' leitura
# no MESMO caminho. Dentro, dentro_da_sandbox.sh PROVA o isolamento antes do comando, poe a
# armadilha de virsh/ssh/scp/qemu-system/virt-install na frente do PATH e reprova se o log dela nao
# estiver vazio. O disco e o socket da VM real nao EXISTEM la dentro: por isso o qemu-img nao e'
# armadilha (nenhuma checagem de argv o fecha).
# Sem bwrap utilizavel: sai 77 (pulo do ctest) e diz o motivo. O rc do comando atravessa.
#
# Usage: run_com_armadilha.sh <comando> [argumentos...]
if [ "$#" -eq 0 ]; then
  echo "Uso: $0 <comando> [argumentos...]" >&2
  exit 2
fi
# so' builtins ate aqui: sem PATH nao ha dirname/mktemp
if ! command -v bwrap >/dev/null 2>&1; then
  echo "AUSENTE: bwrap (isolamento obrigatorio do laboratorio da VM, GL-09/L-50 global) - o envoltorio nao roda o comando sem isolar; pulado (77)" >&2
  exit 77
fi
if ! bwrap --unshare-all --ro-bind / / true >/dev/null 2>&1; then
  echo "AUSENTE: bwrap utilizavel (isolamento obrigatorio do laboratorio da VM, GL-09/L-50 global): presente, mas sem namespace de usuario (container sem privilegio?) - pulado (77)" >&2
  exit 77
fi
self="${BASH_SOURCE[0]}"
aqui="$(cd -- "${self%/*}" && pwd -P)"
raiz="$(cd -- "$aqui/../../.." && pwd -P)"

args=(--unshare-all --die-with-parent --new-session --ro-bind /usr /usr --ro-bind /etc /etc)
for d in bin sbin lib lib32 lib64; do
  if [ -L "/$d" ]; then
    args+=(--symlink "$(readlink "/$d")" "/$d")
  elif [ -d "/$d" ]; then
    args+=(--ro-bind "/$d" "/$d")
  fi
done
vt="$(mktemp -d "${TMPDIR:-/var/tmp}/glintfx-armadilha-vt.XXXXXX")" || exit 1
trap 'rm -rf -- "$vt"' EXIT
args+=(--proc /proc --dev /dev --tmpfs /tmp --bind "$vt" /var/tmp --tmpfs /run --tmpfs /home)
args+=(--ro-bind "$raiz" "$raiz")
# E2c (TMPDIR-NA-ARVORE): um TMPDIR que mora DENTRO da raiz (o de GL-09 do projeto, .trabalho/tmp)
# fica visivel por baixo da raiz so' leitura: a sentinela de um teste la' dentro apareceria dentro
# da caixa. Cobre-se o TMPDIR com um tmpfs vazio. A ordem importa: o --bind de /var/tmp vem antes
# (ele mesmo nasce dentro do TMPDIR), e o tmpfs vem depois da raiz. Fora da raiz, nada muda.
tmp_fisico="$(cd -- "${TMPDIR:-/var/tmp}" 2>/dev/null && pwd -P)" || tmp_fisico=""
if [ -n "$tmp_fisico" ] && [ "$tmp_fisico" != "$raiz" ] && [ "${tmp_fisico#"$raiz"/}" != "$tmp_fisico" ]; then
  args+=(--tmpfs "$tmp_fisico")
  echo "run_com_armadilha.sh: TMPDIR dentro da raiz, coberto por tmpfs na caixa: $tmp_fisico" >&2
fi
# E2c, rodada 2 (CTO 26/11 20:30): a .trabalho/ da raiz, a area de trabalho da GL-09 do projeto, e'
# coberta por tmpfs vazio na caixa, mas SO' quando e' filha direta da raiz, nao e' um atalho e o git a
# confirma como ignorada. O find da auto-prova (dentro_da_sandbox.sh) continua sem poda: so' deixa de
# ver o que a caixa nao alcanca. Sem a condicao, nada se cobre.
trab="$raiz/.trabalho"
if [ -d "$trab" ] && [ ! -L "$trab" ] && git -C "$raiz" check-ignore -q -- .trabalho 2>/dev/null; then
  args+=(--tmpfs "$trab")
  echo "run_com_armadilha.sh: .trabalho/ da raiz (GL-09 do projeto, ignorada pelo git) coberta por tmpfs na caixa" >&2
fi
args+=(--chdir "$raiz")
args+=(--setenv TMPDIR /var/tmp --setenv HOME /tmp --unsetenv XDG_RUNTIME_DIR --unsetenv DBUS_SESSION_BUS_ADDRESS)
# SANDBOX-SYMLINK-CONSUMER: um argumento que existe e cujo caminho fisico cai DENTRO da raiz vai como
# caminho fisico. A raiz e' montada so' no caminho fisico: um comando dado por atalho (o consumidor
# que roda a suite por um link simbolico) nao existiria dentro da caixa e sairia 127. Fora da raiz, nada muda.
comando=()
for a in "$@"; do
  if [ -e "$a" ]; then
    fisico="$(readlink -f -- "$a")" || fisico=""
    case "$fisico" in "$raiz" | "$raiz"/*) a="$fisico" ;; esac
  fi
  comando+=("$a")
done
bwrap "${args[@]}" bash "$aqui/dentro_da_sandbox.sh" "$raiz" "${comando[@]}"
exit $?
