# Veredito: revisão do PR 420, segundo endereço das fontes da imagem do Arch

Commit revisado: 11f5adf96b4ad3af0225cd5abc6b3fdc3c6e3496

Veredito: REPROVADO

Rodada 1 de 2 (GL-12), camada N3 (script de CI). Critério escrito antes de ler o diff: nenhuma soma ou assinatura pulada ou afrouxada; a reescrita não faz byte não verificado ser aceito, **incluída a segurança da leitura do arquivo (caminho, link simbólico, uso de recurso)**; endereço reserva conferido tão forte quanto o principal; manifesto e `SOURCES.md` verdadeiros; autoteste vermelho sem o conserto (GL-40).

## A quebra: a leitura do tar não tem limite (baixa gravidade, CWE-835 e CWE-409)

`tools/ci/imagem/arch/resolve_fontes.py`, `renomear_topo` e `refazer_arquivos`. A função lê justamente o arquivo que **errou** a soma assinada, ou seja, bytes em que ainda não se confia.

- O campo de tamanho do cabeçalho aceita sinal: `int(b"-1000", 8)` vale -512. Com ele `fim == i`, o laço não avança e a memória cresce até acabar. Medido com um cabeçalho de 512 bytes e teto de 600 MiB: `MemoryError`. O `MemoryError` não é capturado em `refazer_arquivos` nem em `_resolver_um`, então derruba a cópia inteira, sem `MANIFESTO.txt`.
- Com `-7` a função devolve um resultado em vez do `ValueError` que a própria descrição promete para "qualquer outra coisa".
- `gzip.decompress` não tem teto de tamanho: poucos MiB servidos viram GiB de memória.

Alcance: falha fechada. Nenhum byte errado é aceito; o efeito é a publicação da imagem parar, e exige o servidor do GitLab servir arquivo malicioso.

**Conserto pedido:** recusar com `ValueError` tamanho negativo ou que passe do fim do tar; descomprimir com teto de tamanho (por exemplo `zlib.decompressobj` com `max_length`), tratando o excesso como falha de soma; e um controle no autoteste, vermelho antes, com o cabeçalho de tamanho negativo.

## O que passou

- Somas e assinaturas: nenhuma relaxada. O arquivo refeito só substitui o baixado quando bate com a soma forte do `.SRCINFO` assinado, e o `makepkg --verifysource` roda de novo. Nada é extraído para o disco, então caminho e link simbólico dentro do tar não têm efeito.
- coreutils: etiqueta assinada (`?signed`) e `b2sum` do arquivo gerado; gnulib: commit do gitlink da fonte principal conferida. Valem igual para o endereço reserva.
- libglvnd, contra o arquivo real do freedesktop: bate com o sha512 assinado como servido hoje; refeito sem o commit no nome da pasta continua batendo, e com o commit não bate.
- libedit: o arquivo de `deb.debian.org` foi baixado e confere com o `sha256` e o `b2sum` assinados pelo Arch.
- Autoteste do commit revisado: 52 controles, verde. Sem a troca de pasta e sem os endereços do coreutils: 4 falhas. Sem o endereço do Debian: 1 falha.
- `SOURCES.md` descreve os endereços reserva e a troca de pasta; o `MANIFESTO.txt` marca o arquivo refeito.

Não provado aqui: a cópia completa em contêiner, que só o CI roda.

---

# Verdict: review of PR 420, second addresses for the Arch image sources

Verdict in English: REJECTED (round 1 of 2, GL-12), covering `11f5adf9`.

The break, low severity: the tar rewrite reads bytes that just failed the signed checksum, with no bounds. A negative size field in a header makes `renomear_topo` loop without end and fill memory (measured: `MemoryError` under a 600 MiB cap), and `gzip.decompress` has no size cap. It fails closed: no wrong byte is accepted. Fix: raise `ValueError` for a negative or out-of-range size, decompress with a size cap, and add a red selftest control.

Everything else in the written criteria holds: no checksum or signature is relaxed, the second addresses are checked as strongly as the primary ones, the real libglvnd and Debian libedit files match the signed sums, and the selftest goes red without each fix.

Reviewer: security review agent, not an author of this code. Nothing was merged, tagged or published.
