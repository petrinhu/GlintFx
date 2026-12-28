# Revisão pós-mesclagem: FILE-UTF8, prova vermelha (PR 372)

**Status:** REPROVADO
**Data:** 26/12/2026
**Revisor:** agente de revisão, a pedido do main (ordem do líder de 26/12/2026, 23:49, "Revisar só esse ponto (Recomendado)")
**Objeto:** PR 372 (`w9c-caminho-longo-2512`), mesclado em `main` às 02:30 UTC de 26/12 (merge `f3341b5e`), head revisado `1bcc6c3f`
**Linha do TODO.md:** `FILE-UTF8` (não alterada nesta revisão)

## Critério (escrito antes da leitura da prova, não ampliado)

A prova adicionada mostra que cada teste de caminho longo falhava antes do conserto, pela razão certa, e é o que a terceira revisão pediu?

Referência da terceira revisão: decisão do líder de 25/12/2026, 18:10 (`docs/decisions/decisoes-autonomas-2026-12.md`, entrada de 18:10). Ela pediu "a falta da prova de que os testes novos falhavam antes, GL-20". A rodada 4 registrada no corpo do PR foi a resposta a esse pedido.

## Evidência lida

- Corpo do PR 372 (inclui a seção "Prova vermelha (GL-20), terceira revisão" e a seção "Saída real do vermelho e do verde (GL-20), rodada 4").
- Comentários e revisões formais do PR: nenhum. O veredito da terceira revisão só existe como registro no `decisoes-autonomas-2026-12.md`.
- Commits do PR: `5e0487a8`, `4c2069b4`, `415d1d61`, `b9ca38ab`, `0ceac76c`, `20381530`, `4e5a1fc3`, `0f619e82`, `1bcc6c3f` (e o merge `97ccbced`).
- Runs de CI do ramo (todos lidos pelo `gh`):
  - `51723094463` (`5e0487a8`): vermelho.
  - `51744625780` (`415d1d61`): vermelho em `Windows - estatico`, `Windows - Sanitizer (ASan)`, `Windows - Debug`. É o run que contém o vermelho pré-conserto.
  - `51759370367` (`0ceac76c`): vermelho por gate de contagem de texto, corrigido em `20381530`.
  - `51870147912` (`1bcc6c3f`, head mesclado): verde.
