# Veredito: revisão do PR 424, diagnóstico da fila no teste da roda do mouse (WIN32-MOUSE-WHEEL-DIAG)

Commit revisado: c8db8db628069a8205eb631da1a5783100ed1739

Conferência da resolução de conflito com o `main` `da80f20c` (28/12/2026), só ela, sem reabrir o conteúdo: as linhas do `TODO.md` dos dois lados estão inteiras, nenhuma linha nem estado se perdeu.

Veredito: APROVADO

Rodada 2 e última (GL-12), 28/12/2026. Só as duas quebras da rodada 1 (veredito REPROVADO no commit `87a8dfc5`, sobre `30cab824`) e a conferência de que nada mais mudou. Leitura; nenhum teste foi executado.

- **Veredito sem movimento pedido: fechada.** O bloco "since the last SetCursorPos" e o veredito só saem com `g_last_set.valid`, que cada caso zera no início e só `set_pointer` liga, antes de chamar `SetCursorPos`. Um estouro de tempo do `focus()` antes disso não imprime veredito.
- **Comentário do caso de controle: fechada.** Saiu "or wrong word"; o comentário promete só a marca errada.
- **Nada mais mudou:** de `87a8dfc5` a `51465914` há um commit, que altera só `tests/win32_mouse_sendinput_test.cpp`, nesses dois trechos.

O CI desta ponta não faz parte desta rodada e não tinha terminado quando ela foi escrita; o merge o exige (GL-50).

---

# Verdict: review of PR 424, queue diagnostic in the mouse wheel test

APPROVED on the commit named above. Round 2, the last (GL-12), only on the two round 1 refusals and on nothing else having changed. The report prints the verdict only after a `SetCursorPos`, the control case comment no longer claims to catch the wrong word, and the single commit since round 1 touches only those two places. No test was run; CI for this head had not finished.
