#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_readme_windows_build_anchors.py - README-WIN-DRIFT-GAP
# (GODS_LAWS.md L-36/GL-40, TODO.md INBOX, achado correlato do inventario
# de exercicio da onda W3-B, 19/09/2026).
#
# O QUE ESTE GATE NAO E' (decisao de desenho, nao omissao): um
# comparador mecanico de PROSA LIVRE contra config de CI. Essa ideia ja
# foi tentada e recusada nesta arvore para o README - ver o cabecalho de
# check_readme_volatile_numbers.py: "o CTO recusou um parser mais
# esperto da prosa (precisaria de uma ancora por numero, e nove ancoras
# tornam a prosa refem do portao)". README.md's paragrafo "On Windows,
# prepare the MSVC build environment..." e' texto livre em ingles
# contando uma HISTORIA (por que o gerador Ninja nao acha o MSVC
# sozinho, por que rodar vcvarsall antes) - nao ha como comparar essa
# narrativa inteira contra `.github/workflows/ci.yml` sem reescrever um
# parser de linguagem natural, e um portao assim reprovaria por
# reformulacao de frase tanto quanto por informacao errada (ruido maior
# que sinal).
#
# O QUE ESTE GATE E', EM VEZ DISSO: o MESMO principio que ja rege
# check_readme_volatile_numbers.py ("checar um TOKEN fixo, nunca prosa
# livre" - precedente citado la: o version-sync do ecossistema Rust, que
# confere token de forma fixa) aplicado aos TRES ANCORAS CONCRETAS que o
# proprio paragrafo do README ja cita, entre aspas/crases, como prova de
# que a receita espelha o servidor:
#
#   (1) o NOME EXATO do passo `Preparar ambiente do compilador (MSVC
#       x64)` - README cita esse nome textualmente como o passo que faz
#       o mesmo que a receita manual local.
#   (2) o marcador de comentario `CI-WIN-GEN` - README manda o leitor la'
#       "para o porque" do gerador Ninja.
#   (3) a alegacao "usa Ninja exclusivamente" - nenhum `-G` do job
#       `windows` pode citar outro gerador (ex.: "Visual Studio").
#
# Os tres sao IDENTIFICADORES FIXOS (nome de passo, marcador de
# comentario, nome de gerador), no MESMO espirito do GL-40: um portao que
# le a prosa e sempre concorda com ela nao prova nada; este verifica que
# os tres fatos que a prosa se apoia continuam existindo na arvore real.
# O que ele NAO cobre, por desenho: se o passo mudar de COMPORTAMENTO
# sem mudar de nome, ou se a narrativa em volta das ancoras ficar
# tecnicamente errada de outro jeito. Isso continua sendo revisao
# humana, como qualquer narrativa livre - a mesma linha que
# check_readme_volatile_numbers.py ja traca para o resto do README.
#
# Usage:
#   check_readme_windows_build_anchors.py <readme-path> <ci-yml-path>
#   check_readme_windows_build_anchors.py --selftest

import ast
import re
import sys
from itertools import zip_longest
from pathlib import Path

SCRIPT_NAME = "check_readme_windows_build_anchors.py"

ANCHOR_STEP_NAME = "Preparar ambiente do compilador (MSVC x64)"
ANCHOR_COMMENT_MARKER = "CI-WIN-GEN"
ANCHOR_GENERATOR = "Ninja"

# Quoted generator name ("Visual Studio 17 2022") OR a bare, single
# whitespace-free token (Ninja) - two alternatives, never one pattern
# trying to do both: a single non-greedy '[^"\n]+?' stopping at the
# first internal whitespace silently truncates a quoted multi-word
# generator name at its first space (measured while writing this gate:
# "Visual Studio 17 2022" came back as just "Visual").
_GENERATOR_FLAG_RE = re.compile(r'-G\s+(?:"([^"]+)"|(\S+))')

JOB_NAME = "windows"


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


def extract_job_block(ci_yml_text, job_name):
    """Returns the body of job JOB_NAME (from '\\n  <job_name>:\\n' up to
    the next top-level 2-space-indented 'key:' line, or EOF), or None if
    the job key itself is not found - absence is reported, never
    presumed empty (GODS_LAWS.md GL-40)."""
    m = re.search(rf"\n  {re.escape(job_name)}:\n", ci_yml_text)
    if m is None:
        return None
    start = m.end()
    rest = ci_yml_text[start:]
    next_m = re.search(r"^  [A-Za-z][A-Za-z0-9_-]*:\s*$", rest, re.MULTILINE)
    end = next_m.start() if next_m else len(rest)
    return rest[:end]


def check_step_name_present(job_block):
    """README cites this step's NAME as literal proof the manual recipe
    matches CI - verified by looking for a YAML 'name:' line whose value
    is exactly ANCHOR_STEP_NAME (not just a substring anywhere, which
    could match a stray comment instead of the real step)."""
    pattern = re.compile(
        r"^\s*- name:\s*" + re.escape(ANCHOR_STEP_NAME) + r"\s*$", re.MULTILINE
    )
    return pattern.search(job_block) is not None


def check_comment_marker_present(job_block):
    return ANCHOR_COMMENT_MARKER in job_block


def _strip_comment_lines(text):
    """Drops every line whose stripped content starts with '#' - this
    job's own prose comments narrate the generator history ("-G Ninja:
    mesmo motivo...", "sem -G explicito...") using the exact '-G' shape
    the real invocations use, and a naive scan over the whole job block
    picks up THOSE as if they were commands (measured while writing this
    gate: it did, on the real tree, before this filter existed)."""
    return "\n".join(line for line in text.splitlines() if not line.strip().startswith("#"))


def check_generator_exclusive(job_block):
    """README claims the `windows` job 'uses Ninja exclusively' - every
    '-G' generator flag in the job's REAL cmake invocations (comment
    lines excluded, see _strip_comment_lines) must name Ninja."""
    code_only = _strip_comment_lines(job_block)
    generator_flags = [quoted or bare for quoted, bare in _GENERATOR_FLAG_RE.findall(code_only)]
    non_ninja = [g for g in generator_flags if g.strip() != ANCHOR_GENERATOR]
    return (len(non_ninja) == 0), generator_flags, non_ninja


