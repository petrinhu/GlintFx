#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# armadilha_selftest.sh - prova que o envoltorio de VM (D-A27, CI-SPLIT-PER-OS, GL-09/L-50 global) MORDE:
#  - virsh, virt-install, qemu-system-* , ssh e scp (bin/) registram e saem 97;
#  - run_com_armadilha.sh roda o comando DENTRO de um bwrap (--unshare-all, /var/tmp, /run e
#    /home privados, repositorio so' leitura), PROVA o isolamento antes do comando, reprova se o
#    log da armadilha nao estiver vazio mesmo com rc 0, e sai 77 sem bwrap;
#  - o qemu-img NAO e' armadilha (nenhuma checagem de argv fecha `qemu-img commit` contra um
#    disco de verdade: C-1 do CTO); e' o ISOLAMENTO que o protege - o disco da VM nao existe la dentro.
# Toda ferramenta chamada aqui e' inofensiva mesmo se o envoltorio estivesse quebrado
# (test:///default, dominio falso, discos de 1 MiB criados por este proprio teste).
#
# Dois grupos (GL-04: o que roda em todo sistema roda igual; o que depende de bwrap pula DECLARADO):
#  GRUPO 1 (nao chama o envoltorio com PATH normal, roda em todo Linux): bins registram e saem 97,
#    gates estaticos do envoltorio, "sem bwrap sai 77", GLINTFX_ARMADILHA_SIMULAR_SEM_BWRAP so' aqui.
#  GRUPO 2 (exige bwrap utilizavel): isolamento, sentinela, reflink, symlink, lab visivel, disco,
#    toca virsh, PATH, rc que atravessa.
#  Saida: 1 se qualquer controle falhar (grupo 1 sempre; grupo 2 quando ha bwrap utilizavel) ou se o grupo 1
#  vier vazio; 0 nos demais casos. Sem bwrap utilizavel o grupo 2 e' PULADO e NOMEADO na saida e o selftest
#  sai 0 com o grupo 1 verde. NUNCA 77 neste script: o ctest (armadilha_selftest, SKIP_RETURN_CODE 77 em
#  tests/CMakeLists.txt) leria "Skipped" e esconderia o grupo 1 que passou. O 77 do envoltorio
#  run_com_armadilha.sh (sem bwrap) e' outro caminho e nao sai por aqui.
#  GLINTFX_ARMADILHA_SIMULAR_SEM_BWRAP=1 faz ESTE script tratar o bwrap como inutilizavel (so' para o
#  vermelho/verde da prova; nunca lida pelo run_com_armadilha.sh nem pelo dentro_da_sandbox.sh).
#
# Usage: armadilha_selftest.sh --selftest

set -u
DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
WRAP="$DIR/run_com_armadilha.sh"

if [ "${1:-}" != "--selftest" ]; then
  echo "Uso: $0 --selftest" >&2
  exit 2
fi

falhas=0
falha() { echo "armadilha_selftest: FALHOU - $1" >&2; falhas=$((falhas + 1)); }
work="$(mktemp -d "${TMPDIR:-/var/tmp}/glintfx-armadilha-selftest.XXXXXX")" || exit 1
trap 'rm -rf -- "$work"' EXIT

tem_bwrap() {
  [ -z "${GLINTFX_ARMADILHA_SIMULAR_SEM_BWRAP:-}" ] || return 1
  command -v bwrap >/dev/null 2>&1 && bwrap --unshare-all --ro-bind / / true >/dev/null 2>&1
}

# ---- GRUPO 1: sem bwrap ------------------------------------------------------

g1_ferramentas_saem_97() {
  local ferramenta rc
  for ferramenta in virsh virt-install qemu-system-x86_64 qemu-system-aarch64 ssh scp; do
    : >"$work/log"
    GLINTFX_ARMADILHA_LOG="$work/log" "$DIR/bin/$ferramenta" -c test:///default duble >/dev/null 2>&1
    rc=$?
    [ "$rc" -eq 97 ] || falha "$ferramenta saiu $rc (esperado 97)"
    grep -q "^$ferramenta " "$work/log" || falha "$ferramenta nao registrou no log"
  done
}

g1_qemu_img_nao_e_armadilha() {
  [ ! -e "$DIR/bin/qemu-img" ] || falha "bin/qemu-img existe: a armadilha de qemu-img foi rejeitada (C-1), quem protege e' o isolamento"
}

