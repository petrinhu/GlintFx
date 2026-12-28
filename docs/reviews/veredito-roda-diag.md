# Veredito: revisão do PR 424, diagnóstico da fila no teste da roda do mouse (WIN32-MOUSE-WHEEL-DIAG)

Commit revisado: 30cab824b34db94817a86a71763439f110da62c6

Veredito: REPROVADO

Rodada 1 (GL-12), 28/12/2026. Camada N3 (ferramenta de teste): leitura pela correção. Critério: os quatro arquivos de teste medem o que afirmam e não mudam, sozinhos, o veredito do teste; a linha `WIN32-MOUSE-WHEEL-DIAG` está entregue por inteiro, com `WIN32-MOUSE-WHEEL-FLAKE` aberta; a nota sobre `refs/pull/373/head` é verdadeira; o CI do servidor desta ponta roda o teste no Windows. Nenhum teste foi executado nesta revisão.

## Quebras do critério

1. **O relatório dá veredito sobre um movimento que ninguém pediu.** `tests/win32_mouse_sendinput_test.cpp:262-267` imprime o bloco sempre, sem olhar `g_last_set.valid`. `focus()` (linha 561) roda antes do primeiro `SetCursorPos` de cada caso e, quando o foco não chega em 5 s, chama `wait_until`, que amostra a fila (`polls > 0`) e chama o relatório. O texto sai como "since the last SetCursorPos ... verdict: no sample showed a mouse move in the queue: the system did not generate the message for this thread", sem ter havido `SetCursorPos`. A conclusão é falsa e aponta a causa errada. Conserto: imprimir o bloco só quando `g_last_set.valid` (ou dizer que nenhum movimento foi pedido).
2. **O caso de controle não reprova o que o comentário promete.** A linha 738 diz que `the_queue_sample_sees_a_real_mouse_move` fica vermelho com "wrong flag or wrong word". Com a palavra errada (`LOWORD` no lugar de `HIWORD` na amostra, linha 150 em diante) ele continua verde: a palavra baixa traz o que entrou na fila desde o último `GetQueueStatus`, `GetMessage` ou `PeekMessage`, e o movimento pedido depois do `pump_messages()` está nela na primeira amostra que o vê ([documentação da Microsoft](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getqueuestatus)). Isso é inferência da documentação, não execução. Pela GL-40, só se afirma que um controle pega um defeito que o faz reprovar. Conserto: tirar "or wrong word" do comentário, ou fazer o controle distinguir as duas palavras.

## O que foi conferido e passa

- As contagens são zeradas no `SetCursorPos` e no início de cada caso; a amostra não muda o resultado dos três casos anteriores; a regra do veredito é pura e os quatro casos dela cobrem os quatro resultados. O quarto caso do Windows é registrado por último.
- A linha `WIN32-MOUSE-WHEEL-DIAG` corresponde ao código (salvo as duas quebras acima); a linha do flake continua aberta. A execução 52092448765 (`5d652825`, PR 414) terminou com sucesso, e os três arquivos `.cpp` e `.hpp` de teste são iguais aos desta ponta. No job "Windows - compartilhado" (161076140317), `mouse_move_verdict_test` e `win32_mouse_sendinput_test` rodaram e passaram.
- A nota é verdadeira: `refs/pull/373/head` é `9750b86330329f889df770e187f523d8c3aee74e`, contém o gancho `WH_MOUSE_LL` que conta os movimentos vistos pelo sistema; o PR 373 está fechado sem mesclar; D-WP1-0631 está no `main`.
- CI desta ponta: execução 52393931228, ainda na fila na hora desta revisão. Que ela rode o teste no Windows não foi observado.

---

# Verdict: review of PR 424, queue diagnostic in the mouse wheel test

REJECTED on the commit named above, round 1 (GL-12). No test was run in this review.

1. The failure report prints a verdict about a move nobody asked for: the block is not guarded by `g_last_set.valid`, and a `focus()` timeout, which happens before the first `SetCursorPos`, reports "the system did not generate the message".
2. The control case comment (line 738) says it goes red on "wrong flag or wrong word". With `LOWORD` instead of `HIWORD` it stays green, per Microsoft's description of the low-order word (inference from documentation, not executed).

Everything else in the criteria holds: counts and reset points, the pure verdict rule, the TODO rows, the note about `refs/pull/373/head` (9750b863), and the earlier green Windows run 52092448765 of the same test sources. CI run 52393931228 of this head was still queued.
