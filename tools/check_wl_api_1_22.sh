#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
# Checagem estrutural: o codigo nao pode chamar API de libwayland mais nova
# que 1.22 (Ubuntu 24.04), e o wl_display da janela so pode ser gravado
# DEPOIS do ultimo passo que pode falhar em window_adapter.cpp open().
# Uso: check_wl_api_1_22.sh <raiz-do-repo>
# Saida: 0 = limpo; 1 = violacao (linhas listadas).
root="$1"
bad=0

# 1. Simbolos "Since 1.23" (wl_proxy(3)). Comentario nao conta.
for sym in wl_proxy_get_display wl_proxy_get_interface; do
  hits=$(grep -rnE "\b${sym}\s*\(" "$root/src" "$root/include" 2>/dev/null \
         | grep -vE '^[^:]+:[0-9]+:\s*//' \
         | sed -E 's://.*$::' \
         | grep -E "\b${sym}\s*\(" || true)
  if [ -n "$hits" ]; then
    printf '%s\n' "$hits" | sed "s/^/USO ${sym} (since 1.23+): /"
    bad=1
  fi
done

# 2. Ordem em window_adapter.cpp: a gravacao do display precisa vir depois
#    de wait_first_configure() (o ultimo passo falhavel do open()).
f="$root/src/platform/wayland/window_adapter.cpp"
store=$(grep -nE 'm_wl_display = connection\.native_display\(\);' "$f" | head -1 | cut -d: -f1)
last=$(grep -nE 'wait_first_configure\(connection\); configured\.has_error\(\)' "$f" | head -1 | cut -d: -f1)
if [ -z "$store" ] || [ -z "$last" ]; then
  echo "ORDEM: nao achei a gravacao ou o passo final em $f"
  bad=1
elif [ "$store" -lt "$last" ]; then
  echo "ORDEM: m_wl_display gravado na linha $store, antes do passo falhavel (linha $last) de open()"
  bad=1
fi

exit $bad
