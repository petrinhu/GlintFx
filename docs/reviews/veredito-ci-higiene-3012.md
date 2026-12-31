# Veredito: revisão do PR 436, higiene do CI e testes do leitor XKB

Commit revisado: bfe103b977fe8b67de695085c5f7ace6703f9a87

Veredito: APROVADO

Revisão do main (a revisão é do main desde 29/12). Este arquivo só grava o parecer dele.

## O que o main conferiu

1. Leu o diff inteiro, sete arquivos.
2. A busca de segredo saiu do `ci.yml` para `tools/ci/gitleaks_varredura.py`. Um autoteste com o gitleaks de verdade planta um segredo falso num commit de mescla e exige a reprovação.
3. A busca roda também na etiqueta de versão. O trabalho `gitleaks` perdeu o `if:`, e o `final` passou a pedi-lo na etiqueta.
4. Exceção aceita ao piso da GL-40: zero commits lidos só passa quando o git confirma que a faixa não acrescenta nenhuma linha.
5. Entram três testes do leitor XKB: hexadecimal com `0X`, DEL dentro do nome de tecla e erro de comentário sem fim que se repete. Segundo o main, cada um ficou vermelho sob a sabotagem própria. A prova é dele e não está neste arquivo.
6. A execução completa `52832646900` saiu verde no `9f2c9876`.

## Medido nos logs dessa execução

- Trabalho `Gitleaks (scan de segredo)`, job `163546085461`, gitleaks 8.30.1. O autoteste real imprimiu `os 8 controles OK`. Depois, a varredura do PR leu a faixa `ecbdc89d..9f2c9876`, com 4 commits. O gitleaks contou 3, porque a mescla sem conflito não acrescenta linha, e não achou nada.
- `gitleaks_varredura_selftest`, `ci_camadas_selftest` e `ci_camadas_ci_yml_test` passaram no Fedora compartilhado e no Windows compartilhado. `xkb_lexer_test` passou no Fedora e no Windows, nos modos compartilhado e estático.

## Depois do commit da execução

O único commit depois do `9f2c9876` é o `bfe103b9`, que muda só uma linha do `TODO.md`. Ele marca `CI-SEGREDOS-EM-MERGE-SELFTEST` como concluído, com a execução citada. Não toca código nem CI.

A linha da busca na etiqueta continua aberta. Esta execução foi de PR, e só uma etiqueta enviada de verdade prova que a busca roda nela.

## Incidente na execução do veredito (30/12/2026)

- Execução `52840277570`, tentativa 1: o trabalho `Windows - compartilhado`, job `163572039198`, falhou no passo dos testes com a anotação `The hosted runner lost communication with the server`.
- Tentativa 2, por `rerun --failed`: o `rerun_guard` recusou, com `falha nao classificavel`.
- O mesmo código já tinha passado inteiro na execução `52832646900`.
- A causa da perda de comunicação não é conhecida.
- O líder escolheu uma execução nova, a deste commit. O `rerun_guard` fica como está. Se travar de novo, o teste é investigado antes de qualquer outra tentativa.

---

# Verdict: review of PR 436, CI hygiene and XKB reader tests

APPROVED, on the commit named above. The review is the main thread's; this file only records it.

The main thread read the whole diff, seven files. The secret scan moved into `tools/ci/gitleaks_varredura.py`. A real self-test plants a fake secret in a merge commit and requires the scan to fail. The scan now also runs on version tags.

One exception to the GL-40 floor is accepted: zero commits read passes only when git confirms the range adds no line.

Three XKB reader tests were added. The main thread reports that each one failed under its own sabotage; that proof is the main thread's, not this file's. Full run `52832646900` is green on `9f2c9876`. In it, job `163546085461` printed `os 8 controles OK`.

The only later commit, `bfe103b9`, changes one `TODO.md` row and nothing else. The tag-scan row stays open until a real tag push runs the scan.

Incident on 30/12/2026: in run `52840277570`, attempt 1, job `163572039198` (`Windows - compartilhado`) failed during the tests step with the annotation `The hosted runner lost communication with the server`. Attempt 2 (`rerun --failed`) was refused by `rerun_guard` (`falha nao classificavel`). The same code had passed in full in run `52832646900`. The cause of the lost communication is not known. The leader chose a new run, the one for this commit; `rerun_guard` stays as it is, and if the job hangs again the test is investigated before any other attempt.
