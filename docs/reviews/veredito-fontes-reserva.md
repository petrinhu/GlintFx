# Veredito: revisão do PR 420, segundo endereço das fontes da imagem do Arch

Commit revisado: 1c305901363f32bf349eefc0ebaa16daa905a818

Veredito: APROVADO

Rodada 2 e última (GL-12), pelo mesmo critério da rodada 1, e só sobre o que é novo desde ela: o commit `1c305901`. A rodada 1 está em `registro-veredito-fontes-reserva-rodada-1.md`.

## A quebra da rodada 1 está fechada

- O campo de tamanho do cabeçalho do tar, o único número lido do cabeçalho, só é aceito em octal sem sinal. Um tamanho que passe do fim do arquivo é recusado. O laço sempre avança. É a classe da CVE-2025-8194 do `tarfile` do Python (laço sem fim por deslocamento negativo).
- A descompressão tem teto de 512 MiB (`zlib.decompressobj` com `max_length`). O `unconsumed_tail` não é reenviado, e isso não perde dado: pela documentação, sobra entrada só quando a saída bate no limite, e bater no limite já levanta `ValueError`. Arquivo truncado ou com dado depois do membro gzip também é recusado.
- A recusa vira linha `FALHA` no manifesto, pela falha de soma que já existia.

Medido no arquivo do commit revisado: autoteste com 57 controles, verde. Com a leitura antiga de volta (tamanho por `int()` e `gzip.decompress`), 5 controles ficam vermelhos. A sonda da rodada 1, com tamanhos -1000 e -7, agora recebe `ValueError`.

## Execução real

No CI do commit revisado, `ci-imagem-arch` 52382119059: 57 controles, `selftest-gpg` verde, cópia das fontes com 158 de 158 pacotes sem `FALHA`, conferência de 483 linhas sem erro. `CI` 52382119075 concluído com sucesso.

A mesclagem com o `origin/main` em `dc8d9e80` sai sem conflito.

## O que este veredito não prova

Os endereços reserva só são usados quando o principal falha; na execução do CI isso pode não ter acontecido. O merge continua exigindo o CI verde do commit exato (GL-50).

---

# Verdict: review of PR 420, second addresses for the Arch image sources

Verdict in English: APPROVED (round 2 of 2, GL-12), covering `1c305901`.

The round 1 break is fixed: the tar size field is accepted only as unsigned octal and may not pass the end of the archive, and decompression is capped at 512 MiB. The unfed `unconsumed_tail` loses nothing, since input is left over only when the output hits the cap, which raises. The selftest has 57 green controls, and 5 go red with the old reading restored. In CI the real copy resolved 158 of 158 packages. The merge with `origin/main` at `dc8d9e80` is clean.

Not proven: the second addresses are used only when the primary fails, which may not have happened in that run. Merging still requires a green CI on the exact commit (GL-50).

Reviewer: security review agent, not an author of this code. Nothing was merged, tagged or published.
