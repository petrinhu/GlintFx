#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# check_container_fixture_inventory.py - closes a blind spot that the
# author of P-0 (docs/plano-w6a-janela.md fatia 1, D-W6a-19,
# GODS_LAWS.md GL-04/L-36/GL-40) named in his own report, verbatim:
# "o mecanismo NAO e' auto-descoberto [...] se alguem esquecer, o
# piso de varredura nao pega (o arquivo continua nao-vazio por causa
# dos outros fixtures), e o nome esquecido fica invisivel ao portao
# exatamente como antes do P-0 [...] e disciplina manual, nao uma
# trava". This script IS that trava.
#
# THE SHAPE OF THE FAILURE THIS SCRIPT CATCHES: a fixture binary gets
# added to the wayland-container job's image (a new `COPY --from=
# <builder-stage> ... /usr/local/bin/<nome>` line in tests/container/
# Containerfile) and gets exercised there (a new `docker exec ...
# <nome>` step in .github/workflows/ci.yml), but the implementer
# forgets to also append `echo "<nome>" >> parity_inventory.txt` to
# that same step - the one line P-0 needs to feed the name into
# check_test_parity.py's Linux-side inventory. The job still goes
# green (the fixture ran and passed), `Verifica piso de varredura do
# inventario do container` still goes green (OTHER fixtures already
# make the file non-empty), and check_test_parity.py never sees the
# missing name because a name that is never appended is never
# compared - it does not show up as a Windows-side gap, it simply
# never entered the conversation. Passa verde, cobertura incompleta:
# exactly the family of risk docs/plano-w6a-janela.md section 5
# catalogs for this same onda.
#
# TWO SOURCES OF GROUND TRUTH, NEITHER HAND-MAINTAINED A SECOND TIME:
#   - tests/container/Containerfile's own `COPY --from=<stage> ...
#     /usr/local/bin/<nome>` lines. A fixture cannot exist inside the
#     running container without one of these (F8, docs/plano-w6a-
#     janela.md: "cada fixture novo e: uma copia no script de
#     preparo, uma linha no Containerfile, um docker exec no job") -
#     this script reads that line, it does not ask anyone to repeat
#     the name in a THIRD place. Deliberately only the copies FROM a
#     build stage (`--from=...`) count: run_compositor.sh and
#     smoke.sh are copied straight from the build context (no
#     `--from=`) because they are infrastructure, not fixtures meant
#     to enter the paridade inventory.
#   - the `echo "<nome>" >> parity_inventory.txt` lines inside the
#     `wayland-container:` job block of .github/workflows/ci.yml -
#     what P-0 actually wires into the inventory the job `parity`
#     later consumes.
# A name on one side and not the other is reported by name, in
# EITHER direction (a stray append with no matching fixture is a typo
# or a fixture removed without cleaning up after itself - same
# family of bug, cheap to catch here too).
#
# REGISTERED AS `container_fixture_inventory_test` (tests/CMakeLists.
# txt), UNGUARDED BY PLATFORM, same shape as test_parity_selftest
# right above it there: this script only ever reads two plain-text
# files present in any checkout (tests/container/Containerfile and
# .github/workflows/ci.yml itself), nothing OS-specific behind it, so
# it runs identically on Linux and Windows. Because of that, the name
# appears identically in both systems' `ctest -N` inventory - no entry
# is needed in tests/parity_exceptions.txt nor tests/parity_aliases.
# txt for it, for the same reason test_parity_selftest needs neither.
# (Earlier in this same fatia this script ran only as a bare CI step,
# because tests/CMakeLists.txt was under active edit by another agent
# - a tree-ownership boundary for that moment, not a design verdict.
# The tree freed up before this fatia closed, so it moved here.) The
# CI step in .github/workflows/ci.yml that invokes `--compare` before
# the wayland-container job's own image build stays as extra
# fail-fast coverage - it is redundant with the ctest case's local
# `--compare` invocation from the SAME two files, not a second
# mechanism.
#
# Usage:
#   check_container_fixture_inventory.py --compare <Containerfile> <ci.yml>
#   check_container_fixture_inventory.py --selftest
#
# Cada funcao faz uma coisa (GODS_LAWS.md GL-17).

import re
import sys

SCRIPT_NAME = "check_container_fixture_inventory.py"

WAYLAND_CONTAINER_JOB = "wayland-container"


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