def check_readme_windows_build_anchors(readme_path, ci_yml_path):
    try:
        ci_yml_text = Path(ci_yml_path).read_text(encoding="utf-8")
    except OSError as exc:
        print(f"{SCRIPT_NAME}: nao foi possivel ler {ci_yml_path} ({exc})", file=sys.stderr)
        return False

    # README's own presence is checked too (GODS_LAWS.md GL-40: a
    # README que parou de citar as tres ancoras silenciosamente e' tao
    # suspeito quanto um ci.yml que parou de tras-las - relatado, nunca
    # ignorado).
    try:
        readme_text = Path(readme_path).read_text(encoding="utf-8")
    except OSError as exc:
        print(f"{SCRIPT_NAME}: nao foi possivel ler {readme_path} ({exc})", file=sys.stderr)
        return False

    readme_cites_step = ANCHOR_STEP_NAME in readme_text
    readme_cites_marker = ANCHOR_COMMENT_MARKER in readme_text

    job_block = extract_job_block(ci_yml_text, JOB_NAME)
    if job_block is None:
        print(
            f"{SCRIPT_NAME}: job '{JOB_NAME}:' nao encontrado em {ci_yml_path} "
            "(GODS_LAWS.md GL-40: ausencia e' falha, nunca sucesso silencioso)",
            file=sys.stderr,
        )
        return False

    step_ok = check_step_name_present(job_block)
    marker_ok = check_comment_marker_present(job_block)
    gen_ok, generator_flags, non_ninja = check_generator_exclusive(job_block)

    print(
        f"{SCRIPT_NAME}: README cita passo={readme_cites_step} README cita marcador={readme_cites_marker} "
        f"| job '{JOB_NAME}' tem passo={step_ok} tem marcador={marker_ok} "
        f"| geradores encontrados={generator_flags} exclusivamente Ninja={gen_ok}"
    )

    ok = True
    if not readme_cites_step:
        ok = False
        print(f"{SCRIPT_NAME}: README.md nao cita mais o passo '{ANCHOR_STEP_NAME}' - ancora perdida", file=sys.stderr)
    if not readme_cites_marker:
        ok = False
        print(f"{SCRIPT_NAME}: README.md nao cita mais o marcador '{ANCHOR_COMMENT_MARKER}' - ancora perdida", file=sys.stderr)
    if not step_ok:
        ok = False
        print(
            f"{SCRIPT_NAME}: job '{JOB_NAME}' de {ci_yml_path} nao tem mais um passo chamado "
            f"'{ANCHOR_STEP_NAME}' - a receita manual do README nao espelha mais o servidor",
            file=sys.stderr,
        )
    if not marker_ok:
        ok = False
        print(
            f"{SCRIPT_NAME}: job '{JOB_NAME}' de {ci_yml_path} nao tem mais o comentario "
            f"'{ANCHOR_COMMENT_MARKER}' que o README manda o leitor consultar",
            file=sys.stderr,
        )
    if not gen_ok:
        ok = False
        print(
            f"{SCRIPT_NAME}: job '{JOB_NAME}' usa gerador(es) alem de '{ANCHOR_GENERATOR}': {non_ninja} "
            f"- README afirma 'uses Ninja exclusively'",
            file=sys.stderr,
        )

    if not generator_flags:
        # Piso de varredura nao-vazia (GODS_LAWS.md GL-40): o job
        # `windows` real SEMPRE tem pelo menos uma chamada com -G - zero
        # e' sinal de extracao quebrada, nunca de job limpo.
        ok = False
        print(
            f"{SCRIPT_NAME}: 0 flag '-G' encontrada no job '{JOB_NAME}' - varredura provavelmente quebrada, GODS_LAWS.md GL-40",
            file=sys.stderr,
        )

    return ok


# --- selftest ------------------------------------------------------------


def _ci_yml_with(step_line, marker_present, generator):
    marker_comment = f"      # {ANCHOR_COMMENT_MARKER} explica o porque\n" if marker_present else ""
    return (
        "name: CI\n\njobs:\n"
        "  linux:\n    runs-on: ubuntu-latest\n"
        "  windows:\n"
        "    runs-on: windows-latest\n"
        "    steps:\n"
        f"{marker_comment}"
        f"{step_line}"
        f'      - run: cmake -S . -B build -G "{generator}"\n'
        "  parity:\n    runs-on: ubuntu-latest\n"
    )


_CLEAN_STEP_LINE = f"      - name: {ANCHOR_STEP_NAME}\n        shell: pwsh\n        run: echo prep\n"
_CLEAN_README = (
    f'On Windows, run the "{ANCHOR_STEP_NAME}" step, the same one the `windows` job runs - '
    f"see that file's `{ANCHOR_COMMENT_MARKER}` comment for why it uses Ninja exclusively.\n"
)


def _run_gate(action):
    import contextlib
    import io

    out, err = io.StringIO(), io.StringIO()
    result, exit_code = None, None
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        try:
            result = action()
        except SystemExit as exc:
            exit_code = exc.code
        except Exception as exc:  # a crash is a verdict too, named in the message
            exit_code = f"exception {type(exc).__name__}"
    return result, exit_code, out.getvalue(), err.getvalue()


def _quiet_check(readme, ci_yml):
    # The gate's own lines go to a buffer, so the selftest's happy path keeps
    # stderr empty; the verdict controls below pin those lines literally.
    return _run_gate(lambda: check_readme_windows_build_anchors(readme, ci_yml))[0]


def selftest_clean_passes(tmp_path):
    readme = tmp_path / "README.md"
    ci_yml = tmp_path / "ci.yml"
    readme.write_text(_CLEAN_README, encoding="utf-8")
    ci_yml.write_text(_ci_yml_with(_CLEAN_STEP_LINE, True, ANCHOR_GENERATOR), encoding="utf-8")
    ok = _quiet_check(readme, ci_yml)
    if not ok:
        print("selftest: controle CLEAN FALHOU (ancoras batendo nao deveriam reprovar)", file=sys.stderr)
        return False
    print("selftest: controle CLEAN OK (as tres ancoras batem, passa)")
    return True


