# Revisão da junção do conserto da trava do check verde com o main (GL-50), PR 413

Commit revisado: cdf19d38dd7cb1c4a95c47792baf6b51c12e6a5d

Veredito: APROVADO

Revisão autorizada pelo líder em 28/12/2026, além do limite da GL-12 (verbatim "Só o que é novo (Recomendado)"), recebida aqui pela mensagem do orquestrador. Feita por agente que não é o autor. Vale só para o que difere dos dois pais da junção: a resolução do conflito em `tools/hooks/trava_check_verde.py`, os controles ajustados do autoteste, o `TIMEOUT 360` em `tests/CMakeLists.txt` e os dois vereditos renomeados para registro. O resto não foi julgado de novo.

Review authorized by the leader beyond the GL-12 limit, only over what differs from both parents of the merge: the conflict resolution in the lock, the adjusted selftest controls, the test timeout and the two verdicts renamed to records. Nothing else was judged again.

## Como o que é novo foi delimitado

A árvore do commit foi comparada com a do `git merge-tree` dos dois pais. Só diferem a trava, o `tests/CMakeLists.txt` e os dois renomes, que têm conteúdo idêntico ao original.

## Critérios, escritos antes da leitura

**(a) A trava junta as duas exigências: atendido.** O merge exige uma execução do `ci.yml` disparada pelo próprio PR, verde, no commit de cabeça; o disparo manual não libera. Esse trecho é igual ao do main. A conferência de revisão é a do ramo (`pr_gap`). As proteções do ramo (só a revisão da mudança que entra, merge comum mecânico, faixa da etiqueta e leitura do histórico em repositório isolado) têm o código igual ao do ramo.

**(b) Nenhum controle enfraquecido ou apagado pela resolução: atendido.** A única mudança nos controles é na função comum `review_merge`, que passa a montar a execução do próprio PR no lugar das execuções de envio. Com a função antiga, reprovam os controles T1, T4, T6, T11, T12, T17 e T22, todos esperando merge liberado, pela falta da execução do PR. Nenhuma asserção mudou. O controle do disparo manual, vindo do main, está presente. Dois controles do main não aparecem na junção ("mudanca de codigo depois da revisao" e "nao e ancestral"): o ramo já os tinha substituído antes da junção, então isso não é novo.

**(c) Autoteste: passa**, rodado nesta máquina pela fila de trabalho pesado, com a saída conferida pelo código.

**(d) O `TIMEOUT` só sobe o limite daquele teste: atendido.** A propriedade vale para `trava_check_verde_selftest`, e os rótulos vindos do main foram mantidos.

## Sabotagens

Cada uma numa cópia descartável do script, em `.trabalho/`; o autoteste reprovou em todas:

- sem a exigência da execução do PR, reprova o controle do disparo manual;
- sem a conferência de revisão no merge, reprovam os controles de revisão do merge;
- sem a comparação com o merge mecânico, reprova o controle do merge editado à mão;
- julgando só a ponta da faixa, reprovam os controles da faixa e do corte;
- lendo o histórico no clone em vez do repositório isolado, reprova o controle da configuração local.

## Não feito

O tempo citado no comentário do `CMakeLists.txt` não foi remedido no Windows: a prova é a execução do servidor no próprio PR, que o líder pediu antes do merge. Não houve merge, etiqueta nem release.
