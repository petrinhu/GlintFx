# Veredito: revisão do PR 427, leitura da entrada padrão (STDIN-BYTES)

Commit revisado: dd5f6aa53462ff3c4f36cfd5c296296eae73a473

Veredito: REPROVADO

Rodada 1 de no máximo 2 (GL-12), 28/12/2026. Camada N1 pesada. Revisão por leitura, sem execução local (dispensa do líder de 28/12/2026). A revisão da API pública está em `docs/reviews/auditoria-api-stdin-bytes.md`.

## Critério, escrito antes de ler o código

- C1: todos os bytes até o fim, sem alteração, sem entrega pela metade; fim de cano e de arquivo são sucesso.
- C2: teto exato (igual passa, um a mais recusa), sem estouro de conta, memória sem crescer além do teto, pedaço que cabe em `DWORD`.
- C3: nenhuma exceção C++ cruza a API nem um quadro `noexcept`; a linha de base tem só as duas linhas autorizadas.
- C4: nenhuma função exportada devolve contentor por valor; quem aloca libera do mesmo lado.
- C5: regras R1, R2, R3, R6 de `docs/api-conventions.md` e a regra de citação de alegações.
- C6: no Windows, alça nula ou inválida e console tratados sem esperar, sem giro nem travamento; no Linux, `EINTR` e modo sem espera.
- C7: GL-04: mesmo comportamento observável, e cada caso com equivalente em cada sistema ou diferença declarada e justificada.
- C8: os casos do Windows registrados no `ctest` e contados pelo CI; zero contado reprova.
- C9: camadas (GL-19) e átomos (GL-17).

## O que reprova

**B1 (C7, GL-04 item 1): casos do laço compartilhado existem só no Linux.** `tests/stdin_read_to_end_test.cpp` tem `zero_chunk_size_is_refused_without_reading` e `impossible_chunk_size_reports_enomem_without_throwing`. Os dois medem `stdin_read_to_end.cpp`, que é o mesmo nos dois sistemas, e `tests/stdin_read_to_end_win_test.cpp` não tem o par deles nem declara a ausência. O portão de paridade compara nomes do `ctest`, não casos, então o CI verde não mostra essa falta.
Conserto: os dois casos no arquivo do Windows. Junto, um caso nos dois sistemas com `append` devolvendo `false`: o ramo que vira `out_of_memory` (`!sink.append(...)`) não tem teste em sistema nenhum.

**B2 (C6 e C7): entrada em modo sem espera funciona no Linux e falha no Windows.** No Linux a leitura espera (`poll`). No Windows, um cano em `PIPE_NOWAIT` vazio faz `ReadFile` falhar com `ERROR_NO_DATA`, que `outcome_of_failure` devolve como `io_failure`. A diferença está só na descrição do PR: o cabeçalho público não a diz e nenhum teste a mede. A GL-04 pede o mesmo comportamento nos dois.
Conserto: em cano, tratar `ERROR_NO_DATA` como "ainda não há dado" e tentar de novo com uma espera curta (esse modo não oferece espera pelo sistema, só consulta repetida), com o caso vermelho antes. A alternativa é o líder aceitar a diferença, escrita no cabeçalho e medida por um caso no Windows.

## O que foi conferido e passou

- C1 e C2: `ReadFile`/`read` direto, sem modo texto; `ERROR_BROKEN_PIPE`, `ERROR_HANDLE_EOF` e zero bytes em arquivo são fim; zero bytes em cano não é fim. A conta do teto é por subtração e não estoura. O pedido é limitado a 1 GiB, dentro de `DWORD`; na prática o laço pede 64 KiB.
- C3: `read_to_end` captura `bad_alloc` e `length_error`; `append_to_bytes` e a função pública capturam tudo. A linha de base ganhou só as duas linhas de `collect_stdin_bytes`.
- C4: a biblioteca entrega pedaços por ponteiro de função; o vetor nasce e morre no lado do consumidor.
- C5: `gltfx_rslt`, `[[nodiscard]]`, `noexcept` honesto, valores de recusa como identificadores.
- C8, só no papel: `stdin_read_to_end_test` (11 casos no Windows) e `stdin_bytes_child_test` (7 casos no Windows) são registrados sem guarda que os tire; o harness reprova com zero casos e o roteiro reprova com lista vazia. `check-consume.ps1` roda o consumidor com `--stdin`.
- C9: chamadas de sistema em um arquivo por plataforma, escolhido pelo CMake; sem `#ifdef` picotando função.

## Observações, não reprovam

- A descrição do PR diz que alça sobreposta volta como falha de leitura. Nada mede isso, e a documentação da Microsoft diz que `ReadFile` sem `OVERLAPPED` numa alça dessas pode informar fim de leitura errado. Não repetir a frase como promessa.
- Terminal do tipo mintty (Git Bash) chega como cano no Windows e não é reconhecido como terminal: a leitura espera. Não testado.
- Perto do teto de 512 MiB o vetor cresce por cópia e o pico de memória passa do teto.
- `zero_byte_write_does_not_end_the_input` depende de duas pausas de 200 ms; com máquina lenta, passa sem exercitar o defeito.
- Frase do cabeçalho "is waited on for on Linux" está torta.
- A descrição do PR fala em 14 casos no Linux; a cabeça tem 13. O que saiu (`zero_ceiling_means_the_default...`) segue coberto pelo teste do processo filho.

## O que ainda não se viu

- Nada rodou no Windows. O vermelho dos casos do Windows (`89920285`) nunca foi executado (GL-20): o CI prova o verde, não que os casos mordem.
- O CI desta cabeça (execução 52396892209) estava na fila na hora da leitura. A conferir nos dois trabalhos "Windows": `stdin_read_to_end_test` com "11 case(s), 0 failure(s)" (ou mais, depois de B1), `stdin_bytes_child_test` com "7 case(s), 0 failure(s)", o consumidor com "standard input arrived unchanged", e o portão de paridade verde.

---

# Verdict: review of PR 427 (reading standard input)

REJECTED on the commit named above. Round 1 of 2. B1: two shared-loop cases (zero chunk size, impossible chunk size) have no Windows twin, and the refused-append branch is untested on both systems (GL-04). B2: a non-blocking standard input is waited on by Linux and fails with `io_failure` on Windows, and the public header does not say so. Everything else in the written criteria passed by reading. Nothing has run on Windows yet.
