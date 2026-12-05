# Guia Completo de Testes, Qualidade e Auditoria


---

> Documento instrucional para qualquer agente de IA ou engenheiro executar a suíte
> completa de verificação em projetos **C · C++ · Python · Rust · Node.js/TypeScript**.
> As seções T1-T12 e A1-A10 cobrem C/C++. As seções T13-T15 e A11-A13 cobrem os demais stacks.
> Adapte os caminhos e nomes de módulos conforme o projeto alvo.
>
> **GlintFx (poda de 22/08/2026):** este projeto não usa Qt, SQL, PHP nem web  -  ver `GODS_LAWS.md` GL-07 (dependência zero) e GL-24 (lista do que foi descartado por inaplicável). As trilhas Python/Rust/Node/TS de T15 são referência genérica deste manual compartilhado; GlintFx só usa a trilha C++.

---

## Índice

1. [T1  -  Testes Unitários](#t1-----testes-unitários)
2. [T2  -  Análise Estática](#t2-----análise-estática)
3. [T3  -  Fuzzing de Inputs](#t3-----fuzzing-de-inputs)
4. [T4  -  Análise Dinâmica de Memória](#t4-----análise-dinâmica-de-memória)
5. [T8  -  Verificação de Secrets](#t8-----verificação-de-secrets)
6. [T14  -  Integração (Sandbox)](#t14-----integração-sandbox)
7. [T15  -  Pré-CI · Espelhar CI Localmente](#t15-----pré-ci--espelhar-ci-localmente)
8. [A2  -  Auditoria de Arquitetura e Camadas](#a2-----auditoria-de-arquitetura-e-camadas)
9. [A10  -  Relatório Final de Auditoria](#a10-----relatório-final-de-auditoria)

> **Índice corrigido em 22/08/2026 (achado da revisão contra a árvore).** Este índice tinha 24 entradas e as 24 estavam mortas: 9 seções tinham corpo (T1, T2, T4, T8, T10, T12, T14, T15, A2, A3, A10, sendo T10/T12 já removidas pela poda anterior) e 15 apontavam para nada; e das 9 com corpo, o próprio link estava errado por descasamento de slug (`## T1  -  Testes Unitários`, com espaço duplo dos dois lados do hífen, gera `t1-----testes-unitários` - cinco hífens, um por espaço mais o próprio hífen - e o índice escrevia só dois). Verificado gerando o slug real de cada cabeçalho com a biblioteca `github-slugger` (a mesma usada pelo ecossistema de ferramentas que replicam o GitHub) e comparando contra cada link do índice; zero mortas depois desta correção.
>
> **Removidas por não terem corpo, sem virar seção nova** (regra: âncora sem conteúdo sai do índice; conteúdo não se escreve de cabeça): item "Pré-requisitos e Instalação", T5 e T12 (dependência zero, `GODS_LAWS.md` GL-07), T10 (sem SQL/banco no projeto), T6 (Teste de APIs, título herdado do template REST/HTTP já podado), T7 (Scanning de Binário, sem escopo definido aqui), T9 e T11 (Teste de Rede / Fuzzing de Protocolos de Rede, GlintFx não tem rede própria), "Classificação de Problemas" e "Formato de Patch" (sem corpo; a classificação de achado deste projeto já é normativa em `AUDITORIAS.md`, CRÍTICO/IMPORTANTE/COSMÉTICO). A1 e A4-A9 saem pelo mesmo motivo (sem corpo) e por precedente já registrado em GL-24 (`GODS_LAWS.md`): a lei só torna A2 e A10 normativos a partir deste manual, o resto do dossiê de auditoria mora em `AUDITORIAS.md`.
>
> **Registrado sem virar seção, por pedido explícito (procedimento real que falta, não gap silencioso):** T3, Fuzzing de Inputs, nunca teve corpo neste manual, mas este projeto tem quatro parsers próprios que leem entrada não confiável e são candidato natural a fuzzing - XKB (`GODS_LAWS.md` GL-06), RCSS (GL-28), formato de mapa (GL-30) e o decode de PNG (GL-07). O decode de PNG e o inflate já têm alvo e procedimento, na seção T3 abaixo; os três outros parsers continuam candidatos sem alvo.
>
> **`A3  -  UI/UX e Acessibilidade` removida por incoerência com `CONTRACT.md`, achado da revisão.** `CONTRACT.md` já removeu a seção equivalente ("UI/UX Guidelines") por decisão registrada em `GODS_LAWS.md` GL-24: "é manual de aplicação com formulário, não de biblioteca". A `A3` testava exatamente o mesmo domínio (contraste, navegação por teclado, "boas práticas" de UI/UX de aplicação) - o mesmo julgamento se aplica: GlintFx não tem tela de formulário nem paleta de cor própria para auditar; quem constrói UI com RCSS por cima da lib é o consumidor, e a paleta/contraste dele é dele, não da biblioteca (`GODS_LAWS.md` LEI ZERO, GL-02). Isto estende um julgamento já feito pelo líder ao gêmeo deste manual; não é decisão nova. Se o líder discordar, é reversível: basta reintroduzir a seção em ambos os manuais.
>
> **T13 e A11-A13**, citados na introdução deste documento, continuam sem existir em lugar nenhum - gap pré-existente da introdução (linha 8), não específico de Qt/SQL/PHP/web, fora do escopo desta correção.

---

## T1  -  Testes Unitários

**Objetivo:** verificar que cada módulo se comporta conforme especificado de forma isolada.

**Ferramenta:** harness de teste próprio (`tests/harness/`, macro `GLINTFX_TEST`), executado via `ctest`  -  `GODS_LAWS.md` GL-07 (dependência zero) exclui Catch2, GoogleTest e QtTest.

**Critério de aprovação:** 0 falhas. Sem meta numérica de cobertura (`GODS_LAWS.md` GL-24, que descarta pelo nome o piso de 70% deste T1: com TDD estrito, GL-20, todo código de comportamento nasce de um teste que falhou antes de existir, então cobertura é consequência do processo, não alvo perseguido à parte).

---

## T2  -  Análise Estática

**Objetivo:** detectar bugs, má práticas e problemas de segurança sem executar o código.

**Ferramentas:** `cppcheck` + `clang-tidy`.

> **Estado real (22/08/2026):** nenhuma das duas roda no CI ainda. Medido no `.github/workflows/ci.yml` pela sessão que escreveu `AUDITORIAS.md`; nenhuma das duas strings aparece lá. Entra pelo item `FUND-4` do `TODO.md` (`preci.sh` espelho do CI + job de sanitizer), hoje ⏳ Pendente.

---

## T3  -  Fuzzing de Inputs

**O que é.** Fuzzing guiado por cobertura (libFuzzer, clang) sobre os leitores que tocam entrada não confiável. Hoje existe um: o leitor de PNG e o inflate interno, em `tests/fuzz/` (IMG-FUZZ, D-WP1-0227). Os outros parsers do projeto (XKB, GL-06; RCSS, GL-28; formato de mapa, GL-30) continuam **candidatos**, sem alvo ainda.

**Onde roda.** **Só no servidor de CI**, no job `fuzz` de `.github/workflows/ci.yml`, na mesma imagem por digest e no mesmo lock do job `clang`. Nesta máquina a única execução permitida é o replay do corpus uma vez (`-runs=0`), que prova que as sementes passam e que o alvo compila; **fuzzing de verdade nesta máquina não roda** (GL-09). Build: `cmake -DGLINTFX_FUZZ=ON -DCMAKE_CXX_COMPILER=clang++ -DBUILD_SHARED_LIBS=OFF -DGLINTFX_SANITIZE=fuzzer-no-link,address,undefined`; alvos `png_fuzz`, `inflate_fuzz` e o gerador `png_fuzz_seed_writer`.

**O que cada alvo verifica.**
- `png_fuzz`: todo leitor público do PNG sobre os mesmos bytes (`read_info`, `read_color`, `read_text`, `decode_sizes`, `decode`, `texture_view`), com `verify_checksums` ligado e desligado. Uma recusa fora da lista de pares permitidos, uma recusa com offset além do arquivo, uma divergência entre leitores (P-92) ou uma decodificação recusada de modo diferente de `decode_sizes` quebram uma regra e fazem o alvo abortar com `__builtin_trap()`. Leitura fora do buffer é com o AddressSanitizer, que vê a entrada copiada num buffer do tamanho exato.
- `inflate_fuzz`: o inflate com teto de saída de 65536 bytes, como no teste do kit; o veredito é um dos estados do inflate, nada é escrito nem consumido além dos buffers, e o trabalho fica dentro do teto geral da D-WP1-0061.

**Orçamento.** Por número de execuções, não por tempo: `-runs=N` por alvo, com `-seed=<número da run>` impresso no log, `-max_len` igual a duas vezes o maior arquivo do kit, e `-rss_limit_mb=2048`. O job reprova se `execucoes` ficar abaixo de `N` (hoje 200000, mantido depois da medida do primeiro verde do job no servidor; o id desse run e o tempo que ele mediu ficam no comentário do job). O teto de tempo do job é `timeout-minutes`, da classe `compilacao` (40 min).

**Sementes.** Nenhum corpus binário é versionado. O `png_fuzz_seed_writer` grava, numa pasta temporária do job, cada fixture dos kits de texto (`tests/fixtures/png_decode/` e `tests/fixtures/inflate/`) como arquivo. Ele imprime `sementes_png=<n> sementes_inflate=<n>` e reprova com zero.

**Como reproduzir um crash achado.** O job sobe os crashes como artefato `fuzz-crashes` (retenção de 7 dias). Baixe-o e rode, no mesmo commit, `build-fuzz/tests/fuzz/png_fuzz <arquivo-do-crash>` (ou `inflate_fuzz`); o ASan imprime o arquivo e a linha. Com o mesmo `-seed` e o mesmo `-max_len`, o run se repete.

**Como um crash vira fixture de texto.** Nunca se versiona o binário do crash. Ele vira um caso do gerador do kit (`tests/tools/hostile_kit_generate.py`), como bytes escritos em texto, numa fatia própria, com a regra que ele quebrou nomeada. Só então entra como regressão.

**Defeito plantado (o que está provado).** O patch `tests/fuzz/planted_defect.patch` mexe só no CRC do IEND de `src/image/png_frame.cpp` e só numa cópia do código, nunca na árvore. **Medido só nesta máquina**, no replay do corpus de sementes com `-runs=0`: sem o patch, o replay dá rc 0; com o patch, dá `ERROR: AddressSanitizer: heap-buffer-overflow` em `png_frame.cpp` e rc diferente de zero. **O que o job `fuzz` confere no servidor, a cada run, é a prova diferencial:** numa cópia com o patch, o `png_fuzz` roda sobre as sementes, com orçamento pequeno, e tem de sair com rc diferente de zero, com `ERROR: AddressSanitizer: heap-buffer-overflow` no log e com a entrada do crash gravada; essa entrada roda de novo duas vezes em cada binário e tem de dar rc diferente de zero e o mesmo erro do ASan na cópia com o patch, e rc 0 no binário sem ele. O job não confere o arquivo nem a linha do defeito: o contêiner do CI não tem `llvm-symbolizer`, e o relatório do ASan sai só com endereços. **O que essa prova não mostra:** ela só mostra que o defeito é alcançado pelo corpus e que o ASan o vê. Não mede que a busca do libFuzzer, a partir de mutações, acharia o defeito sozinha; isso fica como dívida até uma medição do servidor.

## T4  -  Análise Dinâmica de Memória

**Objetivo:** detectar vazamentos de memória, acessos inválidos e comportamento indefinido em runtime.

**Ferramentas:** AddressSanitizer (ASan) + UndefinedBehaviorSanitizer (UBSan).

> **Estado real (22/08/2026):** o job de sanitizer ainda não existe no `.github/workflows/ci.yml`. Mesma medição e mesma dependência do T2: item `FUND-4` do `TODO.md`, hoje ⏳ Pendente.

---

## T8  -  Verificação de Secrets

**Objetivo:** garantir que nenhuma credencial, token ou chave privada foi commitada no repositório.

**Ferramentas:** `gitleaks` + `trufflehog`.

> **Estado real (22/08/2026):** nenhuma das duas roda no CI ainda (mesma medição do T2/T4 contra `.github/workflows/ci.yml`). `GODS_LAWS.md` GL-23 já adota `gitleaks` como portão do CI; falta implementar. Depende do item `FUND-4` do `TODO.md`, hoje ⏳ Pendente. Lembrete da própria GL-23: `gitleaks` não pega nome de projeto e, por padrão, olha a árvore e não o histórico. Para dado sensível em repo público a verificação é `git log --all -p | grep -ci <termo>`, nunca `git grep`.

---

## T14  -  Integração (Sandbox)

**Objetivo:** Validação fim-a-fim contra fontes de verdade (Dumps binários).

---

## T15  -  Pré-CI · Espelhar CI Localmente

**Objetivo:** rodar a MESMA suíte que o CI roda, antes de push/tag, evitando ciclo "push, esperar 8 min, falhar, corrigir". Funciona em qualquer stack porque os comandos do CI são exatamente os mesmos comandos locais.

> **Escopo de uso:** Rodar APENAS como pré-flight antes de `git push` que dispara CI/release. NÃO substituem o CI remoto e NÃO devem ser usados como gate único de envio final: o envio definitivo do projeto SEMPRE passa pelo CI no servidor (fonte de verdade). Pré-CI local antecipa falhas óbvias para reduzir ida-volta; CI remoto valida que o build é reprodutível fora da máquina do dev. 

### T15.0  Instalar ferramentas necessárias

Cada stack exige um conjunto de ferramentas para os testes T15.X. Instale antes do primeiro uso; depois apenas atualizar quando precisar.
Rode o job pesado (por exemplo build com ASan) dentro do próprio container de CI, capado em teto de RAM e em paralelismo de compilação (`-j`). **Os valores de teto de RAM e de `-j` para este projeto são decisão do líder, ainda não tomada** - não invente um número; pergunte antes de fixar o primeiro container.

O primeiro step do job pesado é um **gate de memória disponível**: lê `MemAvailable`, espera em `sleep` até atingir um piso configurável por variável de ambiente (o piso é a mesma decisão pendente acima), com um **timeout** que evita travar a fila indefinidamente (o valor do timeout também é decisão do líder, ainda não tomada).

O gate MUST ter um **autoteste que não espera 45 minutos para provar que funciona**: um gate cuja única prova é rodar em produção não tem prova. O autoteste injeta um `MemAvailable` falso e demonstra os três caminhos possíveis: piso já satisfeito (sai na hora), piso nunca satisfeito (estoura o timeout e falha), piso satisfeito depois de N leituras (reporta quanto tempo esperou).

O gate MUST emitir **progresso legível a cada leitura**: um step mudo por dezenas de minutos parece travado, e alguém mata a fila achando que enguiçou.

O gate MUST ter **defaults que funcionam sem nenhuma variável de ambiente definida**: se os números vivessem só no YAML do CI, rodar o script à mão daria comportamento diferente do CI, e a ferramenta mentiria sobre si mesma.

**Antes de fixar os números de RAM, `-j` e timeout para o GlintFx**, pergunte ao líder via `AskUserQuestion`, sem painel lateral, apresentando a primeira opção como a mais recomendada, com "(Recomendada)" no fim do rótulo dela.

**Python (uv):**
```bash
# uv (gerenciador único; instala todo o resto via uv sync)
curl -LsSf https://astral.sh/uv/install.sh | sh
# Dentro do projeto: ruff, mypy, pytest, bandit, import-linter, coverage
# vêm de [project.optional-dependencies].dev e instalam com:
uv sync --extra dev
```

**C++:**
```bash
# Fedora
sudo dnf install cmake ninja-build clang clang-tools-extra cppcheck
# Debian/Ubuntu
sudo apt install cmake ninja-build clang clang-tidy clang-format cppcheck
```

**Rust:**
```bash
# Toolchain
curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh
# Componentes
rustup component add rustfmt clippy
cargo install cargo-audit
```

**Node/TypeScript:**
```bash
# Node 20+ (LTS)
curl -fsSL https://deb.nodesource.com/setup_20.x | sudo -E bash -
sudo apt install nodejs
# Gerenciador de pacotes preferido (pnpm)
npm install -g pnpm
# Dentro do projeto: deps vêm de devDependencies
pnpm install
```

**Container-level (qualquer stack):**
```bash
# Fedora
sudo dnf install docker
sudo systemctl enable --now docker
sudo usermod -aG docker "$USER"  # relogar depois
# Debian/Ubuntu
sudo apt install docker.io
```

**Dois níveis de espelhamento:**

1. **Host-level (rápido).** Executar binário a binário no host. Idêntico ao CI exceto pelo OS subjacente (libs do sistema). Cobre 90 % das falhas de CI: lint, type-check, testes, contratos, security scan, build.
2. **Container-level (lento, idêntico).** Rodar a imagem Docker que o CI usa via `act` (GitHub Actions) ou `docker run` direto. Necessário quando se suspeita de deps de SO (ex.: PySide6 + libGL).

### T15.1  Python (uv + pyproject)

Crie `scripts/preci.sh` na raiz do repo, modelo abaixo. Rode `./scripts/preci.sh` antes de `git push`.

```bash
#!/usr/bin/env bash
set -euo pipefail

echo "== ruff check =="
uv run ruff check src/ tests/

echo "== ruff format check =="
uv run ruff format --check src/ tests/

echo "== mypy strict =="
uv run mypy src/

echo "== import-linter (hex/clean arch) =="
uv run lint-imports

echo "== bandit (high+) =="
uv run bandit -r src/ -c bandit.yaml --severity-level medium

echo "== pytest unit =="
uv run pytest -m unit -q --no-cov

echo "== build wheel + sdist =="
uv build

echo "ALL GREEN"
```

Replicar em container (1:1 com CI GitHub Actions):

```bash
docker run --rm -v "$PWD":/work:z -w /work \
  catthehacker/ubuntu:act-22.04 bash -c '
  curl -LsSf https://astral.sh/uv/install.sh | sh >/dev/null
  export PATH="$HOME/.local/bin:$PATH"
  uv sync --extra dev
  bash scripts/preci.sh
'
```

> Em Fedora/SELinux precisa do flag `:z` no mount. Em Ubuntu/Debian basta `:rw`.

### T15.2  C++ (CMake + Ninja)

`scripts/preci.sh`:

```bash
#!/usr/bin/env bash
set -euo pipefail
BUILD=build/preci

echo "== clang-format check =="
find src/ tests/ -name '*.cpp' -o -name '*.h' | xargs clang-format --dry-run -Werror

echo "== cmake configure (strict warnings) =="
cmake -S . -B "$BUILD" -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-Wall -Wextra -Wpedantic -Werror -Wshadow -Wnull-dereference"

echo "== compile =="
cmake --build "$BUILD" --parallel

echo "== clang-tidy =="
find src/ -name '*.cpp' -exec clang-tidy {} -p "$BUILD" \;

echo "== cppcheck =="
cppcheck --enable=all --inline-suppr --error-exitcode=1 --suppress=missingIncludeSystem src/

echo "== ctest =="
ctest --test-dir "$BUILD" --output-on-failure

echo "ALL GREEN"
```

### T15.3  Rust (cargo)

```bash
#!/usr/bin/env bash
set -euo pipefail
echo "== fmt =="
cargo fmt --check
echo "== clippy =="
cargo clippy --all-targets --all-features -- -D warnings
echo "== test =="
cargo test --all-features
echo "== audit =="
cargo audit
echo "ALL GREEN"
```

### T15.4  Node/TypeScript (pnpm/npm)

```bash
#!/usr/bin/env bash
set -euo pipefail
echo "== type-check =="
pnpm exec tsc --noEmit
echo "== lint =="
pnpm exec eslint . --max-warnings 0
echo "== format =="
pnpm exec prettier --check .
echo "== test =="
pnpm test
echo "== audit =="
pnpm audit --audit-level=high
echo "ALL GREEN"
```

### T15.5  Hook git pre-push (opcional, recomendado)

Adicionar `.git/hooks/pre-push`:

```bash
#!/usr/bin/env bash
exec scripts/preci.sh
```

`chmod +x .git/hooks/pre-push`. Falha local bloqueia push, evitando viajar até o CI.

### Limitação

Container-level só é 100 % idêntico se a imagem do CI for pública e fixada por digest. Imagens latest podem divergir entre runs. Para reprodutibilidade total, fixar digest no CI (`image: catthehacker/ubuntu:act-22.04@sha256:...`) e usar o mesmo digest local.

---

## A2  -  Auditoria de Arquitetura e Camadas

**Objetivo:** validar que nenhuma camada viola as regras de dependência da arquitetura.

**Critério de aprovação:** zero violações críticas (import de API de plataforma  -  Wayland, GL, áudio, gamepad, arquivo  -  dentro do núcleo puro; `virtual` em tipo público fora do adaptador de porta; `#ifdef` de plataforma dentro do corpo de função. Ver `CONTRACT.md` §5 e `GODS_LAWS.md` GL-19).

---

## A10  -  Relatório Final de Auditoria

**Objetivo:** consolidar todos os resultados em um único documento com score, problemas e patches.

**Entregável obrigatório:** documento com score global (0-100), sumário de problemas e patches unificados.
