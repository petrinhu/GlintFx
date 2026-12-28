# Veredito: revisão do PR 423, leitor em itens do texto do mapa de teclado (KEYMAP-LEX-TOKENS)

Veredito: APROVADO

Commit revisado: 099c05ce48d7ca3858baffc6395a5b63866c8bd2

Rodada 1 (GL-12), 28/12/2026.

## O que foi conferido executando

- Os cinco defeitos: o teste deste commit, compilado contra o leitor de `e8d0796c` (antes do conserto), reprova 6 casos de 31 (os cinco defeitos, mais a barra invertida no fim do texto); contra o leitor deste commit, 31 casos e 0 falhas, com ASan e UBSan (g++, só este teste).
- Término: um mutante que deixa de consumir o byte desconhecido reprova `every_byte_value_lets_the_stream_stop` e mais 4 casos. 300 mil textos aleatórios de até 39 bytes, em buffer do tamanho exato e sob ASan/UBSan, todos param.
- Texto real: os 249 arquivos de `symbols`, `keycodes`, `types` e `compat` de `/usr/share/X11/xkb` desta máquina passam sem nenhum erro.
- Byte zero: o `wayland.xml` do sistema diz que o `xkb_v1` é um texto terminado em zero. O comportamento documentado do `libxkbcommon` (lido pela web, nada copiado) tira um zero final, descarta zero dentro de comentário, aceita zero dentro de texto entre aspas (e corta o valor ali) e recusa zero onde começaria um item. A regra daqui é compatível.
- Nome de tecla: ASCII visível menos `>`, igual ao comportamento lido; o texto entre aspas sai sem decodificar, como o cabeçalho diz.

## O que o servidor ainda não provou

A rodada de `099c05ce` (52393889301) estava na fila quando isto foi escrito: nenhum trabalho que compila ou roda o teste tinha terminado. Pela configuração, essa rodada é de camada 1 (modo `completo-fatia`): Fedora compartilhado e estático, Clang compartilhado e estático, CachyOS, sanitizer e Debug; no Windows só compila o modo compartilhado, sem rodar; Windows rodando (compartilhado e estático), Arch e Ubuntu são da camada 2, que fica de fora. Verde nessa rodada não é prova do teste em todo sistema (GL-04).

## Observações que não reprovam

- Zero dentro de comentário ou de texto entre aspas não tem caso de teste; quem fizer o `KEYMAP-PARSE-CORE` precisa decidir o que fazer com o zero dentro de um texto.
- A linha `KEYMAP-LEX-TOKENS` do `TODO.md` diz "Concluído" antes do CI; só vale depois do check verde e da mescla. A linha antiga `KEYMAP-LEX` segue pendente sem apontar para a nova.
- D-WP1-0636: a ordem "Terminar agora (Recomendado)" confere com o transcript (28/12, 13:57), e a "Guardar (Recomendado)" de 24/12 também (07:30; o registro diz ~07:25).

---

# Verdict: review of PR 423, keyboard map tokenizer (KEYMAP-LEX-TOKENS)

APPROVED on the commit named above. Round 1 (GL-12), 28/12/2026.

Checked by running it: the test of this commit fails 6 of 31 cases against the reader of `e8d0796c` and passes 31 of 31 against this one, under ASan and UBSan; a mutant that stops consuming unknown bytes is caught; 300 thousand random inputs all stop; the 249 XKB files of this machine lex with no error. The NUL, key name and undecoded string rules are compatible with the documented behaviour of `libxkbcommon` (read on the web, nothing copied) and with `wayland.xml`.

Not yet proven by the server: run 52393889301 was still queued. By configuration it is a first layer run: Windows only compiles the shared mode, and the Windows test runs, Arch and Ubuntu are left to the second layer. A green result there does not prove the test on every system.

Non blocking: no test for a NUL inside a comment or string; the `TODO.md` row says concluded before CI; the older `KEYMAP-LEX` row does not point to the new one.