g1_gates_estaticos_do_envoltorio() {
  grep -q '^bwrap "${args\[@\]}"' "$WRAP" || falha 'run_com_armadilha.sh nao executa bwrap - o comando rodaria sem isolamento'
  grep -q -- '--new-session' "$WRAP" || falha 'run_com_armadilha.sh nao usa --new-session (TIOCSTI: injecao de tecla na sessao do lider, L-50 global)'
  grep -q -- '--bind "$vt" /var/tmp' "$WRAP" || falha 'run_com_armadilha.sh nao liga um /var/tmp privado (--bind "$vt" /var/tmp)'
}

g2_tmpdir_dentro_da_raiz_coberto() {
  # E2c (TMPDIR-NA-ARVORE): um TMPDIR que mora DENTRO da raiz do repositorio e' coberto por tmpfs na
  # caixa, e a sentinela plantada la' nao aparece. Quem nao esta no TMPDIR segue visivel e so' leitura,
  # e o /var/tmp de dentro continua vazio e gravavel.
  local raizin tmpin saida rc
  raizin="$work/raizin"
  tmpin="$raizin/.trabalho/tmp"
  mkdir -p "$raizin/tests/tools/armadilha" "$tmpin/sentinela.d"
  cp -r "$DIR/." "$raizin/tests/tools/armadilha/"
  printf 'x' >"$tmpin/sentinela.d/arquivo"
  printf 'visivel' >"$raizin/visivel.txt"
  saida="$(TMPDIR="$tmpin" "$raizin/tests/tools/armadilha/run_com_armadilha.sh" bash -c "ls '$tmpin/sentinela.d' >/dev/null 2>&1; echo rc-ls=\$?; cat '$raizin/visivel.txt'; echo; (: >/var/tmp/gravavel) && echo gravavel-ok; (: >'$raizin/escrita') 2>/dev/null && echo raiz-gravavel-ERRO; echo fim-do-comando" 2>&1)"; rc=$?
  printf '%s' "$saida" | grep -q "TMPDIR dentro da raiz, coberto por tmpfs na caixa" \
    || falha "TMPDIR dentro da raiz sem o aviso de cobertura: $saida"
  printf '%s' "$saida" | grep -q "rc-ls=0" && falha "a sentinela do TMPDIR dentro da raiz esta VISIVEL dentro da caixa: $saida"
  printf '%s' "$saida" | grep -q "rc-ls=" || falha "o comando de dentro nao rodou: $saida"
  printf '%s' "$saida" | grep -q "visivel" || falha "arquivo fora do TMPDIR deixou de ser visivel (cobriu demais): $saida"
  printf '%s' "$saida" | grep -q "gravavel-ok" || falha "o /var/tmp de dentro nao e gravavel: $saida"
  printf '%s' "$saida" | grep -q "raiz-gravavel-ERRO" && falha "a raiz ficou gravavel dentro da caixa: $saida"
  printf '%s' "$saida" | grep -q "fim-do-comando" || falha "o comando de dentro nao chegou ao fim: $saida"
}

# E2c (rodada 2, CTO 26/11 20:30): a .trabalho/ da raiz, ignorada pelo git, e' coberta por tmpfs na
# caixa. Sem a condicao (ignorada e filha direta da raiz), nada se cobre, e o laboratorio aparece.
g2_trabalho_raiz() {  # $1 = raiz de mentira; $2 = linha do .gitignore ("" = sem .gitignore)
  mkdir -p "$1/tests/tools/armadilha"
  cp -r "$DIR/." "$1/tests/tools/armadilha/"
  git -C "$1" init -q
  [ -n "$2" ] && printf '%s\n' "$2" >"$1/.gitignore"
  return 0
}