# --- parsing -----------------------------------------------------------


# So conta copias vindas de um estagio de build (`--from=...`) - as
# copias diretas do contexto (run_compositor.sh, smoke.sh) sao
# infraestrutura, nao fixture de teste, e nao devem entrar aqui.
_CONTAINERFILE_COPY_RE = re.compile(r"^COPY\s+--from=\S+\s+\S+\s+/usr/local/bin/(\S+)\s*$")


def parse_containerfile_fixtures(text):
    names = set()
    for raw_line in text.splitlines():
        line = raw_line.strip()
        m = _CONTAINERFILE_COPY_RE.match(line)
        if m:
            names.add(m.group(1))
    return names


# Job top-level dentro de `jobs:` neste arquivo e' sempre indentado
# por exatamente 2 espacos, com o nome do job e ":" sozinhos na linha
# (confirmado contra .github/workflows/ci.yml: "  parity:", "  lint:",
# "  wayland-container:" - todo o corpo de cada job vive a 4+ espacos
# de indentacao). Isola so o bloco do job pedido, para nunca misturar
# um "echo ... >> parity_inventory.txt" de outro job (os jobs `linux`/
# `windows` escrevem nesse MESMO nome de arquivo, por outro mecanismo
# inteiro - `ctest -N > parity_inventory.txt`, sem nenhum `echo`, mas
# a fronteira entre blocos e' o que garante isso por construcao, nao
# por sorte de padrao textual).
_JOB_HEADER_RE = re.compile(r"^  [A-Za-z][A-Za-z0-9_-]*:\s*$")


def extract_job_block(ci_yml_text, job_name):
    target_re = re.compile(r"^  " + re.escape(job_name) + r":\s*$")
    lines = ci_yml_text.splitlines()
    start = None
    for i, line in enumerate(lines):
        if start is None:
            if target_re.match(line):
                start = i
            continue
        if _JOB_HEADER_RE.match(line) and not target_re.match(line):
            return "\n".join(lines[start:i])
    if start is not None:
        return "\n".join(lines[start:])
    return None


_APPEND_RE = re.compile(r'echo\s+"([A-Za-z0-9_]+)"\s*>>\s*parity_inventory\.txt')


def parse_ci_appends(job_block_text):
    names = set()
    for line in job_block_text.splitlines():
        m = _APPEND_RE.search(line)
        if m:
            names.add(m.group(1))
    return names


# CI-SPLIT-PER-OS A2/gemeo esquecido (achado do CTO, revisado pelo
# main, GODS_LAWS.md L-17): a primeira versao desta checagem so'
# reconhecia a forma `echo "..." >> parity_inventory.txt` - o mutante
# do CTO (`sed` devolvendo STATUS via essa forma) morria, mas tres
# formas EQUIVALENTES escapavam por completo (medidas pelo main:
# `printf '...' >> parity_inventory.txt`, `cat outro.txt >>
# parity_inventory.txt`, `echo ... | tee -a parity_inventory.txt` -
# nenhuma delas contem literalmente `echo "` seguido de `>>`, entao a
# checagem antiga nunca as via). O criterio agora parte do DESTINO, nao
# da forma de um comando so': QUALQUER linha do job que escreva no
# arquivo `parity_inventory.txt` EXATO (sem prefixo de diretorio, via
# `>`, `>>` ou `tee`) tem que ser, a linha INTEIRA, exatamente a UNICA
# forma aceita - `echo "<nome-valido>" >> parity_inventory.txt`.
# Qualquer outra forma que escreva nesse destino reprova, citando a
# linha completa.
#
# LIMITACAO DECLARADA (leitura de TEXTO do ci.yml, GODS_LAWS.md GL-09 -
# nunca executa nada): ainda escapam (1) escrita indireta por variavel
# (`f=parity_inventory.txt; echo "x" >> "$f"` - o token apos `>>` e'
# literalmente `"$f"`, nao `parity_inventory.txt`); (2) um script
# externo invocado (`python3 algo.py`) cuja LOGICA INTERNA escreve no
# arquivo sem que isso apareca como redirecionamento nesta linha do
# ci.yml; (3) `cp`/`install`/`mv` sobrescrevendo o arquivo por completo
# sem usar `>`/`>>`/`tee` (argumento posicional comum, nao operador de
# redirecionamento). Nenhuma das tres formas apareceu neste
# levantamento; ficam como debito conhecido, nao como bug consertado.
_REDIRECT_TARGET_RE = re.compile(r'>>?\s*(\S+)')
_TEE_TARGET_RE = re.compile(r'\btee\b(?:\s+-\S+)*\s+(\S+)')
_ACCEPTED_WRITE_FORM_RE = re.compile(r'^echo\s+"([A-Za-z0-9_]+)"\s*>>\s*parity_inventory\.txt$')


