# Veredito: revisão do PR 90, o lint do Windows cobre tests/

Commit revisado: 39561beaa8f8a671c0cfda1e1743cfab92a49fcc

Veredito: REPROVADO

Rodada 1 (GL-12), 28/12/2026. Sem-fatia: script de CI e conserto de achados de análise nos testes. Critério escrito antes da leitura do diff: (1) cada `NOLINT` novo tem motivo verdadeiro e não esconde defeito; (2) as exclusões novas são legítimas e não esvaziam o universo (GL-40); (3) a edição por script não muda o que teste faz nem enfraquece asserção; (4) o job `windows-lint` cabe no teto de 65 minutos; (5) os portões passam (CI) e não há risco de segurança ou privacidade.

## A quebra (uma linha)

`tests/tools/win32_window_capture.cpp:88`: o motivo do `NOLINTNEXTLINE(performance-no-int-to-ptr)` é falso. Diz `sentinel address under test`, e a linha seguinte converte o `LPARAM` de `EnumWindows` no ponteiro do contexto da busca (`window_search *`). Não há sentinela nem teste do endereço: é a frase do `win32_wgl_proc_address_test.cpp` aplicada no arquivo errado. Conserto: trocar o motivo, por exemplo `reason: EnumWindows context pointer`. A supressão em si é correta.

## Conferido por leitura

- **Demais `NOLINT`:** os de `bugprone-exception-escape` estão em dublês, coletores de log, destrutores de apoio e `main` de teste, onde uma exceção derruba o processo e o teste reprova. Nenhum teste lido espera a queda. O `capture_sink` de `embedded_program_test.cpp` com `try`/`catch` zera a captura, e as asserções reprovam.
- **Cabeçalhos públicos:** só comentário. `HINSTANCE__` é o nome do SDK; em `fill_token_block` o bloco é alocado com a contagem da passada de contagem.
- **Exclusões:** só alcançam arquivo fora do banco do Linux, então nada que era analisado deixa de ser; linha morta reprova; `src/` e `tests/` mantêm piso próprio no job do Windows.
- **Edição por script:** `(void)`, `const`, tipo base de `enum`, largura de multiplicação e acesso a `optional` por `opened_slot`, que aborta. Ordem de avaliação e condições das asserções mantidas.
- **Tempo:** o passo de clang-tidy levou de 13 a 20 minutos em três rodadas verdes de 28/12/2026 (52389635050, 52377861036, 52365488524). Com `tests/` a estimativa é de 45 a 55 minutos, dentro de 65 com margem curta. É inferência; quem mede é o CI.

## Estado do CI na revisão

Rodada `52394346005`, na fila e em andamento às 19:20: nenhum job tinha falhado; `lint` parte 1 e `windows-lint` ainda não tinham começado. Esta é a primeira compilação dos consertos, então o critério (5) não está provado. Falha que aparecer ali entra no mesmo conserto.

---

# Verdict: review of PR 90, Windows lint now covers tests/

REJECTED (round 1, GL-12) on the commit named above. One broken criterion: `tests/tools/win32_window_capture.cpp:88` carries a false `NOLINT` reason (`sentinel address under test` on the `EnumWindows` context pointer cast); replace the reason text. The other suppressions, the public header comments, the exclusion list and the scripted edits passed by reading. CI run `52394346005` had not finished, so the gates are not proven yet; merging still requires a green CI on the head commit (GL-50).