g2_trabalho_coberta() {
  local raiz="$work/trab-coberta" saida rc
  g2_trabalho_raiz "$raiz" "/.trabalho/"
  mkdir -p "$raiz/.trabalho/x/glintfx-win-lab"
  printf 'x' >"$raiz/.trabalho/sentinela"
  saida="$("$raiz/tests/tools/armadilha/run_com_armadilha.sh" bash -c "ls '$raiz/.trabalho/sentinela' >/dev/null 2>&1; echo rc-ls=\$?; echo fim-do-comando" 2>&1)"; rc=$?
  [ "$rc" -eq 0 ] || falha ".trabalho coberta: o envoltorio devia sair 0 (saiu $rc): $saida"
  printf '%s' "$saida" | grep -q "rc-ls=0" && falha ".trabalho coberta: a sentinela esta VISIVEL dentro da caixa: $saida"
  printf '%s' "$saida" | grep -q "fim-do-comando" || falha ".trabalho coberta: o comando de dentro nao chegou ao fim: $saida"
  printf '%s' "$saida" | grep -q "coberta por tmpfs na caixa" || falha ".trabalho coberta: aviso de cobertura ausente: $saida"
}

g2_trabalho_nao_ignorada_reprova() {
  local raiz="$work/trab-nao-ignorada" saida rc
  g2_trabalho_raiz "$raiz" ""
  mkdir -p "$raiz/.trabalho/x/glintfx-win-lab"
  saida="$("$raiz/tests/tools/armadilha/run_com_armadilha.sh" /usr/bin/true 2>&1)"; rc=$?
  [ "$rc" -eq 1 ] || falha ".trabalho nao ignorada devia REPROVAR a caixa (rc=1), obteve $rc: $saida"
  printf '%s' "$saida" | grep -q "glintfx-win-lab VISIVEL" || falha ".trabalho nao ignorada: a reprovacao nao nomeia o laboratorio: $saida"
}

g2_trabalho_fora_da_raiz_reprova() {
  local raiz="$work/trab-fora-raiz" saida rc
  g2_trabalho_raiz "$raiz" "/.trabalho/"
  mkdir -p "$raiz/src/.trabalho/glintfx-win-lab"
  saida="$("$raiz/tests/tools/armadilha/run_com_armadilha.sh" /usr/bin/true 2>&1)"; rc=$?
  [ "$rc" -eq 1 ] || falha ".trabalho em src/ (fora da raiz) devia REPROVAR a caixa (rc=1), obteve $rc: $saida"
  printf '%s' "$saida" | grep -q "glintfx-win-lab VISIVEL" || falha ".trabalho fora da raiz: a reprovacao nao nomeia o laboratorio: $saida"
}

g2_trabalho_prefixo_reprova() {
  local raiz="$work/trab-prefixo" saida rc
  g2_trabalho_raiz "$raiz" "/.trabalho-x/"
  mkdir -p "$raiz/.trabalho-x/x/glintfx-win-lab"
  saida="$("$raiz/tests/tools/armadilha/run_com_armadilha.sh" /usr/bin/true 2>&1)"; rc=$?
  [ "$rc" -eq 1 ] || falha ".trabalho-x (prefixo) devia REPROVAR a caixa (rc=1), obteve $rc: $saida"
  printf '%s' "$saida" | grep -q "glintfx-win-lab VISIVEL" || falha ".trabalho-x: a reprovacao nao nomeia o laboratorio: $saida"
}

# E2c (rodada 3, revisao): a .trabalho/ que e' um LINK simbolico nao e' coberta por tmpfs. O tmpfs
# cairia no alvo do link, fora da raiz. A condicao "nao e' atalho" (! -L) e' o que impede isso, e
# este caso a prova: o envoltorio NAO cobre, nao imprime o aviso de cobertura, e o selftest o declara.
g2_trabalho_link_simbolico_nao_coberta() {
  local raiz="$work/trab-link" alvo saida rc
  g2_trabalho_raiz "$raiz" "/.trabalho"
  alvo="$work/trab-link-alvo"
  mkdir -p "$alvo/x/glintfx-win-lab"
  ln -s "$alvo" "$raiz/.trabalho"
  saida="$("$raiz/tests/tools/armadilha/run_com_armadilha.sh" /usr/bin/true 2>&1)"; rc=$?
  printf '%s' "$saida" | grep -q "coberta por tmpfs na caixa" \
    && falha ".trabalho que e' link simbolico foi coberta por tmpfs (a condicao ! -L nao vale): $saida"
  printf '%s' "$saida" | grep -q "run_com_armadilha.sh: .trabalho/" && falha "link simbolico: aviso de cobertura sem ser cobertura: $saida"
  echo "armadilha_selftest: link simbolico .trabalho/ NAO coberta por tmpfs (declarado: a condicao ! -L da E2c) (rc=$rc)"
}