def _writes_to_bare_parity_inventory(line):
    """True se `line` redireciona (>, >>) ou faz `tee` para o nome
    EXATO `parity_inventory.txt` - um alvo com prefixo de diretorio
    (ex.: `publicado/parity_inventory.txt`, o passo "Monta o
    inventario publicado") nao bate, de proposito (e' outro arquivo)."""
    for m in _REDIRECT_TARGET_RE.finditer(line):
        if m.group(1) == "parity_inventory.txt":
            return True
    m = _TEE_TARGET_RE.search(line)
    return bool(m and m.group(1) == "parity_inventory.txt")


def _invalid_payload_errors(job_block_text):
    errors = []
    for raw_line in job_block_text.splitlines():
        line = raw_line.strip()
        if not _writes_to_bare_parity_inventory(line):
            continue
        if not _ACCEPTED_WRITE_FORM_RE.match(line):
            errors.append(
                f"escrita fora da forma aceita em parity_inventory.txt no job "
                f"{WAYLAND_CONTAINER_JOB!r} - so' 'echo \"<nome>\" >> parity_inventory.txt' "
                f"e' aceito, qualquer outra forma reprova: {line!r}"
            )
    return errors


# --- comparison logic ----------------------------------------------------


# Veredicto inteiro como lista de erros - vazia significa que o
# portao passa. Piso de varredura (GODS_LAWS.md GL-40) primeiro: zero
# de qualquer lado e' coleta quebrada, nunca "nao ha fixture nenhum".
def run_comparison(containerfile_fixtures, ci_appends):
    errors = []

    if not containerfile_fixtures:
        errors.append(
            "varredura vazia: nenhum fixture 'COPY --from=... /usr/local/bin/<nome>' "
            "encontrado em tests/container/Containerfile - GODS_LAWS.md GL-40, isto e "
            "sinal de coleta quebrada, nunca de ausencia real de fixtures"
        )
    if not ci_appends:
        errors.append(
            f"varredura vazia: nenhuma linha 'echo \"<nome>\" >> parity_inventory.txt' "
            f"encontrada no job {WAYLAND_CONTAINER_JOB!r} de .github/workflows/ci.yml - "
            "GODS_LAWS.md GL-40, isto e sinal de coleta quebrada, nunca de ausencia real "
            "de fixtures"
        )
    if not containerfile_fixtures or not ci_appends:
        # Sem os dois lados a comparacao de nomes nao tem sentido -
        # devolve so o(s) erro(s) de varredura vazia.
        return errors

    missing_append = sorted(containerfile_fixtures - ci_appends)
    orphan_append = sorted(ci_appends - containerfile_fixtures)

    for name in missing_append:
        errors.append(
            f"{name}: existe como fixture no Containerfile (COPY --from=...) mas nao "
            f"tem 'echo \"{name}\" >> parity_inventory.txt' no job "
            f"{WAYLAND_CONTAINER_JOB!r} - o portao de paridade (check_test_parity.py) "
            "nunca vai ver este nome"
        )
    for name in orphan_append:
        errors.append(
            f"{name}: tem 'echo \"{name}\" >> parity_inventory.txt' no job "
            f"{WAYLAND_CONTAINER_JOB!r} mas nao existe fixture COPY --from=... "
            "correspondente no Containerfile - append orfao (nome errado, ou fixture "
            "removida sem limpar o append)"
        )

    return errors


# --- real mode -------------------------------------------------------


def _read_file(path):
    try:
        with open(path, "r", encoding="utf-8") as handle:
            return handle.read()
    except OSError as exc:
        fail(f"arquivo nao encontrado: {path} ({exc})")


