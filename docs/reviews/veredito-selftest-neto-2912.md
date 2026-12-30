# Veredito: revisão do PR 433, neto morto em coleta nos selftests (rodada 2 de 2)

Commit revisado: 3445102a818a15f47e286bcb3696f3be19a80e63

Veredito: APROVADO

A rodada 1 reprovou `a6fdfc0f` e `e1141f32` em quatro pontos. O critério não afrouxou.

## Os quatro pontos

1. Processo vivo ainda reprova: há controle nos dois selftests, com um `alive` que sempre responde verdadeiro e prazo de 0,2 s.
2. Z, X e x: os controles passam pela leitura usada de verdade (`stat_is_alive` e `_pid_vivo`), com o texto do `stat` injetado. Voltar a tratar só o Z os deixa vermelhos (conclusão por leitura, sem mutação).
3. Os controles de `run_process` usam `_check_child`, que imprime a saída do filho na reprovação.
4. `resolve_fontes.py` captura `ProcessLookupError` junto de `FileNotFoundError`, com controle próprio.

## A mudança extra

`run_process` guarda, no código 124, o que o filho já tinha escrito. Os dois executores que o usam classificam 124 como falha pelo código, então a saída parcial não transforma vermelho em verde. Há controle com dublê, sem iniciar processo.

## Medido

`run_capture_known_color_win32.py --selftest`, contido em escopo com `TasksMax=200`, no Linux: saída 0, 129 controles OK. O autoteste de `resolve_fontes.py` e o caminho Windows ficaram com o CI do servidor.

---

# Verdict: review of PR 433, dead grandchild being reaped in the selftests (round 2 of 2)

APPROVED on the commit named above. The four points that failed round 1 are met: a live process still fails, with its own control in both selftests; the Z, X and x controls go through the real `stat` reading; the `run_process` controls print the child output when they fail; `resolve_fontes.py` treats `ProcessLookupError` as dead. The extra change keeps the child output on code 124, which both callers still classify as a failure. Measured: the win32 driver selftest on Linux, exit 0, 129 controls OK. The `resolve_fontes.py` selftest and the Windows path are left to the server CI.