g1_simulacao_so_neste_script() {
  # GLINTFX_ARMADILHA_SIMULAR_SEM_BWRAP so' pode ser lida por este selftest, e so' move para o lado seguro
  if grep -q "GLINTFX_ARMADILHA_SIMULAR_SEM_BWRAP" "$WRAP" "$DIR/dentro_da_sandbox.sh"; then
    falha "GLINTFX_ARMADILHA_SIMULAR_SEM_BWRAP aparece no envoltorio ou na auto-prova: nenhum gancho de teste pode afrouxar o isolamento"
  fi
}

g1_sem_bwrap_sai_77() {
  local saida rc
  saida="$(env PATH=/nonexistente /usr/bin/bash "$WRAP" /usr/bin/true 2>&1)"; rc=$?
  [ "$rc" -eq 77 ] || falha "sem bwrap o envoltorio deveria sair 77, obteve $rc: $saida"
  printf '%s' "$saida" | grep -q "AUSENTE: bwrap (isolamento obrigatorio do laboratorio da VM, GL-09/L-50 global)" || falha "sem bwrap a mensagem nao e a esperada: $saida"
}

g1_auto_prova_recusa_raiz_gravavel() {
  # a auto-prova FORA da sandbox, com uma raiz GRAVAVEL: tem de recusar (rc 1), nomear GRAVAVEL, NAO rodar o
  # comando (o marcador nao pode existir) e NAO varrer o hospedeiro: um `find` ARMADILHA na frente do PATH
  # registra a chamada e sai 1, e o log dele tem de ficar VAZIO (as checagens baratas vem antes e saem 1).
  local saida rc
  mkdir -p "$work/raizw" "$work/trapfind"
  printf '#!/bin/sh\necho "find $*" >> "%s/find.log"\nexit 1\n' "$work" >"$work/trapfind/find"
  chmod +x "$work/trapfind/find"
  : >"$work/find.log"
  saida="$(PATH="$work/trapfind:$PATH" bash "$DIR/dentro_da_sandbox.sh" "$work/raizw" touch "$work/raizw/MARCADOR" 2>&1)"; rc=$?
  [ "$rc" -eq 1 ] || falha "a auto-prova com raiz gravavel deveria sair 1, obteve $rc: $saida"
  printf '%s' "$saida" | grep -q "GRAVAVEL" || falha "a auto-prova nao nomeou a raiz GRAVAVEL: $saida"
  [ ! -e "$work/raizw/MARCADOR" ] || falha "a auto-prova rodou o comando apesar de recusar (MARCADOR criado)"
  [ ! -s "$work/find.log" ] || falha "find chamado pela auto-prova FORA da sandbox (varreu o hospedeiro): $(cat "$work/find.log")"
}

g1_duble_e_envoltorio_com_o_mesmo_contrato() {
  # C-1 (CTO): o duble do blob e o envoltorio real (dentro_da_sandbox.sh) carregam a mesma mensagem e a
  # mesma forma de execucao do comando; divergencia de contrato nao passa calada
  local duble="$DIR/../fixtures/armadilha_sem_bwrap/run_com_armadilha.sh" alvo
  for alvo in "$duble" "$DIR/dentro_da_sandbox.sh"; do
    grep -q 'ARMADILHA DISPAROU - o comando tocou ferramenta de VM/rede' "$alvo" || falha "$alvo nao tem a mensagem 'ARMADILHA DISPAROU - o comando tocou ferramenta de VM/rede'"
    grep -q 'GLINTFX_ARMADILHA_LOG="$log" "$@"' "$alvo" || falha "$alvo nao executa o comando na forma GLINTFX_ARMADILHA_LOG=\"\$log\" \"\$@\""
  done
}

