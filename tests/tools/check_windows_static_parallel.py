#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_windows_static_parallel.py - GODS_LAWS.md GL-23 item 3: "A
# analise estatica no Windows roda SEMPRE em paralelo" (ordem do
# lider, 19/09/2026, verbatim: "Nos proximos runs com Windows,
# paralelize a checagem estatica"). Ja cumprida para o unico passo que
# existe hoje (`clang-tidy - src/` do job `windows-lint`, paralelizado
# em 19/09/2026 pelo commit 1e950b6 - serial media 43m44s/44m25s/
# 45m22s/34m47s medidos no servidor em quatro execucoes, paralelo
# mediu 14m10s). Este portao existe para que NENHUM passo novo, em
# NENHUM job Windows futuro, volte a chamar um verificador estatico
# por arquivo dentro de um laco serial - a ordem vale "para toda
# checagem estatica nova que nascer num job Windows, nao so para a
# que existe hoje" (GODS_LAWS.md GL-23).
#
# O QUE ESTE PORTAO PROVA: dentro de todo job de .github/workflows/
# ci.yml cujo `runs-on` case com windows-* (hoje: `windows`,
# `windows-lint`, `windows-sanitizer`, `windows-debug`), toda
# INVOCACAO de clang-tidy/cppcheck/clang-format/clang-query e
# localizada, e o laco PowerShell que a envolve e classificado por
# ESTRUTURA (pilha de chaves, nao substring solta - GODS_LAWS.md L-17:
# criterio largo ja editou o item errado neste projeto, e um portao
# que so procura a string "-Parallel" em algum lugar do passo se
# acusaria "aprovado" mesmo com a invocacao real dentro de um
# `foreach (` serial num trecho DIFERENTE do mesmo passo). O laco mais
# proximo que de fato envolve a invocacao decide o veredicto:
#   - `foreach (...)  { ... }`               -> SERIAL, reprova
#   - `for (...) { ... }`                    -> SERIAL, reprova
#   - `... | ForEach-Object { ... }`         -> SERIAL, reprova
#   - `... | ForEach-Object -Parallel { }`   -> PARALELO, aprova
#   - nenhum laco envolvendo a invocacao     -> nao ha' o que
#     paralelizar (chamada unica), no' vacuamente aprovado
#
# COMENTARIOS NAO CONTAM. Este proprio arquivo de CI comenta, em
# prosa, tanto "ForEach-Object -Parallel" quanto "clang-tidy" dezenas
# de vezes (ver o cabecalho do passo "clang-tidy - src/" em ci.yml).
# Toda linha cuja forma OMITIDA de espaco em branco comeca com '#' e'
# excluida ANTES de contar chave ou casar invocacao - sem isso, a
# prosa sozinha inflaria a contagem de lacos e de invocacoes.
#
# PISO DE VARREDURA (GODS_LAWS.md GL-40): zero job Windows encontrado,
# ou zero invocacao de verificador estatico encontrada em jobs
# Windows, e' sinal de portao QUEBRADO (job renomeado, ci.yml movido,
# convencao de nome de passo mudou) - nunca "nada para proteger aqui".
# As duas condicoes reprovam com exit 1, cada uma citada por nome.
#
# GATE-TREE-PARITY (GODS_LAWS.md GL-04): registrado sem guarda de
# sistema - texto puro, nenhum Docker, nenhuma ferramenta de sistema
# envolvida - roda identico nas cinco plataformas, mesma classe que
# check_container_kill_order.py e check_no_x11.py (ver os cabecalhos
# deles).
#
# Usage:
#   check_windows_static_parallel.py --check <ci.yml>
#   check_windows_static_parallel.py --selftest
#
# Cada funcao faz uma coisa (GODS_LAWS.md GL-17).

import contextlib
import io
import os
import re
import sys
import tempfile

SCRIPT_NAME = "check_windows_static_parallel.py"

# Verificadores estaticos que a GL-23 governa. Fechado por construcao
# (GODS_LAWS.md GL-40 item 5) - a propria lei nomeia clang-tidy e
# cppcheck; clang-format e clang-query entram porque sao a mesma
# familia de ferramenta "roda por arquivo" que a ordem do lider mira
# ("toda checagem estatica nova que nascer num job Windows").
STATIC_CHECKERS = ("clang-tidy", "cppcheck", "clang-format", "clang-query")