- Log do job `159971599726` (`Windows - estatico`, run `51744625780`), obtido pelo `gh run view --log-failed`.
- Código de `tests/asset_long_path_test.cpp` nos commits `415d1d61`, `b9ca38ab` e `1bcc6c3f`.
- Verificação de que o carregador era o mesmo antes do conserto: `git diff 5e0487a8^ 415d1d61 -- src/platform/asset include/glintfx/platform/asset` vazio. Logo, o run `51744625780` foi executado sobre o carregador de antes de qualquer conserto de caminho longo. O conserto de caminho longo (`win_open_read` com prefixo `\\?\`) entra em `0ceac76c`, que não é só um ajuste de nome reservado: o diff desse commit em `src/platform/asset/file_win.cpp` introduz a resolução de caminho longo.

## Resultado por teste de caminho longo

### Família A: `asset_long_path_test` (prova de vermelho antes do conserto)

| Teste (linha em `415d1d61`) | Protege | Vermelho antes do conserto | Razão | Veredito |
|---|---|---|---|---|
| `path_longer_than_260_chars_reads_exact_bytes` (217) | leitura de caminho absoluto acima de 260 | sim, run `51744625780` `result.has_value()` | falha de leitura do caminho longo, a razão esperada | OK |
| `relative_path_longer_than_260_chars_reads_exact_bytes` (241) | caminho relativo acima de 260 | sim, mesmo check | idem | OK |
| `long_path_with_slashes_dot_and_dotdot_reads_exact_bytes` (271) | barras, `.` e `..` | sim, mesmo check | idem | OK |
| `accented_long_path_reads_exact_bytes` (299) | acento no caminho longo | sim, mesmo check | idem | OK |
| `unc_long_path_reads_exact_bytes` (339) | caminho UNC longo | sim, mesmo check | idem (sonda administrativa presente, sem downgrade no run) | OK |
| `directory_long_path_is_invalid_argument` (374) | diretório com caminho longo | sim, `result.err().code() == invalid_argument` | código diferente do esperado antes do conserto | OK, o código de erro exato não foi impresso |
| `trailing_dot_reads_like_name_without_dot` (519) | ponto final no nome | sim, `result.has_value()` | idem ao primeiro grupo | OK |
| `long_cwd_relative_path_reads_exact_bytes` (T11) | caminho relativo com diretório atual longo | **não**: `DOWNGRADE T11` no run `51744625780`; `Skipped` nos jobs Windows de `51870147912` (estático, Debug, ASan) | nunca executou no Windows | **LACUNA G1** |
| `legacy_device_names_match_short_path_outcome` (480-497) | NUL e COM1.txt, versão original | sim, `long_outcome == short_outcome` (linha 497) | vermelho de uma versão que não existe mais | ver G2 |
| `legacy_device_name_nul_outcome_is_pinned` (533-562, versão final) | NUL e COM1.txt, versão final | **não** | valores fixados (`err:4:0` curto, `err:3:0` longo) foram medidos no próprio run pré-conserto `51744625780`; passa antes e depois do conserto. COM1.txt impresso e não fixado, sem execução de CI que o mostre | **LACUNA G2** |
| `device_namespace_spellings_are_refused_before_open` (adicionado em `b9ca38ab`) | GLOBALROOT, PhysicalDrive, `\\.\` | **não**: o run `51744625780` é de `415d1d61`, anterior a `b9ca38ab` | nunca viu vermelho | **LACUNA G3** |
| `missing_long_path_is_not_found` | caminho longo inexistente | declarado verde antes do conserto no corpo do PR | não é vermelho | **LACUNA G4** (declarada) |
| `verbatim_exact_prefix_long_path_is_read_on_windows_only` | prefixo `\\?\` exato | declarado verde antes do conserto | não é vermelho | **LACUNA G4** (declarada) |
| `forward_slash_verbatim_spelling_is_invalid_argument` | grafia `//?/` | declarado verde antes do conserto | não é vermelho | **LACUNA G4** (declarada) |
| `path_over_32767_units_fails_without_abort` | acima de 32767 unidades | declarado verde antes do conserto | não é vermelho | **LACUNA G4** (declarada) |

### Família B: rodada 4 (o que a rodada 4 realmente acrescentou)

A seção "Saída real do vermelho e do verde (GL-20), rodada 4" do corpo do PR cobre `app_failure_line_test`, `err_context_test` e `asset_file_refusal_test`, com cinco mutações temporárias. **Nenhum dos casos listados é de caminho longo.** Os nomes listados são de recusa de NUL, dois-pontos, rede, escape do texto e relatório de falha.

Por isso a prova adicionada pela rodada 4 não responde ao critério: ela não mostra nenhum teste de caminho longo falhando antes do conserto.

## Lacunas, exatas

- **G0 (a prova adicionada não cobre caminho longo).** A rodada 4 só traz prova para testes de recusa, escape e relatório. Nenhum dos 15 casos de `asset_long_path_test` aparece nela.
- **G1.** `long_cwd_relative_path_reads_exact_bytes` (T11) nunca rodou no Windows. No run pré-conserto `51744625780` está como `DOWNGRADE T11: runner refuses a long current directory`; nos jobs Windows de `51870147912` está como `Skipped`. Não há vermelho antes, nem verde depois. O caso não prova nada no Windows.
- **G2.** A versão final `legacy_device_name_nul_outcome_is_pinned` (`1bcc6c3f`, linhas 533-562) fixa `err:4:0` e `err:3:0`, que são os valores medidos no run pré-conserto `51744625780`. Ela passa antes do conserto. O vermelho que o corpo do PR cita (linha 497) é da versão antiga, de igualdade curto=longo, que foi trocada em `b9ca38ab`. COM1.txt é impresso, não fixado e não tem execução de CI que o mostre.
- **G3.** `device_namespace_spellings_are_refused_before_open` foi adicionado em `b9ca38ab`, depois do único run vermelho do ramo. Não tem vermelho em lugar nenhum.
- **G4 (declarada no corpo do PR).** Quatro casos de caminho longo estavam verdes antes do conserto: `missing_long_path_is_not_found`, `verbatim_exact_prefix_long_path_is_read_on_windows_only`, `forward_slash_verbatim_spelling_is_invalid_argument`, `path_over_32767_units_fails_without_abort`. O critério escrito pede que cada teste de caminho longo falhe antes. Se o líder aceitar esses quatro como testes de guarda (comportamento que já existia e não pode regredir), a decisão tem de ser dele e registrada por escrito. Esta revisão não a presume.

Pela razão certa: os oito vermelhos de Família A falharam no check da leitura ou no código de erro esperado, que é a razão do teste. Isso é aceito. O código exato de `directory_long_path_is_invalid_argument` não foi impresso e fica registrado como limite da prova.

## Fora do critério (registrado, não usado como motivo)

- COM1.txt sem valor fixado, como já dito em G2.
- A mutação 5 da rodada 4 (`copy_neutral` devolvendo `{0, false}` para qualquer texto) quebra mais do que o conserto. Como a rodada 4 admite que esse vermelho foi obtido depois de escrito o código, ele não é prova de "falhava antes". Isso é assunto da prova de escape, não de caminho longo.
- O erro próprio para nome longo continua em aberto, decisão do líder.
- O conserto de `prefix_out` (`1bcc6c3f`) é posterior à prova e não altera o critério.

## Recomendação (sem implementar, conforme a ordem)

Para aprovar, falta: (1) um run de CI, sobre o head atual, em que T11 saia de `Skipped` (com a precondição de caminho longo no runner) e passe, ou seja declarado como não provado no Windows; (2) para T14, um vermelho do teste final contra o carregador pré-conserto, ou a troca do teste por um que dependa do conserto; (3) um vermelho de `device_namespace_spellings_are_refused_before_open` contra o carregador sem a recusa; (4) decisão escrita do líder sobre G4. Nada disso foi feito aqui.

## Decisão

**REPROVADO.** A prova adicionada pela rodada 4 não mostra nenhum teste de caminho longo falhando antes do conserto. A prova de vermelho que existe, a do run `51744625780`, cobre oito dos quinze casos e tem as lacunas G1 a G4. A mesclagem de 26/12 aconteceu sem o veredito que a terceira revisão pedia.

Reversibilidade: esta revisão não altera código nem TODO.md; reverter o registro é apagar este arquivo. Nenhum merge foi feito.

---

## English summary

**Verdict: REPROVADO.** Criterion (written before reading the proof): does the added proof show each long-path test failing before the fix, for the right reason, and is it what the third review asked?

- The proof added in "rodada 4" (PR 372 body) covers only refusal, escape and failure-report tests (`app_failure_line_test`, `err_context_test`, `asset_file_refusal_test`). None is a long-path test (G0).
- The only pre-fix red for long-path tests is CI run 51744625780 on commit 415d1d61, which predates the loader fix (0ceac76c; the loader diff is empty up to 415d1d61). Eight cases failed there for the right reason (read check or expected error code).
- Gaps: G1, `long_cwd_relative_path_reads_exact_bytes` never ran on Windows (Skipped before and after the fix); G2, the final `legacy_device_name_nul_outcome_is_pinned` pins values measured on the pre-fix run, so it passes before the fix, and COM1.txt is never shown; G3, `device_namespace_spellings_are_refused_before_open` was added after the only red run and has no red; G4, four long-path tests were green before the fix (declared in the PR body) and need an explicit leader decision if they are to count as guards.
- No code, no TODO.md change, no merge. Fix work is not done here, per the leader's order.

---

## Acompanhamento das lacunas G1 a G3 (conserto, 26/12/2026 a 27/12/2026)

**Estado: PARCIAL. Os mutantes estão prontos e commitados localmente, mas NÃO foram empurrados nem rodaram no CI.** O hook de envio (L-78, "cannot verify the slice status of this change") recusou todo `git push` e até um `git ls-remote` no mesmo comando. Nada foi contornado. Sem o envio, não há run id nem linha de falha; as linhas abaixo são o que se espera, não o que foi medido.

- **G3 (mutante 1, `mut/utf8-1`, commit local `fcb2c003`, não empurrado).** Remove `path_names_device_namespace(path_view) ||` de `check_path_encoding` em `include/glintfx/platform/asset/file.hpp`. Vermelho esperado: `device_namespace_spellings_are_refused_before_open` em `tests/asset_long_path_test.cpp`, check da linha 469 (`invalid_argument`), no primeiro espelho `\\?\GLOBALROOT`, porque `GLINTFX_CHECK` lança na primeira falha, então `\\?\PhysicalDrive0` nem chega a ser aberto. Risco registrado: se o GLOBALROOT abrir de verdade no runner, o teste pode travar em vez de ficar vermelho limpo.
- **G2 (mutante 2, `mut/utf8-2`, commit local `0a2a7778`, não empurrado).** Desliga a exclusão de nome legado (`last_component_is_reserved`) em `src/platform/asset/file_win.cpp`, para que `NUL` longo receba o prefixo `\\?\`. Vermelho esperado: `legacy_device_name_nul_outcome_is_pinned`, linha 559 (`nul_long_outcome == "err:3:0"`), se o dispositivo for aberto ou recusado com outro código. Se sair `err:3:0` de novo, o teste não depende da exclusão, e isso vira achado. O teste em si não foi trocado: a pinagem `err:3:0` já exige o comportamento do conserto. Não se escolheu erro novo para nome longo (decisão do líder).
- **G1 (T11, `long_cwd_relative_path_reads_exact_bytes`).** Não foi feito conserto de CI nem registro do Windows (exigiria `LongPathsEnabled` e manifesto `longPathAware`, mudança de CI que a GL-04 não permite no meio da onda sem decisão do líder). Proposta de **exceção de paridade**, a ratificar pelo líder: no Windows, T11 fica declarado como **não provado**, pelo `DOWNGRADE` já existente, que o CTest conta como skip. Não se aprova sozinho.
- **G4:** intocado, decisão do líder.

Próximo passo, depois do envio liberado: empurrar `mut/utf8-1` e `mut/utf8-2`, disparar `gh workflow run ci.yml --ref mut/utf8-<n>` (o `ci.yml` tem `workflow_dispatch`, com `fail-fast` falso fora de `pull_request`), anotar run id e linha de falha aqui.

---

## Registro dos mutantes 1 e 2 (medido no CI em 27/12/2026, gravado em 28/12/2026)

**Este registro substitui o "Estado: PARCIAL" do acompanhamento acima.** Os dois ramos foram empurrados e rodaram no CI às 00:23 de 27/12. Este texto guarda o diff completo de cada mutante. Assim, os ramos remotos `mut/utf8-1` e `mut/utf8-2` podem ser apagados sem perder o conteúdo. O líder aprovou a remoção em 28/12 ("Apagar os três (Recomendado)"). Nenhum dos dois ramos tem `refs/pull`. Fonte do resultado: o registro de decisões do PR 406 (`docs/decisions/decisoes-autonomas-2026-12.md`, seção "Os mutantes do FILE-UTF8 no servidor"), conferido de novo em 28/12 pelo `gh run view` e pelos logs dos jobs.

| Mutante | Ramo | Commit | Pai | Run do CI | Lacuna | Resultado medido |
|---|---|---|---|---|---|---|
| 1 | `mut/utf8-1` | `fcb2c003630e17524cd81f623563cc1bed2d97df` | `be935b88` | `52050180172` | G3 | **morto**: no Windows, só o caso previsto falhou |
| 2 | `mut/utf8-2` | `0a2a7778cde5b5199cd625b4dfb554b185f1d35c` | `be935b88` | `52050183486` | G2 | **sobreviveu**: todos os jobs do Windows ficaram verdes |

### Mutante 1: recusa de namespace de dispositivo retirada (lacuna G3)

**O que devia provar.** O caso `device_namespace_spellings_are_refused_before_open` depende da recusa feita por `check_path_encoding`. Sem a recusa, ele tem de ficar vermelho na linha 469 (`invalid_argument`), no primeiro nome, `\\?\GLOBALROOT`.

Diff (`git diff be935b88 fcb2c003`):

```diff
diff --git a/include/glintfx/platform/asset/file.hpp b/include/glintfx/platform/asset/file.hpp
index 31fc872a..d7bb8a62 100644
--- a/include/glintfx/platform/asset/file.hpp
+++ b/include/glintfx/platform/asset/file.hpp
@@ -406,9 +406,8 @@ struct unc_parts {
     }
     if constexpr (k_path_must_be_utf8) {
         const bool refused_network = !allow_network_paths && path_names_network_share(path_view);
-        if (!glintfx::gltfx_utf8_is_valid(path_view) || path_names_device_namespace(path_view) ||
-            path_names_named_pipe_channel(path_view) || unc_name_is_malformed(path_view) ||
-            refused_network) {
+        if (!glintfx::gltfx_utf8_is_valid(path_view) || path_names_named_pipe_channel(path_view) ||
+            unc_name_is_malformed(path_view) || refused_network) {
             return gltfx_rslt<void>::err(
                 gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("path"));
         }
```

**Resultado medido (run `52050180172`).** Quatro jobs de teste do Windows reprovaram: compartilhado, estático, ASan e Debug. Em cada um, o único teste que falhou foi o previsto, o #62 do ctest: 1 de 654, 1 de 654, 1 de 397 e 1 de 629. Linha do log:

```text
62/654 Test  #62: asset_long_path_device_namespace_spellings_are_refused_before_open ........***Failed    0.03 sec
D:\a\GlintFx\GlintFx\tests\asset_long_path_test.cpp:469: failed: result.err().code() == glintfx::gltfx_err_code::invalid_argument
```

Outros cinco jobs ficaram vermelhos, mas nenhum tem teste falho. São falhas de ambiente: o lock do Fedora, o repositório do CachyOS e o Gitleaks, que também falharam na run do mutante 2; o Arch estático, no download dos pacotes; e a paridade, que acusou testes faltando no Arch. Esses cinco não contam como prova do mutante.

**Efeito sobre G3:** o caso tem agora vermelho no CI, pela razão certa. Os logs dos jobs ficam fora do git, em `.trabalho/w9/mut-utf8-1/`.

### Mutante 2: exclusão de nome legado de dispositivo desligada (lacuna G2)

**O que devia provar.** O caso `legacy_device_name_nul_outcome_is_pinned` fixa `err:3:0` para `NUL` em caminho longo. Se depender da exclusão de nome legado (`last_component_is_reserved`), ele tem de ficar vermelho na linha 559 quando a exclusão sai. A previsão escrita antes dizia: "Se sair `err:3:0` de novo, o teste não depende da exclusão, e isso vira achado."

Diff (`git diff be935b88 0a2a7778`):

```diff
diff --git a/src/platform/asset/file_win.cpp b/src/platform/asset/file_win.cpp
index bdc0acf9..438fc4f1 100644
--- a/src/platform/asset/file_win.cpp
+++ b/src/platform/asset/file_win.cpp
@@ -296,7 +296,7 @@ struct prefix_out {
     }
 
     // A legacy device name keeps the caller's own spelling: open_path stays the original path.
-    if (last_component_is_reserved(full.get(), length)) {
+    if (last_component_is_reserved(full.get(), length) && length == 0) {
         return true;
     }
 
```

**Resultado medido (run `52050183486`).** Todos os jobs do Windows ficaram verdes. No job `Windows - estatico`, o #65 passou e a suíte deu 654 de 654:

```text
65/654 Test  #65: asset_long_path_legacy_device_name_nul_outcome_is_pinned ..................   Passed    0.01 sec
100% tests passed, 0 tests failed out of 654
```

A run ficou vermelha só no lock do Fedora, no repositório do CachyOS e no Gitleaks, as mesmas falhas de ambiente da run do mutante 1.

**Efeito sobre G2: a lacuna continua aberta.** No Windows, o teste fixado não percebe que a exclusão de nome legado foi retirada. Ele passa com o mutante e sem o mutante. O próximo passo é fazer o teste depender da exclusão e rodar o mutante 2 de novo. O diff acima serve para recriar o mutante. Enquanto G2 não fechar, `FILE-UTF8` não pode ser marcado como concluído (G1 também continua aberta).

### English summary

- Mutant 1 (`mut/utf8-1`, `fcb2c003`, parent `be935b88`, CI run `52050180172`, gap G3) removes `path_names_device_namespace(path_view)` from `check_path_encoding`. It was killed: on Windows (shared, static, ASan, Debug), the only failing test was the expected one, #62, at `asset_long_path_test.cpp:469`. The other red jobs failed for environment reasons, not tests.
- Mutant 2 (`mut/utf8-2`, `0a2a7778`, parent `be935b88`, CI run `52050183486`, gap G2) disables the legacy device-name exclusion in `file_win.cpp`. It survived: every Windows job was green, and #65 `legacy_device_name_nul_outcome_is_pinned` passed (654 of 654). The pinned test does not depend on the exclusion, so G2 stays open.
- The full diffs are kept above, so the remote branches can be deleted (the leader approved this on 28/12) without losing their content.

---

## Segunda tentativa na lacuna G2 (28/12/2026): o mutante sobreviveu de novo

O caso `legacy_device_name_nul_outcome_is_pinned` passou a criar, no Windows, um arquivo real chamado `NUL` no diretório longo, pela forma `\\?\` (commit `bc0d6dc7`). O mesmo mutante 2, aplicado sobre esse commit (ramo `mut/utf8-2b`, commit `57f54545`), rodou no CI, run `52391076981`, trabalho `Mutante Windows (disparo parcial)`:

```text
1/1 Test #65: asset_long_path_legacy_device_name_nul_outcome_is_pinned ...   Passed    0.01 sec
```

Diff do mutante, igual ao do mutante 2:

```diff
-    if (last_component_is_reserved(full.get(), length)) {
+    if (last_component_is_reserved(full.get(), length) && length == 0) {
```

**Efeito: a lacuna G2 continua aberta.** O arquivo real não faz o caso depender da exclusão. Inferência pela leitura do código, não medida: `GetFullPathNameW` já converte `...\NUL` em `\\.\NUL`, forma que `prefix_drive` e `prefix_unc` não prefixam, então para o nome `NUL` a exclusão não muda o resultado. O próximo passo é procurar um nome que a lista de reservados recusa e o sistema não converte (candidato a medir: `COM1.txt`). O caso fica com o arquivo real, como guarda de que o caminho longo não lê esse arquivo.

## English summary of the second attempt

The `NUL` case now creates a real file named `NUL` in the long directory, and mutant 2 survived again (CI run `52391076981`, mutant commit `57f54545`). Gap G2 stays open. Inference from reading the code, not measured: `GetFullPathNameW` already turns `...\NUL` into `\\.\NUL`, which is never prefixed, so the exclusion changes nothing for that name.

---

## Lacuna G1 (28/12/2026): suporte a caminho longo ligado no CI do Windows

Decisão do líder (D-WP1-0637). O caso `long_cwd_relative_path_reads_exact_bytes` passa a rodar em um executável próprio, `asset_long_path_cwd_test`, com o manifesto `longPathAware`; o `prep.ps1` liga `LongPathsEnabled`, e no CI uma recusa de entrar na pasta longa reprova em vez de pular. Os outros casos continuam sem o manifesto.

**Limite, por inferência e não medido:** num processo com o manifesto, o Windows aceita o caminho longo sem o prefixo que o leitor acrescenta. O caso prova que o leitor lê um nome relativo estando numa pasta longa, não que o prefixo é o que faz isso funcionar. O mutante que mostra que o caso morde recusa todo caminho resolvido acima de `MAX_PATH`; o run dele é anotado no PR.

## English summary of gap G1

The long current directory case now runs from its own opted-in executable, with long paths enabled on the Windows CI. By inference, not measured: in an opted-in process it does not prove that the loader's prefix is what makes the read work.