def selftest_renamed_step_fails(tmp_path):
    readme = tmp_path / "README.md"
    ci_yml = tmp_path / "ci.yml"
    readme.write_text(_CLEAN_README, encoding="utf-8")
    renamed = "      - name: Preparar ambiente do compilador (x64)\n        shell: pwsh\n        run: echo prep\n"
    ci_yml.write_text(_ci_yml_with(renamed, True, ANCHOR_GENERATOR), encoding="utf-8")
    ok = _quiet_check(readme, ci_yml)
    if ok:
        print("selftest: controle RENAMED-STEP FALHOU (passo renomeado deveria reprovar)", file=sys.stderr)
        return False
    print("selftest: controle RENAMED-STEP OK (nome de passo divergente reprova)")
    return True


def selftest_missing_marker_fails(tmp_path):
    readme = tmp_path / "README.md"
    ci_yml = tmp_path / "ci.yml"
    readme.write_text(_CLEAN_README, encoding="utf-8")
    ci_yml.write_text(_ci_yml_with(_CLEAN_STEP_LINE, False, ANCHOR_GENERATOR), encoding="utf-8")
    ok = _quiet_check(readme, ci_yml)
    if ok:
        print("selftest: controle MISSING-MARKER FALHOU (marcador sumido deveria reprovar)", file=sys.stderr)
        return False
    print("selftest: controle MISSING-MARKER OK (comentario CI-WIN-GEN sumido reprova)")
    return True


def selftest_non_ninja_generator_fails(tmp_path):
    readme = tmp_path / "README.md"
    ci_yml = tmp_path / "ci.yml"
    readme.write_text(_CLEAN_README, encoding="utf-8")
    ci_yml.write_text(_ci_yml_with(_CLEAN_STEP_LINE, True, "Visual Studio 17 2022"), encoding="utf-8")
    ok = _quiet_check(readme, ci_yml)
    if ok:
        print("selftest: controle NON-NINJA FALHOU (gerador trocado deveria reprovar)", file=sys.stderr)
        return False
    print("selftest: controle NON-NINJA OK (gerador diferente de Ninja reprova)")
    return True


def selftest_missing_job_fails(tmp_path):
    readme = tmp_path / "README.md"
    ci_yml = tmp_path / "ci.yml"
    readme.write_text(_CLEAN_README, encoding="utf-8")
    ci_yml.write_text("name: CI\n\njobs:\n  linux:\n    runs-on: ubuntu-latest\n", encoding="utf-8")
    ok = _quiet_check(readme, ci_yml)
    if ok:
        print("selftest: controle MISSING-JOB FALHOU (job windows ausente deveria reprovar)", file=sys.stderr)
        return False
    print("selftest: controle MISSING-JOB OK (job 'windows' ausente reprova, nunca passa em silencio)")
    return True


def selftest_real_tree_passes(readme_path, ci_yml_path):
    ok = _quiet_check(readme_path, ci_yml_path)
    if not ok:
        print("selftest: controle REAL-TREE FALHOU (a arvore real deveria passar hoje)", file=sys.stderr)
        return False
    print("selftest: controle REAL-TREE OK (README e ci.yml reais batem hoje)")
    return True


# Verdict controls: the controls above only check the bool. The ones below
# pin, as literals written by hand, the exact lines, the bool and the exit code
# of every path of check_readme_windows_build_anchors() and real_main(), the
# job block, the step and generator matching, the dispatch of main(), the
# entry guard and the floor. The floor compares the NAMES of the controls
# actually run (recorded by control()) with the literal tuple below: a control
# removed, duplicated, added or replaced by a literal fails naming the
# control at fault.
# The gate's own message texts copied below ("nao foi possivel", "nao
# encontrado", "ancora", "alem") keep the gate's wording without accents on
# purpose: this change is scoped to the selftest. Every message the selftest
# writes itself is pt-br with accents.
SELFTEST_CONTROL_NAMES = (
    "CLEAN",
    "RENAMED-STEP",
    "MISSING-MARKER",
    "NON-NINJA",
    "MISSING-JOB",
    "REAL-TREE",
    "LINHAS DO VEREDITO",
    "BLOCO DO JOB",
    "NOME DO PASSO",
    "GERADORES",
    "LEITURA DOS ARQUIVOS",
    "RC DO real_main",
    "DESPACHO DO main",
    "GUARDA DA ENTRADA",
    "GUARDA DA CHAMADA",
    "VEREDITO",
    "CHAMADA DO VEREDITO",
    "PISO POR NOME",
)
# Set to True by selftest_main() only after every control passed; read by the
# entry guard at the bottom, so a dispatch that skips the selftest fails.
_SELFTEST_RAN = False
# Names of the controls that returned False in this run; read by the entry
# guard, so a failing control cannot reach rc 0 through the verdict alone.
_SELFTEST_FAILED = []

_PREFIX = "check_readme_windows_build_anchors.py: "
_STEP = "Preparar ambiente do compilador (MSVC x64)"
_SUMMARY = (
    _PREFIX + "README cita passo={} README cita marcador={} | job 'windows' tem passo={} tem marcador={} "
    "| geradores encontrados={} exclusivamente Ninja={}\n"
)
_USAGE = _PREFIX + "usage: check_readme_windows_build_anchors.py <readme-path> <ci-yml-path>\n"
_FINAL = _PREFIX + "ancora(s) da receita de build do Windows do README divergem de ci.yml (ver mensagem acima)\n"
_README_STEP_LOST = _PREFIX + f"README.md nao cita mais o passo '{_STEP}' - ancora perdida\n"
_README_MARKER_LOST = _PREFIX + "README.md nao cita mais o marcador 'CI-WIN-GEN' - ancora perdida\n"