_CHECKER_ALTERNATION = "|".join(re.escape(tool) for tool in STATIC_CHECKERS)
# Invocacao real: precedida por '&' (operador de chamada do
# PowerShell - a unica forma que este repositorio usa para rodar um
# executavel externo, ver o passo "clang-tidy - src/" de ci.yml) OU no
# inicio da linha (bare command). NUNCA casa uma mencao dentro de uma
# string/Write-Host, porque essas nao tem '&' nem inicio-de-linha
# imediatamente antes do nome da ferramenta.
_INVOKE_RE = re.compile(
    r"(?:&\s*|^)(" + _CHECKER_ALTERNATION + r")(?:\.exe)?\b"
)

_LOOP_KEYWORDS_FOREACH_OBJECT_RE = re.compile(r"\bForEach-Object\b")
_PARALLEL_FLAG_RE = re.compile(r"-Parallel\b")
_FOREACH_RE = re.compile(r"\bforeach\s*\(")
_FOR_RE = re.compile(r"\bfor\s*\(")

SERIAL_KINDS = frozenset({"SERIAL_FOREACH", "SERIAL_FOR", "SERIAL_FOREACH_OBJECT"})
LOOP_KINDS = SERIAL_KINDS | {"PARALLEL_FOREACH_OBJECT"}


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


# --- parsing: jobs dentro do bloco 'jobs:' --------------------------------


_JOB_HEADER_RE = re.compile(r"^  ([A-Za-z][A-Za-z0-9_-]*):\s*$")
_RUNS_ON_RE = re.compile(r"^    runs-on:\s*(.+?)\s*$")
_STEP_START_RE = re.compile(r"^      - \S")
_STEP_NAME_RE = re.compile(r"^\s*-?\s*name:\s*(.+?)\s*$")


def split_jobs(lines):
    """Devolve lista de (nome_job, linha_inicio_0idx, linha_fim_0idx_
    exclusiva) para cada chave de topo do bloco 'jobs:' - nunca das
    chaves de 'on:' (mesma armadilha que extract_ci_job_names() de
    check_auditorias_cap9_freshness.py ja documenta: 'push:'/
    'pull_request:'/'workflow_dispatch:' tem a MESMA indentacao de
    2 espacos que um nome de job, e aparecem ANTES de 'jobs:' no
    arquivo real). O ancora e' a linha literal 'jobs:' sem indentacao."""
    jobs_idx = None
    for i, line in enumerate(lines):
        if line == "jobs:":
            jobs_idx = i
            break
    if jobs_idx is None:
        return None

    headers = []
    for i in range(jobs_idx + 1, len(lines)):
        m = _JOB_HEADER_RE.match(lines[i])
        if m:
            headers.append((m.group(1), i))

    jobs = []
    for idx, (name, start) in enumerate(headers):
        end = headers[idx + 1][1] if idx + 1 < len(headers) else len(lines)
        jobs.append((name, start, end))
    return jobs


def job_runs_on(lines, start, end):
    for i in range(start, end):
        m = _RUNS_ON_RE.match(lines[i])
        if m:
            return m.group(1)
    return None


def is_windows_runner(runs_on_value):
    return runs_on_value is not None and "windows" in runs_on_value.lower()


def split_steps(lines, start, end):
    """Devolve lista de (nome_passo, linha_inicio_0idx, linha_fim_0idx_
    exclusiva) dentro de [start, end) de um job. Passo sem 'name:'
    (ex.: '- uses: actions/checkout@v7') recebe um rotulo derivado do
    numero da linha, nunca None - toda mensagem de violacao precisa
    apontar para algum lugar legivel."""
    starts = [i for i in range(start, end) if _STEP_START_RE.match(lines[i])]
    steps = []
    for idx, step_start in enumerate(starts):
        step_end = starts[idx + 1] if idx + 1 < len(starts) else end
        name = None
        for i in range(step_start, min(step_start + 4, step_end)):
            m = _STEP_NAME_RE.match(lines[i])
            if m:
                name = m.group(1)
                break
        if name is None:
            name = f"(passo sem 'name:' na linha {step_start + 1})"
        steps.append((name, step_start, step_end))
    return steps


# --- classificacao estrutural do laco -------------------------------------


