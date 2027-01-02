<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->
<!-- Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md -->
# Decisões tomadas em modo autônomo

> **Nota de equivalência de leis.** Até 28/11/2026 as leis deste projeto se chamavam `L-NN`. Desde então se chamam `GL-NN`, com o mesmo número e o mesmo texto (decisão do líder: *"Prefixar GL- e GW-"*). `L-NN` sem prefixo é lei global (`~/.claude/GODS_LAWS.md`), `GW-NN` é lei do GusWorld e `GM-NN` é lei do gusworld_mapeditor (prefixo `GM-`, decidido pelo líder pela sessão `configs`). Em registro anterior a essa data (`DECISOES_AUTONOMAS.md`, mensagens de commit, citações verbatim), `L-NN` pode ser deste projeto ou global: leia pelo assunto. `L-NN` cujo número não existe mais no arquivo global é da numeração antiga dele.

Registro exigido pela **L-34**, seção "Modo autônomo". Enquanto o modo está ligado, o C-level `fable` senta na cadeira do líder para as decisões que teriam ido a ele por `AskUserQuestion` (L-10), e **o main é o escrivão**.

**Regras deste arquivo, que são a contrapartida do poder que o `fable` recebe:**

- Cada decisão é registrada **no instante em que é tomada**, nunca reconstruída ao sair do modo. Log escrito de memória é log inventado.
- Cada entrada traz: **data e hora reais** (L-13), a **fatia ou onda**, **quem decidiu**, **a pergunta como teria ido ao líder**, as **opções na mesa**, a escolhida e o porquê, se é **porta de mão única** (L-19/L-26), e **o custo de reverter**.
- **A saída do modo não está completa** enquanto este registro não for apresentado ao líder, decisão por decisão, para ratificar ou reverter.

**O que o `fable` NÃO herda:** a caneta das leis (só o líder muda `GODS_LAWS.md`), os portões de qualidade (autonomia é sobre **quem decide**, nunca sobre **quanto se verifica**), o dever de contra-argumentar, e as ações irreversíveis que a L-11 cerca.

---

<!-- decisoes: fim do cabecalho original -->

## Onde está cada decisão

Desde dezembro de 2026, o registro é dividido por mês. Este arquivo é o índice.

| Mês de 2026 | Datas | Arquivo |
|---|---|---|
| agosto | 24/08 a 31/08 | [`decisoes-autonomas-2026-08.md`](decisoes-autonomas-2026-08.md) |
| setembro | 01/09 a 30/09 | [`decisoes-autonomas-2026-09.md`](decisoes-autonomas-2026-09.md) |
| outubro | 02/10 a 31/10 | [`decisoes-autonomas-2026-10.md`](decisoes-autonomas-2026-10.md) |
| novembro | 06/11 a 29/11 | [`decisoes-autonomas-2026-11.md`](decisoes-autonomas-2026-11.md) |
| dezembro | desde 03/12 | [`decisoes-autonomas-2026-12.md`](decisoes-autonomas-2026-12.md) |

| Mês de 2027 | Datas | Arquivo |
|---|---|---|
| janeiro | 01/01 a 31/01 | [`decisoes-autonomas-2027-01.md`](decisoes-autonomas-2027-01.md) |

**Para achar uma decisão pelo número:** `git grep -n "D-WP1-0448" -- docs/decisions/`

**Para registrar uma decisão nova:** escreva no fim do arquivo do mês em que ela foi tomada. Na virada do mês, crie o arquivo do mês novo, com o mesmo cabeçalho, e acrescente a linha dele à tabela acima.

**Decisão de arquitetura**, que alguém vai querer entender daqui a um ano, ganha também um arquivo próprio, `docs/decisions/adr-<assunto>.md`, e a entrada do mês aponta para ele.

**Citações antigas:** texto escrito antes da divisão que diga `DECISOES_AUTONOMAS.md:1234` fala da linha no arquivo inteiro, que o histórico do git guarda. Procure pelo número da decisão.