def real_main(args):
    if len(args) != 2:
        fail(
            "usage: check_container_fixture_inventory.py --compare "
            "<Containerfile> <ci.yml>"
        )
    containerfile_path, ci_yml_path = args

    containerfile_text = _read_file(containerfile_path)
    ci_yml_text = _read_file(ci_yml_path)

    containerfile_fixtures = parse_containerfile_fixtures(containerfile_text)

    job_block = extract_job_block(ci_yml_text, WAYLAND_CONTAINER_JOB)
    if job_block is None:
        fail(f"job {WAYLAND_CONTAINER_JOB!r} nao encontrado em {ci_yml_path}")
    ci_appends = parse_ci_appends(job_block)

    print(
        f"{SCRIPT_NAME}: Containerfile={len(containerfile_fixtures)} fixture(s), "
        f"ci.yml({WAYLAND_CONTAINER_JOB})={len(ci_appends)} append(s)"
    )

    errors = run_comparison(containerfile_fixtures, ci_appends)
    errors.extend(_invalid_payload_errors(job_block))
    if errors:
        print(f"{SCRIPT_NAME}: REPROVADO ({len(errors)} problema(s)):", file=sys.stderr)
        for error in errors:
            print(f"  - {error}", file=sys.stderr)
        sys.exit(1)

    print(f"{SCRIPT_NAME}: OK - todo fixture do Containerfile tem append correspondente")


# --- fixtures and controls for --selftest -----------------------------


_FAKE_CI_YML = """\
jobs:
  other-job:
    steps:
      - run: echo "not_this_one" >> parity_inventory.txt

  wayland-container:
    steps:
      - run: |
          docker exec glintfx-wltest-clean x
          echo "x" >> parity_inventory.txt

  lint:
    steps:
      - run: echo "also_not_this" >> parity_inventory.txt
"""

_FAKE_CONTAINERFILE = """\
FROM fedora:44 AS arch-ports-builder
RUN dnf -y install gcc-c++

FROM fedora:44
COPY run_compositor.sh /usr/local/bin/run_compositor.sh
COPY --from=arch-ports-builder /build/x /usr/local/bin/x
"""


def selftest_positive_control():
    errors = run_comparison({"x"}, {"x"})
    if errors:
        print(f"selftest: controle POSITIVO FALHOU (esperava zero erros, veio {errors})", file=sys.stderr)
        return False
    print("selftest: controle POSITIVO OK (mesmo nome dos dois lados, zero erro)")
    return True


def selftest_missing_append_reproves():
    errors = run_comparison({"a", "b"}, {"a"})
    if not errors:
        print("selftest: VERMELHO#1 FALHOU (fixture sem append deveria ter reprovado)", file=sys.stderr)
        return False
    if not any("b" in e and "nao tem" in e for e in errors):
        print(f"selftest: VERMELHO#1 FALHOU (reprovou, mas nao citou 'b' faltando): {errors}", file=sys.stderr)
        return False
    print(f"selftest: VERMELHO#1 OK (fixture sem append pego, nomeado): {errors}")
    return True


def selftest_orphan_append_reproves():
    errors = run_comparison({"a"}, {"a", "stray"})
    if not errors:
        print("selftest: VERMELHO#2 FALHOU (append orfao deveria ter reprovado)", file=sys.stderr)
        return False
    if not any("stray" in e and "orfao" in e for e in errors):
        print(f"selftest: VERMELHO#2 FALHOU (reprovou, mas nao citou 'stray' como orfao): {errors}", file=sys.stderr)
        return False
    print(f"selftest: VERMELHO#2 OK (append orfao pego, nomeado): {errors}")
    return True


def selftest_empty_containerfile_reproves():
    errors = run_comparison(set(), {"a"})
    if not errors:
        print("selftest: VERMELHO#3 FALHOU (Containerfile vazio deveria ter reprovado)", file=sys.stderr)
        return False
    if not any("varredura vazia" in e and "Containerfile" in e for e in errors):
        print(f"selftest: VERMELHO#3 FALHOU (sem 'varredura vazia'/Containerfile): {errors}", file=sys.stderr)
        return False
    print(f"selftest: VERMELHO#3 OK (Containerfile vazio pego): {errors}")
    return True


