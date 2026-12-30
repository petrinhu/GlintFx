# Veredito: revisão do PR 427, leitura da entrada padrão (STDIN-BYTES)

Commit revisado: eef77005f04a10d815776ddd7c43d4ca318e3af9

Veredito: APROVADO

Rodada 2 e última (GL-12), 28/12/2026, pelo mesmo critério da rodada 1 (C1 a C9) e só sobre o que é novo desde ela: os commits `f005d71e`, `12cde435` e `eefedddb`. Revisão por leitura, sem execução nesta máquina. A rodada 1, reprovada sobre `dd5f6aa5`, está em `docs/reviews/registro-veredito-stdin-rodada-1.md`. A revisão da API pública está em `docs/reviews/auditoria-api-stdin-bytes.md`.

## Condição para mesclar

Esta aprovação é da revisão. O CI do commit exato, verde, continua obrigatório antes da mescla (GL-50), e nada disto foi visto rodar em Windows de verdade.

## B1, fechado

Os casos de pedaço de tamanho zero, pedaço de tamanho impossível e recusa ao guardar um pedaço existem no Linux e no Windows. No Windows o tamanho impossível faz o vetor lançar `length_error`, que `read_to_end` captura. O arquivo do Windows passa a ter 15 casos e o do Linux, 14.

## B2, fechado

Decisão do líder registrada em D-WP1-0641. Cano sem dados devolve `ERROR_NO_DATA`; o código é lido antes de qualquer outra chamada, vale só para cano, e a leitura pausa 10 ms e pergunta de novo. O fim da escrita chega como `ERROR_BROKEN_PIPE` e continua encerrando a leitura, então a consulta repetida não fica presa a um escritor que saiu. Não há prazo, como no Linux. O modo do cano não é alterado. O cabeçalho público diz o comportamento nos dois sistemas.

O caso `nonblocking_pipe_with_a_slow_writer_is_read_to_the_end` entrou em commit anterior ao conserto e distingue os dois: sem o conserto, a primeira leitura num cano vazio vira `io_failure`.

## O que ainda não se viu

- O vermelho de `12cde435` e o verde de `eefedddb` no Windows só foram rodados pelo implementador com Wine, o que não conta como prova. O CI roda a cabeça, não o commit vermelho.
- Se o Windows de verdade não deixar `SetNamedPipeHandleState` agir sobre a ponta de leitura de um cano anônimo, o caso novo reprova no preparo; não passa em falso.
- Nos dois trabalhos "Windows": `stdin_read_to_end_test` com "15 case(s), 0 failure(s)", `stdin_bytes_child_test` com "7 case(s), 0 failure(s)" e o consumidor com "standard input arrived unchanged". No Linux: 14 casos. Portão de paridade verde e os demais trabalhos.

## Observações, não reprovam

- As da rodada 1 sobre alça sobreposta, Git Bash, pico de memória e as pausas do caso de escrita vazia continuam. A descrição do PR já declara as duas primeiras como não medidas.
- O caminho público sem espera no Windows não tem caso no processo filho; o caso interno cobre a mesma leitura.

## Conferência extra, só do que veio depois da rodada 2 (feita pelo main, 30/12)

Liberada pelo líder por `AskUserQuestion`, opção "Sim, só desses consertos (Recomendado)", sem critério novo; a revisão passou a ser do main por fala dele em 29/12. Lidos os commits `b7533f2a`, `15ca161d`, `f76a551f`, `d7544424`, `a3a0b3c0`, `0126f899` e `af56bd44`: no Windows, `ERROR_MORE_DATA` com bytes já lidos devolve o pedaço e a leitura continua; a categoria do erro ganha valor inicial; o cabeçalho passa a dizer o que a leitura consome, quando retorna e o que ela não faz entre threads; há uma prova de quem aloca; e uma marca para o conferidor de estilo do Windows. A execução `52671194122`, completa, saiu verde em `b570587f`, com o Windows. Ressalva: o teste do cano de mensagens entrou no mesmo commit do conserto (`d7544424`) e não foi visto em vermelho no servidor. Lido também o registro D-WP1-0662, gravado depois em `eef77005`, que só muda documento.

---

# Verdict: review of PR 427 (reading standard input)

APPROVED on the commit named above. Round 2, the last (GL-12), same criteria, only on what is new since round 1. B1 is closed: the three cases exist on both systems. B2 is closed: a non-blocking pipe is waited for on Windows too (leader's decision, D-WP1-0641), with the case committed before the fix. Review by reading only. Green CI on the exact commit is still required before the merge, and nothing has been seen running on real Windows.