def _job_step_lost(ci):
    return (_PREFIX + f"job 'windows' de {ci} nao tem mais um passo chamado '{_STEP}' - a receita manual "
            "do README nao espelha mais o servidor\n")


def _job_marker_lost(ci):
    return _PREFIX + f"job 'windows' de {ci} nao tem mais o comentario 'CI-WIN-GEN' que o README manda o leitor consultar\n"


def _selftest_failed(label, detail):
    print(f"selftest: controle {label} FALHOU ({detail})", file=sys.stderr)
    return False


def _yml(windows_body, after="  parity:\n    runs-on: ubuntu-latest\n"):
    return "name: CI\n\njobs:\n  linux:\n    runs-on: ubuntu-latest\n  windows:\n" + windows_body + after


_GOOD_BODY = (
    "    steps:\n      # CI-WIN-GEN explica o porque\n"
    f"      - name: {_STEP}\n        run: echo prep\n"
    "      - run: cmake -S . -B build -G Ninja\n"
)


def _write_pair(tmp_path, tag, readme_text, ci_text):
    readme = tmp_path / f"{tag}_README.md"
    ci_yml = tmp_path / f"{tag}_ci.yml"
    readme.write_text(readme_text, encoding="utf-8")
    ci_yml.write_text(ci_text, encoding="utf-8")
    return readme, ci_yml


def selftest_verdict_lines(tmp_path):
    clean_r, clean_c = _write_pair(tmp_path, "clean", _CLEAN_README, _yml(_GOOD_BODY))
    bad_body = (
        "    steps:\n      - name: Outro passo\n"
        "      - run: cmake -G \"Visual Studio 17 2022\" -B a\n"
        "      - run: cmake -G Ninja -B b\n"
    )
    bad_r, bad_c = _write_pair(tmp_path, "bad", "README sem as duas ancoras\n", _yml(bad_body))
    zero_body = "    steps:\n      # CI-WIN-GEN\n" f"      - name: {_STEP}\n" "      - run: cmake -B build\n"
    zero_r, zero_c = _write_pair(tmp_path, "zero", _CLEAN_README, _yml(zero_body))
    nojob_r, nojob_c = _write_pair(tmp_path, "nojob", _CLEAN_README, "name: CI\n\njobs:\n  linux:\n    x: 1\n")
    only_step_r, only_step_c = _write_pair(tmp_path, "only_step", "README cita CI-WIN-GEN e nada mais\n", _yml(_GOOD_BODY))
    only_marker_r, only_marker_c = _write_pair(tmp_path, "only_marker", f"README cita {_STEP} e nada mais\n", _yml(_GOOD_BODY))
    cases = (
        ("tudo batendo", clean_r, clean_c, True, _SUMMARY.format(True, True, True, True, ["Ninja"], True), ""),
        ("só o passo some do README", only_step_r, only_step_c, False,
         _SUMMARY.format(False, True, True, True, ["Ninja"], True), _README_STEP_LOST),
        ("só o marcador some do README", only_marker_r, only_marker_c, False,
         _SUMMARY.format(True, False, True, True, ["Ninja"], True), _README_MARKER_LOST),
        ("as cinco divergências", bad_r, bad_c, False,
         _SUMMARY.format(False, False, False, False, ["Visual Studio 17 2022", "Ninja"], False),
         _README_STEP_LOST + _README_MARKER_LOST + _job_step_lost(bad_c) + _job_marker_lost(bad_c)
         + _PREFIX + "job 'windows' usa gerador(es) alem de 'Ninja': ['Visual Studio 17 2022'] "
         "- README afirma 'uses Ninja exclusively'\n"),
        ("nenhum -G no job", zero_r, zero_c, False, _SUMMARY.format(True, True, True, True, [], True),
         _PREFIX + "0 flag '-G' encontrada no job 'windows' - varredura provavelmente quebrada, GODS_LAWS.md GL-40\n"),
        ("job ausente", nojob_r, nojob_c, False, "",
         _PREFIX + f"job 'windows:' nao encontrado em {nojob_c} (GODS_LAWS.md GL-40: ausencia e' falha, "
         "nunca sucesso silencioso)\n"),
    )
    for label, readme, ci_yml, expected_result, expected_out, expected_err in cases:
        result, code, out, err = _run_gate(lambda r=readme, c=ci_yml: check_readme_windows_build_anchors(r, c))
        if result is not expected_result or code is not None or out != expected_out or err != expected_err:
            return _selftest_failed("LINHAS DO VEREDITO", f"{label}: resultado={result}, saída={code!r}, out={out!r}, err={err!r}")
    print(f"selftest: controle LINHAS DO VEREDITO OK ({len(cases)} casos)")
    return True


def selftest_job_block(tmp_path):
    del tmp_path
    cases = (
        ("job seguido de outro", "a:\n  windows:\n    x: 1\n    y: 2\n  parity:\n    z: 3\n", "    x: 1\n    y: 2\n"),
        ("job no fim do arquivo", "a:\n  windows:\n    x: 1\n    y: 2", "    x: 1\n    y: 2"),
        ("chave mais funda não corta", "a:\n  windows:\n    steps:\n      x: 1\n  lint:\n", "    steps:\n      x: 1\n"),
        ("próximo job com espaço no fim", "a:\n  windows:\n    x: 1\n  lint:   \n    y: 2\n", "    x: 1\n"),
        ("cabeçalho com espaço no fim não é o job", "a:\n  windows:  \n    x: 1\n", None),
        ("job na primeira linha não é achado", "  windows:\n    x: 1\n", None),
        ("nome com sufixo não é o job", "a:\n  windows-arm:\n    x: 1\n", None),
        ("nome parecido não é o job", "a:\n  windowsX:\n    x: 1\n", None),
    )
    for label, text, expected in cases:
        block = extract_job_block(text, "windows")
        if block != expected:
            return _selftest_failed("BLOCO DO JOB", f"{label}: bloco={block!r}")
    print(f"selftest: controle BLOCO DO JOB OK ({len(cases)} casos)")
    return True