def classify_opener(prefix_text):
    if _LOOP_KEYWORDS_FOREACH_OBJECT_RE.search(prefix_text):
        if _PARALLEL_FLAG_RE.search(prefix_text):
            return "PARALLEL_FOREACH_OBJECT"
        return "SERIAL_FOREACH_OBJECT"
    if _FOREACH_RE.search(prefix_text):
        return "SERIAL_FOREACH"
    if _FOR_RE.search(prefix_text):
        return "SERIAL_FOR"
    return "NEUTRAL"


def nearest_loop_kind(stack):
    for frame_kind in reversed(stack):
        if frame_kind in LOOP_KINDS:
            return frame_kind
    return "NO_LOOP"


def find_invocations_in_step(lines, step_start, step_end):
    """Varre [step_start, step_end) mantendo uma pilha de chaves '{'/
    '}' classificadas por PREFIXO DE LINHA (GODS_LAWS.md L-17: a
    classificacao olha a estrutura que abriu a chave, nunca so' se a
    palavra '-Parallel' aparece em algum lugar do passo). Linha de
    comentario ('#' apos strip) nunca conta - nem para contar chave,
    nem para casar invocacao - porque este proprio arquivo de CI
    comenta 'ForEach-Object -Parallel' e os quatro verificadores em
    prosa, ao redor do codigo real."""
    stack = []
    found = []
    for i in range(step_start, step_end):
        raw_line = lines[i]
        stripped = raw_line.strip()
        if stripped.startswith("#"):
            continue

        m = _INVOKE_RE.search(stripped)
        if m and not re.search(r"run-" + re.escape(m.group(1)), stripped):
            found.append(
                {
                    "tool": m.group(1),
                    "line_no": i + 1,
                    "loop_kind": nearest_loop_kind(stack),
                }
            )

        pos = 0
        while pos < len(raw_line):
            ch = raw_line[pos]
            if ch == "{":
                stack.append(classify_opener(raw_line[:pos]))
            elif ch == "}":
                if stack:
                    stack.pop()
            pos += 1
    return found


# --- veredicto ---------------------------------------------------------


def run_check(ci_yml_text):
    """Devolve (jobs_windows_encontrados, invocacoes_encontradas,
    lista_de_violacoes). Cada violacao e' um dict com job/step/tool/
    line_no/loop_kind, ja' formatavel em mensagem."""
    lines = ci_yml_text.splitlines()
    jobs = split_jobs(lines)
    if jobs is None:
        return 0, 0, [], "arquivo sem bloco 'jobs:' reconhecivel"

    windows_jobs = [
        (name, start, end)
        for name, start, end in jobs
        if is_windows_runner(job_runs_on(lines, start, end))
    ]

    invocations_total = 0
    violations = []
    analisadas = 0
    for job_name, job_start, job_end in windows_jobs:
        for step_name, step_start, step_end in split_steps(lines, job_start, job_end):
            for inv in find_invocations_in_step(lines, step_start, step_end):
                invocations_total += 1
                analisadas += 1
                if inv["loop_kind"] in SERIAL_KINDS:
                    violations.append(
                        {
                            "job": job_name,
                            "step": step_name,
                            "tool": inv["tool"],
                            "line_no": inv["line_no"],
                            "loop_kind": inv["loop_kind"],
                        }
                    )

    if analisadas != invocations_total:
        # Defensivo (GODS_LAWS.md L-36, "armadilha do lote"): os dois
        # contadores vem do MESMO laco acima, entao so' divergem se um
        # refactor futuro separar contagem de processamento sem
        # manter os dois em sincronia - reprova alto e cedo em vez de
        # publicar um numero que nao bate.
        fail(
            f"cobertura perdida: {invocations_total} invocacao(oes) encontrada(s), "
            f"{analisadas} analisada(s) - o lote morreu no meio (GODS_LAWS.md L-36)"
        )

    return len(windows_jobs), invocations_total, violations, None


# --- real mode -------------------------------------------------------------


def _read_file(path):
    try:
        with open(path, "r", encoding="utf-8") as handle:
            return handle.read()
    except OSError as exc:
        fail(f"arquivo nao encontrado: {path} ({exc})")


