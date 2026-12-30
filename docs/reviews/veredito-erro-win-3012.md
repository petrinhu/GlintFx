# Veredito: revisão do PR 435, o código do Windows na leitura de arquivo que falha

Commit revisado: d8955841726e8787e839a0b4824a41d47571b990

Veredito: APROVADO

Revisão feita pelo main, por fala do líder em 29/12. Ramo `w9c-erro-win-3012`, de `b8e25866` até o commit revisado.

## Conferido

- Diff lido inteiro: seis arquivos (`CHANGELOG.md`, `docs/wiki/API-PNG.md`, `include/glintfx/platform/asset/file.hpp`, `src/core/text/utf8.cpp`, `tests/CMakeLists.txt` e `tests/asset_file_os_code_test.cpp`).
- Vermelho antes do conserto (GL-20): no run 52804293635, só com o teste, `asset_file_os_code_test` falhou nos quatro trabalhos do Windows que rodam a suíte (compartilhado, estático, Debug e ASan). Verde depois do conserto no run 52811938484, sobre `2dd2e13e`: 32 trabalhos com sucesso e 7 pulados.
- O conserto: no Windows, `os_error_code()` passa a levar o `GetLastError()`; o `errno` só classifica a falha (`not_found`, `invalid_argument`, `io_failure`). No POSIX nada muda: o código levado é o próprio `errno`.
- Os textos 05 (comentário de `src/core/text/utf8.cpp` sobre a posição informada na recusa) e 07 (caminhos longos no Windows, no cabeçalho e na wiki). O texto 07 publica o contrato que o líder aprovou em 25/12/2026.
- A outra falha do run vermelho, `input_keyboard_test`, caso `a_short_tap_is_counted_and_not_down`, no contêiner ASan, não tem relação com este ramo e está em investigação separada.
- O commit revisado só muda a linha do `TODO.md` que fecha o item do caminho UTF-8, com os quatro critérios conferidos contra o servidor.

## O que este veredito não prova

- Nada foi compilado nem executado localmente. A entrada no principal depende do CI verde no commit de cabeça (GL-50).

---

# Verdict: review of PR 435, the Windows code of a failed file read

APPROVED on the commit named above. Review by the main thread. The six-file diff was read in full. The new test was seen red on Windows in run 52804293635 (`asset_file_os_code_test`, in the four Windows jobs that run the suite: shared, static, Debug and ASan) and green in run 52811938484. On Windows, `os_error_code()` now carries `GetLastError()`, and `errno` only classifies the failure; POSIX is unchanged. Texts 05 and 07 were checked, and 07 was approved by the leader on 25/12/2026. The only other failure in the red run, `input_keyboard_test` `a_short_tap_is_counted_and_not_down` in the ASan container, is unrelated to this branch and under separate investigation. Nothing was built locally: a green server CI on the head commit stays mandatory before merging (GL-50).