def selftest_step_name(tmp_path):
    del tmp_path
    cases = (
        ("nome exato", f"      - name: {_STEP}\n", True),
        ("espaço no fim", f"      - name: {_STEP}   \n", True),
        ("sem recuo", f"- name: {_STEP}\n", True),
        ("texto depois do nome", f"      - name: {_STEP} extra\n", False),
        ("texto antes do nome", f"      - name: x {_STEP}\n", False),
        ("só em comentário", f"      # - name: {_STEP}\n", False),
        ("chave sem traço", f"        name: {_STEP}\n", False),
        ("parênteses não são regex", "      - name: Preparar ambiente do compilador MSVC x64\n", False),
        ("passo no meio do bloco", f"    steps:\n      - name: a\n      - name: {_STEP}\n      - run: x\n", True),
    )
    for label, block, expected in cases:
        if check_step_name_present(block) is not expected:
            return _selftest_failed("NOME DO PASSO", f"{label}: {check_step_name_present(block)!r}")
    marker = (("marcador presente", "x CI-WIN-GEN y", True), ("marcador ausente", "x CI-WIN y", False),
              ("caixa trocada", "x ci-win-gen y", False))
    for label, block, expected in marker:
        if check_comment_marker_present(block) is not expected:
            return _selftest_failed("NOME DO PASSO", f"{label}: {check_comment_marker_present(block)!r}")
    print(f"selftest: controle NOME DO PASSO OK ({len(cases) + len(marker)} casos)")
    return True


# Eight generators in reverse alphabetical order, Ninja among them: the list
# and the non-Ninja list keep the file order.
_REVERSE_EIGHT = ("Xcode", "Watcom WMake", "Visual Studio 17 2022", "Unix Makefiles", "NMake Makefiles",
                  "Ninja", "MinGW Makefiles", "Borland Makefiles")


def selftest_generators(tmp_path):
    del tmp_path
    eight = "".join(f'      - run: cmake -G "{name}" -B b\n' for name in _REVERSE_EIGHT)
    cases = (
        ("oito na ordem do arquivo", eight, False, list(_REVERSE_EIGHT),
         ["Xcode", "Watcom WMake", "Visual Studio 17 2022", "Unix Makefiles", "NMake Makefiles",
          "MinGW Makefiles", "Borland Makefiles"]),
        ("Ninja solto e entre aspas", "  run: cmake -G Ninja\n  run: cmake -G \"Ninja\"\n", True, ["Ninja", "Ninja"], []),
        ("espaço dentro das aspas", "  run: cmake -G \"Ninja \"\n", True, ["Ninja "], []),
        ("comentário ignorado", "  # -G \"Visual Studio 17 2022\"\n    #-G Xcode\n  run: cmake -G Ninja\n", True, ["Ninja"], []),
        ("-G colado não conta", "  run: cmake -GNinja\n", True, [], []),
        ("minúsculas não são Ninja", "  run: cmake -G ninja\n", False, ["ninja"], ["ninja"]),
        ("tabulação depois do -G", "  run: cmake -G\tXcode\n", False, ["Xcode"], ["Xcode"]),
    )
    for label, block, expected_ok, expected_flags, expected_non_ninja in cases:
        seen = check_generator_exclusive(block)
        if seen != (expected_ok, expected_flags, expected_non_ninja):
            return _selftest_failed("GERADORES", f"{label}: {seen!r}")
    print(f"selftest: controle GERADORES OK ({len(cases)} casos)")
    return True


def _os_error_text(path):
    # The OS's own wording, read without the gate: the literal the message must carry.
    try:
        Path(path).read_text(encoding="utf-8")
    except OSError as exc:
        return str(exc)
    return ""


def selftest_read_errors(tmp_path):
    clean_r, clean_c = _write_pair(tmp_path, "read", _CLEAN_README, _yml(_GOOD_BODY))
    missing = tmp_path / "missing.md"
    cases = (
        ("ci.yml ilegível", clean_r, missing, False,
         _PREFIX + f"nao foi possivel ler {missing} ({_os_error_text(missing)})\n"),
        ("README ilegível", missing, clean_c, False,
         _PREFIX + f"nao foi possivel ler {missing} ({_os_error_text(missing)})\n"),
    )
    for label, readme, ci_yml, expected_result, expected_err in cases:
        result, code, out, err = _run_gate(lambda r=readme, c=ci_yml: check_readme_windows_build_anchors(r, c))
        if result is not expected_result or code is not None or out != "" or err != expected_err:
            return _selftest_failed("LEITURA DOS ARQUIVOS", f"{label}: resultado={result}, saída={code!r}, err={err!r}")
    # Bytes that are not UTF-8 raise a non-OSError: the gate must never pass them.
    invalid = tmp_path / "invalid_ci.yml"
    invalid.write_bytes(b"jobs:\n  windows:\n    \xff\xfe\n")
    result, code, out, err = _run_gate(lambda: check_readme_windows_build_anchors(clean_r, invalid))
    if result is True or code != "exception UnicodeDecodeError" or out != "" or err != "":
        return _selftest_failed("LEITURA DOS ARQUIVOS", f"utf-8 inválido: resultado={result}, saída={code!r}, err={err!r}")
    print(f"selftest: controle LEITURA DOS ARQUIVOS OK ({len(cases) + 1} casos)")
    return True