def real_main(args):
    if len(args) != 1:
        fail("usage: check_windows_static_parallel.py --check <ci.yml>")
    (ci_yml_path,) = args

    ci_yml_text = _read_file(ci_yml_path)
    jobs_found, invocations_found, violations, parse_error = run_check(ci_yml_text)

    if parse_error is not None:
        fail(f"{parse_error} em {ci_yml_path} - GODS_LAWS.md GL-40, varredura RECUSADA")

    print(
        f"{SCRIPT_NAME}: jobs_windows_encontrados={jobs_found} "
        f"invocacoes_analisadas={invocations_found} reprovadas={len(violations)}"
    )

    if jobs_found == 0:
        fail(
            "varredura vazia: nenhum job com runs-on Windows encontrado em "
            f"{ci_yml_path} - GODS_LAWS.md GL-40, isto e' sinal de portao quebrado "
            "(nome de job/runner mudou), nunca de ausencia real de job Windows"
        )
    if invocations_found == 0:
        fail(
            "varredura vazia: nenhuma invocacao de clang-tidy/cppcheck/clang-format/"
            f"clang-query encontrada em job Windows de {ci_yml_path} - GODS_LAWS.md "
            "GL-40, isto e' sinal de portao quebrado (convencao de chamada mudou), "
            "nunca de ausencia real de checagem estatica"
        )

    if violations:
        print(f"{SCRIPT_NAME}: REPROVADO ({len(violations)} invocacao(oes) serial(is)):", file=sys.stderr)
        for v in violations:
            print(
                f"  - job {v['job']!r}, passo {v['step']!r}, linha {v['line_no']}: "
                f"'{v['tool']}' invocado dentro de laco SERIAL ({v['loop_kind']}) - "
                "GODS_LAWS.md GL-23 exige ForEach-Object -Parallel em job Windows",
                file=sys.stderr,
            )
        sys.exit(1)

    print(f"{SCRIPT_NAME}: OK - nenhuma checagem estatica serial em job Windows")


# --- fixtures and controls for --selftest -----------------------------


_FAKE_CI_PARALLEL_OK = """\
jobs:
  linux:
    runs-on: ubuntu-latest
    steps:
      - name: clang-tidy serial no Linux (fora de escopo)
        shell: bash
        run: |
          for f in $files; do
            clang-tidy -p build "$f"
          done

  windows-lint:
    runs-on: windows-latest
    steps:
      - uses: actions/checkout@v7
      - name: clang-tidy - src/
        shell: pwsh
        run: |
          $arquivos = @(git ls-files -- 'src/*.cpp')
          $dop = 4
          $resultados = @($arquivos | ForEach-Object -Parallel {
            $saida = & clang-tidy -p $using:buildDir --quiet $_ 2>&1
            [PSCustomObject]@{ Arquivo = $_; Rc = $LASTEXITCODE }
          } -ThrottleLimit $dop)
          Write-Host "ok"
"""

_FAKE_CI_FOREACH_SERIAL = """\
jobs:
  windows-lint:
    runs-on: windows-latest
    steps:
      - name: clang-tidy - src/
        shell: pwsh
        run: |
          $arquivos = @(git ls-files -- 'src/*.cpp')
          foreach ($arquivo in $arquivos) {
            $saida = & clang-tidy -p $buildDir --quiet $arquivo 2>&1
            Write-Host $saida
          }
"""

_FAKE_CI_FOREACH_OBJECT_SERIAL = """\
jobs:
  windows-lint:
    runs-on: windows-latest
    steps:
      - name: cppcheck - src/
        shell: pwsh
        run: |
          $arquivos = @(git ls-files -- 'src/*.cpp')
          $resultados = @($arquivos | ForEach-Object {
            $saida = & cppcheck $_ 2>&1
            Write-Host $saida
          })
"""

_FAKE_CI_FOR_SERIAL = """\
jobs:
  windows-lint:
    runs-on: windows-latest
    steps:
      - name: clang-format - src/
        shell: pwsh
        run: |
          for ($i = 0; $i -lt $arquivos.Count; $i++) {
            & clang-format --dry-run --Werror $arquivos[$i]
          }
"""

_FAKE_CI_NO_WINDOWS_JOB = """\
jobs:
  linux:
    runs-on: ubuntu-latest
    steps:
      - name: clang-tidy - src/
        shell: bash
        run: |
          run-clang-tidy -p build
"""

_FAKE_CI_WINDOWS_NO_INVOCATION = """\
jobs:
  windows:
    runs-on: windows-latest
    steps:
      - name: build
        shell: pwsh
        run: |
          cmake --build build
"""

