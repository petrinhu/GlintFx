# Veredito: revisão do PR 424, diagnóstico da fila no teste da roda do mouse (WIN32-MOUSE-WHEEL-DIAG)

Commit revisado: 34768767a47b8fa6dae61d781e1b1d1af37e77ea

Veredito: APROVADO

Conferência a mais, além das duas rodadas da GL-12, liberada pelo líder em 29/12/2026 (D-WP1-0649, no ramo de decisões), só do que mudou depois da rodada 2 e sem critério novo. Leitura; nenhum teste foi executado, e o CI deste commit não faz parte dela.

- **Conserto `c9da8373`, só em `tests/win32_mouse_sendinput_test.cpp`: sem quebra.** `request_pointer` (linhas 410 a 422) é o único `SetCursorPos` do arquivo e continua reprovando quando a chamada falha. O caso de controle passa a esperar o próximo quadro, como precondição, e imprime a causa quando a amostra da fila não vê o movimento (linhas 767 a 781).
- **Junção com o `main` `610ef3aa`: nada se perdeu.** A mudança do ramo e a que veio do `main` têm o mesmo patch-id antes e depois da junção, e o diff combinado é vazio.

Conferência da resolução de conflito com o `main` `da80f20c` (28/12/2026), só ela, sem reabrir o conteúdo: as linhas do `TODO.md` dos dois lados estão inteiras, nenhuma linha nem estado se perdeu.

Rodada 2 e última (GL-12), 28/12/2026. Só as duas quebras da rodada 1 (veredito REPROVADO no commit `87a8dfc5`, sobre `30cab824`) e a conferência de que nada mais mudou. Leitura; nenhum teste foi executado.

- **Veredito sem movimento pedido: fechada.** O bloco "since the last SetCursorPos" e o veredito só saem com `g_last_set.valid`, que cada caso zera no início e só `set_pointer` liga, antes de chamar `SetCursorPos`. Um estouro de tempo do `focus()` antes disso não imprime veredito.
- **Comentário do caso de controle: fechada.** Saiu "or wrong word"; o comentário promete só a marca errada.
- **Nada mais mudou:** de `87a8dfc5` a `51465914` há um commit, que altera só `tests/win32_mouse_sendinput_test.cpp`, nesses dois trechos.

O CI desta ponta não faz parte desta rodada e não tinha terminado quando ela foi escrita; o merge o exige (GL-50).

---

# Verdict: review of PR 424, queue diagnostic in the mouse wheel test

APPROVED on the commit named above. One extra check beyond the two GL-12 rounds, granted by the leader on 29/12/2026 (D-WP1-0649, on the decisions branch), only of what changed after round 2: the fix `c9da8373` in the mouse test breaks nothing, and the merge of main `610ef3aa` lost nothing (same patch-id on both sides, empty combined diff). Reading only; no test was run, and CI for this commit is not part of it.

Earlier, round 2, the last (GL-12), only on the two round 1 refusals and on nothing else having changed. The report prints the verdict only after a `SetCursorPos`, the control case comment no longer claims to catch the wrong word, and the single commit since round 1 touches only those two places. No test was run; CI for this head had not finished.