def selftest_real_main_exit(tmp_path):
    clean_r, clean_c = _write_pair(tmp_path, "rc_clean", _CLEAN_README, _yml(_GOOD_BODY))
    dirty_r, dirty_c = _write_pair(tmp_path, "rc_dirty", "sem ancora\n", _yml(_GOOD_BODY))
    missing = tmp_path / "rc_missing.md"
    clean_out = _SUMMARY.format(True, True, True, True, ["Ninja"], True)
    cases = (
        ("arquivos limpos", [str(clean_r), str(clean_c)], None, clean_out, ""),
        ("README sem âncora", [str(dirty_r), str(dirty_c)], 1, _SUMMARY.format(False, False, True, True, ["Ninja"], True),
         _README_STEP_LOST + _README_MARKER_LOST + _FINAL),
        ("README inexistente", [str(missing), str(clean_c)], 1, "", _PREFIX + f"file not found: {missing}\n"),
        ("ci.yml inexistente", [str(clean_r), str(missing)], 1, "", _PREFIX + f"file not found: {missing}\n"),
        ("diretório no lugar do README", [str(tmp_path), str(clean_c)], 1, "", _PREFIX + f"file not found: {tmp_path}\n"),
        ("sem argumento", [], 1, "", _USAGE),
        ("um argumento", [str(clean_r)], 1, "", _USAGE),
        ("três argumentos", [str(clean_r), str(clean_c), str(clean_c)], 1, "", _USAGE),
    )
    for label, args, expected_code, expected_out, expected_err in cases:
        _result, code, out, err = _run_gate(lambda args=args: real_main(args))
        if code != expected_code or out != expected_out or err != expected_err:
            return _selftest_failed("RC DO real_main", f"{label}: saída={code!r}, out={out!r}, err={err!r}")
    print(f"selftest: controle RC DO real_main OK ({len(cases)} casos)")
    return True


def _selftest_dispatch_trap():
    raise RuntimeError("main() despachou para o selftest")


def selftest_main_dispatch(tmp_path):
    # main() sends the two paths to real_main(), never to the selftest, and
    # --selftest to the selftest (a trap here).
    clean_r, clean_c = _write_pair(tmp_path, "dispatch", _CLEAN_README, _yml(_GOOD_BODY))
    cases = (
        ("sem argumento", [SCRIPT_NAME], 1, "", _USAGE),
        ("dois caminhos", [SCRIPT_NAME, str(clean_r), str(clean_c)], None,
         _SUMMARY.format(True, True, True, True, ["Ninja"], True), ""),
        ("--selftest vai ao selftest", [SCRIPT_NAME, "--selftest"], "exception RuntimeError", "", ""),
        ("--selftest com sufixo é um caminho", [SCRIPT_NAME, "--selftest-x", str(clean_c)], 1, "",
         _PREFIX + "file not found: --selftest-x\n"),
    )
    saved_argv, saved_selftest = sys.argv, globals()["selftest_main"]
    globals()["selftest_main"] = _selftest_dispatch_trap
    try:
        for label, argv, expected_code, expected_out, expected_err in cases:
            sys.argv = argv
            _result, code, out, err = _run_gate(main)
            if code != expected_code or out != expected_out or err != expected_err:
                return _selftest_failed("DESPACHO DO main", f"{label}: saída={code!r}, out={out!r}, err={err!r}")
    finally:
        sys.argv = saved_argv
        globals()["selftest_main"] = saved_selftest
    print(f"selftest: controle DESPACHO DO main OK ({len(cases)} casos)")
    return True


def selftest_entry_guard(tmp_path):
    # The entry guard turns a --selftest that never ran into exit 1 with its
    # literal message. The sentinel is set to False, then True, and restored.
    del tmp_path
    cases = (
        ("não rodou", [SCRIPT_NAME, "--selftest"], False, 1,
         _PREFIX + "FALHOU: --selftest não rodou o selftest (o main não o despachou)\n"),
        ("rodou", [SCRIPT_NAME, "--selftest"], True, None, ""),
        ("modo real", [SCRIPT_NAME, "README.md", "ci.yml"], False, None, ""),
        ("sem argumento", [SCRIPT_NAME], False, None, ""),
        ("--selftest só no lugar do nome do script", ["--selftest"], False, None, ""),
    )
    saved = globals()["_SELFTEST_RAN"]
    if saved is not False:
        # Only the end of selftest_main() may set it: here it must still be off.
        return _selftest_failed("GUARDA DA ENTRADA", f"sentinela ligada antes do fim do selftest: {saved!r}")
    try:
        for label, argv, ran, expected_code, expected_err in cases:
            globals()["_SELFTEST_RAN"] = ran
            _result, code, out, err = _run_gate(lambda argv=argv: _check_selftest_ran(argv))
            if code != expected_code or out != "" or err != expected_err:
                return _selftest_failed("GUARDA DA ENTRADA", f"{label}: saída={code!r}, err={err!r}")
    finally:
        globals()["_SELFTEST_RAN"] = saved
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos)")
    return True


def selftest_entry_call_site(tmp_path):
    # Runs in-process copies of this file with the dispatch of --selftest
    # replaced (no subprocess, no recursion: each copy's main() returns, raises
    # or exits by itself). The entry guard must turn a silent return and a
    # SystemExit(0) without the sentinel into exit 1 with the literal message;
    # a SystemExit(1) and a crash must pass through unchanged.
    del tmp_path
    src = Path(__file__).read_text(encoding="utf-8")
    dispatch = '        selftest_main()\n    else:'
    if src.count(dispatch) != 1:
        return _selftest_failed("GUARDA DA CHAMADA", f"trecho do despacho achado {src.count(dispatch)}x")
    not_ran = _PREFIX + "FALHOU: --selftest não rodou o selftest (o main não o despachou)\n"
    exit_zero = _PREFIX + "FALHOU: --selftest saiu com código 0 sem ligar o sentinela (um controle falhou)\n"
    cases = (
        ("sem despacho", '        pass\n    else:', 1, "", not_ran),
        ("saída 0 sem sentinela", '        raise SystemExit(0)\n    else:', 1, "", exit_zero),
        ("saída 1 do main passa", '        raise SystemExit(1)\n    else:', 1, "", ""),
        ("crash do main passa", '        raise RuntimeError("x")\n    else:', "exception RuntimeError", "", ""),
    )
    saved_argv = sys.argv
    try:
        for label, body, expected_code, expected_out, expected_err in cases:
            sys.argv = [SCRIPT_NAME, "--selftest"]
            ns = {"__name__": "__main__", "__file__": __file__}
            _result, code, out, err = _run_gate(
                lambda body=body, ns=ns: exec(compile(src.replace(dispatch, body), __file__, "exec"), ns)
            )
            if code != expected_code or out != expected_out or err != expected_err:
                return _selftest_failed("GUARDA DA CHAMADA", f"{label}: saída={code!r}, out={out!r}, err={err!r}")
    finally:
        sys.argv = saved_argv
    print(f"selftest: controle GUARDA DA CHAMADA OK ({len(cases)} casos)")
    return True