# Prosa que menciona os quatro verificadores e "ForEach-Object
# -Parallel" fora de qualquer invocacao real - tem que passar limpo,
# senao o portao se acusaria sozinho na propria arvore (este arquivo
# de ci.yml faz exatamente isto ao redor do passo real).
_FAKE_CI_COMMENT_NOISE = """\
jobs:
  windows-lint:
    runs-on: windows-latest
    steps:
      - name: clang-tidy - src/
        shell: pwsh
        run: |
          # Comentario mencionando clang-tidy, cppcheck, clang-format,
          # clang-query e ForEach-Object -Parallel sem invocar nada -
          # foreach ($x in $y) { clang-tidy $x } tambem em comentario.
          $resultados = @($arquivos | ForEach-Object -Parallel {
            $saida = & clang-tidy -p $using:buildDir --quiet $_ 2>&1
          } -ThrottleLimit 4)
"""


def selftest_positive_parallel_passes():
    jobs_found, invocations_found, violations, err = run_check(_FAKE_CI_PARALLEL_OK)
    if err is not None or jobs_found != 1 or invocations_found != 1 or violations:
        print(
            f"selftest: POSITIVO (ForEach-Object -Parallel) FALHOU: jobs={jobs_found} "
            f"inv={invocations_found} violations={violations} err={err}",
            file=sys.stderr,
        )
        return False
    print("selftest: POSITIVO OK (ForEach-Object -Parallel aprovado, laco serial do job Linux fora de escopo)")
    return True


def selftest_foreach_serial_reproves():
    jobs_found, invocations_found, violations, err = run_check(_FAKE_CI_FOREACH_SERIAL)
    if err is not None or not violations:
        print(f"selftest: NEGATIVO (foreach serial) FALHOU: violations={violations} err={err}", file=sys.stderr)
        return False
    v = violations[0]
    if v["job"] != "windows-lint" or v["tool"] != "clang-tidy" or v["loop_kind"] != "SERIAL_FOREACH":
        print(f"selftest: NEGATIVO (foreach serial) FALHOU (detalhe errado): {v}", file=sys.stderr)
        return False
    print(f"selftest: NEGATIVO (foreach serial) OK, citado: {v}")
    return True


def selftest_foreach_object_serial_reproves():
    jobs_found, invocations_found, violations, err = run_check(_FAKE_CI_FOREACH_OBJECT_SERIAL)
    if err is not None or not violations:
        print(f"selftest: NEGATIVO (ForEach-Object sem -Parallel) FALHOU: violations={violations} err={err}", file=sys.stderr)
        return False
    v = violations[0]
    if v["tool"] != "cppcheck" or v["loop_kind"] != "SERIAL_FOREACH_OBJECT":
        print(f"selftest: NEGATIVO (ForEach-Object sem -Parallel) FALHOU (detalhe errado): {v}", file=sys.stderr)
        return False
    print(f"selftest: NEGATIVO (ForEach-Object sem -Parallel) OK, citado: {v}")
    return True


def selftest_for_serial_reproves():
    jobs_found, invocations_found, violations, err = run_check(_FAKE_CI_FOR_SERIAL)
    if err is not None or not violations:
        print(f"selftest: NEGATIVO (for serial) FALHOU: violations={violations} err={err}", file=sys.stderr)
        return False
    v = violations[0]
    if v["tool"] != "clang-format" or v["loop_kind"] != "SERIAL_FOR":
        print(f"selftest: NEGATIVO (for serial) FALHOU (detalhe errado): {v}", file=sys.stderr)
        return False
    print(f"selftest: NEGATIVO (for serial) OK, citado: {v}")
    return True


def selftest_no_windows_job_is_empty_scan():
    jobs_found, invocations_found, violations, err = run_check(_FAKE_CI_NO_WINDOWS_JOB)
    if err is not None:
        print(f"selftest: PISO (sem job Windows) FALHOU (parse_error inesperado): {err}", file=sys.stderr)
        return False
    if jobs_found != 0:
        print(f"selftest: PISO (sem job Windows) FALHOU (deveria achar 0 jobs Windows, achou {jobs_found})", file=sys.stderr)
        return False
    print("selftest: PISO (sem job Windows) OK (0 jobs Windows encontrados, real_main reprovaria)")
    return True


