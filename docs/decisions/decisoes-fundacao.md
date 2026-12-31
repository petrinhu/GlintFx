# Decisões de fundação: o detalhe que o `CLAUDE.md` não carrega

**Para que serve.** O [`CLAUDE.md`](../../CLAUDE.md) resume as decisões de fundação que o líder tomou em 21/08/2026 em quatro proibições de ação; a tabela das decisões está abaixo. O registro de produto dessas decisões é o [`ESCOPO.md` §1](../manuals/ESCOPO.md#1--identidade-e-distribuição). Este arquivo guarda só o que nenhum dos dois diz, e aponta para o resto em vez de copiar.

**Quem lê.** Agentes e mantenedores deste projeto, antes de escrever código de plataforma, mexer na matriz de CI ou trazer qualquer coisa de fora.

**Quem vence.** Em divergência, valem o `GODS_LAWS.md` e o `ESCOPO.md`. Este arquivo não decide nada.

## Plataformas: Fedora é o alvo primário; CachyOS é alvo próprio

- **Já registrado no `ESCOPO.md`:** as cinco plataformas originais, o Fedora como alvo primário por ser o sistema do líder, o CachyOS como entrada própria da matriz, nunca coberta pelo job de Arch, e a ampliação de 24/09/2026 para as distros que o projeto astrometrica varre. Ver [`ESCOPO.md` §1, "Cinco plataformas, Fedora 44 primário, CachyOS próprio"](../manuals/ESCOPO.md#cinco-plataformas-fedora-44-primário-cachyos-próprio).
- **A imagem do CI fica fixa durante a onda** (decisão do líder de 20/11/2026): CMake, KWin e Clang novos só entram na troca de onda. A regra, o efeito e o custo estão na [GL-04 do `GODS_LAWS.md`](../../GODS_LAWS.md#gl-04). Conferido em 28/11/2026: o `ESCOPO.md` §1 não traz essa regra e ainda descreve a matriz em `latest`, pela decisão de 27/08/2026.
- **Os demais alvos são de portabilidade.** O primário é o Fedora; a exigência de comportamento igual em todo sistema, provado em cada um, também está na GL-04.

## Linux é Wayland puro, sem X11

- **Já registrado no `ESCOPO.md`:** a ordem de 21/08/2026 (sem backend X11, sem fallback por XWayland, sem Xlib, XCB, XTest ou framebuffer X11, nem em produção nem em teste) e o usuário em sessão X11 fora do público alvo, por desenho. Ver [`ESCOPO.md` §1, "Wayland puro, sem X11"](../manuals/ESCOPO.md#wayland-puro-sem-x11-decisão-do-líder-de-duplicar), bloco duplicado da GL-05.
- **O protocolo que o backend Linux fala:** Wayland direto (`wl_compositor`, `xdg-shell`, `wl_seat`, `wl_keyboard`, `wl_pointer`), contra a `libwayland-client`.
- **Keymap.** O parser próprio, sem `libxkbcommon`, e o escopo mínimo dele estão no [`ESCOPO.md` §7, "Parser XKB próprio"](../manuals/ESCOPO.md#parser-xkb-próprio), bloco duplicado da GL-06. O que lá não está: o compositor entrega o keymap por file descriptor, em texto XKB com as seções `xkb_keycodes`, `xkb_types`, `xkb_compat` e `xkb_symbols`.

### Ferramental de protocolo instalado e conferido em 21/08/2026

Nesse dia estavam instalados e conferidos a `libwayland-client`, o `wayland-scanner` e o `wayland-protocols` (pacote `wayland-protocols-devel`, instalado nesse dia a pedido do líder). As versões não se leem daqui, pela regra do `DOC-ESTADO` (número escrito apodrece, comando não): meça com `pkg-config --modversion wayland-client wayland-protocols`.

O `xdg-shell.xml` está em `/usr/share/wayland-protocols/stable/xdg-shell/`, e o binding sai dele pelo `wayland-scanner`, num passo de build. Não é código escrito à mão nem vendorizado.

## Lei de dependência zero

- **Já registrado no `ESCOPO.md`:** a lei; a fronteira (`libwayland-client` conta como API do sistema, `libxkbcommon` não); o que se escreve em casa (decode de imagem, rasterização de fonte, loader de GL, mixagem de áudio e decode de gamepad); o pedido ao líder antes de trazer qualquer coisa de fora; a exceção do registro do OpenGL; e o esclarecimento de que `python3` é ferramenta de construção. Ver [`ESCOPO.md` §1, "Dependência zero"](../manuals/ESCOPO.md#dependência-zero-decisão-do-líder-de-duplicar), bloco duplicado da GL-07.
- **A lei é do líder, e só ele a suspende.** Nenhum agente abre exceção a ela, nem "só por enquanto": a exceção do registro do OpenGL foi aberta pelo próprio líder, em 26/08/2026. A regra geral, de que só o líder revoga ou flexibiliza lei, é o item 5 do [`CLAUDE.md`](../../CLAUDE.md).
- **As APIs do sistema operacional que a lei permite** incluem Wayland, Win32, GL, evdev e XInput, PipeWire, ALSA e WASAPI, entre outras; no Linux, Wayland sem X11. No Linux, o áudio da biblioteca fala só com o PipeWire, e é o PipeWire que fala com o ALSA: a biblioteca não tem caminho ALSA direto e, numa máquina sem PipeWire rodando, não toca som. É a decisão 2 do [`ESCOPO.md` §7](../manuals/ESCOPO.md#cursor-áudio-gamepad-compose--as-quatro-decisões-de-23082026), trocada pelo líder em 06/12/2026.


## História da nota de 21/08/2026

> **PROJETO PARA DISTRIBUIÇÃO. NUNCA raciocine sobre ele como projeto de consumidor único.** O GlintFx é biblioteca pública sob AGPL-3.0, com base de consumidores **aberta e desconhecida**. Toda decisão de API, ABI, empacotamento, ordem de entrega e prioridade se julga pelo consumidor externo que ainda não conhecemos, nunca por um integrador específico. Premissa de consumidor único é **erro**, e já produziu um: em 21/08/2026 ela foi inferida sem estar escrita em lugar nenhum e quase amputou a lente de produto do planejamento.

## Tabela das decisões de fundação

| Eixo | Decisão |
|---|---|
| Natureza | Biblioteca/framework reutilizável (não aplicação final) |
| Domínio | Framework 2D completo (janela, loop, render2d, input, gamepad, áudio, fonte, asset, math2d) |
| Linguagem e build | **C++23 + CMake** |
| Plataformas | **Fedora 44 (primário)**, Ubuntu, CachyOS, Arch, Windows, **mais as distros que o projeto astrometrica varre, com suporte pleno (ampliação do líder, 24/09/2026: lista e regras na GL-04 e em `ESCOPO.md` §1)**. No Linux, **apenas Wayland** |
| Dependências | **Zero além da stdlib e da API do SO** |
| Licença e visibilidade | **Público no GitHub, AGPL-3.0**, **hoje AGPL-3.0 ou posterior, com permissão adicional §7 para o kit Steamworks no framework inteiro (decisão única do líder, 25/12/2026: regra na GL-08 e em `ESCOPO.md` §1; texto da permissão em `STEAMWORKS-EXCEPTION.md`)** |