def _floor_problems(ran):
    expected = list(SELFTEST_CONTROL_NAMES)
    missing = [name for name in expected if name not in ran]
    extra = [name for name in ran if name not in expected]
    repeated = list(dict.fromkeys(name for name in ran if ran.count(name) > 1))
    problems = []
    if missing:
        problems.append(f"faltando: {missing}")
    if extra:
        problems.append(f"sobrando: {extra}")
    if repeated:
        problems.append(f"repetido: {repeated}")
    if not problems and list(ran) != expected:
        mismatch = next(((i, got, want) for i, (got, want) in enumerate(zip_longest(ran, expected)) if got != want), None)
        if mismatch is not None:
            pos, got, want = mismatch
            problems.append(f"fora de ordem: na posição {pos} veio {got!r}, esperado {want!r}")
    return problems


def selftest_floor_by_name(tmp_path):
    # Known-bad records: each must be named; the complete record passes.
    del tmp_path
    names = SELFTEST_CONTROL_NAMES
    cases = (
        ("completo", list(names), []),
        ("removido", list(names[1:]), ["faltando: ['CLEAN']"]),
        ("duplicado", list(names) + ["GERADORES"], ["repetido: ['GERADORES']"]),
        ("acrescentado (contagem acima)", list(names) + ["EXTRA"], ["sobrando: ['EXTRA']"]),
        ("trocado por duplicata", list(names[:-1]) + ["CLEAN"],
         ["faltando: ['PISO POR NOME']", "repetido: ['CLEAN']"]),
        ("trocado por True (sem registro)", list(names[:-1]), ["faltando: ['PISO POR NOME']"]),
        ("fora de ordem", [names[1], names[0]] + list(names[2:]),
         ["fora de ordem: na posição 0 veio 'RENAMED-STEP', esperado 'CLEAN'"]),
        ("vazio", [], [f"faltando: {list(names)}"]),
    )
    for label, ran, expected in cases:
        problems = _floor_problems(ran)
        if problems != expected:
            return _selftest_failed("PISO POR NOME", f"{label}: {problems!r}")
    print(f"selftest: controle PISO POR NOME OK ({len(cases)} casos)")
    return True


def _selftest_verdict(ran, controls):
    # The verdict of selftest_main(): the floor first, then every control.
    # Its own function, so selftest_verdict() can pin it in-process.
    global _SELFTEST_RAN
    problems = _floor_problems(ran)
    if problems:
        for problem in problems:
            print(f"{SCRIPT_NAME} --selftest: FALHOU (piso de controles: {problem})", file=sys.stderr)
        sys.exit(1)
    if not all(controls):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    _SELFTEST_RAN = True
    print(f"{SCRIPT_NAME} --selftest: os {len(controls)} controles OK")


def selftest_verdict(tmp_path):
    # The verdict itself, fed hand-written records: a failing control or a
    # broken floor must exit 1 with its literal message; only a full pass
    # sets the sentinel. Both globals are restored in finally.
    del tmp_path
    names = list(SELFTEST_CONTROL_NAMES)
    swapped = [names[1], names[0]] + names[2:]
    cases = (
        ("tudo certo", names, [True] * 18, None,
         f"{SCRIPT_NAME} --selftest: os 18 controles OK\n", "", True),
        ("um controle falhou", names, [True] * 17 + [False], 1,
         "", f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)\n", False),
        ("piso: nome trocado", names[:-1] + ["X"], [True] * 18, 1, "",
         f"{SCRIPT_NAME} --selftest: FALHOU (piso de controles: faltando: ['PISO POR NOME'])\n"
         f"{SCRIPT_NAME} --selftest: FALHOU (piso de controles: sobrando: ['X'])\n", False),
        ("piso: fora de ordem", swapped, [True] * 18, 1, "",
         f"{SCRIPT_NAME} --selftest: FALHOU (piso de controles: fora de ordem: na posição 0 "
         "veio 'RENAMED-STEP', esperado 'CLEAN')\n", False),
    )
    saved = globals()["_SELFTEST_RAN"]
    try:
        for label, ran, controls, expected_code, expected_out, expected_err, expected_ran in cases:
            globals()["_SELFTEST_RAN"] = False
            _result, code, out, err = _run_gate(lambda ran=ran, controls=controls: _selftest_verdict(ran, controls))
            if code != expected_code or out != expected_out or err != expected_err \
                    or globals()["_SELFTEST_RAN"] is not expected_ran:
                return _selftest_failed("VEREDITO", f"{label}: saída={code!r}, out={out!r}, err={err!r}")
    finally:
        globals()["_SELFTEST_RAN"] = saved
    print(f"selftest: controle VEREDITO OK ({len(cases)} casos)")
    return True


