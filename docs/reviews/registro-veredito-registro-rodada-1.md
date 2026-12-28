# Veredito: revisão do PR 406, registro das decisões D-WP1-0614 a D-WP1-0634

Commit revisado: 6cf09d3357766409032c21be7486458fd957cb2e

Veredito: REPROVADO

Rodada 1 de 2 (GL-12), 28/12/2026. Só entra aqui o que quebra o critério.

## Critério, recebido antes de olhar

1. Os registros batem com as fontes onde dá para conferir (citações, SHAs, números de execução, respostas verbatim do líder).
2. Nenhum segredo nem dado pessoal num repositório público.
3. Nenhuma linha do `main` tirada ou mudada.
4. Numeração em ordem e sem id D-WP1 repetido.

## O que quebra o critério 1

Fonte: o transcript da sessão `78ceddba`, horas em -03.

1. **D-WP1-0630 diz o contrário do decidido.** O registro diz que fica aceita "a falta de selftest do buscador que roda só no Linux". A pergunta (06:36:45, resposta 06:38:28) foi: *"Um autoteste novo do baixador de fontes roda só no Linux, porque quem usa o baixador só roda no Linux. Aceito que ele falte no Windows?"*. O autoteste existe e roda no Linux; o que se aceitou foi ele faltar no Windows.
2. **D-WP1-0632 afirma que a resposta não foi por AskUserQuestion, e foi.** *"isso estaria correto? está pronto ou não?"* é a resposta em texto livre à pergunta de AskUserQuestion das 06:36:45: *"Uma atualização da tabela de tarefas (proposta 399) cita um item parcial e a lei nova barrou. Ela conta como proposta sem fatia?"*.
3. **D-WP1-0625 troca o papel da citação e altera o verbatim.** As duas frases aparecem como "Pergunta, verbatim, do líder a `@configs`". Elas são respostas do líder (06:35:39) às perguntas *"A trava GL-50 recusa hoje toda mesclagem de código. Mudo a lei para que ela confira só a revisão da mudança que está entrando, e não as revisões antigas?"* e *"Como destravar o main para o conserto da trava entrar?"*. O texto original é "mande o problema e a opcao um para @configs", sem acento.
4. **D-WP1-0633 registra outro objeto numa autorização de publicação.** O registro diz "conferir e publicar o pacote do CachyOS". A pergunta (06:33:28) foi: *"A rotina do CachyOS precisa republicar o código-fonte de 4 pacotes (archlinux-keyring, cachyos-hooks, xz e zstd). Posso publicar?"*. O autorizado foi republicar o código-fonte desses quatro, com a descrição *"Confiro a licença dos quatro e publico as fontes com as notas. Se alguma licença impedir, volto a você antes."*.

**Conserto:** corrigir as quatro entradas (ou acrescentar correção datada, como foi feito com a D-WP1-0619). O texto das perguntas que as entradas 0623, 0629, 0630, 0631 e 0633 dão como não disponível está no transcript.

## O que passa

- Critério 3: `git diff --numstat origin/main HEAD` dá 221 linhas a mais e 0 a menos, num arquivo só (`origin/main` em `aa252bef`).
- Critério 4: 0614 a 0634 em sequência, depois da 0613, sem repetição entre os ids novos.
- Critério 2: nenhum segredo, e-mail ou caminho com nome de usuário nas linhas novas.
- Critério 1, resto do que foi conferido: perguntas, opções e respostas de 0614 a 0622, 0624, 0626 a 0629, 0631 e 0634; SHAs e datas dos commits citados; estado e horas dos PRs citados; runs `52050180172` e `52050183486` (ramos, topos e jobs vermelhos).

---

# Verdict: review of PR 406 (decisions D-WP1-0614 to D-WP1-0634)

FAILED, round 1 of 2 (GL-12), on the commit named above. Criteria, given before looking: records match their sources; no secret or personal data; no line of `main` removed or changed; ordered numbering with no duplicate D-WP1 id.

Only criterion 1 fails, in four entries checked against the session transcript: D-WP1-0630 states the opposite of the decision (the new self-test runs on Linux, and its absence on Windows was accepted); D-WP1-0632 says the free-text reply was not an AskUserQuestion answer, and it was; D-WP1-0625 presents the lead's two answers as his question to `@configs` and alters the verbatim; D-WP1-0633 records "publish the CachyOS package", while the authorisation was to republish the source code of four packages.
