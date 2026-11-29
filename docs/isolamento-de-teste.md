# Isolamento de teste: alcance, incidentes e ferramental

**Para que serve.** Explica o que sustenta a seção "Isolamento obrigatório de teste" do [`CLAUDE.md`](../CLAUDE.md): o que a ordem do líder cobre, os incidentes que a motivaram, o ferramental desta máquina e a história da etiqueta SELinux nas montagens de contêiner. As regras de execução, numeradas de 1 a 7, ficam no `CLAUDE.md`, e a lei inteira é a [GL-09 do `GODS_LAWS.md`](../GODS_LAWS.md#gl-09).

**Quem lê.** Agentes e mantenedores deste projeto, antes de escrever ou rodar teste que abre janela, injeta entrada ou captura tela, e antes de montar pasta do hospedeiro num contêiner.

## O que a ordem cobre

A ordem do líder de 21/08/2026 vale para toda a área que este projeto ocupa: janela, fullscreen, foco, iconify, captura de input, cursor, hotkey global, screenshot e GL na tela. Desde a emenda de 26/11/2026 na GL-09, o teste que não abre janela roda no computador, pela fila `pesado` e com teto; janela, entrada, tela e compositor continuam sempre em contêiner.

## Por que a regra existe

Já houve incidente nesta máquina: uma sonda abriu janela na sessão viva do líder por minutos, e um teste de input travou o touchpad dele a ponto de exigir reboot. O caminho do segundo incidente é o do `/dev/uinput`, que injeta no kernel e não numa sessão; por isso a regra 3 do `CLAUDE.md` proíbe montá-lo, com contêiner ou sem.

## Ferramental desta máquina

As linhas vêm da verificação de 21/08/2026, menos a do `/dev/udmabuf`, que entrou em 11/11/2026 com a decisão do líder de 07/11/2026. As versões não se leem daqui: cada linha diz o comando que mede o estado de hoje, e o registro com a versão e a data de medição de cada ferramenta é o [`docs/ferramentas-de-apoio-aos-testes.md`](ferramentas-de-apoio-aos-testes.md).

| Ferramenta | Estado registrado, e como medir hoje |
|---|---|
| Docker | daemon ativo, usuário no grupo `docker` (**sem `sudo`**); meça com `docker --version`, `docker info` e `id -nG` |
| distrobox | presente; `distrobox --version` |
| bubblewrap (`bwrap`) | presente; `bwrap --version` |
| podman | ausente; `command -v podman` |
| `kwin_wayland` | presente; **é o compositor de teste** (o mesmo da sessão do líder), tem `--virtual` (framebuffer headless) e `--socket <nome>`; `kwin_wayland --version` |
| `weston`, `sway`, `labwc` | ausentes; `command -v weston sway labwc` |
| Xvfb, `xvfb-run`, injetor de input X11 | presentes no host, mas **PROIBIDOS aqui**: são X11, e o projeto é Wayland puro |
| injetor via `/dev/uinput` | presente e com acesso de escrita para o usuário, e por isso **PROIBIDO**: uinput injeta no kernel, ou seja **na sessão real do líder**, container ou não; `ls -l /dev/uinput` |
| `/dev/dri` | nós de placa e de render presentes; quais são hoje, `ls /dev/dri` |
| `/dev/udmabuf` | presente (**meça, não leia daqui:** `ls -l /dev/udmabuf` e `uname -r`); é o **único** dispositivo que entra no container do compositor, e só na grafia da regra 4 do `CLAUDE.md` |

## O `/dev/udmabuf`

Desde a decisão do líder de 07/11/2026, o `/dev/udmabuf` é o único dispositivo que o contêiner do compositor recebe por padrão, na grafia da regra 4 do `CLAUDE.md`. O porquê, a grafia, o portão que confere a montagem (`tests/container/check_isolation.sh`, variante `ci_udmabuf`) e o risco aceito estão no [ADR do `/dev/udmabuf` no contêiner de teste](adr-udmabuf-no-conteiner-de-teste.md).

## Etiqueta SELinux nas montagens de contêiner

A regra fica no `CLAUDE.md`, seção "Restrições desta máquina que mordem este projeto": sufixo minúsculo sempre (`:z`, e `:ro,z` quando só leitura), etiqueta privada `:Z` proibida em pasta do projeto ou em qualquer pasta que outra sessão ou o líder também usem, e nunca `semodule` nem `audit2allow` para contornar. Aqui fica o porquê.

- **Por que o sufixo é obrigatório.** Sem ele, o processo do contêiner (`container_t`) toma AVC `denied` do SELinux, que aparece em `ausearch` ou em `journalctl -g denied`. O sintoma engana: o `docker run` sai com o código de erro de permissão do processo de dentro, e não com um erro do Docker. Isso foi medido e corrigido em 06/09/2026 em `tools/msvc-container/armadilhas/compare.sh` e `tools/msvc-container/README.md`; o `tools/preci.sh` já fazia certo, com `:ro,z`.
- **Por que o sufixo é o minúsculo.** A etiqueta privada (`:Z`) reetiqueta a pasta só para aquele contêiner e tira o acesso de quem mais a usa. Num incidente, ela tirou o acesso da sessão do líder à pasta e gerou cerca de 10 mil alertas de segurança por minuto na sessão dele. O `CLAUDE.md` datava o incidente de 06/09/2026; a memória de agente "Container rouba etiqueta de segurança" e o comentário de `tests/tools/check_host_alerts.py` o datam de 07/09/2026. O conserto de 06/09/2026 tinha posto a etiqueta privada nas montagens de `tools/msvc-container/` (commit `84f183b0`).
- **A decisão.** Em 20/11/2026, por `AskUserQuestion`, o líder decidiu, verbatim: *"Minúscula sempre (Recomendado)"*.
- **Nunca `semodule` nem `audit2allow`** para contornar o AVC: L-58 global (antes L-60), item 3, de `~/.claude/GODS_LAWS.md`.
- **Divergência conhecida, para o líder.** O mesmo item 3 da L-58 global ainda sugere montar com `:Z` (e `:ro,Z`). Neste projeto vale a decisão de 20/11/2026, que proíbe `:Z` em pasta compartilhada.