def selftest_empty_ci_appends_reproves():
    errors = run_comparison({"a"}, set())
    if not errors:
        print("selftest: VERMELHO#4 FALHOU (ausencia de append no ci.yml deveria ter reprovado)", file=sys.stderr)
        return False
    if not any("varredura vazia" in e and WAYLAND_CONTAINER_JOB in e for e in errors):
        print(f"selftest: VERMELHO#4 FALHOU (sem 'varredura vazia'/{WAYLAND_CONTAINER_JOB}): {errors}", file=sys.stderr)
        return False
    print(f"selftest: VERMELHO#4 OK (nenhum append no ci.yml pego): {errors}")
    return True


def selftest_parsing_round_trip():
    fixtures = parse_containerfile_fixtures(_FAKE_CONTAINERFILE)
    if fixtures != {"x"}:
        print(f"selftest: PARSING FALHOU (containerfile fixtures): {fixtures}", file=sys.stderr)
        return False

    block = extract_job_block(_FAKE_CI_YML, WAYLAND_CONTAINER_JOB)
    if block is None or "not_this_one" in block or "also_not_this" in block:
        print(f"selftest: PARSING FALHOU (extract_job_block vazou de outro job): {block!r}", file=sys.stderr)
        return False

    appends = parse_ci_appends(block)
    if appends != {"x"}:
        print(f"selftest: PARSING FALHOU (ci appends, escopo do job): {appends}", file=sys.stderr)
        return False

    print("selftest: PARSING OK (fixtures do Containerfile e appends escopados ao job)")
    return True


def _run_real_main_capturing(containerfile_text, ci_yml_text):
    import contextlib
    import io
    import tempfile
    from pathlib import Path

    buffer = io.StringIO()
    exit_code = None
    with tempfile.TemporaryDirectory() as tmp:
        containerfile_path = Path(tmp) / "Containerfile"
        ci_yml_path = Path(tmp) / "ci.yml"
        containerfile_path.write_text(containerfile_text, encoding="utf-8")
        ci_yml_path.write_text(ci_yml_text, encoding="utf-8")
        with contextlib.redirect_stdout(buffer), contextlib.redirect_stderr(buffer):
            try:
                real_main([str(containerfile_path), str(ci_yml_path)])
            except SystemExit as exc:
                exit_code = exc.code
    return exit_code, buffer.getvalue()


# CI-SPLIT-PER-OS A2/gemeo esquecido (achado do CTO, GODS_LAWS.md
# L-17): o mutante `sed 's/>> parity_status.txt/>> parity_inventory.
# txt/'` no ci.yml (devolvendo STATUS pro arquivo local) sobrevive aos
# tres portoes de container - nenhum deles conhece o CONTEUDO da linha,
# so' a FORMA "echo \"<nome>\" >> parity_inventory.txt". Como "STATUS:
# completo" tem espaco e dois-pontos, _APPEND_RE simplesmente nao casa
# - a linha desaparece em silencio, nunca vira erro. Este fixture
# reproduz exatamente essa mutacao: uma fixture real ("x") mais uma
# escrita invalida no MESMO arquivo, no MESMO job.
_FAKE_CI_YML_STATUS_LEAK = """\
jobs:
  wayland-container:
    steps:
      - run: |
          docker exec glintfx-wltest-clean x
          echo "x" >> parity_inventory.txt
          echo "STATUS: completo" >> parity_inventory.txt
"""