def selftest_windows_no_invocation_is_empty_scan():
    jobs_found, invocations_found, violations, err = run_check(_FAKE_CI_WINDOWS_NO_INVOCATION)
    if err is not None:
        print(f"selftest: PISO (sem invocacao) FALHOU (parse_error inesperado): {err}", file=sys.stderr)
        return False
    if jobs_found != 1 or invocations_found != 0:
        print(
            f"selftest: PISO (sem invocacao) FALHOU: jobs={jobs_found} inv={invocations_found} "
            "(esperava 1 job Windows, 0 invocacao)",
            file=sys.stderr,
        )
        return False
    print("selftest: PISO (sem invocacao) OK (1 job Windows sem checagem estatica, real_main reprovaria)")
    return True


def selftest_comment_noise_ignored():
    jobs_found, invocations_found, violations, err = run_check(_FAKE_CI_COMMENT_NOISE)
    if err is not None or invocations_found != 1 or violations:
        print(
            f"selftest: RUIDO DE COMENTARIO FALHOU: inv={invocations_found} violations={violations} err={err} "
            "(prosa mencionando os quatro verificadores e ForEach-Object -Parallel nao pode contar)",
            file=sys.stderr,
        )
        return False
    print("selftest: RUIDO DE COMENTARIO OK (prosa ignorada, so' a invocacao real contou)")
    return True


def selftest_real_tree_matches_expectation(ci_yml_path):
    """Sanidade final contra a arvore REAL (nao fixture): o passo
    'clang-tidy - src/' de windows-lint tem que aparecer PARALELO hoje
    - se este controle falhar, o proprio commit 1e950b6 regrediu."""
    try:
        with open(ci_yml_path, "r", encoding="utf-8") as handle:
            real_text = handle.read()
    except OSError:
        print(f"selftest: ARVORE REAL - ci.yml nao encontrado em {ci_yml_path}, controle pulado")
        return SELFTEST_SKIPPED
    jobs_found, invocations_found, violations, err = run_check(real_text)
    if err is not None:
        print(f"selftest: ARVORE REAL FALHOU (parse_error): {err}", file=sys.stderr)
        return False
    if jobs_found == 0 or invocations_found == 0:
        print(
            f"selftest: ARVORE REAL FALHOU: jobs={jobs_found} inv={invocations_found} "
            "(piso de varredura da arvore real nao pode ser zero)",
            file=sys.stderr,
        )
        return False
    if violations:
        print(f"selftest: ARVORE REAL FALHOU (violacao real presente hoje): {violations}", file=sys.stderr)
        return False
    print(f"selftest: ARVORE REAL OK (jobs_windows={jobs_found}, invocacoes={invocations_found}, 0 reprovada)")
    return True


# SELFTEST-PULO-ENGOLE-VERDE (GL-40): um controle que nao pode rodar aqui devolve
# SELFTEST_SKIPPED, nunca True. O relatorio do --selftest nomeia o pulado como PULADO
# e nao o conta como OK.
SELFTEST_SKIPPED = object()


def _selftest_pulo_arquivo_ausente_declared():
    # SELFTEST-PULO-ENGOLE-VERDE: arvore ausente faz o controle se declarar PULADO
    # (o sentinela), nunca devolver True.
    with tempfile.TemporaryDirectory() as tmp:
        captured = io.StringIO()
        with contextlib.redirect_stdout(captured):
            result = selftest_real_tree_matches_expectation(os.path.join(tmp, "nao-existe"))
    ok = result is SELFTEST_SKIPPED and "pulado" in captured.getvalue().lower()
    print(f"{SCRIPT_NAME} --selftest: PULO-ARVORE-AUSENTE {'OK' if ok else 'FALHOU'}: arvore ausente, o controle se declara PULADO (nao conta como OK)")
    return ok