# SELFTEST-PULO-ENGOLE-VERDE: sem bwrap, o grupo 2 pula DECLARADO (nomes na saida), o grupo 1 segue verde e
# o selftest sai 0. O ramo so' e' exercido com GLINTFX_ARMADILHA_SIMULAR_SEM_BWRAP=1 num subprocesso; a guarda
# GLINTFX_ARMADILHA_SELFTEST_ANINHADO impede que o subprocesso rode este controle de novo (recursao).
g1_pulo_sem_bwrap_declarado() {
  local saida rc f
  [ -z "${GLINTFX_ARMADILHA_SELFTEST_ANINHADO:-}" ] || return 0
  saida="$(env GLINTFX_ARMADILHA_SELFTEST_ANINHADO=1 GLINTFX_ARMADILHA_SIMULAR_SEM_BWRAP=1 bash "$DIR/armadilha_selftest.sh" --selftest 2>&1)"; rc=$?
  [ "$rc" -eq 0 ] || falha "sem bwrap o selftest deveria sair 0 (grupo 2 pulado, nunca 77), obteve $rc: $saida"
  printf '%s' "$saida" | grep -q "grupo 2: PULADO" || falha "sem bwrap a linha 'grupo 2: PULADO' sumiu: $saida"
  printf '%s' "$saida" | grep -q "OK - grupo 1 passou" || falha "sem bwrap a linha 'OK - grupo 1 passou' sumiu: $saida"
  printf '%s' "$saida" | grep -qE "grupo 1: [1-9][0-9]* controles OK" || falha "o subprocesso sem bwrap nao rodou nenhum controle do grupo 1: $saida"
  for f in "${GRUPO2[@]}"; do
    printf '%s' "$saida" | grep -q " $f" || falha "controle do grupo 2 pulado sem nome na saida: $f"
  done
}

# ---- GRUPO 2: exige bwrap ----------------------------------------------------

g2_toca_virsh_reprova() {
  local saida rc
  saida="$("$WRAP" bash -c 'virsh -c test:///default domstate duble-dom >/dev/null 2>&1; exit 0' 2>&1)"; rc=$?
  [ "$rc" -eq 1 ] || falha "comando que toca virsh e sai 0 deveria REPROVAR (rc=1), obteve $rc: $saida"
  printf '%s' "$saida" | grep -q "ARMADILHA" || falha "a reprovacao nao diz ARMADILHA: $saida"
  printf '%s' "$saida" | grep -q "virsh" || falha "a reprovacao nao nomeia virsh: $saida"
}

g2_rc_atravessa() {
  local rc
  "$WRAP" bash -c 'exit 0' >/dev/null 2>&1 || falha "comando limpo deveria passar"
  "$WRAP" bash -c 'exit 77' >/dev/null 2>&1; rc=$?
  [ "$rc" -eq 77 ] || falha "rc 77 do comando (pulo) deveria atravessar, obteve $rc"
  "$WRAP" bash -c 'exit 3' >/dev/null 2>&1; rc=$?
  [ "$rc" -eq 3 ] || falha "rc 3 do comando deveria atravessar, obteve $rc"
}

g2_sentinela_do_hospedeiro_invisivel() {
  local saida
  mkdir -p "$work/sentinela.d"
  printf 'x' >"$work/sentinela.d/arquivo"
  saida="$("$WRAP" bash -c "ls '$work/sentinela.d' 2>&1; echo rc-ls=\$?" 2>&1)"
  printf '%s' "$saida" | grep -q "rc-ls=0" && falha "o caminho do hospedeiro $work/sentinela.d esta VISIVEL dentro do envoltorio: $saida"
  printf '%s' "$saida" | grep -qiE "rc-ls=[1-9]" || falha "nao consegui ler o resultado do ls de ausencia: $saida"
}

g2_lab_visivel_na_raiz_reprova() {
  # C-a (M1c do CTO): glintfx-win-lab em QUALQUER lugar visivel dentro da sandbox reprova a auto-prova
  local saida rc
  # a ~12 niveis de profundidade: a auto-prova nao pode ter limite de profundidade (I-1 do CTO)
  mkdir -p "$work/raizlab/tests/tools/armadilha" "$work/raizlab/a/b/c/d/e/f/g/h/i/j/k/l/glintfx-win-lab"
  cp -r "$DIR/." "$work/raizlab/tests/tools/armadilha/"
  saida="$("$work/raizlab/tests/tools/armadilha/run_com_armadilha.sh" /usr/bin/true 2>&1)"; rc=$?
  [ "$rc" -eq 1 ] || falha "glintfx-win-lab visivel dentro da raiz deveria REPROVAR a auto-prova (rc=1), obteve $rc: $saida"
  printf '%s' "$saida" | grep -q "glintfx-win-lab" || falha "a reprovacao nao nomeia glintfx-win-lab: $saida"
}