def selftest_invalid_payload_in_parity_inventory_reproves():
    exit_code, output = _run_real_main_capturing(_FAKE_CONTAINERFILE, _FAKE_CI_YML_STATUS_LEAK)
    if exit_code in (None, 0):
        print(
            f"selftest: CARGA-INVALIDA FALHOU ('STATUS: completo' >> parity_inventory.txt "
            f"passou calado, deveria ter reprovado): {output!r}",
            file=sys.stderr,
        )
        return False
    if "STATUS: completo" not in output:
        print(
            f"selftest: CARGA-INVALIDA FALHOU (reprovou, mas nao citou a carga invalida): {output!r}",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: CARGA-INVALIDA OK (escrita em parity_inventory.txt cuja carga nao e "
        "nome de fixture valido reprova, citando a linha)"
    )
    return True


# Controle positivo (gemeo do vermelho acima): a MESMA linha STATUS,
# mas escrevendo em parity_status.txt (o arquivo separado, decisao do
# CTO) em vez de parity_inventory.txt - nunca reprova. Prova que a
# regra nova e' especifica de parity_inventory.txt, nao qualquer echo
# com aspas em qualquer arquivo.
_FAKE_CI_YML_STATUS_SEPARATE_FILE = """\
jobs:
  wayland-container:
    steps:
      - run: |
          docker exec glintfx-wltest-clean x
          echo "x" >> parity_inventory.txt
          echo "STATUS: completo" >> parity_status.txt
"""


def selftest_status_in_separate_file_control():
    exit_code, output = _run_real_main_capturing(_FAKE_CONTAINERFILE, _FAKE_CI_YML_STATUS_SEPARATE_FILE)
    if exit_code not in (None, 0):
        print(
            f"selftest: STATUS-EM-ARQUIVO-SEPARADO FALHOU (reprovou uma escrita legitima "
            f"em parity_status.txt): {output!r}",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: STATUS-EM-ARQUIVO-SEPARADO OK (escrita em parity_status.txt nunca "
        "aciona a regra de parity_inventory.txt)"
    )
    return True


# Revisao do main, tres formas equivalentes que escapavam da checagem
# por CONTEUDO ("echo \"...\""): printf, cat e tee escrevem no MESMO
# arquivo sem usar echo - o criterio tem que partir do DESTINO
# (parity_inventory.txt como alvo de qualquer >, >> ou tee), nunca da
# forma especifica de um comando so'. As tres fixturas abaixo espelham
# exatamente /var/tmp/glintfx-statusfix-verif2/ci_{printf,cat,tee}.yml
# (fixturas do main).
_FAKE_CI_YML_STATUS_VIA_PRINTF = """\
jobs:
  wayland-container:
    steps:
      - run: |
          docker exec glintfx-wltest-clean x
          echo "x" >> parity_inventory.txt
          printf 'STATUS: completo\\n' >> parity_inventory.txt
"""

_FAKE_CI_YML_STATUS_VIA_CAT = """\
jobs:
  wayland-container:
    steps:
      - run: |
          docker exec glintfx-wltest-clean x
          echo "x" >> parity_inventory.txt
          echo "STATUS: completo" >> parity_status.txt
          cat parity_status.txt >> parity_inventory.txt
"""

_FAKE_CI_YML_STATUS_VIA_TEE = """\
jobs:
  wayland-container:
    steps:
      - run: |
          docker exec glintfx-wltest-clean x
          echo "x" >> parity_inventory.txt
          echo "STATUS: completo" | tee -a parity_inventory.txt
"""


def selftest_printf_write_to_inventory_reproves():
    exit_code, output = _run_real_main_capturing(_FAKE_CONTAINERFILE, _FAKE_CI_YML_STATUS_VIA_PRINTF)
    if exit_code in (None, 0):
        print(
            f"selftest: ESCRITA-VIA-PRINTF FALHOU (printf >> parity_inventory.txt passou "
            f"calado): {output!r}",
            file=sys.stderr,
        )
        return False
    if "printf" not in output:
        print(f"selftest: ESCRITA-VIA-PRINTF FALHOU (reprovou, mas nao citou a linha): {output!r}", file=sys.stderr)
        return False
    print("selftest: ESCRITA-VIA-PRINTF OK (printf >> parity_inventory.txt reprova - forma fora da aceita)")
    return True


def selftest_cat_write_to_inventory_reproves():
    exit_code, output = _run_real_main_capturing(_FAKE_CONTAINERFILE, _FAKE_CI_YML_STATUS_VIA_CAT)
    if exit_code in (None, 0):
        print(
            f"selftest: ESCRITA-VIA-CAT FALHOU (cat >> parity_inventory.txt passou calado): {output!r}",
            file=sys.stderr,
        )
        return False
    if "cat parity_status.txt" not in output:
        print(f"selftest: ESCRITA-VIA-CAT FALHOU (reprovou, mas nao citou a linha): {output!r}", file=sys.stderr)
        return False
    print("selftest: ESCRITA-VIA-CAT OK (cat >> parity_inventory.txt reprova - forma fora da aceita)")
    return True


def selftest_tee_write_to_inventory_reproves():
    exit_code, output = _run_real_main_capturing(_FAKE_CONTAINERFILE, _FAKE_CI_YML_STATUS_VIA_TEE)
    if exit_code in (None, 0):
        print(
            f"selftest: ESCRITA-VIA-TEE FALHOU (tee -a parity_inventory.txt passou calado): {output!r}",
            file=sys.stderr,
        )
        return False
    if "tee -a parity_inventory.txt" not in output:
        print(f"selftest: ESCRITA-VIA-TEE FALHOU (reprovou, mas nao citou a linha): {output!r}", file=sys.stderr)
        return False
    print("selftest: ESCRITA-VIA-TEE OK (tee -a parity_inventory.txt reprova - forma fora da aceita)")
    return True


def selftest_main():
    _selftest_entry_guard_control()
    controls = [
        selftest_positive_control(),
        selftest_missing_append_reproves(),
        selftest_orphan_append_reproves(),
        selftest_empty_containerfile_reproves(),
        selftest_empty_ci_appends_reproves(),
        selftest_parsing_round_trip(),
        selftest_invalid_payload_in_parity_inventory_reproves(),
        selftest_status_in_separate_file_control(),
        selftest_printf_write_to_inventory_reproves(),
        selftest_cat_write_to_inventory_reproves(),
        selftest_tee_write_to_inventory_reproves(),
    ]
    if not all(controls):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    print(f"{SCRIPT_NAME} --selftest: os {len(controls)} controles OK")


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    elif args and args[0] == "--compare":
        real_main(args[1:])
    else:
        fail(
            "usage: check_container_fixture_inventory.py --compare "
            "<Containerfile> <ci.yml>  |  --selftest"
        )


# Set to True only by _selftest_entry_guard_control() when its controls pass, the first statement of
# selftest_main(). _check_selftest_ran() reads it once main() is done: a --selftest that never reached selftest_main() exits 1.
_SELFTEST_RAN = False

# The __main__ block as it must stand in this file; the control compares its ast.dump with the real one.
_MAIN_BLOCK_SOURCE = '''\
if __name__ == "__main__":
    try:
        main()
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
'''


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached selftest_main() (a dispatch
    removed, or arguments refused) must not exit with the status of the refusal."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print("check_container_fixture_inventory.py: FALHOU: --selftest não rodou o selftest "
              "(o main não o despachou ou recusou os argumentos)", file=sys.stderr)
        sys.exit(1)


def _wiring_mismatch():
    """Reads this file with ast. Returns None when the wiring is the expected one, else the reason:
    (1) exactly one top-level `if __name__ == "__main__"` block, equal to _MAIN_BLOCK_SOURCE, so the
    guard is a direct statement on the normal exit and on the SystemExit handler; (2) selftest_main()
    calls the control as its first statement."""
    import ast

    with open(__file__, encoding="utf-8") as own:
        tree = ast.parse(own.read())
    expected = ast.parse(_MAIN_BLOCK_SOURCE).body[0]
    same_test = [node for node in tree.body
                 if isinstance(node, ast.If) and ast.dump(node.test) == ast.dump(expected.test)]
    if len(same_test) != 1:
        return f"o __main__ tem {len(same_test)} blocos, esperado 1"
    if ast.dump(same_test[0]) != ast.dump(expected):
        return "o bloco __main__ não é o esperado: a guarda falta ou não é chamada em todos os ramos"
    entries = [node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == "selftest_main"]
    if len(entries) != 1 or not entries[0].body:
        return "selftest_main() ausente ou vazio"
    control_call = ast.dump(ast.parse("_selftest_entry_guard_control()").body[0])
    if ast.dump(entries[0].body[0]) != control_call:
        return "selftest_main() não chama o controle como primeira instrução"
    return None


def _selftest_entry_guard_control():
    """GUARDA DA ENTRADA, in process (no child process): the guard fires on the argv cases
    below, and the wiring of this file is the expected one. Exits 1 naming the control."""
    import contextlib
    import io

    cases = (
        ("não rodou", ["check_container_fixture_inventory.py", "--selftest"], False, 1,
         "check_container_fixture_inventory.py: FALHOU: --selftest não rodou o selftest "
         "(o main não o despachou ou recusou os argumentos)\n"),
        ("rodou", ["check_container_fixture_inventory.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["check_container_fixture_inventory.py"], False, None, ""),
        ("--selftest só no lugar do nome do script", ["--selftest"], False, None, ""),
    )
    saved = globals()["_SELFTEST_RAN"]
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
        failure = _wiring_mismatch()
    if failure:
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    globals()["_SELFTEST_RAN"] = True
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e a fiação do __main__)")


if __name__ == "__main__":
    try:
        main()
    except SystemExit:
        _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