def _selftest_relatorio_pulo():
    # SELFTEST-PULO-ENGOLE-VERDE (GL-40): a regra do relatorio e' ela mesma um controle.
    def exit_of(table):
        captured = io.StringIO()
        try:
            with contextlib.redirect_stdout(captured), contextlib.redirect_stderr(captured):
                _selftest_report_and_exit(table)
        except SystemExit as exit_request:
            return exit_request.code, captured.getvalue()
        return None, captured.getvalue()

    mixed_code, mixed_text = exit_of([("passa", True), ("pulado-x", SELFTEST_SKIPPED)])
    all_code, _ = exit_of([("pulado-a", SELFTEST_SKIPPED)])
    plain_code, plain_text = exit_of([("a", True), ("b", True)])
    # SELFTEST-PULO-ENGOLE-VERDE: um controle False reprova (rc != 0 e != 77) e nomeia
    # o falho como FALHOU; falha vence pulo (rc != 0 mesmo com um PULADO na lista).
    falha_code, falha_text = exit_of([("ok", True), ("quebrado", False)])
    misto_code, misto_text = exit_of([("falha", False), ("pulado", SELFTEST_SKIPPED)])
    # SELFTEST-PULO-ENGOLE-VERDE: a truthy value that is not True (1) must also reprovar.
    truthy_code, truthy_text = exit_of([("truthy", 1)])
    ok = (
        mixed_code is None
        and "PULADO" in mixed_text
        and "pulado-x" in mixed_text
        and "os 2 controles OK" not in mixed_text
        and all_code == 77
        and plain_code is None
        and "os 2 controles OK" in plain_text
        and falha_code not in (None, 0, 77)
        and "FALHOU" in falha_text
        and "quebrado" in falha_text
        and misto_code not in (None, 0, 77)
        and "falha" in misto_text
        and truthy_code not in (None, 0, 77)
        and "FALHOU" in truthy_text
        and "truthy" in truthy_text
    )
    print(f"{SCRIPT_NAME} --selftest: RELATORIO-PULO {'OK' if ok else 'FALHOU'}: pulado nomeado, nao contado como OK; so-pulado sai 77")
    return ok


def _selftest_report_and_exit(named_results):
    # SELFTEST-PULO-ENGOLE-VERDE (GL-40): um controle pulado nao e OK. Sem pulo, a
    # linha "os N controles OK" fica como estava; com pulo, nomeia cada PULADO e
    # sai 0 se algum controle rodou e passou; sai 77 so se NENHUM rodou.
    failed = [name for name, ok in named_results if ok is not SELFTEST_SKIPPED and not ok]
    skipped = [name for name, ok in named_results if ok is SELFTEST_SKIPPED]
    total = len(named_results)
    ran = total - len(skipped)
    # SELFTEST-PULO-ENGOLE-VERDE: reprovar nao depende so da lista 'failed'; qualquer
    # valor que nao seja True nem PULADO reprova e nomeia o controle.
    reprovados = [name for name, ok in named_results if ok is not True and ok is not SELFTEST_SKIPPED]
    if failed or reprovados or not named_results:
        print(f"{SCRIPT_NAME} --selftest: FALHOU: {', '.join(reprovados) or 'lista de controles vazia'}", file=sys.stderr)
        sys.exit(1)
    if not skipped:
        print(f"{SCRIPT_NAME} --selftest: os {ran} controles OK")
        return
    print(
        f"{SCRIPT_NAME} --selftest: {ran} de {total} controles rodaram e passaram; "
        f"{len(skipped)} PULADO(S), nao rodaram aqui e nao sao OK: {', '.join(skipped)}"
    )
    if ran == 0:
        print(f"{SCRIPT_NAME} --selftest: nenhum controle rodou (todos PULADOS)", file=sys.stderr)
        sys.exit(77)


def selftest_main(ci_yml_path):
    global _SELFTEST_RAN
    _selftest_entry_guard_control()
    _SELFTEST_RAN = True
    controls = [
        ("positive_parallel_passes", selftest_positive_parallel_passes()),
        ("foreach_serial_reproves", selftest_foreach_serial_reproves()),
        ("foreach_object_serial_reproves", selftest_foreach_object_serial_reproves()),
        ("for_serial_reproves", selftest_for_serial_reproves()),
        ("no_windows_job_is_empty_scan", selftest_no_windows_job_is_empty_scan()),
        ("windows_no_invocation_is_empty_scan", selftest_windows_no_invocation_is_empty_scan()),
        ("comment_noise_ignored", selftest_comment_noise_ignored()),
        ("real_tree_matches_expectation", selftest_real_tree_matches_expectation(ci_yml_path)),
        ("pulo_arquivo_ausente_declared", _selftest_pulo_arquivo_ausente_declared()),
        ("relatorio_pulo", _selftest_relatorio_pulo()),
    ]
    _selftest_report_and_exit(controls)


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        ci_yml_path = args[1] if len(args) > 1 else "../.github/workflows/ci.yml"
        selftest_main(ci_yml_path)
    elif args and args[0] == "--check":
        real_main(args[1:])
    else:
        fail("usage: check_windows_static_parallel.py --check <ci.yml>  |  --selftest [ci.yml]")