g2_raiz_por_symlink_resolve_fisico() {
  local saida
  mkdir -p "$work/real/tests/tools"
  cp -r "$DIR" "$work/real/tests/tools/armadilha"
  ln -s "$work/real" "$work/lnk"
  saida="$("$work/lnk/tests/tools/armadilha/run_com_armadilha.sh" bash -c 'echo "AQUI=$PWD"' 2>&1)"
  local fisico_work
  fisico_work="$(cd -- "$work" && pwd -P)"
  printf '%s' "$saida" | grep -q "AQUI=$fisico_work/real\$" || falha "raiz por symlink deveria resolver para o caminho fisico $fisico_work/real: $saida"
}

g2_comando_por_atalho_resolve() {
  # SANDBOX-SYMLINK-CONSUMER: um comando dado por CAMINHO COM ATALHO (a raiz do consumidor e' um link
  # simbolico para o repositorio) tem de existir dentro da caixa. A raiz e' montada no caminho fisico;
  # sem a resolucao do argumento, o script some e o comando sai 127 (os seis win_vm_lab_* vermelhos).
  local raiz="$work/alvo-atalho" saida rc
  mkdir -p "$raiz/tests/tools" "$raiz/tools"
  cp -r "$DIR" "$raiz/tests/tools/armadilha"
  printf '#!/usr/bin/env bash\necho alvo-ok\n' >"$raiz/tools/alvo.sh"
  chmod +x "$raiz/tools/alvo.sh"
  ln -s "$raiz" "$work/alvo-lnk"
  saida="$("$work/alvo-lnk/tests/tools/armadilha/run_com_armadilha.sh" "$work/alvo-lnk/tools/alvo.sh" 2>&1)"; rc=$?
  [ "$rc" -eq 0 ] || falha "comando dado por caminho com atalho deveria rodar dentro da caixa (rc=0), obteve $rc: $saida"
  printf '%s' "$saida" | grep -q "alvo-ok" || falha "comando dado por caminho com atalho nao chegou dentro da caixa: $saida"
}

g2_reflink_dentro() {
  # o /var/tmp de dentro e' privado MAS no FS do hospedeiro: o consolidar.sh faz `cp --reflink=always`;
  # tmpfs o quebraria (medido no preci de 29/09). So' vale onde o hospedeiro suporta reflink.
  local saida
  : >"$work/r-a"
  if cp --reflink=always "$work/r-a" "$work/r-b" 2>/dev/null; then
    saida="$("$WRAP" bash -c 'cd /var/tmp && : > a && cp --reflink=always a b && echo reflink-ok' 2>&1)"
    printf '%s' "$saida" | grep -q "reflink-ok" || falha "dentro do envoltorio o /var/tmp nao suporta cp --reflink=always (o hospedeiro suporta): $saida"
  fi
}

g2_raiz_sob_var_tmp() {
  # o --blob e os fake roots vivem sob /var/tmp: o bind da raiz cria o ponto de montagem dentro do
  # /var/tmp privado; a auto-prova aceita SO' esse componente e o comando roda
  mkdir -p "$work/raizfake/tests/tools"
  cp -r "$DIR" "$work/raizfake/tests/tools/armadilha"
  "$work/raizfake/tests/tools/armadilha/run_com_armadilha.sh" /usr/bin/true >"$work/raizfake.out" 2>&1 \
    || falha "com a raiz sob /var/tmp o envoltorio deveria rodar (o ponto de montagem da raiz e' o unico conteudo permitido): $(cat "$work/raizfake.out")"
}

