# Veredito: revisão do PR 437, um envio por leva lida no relé de fio

Commit revisado: 221ec77ccf7222b87d26b47fe695a508b01fdf2e

Veredito: APROVADO

Revisão do main (a revisão é do main desde 29/12). Este arquivo só grava o parecer dele.

## O que o main conferiu

1. Leu o diff de `wire_relay_connection_set.cpp`: um `sendmsg` por leva lida, com os bytes e os descritores pendentes. Descritores acima de `max_fds_per_read` são descarregados antes. Mensagens aceitas são descarregadas antes da recusa.
2. CI da execução `52860065793` sobre o código revisado, commit `26f5ac5462ca656f2e8b885018a2addfe35c36a0`: sucesso, 32 jobs com sucesso e 7 pulados.
3. Depois disso, o main revisou a mudança de uma linha no `TODO.md` (item WIRE-RELAY-ONE-WRITE para Concluído, com o CI do ramo verde `52874036804`), empilhada sobre `26f5ac54`. Nenhum código mudou entre os dois.

## Ressalva (anterior ao PR, não bloqueia)

`wire_transport::write_once` ignora o valor de retorno do `sendmsg`: envio parcial ou erro passa despercebido. Os blocos ficaram maiores, mas continuam de alguns KB num socket local.

---

# Verdict: review of PR 437, one send per read batch on the wire relay

The main thread read the diff of `wire_relay_connection_set.cpp`: one `sendmsg` per read batch, carrying the pending bytes and descriptors. Descriptors above `max_fds_per_read` flush first, and accepted messages flush before a rejection. CI run `52860065793` on the reviewed code, commit `26f5ac5462ca656f2e8b885018a2addfe35c36a0`: success, 32 jobs success, 7 skipped. The main then reviewed the one-row TODO change (WIRE-RELAY-ONE-WRITE to Concluído, branch CI green `52874036804`) on top of `26f5ac54`; no code changed between them. Reviewed commit: `221ec77ccf7222b87d26b47fe695a508b01fdf2e`.

Pre-existing caveat, not blocking: `wire_transport::write_once` ignores the `sendmsg` return value, so a partial send or an error goes unnoticed. Blocks are larger now but still a few KB on a local socket.
