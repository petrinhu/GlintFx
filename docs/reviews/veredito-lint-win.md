# Veredito: revisão do PR 90, o lint do Windows cobre tests/

Commit revisado: 794ecee7e9a0478d4e19be6c858db9f51a69ec98

Veredito: APROVADO

## Conferência extra dos ajustes de junção (feita pelo main, 30/12)

Liberada pelo líder, sem critério novo; a revisão é do main por fala dele em 29/12. Lidas as resoluções feitas à mão nas três junções (`git show --remerge-diff` de 66979514, 0796248c e c6459ba5): sai da lista de exclusão o prefixo de uma pasta apagada no main e entra `tests/embed/own_glintfx_target.cpp`, do mesmo tipo de `tests/embed/main.cpp` (alvo de sub-build, fora dos dois bancos de compilação); um `NOLINT` de `bugprone-exception-escape` e a retirada de um `const` em `HANDLE`; duas contas de tamanho em `std::size_t`; e o conflito do teste de textura resolvido pelo lado do main (quatro programas). Nenhuma asserção enfraquecida. Run 52785097726 em c6459ba5: 32 trabalhos, sem falha; lint do Windows 776 de 776. A entrada no principal depende do mesmo verde na cabeça final.

## Conferência extra de 28/12 (D-WP1-0642)

Conferência extra, 28/12/2026, por exceção à GL-12 dada pelo líder (D-WP1-0642), limitada aos 4 erros da rodada `52394346005` e ao registro da decisão. A rodada 1, reprovada sobre `39561bea`, está em `docs/reviews/registro-veredito-lint-win-rodada-1.md`. A rodada 2, aprovada sobre `d5799760`, está neste arquivo no commit `99b1f3e8`.

## Os 4 erros, contra o log do `windows-lint` (753 arquivos analisados, 4 reprovados)

| Erro | Conserto | Conferido por leitura |
|---|---|---|
| `easing_test.cpp:195`, `constexpr` sem expressão constante | `k_named` passa a `const` | os usos são laços em execução e um `std::size`; nenhum exige constante de compilação |
| `capture_known_color_smoke.cpp:436`, `argv` pode ser `const` | `misc-const-correctness` entra no `NOLINT` do `main`, com motivo | motivo verdadeiro (assinatura padrão do `main`); o `bugprone-exception-escape` continua |
| `draw2d_parity_test.cpp:499`, `objects` pode ser `const` | declarado `const` | o único uso depois é `discard_hostile_objects`, que recebe referência `const` |
| `present_empty_frame_parity_test.cpp:440`, acesso a `optional` sem conferir | `session.window` passa por `opened_slot` | a função aborta com mensagem se estiver vazio; a janela é aberta antes |

## O registro (D-WP1-0642)

A pergunta, a descrição da opção, a resposta e as horas (19:59 e 20:00) batem com o transcript da sessão `78ceddba`. O texto limita a exceção aos 4 erros e mantém o CI verde obrigatório.

## Junção

O `git merge-tree` com o `origin/main` `da80f20c` não tem conflito.

## O que este veredito não prova

- Nada foi compilado nem analisado localmente. O CI verde do commit de cabeça, no servidor, continua obrigatório para o merge (GL-50 e D-WP1-0642).
- A rodada `52404485158`, sobre o commit revisado, estava na fila às 20:02.

---

# Verdict: review of PR 90, Windows lint now covers tests/

APPROVED on the commit named above. Extra check under a GL-12 exception granted by the leader (D-WP1-0642), limited to the 4 errors of CI run `52394346005` and the decision entry. Each fix answers its error by reading, the entry matches the session transcript, and a trial merge with `origin/main` `da80f20c` has no conflict. Nothing was built locally: a green server CI on the head commit stays mandatory before merging (GL-50).