def selftest_verdict_call_site(tmp_path):
    # Pins, by the AST of this file, that selftest_main() ends by calling
    # _selftest_verdict(ran, controls): a removed call would skip the floor
    # and the controls verdict, and no other control would notice.
    del tmp_path
    tree = ast.parse(Path(__file__).read_text(encoding="utf-8"))
    main_fn = next(n for n in tree.body if isinstance(n, ast.FunctionDef) and n.name == "selftest_main")
    last = main_fn.body[-1]
    ok = (isinstance(last, ast.Expr) and isinstance(last.value, ast.Call)
          and isinstance(last.value.func, ast.Name) and last.value.func.id == "_selftest_verdict"
          and [a.id for a in last.value.args if isinstance(a, ast.Name)] == ["ran", "controls"]
          and len(last.value.args) == 2)
    if not ok:
        return _selftest_failed("CHAMADA DO VEREDITO", "selftest_main não termina com _selftest_verdict(ran, controls)")

    # The verdict must keep its exit on a failing control: without
    # `if not all(controls): sys.exit(1)` a failing record passes silently,
    # and no control names it. Pinned by the AST, the only place it is visible.
    def _is_exit_on_failed_control(node):
        if not isinstance(node, ast.If):
            return False
        test = node.test
        if not (isinstance(test, ast.UnaryOp) and isinstance(test.op, ast.Not)
                and isinstance(test.operand, ast.Call) and isinstance(test.operand.func, ast.Name)
                and test.operand.func.id == "all"):
            return False
        return any(isinstance(s, ast.Expr) and isinstance(s.value, ast.Call)
                   and ast.unparse(s.value.func) == "sys.exit" and len(s.value.args) == 1
                   and isinstance(s.value.args[0], ast.Constant) and s.value.args[0].value == 1
                   for s in node.body)

    verdict = next(n for n in tree.body if isinstance(n, ast.FunctionDef) and n.name == "_selftest_verdict")
    if not any(_is_exit_on_failed_control(n) for n in ast.walk(verdict)):
        return _selftest_failed("CHAMADA DO VEREDITO", "_selftest_verdict não sai com 1 quando um controle falha")

    # The __main__ block must re-raise the SystemExit of the verdict: a handler
    # that swallows it turns a failing control into rc 0 at the top level.
    entry = next(n for n in tree.body if isinstance(n, ast.If) and "'__main__'" in ast.unparse(n.test))
    try_node = entry.body[0]
    handler = try_node.handlers[0] if isinstance(try_node, ast.Try) and try_node.handlers else None
    if (handler is None or ast.unparse(handler.type) != "SystemExit"
            or not (isinstance(handler.body[-1], ast.Raise) and handler.body[-1].exc is None)):
        return _selftest_failed("CHAMADA DO VEREDITO", "o bloco __main__ não re-lança o SystemExit do veredito")
    print("selftest: controle CHAMADA DO VEREDITO OK (3 casos)")
    return True


def selftest_main():
    import tempfile

    repo_root = Path(__file__).resolve().parents[2]
    real_readme = repo_root / "README.md"
    real_ci_yml = repo_root / ".github" / "workflows" / "ci.yml"
    ran = []

    def control(name, check, *args):
        # Records the name of every control that actually runs, so a control
        # replaced by a literal disappears from the record and fails the floor.
        ran.append(name)
        ok = check(*args)
        if not ok:
            _SELFTEST_FAILED.append(name)
        return ok

    with tempfile.TemporaryDirectory(prefix="glintfx-readme-win-anchors-selftest-") as tmp_dir:
        tmp_path = Path(tmp_dir)
        controls = [
            control("CLEAN", selftest_clean_passes, tmp_path),
            control("RENAMED-STEP", selftest_renamed_step_fails, tmp_path),
            control("MISSING-MARKER", selftest_missing_marker_fails, tmp_path),
            control("NON-NINJA", selftest_non_ninja_generator_fails, tmp_path),
            control("MISSING-JOB", selftest_missing_job_fails, tmp_path),
            control("REAL-TREE", selftest_real_tree_passes, real_readme, real_ci_yml),
            control("LINHAS DO VEREDITO", selftest_verdict_lines, tmp_path),
            control("BLOCO DO JOB", selftest_job_block, tmp_path),
            control("NOME DO PASSO", selftest_step_name, tmp_path),
            control("GERADORES", selftest_generators, tmp_path),
            control("LEITURA DOS ARQUIVOS", selftest_read_errors, tmp_path),
            control("RC DO real_main", selftest_real_main_exit, tmp_path),
            control("DESPACHO DO main", selftest_main_dispatch, tmp_path),
            control("GUARDA DA ENTRADA", selftest_entry_guard, tmp_path),
            control("GUARDA DA CHAMADA", selftest_entry_call_site, tmp_path),
            control("VEREDITO", selftest_verdict, tmp_path),
            control("CHAMADA DO VEREDITO", selftest_verdict_call_site, tmp_path),
            control("PISO POR NOME", selftest_floor_by_name, tmp_path),
        ]
    _selftest_verdict(ran, controls)


def real_main(args):
    if len(args) != 2:
        fail("usage: check_readme_windows_build_anchors.py <readme-path> <ci-yml-path>")
    readme_path, ci_yml_path = args
    if not Path(readme_path).is_file():
        fail(f"file not found: {readme_path}")
    if not Path(ci_yml_path).is_file():
        fail(f"file not found: {ci_yml_path}")
    if not check_readme_windows_build_anchors(readme_path, ci_yml_path):
        fail("ancora(s) da receita de build do Windows do README divergem de ci.yml (ver mensagem acima)")


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    else:
        real_main(args)


def _check_selftest_ran(argv):
    """Runs after main() returns: a --selftest that never reached the end of
    selftest_main() (a dispatch removed, for example) must not exit 0, and
    neither may one in which a control failed, whatever the verdict said."""
    if "--selftest" not in argv[1:]:
        return
    if not _SELFTEST_RAN:
        print(f"{SCRIPT_NAME}: FALHOU: --selftest não rodou o selftest (o main não o despachou)", file=sys.stderr)
        sys.exit(1)
    if _SELFTEST_FAILED:
        print(f"{SCRIPT_NAME}: FALHOU: --selftest terminou com controle(s) falho(s) {_SELFTEST_FAILED} (ver acima)",
              file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    # The guard sees both ways out of main(). A return that never set the
    # sentinel ends in exit 1; so does a --selftest that exits 0 without the
    # sentinel (a failing control whose exit was lost). Any other SystemExit,
    # and any crash, passes through unchanged: the guard never masks a verdict.
    try:
        main()
    except SystemExit as exc:
        if "--selftest" in sys.argv[1:] and not _SELFTEST_RAN and exc.code in (None, 0):
            print(f"{SCRIPT_NAME}: FALHOU: --selftest saiu com código 0 sem ligar o sentinela (um controle falhou)", file=sys.stderr)
            sys.exit(1)
        raise
    _check_selftest_ran(sys.argv)