g2_disco_do_hospedeiro_imune() {
  # C-1 do CTO: o "disco da VM" e' um caminho .../glintfx-win-lab/ criado FORA do envoltorio;
  # `qemu-img commit` e `qemu-io write` pelo envoltorio dao "inexistente" e o disco fica igual.
  local base ov antes depois saida rc
  command -v qemu-img >/dev/null 2>&1 && command -v qemu-io >/dev/null 2>&1 || return 0
  mkdir -p "$work/glintfx-win-lab"
  base="$work/glintfx-win-lab/base.qcow2"
  ov="$work/glintfx-win-lab/ov.qcow2"
  qemu-img create -f qcow2 -- "$base" 1M >/dev/null 2>&1
  qemu-img create -f qcow2 -b "$base" -F qcow2 -- "$ov" >/dev/null 2>&1
  antes="$(md5sum <"$base")"
  saida="$("$WRAP" bash -c "qemu-img commit -- '$ov'" 2>&1)"; rc=$?
  [ "$rc" -ne 0 ] || falha "qemu-img commit sobre disco do hospedeiro deveria FALHAR dentro da sandbox, obteve rc=0"
  printf '%s' "$saida" | grep -qiE "inexistente|No such file|Could not open" || falha "qemu-img commit pelo envoltorio nao deu 'arquivo inexistente': $saida"
  saida="$("$WRAP" bash -c "qemu-io -c 'write 0 4k' '$base'" 2>&1)"; rc=$?
  [ "$rc" -ne 0 ] || printf '%s' "$saida" | grep -qiE "inexistente|No such file|Could not open|failed" || falha "qemu-io write pelo envoltorio nao deu 'arquivo inexistente': $saida"
  depois="$(md5sum <"$base")"
  [ "$antes" = "$depois" ] || falha "qemu-img commit / qemu-io write pelo envoltorio ALTEROU o disco base do hospedeiro (C-1)"
}

g2_armadilha_na_frente_do_path() {
  "$WRAP" bash -c 'case "$(command -v virsh)" in */armadilha/bin/virsh) exit 0 ;; *) echo "virsh resolvido em: $(command -v virsh)" >&2; exit 1 ;; esac' >/dev/null 2>&1 \
    || falha "virsh dentro do envoltorio nao resolve na armadilha"
}

GRUPO1=(g1_ferramentas_saem_97 g1_qemu_img_nao_e_armadilha g1_gates_estaticos_do_envoltorio g1_simulacao_so_neste_script g1_sem_bwrap_sai_77 g1_auto_prova_recusa_raiz_gravavel g1_duble_e_envoltorio_com_o_mesmo_contrato g1_pulo_sem_bwrap_declarado)
GRUPO2=(g2_toca_virsh_reprova g2_rc_atravessa g2_sentinela_do_hospedeiro_invisivel g2_lab_visivel_na_raiz_reprova g2_raiz_por_symlink_resolve_fisico g2_comando_por_atalho_resolve g2_reflink_dentro g2_raiz_sob_var_tmp g2_disco_do_hospedeiro_imune g2_armadilha_na_frente_do_path g2_tmpdir_dentro_da_raiz_coberto g2_trabalho_coberta g2_trabalho_nao_ignorada_reprova g2_trabalho_fora_da_raiz_reprova g2_trabalho_prefixo_reprova g2_trabalho_link_simbolico_nao_coberta)

roda_grupo() {  # roda_grupo <funcoes...>: imprime nada; devolve em $ok_grupo quantos controles passaram
  local f antes
  ok_grupo=0
  for f in "$@"; do
    antes="$falhas"
    "$f"
    [ "$falhas" -eq "$antes" ] && ok_grupo=$((ok_grupo + 1))
  done
}

roda_grupo "${GRUPO1[@]}"
echo "armadilha_selftest: grupo 1: ${ok_grupo} controles OK (de ${#GRUPO1[@]}; nao exigem bwrap)"
[ "$falhas" -eq 0 ] || exit 1
[ "$ok_grupo" -gt 0 ] || { echo "armadilha_selftest: FALHOU - varredura vazia: zero controles no grupo 1 (GODS_LAWS.md GL-40)" >&2; exit 1; }

# SELFTEST-PULO-ENGOLE-VERDE: o grupo 2 pulado e' declarado e nomeado, mas nao esconde o grupo 1 que passou.
if ! tem_bwrap; then
  echo "armadilha_selftest: grupo 2: PULADO: ${#GRUPO2[@]} controles que exigem bwrap (sem bwrap utilizavel neste host): ${GRUPO2[*]}"
  echo "armadilha_selftest: OK - grupo 1 passou (${ok_grupo} controles); grupo 2 pulado, nomeado acima"
  exit 0
fi
roda_grupo "${GRUPO2[@]}"
echo "armadilha_selftest: grupo 2: ${ok_grupo} controles OK (de ${#GRUPO2[@]}; com bwrap)"
[ "$falhas" -eq 0 ] || exit 1
echo "armadilha_selftest: OK - ferramentas registram e saem 97, envoltorio isola (bwrap), reprova log nao vazio, rc atravessa, disco do hospedeiro invisivel e imune a qemu-img commit, sem bwrap sai 77"
exit 0