# Set to True by the selftest entry right after the entry-guard control below
# passes; read by _check_selftest_ran() once main() is done.
_SELFTEST_RAN = False


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached the selftest (a
    dispatch removed, for example) must not exit 0."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print("check_windows_static_parallel.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)", file=sys.stderr)
        sys.exit(1)


def _selftest_guard_is_wired():
    """Reads this file's own source with ast (no child process). The __main__
    block must run the guard after main() and inside its except SystemExit
    handler, and that handler must end in a bare raise. Returns the broken
    branch as text, or None when wired."""
    import ast

    def is_guard_call(stmt):
        return (isinstance(stmt, ast.Expr) and isinstance(stmt.value, ast.Call)
                and isinstance(stmt.value.func, ast.Name)
                and stmt.value.func.id == "_check_selftest_ran")

    with open(__file__, encoding="utf-8") as source:
        tree = ast.parse(source.read(), __file__)
    for node in tree.body:
        is_main_block = (isinstance(node, ast.If) and isinstance(node.test, ast.Compare)
                         and isinstance(node.test.left, ast.Name)
                         and node.test.left.id == "__name__")
        if not is_main_block:
            continue
        tries = [i for i, stmt in enumerate(node.body) if isinstance(stmt, ast.Try)]
        if len(tries) != 1:
            return "o bloco __main__ não tem um único try"
        try_index = tries[0]
        handlers = [h for h in node.body[try_index].handlers
                    if isinstance(h.type, ast.Name) and h.type.id == "SystemExit"]
        if not handlers:
            return "o try do __main__ não tem except SystemExit"
        handler = handlers[0]
        expected = ast.parse("if exit_request.code in (None, 0):\n    _check_selftest_ran(sys.argv)").body[0]
        if len(handler.body) != 2 or ast.dump(handler.body[0]) != ast.dump(expected):
            return "o except SystemExit não chama a guarda como statement direto no if da saída limpa"
        last = handler.body[1]
        if not (isinstance(last, ast.Raise) and last.exc is None):
            return "o except SystemExit não termina em raise nu"
        if not any(is_guard_call(stmt) for stmt in node.body[try_index + 1:]):
            return "a guarda não roda depois do try do __main__"
        return None
    return "bloco __main__ ausente"


def _selftest_entry_guard_control():
    """In-process control of the guard above: the sentinel is set to False,
    then True, and restored in finally; then the __main__ wiring is read from
    this file's source. Exits 1 naming the case on failure."""
    import contextlib
    import io

    cases = (
        ("não rodou", ["check_windows_static_parallel.py", "--selftest"], False, 1,
         "check_windows_static_parallel.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)\n"),
        ("rodou", ["check_windows_static_parallel.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["check_windows_static_parallel.py"], False, None, ""),
        ("--selftest só no lugar do nome do script", ["--selftest"], False, None, ""),
    )
    saved = globals()["_SELFTEST_RAN"]
    # Only the selftest entry may set it, and only after this control: here it must still be off.
    failure = None if saved is False else f"sentinela ligada antes do selftest: {saved!r}"
    try:
        for label, argv, ran, expected_code, expected_err in cases:
            if failure:
                break
            globals()["_SELFTEST_RAN"] = ran
            out, err = io.StringIO(), io.StringIO()
            code = None
            with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
                try:
                    _check_selftest_ran(argv)
                except SystemExit as exc:
                    code = exc.code
            if code != expected_code or out.getvalue() or err.getvalue() != expected_err:
                failure = f"{label}: código {code!r}, err={err.getvalue()!r}"
    finally:
        globals()["_SELFTEST_RAN"] = saved
    if failure is None:
        wiring = _selftest_guard_is_wired()
        if wiring:
            failure = f"__main__: {wiring}"
    if failure:
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e a fiação do __main__)")


if __name__ == "__main__":
    try:
        main()
    except SystemExit as exit_request:
        # A failure exit already in flight (code 1) keeps its own rc; only a clean one is checked.
        if exit_request.code in (None, 0):
            _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
